"""Forcado · hipercarro do Shadyport (referência: superdesportivo V12 de asa ativa, tipo SVJ).

Gera o modelo, exporta um GLB por pintura e renderiza os 50 fotogramas da galeria
(0-47 rotação, 48 perfil, 49 topo) no formato do Estaleiro 07.

    blender -b -P forcado.py -- <pasta da preview> <pasta temporária> [pintura]

Escala real: 4,94 m de comprimento, 2,10 m de largura, 1,14 m de altura, 2,70 m entre eixos.
Eixos do Blender: +Y frente, +X direita, +Z cima. Nós das rodas e portas sem rotação nem escala,
com os nomes da frota (Roda_DE, Roda_DD, Roda_TE, Roda_TD).
"""
import bpy, bmesh, math, os, sys
import numpy as np
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
PREVIEW = argv[0] if argv else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEMP = argv[1] if len(argv) > 1 else os.path.join(PREVIEW, '_tmp')
ONLY = argv[2] if len(argv) > 2 else None
RES = (1760, 880)
FRAMES = [int(f) for f in os.environ.get('FORCADO_FRAMES', '').split(',') if f]

# ---------------------------------------------------------------- perfil lateral
#        y      zb    zs    zr    w     wg
KEYS = [(-2.47, 0.25, 0.80, 0.86, 0.93, 0.72),
        (-2.30, 0.19, 0.86, 0.95, 1.00, 0.74),
        (-1.90, 0.14, 0.89, 0.99, 1.04, 0.64),
        (-1.28, 0.14, 0.90, 1.03, 1.05, 0.60),
        (-0.85, 0.13, 0.80, 1.09, 1.02, 0.58),
        (-0.40, 0.13, 0.74, 1.13, 0.97, 0.60),
        ( 0.10, 0.13, 0.72, 1.12, 0.95, 0.62),
        ( 0.55, 0.13, 0.73, 0.97, 0.97, 0.66),
        ( 0.93, 0.13, 0.75, 0.80, 1.00, 0.74),
        ( 1.42, 0.14, 0.86, 0.80, 1.00, 0.70),
        ( 1.95, 0.15, 0.76, 0.70, 0.96, 0.66),
        ( 2.30, 0.16, 0.54, 0.50, 0.88, 0.60),
        ( 2.47, 0.18, 0.45, 0.45, 0.80, 0.55)]
K = np.array(KEYS)
_dense_y = np.linspace(K[0, 0], K[-1, 0], 400)
_dense = []
for c in range(1, 6):
    v = np.interp(_dense_y, K[:, 0], K[:, c])
    pad = 14
    vp = np.concatenate([np.full(pad, v[0]), v, np.full(pad, v[-1])])
    ker = np.hanning(2 * pad + 1); ker /= ker.sum()
    _dense.append(np.convolve(vp, ker, mode='same')[pad:-pad])


def station(y):
    return [float(np.interp(y, _dense_y, d)) for d in _dense]  # zb zs zr w wg


def half_profile(y):
    zb, zs, zr, w, wg = station(y)
    shoulder = w * 0.95
    return [(0.0, zb), (w * 0.86, zb), (w * 0.97, zb + 0.07), (w, zb + 0.25 * (zs - zb)),
            (w, zs - 0.10), (shoulder, zs),
            (shoulder + (wg - shoulder) * 0.62, zs + (zr - zs) * 0.62),
            (wg, zr - 0.025), (wg * 0.5, zr), (0.0, zr + 0.004)]


def top_z(y, x):
    p = half_profile(y)[5:]
    x = abs(x)
    for a, b in zip(p, p[1:]):
        if b[0] <= x <= a[0]:
            t = (x - b[0]) / max(a[0] - b[0], 1e-6)
            return b[1] + (a[1] - b[1]) * t
    return p[0][1]


def side_x(y, z):
    p = half_profile(y)[1:6]
    for a, b in zip(p, p[1:]):
        lo, hi = sorted((a[1], b[1]))
        if lo <= z <= hi:
            t = (z - a[1]) / max(b[1] - a[1], 1e-6)
            return a[0] + (b[0] - a[0]) * t
    return p[-1][0]


# ---------------------------------------------------------------- materiais
def material(name, color, rough=0.5, metal=0.0, emit=None, strength=6.0):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*color, 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    if emit:
        b.inputs['Emission Color'].default_value = (*emit, 1)
        b.inputs['Emission Strength'].default_value = strength
    return m


