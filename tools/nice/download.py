#!/usr/bin/env python3
"""Downloads what build_map.py needs from the French mapping agency (IGN, Licence Ouverte 2.0).
   python3 tools/nice/download.py <folder>
BD TOPO roads, buildings, woods, water and coast, and the LiDAR HD ground model at 2 m."""
import concurrent.futures as cf, json, os, sys, urllib.parse, urllib.request
import numpy as np

OUT = sys.argv[1]; os.makedirs(OUT, exist_ok=True)
BBOX = '7.195,43.660,7.370,43.740,EPSG:4326'
LAYERS = ['troncon_de_route', 'batiment', 'zone_de_vegetation', 'surface_hydrographique',
          'troncon_de_voie_ferree', 'construction_ponctuelle', 'terrain_de_sport', 'cimetiere', 'zone_d_activite_ou_d_interet']

def fetch(url, timeout, tries=5):
    for k in range(tries):                                  # the IGN servers cut long answers now and then
        try: return urllib.request.urlopen(url, timeout=timeout).read()
        except Exception:
            if k == tries - 1: raise

def layer(name):
    feats, start = [], 0
    while True:
        q = dict(SERVICE='WFS', VERSION='2.0.0', REQUEST='GetFeature', TYPENAMES='BDTOPO_V3:' + name, BBOX=BBOX,
                 SRSNAME='EPSG:2154', COUNT=5000, STARTINDEX=start, OUTPUTFORMAT='application/json', SORTBY='cleabs')
        part = json.loads(fetch('https://data.geopf.fr/wfs/ows?' + urllib.parse.urlencode(q), 180))['features']
        feats += part; start += 5000
        if len(part) < 5000: break
    json.dump(feats, open(os.path.join(OUT, name + '.json'), 'w'))
    return f'{name}: {len(feats)}'

X0, Y0, N, TILES_X = 1038500, 6293500, 2000, 4          # Lambert-93 corner of the ground model, points per 4 km tile, tiles from west to east (the last ones are for the coast road)
def ground(t):
    i, j = t; x, y = X0 + i * 4000, Y0 + j * 4000
    q = dict(SERVICE='WMS', VERSION='1.3.0', REQUEST='GetMap', LAYERS='IGNF_LIDAR-HD_MNT_ELEVATION.ELEVATIONGRIDCOVERAGE.WGS84G',
             STYLES='', CRS='EPSG:2154', BBOX=f'{x},{y},{x+4000},{y+4000}', WIDTH=N, HEIGHT=N, FORMAT='image/x-bil;bits=32')
    b = fetch('https://data.geopf.fr/wms-r/wms?' + urllib.parse.urlencode(q), 300)
    return i, j, np.frombuffer(b, '<f4').reshape(N, N)[::-1]

with cf.ThreadPoolExecutor(4) as ex:
    for line in ex.map(layer, LAYERS): print(line, flush=True)
    dem = np.full((3 * N, TILES_X * N), -9999., 'f4')
    for i, j, a in ex.map(ground, [(i, j) for i in range(TILES_X) for j in range(3)]): dem[j*N:(j+1)*N, i*N:(i+1)*N] = a
np.save(os.path.join(OUT, 'dem_l93_2m.npy'), dem); print('ground model', dem.shape)
