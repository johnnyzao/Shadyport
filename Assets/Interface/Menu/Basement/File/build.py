"""Police file of the menu page, light version of the still approved on 2026-12-22.  blender -b -P build.py [-- check]

Metres. X is right and Y is away from the reader. The origin of the folder is the middle of its fold, on the bench; each
piece that moves has its own origin. Writes fbx/, T_File.png, pose.json (compared with ShadyportMenuSceneFile.cpp by
Tests/file_page.py) and, with "check", check-*.png.
"""
import bpy, bmesh, json, math, os, sys
import numpy as np
from mathutils import Vector, Matrix, noise
HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/') + '/'
bpy.ops.wm.read_factory_settings(use_empty=True)
D, S = bpy.data, bpy.context.scene
FW, FH, TAB = .262, .342, .020          # one half of the folder
SW, SH, LX = .232, .3115, .133          # sheets of paper, and how far their middle is from the fold
PZ, ZL, ZR = .0098, .0066, .0094        # hinge of the cover, top sheet on the left and on the right
PW, PH = .176, .100                     # photograph
PULL = .085                             # how far the near edge of a sheet curls up when it is pulled away

# ---- one picture: card on the upper part, then plain patches. Alpha says where it is metal.
N = 1024
rng = np.random.default_rng(7)


def cloud(cells, size=N):
    g = rng.random((cells + 1, cells + 1)); t = np.linspace(0, cells, size, endpoint=False); i = t.astype(int); f = t - i; f = f * f * (3 - 2 * f)
    a = g[i][:, i] * (1 - f) + g[i][:, i + 1] * f; b = g[i + 1][:, i] * (1 - f) + g[i + 1][:, i + 1] * f; return a * (1 - f[:, None]) + b * f[:, None]


grain = sum(cloud(c) * w for c, w in ((6, .34), (17, .26), (47, .2), (140, .12), (400, .08)))
grain = np.clip((grain - .3) / .42, 0, 1); shade = 1.12 - .42 * grain + (rng.random((N, N)) - .5) * .05
pic = np.ones((N, N, 4), np.float32); pic[:, :, :3] = np.array((.43, .255, .105)) * shade[:, :, None]; pic[:, :, 3] = 0
PATCH = dict(paper=((.52, .48, .385), 0), steel=((.50, .50, .51), 1), inner=((.34, .33, .31), 1), dark=((.02, .02, .02), 0), wheel=((.16, .15, .14), 1))
STRIP = .10     # of the picture, at the bottom
for k, (colour, metal) in enumerate(PATCH.values()):
    a, b = k * N // 5, (k + 1) * N // 5; pic[:int(N * STRIP), a:b, :3] = np.array(colour) * (1 + (rng.random((int(N * STRIP), b - a, 1)) - .5) * .05); pic[:int(N * STRIP), a:b, 3] = metal
rgb = np.clip(pic[:, :, :3], 0, 1); pic[:, :, :3] = np.where(rgb <= .0031308, rgb * 12.92, 1.055 * rgb ** (1 / 2.4) - .055)
image = D.images.new('T_File', N, N, alpha=True); image.alpha_mode = 'CHANNEL_PACKED'; image.pixels[:] = pic.ravel(); image.filepath_raw = HERE + 'T_File.png'; image.file_format = 'PNG'; image.save()
spot = lambda name: ((list(PATCH).index(name) + .5) / 5, STRIP / 2)


def look(name, file=None, colour=(1, 1, 1), rough=.85, metal=0):
    m = D.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; b.inputs['Roughness'].default_value = rough; b.inputs['Base Color'].default_value = (*colour, 1)
    if file:
        i = m.node_tree.nodes.new('ShaderNodeTexImage'); i.image = file if not isinstance(file, str) else D.images.load(file); m.node_tree.links.new(i.outputs[0], b.inputs['Base Color'])
        if metal: m.node_tree.links.new(i.outputs[1], b.inputs['Metallic'])
    return m