def srgb(h):
    h = h.lstrip('#')
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in c)


M = {}
M['paint'] = material('Pintura', srgb('E8641C'), 0.32, 0.25)
M['accent'] = material('Acento', srgb('101214'), 0.35, 0.1)
M['glass'] = material('Vidro fumado', srgb('0E141A'), 0.06, 0.35)
M['carbon'] = material('Carbono', srgb('17191B'), 0.38, 0.2)
M['black'] = material('Grelha', srgb('0A0B0C'), 0.7, 0.0)
M['tire'] = material('Pneu', srgb('121212'), 0.88, 0.0)
M['rim'] = material('Jante', srgb('2A2D31'), 0.3, 0.8)
M['barrel'] = material('Cubo', srgb('16181A'), 0.5, 0.4)
M['disc'] = material('Disco', srgb('6E7175'), 0.35, 0.9)
M['caliper'] = material('Pinça', srgb('E0B31A'), 0.4, 0.1)
M['head'] = material('Farol', srgb('FFFFFF'), 0.2, 0.0, emit=srgb('E9F4FF'), strength=4)
M['tail'] = material('Farolim', srgb('7A0A08'), 0.3, 0.0, emit=srgb('FF2A12'), strength=5)
M['blue'] = material('Pirilampo azul', srgb('1B49FF'), 0.3, 0.0, emit=srgb('2E6BFF'), strength=8)
M['red'] = material('Pirilampo vermelho', srgb('FF1A1A'), 0.3, 0.0, emit=srgb('FF2020'), strength=8)
M['exhaust'] = material('Escape', srgb('3B3631'), 0.3, 1.0)
for m in M.values():
    m.use_backface_culling = False

PAINTS = {
    'arena':    dict(paint=('E8641C', 0.30, 0.30), accent=('121416', 0.35, 0.1), rim='26292D', caliper='E0B31A'),
    'barro':    dict(paint=('B98A6A', 0.78, 0.00), accent=('3A3430', 0.70, 0.0), rim='4A433D', caliper='C9B9A0'),
    'cobalto':  dict(paint=('12305A', 0.28, 0.55), accent=('0C1726', 0.30, 0.3), rim='0C1726', caliper='4AD8E8'),
    'lima':     dict(paint=('9BD43A', 0.30, 0.25), accent=('101214', 0.35, 0.1), rim='1A1C1F', caliper='101214'),
    'patrulha': dict(paint=('F2F2EE', 0.34, 0.10), accent=('0C1726', 0.34, 0.2), rim='0C1726', caliper='FF6B3D'),
}


def set_paint(key):
    p = PAINTS[key]
    for slot, (hexc, rough, metal) in (('paint', p['paint']), ('accent', p['accent'])):
        b = M[slot].node_tree.nodes['Principled BSDF']
        b.inputs['Base Color'].default_value = (*srgb(hexc), 1)
        b.inputs['Roughness'].default_value = rough
        b.inputs['Metallic'].default_value = metal
    M['rim'].node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (*srgb(p['rim']), 1)
    M['caliper'].node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (*srgb(p['caliper']), 1)


# ---------------------------------------------------------------- utilitários de malha
COLL = bpy.data.collections.new('Forcado')
bpy.context.scene.collection.children.link(COLL)


def new_object(name, bm, mats, smooth_angle=None, location=(0, 0, 0)):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me); bm.free()
    for m in mats:
        me.materials.append(m)
    if smooth_angle is not None:
        me.shade_smooth()
        me.set_sharp_from_angle(angle=math.radians(smooth_angle))
    ob = bpy.data.objects.new(name, me)
    ob.location = location
    COLL.objects.link(ob)
    return ob


def box(name, center, size, mat, rot=None, bevel=0.0):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    m = Matrix.Diagonal((*size, 1.0))
    if rot:
        m = Matrix.Rotation(math.radians(rot[0]), 4, 'X') @ Matrix.Rotation(math.radians(rot[1]), 4, 'Y') @ Matrix.Rotation(math.radians(rot[2]), 4, 'Z') @ m
    bmesh.ops.transform(bm, matrix=Matrix.Translation(center) @ m, verts=bm.verts)
    if bevel:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel, segments=2, affect='EDGES')
    return new_object(name, bm, [mat], 30)


