# Basalt (drum shotgun) finishing pass: Tripo low poly -> Shadyport-ready parts.
# Usage: blender -b --factory-startup -P finish.py -- <low.glb> <out_dir> <legacy Basalto.glb>
import bpy, bmesh, sys, json, os
import numpy as np
from mathutils import Vector, Matrix

a = sys.argv[sys.argv.index('--') + 1:]
SRC, OUT, LEGACY = a[0], a[1], a[2]
LENGTH = 0.94  # overall length in metres (muzzle to buttplate)
report = {}

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
src = [o for o in bpy.context.scene.objects if o.type == 'MESH'][0]
bpy.context.view_layer.objects.active = src
src.select_set(True)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

# --- 1. Clean: weld UV-seam splits, drop loose geometry and tiny floating islands.
bm = bmesh.new(); bm.from_mesh(src.data)
v0, f0 = len(bm.verts), len(bm.faces)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
loose = [v for v in bm.verts if not v.link_faces]
bmesh.ops.delete(bm, geom=loose, context='VERTS')
bm.faces.ensure_lookup_table()
seen, small = set(), []
for f in bm.faces:
    if f.index in seen: continue
    stack, isl = [f], [f]; seen.add(f.index)
    while stack:
        g = stack.pop()
        for e in g.edges:
            for h in e.link_faces:
                if h.index not in seen: seen.add(h.index); stack.append(h); isl.append(h)
    if len(isl) < 6: small += isl
bmesh.ops.delete(bm, geom=list(set(small)), context='FACES')
degenerate = [f for f in bm.faces if f.calc_area() < 1e-10]
bmesh.ops.delete(bm, geom=degenerate, context='FACES')
bm.to_mesh(src.data); bm.free()
report['clean'] = dict(verts_before=v0, faces_before=f0, small_island_faces_removed=len(set(small)),
                       degenerate_removed=len(degenerate), faces_after=len(src.data.polygons))

# --- 2. Orientation and scale. Tripo frame: muzzle at -Y, concept side at +X, up +Z, length 1.0.
# Rotate so the muzzle points to +X (Blender native / FBX -> Unreal +X), concept side to +Y.
src.data.transform(Matrix.Rotation(np.pi / 2, 4, 'Z'))
co = np.array([v.co[:] for v in src.data.vertices])
length = co[:, 0].max() - co[:, 0].min()
s = LENGTH / length
src.data.transform(Matrix.Scale(s, 4))
co = np.array([v.co[:] for v in src.data.vertices])

# Grip: palm centre on the pistol grip (slab at mid-hand height, behind the trigger guard).
# Tripo frame grip slab: Y 0.12..0.22, Z -0.105..-0.085 -> after rotation X = -Y.
def tripo_to_local(x, y, z): return np.array([-y, x, z]) * s
sel = (co[:, 0] < -0.12 * s) & (co[:, 0] > -0.22 * s) & (co[:, 2] > -0.105 * s) & (co[:, 2] < -0.085 * s)
grip = co[sel].mean(0); grip[1] = (co[sel][:, 1].min() + co[sel][:, 1].max()) / 2
report['grip_tripo_vertices'] = int(sel.sum())
src.data.transform(Matrix.Translation(-Vector(grip)))
co = np.array([v.co[:] for v in src.data.vertices])
report['bounds_cm_after_pivot'] = dict(min=(co.min(0) * 100).round(2).tolist(), max=(co.max(0) * 100).round(2).tolist(),
                                     size=((co.max(0) - co.min(0)) * 100).round(2).tolist())

def region(fn):
    out = []
    for p in src.data.polygons:
        c = np.array(p.center[:]) + grip  # back to un-pivoted scaled frame for the tests below
        t = np.array([c[1], -c[0], c[2]]) / s  # tripo frame (x, y, z)
        if fn(*t): out.append(p.index)
    return out

# Drum: below the receiver, between the handguard and the trigger guard (tripo frame).
drum_faces = region(lambda x, y, z: -0.118 < y < 0.026 and z < 0.012)
# Charging handle knob: protrudes from the concept side of the upper receiver.
ch_faces = region(lambda x, y, z: -0.216 < y < -0.170 and 0.098 < z < 0.130 and x > 0.042)

def split(name, faces):
    bpy.ops.object.select_all(action='DESELECT')
    src.select_set(True); bpy.context.view_layer.objects.active = src
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='DESELECT')
    bpy.ops.object.mode_set(mode='OBJECT')
    for i in faces: src.data.polygons[i].select = True
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.separate(type='SELECTED')
    bpy.ops.object.mode_set(mode='OBJECT')
    part = [o for o in bpy.context.selected_objects if o != src][0]
    part.name = part.data.name = name
    return part

drum = split('Basalt_Drum', drum_faces)
# Drum gets proper bookkeeping before the handle split (face indices change after a separate).
ch_faces = region(lambda x, y, z: -0.216 < y < -0.170 and 0.098 < z < 0.130 and x > 0.042)
handle = split('Basalt_ChargingHandle', ch_faces)
src.name = src.data.name = 'Basalt_Body'

