#!/usr/bin/env python3
"""Turns the recording of an old big V-twin into the voice of the touring bike, in the format src/engine.cpp plays (see engine_voice.py).

  python3 -I tools/bagger_voice.py recording.wav      writes assets/moto/bagger.voice

The recording: "Motorcycle - Harley Davidson vintage" by Vrymaa, https://freesound.org/people/vrymaa/sounds/737775/ (CC0).
It is short: the engine starts, is revved to about 2000 a minute and idles for three seconds. So its single beats are cut out (every one
is a thump that rings on for a moment) and set again in new order: an idle long enough not to be heard repeating, and slow pulls up to the
red line, where the beats follow each other faster and run into one another as they do in the pipe of a real engine. Beats differ in
loudness and brightness by chance; that is evened out, or a loud one would be noticed every time it comes back."""
import os, struct, sys, wave
import numpy as np
from scipy.signal import butter, find_peaks, resample_poly, sosfiltfilt
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets', 'moto', 'bagger.voice')
SR, RATE = 44100, 32000
IDLE, PULL = (7.88, 10.40), [(2.30, 4.09), (5.27, 5.58), (6.55, 6.90)]          # seconds: even idling, and the throttle open
SPAN = ((.100, .175), (.050, .098))                       # seconds between two beats there
SECOND = .4375                                            # when the second cylinder fires (two turns of the crank = 1): the gap that makes the gallop
EDGES = [180, 420, 900, 2200, 5000]; rnd = np.random.default_rng(7)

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
def bands(x):
    rest = x; out = []
    for hi in EDGES: b = sosfiltfilt(butter(2, hi, fs=SR, output='sos'), rest); out.append(b); rest = rest - b
    return out + [rest]
def cutout(parts, at, before, after):                     # one beat in bands, the same strength in every band as the others
    n0, n1 = int(before * SR), int(after * SR); G = np.array([[b[p - n0:p + n1] for p in at] for b in parts]); e = np.sqrt((G ** 2).mean(2)); mid = np.exp(np.log(e).mean(1, keepdims=True)); return G * (mid / e)[..., None] ** .85
def setdown(out, at, grain, n0, gain, bend):              # add a beat to the track, a little higher or lower, at its exact place
    L = int(len(grain) / bend); i0 = int(np.floor(at - n0 / bend)); u = (np.arange(L) + i0 - (at - n0 / bend)) * bend; ok = (u >= 0) & (u < len(grain) - 1) & (np.arange(L) + i0 >= 0) & (np.arange(L) + i0 < len(out)); k = np.arange(L)[ok]; u = u[ok]; q = u.astype(int); r = u - q; out[i0 + k] += gain * (grain[q] * (1 - r) + grain[q + 1] * r)
