"""Crag · acabamento e exportação da malha HD original do Tripo (sem retopologia), para entrar no Unreal com Nanite.

Uso (Blender 4.5, a partir da raiz do Shadyport):
    blender -b --factory-startup -P Assets/Equipamento/Armas/Crag/acabamento_crag_hd.py -- <Crag_Tripo_Original.fbx>

O FBX é a exportação do modelo original no Tripo (preset blender, texturas embebidas): mesma malha e mesmas UV do
Tripo/Crag_Tripo_Original.glb, que usa EXT_meshopt_compression e o Blender não lê. As texturas saem do próprio GLB.

Só muda a escala, a orientação, o pivô (a palma no punho) e separa o carregador. A malha, as UV e as texturas ficam
como vêm do Tripo. O ferrolho à direita é a única peça feita à mão, porque o original só o traz em relevo: usa uma
zona lisa do aço da luneta no mesmo atlas, por isso a arma continua com um só material. Escreve:
- HD/Crag.blend: SM_Crag_Body, SM_Crag_Mag e SM_Crag_Bolt, cano em +X, Z para cima, em metros;
- Unreal_HD/: SM_Crag.fbx (arma inteira), SM_Crag_Fixed.fbx (corpo), SM_Crag_Piece.fbx (carregador),
  SM_Crag_Bolt.fbx (ferrolho), T_Crag_HD_BaseColor, T_Crag_HD_Normal (OpenGL) e T_Crag_HD_RM (G roughness, B metálico).
"""
import bpy, bmesh, json, math, os, struct, sys
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(sys.argv[sys.argv.index('--') + 1])
GLB = os.path.join(HERE, 'Tripo', 'Crag_Tripo_Original.glb')
BLEND, OUT = os.path.join(HERE, 'HD'), os.path.join(HERE, 'Unreal_HD')
for d in (BLEND, OUT): os.makedirs(d, exist_ok=True)

LENGTH = 1.18                                  # boca ao talão (m)
PALM = Vector((-26.2, .15, -6.0))              # palma no punho, cm a partir do centro da caixa
MAG_X, MAG_Y = (10.2, 22.2), 2.3                # carregador, cm no referencial da palma
CUT, SLOPE = Vector((10.8, 0., -.32)), .095    # corte reto 2 mm abaixo da coronha, com a inclinação dela
AXIS = Vector((8.2, 0., 9.1))                  # ferrolho: pivô no eixo, bola em repouso à direita
KNOB, KNOB_R = Vector((7.48, -6.52, 6.52)), 1.

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC)
body = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
assert sum(o.type == 'MESH' for o in bpy.context.scene.objects) == 1
body.data.transform(body.matrix_world)
body.parent = None
body.matrix_world = Matrix.Identity(4)
for o in [o for o in bpy.context.scene.objects if o != body]: bpy.data.objects.remove(o)


def points(me):
    a = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', a); return a.reshape(-1, 3)


p = points(body.data)
s = LENGTH / float(np.ptp(p[:, 1]))
body.data.transform(Matrix.Scale(s, 4) @ Matrix.Rotation(math.pi / 2, 4, 'Z'))
p = points(body.data)
body.data.transform(Matrix.Translation(-Vector([float(v) for v in (p.min(0) + p.max(0)) / 2]) - PALM / 100))
source_tris = len(body.data.polygons)

# Texturas do GLB, byte a byte.
raw = open(GLB, 'rb').read()
n = struct.unpack('<I', raw[12:16])[0]
gltf, start = json.loads(raw[20:20 + n]), 28 + n
images = {}
pbr = gltf['materials'][0]
for key, ref in (('BaseColor', pbr['pbrMetallicRoughness']['baseColorTexture']), ('Normal', pbr['normalTexture']),
                 ('RM', pbr['pbrMetallicRoughness']['metallicRoughnessTexture'])):
    entry = gltf['images'][gltf['textures'][ref['index']]['source']]
    view = gltf['bufferViews'][entry['bufferView']]
    at = start + view.get('byteOffset', 0)
    tmp = os.path.join(OUT, '_' + key + '.' + entry['mimeType'].split('/')[1])
    open(tmp, 'wb').write(raw[at:at + view['byteLength']])
    img = bpy.data.images.load(tmp); img.name = f'T_Crag_HD_{key}'
    if key != 'BaseColor': img.colorspace_settings.name = 'Non-Color'
    px = np.empty(len(img.pixels), np.float32); img.pixels.foreach_get(px)
    img.filepath_raw = os.path.join(OUT, f'T_Crag_HD_{key}.png'); img.file_format = 'PNG'; img.save()
    os.remove(tmp)
    images[key] = img, px.reshape(img.size[1], img.size[0], -1)[..., :3]