def bar(name, a, b, normal, width, depth, mat):
    a, b, n = Vector(a), Vector(b), Vector(normal).normalized()
    d = (b - a)
    side = n.cross(d).normalized() * width / 2
    up = n * depth
    bm = bmesh.new()
    v = [bm.verts.new(p) for p in (a - side, b - side, b + side, a + side, a - side + up, b - side + up, b + side + up, a + side + up)]
    for f in ((0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)):
        bm.faces.new([v[i] for i in f])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return new_object(name, bm, [mat], 30)


def patch(name, fn, corners, mat, n=10, thick=0.012):
    """Superfície bilinear projetada na carroçaria. fn(u, v) devolve um ponto e a normal."""
    bm = bmesh.new()
    grid = []
    for i in range(n + 1):
        row = []
        for j in range(n + 1):
            u, v = i / n, j / n
            a = [Vector(c) for c in corners]
            q = (a[0] * (1 - u) + a[1] * u) * (1 - v) + (a[3] * (1 - u) + a[2] * u) * v
            p, nrm = fn(q)
            row.append((bm.verts.new(p), bm.verts.new(p - nrm * thick)))
        grid.append(row)
    for i in range(n):
        for j in range(n):
            bm.faces.new([grid[i][j][0], grid[i + 1][j][0], grid[i + 1][j + 1][0], grid[i][j + 1][0]])
            bm.faces.new([grid[i][j + 1][1], grid[i + 1][j + 1][1], grid[i + 1][j][1], grid[i][j][1]])
    for k in range(n):
        for (s, t) in (((0, k), (0, k + 1)), ((n, k + 1), (n, k)), ((k + 1, 0), (k, 0)), ((k, n), (k + 1, n))):
            a, b = grid[s[0]][s[1]], grid[t[0]][t[1]]
            bm.faces.new([a[0], b[0], b[1], a[1]])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return new_object(name, bm, [mat], 40)


def on_top(lift=0.006):
    def fn(q):
        x, y = q[0], q[1]
        z = top_z(y, x)
        e = 0.01
        dzdx = (top_z(y, x + e) - top_z(y, x - e)) / (2 * e)
        dzdy = (top_z(y + e, x) - top_z(y - e, x)) / (2 * e)
        nrm = Vector((-dzdx, -dzdy, 1)).normalized()
        return Vector((x, y, z)) + nrm * lift, nrm
    return fn


def on_side(sign, lift=0.006):
    def fn(q):
        y, z = q[0], q[1]
        x = side_x(y, z)
        e = 0.01
        dxdy = (side_x(y + e, z) - side_x(y - e, z)) / (2 * e)
        dxdz = (side_x(y, z + e) - side_x(y, z - e)) / (2 * e)
        nrm = Vector((sign, -dxdy * sign, -dxdz * sign)).normalized()
        return Vector((x * sign, y, z)) + nrm * lift, nrm
    return fn


def on_cap(y0, normal_y, lift=0.004):
    def fn(q):
        nrm = Vector((0, normal_y, 0))
        return Vector((q[0], y0, q[1])) + nrm * lift, nrm
    return fn