def order(n, total):                                      # every beat in turn, never one of the last few again
    o = []
    while len(o) < total:
        free = [i for i in range(n) if i not in o[-max(2, n * 2 // 3):]]; nxt = (o[-1] + 1) % n if o else 0; o.append(nxt if nxt in free and rnd.random() < .55 else int(rnd.choice(free)))
    return o

def main(path):
    w = wave.open(path); assert w.getframerate() == SR and w.getsampwidth() == 2; x = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, w.getnchannels())[:, 0] / 32768.; x = sosfiltfilt(butter(2, 30, 'high', fs=SR, output='sos'), x); low = sosfiltfilt(butter(2, 220, fs=SR, output='sos'), x); parts = bands(x)
    slow = beats(low, *IDLE, SPAN[0]); fast = np.concatenate([beats(low, a, b, SPAN[1]) for a, b in PULL])
    slow, fast = settle(low, slow, 350), settle(low, fast, 350)
    for name, p in (('idle', slow), ('pull', fast)): d = np.diff(p) / SR; d = d[(d < .2)]; print('%s: %d beats, %.0f..%.0f ms apart (%.0f rpm)' % (name, len(p), d.min() * 1e3, d.max() * 1e3, 120 / np.median(d)))
    pieces = []
    # idle: whole turns as recorded, with everything that rattles between two beats
    gap = np.diff(slow) / SR; n0 = int(.022 * SR); G = cutout(parts, slow[:-1], .022, gap.max() + .030).sum(0); G = sosfiltfilt(butter(2, (3450, 3950), 'bandstop', fs=SR, output='sos'), G, axis=1)          # the recording chirps there now and then
    N = 84; o = order(len(G), N); beat = []; t = .30
    for i in o: beat.append(t); t += .55 * gap[i] + .45 * gap.mean() + rnd.normal(0, .0015)
    beat = np.array(beat); track = np.zeros(int((t + .5) * SR))
    for k, i in enumerate(o):
        g = G[i].copy(); last = (beat[k + 1] - beat[k] if k + 1 < N else .14); m = int(last * SR); f = int(.020 * SR); g[:n0] *= np.sin(np.linspace(0, np.pi / 2, n0)) ** 2; e = n0 + m; g[e - n0:e] *= np.cos(np.linspace(0, np.pi / 2, n0)) ** 2; g[e:] = 0; setdown(track, beat[k] * SR, g, n0, 1., 1.)
    pieces.append((track, beat))
    # the pulls: single beats, short ones, two for every two turns
    P = cutout(parts, fast, .008, .085); P -= .55 * sosfiltfilt(butter(2, (1280, 1580), 'bandpass', fs=SR, output='sos'), P, axis=2); mean = P.mean(1, keepdims=True); m0 = int(.008 * SR); tau = np.arange(P.shape[2]) / SR - .008; edge = np.clip((tau + .008) / .005, 0, 1); print('beats under the pull alike %.2f' % np.mean([np.corrcoef(a, b)[0, 1] for a, b in zip(P.sum(0), P.sum(0)[1:])]))
    for a, b, N in ((1150, 5900, 118), (5900, 1150, 104)):
        rpm = a * (b / a) ** (np.arange(N + 2) / (N + 1)); T = 120 / rpm; at = .25 + np.r_[0, np.cumsum(T[:-1])]; track = np.zeros(int((at[-1] + .4) * SR)); o = order(P.shape[1], 2 * (N + 2)); hi = np.log(rpm / 1150) / np.log(5900 / 1150)
        for k in range(N + 2):
            own = .55 - .30 * hi[k]; fade = np.exp(-np.maximum(tau - .010, 0) / (.030 - .013 * hi[k])) * edge * (1 - np.clip((tau - .060) / .024, 0, 1)); bend = 1 + .16 * hi[k]
            for c, (when, loud) in enumerate(((0., 1.), (SECOND, .80))):
                B = P[:, o[2 * k + c]] * own + mean[:, 0] * (1 - own) * 1.15; tilt = np.array([1 - .30 * hi[k], 1 + .45 * hi[k], 1.35 + .75 * hi[k], 1.30 + .50 * hi[k], 1 + .40 * hi[k], 1 + .30 * hi[k]]); setdown(track, (at[k] + when * T[k] + rnd.normal(0, .0005)) * SR, (B * tilt[:, None]).sum(0) * fade, m0, loud * (1 + rnd.normal(0, .02)), bend)
        pieces.append((track, at[:N + 1]))
    with open(OUT, 'wb') as f:
        f.write(b'VOI2' + struct.pack('<I', len(pieces)))
        for track, at in pieces:                          # the same loudness at every speed: the game makes it louder with the throttle
            e = np.sqrt(np.convolve(track ** 2, np.hanning(int(.32 * SR)) / np.hanning(int(.32 * SR)).sum(), 'same')) + 1e-4; y = resample_poly(track / e * .17, RATE, SR); s = (np.clip(y, -1, 1) * 32767).round().astype('<i2'); m = (at * RATE).astype('<f4'); print('piece: %.1f s, %d cycles, %.0f..%.0f rpm, peak %.2f, clipped %d' % (len(s) / RATE, len(m), 120 / np.diff(at).max(), 120 / np.diff(at).min(), abs(y).max(), (abs(y) > 1).sum())); f.write(struct.pack('<2I', len(s), len(m)) + m.tobytes() + s.tobytes())
    print(os.path.getsize(OUT), 'bytes')
if __name__ == '__main__': main(sys.argv[1])
