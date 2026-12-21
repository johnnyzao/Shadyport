"""R880 · finish and export of the original HD Tripo mesh (no retopology), to enter Unreal with Nanite.

Usage (Blender 4.5, from the Shadyport root):
    blender -b --factory-startup -P Assets/Equipment/Weapons/R880/finish_R880_hd.py -- <decoded original.glb>

R880_Tripo_Original.glb uses EXT_meshopt_compression, which Blender cannot read: decode it first with
`npx -y @gltf-transform/cli@4 copy R880_Tripo_Original.glb <output>.glb`.

Changes the scale, orientation and pivot (palm on the stock wrist, the same as the light version) and splits off the wooden forend,
which is the part that slides on the pump. Tripo did not model what is behind the wood: the lower half of the barrel and the magazine
tube are closed with two smooth surfaces, with the radius measured on the mesh itself and the steel from the texture. The rest of the
mesh, the UVs and the textures stay as they come from Tripo. It writes:
- HD/R880.blend: SM_R880_Body e SM_R880_ForeEnd, barrel on +X, Z up, in metres;
- Unreal_HD/: SM_R880.fbx (whole weapon), SM_R880_Fixed.fbx (body), SM_R880_Piece.fbx (forend)
  and T_R880_HD_BaseColor, T_R880_HD_Normal (OpenGL) and T_R880_HD_RM (G = roughness, B = metallic).
"""
import bpy, bmesh, math, os, sys
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(sys.argv[sys.argv.index('--') + 1])
BLEND, OUT = os.path.join(HERE, 'HD'), os.path.join(HERE, 'Unreal_HD')
for d in (BLEND, OUT): os.makedirs(d, exist_ok=True)

SCALE = .97                             # Tripo normalises to 1 m; 97 cm from the muzzle to the heel
PIVOT = Vector((-.215, 0., .035))       # the palm on the stock wrist, in the mesh's centred frame (m)
# From here down, measurements already with the pivot at the origin (m).
X0, X1 = .1088 + .215, .2890 + .215     # costas e frente do fuste
TOP = .0665 - .035                      # corte do cano, logo acima da madeira
BORE, TUBE = .0695 - .035, .0313 - .035 # eixos do cano e do tubo
TUBE_R = .0152

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
body = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
assert sum(o.type == 'MESH' for o in bpy.context.scene.objects) == 1
body.data.transform(body.matrix_world)
body.parent = None
body.matrix_world = Matrix.Identity(4)
for o in [o for o in bpy.context.scene.objects if o != body]: bpy.data.objects.remove(o)
# O cano do Tripo aponta a -Y: passa a +X.
body.data.transform(Matrix.Translation(-PIVOT) @ Matrix.Scale(SCALE, 4) @ Matrix.Rotation(math.pi / 2, 4, 'Z'))


def points(me):
    a = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', a); return a.reshape(-1, 3)


# Barrel radius along the forend, measured on the upper half, which is in view.
p = points(body.data)
stations = np.linspace(X0 - .004, X1 + .004, 20)
radius = []
for x in stations:
    s = p[(np.abs(p[:, 0] - x) < .0012) & (p[:, 2] > BORE + .004) & (p[:, 2] < BORE + .022)]
    radius.append(np.median(np.hypot(s[:, 1], s[:, 2] - BORE)))
print('R880_HD barrel radius', np.round(radius, 4).tolist())
barrel = lambda x: float(np.interp(x, stations, radius))

mat = body.data.materials[0]; mat.name = 'M_R880'
bsdf = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')


def source(socket):
    node = socket.links[0].from_node
    while node.type != 'TEX_IMAGE': node = next(i for i in node.inputs if i.links).links[0].from_node
    return node.image


def pixels(img):
    px = np.empty(len(img.pixels), np.float32); img.pixels.foreach_get(px); return px.reshape(img.size[1], img.size[0], 4)


