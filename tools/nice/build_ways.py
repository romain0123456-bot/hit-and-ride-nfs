#!/usr/bin/env python3
"""The fast roads of Nice, in three dimensions: voie Pierre Mathis from Magnan to the Paillon, its ramps and the Malraux tunnel.
   python3 tools/nice/build_ways.py <folder filled by download.py> assets/nice/voies.map
Writes VOIE, the number of ways, then for each: points, flags (1 open at the start, 2 open at the end, 4 ramp, 8 turning place), lanes, and x z y half-width tunnel for every point."""
import collections, json, math, os, struct, sys
import numpy as np, pyproj
DATA, OUT = sys.argv[1], sys.argv[2]
LAT0, LON0 = 43.6990, 7.2660; _s = math.sin(math.radians(LAT0)); _w = 1 - .00669438002290 * _s * _s
KX = math.radians(1) * 6378137.0 / math.sqrt(_w) * math.cos(math.radians(LAT0)); KZ = math.radians(1) * 6378137.0 * (1 - .00669438002290) / (_w * math.sqrt(_w))
_to = pyproj.Transformer.from_crs(2154, 4326, always_xy=True)
WEST = (7.2392 - LON0) * KX + 12                # where the map ends, a little before
STEP = 4.

class Way: pass
W = []
for f in json.load(open(os.path.join(DATA, 'troncon_de_route.json'))):
    p = f['properties']; names = ' '.join(str(p[k] or '') for k in ('nom_collaboratif_gauche', 'nom_voie_ban_gauche')).upper()
    if not ('MATHIS' in names or 'MALRA' in names or p['nature'] == 'Bretelle' or (p['nature'] == 'Route à 2 chaussées' and p['position_par_rapport_au_sol'] == '-1')) or p['etat_de_l_objet'] != 'En service': continue
    c = np.array(f['geometry']['coordinates'], float); lon, lat = _to.transform(c[:, 0], c[:, 1])
    q = np.c_[(lon - LON0) * KX, (lat - LAT0) * KZ, c[:, 2]]
    if q[:, 0].max() < WEST or q[:, 0].min() > 1400 or q[:, 1].max() > 1200 or q[:, 1].min() < -1300: continue
    if p['sens_de_circulation'] == 'Sens inverse': q = q[::-1]
    w = Way(); w.p = q; w.ramp = p['nature'] == 'Bretelle'; w.lanes = int(p['nombre_de_voies'] or 1); w.tun = int(p['position_par_rapport_au_sol'] or 0) < 0
    w.half = max(float(p['largeur_de_chaussee'] or 4) / 2, w.lanes * 1.65) + .35; W.append(w)
key = lambda q: (round(q[0] * 2), round(q[1] * 2))
# the map ends at Magnan: cut there
cut = []
for w in W:
    q = w.p
    if q[:, 0].min() < WEST:
        for i in range(len(q) - 1):
            a, b = q[i], q[i+1]
            if (a[0] < WEST) != (b[0] < WEST):
                m = a + (b - a) * (WEST - a[0]) / (b[0] - a[0]); w.p = np.vstack([q[:i+1], m]) if b[0] < WEST else np.vstack([m, q[i+1:]]); cut.append((w, 0 if b[0] >= WEST else -1)); break
        else: continue
    w.keep = True
W = [w for w in W if hasattr(w, 'keep')]
# pieces that follow one another become one way
def ends():
    at = collections.defaultdict(list)
    for i, w in enumerate(W): at[key(w.p[0])].append((i, 0)); at[key(w.p[-1])].append((i, 1))
    return at
def attrs(w): n = len(w.p); return np.c_[w.p, np.full(n, w.half), np.full(n, float(w.tun)), np.full(n, float(w.lanes))]
for w in W: w.a = attrs(w)
while True:
    at = ends(); done = True
    for k, l in at.items():
        fin = [i for i, e in l if e == 1]; deb = [i for i, e in l if e == 0]
        pairs = [(i, j) for i in fin for j in deb if i != j and W[i].ramp == W[j].ramp]
        if not pairs: continue
        def bend(ij):
            d = W[ij[0]].p[-1] - W[ij[0]].p[-2]; e = W[ij[1]].p[1] - W[ij[1]].p[0]; return abs(math.remainder(math.atan2(d[1], d[0]) - math.atan2(e[1], e[0]), 2 * math.pi))
        i, j = min(pairs, key=bend)
        if bend((i, j)) > .6: continue
        W[i].p = np.vstack([W[i].p, W[j].p[1:]]); W[i].a = np.vstack([W[i].a, W[j].a[1:]]); del W[j]; done = False; break
    if done: break
# even steps, the same number of them whatever the survey
for w in W:
    s = np.r_[0, np.cumsum(np.hypot(*np.diff(w.p[:, :2], axis=0).T))]; n = max(2, int(round(s[-1] / STEP)) + 1); t = np.linspace(0, s[-1], n)
    w.a = np.c_[[np.interp(t, s, w.a[:, k]) for k in range(6)]].T; w.len = s[-1]
