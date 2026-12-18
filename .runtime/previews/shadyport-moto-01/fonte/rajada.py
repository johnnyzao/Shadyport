"""Rajada · superdesportiva do Shadyport (referência: superbike de pista de 2017, sem marcas).

Gera o modelo no estilo da frota (como o Forcado), exporta um GLB por pintura e renderiza
os 50 fotogramas da galeria Estaleiro 07 (0-47 rotação, 48 perfil, 49 topo).

    blender -b --factory-startup -P rajada.py -- <pasta da preview> <pasta temporária> [pintura]

Escala real: 2,07 m de comprimento, 1,40 m entre eixos, assento a 0,83 m.
Eixos do Blender: +Y frente, +X direita, +Z cima (no GLB: frente em -Z, Y para cima).
Nós sem rotação nem escala: Direcao (pivô na coluna) > Garfo, Guiador, Roda_D;
Braco_T (pivô do braço) > Roda_T.
"""
import bpy, bmesh, math, os, sys
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
PREVIEW = argv[0] if argv else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEMP = argv[1] if len(argv) > 1 else os.path.join(PREVIEW, '_tmp')
ONLY = argv[2] if len(argv) > 2 else None
RES = (1760, 880)
FRAMES = [int(f) for f in os.environ.get('RAJADA_FRAMES', '').split(',') if f]

# ---------------------------------------------------------------- geometria-base
RAKE = math.radians(24)
AX = Vector((0, -math.sin(RAKE), math.cos(RAKE)))     # eixo da direção, sobe para trás
A_D = Vector((0, 0.70, 0.300))                        # eixo da frente
A_T = Vector((0, -0.70, 0.325))                       # eixo de trás
HEAD = A_D + AX * 0.70                                # coluna de direção
PIVOT = Vector((0, -0.12, 0.42))                      # pivô do braço oscilante
def fork(s): return A_D + AX * s


# ---------------------------------------------------------------- materiais
def srgb(h):
    h = h.lstrip('#')
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in c)


def material(name, color, rough=0.5, metal=0.0, emit=None, strength=6.0):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*srgb(color), 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    if emit:
        b.inputs['Emission Color'].default_value = (*srgb(emit), 1)
        b.inputs['Emission Strength'].default_value = strength
    m.use_backface_culling = False
    return m


M = {}
M['paint'] = material('Pintura', 'F2F3F1', 0.30, 0.1)
M['paint2'] = material('Pintura 2', '2F6FD6', 0.30, 0.1)
M['f1'] = material('Faixa 1', '2F8CE8', 0.30, 0.1)
M['f2'] = material('Faixa 2', 'D42A35', 0.30, 0.1)
M['f3'] = material('Faixa 3', '1C2A6B', 0.30, 0.1)
M['accent'] = material('Acento', '17191B', 0.38, 0.2)
M['carbon'] = material('Carbono', '17191B', 0.36, 0.2)
M['glass'] = material('Vidro fumado', '1A2128', 0.06, 0.35)
M['black'] = material('Grelha', '0A0B0C', 0.7, 0.0)
M['tire'] = material('Pneu', '121212', 0.88, 0.0)
M['rim'] = material('Jante', '1C1E21', 0.32, 0.4)
M['disc'] = material('Disco', '8C9095', 0.35, 0.9)
M['caliper'] = material('Pinça', 'D9A63A', 0.4, 0.5)
M['gold'] = material('Suspensão', 'D7A63A', 0.28, 1.0)
M['fork'] = material('Bainha', '2A2D31', 0.3, 0.8)
M['alu'] = material('Alumínio', 'A3A8AD', 0.35, 1.0)
M['engine'] = material('Motor', '2B2E31', 0.5, 0.6)
M['exhaust'] = material('Titânio', 'B8B0A2', 0.28, 1.0)
M['seat'] = material('Banco', '141516', 0.8, 0.0)
M['grip'] = material('Punho', '101010', 0.85, 0.0)
M['head'] = material('Farol', 'FFFFFF', 0.2, 0.0, emit='E9F4FF', strength=4)
M['tail'] = material('Farolim', '7A0A08', 0.3, 0.0, emit='FF2A12', strength=5)
M['blue'] = material('Pirilampo azul', '1B49FF', 0.3, 0.0, emit='2E6BFF', strength=8)