CARD, STEEL = look('card', image), look('steel', image, rough=.32, metal=1)


def new(name, verts, faces, uv, material):
    """uv = one for each corner of each face, or one place of the picture for everything."""
    me = D.meshes.new(name); me.from_pydata([tuple(v) for v in verts], [], faces); layer = me.uv_layers.new(name='UVMap')
    for p in me.polygons:
        for k, l in enumerate(p.loop_indices): layer.data[l].uv = uv if isinstance(uv, tuple) else uv[p.index][k]
    me.materials.append(material); o = D.objects.new(name, me); S.collection.objects.link(o); return o


def flat(o, at, turn=0): o.data.transform(Matrix.Translation(at) @ Matrix.Rotation(math.radians(turn), 4, 'Z')); return o


def half(side, z, tab):
    """Half of the folder, a cut-out with rounded corners and 1.1 mm of card."""
    r, thick = .012, .0011
    p = [(0, -FH / 2)] + [(FW - r + r * math.sin(k * math.pi / 10), -FH / 2 + r - r * math.cos(k * math.pi / 10)) for k in range(6)] + [(FW - r + r * math.cos(k * math.pi / 10), FH / 2 - r + r * math.sin(k * math.pi / 10)) for k in range(6)]
    if tab: p += [(.205, FH / 2), (.197, FH / 2 + .017), (.190, FH / 2 + TAB), (.085, FH / 2 + TAB), (.078, FH / 2 + .017), (.070, FH / 2)]
    p += [(0, FH / 2)]; p = [(side * x, y) for x, y in (p if side > 0 else p[::-1])]; n = len(p)
    vs = [(x, y, z + thick) for x, y in p] + [(x, y, z) for x, y in p]
    fs = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))] + [(k, k + n, (k + 1) % n + n, (k + 1) % n) for k in range(n)]
    where = lambda v: (.5 + v[0] / .56, STRIP + .02 + (v[1] + FH / 2 + .004) / .40 * (.98 - STRIP))
    return new('half', vs, fs, [[(where(vs[i])[0] + (.013 if f[0] >= n and len(f) > 4 else 0), where(vs[i])[1]) for i in f] for f in fs], CARD)


def sheet(at, z, turn, thick=.0009):
    """Blank sheet of the pile: top and edges."""
    x, y = SW / 2, SH / 2; c = [(-x, -y), (x, -y), (x, y), (-x, y)]; vs = [(*q, 0) for q in c] + [(*q, -thick) for q in c]
    return flat(new('blank', vs, [(0, 1, 2, 3)] + [(k, k + 4, (k + 1) % 4 + 4, (k + 1) % 4) for k in range(4)], spot('paper'), CARD), (*at, z), turn)


