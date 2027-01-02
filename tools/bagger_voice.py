#!/usr/bin/env python3
"""Turns the recording of an old big V-twin into the voice of the touring bike, in the format src/engine.cpp plays (see engine_voice.py).

  python3 -I tools/bagger_voice.py recording.wav      writes assets/moto/bagger.voice

The recording: "Motorcycle - Harley Davidson vintage" by Vrymaa, https://freesound.org/people/vrymaa/sounds/737775/ (CC0).
It is short: the engine starts, is revved to about 2000 a minute three times and idles for three seconds. What makes it that engine is its
beat: one hard pop, a weaker one half a turn later, a pause. So whole working cycles are cut out, pop to pop, and set again in new order with
nothing done to their sound: an idle long enough not to be heard repeating, and slow pulls over the speeds the recording has. The game keeps
to those speeds too: see PLAYED in src/engine.cpp."""
import os, struct, sys, wave
import numpy as np
from scipy.signal import butter, find_peaks, resample_poly, sosfiltfilt
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets', 'moto', 'bagger.voice')
SR, RATE = 44100, 32000
IDLE, PULL = (7.88, 10.40), [(2.00, 2.38), (2.32, 4.10), (5.00, 5.58), (6.46, 6.76)]          # seconds: even idling, and the throttle open
SPAN = ((.100, .175), (.085, .125), (.050, .098), (.056, .125), (.056, .125))          # seconds between two hard pops there
rnd = np.random.default_rng(7)

def beats(low, a, b, span):                               # the strongest row of beats with sensible gaps between them
    p, _ = find_peaks(low[int(a * SR):int(b * SR)], distance=int(.012 * SR)); p = p + int(a * SR); h = low[p]; best = h.copy(); back = np.full(len(p), -1)
    for i in range(len(p)):
        for j in range(i):
            d = (p[i] - p[j]) / SR
            if span[0] <= d <= span[1] and best[j] + h[i] > best[i]: best[i] = best[j] + h[i]; back[i] = j
    i = int(best.argmax()); row = []
    while i >= 0: row.append(p[i]); i = back[i]
    return np.array(row[::-1])
def settle(low, at, near):                                # slide every beat a little until all agree on the same moment
    k = np.arange(-int(.012 * SR), int(.030 * SR)); at = at.copy()
    for _ in range(8):
        W = np.array([low[p + k] for p in at]); W /= np.linalg.norm(W, axis=1, keepdims=True); ref = W.mean(0); D = np.arange(-near, near + 1, 4); fit = np.array([[low[p + d + k] @ ref / np.linalg.norm(low[p + d + k]) for d in D] for p in at]); at += D[fit.argmax(1)]
    return at
def cutout(x, at, gap, before, after):                    # whole cycles. Loudness keeps half of its differences, the rattle on top hardly any: one that is loud or bright by chance would be noticed every time it comes back
    top = sosfiltfilt(butter(2, 2000, 'high', fs=SR, output='sos'), x); parts = []
    for b, much in ((x - top, .5), (top, .9)): G = [b[p - int(before * SR):p + int((g + after) * SR)] for p, g in zip(at, gap)]; e = np.array([np.sqrt((g ** 2).mean()) for g in G]); parts.append([g * (np.exp(np.log(e).mean()) / q) ** much for g, q in zip(G, e)])
    return [a + b for a, b in zip(*parts)]
def setdown(out, at, grain, n0, gain, bend):              # add a beat to the track, a little higher or lower, at its exact place
    L = int(len(grain) / bend); i0 = int(np.floor(at - n0 / bend)); u = (np.arange(L) + i0 - (at - n0 / bend)) * bend; ok = (u >= 0) & (u < len(grain) - 1) & (np.arange(L) + i0 >= 0) & (np.arange(L) + i0 < len(out)); k = np.arange(L)[ok]; u = u[ok]; q = u.astype(int); r = u - q; out[i0 + k] += gain * (grain[q] * (1 - r) + grain[q + 1] * r)
