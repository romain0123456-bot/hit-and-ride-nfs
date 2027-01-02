#!/usr/bin/env python3
"""Turns recordings of real bangs into the detonations of the seven exhausts.

  python3 -I tools/bang_voice.py folder      reads folder/<Freesound number>.wav, writes assets/moto/bangs.pcm

The recordings are all CC0 and come from the Freesound Dataset 50k (https://zenodo.org/records/4060432); CREDITS.md lists them.
A backfire seen in a recording is a sharp edge, half of it over after 10 to 25 ms, with as much power between 3 and 8 kHz as below 1 kHz.
Microphones flatten that edge, so its first moments are raised again. Every exhaust gets four bangs: a crack on top, a body under it,
each at its own speed. Behind them come the small pops of a real silencer, for the crackle with the throttle shut."""
import os, struct, sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, resample_poly, sosfiltfilt
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets', 'moto', 'bangs.pcm')
SR = 48000
# name: recording, where the bang starts (s), how much of it (s), what lies below this is left out (Hz)
CUT = {'rally': (385935, .208, .20, 60), 'revolver1': (346905, .51, .42, 90), 'revolver2': (346905, 2.40, .42, 90), 'shotgun': (431825, .535, .45, 45),
       'pistol1': (231247, .155, .45, 80), 'pistol2': (231247, 1.44, .45, 80), 'powder': (34708, 4.11, .45, 45), 'meaty': (396316, 0, .45, 35), 'nine': (427592, .118, .40, 90),
       'pop1': (410132, 3.238, .07, 330), 'pop2': (410132, 5.178, .055, 330), 'pop3': (410132, 5.24, .07, 330), 'pop4': (410132, 5.535, .07, 330), 'pop5': (410132, 5.645, .07, 330)}
# in the order of src/exhaust.h: cracks, their speed; body, its speed and share; how long the edge lasts (s), how long the bang (s), share of the tail
KIT = [(('revolver1', 'rally', 'revolver2', 'nine'), 1.02, 'rally', .95, .55, .023, .26, .22),          # howler
       (('pop2', 'revolver1', 'pop1', 'revolver2'), 1.38, 'rally', 1.55, .35, .014, .17, .14),          # blade: dry and high
       (('shotgun', 'powder', 'meaty', 'shotgun'), .86, 'meaty', .62, .85, .034, .42, .30),             # cannon
       (('pistol1', 'rally', 'pistol2', 'shotgun'), .92, 'rally', .78, .65, .026, .32, .26),            # desert
       (('pop3', 'pistol1', 'pop1', 'pistol2'), 1.10, 'rally', 1.22, .50, .017, .20, .16),              # single
       (('nine', 'revolver2', 'pop2', 'revolver1'), 1.20, 'shotgun', 1.15, .55, .018, .19, .18),        # midnight: dry, for a burst of four
       (('powder', 'shotgun', 'meaty', 'powder'), .70, 'meaty', .50, 1.0, .042, .50, .34)]              # thunder
def cut(folder):
    got, files = {}, {}
    for name, (number, at, long, low) in CUT.items():
        if number not in files:
            sr, x = wavfile.read(os.path.join(folder, '%d.wav' % number)); x = x.astype(float) / 32768; files[number] = resample_poly(x if x.ndim == 1 else x.mean(1), 160, 147); assert sr == 44100
        x = sosfiltfilt(butter(3, low, 'hp', fs=SR, output='sos'), files[number]); x = x[int(at * SR):int((at + long + .03) * SR)]
        i = int(np.argmax(abs(x) > .22 * abs(x).max())); x = x[max(0, i - 24):][:int(long * SR)].copy(); x[:12] *= np.linspace(0, 1, 12); n = min(len(x), 900); x[-n:] *= np.linspace(1, 0, n) ** 2
        got[name] = x / abs(x).max()
    return got
def speed(x, r): return np.interp(np.arange(0, len(x) - 1, r), np.arange(len(x)), x)
def shape(x, edge, long, tail):
    t = np.arange(int(long * SR)) / SR; y = np.zeros(len(t)); y[:min(len(x), len(t))] = x[:len(t)]
    y *= ((1 - tail) * np.exp(-t / edge) + tail * np.exp(-t / (long * .33))) * np.minimum(1, (long - t) / (.2 * long)); return y / abs(y).max()
def main(folder):
    c, out = cut(folder), []
    for cracks, r, body, br, share, edge, long, tail in KIT:
        for k, name in enumerate(cracks):
            a = shape(speed(c[name], r), edge, long, tail); b = shape(speed(c[body], br * (1 + .05 * (k - 1.5))), edge * 1.7, long, tail)
            high = sosfiltfilt(butter(2, 1800, 'hp', fs=SR, output='sos'), a)          # the crack, a little sharper than the microphone heard it
            y = a + .55 * high + share * b; y = np.tanh(1.7 * y / abs(y).max()); out.append(y / abs(y).max())
    small = len(out)
    for name in ('pop1', 'pop2', 'pop3', 'pop4', 'pop5'): out.append(shape(speed(c[name], 1), .012, .07, .2))
    with open(OUT, 'wb') as f:
        f.write(b'BNG1' + struct.pack('<II', len(out), small))
        for y in out: f.write(struct.pack('<I', len(y)) + (y * 32000).round().astype('<i2').tobytes())
    print(len(out), 'bangs,', os.path.getsize(OUT), 'bytes'); return out
if __name__ == '__main__': main(sys.argv[1])