#            pintura         pintura 2      faixa 1   faixa 2   faixa 3   acento    jante     pinça
PAINTS = {
    'regata':   ('F2F3F1', 0.30, '2F6FD6', '2F8CE8', 'D42A35', '1C2A6B', '17191B', '1C1E21', 'D9A63A'),
    'cobalto':  ('12305A', 0.28, 'F4F6F8', '4AD8E8', 'FFFFFF', 'FF6B3D', '0C1726', '0C1726', '4AD8E8'),
    'carbono':  ('23262A', 0.34, '1B1D20', '23262A', 'B8B0A2', '23262A', '121416', '1A1C1F', 'B8B0A2'),
    'patrulha': ('F2F2EE', 0.34, '0C1726', '0C1726', 'F2F2EE', '3F7FE0', '0C1726', '0C1726', 'FF6B3D'),
    'ribeira':  ('16473B', 0.30, 'EFE8D6', 'EFE8D6', 'D9A441', '16473B', '121416', '1A1C1F', 'D9A441'),
}
NAMES = {'regata': 'Regata', 'cobalto': 'Cobalto', 'carbono': 'Carbono', 'patrulha': 'Patrulha', 'ribeira': 'Ribeira'}


def set_paint(key):
    p = PAINTS[key]
    def put(slot, hexc, rough=None):
        b = M[slot].node_tree.nodes['Principled BSDF']
        b.inputs['Base Color'].default_value = (*srgb(hexc), 1)
        if rough is not None:
            b.inputs['Roughness'].default_value = rough
    put('paint', p[0], p[1]); put('paint2', p[2]); put('f1', p[3]); put('f2', p[4]); put('f3', p[5])
    put('accent', p[6]); put('rim', p[7]); put('caliper', p[8])


# ---------------------------------------------------------------- utilitários
COLL = bpy.data.collections.new('Rajada')
bpy.context.scene.collection.children.link(COLL)


def finish(name, bm, mats, origin=(0, 0, 0), smooth=35):
    o = Vector(origin)
    bmesh.ops.translate(bm, vec=-o, verts=bm.verts)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me); bm.free()
    for m in mats:
        me.materials.append(m)
    me.shade_smooth()
    me.set_sharp_from_angle(angle=math.radians(smooth))
    ob = bpy.data.objects.new(name, me)
    ob.location = o
    COLL.objects.link(ob)
    return ob


def merge(name, parts, origin=(0, 0, 0), smooth=35):
    """parts: [(bmesh, material)] em coordenadas do mundo."""
    out, mats = bmesh.new(), []
    for bm, mat in parts:
        if mat not in mats:
            mats.append(mat)
        idx = mats.index(mat)
        me = bpy.data.meshes.new('tmp'); bm.to_mesh(me); bm.free()
        for p in me.polygons:
            p.material_index = idx
        out.from_mesh(me); bpy.data.meshes.remove(me)
    return finish(name, out, mats, origin, smooth)


def beam(a, b, w, h, up=(0, 0, 1), bevel=0.0):
    """Barra retangular de a a b (largura w, altura h)."""
    a, b = Vector(a), Vector(b)
    d = b - a
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1.0)
    y = d.normalized(); x = y.cross(Vector(up))
    if x.length < 1e-4: x = y.cross(Vector((1, 0, 0)))
    x.normalize(); z = x.cross(y)
    R = Matrix((x, y, z)).transposed().to_4x4()
    bmesh.ops.transform(bm, matrix=Matrix.Translation((a + b) / 2) @ R @ Matrix.Diagonal((w, d.length, h, 1)), verts=bm.verts)
    if bevel:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel, segments=2, affect='EDGES')
    return bm


def cube(c, size, rot=(0, 0, 0), bevel=0.0):
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1.0)
    R = Matrix.Rotation(math.radians(rot[2]), 4, 'Z') @ Matrix.Rotation(math.radians(rot[1]), 4, 'Y') @ Matrix.Rotation(math.radians(rot[0]), 4, 'X')
    bmesh.ops.transform(bm, matrix=Matrix.Translation(c) @ R @ Matrix.Diagonal((*size, 1)), verts=bm.verts)
    if bevel:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel, segments=2, affect='EDGES')
    return bm


