#!/usr/bin/env python3
"""Turns Romain's touring bike (made with Meshy, one single lump of 1.2 million triangles with pictures) into what the game needs:
body, steering, front wheel, rear wheel, in metres, front along +z, light enough to ride with.

  python3 -I tools/cut_bagger.py Meshy_AI_Harley_Davidson_Street_Glide_motorcycle_20260325_texture.glb      writes assets/moto/bagger-0..3.geo, .txt and three pictures

The result is part of the repository, so this only runs again when the model changes. Nothing here is a separate piece, so the cuts are
made by place: the wheels are what lies inside their own outline, the steering (fork, mudguard, fairing, bars) is what lies ahead of a
line drawn between it and the frame. The model's rear wheel has no spokes: it gets a copy of the front one's."""
import ctypes, io, os, sys
import numpy as np
from PIL import Image
from scipy.spatial import cKDTree
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from cut_bikes import VTX, PAINT, RED, RUBBER, WHITE, accessor, glb, write
from cut_supermoto import inside, library
OUT = os.path.join(HERE, '..', 'assets', 'moto'); NAME = 'bagger'
S = 1.30                                                  # metres per unit: 1.63 m between the axles
AXLE = ((-.70366, -.30400), (.54962, -.30272)); R = (.2481, .2535)          # the file's own units: front is -x, up is y
HEAD, DIR = np.array([-.335, .190]), np.array([.557, .830])          # a point of the steering head and the direction of the fork, upwards
KEEP = (.0017, .0011, .0011, .0011)                       # metres a surface may be away from the original: body, steering, wheels
# half the width of each wheel at every distance from its axle (nothing = not part of it)
RIM = (([0, .030, .0505, .0530, .0535, .100, .150, .1655, .166, .1735, .174, .180, .188, .209, .222, .236, .246, .2555], [0, .0588, .0588, .0588, .0300, .0215, .0150, .0130, .0200, .0200, .0240, .0375, .0418, .0418, .0385, .0280, .0190, .0190]),
       ([0, .0330, .0345, .1250, .1315, .1340, .140, .150, .157, .162, .170, .190, .205, .215, .230, .240, .250, .2550], [.0620, .0620, 0, 0, 0, .0140, .0240, .0420, .0680, .0880, .0910, .0885, .0870, .0830, .0690, .0520, .0320, .0200]))

def split(P, N, U, F, most):                              # no edge longer than this: the edges of the paint can then follow their line
    for _ in range(4):
        _, same = np.unique(np.round(P * 1e5).astype(np.int64), axis=0, return_inverse=True); same = same.ravel(); e = np.stack([F, np.roll(F, -1, 1)], -1); w = np.sort(same[e], -1); cut = np.linalg.norm(P[e[..., 0]] - P[e[..., 1]], axis=-1) > most
        if not cut.any(): break
        key = e[cut]; a, b = key.min(1), key.max(1); u, i = np.unique(a * len(P) + b, return_inverse=True); a, b = u // len(P), u % len(P); mid = np.full(F.shape, -1); mid[cut] = len(P) + i.ravel(); P, N, U = (np.r_[q, (q[a] + q[b]) / 2] for q in (P, N, U)); k = cut.sum(1); out = [F[k == 0]]
        for turn in range(3):                             # one, two or three edges in two halves
            T, M, C = (np.roll(q, -turn, 1) for q in (F, mid, cut)); s = (k == 1) & C[:, 0]; t, m = T[s], M[s]; out += [np.c_[t[:, 0], m[:, 0], t[:, 2]], np.c_[m[:, 0], t[:, 1], t[:, 2]]]
            s = (k == 2) & C[:, 0] & C[:, 1]; t, m = T[s], M[s]; out += [np.c_[m[:, 0], t[:, 1], m[:, 1]], np.c_[t[:, 0], m[:, 0], m[:, 1]], np.c_[t[:, 0], m[:, 1], t[:, 2]]]
        t, m = F[k == 3], mid[k == 3]; out += [np.c_[t[:, 0], m[:, 0], m[:, 2]], np.c_[m[:, 0], t[:, 1], m[:, 1]], np.c_[m[:, 2], m[:, 1], t[:, 2]], m]; F = np.concatenate(out)
    return P, N, U, F
