"""GR12 · finish and export of the original HD Tripo mesh (no retopology), to enter Unreal with Nanite.

Usage (Blender 4.5, from the Shadyport root):
    blender -b --factory-startup -P Assets/Equipment/Weapons/GR12/finish_GR12_hd.py -- <decoded original.glb> [python with scipy]

GR12_Tripo_Original.glb uses EXT_meshopt_compression, which Blender cannot read: decode it first with
`npx -y @gltf-transform/cli@4 copy GR12_Tripo_Original.glb <output>.glb`.

Changes the scale, orientation and pivot (on the palm, inside the grip), retracts the stock onto the tube and splits off the drum and the
crank along the mesh creases (split_GR12_hd.py). The rest of the mesh, the UVs and the textures stay as they come from Tripo.
Writes:
- HD/GR12.blend: SM_GR12_Body, SM_GR12_Drum and SM_GR12_Handle, barrel on +X, Z up, in metres;
- Unreal_HD/: SM_GR12.fbx (whole weapon), SM_GR12_Fixed.fbx (body), SM_GR12_Piece.fbx (drum),
  SM_GR12_Handle.fbx (crank) and T_GR12_HD_BaseColor, T_GR12_HD_Normal (OpenGL) and T_GR12_HD_RM (G = roughness, B = metallic).
"""
import bpy, bmesh, math, os, subprocess, sys, tempfile
import numpy as np
from mathutils import Matrix, Vector
from mathutils.geometry import delaunay_2d_cdt

HERE = os.path.dirname(os.path.abspath(__file__))
ARGS = sys.argv[sys.argv.index('--') + 1:]
SRC, PYTHON = os.path.abspath(ARGS[0]), (ARGS[1] if len(ARGS) > 1 else 'python')
BLEND, OUT = os.path.join(HERE, 'HD'), os.path.join(HERE, 'Unreal_HD')
for d in (BLEND, OUT): os.makedirs(d, exist_ok=True)

SCALE = .86                            # Tripo normalises to 1 m; the grip ends up 6.6 x 4.6 cm, like its sisters
OFFSET = Vector((.1528, 0., .0412))    # from the box centre to the pivot, palm on the grip axis (m)
STOCK_AT, COLLAR_AT = -.0815, -.0635   # the tube in view between the stock and the ring: it goes, and the stock closes up (m)
DRUM_AXIS = (17.3, 3.)                 # centre (X, Z in cm) around which the drum seam unrolls
STEM = .010                            # the crank stem enters the slot (m)

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
body = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
assert sum(o.type == 'MESH' for o in bpy.context.scene.objects) == 1
body.data.transform(body.matrix_world)
body.parent = None
body.matrix_world = Matrix.Identity(4)
for o in [o for o in bpy.context.scene.objects if o != body]: bpy.data.objects.remove(o)
# O cano do Tripo aponta a -Y: passa a +X.
body.data.transform(Matrix.Translation(OFFSET) @ Matrix.Scale(SCALE, 4) @ Matrix.Rotation(math.pi / 2, 4, 'Z'))


def points(me):
    a = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', a); return a.reshape(-1, 3)


bm = bmesh.new(); bm.from_mesh(body.data)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-7)   # only the UV seams; the UVs are per corner
bm.verts.index_update(); bm.faces.index_update()
assert not any(e.is_boundary for e in bm.edges)
with tempfile.TemporaryDirectory() as temp:
    mesh, parts = os.path.join(temp, 'malha.npz'), os.path.join(temp, 'pecas.npz')
    np.savez(mesh, v=np.array([p.co[:] for p in bm.verts]) * 100, f=np.array([[q.index for q in t.verts] for t in bm.faces], np.int32))
    subprocess.run([PYTHON, os.path.join(HERE, 'split_GR12_hd.py'), mesh, parts], check=True)
    with np.load(parts) as found: drum, handle = found['drum'], found['handle']
tag = bm.faces.layers.int.new('part')
for f in bm.faces: f[tag] = 1 if drum[f.index] else 2 if handle[f.index] else 0
uv = bm.loops.layers.uv.active


