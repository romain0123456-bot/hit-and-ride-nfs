#!/usr/bin/env python3
"""Turns IGN data into assets/nice/nice.map, the 1:1 map of Nice the game rides on.
   pip install numpy scipy shapely pyproj mapbox_earcut
   python3 tools/nice/download.py <data folder>
   python3 tools/nice/build_map.py <data folder> assets/nice/nice.map
World: metres, x = east, z = north, origin at LON0, LAT0. Nothing is scaled or moved.
The file is described at the end of this script and read by src/nicemap.h."""
import collections, heapq, json, math, os, struct, sys, time, zlib
import mapbox_earcut as earcut
import numpy as np
import shapely
from pyproj import Transformer
from scipy import ndimage
from shapely import STRtree
from shapely.geometry import LineString, MultiPolygon, Point, Polygon, box
from shapely.ops import unary_union

DATA, OUT = sys.argv[1], sys.argv[2]
T0 = time.time()
def log(*a): print(f'[{time.time()-T0:5.1f}s]', *a, flush=True)

# ---------------------------------------------------------------- where things are
LON0, LAT0 = 7.2660, 43.6990
_e2, _a, _s = 0.00669438002290, 6378137.0, math.sin(math.radians(LAT0))
KX = math.radians(1) * _a / math.sqrt(1 - _e2 * _s * _s) * math.cos(math.radians(LAT0))      # metres per degree
KZ = math.radians(1) * _a * (1 - _e2) / (1 - _e2 * _s * _s) ** 1.5
def world(lon, lat): return np.stack([(np.asarray(lon, float) - LON0) * KX, (np.asarray(lat, float) - LAT0) * KZ], -1)
_to, _from = Transformer.from_crs(2154, 4326, always_xy=True), Transformer.from_crs(4326, 2154, always_xy=True)
def from_l93(c): c = np.asarray(c, float); lon, lat = _to.transform(c[:, 0], c[:, 1]); return world(lon, lat)
def to_l93(x, z): return _from.transform(np.asarray(x) / KX + LON0, np.asarray(z) / KZ + LAT0)

# the part one can ride in: from Magnan to the port, up to Libération and Acropolis; the sea closes it in the south
TOWN = Polygon(world([7.2392, 7.2392, 7.2475, 7.2560, 7.2600, 7.2930, 7.2945, 7.2925, 7.2860, 7.2392],
                     [43.6700, 43.6945, 43.7030, 43.7105, 43.7130, 43.7130, 43.7040, 43.6930, 43.6700, 43.6700]))
shapely.prepare(TOWN)
# and the coast road beyond it, nothing but that road: boulevard Carnot, the cape of Nice, Villefranche, and the Villa Ephrussi on Cap Ferrat.
# The places it goes by, out and back: on the cape, up the avenue Denis Semeria and down the avenue de Grasseuil
COAST_OUT = [(7.2918, 43.6935), (7.2958, 43.6876), (7.3046, 43.6868), (7.3062, 43.6966), (7.3103, 43.7057), (7.3190, 43.7068), (7.32667, 43.7016), (7.3277, 43.6965), (7.32880, 43.69405), (7.3293, 43.6955), (7.3283, 43.69685)]
COAST_BACK = [(7.32880, 43.69405), (7.32545, 43.70045), (7.32667, 43.7016), (7.3190, 43.7068), (7.3103, 43.7057), (7.3062, 43.6966), (7.3046, 43.6868), (7.2958, 43.6876), (7.2918, 43.6935)]
# and the three heights above the town (metres, x east, z north), each there and back: Mont Boron and the fort of Mont Alban, up by the forest road
# and home by the Moyenne Corniche; Cimiez, round by its arena and its monastery; the Observatory, and the Grande Corniche down to Riquier
HEIGHTS = [[(2429, -1219), (2542, -1073), (2679, -303), (2779, 221)], [(2779, 221), (2679, -303), (2604, 437), (2309, 351), (2110, 251)],
           [(433, 1422), (514, 2142), (860, 2080), (1008, 2320), (993, 2423)], [(993, 2423), (745, 2378), (629, 2316), (514, 2142), (433, 1422)],
           [(2159, 1036), (2580, 2144), (2932, 2457), (2871, 2714), (2735, 2987), (2666, 3132)], [(2666, 3132), (2735, 2987), (2871, 2714), (2932, 2457), (2580, 2144), (2159, 1036)]]
VERGE = 3.1                                    # metres from its kerb to the parapet, which nobody rides through

load = lambda n: json.load(open(os.path.join(DATA, n + '.json')))
def polys(f):
    g = f['geometry']
    if not g: return []
    for rings in (g['coordinates'] if g['type'] == 'MultiPolygon' else [g['coordinates']]):
        p = Polygon(from_l93([c[:2] for c in rings[0]]), [from_l93([c[:2] for c in r]) for r in rings[1:]])
        if not p.is_valid: p = shapely.make_valid(p)
        for q in parts(p): yield q
def parts(g):
    if g.is_empty: return []
    if g.geom_type == 'Polygon': return [g] if g.area > 1e-4 else []
    return [p for s in getattr(g, 'geoms', []) for p in parts(s)]

# ---------------------------------------------------------------- the ground: LiDAR, without buildings or trees
_dem = np.load(os.path.join(DATA, 'dem_l93_2m.npy')); DX, DY = 1038500, 6293500
def lidar(x, z, order=1):
    lx, ly = to_l93(x, z)
    return ndimage.map_coordinates(_dem, [(ly - DY) / 2 - .5, (lx - DX) / 2 - .5], order=order, mode='nearest')
sea_l93 = (_dem < .45)
# the harbour: the LiDAR sees the decks and pontoons of the boats, so its basins are taken from the map, with their straight quays
for f in load('surface_hydrographique'):
    if f['properties'].get('nature') != 'Retenue-bassin portuaire' or not f['geometry']: continue
    g = f['geometry']
    for rings in (g['coordinates'] if g['type'] == 'MultiPolygon' else [g['coordinates']]):
        q = Polygon([c[:2] for c in rings[0]], [[c[:2] for c in r] for r in rings[1:]])
        a, b, c, d = q.bounds
        i0, i1 = max(0, int((a - DX) / 2)), min(_dem.shape[1], int((c - DX) / 2) + 2); j0, j1 = max(0, int((b - DY) / 2)), min(_dem.shape[0], int((d - DY) / 2) + 2)
        if i1 <= i0 or j1 <= j0: continue
        ex, ny = np.meshgrid(DX + (np.arange(i0, i1) + .5) * 2, DY + (np.arange(j0, j1) + .5) * 2); shapely.prepare(q)
        sea_l93[j0:j1, i0:i1] |= shapely.contains_xy(q, ex, ny)
lab, _ = ndimage.label(sea_l93); big = np.bincount(lab.ravel()); big[0] = 0
sea_l93 = ndimage.binary_closing(np.isin(lab, np.nonzero(big > 3000)[0]), iterations=2)
log('sea', round(sea_l93.sum() * 4e-6, 2), 'km2')
_dem[sea_l93] = np.nan
_d, _i = ndimage.distance_transform_edt(sea_l93, return_indices=True)
_shore = ndimage.distance_transform_edt(~sea_l93) * 2 - _d * 2              # metres inland; negative at sea
_dem = _dem[_i[0], _i[1]]; _dem[sea_l93] = 0
def inland(x, z):
    lx, ly = to_l93(x, z); return ndimage.map_coordinates(_shore, [(ly - DY) / 2 - .5, (lx - DX) / 2 - .5], order=1, mode='nearest')

# ---------------------------------------------------------------- streets
class Edge: pass
raw = []; EAST = box(1900, -1700, 5700, 1200); NORTH = box(300, 1000, 3500, 3700); DOME_HILL = box(2580, 2440, 2990, 3330)          # the grounds of the Observatory
# The Colline du Château is ours to arrange (the player's wish): two roads lead up, Montée Montfort from the port and Montée Eberlé
# from Garibaldi; no dead end where the traffic gets lost; the other ways are for walkers; and the stairs down to the old town are
# real stairs, with a flat strip beside them that a bike can take (drawn by src/nicestairs.h, which knows them by their name).
STAIRS = {'MTE DU CHATEAU': 'ESCALIERS DU CHÂTEAU', 'RUE DU CHÂTEAU': 'ESCALIERS DU CHÂTEAU', 'ESCALIER JULES EYNAUDI': 'ESCALIERS JULES EYNAUDI',
          'MONTÉE AUGUSTE CHARLES KERL': 'ESCALIERS AUGUSTE KERL', 'MONTÉE MENICA RONDELLY': 'ESCALIERS MENICA RONDELLY'}
