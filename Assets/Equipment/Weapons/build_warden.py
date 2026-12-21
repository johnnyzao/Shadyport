# Shadyport · Warden: espingarda de assalto tipo carabina M4 (Blender 4.5, Cycles).
#
# Reutiliza a geometria, os materiais e o estúdio de build_icon_models.py. Cinco propostas da
# mesma arma (configurações de peças e acabamento), renderizadas no acabamento aprovado
# «Desgaste" e exportadas em GLB para a loja 3D.
#
#   blender -b --factory-startup -P build_warden.py -- --renders DIR [--glb DIR] [--blend F]
#           [--props standard,desert,...] [--samples 96] [--largura 2000] [--vistas]
#
# Coordenadas em mm: o cano aponta para -X, o eixo do cano fica em z=0 e o lado visível é o -Y.
import os, sys, math, time, json, importlib.util
from mathutils import Vector, Matrix

AQUI = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location('modelar_icones', os.path.join(AQUI, 'build_icon_models.py'))
M = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(M)
import bpy

Arma, fillet, bm_extrude, bm_lathe, MAP_XZ, MAP_YZ = M.Arma, M.fillet, M.bm_extrude, M.bm_lathe, M.MAP_XZ, M.MAP_YZ
srgb = M.srgb

# Acabamentos próprios do Warden (fora do Sal & Cobalto, a pedido do jogador).
M.FINISH.update({
    'ar_black': (srgb(28, 29, 31), .7, .36, 'metal'),          # anodizado preto tipo III
    'ar_parkerized': (srgb(38, 39, 37), .55, .5, 'metal'),     # fosfatado das peças de aço
    'fde_poly': (srgb(156, 128, 92), 0.0, .58, 'poly'),        # polímero terra escura
    'fde_cerakote': (srgb(146, 118, 84), .1, .5, 'paint'),
    'od_poly': (srgb(84, 88, 62), 0.0, .58, 'poly'),           # verde-oliva
    'mag_alu': (srgb(52, 53, 50), .6, .46, 'metal'),           # carregador de alumínio fosfatado
    'grey_poly': (srgb(62, 64, 66), 0.0, .55, 'poly'),
})


# ---------------------------------------------------------------------------------------------
# Peças
# ---------------------------------------------------------------------------------------------
RAIL_TOP = 30.4  # topo dos dentes do trilho do recetor (22 + 8.4)