def tube(a, b, r, seg=16, r2=None):
    a, b = Vector(a), Vector(b)
    d = b - a
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=r, radius2=r if r2 is None else r2, depth=d.length)
    q = d.normalized().to_track_quat('Z', 'Y')
    bmesh.ops.transform(bm, matrix=Matrix.Translation((a + b) / 2) @ q.to_matrix().to_4x4(), verts=bm.verts)
    return bm


def path(points, r, seg=12):
    out = bmesh.new()
    for a, b in zip(points, points[1:]):
        bm = tube(a, b, r, seg)
        me = bpy.data.meshes.new('tmp'); bm.to_mesh(me); bm.free(); out.from_mesh(me); bpy.data.meshes.remove(me)
        s = bmesh.ops.create_uvsphere(out, u_segments=seg, v_segments=6, radius=r)
        bmesh.ops.translate(out, vec=Vector(b), verts=s['verts'])
    return out


def disc(c, r_out, r_in, thick, seg=48):
    """Anel ou disco no eixo X."""
    bm = bmesh.new()
    if r_in <= 0:
        bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=r_out, radius2=r_out, depth=thick)
    else:
        bmesh.ops.create_circle(bm, cap_ends=False, segments=seg, radius=r_out)
        ext = bmesh.ops.extrude_edge_only(bm, edges=bm.edges[:])
        bmesh.ops.scale(bm, vec=(r_in / r_out, r_in / r_out, 1), verts=[v for v in ext['geom'] if isinstance(v, bmesh.types.BMVert)])
        bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=thick)
        bmesh.ops.translate(bm, vec=(0, 0, thick / 2), verts=bm.verts)
    bmesh.ops.transform(bm, matrix=Matrix.Translation(c) @ Matrix.Rotation(math.pi / 2, 4, 'Y'), verts=bm.verts)
    return bm


def catmull(keys, t):
    n = len(keys) - 1
    x = min(n - 1e-9, max(0.0, t * n)); i = int(x); u = x - i
    k0, k1, k2, k3 = keys[max(0, i - 1)], keys[i], keys[i + 1], keys[min(n, i + 2)]
    return [0.5 * (2 * p1 + (-p0 + p2) * u + (2 * p0 - 5 * p1 + 4 * p2 - p3) * u * u + (-p0 + 3 * p1 - 3 * p2 + p3) * u ** 3)
            for p0, p1, p2, p3 in zip(k0, k1, k2, k3)]


def loft(keys, steps=48, around=40):
    """Casco ao longo de Y. Chave: (y, z baixo, z topo, meia largura, expoente)."""
    bm = bmesh.new()
    rings = []
    for i in range(steps + 1):
        y, zb, zt, w, e = catmull(keys, i / steps)
        zc, hz = (zb + zt) / 2, max(1e-4, (zt - zb) / 2)
        ring = []
        for j in range(around):
            a = j / around * 2 * math.pi
            c, s = math.cos(a), math.sin(a)
            x = max(1e-4, w) * math.copysign(abs(c) ** (2 / e), c)
            z = zc + hz * math.copysign(abs(s) ** (2 / e), s)
            ring.append(bm.verts.new((x, y, z)))
        rings.append(ring)
    for r0, r1 in zip(rings, rings[1:]):
        for j in range(around):
            bm.faces.new((r0[j], r0[(j + 1) % around], r1[(j + 1) % around], r1[j]))
    bm.faces.new(rings[0]); bm.faces.new(list(reversed(rings[-1])))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return bm


def panel(profile, xfn, thick=0.018, sign=1):
    """Painel lateral: polígono (y, z) encurvado por x = xfn(y, z), com espessura para dentro."""
    bm = bmesh.new()
    vs = [bm.verts.new((0, y, z)) for y, z in profile]
    bm.faces.new(vs)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    for _ in range(3):
        bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=1, use_grid_fill=True)
    for v in bm.verts:
        v.co.x = sign * xfn(v.co.y, v.co.z)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    for f in bm.faces:
        if f.normal.x * sign < 0:
            f.normal_flip()
    bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=thick)
    return bm