def dark_uv(b, verts, image):
    """UV of the darkest point of the outline: the cap sits entirely in the polymer black."""
    layer, best = b.loops.layers.uv.active, None
    w, h = image['size']
    for p in verts:
        for k in p.link_loops:
            q = k[layer].uv
            shade = image['px'][min(h - 1, int(q.y % 1 * h)), min(w - 1, int(q.x % 1 * w)), :3].sum()
            if best is None or shade < best[0]: best = (shade, q.copy())
    return best[1]


def cap(b, rim, flat, out, image):
    """Closes the ring rim with a surface unrolled by flat; the faces point wherever out says."""
    tint = dark_uv(b, {p for e in rim for p in e.verts}, image)
    for e in rim: e.smooth = False   # the crease separates the cap shading from the part's
    ring, e = [], rim[0]
    p = e.verts[0]
    left = set(rim)
    while e is not None:
        left.discard(e); ring.append(p); p = e.other_vert(p)
        e = next((k for k in p.link_edges if k in left), None)
    assert len(ring) == len(rim), (len(ring), len(rim))
    # Smooths only the flat layout: a triangle's zigzag cannot cross the outline. The vertices stay where they are.
    plan = np.array([flat(q.co * 100) for q in ring])
    for _ in range(6): plan = (np.roll(plan, 1, 0) + 2 * plan + np.roll(plan, -1, 0)) / 4
    _, _, faces, orig, *_ = delaunay_2d_cdt([Vector(q) for q in plan.tolist()], [], [list(range(len(ring)))], 1, 1e-7)
    assert all(len(k) == 1 for k in orig), 'the seam crosses itself when unrolling'
    made = []
    for t in faces:
        three = [ring[orig[i][0]] for i in t]
        if b.faces.get(three): continue
        made.append(b.faces.new(three))
    for t in made:
        t.normal_update()
        if t.normal.dot(out(t.calc_center_median())) < 0: t.normal_flip()
        t.smooth = True
        for k in t.loops: k[b.loops.layers.uv.active].uv = tint
    return made


mat = body.data.materials[0]; mat.name = 'M_GR12'
bsdf = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')


def source(socket):
    node = socket.links[0].from_node
    while node.type != 'TEX_IMAGE': node = next(i for i in node.inputs if i.links).links[0].from_node
    return node.image


def pixels(img):
    px = np.empty(len(img.pixels), np.float32); img.pixels.foreach_get(px)
    return px.reshape(img.size[1], img.size[0], 4)


color = source(bsdf.inputs['Base Color'])
color = dict(size=color.size[:], px=pixels(color))
axis = Vector((DRUM_AXIS[0] / 100, 0, DRUM_AXIS[1] / 100))


def around(p):   # angle in XZ from below, open outwards from the seam
    return (math.atan2(p.x - DRUM_AXIS[0], p.z - DRUM_AXIS[1]) * 4., p.y)


def radial(c):
    d = c - axis; d.y = 0; return d


def piece(index):
    b = bm.copy()
    layer = b.faces.layers.int['part']
    bmesh.ops.delete(b, geom=[f for f in b.faces if f[layer] != index], context='FACES')
    made = 0
    rims = [e for e in b.edges if e.is_boundary]
    is_handle = lambda e: e.verts[0].co.x > .28
    for flat, out, some in ((around, radial, [e for e in rims if not is_handle(e)]),
                            (lambda p: (p.x, p.z), lambda c: Vector((0, 1, 0)), [e for e in rims if is_handle(e)])):
        if not some: continue
        sign = 1.
        if index == 2:
            # The stem extends into the slot, so it does not float when it retracts.
            new = bmesh.ops.extrude_edge_only(b, edges=some)['geom']
            for p in [g for g in new if isinstance(g, bmesh.types.BMVert)]: p.co.y -= STEM
            tint = dark_uv(b, {p for e in some for p in e.verts}, color)
            for t in [g for g in new if isinstance(g, bmesh.types.BMFace)]:
                for k in t.loops: k[b.loops.layers.uv.active].uv = tint
            some = [e for e in b.edges if e.is_boundary]
        if index == 0 and flat is around: sign = -1.   # the well faces inwards, the drum outwards
        if index == 2: sign = -1.
        made += len(cap(b, some, flat, lambda c, s=sign, o=out: o(c) * s, color))
    return b, made


