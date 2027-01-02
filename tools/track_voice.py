#!/usr/bin/env python3
"""Turns recordings of real motorcycles into the voices of five bikes, in the format src/engine.cpp plays (see engine_voice.py for the idea).

  python3 -I tools/track_voice.py folder [name ...]      reads the recordings there, writes assets/moto/<name>.voice

Unlike the two V-twins with a tool of their own, these engines were recorded over nearly all the speeds the game needs, so nothing is set
again: whole stretches stay as they were. For every stretch the tool follows the engine speed through the harmonics (BOOK says roughly where to
look), marks the same moment of every working cycle by comparing it with the cycles before, shifts the marks of all stretches to the same place in
the cycle, and evens out loudness and brightness, so that two cycles of the same speed can follow each other whichever stretch they come from.
Stretches with the throttle open and shut are kept apart: the game picks by the throttle."""
import glob, os, struct, subprocess, sys
import numpy as np
from scipy.signal import butter, fftconvolve, resample_poly, sosfiltfilt, stft
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets', 'moto')
SR, RATE = 44100, 32000
ANY, OPEN, SHUT = 0, 1, 2          # throttle
MT09 = [(8.2, 9.72, OPEN, {8.2: 9600, 9.6: 11000, 9.72: 11000}), (9.9, 11.5, OPEN, {9.9: 9100, 11.5: 9500})]          # it rides past: the speeds heard, not the real ones
PULL = [(142.8, 144.65, OPEN, {142.8: 2300, 143.35: 2160, 144.6: 2710}), (156.9, 158.75, OPEN, {156.9: 3200, 157.1: 3310, 157.8: 2520, 158.5: 2640})]
CALM = {'triple': .9}          # how much less hiss (1 = 8.7 dB above 2500 Hz): it was recorded from beside the track
# name: cylinders, then (freesound number, how much faster it is played, [(from, to, throttle, {second: revs a minute there, roughly})])
BOOK = {
    'triple': (3, [(584586, 1.35, [(1.0, 4.5, ANY, {1: 1040, 2: 890, 4.5: 870}), (4.9, 10.4, ANY, {4.9: 1500, 5.2: 1500, 6: 1300, 8: 1260, 10: 1400, 10.4: 1560}), (15, 18.5, OPEN, {15: 1000, 16.5: 1100, 18: 1600, 18.5: 1750}),
                                   (11.86, 12.35, SHUT, {11.86: 3900, 12: 3300, 12.35: 2200}), (19.6, 20.5, SHUT, {19.6: 5900, 20: 4200, 20.5: 2200})]),
                   (584586, 1.0, [(4.9, 10.4, ANY, {4.9: 1500, 5.2: 1500, 6: 1300, 8: 1260, 10: 1400, 10.4: 1560})]), (584586, 2.1, [(4.9, 10.4, ANY, {4.9: 1500, 5.2: 1500, 6: 1300, 8: 1260, 10: 1400, 10.4: 1560}), (16.5, 18.5, OPEN, {16.5: 1100, 18: 1600, 18.5: 1750})]),          # too few cycles between 2200 and 8800: the same engine again, faster and slower
                   (429491, .5, MT09), (429491, .64, MT09), (429491, .8, MT09), (429491, 1.0, MT09)]),
    'four': (4, [(734195, 1.0, [(25, 36, ANY, {25: 1440, 36: 1440}), (81.5, 84, OPEN, {81.5: 1500, 84: 2880}), (92.6, 95.4, OPEN, {92.6: 1680, 95.4: 3150}), (97.2, 99.4, OPEN, {97.2: 3200, 99.4: 4900}), (121.6, 125.1, OPEN, {121.6: 2550, 125.1: 4900}), (118, 120, SHUT, {118: 2250, 120: 1740})]),
                 (428191, 1.0, [(2.5, 5.7, OPEN, {2.5: 4450, 3: 5100, 4: 5400, 4.5: 5550, 5: 6900, 5.7: 8900}), (5.85, 6.15, OPEN, {5.85: 8600, 6: 9100, 6.15: 9000}), (6.27, 9.28, OPEN, {6.27: 8700, 6.4: 8700, 6.9: 10500, 7.5: 10800, 8.15: 14100, 8.6: 12000, 9.28: 11000}), (9.42, 11.5, OPEN, {9.42: 10700, 10.2: 12700, 10.9: 11600, 11.5: 12100}),
                                (12.4, 16.4, OPEN, {12.4: 13900, 13.6: 11600, 15.2: 10600, 16.4: 12600}), (26.9, 28.3, SHUT, {26.9: 11500, 27: 10200, 27.5: 6000, 28: 3600, 28.3: 2400})]),
                 (428191, 1.28, [(2.6, 4.6, OPEN, {2.6: 4500, 3: 5100, 4: 5400, 4.5: 5550, 4.6: 5700})]), (428191, .78, [(6.27, 7.7, OPEN, {6.27: 8700, 6.4: 8700, 6.9: 10500, 7.5: 10800, 7.7: 11100})])]),
    'cruiser': (1, [(424142, 1.0, [(89, 101, ANY, {89: 822, 101: 830}), (131, 142, ANY, {131: 840, 142: 828}), (142.8, 144.65, OPEN, {142.8: 2300, 143.35: 2160, 144.6: 2710}), (149.7, 151.1, OPEN, {149.7: 1200, 150.2: 1650, 150.5: 2150, 151.1: 2760}), (156.9, 158.75, OPEN, {156.9: 3200, 157.1: 3310, 157.8: 2520, 158.5: 2640}),
                                   (104.5, 105.2, ANY, {104.53: 5110, 105.1: 3200, 105.2: 2900}), (106.46, 107, ANY, {106.48: 5050, 107: 3150}), (117.05, 117.6, ANY, {117.05: 5050, 117.6: 3200}), (315.5, 316.15, ANY, {315.5: 5760, 316.15: 3600})]),
                    (424142, .78, PULL), (424142, 1.28, PULL), (424142, 1.6, PULL[1:])]),
    'scrambler': (1, [(881965, .9, [(103, 113.2, ANY, {103: 1590, 113: 1580}), (113.9, 116.1, OPEN, {114: 3600, 114.7: 3600, 114.9: 3100, 116.1: 5400}), (34, 36.8, OPEN, {34: 3650, 34.4: 3270, 34.85: 3850, 35.3: 3070, 36: 4000, 36.85: 5680}), (37.3, 38.7, OPEN, {37.3: 4300, 38.75: 6050}),
                                    (39.2, 43.9, OPEN, {39.2: 4800, 41: 5700, 43.9: 6420}), (44.4, 46.6, OPEN, {44.4: 5500, 46.6: 6500}), (55, 59.8, OPEN, {55: 6800, 58: 6880, 59.5: 7150, 59.8: 7100}), (365.1, 367, SHUT, {365.1: 7000, 367: 5300}), (367.7, 370.8, SHUT, {367.7: 7200, 370.8: 3550})])]),
    'single': (1, [(361407, 1.0, [(8, 16, ANY, {8: 2300, 16: 2130}), (40.6, 44, ANY, {40.6: 1520, 44: 1520}), (45.8, 48.5, ANY, {45.8: 1510, 48.5: 1510}), (53.6, 56.4, ANY, {53.6: 1510, 56.4: 1510}), (16.9, 18.8, OPEN, {16.9: 2950, 17.5: 3320, 17.9: 3150, 18.4: 4150, 18.85: 5540}), (19.4, 20.7, OPEN, {19.4: 3930, 20.7: 6100}),
                                  (21.2, 23, OPEN, {21.2: 4620, 23: 5980}), (25.4, 28.4, OPEN, {25.4: 3200, 27: 3700, 27.7: 4700, 28.4: 6350}), (29, 33.4, SHUT, {29: 4200, 30: 3900, 33.4: 3100}), (51.9, 52.8, SHUT, {51.9: 6200, 52.8: 2900})]),
                   (361407, 1.17, [(19.4, 20.7, OPEN, {19.4: 3930, 20.7: 6100}), (21.2, 23, OPEN, {21.2: 4620, 23: 5980})])]),
}