def smooth(P, F, sel, crease=.72, fold=.80):                        # the picture of the bumps rounds off the flat facets; painted sheets go without that picture and get round normals instead
    T = P[F[sel]]; n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); d = n / np.maximum(np.linalg.norm(n, axis=1), 1e-12)[:, None]; _, c = np.unique(np.round(T.reshape(-1, 3) * 1e5).astype(np.int64), axis=0, return_inverse=True); c = c.ravel(); own = np.repeat(np.arange(len(T)), 3)
    o = np.argsort(c, kind='stable'); start = np.r_[0, np.flatnonzero(np.diff(c[o])) + 1, len(c)]; cnt = np.diff(start)[c]; first = start[c]; out = np.zeros((len(c), 3))
    for k in range(cnt.max()): ok = cnt > k; q = own[o[first[ok] + k]]; good = (d[q] * d[own[ok]]).sum(1) > crease; i = np.flatnonzero(ok)[good]; out[i] += n[q[good]]
    return polish(T.reshape(-1, 3), out / np.maximum(np.linalg.norm(out, axis=1), 1e-12)[:, None], fold).reshape(-1, 3, 3)
def polish(P, n, fold, r=.013, turns=25):                        # the sheets of the model are full of small dents, which a shiny black shows as folds: every normal is the mean of those around it that look nearly the same way
    _, a, b = np.unique(np.c_[np.round(P * 1e5), np.round(n * 30)].astype(np.int64), axis=0, return_index=True, return_inverse=True); p, m = P[a], n[a]; near = cKDTree(p).query(p, 32, distance_upper_bound=r, workers=-1); d, i = near; gone = ~np.isfinite(d); i = np.where(gone, 0, i); w = np.where(gone, 0, np.exp(-(d / r * 1.5) ** 2))
    for _ in range(turns): k = m[i]; q = w * np.clip(((k * m[:, None]).sum(-1) - fold) / .15, 0, 1); q[:, 0] += 1e-6; m = (k * q[..., None]).sum(1); m /= np.maximum(np.linalg.norm(m, axis=1), 1e-9)[:, None]
    return m[b.ravel()]
def thin(lib, v, err):                                    # v = three corners per triangle. The picture is made of thousands of scraps, whose borders may move a little; those of the paint may not
    u, i = np.unique(v.view('V48').ravel(), return_inverse=True); u = np.frombuffer(u.tobytes(), VTX); i = i.ravel().astype('<u4'); pos = np.ascontiguousarray(u['p']); sheet = np.where(u['mr'][:, 3] >= PAINT, 50., 1.)[:, None]; at = np.ascontiguousarray(np.c_[u['n'] * sheet, u['uv'], u['mr'][:, 3] / 255.]).astype('<f4'); w = np.array([.0008] * 3 + [.02] * 2 + [.05], '<f4'); o = np.zeros_like(i); p = lambda a: a.ctypes.data_as(ctypes.c_void_p); z = ctypes.c_size_t
    _, same = np.unique(pos.view('V12').ravel(), return_inverse=True); same = same.ravel(); n = same.max() + 1; kind = u['mr'][:, 3].astype(int); top = np.zeros(n, int); np.maximum.at(top, same, kind); low = np.full(n, 255); np.minimum.at(low, same, kind); lock = (top != low)[same].astype('u1') * 2
    lib.meshopt_simplifyWithAttributes.restype = z
    n = lib.meshopt_simplifyWithAttributes(p(o), p(i), z(len(i)), p(pos), z(len(u)), z(12), p(at), z(24), p(w), z(6), p(lock), z(0), ctypes.c_float(err), ctypes.c_uint(4 | 8 | 32), None)
    return u[o[:n]]

