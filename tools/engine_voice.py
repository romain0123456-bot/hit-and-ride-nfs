#!/usr/bin/env python3
"""Turns a recording of a real engine, revved up and down, into a voice the game can play at any engine speed.

  python3 -I tools/engine_voice.py recording.wav      writes assets/moto/supermoto.voice

The recording: "Ducati Monster 821 exhaust sound" by rsn267, https://freesound.org/people/rsn267/sounds/501550/ (CC0).
First the engine speed is followed through the recording: an engine sounds at whole multiples of its working cycle (two turns of the
crank), and not halfway between them. Then the same moment
of every cycle is marked and the loudness and brightness are evened out. The pieces stay whole: src/engine.cpp plays them in their own
order and at their own pitch, mark by mark, and only changes the distance between the marks."""
import os, struct, sys, wave
import numpy as np
from scipy.ndimage import gaussian_filter1d, uniform_filter1d
from scipy.signal import butter, decimate, resample_poly, sosfiltfilt
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets', 'moto', 'supermoto.voice')
SR, RATE, EDGES = 44100, 32000, [300, 900, 2200, 5000]    # file, voice, borders of the bands that are evened out
WIDE, OWN = .08, .35                                      # how near in speed the averaged cycles are, and how much of itself a cycle keeps
# seconds and revs a minute where the speed is certain to within an eighth (read off the spectrogram): idle, and three pulls
SEEN = [[(1.0, 1500), (4, 1520), (7, 1580), (11.5, 1580)], [(14.84, 4700), (14.95, 4200), (15.05, 3500)],
        [(16.10, 3200), (16.25, 5000), (16.43, 6200), (16.60, 5150), (16.74, 4030), (16.97, 3050), (17.13, 2300)],
        [(18.89, 4300), (19.04, 6100), (19.23, 8500), (19.33, 8200), (19.48, 6720), (19.63, 5540), (19.83, 3900), (20.07, 2600), (20.25, 1950), (20.45, 1560)]]

def declip(x):                                            # the microphone was overdriven: round off what was cut flat
    x = x.copy(); hit = abs(x) > .985; e = np.flatnonzero(np.diff(np.r_[0, hit.astype('i1'), 0])); n = 0
    for a, b in zip(e[::2], e[1::2]):
        if b - a < 2 or b - a > 60 or a < 3 or b > len(x) - 3: continue
        L = b - a + 1; s0, s1 = x[a - 1] - x[a - 2], x[b + 1] - x[b]; t = np.arange(1, L) / L; top = (t ** 3 - 2 * t ** 2 + t) * s0 * L + (t ** 3 - t ** 2) * s1 * L + x[a - 1] * (2 * t ** 3 - 3 * t ** 2 + 1) + x[b] * (-2 * t ** 3 + 3 * t ** 2); s = np.sign(x[a]); x[a:b] = s * np.clip(s * top, abs(x[a:b]), 1.9); n += 1
    return x, n