def paint_bands(bm, families, base_fn, cuts=()):
    """Corta a malha nos planos das faixas e dos limites de cor e devolve o slot por face."""
    for co, no in list(cuts) + [((0.05, 0, 0), (1, 0, 0)), ((-0.05, 0, 0), (1, 0, 0))]:
        geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
        bmesh.ops.bisect_plane(bm, geom=geom, plane_co=co, plane_no=no)
    for (k, s0) in families:
        no = Vector((0, -k, 1)).normalized()
        for d in (s0, s0 + 0.034, s0 + 0.058, s0 + 0.090):
            geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
            bmesh.ops.bisect_plane(bm, geom=geom, plane_co=(0, 0, d), plane_no=no)
    slots = []
    for f in bm.faces:
        c = f.calc_center_median()
        slot = base_fn(c)
        if slot in ('paint', 'paint2') and abs(c.x) > 0.05:
            for (k, s0) in families:
                s = c.z - k * c.y
                if s0 < s < s0 + 0.034: slot = 'f1'
                elif s0 + 0.034 <= s < s0 + 0.058: slot = 'f2'
                elif s0 + 0.058 <= s < s0 + 0.090: slot = 'f3'
        slots.append(slot)
    return slots


def Zc(z): return ((0, 0, z), (0, 0, 1))
def Yc(y): return ((0, y, 0), (0, 1, 0))


def painted(name, bm, families, base_fn, origin=(0, 0, 0), smooth=40, cuts=()):
    slots = paint_bands(bm, families, base_fn, cuts)
    order = []
    for s in slots:
        if s not in order: order.append(s)
    for f, s in zip(bm.faces, slots):
        f.material_index = order.index(s)
    return finish(name, bm, [M[s] for s in order], origin, smooth)


# ---------------------------------------------------------------- carroçaria
SO = 0.55          # faixas da carenagem: z - 0,45·y
FAM = [(0.45, SO)]
TAIL = [(-0.30, SO + 0.17)]


def side_x(y, z):
    t = min(1, max(0, (z - 0.22) / 0.55))
    u = min(1, max(0, y / 0.42))
    f = min(1, max(0, (y - 0.44) / 0.20))
    return 0.175 + 0.095 * (t * t * (3 - 2 * t)) + 0.025 * u - 0.035 * f


SIDE = [(0.50, 0.90), (0.60, 0.83), (0.62, 0.72), (0.52, 0.66), (0.44, 0.58), (0.38, 0.40), (0.30, 0.27), (0.18, 0.205), (0.00, 0.195),
        (-0.10, 0.235), (-0.13, 0.32), (-0.03, 0.37), (0.05, 0.47), (0.10, 0.59), (0.16, 0.71), (0.23, 0.81),
        (0.33, 0.885), (0.41, 0.92)]