def close(o):
    bm = bmesh.new(); bm.from_mesh(o.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    edges = [e for e in bm.edges if e.is_boundary]
    n0 = len(bm.faces)
    r = bmesh.ops.holes_fill(bm, edges=edges, sides=64)
    bmesh.ops.triangulate(bm, faces=r['faces'])
    n = len(bm.faces) - n0
    bm.to_mesh(o.data); bm.free(); return n

report['fill_faces'] = {o.name: close(o) for o in (src, drum, handle)}

# Drum width: Tripo inferred ~21 cm of depth; a 12-gauge drum is ~11-12 cm. Compress across Y.
dco = np.array([v.co[:] for v in drum.data.vertices])
dc = (dco.min(0) + dco.max(0)) / 2
w0 = dco[:, 1].max() - dco[:, 1].min()
k = 0.118 / w0
drum.data.transform(Matrix.Translation(Vector(dc)) @ Matrix.Diagonal((1, k, 1, 1)) @ Matrix.Translation(-Vector(dc)))
report['drum_width_cm'] = dict(before=round(w0 * 100, 2), after=round(w0 * k * 100, 2))

def set_origin(o, p):
    o.data.transform(Matrix.Translation(-Vector(p))); o.location = Vector(p)

dco = np.array([v.co[:] for v in drum.data.vertices])
drum_pivot = np.array([(dco[:, 0].min() + dco[:, 0].max()) / 2, 0.0, dco[:, 2].max()])  # top centre: the seat
set_origin(drum, drum_pivot)
hco = np.array([v.co[:] for v in handle.data.vertices])
handle_pivot = np.array([hco[:, 0].max(), hco[:, 1].min(), (hco[:, 2].min() + hco[:, 2].max()) / 2])  # front root
set_origin(handle, handle_pivot)
for o in (drum, handle):
    o.parent = src; o.matrix_parent_inverse = Matrix.Identity(4)
bpy.context.view_layer.update()

def bounds(o):
    c = np.array([(o.matrix_world @ v.co)[:] for v in o.data.vertices])
    return dict(min=(c.min(0) * 100).round(2).tolist(), max=(c.max(0) * 100).round(2).tolist())

for o in (src, drum, handle):
    o.data.calc_loop_triangles()
report['parts'] = {o.name: dict(tris=len(o.data.loop_triangles), origin_cm=(np.array(o.matrix_world.translation[:]) * 100).round(2).tolist(),
                                bounds_cm=bounds(o)) for o in (src, drum, handle)}
report['tris_total'] = sum(v['tris'] for v in report['parts'].values())

# --- 3. Materials: Tripo baked metallic ~0.8 everywhere and low roughness, so the polymer
# drum, grip and stock read as chrome. Rebuild metallic/roughness from base-colour luminance.
mat = src.material_slots[0].material
nt = mat.node_tree
imgs = {n.image.name: n.image for n in nt.nodes if n.type == 'TEX_IMAGE' and n.image}
base = [i for k_, i in imgs.items() if 'BaseColor' in k_][0]
mr = [i for k_, i in imgs.items() if 'Metallic' in k_][0]
W, H = base.size
b = np.array(base.pixels[:]).reshape(H, W, 4)
m = np.array(mr.pixels[:]).reshape(mr.size[1], mr.size[0], 4)
rep = W // mr.size[0]
m = m.repeat(rep, 0).repeat(rep, 1)
lum = (0.2126 * b[..., 0] + 0.7152 * b[..., 1] + 0.0722 * b[..., 2])
metal = np.clip((lum - 0.22) / (0.42 - 0.22), 0, 1); metal = metal * metal * (3 - 2 * metal)
rough_src = m[..., 1]
rough = (1 - metal) * np.clip(0.48 + 1.1 * (rough_src - 0.18), 0.48, 0.80) + metal * np.clip(rough_src + 0.10, 0.30, 0.55)
metallic = 0.18 + 0.67 * metal
out = np.ones((H, W, 4)); out[..., 0] = 1.0; out[..., 1] = rough; out[..., 2] = metallic
orm = bpy.data.images.new('Basalt_ORM', W, H, alpha=False)
orm.pixels[:] = out.ravel(); orm.colorspace_settings.name = 'Non-Color'
orm.filepath_raw = os.path.join(OUT, 'Textures', 'T_Basalt_ORM.png'); orm.file_format = 'PNG'
os.makedirs(os.path.join(OUT, 'Textures'), exist_ok=True); orm.save()
report['material'] = dict(src_roughness_mean=round(float(rough_src.mean()), 3), src_metallic_mean=round(float(m[..., 2].mean()), 3),
                          new_roughness_mean=round(float(rough.mean()), 3), new_metallic_mean=round(float(metallic.mean()), 3),
                          metal_coverage=round(float((metal > 0.5).mean()), 3))
for im, nm in ((base, 'T_Basalt_BaseColor.png'), ([i for k_, i in imgs.items() if 'Normal' in k_][0], 'T_Basalt_Normal.png')):
    im.filepath_raw = os.path.join(OUT, 'Textures', nm); im.file_format = 'PNG'; im.save()
bsdf = [n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'][0]
for l in list(bsdf.inputs['Metallic'].links) + list(bsdf.inputs['Roughness'].links): nt.links.remove(l)
for n in [n for n in nt.nodes if n.type == 'TEX_IMAGE' and n.image == mr]: nt.nodes.remove(n)
tex = nt.nodes.new('ShaderNodeTexImage'); tex.image = orm
sep = nt.nodes.new('ShaderNodeSeparateColor')
nt.links.new(tex.outputs['Color'], sep.inputs['Color'])
nt.links.new(sep.outputs['Green'], bsdf.inputs['Roughness'])
nt.links.new(sep.outputs['Blue'], bsdf.inputs['Metallic'])
mat.name = 'M_Basalt'
for o in (drum, handle):
    o.data.materials.clear(); o.data.materials.append(mat)

for o in (src, drum, handle):
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_auto_smooth(angle=0.6)

# Legacy comparison: grip of the current Basalto (centred mesh, muzzle at Blender -X).
bpy.ops.import_scene.gltf(filepath=LEGACY)
leg = [o for o in bpy.context.selected_objects if o.type == 'MESH'][0]
lc = np.array([(leg.matrix_world @ v.co)[:] for v in leg.data.vertices])
gs = (lc[:, 0] > 0.10) & (lc[:, 0] < 0.26) & (lc[:, 2] < -0.04)
report['legacy'] = dict(tris=sum(len(p.vertices) - 2 for p in leg.data.polygons), size_cm=((lc.max(0) - lc.min(0)) * 100).round(2).tolist(),
                        grip_slab_cm=dict(min=(lc[gs].min(0) * 100).round(2).tolist(), max=(lc[gs].max(0) * 100).round(2).tolist()),
                        materials=[s_.material.name for s_ in leg.material_slots])
bpy.data.objects.remove(leg)

# Unreal frame (legacy glTF import maps Blender -X -> UE +X): bbox centre relative to the grip.
allc = np.vstack([np.array([(o.matrix_world @ v.co)[:] for v in o.data.vertices]) for o in (src, drum, handle)])
centre = (allc.min(0) + allc.max(0)) / 2
report['estaleiro_centre_cm_if_bbox_centred'] = [round(centre[0] * 100, 2), round(centre[1] * 100, 2), round(centre[2] * 100, 2)]

os.makedirs(OUT, exist_ok=True)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'Basalt.blend'), compress=True)

