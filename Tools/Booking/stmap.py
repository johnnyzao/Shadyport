# Coordinate pass of the name box on the plate (STMap) to write the name in the game, pixel by pixel.
# R = u*cov, G = v*cov, B = cov (premultiplied, linear): the same camera, DOF, motion blur and lens distortion as the film;
# anything covering the plate (hands, fingers) comes out black. Usage: blender -b sheet.blend --python stmap.py -- <folder> [f0 f1]
import bpy, sys, os, json
a = sys.argv[sys.argv.index('--')+1:]; out = os.path.abspath(a[0])
f0, f1 = (int(a[1]), int(a[2])) if len(a) > 2 else (277, 540)
sc = bpy.context.scene; os.makedirs(out, exist_ok=True)
black = bpy.data.materials.new('STMap_Preto'); black.use_nodes = True
nt = black.node_tree; nt.nodes.clear()
em = nt.nodes.new('ShaderNodeEmission'); em.inputs['Color'].default_value = (0, 0, 0, 1); em.inputs['Strength'].default_value = 0
o_ = nt.nodes.new('ShaderNodeOutputMaterial'); nt.links.new(em.outputs[0], o_.inputs['Surface'])
board = bpy.data.materials.new('STMap_Plate'); board.use_nodes = True
N = board.node_tree.nodes; L = board.node_tree.links; N.clear()
uv = N.new('ShaderNodeUVMap'); uv.uv_map = 'UVMap'; sp = N.new('ShaderNodeSeparateXYZ'); L.new(uv.outputs[0], sp.inputs[0])
def m(op, x, y=None):
    n = N.new('ShaderNodeMath'); n.operation = op
    for i, v in enumerate((x, y)):
        if v is None: continue
        if isinstance(v, (int, float)): n.inputs[i].default_value = v
        else: L.new(v, n.inputs[i])
    return n.outputs[0]
bu = m('DIVIDE', m('SUBTRACT', m('MULTIPLY', sp.outputs['X'], 1100), 60), 980)
bv = m('DIVIDE', m('SUBTRACT', m('MULTIPLY', m('SUBTRACT', 1, sp.outputs['Y']), 650), 215), 215)
# 4% margin around the box so the letters are never cut.
inside = m('MULTIPLY', m('MULTIPLY', m('GREATER_THAN', bu, -.04), m('LESS_THAN', bu, 1.04)),
                       m('MULTIPLY', m('GREATER_THAN', bv, -.04), m('LESS_THAN', bv, 1.04)))
cu = m('MULTIPLY', m('ADD', m('MULTIPLY', bu, 1/1.08), .04/1.08), inside)
cv = m('MULTIPLY', m('ADD', m('MULTIPLY', bv, 1/1.08), .04/1.08), inside)
cc = N.new('ShaderNodeCombineXYZ'); L.new(cu, cc.inputs[0]); L.new(cv, cc.inputs[1]); L.new(inside, cc.inputs[2])
e2 = N.new('ShaderNodeEmission'); e2.inputs['Strength'].default_value = 1; L.new(cc.outputs[0], e2.inputs['Color'])
# Front face only: the back and the edges do not count.
geo = N.new('ShaderNodeNewGeometry'); mix = N.new('ShaderNodeMixShader')
L.new(geo.outputs['Backfacing'], mix.inputs[0]); L.new(e2.outputs[0], mix.inputs[1])
e3 = N.new('ShaderNodeEmission'); e3.inputs['Color'].default_value = (0, 0, 0, 1); L.new(e3.outputs[0], mix.inputs[2])
o2 = N.new('ShaderNodeOutputMaterial'); L.new(mix.outputs[0], o2.inputs['Surface'])
for ob in bpy.data.objects:
    if not hasattr(ob, 'material_slots') or not ob.material_slots: continue
    for s in ob.material_slots:
        s.link = 'OBJECT'; s.material = board if ob.name == 'Placa' else black
if sc.world: sc.world.use_nodes = True; bg = sc.world.node_tree.nodes.get('Background'); bg and setattr(bg.inputs['Strength'], 'default_value', 0)
c = sc.cycles; c.samples = 64; c.use_denoising = False; c.max_bounces = 0; c.use_adaptive_sampling = False
c.film_transparent = False
if os.environ.get('STMAP_CPU'): raise_cpu = True
else: raise_cpu = False
try:
    if raise_cpu: raise RuntimeError('cpu pedido')
    c.device = 'GPU'; bpy.context.preferences.addons['cycles'].preferences.compute_device_type = 'OPTIX'; bpy.context.preferences.addons['cycles'].preferences.get_devices(); [setattr(d, 'use', True) for d in bpy.context.preferences.addons['cycles'].preferences.devices]
except Exception as e: print('CPU', e); c.device = 'CPU'
sc.view_settings.view_transform = 'Standard'; sc.view_settings.look = 'None'; sc.view_settings.exposure = 0; sc.view_settings.gamma = 1
for l in [o for o in bpy.data.objects if o.type == 'LIGHT']: l.hide_render = True
t = sc.node_tree
t.nodes['Lens Distortion'].inputs['Dispersion'].default_value = 0
t.links.new(t.nodes['Render Layers'].outputs['Image'], t.nodes['Lens Distortion'].inputs['Image'])
r = sc.render; r.use_overwrite = False; r.use_placeholder = True; r.use_persistent_data = True
r.image_settings.file_format = 'PNG'; r.image_settings.color_depth = '16'; r.image_settings.color_mode = 'RGB'; r.image_settings.compression = 15
shots = json.load(open(os.path.join(os.path.dirname(bpy.data.filepath), 'planos.json')))['shots']
for s in shots:
    lo, hi = max(s['start'], f0), min(s['end'], f1)
    if lo > hi: continue
    sc.camera = bpy.data.objects['Cam_'+s['id']]; sc.frame_start, sc.frame_end = lo, hi
    r.filepath = os.path.join(out, '####'); bpy.ops.render.render(animation=True); print('SHOT_DONE', s['id'], flush=True)