# O FBX e o GLB têm de partilhar as UV: a cor embebida no FBX é a mesma imagem.
fbx = next(i for i in bpy.data.images if 'basecolor' in i.name.lower() and not i.name.startswith('T_Crag'))
q = np.empty(len(fbx.pixels), np.float32); fbx.pixels.foreach_get(q)
q = q.reshape(fbx.size[1], fbx.size[0], -1)[..., :3]
k = fbx.size[0] // images['BaseColor'][1].shape[0]
delta = float(np.abs(q[::k, ::k] - images['BaseColor'][1]).mean())
print('CRAG_HD fbx/glb colour delta', round(delta, 4)); assert delta < .02

mat = bpy.data.materials.new('M_Crag'); mat.use_nodes = True
nt = mat.node_tree; bsdf = nt.nodes['Principled BSDF']
tex = {}
for i, (key, (img, _)) in enumerate(images.items()):
    tex[key] = nt.nodes.new('ShaderNodeTexImage'); tex[key].image = img; tex[key].location = (-700, 300 - 300 * i)
nm = nt.nodes.new('ShaderNodeNormalMap'); sp = nt.nodes.new('ShaderNodeSeparateColor')
nt.links.new(tex['BaseColor'].outputs[0], bsdf.inputs['Base Color'])
nt.links.new(tex['Normal'].outputs[0], nm.inputs['Color']); nt.links.new(nm.outputs[0], bsdf.inputs['Normal'])
nt.links.new(tex['RM'].outputs[0], sp.inputs[0])
nt.links.new(sp.outputs[1], bsdf.inputs['Roughness']); nt.links.new(sp.outputs[2], bsdf.inputs['Metallic'])
body.data.materials.clear(); body.data.materials.append(mat)

# Zona lisa do aço da luneta no atlas, para o ferrolho.
me = body.data
uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2)
vi = np.empty(len(me.loops), np.int32); me.loops.foreach_get('vertex_index', vi)
c = points(me)[vi] * 100
tube = uv[(c[:, 0] > 27) & (c[:, 0] < 37) & (c[:, 2] > 12)]
size = images['BaseColor'][1].shape[0]
best = None
W = 14
for u, v in tube[:: max(1, len(tube) // 4000)]:
    x, y = int(u * size), int(v * size)
    if min(x, y) < W or max(x, y) >= size - W: continue
    cut = [images[key][1][y - W:y + W, x - W:x + W] for key in ('BaseColor', 'Normal', 'RM')]
    flat = np.abs(cut[1] - np.array([.5, .5, 1.])).max()
    score = cut[0].std((0, 1)).sum() * 4 + cut[2].std((0, 1)).sum() + flat
    if best is None or score < best[0]: best = score, x / size, y / size, cut[0].mean((0, 1)), cut[2].mean((0, 1))
print('CRAG_HD bolt patch', [np.round(b, 3).tolist() for b in best])

# Corta só o carregador. Os vértices duplicados nas costuras de UV são soldados (as UV são por canto).
bm = bmesh.new(); bm.from_mesh(me)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-7)


def level(q): return CUT.z + SLOPE * (q.x - CUT.x)


def slab(f, margin):
    q = f.calc_center_median() * 100
    return MAG_X[0] - margin < q.x < MAG_X[1] + margin and abs(q.y) < MAG_Y + margin and q.z < level(q) + margin


near = [f for f in bm.faces if slab(f, 1.)]
geom = near + list({e for f in near for e in f.edges}) + list({v for f in near for v in f.verts})
bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-8, plane_co=CUT / 100, plane_no=Vector((-SLOPE, 0, 1)).normalized())


