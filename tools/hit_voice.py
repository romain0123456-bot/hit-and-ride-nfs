#!/usr/bin/env python3
"""Turns recordings of real knocks and crashes into the sounds of the bike hitting things.

  python3 -I tools/hit_voice.py folder      reads folder/<Freesound number>.wav, writes assets/moto/hits.pcm

The recordings are all CC0 and come from the Freesound Dataset 50k (https://zenodo.org/records/4060432); CREDITS.md lists them.
A blow is built from what one would hear: the body of the thing that is hit, the plastic and metal of the bike on top of it,
and for a hard one the bits that fly. Every kind has several, so that two in a row do not sound the same."""
import os, struct, sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, resample_poly, sosfiltfilt
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets', 'moto', 'hits.pcm')
SR = 48000
# name: recording, where to start looking (s), how much to take (s), what lies below this is left out (Hz)
CUT = {
    # a concrete wall struck by hand (newagesoup)
    'slam': (369109, 0, .70, 45), 'thump': (369073, 0, .70, 45), 'boom': (369075, 0, .90, 45), 'flat': (369114, 0, .50, 55), 'knock': (369085, 0, .60, 70),
    # plastic cracking, and metal pipes (newagesoup)
    'crack': (369092, 0, .55, 150), 'crackmed': (369106, 0, .70, 150), 'plastic': (369107, 0, .60, 120),
    'pipe': (369094, 0, 1.25, 110), 'rattle': (369135, 0, .95, 90), 'pipelow': (369081, 0, .80, 50),
    # sheet metal
    'bang': (414848, 0, .80, 70), 'disc': (340583, 3.90, .70, 150), 'disc2': (340583, 2.90, .60, 150), 'door': (406197, .25, .85, 60),
    # wood
    'plank': (349268, .28, .50, 90), 'planks': (349267, .45, .80, 90), 'chop': (386223, 0, .55, 120), 'branch': (109359, 1.00, .70, 100),
    # two real cars crashing (PauliusI), another crash, glass under a boot
    'ext': (346299, 3.55, 1.50, 40), 'debris': (346299, 3.80, 1.10, 250), 'int': (346300, 3.55, 1.30, 40), 'crash': (420356, 0, 1.30, 60), 'glass': (208696, 2.50, .90, 900),
    # a body falling, a bicycle thrown down
    'body1': (346694, .42, .65, 40), 'body2': (346692, .45, .55, 40), 'body3': (346695, .60, .55, 40), 'wreck': (78483, .22, 1.40, 70), 'drop': (187136, .33, .62, 80),
    # a steel disc dragged over concrete
    'graze1': (340512, .22, .42, 300), 'graze2': (340510, .22, .45, 300)}
# kind (the order of src/hits.h): how loud it is against the others, and for each of its sounds the layers (name, level, delay in s, speed)
KINDS = [
    ('graze', .50, [[('graze1', .8, 0, .82), ('knock', .5, 0, 1.1)], [('graze2', .8, 0, .76), ('plastic', .35, 0, .9)]]),
    ('wall soft', .62, [[('flat', 1, 0, 1.0), ('plastic', .45, .004, .95)], [('thump', 1, 0, 1.05), ('crack', .35, .006, .85)], [('knock', 1, 0, .9), ('flat', .7, 0, .9), ('plastic', .3, .01, 1.1)]]),
    ('wall hard', 1.0, [[('slam', 1, 0, .88), ('crackmed', .75, .004, .82), ('debris', .35, .05, 1.0)], [('boom', 1, 0, .95), ('crack', .8, .003, .78), ('debris', .3, .07, .9), ('plastic', .4, .11, .8)],
                        [('thump', 1, 0, .85), ('crackmed', .8, .005, .72), ('bang', .35, .012, .8), ('glass', .15, .06, 1.0)]]),
    ('metal soft', .60, [[('rattle', 1, 0, 1.05), ('plastic', .3, .004, 1.0)], [('disc2', .9, 0, .72), ('pipelow', .7, 0, 1.1)], [('pipe', .55, 0, 1.18), ('flat', .8, 0, 1.0)]]),
    ('metal hard', .95, [[('pipe', .6, 0, .84), ('slam', .9, 0, .9), ('crackmed', .7, .005, .8), ('bang', .3, .01, .9)], [('bang', 1, 0, .85), ('rattle', .8, .02, .8), ('boom', .6, 0, 1.0)],
                         [('disc', .8, 0, .66), ('door', .8, .004, 1.05), ('thump', .8, 0, .8), ('crack', .5, .008, .8)]]),
    ('wood soft', .58, [[('plank', 1, 0, .85), ('flat', .5, 0, 1.0)], [('planks', 1, 0, .9), ('knock', .4, 0, 1.0)], [('chop', .7, 0, .62), ('thump', .6, 0, 1.15)]]),
    ('wood hard', .92, [[('plank', 1, 0, .68), ('slam', .8, 0, 1.0), ('branch', .6, .015, .85), ('crack', .5, .004, .8)], [('planks', 1, 0, .72), ('thump', .8, 0, .85), ('chop', .6, .006, .55)],
                        [('branch', .9, 0, .72), ('boom', .8, 0, 1.0), ('planks', .6, .09, .9), ('plastic', .5, .005, .85)]]),
    ('car soft', .70, [[('door', 1, 0, 1.15), ('plastic', .5, 0, 1.0)], [('int', .9, 0, 1.15), ('crack', .45, .004, .9)], [('bang', .6, 0, .75), ('door', .8, 0, .95), ('flat', .6, 0, 1.0)]]),
    ('car hard', 1.0, [[('ext', 1, 0, 1.0), ('crackmed', .35, .005, .8)], [('crash', 1, 0, .9), ('int', .8, 0, 1.0), ('slam', .5, 0, .85)], [('int', 1, 0, .9), ('ext', .7, .004, 1.12), ('glass', .45, .07, .95), ('door', .4, .01, .85)]]),
    ('bump', .50, [[('plastic', 1, 0, 1.0), ('flat', .45, 0, 1.3)], [('crack', .8, 0, 1.08), ('knock', .6, 0, 1.25)], [('plank', .4, 0, 1.3), ('plastic', .9, 0, .85)]]),
    ('fall', .85, [[('body1', 1, 0, 1.0), ('wreck', .7, .03, .9), ('crack', .35, .02, .75)], [('body2', 1, 0, .92), ('bang', .4, .05, .9), ('wreck', .5, .22, 1.05), ('plastic', .45, .02, .8)],
                   [('body3', 1, 0, .9), ('drop', .6, .01, .85), ('rattle', .25, .16, .9), ('crackmed', .4, .03, .7)]])]