def select_parts():
    bpy.ops.object.select_all(action='DESELECT')
    for o in (src, drum, handle): o.select_set(True)

select_parts()
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, 'Basalt.fbx'), use_selection=True, apply_unit_scale=True,
                         object_types={'MESH'}, path_mode='COPY', embed_textures=True, mesh_smooth_type='FACE', add_leaf_bones=False)

# GLB for the Estaleiro glTF path: rotate 180 deg about Z so the muzzle reaches Unreal +X like the legacy set.
src.matrix_world = Matrix.Rotation(np.pi, 4, 'Z') @ src.matrix_world
bpy.context.view_layer.update()
select_parts()
bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, 'Basalt.glb'), export_format='GLB', use_selection=True, export_yup=True)

# Single-mesh, bbox-centred drop-in for SM_Basalto (legacy axes), keeps the reload-bake island approach.
bpy.ops.object.select_all(action='DESELECT')
dup = []
for o in (src, drum, handle):
    d = o.copy(); d.data = o.data.copy(); bpy.context.scene.collection.objects.link(d); dup.append(d)
for d in dup:
    mw = d.matrix_world.copy(); d.parent = None; d.matrix_world = mw
bpy.context.view_layer.update()
bpy.ops.object.select_all(action='DESELECT')
for d in dup: d.select_set(True)
bpy.context.view_layer.objects.active = dup[0]
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
bpy.ops.object.join()
j = bpy.context.active_object; j.name = j.data.name = 'Basalto'
jc = np.array([v.co[:] for v in j.data.vertices]); cc = (jc.min(0) + jc.max(0)) / 2
j.data.transform(Matrix.Translation(-Vector(cc)))
jc = np.array([v.co[:] for v in j.data.vertices])
report['centred_dropin'] = dict(size_cm=((jc.max(0) - jc.min(0)) * 100).round(2).tolist(), grip_blender_cm=(-cc * 100).round(2).tolist())
bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, 'Basalt_Centrado.glb'), export_format='GLB', use_selection=True, export_yup=True)

with open(os.path.join(OUT, 'basalt_report.json'), 'w', encoding='utf-8') as fh:
    json.dump(report, fh, indent=1)
print('REPORT', json.dumps(report))
