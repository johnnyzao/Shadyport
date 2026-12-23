"""Trophies of the SHELF page, light version of the picture approved on 2026-12-22.  blender -b -P build.py [-- check]

objects.py draws them in full detail. Here each one becomes a light mesh and takes the detail as pictures, all on one sheet.
Metres. X is right, Y is away from the reader. Each object has its own origin, the middle of its bounds. Writes fbx/,
T_Shelf*.png and pose.json (compared with ShadyportMenuSceneShelf.cpp by Tests/shelf_page.py) and, with "check", check-*.png.
"""
import bpy, bmesh, json, math, os, sys
import numpy as np
from mathutils import Vector, Matrix
HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/') + '/'
sys.path.insert(0, HERE); bpy.ops.wm.read_factory_settings(use_empty=True)
import objects as full
from objects import SETS, WY, ZU, ZL, LAY
D, S, C = bpy.data, bpy.context.scene, bpy.context
CHECK = 'check' in sys.argv
# name: triangles, share of the sheet, how far the light mesh may be from the detail
THINGS = dict(farol=(1900, 1.45, .006), camara=(1700, 1.1, .004), velas=(1900, 1.3, .005), colar=(1100, 1.0, .004), garrafa=(620, .95, .003),
              ouro=(100, .8, .003), moedas=(760, .8, .003), relogio=(1000, .85, .003), violino=(2100, 1.25, .004), prova=(420, 1.05, .006), coroa=(3500, 1.5, .0038), estatueta=(1445, 1.35, .0032))
ENGLISH = dict(farol='Lighthouse', camara='Camera', velas='Sails', colar='Necklace', garrafa='Bottle', ouro='Gold', moedas='Coins', relogio='Watch', violino='Violin', prova='Evidence', coroa='Crown', estatueta='Statuette')


def only(*os_):
    bpy.ops.object.select_all(action='DESELECT')
    for o in os_: o.hide_set(False); o.hide_render = False; o.select_set(True)
    C.view_layer.objects.active = os_[0]


def whole(parts, name):
    """One mesh in world space out of parts, with their modifiers applied. The parts stay."""
    dep = C.evaluated_depsgraph_get(); bm = bmesh.new(); mats = []
    for o in parts:
        if o.type not in ('MESH', 'CURVE', 'FONT'): continue
        me = D.meshes.new_from_object(o.evaluated_get(dep), preserve_all_data_layers=True, depsgraph=dep); me.transform(o.matrix_world)
        slot = []
        for m in me.materials or [None]:
            if m not in mats: mats.append(m)
            slot.append(mats.index(m))
        for p in me.polygons: p.material_index = slot[min(p.material_index, len(slot) - 1)]
        if me.uv_layers: me.uv_layers[0].name = 'UVMap'
        else: me.uv_layers.new(name='UVMap')
        bm.from_mesh(me)
    me = D.meshes.new(name); bm.to_mesh(me); bm.free()
    for m in mats: me.materials.append(m)
    o = D.objects.new(name, me); S.collection.objects.link(o); return o


def faces(o): return sum(len(p.vertices) - 2 for p in o.data.polygons)


def lighter(part, count):
    """The part with about count triangles."""
    o = whole([part], 'low'); bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    bmesh.ops.dissolve_limit(bm, angle_limit=math.radians(1.5), verts=bm.verts, edges=bm.edges); bmesh.ops.triangulate(bm, faces=bm.faces); bm.to_mesh(o.data); bm.free()
    n = faces(o)
    if n > count:
        d = o.modifiers.new('d', 'DECIMATE'); d.ratio = max(count, 2) / n; d.use_collapse_triangulate = True; only(o); bpy.ops.object.convert(target='MESH')
    return o


def ribbon(points, r, sides, closed=True):
    vs, fs = [], []; P = [Vector(p) for p in points]; n = len(P)
    for k, p in enumerate(P):
        way = (P[(k + 1) % n] - P[k - 1]).normalized(); a = way.cross(Vector((0, 1, 0))).normalized(); b = a.cross(way)
        vs += [p + (a * math.cos(t) + b * math.sin(t)) * r for t in (2 * math.pi * (i + .5) / sides for i in range(sides))]
    for k in range(n if closed else n - 1):
        for i in range(sides): j = (i + 1) % sides; m = (k + 1) % n; fs.append((k * sides + i, k * sides + j, m * sides + j, m * sides + i))
    me = D.meshes.new('ribbon'); me.from_pydata(vs, [], fs); o = D.objects.new('ribbon', me); S.collection.objects.link(o)
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free(); return o