# the two carriageways are joined at Magnan, where the map stops
west = sorted([w for w in W if not w.ramp and min(w.a[0, 0], w.a[-1, 0]) < WEST + 1], key=lambda w: w.a[0, 0] < w.a[-1, 0])
if len(west) == 2:
    a, b = west; p, q = a.a[-1], b.a[0]; d = a.a[-1, :2] - a.a[-4, :2]; d /= np.hypot(*d); m = (p[:2] + q[:2]) / 2; r = np.hypot(*(q[:2] - p[:2])) / 2; e = (p[:2] - q[:2]) / (2 * r)
    u = Way(); th = np.linspace(0, math.pi, max(8, int(math.pi * r / 3))); u.a = np.array([[*(m + e * r * math.cos(t) + d * r * math.sin(t)), p[2] + (q[2] - p[2]) * t / math.pi, 4.6, 0, 1] for t in th]); u.ramp = False; u.turn = True; u.len = math.pi * r; W.append(u); print('turning place, radius %.0f m' % r)
dem = np.load(os.path.join(DATA, 'dem_l93_2m.npy')); back = pyproj.Transformer.from_crs(4326, 2154, always_xy=True)
def ground(q): x, y = back.transform(q[0] / KX + LON0, q[1] / KZ + LAT0); return float(dem[int((y - 6293500) / 2), int((x - 1038500) / 2)])
def nearest(q, ways):
    best = (1e9, None)
    for v in ways:
        A, B = v.a[:-1], v.a[1:]; d = B[:, :2] - A[:, :2]; t = np.clip(((q[:2] - A[:, :2]) * d).sum(1) / np.maximum((d * d).sum(1), 1e-9), 0, 1); m = A + (B - A) * t[:, None]; r = np.hypot(*(m[:, :2] - q[:2]).T); i = int(r.argmin())
        if r[i] < best[0]: best = (r[i], m[i])
    return best
# the survey has a dip or two on the viaduct; the other carriageway knows better
for w in W:
    if w.ramp or hasattr(w, 'turn'): continue
    for q in w.a:
        r, m = nearest(q, [v for v in W if v is not w and not v.ramp and not hasattr(v, 'turn')])
        if m is not None and r < 16 and m[2] - ground(q) > 6: q[2] = max(q[2], m[2] - .2)
# one height for a place, and gentle slopes
for _ in range(60):
    node = collections.defaultdict(list)
    for w in W:
        for c in (2, 3): w.a[1:-1, c] = .5 * w.a[1:-1, c] + .25 * (w.a[:-2, c] + w.a[2:, c])
        node[key(w.a[0])].append((w, 0)); node[key(w.a[-1])].append((w, -1))
    for l in node.values():
        if len(l) < 2: continue
        h = np.mean([.5 * w.a[e, 2] + .5 * w.a[1 if e == 0 else -2, 2] for w, e in l])
        for w, e in l: w.a[e, 2] = h
# a ramp leaves the road at the height of the road
mains = [w for w in W if not w.ramp]
for w in W:
    if not w.ramp: continue
    off = np.zeros(len(w.a)); on = np.zeros(len(w.a), bool)
    for i, q in enumerate(w.a):
        r, m = nearest(q, mains)
        if m is not None and r < q[3] + m[3] + .4 and abs(m[2] - q[2]) < 2.5: off[i] = m[2] - q[2]; on[i] = True
    if on.any() and not on.all():
        idx = np.nonzero(on)[0]; d = np.array([np.abs(i - idx).min() for i in range(len(on))]); j = np.array([idx[np.abs(i - idx).argmin()] for i in range(len(on))]); w.a[:, 2] += off[j] * np.clip(1 - d * STEP / 60, 0, 1) ** 2
    elif on.any(): w.a[:, 2] += off
out = [b'VOIE', struct.pack('<I', len(W))]
def loose(w, e):                               # an end that no other fast road takes over
    r, m = nearest(w.a[e], [v for v in W if v is not w]); return not (m is not None and r < m[3] + .5 and abs(m[2] - w.a[e, 2]) < 1.5)
# a ramp that hangs in the air led to a street this map leaves out
W = [w for w in W if not (w.ramp and any(loose(w, e) and w.a[e, 2] - ground(w.a[e]) > 4 for e in (0, -1)))]
out[1] = struct.pack('<I', len(W))
for w in W:
    flags = (1 if loose(w, 0) else 0) | (2 if loose(w, -1) else 0) | (4 if w.ramp else 0) | (8 if hasattr(w, 'turn') else 0)
    g = np.abs(np.diff(w.a[:, 2])) / np.maximum(.5, np.hypot(*np.diff(w.a[:, :2], axis=0).T))
    print(f"{'ramp' if w.ramp else 'road'} {w.len:5.0f} m  ({w.a[0,0]:.0f},{w.a[0,1]:.0f},{w.a[0,2]:.1f}) -> ({w.a[-1,0]:.0f},{w.a[-1,1]:.0f},{w.a[-1,2]:.1f})  half {w.a[:,3].min():.1f}-{w.a[:,3].max():.1f}  slope {g.max()*100:.0f} % at {w.a[g.argmax(), 0]:.0f},{w.a[g.argmax(), 1]:.0f}  flags {flags}")
    out.append(struct.pack('<III', len(w.a), flags, int(np.median(w.a[:, 5])))); out.append(w.a[:, [0, 1, 2, 3, 4]].astype('<f4').tobytes())
open(OUT, 'wb').write(b''.join(out)); print(OUT, sum(map(len, out)), 'bytes')
