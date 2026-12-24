"""Raven's scalp as thin layers, for hair too short for locks: slot Hair_Scalp is the shade on the skin, Hair_Cards the short hair.
The height of each shell goes in the second value of Tone. The plain scalp under the Mullet and the Boxer comes out as SM_Scalp.
blender -b --factory-startup --python-exit-code 1 -P scalp_shells.py -- <out folder>     -> SM_Scalp, SM_Shave and SM_Short, four levels each"""
import sys
from pathlib import Path
import bpy
import numpy as np

z, out = np.load(Path(__file__).resolve().parent / 'raven_scalp.npz'), Path(sys.argv[sys.argv.index('--') + 1]).resolve()
out.mkdir(parents=True, exist_ok=True)
for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
slots = [bpy.data.materials.new(n) for n in ('Hair_Cards', 'Hair_Scalp')]
SHELLS = dict(Scalp=[[]] * 4, Shave=[[]] * 4, Short=[[.0, .2, .4, .6, .8], [.0, .3, .6], [.0, .5], [.0]])
for lv in range(4):
    V, N, W, F = (z[f'{k}{lv}'].astype(float) for k in 'VNUF')
    F = F.astype(int)
    for name, heights in SHELLS.items():
        P, M, U, T, Q, S = [], [], [], [], [], []
        for j, x in enumerate([None] + heights[lv]):
            lift = 0 if name == 'Scalp' else .00015 if x is None else .0003 + .0021 * x
            P.append(V + N * lift)
            M.append(N)
            U.append(W)
            T.append(np.tile([.42, 1.] if name == 'Scalp' else [1., x or 0], (len(V), 1)))      # the plain scalp counts as dark hair in shade
            Q.append(F + len(V) * j)
            S += [int(x is None)] * len(F)
        P, M, U, T, Q = map(np.vstack, (P, M, U, T, Q))
        me = bpy.data.meshes.new(name)
        me.from_pydata(P.tolist(), [], Q.tolist())
        at = np.empty(len(me.loops), int)
        me.loops.foreach_get('vertex_index', at)
        for n, q in (('UVMap', U), ('Tone', T)):
            me.uv_layers.new(name=n).data.foreach_set('uv', q[at].astype('f').ravel())
        for q in slots if name == 'Short' else slots[1:]:
            me.materials.append(q)
        if name == 'Short':
            me.polygons.foreach_set('material_index', np.array(S, 'i'))
        me.polygons.foreach_set('use_smooth', np.ones(len(Q), bool))
        me.normals_split_custom_set_from_vertices(M.tolist())
        ob = bpy.data.objects.new(f'SM_{name}' + (f'_{lv}' if lv else ''), me)
        bpy.context.collection.objects.link(ob)
        bpy.ops.object.select_all(action='DESELECT')
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.export_scene.fbx(filepath=str(out / f'{ob.name}.fbx'), use_selection=True, axis_forward='-Z', axis_up='Y', mesh_smooth_type='FACE', use_tspace=True, add_leaf_bones=False)
        print('SCALP', ob.name, len(Q), 'triangles')
        bpy.data.objects.remove(ob)