def main(path):
    j, bn = glb(path); pr = j['meshes'][0]['primitives'][0]; at = pr['attributes']; P = accessor(j, bn, at['POSITION']).astype(float); N = accessor(j, bn, at['NORMAL']).astype(float); U = accessor(j, bn, at['TEXCOORD_0']).astype(float); F = accessor(j, bn, pr['indices']).ravel().astype(int).reshape(-1, 3)
    P, N, U, F = split(P, N, U, F, .0065); print(len(F), 'triangles to cut')
    pic = lambda i: Image.open(io.BytesIO(bn[j['bufferViews'][j['images'][i]['bufferView']].get('byteOffset', 0):][:j['bufferViews'][j['images'][i]['bufferView']]['byteLength']])).convert('RGB')
    x, y, z = P[F].mean(1).T; a = abs(z); part = np.zeros(len(F), int)
    nn = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); nn /= np.maximum(np.linalg.norm(nn, axis=1), 1e-12)[:, None]
    ahead = [(-1, -.60), (-.42, -.60), (-.42, -.25), (-.39, .0), (-.362, .055)]
    mid = ahead + [(-.385, .099), (-.44, .126), (-.392, .150), (-.366, .205), (-.368, .232), (-.347, .256), (-.290, .233), (-.236, .211), (-.213, .252), (-.196, .290), (-.196, .60), (-1, .60)]
    out = ahead + [(-.362, .140), (-.350, .170), (-.296, .236), (-.240, .214), (-.233, .242), (.02, .242), (.02, .60), (-1, .60)]
    part[np.where(a < .066, inside(mid, x, y), inside(out, x, y))] = 1
    for k, (c, (q, half)) in enumerate(zip(AXLE, RIM), 2):
        r = np.hypot(x - c[0], y - c[1]); w = z + (.002 if k == 3 else 0); part[(abs(w) < np.interp(r, q, half)) & (r < q[-1]) & (np.interp(r, q, half) > 0)] = k
    stand = (part == 0) & (y < -.425) & (x > -.12) & (x < .05) & (a > .09)          # the side stand is out: a bike on the road has it folded
    # the sheets that take the paint of the workshop: fairing, tank, mudguards, panniers. Chrome, lamps and the inside of the fairing keep their picture
    tex = np.asarray(pic(0)).astype(int); uv = U[F].mean(1); c = tex[np.clip((uv[:, 1] * 2048).astype(int), 0, 2047), np.clip((uv[:, 0] * 2048).astype(int), 0, 2047)]; dark = c.max(1) < 70
    tank = (part == 0) & inside([(-.285, .05), (.19, .045), (.20, .075), (-.02, .26), (-.10, .30), (-.20, .262), (-.285, .20)], x, y) & (((a > .078) & (y > .052)) | ((y > .17) & (x < .10) & (a > .070)))
    away = abs((x + .42) * .79 - (y - .443) * .61); screen = (part == 1) & (x < -.30) & (((y > .446) & (away < .014)) | ((y > .458) & (a > .055) & (away < .040)) | (y > .497))
    fair = (part == 1) & ~screen & (x < -.335) & (y > .125) & (x > -.572 - (y - .20) * .15) & ((a > .135) | (y > .125) & (x < -.375)) & ((y < .44) | (x < -.405)) & ((a > .10) | (y > .285) | (x < -.42)) & (nn[:, 0] < .80)
    rf = np.hypot(x + .700, y + .290); front = (part == 1) & (rf > .2500) & (rf < .305) & (y < .02) & (a < .066) & (y > -.36) & (c.max(1) < 110)
    bag = (part == 0) & (x > .37) & (x < .90) & (a > .142) & (y > -.335) & (y < .05) & (c.max(1) < 105) & ~((a < .17) & (y < -.10) & (x < .50))
    guard = (part == 0) & (x > .40) & (a < .125) & (y < .03) & (y > -.36) & (np.hypot(x - .549, y + .303) > .262) & (((x - .549) * .90 + (y + .303) * .45) > -.08) & ~((a < .11) & (x > .78) & (y < -.10) & (nn[:, 0] > .5)) & (c.max(1) < 105)
    lens = (part == 1) & (x < -.56) & (np.hypot(y - .199, z + .0) < .066) & (nn[:, 0] < -.4); blink = (part == 0) & (x > .79) & (y > -.20) & (y < -.095) & (a > .060) & (a < .150) & (c[:, 0] > 110) & (nn[:, 0] > -.2); print('lens', lens.sum(), 'blink', blink.sum())
    paint = tank | fair | front | bag | guard; part[stand] = 9
    g = lambda q: np.stack([-q[..., 2] * S, (q[..., 1] + R[0] - AXLE[0][1]) * S, -(q[..., 0] - (AXLE[0][0] + AXLE[1][0]) / 2) * S], -1)          # file -> game: the world is left-handed, so one axis is mirrored
    v = np.zeros((len(F), 3), VTX); v['p'] = g(P[F]); q = np.stack([-N[F][..., 2], N[F][..., 1], -N[F][..., 0]], -1); v['n'] = q / np.maximum(np.linalg.norm(q, axis=-1), 1e-9)[..., None]; v['uv'] = U[F]; v['col'] = 255; v['wt'] = (255, 0, 0, 0); v['mr'] = (0, 90, 20, 0); v['mr'][paint] = (0, 70, 235, PAINT); v['n'][paint] = (lambda q: np.stack([-q[..., 2], q[..., 1], -q[..., 0]], -1))(smooth(P, F, paint)); v['mr'][screen] = (0, 26, 255, 0)
    tyre = ((part == 2) & (np.hypot(x - AXLE[0][0], y - AXLE[0][1]) > .1865)) | ((part == 3) & (np.hypot(x - AXLE[1][0], y - AXLE[1][1]) > .1660))
    inner = ~paint & ~screen & (c.max(1) < np.where(part == 1, 75, 256)) & (((part == 1) & (x > -.415) & (x < -.235) & (y > .262) & ~((a < .10) & (y < .325))) | ((part == 0) & (y > .165) & (x > -.215) & (x < .17) & (a < .082))); v['n'][inner] = (lambda q: np.stack([-q[..., 2], q[..., 1], -q[..., 0]], -1))(smooth(P, F, inner, .3, .40))          # the black plastic the rider looks at
    for sel, lamp in ((inner, ((.012, .012, .013), 0, .42, .25, PAINT + 1)), (lens, WHITE), (blink, RED), (tyre, (*RUBBER[:4], PAINT + 1))): v['mr'][sel] = [round(q * 255) for q in lamp[1:4]] + [lamp[4]]; v['col'][sel] = [*(np.sqrt(np.clip(lamp[0], 0, 1)) * 255).round().astype(int), 255]
    low = min(v['p'][part == 2][..., 1].min(), v['p'][part == 3][..., 1].min()); v['p'][..., 1] -= low; lib = library(); axle = [g(np.array([*c, 0.])) - [0, low, 0] for c in AXLE]; os.makedirs(OUT, exist_ok=True)
    for k in range(4):
        p = v[part == k].ravel()
        if k == 3:                                        # the front spokes, stretched to sit between the rear hub and its rim
            s = v[part == 2].copy(); d = s['p'] - axle[0]; r = np.hypot(d[..., 1], d[..., 2]); s = s[((r > .0525 * S) & (r < .1665 * S)).all(1)]; d = s['p'] - axle[0]; r = np.hypot(d[..., 1], d[..., 2]); to = np.interp(r / S, [.0525, .1665], [.0320, .1345]) * S / r; s['p'] = np.stack([d[..., 0] * 1.5, d[..., 1] * to, d[..., 2] * to], -1) + axle[1]; p = np.concatenate([p, s.ravel()])
        q = thin(lib, p, KEEP[k]).copy(); q['p'] -= (axle[k - 2] if k > 1 else np.zeros(3)).astype('f4'); write(os.path.join(OUT, '%s-%d.geo' % (NAME, k)), q); print('part', k, len(p) // 3, '->', len(q) // 3, 'paint', int((q['mr'][:, 3] == PAINT).sum() / 3))
    pv = g(np.array([*HEAD, 0.])) - [0, low, 0]; ax = np.array([0, DIR[1], -DIR[0]]) / np.linalg.norm(DIR)
    open(os.path.join(OUT, NAME + '.txt'), 'w').write('front %.4f %.4f %.4f %.4f\nrear %.4f %.4f %.4f %.4f\npivot 0 %.4f %.4f\naxis 0 %.4f %.4f\n' % (*(axle[0] + 0.), R[0] * S, *(axle[1] + 0.), R[1] * S, pv[1], pv[2], ax[1], ax[2])); print(open(os.path.join(OUT, NAME + '.txt')).read())
    # the picture calls nearly everything metal, black parts too: those came out as holes. Only what is bright stays metal
    shade = np.asarray(pic(0)).max(2) / 255.; arm = np.asarray(pic(1)).astype(float); bare = np.clip((shade - .22) / .25, 0, 1); arm[..., 2] *= bare; arm[..., 1] = np.maximum(arm[..., 1], 108 * (1 - bare))
    for n, q in (('base', pic(0).point(lambda q: round(255 * (.05 + .95 * (q / 255) ** .88)))), ('arm', Image.fromarray(arm.round().astype('u1'))), ('nor', pic(2))): q.save(os.path.join(OUT, '%s-%s.jpg' % (NAME, n)), quality=88 if n == 'base' else 90, subsampling=0 if n != 'base' else 2)
    q = np.concatenate([v['p'][part == k].reshape(-1, 3) for k in (0, 1)]); print('box', q.min(0), q.max(0))
if __name__ == '__main__': main(sys.argv[1])
