"""blender -b --factory-startup -P reference_sheet.py -- <boxes.json> <output folder> [moving group ...]

Grey pictures of a technical block, closed and open, to attach to the Nano Banana prompt. They fix the
proportions, the camera and the movement, so the image only has to draw the finish.
"""
import json
import math
import sys
import bpy
from mathutils import Matrix, Vector

SOURCE, OUT, *OPEN = sys.argv[sys.argv.index('--') + 1:]
d = json.load(open(SOURCE, encoding='utf-8'))
OPEN = OPEN or list(d['motions'])
bpy.ops.wm.read_factory_settings(use_empty=True)
s, mats = bpy.context.scene, {}


def grey(name):
    if name not in mats:
        v = {'body': .55, 'face': .72, 'dark': .22, 'trim': .38}.get(name, .5)
        mats[name] = bpy.data.materials.new(name)
        mats[name].diffuse_color = (v, v, v, 1)
    return mats[name]


def box(b, opened):
    c, z = b['center'], b['size']
    bpy.ops.mesh.primitive_cube_add(size=1)
    o = bpy.context.object
    o.data.transform(Matrix.Diagonal((z[0]/100, z[1]/100, z[2]/100, 1)))
    o.data.materials.append(grey(b['material']))
    place = Matrix.Translation((-c[0]/100, c[1]/100, c[2]/100))
    if opened and b['group'] in OPEN:
        m = d['motions'][b['group']]
        p, f = (Vector((-q[0], q[1], q[2]))/100 for q in (m['pivot'], m['offset']))
        place = Matrix.Translation(p + f) @ Matrix.Rotation(math.radians(-m['yaw']), 4, 'Z') @ Matrix.Translation(-p) @ place
    o.matrix_world = place


width, depth, height = (v/100 for v in d['size'])
s.render.engine = 'BLENDER_WORKBENCH'
sh = s.display.shading
sh.light, sh.color_type, sh.show_cavity, sh.cavity_type, sh.show_object_outline = 'STUDIO', 'MATERIAL', True, 'BOTH', True
s.display.render_aa = '16'
s.world = bpy.data.worlds.new('w')
s.world.color, sh.background_type = (.8, .8, .8), 'WORLD'
s.view_settings.view_transform = 'Standard'
s.render.resolution_x = s.render.resolution_y = 1100
cam = bpy.data.cameras.new('c')
co = bpy.data.objects.new('c', cam)
s.collection.objects.link(co)
s.camera, cam.lens = co, 70
at, turn = Vector((-depth*.25, 0, height*.48)), math.radians(32)
co.location = at + Vector((-math.cos(turn), -math.sin(turn), .38)).normalized()*math.sqrt(width**2 + depth**2 + height**2)*2.75
co.rotation_euler = (at - co.location).to_track_quat('-Z', 'Y').to_euler()
for opened in (0, 1):
    for o in [o for o in s.objects if o.type == 'MESH']: bpy.data.objects.remove(o)
    for b in d['boxes']: box(b, opened)
    s.render.filepath = f"{OUT}/{d['id']}-{'open' if opened else 'closed'}.png"
    bpy.ops.render.render(write_still=True)
