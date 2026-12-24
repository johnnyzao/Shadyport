"""Four levels of a cut to FBX, with the open air around every point baked into the second UV set.
blender -b --factory-startup --python-exit-code 1 -P export_locks.py -- <prefix of the .npz levels> <head.npz> <out folder> <Name> [scalp .fbx for levels 0,1,2,3] [--light-roots]
Writes SM_<Name>.fbx, _1, _2 and _3. --light-roots lifts the shade where long locks
are born, for Hush. Two-tone cuts carry T, which locks are dark, and it goes along by itself. Slots: Hair_Cards, and Hair_Scalp when a painted scalp is given."""
import bpy, sys
import numpy as np
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree

LIGHT = '--light-roots' in sys.argv
prefix, head, out, name, *scalps = [a for a in sys.argv[sys.argv.index('--') + 1:] if a != '--light-roots']
Path(out).mkdir(parents=True, exist_ok=True)
unit = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
h, z0 = np.load(head), np.load(f'{prefix}0.npz')
tree = BVHTree.FromPolygons(np.vstack([z0['V'], h['P'] / 100]).tolist(), np.vstack([z0['F'], h['T'] + len(z0['V'])]).tolist())
k = np.arange(40) + .5
ph, cz = np.pi * (1 + 5 ** .5) * k, 1 - k / 40
DOME = np.c_[np.sqrt(1 - cz ** 2) * np.cos(ph), np.sqrt(1 - cz ** 2) * np.sin(ph), cz]


def air(V, N):
    """Open air within 5 cm, softened by distance."""
    o = np.empty(len(V))
    for i, (p, n) in enumerate(zip(V, N)):
        a = unit(np.cross(n, [0, 0, 1.] if abs(n[2]) < .9 else [1., 0, 0]))
        hits = [tree.ray_cast(Vector(p + n * .0012), Vector(d), .05) for d in DOME @ np.stack([a, np.cross(n, a), n])]
        o[i] = np.mean([1. if r[0] is None else (r[3] / .05) ** .7 for r in hits])
    return o


def soften(A, F):
    for _ in range(4):
        s, c = A * 2, np.full(len(A), 2.)
        for i, j in ((0, 1), (1, 2), (2, 0)):
            for a, b in ((i, j), (j, i)):
                np.add.at(s, F[:, a], A[F[:, b]])
                np.add.at(c, F[:, a], 1)
        A = s / c
    return A


cards = bpy.data.materials.new('Hair_Cards')
for lv in range(4):
    z = np.load(f'{prefix}{lv}.npz')
    V, N, U, F = (z[c] for c in 'VNUF')
    dark = z['T'] if 'T' in z.files else np.zeros(len(V))
    N = unit(N)
    A = z['A'] if 'A' in z.files else soften(air(V, N), F)     # beards bring their own shade
    if LIGHT:
        root = np.clip((U[:, 1] - .80) / .14, 0, 1)
        A = np.maximum(.27 + .73 * np.clip(A, 0, 1), .62 * root * root * (3 - 2 * root))
    me = bpy.data.meshes.new('locks')
    me.from_pydata(V.tolist(), [], F.tolist())
    loops = np.empty(len(me.loops), int)
    me.loops.foreach_get('vertex_index', loops)
    for n, x in (('UVMap', U), ('Tone', np.c_[A, dark])):
        me.uv_layers.new(name=n).data.foreach_set('uv', x[loops].astype('f').ravel())
    me.materials.append(cards)
    me.polygons.foreach_set('use_smooth', np.ones(len(F), bool))
    me.normals_split_custom_set_from_vertices(N.tolist())
    ob = bpy.data.objects.new('locks', me)
    bpy.context.collection.objects.link(ob)
    bpy.ops.object.select_all(action='DESELECT')
    if scalps:
        old = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=str(Path(scalps[min(lv, len(scalps) - 1)]).resolve()))
        cap = [o for o in bpy.data.objects if o not in old and o.type == 'MESH'][0]
        bpy.ops.object.select_all(action='DESELECT')
        cap.select_set(True)
        bpy.context.view_layer.objects.active = cap
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        cap.data.materials.clear()
        cap.data.materials.append(bpy.data.materials.get('Hair_Scalp') or bpy.data.materials.new('Hair_Scalp'))
        cap.data.polygons.foreach_set('material_index', np.zeros(len(cap.data.polygons), 'i'))
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    if scalps:
        bpy.ops.object.join()
    ob.name = ob.data.name = f'SM_{name}' + (f'_{lv}' if lv else '')
    print('LEVEL', lv, 'triangles', len(ob.data.polygons), 'air', A.min().round(2), np.median(A).round(2), [m.name for m in ob.data.materials])
    bpy.ops.export_scene.fbx(filepath=str((Path(out) / f'{ob.name}.fbx').resolve()), use_selection=True, axis_forward='-Z', axis_up='Y', mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False)
    bpy.data.objects.remove(ob)