def leaf(name, w, h, nx, ny, material, wave, curl=0, corner=1, back=False, seed=0):
    """Printed sheet: UV 0 to 1 over it. curl lifts its near corner. back = a blank other side."""
    vs, fs, uv = [], [], []
    for j in range(ny + 1):
        for i in range(nx + 1):
            u, v = i / nx, j / ny; x, y = (u - .5) * w, (v - .5) * h; e = max(0, ((u if corner > 0 else 1 - u) - .70) / .30) * max(0, (.34 - v) / .34)
            vs.append((x, y, wave * (1 + noise.noise((x * 9 + seed, y * 9, seed))) + curl * e * e))
    for j in range(ny):
        for i in range(nx):
            a = j * (nx + 1) + i; q = (a, a + 1, a + nx + 2, a + nx + 1); fs.append(q); uv.append([((k % (nx + 1)) / nx, (k // (nx + 1)) / ny) for k in q])
    if back:
        n = len(vs); vs += [(x, y, z - .0001) for x, y, z in vs]
        for f in list(fs): fs.append(tuple(i + n for i in reversed(f))); uv.append([(.015, .015)] * 4)
    o = new(name, vs, fs, uv, material); o.data.shade_smooth(); return o


def tube(points, r, sides, where, material, half_=False):
    vs, fs = [], []; P = [Vector(p) for p in points]
    for k, p in enumerate(P):
        way = (P[min(k + 1, len(P) - 1)] - P[max(k - 1, 0)]).normalized(); a = way.cross(Vector((0, 0, 1))).normalized(); b = a.cross(way)
        for i in range(sides + half_):
            t = (math.pi * i / sides) if half_ else 2 * math.pi * i / sides; vs.append(p + (a * math.cos(t) + b * math.sin(t)) * r)
    n = sides + half_
    for k in range(len(P) - 1):
        for i in range(sides): j = (i + 1) % n if not half_ else i + 1; fs.append((k * n + i, k * n + j, k * n + n + j, k * n + n + i))
    o = new('tube', vs, fs, spot(where) if isinstance(where, str) else where, material); o.data.shade_smooth(); b_ = bmesh.new(); b_.from_mesh(o.data); bmesh.ops.recalc_face_normals(b_, faces=b_.faces)
    if sum((f.normal.z for f in b_.faces)) < -1e-6 and half_: bmesh.ops.reverse_faces(b_, faces=b_.faces)
    b_.to_mesh(o.data); b_.free(); return o


def block(c, s, bevel, where='steel', seg=2):
    bpy.ops.mesh.primitive_cube_add(size=1, location=c); o = bpy.context.object; o.scale = s; bpy.ops.object.transform_apply(location=True, rotation=False, scale=True)
    if bevel:
        b = o.modifiers.new('b', 'BEVEL'); b.width = bevel; b.segments = seg; b.limit_method = 'NONE'; o.data.shade_smooth(); o.modifiers.new('w', 'WEIGHTED_NORMAL')
        bpy.ops.object.convert(target='MESH'); o = bpy.context.object
    o.data.materials.clear(); o.data.materials.append(STEEL); lay = o.data.uv_layers.active or o.data.uv_layers.new()
    for l in lay.data: l.uv = spot(where)
    return o


def join(parts, name):
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts:
        while len(o.data.uv_layers) > 1: o.data.uv_layers.remove(o.data.uv_layers[-1])
        o.data.uv_layers[0].name = 'UVMap'; o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    if len(parts) > 1: bpy.ops.object.join()
    o = bpy.context.object; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); o.name = o.data.name = name; return o


pages = {n: look(n, HERE + f'../../../../../output/cadastro-menu-01/{f}.png' if 'check' in sys.argv else None) for n, f in (('left', 'esquerda'), ('right', 'direita'), ('mug', 'retrato'))}
stamp = look('stamp', colour=(.02, .02, .025))
# ---- what stays on the bench: right half, fold and pile
fold = [tube([(k * .0035, -FH / 2, .0010), (k * .0035, FH / 2, .0010)], .0011, 5, (.5, .6), CARD, True) for k in (-1, 0, 1)]
back = join([half(1, .0006, True)] + fold + [sheet((LX + .0018 * ((k * 7) % 3 - 1), .0014 * ((k * 5) % 3 - 1)), .0035 + k * .0009, (.8, -.6, .4, -.9, .5, -.3, .2)[k]) for k in range(7)], 'SM_FileBack')
# ---- the cover, around its hinge
cover = join([half(-1, .0006, False)] + [sheet((-LX - .001 + .0018 * ((k * 7) % 3 - 1), .0012 * ((k * 5) % 3 - 1)), .0035 + k * .0009, (.7, -.5, .3, -.25)[k]) for k in range(4)], 'SM_FileCover')
left = join([flat(leaf('l', SW, SH, 12, 14, pages['left'], .0004, .010, -1, seed=1), (-LX, 0, ZL), .3)], 'SM_FileLeft')
AT = Vector((-LX + .002, .0745, ZL + .0016)); MUG = Matrix.Translation(AT) @ Matrix.Rotation(math.radians(-1.4), 4, 'Z')
photo = leaf('p', PW, PH, 8, 5, pages['mug'], .0003, .004, seed=5); photo.data.transform(MUG); photo = join([photo], 'SM_FilePhoto')
wire = []
for u in (-.062, .066):
    # Thin steel clip over the upper edge of the photograph.
    a = .0042; turn = MUG @ Matrix.Translation((u, PH / 2 - .0025, .0014)) @ Matrix.Rotation(.12, 4, 'Z')
    p = [(-a * .45, -.012, 0), (-a * .45, .002, 0), (0, .0045, 0), (a * .55, .002, 0), (a * .55, -.017, 0), (-.0002, -.0205, 0), (-a, -.017, 0), (-a, .003, 0), (0, .0078, 0), (a, .003, 0), (a, -.012, 0)]
    wire.append(tube([turn @ Vector(q) for q in p], .00055, 4, 'steel', STEEL))
clips = join(wire, 'SM_FileClips')
x0, y0, wx, wy = -.5 * FW, .0, .150, .1005          # name of the file outside the cover, seen from the other side
mark = new('SM_FileStamp', [(x0 - wx / 2, -wy / 2 + .012, .0004), (x0 + wx / 2, -wy / 2 + .012, .0004), (x0 + wx / 2, wy / 2 + .012, .0004), (x0 - wx / 2, wy / 2 + .012, .0004)], [(3, 2, 1, 0)], [[(1, 1), (0, 1), (0, 0), (1, 0)]], stamp)
for o in (cover, left, photo, clips, mark): o.data.transform(Matrix.Translation((0, 0, -PZ)))
# ---- the sheet that is pulled away. UV1 and UV2 carry the way of each point, in metres.
right = leaf('SM_FileRight', SW, SH, 12, 18, pages['right'], .0003, back=True, seed=2)
way = [PULL * (.5 - v.co.y / SH) ** 2 for v in right.data.vertices]
for n in ('WayXY', 'WayZ'): right.data.uv_layers.new(name=n)
for l in right.data.loops: right.data.uv_layers[1].data[l.index].uv = (0, 0); right.data.uv_layers[2].data[l.index].uv = (way[l.vertex_index], 0)
# ---- steel lighter lying on its side, open
parts = [block((0, -.0105, .0065), (.038, .035, .013), .0032, seg=3), block((0, .0075, .0065), (.0350, .0022, .0112), .0004, 'inner', 1), block((-.0035, .0155, .0065), (.0235, .0150, .0098), .0016, 'inner')]
for u in (-.0105, -.0035, .0035):
    for w in (.0122, .0188): bpy.ops.mesh.primitive_circle_add(vertices=8, radius=.00175, fill_type='NGON', location=(u, w, .01146)); o = bpy.context.object; o.data.materials.append(STEEL); (o.data.uv_layers.active or o.data.uv_layers.new()); [setattr(l, 'uv', spot('dark')) for l in o.data.uv_layers.active.data]; parts.append(o)
bpy.ops.mesh.primitive_cylinder_add(vertices=14, radius=.0042, depth=.0052, location=(.0125, .0150, .0065)); o = bpy.context.object; o.data.shade_smooth(); o.data.materials.append(STEEL); [setattr(l, 'uv', spot('wheel')) for l in o.data.uv_layers.active.data]; parts.append(o)
lid = [block((-.0195, .0112, .0065), (.038, .0208, .013), .0032, seg=3), block((-.0195, .0013, .0065), (.0345, .0016, .0108), 0, 'dark')]
for o in lid: o.data.transform(Matrix.Translation((.0195, .0078, 0)) @ Matrix.Rotation(math.radians(-112), 4, 'Z') )
parts += lid + [block((.0195, .0078, .0065), (.0032, .0075, .0032), .0008, 'steel', 1)]
lighter = join(parts, 'SM_FileLighter')
lighter.data.transform(Matrix.Rotation(math.radians(2.5), 4, 'Z') @ Matrix.Translation((.312, -.015, .0001)) @ Matrix.Rotation(math.radians(24), 4, 'Z'))
# ---- out
pieces = [back, cover, left, photo, clips, mark, right, lighter]; os.makedirs(HERE + 'fbx', exist_ok=True); tris = {}
for o in pieces:
    bm = bmesh.new(); bm.from_mesh(o.data)
    # Nothing under the pieces is ever seen, but the cover turns over.
    if o in (back, lighter): bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.normal.z < -.9], context='FACES')
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4]); bm.to_mesh(o.data); bm.free()
    tris[o.name] = sum(len(p.vertices) - 2 for p in o.data.polygons); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=HERE + f'fbx/{o.name}.fbx', use_selection=True, object_types={'MESH'}, mesh_smooth_type='FACE', use_mesh_modifiers=True, bake_anim=False, add_leaf_bones=False)
