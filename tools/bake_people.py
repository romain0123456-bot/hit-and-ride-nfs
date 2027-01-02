#!/usr/bin/env python3
"""Makes the people of the town from Microsoft's Rocketbox avatars (MIT licence, see CREDITS.md).

  git clone https://github.com/microsoft/Microsoft-Rocketbox.git <folder>     (only once; it is large)
  pip install bpy numpy pillow
  python3 -I tools/bake_people.py <folder>            writes assets/people/people.bin and atlas.png

The game draws them as it did the old ones: one ready-made mesh per moment of the walk, no bones at run time.
So the bones are followed here, once: 24 moments of a walk, one of standing about, one of sitting at a table,
each person in two finenesses. The result is part of the repository; this only runs again to change the people."""
import os, struct, sys
import numpy as np
import bpy
from mathutils import Vector
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, '..', 'assets', 'people')
# women and men in turn, so that two who walk together are rarely alike; the order is the number the game knows them by
PEOPLE = ['Female_Adult_01', 'Male_Adult_01', 'Female_Adult_03', 'Male_Adult_03', 'Female_Adult_05', 'Male_Adult_04', 'Female_Adult_07', 'Male_Adult_06',
          'Female_Adult_09', 'Male_Adult_07', 'Female_Adult_12', 'Male_Adult_09', 'Female_Adult_15', 'Male_Adult_10', 'Female_Adult_17', 'Male_Adult_12']
WALKS = {'f': ('f_walk_neutral_01', 'f_walk_stroll_01'), 'm': ('m_walk_neutral_01', 'm_walk_stroll_01')}
FRAMES, TRIS = 24, (2800, 760)                   # moments of a walk; triangles of a near and a far person
CELL_W, CELL_H, COLS = 768, 512, 4               # each person's corner of the one picture: body left, head above hair on the right


