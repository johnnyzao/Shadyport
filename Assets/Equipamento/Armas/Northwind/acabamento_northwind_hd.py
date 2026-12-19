"""Northwind · acabamento e exportação da malha HD original do Tripo (sem retopologia), para entrar no Unreal com Nanite.

Uso (Blender 4.5, a partir da raiz do Shadyport):
    blender -b --factory-startup -P Assets/Equipamento/Armas/Northwind/acabamento_northwind_hd.py -- <original descodificado.glb>

O Northwind_Tripo_Original.glb usa EXT_meshopt_compression, que o Blender não lê: descodifica antes com
`npx -y @gltf-transform/cli@4 copy Northwind_Tripo_Original.glb <saída>.glb`.

Muda a escala, a orientação e o pivot (no eixo do punho, o mesmo da versão leve), recolhe a coronha e separa o
carregador pelo rebordo do fundo do punho. A coronha aberta entrava 10 a 20 cm no ombro ao apontar: fica só a chapa,
encostada à caixa, como numa SMG de coronha telescópica fechada. O resto da malha, as UV e as texturas ficam como vêm do Tripo. Escreve:
- HD/Northwind.blend: SM_Northwind_Body e SM_Northwind_Mag, cano em +X, Z para cima, em metros;
- Unreal_HD/: SM_Northwind.fbx (arma inteira), SM_Northwind_Fixed.fbx (corpo), SM_Northwind_Piece.fbx (carregador)
  e T_Northwind_HD_BaseColor, T_Northwind_HD_Normal (OpenGL) e T_Northwind_HD_RM (G = roughness, B = metálico).
"""
import bpy, bmesh, math, os, sys
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(sys.argv[sys.argv.index('--') + 1])
BLEND, OUT = os.path.join(HERE, 'HD'), os.path.join(HERE, 'Unreal_HD')
for d in (BLEND, OUT): os.makedirs(d, exist_ok=True)

SCALE = .76                            # o Tripo normaliza a 1 m; 76 cm do silenciador ao talão da coronha
OFFSET = Vector((.02484, 0., .00185))  # centro da caixa até ao pivot, o ponto da palma no punho (m)
CUT_AT, CUT_SLOPE = Vector((.01, 0., -.0667)), 0.   # corte logo abaixo do rebordo do punho, que é horizontal
MAG_X = (-.035, .06)                    # zona do carregador (m); o resto da malha não é cortado
STOCK = (-.326, -.158, -.155)          # frente da chapa, corte do tubo e onde a chapa encosta à caixa (m)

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


normal = Vector((-CUT_SLOPE, 0., 1.)).normalized()
above = lambda co: (co - CUT_AT).dot(normal)
bm = bmesh.new(); bm.from_mesh(body.data)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-7)   # só as costuras de UV; as UV são por canto


def cut(bm, x):
    """Corta num plano vertical x e devolve as arestas do corte."""
    near = [f for f in bm.faces if any(abs(v.co.x - x) < .006 for v in f.verts)]
    geom = near + list({e for f in near for e in f.edges}) + list({v for f in near for v in f.verts})
    bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-8, plane_co=(x, 0, 0), plane_no=(1, 0, 0))


def cap(bm, x, front):
    """Tapa o corte em x com a cor de um ponto do contorno."""
    edge = [e for e in bm.edges if e.is_boundary and all(abs(v.co.x - x) < 1e-5 for v in e.verts)]
    caps = [g for g in bmesh.ops.triangle_fill(bm, use_beauty=True, edges=edge)['geom'] if isinstance(g, bmesh.types.BMFace)]
    uv, new = bm.loops.layers.uv.active, set(caps)
    rims = [k[uv].uv.copy() for e in edge for k in e.verts[0].link_loops if k.face not in new]
    for f in caps:
        f.normal_update()
        if (f.normal.x > 0) != front: f.normal_flip()
        f.smooth = False
        for loop in f.loops: loop[uv].uv = rims[len(rims) // 2]
    return len(caps)


# Coronha recolhida: saem o braço e o esqueleto, fica a chapa.
for x in STOCK[:2]: cut(bm, x)
bmesh.ops.delete(bm, geom=[f for f in bm.faces if STOCK[0] < f.calc_center_median().x < STOCK[1]], context='FACES')
print('NORTHWIND_HD stock caps', cap(bm, STOCK[0], True), cap(bm, STOCK[1], False), 'open', sum(e.is_boundary for e in bm.edges))
bmesh.ops.translate(bm, vec=(STOCK[2] - STOCK[0], 0, 0), verts=[v for v in bm.verts if v.co.x < STOCK[0] + 1e-5])
near = [f for f in bm.faces if any(MAG_X[0] < v.co.x < MAG_X[1] and abs(above(v.co)) < .004 for v in f.verts)]
geom = near + list({e for f in near for e in f.edges}) + list({v for f in near for v in f.verts})
bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-8, plane_co=CUT_AT, plane_no=normal)


# Carregador: a maior ilha abaixo do plano dentro da sua zona (o guarda-mato fica no corpo).
def below(f):
    c = f.calc_center_median()
    return MAG_X[0] < c.x < MAG_X[1] and above(c) < 0


