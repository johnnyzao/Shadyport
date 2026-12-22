"""blender -b <id>.blend --python-exit-code 1 -P render_prop.py -- out.png <view> <open 0-1> <lod> [pbr|clay|graze] [percent]

Views come from camera.json: {"name": {"lens", "loc", "at" or "rot", "res"}}, Blender metres. Runs on the processor,
at most two at a time. graze is low side light for dents and scratches, clay is the shape without the maps.
"""
import json
import math
import sys
import bpy
from mathutils import Matrix, Vector

a = sys.argv[sys.argv.index('--') + 1:]
out, view, op, lod = a[0], a[1], float(a[2]), int(a[3])
mode = a[4] if len(a) > 4 else 'pbr'
D, s = bpy.path.abspath('//'), bpy.context.scene
S, V = json.load(open(D + 'prop.json', encoding='utf-8')), json.load(open(D + 'camera.json'))[view]
for o in s.objects:
    shown = o.name.endswith(f'_LOD{lod}')
    o.hide_render = not shown
    o.hide_set(not shown)
    m = S.get('moves', {}).get(o.name[len(f"SM_{S['id']}_"):-5])
    if shown and m and op:
        # Unreal (x, y, z) is Blender (-x, y, z), so the turn changes sign.
        p, f = (Vector((-q[0], q[1], q[2]))/100 for q in (m.get('pivot_cm', (0, 0, 0)), m.get('offset_cm', (0, 0, 0))))
        o.matrix_world = Matrix.Translation(p + f*op) @ Matrix.Rotation(math.radians(-m.get('yaw', 0)*op), 4, 'Z') @ Matrix.Translation(-p) @ o.matrix_world
cam = bpy.data.cameras.new('c')
co = bpy.data.objects.new('c', cam)
s.collection.objects.link(co)
s.camera = co
cam.sensor_width, cam.lens, co.location = 36, V['lens'], V['loc']
co.rotation_euler = V['rot'] if 'rot' in V else (Vector(V['at']) - co.location).to_track_quat('-Z', 'Y').to_euler()
bpy.ops.mesh.primitive_plane_add(size=200)
ground = bpy.data.materials.new('ground')
ground.use_nodes = True
ground.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.7, .7, .7, 1)
bpy.context.object.data.materials.append(ground)
s.world = bpy.data.worlds.new('w')
s.world.use_nodes = True
sky = s.world.node_tree.nodes['Background']
sky.inputs[0].default_value, sky.inputs[1].default_value = (.86, .88, .9, 1), .12 if mode == 'graze' else .8
size = max(S['size_cm'])/90


def area(loc, side, energy):
    light = bpy.data.lights.new('l', 'AREA')
    light.size, light.energy = side*size, energy*size*size
    o = bpy.data.objects.new('l', light)
    o.location = Vector(loc)*size
    o.rotation_euler = (Vector((0, 0, .45*size)) - o.location).to_track_quat('-Z', 'Y').to_euler()
    s.collection.objects.link(o)


if mode == 'graze': area((-.5, 3, .9), .4, 90)
else: area((-2.2, 1.6, 2.8), 1.6, 75); area((-1.5, -2.6, 1.6), 2.4, 14)
if mode == 'clay':
    nt = bpy.data.materials['M_' + S['family']].node_tree
    b = nt.nodes['Principled BSDF']
    for i in ('Base Color', 'Roughness', 'Metallic', 'Normal'):
        for link in list(b.inputs[i].links): nt.links.remove(link)
    b.inputs['Base Color'].default_value, b.inputs['Roughness'].default_value = (.5, .5, .5, 1), .5
s.render.engine = 'CYCLES'
s.cycles.samples, s.cycles.use_denoising, s.cycles.max_bounces = 20, True, 5
s.render.threads_mode, s.render.threads = 'FIXED', 5
s.view_settings.view_transform = 'Standard'
s.render.resolution_x, s.render.resolution_y = V.get('res', (1000, 1000))
s.render.resolution_percentage, s.render.filepath = int(a[5]) if len(a) > 5 else 60, '//' + out
bpy.ops.render.render(write_still=True)