def read(folder, number, until):
    f = glob.glob(os.path.join(folder, '%d__*' % number)); assert f, 'freesound %d is missing in %s' % (number, folder)
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-t', str(until), '-i', os.path.abspath(f[0]), '-map', '0:a:0', '-af', 'pan=mono|c0=c0', '-ar', str(SR), '-f', 'f32le', '-'], check=True, stdout=subprocess.PIPE).stdout
    return sosfiltfilt(butter(2, 30, 'high', fs=SR, output='sos'), np.frombuffer(raw, '<f4').astype(float))
def follow(x, a, b, cyl, hints):                           # engine speed every 5 ms: the brightest comb of harmonics near the line through the hints
    hr = np.array(list(hints.values()), float); n = 8192 if hr.max() < 2500 or cyl == 1 and b - a > 1 else 4096; top = max(1500, 3.2 * hr.max() / 120 * cyl); hop = int(.005 * SR); i0 = max(0, int(a * SR) - n)
    f, t, Z = stft(x[i0:int(b * SR) + n], SR, nperseg=n, noverlap=n - hop, nfft=4 * n); M = np.log10(np.abs(Z) + 1e-6); t = t + i0 / SR; k = (t >= a) & (t <= b); M = M[:, k]; t = t[k]; M = M - np.median(M[(f > 30) & (f < top)], 0)
    line = np.exp(np.interp(t, list(hints), np.log(hr))); q = np.exp(np.linspace(-.14, .14, 113)); S = np.zeros((len(t), len(q)))
    for i in range(len(t)):
        for h in range(1, 13):
            g = h * line[i] * q / 120 * cyl; ok = g < top; j = g[ok] / f[1]; z = j.astype(int); S[i, ok] += (M[z, i] * (1 - j + z) + M[z + 1, i] * (j - z)) / h ** .3
            g = g * (h - .5) / h; ok = (g < top) & (g > 35); S[i, ok] -= .5 * M[(g[ok] / f[1]).astype(int), i] / h ** .3
    C = S[0].copy(); back = []; off = np.arange(-4, 5)
    for i in range(1, len(t)):
        P = np.full((9, len(q)), -1e9)
        for u, o in enumerate(off): P[u, max(o, 0):len(q) + min(o, 0)] = C[max(-o, 0):len(q) - max(o, 0)] - .05 * abs(o)
        w = P.argmax(0); back.append(np.arange(len(q)) - off[w]); C = P.max(0) + S[i]
    p = [int(C.argmax())]
    for w in back[::-1]: p.append(int(w[p[-1]]))
    return t, line * q[np.array(p[::-1])]