def low_of(key):
    count = THINGS[key][0]; parts = [o for o in SETS[key] if o.type in ('MESH', 'CURVE', 'FONT')]; made = []
    if key == 'colar':
        # The links are drawn on one thin ring.
        links = [o for o in parts if o.type == 'MESH' and len(o.data.vertices) == 128 and len(o.data.polygons) == 128]; assert len(links) == 150, len(links)
        links.sort(key=lambda o: math.atan2(o.location.z - .140, o.location.x)); order = [o.location.copy() for o in links]; g = links[0].parent.matrix_world; made.append(ribbon([g @ order[k] for k in range(0, 150, 3)], .0024, 5)); parts = [o for o in parts if o not in links]
    if key in ('farol', 'velas'):
        # The carving of the four sides is drawn on plain ones.
        big = max(parts, key=lambda o: len(o.data.vertices) if o.type == 'MESH' else 0); me = big.data; P = 11; n = 141; keep = [0, 2, 3, 4, 6, 7, 9, 10]
        vs = [big.matrix_world @ (me.vertices[e * n * P + i * P + k].co + Vector((0, .0016 if 4 <= k <= 7 else 0, 0))) for e in range(4) for i in (0, n - 1) for k in keep]; q = len(keep)
        fs = [(e * 2 * q + k, e * 2 * q + k + 1, e * 2 * q + q + k + 1, e * 2 * q + q + k) for e in range(4) for k in range(q - 1)]
        m = D.meshes.new('sides'); m.from_pydata(vs, [], fs); o = D.objects.new('sides', m); S.collection.objects.link(o); made.append(o); parts = [o for o in parts if o is not big]
    if key == 'ouro': parts = [o for o in parts if o.type != 'FONT']      # the stamp is only drawn
    if key == 'coroa': made = full.crown.light(); parts = []
    if key == 'estatueta': made = full.statuette.light(count); parts = []
    dep = C.evaluated_depsgraph_get(); size = []
    for o in parts:
        e = o.evaluated_get(dep); me = e.to_mesh(); s = o.matrix_world.median_scale; a = sum(p.area for p in me.polygons) * s * s; size.append((max(a, 1e-9) ** .5) * (1 + math.log10(1 + len(me.polygons)))); e.to_mesh_clear()
    left = count - sum(faces(o) for o in made); total = sum(size)
    made += [lighter(o, max(8, left * z / total)) for o, z in zip(parts, size)]
    for o in made: o.data.materials.clear()
    only(*made)
    if len(made) > 1: bpy.ops.object.join()
    o = C.object; o.name = o.data.name = 'SM_Shelf' + ENGLISH[key]
    if key != 'coroa':        # the crown comes unfolded, with the same drawing on its eight sides
        while o.data.uv_layers: o.data.uv_layers.remove(o.data.uv_layers[0])
        o.data.uv_layers.new(name='UVMap')
    if key != 'estatueta': o.data.shade_smooth()
    # Nothing behind the pictures or under the objects is seen, but an object turns in the hand: every side stays.
    only(o)
    if key != 'estatueta': bpy.ops.object.shade_smooth_by_angle(angle=math.radians(38 if key != 'coroa' else 62))
    return o


for o in D.objects: o.hide_render = True
C.view_layer.update()
high, low = {}, {}
for key in THINGS: high[key] = whole(SETS[key], 'high ' + key); low[key] = low_of(key); print('LOW', key, faces(low[key]), 'of', faces(high[key]), flush=True)
boards = [o for o in list(SETS['base']) if o.type == 'MESH']; high['boards'] = whole(boards, 'high boards')