def part(source, keep_mag):
    b = source.copy()
    bmesh.ops.delete(b, geom=[f for f in b.faces if slab(f, 0) != keep_mag], context='FACES')
    # As arestas abertas sobem e fecham: um poço na coronha, uma tampa no carregador.
    layer = b.loops.layers.uv.active
    edges = [e for e in b.edges if e.is_boundary]
    grown = bmesh.ops.extrude_edge_only(b, edges=edges)['geom']
    top = [g for g in grown if isinstance(g, bmesh.types.BMVert)]
    walls = [g for g in grown if isinstance(g, bmesh.types.BMFace)]
    mid = Vector(((MAG_X[0] + MAG_X[1]) / 200, 0, 0))
    for v in top:
        v.co.z += (2. if keep_mag else 3.) / 100
        if keep_mag: v.co.x, v.co.y = mid.x + (v.co.x - mid.x) * .97, v.co.y * .95
    rim = [g for g in grown if isinstance(g, bmesh.types.BMEdge)]
    caps = [g for g in bmesh.ops.triangle_fill(b, use_beauty=True, edges=rim)['geom'] if isinstance(g, bmesh.types.BMFace)]
    bmesh.ops.recalc_face_normals(b, faces=walls + caps)
    for f in caps:
        f.normal_update()
        if (f.normal.z > 0) != keep_mag: f.normal_flip()
    for f in walls:
        # A parede continua a orientação da face a que está presa.
        f.normal_update()
        low = next(e for e in f.edges if any(g not in walls and g not in caps for g in e.link_faces))
        other = next(g for g in low.link_faces if g is not f)
        def way(face): return next(l for l in face.loops if l.edge is low).vert
        if way(f) is way(other): f.normal_flip()
    for f in walls + caps:
        f.smooth = False
        for l in f.loops: l[layer].uv = best[1], best[2]
    return b, (len(edges), len(walls), len(caps), sum(e.is_boundary for e in b.edges))


a, capa = part(bm, False)
b, capb = part(bm, True)
mag = bpy.data.objects.new('SM_Crag_Mag', body.data.copy())
bpy.context.scene.collection.objects.link(mag)
a.to_mesh(body.data); b.to_mesh(mag.data)
for x in (a, b, bm): x.free()
body.name = 'SM_Crag_Body'
print('CRAG_HD cut (boundary, walls, caps, open after)', capa, capb)

# Ferrolho: cilindro no eixo, haste e bola, como no acabamento leve aprovado, espelhado para a direita.
bolt = bpy.data.objects.new('SM_Crag_Bolt', bpy.data.meshes.new('SM_Crag_Bolt'))
bpy.context.scene.collection.objects.link(bolt)
bb = bmesh.new()


def rod(p0, p1, r0, r1, segments=32):
    d = p1 - p0
    m = Matrix.Translation((p0 + p1) / 200) @ d.to_track_quat('Z', 'Y').to_matrix().to_4x4()
    return bmesh.ops.create_cone(bb, cap_ends=True, segments=segments, radius1=r0 / 100, radius2=r1 / 100,
                                 depth=d.length / 100, matrix=m)['verts']


shroud = rod(Vector((.2, 0, 9.1)), Vector((13.2, 0, 9.1)), .95, .95)
rim = [e for e in {e for v in shroud for e in v.link_edges} if all(abs(v.co.x * 100 - .2) < 1e-3 for v in e.verts)]
bmesh.ops.bevel(bb, geom=rim, offset=.0018, segments=3, affect='EDGES', profile=.5)
rod(AXIS, KNOB, .55, .42)
bmesh.ops.create_uvsphere(bb, u_segments=32, v_segments=16, radius=KNOB_R / 100, matrix=Matrix.Translation(KNOB / 100))
layer = bb.loops.layers.uv.new(body.data.uv_layers[0].name)
half = (W - 3) / size
co = np.array([v.co for v in bb.verts]); lo, hi = co.min(0), co.max(0)
for f in bb.faces:
    f.smooth = True
    for l in f.loops:
        t = (l.vert.co - Vector(lo)); r = hi - lo
        l[layer].uv = (best[1] + half * (2 * t.x / r[0] - 1), best[2] + half * (2 * (t.y + t.z) / (r[1] + r[2]) - 1))
bb.to_mesh(bolt.data); bb.free()
bolt.data.materials.append(mat)

for o in (body, mag, bolt):
    o.data.name = o.name
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(50))
    q = points(o.data) * 100
    print('CRAG_HD', o.name, 'tris', sum(len(f.vertices) - 2 for f in o.data.polygons), 'ue_box',
          [round(float(v), 2) for v in (q[:, 0].min(), -q[:, 1].max(), q[:, 2].min(), q[:, 0].max(), -q[:, 1].min(), q[:, 2].max())])
print('CRAG_HD scale', s, 'source tris', source_tris)

for i in [i for i in bpy.data.images if not i.name.startswith('T_Crag')]: bpy.data.images.remove(i)
for m in [m for m in bpy.data.materials if m != mat]: bpy.data.materials.remove(m)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(BLEND, 'Crag.blend'), compress=True)

for objs, name in (((body, mag, bolt), 'SM_Crag'), ((body,), 'SM_Crag_Fixed'), ((mag,), 'SM_Crag_Piece'), ((bolt,), 'SM_Crag_Bolt')):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'), use_selection=True, axis_forward='-Y', axis_up='Z',
                             bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False, path_mode='STRIP')
print('CRAG_HD done')
