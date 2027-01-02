#!/usr/bin/env python3
"""Turns Romain's supermoto (made with Meshy, one single lump of 2.4 million triangles with pictures) into what the game needs:
body, steering, front wheel, rear wheel, in metres, front along +z, light enough to ride with.

  python3 -I tools/cut_supermoto.py Meshy_AI_Midnight_Supermoto_20261229_texture.glb      writes assets/moto/supermoto-0..3.geo, .txt and three pictures

The result is part of the repository, so this only runs again when the model changes. Nothing here is a separate piece, so the cuts
are made by place: the wheels are what lies inside the tyres' own outline, the steering is what lies ahead of the fork's rear edge."""
import ctypes, glob, io, os, subprocess, sys, tempfile
import numpy as np
from PIL import Image
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from cut_bikes import VTX, PAINT, RED, WHITE, accessor, blob, glb, pack, write
OUT = os.path.join(HERE, '..', 'assets', 'moto'); NAME = 'supermoto'
S, WIDE = 1.06, .90                                       # metres per unit; the model's bars and tyres are a little wide for a supermoto
AXLE = ((-.66429, -.30400), (.66377, -.30250)); R = .2905  # the file's own units: front is -x, up is y
HEAD, DIR = np.array([-.293, .391]), np.array([.44, .898])  # a point on the fork and its direction, upwards
KEEP = (.0007, .0007, .0011, .0011)                       # metres a surface may be away from the original: body, steering, wheels

def library():                                            # the simplifier the game uses itself
    so = os.path.join(tempfile.mkdtemp(), 'mo.so'); subprocess.run(['clang++', '-O2', '-shared', '-fPIC', '-o', so] + sorted(glob.glob(os.path.join(HERE, '..', 'third_party', '*.cpp'))), check=True); return ctypes.CDLL(so)
def thin(lib, v, err):                                    # v = three corners per triangle
    u, i = np.unique(v.view('V48').ravel(), return_inverse=True); u = np.frombuffer(u.tobytes(), VTX); i = i.ravel().astype('<u4'); pos = np.ascontiguousarray(u['p']); at = np.ascontiguousarray(np.c_[u['n'], u['uv']]).astype('<f4'); w = np.array([.0008] * 3 + [.02] * 2, '<f4'); o = np.zeros_like(i); p = lambda a: a.ctypes.data_as(ctypes.c_void_p); z = ctypes.c_size_t
    lib.meshopt_simplifyWithAttributes.restype = z
    n = lib.meshopt_simplifyWithAttributes(p(o), p(i), z(len(i)), p(pos), z(len(u)), z(12), p(at), z(20), p(w), z(5), None, z(0), ctypes.c_float(err), ctypes.c_uint(4 | 8), None)
    return u[o[:n]]
def inside(poly, x, y):
    k = np.zeros(len(x), bool); q = np.array(poly, float)
    for a, b in zip(q, np.roll(q, -1, 0)): c = (a[1] > y) != (b[1] > y); k ^= c & (x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1] + 1e-12) + a[0])
    return k