color = pixels(source(bsdf.inputs['Base Color']))
bm = bmesh.new(); bm.from_mesh(body.data)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-7)   # only the UV seams; the UVs are per corner
uv = bm.loops.layers.uv.active


def cut(co, no, near):
    faces = [f for f in bm.faces if near(f)]
    geom = faces + list({e for f in faces for e in f.edges}) + list({v for f in faces for v in f.verts})
    bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-8, plane_co=co, plane_no=no)


low = lambda f: any(v.co.z < TOP + .003 for v in f.verts)
for x in (X0, X1): cut((x, 0, 0), (1, 0, 0), lambda f, x=x: any(abs(v.co.x - x) < .004 for v in f.verts) and low(f))
cut((0, 0, TOP), (0, 0, 1), lambda f: any(abs(v.co.z - TOP) < .004 for v in f.verts) and any(X0 - .004 < v.co.x < X1 + .004 for v in f.verts))


def texel(f):
    c = sum((l[uv].uv for l in f.loops), Vector((0, 0))) / len(f.loops)
    return color[int(c.y % 1 * color.shape[0]) % color.shape[0], int(c.x % 1 * color.shape[1]) % color.shape[1], :3]


# Everything between the three cuts is wood, except the barrel skin, which is steel and meets the measured radius.
tag = bm.faces.layers.int.new('part')    # 0 body, 1 forend, 2 out
steel, wood = [], 0
for f in bm.faces:
    c = f.calc_center_median()
    if not (X0 < c.x < X1 and c.z < TOP): continue
    t = texel(f)
    red = t[0] > 1.35 * t[2]
    skin = math.hypot(c.y, c.z - BORE) < barrel(c.x) + .0008
    f[tag] = 2 if skin and not red else 1
    wood += f[tag] == 1
for f in bm.faces:
    c = f.calc_center_median()
    if X1 + .03 < c.x < X1 + .08 and abs(math.hypot(c.y, c.z - TUBE) - TUBE_R) < .0003: steel.append(f)
# The smooth steel: the UV of the tube face with the median colour.
tones = np.array([texel(f) for f in steel]); pick = steel[int(np.argmin(np.abs(tones - np.median(tones, 0)).sum(1)))]
STEEL = sum((l[uv].uv for l in pick.loops), Vector((0, 0))) / len(pick.loops)
print('R880_HD fore-end faces', wood, 'barrel skin out', sum(f[tag] == 2 for f in bm.faces), 'steel', tones.mean(0).round(3).tolist())


def fill(b, x, outward, where, tint=None):
    """Caps the open outline on plane x, with the steel colour or that of an outline point."""
    k = b.loops.layers.uv.active
    edge = [e for e in b.edges if e.is_boundary and all(abs(v.co.x - x) < 1e-5 and where(v.co) for v in e.verts)]
    faces = [g for g in bmesh.ops.triangle_fill(b, use_beauty=True, edges=edge)['geom'] if isinstance(g, bmesh.types.BMFace)]
    for f in faces:
        f.normal_update()
        if f.normal.x * outward < 0: f.normal_flip()
        f.smooth = False
        for l in f.loops: l[k].uv = tint or STEEL
    return len(faces)


def loft(b, axis, r, a0, a1, n=64, rings=40):
    """Surface of revolution around the axis, between angles a0 and a1, with the normal pointing outwards."""
    k = b.loops.layers.uv.active
    closed = not callable(a0)
    rows = []
    for x in np.linspace(X0 - .003, X1 + .0005, rings):
        q = r(x); lo, hi = (a0, a1) if closed else (a0(q), a1(q))
        rows.append([b.verts.new((x, q * math.cos(a), axis + q * math.sin(a))) for a in np.linspace(lo, hi, n + 1)[:n if closed else n + 1]])
    for u, w in zip(rows, rows[1:]):
        for i in range(n):
            j = (i + 1) % len(u)
            f = b.faces.new((u[i], u[j], w[j], w[i])); f.smooth = True
            f.normal_update()
            c = f.calc_center_median()
            if f.normal.y * c.y + f.normal.z * (c.z - axis) < 0: f.normal_flip()
            for l in f.loops: l[k].uv = STEEL


