"""Study pictures of a cut on the dressed character. The scene is only read and never saved.
blender -b <dressed scene>.blend --python-exit-code 1 -P look.py -- <level .npz> <T_Hair_Locks.png> <out prefix> [angles] [r,g,b] [head bone height in cm]
RES and SPP in the environment set size and samples. Judge the shape here and the shading in Unreal."""
import bpy, sys, math, os
import numpy as np
from mathutils import Vector

locks, sheet, out, *rest = sys.argv[sys.argv.index('--') + 1:]
angles = [float(a) for a in (rest[0] if rest else '0,45,90,180,315').split(',')]
colour = tuple(float(c) for c in (rest[1] if len(rest) > 1 else '.27,.293,.32').split(','))
S = bpy.context.scene
for o in list(S.objects):
    if o.type in ('LIGHT', 'CAMERA'):
        bpy.data.objects.remove(o)
    elif o.type == 'CURVES' or any(w in o.name.lower() for w in ('hair', 'groom', 'fibre')):
        o.hide_render = True   # the old hair of the scene
z = np.load(locks)
me = bpy.data.meshes.new('locks')
me.from_pydata(z['V'].tolist(), [], z['F'].tolist())
me.uv_layers.new(name='UVMap').data.foreach_set('uv', z['U'][z['F']].astype('f').ravel())
me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
me.normals_split_custom_set_from_vertices(z['N'].tolist())
ob = bpy.data.objects.new('locks', me)
S.collection.objects.link(ob)
m = bpy.data.materials.new('locks')
m.use_nodes = True
N, link = m.node_tree.nodes, m.node_tree.links.new


def math_node(op, a, b):
    q = N.new('ShaderNodeMath')
    q.operation = op
    for v, i in ((a, 0), (b, 1)):
        if isinstance(v, (int, float)):
            q.inputs[i].default_value = v
        else:
            link(v, q.inputs[i])
    return q.outputs[0]


t = N.new('ShaderNodeTexImage')
t.image = bpy.data.images.load(os.path.abspath(sheet))
t.image.colorspace_settings.name = 'Non-Color'
t.image.alpha_mode = 'CHANNEL_PACKED'
c = N.new('ShaderNodeSeparateColor')
link(t.outputs[0], c.inputs[0])
tone = math_node('POWER', math_node('DIVIDE', c.outputs[0], .75), 1.9)
tint = N.new('ShaderNodeVectorMath')
tint.operation = 'SCALE'
tint.inputs[0].default_value = colour
link(math_node('MULTIPLY', tone, math_node('MAXIMUM', math_node('SUBTRACT', math_node('MULTIPLY', c.outputs[1], 2.), 1.), .3)), tint.inputs['Scale'])
b = N['Principled BSDF']
link(tint.outputs[0], b.inputs['Base Color'])
b.inputs['Roughness'].default_value = .5
b.inputs['Specular IOR Level'].default_value = .25
cover = math_node('MINIMUM', math_node('MAXIMUM', math_node('DIVIDE', math_node('SUBTRACT', t.outputs[1], .15), .6), 0.), 1.)
link(cover, b.inputs['Alpha'])
me.materials.append(m)
S.render.engine = 'CYCLES'
S.cycles.samples = int(os.environ.get('SPP', 20))
S.cycles.use_denoising = False
S.cycles.transparent_max_bounces = 32
S.render.resolution_x = S.render.resolution_y = int(os.environ.get('RES', 560))
S.render.resolution_percentage = 100
S.render.film_transparent = False
S.view_settings.view_transform = 'Standard'
S.view_settings.look = 'None'
S.view_settings.exposure = .35
S.use_nodes = False
w = bpy.data.worlds.new('w')
w.use_nodes = True
w.node_tree.nodes['Background'].inputs[0].default_value = (.5, .62, .8, 1)
w.node_tree.nodes['Background'].inputs[1].default_value = .7
S.world = w
for e, col, rx, rz in ((3.2, (1, .94, .85), 50, -55), (1.6, (.85, .92, 1), 55, 150)):
    s = bpy.data.lights.new('sun', 'SUN')
    s.energy, s.color, s.angle = e, col, math.radians(2)
    o = bpy.data.objects.new('sun', s)
    o.rotation_euler = (math.radians(rx), 0, math.radians(rz))
    S.collection.objects.link(o)
k = bpy.data.cameras.new('c')
co = bpy.data.objects.new('c', k)
S.collection.objects.link(co)
S.camera = co
k.angle = math.radians(12.5)
at = Vector((0, -.01, float(rest[2]) / 100 + .085 if len(rest) > 2 else z['V'][:, 2].max() - .095))
for a in angles:
    r = math.radians(a)
    co.location = at + Vector((1.5 * math.sin(r), -1.5 * math.cos(r), 0))
    co.rotation_euler = (at - co.location).to_track_quat('-Z', 'Y').to_euler()
    S.render.filepath = os.path.abspath(f'{out}-{int(a)}.png')
    bpy.ops.render.render(write_still=True)