def plank():
    """Two boards with their irons. The top of each is one piece with its dust and the clean shapes."""
    vs, fs, uv = [], [], []
    def slab(x0, x1, y0, y1, z0, z1, box_, open_=()):
        c = [(x, y, z) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
        for name, f in dict(top=(4, 5, 7, 6), front=(0, 1, 5, 4), under=(2, 3, 1, 0), left=(2, 0, 4, 6), right=(1, 3, 7, 5)).items():
            if name in open_: continue
            a, b, u, v = box_[name]; n = len(vs); p = [Vector(c[i]) for i in f]; out = sum(p, Vector()) / 4 - Vector(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
            assert (p[1] - p[0]).cross(p[2] - p[0]).dot(out) > 0, name; vs.extend(p); fs.append((n, n + 1, n + 2, n + 3)); uv.append([(a, b), (u, b), (u, v), (a, v)])
    at = 0
    for z, l in ((ZU, LAY[0]), (ZL, LAY[1])):
        w, h = l['W'], l['H']; k = 1 / 1.90; q = at; tall = h * k * 2
        slab(-w / 2, w / 2, WY - h, WY, z - .042, z, dict(top=(.01, q + .01, .01 + w * k, q + .01 + tall), front=(.01, q + .02 + tall, .01 + w * k, q + .02 + tall + .042 * k * 2),
             under=(.46, q + .075 + tall, .98, q + .115 + tall), left=(.01, q + .075 + tall, .01 + h * k, q + .075 + tall + .042 * k * 2), right=(.235, q + .075 + tall, .235 + h * k, q + .075 + tall + .042 * k * 2)))
        for x in (-.70, .70):
            iron = dict.fromkeys(('top', 'front', 'under', 'left', 'right'), (.991, .02, .997, .05))
            slab(x - .015, x + .015, WY - h * .84, WY, z - .049, z - .043, iron); slab(x - .015, x + .015, WY - .007, WY - .001, z - .275, z - .045, iron)
            a, b = Vector((x, WY - .012, z - .25)), Vector((x, WY - h * .74, z - .05)); n = len(vs); side = Vector((1, 0, 0)); up = (b - a).normalized().cross(side)
            vs.extend(tuple(p + (side * math.cos(t) + up * math.sin(t)) * .007) for p in (a, b) for t in (math.pi * i / 3 for i in range(6)))
            for i in range(6): j = (i + 1) % 6; fs.append((n + i, n + j, n + 6 + j, n + 6 + i)); uv.append([(.991, .02), (.997, .02), (.997, .05), (.991, .05)])
        at += .015 + tall + .135
    # The nail of the picture on the wall.
    slab(.1285, .1315, WY - .022, WY, 1.8255, 1.8285, iron)
    me = D.meshes.new('SM_ShelfBoards'); me.from_pydata(vs, [], fs); layer = me.uv_layers.new(name='UVMap')
    for p in me.polygons:
        for k, l in enumerate(p.loop_indices): layer.data[l].uv = uv[p.index][k]
    o = D.objects.new('SM_ShelfBoards', me); S.collection.objects.link(o)
    x = .70
    for p in me.polygons[-11:-5]: assert p.normal.dot(p.center - Vector((x, *((a + b) / 2)[1:]))) > 0
    print('BOARDS end', at); return o


low['boards'] = plank()


def flat(name, pieces):
    """Upright pieces that face the reader: middle, width, height, turn and the corner and size of the picture. The second UV is in decimetres, for the grain."""
    vs, fs, uv, grain = [], [], [], []
    for (x, y, z), w, h, turn, (u, v, su, sv) in pieces:
        c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn)); n = len(vs); fs.append((n, n + 1, n + 2, n + 3))
        for a, b in ((-.5, -.5), (.5, -.5), (.5, .5), (-.5, .5)): vs.append((x + a * w * c + b * h * s, y, z - a * w * s + b * h * c)); uv.append((u + (a + .5) * su, v + (b + .5) * sv)); grain.append((n * .37 + a * w * 10, b * h * 10))
    me = D.meshes.new(name); me.from_pydata(vs, [], fs); layers = [me.uv_layers.new(name=k) for k in ('UVMap', 'Grain')]
    for l in me.loops: layers[0].data[l.index].uv = uv[l.vertex_index]; layers[1].data[l.index].uv = grain[l.vertex_index]
    o = D.objects.new(name, me); S.collection.objects.link(o); assert all(p.normal.y < -.9 for p in me.polygons); return o