def build_body():
    objs = []
    # Bico e ombros: frente afilada, recorte por cima da roda.
    nose = loft([
        (1.035, 0.788, 0.792, 0.004, 2.4),
        (1.000, 0.752, 0.828, 0.055, 2.2),
        (0.910, 0.705, 0.875, 0.110, 2.4),
        (0.780, 0.668, 0.928, 0.175, 2.8),
        (0.640, 0.660, 0.965, 0.240, 3.2),
        (0.500, 0.645, 0.975, 0.260, 3.4),
        (0.420, 0.610, 0.950, 0.262, 3.4),
        (0.400, 0.640, 0.920, 0.200, 3.0),
    ], steps=56, around=48)
    objs.append(painted('Carenagem', nose, FAM,
                        lambda c: 'paint2' if (c.z > 0.945 or c.y > 0.99) else ('accent' if c.z < 0.69 else 'paint'),
                        cuts=[Zc(0.945), Zc(0.69), Yc(0.99)]))
    # Flancos: painéis abertos que deixam ver o quadro e o motor.
    for sign, nm in ((1, 'Flanco_D'), (-1, 'Flanco_E')):
        bm = panel(SIDE, side_x, sign=sign)
        objs.append(painted(nm, bm, FAM, lambda c: 'accent' if c.z < 0.30 else 'paint', cuts=[Zc(0.30)]))
    # Barriga em carbono por baixo dos flancos.
    belly = loft([
        (0.40, 0.235, 0.300, 0.150, 3.0), (0.30, 0.200, 0.300, 0.190, 3.4), (0.10, 0.190, 0.290, 0.195, 3.4),
        (-0.06, 0.200, 0.290, 0.185, 3.2), (-0.12, 0.240, 0.300, 0.150, 3.0)], steps=24, around=32)
    objs.append(finish('Barriga', belly, [M['accent']]))
    # Depósito com a bossa à frente.
    tank = loft([
        (0.45, 0.83, 0.885, 0.120, 3.0), (0.36, 0.80, 0.985, 0.195, 3.2), (0.22, 0.79, 1.020, 0.210, 3.4),
        (0.08, 0.79, 0.990, 0.190, 3.2), (-0.02, 0.80, 0.910, 0.150, 3.0), (-0.06, 0.81, 0.845, 0.090, 2.8)], steps=40, around=48)
    objs.append(painted('Deposito', tank, FAM, lambda c: 'paint2' if c.z > 0.97 else 'paint', cuts=[Zc(0.97)]))
    # Banco de corrida.
    seat = loft([(0.00, 0.795, 0.832, 0.110, 4), (-0.10, 0.795, 0.845, 0.130, 4), (-0.27, 0.800, 0.850, 0.115, 4),
                 (-0.34, 0.815, 0.845, 0.070, 3)], steps=20, around=32)
    objs.append(finish('Banco', seat, [M['seat']]))
    # Traseira alta e afilada.
    tail = loft([
        (-0.02, 0.760, 0.815, 0.120, 3.0), (-0.20, 0.770, 0.815, 0.140, 3.2), (-0.36, 0.790, 0.900, 0.125, 3.2),
        (-0.52, 0.840, 0.985, 0.105, 3.0), (-0.72, 0.900, 0.990, 0.075, 3.0), (-0.90, 0.938, 0.982, 0.042, 2.8),
        (-1.035, 0.960, 0.966, 0.010, 2.4)], steps=52, around=40)
    objs.append(painted('Traseira', tail, TAIL,
                        lambda c: 'accent' if c.z < 0.80 else ('paint2' if c.z > 0.975 and c.y < -0.45 else 'paint'),
                        cuts=[Zc(0.80), Zc(0.975), Yc(-0.45)]))
    # Para-brisas fumado.
    screen = loft([(0.84, 0.878, 0.890, 0.080, 2.2), (0.74, 0.900, 0.950, 0.135, 2.2), (0.60, 0.930, 1.020, 0.165, 2.4),
                   (0.49, 0.932, 1.050, 0.160, 2.4), (0.43, 0.925, 1.035, 0.140, 2.4)], steps=24, around=40)
    objs.append(finish('Para-brisas', screen, [M['glass']], smooth=60))
    # Faróis em fenda, entrada de ar central, farolim e grelha atrás da roda.
    parts = []
    for sx in (-1, 1):
        parts.append((cube((sx * 0.082, 0.955, 0.792), (0.075, 0.012, 0.020), (0, -sx * 14, sx * 38), 0.003), M['head']))
    parts.append((cube((0, 1.000, 0.755), (0.060, 0.030, 0.026), (0, 0, 0), 0.006), M['black']))
    parts.append((cube((0, 0.390, 0.500), (0.330, 0.030, 0.240), (-12, 0, 0)), M['black']))
    parts.append((cube((0, -1.000, 0.948), (0.050, 0.020, 0.012), (-14, 0, 0), 0.003), M['tail']))
    objs.append(merge('Luzes', parts))
    return objs


def build_frame():
    parts = []
    # Quadro duplo em carbono da coluna ao pivô.
    for sx in (-1, 1):
        pts = [Vector((sx * 0.07, HEAD.y + 0.01, HEAD.z - 0.02)), Vector((sx * 0.170, 0.22, 0.86)),
               Vector((sx * 0.185, 0.02, 0.74)), Vector((sx * 0.170, -0.12, 0.55)), Vector((sx * 0.160, -0.14, 0.36))]
        for a, b in zip(pts, pts[1:]):
            parts.append((beam(a, b, 0.040, 0.095, up=(sx, 0, 0), bevel=0.008), M['carbon']))
        # Subquadro da traseira.
        parts.append((beam((sx * 0.12, -0.12, 0.56), (sx * 0.10, -0.55, 0.82), 0.022, 0.030, bevel=0.005), M['carbon']))
        # Pousa-pés e placas.
        parts.append((tube((sx * 0.15, -0.22, 0.40), (sx * 0.26, -0.22, 0.40), 0.012, 10), M['alu']))
        parts.append((cube((sx * 0.165, -0.20, 0.45), (0.012, 0.09, 0.12), (0, 0, 0), 0.006), M['alu']))
    # Pedais.
    parts.append((tube((0.19, -0.21, 0.39), (0.21, -0.07, 0.35), 0.007, 8), M['alu']))
    parts.append((tube((-0.19, -0.21, 0.39), (-0.21, -0.07, 0.40), 0.007, 8), M['alu']))
    # Amortecedor com mola dourada.
    sa, sb = Vector((0, -0.27, 0.37)), Vector((0, -0.08, 0.68))
    parts.append((tube(sa, sb, 0.014, 12), M['alu']))
    parts.append((tube(sa + (sb - sa) * 0.15, sa + (sb - sa) * 0.75, 0.034, 16), M['gold']))
    return merge('Quadro', parts)