# ---------------------------------------------------------------- carroçaria
def build_body():
    ys = np.linspace(K[0, 0], K[-1, 0], 110)
    bm = bmesh.new()
    rings, segs = [], []
    for y in ys:
        hp = half_profile(y)
        pts = [(x, z) for x, z in hp] + [(-x, z) for x, z in reversed(hp[1:-1])]
        rings.append([bm.verts.new((x, y, z)) for x, z in pts])
    n = len(rings[0])
    WIN_SIDE, WIN_FRONT = (-0.80, 0.90), (0.14, 0.90)
    for i in range(len(rings) - 1):
        yc = (ys[i] + ys[i + 1]) / 2
        for k in range(n):
            f = bm.faces.new([rings[i][k], rings[i][(k + 1) % n], rings[i + 1][(k + 1) % n], rings[i + 1][k]])
            seg = k if k < 9 else 17 - k  # segmento do meio perfil (0-8)
            mat = 0
            if seg in (5, 6) and WIN_SIDE[0] < yc < WIN_SIDE[1]:
                mat = 1
            if seg in (7, 8) and WIN_FRONT[0] < yc < WIN_FRONT[1]:
                mat = 1
            if seg in (0, 1):
                mat = 3
            f.material_index = mat
    rear = bm.faces.new(list(reversed(rings[0]))); rear.material_index = 3
    front = bm.faces.new(rings[-1]); front.material_index = 0
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    body = new_object('Carrocaria', bm, [M['paint'], M['glass'], M['carbon'], M['black']], 38)

    # cavas das rodas
    cutters = []
    for (y, r) in ((1.42, 0.345), (-1.28, 0.36)):
        for s in (1, -1):
            bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=r + 0.03, depth=0.70,
                                                location=(s * 1.0, y, r), rotation=(0, math.pi / 2, 0))
            c = bpy.context.active_object
            c.data.materials.append(M['black'])
            cutters.append(c)
    for c in cutters:
        mod = body.modifiers.new('cava', 'BOOLEAN')
        mod.operation = 'DIFFERENCE'; mod.object = c; mod.solver = 'EXACT'
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(body.evaluated_get(dg))
    body.modifiers.clear()
    old = body.data; body.data = me; bpy.data.meshes.remove(old)
    me.shade_smooth(); me.set_sharp_from_angle(angle=math.radians(38))
    for c in cutters:
        bpy.data.objects.remove(c, do_unlink=True)
    return body


# ---------------------------------------------------------------- rodas
def wheel(name, center, r, width, side):
    parts = []
    def cyl(rad, depth, x, mat, verts=48):
        bm = bmesh.new()
        bmesh.ops.create_cone(bm, cap_ends=True, segments=verts, radius1=rad, radius2=rad, depth=depth)
        bmesh.ops.transform(bm, matrix=Matrix.Translation((x, 0, 0)) @ Matrix.Rotation(math.pi / 2, 4, 'Y'), verts=bm.verts)
        return bm, mat
    # pneu com flancos arredondados
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=56, radius1=r, radius2=r, depth=width)
    bmesh.ops.bevel(bm, geom=[e for e in bm.edges if len(e.link_faces) == 2 and abs(e.link_faces[0].normal.z) > 0.9 or (len(e.link_faces) == 2 and abs(e.link_faces[1].normal.z) > 0.9)],
                    offset=0.055, segments=4, affect='EDGES')
    bmesh.ops.transform(bm, matrix=Matrix.Rotation(math.pi / 2, 4, 'Y'), verts=bm.verts)
    parts.append((bm, M['tire']))
    o = width / 2
    parts.append(cyl(r * 0.74, 0.01, o - 0.004, M['barrel']))
    parts.append(cyl(r * 0.56, 0.03, o - 0.03, M['disc']))
    parts.append(cyl(r * 0.16, 0.06, o, M['rim'], 10))
    # pinça
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
    bmesh.ops.transform(bm, matrix=Matrix.Translation((o - 0.01, -r * 0.33, r * 0.32)) @ Matrix.Diagonal((0.05, r * 0.32, r * 0.22, 1)), verts=bm.verts)
    parts.append((bm, M['caliper']))
    # raios em Y (cinco pares)
    for k in range(5):
        for d in (-7, 7):
            a = math.radians(k * 72 + d)
            bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
            mtx = (Matrix.Translation((o + 0.012, 0, 0)) @ Matrix.Rotation(a, 4, 'X') @
                   Matrix.Translation((0, 0, r * 0.45)) @ Matrix.Diagonal((0.03, 0.028, r * 0.58, 1)))
            bmesh.ops.transform(bm, matrix=mtx, verts=bm.verts)
            parts.append((bm, M['rim']))
    # aro
    bm = bmesh.new()
    bmesh.ops.create_circle(bm, cap_ends=False, segments=56, radius=r * 0.745)
    ring = bm.verts[:]
    res = bmesh.ops.extrude_edge_only(bm, edges=bm.edges[:])
    bmesh.ops.scale(bm, vec=(0.92, 0.92, 1), verts=[v for v in res['geom'] if isinstance(v, bmesh.types.BMVert)])
    bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=0.02)
    bmesh.ops.transform(bm, matrix=Matrix.Translation((o + 0.01, 0, 0)) @ Matrix.Rotation(math.pi / 2, 4, 'Y'), verts=bm.verts)
    parts.append((bm, M['rim']))

    out = bmesh.new()
    mats = []
    for bm, mat in parts:
        if mat not in mats:
            mats.append(mat)
        idx = mats.index(mat)
        me = bpy.data.meshes.new('tmp'); bm.to_mesh(me); bm.free()
        for p in me.polygons:
            p.material_index = idx
        out.from_mesh(me)
        bpy.data.meshes.remove(me)
    if side < 0:
        bmesh.ops.scale(out, vec=(-1, 1, 1), verts=out.verts)
        bmesh.ops.reverse_faces(out, faces=out.faces)
    return new_object(name, out, mats, 35, location=center)