# Tape on the edge of the board under each object, on the wall for the picture that hangs. The cells follow ShadyportRecord::ETrophy, two in each row.
TAPE = {0: (-.60, 0, .6), 1: (-.185, 0, -1), 3: (.13, 0, -.5), 4: (.42, 0, .8), 5: (.74, 0, -.7), 6: (-.77, 1, -.7), 7: (-.505, 1, .5), 8: (-.25, 1, 1.2), 9: (-.025, 1, -.6), 10: (.385, 1, -.5), 11: (.80, 1, .4)}
SPOT = {i: ((x, WY - LAY[row]['H'] - .0008, (ZU, ZL)[row] - .0425), turn) for i, (x, row, turn) in TAPE.items()}; SPOT[2] = ((-.165, WY - .0025, 1.625), 1)
low['labels'] = flat('SM_ShelfLabels', [(at, .168, .042, turn, (i % 2 / 2, 1 - (i // 2 + 1) / 6, 1 / 2, 1 / 6)) for i, (at, turn) in sorted(SPOT.items())])
low['mark'] = flat('SM_ShelfMark', [((.13, WY - .0015, 1.515), .56, .448, 0, (0, 0, 1, 1))])
FIXED = ('boards', 'labels', 'mark')
# ---- one sheet for all the objects: each takes its share, whatever its size
things = [low[k] for k in THINGS]
for key in THINGS:
    o = low[key]; only(o); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
    if key != 'coroa': bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=.0, area_weight=.2, correct_aspect=False)
    if key != 'coroa': bpy.ops.uv.average_islands_scale()
    bpy.ops.object.mode_set(mode='OBJECT')
    me = o.data; uv = np.empty(len(me.loops) * 2); me.uv_layers[0].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2); area = 0
    for p in me.polygons: q = uv[list(p.loop_indices)]; area += abs(sum(q[i][0] * q[i - 1][1] - q[i - 1][0] * q[i][1] for i in range(len(q)))) / 2
    uv *= THINGS[key][1] / math.sqrt(area); me.uv_layers[0].data.foreach_set('uv', uv.ravel())
only(*things); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT')
bpy.ops.uv.pack_islands(rotate=True, scale=True, margin_method='FRACTION', margin=.0022, shape_method='CONCAVE'); bpy.ops.object.mode_set(mode='OBJECT')
full.crown.around(low['coroa'])

# ---- the detail as pictures
S.render.engine = 'CYCLES'
try:
    p = C.preferences.addons['cycles'].preferences; p.compute_device_type = 'OPTIX'; p.get_devices(); [setattr(d, 'use', d.type == 'OPTIX') for d in p.devices]; S.cycles.device = 'GPU'
except Exception as error: print('CPU', error)
glass, plastic = D.materials['glass'], D.materials['plastic']
t = glass.node_tree; N, L = t.nodes.new, t.links.new; g = N('ShaderNodeNewGeometry'); s = N('ShaderNodeSeparateXYZ'); L(g.outputs['Position'], s.inputs[0]); r = N('ShaderNodeMapRange'); L(s.outputs[2], r.inputs[0])
level = ZL + .118 * 1.12; r.inputs[1].default_value = level - .001; r.inputs[2].default_value = level + .001; x = N('ShaderNodeMix'); x.data_type = 'RGBA'; L(r.outputs[0], x.inputs[0])
x.inputs[6].default_value = (.062, .015, .003, 1); x.inputs[7].default_value = (.030, .022, .015, 1); L(x.outputs[2], t.nodes['Principled BSDF'].inputs['Base Color']); t.nodes['Principled BSDF'].inputs['Roughness'].default_value = .06
# The game has no sheen: the velvet of the crown takes it as a lighter colour.
for n in D.materials['crown velvet'].node_tree.nodes:
    if n.type == 'MIX': n.inputs[6].default_value = (.003, .006, .045, 1); n.inputs[7].default_value = (.014, .032, .19, 1)
b = plastic.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = (.23, .245, .27, 1); b.inputs['Roughness'].default_value = .2; b.inputs['Alpha'].default_value = 1
for m in D.materials:
    if m.use_nodes and 'Principled BSDF' in m.node_tree.nodes: m.node_tree.nodes['Principled BSDF'].inputs['Transmission Weight'].default_value = 0


def paint(target, source, image, what):
    mats = [m for m in source.data.materials if m]
    ends = []
    for m in mats:
        t = m.node_tree; out = next(n for n in t.nodes if n.type == 'OUTPUT_MATERIAL'); b = t.nodes['Principled BSDF']
        if what != 'Normal':
            e = t.nodes.new('ShaderNodeEmission'); s = b.inputs[what]
            if s.links: t.links.new(s.links[0].from_socket, e.inputs[0])
            else: v = s.default_value; e.inputs[0].default_value = tuple(v) if hasattr(v, '__len__') else (v, v, v, 1)
            t.links.new(e.outputs[0], out.inputs[0]); ends.append((t, e, b, out))
    if not target.data.materials: target.data.materials.append(D.materials.new('sheet ' + target.name))
    m = target.data.materials[0]; m.use_nodes = True; n = m.node_tree.nodes.get('sheet') or m.node_tree.nodes.new('ShaderNodeTexImage'); n.name = 'sheet'; n.image = image; m.node_tree.nodes.active = n
    source.hide_render = target.hide_render = False; bpy.ops.object.select_all(action='DESELECT'); source.select_set(True); target.select_set(True); C.view_layer.objects.active = target
    S.cycles.samples = 16 if what == 'Normal' else 6; far = .004
    for k, v in THINGS.items():
        if target is low[k]: far = v[2]
    bpy.ops.object.bake(type='NORMAL' if what == 'Normal' else 'EMIT', use_selected_to_active=True, cage_extrusion=far, max_ray_distance=far * 2.2, margin=6, margin_type='EXTEND', use_clear=False, normal_space='TANGENT')
    source.hide_render = target.hide_render = True
    for t, e, b, out in ends: t.links.new(b.outputs[0], out.inputs[0]); t.nodes.remove(e)


def sheets(name, keys, w, h):
    got = {}
    for what in ('Base Color', 'Metallic', 'Roughness', 'Normal'):
        i = D.images.new(name + what, w, h, alpha=False, float_buffer=True); i.colorspace_settings.name = 'Non-Color'
        i.generated_color = (.5, .5, 1, 1) if what == 'Normal' else (0, 0, 0, 1)
        for k in keys: paint(low[k], high[k], i, what)
        a = np.empty(w * h * 4, np.float32); i.pixels.foreach_get(a); got[what] = a.reshape(h, w, 4)[:, :, :3]
    c = np.clip(got['Base Color'], 0, 1); c = np.where(c <= .0031308, c * 12.92, 1.055 * np.maximum(c, 1e-9) ** (1 / 2.4) - .055)
    for file, rgb, a in ((name, c, got['Metallic'][:, :, 0]), (name + 'Relief', np.dstack((got['Normal'][:, :, 0], got['Normal'][:, :, 1], got['Roughness'][:, :, 0])), None)):
        o = D.images.new(file, w, h, alpha=a is not None); o.alpha_mode = 'CHANNEL_PACKED'; q = np.ones((h, w, 4), np.float32); q[:, :, :3] = np.clip(rgb, 0, 1)
        if a is not None: q[:, :, 3] = np.clip(a, 0, 1)
        o.pixels.foreach_set(q.ravel()); o.filepath_raw = HERE + file + '.png'; o.file_format = 'PNG'; o.save()


sheets('T_ShelfThings', list(THINGS), 2048, 2048); sheets('T_ShelfBoards', ['boards'], 2048, 2048)
# ---- out: every object around its own middle, the boards around the middle of the wall at the floor
os.makedirs(HERE + 'fbx', exist_ok=True); pose = dict(triangles={}, at={}, size={}); ue = lambda v: [round(v[0] * 100, 2), round(-v[1] * 100, 2) + 0., round(v[2] * 100, 2)]
for key, o in low.items():
    name = o.name; box = [Vector(v.co) for v in o.data.vertices]; lo, hi = (Vector([f(p[i] for p in box) for i in range(3)]) for f in (min, max)); mid = (lo + hi) / 2 if key not in FIXED else Vector((0, WY, 0))
    o.data.transform(Matrix.Translation(-mid)); o.location = mid; pose['triangles'][name] = faces(o); pose['at'][name] = ue(mid - Vector((0, WY, 0))); pose['size'][name] = [round(v * 100, 2) for v in hi - lo]
    at = o.location.copy(); o.location = (0, 0, 0); only(o); bpy.ops.export_scene.fbx(filepath=HERE + f'fbx/{name}.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_tspace=True, bake_anim=False, add_leaf_bones=False); o.location = at
pose['total'] = sum(pose['triangles'].values()); json.dump(pose, open(HERE + 'pose.json', 'w', newline='\n'), indent=1); print('SHELF', pose['triangles'], pose['total'])
if CHECK:
    for name, keys in (('T_ShelfThings', list(THINGS)), ('T_ShelfBoards', ['boards'])):
        m = D.materials.new('final ' + name); m.use_nodes = True; t = m.node_tree; b = t.nodes['Principled BSDF']; N, L = t.nodes.new, t.links.new
        a, r = N('ShaderNodeTexImage'), N('ShaderNodeTexImage'); a.image, r.image = D.images[name], D.images[name + 'Relief']; r.image.colorspace_settings.name = 'Non-Color'
        s, c, n = N('ShaderNodeSeparateColor'), N('ShaderNodeCombineColor'), N('ShaderNodeNormalMap'); L(r.outputs[0], s.inputs[0]); L(s.outputs[0], c.inputs[0]); L(s.outputs[1], c.inputs[1]); c.inputs[2].default_value = 1
        L(c.outputs[0], n.inputs['Color']); L(n.outputs[0], b.inputs['Normal']); L(s.outputs[2], b.inputs['Roughness']); L(a.outputs[0], b.inputs['Base Color']); L(a.outputs[1], b.inputs['Metallic'])
        for k in keys: low[k].data.materials.clear(); low[k].data.materials.append(m)
    for o in D.objects: o.hide_render = o not in low.values() or o is low['mark']
    wall = full.mat('wall', (.10, .095, .088), .85); w = full.box((0, WY + .05, 1.2), (4, .1, 3), wall, 0)
    S.world = D.worlds.new('w'); S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - High Contrast'; S.render.resolution_x, S.render.resolution_y = 1600, 900; S.cycles.samples = 48; S.cycles.use_denoising = True
    def lamp(kind, at, to, col, power, size, cone=None):
        l = D.lights.new('l', kind); l.energy, l.color = power, col
        if kind == 'SPOT': l.shadow_soft_size = size; l.spot_size = math.radians(cone); l.spot_blend = .8
        else: l.size = size
        o = D.objects.new('l', l); S.collection.objects.link(o); o.location = at; o.rotation_euler = (Vector(to) - Vector(at)).to_track_quat('-Z', 'Y').to_euler()
    lamp('SPOT', (-1.5, 1.75, 2.55), (-.06, WY - .1, 1.17), (1, .76, .50), 520, .022, 42); lamp('AREA', (1.7, 2.2, 2.2), (0, WY, 1.2), (.42, .62, 1), 7, .9)
    cam = D.cameras.new('c'); co = D.objects.new('c', cam); S.collection.objects.link(co); S.camera = co
    def shoot(name, eye, to, fov): co.location = eye; co.rotation_euler = (Vector(to) - Vector(eye)).to_track_quat('-Z', 'Y').to_euler(); cam.angle = math.radians(fov); S.render.filepath = HERE + f'check-{name}.png'; bpy.ops.render.render(write_still=True)
    shoot('statuette', (.45, 3.25, 1.66), (.745, WY - .135, 1.478), 28); shoot('crown', (-.05, 3.2, 1.62), (.13, WY - .135, 1.452), 28); shoot('shelf', (0, 1.25, 2.25), (0, WY - .06, 1.312), 40); shoot('left', (-.45, 2.9, 1.65), (-.45, WY - .1, 1.2), 42); shoot('right', (.45, 2.9, 1.65), (.45, WY - .1, 1.2), 42)
