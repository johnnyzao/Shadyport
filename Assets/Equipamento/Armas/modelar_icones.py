# Shadyport · modelação e render dos ícones de inventário das armas (Blender 4.5, Cycles).
#
# Uso (modo background):
#   blender -b --factory-startup -P modelar_icones.py -- --renders DIR [--glb DIR] [--blend FICHEIRO]
#           [--props fiel,contorno,...] [--armas breaker,ember,...] [--samples 96] [--largura 2000]
#
# Cada arma é modelada em milímetros (×0.001 m) com perfis extrudidos, tornos (lathe), booleanos
# e bevels. O cano aponta para -X, o eixo do cano fica em z=0 e o lado visível é o -Y.
# Os renders saem em PNG transparente, um por arma e por proposta, em DIR/<proposta>/<arma>.png.
# O recorte e a margem uniforme são feitos depois (ver output/.../cortar.py ou a preview).
import bpy, bmesh, math, sys, os, time, colorsys
from mathutils import Vector, Matrix, Euler

S = 0.001
ARGV = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []


def arg(name, default=None):
    if name in ARGV:
        return ARGV[ARGV.index(name) + 1]
    return default


# ---------------------------------------------------------------------------------------------
# Geometria
# ---------------------------------------------------------------------------------------------
def fillet(pts, r_default=0.0, n=5):
    """Arredonda os cantos de um polígono 2D. Cada ponto pode ser (u,v) ou (u,v,raio)."""
    out = []
    N = len(pts)
    for i in range(N):
        p = pts[i]
        r = p[2] if len(p) > 2 else r_default
        c = Vector((p[0], p[1]))
        if r <= 0:
            out.append((c.x, c.y))
            continue
        a, b = pts[i - 1], pts[(i + 1) % N]
        va, vb = Vector((a[0], a[1])) - c, Vector((b[0], b[1])) - c
        rr = min(r, va.length * .45, vb.length * .45)
        if rr <= 1e-4 or abs(va.normalized().dot(vb.normalized())) > .9995:
            out.append((c.x, c.y))
            continue
        p1, p2 = c + va.normalized() * rr, c + vb.normalized() * rr
        for k in range(n + 1):
            t = k / n
            q = (1 - t) ** 2 * p1 + 2 * (1 - t) * t * c + t * t * p2
            out.append((q.x, q.y))
    clean = []
    for q in out:
        if not clean or (Vector(q) - Vector(clean[-1])).length > 1e-3:
            clean.append(q)
    if len(clean) > 2 and (Vector(clean[0]) - Vector(clean[-1])).length < 1e-3:
        clean.pop()
    return clean


