"""blender -b <id>.blend --python-exit-code 1 -P export_prop.py. Writes fbx/ and fbx/triangles.json beside the .blend.

prop.json "meshes" says which meshes the game gets. "" is the closed piece in one component, without the
faces listed in "hide". The others split the piece into what stays and what moves, each with its own pivot.
"""
import json
import os
import bpy

D = os.path.dirname(bpy.data.filepath)
S = json.load(open(D + '/prop.json', encoding='utf-8'))
R = json.load(open(os.path.join(D, S.get('sheet', '.'), 'regions.json')))
N, ID, out = S.get('atlas', 1024), S['id'], {}
os.makedirs(D + '/fbx', exist_ok=True)
bpy.context.scene.unit_settings.scale_length = 1
bpy.context.view_layer.update()
parts = sorted(o.name[len(f'SM_{ID}_'):-5] for o in bpy.data.objects if o.name.endswith('_LOD0'))


def region(me, p):
    layer, k = me.uv_layers[0].data, len(p.loop_indices)
    u = sum(layer[i].uv.x for i in p.loop_indices)/k*N
    v = (1 - sum(layer[i].uv.y for i in p.loop_indices)/k)*N
    return min(R, key=lambda r: max(R[r][0] - u, u - R[r][0] - R[r][2], 0) + max(R[r][1] - v, v - R[r][1] - R[r][3], 0))


def merged(name, wanted, lod, hide, pivot):
    points, faces, normals, uvs = [], [], [], []
    px, py, pz = (v/100 for v in pivot)
    for part in wanted:
        o = bpy.data.objects[f'SM_{ID}_{part}_LOD{lod}']
        me, w, rule = o.data, o.matrix_world, hide.get(part, {})
        for p in me.polygons:
            # Closed piece: drop what no one can see until it opens.
            if region(me, p) in rule.get('regions', ()): continue
            if 'behind_cm' in rule and -(w @ p.center).x*100 < rule['behind_cm']: continue
            faces.append(list(range(len(points), len(points) + len(p.vertices))))
            for i in p.loop_indices:
                q, n = w @ me.vertices[me.loops[i].vertex_index].co, me.corner_normals[i].vector
                points.append((-q.x - px, -q.y + py, q.z - pz))
                normals.append((-n.x, -n.y, n.z))
                uvs.append(me.uv_layers[0].data[i].uv.copy())
    me = bpy.data.meshes.new(name)
    me.from_pydata(points, [], faces)
    me.materials.append(bpy.data.materials['M_' + S['family']])
    layer = me.uv_layers.new(name='UVMap')
    for i, u in enumerate(uvs): layer.data[i].uv = u
    for p in me.polygons: p.use_smooth = True
    me.normals_split_custom_set(normals)
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


for suffix, rule in S['meshes'].items():
    for lod in range(3):
        name = f'SM_{ID}{suffix}_L{lod}'
        o = merged(name + 'x', rule.get('parts', parts), lod, rule.get('hide', {}), rule.get('pivot_cm', (0, 0, 0)))
        bpy.ops.object.select_all(action='DESELECT')
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.export_scene.fbx(filepath=f'{D}/fbx/{name}.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='OFF',
                                 use_tspace=False, add_leaf_bones=False, bake_anim=False, apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE')
        out[name] = sum(len(p.vertices) - 2 for p in o.data.polygons)
json.dump(out, open(D + '/fbx/triangles.json', 'w'), indent=1)
print('TRIANGLES', out)
