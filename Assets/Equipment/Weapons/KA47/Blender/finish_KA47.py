"""Acabamento da KA47 (rifle de madeira e aço) a partir do low poly do Tripo.

Corre com:  blender -b -P finish_KA47.py -- <lp.fbx> <pasta de texturas Tripo> <pasta da arma> <pasta de capturas>
Resultado na pasta da arma: KA47.blend, KA47.glb, KA47.fbx, Textures/*.png e measurements.json.
Convenção do Estaleiro (Tools/export_shipyard.py): cano em +X, Z para cima, lado direito da arma em -Y,
FBX com axis_forward='-Y' e axis_up='Z'. Pivot no punho (HandGrip_R), em metros no Blender (cm no Unreal).
"""
import bpy, bmesh, sys, math, json
from pathlib import Path
from mathutils import Vector, Matrix
import numpy as np

a = sys.argv[sys.argv.index('--') + 1:]
FBX, TEX, OUT, SHOTS = [Path(x).resolve() for x in a[:4]]
LENGTH = 0.88            # comprimento real de um AKM (880 mm)
bpy.ops.wm.read_factory_settings(use_empty=True)

# ---------- 1. Importar e orientar ----------
bpy.ops.import_scene.fbx(filepath=str(FBX))
body = [o for o in bpy.context.scene.objects if o.type == 'MESH'][0]
for o in list(bpy.context.scene.objects):
    if o is not body: bpy.data.objects.remove(o)
bpy.context.view_layer.objects.active = body; body.select_set(True)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
body.data.transform(Matrix.Rotation(math.pi / 2, 4, 'Z'))   # cano do Tripo em -Y -> +X
body.data.update()
co = np.array([v.co[:] for v in body.data.vertices])
raw_len = co[:, 0].max() - co[:, 0].min()

# Coordenadas medidas nas capturas laterais do Tripo (1600 px = 1,1 m, centro em X=0, Z=0,167).
px = lambda x: (x - 800) * 0.0006875
pz = lambda y: 0.167 - (y - 400) * 0.0006875

# ---------- 2. Punho e pivot ----------
ed = np.array([e.vertices[:] for e in body.data.edges])
def cut(z, x0, x1):
    """Pontos onde as arestas cruzam o plano Z=z (a malha low poly tem lados planos sem vértices)."""
    p0, p1 = co[ed[:, 0]], co[ed[:, 1]]
    m = (p0[:, 2] - z) * (p1[:, 2] - z) < 0
    t = ((z - p0[m, 2]) / (p1[m, 2] - p0[m, 2]))[:, None]
    q = p0[m] + (p1[m] - p0[m]) * t
    return q[(q[:, 0] > x0) & (q[:, 0] < x1)]

def slice_centre(z0, z1, x0, x1):
    p = cut((z0 + z1) / 2, x0, x1)
    return np.array([(p[:, 0].min() + p[:, 0].max()) / 2, (p[:, 1].min() + p[:, 1].max()) / 2, (z0 + z1) / 2]), p

top_c, top_p = slice_centre(0.165, 0.175, -0.24, -0.158)
bot_c, bot_p = slice_centre(0.105, 0.115, -0.27, -0.15)
axis = top_c - bot_c; axis /= np.linalg.norm(axis)
grip_rake = math.degrees(math.atan2(-axis[0], axis[2]))      # inclinação para trás do punho
junction_z = pz(345)                                          # encontro do punho com a caixa
pivot_z = junction_z - 0.0145 / (LENGTH / raw_len)            # 1,45 cm abaixo do encontro (já à escala)
t = (pivot_z - top_c[2]) / axis[2]
pivot = top_c + axis * t
grip_width = top_p[:, 1].max() - top_p[:, 1].min()
grip_depth = top_p[:, 0].max() - top_p[:, 0].min()

# ---------- 3. Carregador ----------
poly = [(px(x), pz(y)) for x, y in [(703, 334), (822, 334), (872, 420), (935, 505), (958, 548), (910, 652),
                                     (846, 628), (786, 566), (732, 472), (702, 395)]]
def inside(x, z):
    c = False; n = len(poly)
    for i in range(n):
        x1, z1 = poly[i]; x2, z2 = poly[(i + 1) % n]
        if (z1 > z) != (z2 > z) and x < (x2 - x1) * (z - z1) / (z2 - z1) + x1: c = not c
    return c