def recordings(folder):
    got, files = {}, {}
    for name, (number, at, long, low) in CUT.items():
        if number not in files:
            sr, x = wavfile.read(os.path.join(folder, '%d.wav' % number))
            x = x.astype(float) / {np.int16: 32768, np.int32: 2147483648}.get(x.dtype.type, 1)
            if x.ndim > 1: x = x.mean(1)
            files[number] = resample_poly(x, SR, sr) if sr != SR else x
        x = sosfiltfilt(butter(3, low, 'hp', fs=SR, output='sos'), files[number])[int(at * SR):int((at + long + .6) * SR)]
        i = int(np.argmax(abs(x) > .12 * abs(x).max())); x = x[max(0, i - 48):][:int(long * SR)].copy()          # from the first moment of the blow
        x[:24] *= np.linspace(0, 1, 24); n = min(len(x) // 3, int(.22 * SR)); x[-n:] *= np.linspace(1, 0, n) ** 2
        got[name] = x / abs(x).max()
    return got
def speed(x, r): return np.interp(np.arange(0, len(x) - 1, r), np.arange(len(x)), x)
def loudness(y):          # the loudest twentieth of a second
    n = int(.05 * SR); p = np.convolve(y * y, np.ones(n) / n, 'same'); return np.sqrt(p.max())
def build(c, layers):
    parts = [(speed(c[name], r) * level, int(delay * SR)) for name, level, delay, r in layers]
    y = np.zeros(max(len(p) + d for p, d in parts))
    for p, d in parts: y[d:d + len(p)] += p
    # the concrete and the bodies are nearly all below 300 Hz, which a laptop hardly plays: more of the middle, then rounded off
    y += .8 * sosfiltfilt(butter(2, [500, 4500], 'bp', fs=SR, output='sos'), y)
    for drive in (1.6, 2.2, 3.0, 4.2, 6.0):          # until every sound of a kind is about as loud as the others
        z = np.tanh(drive * y / abs(y).max()); z /= abs(z).max()
        if loudness(z) > .30: break
    n = min(len(z), int(.12 * SR)); z[-n:] *= np.linspace(1, 0, n) ** 2; return z
def loop(folder):          # the bike sliding on its side: a steady stretch, its end folded into its beginning
    sr, x = wavfile.read(os.path.join(folder, '340608.wav')); x = x.astype(float) / {np.int16: 32768, np.int32: 2147483648}.get(x.dtype.type, 1)
    if x.ndim > 1: x = x.mean(1)
    if sr != SR: x = resample_poly(x, SR, sr)
    x = sosfiltfilt(butter(3, 90, 'hp', fs=SR, output='sos'), x)[int(1.15 * SR):int(2.35 * SR)]
    n = int(.2 * SR); u = np.linspace(0, np.pi / 2, n); body = x[:-n].copy(); body[:n] = x[:n] * np.sin(u) + x[-n:] * np.cos(u)
    return body / abs(body).max()
def main(folder):
    c, out = recordings(folder), []
    for name, level, variants in KINDS: out.append([build(c, v) * level for v in variants])
    out.append([loop(folder) * .8])          # the last kind: the slide
    with open(OUT, 'wb') as f:
        f.write(b'HIT1' + struct.pack('<I', len(out)))
        for kind in out:
            f.write(struct.pack('<I', len(kind)))
            for y in kind: f.write(struct.pack('<I', len(y)) + (y * 32000).round().astype('<i2').tobytes())
    print(sum(len(k) for k in out), 'sounds,', os.path.getsize(OUT), 'bytes'); return out
if __name__ == '__main__': main(sys.argv[1])
