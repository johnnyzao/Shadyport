"""Desk phone of the menu page, light version of the still approved on 2026-12-22.  blender -b -P build.py

Same shapes and measures. Panels, slots, strips and writing are baked into the texture; only what has relief is mesh.
Metres; the origin of every piece but the handset is the middle of the phone, on the bench. Writes fbx/, the two baked
textures, pose.json (numbers used by ShadyportMenuScene.cpp and build_menu_basement.py) and check-*.png.
"""
import bpy, bmesh, itertools, json, math, os, random
from mathutils import Vector, Matrix, Quaternion
HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/') + '/'
bpy.ops.wm.read_factory_settings(use_empty=True)
D, S = bpy.data, bpy.context.scene
S.render.engine = 'CYCLES'
W, DP, H0, TH = .29, .225, .034, math.radians(13)
H1 = H0 + DP * math.tan(TH)
TURN = Matrix.Rotation(math.radians(-11), 4, 'Z')
FACE = Matrix.Translation((0, 0, H0 + DP / 2 * math.tan(TH))) @ Matrix.Rotation(TH, 4, 'X')
ON = TURN @ FACE
LONG = DP / math.cos(TH)


def mat(name, col, noise=0):
    m = D.materials.new(name); m.use_nodes = True; t = m.node_tree; b = t.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = (*col, 1)
    if noise:
        N, L = t.nodes.new, t.links.new; a = N('ShaderNodeTexNoise'); a.inputs['Scale'].default_value = 22; a.inputs['Detail'].default_value = 10; a.inputs['Roughness'].default_value = .7
        L(N('ShaderNodeTexCoord').outputs['Object'], a.inputs[0]); r = N('ShaderNodeMapRange'); r.inputs[1].default_value = .35; r.inputs[2].default_value = .7; r.inputs[3].default_value = 1; r.inputs[4].default_value = 1 - noise
        L(a.outputs[0], r.inputs[0]); v = N('ShaderNodeVectorMath'); v.operation = 'SCALE'; v.inputs[0].default_value = col; L(r.outputs[0], v.inputs['Scale']); L(v.outputs[0], b.inputs['Base Color'])
    return m


shell, keym, dark, ink = mat('shell', (.40, .36, .28), .35), mat('key', (.50, .46, .38), .25), mat('recess', (.035, .033, .03), .35), mat('ink', (.02, .02, .025))
paper, off, lens, cordm = mat('paper', (.66, .60, .47)), mat('off', (.09, .05, .012)), mat('lens', (1, .40, .012)), mat('cord', (.33, .29, .22))


def add(o, m, frame=ON):
    o.data.materials.clear(); o.data.materials.append(m); o.matrix_world = frame @ o.matrix_world; return o


def box(c, s, m, bev=0, seg=1, frame=ON, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=c, rotation=rot); o = bpy.context.object; o.scale = s; bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if bev:
        b = o.modifiers.new('b', 'BEVEL'); b.width = bev; b.segments = seg; b.limit_method = 'NONE'; o.data.shade_smooth(); o.modifiers.new('w', 'WEIGHTED_NORMAL')
    bpy.context.view_layer.update(); return add(o, m, frame)


def body(seg):
    me = D.meshes.new('body'); bm = bmesh.new()
    v = [bm.verts.new(c) for c in [(-W/2, -DP/2, .004), (W/2, -DP/2, .004), (W/2, DP/2, .004), (-W/2, DP/2, .004), (-W/2, -DP/2, H0), (W/2, -DP/2, H0), (W/2, DP/2, H1), (-W/2, DP/2, H1)]]
    for f in ((3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)): bm.faces.new([v[i] for i in f])
    bm.to_mesh(me); o = D.objects.new('body', me); S.collection.objects.link(o)
    b = o.modifiers.new('b', 'BEVEL'); b.width = .009; b.segments = seg; b.limit_method = 'NONE'; me.shade_smooth(); o.modifiers.new('w', 'WEIGHTED_NORMAL'); return add(o, shell, TURN)


def text(s, u, v, size, font, n, tilt=0):
    c = D.curves.new('t', 'FONT'); c.body = s; c.size = size; c.font = font; c.align_x = 'CENTER'; c.align_y = 'CENTER'; o = D.objects.new('t', c); S.collection.objects.link(o)
    o.location = (u, v, n); o.rotation_euler = (0, 0, tilt); bpy.context.view_layer.update(); return add(o, ink)