bm = bmesh.new(); bm.from_mesh(body.data)
for f in bm.faces:
    c = f.calc_center_median()
    f.select = inside(c.x, c.z)
bm.to_mesh(body.data); bm.free()
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.separate(type='SELECTED')
bpy.ops.object.mode_set(mode='OBJECT')
mag = [o for o in bpy.context.selected_objects if o is not body][0]
for o, name in [(body, 'KA47_Body'), (mag, 'KA47_Mag')]:
    o.name = name; o.data.name = name
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='DESELECT')
    bpy.ops.mesh.select_non_manifold(extend=False, use_wire=True, use_boundary=True, use_multi_face=False,
                                     use_non_contiguous=False, use_verts=False)
    bpy.ops.mesh.fill_holes(sides=0)          # tapa o corte do poço do carregador
    o.active_material_index = 0
    bpy.ops.object.mode_set(mode='OBJECT')
    for f in o.data.polygons: f.material_index = 1 if f.select else 0
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.delete_loose()
    bpy.ops.mesh.remove_doubles(threshold=0.00005)
    bpy.ops.object.mode_set(mode='OBJECT')

# ---------- 4. Alavanca de armar (blockout, lado direito = -Y) ----------
hx, hz = px(842), pz(222)
near = co[(np.abs(co[:, 0] - hx) < 0.01) & (np.abs(co[:, 2] - hz) < 0.008)]
surf_y = near[:, 1].min()
steel = bpy.data.materials.new('M_KA47_SteelDark'); steel.use_nodes = True
bs = steel.node_tree.nodes['Principled BSDF']
bs.inputs['Base Color'].default_value = (0.055, 0.057, 0.06, 1); bs.inputs['Metallic'].default_value = 1
bs.inputs['Roughness'].default_value = 0.42
bpy.ops.mesh.primitive_cylinder_add(vertices=12, radius=0.0042, depth=0.024, location=(hx, surf_y - 0.010, hz),
                                    rotation=(math.pi / 2, 0, 0))
stem = bpy.context.object
bpy.ops.mesh.primitive_cylinder_add(vertices=16, radius=0.0072, depth=0.013, location=(hx - 0.002, surf_y - 0.0235, hz),
                                    rotation=(math.pi / 2, 0, 0))
knob = bpy.context.object
bpy.ops.object.modifier_add(type='BEVEL'); knob.modifiers[-1].width = 0.002; knob.modifiers[-1].segments = 2
bpy.ops.mesh.primitive_cube_add(size=1, location=(hx - 0.010, surf_y + 0.0005, hz))   # base da alavanca no transportador
base = bpy.context.object; base.scale = (0.03, 0.004, 0.009)
for o in (stem, knob, base):
    o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.object.modifier_apply(modifier=o.modifiers[0].name) if o.modifiers else None
bpy.ops.object.select_all(action='DESELECT')
for o in (stem, knob, base): o.select_set(True)
bpy.context.view_layer.objects.active = stem
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
bpy.ops.object.join()
handle = bpy.context.object; handle.name = handle.data.name = 'KA47_ChargingHandle'
handle.data.materials.clear(); handle.data.materials.append(steel)
for p in handle.data.polygons: p.use_smooth = True

# ---------- 5. Escala, pivot e origens ----------
s = LENGTH / raw_len
M = Matrix.Diagonal((s, s, s, 1)) @ Matrix.Translation(-Vector(pivot))
for o in (body, mag, handle):
    o.data.transform(M); o.data.update()

def set_origin(o, p):
    o.data.transform(Matrix.Translation(-Vector(p))); o.location = Vector(p)

mco = np.array([v.co[:] for v in mag.data.vertices])
# o carregador do AK roda à volta do ressalto da frente
mag_top_front = (float(mco[mco[:, 2] > mco[:, 2].max() - 0.01][:, 0].max()), 0.0, float(mco[:, 2].max()))
set_origin(mag, mag_top_front)
hco = np.array([v.co[:] for v in handle.data.vertices])
handle_base = (float((hco[:, 0].min() + hco[:, 0].max()) / 2), float(hco[:, 1].max()), float((hco[:, 2].min() + hco[:, 2].max()) / 2))
set_origin(handle, handle_base)
for o in (mag, handle): o.parent = body