def within(q, x0, x1, z0, z1): m = q.mean(0); return x0 < m[0] < x1 and z0 < m[1] < z1
for f in load('troncon_de_route'):
    p = f['properties']; nat = p['nature']
    name = (p['nom_voie_ban_gauche'] or p['nom_voie_ban_droite'] or p['nom_collaboratif_gauche'] or p['nom_collaboratif_droite'] or '').strip().upper().replace('QUAI DES ETATS-UNIS', 'QUAI DES ÉTATS-UNIS').replace('BD ', 'BOULEVARD ').replace('AV ', 'AVENUE ')
    c = np.array(f['geometry']['coordinates'], float); q = from_l93(c)
    stairs = nat == 'Escalier' and name in STAIRS and within(q, 940, 1130, -300, 10)
    if (nat in ('Escalier', 'Chemin', 'Bac ou liaison maritime') and not stairs) or p['etat_de_l_objet'] != 'En service' or p['fictif']: continue
    line = LineString(q); town = TOWN.intersects(line)
    if not town and not EAST.intersects(line) and not NORTH.intersects(line): continue
    lvl = int(p['position_par_rapport_au_sol'] or 0); acc = p['acces_vehicule_leger']
    # Montée Eberlé down to Garibaldi is shut to cars in real life; here it is the road up from the north, with the few metres that join it
    north = (name == 'MONTÉE EBERLÉ' and acc != 'Libre') or (not name and acc != 'Libre' and within(q, 1200, 1210, 60, 86))
    if north: name, acc = 'MONTÉE EBERLÉ', 'Libre'
    # the allée that goes nowhere (Professeur Benoît, and its unnamed end) is a footpath
    alley = 'PROFESSEUR BENOIT' in name or (not name and within(q, 1038, 1050, -400, -340))
    if alley: name = 'ALL PROFESSEUR BENOIT'
    # as do the two stubs under the north face, which end at the foot of the rock
    alley = alley or (name in ('PLACE SAINT-AUGUSTIN', 'RUE SINCAIRE') and within(q, 1075, 1118, 40, 56)) or (not name and within(q, 1075, 1105, 0, 40))
    if stairs: name, nat, acc = STAIRS[name], 'Sentier', 'Libre'
    if nat == 'Sentier' and (not name or lvl != 0): continue
    if acc == 'Physiquement impossible' and not name: continue
    if acc == 'Restreint aux ayants droit' and not name and not (q[:, 0].min() > 5000 and q[:, 0].max() < 5120 and q[:, 1].min() > -470 and q[:, 1].max() < -230) and not DOME_HILL.contains(line): continue          # but the drive of the Villa Ephrussi
    e = Edge(); e.town = town; e.coast = False; e.main = str(p['cpx_numero'] or '') in ('M6098', 'M25', 'M125'); e.p = q; e.h = c[:, 2]; e.lvl = lvl; e.name = name; e.imp = int(p['importance'] or 6)
    if not town: e.name = name = {'RTE GRANDE CORNICHE': 'GRANDE CORNICHE', 'RTE NATIONALE SEPT': 'GRANDE CORNICHE', "RTE DE L'OBSERVATOIRE": "ROUTE DE L'OBSERVATOIRE"}.get(name, name)
    if not name and DOME_HILL.contains(line): e.name = name = "ROUTE DE L'OBSERVATOIRE"
    e.fast = 'MATHIS' in name or nat in ('Bretelle', 'Type autoroutier')
    e.w = float(p['largeur_de_chaussee'] or 4); e.lanes = int(p['nombre_de_voies'] or 1) or 1
    e.ped = nat == 'Sentier' or acc != 'Libre' or alley
    e.dual = nat == 'Route à 2 chaussées'; e.round = nat == 'Rond-point'
    if stairs: e.w, e.imp = 6., 6          # half for the steps, half for the bikes
    s = None if north else p['sens_de_circulation']; e.one = s in ('Sens direct', 'Sens inverse')
    if s == 'Sens inverse': e.p = e.p[::-1]; e.h = e.h[::-1]
    raw.append(e)
key = lambda q: (round(q[0] * 4), round(q[1] * 4))
def take(out, a, b):
    h, back = [(0., a, None, -1)], {}
    while h:
        d, k, pr, i = heapq.heappop(h)
        if k in back: continue
        back[k] = (pr, i)
        if k == b: break
        for k2, j, l in out[k]:
            if k2 not in back: heapq.heappush(h, (d + l, k2, k, j))
    assert b in back, ('no way', a, b)
    while back[b][0] is not None: e = raw[back[b][1]]; e.coast = not TOWN.contains(LineString(e.p)); e.ped &= not e.coast; b = back[b][0]
def coast():
    """marks the pieces of the coast road: the shortest way along its places, out and back, obeying the signs and keeping to the numbered roads"""
    out = collections.defaultdict(list)
    for i, e in enumerate(raw):
        if e.fast or e.ped and not e.name == '' : continue
        l = float(np.hypot(*np.diff(e.p, axis=0).T).sum()) * (1 if e.main else 3)
        out[key(e.p[0])].append((key(e.p[-1]), i, l))
        if not e.one: out[key(e.p[-1])].append((key(e.p[0]), i, l))
    ks = sorted({key(q) for e in raw if (e.main or not e.name and EAST.contains(LineString(e.p))) and not e.fast for q in (e.p[0], e.p[-1])} & set(out)); spot = np.array(ks) / 4          # the places are on a numbered road, or on the drive of the villa
    for via in (COAST_OUT, COAST_BACK):
        at_ = [ks[int(np.argmin(np.hypot(*(spot - world(*v)).T)))] for v in via]
        for a, b in zip(at_, at_[1:]): take(out, a, b)
    # the heights: any road cars can take, the private ones only where there is no other
    out = collections.defaultdict(list)
    for i, e in enumerate(raw):
        if e.fast or e.ped and e.town: continue
        l = float(np.hypot(*np.diff(e.p, axis=0).T).sum()) * (4 if e.ped else 1)
        out[key(e.p[0])].append((key(e.p[-1]), i, l))
        if not e.one: out[key(e.p[-1])].append((key(e.p[0]), i, l))
    ks = sorted(out); spot = np.array(ks) / 4
    for via in HEIGHTS:
        at_ = [ks[int(np.argmin(np.hypot(*(spot - np.array(v, float)).T)))] for v in via]
        for a, b in zip(at_, at_[1:]): take(out, a, b)
    l = [e for e in raw if e.coast]; log('coast road:', round(sum(float(np.hypot(*np.diff(e.p, axis=0).T).sum()) for e in l)), 'm;', ', '.join(dict.fromkeys(f'{e.name or "?"} ({e.lvl})' for e in l)))
coast(); raw = [e for e in raw if e.town or e.coast]
log(len(raw), 'street segments in the area')
# ---------------------------------------------------------------- the road to the top of the Colline du Château. Ours, not IGN's: the real ride stops half way up
TERRACE = np.array([1104., -390.]); TERRACE_R, TERRACE_H = 13., 82.          # also in src/nicechateau.h
CLIMB = [(1189, -250), (1207, -269), (1223, -295), (1231, -326), (1228, -360), (1212, -388), (1186, -404), (1156, -406), (1132, -397), (1113, -391)]
def curve(w, step=4.):                         # Catmull-Rom through the way points
    w = np.array(w, float); q = np.r_[w[:1] * 2 - w[1:2], w, w[-1:] * 2 - w[-2:-1]]; out = []
    for a, b, c, d in zip(q, q[1:], q[2:], q[3:]):
        for t in np.arange(0, 1, step / max(step, np.hypot(*(c - b)))):
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t))
    return np.array(out + [w[-1]])
def climb():
    """cuts the Allée de la Fontaine aux Oiseaux where the road leaves it, and lays the road"""
    best = min((float(np.hypot(*(e.p[i] - CLIMB[0]))), n, i) for n, e in enumerate(raw) if 'FONTAINE AUX OISEAUX' in e.name for i in range(len(e.p)))
    _, n, i = best; old = raw[n]; at = old.p[i].copy()
    if 0 < i < len(old.p) - 1:
        a, b = Edge(), Edge(); a.__dict__.update(old.__dict__); b.__dict__.update(old.__dict__); a.p, a.h = old.p[:i+1], old.h[:i+1]; b.p, b.h = old.p[i:], old.h[i:]; raw[n:n+1] = [a, b]
    p = curve([at] + CLIMB[1:]); s = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]
    low = float(np.mean(lidar(at[0] + np.array([-4, 0, 4, 0, 0]), at[1] + np.array([0, 0, 0, -4, 4]))))
    e = Edge(); e.p = p; e.h = low + (TERRACE_H - low) * np.clip(s / (s[-1] - 22), 0, 1); e.lvl = 1; e.name = 'MONTÉE DU CHÂTEAU'; e.imp = 5; e.fast = False; e.w = 4.; e.lanes = 2
    e.ped = e.dual = e.round = e.one = False; e.town = True; e.coast = False; raw.append(e); log('the climb: %.0f m, %.0f to %.0f m, %.1f %%' % (s[-1], low, TERRACE_H, 100 * (TERRACE_H - low) / (s[-1] - 22)))
