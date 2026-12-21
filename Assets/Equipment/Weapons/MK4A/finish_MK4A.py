# Shadyport · MK4A (id interno MK4A) · acabamento do modelo Tripo no Blender 4.5.
#
# Uso (modo background, a partir da raiz do Shadyport):
#   blender -b --factory-startup -P Assets/Equipment/Weapons/MK4A/finish_MK4A.py -- <decoded low.glb> <output folder>
#
# The Tripo GLB comes with EXT_meshopt_compression, which the Blender 4.5 importer cannot read. Decode it first with
#   npx -y @gltf-transform/cli@4 copy MK4A_Tripo_LowPoly15k.glb low.glb
#
# Output convention (same as the approved MK4A.glb): in Blender the barrel points to -X and Z is up; the side
# of the concept (selector and bolt catch) faces -Y. When importing into Unreal (direct glTF or the FBX
# generated here) the barrel points to +X. Units: metres in Blender, centimetres in Unreal.
# Pivot: the point of the right-hand palm on the grip (equivalent to the HandGrip_R of the MK4A).
import bpy, bmesh, sys, math
from mathutils import Matrix, Vector

ARGS = sys.argv[sys.argv.index('--') + 1:]
SRC, OUT = ARGS[0], ARGS[1].rstrip('/\\')

LENGTH = 0.84          # M4 with stock open, from flash hider to heel (m)
# Palm point in Unreal space before moving the pivot (cm), measured on the geometry
# (31 % below the grip exit, 45 % from rear to front, as on the MK4A).
GRIP_UE = Vector((-16.7, 0.0, 10.2))
MAG_CUT_Z = 12.4       # base of the magazine well (cm, Unreal, before the pivot)
MAG_X = (-6.2, 4.4)    # magazine along the barrel (cm, Unreal, before the pivot)
# The full web export (MK4A_Tripo_Full.glb) has the magazine elsewhere: pass the cut after the
# output folder, as «-- <glb> <folder> <cut_z> <x0> <x1>», in Unreal cm before the pivot.
if len(ARGS) >= 5:
    MAG_CUT_Z, MAG_X = float(ARGS[2]), (float(ARGS[3]), float(ARGS[4]))

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
for o in meshes:
    o.data.transform(o.matrix_world)
    o.matrix_world = Matrix.Identity(4)
for o in [o for o in bpy.context.scene.objects if o.type != 'MESH']:
    bpy.data.objects.remove(o)
body = meshes[0]
if len(meshes) > 1:
    with bpy.context.temp_override(active_object=body, selected_editable_objects=meshes):
        bpy.ops.object.join()

# Tripo: length on Y (barrel on -Y), 1 m. Rotates -90° on Z and scales to the real length.
raw_len = max(v.co.y for v in body.data.vertices) - min(v.co.y for v in body.data.vertices)
s = LENGTH / raw_len
body.data.transform(Matrix.Scale(s, 4) @ Matrix.Rotation(-math.pi / 2, 4, 'Z'))
# Snaps the box centre to the (X, Y) axis and the bottom to Z=0, as it came out of Tripo.
vs = [v.co for v in body.data.vertices]
cx = (max(v.x for v in vs) + min(v.x for v in vs)) / 2
cy = (max(v.y for v in vs) + min(v.y for v in vs)) / 2
body.data.transform(Matrix.Translation((-cx, -cy, -min(v.z for v in vs))))

def ue(co):  # Blender (m) -> Unreal (cm)
    return Vector((-co.x * 100, co.y * 100, co.z * 100))

# --- Magazine: cuts at the base of the well and splits off as its own part ----------------------------
bm = bmesh.new(); bm.from_mesh(body.data)
inbox = lambda p: MAG_X[0] - .6 <= p.x <= MAG_X[1] + .6 and p.z < MAG_CUT_Z + 2.5
cut_faces = [f for f in bm.faces if all(inbox(ue(v.co)) for v in f.verts)]
geom = list({e for f in cut_faces for e in f.edges}) + cut_faces + list({v for f in cut_faces for v in f.verts})
bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-6, plane_co=(0, 0, MAG_CUT_Z / 100), plane_no=(0, 0, 1))
bm.faces.ensure_lookup_table()
mag_faces = []
for f in bm.faces:
    c = ue(f.calc_center_median())
    if MAG_X[0] <= c.x <= MAG_X[1] and c.z < MAG_CUT_Z - 1e-4:
        mag_faces.append(f)