# ---------- 6. Materiais e texturas ----------
TOUT = OUT / 'Textures'; TOUT.mkdir(parents=True, exist_ok=True)
def png(name):
    img = bpy.data.images.load(str(TOUT / (name + '.png'))); img.name = name; return img
img_b, img_r, img_m, img_n = (png(n) for n in ('T_KA47_BaseColor', 'T_KA47_Roughness', 'T_KA47_Metallic', 'T_KA47_Normal'))

mat = bpy.data.materials.new('M_KA47'); mat.use_nodes = True
nt = mat.node_tree; P = nt.nodes['Principled BSDF']
def tex(img, colour):
    n = nt.nodes.new('ShaderNodeTexImage'); n.image = img
    img.colorspace_settings.name = 'sRGB' if colour else 'Non-Color'; return n
nt.links.new(tex(img_b, True).outputs[0], P.inputs['Base Color'])
nt.links.new(tex(img_r, False).outputs[0], P.inputs['Roughness'])
nt.links.new(tex(img_m, False).outputs[0], P.inputs['Metallic'])
nm = nt.nodes.new('ShaderNodeNormalMap')
nt.links.new(tex(img_n, False).outputs[0], nm.inputs['Color'])
nt.links.new(nm.outputs[0], P.inputs['Normal'])
for o in (body, mag):
    o.data.materials.clear(); o.data.materials.append(mat); o.data.materials.append(steel)

# ---------- 7. Medidas ----------
def bbox(o):
    w = np.array([(o.matrix_world @ v.co)[:] for v in o.data.vertices]); return w.min(0), w.max(0)
bpy.context.view_layer.update()
allp = np.vstack([np.array([(o.matrix_world @ v.co)[:] for v in o.data.vertices]) for o in (body, mag, handle)])
mn, mx = allp.min(0), allp.max(0)
# Secção do guarda-mão inferior para a mão de apoio (FSupportGrip, espaço do modelo).
bco = np.array([v.co[:] for v in body.data.vertices])
hg_front, hg_rear = px(1160), px(905)
hx_mid = (hg_front + hg_rear) / 2
hx_mid_s = (hx_mid - pivot[0]) * s
bed = np.array([e.vertices[:] for e in body.data.edges])
p0, p1 = bco[bed[:, 0]], bco[bed[:, 1]]
mm = (p0[:, 0] - hx_mid_s) * (p1[:, 0] - hx_mid_s) < 0
tt = ((hx_mid_s - p0[mm, 0]) / (p1[mm, 0] - p0[mm, 0]))[:, None]
sec = p0[mm] + (p1[mm] - p0[mm]) * tt
wood_sec = sec[(sec[:, 2] < (pz(245) - pivot[2]) * s) & (sec[:, 2] > (pz(335) - pivot[2]) * s)]
sup = dict(X=hx_mid_s, Y=float((wood_sec[:, 1].min() + wood_sec[:, 1].max()) / 2),
           Z=float((wood_sec[:, 2].min() + wood_sec[:, 2].max()) / 2),
           A=float((wood_sec[:, 1].max() - wood_sec[:, 1].min()) / 2),
           B=float((wood_sec[:, 2].max() - wood_sec[:, 2].min()) / 2),
           front=(hg_front - pivot[0]) * s, rear=(hg_rear - pivot[0]) * s)