# The garden of the Villa Ephrussi: the drive goes on round the palace to the terrace in front of it. Ours too; also in src/nicecape.h
GARDEN = np.array([5046., -307.]); GARDEN_R, GARDEN_H = 12., 58.6
def drive_up():
    end = max((e for e in raw if e.coast and e.name == '' and e.p[0][0] > 4900), key=lambda e: e.h.max()); at = end.p[-1] if end.h[-1] > end.h[0] else end.p[0]
    p = curve([at, (5004, -242.5), (4996.5, -254), (4998, -268), (5005, -281), (5015, -291), (5030, -299), tuple(GARDEN)]); s = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]
    e = Edge(); e.p = p; e.h = np.interp(s, [0, 40, s[-1]], [float(end.h.max()), GARDEN_H, GARDEN_H]); e.lvl = 1; e.name = 'VILLA EPHRUSSI'; e.imp = 5; e.fast = False; e.w = 4.; e.lanes = 2
    e.ped = e.dual = e.round = e.one = False; e.town = False; e.coast = True; raw.append(e)
    for q in raw:
        if q.coast and q.name == '' and q.p[0][0] > 4900: q.name = 'VILLA EPHRUSSI'
    log('drive of the villa: %.0f m from' % s[-1], at.round(1))
# Where the two other dead ends of the heights turn round: below the fort of Mont Alban, and before the great dome of the Observatory. Also in src/niceheights.h
FORT = np.array([2782., 212.]); FORT_H = 216.0; DOME = np.array([2666., 3112.]); DOME_H = 371.0; ROUND_R = 12.
ROUNDS = [(GARDEN, GARDEN_R, GARDEN_H, 9.), (FORT, ROUND_R, FORT_H, 9.), (DOME, ROUND_R, DOME_H, 9.)]          # centre, radius, height, and how far the ground takes to get back to its own
def turning(c, high, name):
    """the last metres to the middle of such a round"""
    at = min((q for e in raw if e.coast for q in (e.p[0], e.p[-1])), key=lambda q: np.hypot(*(q - c))); p = np.array([at, c]); p = curve(np.array([at, (at + c) / 2, c]))
    e = Edge(); e.p = p; e.h = np.full(len(p), high); e.lvl = 1; e.name = name; e.imp = 5; e.fast = False; e.w = 4.; e.lanes = 2
    e.ped = e.dual = e.round = e.one = False; e.town = False; e.coast = True; raw.append(e); log(name, 'turns round', round(float(np.hypot(*(at - c))), 1), 'm from the end of the road')
# Step 1 is the ground-level city: the Mathis viaduct, its ramps and the tunnels come later. Short bridges over a railway stay.
ground = [LineString(e.p) for e in raw if e.lvl == 0 and not e.fast]; gt = STRtree(ground)
def keep(e):
    if e.fast or e.lvl < 0: return False
    if e.lvl == 0: return True
    l = LineString(e.p); inner = shapely.ops.substring(l, .04, .96, normalized=True)
    return not any(ground[i].crosses(l) and not ground[i].touches(l) for i in gt.query(inner))
raw = [e for e in raw if e.coast or keep(e)]
climb(); drive_up(); turning(FORT, FORT_H, 'FORT DU MONT ALBAN'); turning(DOME, DOME_H, "ROUTE DE L'OBSERVATOIRE")
# clip at the edge of the area
E = []
for e in raw:
    if e.coast or TOWN.contains(LineString(e.p)): E.append(e); continue
    hit = TOWN.intersection(LineString(e.p))
    for l in ([hit] if hit.geom_type == 'LineString' else list(hit.geoms)):
        if l.length < 6: continue
        n = Edge(); n.__dict__.update(e.__dict__); n.p = np.array(l.coords)
        full = LineString(e.p); s = [full.project(Point(a)) for a in n.p]
        cs = np.r_[0, np.cumsum(np.hypot(*np.diff(e.p, axis=0).T))]
        if s[0] > s[-1]: n.p = n.p[::-1]; s = s[::-1]
        n.h = np.interp(s, cs, e.h); E.append(n)
def graph(E):
    at = collections.defaultdict(list)
    for i, e in enumerate(E): at[key(e.p[0])].append(i); at[key(e.p[-1])].append(i)
    return at
def length(p): return float(np.hypot(*np.diff(p, axis=0).T).sum())
def biggest(E):
    at = graph(E); seen = [-1] * len(E); best = (0, -1)
    for i in range(len(E)):
        if seen[i] >= 0: continue
        st, tot = [i], 0; seen[i] = i
        while st:
            a = st.pop(); tot += length(E[a].p)
            for k in (key(E[a].p[0]), key(E[a].p[-1])):
                for b in at[k]:
                    if seen[b] < 0: seen[b] = i; st.append(b)
        best = max(best, (tot, i))
    return [e for e, s in zip(E, seen) if s == best[1]]
E = biggest(E)
while True:                                    # stubs with no name, and ends of roads that only led to the viaduct
    at = graph(E); n = len(E); inside = TOWN.buffer(-4)
    E = [e for e in E if not (length(e.p) < 26 and not e.round and any(len(at[key(q)]) == 1 and inside.contains(Point(q)) for q in (e.p[0], e.p[-1])))]
    if len(E) == n: break
# one way in and no way out is a trap, mostly where a street goes on beyond the map. The sign stays: the game keeps its traffic out of it, or lets it leave the town there
def traps(E):
    out, inn = collections.defaultdict(list), collections.defaultdict(list)
    for e in E:
        a, b = key(e.p[0]), key(e.p[-1]); out[a].append(b); inn[b].append(a)
        if not e.one: out[b].append(a); inn[a].append(b)
    hub = max(out, key=lambda k: len(out[k])); best = None
    for start in list(out)[:40]:
        r = []
        for g in (out, inn):
            s, st = {start}, [start]
            while st:
                for v in g[st.pop()]:
                    if v not in s: s.add(v); st.append(v)
            r.append(s)
        c = r[0] & r[1]
        if best is None or len(c) > len(best): best = c
    return best
core = traps(E); bad = [e for e in E if e.one and not (key(e.p[0]) in core and key(e.p[-1]) in core)]
log('core', len(core), 'nodes;', len(bad), 'one-way pieces lead out of it or into it,', round(sum(length(e.p) for e in bad) / 1000, 1), 'km')
# join pieces of the same street end to end
def same(a, b): return a.coast == b.coast and (a.name, a.one, a.ped, a.dual, a.lanes, a.round) == (b.name, b.one, b.ped, b.dual, b.lanes, b.round) and abs(a.w - b.w) < 1.1 and not a.round
while True:
    at = graph(E); done = False; dead = set()
    for k, l in at.items():
        if len(l) != 2 or l[0] == l[1] or l[0] in dead or l[1] in dead: continue
        a, b = E[l[0]], E[l[1]]
        if not same(a, b): continue
        pa, ha, pb, hb = a.p, a.h, b.p, b.h
        if key(pa[-1]) != k:
            if a.one: pa, ha, pb, hb = pb, hb, pa, ha
            else: pa, ha = pa[::-1], ha[::-1]
        if key(pa[-1]) != k: continue
        if key(pb[0]) != k:
            if b.one: continue
            pb, hb = pb[::-1], hb[::-1]
        if key(pa[0]) == key(pb[-1]) or length(pa) + length(pb) > 420: continue
        a.w = max(a.w, b.w); a.lvl = max(a.lvl, b.lvl); a.imp = min(a.imp, b.imp); a.p = np.r_[pa, pb[1:]]; a.h = np.r_[ha, hb[1:]]; dead.add(l[1]); done = True
        for kk in (key(a.p[0]), key(a.p[-1])): at[kk] = [l[0] if i == l[1] else i for i in at[kk]]
    E = [e for i, e in enumerate(E) if i not in dead]
    if not done: break
log(len(E), 'streets between junctions,', round(sum(length(e.p) for e in E) / 1000, 1), 'km')

