"""PX9S · finish and export of the original HD Tripo mesh (no retopology), to enter Unreal with Nanite.

Usage (Blender 4.5, from the Shadyport root):
    blender -b --factory-startup -P Assets/Equipment/Weapons/PX9S/finish_PX9S_hd.py -- <decoded original.glb>

PX9S_Tripo_Original.glb uses EXT_meshopt_compression, which Blender cannot read: decode it first with
`npx -y @gltf-transform/cli@4 copy PX9S_Tripo_Original.glb <output>.glb`.

It only changes the scale, orientation, pivot (palm on the grip) and splits off the magazine base plate. The mesh, UVs and
textures stay as they come from Tripo. It writes:
- HD/PX9S.blend: SM_PX9S_Body e SM_PX9S_Mag, barrel on -X, Z up, in metres;
- Unreal_HD/: SM_PX9S.fbx (whole weapon), SM_PX9S_Fixed.fbx (body), SM_PX9S_Piece.fbx (base plate), barrel on +X,
  and T_PX9S_HD_BaseColor, T_PX9S_HD_Normal (OpenGL) and T_PX9S_HD_RM (G = roughness, B = metallic).
The measurements are those of finish_PX9S.py (light version), so the pivot and the grips are the same.
"""
import bpy, bmesh, math, os, sys
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(sys.argv[sys.argv.index('--') + 1])
BLEND, OUT = os.path.join(HERE, 'HD'), os.path.join(HERE, 'Unreal_HD')
for d in (BLEND, OUT): os.makedirs(d, exist_ok=True)

BODY_LEN, BODY_FRAC = .219, .59        # body without suppressor (m) and its fraction of the total length
GRIP_UE = Vector((-15.9, 0., -.2))     # palm, cm in Unreal from the box centre (grip trial)
SLIDE_Z = 4.5                          # the slide gives the axis on Y
MAG_Z, MAG_X = -7., -11.               # base plate: below -7 cm and behind -11 cm

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
body = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
assert sum(o.type == 'MESH' for o in bpy.context.scene.objects) == 1
body.data.transform(body.matrix_world)
body.parent = None
body.matrix_world = Matrix.Identity(4)
for o in [o for o in bpy.context.scene.objects if o != body]: bpy.data.objects.remove(o)


def points(me):
    a = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', a); return a.reshape(-1, 3)


y = points(body.data)[:, 1]
s = BODY_LEN / (BODY_FRAC * float(np.ptp(y)))
body.data.transform(Matrix.Scale(s, 4) @ Matrix.Rotation(-math.pi / 2, 4, 'Z'))
p = points(body.data)
lo, hi = p.min(0), p.max(0)
cx, cz = float(lo[0] + hi[0]) / 2, float(lo[2] + hi[2]) / 2
sl = p[p[:, 2] - cz > SLIDE_Z / 100, 1]
cy = float(sl.min() + sl.max()) / 2
body.data.transform(Matrix.Translation((-cx, -cy, -cz)))

# Cuts only the base plate. Duplicate vertices at UV seams are welded (the UVs are per corner).
bm = bmesh.new(); bm.from_mesh(body.data)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-7)
near = [f for f in bm.faces if any(-v.co.x * 100 < MAG_X + 1 and v.co.z * 100 < MAG_Z + 1.5 for v in f.verts)]
geom = near + list({e for f in near for e in f.edges}) + list({v for f in near for v in f.verts})
bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-8, plane_co=(0, 0, MAG_Z / 100), plane_no=(0, 0, 1))


def is_mag(f):
    c = f.calc_center_median()
    return -c.x * 100 < MAG_X and c.z * 100 < MAG_Z


def part(source, keep_mag):
    b = source.copy()
    bmesh.ops.delete(b, geom=[f for f in b.faces if is_mag(f) != keep_mag], context='FACES')
    plane = [e for e in b.edges if e.is_boundary and all(abs(v.co.z - MAG_Z / 100) < 1e-6 for v in e.verts)]
    caps = bmesh.ops.triangle_fill(b, use_beauty=True, edges=plane)['geom']
    n = sum(isinstance(g, bmesh.types.BMFace) for g in caps)
    # The cap points out of the part: up on the base plate, down on the grip.
    for f in (g for g in caps if isinstance(g, bmesh.types.BMFace)):
        f.normal_update()
        if (f.normal.z > 0) != keep_mag: f.normal_flip()
        f.smooth = False
    return b, n


a, capa = part(bm, False)
b, capb = part(bm, True)
mag = bpy.data.objects.new('SM_PX9S_Mag', body.data.copy())
bpy.context.scene.collection.objects.link(mag)
a.to_mesh(body.data); b.to_mesh(mag.data)
for x in (a, b, bm): x.free()
body.name = 'SM_PX9S_Body'
pivot = Vector((-GRIP_UE.x / 100, GRIP_UE.y / 100, GRIP_UE.z / 100))
for o in (body, mag):
    o.data.name = o.name
    o.data.transform(Matrix.Translation(-pivot))
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(50))
    q = points(o.data) * 100
    print('PX9S_HD', o.name, 'tris', sum(len(f.vertices) - 2 for f in o.data.polygons), 'ue_box',
          [round(float(v), 2) for v in (-q[:, 0].max(), q[:, 1].min(), q[:, 2].min(), -q[:, 0].min(), q[:, 1].max(), q[:, 2].max())])
print('PX9S_HD scale', s, 'caps', capa, capb)

mat = body.data.materials[0]; mat.name = 'M_PX9S'
nt = mat.node_tree
bsdf = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')


def source(socket):
    node = socket.links[0].from_node
    while node.type != 'TEX_IMAGE': node = next(i for i in node.inputs if i.links).links[0].from_node
    return node.image


for key, sock in (('BaseColor', 'Base Color'), ('Normal', 'Normal'), ('RM', 'Roughness')):
    img = source(bsdf.inputs[sock])
    img.filepath_raw = os.path.join(OUT, f'T_PX9S_HD_{key}.png'); img.file_format = 'PNG'; img.save()
    px = np.empty(len(img.pixels), np.float32); img.pixels.foreach_get(px); px = px.reshape(-1, 4)
    print('PX9S_HD texture', key, img.size[:], 'p5', np.percentile(px, 5, 0).round(3), 'mean', px.mean(0).round(3), 'p95', np.percentile(px, 95, 0).round(3))
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(BLEND, 'PX9S.blend'), compress=True)

for o in (body, mag): o.data.transform(Matrix.Rotation(math.pi, 4, 'Z'))
for objs, name in (((body, mag), 'SM_PX9S'), ((body,), 'SM_PX9S_Fixed'), ((mag,), 'SM_PX9S_Piece')):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'), use_selection=True, axis_forward='-Y', axis_up='Z',
                             bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False, path_mode='STRIP')
print('PX9S_HD done')