# In the axes of the imported meshes: X right, Y towards the reader, centimetres.
ue = lambda v: [round(v[0] * 100, 3), round(-v[1] * 100, 3) + 0., round(v[2] * 100, 3)]
json.dump(dict(triangles=tris, total=sum(tris.values()) + tris['SM_FileRight'], hinge=ue((0, 0, PZ)), sheet=ue((LX, 0, ZR)), sheet_turn=.35, sheet_size=[SW * 100, SH * 100], half=[FW * 100, FH * 100], photo=[PW * 100, PH * 100],
     stamp=[wx * 100, wy * 100]), open(HERE + 'pose.json', 'w'), indent=1)
print('FILE', tris, sum(tris.values()) + tris['SM_FileRight'])
if 'check' in sys.argv:
    S.render.engine = 'CYCLES'; S.cycles.samples = 24; S.cycles.use_denoising = True; S.view_settings.view_transform = 'AgX'; S.render.resolution_x, S.render.resolution_y = 960, 540; S.world = D.worlds.new('w')
    wood = look('wood', colour=(.10, .05, .022), rough=.5); new('bench', [(-1, -.35, 0), (1, -.35, 0), (1, .45, 0), (-1, .45, 0)], [(0, 1, 2, 3)], (.5, .5), wood)
    l = D.lights.new('l', 'SPOT'); l.energy = 118; l.color = (1, .81, .60); l.shadow_soft_size = .014; l.spot_size = math.radians(32); l.spot_blend = .8; o = D.objects.new('l', l); S.collection.objects.link(o); o.location = (.75, .40, 1.17); o.rotation_euler = (-o.location).to_track_quat('-Z', 'Y').to_euler()
    cam = D.cameras.new('c'); co = D.objects.new('c', cam); S.collection.objects.link(co); S.camera = co; cam.angle = math.radians(39.5); co.location = (0, -.62, .79); co.rotation_euler = (Vector((-.003, .022, .005)) - co.location).to_track_quat('-Z', 'Y').to_euler()
    ROOT = Matrix.Rotation(math.radians(-2.5), 4, 'Z'); base = [v.co.z for v in right.data.vertices]
    for name, shut, pull in (('open', 0, 0), ('turning', .45, 0), ('shut', 1, 0), ('flip', 0, .45)):
        hinge = ROOT @ Matrix.Translation((0, 0, PZ)) @ Matrix.Rotation(math.pi * .996 * shut, 4, 'Y')
        for o in (back, lighter): o.matrix_world = ROOT
        for o in (cover, left, photo, clips, mark): o.matrix_world = hinge
        lift = min(1, pull / .3); m = max(0, (pull - .1) / .9) ** 1.8
        for v, z, w in zip(right.data.vertices, base, way): v.co.z = z + w * lift
        right.matrix_world = ROOT @ Matrix.Translation((LX + .02 * m, -.66 * m, ZR + .010 * lift + .05 * m)) @ Matrix.Rotation(math.radians(-.35 + 7 * m), 4, 'Z')
        S.render.filepath = HERE + f'check-{name}.png'; bpy.ops.render.render(write_still=True)