def smooth(p, h):
    """round the corners a surveyor left in a curve; ends and real corners stay"""
    for _ in range(3):
        q, k = [p[0]], [h[0]]
        for i in range(1, len(p) - 1):
            a, b, c = p[i-1], p[i], p[i+1]; u, v = b - a, c - b; lu, lv = np.hypot(*u), np.hypot(*v)
            if lu < 1e-6 or lv < 1e-6: continue
            ang = abs(math.atan2(u[0]*v[1]-u[1]*v[0], u @ v))
            if ang < .03 or (ang > 1.25): q.append(b); k.append(h[i]); continue
            r = min(.25, 9 / max(lu, 1e-6)), min(.25, 9 / max(lv, 1e-6))
            q += [b - u * r[0], b + v * r[1]]; k += [h[i] - (h[i]-h[i-1]) * r[0], h[i] + (h[i+1]-h[i]) * r[1]]
        q.append(p[-1]); k.append(h[-1]); p, h = np.array(q), np.array(k)
    l = LineString(np.c_[p, h]).simplify(.06); c = np.array(l.coords)
    return c[:, :2], c[:, 2]
nodes = {}
for e in E:
    e.a = nodes.setdefault(key(e.p[0]), len(nodes)); e.b = nodes.setdefault(key(e.p[-1]), len(nodes))
NP = np.zeros((len(nodes), 2)); deg = np.zeros(len(nodes), int)
for e in E: NP[e.a] = e.p[0]; NP[e.b] = e.p[-1]; deg[e.a] += 1; deg[e.b] += 1
for e in E: e.p[0] = NP[e.a]; e.p[-1] = NP[e.b]; e.p, e.h = smooth(e.p, e.h); e.line = LineString(e.p); e.len = e.line.length
log(len(nodes), 'junctions')

# ---------------------------------------------------------------- buildings
class House: pass
COAST = unary_union([e.line for e in E if e.coast]); HILLS = unary_union([e.line for e in E if e.coast and (e.line.centroid.y > 1000 or (e.line.centroid.x < 2900 and e.line.centroid.y > -1230 and 'CARNOT' not in e.name and 'MAETERLINCK' not in e.name))]); SHORE = COAST.difference(HILLS.buffer(.1)); AREA = unary_union([TOWN, COAST.buffer(30)]); shapely.prepare(AREA)
BACK = TOWN.buffer(1500).union(SHORE.buffer(1100)).union(HILLS.buffer(700))          # buildings further than this are not worth a polygon
H = []
NEAR = TOWN.buffer(60).union(COAST.buffer(45)); shapely.prepare(NEAR); shapely.prepare(BACK)
for f in load('batiment'):
    p = f['properties']; h = p['hauteur'] or 0
    if p['etat_de_l_objet'] == 'En construction': h = h or 9
    for g in polys(f):
        if not BACK.contains(Point(g.representative_point())): continue
        if p['construction_legere'] and (g.area < 40 or h < 3): continue
        if g.area < 14 or h < 2.2: continue
        b = House(); b.g = g; b.h = float(h); b.nat = p['nature']; b.use = p['usage_1'] or ''; b.fl = int(p['nombre_d_etages'] or 0)
        b.near = NEAR.intersects(g); b.roof = p['altitude_maximale_toit']; b.cs = p['cleabs']; H.append(b)
log(len(H), 'buildings,', sum(b.near for b in H), 'of them in the area')