def marks(low, t, r, cyl):                                 # cycle after cycle: where the wave looks most like the last two
    T = lambda u: 120 / np.interp(u, t, r); at = [t[0] + T(t[0])]; fit = []
    while at[-1] + 2.2 * T(at[-1]) < t[-1]:
        p = at[-1]; g = T(p + .5 * T(p)); k = np.arange(-int(.5 * g * SR), int(.5 * g * SR)); w = low[int(p * SR) + k]
        if len(at) > 1: w = w + .6 * low[int(at[-2] * SR) + k]
        far = .22 / cyl * g * SR; D = np.arange(-int(far), int(far) + 1); c = int((p + g) * SR); W = np.array([low[c + d + k] for d in D]); s = W @ w / np.sqrt((W ** 2).sum(1) * (w @ w) + 1e-12); i = int((s - .15 * (D / far) ** 2).argmax()); fit.append(s[i]); at.append((c + D[i]) / SR)
    return np.array(at), np.r_[fit, fit[-1]]
def shape(low, at, P=96):                                  # one cycle each, P points
    L = np.diff(at); L = np.r_[L, L[-1]]; u = np.arange(P) / P - .5; v = (at[:, None] + u * L[:, None]) * SR; i = v.astype(int); W = low[i] * (1 - v + i) + low[i + 1] * (v - i); return W / (np.linalg.norm(W, axis=1, keepdims=True) + 1e-9), L