muzzle = (float(mx[0]), 0.0, float((pz(268) - pivot[2]) * s))
rear_sight = ((px(915) - pivot[0]) * s, 0.0, (pz(178) - pivot[2]) * s)
front_sight = ((px(1450) - pivot[0]) * s, 0.0, (pz(178) - pivot[2]) * s)
faces = {o.name: len(o.data.polygons) for o in (body, mag, handle)}
mb = bbox(mag)
data = dict(
    unidades='cm, espaço do modelo no Unreal (X cano, Y direita, Z cima); no Blender Y é a esquerda',
    comprimento=float((mx[0] - mn[0]) * 100), altura=float((mx[2] - mn[2]) * 100), largura=float((mx[1] - mn[1]) * 100),
    faces=faces, faces_total=sum(faces.values()), escala_aplicada=s, comprimento_tripo_m=float(raw_len),
    bbox_min_cm=(mn * 100).round(2).tolist(), bbox_max_cm=(mx * 100).round(2).tolist(),
    centre_equivalente_cm=(((mn + mx) / 2) * np.array([1, -1, 1]) * 100).round(2).tolist(),
    punho=dict(inclinacao_para_tras_graus=-grip_rake, largura_cm=float(grip_width * s * 100), profundidade_cm=float(grip_depth * s * 100)),
    apoio={k: round(float(v) * 100, 2) for k, v in sup.items()},
    carregador=dict(origem_cm=(np.array(mag_top_front) * np.array([1, -1, 1]) * 100).round(2).tolist(),
                    bbox_min_cm=(mb[0] * 100).round(2).tolist(), bbox_max_cm=(mb[1] * 100).round(2).tolist()),
    alavanca=dict(origem_cm=(np.array(handle_base) * np.array([1, -1, 1]) * 100).round(2).tolist(), curso_cm=-7.6),
    cano_cm=(np.array(muzzle) * 100).round(2).tolist(),
    alca_cm=(np.array(rear_sight) * 100).round(2).tolist(), ponto_de_mira_cm=(np.array(front_sight) * 100).round(2).tolist(),
)
(OUT / 'measurements.json').write_text(json.dumps(data, indent=1, ensure_ascii=False), encoding='utf-8')
print('KA47', json.dumps(data, ensure_ascii=False))

# ---------- 8. Guardar e exportar ----------
bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'KA47.blend'), compress=True)
bpy.ops.object.select_all(action='SELECT')
bpy.ops.export_scene.gltf(filepath=str(OUT / 'KA47.glb'), export_format='GLB', use_selection=True,
                          export_image_format='JPEG', export_jpeg_quality=90, export_apply=True)
bpy.ops.export_scene.fbx(filepath=str(OUT / 'KA47.fbx'), use_selection=True, axis_forward='-Y', axis_up='Z',
                         bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False, path_mode='RELATIVE',
                         apply_scale_options='FBX_SCALE_ALL')

# ---------- 9. Capturas de verificação ----------
sc = bpy.context.scene; sc.render.engine = 'BLENDER_EEVEE_NEXT'
sc.render.resolution_x, sc.render.resolution_y = 1600, 800
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
w.node_tree.nodes['Background'].inputs[0].default_value = (1, 1, 1, 1); w.node_tree.nodes['Background'].inputs[1].default_value = 2.5
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
cam.data.type = 'ORTHO'; cam.data.ortho_scale = 1.0; cam.data.clip_end = 20
cx = (mn[0] + mx[0]) / 2; cz = (mn[2] + mx[2]) / 2
for name, loc, rot in [('direita', (cx, -5, cz), (math.pi / 2, 0, 0)), ('esquerda', (cx, 5, cz), (math.pi / 2, 0, math.pi))]:
    cam.location = loc; cam.rotation_euler = rot
    sc.render.filepath = str(SHOTS / f'KA47_{name}.png'); bpy.ops.render.render(write_still=True)
# peças separadas afastadas, para conferir o corte
mag.location.z -= 0.08; mag.location.x += 0.03; handle.location.y -= 0.04; handle.location.x -= 0.076
cam.location = (cx, -5, cz - 0.04); cam.rotation_euler = (math.pi / 2, 0, 0); cam.data.ortho_scale = 1.1
sc.render.filepath = str(SHOTS / 'KA47_pecas.png'); bpy.ops.render.render(write_still=True)
mag.location.z += 0.08; mag.location.x -= 0.03; handle.location.y += 0.04; handle.location.x += 0.076
bpy.context.view_layer.update(); hw = handle.matrix_world.translation
cam.location = (hw.x, -5, hw.z); cam.data.ortho_scale = 0.16; sc.render.resolution_x = sc.render.resolution_y = 800
sc.render.filepath = str(SHOTS / 'KA47_alavanca.png'); bpy.ops.render.render(write_still=True)
cam.location = (mag.matrix_world.translation.x, -5, mag.matrix_world.translation.z - 0.06); cam.data.ortho_scale = 0.25
sc.render.filepath = str(SHOTS / 'KA47_poco.png'); mag.hide_render = True; bpy.ops.render.render(write_still=True)