# ---------------------------------------------------------------- how wide the tarmac is: what IGN measured, plus parked cars where the houses leave room
near = [b for b in H if b.near]; ht = STRtree([b.g for b in near]); hg = np.array([b.g for b in near], object)
et = STRtree([e.line for e in E]); el = np.array([e.line for e in E], object)
for i, e in enumerate(E):
    s = np.arange(4, max(e.len - 3, 5), 6.); pts = shapely.line_interpolate_point(e.line, s)
    d = np.full(len(pts), 20.); q = ht.query(pts, predicate='dwithin', distance=20)
    np.minimum.at(d, q[0], shapely.distance(pts[q[0]], hg[q[1]]))
    o = et.query(pts, predicate='dwithin', distance=22); m = o[1] != i
    dd = shapely.distance(pts[o[0][m]], el[o[1][m]]); par = np.full(len(pts), 40.); np.minimum.at(par, o[0][m], dd)
    mid = (s > 14) & (s < e.len - 14); mid = mid if mid.any() else np.ones(len(s), bool)
    clear = float(np.percentile(d[mid], 12)); side = float(np.percentile(par[mid], 15))
    half = e.w / 2
    if e.ped: half = min(max(half, 2.4), max(1.6, clear - .25)) if clear < 6 else max(half, 2.6)
    elif e.dual: half += .35
    else:
        half = max(half, 1.9) + min(2.1, max(0., clear - half - 2.1)) * (1. if e.imp >= 3 else .6)
        half = min(half, max(1.7, clear - .9))
    if side < 2 * half + .4 and not e.ped: half = max(e.w / 2 * .92, min(half, side / 2 - .15), 1.6)          # two carriageways side by side
    e.hw = round(float(half), 2); e.clear = clear
    e.lanes = max(1, min(e.lanes, int((2 * e.hw + .3) // 2.6)))
AREA = unary_union([TOWN] + [e.line.buffer(e.hw + VERGE, quad_segs=4) for e in E if e.coast] + [Point(c).buffer(R + 9) for c, R, *_ in ROUNDS]); shapely.prepare(AREA)      # where one can ride
WALL = TOWN.buffer(3).union(AREA); WALL = Polygon(WALL.exterior, [q for q in WALL.interiors if Polygon(q).area > 60]).simplify(.04)
log('tarmac width: mean', round(2 * np.mean([e.hw for e in E]), 1), 'm')

# ---------------------------------------------------------------- the height of everything: smoothed ground, with the streets laid flat across and gentle along
S = 4.                                        # metres per height sample
GX0, GZ0, GNX, GNZ = -2400., -2900., 2008, 1680
gx, gz = GX0 + np.arange(GNX) * S, GZ0 + np.arange(GNZ) * S; X, Z = np.meshgrid(gx, gz)
base = ndimage.gaussian_filter(lidar(X, Z), 1.1); shore = inland(X, Z)
def at(G, x, z): return ndimage.map_coordinates(G, [(np.asarray(z) - GZ0) / S, (np.asarray(x) - GX0) / S], order=1, mode='nearest')
soft = ndimage.gaussian_filter(base, 1.6)
ny = at(soft, NP[:, 0], NP[:, 1]); cnt = np.zeros(len(NP)); acc = np.zeros(len(NP))
for e in E:
    if e.lvl > 0:
        for n, h in ((e.a, e.h[0]), (e.b, e.h[-1])): acc[n] += h; cnt[n] += 1
ny = np.where(cnt > 0, acc / np.maximum(cnt, 1), ny)
W = np.zeros_like(base); Y = np.zeros_like(base); K = np.zeros_like(base); steep = []
for e in E:
    n = max(2, int(e.len / 4) + 1); s = np.linspace(0, e.len, n); q = shapely.get_coordinates(shapely.line_interpolate_point(e.line, s))
    if e.lvl > 0: cs = np.r_[0, np.cumsum(np.hypot(*np.diff(e.p, axis=0).T))]; y = np.interp(s, cs, e.h)
    else: y = at(soft, q[:, 0], q[:, 1])
    y = ndimage.gaussian_filter1d(y, 3.2, mode='nearest')
    y += (ny[e.a] - y[0]) * (1 - s / e.len) + (ny[e.b] - y[-1]) * s / e.len
    e.s, e.y = s, y; steep.append(np.abs(np.diff(y)).max() / max(s[1], 1e-3))
    r = e.hw + 15; a, b, c, d = e.line.bounds
    i0, i1 = max(0, int((a - r - GX0) / S)), min(GNX, int((c + r - GX0) / S) + 2); j0, j1 = max(0, int((b - r - GZ0) / S)), min(GNZ, int((d + r - GZ0) / S) + 2)
    P = shapely.points(X[j0:j1, i0:i1], Z[j0:j1, i0:i1]); o = np.maximum(0, shapely.distance(P, e.line) - e.hw)
    m = o < 15; t = shapely.line_locate_point(e.line, P); k = np.clip((15 - o) / 11.5, 0, 1); k = k * k * (3 - 2 * k)
    w = k / (.35 + o) ** 2 * m; W[j0:j1, i0:i1] += w; Y[j0:j1, i0:i1] += w * np.interp(t, s, y); K[j0:j1, i0:i1] = np.maximum(K[j0:j1, i0:i1], k * m)
land = np.where(W > 0, base * (1 - K) + K * Y / np.maximum(W, 1e-9), base)
# the terrace on top of the hill is flat as a table, out to its parapet; the rock falls away below it
_k = np.clip((13. - np.maximum(0, np.hypot(X - TERRACE[0], Z - TERRACE[1]) - TERRACE_R - 8)) / 13., 0, 1); land = land + (TERRACE_H - land) * _k * _k * (3 - 2 * _k)
for c, R, high, far_ in ROUNDS:
    _k = np.clip((far_ - np.maximum(0, np.hypot(X - c[0], Z - c[1]) - R - 8)) / far_, 0, 1); land = land + (high - land) * _k * _k * (3 - 2 * _k)
# the sea bed falls away from the waterline; quays stay above it
land = np.where(shore < 0, np.where(K > .6, np.maximum(land, .9), -np.minimum(.7 - shore * .09, 14)), np.maximum(land, np.minimum(.35 + shore * .05, 1.0)))
log('steepest street', round(100 * max(steep)), '%, mean', round(100 * float(np.mean(steep)), 1), '%')
FN, FS = 769, 16.                             # everything around, coarser
fx = -4096 + np.arange(FN) * FS; FX, FZ = np.meshgrid(fx, fx); far = ndimage.gaussian_filter(lidar(FX, FZ), .7); fs = inland(FX, FZ)
far = np.where(fs < 0, -np.minimum(.7 - fs * .09, 14), np.maximum(far, .6))

# ---------------------------------------------------------------- tarmac. Ribbons carry the lane markings, what is left between them are the junctions
flat = np.array([e.line.buffer(e.hw, cap_style='flat', join_style='round', quad_segs=6) for e in E], object)
cars = [i for i, e in enumerate(E) if not e.ped]; peds = [i for i, e in enumerate(E) if e.ped]
house = unary_union([b.g for b in near]); log('houses joined')
carbuf = [E[i].line.buffer(E[i].hw, quad_segs=6) for i in cars]; tar = unary_union(carbuf)
adj = collections.defaultdict(list)
for i, e in enumerate(E): adj[e.a].append(i); adj[e.b].append(i)
fill = []
tt = STRtree(carbuf)
for n in range(len(NP)):                      # round the kerbs at the corners
    l = [i for i in adj[n] if not E[i].ped]
    if len(l) < 3: continue
    r = max(E[i].hw for i in l) + 7; disc = Point(NP[n]).buffer(r); loc = unary_union([carbuf[i] for i in tt.query(disc)]).intersection(disc.buffer(6))
    fill.append(loc.buffer(4.5, quad_segs=5).buffer(-4.5, quad_segs=5).intersection(disc))
extra = unary_union(fill + [Point(TERRACE).buffer(TERRACE_R, quad_segs=16)] + [Point(c).buffer(R, quad_segs=16) for c, R, *_ in ROUNDS]).difference(house.buffer(1.0)); tar = unary_union([tar, extra]).buffer(.02).buffer(-.02)
tar = unary_union([Polygon(p.exterior, [h for h in p.interiors if Polygon(h).area > 7]) for p in parts(tar)])          # no kerb round a puddle
shapely.prepare(tar); log('tarmac', round(tar.area / 1e4, 1), 'ha')

ft = STRtree(flat); rows = []                 # rows = (edge, ring of (x,z), s, d)
def cross(e, s, h):
    p = shapely.get_coordinates(shapely.line_interpolate_point(e.line, [max(0, s - .6), min(e.len, s + .6), s])); t = p[1] - p[0]; t /= max(np.hypot(*t), 1e-9)
    r = np.array([t[1], -t[0]]); return p[2] - r * h, p[2] + r * h
def trim(i, rev):
    e = E[i]; n = e.b if rev else e.a; top = min(46, e.len * .5)
    if len(adj[n]) < 2: return 0.
    st = np.arange(0, top, .75)
    if not len(st): return top
    L = shapely.linestrings([cross(e, e.len - s if rev else s, e.hw - .12) for s in st]); q = ft.query(L, predicate='intersects')
    bad = np.zeros(len(st), bool); ok = (q[1] != i) & np.array([not E[j].ped for j in q[1]], bool); bad[q[0][ok]] = True
    good = np.nonzero(~bad)[0]
    return float(st[good[0]]) if len(good) else top
used = []; blocks = []
for i in cars:
    e = E[i]; e.ta, e.tb = trim(i, False), trim(i, True)
order = sorted(cars, key=lambda i: (E[i].imp, -E[i].hw))
def strip(e, a, b, step=7.):
    """cut points of a ribbon: denser where it bends"""
    cs = np.r_[0, np.cumsum(np.hypot(*np.diff(e.p, axis=0).T))]; cut = [a]; bends = [c for c in cs[1:-1] if a + 1.2 < c < b - 1.2]
    for c in bends + [b]:
        while c - cut[-1] > step * 1.35: cut.append(cut[-1] + min(step, (c - cut[-1]) / 2 if c - cut[-1] < 2 * step else step))
        if c - cut[-1] > .8 or c == b: cut.append(c)
    return cut
V, I = [], []                                 # tiles of triangles; filled by put()
TILE = 128.
tiles = collections.defaultdict(lambda: ([], [], []))         # vertices, near triangles, far triangles
def put(pts, tri, edge, s, d, kind, far_):
    c = pts.mean(0); v, a, b = tiles[int((c[0] + 4096) // TILE), int((c[1] + 4096) // TILE)]
    k = len(v); v.extend((p[0], p[1], edge, ss, dd, kind) for p, ss, dd in zip(pts, s, d)); (a if far_ else b).extend(int(t) + k for t in tri)
def triangulate(p):
    rings = [np.array(p.exterior.coords)[:-1]] + [np.array(h.coords)[:-1] for h in p.interiors]
    v = np.concatenate(rings); t = earcut.triangulate_float64(v, np.cumsum([len(r) for r in rings]).astype(np.uint32)).reshape(-1, 3)
    if len(t):                                # all facing up
        a, b, c = v[t[:, 0]], v[t[:, 1]], v[t[:, 2]]; cr = (b[:, 0]-a[:, 0])*(c[:, 1]-a[:, 1]) - (b[:, 1]-a[:, 1])*(c[:, 0]-a[:, 0]); t[cr > 0] = t[cr > 0][:, ::-1]; t = t[np.abs(cr) > 1e-4]
    return v, t.ravel()
K_ROAD, K_JUNCTION, K_PED, K_WALK = 0, 1, 2, 3
ribbons = []; rt = None
for i in order:
    e = E[i]; a, b = e.ta, e.len - e.tb
    if b - a < 1.5: e.ta = e.tb = e.len / 2; continue
    cut = strip(e, a, b); q = [cross(e, s, e.hw) for s in cut]; c = shapely.get_coordinates(shapely.line_interpolate_point(e.line, cut))
    whole = Polygon([x[0] for x in q] + [x[1] for x in q[::-1]])
    if not whole.is_valid: whole = shapely.make_valid(whole); whole = max(parts(whole), key=lambda p: p.area, default=Polygon())
    ribbons.append((i, whole, cut, q, c))
rt = STRtree([r[1] for r in ribbons]); covered = []
for k, (i, whole, cut, q, c) in enumerate(ribbons):
    e = E[i]; before = [ribbons[j][1] for j in rt.query(whole, predicate='intersects') if j < k and ribbons[j][1].intersection(whole).area > .05]
    block = unary_union(before) if before else None; cut = np.array(cut); L = np.array([x[0] for x in q]); R = np.array([x[1] for x in q])
    if block is None:
        v = np.stack([L, c, R], 1).reshape(-1, 2); s = np.repeat(cut, 3); d = np.tile([-e.hw, 0, e.hw], len(cut))
        for m in range(len(cut) - 1):
            o = m * 3; put(v[o:o+6], [0, 3, 1, 1, 3, 4, 1, 4, 2, 2, 4, 5], i, s[o:o+6], d[o:o+6], K_ROAD, True)
    else:
        for m in range(len(cut) - 1):
            g = Polygon([L[m], L[m+1], R[m+1], R[m]]);  g = g if g.is_valid else shapely.make_valid(g)
            for p in parts(g.difference(block)):
                v, t = triangulate(p); P = shapely.points(v); s = np.clip(shapely.line_locate_point(e.line, P), cut[m], cut[m+1]); lr = L[m] - R[m]
                u = (v - c[m]) @ (R[m] - L[m]) / max(np.hypot(*(R[m] - L[m])), 1e-6); put(v, t, i, s, np.clip(u, -e.hw, e.hw), K_ROAD, True)
    covered.append(whole)
covered = unary_union(covered); log('ribbons', len(ribbons))
def tessellate(g, step, fn, far_):
    """cut along a grid so that it can follow the ground, then triangles"""
    for p in parts(g):
        a, b, c, d = p.bounds; i = np.arange(math.floor(a / step), math.floor(c / step) + 1); j = np.arange(math.floor(b / step), math.floor(d / step) + 1); I_, J_ = np.meshgrid(i, j); I_, J_ = I_.ravel(), J_.ravel()
        cells = shapely.box(I_ * step, J_ * step, (I_ + 1) * step, (J_ + 1) * step); shapely.prepare(p); cells = cells[shapely.intersects(p, cells)]
        inside = shapely.contains_properly(p, cells); cells[~inside] = shapely.intersection(cells[~inside], p)
        for q in cells:
            for r in parts(q):
                if r.area < .004: continue
                v, t = triangulate(r)
                if len(t): fn(v, t, far_)
junction = tar.difference(covered).buffer(.06, join_style='mitre')
near_edge = lambda v: et.query_nearest(Point(v.mean(0)), all_matches=False, max_distance=40)[0]
def put_junction(v, t, f):
    i = int(near_edge(v)); put(v, t, i, shapely.line_locate_point(E[i].line, shapely.points(v)), np.zeros(len(v)), K_JUNCTION, f)
# tile by tile, so that no polygon is the size of the town
def chunks(g, size):
    out = []
    for p in parts(g):
        a, b, c, d = p.bounds
        if (c - a) * (d - b) < size * size: out.append(p); continue
        for i in range(math.floor(a / size), math.floor(c / size) + 1):
            for j in range(math.floor(b / size), math.floor(d / size) + 1):
                out += parts(p.intersection(box(i * size, j * size, (i + 1) * size, (j + 1) * size)))
    return out
for p in chunks(junction, 60): tessellate(p, 6., put_junction, True)
log('junctions')
# pedestrian streets and squares: paving, level with the pavements
ped = unary_union([E[i].line.buffer(E[i].hw + (2.5 if 'JEAN MÉDECIN' in E[i].name or 'MASSÉNA' in E[i].name else 0), quad_segs=4) for i in peds]).difference(tar.buffer(.3)).difference(house)
def put_ped(v, t, f):
    i = int(near_edge(v)); put(v, t, i, v[:, 0] * 0 + shapely.line_locate_point(E[i].line, shapely.points(v)), shapely.distance(shapely.points(v), E[i].line), K_PED, f)
# under the stairs of the hill the paving follows the ground closely: long triangles stood up to half a metre through the strip for the bikes
under = unary_union([e.line.buffer(e.hw + .6, quad_segs=4) for e in E if e.name.startswith('ESCALIERS')])
for p in chunks(ped.difference(under), 60): tessellate(p, 6., put_ped, False)
for p in chunks(ped.intersection(under), 60): tessellate(p, .6, put_ped, False)
# pavements
walk = unary_union([c.buffer(4.9, quad_segs=3) for c in chunks(tar, 200)]).difference(tar).difference(house).difference(ped).intersection(TOWN.buffer(8).union(AREA))
tp = chunks(tar, 200); tpt = STRtree(tp); here = None
def put_walk(v, t, f): put(v, t, 65535, v[:, 0] * 0, shapely.distance(shapely.points(v), here), K_WALK, f)
for p in chunks(walk, 60):
    q = box(*p.bounds).buffer(6); here = unary_union([tp[i].intersection(q) for i in tpt.query(q)])
    tessellate(p, 6., put_walk, False)
log('pavements', round(walk.area / 1e4, 1), 'ha;', sum(len(t[0]) for t in tiles.values()), 'points,', sum(len(t[1]) + len(t[2]) for t in tiles.values()) // 3, 'triangles in', len(tiles), 'tiles')
kerbs = []
for p in parts(tar):
    for k, ring in enumerate([p.exterior, *p.interiors]):          # the tarmac is always on the left
        c = np.array(ring.simplify(.03).segmentize(8).coords); kerbs.append(c if ring.is_ccw == (k == 0) else c[::-1])
log('kerbs', round(sum(length(c) for c in kerbs) / 1000), 'km', sum(len(c) for c in kerbs), 'points')

# ---------------------------------------------------------------- houses: real footprints, real heights
far_at = lambda x, z: ndimage.map_coordinates(far, [(np.asarray(z) + 4096) / FS, (np.asarray(x) + 4096) / FS], order=1, mode='nearest')
def ground_at(v):
    i = (v[:, 0] > GX0 + 8) & (v[:, 0] < gx[-1] - 8) & (v[:, 1] > GZ0 + 8) & (v[:, 1] < gz[-1] - 8); return np.where(i, at(land, v[:, 0], v[:, 1]), far_at(v[:, 0], v[:, 1]))
lane = unary_union([tar.buffer(.45, quad_segs=2)] + [e.line.buffer(e.hw, quad_segs=2) for e in E if e.name.startswith('ESCALIERS')]); lt = chunks(lane, 200); ltt = STRtree(lt); houses = []       # no wall stands on the stairs either
for b in H:
    g = b.g
    if b.near:
        hit = [lt[i] for i in ltt.query(g, predicate='intersects')]
        if hit: g = g.difference(unary_union(hit))
    for p in parts(g.simplify(.3 if b.near else 1.)):
        p = Polygon(p.exterior, [h for h in p.interiors if Polygon(h).area > (9 if b.near else 200)])
        if p.area < 12 or not p.is_valid: continue
        p = shapely.orient_polygons(p); v = shapely.get_coordinates(p); y = ground_at(v)
        if y.max() < -.3: continue
        q = House(); q.g, q.near, q.src = p, b.near, b; q.lo = float(y.min()); q.top = max(float(np.median(y)) + b.h, float(y.max()) + 2.4); houses.append(q)
ht = STRtree([h.g for h in houses]); roofs = np.array([h.top for h in houses]); tar_t = STRtree(carbuf + [E[i].line.buffer(E[i].hw, quad_segs=4) for i in peds])
log(len(houses), 'houses')
def walls(h):
    """for every side of the footprint: where it becomes visible above its neighbour, and whether it looks onto a street"""
    out = []
    for ring in [h.g.exterior, *h.g.interiors]:
        c = np.array(ring.coords); d = np.diff(c, axis=0); l = np.hypot(d[:, 0], d[:, 1]); n = np.stack([d[:, 1], -d[:, 0]], 1) / np.maximum(l, 1e-9)[:, None]; m = (c[1:] + c[:-1]) / 2
        out.append((m, n, l))
    return tuple(np.concatenate([o[k] for o in out]) for k in range(3))
W = [walls(h) for h in houses]; M_ = np.concatenate([w[0] for w in W]); N_ = np.concatenate([w[1] for w in W]); own = np.repeat(np.arange(len(houses)), [len(w[0]) for w in W])
low = np.full(len(M_), -1e3); q = ht.query(shapely.points(M_ + N_ * .55), predicate='within'); ok = own[q[0]] != q[1]; np.maximum.at(low, q[0][ok], roofs[q[1][ok]])
street = np.zeros(len(M_), np.uint8); nr = np.array([h.near for h in houses])[own]; idx = np.nonzero(nr & (low < -500))[0]
for reach, code in ((16., 2), (7.5, 1)):           # 1 = on the pavement (shops), 2 = set back from the street
    ray = shapely.linestrings(np.stack([M_[idx] + N_[idx] * .3, M_[idx] + N_[idx] * reach], 1)); a = tar_t.query(ray, predicate='intersects')[0]; b_ = ht.query(ray, predicate='intersects')[0]
    see = np.zeros(len(idx), bool); see[a] = True; see[b_] = False; street[idx[see]] = code
log('walls', len(M_), 'hidden', int((low > roofs[own] - .4).sum()), 'on a street', int((street > 0).sum()))

# ---------------------------------------------------------------- woods, beaches, rocks: what the ground is made of (0 paved, 1 green, 2 pebbles, 3 rock)
kind = np.zeros_like(land, np.uint8); trees = []; rng, rng2 = np.random.default_rng(7), np.random.default_rng(11); T250, C150, C900 = TOWN.buffer(250), COAST.buffer(150), SHORE.buffer(900).union(HILLS.buffer(600)); shapely.prepare(T250)
kind[((X > 2175) | (Z > 1900)) & ~shapely.contains_xy(T250, X, Z)] = 1                # gardens between the villas of the corniche
solid = STRtree([h.g for h in houses if h.near] + tp)
for f in load('zone_de_vegetation'):
    nat = f['properties']['nature']
    for p in polys(f):
        a, b, c, d = p.bounds
        if c < GX0 or a > gx[-1] or d < GZ0 or b > gz[-1]: continue
        i0, i1 = max(0, int((a - GX0) / S)), min(GNX, int((c - GX0) / S) + 2); j0, j1 = max(0, int((b - GZ0) / S)), min(GNZ, int((d - GZ0) / S) + 2)
        shapely.prepare(p); m = shapely.contains_xy(p, X[j0:j1, i0:i1], Z[j0:j1, i0:i1]); kind[j0:j1, i0:i1][m] = 1
        town = T250.intersects(p); dice = rng if town else rng2
        code = 1 if 'conif' in nat or 'mixte' in nat else 0
        # along the coast road the trees near it, and further off only enough of them for the hills to look wooded
        for q, per in [(p, 26 if nat == 'Haie' else 60)] if town else [(shapely.intersection(p, C150), 75), (shapely.intersection(p, C900.difference(C150)), 260)]:
            if q.is_empty: continue
            a, b, c, d = q.bounds; shapely.prepare(q)
            n = dice.poisson(q.area / (26 if nat == 'Haie' else per)); r = dice.uniform((a, b), (c, d), (int(n * (c-a) * (d-b) / max(q.area, 1)) + 1, 2)); r = r[shapely.contains_xy(q, r[:, 0], r[:, 1])]
            trees += [(x, z, code if dice.random() < .8 else 1 - code) for x, z in r]
# public gardens, and the green strip over the covered river between its two avenues (newer than its entry in the list of places)
parks = [(p, 150) for f in load('zone_d_activite_ou_d_interet') if f['properties']['nature'] == 'Espace public' and str(f['properties']['toponyme']).startswith(('Jardin', 'Parc', 'Square')) for p in polys(f)]
banks = [e.line for e in E if e.name.lower() in ('avenue félix faure', 'boulevard jean jaurès')]
if banks: parks += [(p, 110) for p in parts(unary_union(banks).convex_hull.difference(tar.buffer(5)).difference(house.buffer(3))) if p.area > 300]
for p, per in parks:
    a, b, c, d = p.bounds
    if c < GX0 or a > gx[-1] or d < GZ0 or b > gz[-1] or not TOWN.buffer(100).intersects(p): continue
    i0, i1 = max(0, int((a - GX0) / S)), min(GNX, int((c - GX0) / S) + 2); j0, j1 = max(0, int((b - GZ0) / S)), min(GNZ, int((d - GZ0) / S) + 2)
    shapely.prepare(p); m = shapely.contains_xy(p, X[j0:j1, i0:i1], Z[j0:j1, i0:i1]); kind[j0:j1, i0:i1][m] = 1
    r = rng.uniform((a, b), (c, d), (int((c-a) * (d-b) / per) + 1, 2)); trees += [(x, z, int(rng.choice([0, 0, 1, 2]))) for x, z in r[shapely.contains_xy(p, r[:, 0], r[:, 1])]]
port = (X > 1330) & (X < 1900) & (Z > -690); beach = (X > 3750) & (X < 4500) & (Z > 560); sand = (shore > -25) & (shore < 46) & (land < 4.3) & (K < .25) & ~port
kind[sand & ((X < 1050) | beach)] = 2; kind[sand & (X >= 1050) & ~beach] = 3
steepness = np.hypot(*np.gradient(ndimage.gaussian_filter(land, 1), S)); kind[(steepness > .75) & (kind != 2)] = 3
trees = np.array(trees); g = ground_at(trees[:, :2]); d = np.full(len(trees), 9.); q = solid.query(shapely.points(trees[:, :2]), predicate='dwithin', distance=1.6); d[q[0]] = 0
trees = trees[(d > 1) & (g > 1)]
# nothing grows on the terrace, nor in front of its view: the Baie des Anges lies to the west
_d = trees[:, :2] - TERRACE; _r = np.hypot(*_d.T); _brg = np.degrees(np.arctan2(_d[:, 0], _d[:, 1])) % 360
trees = trees[~((_r < TERRACE_R + 9) | ((_r < 120) & (_brg > 215) & (_brg < 310)))]
for e in E:                                    # none on the stairs of the hill
    if e.name.startswith('ESCALIERS'): trees = trees[shapely.distance(shapely.points(trees[:, :2]), e.line) > e.hw + 1.2]
# the garden of the villa is open, and so is its view: the bay of Beaulieu and its cliffs to the north-east, the one of Villefranche to the west
_d = trees[:, :2] - GARDEN; _r = np.hypot(*_d.T); _brg = np.degrees(np.arctan2(_d[:, 0], _d[:, 1])) % 360
trees = trees[~((_r < GARDEN_R + 12) | ((abs(trees[:, 0] - 5052) < 26) & (trees[:, 1] < -290) & (trees[:, 1] > -372)) | ((_r < 75) & (_brg > 35) & (_brg < 115)))]
# nor anything on the two other rounds, nor before their views: the roadstead of Villefranche from the fort, the town and its bay from the Observatory
for c, R, a0, a1, reach in ((FORT, 12., 35, 200, 170), (DOME, 12., 150, 290, 110)):
    _d = trees[:, :2] - c; _r = np.hypot(*_d.T); _brg = np.degrees(np.arctan2(_d[:, 0], _d[:, 1])) % 360; trees = trees[~((_r < R + 12) | ((_r < reach) & (_brg > a0) & (_brg < a1)))]
# trees and palms along the avenues that have them
ROWS = [('Promenade des Anglais', 2, 13, 1.6), ('Quai des États-Unis', 2, 13, 1.6), ('Boulevard Victor Hugo', 3, 11, 1.3), ('Boulevard Gambetta', 3, 14, 1.3), ('Boulevard Dubouchage', 3, 12, 1.3), ('Boulevard Carabacel', 3, 12, 1.3),
        ('Boulevard Jean Jaurès', 3, 12, 1.4), ('Avenue Félix Faure', 2, 13, 1.5), ('Avenue Jean Médecin', 3, 13, 3.4), ('Boulevard François Grosso', 3, 13, 1.3), ('Boulevard de Cimiez', 3, 13, 1.4), ('Avenue de Verdun', 2, 13, 1.5),
        ('Avenue Thiers', 2, 14, 1.4), ('Avenue Malausséna', 3, 13, 3.2), ('Boulevard Joseph Garnier', 3, 13, 1.4), ('Boulevard Tzarewitch', 3, 13, 1.4), ('Avenue des Diables Bleus', 3, 13, 1.4), ('Boulevard Risso', 3, 13, 1.4), ('Avenue Gallieni', 3, 13, 1.4)]
row = []
for name, code, gap, off in ROWS:
    l = [e for e in E if e.name.lower() == name.lower()]
    if not l: log('no street called', name)
    for e in l:
        for s in np.arange(max(6, getattr(e, 'ta', 0) + 4), e.len - max(6, getattr(e, 'tb', 0) + 4), gap):
            for sd in (-1, 1): p = cross(e, s, e.hw + off)[sd > 0]; row.append((p[0], p[1], code))
row = np.array(row); P = shapely.points(row[:, :2]); bad = np.zeros(len(row), bool); bad[STRtree([h.g for h in houses]).query(P, predicate='dwithin', distance=1.3)[0]] = True; bad[STRtree(carbuf).query(P, predicate='dwithin', distance=.7)[0]] = True
row = row[~bad]; take = []; seen = {}
for r in row:                                 # two carriageways share the trees between them
    k = (int(r[0] // 6), int(r[1] // 6))
    if any(np.hypot(*(np.array(seen[j]) - r[:2])) < 6 for j in ((k[0]+a, k[1]+b) for a in (-1, 0, 1) for b in (-1, 0, 1)) if j in seen): continue
    seen[k] = r[:2]; take.append(r)
trees = np.r_[trees, np.array(take)]; log(len(trees), 'trees,', len(take), 'of them along avenues')

# ---------------------------------------------------------------- a lap through the real streets, for races against the clock
def nearest(lon, lat, pred=lambda e: True):
    p = Point(world(lon, lat)); return min((i for i in cars if pred(E[i])), key=lambda i: E[i].line.distance(p))
def drive(a, b):
    """shortest way from the end of street a to the start of street b, obeying one-way signs"""
    h = [(0., a, 1, None)] + ([] if E[a].one else [(0., a, -1, None)]); back = {}
    while h:
        d, i, w, pr = heapq.heappop(h)
        if (i, w) in back: continue
        back[i, w] = pr
        if i == b and pr is not None:
            out = [(i, w)]
            while back[out[-1]] is not None: out.append(back[out[-1]])
            return out[::-1]
        n = E[i].b if w > 0 else E[i].a; t0 = E[i].p[-1] - E[i].p[-2] if w > 0 else E[i].p[0] - E[i].p[1]
        for j in adj[n]:
            if E[j].ped: continue
            for w2 in ((1,) if E[j].one else (1, -1)):
                if (E[j].a if w2 > 0 else E[j].b) != n or (j == i and w2 == -w): continue
                t1 = E[j].p[1] - E[j].p[0] if w2 > 0 else E[j].p[-2] - E[j].p[-1]; c = float(t0 @ t1) / max(1e-6, np.hypot(*t0) * np.hypot(*t1))
                heapq.heappush(h, (d + E[j].len * (1.5 if E[j].imp > 4 else 1.) + 30 * (1 - c), j, w2, (i, w)))
WAY = [(7.2568, 43.6946), (7.2640, 43.6950), (7.2735, 43.6953), (7.2803, 43.6934), (7.2836, 43.6975), (7.2838, 43.7003), (7.2812, 43.7010), (7.2793, 43.7040), (7.2741, 43.7033), (7.2662, 43.7000), (7.2585, 43.6975), (7.2553, 43.6960)]
way = [nearest(*w, lambda e: e.hw > 2.6) for w in WAY]; lap = []; first = way[0]
for a, b in zip(way, way[1:] + way[:1]):
    if a == b: continue
    r = drive(a, b); lap += r[1:] if lap and lap[-1] == r[0] else r
if lap[0][0] == lap[-1][0]: lap = lap[:-1]
loop = np.concatenate([E[i].p if w > 0 else E[i].p[::-1] for i, w in lap]); loop = loop[np.r_[True, np.hypot(*np.diff(loop, axis=0).T) > .01]]
ring = LineString(np.r_[loop, loop[:1]]); n = int(ring.length / 2); loop = shapely.get_coordinates(shapely.line_interpolate_point(ring, np.arange(n) * ring.length / n)); loop = ndimage.gaussian_filter1d(loop, 2.6, axis=0, mode='wrap')
off = shapely.distance(shapely.points(loop), tar); log('lap', round(ring.length), 'm through', ' > '.join(dict.fromkeys(E[i].name for i, w in lap)), '; off the tarmac at most', round(off.max(), 1), 'm')

# ---------------------------------------------------------------- the file. Little endian; every block is: 4 letters, unpacked size, packed size, zlib data
def block(tag, *parts_): b = b''.join(p if isinstance(p, bytes) else p.tobytes() for p in parts_); z = zlib.compress(b, 9); f.write(tag.encode() + struct.pack('<II', len(b), len(z)) + z); log(tag, len(b) // 1024, 'kB ->', len(z) // 1024)
def delta(a): a = np.round(a * 100).astype(np.int32); d = a.copy(); d[:, 1:] -= a[:, :-1]; d[1:, 0] -= a[:-1, 0]; return np.clip(d, -32768, 32767).astype('<i2')
os.makedirs(os.path.dirname(os.path.abspath(OUT)), exist_ok=True); f = open(OUT, 'wb'); f.write(b'NICE' + struct.pack('<I', 1))
def i32(v): return np.round(np.asarray(v) * 100).astype('<i4')
gate = [n for n in range(len(NP)) if deg[n] == 1 and TOWN.exterior.distance(Point(NP[n])) < 2.5]
block('NODE', np.c_[i32(NP), [1 if n in set(gate) else 0 for n in range(len(NP))]].astype('<i4'))
names = sorted({e.name for e in E}); ni = {n: k for k, n in enumerate(names)}
block('NAME', b''.join(n.encode() + b'\0' for n in names))
rec = [struct.pack('<IIHHHHHBBBB', e.a, e.b, ni[e.name], len(e.p), round(e.hw * 100), round(100 * min(getattr(e, 'ta', 0), 600)), round(100 * min(getattr(e, 'tb', 0), 600)), e.lanes, e.imp, e.one | e.ped << 1 | e.dual << 2 | e.round << 3, 0) for e in E]
block('EDGE', *rec); block('LINE', *[i32(e.p) for e in E])
block('LAND', struct.pack('<fffII', GX0, GZ0, S, GNX, GNZ), delta(land)); block('KIND', kind); block('WIDE', struct.pack('<fI', FS, FN), delta(far))
out = []; pts = 0
for (i, j), (v, a, b) in sorted(tiles.items()):
    ox, oz = -4096 + i * TILE, -4096 + j * TILE; v = np.array(v); r = np.zeros(len(v), [('x', '<i2'), ('z', '<i2'), ('e', '<u2'), ('s', '<u2'), ('d', '<i2'), ('k', '<u2')])
    r['x'] = np.round((v[:, 0] - ox) * 100); r['z'] = np.round((v[:, 1] - oz) * 100); r['e'] = v[:, 2]; r['s'] = np.round(v[:, 3] * 100); r['d'] = np.round(v[:, 4] * 100); r['k'] = v[:, 5]
    walkway = r['k'] == K_WALK; r['d'][walkway] = np.round(r['d'][walkway] / 5) * 5; junc = r['k'] == K_JUNCTION; r['s'][junc] = 0
    u, ix = np.unique(r, return_inverse=True); t = np.r_[np.array(a, int), np.array(b, int)]; t = ix[t] if len(t) else t; pts += len(u)
    assert len(u) < 65536; out.append(struct.pack('<ffIII', ox, oz, len(u), len(a), len(b)) + u.tobytes() + t.astype('<u2').tobytes())
block('ROAD', struct.pack('<I', len(out)), *out); log(pts, 'road points')
block('KERB', struct.pack('<I', len(kerbs)), *[struct.pack('<I', len(c)) + i32(c).tobytes() for c in kerbs])
out = []; k = 0
for h, w in zip(houses, W):
    b = h.src; p = h.g; n = len(w[0]); v = np.concatenate([np.array(r.coords)[:-1] for r in [p.exterior, *p.interiors]]); rings = [len(r.coords) - 1 for r in [p.exterior, *p.interiors]]; c = v.mean(0)
    lo_ = np.where(low[k:k+n] > -500, np.maximum(low[k:k+n], h.lo - 1), h.lo - 1); hid = low[k:k+n] > h.top - .4; fl = street[k:k+n] | (hid << 2).astype(np.uint8); k += n
    inset = Polygon(); rise = 0.; tiled = b.h < 27 and p.area < 1500 and b.nat in ('Indifférenciée', 'Eglise', 'Chapelle', 'Château') and h.near
    if tiled and p.area > 30:
        r = min(3.6, .42 * math.sqrt(p.area) * .8)
        for q_ in (r, r * .6, r * .35):
            inset = p.buffer(-q_, join_style='mitre').simplify(.15)
            if inset.geom_type == 'Polygon' and not inset.is_empty and inset.area > .12 * p.area and inset.is_valid: rise = q_ * .38; break
            inset = Polygon()
    if rise:
        rim = p.difference(inset); vv, tri = [], []
        for part in parts(rim): a, t = triangulate(part); tri.append(t + sum(map(len, vv))); vv.append(a)
        a, t = triangulate(inset); tri.append(t + sum(map(len, vv))); vv.append(a); vv = np.concatenate(vv); up = (shapely.distance(shapely.points(vv), p.exterior) > .1) & np.array([all(Polygon(hh).distance(Point(x)) > .1 for hh in p.interiors) for x in vv], bool)
    else: vv, tri = triangulate(p); tri = [tri]; up = np.zeros(len(vv), bool)
    tri = np.concatenate(tri); vu, ix = np.unique(np.c_[np.round((vv - c) * 100), up].astype(int), axis=0, return_inverse=True); tri = ix.ravel()[tri]
    nat = {'Eglise': 1, 'Chapelle': 1, 'Château': 2, 'Industriel, agricole ou commercial': 3}.get(b.nat, 0); use = {'Commercial et services': 1, 'Annexe': 2, 'Religieux': 3, 'Industriel': 4, 'Sportif': 5}.get(b.use, 0)
    out.append(struct.pack('<iihhHBBBBBBHH', *i32(c), round(h.lo * 20), round(h.top * 20), round(rise * 100), min(b.fl, 60), h.near | (rise > 0) << 1, nat, use, len(rings), 0, len(vu), len(tri)) + np.array(rings, '<u2').tobytes()
               + np.round((v - c) * 100).astype('<i2').tobytes() + np.round(np.clip(lo_, -50, 1500) * 20).astype('<i2').tobytes() + fl.astype('u1').tobytes() + vu.astype('<i2').tobytes() + tri.astype('<u2').tobytes())
block('HOUS', struct.pack('<I', len(out)), *out)
block('TREE', np.c_[i32(trees[:, :2]), trees[:, 2].astype(int)].astype('<i4')); block('LOOP', i32(loop)); block('AREA', i32(np.array(WALL.exterior.coords)[:-1])); block('ISLE', *[struct.pack('<I', len(q.coords) - 1) + i32(np.array(q.coords)[:-1]).tobytes() for q in WALL.interiors])
f.close(); log('wrote', OUT, os.path.getsize(OUT) // 1024, 'kB')
