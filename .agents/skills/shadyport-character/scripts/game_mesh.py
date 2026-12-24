"""Joins the approved parts into the one mesh of the game and exports it.
blender -b --factory-startup <dressed>.blend --python-exit-code 1 -P game_mesh.py -- <parts>.json <out folder>
parts.json: {"name": "SK_New", "eye": [x, y, z], "parts": {"<object>": {"slot": "Outfit|Skin|Detail", "roughness": 0.6, "box": [u, v, width, height]}}}
box places the texture of a small part in the shared Detail sheet. Without it the layout of the part is kept. eye is the centre of the left eyeball in metres.
Writes <name>.blend, <name>.fbx and export.json, and refuses a character that breaks a rule of the game."""
import json
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix

sys.path.insert(0, str(Path(__file__).resolve().parent))
from body import *

spec, out = args()[:2]
spec, out = json.loads(Path(spec).read_text(encoding='utf8')), Path(out).resolve()
out.mkdir(parents=True, exist_ok=True)
D, name = bpy.data.objects, spec['name']
arm = rig()
arm.data.pose_position = 'REST'
bpy.context.view_layer.update()
crown = max(points(D[n])[:, 2].max() for n, p in spec['parts'].items() if p['slot'] == 'Skin')
slots = {k: bpy.data.materials.new(f'{name[3:]}_{k}') for k in ('Outfit', 'Skin', 'Detail')}


def paint_sheet(ob):
    """Second layout, for paints, scars and tattoos: the face unrolled round the head. The same sheet as Raven, so her numbers serve."""
    P, uv = like_raven(points(ob), arm, crown, spec['eye']), np.tile([.001, .999], (len(ob.data.loops), 1))
    x = (np.arctan2(P[:, 0], -(P[:, 1] - .020)) * 650 + 1138) * .9 / 2048
    y = ((1.735 - P[:, 2]) * 10000 + 20) * .9 / 2048
    n = 0
    for p in ob.data.polygons:
        v = list(p.vertices)
        if P[v, 2].min() > 1.5 and np.ptp(x[v]) < .3 and min(x[v].min(), y[v].min()) > 0 and max(x[v].max(), y[v].max()) < 1:
            uv[list(p.loop_indices)] = np.c_[x[v], 1 - y[v]]
            n += 1
    print('MESH faces on the paint sheet', n)
    return uv


parts = []
for n, p in sorted(spec['parts'].items(), key=lambda q: list(slots).index(q[1]['slot'])):
    ob = D[n]
    me = ob.data
    if me.users > 1:
        me = ob.data = me.copy()
    normals = np.array([c.vector[:] for c in me.corner_normals]) @ np.linalg.inv(np.array(ob.matrix_world.to_3x3()))
    uv = np.empty(len(me.loops) * 2)
    me.uv_layers[0].data.foreach_get('uv', uv)
    uv = uv.reshape(-1, 2)
    if 'box' in p:
        uv = np.clip(uv, .004, .996) * p['box'][2:] + p['box'][:2]
    old = me.uv_layers.get('Layers')
    if old:
        lay = np.empty(len(me.loops) * 2)
        old.data.foreach_get('uv', lay)
    else:
        lay = paint_sheet(ob) if p['slot'] == 'Skin' else np.tile([.001, .999], (len(me.loops), 1))
    while len(me.uv_layers):
        me.uv_layers.remove(me.uv_layers[0])
    for k, a in (('UVMap', uv), ('Layers', lay)):
        me.uv_layers.new(name=k).data.foreach_set('uv', np.asarray(a, 'f').ravel())
    me.uv_layers[0].active = me.uv_layers[0].active_render = True
    for a in list(me.color_attributes):
        me.color_attributes.remove(a)
    c = me.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER')          # red is the roughness of the part
    c.data.foreach_set('color', np.tile(np.array([p.get('roughness', .6), 1, 1, 1], 'f'), len(me.loops)))
    me.materials.clear()
    me.materials.append(slots[p['slot']])
    me.polygons.foreach_set('material_index', np.zeros(len(me.polygons), 'i'))
    M = ob.matrix_world.copy()
    ob.modifiers.clear()
    ob.parent = None
    ob.matrix_world = Matrix()
    me.transform(M)
    normals /= np.linalg.norm(normals, axis=1)[:, None]
    me.normals_split_custom_set(normals.tolist())
    if 'covered' not in me.attributes:          # joining drops what the first part lacks
        me.attributes.new('covered', 'BOOLEAN', 'POINT')
    parts.append(ob)
only(parts[0])
for o in parts[1:]:
    o.hide_set(False)
    o.select_set(True)
bpy.ops.object.join()
ob = parts[0]
ob.name = ob.data.name = name
arm.name = arm.data.name = 'root'
for g in [g for g in ob.vertex_groups if g.name not in arm.data.bones]:
    ob.vertex_groups.remove(g)
W = weights(ob)
lost = np.flatnonzero(W.sum(1) < .5)
if len(lost):
    raise SystemExit(f'{len(lost)} points without a bone, the first near {points(ob)[lost[0]].round(3)}')
set_weights(ob, W, range(len(W)))
ob.modifiers.new('Armature', 'ARMATURE').object = arm
ob.parent = arm
ob.matrix_parent_inverse = arm.matrix_world.inverted()
ob.data.calc_loop_triangles()
facts = dict(triangles=len(ob.data.loop_triangles), points=len(ob.data.vertices), slots=[m.name for m in ob.data.materials], bones=len(arm.data.bones),
             most_bones_on_a_point=max(len(v.groups) for v in ob.data.vertices), size=[round(x, 3) for x in ob.dimensions],
             triangles_by_slot=np.bincount([t.material_index for t in ob.data.loop_triangles], minlength=3).tolist())
print('MESH', json.dumps(facts))
if facts['triangles'] > BUDGET or facts['bones'] != 88 or facts['most_bones_on_a_point'] > 4 or len(facts['slots']) != 3:
    raise SystemExit(f'refused: at most {BUDGET} triangles, 88 bones, 4 bones on a point and three slots')
for o in [o for o in D if o not in (ob, arm)]:       # the file of the game holds the character and nothing else
    D.remove(o)
bpy.ops.outliner.orphans_purge(do_recursive=True)
(out / 'export.json').write_text(json.dumps(facts, indent=1), encoding='utf8')
bpy.ops.wm.save_as_mainfile(filepath=str(out / f'{name}.blend'), copy=True)
export(ob, arm, out / f'{name}.fbx')