def main(path):
    j, bn = glb(path); pr = j['meshes'][0]['primitives'][0]; at = pr['attributes']; P = accessor(j, bn, at['POSITION']).astype(float); N = accessor(j, bn, at['NORMAL']).astype(float); U = accessor(j, bn, at['TEXCOORD_0']).astype(float); F = accessor(j, bn, pr['indices']).ravel().astype(int).reshape(-1, 3)
    x, y, z = P[F].mean(1).T; a = abs(z); d = np.array([x - HEAD[0], y - HEAD[1]]); up = d[0] * DIR[0] + d[1] * DIR[1]; fore = d[1] * DIR[0] - d[0] * DIR[1]; part = np.zeros(len(F), int)
    part[((up > .004) & (fore > -.12)) | ((up > -.20) & (up < -.143) & (fore > -.078) & (x < -.28)) | (fore > -.034) | ((up < -.3) & (fore > -.15))] = 1
    for k, (c, away) in enumerate(zip(AXLE, ((20, 125), (75, 235))), 2):
        r = np.hypot(x - c[0], y - c[1]) / R; ang = np.degrees(np.arctan2(y - c[1], x - c[0])) % 360; free = (ang < away[0]) | (ang > away[1])          # where neither fork nor swingarm is near the tyre
        bins = np.linspace(.60, 1.03, 44); half = np.array([a[free & (r >= p) & (r < q) & (a < .064)].max(initial=0) for p, q in zip(bins, bins[1:])]); lim = np.interp(r, (bins[1:] + bins[:-1]) / 2, half) + .0008
        part[((r < .60) & (a < .0455)) | ((r >= .60) & (r < 1.03) & ((a < lim) | free & (a < .064)))] = k          # the discs stay with the fork and the swingarm: their calipers are one lump with them
    # the sheets that take the paint of the workshop: whole patches of the picture, so that the edge follows the model's own edges
    e = np.r_[F[:, [0, 1]], F[:, [1, 2]]]; n, isle = connected_components(coo_matrix((np.ones(len(e), 'i1'), (e[:, 0], e[:, 1])), (len(P),) * 2), directed=False); isle = isle[F[:, 0]]; w = lambda q: [(-.95 + p * .0017, .62 - r * .0017) for p, r in q]
    area = np.linalg.norm(np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]), axis=1)
    sheet = ((part == 1) & (fore > .036) & (up < -.05) & (y > .11) & (a < .115)) | ((part == 1) & (fore > .030) & (fore < .09) & (up > -.14) & (up < .07) & (a < .10))
    sheet |= (part == 0) & (a > .05) & inside(w([(350, 262), (440, 186), (500, 183), (535, 245), (500, 268), (472, 352), (396, 355), (400, 290)]), x, y)
    sheet |= (part == 0) & inside(w([(672, 266), (880, 212), (1000, 172), (1200, 120), (1200, 220), (900, 240), (845, 300), (752, 352), (765, 292)]), x, y)
    share = np.bincount(isle, area * sheet, n) / np.maximum(np.bincount(isle, area, n), 1e-12); paint = (share[isle] > .6) & (part < 2)
    g = lambda q: np.stack([-q[..., 2] * S * WIDE, (q[..., 1] + R - AXLE[0][1]) * S, -(q[..., 0] - (AXLE[0][0] + AXLE[1][0]) / 2) * S], -1)          # file -> game: the world is left-handed, so one axis is mirrored
    v = np.zeros((len(F), 3), VTX); v['p'] = g(P[F]); nn = np.stack([-N[F][..., 2] / WIDE, N[F][..., 1], -N[F][..., 0]], -1); v['n'] = nn / np.maximum(np.linalg.norm(nn, axis=-1), 1e-9)[..., None]; v['uv'] = U[F]; v['col'] = 255; v['wt'] = (255, 0, 0, 0); v['mr'] = (0, 90, 20, 0); v['mr'][paint] = (0, 82, 180, PAINT)
    low = v['p'][..., 1].min(); v['p'][..., 1] -= low; lib = library(); axle = [g(np.array([c[0], c[1], 0.])) - [0, low, 0] for c in AXLE]; os.makedirs(OUT, exist_ok=True)
    extra = {0: [((0, .935, -.925), (.085, .028, .030), RED)], 1: [((0, .985, .400), (.130, .055, .050), WHITE)]}
    for k in range(4):
        q = thin(lib, v[part == k].ravel(), KEEP[k]).copy(); q['p'] -= (axle[k - 2] if k > 1 else np.zeros(3)).astype('f4'); q = np.concatenate([q] + [pack([blob(*b)], None) for b in extra.get(k, ())]); write(os.path.join(OUT, '%s-%d.geo' % (NAME, k)), q); print('part', k, (part == k).sum(), '->', len(q) // 3, 'paint', int((q['mr'][:, 3] == PAINT).sum() / 3))
    pv = g(np.array([*HEAD, 0.])) - [0, low, 0]; ax = np.array([0, DIR[1], -DIR[0]]) / np.linalg.norm(DIR)
    # where the steering turns: a little behind the legs
    pv = pv + np.array([0, 0, -.022]); open(os.path.join(OUT, NAME + '.txt'), 'w').write('front %.4f %.4f %.4f %.4f\nrear %.4f %.4f %.4f %.4f\npivot 0 %.4f %.4f\naxis 0 %.4f %.4f\n' % (*axle[0], R * S, *axle[1], R * S, pv[1], pv[2], ax[1], ax[2])); print(open(os.path.join(OUT, NAME + '.txt')).read())
    for i, n in enumerate(('base', 'arm', 'nor')):
        b = j['bufferViews'][j['images'][i]['bufferView']]; Image.open(io.BytesIO(bn[b.get('byteOffset', 0):b.get('byteOffset', 0) + b['byteLength']])).convert('RGB').save(os.path.join(OUT, '%s-%s.jpg' % (NAME, n)), quality=88 if n == 'base' else 90, subsampling=0 if n != 'base' else 2)
    q = np.concatenate([v['p'][part == k].reshape(-1, 3) for k in (0, 1)]); print('box', q.min(0), q.max(0))
if __name__ == '__main__': main(sys.argv[1])