def main(folder, name):
    cyl, book = BOOK[name]; rows = []
    for number, faster, parts in book:
        x = read(folder, number, max(q[1] for q in parts) + 1); low = sosfiltfilt(butter(2, 900, fs=SR, output='sos'), x)
        for a, b, gas, hints in parts:
            t, r = follow(x, a, b, cyl, hints); at, fit = marks(low, t, r, cyl); gap = np.diff(at); odd = np.r_[False, abs(np.diff(np.log(gap))) > .13, False] | (fit < (.3 if cyl == 3 else .45)); cut = np.r_[-1, np.flatnonzero(odd), len(at)]
            for i, j in zip(cut[:-1], cut[1:]):            # a cycle that fits nowhere ends the stretch
                if j - i - 1 >= (12 if gap.mean() < .012 else 6): rows.append(dict(x=x, low=low, at=at[i + 1:j], gas=gas, speed=faster, number=number))
    # the same place in the cycle everywhere: shift each stretch to where it looks most like those already placed at about the same speed
    rows.sort(key=lambda q: -len(q['at'])); pw, pl = np.zeros((0, 96)), np.zeros(0)
    for q in rows:
        W, L = shape(q['low'], q['at']); L = np.log(L / q['speed']); few = slice(None, None, max(1, len(L) // 25)); near = (abs(L[few][:, None] - pl[None]) < .12).astype(float); some = near.sum(1) > 0; best = (0, 0.)
        if some.any():                                     # the mean of the placed cycles at each of these speeds, against this cycle turned by s points
            R = near[some] @ pw / near[some].sum(1, keepdims=True); v = [(np.roll(W[few][some], -s, 1) * R).sum(1).mean() for s in range(96)]; s = int(np.argmax(v)); best = (s, v[s])
        step = np.diff(q['at']); q['at'] = (q['at'] + best[0] / 96 * np.r_[step, step[-1]])[:-1]; W, L = shape(q['low'], q['at']); pw = np.r_[pw, W]; pl = np.r_[pl, np.log(L / q['speed'])]; q['same'] = best[1]
    # brightness: the share of each band, for every cycle near one smooth curve over the speeds, a little lower or higher with the throttle shut. Otherwise one hears which stretch is playing
    split = lambda y, f: sosfiltfilt(butter(2, f, fs=SR, output='sos'), y); E = []; V = []; curve = lambda v, gas: np.c_[np.ones(len(v)), v, v ** 2, np.full(len(v), float(gas == SHUT))]
    for q in rows:
        at = q['at']; i0 = q['i0'] = max(int((at[0] - .3) * SR), 0); y = q['x'][i0:int((at[-1] + .4) * SR)]; low = [split(y, f) for f in (300, 900, 2500)]; q['band'] = np.diff(np.array([0 * y] + low + [y]), axis=0)
        L = np.diff(at); L = q['L'] = np.r_[L, L[-1]]; e = np.array([[np.log(np.sqrt((z[int((p - l / 2) * SR) - i0:int((p + 1.5 * l) * SR) - i0] ** 2).mean()) + 1e-6) for z in q['band']] for p, l in zip(at, L)]); q['share'] = e - np.log(np.sqrt(np.exp(2 * e).sum(1, keepdims=True))); E.append(q['share']); V.append(curve(np.log(L / q['speed'] * 40), q['gas']))
    fit = np.linalg.lstsq(np.concatenate(V), np.concatenate(E), rcond=None)[0]; body = []
    for q, v in zip(rows, V):
        at, L = q['at'], q['L']; g = np.clip(.85 * (v @ fit - q['share']), -1.8, 1.8) - [0, 0, 0, CALM.get(name, 0)]; s = (np.arange(q['band'].shape[1]) + q['i0']) / SR
        y = sum(z * np.exp(np.interp(s, at, np.convolve(np.pad(g[:, i], 2, 'edge'), np.ones(5) / 5, 'valid'))) for i, z in enumerate(q['band'])); n = int(np.clip(L.mean() * 2.5, .03, .32) * SR) | 1; h = np.hanning(n); loud = np.sqrt(np.maximum(fftconvolve(y ** 2, h / h.sum(), 'same'), 0)); y = y / (loud + .05 * np.median(loud)) * .157
        up = q['speed'] * SR; y = resample_poly(y, RATE * 20, int(round(up * 20))) if up != RATE else y; m = (at - q['i0'] / SR) / q['speed'] * RATE; end = int(m[-1] + 3 * (m[-1] - m[-2])); body.append((q, np.clip(y[:end], -1, 1), m.astype('<f4')))
    with open(os.path.join(OUT, name + '.voice'), 'wb') as f:
        f.write(b'VOI3' + struct.pack('<I', len(body)))
        for q, y, m in body:
            f.write(struct.pack('<III', len(y), len(m), q['gas']) + m.tobytes() + (y * 32767).round().astype('<i2').tobytes()); r = 120 * RATE / np.diff(m); print('%s: %d at %.1f s, %d cycles, %.0f..%.0f rpm, throttle %s, alike %.2f, clipped %d' % (name, q['number'], q['at'][0], len(m), r.min(), r.max(), 'any open shut'.split()[q['gas']], q['same'], (abs(y) >= 1).sum()))
    print('%s: %.1f s, %d cycles' % (name, sum(len(y) for _, y, _ in body) / RATE, sum(len(m) for _, _, m in body)))
for n in sys.argv[2:] or BOOK: main(sys.argv[1], n)