# ---------------------------------------------------------------- detalhes
def build_details():
    obs = []
    for s, tag in ((1, 'D'), (-1, 'E')):
        # faróis em Y
        obs.append(patch('Farol_' + tag, on_top(0.004), [(s * 0.42, 2.39), (s * 0.80, 2.23), (s * 0.85, 2.06), (s * 0.50, 2.27)], M['glass'], 8))
        for a, b in (((0.48, 2.34), (0.78, 2.21)), ((0.64, 2.27), (0.80, 2.15)), ((0.64, 2.27), (0.72, 2.12))):
            pa = Vector((s * a[0], a[1], top_z(a[1], a[0]) + 0.012)); pb = Vector((s * b[0], b[1], top_z(b[1], b[0]) + 0.012))
            obs.append(bar('Farol_Y_' + tag, pa, pb, (0, 0.35, 1), 0.014, 0.004, M['head']))
        # entradas laterais grandes atrás das portas
        obs.append(patch('Entrada_' + tag, on_side(s, 0.004), [(-0.22, 0.30), (-0.80, 0.32), (-0.84, 0.69), (-0.48, 0.67)], M['black'], 8))
        obs.append(patch('Tomada_' + tag, on_top(0.004), [(s * 0.80, -0.95), (s * 0.97, -1.05), (s * 0.97, -1.50), (s * 0.78, -1.40)], M['black'], 8))
        # embaladeiras em carbono
        obs.append(box('Embaladeira_' + tag, (s * 0.985, 0.07, 0.17), (0.06, 1.85, 0.08), M['carbon'], bevel=0.01))
        # entradas frontais laterais
        obs.append(patch('Grelha_frente_' + tag, on_cap(2.47, 1), [(s * 0.50, 0.20), (s * 0.76, 0.22), (s * 0.78, 0.40), (s * 0.58, 0.36)], M['black'], 4))
        # retrovisores
        foot = Vector((s * 0.90, 0.68, 0.80)); head = Vector((s * 1.06, 0.58, 0.88))
        obs.append(bar('Haste_' + tag, foot, head, (0, 0, 1), 0.04, 0.025, M['accent']))
        bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=10, radius=1, location=head + Vector((s * 0.05, -0.02, 0.02)))
        mo = bpy.context.active_object; mo.scale = (0.11, 0.07, 0.05)
        bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
        mo.name = 'Retrovisor_' + tag; mo.data.materials.append(M['accent']); mo.data.shade_smooth()
        obs.append(mo)
        # farolins em Y na traseira
        for a, b in (((0.52, 0.74), (0.76, 0.74)), ((0.76, 0.74), (0.88, 0.82)), ((0.76, 0.74), (0.86, 0.64))):
            pa = Vector((s * a[0], -2.478, a[1])); pb = Vector((s * b[0], -2.478, b[1]))
            obs.append(bar('Farolim_' + tag, pa, pb, (0, -1, 0), 0.028, 0.014, M['tail']))
        # pilares da asa
        obs.append(box('Pilar_asa_' + tag, (s * 0.30, -2.26, 1.08), (0.035, 0.16, 0.26), M['carbon'], rot=(12, 0, 0)))
        obs.append(box('Placa_asa_' + tag, (s * 0.96, -2.27, 1.15), (0.02, 0.36, 0.20), M['carbon'], bevel=0.006))
    # frente e traseira
    obs.append(patch('Grelha_central', on_cap(2.47, 1), [(-0.44, 0.19), (0.44, 0.19), (0.38, 0.33), (-0.38, 0.33)], M['black'], 4))
    obs.append(box('Lamina_frente', (0, 2.40, 0.12), (1.80, 0.36, 0.035), M['carbon'], bevel=0.008))
    obs.append(patch('Grelha_traseira', on_cap(-2.47, -1), [(-0.84, 0.30), (0.84, 0.30), (0.84, 0.60), (-0.84, 0.60)], M['black'], 4))
    obs.append(box('Asa', (0, -2.27, 1.235), (1.90, 0.34, 0.045), M['accent'], rot=(-7, 0, 0), bevel=0.012))
    for i, x in enumerate((-0.6, -0.36, -0.12, 0.12, 0.36, 0.6)):
        obs.append(box('Difusor_%d' % i, (x, -2.36, 0.20), (0.02, 0.42, 0.18), M['carbon']))
    obs.append(box('Difusor_base', (0, -2.30, 0.13), (1.6, 0.5, 0.025), M['carbon']))
    for s in (1, -1):
        bpy.ops.mesh.primitive_cylinder_add(vertices=6, radius=0.075, depth=0.22, location=(s * 0.11, -2.47, 0.66), rotation=(math.pi / 2, 0, 0))
        ex = bpy.context.active_object; bpy.ops.object.transform_apply(location=False, rotation=True, scale=False)
        ex.name = 'Escape_' + ('D' if s > 0 else 'E'); ex.data.materials.append(M['exhaust'])
        obs.append(ex)
    # tampa do motor em carbono com lâminas
    obs.append(patch('Tampa_motor', on_top(0.004), [(-0.34, -1.02), (0.34, -1.02), (0.30, -2.05), (-0.30, -2.05)], M['carbon'], 10))
    for i in range(7):
        y = -1.15 - i * 0.13
        for s in (1, -1):
            x0, x1 = 0.06 * s, 0.28 * s
            pa = Vector((x0, y, top_z(y, x0) + 0.01)); pb = Vector((x1, y, top_z(y, x1) + 0.01))
            obs.append(bar('Lamina_motor', pa, pb, (0, 0.3, 1), 0.035, 0.012, M['black']))
    # tejadilho com quilha
    obs.append(patch('Quilha', on_top(0.003), [(-0.10, 0.10), (0.10, 0.10), (0.10, -0.95), (-0.10, -0.95)], M['accent'], 6))
    # interior visível pelas aberturas: bancos baixos
    for s in (1, -1):
        obs.append(box('Banco', (s * 0.36, -0.42, 0.52), (0.42, 0.5, 0.42), M['black'], rot=(-18, 0, 0), bevel=0.04))
    return obs