def build_engine():
    parts = []
    parts.append((cube((0, 0.10, 0.40), (0.320, 0.400, 0.300), (0, 0, 0), 0.02), M['engine']))
    parts.append((cube((0, 0.22, 0.60), (0.300, 0.220, 0.180), (-30, 0, 0), 0.02), M['engine']))
    parts.append((cube((0, 0.06, 0.25), (0.230, 0.300, 0.080), (0, 0, 0), 0.01), M['engine']))
    for sx in (-1, 1):
        parts.append((disc((sx * 0.165, 0.05, 0.40), 0.085, 0, 0.016, 32), M['alu']))
    # Pinhão e corrente do lado esquerdo.
    parts.append((disc((-0.11, -0.03, 0.36), 0.045, 0, 0.010, 18), M['alu']))
    # Escape do lado direito: coletores sob o motor e ponteira alta sob a cauda.
    pts = [(0.06, 0.31, 0.32), (0.11, 0.24, 0.20), (0.14, 0.02, 0.18), (0.16, -0.16, 0.26), (0.19, -0.24, 0.36)]
    parts.append((path([Vector(p) for p in pts], 0.028, 12), M['exhaust']))
    ma, mb = Vector((0.20, -0.25, 0.37)), Vector((0.215, -0.62, 0.62))
    parts.append((tube(ma, mb, 0.050, 8), M['exhaust']))
    parts.append((tube(mb, mb + (mb - ma).normalized() * 0.04, 0.046, 20, 0.034), M['carbon']))
    parts.append((tube((0.20, -0.50, 0.55), (0.10, -0.45, 0.70), 0.010, 8), M['alu']))
    return merge('Motor', parts)