def load(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    return [o for o in bpy.data.objects if o not in before]


def anim(root, name):
    for folder in ('all_animations_max_motextr_static', 'all_animations_max_motextr_xy'):
        path = os.path.join(root, 'Assets', 'Animations', folder, name + '.max.fbx')
        if os.path.exists(path):
            objs = load(path)
            arm = next(o for o in objs if o.type == 'ARMATURE')
            span = arm.animation_data.action.frame_range
            return arm, objs, float(span[0]), float(span[1])
    sys.exit('no animation ' + name)


def at(t):
    bpy.context.scene.frame_set(int(t), subframe=t - int(t))
    bpy.context.view_layer.update()


def follow(arm, src):
    """Every bone of the person turns as the same bone of the actor does; the hips also go where the actor's go."""
    ratio = (arm.matrix_world @ arm.data.bones['Bip01 Pelvis'].head_local).z
    ratio /= max(1e-4, (src.matrix_world @ src.data.bones['Bip01 Pelvis'].head_local).z)
    for pb in arm.pose.bones:
        while pb.constraints: pb.constraints.remove(pb.constraints[0])
        if pb.name in src.pose.bones:
            c = pb.constraints.new('COPY_ROTATION'); c.target = src; c.subtarget = pb.name
    hips = arm.pose.bones['Bip01 Pelvis']
    c = hips.constraints.new('COPY_LOCATION'); c.target = src; c.subtarget = 'Bip01 Pelvis'
    return ratio


def pelvis(src):
    return (src.matrix_world @ src.pose.bones['Bip01 Pelvis'].head).copy()


def thin(obj, tris):
    copy = obj.copy(); copy.data = obj.data.copy(); bpy.context.collection.objects.link(copy)
    for m in list(copy.modifiers): copy.modifiers.remove(m)
    copy.data.calc_loop_triangles()
    d = copy.modifiers.new('thin', 'DECIMATE'); d.ratio = min(1.0, tris / len(copy.data.loop_triangles)); d.use_collapse_triangulate = True
    bpy.context.view_layer.objects.active = copy
    bpy.ops.object.modifier_apply(modifier='thin')
    a = copy.modifiers.new('bones', 'ARMATURE'); a.object = obj.find_armature() or obj.parent
    return copy


def cells(materials):
    """Where each of the three pictures of a person goes, in the person's corner: x, y, width, height."""
    where = []
    for m in materials:
        n = m.name.lower()
        where.append((0, 0, 512, 512) if 'body' in n else (512, 0, 256, 256) if 'head' in n else (512, 256, 256, 256))
    return where


def paint(atlas, root, name, materials, corner):
    folder = os.path.join(root, 'Assets', 'Avatars', 'Adults', name, 'Textures')
    for m, (x, y, w, h) in zip(materials, cells(materials)):
        kind = 'body' if 'body' in m.name.lower() else 'head' if 'head' in m.name.lower() else 'opacity'
        file = next(f for f in os.listdir(folder) if f.endswith(kind + '_color.tga'))
        pic = Image.open(os.path.join(folder, file)).convert('RGBA').resize((w, h), Image.LANCZOS)
        px = np.array(pic)
        if kind != 'opacity':
            px[..., 3] = 255
        else:                                     # the colour under the holes is the colour of the nearest hair, or the small pictures get dark edges
            solid = px[..., 3] > 96
            rgb = px[..., :3].astype(np.float32) * solid[..., None]; got = solid.copy()
            for _ in range(48):
                s = np.zeros_like(rgb); n = np.zeros(got.shape, np.float32)
                for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    s += np.roll(rgb * got[..., None], (dy, dx), (0, 1)); n += np.roll(got, (dy, dx), (0, 1))
                new = ~got & (n > 0); rgb[new] = s[new] / n[new][:, None]; got |= new
            px[..., :3] = rgb.astype(np.uint8)
        atlas.paste(Image.fromarray(px), (corner[0] + x, corner[1] + y))


def corners(obj, materials, corner, size):
    """One vertex of the game for every pair of a point and a place on the picture."""
    me = obj.data; me.calc_loop_triangles(); uv = me.uv_layers.active.data; where = cells(materials)
    seen, points, places, index = {}, [], [], []
    for t in me.loop_triangles:
        x, y, w, h = where[t.material_index]
        for v, l in zip(t.vertices, t.loops):
            u, q = uv[l].uv.x, uv[l].uv.y
            u, q = min(max(u, 0.0), 1.0), min(max(q, 0.0), 1.0)
            place = ((corner[0] + x + .5 + u * (w - 1)) / size[0], (corner[1] + y + .5 + (1 - q) * (h - 1)) / size[1])
            key = (v, round(place[0] * 8192), round(place[1] * 8192))
            if key not in seen:
                seen[key] = len(points); points.append(v); places.append(place)
            index.append(seen[key])
    assert len(points) < 65536
    return np.array(points), np.array(places, np.float32), np.array(index, np.uint16)


def posed(obj, points):
    """Where every vertex is now, in metres, and which way it faces."""
    dg = bpy.context.evaluated_depsgraph_get(); ev = obj.evaluated_get(dg); me = ev.to_mesh()
    n = len(me.vertices); co = np.empty(n * 3, np.float32); no = np.empty(n * 3, np.float32)
    me.vertices.foreach_get('co', co); me.vertex_normals.foreach_get('vector', no)
    M = np.array(ev.matrix_world, np.float64); ev.to_mesh_clear()
    co = co.reshape(-1, 3)[points] @ M[:3, :3].T + M[:3, 3]
    no = no.reshape(-1, 3)[points] @ np.linalg.inv(M[:3, :3])
    no /= np.maximum(np.linalg.norm(no, axis=1, keepdims=True), 1e-9)
    return co, no


def game(v):                                      # Blender (z up, faces -y) to the game (y up, faces +z)
    return np.stack([v[..., 0], v[..., 2], -v[..., 1]], -1)


def person(root, number, name, atlas):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sex = name[0].lower(); corner = (number % COLS * CELL_W, number // COLS * CELL_H); size = atlas.size
    objs = load(os.path.join(root, 'Assets', 'Avatars', 'Adults', name, 'Export', name + '.fbx'))
    arm = next(o for o in objs if o.type == 'ARMATURE'); mesh = next(o for o in objs if o.type == 'MESH')
    for o in (arm, mesh): o.animation_data_clear()
    materials = list(mesh.data.materials)
    paint(atlas, root, name, materials, corner)
    levels = []
    for tris in TRIS:
        o = thin(mesh, tris)
        for m in o.modifiers:
            if m.type == 'ARMATURE': m.object = arm
        levels.append((o,) + corners(o, materials, corner, size))
    mesh.hide_viewport = True

    frames = [[] for _ in levels]                  # per fineness: (positions, normals) in the game's axes

    def take(shift):
        for k, (o, points, _, _) in enumerate(levels):
            co, no = posed(o, points)
            frames[k].append((game(co + shift), game(no)))

    # ---- the walk: one stride, the drift forwards taken out
    walk = WALKS[sex][(number // 4) % 2]
    src, extra, a, b = anim(root, walk); ratio = follow(arm, src)
    src.scale = [s * ratio for s in src.scale]      # the actor is made as tall as the person
    helper = next((o for o in extra if o.name.startswith('MotionExtractionHelper')), None)
    at(a); p0 = pelvis(src); h0 = helper.matrix_world.translation.copy() if helper else Vector()
    at(b); p1 = pelvis(src); h1 = helper.matrix_world.translation.copy() if helper else Vector()
    drift = p1 - p0; carried = (h1 - h0) * (ratio if helper and helper.parent is None else 1)
    stride = max(Vector((drift.x, drift.y)).length, Vector((carried.x, carried.y)).length)
    hips = []
    for i in range(FRAMES):
        at(a + (b - a) * i / FRAMES); hips.append(pelvis(src) - drift * (i / FRAMES))
    mid = sum(hips, Vector()) / len(hips); low = 1e9
    for i in range(FRAMES):
        at(a + (b - a) * i / FRAMES)
        co, _ = posed(levels[0][0], levels[0][1]); low = min(low, co[:, 2].min())
    for i in range(FRAMES):
        at(a + (b - a) * i / FRAMES)
        back = drift * (i / FRAMES)
        take(np.array([-mid.x - back.x, -mid.y - back.y, -low]))
    for o in extra: bpy.data.objects.remove(o)

    # ---- standing about
    src, extra, a, b = anim(root, sex + '_idle_neutral_01'); ratio = follow(arm, src); src.scale = [s * ratio for s in src.scale]
    at(a + (b - a) * (.13 * number % 1)); p = pelvis(src); co, _ = posed(levels[0][0], levels[0][1])
    take(np.array([-p.x, -p.y, -co[:, 2].min()]))
    for o in extra: bpy.data.objects.remove(o)

    # ---- sitting at a table: the hips land where the game's chairs are
    src, extra, a, b = anim(root, sex + '_sit_table_idle_neutral_01'); ratio = follow(arm, src); src.scale = [s * ratio for s in src.scale]
    at(a + (b - a) * (.29 * number % 1)); p = pelvis(src)
    take(np.array([-p.x, -p.y, .58 - p.z]))
    for o in extra: bpy.data.objects.remove(o)

    tall = frames[0][FRAMES][0][:, 1].max()
    print(f'{number:2d} {name}: stride {stride:.2f} m, height {tall:.2f} m, ' + ', '.join(f'{len(l[3]) // 3} triangles / {len(l[1])} vertices' for l in levels))
    return stride, levels, frames


def main(root):
    os.makedirs(OUT, exist_ok=True)
    atlas = Image.new('RGBA', (CELL_W * COLS, CELL_H * ((len(PEOPLE) + COLS - 1) // COLS)), (0, 0, 0, 255))
    out = [b'PPL1', struct.pack('<III', len(PEOPLE), FRAMES, len(TRIS))]
    for number, name in enumerate(PEOPLE):
        stride, levels, frames = person(root, number, name, atlas)
        out.append(struct.pack('<f', stride))
        for (o, points, places, index), moments in zip(levels, frames):
            out.append(struct.pack('<II', len(points), len(index)))
            out.append(np.round(places * 65535).astype('<u2').tobytes()); out.append(index.astype('<u2').tobytes())
            for co, no in moments:
                out.append(np.round(co * 1000).astype('<i2').tobytes())
                out.append(np.round(no * 127).astype('<i1').tobytes())
    open(os.path.join(OUT, 'people.bin'), 'wb').write(b''.join(out))
    atlas.save(os.path.join(OUT, 'atlas.png'), optimize=True)
    print('written', {f: os.path.getsize(os.path.join(OUT, f)) for f in ('people.bin', 'atlas.png')})


if __name__ == '__main__':
    main(os.path.abspath(sys.argv[1]))