def build_lightbar():
    obs = [box('Barra_luzes', (0, -0.30, 1.165), (0.92, 0.16, 0.05), M['black'], bevel=0.01)]
    obs.append(box('Pirilampo_E', (-0.24, -0.30, 1.19), (0.40, 0.12, 0.04), M['blue'], bevel=0.008))
    obs.append(box('Pirilampo_D', (0.24, -0.30, 1.19), (0.40, 0.12, 0.04), M['red'], bevel=0.008))
    return obs


# ---------------------------------------------------------------- cena, luz e câmara
def setup_scene():
    sc = bpy.context.scene
    for eng in ('BLENDER_EEVEE_NEXT', 'BLENDER_EEVEE'):
        try:
            sc.render.engine = eng; break
        except TypeError:
            pass
    sc.render.resolution_x, sc.render.resolution_y = RES
    sc.render.film_transparent = True
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGBA'
    try:
        sc.eevee.taa_render_samples = 48
        sc.eevee.use_shadows = True
    except AttributeError:
        pass
    sc.view_settings.view_transform = 'AgX'
    try:
        sc.view_settings.look = 'AgX - Punchy'
    except TypeError:
        pass
    w = bpy.data.worlds.new('Estudio'); sc.world = w; w.use_nodes = True
    bg = w.node_tree.nodes['Background']
    # céu de estúdio: claro em cima, escuro em baixo, para reflexos da pintura
    tex = w.node_tree.nodes.new('ShaderNodeTexGradient')
    tc = w.node_tree.nodes.new('ShaderNodeTexCoord')
    mp = w.node_tree.nodes.new('ShaderNodeMapping'); mp.inputs['Rotation'].default_value = (0, -math.pi / 2, 0)
    ramp = w.node_tree.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].color = (0.05, 0.055, 0.06, 1)
    ramp.color_ramp.elements[1].color = (0.95, 0.96, 0.97, 1)
    ramp.color_ramp.elements[0].position = 0.45
    ramp.color_ramp.elements[1].position = 0.62
    L = w.node_tree.links
    L.new(tc.outputs['Generated'], mp.inputs['Vector']); L.new(mp.outputs['Vector'], tex.inputs['Vector'])
    L.new(tex.outputs['Fac'], ramp.inputs['Fac']); L.new(ramp.outputs['Color'], bg.inputs['Color'])
    bg.inputs['Strength'].default_value = 0.9

    def light(name, loc, energy, size, rot):
        d = bpy.data.lights.new(name, 'AREA'); d.energy = energy; d.size = size
        o = bpy.data.objects.new(name, d); o.location = loc; o.rotation_euler = rot
        sc.collection.objects.link(o)
        return o
    light('Chave', (-4.5, 4.5, 6.0), 2600, 5, (math.radians(-40), math.radians(-35), math.radians(-45)))
    light('Enchimento', (6.0, -2.0, 3.0), 900, 6, (math.radians(60), math.radians(55), math.radians(-10)))
    light('Tecto', (0, 0, 7.0), 900, 8, (0, 0, 0))
    light('Recorte', (0, -7.0, 2.5), 700, 5, (math.radians(-70), 0, 0))
    cam = bpy.data.objects.new('Camara', bpy.data.cameras.new('Camara'))
    sc.collection.objects.link(cam); sc.camera = cam
    return cam


