#!/usr/bin/env python3
"""Turns a recording of a real engine, revved up and down, into a voice the game can play at any engine speed.

  python3 -I tools/engine_voice.py recording.wav      writes assets/moto/supermoto.voice

The recording: "Ducati Monster 821 exhaust sound" by rsn267, https://freesound.org/people/rsn267/sounds/501550/ (CC0).
First the engine speed is followed through the recording: an engine sounds at whole multiples of its working cycle (two turns of the
crank), and not halfway between them. Then single cycles are cut out, sorted by speed into drawers a fixed step apart, and lined up
on the same moment of the cycle. src/engine.cpp plays them one after the other, in changing order, from the two nearest drawers."""
import os, struct, sys, wave
import numpy as np
from scipy.ndimage import uniform_filter1d
from scipy.signal import butter, decimate, resample_poly, sosfiltfilt
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets', 'moto', 'supermoto.voice')
SR, RATE, TAIL = 44100, 32000, .14                        # file, drawers, how much of the next cycle is kept for the crossfade
# seconds and revs a minute where the speed is certain to within an eighth (read off the spectrogram): idle, and three pulls
SEEN = [[(1.0, 1500), (4, 1520), (7, 1580), (11.5, 1580)], [(12.82, 1470), (13.24, 1480)], [(13.86, 1300), (14.65, 1470)], [(14.84, 4700), (14.95, 4200), (15.05, 3500)],
        [(16.10, 3200), (16.25, 5000), (16.43, 6200), (16.60, 5150), (16.74, 4030), (16.97, 3050), (17.13, 2300)],
        [(18.89, 4300), (19.04, 6100), (19.23, 8500), (19.33, 8200), (19.48, 6720), (19.63, 5540), (19.83, 3900), (20.07, 2600), (20.25, 1950), (20.45, 1560)], [(20.50, 1500), (22.0, 1510)]]
STEP = [1500, 1900, 2400, 3050, 3850, 4900, 6200, 7900]; MOST = 22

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

def main(path):
    w = wave.open(path); assert w.getframerate() == SR and w.getsampwidth() == 2; x = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, w.getnchannels())[:, 0] / 32768.; x, n = declip(x); print('rounded off', n, 'flat tops'); x = sosfiltfilt(butter(2, 28, 'high', fs=SR, output='sos'), x); y = decimate(x, 10); low = sosfiltfilt(butter(3, 420, fs=SR, output='sos'), x); cut = []
    for seen in SEEN:
        t, f, s = follow(y, SR / 10, seen); ph = np.r_[0, np.cumsum((f[1:] + f[:-1]) * .0025)]; print('%.2f..%.2f s: %4.0f..%4.0f rpm, clearness %.2f' % (t[0], t[-1], f.min() * 120, f.max() * 120, s.mean()))
        for c in range(int(ph[-1] - 1.6)):                # overlapping wishes are fine: cycle c and the piece after it
            at = np.interp(c + .2, ph, t); cut.append((at, np.interp(at, t, f), t, ph))
    bank = []; last = None; PTS = 512; u = np.arange(PTS) / PTS
    grab = lambda src, c, v: np.interp(np.interp(np.interp(c[0], c[2], c[3]) + v, c[3], c[2]) * SR, np.arange(len(src)), src)
    for rpm in STEP:
        for near in (.13, .16, .20, .24):                 # few cycles passed here: look a little further up and down
            mine = [c for c in cut if abs(np.log(c[1] * 120 / rpm)) < near]
            if len(mine) >= 12: break
        off = np.zeros(len(mine)); T = np.array([grab(low, c, u) for c in mine]); T /= T.std(1, keepdims=True); ref = last if last is not None else T[np.argmax((T @ T.T).sum(1))]
        for _ in range(6):                                # slide every cycle until they all agree with their common shape
            F = np.fft.rfft(T) ; lag = np.fft.irfft(np.conj(F) * np.fft.rfft(ref), axis=1); k = lag.argmax(1); k = np.where(k > PTS // 2, k - PTS, k); off = -k / PTS; A = np.array([np.roll(a, q) for a, q in zip(T, k)]); cor = lag.max(1) / (np.linalg.norm(T, axis=1) * np.linalg.norm(ref)); good = np.argsort(-cor)[:max(6, len(mine) * 2 // 3)]; ref = A[good].mean(0)
        last = ref; best = [i for n, i in enumerate(np.argsort(-cor)[:MOST]) if cor[i] > .6 or n < 6]; N = int(round(RATE / (rpm / 120))); M = int(N * TAIL); v = np.arange(N + M) / N; out = []
        for i in best:
            c = mine[i]; a = np.interp(c[0], c[2], c[3]) + off[i]
            if a < 0 or a + 1 + TAIL > c[3][-1]: a += 1 if a < 0 else -1
            if a < 0 or a + 1 + TAIL > c[3][-1]: continue
            tt = np.interp(a + v, c[3], c[2]) * SR; q = np.floor(tt).astype(int); r = tt - q; g = x[np.clip(q[:, None] + np.arange(-1, 3), 0, len(x) - 1)]; o = g[:, 1] + .5 * r * (g[:, 2] - g[:, 0] + r * (2 * g[:, 0] - 5 * g[:, 1] + 4 * g[:, 2] - g[:, 3] + r * (3 * (g[:, 1] - g[:, 2]) + g[:, 3] - g[:, 0]))); o -= o[:N].mean(); out.append(o / o[:N].std() * .20)
        out = np.array(out); bank.append((rpm, N, M, out)); print('%5d rpm: %3d cycles found, %2d kept, likeness %.2f..%.2f, peak %.2f' % (rpm, len(mine), len(out), cor[best].min(), cor.max(), abs(out).max()))
    with open(OUT, 'wb') as f:
        f.write(b'VOIX' + struct.pack('<I', len(bank)))
        for rpm, N, M, o in bank: f.write(struct.pack('<fIII', rpm, len(o), N, M)); f.write((np.clip(o, -1, 1) * 32767).round().astype('<i2').tobytes())
    print(os.path.getsize(OUT), 'bytes')
if __name__ == '__main__': main(sys.argv[1])
