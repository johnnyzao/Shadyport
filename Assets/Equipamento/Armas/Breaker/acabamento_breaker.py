# Shadyport · Breaker (id interno Vaga) · acabamento do modelo Tripo no Blender 4.5.
#
# Uso (modo background, a partir da raiz do Shadyport):
#   blender -b --factory-startup -P Assets/Equipamento/Armas/Breaker/acabamento_breaker.py -- <low.glb descodificado> <pasta de saída>
#
# O GLB do Tripo vem com EXT_meshopt_compression, que o importador do Blender 4.5 não lê. Descodifica antes com
#   npx -y @gltf-transform/cli@4 copy Breaker_Tripo_LowPoly15k.glb low.glb
#
# Convenção de saída (igual à Vaga.glb aprovada): no Blender o cano aponta para -X e Z é para cima; o lado
# do conceito (seletor e retém do ferrolho) fica virado para -Y. Ao importar no Unreal (glTF direto ou o FBX
# gerado aqui) o cano aponta para +X. Unidades: metros no Blender, centímetros no Unreal.
# Pivot: o ponto da palma da mão direita no punho (equivalente ao HandGrip_R da Vaga).
import bpy, bmesh, sys, math
from mathutils import Matrix, Vector

ARGS = sys.argv[sys.argv.index('--') + 1:]
SRC, OUT = ARGS[0], ARGS[1].rstrip('/\\')

LENGTH = 0.84          # M4 com coronha aberta, do quebra-chamas ao talão (m)
# Ponto da palma no espaço do Unreal antes de mover o pivot (cm), medido na geometria
# (31 % abaixo da saída do punho, 45 % da traseira para a frente, como na Vaga).
GRIP_UE = Vector((-16.7, 0.0, 10.2))
MAG_CUT_Z = 12.4       # base do poço do carregador (cm, Unreal, antes do pivot)
MAG_X = (-6.2, 4.4)    # carregador ao longo do cano (cm, Unreal, antes do pivot)
# A exportação web completa (Breaker_Tripo_Full.glb) tem o carregador noutro sítio: passa-se o corte a seguir à
# pasta de saída, como «-- <glb> <pasta> <corte_z> <x0> <x1>», em cm do Unreal antes do pivot.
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

# Tripo: comprimento em Y (cano em -Y), 1 m. Roda -90° em Z e escala para o comprimento real.
raw_len = max(v.co.y for v in body.data.vertices) - min(v.co.y for v in body.data.vertices)
s = LENGTH / raw_len
body.data.transform(Matrix.Scale(s, 4) @ Matrix.Rotation(-math.pi / 2, 4, 'Z'))
# Encosta o centro da caixa ao eixo (X, Y) e o fundo a Z=0, como saiu do Tripo.
vs = [v.co for v in body.data.vertices]
cx = (max(v.x for v in vs) + min(v.x for v in vs)) / 2
cy = (max(v.y for v in vs) + min(v.y for v in vs)) / 2
body.data.transform(Matrix.Translation((-cx, -cy, -min(v.z for v in vs))))

def ue(co):  # Blender (m) -> Unreal (cm)
    return Vector((-co.x * 100, co.y * 100, co.z * 100))

# --- Carregador: corta pela base do poço e separa como peça própria ----------------------------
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

# Ilhas soltas minúsculas (artefactos do remesh) saem do corpo.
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
body.name = body.data.name = 'SM_Breaker_Body'
mag.name = mag.data.name = 'SM_Breaker_Mag'
for o in (body, mag):
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(40))

def tris(o): return sum(len(p.vertices) - 2 for p in o.data.polygons)
def box(o):
    p = [ue(v.co) for v in o.data.vertices]
    return [round(min(q[i] for q in p), 2) for i in range(3)], [round(max(q[i] for q in p), 2) for i in range(3)]
print('BREAKER scale', round(s, 5), 'caps', caps, 'specks', specks)
for o in (body, mag):
    print('BREAKER', o.name, 'tris', tris(o), 'ue_box_cm', box(o))

bpy.ops.wm.save_as_mainfile(filepath=OUT + '/Breaker.blend', compress=True)

def export_glb(objs, path):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=path, use_selection=True, export_format='GLB', export_apply=True,
                              export_yup=True, export_image_format='AUTO')

export_glb([body, mag], OUT + '/SM_Breaker.glb')        # duas peças, mesmo pivot
export_glb([mag], OUT + '/SM_Breaker_Mag.glb')
export_glb([body], OUT + '/SM_Breaker_Body.glb')

# FBX pronto para o Unreal, com a mesma transformação de Tools/export_estaleiro.py
# (180° em Z e eixos -Y/Z), mas com as texturas PBR do Tripo e sem refazer UVs.
for o in (body, mag):
    o.data.transform(Matrix.Rotation(math.pi, 4, 'Z'))
bpy.ops.object.select_all(action='DESELECT')
for o in (body, mag): o.select_set(True)
bpy.ops.export_scene.fbx(filepath=OUT + '/SM_Breaker.fbx', use_selection=True, axis_forward='-Y', axis_up='Z',
                         bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False,
                         path_mode='COPY', embed_textures=True)
print('BREAKER done')