def side_rail(A, name, x0, x1, y, mat, s=-1, half=10.6, pitch=10.0):
    """Trilho picatinny lateral, com os dentes virados para s*Y (s=-1: lado visível)."""
    base = [(0, -8), (0, 8), (2.6 * s, 8), (4.2 * s, half), (5.6 * s, half), (5.6 * s, -half), (4.2 * s, -half),
            (2.6 * s, -8)]
    base = [(y + u, v) for u, v in base]
    A.sect(name + '_base', base, x0, x1, mat, bevel=.35, seg=2)
    n = max(1, int((x1 - x0 - 3) // pitch))
    tooth = [(5.4 * s, -half + .9), (5.4 * s, half - .9), (8.4 * s, half - .4), (8.4 * s, -half + .4)]
    tooth = [(y + u, v) for u, v in tooth]
    x = x0 + (x1 - x0 - (n - 1) * pitch - 5.2) / 2
    A.sect(name + '_dentes', tooth, x, x + 5.2, mat, bevel=.45, seg=2, array=(n, (pitch, 0, 0)))


def upper(A, mat, flat_top=True):
    port = A.cutter(bm_extrude(fillet([(42, -5), (104, -5), (104, 11), (42, 11)], 2), -30, -9.5, MAP_XZ))
    top = 22
    A.side('recetor_sup', [(-22, -14), (176, -14), (176, 17), (168, top), (-22, top)], 13, mat, r=1.5,
           cut=(port,), bevel=2.0, seg=4)
    A.box('ferrolho', 40, 106, -6, 12, -10.5, 10.5, 'ar_parkerized', r=1)
    A.box('ferrolho_ranhura', 60, 92, 1, 4, -11.2, -9, 'ar_parkerized', r=.8, bevel=.3)
    A.box('tampa_porta', 42, 104, -14.5, -9.5, -14, -12, mat, r=1, bevel=.4)
    for x in range(48, 100, 8):
        A.box('tampa_nervura', x, x + 3, -13.6, -10.4, -14.6, -13.6, mat, r=.6, bevel=.3)
    # deflector de cápsulas
    A.side('deflector', [(104, -6), (122, -6), (124, 16), (108, 14)], 4, mat, r=3, y=-15, bevel=1.0)
    # assistente de fecho clássico, em lágrima
    A.side('assist_caixa', [(112, 2), (152, 2), (152, 20), (122, 21)], 4.5, mat, r=4, y=-14.5, bevel=1.0)
    A.lathe('assist', [(150, 0), (150, 6.8), (157, 6.8), (158.5, 6), (159, 0)], 'ar_parkerized',
            loc=(0, -17, 11), segs=32)
    # manípulo de armar em T
    A.box('manipulo', 170, 190, 15, 21.5, -9, 9, mat, r=1.5)
    A.box('manipulo_asa', 182, 192, 13, 22, -19, 19, mat, r=2)
    A.box('manipulo_trinco', 184, 192, 14, 21, -22, -19, mat, r=1.2)
    if flat_top:
        A.rail('trilho', -22, 168, top, mat)
    # anel do cano (barrel nut) visível entre recetor e guarda-mão
    A.lathe('porca_cano', [(-22, 17), (-34, 17)], mat, segs=40, bevel=.6)


def lower(A, mat, grip_mat, mag_mat, mag='stanag'):
    A.side('recetor_inf', [(-14, -14), (164, -14), (168, -20), (166, -34), (122, -34), (110, -29), (64, -29),
                           (63, -60), (58, -66), (-6, -66), (-14, -58), (-14, -30)], 11.5, mat, r=2.5, bevel=2.0,
           seg=4)
    A.box('poco', -16, 64, -70, -58, -13.5, 13.5, mat, r=2.5, bevel=1.0)
    A.side('poco_alargado', [(-16, -58), (-6, -58), (-10, -70), (-18, -72)], 13.5, mat, r=2, bevel=.8)
    A.lathe('retem_carregador', [(0, 5), (3, 5), (3.5, 4), (3.8, 0)], 'ar_parkerized', loc=(68, -11.5, -40),
            axis='-Y', segs=24)
    A.side('retem_ferrolho', [(40, -24), (58, -24), (58, -18), (44, -16)], 1.2, mat, r=1, y=-12.5, bevel=.4)
    A.side('pivo_frente', [(-20, -16), (-8, -16), (-8, -26), (-20, -26)], 7, mat, r=3, bevel=.8)
    for x, z, r in ((-4, -22, 2.4), (150, -22, 2.4), (84, -24, 2), (104, -24, 2)):
        A.pin(x, z, -11.5, r=r)
    A.side('seletor', [(128, -22), (146, -18), (148, -14), (130, -16)], 1.4, 'ar_parkerized', r=1.5, y=-12.8,
           bevel=.4)
    A.lathe('seletor_eixo', [(0, 4.5), (1.5, 4.5), (2, 0)], 'ar_parkerized', loc=(134, -12.2, -20), axis='-Y',
            segs=20)
    M.guard(A, [(62, -28), (64, -50), (72, -54), (122, -54), (128, -36), (128, -28)],
            [(70, -26), (71, -45), (75, -48), (118, -48), (121, -38), (121, -26)], t=5, mat=mat)
    M.trigger(A, 92, -29, mat='ar_parkerized')
    # punho A2 com apoio de dedo e escamas
    A.side('punho', [(118, -32), (164, -32), (168, -44), (190, -104), (188, -112), (160, -116), (151, -108),
                     (146, -94), (141, -88), (142, -80), (136, -70), (127, -54), (121, -44)],
           13, grip_mat, r=4, bevel=3.0, seg=4)
    # carregador
    if mag == 'stanag':
        front, back = [], []
        for i in range(11):
            t = i / 10
            z = -60 - 122 * t
            front.append((-8 - 26 * t ** 1.35, z))
            back.append((54 - 20 * t ** 1.35, z))
        body = front + [(front[-1][0] - 1, front[-1][1] - 6), (back[-1][0] + 2, back[-1][1] - 6)] + back[::-1]
        A.side('carregador', body, 11, mag_mat, r=1.5, bevel=1.0)
        # painéis estampados e base
        t0, t1 = .18, .86
        pan = []
        for i in range(9):
            t = t0 + (t1 - t0) * i / 8
            pan.append((-8 - 26 * t ** 1.35 + 9, -60 - 122 * t))
        for i in range(8, -1, -1):
            t = t0 + (t1 - t0) * i / 8
            pan.append((54 - 20 * t ** 1.35 - 9, -60 - 122 * t))
        A.side_y('carregador_painel', pan, -12, 12, mag_mat, r=4, bevel=.8)
        fx, bx = front[-1][0], back[-1][0]
        A.side('carregador_base', [(fx - 3, -184), (bx + 4, -184), (bx + 4, -194), (fx - 3, -194)], 13.5,
               'polymer', r=2.5, bevel=1.0)
    else:  # carregador de polímero com janela e nervuras (PMAG)
        front, back = [], []
        for i in range(11):
            t = i / 10
            z = -60 - 124 * t
            front.append((-8 - 27 * t ** 1.35, z))
            back.append((54 - 21 * t ** 1.35, z))
        body = front + [(front[-1][0] - 3, front[-1][1] - 3), (front[-1][0] - 2, front[-1][1] - 11),
                        (back[-1][0] + 3, back[-1][1] - 9), (back[-1][0] + 4, back[-1][1] - 1)] + back[::-1]
        A.side('carregador', body, 11.5, mag_mat, r=2, bevel=1.2)
        for t in (.80, .87, .94):
            z = -60 - 124 * t
            x0, x1 = -8 - 27 * t ** 1.35 + 4, 54 - 21 * t ** 1.35 - 4
            A.side_y('carregador_nervura', [(x0, z), (x1, z), (x1, z + 3.5), (x0, z + 3.5)], -12.7, 12.7, mag_mat,
                     r=1, bevel=.5)
        win = A.hole_cut([(6, -82), (34, -82), (30, -128), (2, -128)], y0=-20, y1=-10.7, r=3)
        A.side_y('carregador_janela', [(0, -76), (40, -76), (36, -134), (-4, -134)], -11.8, -10.9, mag_mat, r=5,
                 cut=(win,), bevel=.4)
        A.box('carregador_janela_fundo', 4, 32, -126, -84, -11, -10.2, 'lens', bevel=.2)


def barrel_m4(A, muzzle, fsp_x=None):
    """Cano com perfil de governo: grosso até ao bloco de gás, rebaixe e fino até à boca."""
    prof = [(-30, 9.2)]
    if fsp_x is not None:
        prof += [(fsp_x + 8, 9.2), (fsp_x + 6, 7.6)]
    prof += [(muzzle + 2, 7.6), (muzzle, 6.6)]
    A.lathe('cano', prof, 'ar_parkerized', segs=40, bevel=.4)


def fsp(A, x, height=58):
    """Mira frontal em A com bloco de gás, orelhas de proteção e poste."""
    A.lathe('bloco_gas', [(x + 14, 12.5), (x - 14, 12.5)], 'ar_parkerized', segs=36, bevel=.8)
    hole = A.hole_cut([(x - 9, 18), (x + 9, 18), (x + 4, height - 26), (x - 4, height - 26)], r=3)
    A.side('mira_a', [(x - 18, 8), (x + 18, 8), (x + 9, height - 18), (x + 6, height - 10), (x - 6, height - 10),
                      (x - 9, height - 18)], 6.5, 'ar_parkerized', r=3, cut=(hole,), bevel=1.0)
    ear = A.hole_cut([(x - 7, height - 12), (x + 7, height - 12), (x + 7, height + 8), (x - 7, height + 8)],
                     y0=-5, y1=5, r=2)
    A.side('mira_orelhas', [(x - 8, height - 14), (x + 8, height - 14), (x + 8, height + 2), (x + 5, height + 8),
                            (x - 5, height + 8), (x - 8, height + 2)], 8, 'ar_parkerized', r=2, cut=(ear,),
           bevel=.6)
    A.lathe('mira_poste', [(0, 1.6), (height - 4 - (height - 14), 1.6), (height - 4 - (height - 14) + 1, 0)],
            'ar_parkerized', loc=(x, 0, height - 14), axis='Z', segs=12, bevel=.2)
    # bucha de fixação da bandoleira
    A.lathe('olhal', [(0, 4.5), (3, 4.5)], 'ar_parkerized', loc=(x, 0, -12), axis='-Z', segs=20, bevel=.4)
    A.box('olhal_anel', x - 7, x + 7, -26, -15, -2, 2, 'ar_parkerized', r=4, bevel=.5,
          cut=(A.hole_cut([(x - 4, -23), (x + 4, -23), (x + 4, -18), (x - 4, -18)], r=2),))


def low_gas(A, x):
    A.lathe('bloco_gas', [(x + 12, 11.5), (x - 12, 11.5)], 'ar_parkerized', segs=36, bevel=.8)


def birdcage(A, x):
    L = 52
    A.lathe('quebra_chamas', [(x, 10.5), (x - 4, 10.5), (x - 5, 9.6), (x - 8, 9.6), (x - 9, 11), (x - L + 3, 11),
                              (x - L, 9.5), (x - L, 5), (x - L + 4, 4.6)], 'ar_parkerized', segs=40, bevel=.4,
            cut=(A.slot_cuts(x - L + 6, 5, -40, 40, 30, 3.4, 1, 0),
                 A.slot_cuts(x - L + 6, -5, -40, 40, 30, 3.4, 1, 0)))


def compensator(A, x):
    L = 58
    A.lathe('compensador', [(x, 12), (x - L + 2, 12), (x - L, 10.5), (x - L, 5), (x - L + 3, 4.6)],
            'ar_parkerized', segs=40, bevel=.6, cut=(A.slot_cuts(x - 50, 6, -40, -2, 9, 9, 3, 14),))
    A.lathe('compensador_porca', [(x + 6, 12.5), (x, 12.5)], 'ar_parkerized', segs=6, bevel=.6)


def quad_rail(A, x0, x1, mat, covers=None, cover_sides=('side', 'bottom')):
    """Guarda-mão de quatro trilhos (RIS), com coberturas opcionais."""
    sq = [(-19, -19), (19, -19), (19, 19), (-19, 19)]
    vent = A.slot_cuts(x1 + 16, 0, -40, 40, 18, 7, int((x0 - x1 - 26) // 26), 26)
    A.sect('guarda_mao', [(u, v) for u, v in sq], x1, x0, mat, r=4, cut=(vent,), bevel=1.0)
    A.rail('gm_trilho_sup', x1 + 2, x0 - 2, 19, mat)
    A.rail('gm_trilho_inf', x1 + 2, x0 - 2, -19, mat, flip=True)
    side_rail(A, 'gm_trilho_esq', x1 + 2, x0 - 2, -19, mat, s=-1)
    side_rail(A, 'gm_trilho_dir', x1 + 2, x0 - 2, 19, mat, s=1)
    A.lathe('gm_anel', [(x0, 24), (x0 + 8, 24)], mat, segs=40, bevel=.8)
    if covers:
        L = (x0 - x1) * .72
        c0 = x0 - 14
        if 'side' in cover_sides:
            pts = [(c0, -12), (c0 - L, -12), (c0 - L, 12), (c0, 12)]
            A.side_y('gm_cobertura', pts, -30.2, -24.4, covers, r=3, bevel=1.2)
            for k in range(int(L // 9)):
                xx = c0 - 6 - k * 9
                A.side_y('gm_cobertura_risca', [(xx, -10), (xx - 3, -10), (xx - 3, 10), (xx, 10)], -31.2, -29.8,
                         covers, r=1, bevel=.4)
        if 'bottom' in cover_sides:
            A.sect('gm_cobertura_inf', [(-12, -30.2), (12, -30.2), (12, -24.4), (-12, -24.4)], c0 - L, c0, covers,
                   r=2, bevel=1.0)


def mlok_long(A, x0, x1, mat):
    hg = [(-22, -14), (-14, -22), (14, -22), (22, -14), (22, 12), (15, 19.5), (-15, 19.5), (-22, 12)]
    n = int((x0 - x1 - 30) // 38)
    mlok = A.slot_cuts(x1 + 16, -2, -40, -19, 30, 7, n, 38)
    mlok_b = A.slot_cuts(x1 + 16, -20, -40, 40, 30, 7, n, 38)
    A.sect('guarda_mao', hg, x1, x0, mat, r=1.5, cut=(mlok, mlok_b), bevel=1.2)
    A.rail('gm_trilho_sup', x1 + 4, x0, 19.5, mat)
    A.lathe('gm_anel', [(x0, 23), (x0 + 8, 23)], mat, segs=40, bevel=.8)
    for x in (x1 + 30, x0 - 40):
        A.screw(x, -14, -22.5, r=2.4)


def round_handguard(A, x0, x1, mat):
    """Guarda-mãos redondos de duas metades com nervuras longitudinais e furos de ventilação."""
    vents = A.slot_cuts(x1 + 18, 6, -40, 40, 6, 6, int((x0 - x1 - 30) // 14), 14)
    A.lathe('gm_redondo', [(x0 - 2, 21), (x0 - 6, 23), (x1 + 6, 22), (x1 + 2, 20)], mat, segs=12, bevel=1.4,
            cut=(vents,))
    A.lathe('delta_anel', [(x0 + 10, 21), (x0 + 10, 25), (x0, 25), (x0 - 2, 23)], 'ar_parkerized', segs=40,
            bevel=.6)
    A.lathe('gm_tampa', [(x1 + 4, 21), (x1 - 4, 21), (x1 - 6, 14)], 'ar_parkerized', segs=40, bevel=.6)


def rear_flip(A, x, z=RAIL_TOP, tall=False):
    h = 34 if tall else 26
    A.box('alca_base', x, x + 36, z - 2, z + 8, -12, 12, 'ar_black', r=1.5, bevel=.8)
    hole = A.hole_cut([(x + 14, z + h - 12), (x + 22, z + h - 12), (x + 22, z + h - 4), (x + 14, z + h - 4)], r=4)
    A.side('alca_torre', [(x + 8, z + 6), (x + 30, z + 6), (x + 26, z + h), (x + 12, z + h)], 4, 'ar_black', r=3,
           cut=(hole,), bevel=.8)
    A.side('alca_orelha', [(x + 6, z + 6), (x + 32, z + 6), (x + 30, z + h - 2), (x + 26, z + h + 2),
                           (x + 24, z + h - 8), (x + 14, z + h - 8), (x + 12, z + h + 2), (x + 8, z + h - 2)], 9,
           'ar_black', r=2, bevel=.6, cut=(A.hole_cut([(x + 13, z + h - 9), (x + 25, z + h - 9),
                                                         (x + 25, z + h + 8), (x + 13, z + h + 8)], y0=-5, y1=5),))
    A.lathe('alca_roda', [(0, 7), (4, 7), (4.5, 6), (4.8, 0)], 'ar_black', loc=(x + 19, -9, z + 9), axis='-Y',
            segs=24, bevel=.3)


def front_flip(A, x, z):
    A.box('maca_base', x - 18, x + 18, z - 2, z + 8, -12, 12, 'ar_black', r=1.5, bevel=.8)
    A.side('maca_torre', [(x - 10, z + 6), (x + 10, z + 6), (x + 6, z + 26), (x - 6, z + 26)], 9, 'ar_black', r=3,
           bevel=.8, cut=(A.hole_cut([(x - 4, z + 12), (x + 4, z + 12), (x + 4, z + 30), (x - 4, z + 30)],
                                     y0=-5, y1=5),))
    A.lathe('maca_poste', [(0, 1.5), (12, 1.5), (13, 0)], 'ar_black', loc=(x, 0, z + 12), axis='Z', segs=12)


def carry_handle(A):
    """Recetor A2 com alça de transporte integrada e mira traseira de tambor."""
    hole = A.hole_cut([(24, 34), (118, 34), (118, 58), (24, 58)], r=8)
    A.side('alca_transporte', [(-4, 20), (162, 20), (162, 50), (150, 66), (8, 66), (-4, 56)], 9, 'ar_black', r=5,
           cut=(hole,), bevel=1.6, seg=4)
    A.box('alca_parafuso', 70, 84, 64, 70, -8, 8, 'ar_black', r=2)
    # tambor de elevação e torre da alça
    A.lathe('alca_tambor', [(-9, 10), (9, 10)], 'ar_parkerized', loc=(140, 0, 60), axis='-Y', segs=28, bevel=.6)
    aperture = A.hole_cut([(146, 74), (154, 74), (154, 82), (146, 82)], y0=-5, y1=5, r=3.5)
    A.side('alca_ocular', [(138, 64), (162, 64), (160, 88), (140, 88)], 6, 'ar_black', r=4, cut=(aperture,),
           bevel=.8)
    A.lathe('alca_vento', [(0, 6), (3, 6), (3.5, 5), (3.8, 0)], 'ar_parkerized', loc=(150, -10, 72), axis='-Y',
            segs=20)


def m4_stock(A, mat, collapse=0.0):
    """Coronha telescópica de seis posições sobre o tubo do amortecedor."""
    dx = -collapse
    A.lathe('tubo', [(164, 13), (172, 15.5), (340, 15.5), (342, 14)], 'ar_black', loc=(0, 0, 7), segs=40)
    A.lathe('tubo_porca', [(166, 18), (180, 18)], 'ar_black', loc=(0, 0, 7), segs=10, bevel=.8)
    A.side('placa_bandoleira', [(170, 8), (178, 8), (178, -14), (170, -14)], 14, 'ar_parkerized', r=1.5,
           bevel=.5)
    for i in range(6):
        A.box('tubo_furo', 252 + i * 14, 258 + i * 14, -9.2, -7, -3, 3, 'steel_dark', r=1, bevel=.2)
    A.side('coronha', [(266 + dx, 25), (404 + dx, 25), (414 + dx, 22), (416 + dx, 14), (416 + dx, -60),
                       (408 + dx, -66), (394 + dx, -66), (364 + dx, -40), (330 + dx, -16), (282 + dx, -9),
                       (266 + dx, -7)], 15, mat, r=5, bevel=3.0, seg=4)
    A.side_y('coronha_rebaixo', [(300 + dx, 14), (396 + dx, 14), (396 + dx, -40), (372 + dx, -30),
                                 (334 + dx, -10), (300 + dx, -4)], -16.2, -14.6, mat, r=6, bevel=.8)
    A.side('coronha_olhal', [(400 + dx, -44), (412 + dx, -44), (412 + dx, -58), (400 + dx, -58)], 16.5,
           'ar_parkerized', r=2, bevel=.5, cut=(A.hole_cut([(403 + dx, -47), (409 + dx, -47), (409 + dx, -55),
                                                            (403 + dx, -55)], r=1.5),))
    A.side('coronha_trinco', [(272 + dx, -6), (318 + dx, -12), (318 + dx, -19), (276 + dx, -16)], 5, mat, r=2,
           bevel=.8)
    A.side('coronha_almofada', [(414 + dx, 27), (426 + dx, 27), (426 + dx, -68), (414 + dx, -68)], 16.5, 'rubber',
           r=6, bevel=2.0)
    for k in range(5):
        A.box('almofada_risca', 424 + dx, 427 + dx, 16 - k * 19, 19 - k * 19, -13, 13, 'rubber', r=1, bevel=.4)


def vertical_grip(A, x, z0, mat):
    A.box('punho_frente_base', x - 22, x + 22, z0 - 6, z0 + 1, -13, 13, mat, r=2)
    A.side('punho_frente', [(x - 16, z0 - 4), (x + 16, z0 - 4), (x + 13, z0 - 70), (x + 8, z0 - 76),
                            (x - 10, z0 - 76), (x - 15, z0 - 70)], 13, mat, r=4, bevel=2.0)
    A.box('punho_frente_tampa', x - 14, x + 11, z0 - 82, z0 - 74, -12, 12, mat, r=3)


def angled_grip(A, x, z0, mat):
    A.side('punho_angulado', [(x - 40, z0 - 2), (x + 30, z0 - 2), (x + 28, z0 - 12), (x + 6, z0 - 32),
                              (x - 4, z0 - 32), (x - 38, z0 - 10)], 12, mat, r=6, bevel=2.0)


# ---------------------------------------------------------------------------------------------
# As cinco propostas
# ---------------------------------------------------------------------------------------------
def build_standard():
    """Padrão: a M4 clássica. Trilho quádruplo descoberto, mira em A, alça rebatível, tapa-chamas."""
    A = Arma('standard')
    upper(A, 'ar_black')
    lower(A, 'ar_black', 'polymer_grip', 'mag_alu')
    quad_rail(A, -34, -206, 'ar_black')
    barrel_m4(A, -372, fsp_x=-232)
    fsp(A, -232)
    birdcage(A, -372)
    rear_flip(A, 128)
    m4_stock(A, 'polymer')
    return A


def build_desert():
    """Deserto: corpo preto, móveis em terra escura, coberturas de trilho, ponto vermelho e punho vertical."""
    A = Arma('desert')
    upper(A, 'ar_black')
    lower(A, 'ar_black', 'fde_poly', 'fde_poly', mag='pmag')
    quad_rail(A, -34, -206, 'ar_black', covers='fde_poly')
    barrel_m4(A, -372, fsp_x=-232)
    fsp(A, -232)
    birdcage(A, -372)
    M.red_dot_tube(A, 40, 96, RAIL_TOP + 26 + 17)
    vertical_grip(A, -150, -27.4, 'fde_poly')
    m4_stock(A, 'fde_poly')
    return A


def build_patrol():
    """Patrulha: guarda-mão M-LOK longo, sem mira em A, miras rebatíveis, holográfica e compensador oliva."""
    A = Arma('patrol')
    upper(A, 'ar_black')
    lower(A, 'ar_black', 'od_poly', 'od_poly', mag='pmag')
    mlok_long(A, -34, -330, 'graphite')
    barrel_m4(A, -372)
    low_gas(A, -250)
    compensator(A, -372)
    M.holo_sight(A, 44, 28.6, scale=.82)
    front_flip(A, -312, RAIL_TOP - 2)
    rear_flip(A, 132)
    m4_stock(A, 'od_poly')
    return A


def build_cqb():
    """Curta: cano de 10,5", supressor, holográfica, punho angulado e coronha recolhida."""
    A = Arma('cqb')
    upper(A, 'ar_black')
    lower(A, 'ar_black', 'polymer_grip', 'mag_alu')
    quad_rail(A, -34, -160, 'ar_black', covers='grey_poly', cover_sides=('side',))
    barrel_m4(A, -268, fsp_x=-184)
    fsp(A, -184)
    M.suppressor(A, -262, 150, r=19)
    M.holo_sight(A, 50, 28.6, scale=.82)
    angled_grip(A, -100, -27.4, 'polymer')
    m4_stock(A, 'polymer', collapse=56)
    return A


def build_veteran():
    """Veterana: recetor de alça de transporte, guarda-mãos redondos e anel delta. Muito usada."""
    A = Arma('veteran')
    upper(A, 'ar_black', flat_top=False)
    carry_handle(A)
    lower(A, 'ar_black', 'polymer_grip', 'mag_alu')
    round_handguard(A, -34, -200, 'polymer')
    barrel_m4(A, -372, fsp_x=-226)
    fsp(A, -226, height=84)
    birdcage(A, -372)
    m4_stock(A, 'polymer')
    return A


BUILDERS = {'standard': build_standard, 'desert': build_desert, 'patrol': build_patrol, 'cqb': build_cqb,
            'veteran': build_veteran}
M.BUILDERS = BUILDERS

# Acabamento aprovado «Desgaste» para o ícone; rim_low (ressalto colorido) desligado: a cor vem da carta.
DESGASTE = dict(M.BASE_CFG)
DESGASTE.update(M.PROPOSTAS['desgaste'])
DESGASTE['rim_low'] = .0


def turntable(A, folder, frames=36, width=900):
    """Sequência de rotação de 360° para a loja (PNG transparentes)."""
    c, L = M.camera_for(A, pitch=8, yaw=0)
    cam = bpy.context.scene.camera
    lo, hi = M.bbox(A)
    cam.data.ortho_scale = (hi - lo).x * 1.18
    sc = bpy.context.scene
    sc.render.resolution_x, sc.render.resolution_y = width, int(width * .5)
    piv = bpy.data.objects.new('pivo', None)
    bpy.context.scene.collection.objects.link(piv)
    piv.location = c
    objs = M.visible_objects(A)
    for o in objs:
        mw = o.matrix_world.copy()
        o.parent = piv
        o.matrix_world = mw
    os.makedirs(folder, exist_ok=True)
    for f in range(frames):
        piv.rotation_euler = (0, 0, 2 * math.pi * f / frames)
        sc.render.filepath = os.path.join(folder, '%02d.png' % f)
        bpy.ops.render.render(write_still=True)
    for o in objs:
        mw = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = mw
    bpy.data.objects.remove(piv)


def main():
    t0 = time.time()
    a = M.arg
    renders, glb, blend = a('--renders'), a('--glb'), a('--blend')
    samples, width = int(a('--samples', '96')), int(a('--largura', '2000'))
    wanted = (a('--props') or ','.join(BUILDERS)).split(',')
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    M.build_materials(DESGASTE)
    armas = {k: BUILDERS[k]() for k in wanted}
    print('[warden] modelação %.1fs' % (time.time() - t0))
    M.setup_scene(samples, width)
    if glb:
        os.makedirs(glb, exist_ok=True)
        for k, A in armas.items():
            M.solo(A, armas)
            print('[warden] glb', M.export_glb(A, glb))
        with open(os.path.join(glb, 'acabamentos.json'), 'w', encoding='utf-8') as f:
            json.dump({k: {'rgb': [round(c ** (1 / 2.2), 4) for c in v[0]], 'metal': v[1], 'rough': v[2]}
                       for k, v in M.FINISH.items()}, f, indent=1)
    if blend:
        bpy.ops.wm.save_as_mainfile(filepath=blend)
    if not renders:
        return
    M.setup_world(DESGASTE)
    for k, A in armas.items():
        M.solo(A, armas)
        c, L = M.camera_for(A)
        M.setup_lights(DESGASTE, c, max(L, .55))
        bpy.context.scene.render.resolution_x, bpy.context.scene.render.resolution_y = width, width // 2
        bpy.context.scene.render.filepath = os.path.join(renders, 'icone', k + '.png')
        bpy.ops.render.render(write_still=True)
        M.crop_png(bpy.context.scene.render.filepath)
        print('[warden] ícone %s %.1fs' % (k, time.time() - t0))
        if '--vistas' in M.ARGV:
            turntable(A, os.path.join(renders, 'rodar', k), frames=int(a('--frames', '36')))
            print('[warden] rotação %s %.1fs' % (k, time.time() - t0))


if __name__ == '__main__':
    main()