for f in bm.faces: f.select = False
for f in mag_faces: f.select = True
bm.to_mesh(body.data); bm.free()
body.data.update()
bpy.context.view_layer.objects.active = body
body.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.separate(type='SELECTED')
bpy.ops.object.mode_set(mode='OBJECT')
mag = [o for o in bpy.context.selected_objects if o != body][0]

def cap(obj):
    bm = bmesh.new(); bm.from_mesh(obj.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    edges = [e for e in bm.edges if e.is_boundary]
    res = bmesh.ops.holes_fill(bm, edges=edges, sides=0)
    bmesh.ops.triangulate(bm, faces=res['faces'])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    n = len(res['faces'])
    bm.to_mesh(obj.data); bm.free(); obj.data.update()
    return n
caps = cap(body), cap(mag)

# Tiny loose islands (remesh artefacts) are removed from the body.
def drop_specks(obj, min_faces=6):
    bm = bmesh.new(); bm.from_mesh(obj.data)
    seen, drop = set(), []
    for f in bm.faces:
        if f.index in seen: continue
        stack, isl = [f], []
        seen.add(f.index)
        while stack:
            a = stack.pop(); isl.append(a)
            for e in a.edges:
                for b in e.link_faces:
                    if b.index not in seen: seen.add(b.index); stack.append(b)
        if len(isl) < min_faces: drop += isl
    bmesh.ops.delete(bm, geom=drop, context='FACES')
    bm.to_mesh(obj.data); bm.free(); obj.data.update()
    return len(drop)
specks = drop_specks(body)

# --- Pivot no punho ----------------------------------------------------------------------------
pivot = Vector((-GRIP_UE.x / 100, GRIP_UE.y / 100, GRIP_UE.z / 100))
for o in (body, mag):
    o.data.transform(Matrix.Translation(-pivot))
body.name = body.data.name = 'SM_MK4A_Body'
mag.name = mag.data.name = 'SM_MK4A_Mag'
for o in (body, mag):
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(40))

def tris(o): return sum(len(p.vertices) - 2 for p in o.data.polygons)
def box(o):
    p = [ue(v.co) for v in o.data.vertices]
    return [round(min(q[i] for q in p), 2) for i in range(3)], [round(max(q[i] for q in p), 2) for i in range(3)]
print('MK4A scale', round(s, 5), 'caps', caps, 'specks', specks)
for o in (body, mag):
    print('MK4A', o.name, 'tris', tris(o), 'ue_box_cm', box(o))

bpy.ops.wm.save_as_mainfile(filepath=OUT + '/MK4A.blend', compress=True)

def export_glb(objs, path):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=path, use_selection=True, export_format='GLB', export_apply=True,
                              export_yup=True, export_image_format='AUTO')

export_glb([body, mag], OUT + '/SM_MK4A.glb')        # two parts, same pivot
export_glb([mag], OUT + '/SM_MK4A_Mag.glb')
export_glb([body], OUT + '/SM_MK4A_Body.glb')

# FBX ready for Unreal, with the same transform as Tools/export_shipyard.py
# (180° on Z and -Y/Z axes), but with the Tripo PBR textures and without redoing UVs.
for o in (body, mag):
    o.data.transform(Matrix.Rotation(math.pi, 4, 'Z'))
bpy.ops.object.select_all(action='DESELECT')
for o in (body, mag): o.select_set(True)
bpy.ops.export_scene.fbx(filepath=OUT + '/SM_MK4A.fbx', use_selection=True, axis_forward='-Y', axis_up='Z',
                         bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False,
                         path_mode='COPY', embed_textures=True)
print('MK4A done')