def stock(b):
    """Retracts the stock: removes the tube in view and closes it up against the box ring."""
    flat = lambda p: (p.y, p.z)
    for at in (STOCK_AT, COLLAR_AT):
        bmesh.ops.bisect_plane(b, geom=b.verts[:] + b.edges[:] + b.faces[:], dist=1e-8, plane_co=(at, 0, 0), plane_no=(1, 0, 0))
    bmesh.ops.delete(b, geom=[f for f in b.faces if STOCK_AT < f.calc_center_median().x < COLLAR_AT and abs(f.calc_center_median().y) < .03
                              and f.calc_center_median().z > .09], context='FACES')
    made = 0
    for at, way in ((STOCK_AT, 1), (COLLAR_AT, -1)):
        made += len(cap(b, [e for e in b.edges if e.is_boundary and all(abs(p.co.x - at) < 1e-6 for p in e.verts)], flat,
                        lambda c, w=way: Vector((w, 0, 0)), color))
    seen, todo = set(), [min(b.verts, key=lambda p: p.co.x)]
    while todo:
        p = todo.pop()
        if p in seen: continue
        seen.add(p); todo += [e.other_vert(p) for e in p.link_edges if e.other_vert(p) not in seen]
    assert max(p.co.x for p in seen) <= STOCK_AT + 1e-6, 'the stock did not come away from the box'
    for p in seen: p.co.x += COLLAR_AT - STOCK_AT
    return made


objs = []
for index, name in enumerate(('SM_GR12_Body', 'SM_GR12_Drum', 'SM_GR12_Handle')):
    b, made = piece(index)
    if index == 0: made += stock(b)
    open_edges = sum(e.is_boundary for e in b.edges)
    b.faces.layers.int.remove(b.faces.layers.int['part'])
    if index: o = bpy.data.objects.new(name, body.data.copy()); bpy.context.scene.collection.objects.link(o)
    else: o = body; o.name = name
    b.to_mesh(o.data); b.free(); o.data.name = name; objs.append(o)
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(50), keep_sharp_edges=True)
    q = points(o.data) * 100 * np.array([1, -1, 1])   # Y do Unreal = -Y do Blender
    print('GR12_HD', name, 'tris', sum(len(f.vertices) - 2 for f in o.data.polygons), 'caps', made, 'open', open_edges,
          'ue_box', q.min(0).round(2).tolist(), q.max(0).round(2).tolist())
    assert open_edges == 0
bm.free()
full = np.vstack([points(o.data) for o in objs]) * 100
for x in (27, 29, 35, 37, 40, 43, 46):   # handguard sections, for the support hand
    s = full[(np.abs(full[:, 0] - x) < .3) & (np.abs(full[:, 1]) < 4)]
    side = s[(s[:, 2] > 8.5) & (s[:, 2] < 13)]
    print('GR12_HD section', x, 'z', s[:, 2].min().round(2), s[:, 2].max().round(2), 'half width', np.abs(side[:, 1]).max().round(2))
tip = full[full[:, 0] > 56]
print('GR12_HD bore z', round(float(tip[:, 2].min() + tip[:, 2].max()) / 2, 2))

for key, sock in (('BaseColor', 'Base Color'), ('Normal', 'Normal'), ('RM', 'Roughness')):
    img = source(bsdf.inputs[sock])
    img.filepath_raw = os.path.join(OUT, f'T_GR12_HD_{key}.png'); img.file_format = 'PNG'; img.save()
    px = pixels(img).reshape(-1, 4)
    print('GR12_HD texture', key, img.size[:], 'p5', np.percentile(px, 5, 0).round(3), 'mean', px.mean(0).round(3), 'p95', np.percentile(px, 95, 0).round(3))
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(BLEND, 'GR12.blend'), compress=True)

for some, name in ((objs, 'SM_GR12'), (objs[:1], 'SM_GR12_Fixed'), (objs[1:2], 'SM_GR12_Piece'), (objs[2:], 'SM_GR12_Handle')):
    bpy.ops.object.select_all(action='DESELECT')
    for o in some: o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'), use_selection=True, axis_forward='-Y', axis_up='Z',
                             bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False, path_mode='STRIP')
print('GR12_HD done')