def bm_extrude(poly, w0, w1, mapping):
    bm = bmesh.new()
    lo = [bm.verts.new(mapping(u, v, w0)) for u, v in poly]
    hi = [bm.verts.new(mapping(u, v, w1)) for u, v in poly]
    bm.faces.new(lo)
    bm.faces.new(list(reversed(hi)))
    n = len(poly)
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((lo[i], lo[j], hi[j], hi[i]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return bm


MAP_XZ = lambda u, v, w: (u * S, w * S, v * S)      # perfil lateral (x,z), espessura em y
MAP_YZ = lambda u, v, w: (w * S, u * S, v * S)      # secção (y,z), comprimento em x
MAP_XY = lambda u, v, w: (u * S, v * S, w * S)      # planta (x,y), altura em z


def bm_lathe(profile, segs=48, closed=False):
    """Torno à volta do eixo X local. profile = [(posição, raio)] em mm."""
    bm = bmesh.new()
    rings = []
    for a, r in profile:
        if r <= 1e-6:
            rings.append([bm.verts.new((a * S, 0, 0))])
        else:
            rings.append([bm.verts.new((a * S, r * S * math.cos(2 * math.pi * k / segs),
                                        r * S * math.sin(2 * math.pi * k / segs))) for k in range(segs)])
    pairs = list(zip(rings[:-1], rings[1:]))
    if closed:
        pairs.append((rings[-1], rings[0]))
    for A, B in pairs:
        if len(A) == 1 and len(B) == 1:
            continue
        for k in range(segs):
            k2 = (k + 1) % segs
            if len(A) == 1:
                bm.faces.new((A[0], B[k2], B[k]))
            elif len(B) == 1:
                bm.faces.new((A[k], A[k2], B[0]))
            else:
                bm.faces.new((A[k], A[k2], B[k2], B[k]))
    if not closed:
        if len(rings[0]) > 1:
            bm.faces.new(rings[0])
        if len(rings[-1]) > 1:
            bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return bm


AXES = {'X': Vector((1, 0, 0)), '-X': Vector((-1, 0, 0)), 'Y': Vector((0, 1, 0)), '-Y': Vector((0, -1, 0)),
        'Z': Vector((0, 0, 1)), '-Z': Vector((0, 0, -1))}


class Arma:
    """Contexto de construção de uma arma: coleção, peças e cortadores."""

    def __init__(self, ident):
        self.id = ident
        self.coll = bpy.data.collections.new('arma_' + ident)
        bpy.context.scene.collection.children.link(self.coll)
        self.n = 0

    def _name(self, name):
        self.n += 1
        return '%s_%02d_%s' % (self.id, self.n, name)

    def make(self, name, bm, mat, bevel=0.8, seg=3, angle=30, loc=(0, 0, 0), rot=None, cut=(),
             smooth=True, array=None):
        me = bpy.data.meshes.new(name)
        bm.to_mesh(me)
        bm.free()
        for p in me.polygons:
            p.use_smooth = smooth
        ob = bpy.data.objects.new(self._name(name), me)
        self.coll.objects.link(ob)
        M = Matrix.Translation(Vector(loc) * S)
        if rot is not None:
            M = M @ rot.to_4x4()
        ob.matrix_world = M
        if array:
            count, off = array
            a = ob.modifiers.new('array', 'ARRAY')
            a.count = count
            a.use_relative_offset = False
            a.use_constant_offset = True
            a.constant_offset_displace = Vector(off) * S
        for c in cut:
            m = ob.modifiers.new('corte', 'BOOLEAN')
            m.operation = 'DIFFERENCE'
            m.object = c
            m.solver = 'EXACT'
        if bevel > 0:
            b = ob.modifiers.new('bevel', 'BEVEL')
            b.width = bevel * S
            b.segments = seg
            b.limit_method = 'ANGLE'
            b.angle_limit = math.radians(angle)
            b.harden_normals = True
            b.miter_outer = 'MITER_ARC'
        if mat:
            ob['mat'] = mat
            ob.data.materials.append(MATS[mat])
        return ob

    def cutter(self, bm, loc=(0, 0, 0), rot=None, array=None):
        me = bpy.data.meshes.new('corte')
        bm.to_mesh(me)
        bm.free()
        ob = bpy.data.objects.new(self._name('corte'), me)
        self.coll.objects.link(ob)
        M = Matrix.Translation(Vector(loc) * S)
        if rot is not None:
            M = M @ rot.to_4x4()
        ob.matrix_world = M
        if array:
            count, off = array
            a = ob.modifiers.new('array', 'ARRAY')
            a.count = count
            a.use_relative_offset = False
            a.use_constant_offset = True
            a.constant_offset_displace = Vector(off) * S
        ob.display_type = 'WIRE'
        ob.hide_render = True
        ob['corte'] = True
        return ob

    # --- atalhos -------------------------------------------------------------------------------
    def side(self, name, pts, t, mat, r=0, y=0, **kw):
        """Perfil lateral (x,z) com meia-espessura t à volta de y."""
        return self.make(name, bm_extrude(fillet(pts, r), y - t, y + t, MAP_XZ), mat, **kw)

    def side_y(self, name, pts, y0, y1, mat, r=0, **kw):
        return self.make(name, bm_extrude(fillet(pts, r), y0, y1, MAP_XZ), mat, **kw)

    def sect(self, name, pts, x0, x1, mat, r=0, **kw):
        """Secção (y,z) extrudida ao longo de x."""
        return self.make(name, bm_extrude(fillet(pts, r), x0, x1, MAP_YZ), mat, **kw)

    def box(self, name, x0, x1, z0, z1, y0, y1, mat, r=0, **kw):
        return self.side_y(name, [(x0, z0), (x1, z0), (x1, z1), (x0, z1)], y0, y1, mat, r=r, **kw)

    def lathe(self, name, prof, mat, loc=(0, 0, 0), axis='X', segs=48, closed=False, **kw):
        d = AXES[axis] if isinstance(axis, str) else Vector(axis).normalized()
        rot = Vector((1, 0, 0)).rotation_difference(d).to_matrix()
        kw.setdefault('bevel', .5)
        return self.make(name, bm_lathe(prof, segs, closed), mat, loc=loc, rot=rot, **kw)

    def rod(self, name, p0, p1, r, mat, segs=24, **kw):
        p0, p1 = Vector(p0), Vector(p1)
        L = (p1 - p0).length
        return self.lathe(name, [(0, r), (L, r)], mat, loc=p0, axis=(p1 - p0), segs=segs, **kw)

    def screw(self, x, z, y_face, r=2.6, mat='steel', proud=0.9):
        """Cabeça de parafuso/pino a sair da face y_face para -Y, com fenda hexagonal."""
        hexcut = self.cutter(bm_lathe([(0, r * .45), (3, r * .45)], 6), loc=(x, y_face - proud + .5, z),
                             rot=Vector((1, 0, 0)).rotation_difference(Vector((0, -1, 0))).to_matrix())
        return self.lathe('parafuso', [(-1.5, r), (proud * .55, r), (proud, r * .8), (proud * 1.05, 0)], mat,
                          loc=(x, y_face, z), axis='-Y', segs=24, bevel=.25, cut=(hexcut,))

    def pin(self, x, z, y_face, r=2.4, mat='steel'):
        return self.lathe('pino', [(-1.5, r), (.6, r), (.8, r * .85), (.85, 0)], mat,
                          loc=(x, y_face, z), axis='-Y', segs=24, bevel=.2)

    def rail(self, name, x0, x1, z, mat='anod', flip=False, half=10.6, pitch=10.0, y=0):
        """Trilho picatinny: base contínua e dentes com o passo real (10 mm)."""
        s = -1 if flip else 1
        base = [(-8, 0), (8, 0), (8, 2.6 * s), (half, 4.2 * s), (half, 5.6 * s), (-half, 5.6 * s), (-half, 4.2 * s),
                (-8, 2.6 * s)]
        base = [(u + y, z + v) for u, v in base]
        self.sect(name + '_base', base, x0, x1, mat, bevel=.35, seg=2)
        n = max(1, int((x1 - x0 - 3) // pitch))
        tooth = [(-half + .9, 5.4 * s), (half - .9, 5.4 * s), (half - .4, 8.4 * s), (-half + .4, 8.4 * s)]
        tooth = [(u + y, z + v) for u, v in tooth]
        x = x0 + (x1 - x0 - (n - 1) * pitch - 5.2) / 2
        self.sect(name + '_dentes', tooth, x, x + 5.2, mat, bevel=.45, seg=2, array=(n, (pitch, 0, 0)))

    def slot_cuts(self, x0, z, y0, y1, length, height, count, step, angle=0.0):
        """Cortador de ranhuras M-LOK / ventilação (cápsulas), repetido ao longo de x."""
        r = min(length, height) / 2 - .01
        pts = [(0, -height / 2, r), (length, -height / 2, r), (length, height / 2, r), (0, height / 2, r)]
        bm = bm_extrude(fillet(pts, 0, 6), y0, y1, MAP_XZ)
        rot = Matrix.Rotation(math.radians(angle), 3, 'Y') if angle else None
        return self.cutter(bm, loc=(x0, 0, z), rot=rot, array=(count, (step, 0, 0)) if count > 1 else None)

    def hole_cut(self, pts, y0=-80, y1=80, r=0):
        return self.cutter(bm_extrude(fillet(pts, r), y0, y1, MAP_XZ))


# ---------------------------------------------------------------------------------------------
# Peças comuns
# ---------------------------------------------------------------------------------------------
def suppressor(A, x0, length, r=19.5, z=0, mat='supp', y=0):
    """Supressor com aneis de montagem, corpo e tampa frontal com boca recolhida."""
    x1 = x0 - length
    prof = [(x0 + 4, r * .5), (x0, r * .66), (x0 - 4, r - .6), (x0 - 7, r), (x0 - 16, r), (x0 - 17, r - .9),
            (x0 - 21, r - .9), (x0 - 22, r), (x1 + 14, r), (x1 + 13, r - .8), (x1 + 10, r - .8), (x1 + 9, r),
            (x1 + 3, r), (x1, r - 3.5), (x1, 6.5), (x1 + 4, 5.2)]
    return A.lathe('supressor', prof, mat, loc=(0, y, z), segs=64, bevel=.6)


def barrel(A, x0, x1, r, z=0, mat='steel_dark', crown=True):
    prof = [(x0, r), (x1 + 2, r), (x1, r - 1.2)]
    if crown:
        prof += [(x1, r * .45), (x1 + 3, r * .4)]
    return A.lathe('cano', prof, mat, loc=(0, 0, z), segs=40, bevel=.4)


def trigger(A, x, z, mat='steel', scale=1.0):
    k = scale
    pts = [(x - 2 * k, z), (x + 3 * k, z), (x + 3.2 * k, z - 7 * k), (x + 1.8 * k, z - 14 * k),
           (x - 2.5 * k, z - 18 * k), (x - 3 * k, z - 16.5 * k), (x - .4 * k, z - 11 * k), (x - .8 * k, z - 4 * k)]
    return A.side('gatilho', pts, 3.2, mat, r=1.2, bevel=.5)


def guard(A, outer, inner, t=5, mat='polymer', r=3):
    hole = A.hole_cut(inner, r=r)
    return A.side('guarda_mato', outer, t, mat, r=r, cut=(hole,), bevel=1.0)


def holo_sight(A, x0, z, mat='anod', scale=1.0):
    """Mira holográfica de janela (capuz aberto com vidro azulado)."""
    k = scale
    X = lambda v: x0 + v * k
    Z = lambda v: z + v * k
    # base de montagem e alavanca de aperto
    A.box('mira_base', X(2), X(86), Z(0), Z(9), -14 * k, 14 * k, mat, r=1.5, bevel=.8)
    A.lathe('mira_parafuso', [(-1, 4 * k), (4 * k, 4 * k), (5 * k, 3 * k), (5.2 * k, 0)], 'steel',
            loc=(X(30), -14 * k, Z(4.5)), axis='-Y', segs=20, bevel=.3)
    A.lathe('mira_parafuso', [(-1, 4 * k), (4 * k, 4 * k), (5 * k, 3 * k), (5.2 * k, 0)], 'steel',
            loc=(X(60), -14 * k, Z(4.5)), axis='-Y', segs=20, bevel=.3)
    # corpo com botões
    A.side('mira_corpo', [(X(0), Z(9)), (X(92), Z(9)), (X(92), Z(24)), (X(84), Z(27)), (X(0), Z(27))], 17 * k, mat,
           r=2.5, bevel=1.0)
    for i in range(3):
        A.box('mira_botao', X(54 + i * 11), X(62 + i * 11), Z(13), Z(21), -19.2 * k, -16 * k, 'rubber', r=1.2,
              bevel=.6)
    # capuz em arco com janela lateral
    win = A.hole_cut([(X(10), Z(31)), (X(84), Z(31)), (X(84), Z(63)), (X(10), Z(63))], r=6 * k)
    A.side('mira_capuz', [(X(0), Z(25)), (X(94), Z(25)), (X(94), Z(66)), (X(86), Z(74)), (X(8), Z(74)),
                          (X(0), Z(66))], 19 * k, mat, r=5 * k, cut=(win,), bevel=1.2)
    # vidro frontal e traseiro
    A.box('mira_vidro', X(12), X(14), Z(29), Z(66), -15 * k, 15 * k, 'lens', bevel=.2)
    A.box('mira_vidro', X(80), X(82), Z(29), Z(66), -15 * k, 15 * k, 'lens', bevel=.2)


def red_dot_tube(A, x0, length, z, r=17, mat='anod'):
    """Mira reflex tubular com montagem alta."""
    A.side('dot_montagem', [(x0 + 8, z - r - 22), (x0 + length - 8, z - r - 22), (x0 + length - 14, z - r + 4),
                            (x0 + 14, z - r + 4)], 11, mat, r=3, bevel=.8)
    A.box('dot_base', x0 + 4, x0 + length - 4, z - r - 26, z - r - 18, -15, 15, mat, r=1.5)
    A.lathe('dot_corpo', [(x0, r - 3), (x0, r + 1), (x0 + 8, r + 1), (x0 + 9, r), (x0 + length - 9, r),
                          (x0 + length - 8, r + 1), (x0 + length, r + 1), (x0 + length, r - 3)], mat,
            loc=(0, 0, z), segs=56, bevel=.6)
    A.lathe('dot_lente', [(x0 + 1.5, 0), (x0 + 1.5, r - 3), (x0 + 3, r - 3), (x0 + 3, 0)], 'lens', loc=(0, 0, z),
            segs=56, bevel=0)
    # torre de regulação
    A.lathe('dot_torre', [(0, 8), (10, 8), (11, 7), (11.5, 0)], mat, loc=(x0 + length / 2, 0, z + r - 2),
            axis='Z', segs=32, bevel=.4)
    A.lathe('dot_torre', [(0, 8), (9, 8), (10, 7), (10.5, 0)], mat, loc=(x0 + length / 2 + 8, -r + 2, z),
            axis='-Y', segs=32, bevel=.4)


# ---------------------------------------------------------------------------------------------
# Armas
# ---------------------------------------------------------------------------------------------
def build_breaker():
    """Carabina modular: recetor anodizado, guarda-mão M-LOK grafite, mira holográfica."""
    A = Arma('breaker')
    # recetor superior
    port = A.cutter(bm_extrude(fillet([(42, -5), (104, -5), (104, 11), (42, 11)], 2), -30, -9.5, MAP_XZ))
    A.side('recetor_sup', [(-22, -14), (176, -14), (176, 17), (168, 22), (-22, 22)], 13, 'anod', r=1.5,
           cut=(port,), bevel=2.0, seg=4)
    A.box('ferrolho', 40, 106, -6, 12, -10.5, 10.5, 'steel_dark', r=1)
    A.box('ferrolho_ranhura', 60, 92, 1, 4, -11.2, -9, 'steel_dark', r=.8, bevel=.3)
    A.box('tampa_porta', 42, 104, -14.5, -9.5, -14, -12, 'anod', r=1, bevel=.4)
    # assistente de fecho
    A.side('assist_caixa', [(112, 2), (150, 2), (150, 20), (120, 20)], 4, 'anod', r=3, y=-14, bevel=.8)
    A.lathe('assist', [(150, 0), (150, 6.5), (158, 6.5), (159, 5.5), (159.5, 0)], 'steel_dark', loc=(0, -16, 11),
            segs=32)
    # manípulo de armar
    A.box('manipulo', 172, 192, 13, 21, -15, 15, 'anod', r=2)
    A.box('manipulo_trinco', 182, 192, 13, 21, -19, -15, 'anod', r=1.5)
    A.rail('trilho', -280, 176, 22, 'anod')
    # guarda-mão M-LOK (octogonal)
    mlok = A.slot_cuts(-262, -1, -40, -21.5, 30, 7, 6, 40)
    vent = A.slot_cuts(-262, 13, -40, -21.5, 12, 5, 6, 40)
    hg = [(-25, -14), (-15, -24), (15, -24), (25, -14), (25, 12), (16, 21.5), (-16, 21.5), (-25, 12)]
    A.sect('guarda_mao', hg, -282, -22, 'graphite', r=1.5, cut=(mlok, vent), bevel=1.2)
    A.sect('guarda_mao_anel', [(u * 1.06, v * 1.06 + .6) for u, v in hg], -22, -14, 'anod', r=1.5, bevel=.8)
    for x in (-250, -70):
        A.screw(x, -16, -24.5, r=2.4)
    A.lathe('qd', [(0, 5.5), (2.5, 5.5), (3, 4.5), (3.2, 0)], 'steel', loc=(-200, -24.5, 12), axis='-Y', segs=24)
    # punho vertical
    A.side('punho_frente', [(-224, -22), (-188, -22), (-191, -84), (-196, -90), (-214, -90), (-220, -84)], 13,
           'polymer_grip', r=4, bevel=2.0)
    A.box('punho_frente_tampa', -220, -192, -95, -88, -12, 12, 'polymer', r=3)
    # cano e supressor
    barrel(A, -14, -300, 9.5, crown=False)
    A.lathe('bloco_gas', [(-284, 13), (-262, 13)], 'steel_dark', segs=32, bevel=.6)
    suppressor(A, -298, 158, r=19.5)
    # recetor inferior
    A.side('recetor_inf', [(-14, -14), (164, -14), (168, -20), (166, -34), (122, -34), (110, -29), (64, -29),
                           (63, -60), (58, -66), (-6, -66), (-14, -58), (-14, -30)], 11.5, 'anod', r=2.5, bevel=2.0, seg=4)
    A.box('poço', -16, 64, -70, -58, -13.5, 13.5, 'anod', r=2.5, bevel=1.0)
    A.box('retem_carregador', 63, 72, -44, -36, -14, -10, 'anod', r=1.2, bevel=.5)
    A.side('retem_ferrolho', [(40, -24), (58, -24), (58, -18), (44, -16)], 1.2, 'anod', r=1, y=-12.5, bevel=.4)
    A.pin(-4, -22, -11.5)
    A.pin(150, -22, -11.5)
    A.pin(84, -24, -11.5, r=2)
    A.pin(104, -24, -11.5, r=2)
    A.side('seletor', [(128, -22), (146, -18), (148, -14), (130, -16)], 1.4, 'steel_dark', r=1.5, y=-12.8,
           bevel=.4)
    A.lathe('seletor_eixo', [(0, 4.5), (1.5, 4.5), (2, 0)], 'steel_dark', loc=(134, -12.2, -20), axis='-Y',
            segs=20)
    guard(A, [(62, -28), (64, -50), (72, -54), (122, -54), (128, -36), (128, -28)],
          [(70, -26), (71, -45), (75, -48), (118, -48), (121, -38), (121, -26)], t=5, mat='anod')
    trigger(A, 92, -29)
    # carregador curvo
    front, back = [], []
    for i in range(11):
        t = i / 10
        z = -60 - 118 * t
        front.append((-8 - 24 * t ** 1.5, z))
        back.append((54 - 17 * t ** 1.5, z))
    mag = front + [(front[-1][0] - 3, front[-1][1] - 3), (front[-1][0] - 2, front[-1][1] - 11),
                   (back[-1][0] + 3, back[-1][1] - 9), (back[-1][0] + 4, back[-1][1] - 1)] + back[::-1]
    A.side('carregador', mag, 11, 'polymer', r=2, bevel=1.2)
    for t in (.74, .82, .9):
        z = -60 - 118 * t
        x0, x1 = -8 - 24 * t ** 1.5 + 4, 54 - 17 * t ** 1.5 - 4
        A.side_y('carregador_nervura', [(x0, z), (x1, z), (x1, z + 3.5), (x0, z + 3.5)], -12.2, 12.2, 'polymer',
                 r=1, bevel=.5)
    win = A.hole_cut([(6, -80), (36, -80), (34, -106), (6, -106)], y0=-20, y1=-10.2, r=4)
    A.side_y('carregador_janela', [(0, -74), (42, -74), (40, -112), (0, -112)], -11.3, -10.4, 'polymer', r=6,
             cut=(win,), bevel=.4)
    # punho
    A.side('punho', [(118, -32), (164, -32), (168, -44), (192, -104), (190, -112), (160, -116), (151, -108),
                     (142, -86), (138, -76), (133, -68), (127, -54), (121, -44)],
           13, 'polymer_grip', r=4, bevel=3.0, seg=4)
    # tubo e coronha
    A.lathe('tubo', [(164, 13), (172, 15), (330, 15), (332, 13.5)], 'anod', loc=(0, 0, 7), segs=40)
    A.lathe('anel', [(166, 17), (180, 17)], 'anod', loc=(0, 0, 7), segs=40, bevel=.8)
    hole = A.hole_cut([(300, 2), (360, 4), (366, -40)], r=7)
    A.side('coronha', [(246, 22), (290, 26), (380, 30), (398, 30), (404, 22), (404, -66), (396, -74), (376, -72),
                       (330, -26), (272, -6), (246, -4)], 17, 'polymer', r=5, cut=(hole,), bevel=3.0, seg=4)
    A.side('coronha_apoio', [(300, 24), (396, 28), (396, 38), (312, 35)], 15, 'polymer', r=4, bevel=2.5, seg=4)
    for yy in (-12, 12):
        A.lathe('coronha_tubo', [(300, 6), (304, 11), (398, 11)], 'polymer', loc=(0, yy, 12), segs=40, bevel=1.2)
    A.side('coronha_trinco', [(262, -10), (300, -12), (300, -18), (266, -18)], 5, 'polymer', r=2, bevel=.8)
    A.side('coronha_almofada', [(402, 36), (414, 36), (414, -76), (402, -76)], 18, 'rubber', r=6, bevel=2.0)
    # mira
    holo_sight(A, 56, 28.6, scale=.82)
    return A


def build_ember():
    """Pistola de serviço: corrediça carvão com serrilhas, armação polimérica, talas de nogueira."""
    A = Arma('ember')
    serr = A.cutter(bm_extrude([(0, -2), (2.2, -2), (6.2, 24), (4, 24)], -30, -10.8, MAP_XZ), loc=(48, 0, 0),
                    array=(8, (4.6, 0, 0)))
    serrf = A.cutter(bm_extrude([(0, -2), (2.2, -2), (6.2, 24), (4, 24)], -30, -10.8, MAP_XZ), loc=(-94, 0, 0),
                     array=(4, (4.6, 0, 0)))
    port = A.cutter(bm_extrude(fillet([(-16, 8), (30, 8), (30, 40), (-16, 40)], 1.5), -30, -6, MAP_XZ))
    A.side('corredica', [(-106, -6), (88, -6), (92, 4), (92, 22), (86, 27), (-98, 27), (-106, 19)], 12, 'anod',
           r=1.5, cut=(serr, serrf, port), bevel=2.0, seg=4)
    A.box('cano_capuz', -16, 30, 2, 24, -7.5, 7.5, 'steel_dark', r=1.5, bevel=.6)
    A.box('extrator', 34, 52, 15, 19, -12.6, -11.5, 'steel_dark', r=1, bevel=.3)
    # miras
    A.side('mira_frente', [(-94, 26), (-82, 26), (-84, 33), (-91, 33)], 2, 'steel_dark', r=1, bevel=.4)
    A.side('mira_frente_ponto', [(-90, 29), (-86, 29), (-86, 32), (-90, 32)], 2.2, 'lens', r=1, bevel=.2)
    notch = A.cutter(bm_extrude([(73, 31), (79, 31), (79, 40), (73, 40)], -3, 3, MAP_XZ))
    A.side('mira_tras', [(66, 26), (86, 26), (86, 35), (70, 35)], 7, 'steel_dark', r=1, cut=(notch,), bevel=.5)
    # armação
    A.side('armacao', [(-100, -6), (78, -6), (84, -14), (72, -21), (40, -22), (-40, -22), (-100, -18)], 11,
           'polymer', r=2, bevel=1.0)
    A.rail('trilho', -96, -46, -22, 'polymer', flip=True, half=9.5)
    A.side('alavanca_corredica', [(-14, -12), (26, -12), (30, -6), (-4, -4), (-14, -8)], 1.2, 'steel_dark', r=1.5,
           y=-12, bevel=.4)
    A.lathe('desmontagem', [(0, 4), (1.2, 4), (1.6, 0)], 'steel_dark', loc=(-36, -11, -13), axis='-Y', segs=24)
    A.pin(10, -16, -11, r=1.8)
    A.pin(44, -16, -11, r=1.8)
    guard(A, [(-42, -20), (-40, -46), (-34, -52), (32, -52), (42, -42), (42, -20)],
          [(-32, -20), (-31, -40), (-27, -44), (28, -44), (32, -38), (32, -20)], t=5.5, mat='polymer')
    trigger(A, 10, -22, scale=1.05)
    # punho com talas de nogueira
    A.side('punho', [(34, -20), (80, -12), (92, -10), (98, -14), (96, -24), (112, -118), (110, -126), (70, -130),
                     (62, -124), (56, -96), (48, -66), (40, -42)], 13, 'polymer_grip', r=4, bevel=2.0)
    A.side_y('tala', [(52, -34), (86, -26), (106, -114), (76, -120), (64, -108)], -15.4, -12.4, 'walnut', r=6,
             bevel=1.2)
    A.screw(80, -40, -15.4, r=2.4)
    A.screw(90, -102, -15.4, r=2.4)
    A.box('retem', 40, 50, -34, -26, -13.5, -10, 'polymer', r=1.5, bevel=.5)
    A.side('base_carregador', [(64, -128), (112, -124), (114, -132), (108, -137), (66, -138), (62, -134)], 12,
           'polymer', r=2, bevel=1.0)
    # cano roscado e supressor
    A.lathe('rosca', [(-104, 7), (-114, 7)], 'steel', segs=32, bevel=.3)
    suppressor(A, -112, 150, r=17)
    return A


def build_brine():
    """Bullpup: casco cor de areia, peças basalto, alça de transporte com trilho."""
    A = Arma('brine')
    eject = A.cutter(bm_extrude(fillet([(262, -4), (312, -4), (312, 14), (262, 14)], 3), -40, -18, MAP_XZ))
    chslot = A.cutter(bm_extrude(fillet([(-120, 13), (120, 13), (120, 20), (-120, 20)], 3.4), -40, -19, MAP_XZ))
    A.side('casco', [(-246, -30), (-246, 22), (-232, 32), (318, 32), (344, 26), (364, 6), (366, -74), (358, -84),
                     (262, -84), (254, -46), (178, -46), (176, -38), (-236, -38)], 22, 'fde', r=6,
           cut=(eject, chslot), bevel=6, seg=5)
    # painéis moldados em relevo e linha de junta
    A.side_y('casco_painel', [(-100, -30), (160, -30), (172, -22), (172, 6), (-100, 6)], -23.2, -20, 'fde', r=5,
             bevel=1.6, seg=3)
    A.side_y('casco_painel', [(272, -40), (350, -40), (350, -74), (272, -74)], -23.2, -20, 'basalt', r=6,
             bevel=1.6, seg=3)
    A.box('ferrolho', 266, 310, -2, 12, -16, 16, 'steel_dark', r=1)
    A.side('manipulo', [(-60, 14), (-44, 14), (-44, 19), (-60, 19)], 6, 'basalt', r=1.5, y=-24, bevel=.6)
    A.lathe('manipulo_eixo', [(0, 3), (6, 3)], 'steel_dark', loc=(-52, -19, 16.5), axis='-Y', segs=16)
    # guarda-mão basalto com ventilação inclinada
    vents = A.slot_cuts(-224, 6, -40, -21.6, 26, 6, 5, 22, angle=-28)
    A.side('guarda_mao', [(-252, -40), (-118, -40), (-112, -30), (-112, 26), (-120, 34), (-238, 34),
                          (-252, 24)], 23.2, 'basalt', r=6, cut=(vents,), bevel=5, seg=4)
    A.side('apoio_face', [(196, 28), (336, 28), (352, 22), (352, 36), (340, 38), (204, 38)], 21, 'basalt', r=4,
           bevel=1.6)
    A.side('almofada', [(364, 28), (376, 26), (378, -82), (366, -86)], 22.5, 'rubber', r=5, bevel=2.0)
    for x, z in ((-200, -30), (-140, -30), (150, 20), (230, -30), (330, -60)):
        A.screw(x, z, -22.8 if x < -110 else -22, r=2.8)
    # alça de transporte
    inner = A.hole_cut([(-150, 30), (-140, 56), (230, 56), (248, 30)], r=8)
    A.side('alca', [(-196, 30), (-176, 68), (266, 68), (290, 30)], 9, 'basalt', r=8, cut=(inner,), bevel=1.6)
    A.rail('trilho', -170, 262, 68, 'anod', half=10)
    A.side('mira_frente', [(-178, 76), (-162, 76), (-164, 90), (-172, 92), (-176, 90)], 7, 'basalt', r=2)
    A.side('mira_tras', [(236, 76), (256, 76), (256, 88), (240, 88)], 8, 'basalt', r=2)
    # punho, guarda-mato e gatilho
    A.side('punho', [(94, -36), (142, -36), (150, -60), (162, -118), (156, -126), (122, -126), (114, -112),
                     (110, -96), (106, -84), (102, -66)], 14, 'polymer_grip', r=4, bevel=2.4)
    guard(A, [(-4, -36), (0, -64), (12, -72), (104, -72), (112, -58), (112, -36)],
          [(10, -36), (14, -58), (22, -64), (96, -64), (100, -50), (100, -36)], t=6, mat='fde', r=4)
    trigger(A, 70, -38)
    A.side('seletor', [(118, -42), (138, -36), (140, -30), (120, -34)], 1.5, 'steel_dark', r=1.5, y=-23, bevel=.4)
    # carregador traseiro
    front, back = [], []
    for i in range(9):
        t = i / 8
        front.append((180 - 14 * t ** 1.5, -42 - 128 * t))
        back.append((246 - 10 * t ** 1.5, -42 - 128 * t))
    mag = front + [(front[-1][0] - 3, front[-1][1] - 3), (front[-1][0] - 2, front[-1][1] - 11),
                   (back[-1][0] + 3, back[-1][1] - 9), (back[-1][0] + 4, back[-1][1] - 1)] + back[::-1]
    A.side('carregador', mag, 11.5, 'basalt', r=2, bevel=1.2)
    for t in (.7, .78, .86):
        z = -42 - 128 * t
        A.side_y('carregador_nervura', [(180 - 14 * t ** 1.5 + 4, z), (246 - 10 * t ** 1.5 - 4, z),
                                         (246 - 10 * t ** 1.5 - 4, z + 3.5), (180 - 14 * t ** 1.5 + 4, z + 3.5)],
                 -12.6, 12.6, 'basalt', r=1, bevel=.5)
    A.box('retem', 250, 262, -52, -44, -23.5, -21, 'basalt', r=1.5)
    # cano e freio de boca
    barrel(A, -240, -318, 9.5, crown=False)
    brake = A.cutter(bm_extrude(fillet([(0, -5), (6, -5), (6, 5), (0, 5)], 1), -40, -6, MAP_XZ),
                     loc=(-346, 0, 0), array=(4, (8, 0, 0)))
    A.lathe('freio', [(-314, 10), (-318, 13.5), (-352, 13.5), (-356, 12), (-356, 5), (-350, 5)], 'steel_dark',
            segs=48, cut=(brake,), bevel=.6)
    return A


def build_crag():
    """Espingarda de precisão: cano canelado inox, ação de ferrolho, luneta, coronha de nogueira."""
    A = Arma('crag')
    flutes = []
    for ang in (-60, -30, 0, 30, 60):
        a = math.radians(ang)
        flutes.append(A.cutter(bm_lathe([(0, 2.6), (300, 2.6)], 16), loc=(-460, -12.8 * math.cos(a),
                                                                            12.8 * math.sin(a)),
                               rot=None))
    A.lathe('cano', [(-20, 13.5), (-100, 13.5), (-120, 12.5), (-470, 12.5), (-490, 11), (-620, 10), (-622, 8.5)],
            'stainless', segs=64, cut=flutes, bevel=.6)
    suppressor(A, -616, 170, r=20.5)
    # recetor redondo
    port = A.cutter(bm_extrude(fillet([(36, -6), (112, -6), (112, 12), (36, 12)], 3), -40, -8, MAP_XZ))
    A.lathe('recetor', [(-30, 14), (-26, 17), (170, 17), (176, 15), (182, 12)], 'anod', loc=(0, 0, 2), segs=64,
            cut=(port,), bevel=.8)
    A.lathe('ferrolho', [(30, 13), (120, 13)], 'stainless', loc=(0, 0, 2), segs=48)
    A.lathe('ferrolho_cabeca', [(176, 11), (196, 11), (200, 9), (210, 7), (212, 0)], 'anod', loc=(0, 0, 2),
            segs=40)
    A.rod('alavanca', (150, -12, 2), (164, -40, -24), 4.2, 'stainless')
    A.lathe('alavanca_bola', [(-10, 0), (-9.6, 4), (-6, 9), (0, 10.5), (6, 9), (9.6, 4), (10, 0)], 'anod',
            loc=(166, -44, -27), axis='Y', segs=40, bevel=0)
    A.rail('trilho', -36, 176, 19, 'anod', half=10)
    # luneta
    for x in (-8, 118):
        A.box('anel_base', x - 2, x + 18, 27, 43, -13, 13, 'anod', r=2)
        A.lathe('anel', [(x, 16), (x, 21.5), (x + 16, 21.5), (x + 16, 16)], 'anod', loc=(0, 0, 62), segs=56,
                closed=True, bevel=.6)
        A.screw(x + 8, 34, -13, r=2)
    A.lathe('luneta', [(-262, 22), (-262, 27.5), (-256, 28.5), (-190, 28.5), (-186, 27.5), (-182, 28.5),
                       (-176, 28.5), (-150, 16), (150, 16), (164, 19.5), (176, 21), (186, 21), (188, 19.8),
                       (192, 21.5), (238, 21.5), (246, 19.5), (246, 16)], 'anod', loc=(0, 0, 62), segs=72, bevel=.7)
    A.lathe('objetiva', [(-261, 0), (-261, 23), (-258, 23), (-258, 0)], 'lens', loc=(0, 0, 62), segs=64, bevel=0)
    A.lathe('ocular', [(245, 0), (245, 16.5), (243, 16.5), (243, 0)], 'lens', loc=(0, 0, 62), segs=48, bevel=0)
    A.lathe('ampliacao', [(196, 22.5), (224, 22.5)], 'rubber', loc=(0, 0, 62), segs=72, bevel=.8)
    A.lathe('torre_elev', [(0, 13), (7, 13), (7, 15.5), (22, 15.5), (23, 14), (23.5, 0)], 'anod',
            loc=(10, 0, 62 + 14), axis='Z', segs=48, bevel=.5)
    A.lathe('torre_vento', [(0, 13), (7, 13), (7, 15), (20, 15), (21, 13.5), (21.5, 0)], 'anod',
            loc=(10, -14, 62), axis='-Y', segs=48, bevel=.5)
    A.lathe('torre_base', [(-22, 18), (42, 18)], 'anod', loc=(0, 0, 62), segs=56, bevel=1.0)
    # coronha de nogueira com buraco para o polegar
    thumb = A.hole_cut([(238, -24), (268, -12), (296, -20), (300, -44), (286, -58), (250, -54)], r=10)
    channel = A.cutter(bm_lathe([(-330, 14.5), (-20, 14.5)], 32))
    A.side('coronha', [(-322, -4), (-40, -4), (178, -4), (250, 10), (300, 20), (540, 22), (556, 16),
                       (560, -120), (544, -126), (430, -98), (322, -58), (282, -70), (272, -138), (234, -142),
                       (216, -100), (204, -64), (96, -64), (40, -50), (-40, -38), (-300, -34), (-322, -24)], 21,
           'walnut', r=8, cut=(thumb, channel), bevel=6, seg=5)
    A.side('almofada', [(556, 24), (574, 24), (578, -128), (560, -128)], 22, 'rubber', r=6, bevel=2.0)
    A.side('espacador', [(553, 22), (557, 22), (561, -124), (557, -124)], 22.2, 'polymer', bevel=.6)
    A.lathe('apoio_correia', [(0, 4.5), (5, 4.5), (6, 3)], 'steel', loc=(-260, 0, -35), axis='-Z', segs=24)
    A.lathe('apoio_correia', [(0, 4.5), (5, 4.5), (6, 3)], 'steel', loc=(470, 0, -104), axis=(0, 0, -1),
            segs=24)
    A.screw(60, -20, -21.2, r=3)
    A.screw(150, -20, -21.2, r=3)
    # guarda-mato, gatilho e carregador
    guard(A, [(104, -60), (108, -82), (122, -90), (190, -90), (200, -80), (200, -60)],
          [(116, -60), (120, -78), (128, -82), (184, -82), (190, -74), (190, -60)], t=5, mat='anod')
    trigger(A, 152, -62)
    A.side('carregador', [(38, -48), (100, -60), (102, -106), (40, -106)], 12, 'anod', r=2, bevel=1.0)
    A.side('carregador_base', [(36, -104), (104, -104), (104, -112), (36, -112)], 13, 'anod', r=2, bevel=1.0)
    A.box('retem', 104, 114, -76, -66, -14, 14, 'anod', r=1.5)
    return A


def build_dune():
    """Metralhadora ligeira: recetor oliva, tampa grafite, tambor de 24, bipé dobrado."""
    A = Arma('dune')
    port = A.cutter(bm_extrude(fillet([(40, -10), (110, -10), (110, 8), (40, 8)], 2.5), -40, -12, MAP_XZ))
    chslot = A.cutter(bm_extrude(fillet([(-100, 14), (20, 14), (20, 22), (-100, 22)], 4), -40, -14, MAP_XZ))
    A.side('recetor', [(-124, -30), (-124, 26), (-114, 34), (250, 34), (258, 28), (258, -42), (120, -42),
                       (110, -34), (-20, -34), (-30, -30)], 18, 'olive', r=2.5, cut=(port, chslot), bevel=3, seg=4)
    A.box('ferrolho', 42, 108, -8, 6, -14, 14, 'steel_dark', r=1)
    A.side('manipulo', [(-30, 14), (-14, 14), (-14, 22), (-30, 22)], 4, 'graphite', r=2, y=-20)
    A.lathe('manipulo_eixo', [(0, 4), (8, 4), (9, 0)], 'graphite', loc=(-22, -22, 18), axis='-Y', segs=20)
    for x in (-90, -50, 150, 190, 230):
        A.pin(x, -24, -18, r=2.4)
    for x in (-60, 210):
        A.pin(x, 22, -18, r=2.2)
    # tampa de alimentação e trilho
    A.side('tampa', [(-70, 34), (204, 34), (204, 44), (196, 47), (-62, 47), (-70, 42)], 19, 'graphite', r=2,
           bevel=1.0)
    A.box('tampa_trinco', 196, 210, 36, 46, -20, -18, 'graphite', r=1.5)
    A.rail('trilho', -60, 198, 47, 'graphite')
    red_dot_tube(A, 46, 70, 47 + 8.4 + 34, r=16, mat='anod')
    # guarda-mão perfurado
    holes = A.slot_cuts(-386, 4, -40, -23, 22, 9, 8, 32)
    low = A.slot_cuts(-370, -16, -40, -23, 10, 7, 8, 32)
    hg = [(-26, -20), (-18, -30), (18, -30), (26, -20), (26, 20), (18, 30), (-18, 30), (-26, 20)]
    A.sect('guarda_mao', hg, -398, -124, 'olive', r=2, cut=(holes, low), bevel=1.4)
    A.lathe('cano_interior', [(-390, 11), (-130, 11)], 'steel_dark', segs=32)
    A.sect('guarda_mao_anel', [(u * 1.08, v * 1.08) for u, v in hg], -406, -398, 'graphite', r=2)
    barrel(A, -400, -470, 11, crown=False)
    A.side('mira_frente', [(-404, 28), (-382, 28), (-386, 56), (-398, 56)], 6, 'graphite', r=2)
    A.box('mira_frente_poste', -394, -390, 54, 62, -2, 2, 'graphite', bevel=.4)
    suppressor(A, -466, 140, r=20)
    # bipé dobrado
    A.box('bipe_base', -380, -352, -40, -30, -16, 16, 'graphite', r=2)
    A.rod('bipe_perna', (-366, -14, -36), (-180, -14, -40), 5.5, 'graphite', segs=20)
    A.rod('bipe_perna2', (-366, -14, -36), (-160, -14, -40), 3.6, 'steel', segs=16)
    A.box('bipe_pe', -164, -148, -46, -34, -19, -9, 'rubber', r=3)
    # punho, guarda-mato, gatilho
    A.side('punho', [(150, -40), (198, -40), (204, -56), (212, -116), (206, -124), (172, -126), (164, -112),
                     (160, -92), (156, -76), (152, -56)], 14.5, 'polymer_grip', r=4, bevel=2.4)
    guard(A, [(96, -38), (98, -62), (106, -68), (158, -68), (162, -54), (162, -38)],
          [(106, -38), (107, -56), (112, -60), (152, -60), (154, -50), (154, -38)], t=5, mat='graphite')
    trigger(A, 128, -40)
    # tambor
    A.box('tambor_gargalo', 6, 84, -66, -36, -15, 15, 'graphite', r=3)
    drum_c = (44, 0, -124)
    A.lathe('tambor', [(-38, 22), (-41, 30), (-41, 62), (-39, 68), (-34, 71), (34, 71), (39, 68), (41, 62),
                       (41, 30), (38, 22)], 'graphite', loc=drum_c, axis='Y', segs=96, bevel=.8)
    A.lathe('tambor_aro', [(-35, 72), (-30, 72)], 'olive', loc=drum_c, axis='Y', segs=96, bevel=.6)
    A.lathe('tambor_aro', [(30, 72), (35, 72)], 'olive', loc=drum_c, axis='Y', segs=96, bevel=.6)
    A.lathe('tambor_cubo', [(0, 22), (6, 22), (8, 18), (8, 0)], 'olive', loc=(44, -38, -124), axis='-Y', segs=48)
    A.box('tambor_chave', 44 - 22, 44 + 22, -128, -120, -50, -44, 'graphite', r=3)
    for k in range(10):
        a = 2 * math.pi * k / 10
        rot = Matrix.Rotation(-a, 3, 'Y')
        A.make('tambor_nervura', bm_extrude(fillet([(30, -2.2), (60, -2.2), (60, 2.2), (30, 2.2)], 1.5), -43, -40,
                                                   MAP_XZ), 'graphite', bevel=.6, loc=drum_c, rot=rot)
    # coronha em esqueleto
    hole = A.hole_cut([(300, 10), (470, 14), (478, -56), (440, -30), (316, -14)], r=8)
    A.side('coronha', [(256, 30), (500, 30), (514, 24), (518, -82), (506, -90), (480, -90), (420, -42),
                       (300, -30), (256, -40)], 17, 'graphite', r=6, cut=(hole,), bevel=1.8)
    A.side('almofada', [(514, 32), (528, 32), (528, -92), (514, -92)], 18, 'rubber', r=6, bevel=2.0)
    A.box('coronha_apoio', 300, 470, 30, 40, -14, 14, 'graphite', r=4)
    return A


def build_northwind():
    """Pistola-metralhadora compacta: recetor azul-petróleo, carregador no punho, coronha de arame."""
    A = Arma('northwind')
    port = A.cutter(bm_extrude(fillet([(20, -6), (80, -6), (80, 12), (20, 12)], 2), -40, -12, MAP_XZ))
    A.side('recetor', [(-104, -26), (-104, 22), (-94, 30), (166, 30), (174, 22), (174, -30), (96, -30),
                       (88, -26)], 16, 'petrol', r=2.5, cut=(port,), bevel=3, seg=4)
    A.box('ferrolho', 22, 78, -4, 10, -12, 12, 'steel_dark', r=1)
    A.lathe('manipulo', [(0, 5), (10, 5), (12, 6.5), (16, 6.5), (17, 0)], 'anod', loc=(-70, -16, 16), axis='-Y',
            segs=24)
    A.box('ranhura_manipulo', -100, -40, 12, 20, -16.8, -15.4, 'anod', r=3, bevel=.4)
    for x in (-80, 110, 150):
        A.pin(x, -18, -16, r=2.3)
    A.rail('trilho', -96, 166, 30, 'anod')
    holo_sight(A, 24, 36.6, scale=.86)
    # guarda-mão curto com ranhuras
    slots = A.slot_cuts(-180, 0, -40, -17.5, 16, 6, 3, 26)
    A.sect('guarda_mao', [(-19, -18), (-13, -24), (13, -24), (19, -18), (19, 18), (13, 24), (-13, 24),
                          (-19, 18)], -190, -104, 'anod', r=2, cut=(slots,), bevel=1.2)
    A.rail('trilho_inf', -186, -110, -24, 'anod', flip=True)
    A.side('batente', [(-130, -32), (-112, -32), (-114, -58), (-122, -62), (-130, -56)], 8, 'polymer_grip', r=3,
           bevel=1.4)
    barrel(A, -186, -200, 7.5, crown=False)
    suppressor(A, -196, 170, r=22)
    # punho com carregador
    A.side('punho', [(36, -28), (92, -28), (98, -40), (112, -124), (104, -130), (66, -130), (58, -118),
                     (54, -96), (48, -76), (42, -50)], 15, 'polymer_grip', r=4, bevel=2.2)
    A.side('carregador', [(68, -126), (106, -126), (110, -210), (104, -218), (72, -218), (66, -210)], 11,
           'anod', r=2, bevel=1.0)
    A.side('carregador_base', [(64, -214), (112, -214), (112, -224), (64, -224)], 12.5, 'polymer', r=2.5)
    A.box('retem', 96, 106, -114, -104, -16.5, -14, 'anod', r=1.5)
    guard(A, [(-10, -28), (-8, -52), (0, -58), (44, -58), (46, -28)],
          [(0, -28), (1, -46), (6, -50), (40, -50), (40, -28)], t=5, mat='petrol')
    trigger(A, 20, -30)
    A.side('seletor', [(100, -10), (120, -6), (122, 0), (102, -4)], 1.4, 'steel_dark', r=1.5, y=-16.4, bevel=.4)
    # coronha rebatível de arame
    A.box('dobradica', 172, 192, -24, 24, -12, 12, 'anod', r=3)
    A.rod('arame_sup', (186, 0, 14), (380, 0, 14), 5, 'anod', segs=20)
    A.rod('arame_inf', (186, 0, -16), (380, 0, -46), 5, 'anod', segs=20)
    A.side('coronha_placa', [(370, 26), (390, 26), (392, -64), (372, -64)], 16, 'polymer', r=5, bevel=1.6)
    A.side('almofada', [(388, 28), (398, 28), (400, -66), (390, -66)], 17, 'rubber', r=4, bevel=1.6)
    return A


def build_basalt():
    """Espingarda de bomba: recetor de óxido negro, telha e coronha de madeira, tubo de carregador."""
    A = Arma('basalt')
    port = A.cutter(bm_extrude(fillet([(28, -6), (112, -6), (112, 16), (28, 16)], 3), -40, -12, MAP_XZ))
    A.side('recetor', [(-62, -40), (-62, 22), (-52, 27), (186, 27), (204, 16), (210, -8), (204, -40)], 17,
           'oxide', r=3, cut=(port,), bevel=3, seg=4)
    A.box('ferrolho', 30, 110, -4, 14, -14, 14, 'steel_dark', r=1.5)
    A.pin(10, -28, -17, r=3)
    A.pin(150, -28, -17, r=3)
    A.box('rebordo', -54, 190, 27, 31, -7, 7, 'oxide', r=1.5)
    A.side('mira_fantasma', [(160, 30), (184, 30), (184, 44), (178, 48), (166, 48), (160, 44)], 8, 'oxide', r=2)
    # grupo do gatilho
    A.side('grupo_gatilho', [(84, -40), (196, -40), (196, -48), (186, -54), (92, -52)], 15, 'polymer', r=3)
    guard(A, [(96, -46), (98, -70), (108, -76), (160, -76), (166, -60), (168, -46)],
          [(106, -46), (108, -64), (114, -68), (154, -68), (158, -58), (158, -46)], t=5, mat='polymer')
    trigger(A, 130, -48)
    A.lathe('seguranca', [(0, 4), (2, 4), (2.5, 0)], 'steel', loc=(186, -15.5, -46), axis='-Y', segs=20)
    # cano com fita ventilada e ponto de mira
    A.lathe('cano', [(-58, 13), (-80, 13), (-84, 11.5), (-574, 11.5), (-576, 10), (-576, 7), (-572, 7)],
            'oxide', segs=56, bevel=.6)
    A.box('fita', -560, -60, 11, 14, -4, 4, 'oxide', bevel=.4)
    A.box('fita_topo', -560, -60, 18, 20, -4.5, 4.5, 'oxide', bevel=.4)
    A.box('fita_poste', -556, -553, 13.5, 18.5, -3, 3, 'oxide', bevel=.3, array=(25, (20, 0, 0)))
    A.lathe('ponto', [(0, 0), (.5, 2.6), (2.5, 3), (4.5, 2.6), (5, 0)], 'steel', loc=(-566, 0, 20), axis='Z',
            segs=20, bevel=0)
    # tubo do carregador
    A.lathe('tubo', [(-60, 11.5), (-470, 11.5)], 'oxide', loc=(0, 0, -26), segs=48)
    A.lathe('tampa_tubo', [(-466, 13), (-490, 13), (-494, 11), (-494, 0)], 'oxide', loc=(0, 0, -26), segs=48,
            bevel=.6)
    A.sect('bracadeira', [(-15, -40), (15, -40), (15, 14), (-15, 14)], -450, -438, 'oxide', r=5)
    A.screw(-444, -12, -15, r=2.4)
    # telha de bomba em madeira com ranhuras
    grooves = A.cutter(bm_extrude(fillet([(0, -60), (3.2, -60), (3.2, 40), (0, 40)], 0), -40, -17.5, MAP_XZ),
                       loc=(-318, 0, 0), array=(12, (12, 0, 0)))
    A.sect('telha', [(-18, -46), (18, -46), (24, -34), (24, -6), (18, 6), (-18, 6), (-24, -6), (-24, -34)],
           -330, -168, 'walnut', r=5, cut=(grooves,), bevel=3, seg=3)
    # coronha de madeira
    A.side('coronha', [(204, 20), (250, 14), (540, 4), (556, 0), (560, -122), (544, -128), (420, -92),
                       (300, -60), (240, -48), (204, -42)], 20, 'walnut', r=8, bevel=6, seg=5)
    A.side('almofada', [(556, 2), (574, 2), (578, -130), (560, -130)], 21, 'rubber', r=6, bevel=2.0)
    A.lathe('apoio_correia', [(0, 4.5), (5, 4.5), (6, 3)], 'steel', loc=(470, 0, -100), axis=(0, 0, -1),
            segs=24)
    return A


BUILDERS = {'breaker': build_breaker, 'ember': build_ember, 'brine': build_brine, 'crag': build_crag,
            'dune': build_dune, 'northwind': build_northwind, 'basalt': build_basalt}


# ---------------------------------------------------------------------------------------------
# Materiais PBR
# ---------------------------------------------------------------------------------------------
def srgb(*c):
    return tuple(((v / 255) / 12.92 if v / 255 <= .04045 else ((v / 255 + .055) / 1.055) ** 2.4) for v in c)


# base (linear), metálico, rugosidade, tipo
FINISH = {
    'polymer': (srgb(33, 33, 35), 0.0, .4, 'poly'),
    'polymer_grip': (srgb(20, 20, 21), 0.0, .62, 'grip'),
    'rubber': (srgb(14, 14, 15), 0.0, .85, 'poly'),
    'anod': (srgb(50, 51, 54), .75, .32, 'metal'),
    'graphite': (srgb(60, 61, 63), .35, .42, 'metal'),
    'steel': (srgb(150, 150, 152), 1.0, .24, 'steel'),
    'steel_dark': (srgb(46, 46, 48), 1.0, .3, 'steel'),
    'stainless': (srgb(170, 170, 172), 1.0, .2, 'steel'),
    'supp': (srgb(26, 26, 27), .5, .5, 'metal'),
    'fde': (srgb(150, 120, 86), 0.0, .56, 'paint'),
    'olive': (srgb(88, 94, 64), .1, .52, 'paint'),
    'petrol': (srgb(44, 76, 88), .45, .4, 'paint'),
    'basalt': (srgb(42, 40, 38), 0.0, .46, 'poly'),
    'oxide': (srgb(36, 33, 31), .85, .34, 'metal'),
    'walnut': (srgb(96, 50, 24), 0.0, .38, 'wood'),
    'lens': (srgb(4, 10, 24), 0.0, .03, 'lens'),
}

MATS = {}
CFG = {}


def saturate(c, k):
    h, s, v = colorsys.rgb_to_hsv(*c)
    return colorsys.hsv_to_rgb(h, min(1, s * k), v)


def build_material(key, cfg):
    base, metal, rough, kind = FINISH[key]
    m = MATS.get(key) or bpy.data.materials.new('M_' + key)
    MATS[key] = m
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    N, L = nt.nodes, nt.links
    out = N.new('ShaderNodeOutputMaterial')
    bsdf = N.new('ShaderNodeBsdfPrincipled')
    L.new(bsdf.outputs[0], out.inputs[0])
    sat = cfg['sat'] if kind in ('paint', 'wood') else 1.0
    base = saturate(base, sat)
    rough_mul = cfg['rough_metal'] if kind in ('metal', 'steel') else cfg['rough_poly']
    rough = min(1, rough * rough_mul)
    bsdf.inputs['Metallic'].default_value = metal
    tc = N.new('ShaderNodeTexCoord')
    # variação de rugosidade
    nz = N.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = 38
    nz.inputs['Detail'].default_value = 6
    L.new(tc.outputs['Object'], nz.inputs['Vector'])
    mr = N.new('ShaderNodeMapRange')
    mr.inputs['To Min'].default_value = rough * (1 - cfg['rough_var'])
    mr.inputs['To Max'].default_value = min(1, rough * (1 + cfg['rough_var']))
    mr.inputs['From Min'].default_value = .3
    mr.inputs['From Max'].default_value = .7
    L.new(nz.outputs['Fac'], mr.inputs['Value'])
    rough_out = mr.outputs[0]
    color_out = None
    # cor base
    if kind == 'wood':
        wave = N.new('ShaderNodeTexNoise')
        wave.inputs['Scale'].default_value = 1.0
        wave.inputs['Detail'].default_value = 9
        wave.inputs['Roughness'].default_value = .62
        wave.inputs['Distortion'].default_value = .6
        mp = N.new('ShaderNodeMapping')
        mp.inputs['Scale'].default_value = (5, 90, 90)
        L.new(tc.outputs['Object'], mp.inputs['Vector'])
        L.new(mp.outputs[0], wave.inputs['Vector'])
        ramp = N.new('ShaderNodeValToRGB')
        dark = saturate(srgb(30, 13, 6), sat)
        light = base
        hi = saturate(srgb(150, 86, 42), sat)
        els = ramp.color_ramp.elements
        els[0].color = (*dark, 1)
        els[0].position = .3
        els[1].color = (*hi, 1)
        els[1].position = .78
        e = els.new(.52)
        e.color = (*light, 1)
        L.new(wave.outputs['Fac'], ramp.inputs['Fac'])
        color_out = ramp.outputs['Color']
        bsdf.inputs['Coat Weight'].default_value = .55 * cfg['coat']
        bsdf.inputs['Coat Roughness'].default_value = .18
    elif kind == 'lens':
        bsdf.inputs['Specular IOR Level'].default_value = 1.0
        bsdf.inputs['Coat Weight'].default_value = 1.0
        bsdf.inputs['Coat Roughness'].default_value = .02
        try:
            bsdf.inputs['Thin Film Thickness'].default_value = 420
            bsdf.inputs['Thin Film IOR'].default_value = 1.38
        except KeyError:
            pass
        bsdf.inputs['Emission Color'].default_value = (.05, .32, .72, 1)
        bsdf.inputs['Emission Strength'].default_value = .55 * cfg['lens']
    else:
        rgb = N.new('ShaderNodeRGB')
        rgb.outputs[0].default_value = (*base, 1)
        color_out = rgb.outputs[0]
    # desgaste das arestas (bevel do shader contra a normal real)
    if kind in ('metal', 'paint', 'poly', 'grip', 'wood') and cfg['wear'] > 0:
        bev = N.new('ShaderNodeBevel')
        bev.inputs['Radius'].default_value = .0012
        geo = N.new('ShaderNodeNewGeometry')
        dot = N.new('ShaderNodeVectorMath')
        dot.operation = 'DOT_PRODUCT'
        L.new(bev.outputs['Normal'], dot.inputs[0])
        L.new(geo.outputs['Normal'], dot.inputs[1])
        edge = N.new('ShaderNodeMapRange')
        edge.inputs['From Min'].default_value = .995
        edge.inputs['From Max'].default_value = .93
        L.new(dot.outputs['Value'], edge.inputs['Value'])
        brk = N.new('ShaderNodeTexNoise')
        brk.inputs['Scale'].default_value = 160
        brk.inputs['Detail'].default_value = 8
        L.new(tc.outputs['Object'], brk.inputs['Vector'])
        brm = N.new('ShaderNodeMapRange')
        brm.inputs['From Min'].default_value = .42
        brm.inputs['From Max'].default_value = .58
        L.new(brk.outputs['Fac'], brm.inputs['Value'])
        mul = N.new('ShaderNodeMath')
        mul.operation = 'MULTIPLY'
        L.new(edge.outputs[0], mul.inputs[0])
        L.new(brm.outputs[0], mul.inputs[1])
        amt = N.new('ShaderNodeMath')
        amt.operation = 'MULTIPLY'
        amt.use_clamp = True
        amt.inputs[1].default_value = cfg['wear'] * (.3 if kind in ('poly', 'grip') else 1.0)
        L.new(mul.outputs[0], amt.inputs[0])
        if kind in ('metal', 'paint'):
            worn = srgb(150, 150, 150) if kind == 'metal' else srgb(120, 116, 108)
        elif kind == 'wood':
            worn = saturate(srgb(140, 82, 44), sat)
        else:
            worn = srgb(70, 70, 72)
        mix = N.new('ShaderNodeMix')
        mix.data_type = 'RGBA'
        L.new(amt.outputs[0], mix.inputs[0])
        L.new(color_out, mix.inputs[6])
        mix.inputs[7].default_value = (*worn, 1)
        color_out = mix.outputs[2]
        if kind in ('metal', 'paint'):
            mm = N.new('ShaderNodeMix')
            mm.data_type = 'FLOAT'
            L.new(amt.outputs[0], mm.inputs[0])
            mm.inputs[2].default_value = metal
            mm.inputs[3].default_value = 1.0
            L.new(mm.outputs[0], bsdf.inputs['Metallic'])
            rr = N.new('ShaderNodeMix')
            rr.data_type = 'FLOAT'
            L.new(amt.outputs[0], rr.inputs[0])
            L.new(rough_out, rr.inputs[2])
            rr.inputs[3].default_value = .22
            rough_out = rr.outputs[0]
    if color_out is not None:
        L.new(color_out, bsdf.inputs['Base Color'])
    else:
        bsdf.inputs['Base Color'].default_value = (*base, 1)
    L.new(rough_out, bsdf.inputs['Roughness'])
    # micro-relevo
    if kind in ('grip',):
        vor = N.new('ShaderNodeTexVoronoi')
        vor.inputs['Scale'].default_value = 420
        L.new(tc.outputs['Object'], vor.inputs['Vector'])
        bump = N.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = .55
        bump.inputs['Distance'].default_value = .0006
        L.new(vor.outputs['Distance'], bump.inputs['Height'])
        L.new(bump.outputs['Normal'], bsdf.inputs['Normal'])
    elif kind in ('poly', 'paint', 'metal'):
        fine = N.new('ShaderNodeTexNoise')
        fine.inputs['Scale'].default_value = 900
        fine.inputs['Detail'].default_value = 2
        L.new(tc.outputs['Object'], fine.inputs['Vector'])
        bump = N.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = .12 if kind != 'metal' else .05
        bump.inputs['Distance'].default_value = .0002
        L.new(fine.outputs['Fac'], bump.inputs['Height'])
        L.new(bump.outputs['Normal'], bsdf.inputs['Normal'])
    elif kind == 'steel':
        brush = N.new('ShaderNodeTexNoise')
        brush.inputs['Scale'].default_value = 400
        mp = N.new('ShaderNodeMapping')
        mp.inputs['Scale'].default_value = (.04, 1, 1)
        L.new(tc.outputs['Object'], mp.inputs['Vector'])
        L.new(mp.outputs[0], brush.inputs['Vector'])
        bump = N.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = .08
        bump.inputs['Distance'].default_value = .0002
        L.new(brush.outputs['Fac'], bump.inputs['Height'])
        L.new(bump.outputs['Normal'], bsdf.inputs['Normal'])
    return m


def build_materials(cfg):
    for key in FINISH:
        build_material(key, cfg)


# ---------------------------------------------------------------------------------------------
# Propostas de render
# ---------------------------------------------------------------------------------------------
BASE_CFG = dict(sat=1.0, rough_metal=1.0, rough_poly=1.0, rough_var=.22, wear=.35, coat=1.0, lens=1.0,
                key=1.0, rim=1.0, rim_low=1.0, fill=1.0, env=1.0, warm=0.0)
PROPOSTAS = {
    'fiel': dict(),
    'contorno': dict(rim=4.5, rim_low=3.0, key=.55, fill=.4, env=.7),
    'polido': dict(rough_metal=.22, rough_poly=.55, rough_var=.08, env=3.2, coat=1.6, wear=.2),
    'saturado': dict(sat=1.65, warm=.12, key=1.05, wear=.3),
    'desgaste': dict(wear=3.0, rough_metal=1.25, rough_poly=1.15, rough_var=.5, coat=.4, lens=.7),
}


def setup_scene(samples, width):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    prefs = bpy.context.preferences.addons['cycles'].preferences
    device = 'CPU'
    for kind in ('OPTIX', 'CUDA'):
        try:
            prefs.compute_device_type = kind
            prefs.get_devices()
            gpus = [d for d in prefs.devices if d.type == kind]
            if gpus:
                for d in prefs.devices:
                    d.use = d.type == kind
                device = 'GPU'
                break
        except Exception:
            continue
    sc.cycles.device = device
    sc.cycles.samples = samples
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = .02
    sc.cycles.use_denoising = True
    try:
        sc.cycles.denoiser = 'OPTIX' if device == 'GPU' else 'OPENIMAGEDENOISE'
    except Exception:
        pass
    sc.cycles.max_bounces = 6
    sc.cycles.glossy_bounces = 4
    sc.cycles.transparent_max_bounces = 8
    sc.render.film_transparent = True
    sc.render.resolution_x = width
    sc.render.resolution_y = width // 2
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGBA'
    sc.render.image_settings.color_depth = '8'
    sc.view_settings.view_transform = 'AgX'
    for look in ('AgX - Punchy', 'Punchy'):
        try:
            sc.view_settings.look = look
            break
        except TypeError:
            continue
    sc.view_settings.exposure = 0
    print('[icones] dispositivo', device)
    return device


def setup_world(cfg):
    w = bpy.data.worlds.get('estudio') or bpy.data.worlds.new('estudio')
    bpy.context.scene.world = w
    w.use_nodes = True
    nt = w.node_tree
    nt.nodes.clear()
    N, L = nt.nodes, nt.links
    out = N.new('ShaderNodeOutputWorld')
    bg = N.new('ShaderNodeBackground')
    L.new(bg.outputs[0], out.inputs[0])
    tc = N.new('ShaderNodeTexCoord')
    sep = N.new('ShaderNodeSeparateXYZ')
    L.new(tc.outputs['Generated'], sep.inputs[0])
    # estúdio procedural: teto claro difuso, faixa de luz atrás, chão escuro
    ramp = N.new('ShaderNodeValToRGB')
    els = ramp.color_ramp.elements
    els[0].position = .0
    els[0].color = (.004, .004, .005, 1)
    els[1].position = 1.0
    els[1].color = (.9, .92, .95, 1)
    e = els.new(.48)
    e.color = (.02, .02, .022, 1)
    e = els.new(.62)
    e.color = (.18, .18, .19, 1)
    e = els.new(.8)
    e.color = (.55, .56, .58, 1)
    L.new(sep.outputs['Z'], ramp.inputs['Fac'])
    L.new(ramp.outputs[0], bg.inputs['Color'])
    bg.inputs['Strength'].default_value = .22 * cfg['env']


LIGHTS = {}


def area(name, loc, target, size, size_y, energy, color=(1, 1, 1)):
    ld = bpy.data.lights.get(name) or bpy.data.lights.new(name, 'AREA')
    ld.shape = 'RECTANGLE'
    ld.size = size
    ld.size_y = size_y
    ld.energy = energy
    ld.color = color
    ob = bpy.data.objects.get(name)
    if not ob:
        ob = bpy.data.objects.new(name, ld)
        bpy.context.scene.collection.objects.link(ob)
    ob.location = Vector(loc)
    d = Vector(target) - Vector(loc)
    ob.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    LIGHTS[name] = ob
    return ob


def setup_lights(cfg, c, L):
    """Luz de produto: key suave por cima, rim forte por trás, fill fraco e ressalto vermelho da tira."""
    k = L / 1.0
    warm = cfg['warm']
    key_col = (1, 1 - .25 * warm, 1 - .5 * warm)
    area('key', c + Vector((-.1 * k, -.3 * k, 1.3 * k)), c, 1.4 * k, .7 * k, 210 * k * k * cfg['key'], key_col)
    area('rim', c + Vector((0, 1.0 * k, .55 * k)), c + Vector((0, 0, .02)), 2.6 * k, .12 * k,
         520 * k * k * cfg['rim'], (1, .97, .94))
    area('rim_low', c + Vector((0, .9 * k, -.6 * k)), c, 2.4 * k, .15 * k, 140 * k * k * cfg['rim_low'],
         (1, .12, .1))
    area('fill', c + Vector((.4 * k, -1.6 * k, .1 * k)), c, 2.6 * k, 1.6 * k, 10 * k * k * cfg['fill'],
         (.92, .95, 1))
    # faixa de reflexo rasante por cima: só apanha os topos e os bevels superiores
    area('strip', c + Vector((0, -.15 * k, .9 * k)), c, 2.8 * k, .05 * k, 60 * k * k * cfg['key'], (1, 1, 1))
    area('kick', c + Vector((1.1 * k, .5 * k, .35 * k)), c, .6 * k, .6 * k, 60 * k * k * cfg['rim'],
         (1, 1, 1))


def visible_objects(A):
    return [o for o in A.coll.objects if o.type == 'MESH' and not o.get('corte')]


def bbox(A):
    dg = bpy.context.evaluated_depsgraph_get()
    lo = Vector((1e9, 1e9, 1e9))
    hi = -lo
    for o in visible_objects(A):
        ev = o.evaluated_get(dg)
        for v in ev.bound_box:
            w = ev.matrix_world @ Vector(v)
            lo = Vector(map(min, lo, w))
            hi = Vector(map(max, hi, w))
    return lo, hi


def camera_for(A, pitch=9.0, yaw=-6.0):
    cam = bpy.data.objects.get('camara')
    if not cam:
        cd = bpy.data.cameras.new('camara')
        cam = bpy.data.objects.new('camara', cd)
        bpy.context.scene.collection.objects.link(cam)
    bpy.context.scene.camera = cam
    lo, hi = bbox(A)
    c = (lo + hi) / 2
    size = hi - lo
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = max(size.x, size.z * 2) * 1.14
    cam.data.clip_start = .01
    cam.data.clip_end = 20
    rot = Euler((math.radians(90 - pitch), 0, math.radians(yaw)))
    fwd = rot.to_matrix() @ Vector((0, 0, -1))
    cam.location = c - fwd * 4
    cam.rotation_euler = rot
    return c, max(size.x, .25)


def solo(A, armas):
    for B in armas.values():
        B.coll.hide_render = B is not A
        B.coll.hide_viewport = B is not A


def export_glb(A, folder):
    bpy.ops.object.select_all(action='DESELECT')
    objs = visible_objects(A)
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    path = os.path.join(folder, 'SM_Arma_%s.glb' % A.id.capitalize())
    bpy.ops.export_scene.gltf(filepath=path, export_format='GLB', use_selection=True, export_apply=True,
                              export_yup=True)
    return path


def crop_png(path, width=1024, margin=24):
    """Recorta o PNG ao alfa e volta a guardá-lo com margem uniforme e largura fixa."""
    import numpy as np
    img = bpy.data.images.load(path, check_existing=False)
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(h, w, 4)
    ys, xs = np.nonzero(px[:, :, 3] > .004)
    if not len(xs):
        bpy.data.images.remove(img)
        return
    x0, x1, y0, y1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
    s = (width - 2 * margin) / (x1 - x0)
    m = int(math.ceil(margin / s))
    x0, x1, y0, y1 = max(0, x0 - m), min(w, x1 + m), max(0, y0 - m), min(h, y1 + m)
    crop = np.ascontiguousarray(px[y0:y1, x0:x1])
    out = bpy.data.images.new('corte', x1 - x0, y1 - y0, alpha=True)
    out.alpha_mode = 'STRAIGHT'
    out.pixels.foreach_set(crop.ravel())
    out.scale(width, max(1, round((y1 - y0) * width / (x1 - x0))))
    out.filepath_raw = path
    out.file_format = 'PNG'
    out.save()
    bpy.data.images.remove(img)
    bpy.data.images.remove(out)


def main():
    t0 = time.time()
    renders = arg('--renders')
    glb = arg('--glb')
    blend = arg('--blend')
    samples = int(arg('--samples', '96'))
    width = int(arg('--largura', '2000'))
    props = (arg('--props') or ','.join(PROPOSTAS)).split(',')
    wanted = (arg('--armas') or ','.join(BUILDERS)).split(',')

    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    cfg = dict(BASE_CFG)
    build_materials(cfg)
    armas = {k: BUILDERS[k]() for k in wanted}
    print('[icones] modelação %.1fs' % (time.time() - t0))
    setup_scene(samples, width)
    if glb:
        os.makedirs(glb, exist_ok=True)
        for A in armas.values():
            solo(A, armas)
            print('[icones] glb', export_glb(A, glb))
    if blend:
        bpy.ops.wm.save_as_mainfile(filepath=blend)
    if not renders:
        return
    times = {}
    for p in props:
        cfg = dict(BASE_CFG)
        cfg.update(PROPOSTAS[p])
        build_materials(cfg)
        setup_world(cfg)
        os.makedirs(os.path.join(renders, p), exist_ok=True)
        for k, A in armas.items():
            solo(A, armas)
            c, L = camera_for(A)
            setup_lights(cfg, c, max(L, .55))
            t = time.time()
            bpy.context.scene.render.filepath = os.path.join(renders, p, k + '.png')
            bpy.ops.render.render(write_still=True)
            crop_png(bpy.context.scene.render.filepath)
            times[p + '/' + k] = time.time() - t
            print('[icones] render %s/%s %.1fs' % (p, k, times[p + '/' + k]))
    print('[icones] total %.1fs, renders %.1fs' % (time.time() - t0, sum(times.values())))


if __name__ == '__main__':
    main()
