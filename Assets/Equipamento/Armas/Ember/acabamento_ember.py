# Shadyport · Ember (id interno Brasa) · acabamento do modelo Tripo no Blender 4.5.
#
# Uso (modo background, a partir da raiz do Shadyport):
#   blender -b --factory-startup -P Assets/Equipamento/Armas/Ember/acabamento_ember.py -- <low.glb descodificado> <pasta de saída>
#
# O GLB do Tripo vem com EXT_meshopt_compression, que o importador do Blender 4.5 não lê. Descodifica antes
# (gltf-transform com o MeshoptDecoder, ver HANDOFF.md).
#
# Convenção de saída (igual à Brasa.glb e à Breaker): no Blender o cano aponta para -X e Z é para cima.
# Ao importar no Unreal (glTF direto ou o FBX gerado aqui) o cano aponta para +X. Metros no Blender, cm no Unreal.
# Pivot: o ponto da palma no punho, equivalente ao HandGrip_R da Brasa (ver HANDOFF.md).
import bpy, bmesh, sys, math
import numpy as np
from mathutils import Matrix, Vector

ARGS = sys.argv[sys.argv.index('--') + 1:]
SRC, OUT = ARGS[0], ARGS[1].rstrip('/\\')

BODY_LEN = 0.219       # USP Tactical: da traseira à ponta do cano roscado (m). Tripo: 0,59 do comprimento total.
BODY_FRAC = 0.59
# Coordenadas no espaço do Unreal (cm, cano em +X, Z para cima, caixa centrada), antes de mover o pivot.
GRIP_UE = Vector((-15.9, 0.0, -0.2))   # palma escolhida no ensaio de pegas: a arma 2 cm à frente e 2,5 cm abaixo da pega da Brasa (palma = ponto da Brasa - (2, 0, -2,5))
SLIDE_Z, SLIDE_X = 4.5, (-18.7, 2.9)   # corrediça: acima do trilho, da traseira à face da frente
SUPP_X = 3.9                           # silenciador: tudo à frente do anel de fixação
MAG_Z, MAG_X = -7.0, -11.0             # talão do carregador: abaixo de -7 cm e atrás de -11 cm

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=SRC)
meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
for o in meshes:
    o.data.transform(o.matrix_world)
    o.parent = None
    o.matrix_world = Matrix.Identity(4)
for o in [o for o in bpy.context.scene.objects if o.type != 'MESH']:
    bpy.data.objects.remove(o)
body = meshes[0]
if len(meshes) > 1:
    with bpy.context.temp_override(active_object=body, selected_editable_objects=meshes):
        bpy.ops.object.join()

# Tripo: comprimento em Y (cano em -Y). Roda -90° em Z (cano para -X) e escala para o tamanho real.
ys = [v.co.y for v in body.data.vertices]
s = BODY_LEN / (BODY_FRAC * (max(ys) - min(ys)))
body.data.transform(Matrix.Scale(s, 4) @ Matrix.Rotation(-math.pi / 2, 4, 'Z'))
# Centra a caixa. Em Y usa a corrediça (o Tripo deixou o modelo 2,9 mm fora do eixo).
vs = [v.co for v in body.data.vertices]
cx = (max(v.x for v in vs) + min(v.x for v in vs)) / 2
cz = (max(v.z for v in vs) + min(v.z for v in vs)) / 2
sl = [v for v in vs if v.z - cz > SLIDE_Z / 100]
cy = (max(v.y for v in sl) + min(v.y for v in sl)) / 2
body.data.transform(Matrix.Translation((-cx, -cy, -cz)))

def ue(co):  # Blender (m) -> Unreal (cm)
    return Vector((-co.x * 100, co.y * 100, co.z * 100))

def split(obj, plane_co_ue, plane_no_ue, region, keep):
    """Corta obj por um plano (só nas faces da região) e devolve um objeto novo com as faces em keep."""
    bm = bmesh.new(); bm.from_mesh(obj.data)
    faces = [f for f in bm.faces if any(region(ue(v.co)) for v in f.verts)]
    geom = list({e for f in faces for e in f.edges}) + faces + list({v for f in faces for v in f.verts})
    co = Vector((-plane_co_ue[0], plane_co_ue[1], plane_co_ue[2])) / 100
    no = Vector((-plane_no_ue[0], plane_no_ue[1], plane_no_ue[2]))
    bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-7, plane_co=co, plane_no=no)
    bm.faces.ensure_lookup_table()
    for f in bm.faces:
        f.select = keep(ue(f.calc_center_median()))
    n = sum(f.select for f in bm.faces)
    bm.to_mesh(obj.data); bm.free(); obj.data.update()
    if not n:
        return None
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.separate(type='SELECTED')
    bpy.ops.object.mode_set(mode='OBJECT')
    return [o for o in bpy.context.selected_objects if o != obj][0]

# Silenciador (peça própria, à frente do anel).
supp = split(body, (SUPP_X, 0, 0), (1, 0, 0), lambda p: p.x > SUPP_X - 1.5, lambda c: c.x > SUPP_X)
# Corrediça: primeiro o plano horizontal do trilho, depois a face da frente.
def in_slide_box(p): return SLIDE_X[0] - 1 <= p.x <= SLIDE_X[1] + 1.2 and p.z > SLIDE_Z - 1.2
bm = bmesh.new(); bm.from_mesh(body.data)
faces = [f for f in bm.faces if any(in_slide_box(ue(v.co)) for v in f.verts)]
geom = list({e for f in faces for e in f.edges}) + faces + list({v for f in faces for v in f.verts})
bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-7, plane_co=(0, 0, SLIDE_Z / 100), plane_no=(0, 0, 1))
bm.to_mesh(body.data); bm.free(); body.data.update()
slide = split(body, (SLIDE_X[1], 0, 0), (1, 0, 0), in_slide_box,
              lambda c: SLIDE_X[0] <= c.x <= SLIDE_X[1] and c.z > SLIDE_Z)