# ---------------------------------------------------------------- rodas e direção
def tire(c, r, rin, w, seg=64, n=14):
    """Pneu em anel com secção arredondada, em torno do eixo X."""
    prof = []
    for k in range(n + 1):
        a = -math.pi / 2 + k / n * math.pi
        prof.append((rin + (r - rin) * math.cos(a) ** 0.55, (w / 2) * math.sin(a)))
    prof.append((rin, w * 0.40)); prof.insert(0, (rin, -w * 0.40))
    bm = bmesh.new()
    rings = []
    for j in range(seg):
        t = j / seg * 2 * math.pi
        rings.append([bm.verts.new((c.x + h, c.y + rr * math.cos(t), c.z + rr * math.sin(t))) for rr, h in prof])
    for j in range(seg):
        a, b = rings[j], rings[(j + 1) % seg]
        for k in range(len(prof)):
            k2 = (k + 1) % len(prof)
            bm.faces.new((a[k], a[k2], b[k2], b[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return bm


def wheel(name, c, r, w, front):
    parts = []
    rr = r - 0.088
    parts.append((tire(c, r, rr, w), M['tire']))
    parts.append((disc(c, rr, rr - 0.03, w * 0.80, 64), M['rim']))
    parts.append((disc(c, 0.055, 0, w * 0.70, 20), M['rim']))
    # Cinco raios em Y, em carbono.
    for k in range(5):
        for d in (-9, 9):
            a = math.radians(k * 72 + d)
            mtx = (Matrix.Translation(c) @ Matrix.Rotation(a, 4, 'X') @ Matrix.Translation((0, 0, 0.05 + (rr - 0.07) / 2)) @
                   Matrix.Rotation(math.radians(d * 0.9), 4, 'X') @ Matrix.Diagonal((w * 0.30, 0.026, rr - 0.04, 1)))
            b = bmesh.new(); bmesh.ops.create_cube(b, size=1)
            bmesh.ops.transform(b, matrix=mtx, verts=b.verts)
            parts.append((b, M['rim']))
    # Discos: dois à frente, um atrás à direita; coroa atrás à esquerda.
    for x in ((-0.074, 0.074) if front else (0.088,)):
        dr = 0.160 if front else 0.110
        parts.append((disc(c + Vector((x, 0, 0)), dr, dr - 0.045, 0.006, 48), M['disc']))
        for k in range(6):
            a = math.radians(k * 60 + 15)
            b = beam(c + Vector((x, math.cos(a) * 0.05, math.sin(a) * 0.05)),
                     c + Vector((x, math.cos(a + 0.3) * (dr - 0.04), math.sin(a + 0.3) * (dr - 0.04))), 0.006, 0.014, up=(1, 0, 0))
            parts.append((b, M['rim']))
    if not front:
        parts.append((disc(c + Vector((-0.095, 0, 0)), 0.112, 0.06, 0.008, 40), M['alu']))
    return merge(name, parts, origin=c)


def build_steering():
    fork_parts, bar_parts = [], []
    for sx in (-1, 1):
        x = Vector((sx * 0.105, 0, 0))
        fork_parts.append((tube(fork(0.00) + x, fork(0.34) + x, 0.026, 18), M['fork']))
        fork_parts.append((tube(fork(0.30) + x, fork(0.76) + x, 0.032, 18), M['gold']))
        fork_parts.append((tube(fork(0.76) + x, fork(0.79) + x, 0.020, 14), M['alu']))
        fork_parts.append((cube(fork(0.03) + x, (0.045, 0.08, 0.06), (24, 0, 0), 0.008), M['fork']))
        cal = fork(0.10) + x + Vector((sx * -0.012, -0.11, 0.03))
        fork_parts.append((cube(cal, (0.030, 0.045, 0.095), (55, 0, 0), 0.007), M['caliper']))
        # Avanços e punhos.
        base = fork(0.70) + x
        tip = base + Vector((sx * 0.235, -0.085, -0.050))
        bar_parts.append((tube(base, tip, 0.012, 12), M['alu']))
        g0 = base + Vector((sx * 0.11, -0.040, -0.023))
        bar_parts.append((tube(g0, tip + Vector((sx * 0.012, -0.004, -0.002)), 0.018, 14), M['grip']))
        bar_parts.append((tube(g0 + Vector((sx * -0.01, 0.035, 0.01)), tip + Vector((0, 0.06, 0.005)), 0.006, 8), M['alu']))
        bar_parts.append((cube(g0 + Vector((sx * -0.02, 0, 0.025)), (0.044, 0.052, 0.036), (0, 0, 0), 0.006), M['engine']))
    for s, h in ((0.58, 0.044), (0.73, 0.032)):
        fork_parts.append((cube(fork(s) + Vector((0, -0.01, 0)), (0.29, 0.10, h), (24, 0, 0), 0.01), M['alu']))
    # Guarda-lamas em carbono.
    fender = loft([(0.92, 0.500, 0.512, 0.060, 3), (0.82, 0.585, 0.600, 0.072, 3), (0.70, 0.620, 0.634, 0.075, 3),
                   (0.58, 0.600, 0.613, 0.072, 3), (0.50, 0.545, 0.555, 0.060, 3)], steps=20, around=24)
    fork_parts.append((fender, M['carbon']))
    # Painel de instrumentos.
    bar_parts.append((cube(HEAD + Vector((0, 0.08, 0.07)), (0.16, 0.10, 0.012), (-30, 0, 0), 0.004), M['black']))
    return merge('Garfo', fork_parts, origin=HEAD), merge('Guiador', bar_parts, origin=HEAD)


def build_arm():
    parts = []
    for sx in (-1, 1):
        pts = [PIVOT + Vector((sx * 0.115, 0, 0)), Vector((sx * 0.128, -0.40, 0.395)), A_T + Vector((sx * 0.125, 0.03, 0))]
        for a, b in zip(pts, pts[1:]):
            parts.append((beam(a, b, 0.040, 0.085, up=(sx, 0, 0), bevel=0.01), M['alu']))
    parts.append((beam((-0.13, -0.30, 0.40), (0.13, -0.30, 0.40), 0.05, 0.05, bevel=0.008), M['alu']))
    parts.append((cube(A_T + Vector((0.088, 0.05, -0.085)), (0.03, 0.07, 0.05), (30, 0, 0), 0.006), M['caliper']))
    # Corrente do lado esquerdo.
    for z0, z1 in ((0.405, A_T.z + 0.112), (0.315, A_T.z - 0.112)):
        parts.append((beam((-0.11, -0.03, z0), (-0.095, A_T.y, z1), 0.012, 0.010), M['engine']))
    return merge('Braco_T', parts, origin=PIVOT)


def build_police():
    parts = []
    for sx in (-1, 1):
        parts.append((cube((sx * 0.16, 0.77, 0.935), (0.05, 0.03, 0.02), (-20, 0, 0), 0.006), M['blue']))
        parts.append((cube((sx * 0.07, -0.96, 0.93), (0.03, 0.02, 0.018), (0, 0, 0), 0.004), M['blue']))
    return merge('Pirilampos', parts)


def parent(child, par):
    child.parent = par
    child.matrix_parent_inverse = par.matrix_world.inverted()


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
    # Mesma luz do Forcado, à escala da moto.
    light('Chave', (-2.2, 2.2, 3.0), 650, 2.5, (math.radians(-40), math.radians(-35), math.radians(-45)))
    light('Enchimento', (3.0, -1.0, 1.5), 225, 3, (math.radians(60), math.radians(55), math.radians(-10)))
    light('Tecto', (0, 0, 3.5), 225, 4, (0, 0, 0))
    light('Recorte', (0, -3.5, 1.25), 175, 2.5, (math.radians(-70), 0, 0))
    cam = bpy.data.objects.new('Camara', bpy.data.cameras.new('Camara'))
    sc.collection.objects.link(cam); sc.camera = cam
    return cam


def aim(cam, loc, target, lens=50):
    cam.data.type = 'PERSP'; cam.data.lens = lens
    cam.location = loc
    cam.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()


def render_frames(cam, outdir):
    os.makedirs(outdir, exist_ok=True)
    sc = bpy.context.scene
    target = (0, 0, 0.56)
    for f in (FRAMES or range(48)):
        if f >= 48:
            continue
        phi = math.radians(42 - (f - 3) * 7.5)
        D, el = 4.45, math.radians(15)
        aim(cam, (D * math.cos(el) * math.cos(phi), D * math.cos(el) * math.sin(phi), 0.56 + D * math.sin(el)), target)
        sc.render.filepath = os.path.join(outdir, '%d.png' % f)
        bpy.ops.render.render(write_still=True)
    if not FRAMES or 48 in FRAMES:
        aim(cam, (4.8, 0, 0.60), (0, 0, 0.60), 50)
        sc.render.filepath = os.path.join(outdir, '48.png'); bpy.ops.render.render(write_still=True)
    if not FRAMES or 49 in FRAMES:
        cam.data.type = 'ORTHO'; cam.data.ortho_scale = 2.75
        cam.location = (0, 0, 6); cam.rotation_euler = (0, 0, math.pi / 2)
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
    root = bpy.data.objects.new('Rajada', None); COLL.objects.link(root)
    body = build_body() + [build_frame(), build_engine()]
    steer = bpy.data.objects.new('Direcao', None); steer.location = HEAD; COLL.objects.link(steer)
    garfo, guiador = build_steering()
    roda_d = wheel('Roda_D', A_D, 0.300, 0.120, True)
    arm = build_arm()
    roda_t = wheel('Roda_T', A_T, 0.325, 0.190, False)
    police = build_police()
    bpy.context.view_layer.update()
    for o in body + [steer, arm, police]:
        parent(o, root)
    bpy.context.view_layer.update()
    for o in (garfo, guiador, roda_d):
        parent(o, steer)
    parent(roda_t, arm)
    bpy.context.view_layer.update()
    everything = [root, steer, garfo, guiador, roda_d, arm, roda_t] + body
    os.makedirs(os.path.join(PREVIEW, 'modelos'), exist_ok=True)
    for key in PAINTS:
        if ONLY and key != ONLY:
            continue
        set_paint(key)
        cop = key == 'patrulha'
        police.hide_render = not cop
        export_glb(everything + ([police] if cop else []), os.path.join(PREVIEW, 'modelos', 'Rajada-%s.glb' % NAMES[key]))
        render_frames(cam, os.path.join(TEMP, key))
    if not ONLY:
        police.hide_render = False
        set_paint('regata')
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(PREVIEW, 'modelos', 'Rajada.blend'), compress=True)


main()