bm.faces.index_update()
pending, mag_faces = {f for f in bm.faces if below(f)}, []
while pending:
    stack, island = [pending.pop()], []
    while stack:
        f = stack.pop(); island.append(f)
        for e in f.edges:
            for g in e.link_faces:
                if g in pending: pending.discard(g); stack.append(g)
    if len(island) > len(mag_faces): mag_faces = island
mag_ids = {f.index for f in mag_faces}
layer = bm.faces.layers.int.new('mag')
for f in bm.faces: f[layer] = f.index in mag_ids


def part(keep):
    b = bm.copy()
    tag = b.faces.layers.int['mag']
    bmesh.ops.delete(b, geom=[f for f in b.faces if f[tag] != keep], context='FACES')
    edge = [e for e in b.edges if e.is_boundary and all(abs(above(v.co)) < 1e-5 and MAG_X[0] < v.co.x < MAG_X[1] for v in e.verts)]
    caps = [g for g in bmesh.ops.triangle_fill(b, use_beauty=True, edges=edge)['geom'] if isinstance(g, bmesh.types.BMFace)]
    for f in caps:   # a tampa aponta para fora: para cima no carregador, para baixo no poço
        f.normal_update()
        if (f.normal.dot(normal) > 0) != bool(keep): f.normal_flip()
        f.smooth = False
    # A tampa leva toda a mesma UV, a de um ponto do contorno: fica com o preto liso do polímero.
    uv, new = b.loops.layers.uv.active, set(caps)
    rims = [k[uv].uv.copy() for e in edge for k in e.verts[0].link_loops if k.face not in new]
    tint = rims[len(rims) // 2]
    for f in caps:
        for loop in f.loops: loop[uv].uv = tint
    open_edges = sum(e.is_boundary for e in b.edges)
    b.faces.layers.int.remove(tag)
    return b, len(caps), open_edges


a, capa, opena = part(0)
b, capb, openb = part(1)
mag = bpy.data.objects.new('SM_Northwind_Mag', body.data.copy())
bpy.context.scene.collection.objects.link(mag)
a.to_mesh(body.data); b.to_mesh(mag.data)
for x in (a, b, bm): x.free()
body.name = 'SM_Northwind_Body'
for o in (body, mag):
    o.data.name = o.name
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth_by_angle(angle=math.radians(50))
    q = points(o.data) * 100 * np.array([1, -1, 1])   # Y do Unreal = -Y do Blender
    print('NORTHWIND_HD', o.name, 'tris', sum(len(f.vertices) - 2 for f in o.data.polygons), 'ue_box',
          q.min(0).round(2).tolist(), q.max(0).round(2).tolist())
print('NORTHWIND_HD caps', capa, capb, 'open edges', opena, openb)
full = np.vstack([points(body.data), points(mag.data)]) * 100
for x in (12, 14, 16, 18, 20, 22):   # secções do guarda-mão, para a mão de apoio
    s = full[(np.abs(full[:, 0] - x) < .3) & (full[:, 2] < 12)]
    print('NORTHWIND_HD section', x, 'z', s[:, 2].min().round(2), 'half width', np.abs(s[:, 1]).max().round(2))
for z in (-6.2, -6.4, -6.5, -6.6, -6.7, -6.8, -7., -7.4):   # rebordo do punho e topo do carregador
    s = full[(np.abs(full[:, 2] - z) < .05) & (np.abs(full[:, 0]) < 7)]
    print('NORTHWIND_HD lip', z, 'x', s[:, 0].min().round(2), s[:, 0].max().round(2), 'half width', np.abs(s[:, 1]).max().round(2))
tip = full[full[:, 0] > 39]
print('NORTHWIND_HD bore z', float(tip[:, 2].min() + tip[:, 2].max()) / 2)

mat = body.data.materials[0]; mat.name = 'M_Northwind'
bsdf = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')


def source(socket):
    node = socket.links[0].from_node
    while node.type != 'TEX_IMAGE': node = next(i for i in node.inputs if i.links).links[0].from_node
    return node.image


for key, sock in (('BaseColor', 'Base Color'), ('Normal', 'Normal'), ('RM', 'Roughness')):
    img = source(bsdf.inputs[sock])
    img.filepath_raw = os.path.join(OUT, f'T_Northwind_HD_{key}.png'); img.file_format = 'PNG'; img.save()
    px = np.empty(len(img.pixels), np.float32); img.pixels.foreach_get(px); px = px.reshape(-1, 4)
    print('NORTHWIND_HD texture', key, img.size[:], 'p5', np.percentile(px, 5, 0).round(3), 'mean', px.mean(0).round(3), 'p95', np.percentile(px, 95, 0).round(3))
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(BLEND, 'Northwind.blend'), compress=True)

for objs, name in (((body, mag), 'SM_Northwind'), ((body,), 'SM_Northwind_Fixed'), ((mag,), 'SM_Northwind_Piece')):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + '.fbx'), use_selection=True, axis_forward='-Y', axis_up='Z',
                             bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False, path_mode='STRIP')
print('NORTHWIND_HD done')