def follow(y, fs, seen):                                  # cycles a second, every 5 ms, near what was seen
    T, V = np.array(seen).T; t = np.arange(T[0], T[-1], .005); guess = np.exp(np.interp(t, T, np.log(V / 120))); g = np.exp(np.linspace(-.14, .14, 57)); NF = 8192; fr = np.arange(NF // 2 + 1) * fs / NF; S = []
    for c, f0 in zip(t, guess):
        L = int(fs * np.clip(4.2 / f0, .085, .30)); a = int(c * fs) - L // 2; s = np.zeros(L); lo, hi = max(0, a), min(len(y), a + L); s[lo - a:hi - a] = y[lo:hi]; A = np.log(abs(np.fft.rfft(s * np.hanning(L), NF)) + .02); A -= uniform_filter1d(A, 110); K = 12 if f0 < 20 else 8
        h = np.arange(1, K + 1); S.append((np.interp(np.outer(f0 * g, h).ravel(), fr, A).reshape(len(g), -1) - np.interp(np.outer(f0 * g, h + .5).ravel(), fr, A).reshape(len(g), -1)).mean(1))
    S = np.array(S); D = S[0].copy(); B = []; n = len(g)
    for s in S[1:]: C = np.stack([np.r_[np.full(max(d, 0), -1e9), D[max(-d, 0):n - max(d, 0)], np.full(max(-d, 0), -1e9)] - .05 * abs(d) for d in range(-3, 4)]); b = C.argmax(0); B.append(np.arange(n) - (b - 3)); D = C.max(0) + s
    p = [int(D.argmax())]
    for b in B[::-1]: p.append(int(b[p[-1]]))
    p = np.array(p[::-1]); f = guess * g[p]; return t, uniform_filter1d(f, 9, mode='nearest'), S[np.arange(len(S)), p]

def marks(low, t, ph):                                    # the same moment of every working cycle, found again in cycle after cycle
    n = int(ph[-1] - 1.2); D = np.arange(-20, 21) / 100.; at = np.interp(np.arange(1, n)[:, None] + D, ph, t); T = np.gradient(at[:, 20]); v = np.arange(-.5, .5, 1 / 160); W = np.array([[np.interp((a + v * p) * SR, np.arange(len(low)), low) for a in q] for q, p in zip(at, T)]); W -= W.mean(2, keepdims=True); W /= np.linalg.norm(W, axis=2, keepdims=True) + 1e-9
    best = -3 * D ** 2; back = []
    for a, b in zip(W, W[1:]): s = best[:, None] + a @ b.T - 40 * (D[:, None] - D) ** 2; back.append(s.argmax(0)); best = s.max(0) - .3 * D ** 2
    p = [int(best.argmax())]
    for b in back[::-1]: p.append(int(b[p[-1]]))
    return np.interp(np.arange(1, n) + D[np.array(p[::-1])], ph, t)
def shapes(low, m, lag=0.):                               # one period around every mark, in real time, for comparing
    T = np.gradient(m); W = np.array([np.interp((a + lag * p + np.arange(-96, 96) / 8000.) * SR, np.arange(len(low)), low) * np.hanning(192) for a, p in zip(m, T)]); return W / (np.linalg.norm(W, axis=1, keepdims=True) + 1e-9)

def main(path):
    w = wave.open(path); assert w.getframerate() == SR and w.getsampwidth() == 2; x = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, w.getnchannels())[:, 0] / 32768.; x, n = declip(x); print('rounded off', n, 'flat tops'); x = sosfiltfilt(butter(2, 28, 'high', fs=SR, output='sos'), x); y = decimate(x, 10); low = sosfiltfilt(butter(3, 600, fs=SR, output='sos'), x)
    seg = []
    for seen in SEEN:
        t, f, s = follow(y, SR / 10, seen); ph = np.r_[0, np.cumsum((f[1:] + f[:-1]) * .0025)]
        if ph[-1] < 6: continue
        m = marks(low, t, ph); seg.append([m, np.gradient(m)]); W = shapes(low, m); print('%.2f..%.2f s: %4.0f..%4.0f rpm, clearness %.2f, %d cycles, each like the one before %.2f' % (t[0], t[-1], f.min() * 120, f.max() * 120, s.mean(), len(m), (W[1:] * W[:-1]).sum(1).mean()))
    main_ = max(range(len(seg)), key=lambda k: np.ptp(np.log(seg[k][1])))          # the longest pull is the ruler for the others
    M, MT = seg[main_]; R = shapes(low, M)
    for k, (m, T) in enumerate(seg):
        if k == main_: continue
        off = abs(np.log(T[:, None] / MT)); near = off < max(.12, off.min() + .05); score = []
        for lag in np.arange(0, 1, 1 / 24): S = shapes(low, m, lag) @ R.T; score.append(S[near].mean())
        b = int(np.argmax(score)); seg[k][0] = m + b / 24 * T; print('  piece at %.1f s moved by %.2f of a cycle, likeness %.2f (worst %.2f)' % (m[0], b / 24, max(score), min(score)))
    # then every mark by itself: slide it a little until the cycle agrees with all others near its speed, whichever piece they are from
    who = np.concatenate([np.full(len(m), k) for k, (m, _) in enumerate(seg)]); m = np.concatenate([m for m, _ in seg]); T = np.concatenate([T for _, T in seg]); G = np.arange(-10, 11) / 50.; best = np.zeros(len(m)); near = np.exp(-(np.log(T[:, None] / T) / .07) ** 2) * (1 - np.eye(len(m)))
    V = np.array([[np.interp((a + g * p + np.arange(-64, 64) / 128. * p) * SR, np.arange(len(low)), low) * np.hanning(128) for g in G] for a, p in zip(m, T)]); V /= np.linalg.norm(V, axis=2, keepdims=True) + 1e-9
    for turn in range(12):
        now = V[np.arange(len(m)), np.round(best).astype(int) + 10]; ref = near @ now; fit = np.einsum('igp,ip->ig', V, ref / (np.linalg.norm(ref, axis=1, keepdims=True) + 1e-9)); old = best.copy()
        for k in range(len(seg)):                         # neighbours move together
            q = np.flatnonzero(who == k); cost = fit[q]; D = cost[0]; back = []
            for c in cost[1:]: z = D[:, None] - 12 * (G[:, None] - G) ** 2; back.append(z.argmax(0)); D = z.max(0) + c
            path_ = [int(D.argmax())]
            for b in back[::-1]: path_.append(int(b[path_[-1]]))
            best[q] = np.array(path_[::-1]) - 10
        if turn in (0, 11): print('  agreement of the marks %.2f' % fit[np.arange(len(m)), np.round(best).astype(int) + 10].mean())
        if (old == best).all(): break
    for k in range(len(seg)): q = who == k; seg[k][0] = m[q] + best[q] / 50 * T[q]; seg[k][1] = np.gradient(seg[k][0]); assert (np.diff(seg[k][0]) > 0).all()
    # above idle only a few dozen cycles exist. Each is mixed with the average of those near its speed: what belongs to the engine stays,
    # what was only chance that once (and would be noticed every time it came back) gets quieter
    m, T = (np.concatenate(z) for z in zip(*seg)); near = np.exp(-(np.log(T[:, None] / T) / WIDE) ** 2); near /= near.sum(1, keepdims=True); voice_ = x.copy(); pos = np.arange(len(x)); first = 0
    for mk, Tk in seg:
        a, b = int(mk[0] * SR), int(mk[-1] * SR); new = np.zeros(b - a)
        for i in range(len(mk)):
            lo = int((mk[i - 1] if i else mk[i]) * SR); hi = int((mk[i + 1] if i + 1 < len(mk) else mk[i]) * SR); tau = pos[lo:hi] - mk[i] * SR; u = np.where(tau < 0, 1 + tau / max(mk[i] * SR - lo, 1), 1 - tau / max(hi - mk[i] * SR, 1)).clip(0, 1); k = np.flatnonzero(near[first + i] > .01); avg = np.zeros(len(tau)); base = m[k] * SR + tau[0]
            for w_, s0 in zip(near[first + i][k], base): q = int(s0); r = s0 - q; z = x[q:q + len(tau) + 1]; avg[:len(z) - 1] += w_ * (z[:-1] * (1 - r) + z[1:] * r)
            own = np.interp(120 / Tk[i], [1750, 2500], [1, OWN]); new[lo - a:hi - a] += ((1 - own) * avg * 1.25 + own * x[lo:hi]) * np.sin(u * np.pi / 2) ** 2
        voice_[a:b] = new; first += len(mk)
    x = voice_
    # even out the sound: in every band the slow loudness follows one smooth curve over engine speed, that of the shut throttle. The open
    # throttle is far brighter at high revs; the game adds that itself. Left as they were, single bright cycles would stand out as crackle
    tt = np.concatenate([np.arange(m[0], m[-1], .004) for m, _ in seg]); rr = np.concatenate([np.interp(np.arange(m[0], m[-1], .004), m, np.log(120 / T)) for m, T in seg]); rest = x.copy(); out = np.zeros_like(x); sec = np.arange(len(x)) / SR; lr = np.interp(sec, tt, rr); falling = np.interp(sec, sec[::40], np.gradient(gaussian_filter1d(lr[::40], .03 * SR / 40))) <= 0
    knots = np.log([1350, 1700, 2300, 3200, 4500, 6200, 8600])
    for hi in EDGES + [None]:
        b = rest if hi is None else sosfiltfilt(butter(2, hi, fs=SR, output='sos'), rest); rest = rest - b
        e = np.sqrt(np.interp(sec, sec[20:-21:40], gaussian_filter1d(uniform_filter1d(b * b, 41)[20:-21:40], (.012 if (hi or 1e9) > 900 else .030) * SR / 40))) + 1e-5; i = (tt * SR).astype(int); j = i[falling[i]]; H = np.stack([np.interp(lr[j], knots, k) for k in np.eye(7)], 1); sm = 3 * np.diff(np.eye(7), 2, axis=0); c = np.linalg.lstsq(np.r_[H, sm * np.sqrt(len(j) / 30)], np.r_[np.log(e[j]), np.zeros(5)], rcond=None)[0]; want = np.exp(np.interp(lr, knots, c)); up = (lr > np.log(3000)) & ~falling; print('  band up to %5s Hz: %s dB; open throttle %+.1f dB at 4000, %+.1f dB at 7500' % (hi, ' '.join('%.0f' % (8.686 * q) for q in c), *(8.686 * np.mean(np.log(e / want)[i][(abs(lr[i] - np.log(r)) < .15) & up[i]]) for r in (4000, 7500)))); out += b * np.clip(want / e, .1, 4)
    total = np.sqrt(np.mean(out[(tt * SR).astype(int)] ** 2)); out *= .17 / total; small = resample_poly(out, RATE, SR); pieces = []
    for m, T in seg:
        a = max(0, int((m[0] - 1.3 * T[0]) * RATE)); b = min(len(small), int((m[-1] + 1.3 * T[-1]) * RATE)); pieces.append((small[a:b], (m * RATE - a)))
    with open(OUT, 'wb') as f:
        f.write(b'VOI2' + struct.pack('<I', len(pieces)))
        for d, m in pieces: f.write(struct.pack('<II', len(d), len(m)) + m.astype('<f4').tobytes() + (np.clip(d, -1, 1) * 32767).round().astype('<i2').tobytes())
    print(sum(len(m) for _, m in pieces), 'cycles,', os.path.getsize(OUT), 'bytes, peak %.2f' % abs(small).max())
if __name__ == '__main__': main(sys.argv[1])