# Talão do carregador (a peça que a recarga da Brasa já move).
mag = split(body, (0, 0, MAG_Z), (0, 0, 1), lambda p: p.x < MAG_X + 1 and p.z < MAG_Z + 1.5,
            lambda c: c.x < MAG_X and c.z < MAG_Z)

def cap(obj):
    bm = bmesh.new(); bm.from_mesh(obj.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    edges = [e for e in bm.edges if e.is_boundary]
    res = bmesh.ops.holes_fill(bm, edges=edges, sides=0)
    bmesh.ops.triangulate(bm, faces=res['faces'])
    n = len(res['faces'])
    bm.to_mesh(obj.data); bm.free(); obj.data.update()
    return n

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

parts = {'Body': body, 'Slide': slide, 'Suppressor': supp, 'Mag': mag}
caps = {k: cap(o) for k, o in parts.items()}
specks = {k: drop_specks(o) for k, o in parts.items()}

# --- Roughness: o Tripo deixa zonas a 0 (espelho). Sobe o mínimo e separa metal de polímero. -------
mat = body.data.materials[0]
mr = None
for n in mat.node_tree.nodes:
    if n.type == 'TEX_IMAGE' and any(l.to_socket.name in ('Roughness', 'Metallic') or
                                     (l.to_node.type == 'SEPARATE_COLOR') for l in n.outputs['Color'].links):
        mr = n.image
rough_before = rough_after = None
if mr:
    px = np.empty(len(mr.pixels), dtype=np.float32); mr.pixels.foreach_get(px)
    px = px.reshape(-1, 4)
    r, m = px[:, 1].copy(), px[:, 2]
    rough_before = (float(np.percentile(r, 5)), float(r.mean()))
    floor = np.where(m > .5, .28, .45)              # aço da corrediça e silenciador / polímero da armação
    r = np.clip(floor + (1 - floor) * .75 * r, 0, .88)
    px[:, 1] = r
    rough_after = (float(np.percentile(r, 5)), float(r.mean()))
    mr.pixels.foreach_set(px.ravel())
    mr.update()
    mr.filepath_raw = OUT + '/T_Ember_ORM.png'; mr.file_format = 'PNG'; mr.save()
mat.name = 'M_Ember'
# As outras texturas vêm empacotadas do GLB: grava-as em ficheiro para o FBX as poder embeber.
for n in mat.node_tree.nodes:
    if n.type == 'TEX_IMAGE' and n.image and n.image != mr:
        normal = any(l.to_node.type == 'NORMAL_MAP' for l in n.outputs['Color'].links)
        n.image.filepath_raw = OUT + ('/T_Ember_Normal.png' if normal else '/T_Ember_BaseColor.png')
        n.image.file_format = 'PNG'; n.image.save()
        n.image.unpack(method='REMOVE') if n.image.packed_file else None

# --- Pivot no punho ----------------------------------------------------------------------------
pivot = Vector((-GRIP_UE.x / 100, GRIP_UE.y / 100, GRIP_UE.z / 100))
for k, o in parts.items():
    o.data.transform(Matrix.Translation(-pivot))
    o.name = o.data.name = 'SM_Ember_' + k
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(40))

def tris(o): return sum(len(p.vertices) - 2 for p in o.data.polygons)
def box(o):
    p = [ue(v.co) for v in o.data.vertices]
    return [round(min(q[i] for q in p), 2) for i in range(3)], [round(max(q[i] for q in p), 2) for i in range(3)]
print('EMBER scale', round(s, 5), 'caps', caps, 'specks', specks, 'rough p5/mean', rough_before, '->', rough_after)
for o in parts.values():
    print('EMBER', o.name, 'tris', tris(o), 'ue_box_cm', box(o))
print('EMBER total tris', sum(tris(o) for o in parts.values()))

bpy.ops.wm.save_as_mainfile(filepath=OUT + '/Ember.blend', compress=True)

def export_glb(objs, path):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=path, use_selection=True, export_format='GLB', export_apply=True,
                              export_yup=True, export_image_format='JPEG', export_image_quality=92)

allp = list(parts.values())
export_glb(allp, OUT + '/SM_Ember.glb')     # quatro peças com nome próprio, mesmo pivot

# FBX pronto para o Unreal, com a transformação de Tools/export_estaleiro.py (180° em Z, eixos -Y/Z),
# mas com as texturas PBR do Tripo e sem refazer UVs. O FBX só embebe a base de cor: no Unreal liga
# T_Ember_Normal e T_Ember_ORM (G = roughness, B = metallic) a M_Ember.
for o in allp:
    o.data.transform(Matrix.Rotation(math.pi, 4, 'Z'))
bpy.ops.object.select_all(action='DESELECT')
for o in allp: o.select_set(True)
bpy.ops.export_scene.fbx(filepath=OUT + '/SM_Ember.fbx', use_selection=True, axis_forward='-Y', axis_up='Z',
                         bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False,
                         path_mode='COPY', embed_textures=True)
print('EMBER done')