def part(keep):
    b = bm.copy(); t = b.faces.layers.int['part']
    bmesh.ops.delete(b, geom=[f for f in b.faces if f[t] != keep], context='FACES')
    if keep:
        crumbs = set(b.faces)       # only the large island: the cut crumbs used to travel with the forend
        best = []
        while crumbs:
            stack, isle = [crumbs.pop()], []
            while stack:
                f = stack.pop(); isle.append(f)
                for e in f.edges:
                    for g in e.link_faces:
                        if g in crumbs: crumbs.discard(g); stack.append(g)
            if len(isle) > len(best): best = isle
        keepers = set(best); drop = [f for f in b.faces if f not in keepers]
        print('R880_HD fore-end crumbs', len(drop)); bmesh.ops.delete(b, geom=drop, context='FACES')
        caps = fill(b, X1, 1, lambda c: c.z < BORE - .01), fill(b, X0, -1, lambda c: c.z < BORE - .01)
    else:
        caps = fill(b, X1, -1, lambda c: c.z < TOP), fill(b, X0, 1, lambda c: c.z < TOP)
        rise = lambda q: math.asin((TOP - BORE) / q)
        loft(b, BORE, barrel, lambda q: math.pi - rise(q), lambda q: 2 * math.pi + rise(q))
        loft(b, TUBE, lambda x: TUBE_R, 0., 2 * math.pi)
    n = sum(e.is_boundary for e in b.edges)
    b.faces.layers.int.remove(t)
    return b, caps, n


a, capa, opena = part(0)
b, capb, openb = part(1)
fore = bpy.data.objects.new('SM_R880_ForeEnd', body.data.copy())
bpy.context.scene.collection.objects.link(fore)
a.to_mesh(body.data); b.to_mesh(fore.data)
for x in (a, b, bm): x.free()
body.name = 'SM_R880_Body'
for o in (body, fore):
    o.data.name = o.name
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(50))
    q = points(o.data) * 100 * np.array([1, -1, 1])   # Y do Unreal = -Y do Blender
    print('R880_HD', o.name, 'tris', sum(len(f.vertices) - 2 for f in o.data.polygons), 'ue_box',
          q.min(0).round(2).tolist(), q.max(0).round(2).tolist())
print('R880_HD caps', capa, capb, 'open edges', opena, openb)
full = points(fore.data) * 100
for x in (34, 37, 40, 43, 46, 49):   # forend sections, for the support hand
    s = full[np.abs(full[:, 0] - x) < .3]
    print('R880_HD section', x, 'z', s[:, 2].min().round(2), s[:, 2].max().round(2), 'half width', np.abs(s[:, 1]).max().round(2))

for key, sock in (('BaseColor', 'Base Color'), ('Normal', 'Normal'), ('RM', 'Roughness')):
    img = source(bsdf.inputs[sock])
    img.filepath_raw = os.path.join(OUT, f'T_R880_HD_{key}.png'); img.file_format = 'PNG'; img.save()
    px = pixels(img).reshape(-1, 4)
    print('R880_HD texture', key, img.size[:], 'p5', np.percentile(px, 5, 0).round(3), 'mean', px.mean(0).round(3), 'p95', np.percentile(px, 95, 0).round(3))
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(BLEND, 'R880.blend'), compress=True)

for objs, name in (((body, fore), 'SM_R880'), ((body,), 'SM_R880_Fixed'), ((fore,), 'SM_R880_Piece')):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'), use_selection=True, axis_forward='-Y', axis_up='Z',
                             bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False, path_mode='STRIP')
print('R880_HD done')