def chain(grains, own, gap, before, lead=.30):           # one cycle after the other, `gap` seconds from pop to pop; each fades into the run-up of the next
    at = lead + np.r_[0, np.cumsum(gap[:-1])]; track = np.zeros(int((at[-1] + gap[-1] + .4) * SR)); n0 = int(before * SR); rise = np.sin(np.linspace(0, np.pi / 2, n0)) ** 2
    for t, g, T in zip(at, own, gap):
        g = grains[g].copy(); e = min(n0 + int(T * SR), len(g)); g[:n0] *= rise; g[e - n0:e] *= rise[::-1]; g[e:] = 0; setdown(track, t * SR, g, n0, 1., 1 + rnd.normal(0, .006))
    return track, at

def main(path):
    w = wave.open(path); assert w.getframerate() == SR and w.getsampwidth() == 2; x = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, w.getnchannels())[:, 0] / 32768.; x = sosfiltfilt(butter(2, 30, 'high', fs=SR, output='sos'), x); low = sosfiltfilt(butter(2, 220, fs=SR, output='sos'), x)
    x = x - .8 * sosfiltfilt(butter(2, (3600, 3800), 'bandpass', fs=SR, output='sos'), x)          # the recording chirps there now and then
    slow = settle(low, beats(low, *IDLE, SPAN[0]), 350); rows = [settle(low, beats(low, a, b, q), 250) for (a, b), q in zip(PULL, SPAN[1:])]; pieces = []
    for name, r in [('idle', slow)] + [('pull', r) for r in rows]: d = np.diff(r) / SR; print('%s: %d cycles, %s ms' % (name, len(d), ' '.join('%.0f' % (q * 1e3) for q in d)))
    # idle: every cycle in turn, never one of the last few again, each with nearly its own length, so that the engine lopes as it does there
    gap = np.diff(slow) / SR; G = cutout(x, slow[:-1], gap, .022, .030); o = []
    while len(o) < 84: free = [i for i in range(len(G)) if i not in o[-len(G) * 2 // 3:]]; nxt = (o[-1] + 1) % len(G) if o else 0; o.append(nxt if nxt in free and rnd.random() < .55 else int(rnd.choice(free)))
    pieces.append(chain(G, o, .8 * gap[o] + .2 * gap.mean() + rnd.normal(0, .0015, len(o)), .022))
    # the pulls: for every speed a cycle that had about that speed
    at = np.concatenate([r[:-1] for r in rows]); gap = np.concatenate([np.diff(r) / SR for r in rows]); G = cutout(x, at, gap, .014, .016)
    for a, b, N in ((1080, 2400, 120), (2400, 1080, 120)):
        T = 120 / (a * (b / a) ** (np.arange(N) / (N - 1))); last = np.full(len(G), -99.); o = []
        for k, t in enumerate(T): miss = np.log(gap / t); cost = np.abs(miss) * 5 + 4 * np.exp(-(k - last) / 9) + rnd.random(len(G)) * .5; i = int(cost.argmin()); last[i] = k; o.append(i)
        print('pull %d..%d: %d different cycles, the same one again after %d at the earliest' % (a, b, len(set(o)), min(k - j for k in range(N) for j in range(k) if o[k] == o[j]))); pieces.append(chain(G, o, T * (1 + rnd.normal(0, .008, N)), .014))
    with open(OUT, 'wb') as f:
        f.write(b'VOI2' + struct.pack('<I', len(pieces)))
        for track, at in pieces:                          # the same loudness at every speed: the game makes it louder with the throttle
            e = np.sqrt(np.convolve(track ** 2, np.hanning(int(.32 * SR)) / np.hanning(int(.32 * SR)).sum(), 'same')) + 1e-4; y = resample_poly(track / e * .15, RATE, SR); s = (np.clip(y, -1, 1) * 32767).round().astype('<i2'); m = (at * RATE).astype('<f4'); print('piece: %.1f s, %d cycles, %.0f..%.0f rpm, peak %.2f, clipped %d' % (len(s) / RATE, len(m), 120 / np.diff(at).max(), 120 / np.diff(at).min(), abs(y).max(), (abs(y) > 1).sum())); f.write(struct.pack('<2I', len(s), len(m)) + m.tobytes() + s.tobytes())
    print(os.path.getsize(OUT), 'bytes')
if __name__ == '__main__': main(sys.argv[1])
