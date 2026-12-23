"""Builds the light open sack of the shelf gesture: blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/LootSack/build_open.py

Same texture as the tied sack. Origin in the middle of the mouth, cloth below, centimetres in the source. The game fills it by scale.
"""
import bpy, math
from pathlib import Path
from mathutils import Vector
D = Path(__file__).resolve().parent; OUT = D.parents[2]/'output/loot-sack'; OUT.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
SIDES = 16
# Radius, height, v of the atlas counted from the top, depth of the folds.
OUTER = [(8.2, 0, .14, .09), (6.7, -2.6, .21, .06), (6.4, -3.8, .235, .05), (8.6, -8, .36, .035), (10.6, -14, .5, .015), (11.2, -20.5, .69, 0), (10.9, -25.5, .86, 0), (7.4, -29, .97, 0)]
INNER = [(8, 0, .14, .09), (6.2, -3.2, .22, .06), (7.2, -9, .38, .04)]
CORD = [(7.2, -2.7, .01, .05), (7.5, -3.5, .065, .05), (6.9, -4.1, .12, .05)]
verts, faces, uvs = [], [], []


def ring(r, z, fold):
    start = len(verts)
    for i in range(SIDES):
        a = i/SIDES*math.tau; wave = math.sin(3*a+1); f = 1+fold*(-1 if i % 2 else 1)+fold*.7*wave
        verts.append((math.cos(a)*r*f, math.sin(a)*r*f, z+(fold*6*math.sin(3*a) if z == 0 else 0)))
    return start


def shell(rows, inside=False, turns=1, close=None):
    rings = [ring(r, z, f) for r, z, _, f in rows]
    for (a, b), (p, q) in zip(zip(rings, rings[1:]), zip(rows, rows[1:])):
        for i in range(SIDES):
            j = (i+1) % SIDES; u, w = i/SIDES*turns, (i+1)/SIDES*turns
            quad = [(a+i, u, p[2]), (b+i, u, q[2]), (b+j, w, q[2]), (a+j, w, p[2])]
            if inside: quad.reverse()
            faces.append([k for k, _, _ in quad]); uvs.extend((x, 1-y) for _, x, y in quad)
    if close is not None:
        verts.append((0, 0, close)); tip = len(verts)-1
        for i in range(SIDES):
            tri = [(rings[-1]+i, i/SIDES, rows[-1][2]), (tip, (i+.5)/SIDES, .985), (rings[-1]+(i+1) % SIDES, (i+1)/SIDES, rows[-1][2])]
            if inside: tri.reverse()
            faces.append([k for k, _, _ in tri]); uvs.extend((x, 1-y) for _, x, y in tri)


shell(OUTER, close=-29.4); shell(INNER, True, close=-9.5); shell(CORD, turns=3)
mesh = bpy.data.meshes.new('SM_LootSack_Open'); mesh.from_pydata([tuple(c*.01 for c in p) for p in verts], [], faces)
layer = mesh.uv_layers.new(name='UVMap'); assert len(layer.data) == len(uvs); layer.data.foreach_set('uv', [c for p in uvs for c in p])
mesh.shade_smooth(); mesh.update()
belly = [p for p in mesh.polygons if -.25 < p.center.z < -.12]; assert all(p.normal.dot(Vector((p.center.x, p.center.y, 0))) > 0 for p in belly)
tris = sum(len(p.vertices)-2 for p in mesh.polygons); assert tris == 384, tris
o = bpy.data.objects.new('SM_LootSack_Open', mesh); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active = o; o.select_set(True)
mat = bpy.data.materials.new('M_LootSack'); mat.use_nodes = True; mesh.materials.append(mat)
n = mat.node_tree.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(str(D/'T_LootSack_BaseColor.png'))
mat.node_tree.links.new(n.outputs[0], mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
print('OPEN SACK', [round(x*100, 2) for x in o.dimensions], 'tris', tris, 'verts', len(verts))
bpy.ops.export_scene.fbx(filepath=str(D/'SM_LootSack_Open.fbx'), use_selection=True, object_types={'MESH'}, axis_forward='-Y', axis_up='Z', bake_anim=False, mesh_smooth_type='FACE', path_mode='STRIP')
# Study light, never saved.
sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.samples = 24; sc.view_settings.view_transform = 'Standard'; sc.render.resolution_x = sc.render.resolution_y = 600
sc.world = bpy.data.worlds.new('w'); sc.world.use_nodes = True; sc.world.node_tree.nodes['Background'].inputs[0].default_value = (.8, .8, .8, 1)
bpy.ops.object.camera_add(location=(.3, -.75, .3)); cam = sc.camera = bpy.context.object; cam.data.lens = 70; cam.data.clip_start = .01
cam.rotation_euler = (Vector((0, 0, -.13))-cam.location).to_track_quat('-Z', 'Y').to_euler(); sc.render.filepath = str(OUT/'open.png'); bpy.ops.render.render(write_still=True)