KU, LU, HU = .013, .1, -.093
row = lambda i: .0685 - i * .0343


def relief(seg):
    """What the mesh keeps. Returns the fixed pieces, Ksum's key and Ksum's lamp."""
    fixed = [body(2 + 3 * (seg > 1))]
    for i in range(12): fixed.append(box((KU + (i % 3 - 1) * .0255, .013 - (i // 3) * .0232, .0035), (.0195, .0165, .007), keym, .0022, seg))
    for s in (-1, 1): fixed.append(box((HU, s * .072, .004), (.057, .052, .012), shell, .004, seg))
    keys = [box((LU, row(i) - .0085, .0032), (.060, .0115, .0062), keym, .002, seg) for i in range(5)]
    lamps = [box((LU - .0258, row(i) + .0062, .0022), (.0075, .0085, .004), off if i else lens, .0012, seg) for i in range(5)]
    return fixed + keys[1:] + lamps[1:], keys[0], lamps[0]


def join(list_, name, origin=Vector()):
    bpy.ops.object.select_all(action='DESELECT')
    for o in list_: o.select_set(True)
    bpy.context.view_layer.objects.active = list_[0]; bpy.ops.object.convert(target='MESH')
    if len(list_) > 1: bpy.ops.object.join()
    o = bpy.context.object; o.name = o.data.name = name; o.data.transform(Matrix.Translation(-origin) @ o.matrix_world); o.matrix_world = Matrix.Translation(origin)
    # Nothing under the pieces is ever seen.
    bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.normal.z < -.72], context='FACES'); bm.to_mesh(o.data); bm.free(); return o


def one(o, name, rough=.45):
    m = mat(name, (1, 1, 1)); o.data.materials.clear(); o.data.materials.append(m)
    for p in o.data.polygons: p.material_index = 0
    return m


def image(m, file=None, size=None):
    i = D.images.load(file) if file else D.images.new(m.name, *size); n = m.node_tree.nodes.new('ShaderNodeTexImage'); n.image = i; m.node_tree.nodes.active = n; return n


def bake(low, high, node, file, cage, ao=.55):
    import numpy as np
    S.cycles.samples = 24; out = []
    for kind in ('DIFFUSE', 'AO'):
        bpy.ops.object.select_all(action='DESELECT')
        for o in high: o.select_set(True)
        low.select_set(True); bpy.context.view_layer.objects.active = low
        bpy.ops.object.bake(type=kind, pass_filter={'COLOR'} if kind == 'DIFFUSE' else {'NONE'}, use_selected_to_active=True, cage_extrusion=cage, max_ray_distance=cage * 2, margin=6)
        out.append(np.array(node.image.pixels[:]).reshape(-1, 4))
    a = out[0]; a[:, :3] *= 1 - ao + ao * out[1][:, :1]; a[:, 3] = 1; node.image.pixels[:] = a.ravel(); node.image.filepath_raw = file; node.image.file_format = 'PNG'; node.image.save()


# ---- the phone
high = list(relief(3)); high = high[0] + high[1:]
for c, s in (((KU, -.022, .0002), (.082, .098, .0022)), ((LU, 0, .0002), (.071, .176, .0022)), ((HU, 0, .0004), (.064, .205, .003))): high.append(box(c, s, dark))
for k in range(6): high.append(box((KU, .056 + k * .0065, .0001), (.066, .0024, .0008), dark))
for i, t in enumerate((.012, -.008, .01, -.014, .006)): high.append(box((LU + .0065, row(i) + .0062, .0016), (.047, .0125, .0009), paper, rot=(0, 0, t)))
sans, hand = D.fonts.load(HERE + '../../../Fonts/BarlowCondensed-Bold.ttf'), D.fonts.load('C:/Windows/Fonts/segoescb.ttf')
for i, s in enumerate('1 2 3 4 5 6 7 8 9 * 0 #'.split()): high.append(text(s, KU + (i % 3 - 1) * .0255, .013 - (i // 3) * .0232 - (.002 if s == '*' else 0), .0125, sans, .00715))
high.append(text('KSUM', LU + .0065, row(0) + .006, .0118, hand, .0023, .03))
fixed, key, lamp = relief(1)
low = [join(fixed, 'SM_PhoneBody'), join([key], 'SM_PhoneKey'), join([lamp], 'SM_PhoneLamp')]
skin = mat('T_Phone', (1, 1, 1)); back = ON.inverted(); strip = {1: (0, 0), 2: (0, .34), 3: (0, .68), 4: (.105, 0)}
for o in low:
    o.data.materials.clear(); o.data.materials.append(skin); uv = (o.data.uv_layers.active or o.data.uv_layers.new()).data
    for p in o.data.polygons:
        p.material_index = 0; n = back.to_3x3() @ p.normal; big = o is low[0] and p.area > .00001 and all(abs((TURN.inverted() @ o.data.vertices[i].co).z) < .1 for i in p.vertices)
        side = 0 if n.z > .45 or not big else (1 if n.y < -.6 else 2) if abs(n.y) > abs(n.x) else (3 if n.x < 0 else 4)
        for l in p.loop_indices:
            q = back @ o.data.vertices[o.data.loops[l].vertex_index].co
            if not side: uv[l].uv = (.004 + .992 * (q.x / W + .5), .225 + .77 * (q.y / LONG + .5))
            else:
                a = q.x / W + .5 if side < 3 else q.y / LONG + .5; v0, u0 = strip[side]; uv[l].uv = (u0 + .01 + .30 * a, v0 + .098 + 1.0 * max(-.095, q.z) + .001)
node = image(skin, size=(1024, 1024))
bake(low[0], high, node, HERE + 'T_Phone.png', .009)
for o in high: D.objects.remove(o)
# ---- handset: the same blended blocks, 1.1 mm voxels brought down
rest = ON @ Matrix.Translation((HU, 0, .012)); parts = []
for s in (-1, 1): parts.append(box((0, s * .081, .014), (.052, .058, .030), shell, .010, 3, Matrix(), (s * math.radians(-7), 0, 0)))
c = D.curves.new('grip', 'CURVE'); c.dimensions = '3D'; c.bevel_depth = .0165; c.bevel_resolution = 10; c.use_fill_caps = True; sp = c.splines.new('BEZIER'); sp.bezier_points.add(2)
for p, co in zip(sp.bezier_points, ((0, -.076, .021), (0, 0, .040), (0, .076, .021))): p.co = co; p.handle_left_type = p.handle_right_type = 'AUTO'
g = D.objects.new('grip', c); S.collection.objects.link(g); g.scale = (1.25, 1, .78); parts.append(g)
bpy.ops.object.select_all(action='DESELECT')
for o in parts: o.select_set(True)
bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.convert(target='MESH'); bpy.ops.object.join(); h = bpy.context.object; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
r = h.modifiers.new('r', 'REMESH'); r.mode = 'VOXEL'; r.voxel_size = .0011; r.use_smooth_shade = True; z = h.modifiers.new('s', 'SMOOTH'); z.factor = .5; z.iterations = 14; bpy.ops.object.convert(target='MESH')
h.data.materials.clear(); h.data.materials.append(shell); h.data.transform(rest); full = h
hs = full.copy(); hs.data = full.data.copy(); S.collection.objects.link(hs); hs.name = hs.data.name = 'SM_PhoneHandset'
k = hs.modifiers.new('d', 'DECIMATE'); k.ratio = 2000 / sum(len(p.vertices) - 2 for p in hs.data.polygons); bpy.ops.object.select_all(action='DESELECT'); hs.select_set(True); bpy.context.view_layer.objects.active = hs; bpy.ops.object.convert(target='MESH'); hs.data.shade_smooth()
grip = mat('T_PhoneHandset', (1, 1, 1)); hs.data.materials.clear(); hs.data.materials.append(grip)
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(70), island_margin=.012); bpy.ops.object.mode_set(mode='OBJECT')
for l in hs.data.uv_layers.active.data: l.uv = (l.uv.x, .06 + l.uv.y * .94)
node2 = image(grip, size=(512, 512)); bake(hs, [full], node2, HERE + 'T_PhoneHandset.png', .003, .3); D.objects.remove(full)
px = list(node2.image.pixels)  # the cord keeps one plain patch
srgb = lambda v: v * 12.92 if v <= .0031308 else 1.055 * v ** (1 / 2.4) - .055
for y in range(26):
    for x in range(512): px[(y * 512 + x) * 4:(y * 512 + x) * 4 + 3] = [srgb(v) for v in (.33, .29, .22)]
node2.image.pixels[:] = px; node2.image.save()
pivot = rest.translation.copy(); hs.data.transform(Matrix.Translation(-pivot)); hs.matrix_world = Matrix.Translation(pivot)
# ---- cord: one mesh, resting. UV1 and UV2 carry the way of each point to the lifted shape, in metres.
goal = Matrix.Translation((-.44, -.54, .35)) @ Matrix.Rotation(math.radians(28), 4, 'Z') @ Matrix.Rotation(math.radians(38), 4, 'X') @ Matrix.Rotation(math.radians(-55), 4, 'Y')
hook = Vector((0, -.108, .008)); e = TURN @ Vector((-W / 2, .055, .022)); A0 = rest @ hook; TURNS, STEP = 84, 6


def cat(P, t):
    i = min(int(t), len(P) - 2); f = t - i; a, b, c_, d = P[max(i - 1, 0)], P[i], P[i + 1], P[min(i + 2, len(P) - 1)]
    return .5 * ((2 * b) + (c_ - a) * f + (2 * a - 5 * b + 4 * c_ - d) * f * f + (3 * b - a - 3 * c_ + d) * f ** 3)


def coil(m, lifted, like=None):
    """like = frames of the resting coil: each turn keeps its side, so the coil stays round halfway."""
    z = .0085; a = m @ hook; dn = (m.to_3x3() @ Vector((0, -1, 0))).normalized(); q = lambda x, y: Vector((A0.x + x, A0.y + y, z))
    mid = [a.lerp(e, .2) + Vector((0, 0, -.05)), a.lerp(e, .42) + Vector((-.03, 0, -.085)), a.lerp(e, .62) + Vector((-.045, 0, -.08)), a.lerp(e, .8) + Vector((-.04, 0, -.05)), a.lerp(e, .93) + Vector((-.03, 0, -.02))] if lifted else \
        [q(-.03, -.055), q(-.115, -.045), q(-.165, .03), q(-.125, .105), q(-.07, .135)]
    for v in mid: v.z = max(v.z, z)
    P = [a, a + dn * .022 + Vector((0, 0, 0 if lifted else -.010))] + mid + [e + Vector((-.02, -.003, -.008)), e]
    raw = [cat(P, k / 400 * (len(P) - 1)) for k in range(401)]; acc = [0]
    for p, r_ in zip(raw, raw[1:]): acc.append(acc[-1] + (r_ - p).length)
    n = TURNS * STEP; out = []; j = 0; sd = None; frames = []
    for k in range(n + 1):
        d = acc[-1] * k / n
        while j < 399 and acc[j + 1] < d: j += 1
        p = raw[j].lerp(raw[j + 1], (d - acc[j]) / max(acc[j + 1] - acc[j], 1e-9)); T = (raw[min(j + 3, 400)] - raw[max(j - 3, 0)]).normalized(); sd = (sd - T * sd.dot(T) if sd else T.cross(Vector((0, 0, 1)))).normalized(); up = sd.cross(T)
        if like: sd = like[k][0].rotation_difference(T) @ like[k][1]; up = sd.cross(T)
        frames.append((T.copy(), sd.copy()))
        an = 2 * math.pi * k / STEP; rad = sd * math.cos(an) + up * math.sin(an); out.append((p + rad * .0066 * min(1, d / .03, (acc[-1] - d) / .018), rad, T))
    ring = []
    for k, (p, rad, T) in enumerate(out):
        way = (out[min(k + 1, n)][0] - out[max(k - 1, 0)][0]).normalized(); s1 = way.cross(rad).normalized(); s2 = s1.cross(way)
        ring.append([p + (s1 * math.cos(b) + s2 * math.sin(b)) * .0019 for b in (math.pi / 4 + i * math.pi / 2 for i in range(4))])
    return ring, frames


R0, kept = coil(rest, False); R1, _ = coil(goal, True, kept)
mid = [[a.lerp(b, .5) for a, b in zip(p, q)] for p, q in zip(R0, R1)]; centre = [sum((v for r_ in mid[k:k + STEP] for v in r_), Vector()) / (4 * STEP) for k in range(len(mid) - STEP)]
wide = sorted((sum(mid[k], Vector()) / 4 - centre[k]).length * 1000 for k in range(20, len(centre) - 20)); print('CORD halfway radius mm: least %.1f, tenth %.1f, middle %.1f' % (wide[0], wide[len(wide) // 10], wide[len(wide) // 2]))
me = D.meshes.new('SM_PhoneCord'); n = len(R0)
me.from_pydata([v for r_ in R0 for v in r_], [], [(k * 4 + i, k * 4 + (i + 1) % 4, k * 4 + 4 + (i + 1) % 4, k * 4 + 4 + i) for k in range(n - 1) for i in range(4)])
cord = D.objects.new('SM_PhoneCord', me); S.collection.objects.link(cord); me.materials.append(grip); me.shade_smooth(); way = [b - a for r0, r1 in zip(R0, R1) for a, b in zip(r0, r1)]
for name in ('UVMap', 'WayXY', 'WayZ'): me.uv_layers.new(name=name)
for l in me.loops:
    v = way[l.vertex_index]; me.uv_layers[0].data[l.index].uv = (.5, .025); me.uv_layers[1].data[l.index].uv = (v.x, v.y); me.uv_layers[2].data[l.index].uv = (v.z, 0)
bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
# ---- note, notepad and pencil, right of the phone
desk = mat('T_PhoneDesk', (1, 1, 1)); image(desk, HERE + 'T_PhoneDesk.png')


def paint(o, u):
    o.data.materials.clear(); o.data.materials.append(desk); lay = (o.data.uv_layers.active or o.data.uv_layers.new()).data
    for l in lay: l.uv = u
    return o


bpy.ops.mesh.primitive_grid_add(x_subdivisions=5, y_subdivisions=20, size=1); note = bpy.context.object; note.data.uv_layers.active or note.data.uv_layers.new()
for l in note.data.loops: v = note.data.vertices[l.vertex_index].co; note.data.uv_layers.active.data[l.index].uv = ((v.x + .5) * 652 / 1024 + .002, 1 - (.5 - v.y) * .885 - .004)
for v in note.data.vertices:
    x, y = v.co.x, v.co.y; j = .012 * math.sin(y * 23) + .009 * math.sin(y * 61) if x > .49 else 0; v.co = ((x + j) * .105, y * .074, .0012 + .007 * max(0, abs(x + y) - .55) ** 1.5)
note.data.materials.append(desk); note.data.shade_smooth(); note.matrix_world = Matrix.Translation((.222, -.085, 0)) @ Matrix.Rotation(math.radians(17), 4, 'Z')
NP, NW, NH, PT = Vector((.445, .025, 0)), .17, .235, .0098; PAD = Matrix.Translation((NP.x, NP.y, PT)) @ Matrix.Rotation(math.radians(-7), 4, 'Z')
flat = lambda c, s, u: paint(box(c, s, desk, 0, 1, PAD), u)
things = [note, flat((0, 0, -.0078), (NW + .006, NH + .006, .004), (.72, .5)), flat((0, 0, -.003), (NW, NH, .0056), (.3, .02))]
for k in range(17):
    bpy.ops.mesh.primitive_torus_add(major_radius=.0062, minor_radius=.0008, major_segments=9, minor_segments=3); o = bpy.context.object; o.data.shade_smooth(); o.matrix_world = PAD @ Matrix.Translation((-NW / 2 + .013 + k * .009, NH / 2 - .004, -.002)) @ Matrix.Rotation(math.pi / 2, 4, 'Y'); things.append(paint(o, (.78, .5)))
a, b = PAD @ Vector((NW / 2 + .020, -.075, -.0055)), PAD @ Vector((NW / 2 + .028, .06, -.0055)); axis = (a - b).normalized()
for r1, r2, d, at, u in ((.0036, .0036, (a - b).length, (a + b) / 2, (.86, .5)), (.0036, .0012, .010, a + axis * .005, (.95, .5)), (.0012, .0002, .004, a + axis * .012, (.95, .05))):
    bpy.ops.mesh.primitive_cone_add(vertices=7, radius1=r1, radius2=r2, depth=d); o = bpy.context.object; o.data.shade_smooth(); o.matrix_world = Matrix.Translation(at) @ axis.to_track_quat('Z', 'Y').to_matrix().to_4x4(); things.append(paint(o, u))
table = join(things, 'SM_PhoneDesk')
me = D.meshes.new('SM_PhonePage'); me.from_pydata([PAD @ Vector((x * NW / 2, y * NH / 2, .0004)) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))], [], [(0, 1, 2, 3)]); page = D.objects.new('SM_PhonePage', me); S.collection.objects.link(page)
for l, u in zip(me.uv_layers.new().data, ((0, 0), (1, 0), (1, 1), (0, 1))): l.uv = u
pm = mat('page', (.66, .60, .47)); me.materials.append(pm)
# ---- out
os.makedirs(HERE + 'fbx', exist_ok=True); tris = {}
for o in low + [hs, cord, table, page]:
    tris[o.name] = sum(len(p.vertices) - 2 for p in o.data.polygons); keep = o.matrix_world.copy(); o.matrix_world = Matrix(); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=HERE + f'fbx/{o.name}.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_mesh_modifiers=True, bake_anim=False, add_leaf_bones=False); o.matrix_world = keep
ue = lambda v: [round(v.y * 100, 3), round(v.x * 100, 3), round(v.z * 100, 3)]     # X away from the camera, Y right, centimetres
q = (goal.to_3x3() @ rest.to_3x3().inverted()).to_quaternion(); tilt = Quaternion((q.w, -q.y, -q.x, -q.z))
at = lambda i: ON @ Vector((LU + .036, row(i) - .001, .004))
json.dump(dict(triangles=tris, total=sum(tris.values()), handset=ue(pivot), hook=ue(A0 - pivot), hook_lifted=ue(goal @ hook), turn_xyzw=[round(v, 5) for v in (tilt.x, tilt.y, tilt.z, tilt.w)],
     press=ue(ON.to_3x3() @ Vector((0, 0, -.0032))), first_line=ue(at(0)), last_line=ue(at(4)), page=ue(PAD.translation), caption=ue(PAD @ Vector((0, -NH / 2, 0)))), open(HERE + 'pose.json', 'w'), indent=1)
print('PHONE', tris, sum(tris.values()))
# ---- the two shots, to compare with the approved ones
if 'check' in os.sys.argv:
    for m, rough in ((skin, .42), (grip, .42), (desk, .85)):
        t = m.node_tree; t.links.new(next(n_ for n_ in t.nodes if n_.type == 'TEX_IMAGE').outputs[0], t.nodes['Principled BSDF'].inputs['Base Color']); t.nodes['Principled BSDF'].inputs['Roughness'].default_value = rough
    glow = mat('glow', (1, .4, .012)); glow.node_tree.nodes['Principled BSDF'].inputs['Emission Color'].default_value = (1, .4, .012, 1); glow.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = 7; low[2].data.materials.clear(); low[2].data.materials.append(glow)
    wood = mat('wood', (.10, .05, .022), .5); box((0, .1, -.02), (2, .9, .04), wood, frame=Matrix())
    def lamp_(at_, to, w, cone):
        l = D.lights.new('l', 'SPOT'); l.energy = w; l.color = (1, .80, .58); l.shadow_soft_size = .013; l.spot_size = math.radians(cone); l.spot_blend = .65; o = D.objects.new('l', l); S.collection.objects.link(o); o.location = at_; o.rotation_euler = (Vector(to) - o.location).to_track_quat('-Z', 'Y').to_euler()
    lamp_((.85, .39, 1.17), (-.04, -.01, 0), 100, 33); lamp_((1.05, .39, .97), NP, 34, 26)
    cam = D.cameras.new('c'); co = D.objects.new('c', cam); S.collection.objects.link(co); S.camera = co; S.world = D.worlds.new('w'); S.cycles.samples = 48; S.cycles.use_denoising = True; S.view_settings.view_transform = 'AgX'; S.render.resolution_x, S.render.resolution_y = 1600, 900
    def shoot(name, eye, to, fov):
        co.location = eye; co.rotation_euler = (Vector(to) - Vector(eye)).to_track_quat('-Z', 'Y').to_euler(); cam.angle = math.radians(fov); S.render.filepath = HERE + f'check-{name}.png'; bpy.ops.render.render(write_still=True)
    shoot('idle', (-.10, -.96, .64), (-.08, .07, .02), 38); shoot('call', (.30, -.58, .72), (.305, .025, .01), 36)
    for v, w in zip(cord.data.vertices, way): v.co += w * .45
    H = (A0.lerp(goal @ hook, .45)); q45 = Quaternion().slerp(q, .45); hs.matrix_world = Matrix.Translation(H - q45 @ (A0 - pivot)) @ q45.to_matrix().to_4x4(); shoot('lift', (-.10, -.96, .64), (-.08, .07, .02), 38)