def aim(cam, loc, target, lens=50, roll=None):
    cam.data.type = 'PERSP'; cam.data.lens = lens
    cam.location = loc
    d = Vector(target) - Vector(loc)
    cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()


def render_frames(cam, outdir):
    os.makedirs(outdir, exist_ok=True)
    sc = bpy.context.scene
    target = (0, 0, 0.52)
    for f in (FRAMES or range(50)):
        if f >= 48:
            continue
        phi = math.radians(42 - (f - 3) * 7.5)
        D, el = 10.2, math.radians(15)
        aim(cam, (D * math.cos(el) * math.cos(phi), D * math.cos(el) * math.sin(phi), 0.52 + D * math.sin(el)), target)
        sc.render.filepath = os.path.join(outdir, '%d.png' % f)
        bpy.ops.render.render(write_still=True)
    aim(cam, (11.0, 0, 0.60), (0, 0, 0.60), 50)
    if not FRAMES or 48 in FRAMES:
        sc.render.filepath = os.path.join(outdir, '48.png'); bpy.ops.render.render(write_still=True)
    if FRAMES and 49 not in FRAMES:
        return
    cam.data.type = 'ORTHO'; cam.data.ortho_scale = 6.4
    cam.location = (0, 0, 12); cam.rotation_euler = (0, 0, math.pi / 2)
    sc.render.filepath = os.path.join(outdir, '49.png'); bpy.ops.render.render(write_still=True)


def export_glb(objs, path):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=path, export_format='GLB', use_selection=True,
                              export_apply=True, export_yup=True)


# ---------------------------------------------------------------- principal
def main():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    cam = setup_scene()
    body = build_body()
    wheels = [wheel('Roda_DD', (0.845, 1.42, 0.345), 0.345, 0.27, 1), wheel('Roda_DE', (-0.845, 1.42, 0.345), 0.345, 0.27, -1),
              wheel('Roda_TD', (0.85, -1.28, 0.36), 0.36, 0.34, 1), wheel('Roda_TE', (-0.85, -1.28, 0.36), 0.36, 0.34, -1)]
    details = build_details()
    lightbar = build_lightbar()
    base = [body] + wheels + details
    os.makedirs(os.path.join(PREVIEW, 'modelos'), exist_ok=True)
    for key in PAINTS:
        if ONLY and key != ONLY:
            continue
        set_paint(key)
        police = key == 'patrulha'
        for o in lightbar:
            o.hide_render = not police
        export_glb(base + (lightbar if police else []), os.path.join(PREVIEW, 'modelos', 'Forcado-%s.glb' % key.capitalize()))
        render_frames(cam, os.path.join(TEMP, key))
    if not ONLY:
        for o in lightbar:
            o.hide_render = False
        set_paint('arena')
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(PREVIEW, 'modelos', 'Forcado.blend'), compress=True)


main()
