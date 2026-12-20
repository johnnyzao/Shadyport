"""Cenários e adereços da chegada à cidade. Na raiz do Shadyport: blender -b -P Tools/Chegada/modelos.py

As coordenadas são as do Unreal, em metros: X em frente, Y para a direita e Z para cima."""
import math
import random
from pathlib import Path

import bpy

PASTA = Path(__file__).resolve().parents[2] / "Assets/Interface/Chegada"
PASTA.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
CENA = bpy.context.scene.collection
PECAS = []


def mat(nome):
    return bpy.data.materials.get(nome) or bpy.data.materials.new(nome)


def malha(v, f, m, suave=False, uv=None, bisel=0, solta=True):
    k = bpy.data.meshes.new("m")
    k.from_pydata([(x, -y, z) for x, y, z in v], [], f)
    k.materials.append(mat(m))
    c = k.uv_layers.new(name="UVMap")
    if uv:
        for p in k.polygons:
            for l in p.loop_indices:
                c.data[l].uv = uv[k.loops[l].vertex_index]
    for p in k.polygons:
        p.use_smooth = suave
    o = bpy.data.objects.new("o", k)
    o["solta"] = solta
    CENA.objects.link(o)
    if suave:
        e = o.modifiers.new("e", "EDGE_SPLIT")
        e.split_angle = math.radians(38)
    if bisel:
        b = o.modifiers.new("b", "BEVEL")
        b.width, b.segments, b.limit_method = bisel, 2, "ANGLE"
    PECAS.append(o)
    return o


def caixa(x0, x1, y0, y1, z0, z1, m, bisel=0):
    v = [(x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)]
    return malha(v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], m, bisel=bisel)


def folha(p, m, uv=True):
    """Quadrilátero virado para quem o vê com os cantos sup. esq., sup. dir., inf. dir., inf. esq."""
    return malha(p, [(0, 1, 2, 3)], m, uv=[(0, 1), (1, 1), (1, 0), (0, 0)] if uv else None, solta=False)


def torno(perfil, m, eixo="x", centro=(0, 0, 0), n=32, achata=1):
    """Roda [(posição, raio)] em torno do eixo."""
    v = []
    for t, r in perfil:
        for i in range(n):
            a = 2 * math.pi * i / n
            p, q = r * math.cos(a), r * math.sin(a) * achata
            w = {"x": (t, p, q), "y": (p, t, q), "z": (p, q, t)}[eixo]
            v.append(tuple(w[j] + centro[j] for j in range(3)))
    f = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i)
         for j in range(len(perfil) - 1) for i in range(n)]
    f += [tuple(range(n)), tuple(range((len(perfil) - 1) * n, len(perfil) * n))]
    return malha(v, f, m, True)


def asa(raiz, ponta, m):
    """Cada extremo: (bordo de ataque xyz, corda, espessura, 'h' horizontal ou 'v' vertical)."""
    forma = [(0, 0), (.08, .5), (.35, .5 * 1.1), (1, 0.04), (1, -.04), (.35, -.45), (.08, -.4)]
    v = []
    for (x, y, z), c, e, o in (raiz, ponta):
        for a, b in forma:
            v.append((x - a * c, y + (b * e if o == "v" else 0), z + (b * e if o == "h" else 0)))
    n = len(forma)
    f = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [tuple(range(n)), tuple(range(n, 2 * n))]
    return malha(v, f, m, True)


def palmeira(x, y, h, semente):
    s = random.Random(semente)
    torno([(0, .2), (h * .5, .14), (h, .11)], "tronco", "z", (x, y, 0), 10)
    for i in range(13):
        a, c = 2 * math.pi * i / 13 + s.random() * .3, 2.4 + s.random() * .8
        v = []
        for j in range(7):
            t = j / 6
            r, z, w = c * t, h + .9 * math.sin(t * 2.2) - 1.9 * t * t, .34 * math.sin(math.pi * min(1, t * .9 + .1))
            for lado in (-1, 0, 1):
                v.append((x + r * math.cos(a) - lado * w * math.sin(a), y + r * math.sin(a) + lado * w * math.cos(a), z - abs(lado) * .12))
        malha(v, [(j * 3 + k, j * 3 + k + 1, j * 3 + k + 4, j * 3 + k + 3) for j in range(6) for k in (0, 1)], "folhagem", solta=False)


def exportar(nome):
    bpy.ops.object.select_all(action="DESELECT")
    for o in PECAS:
        bpy.context.view_layer.objects.active = o
        o.select_set(True)
        if o["solta"]:
            bpy.ops.object.mode_set(mode="EDIT")
            bpy.ops.mesh.select_all(action="SELECT")
            bpy.ops.mesh.normals_make_consistent(inside=False)
            bpy.ops.object.mode_set(mode="OBJECT")
        o.select_set(False)
    for o in PECAS:
        o.select_set(True)
    bpy.ops.object.convert(target="MESH")
    bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active
    o.name = nome
    bpy.ops.export_scene.fbx(filepath=str(PASTA / f"{nome}.fbx"), use_selection=True, object_types={"MESH"},
                             mesh_smooth_type="FACE", bake_anim=False, use_triangles=True)
    print("FBX", nome, len(o.data.polygons), [m.name for m in o.data.materials], [round(q, 2) for q in o.dimensions])
    bpy.data.objects.remove(o)
    PECAS.clear()


# ---------------------------------------------------------------- avião, nariz para +X, rodas em z=0
C = 3.35
torno([(-17.5, .25), (-16, .62), (-13, 1.2), (-9, 1.72), (-6, 1.88), (11, 1.88), (13, 1.78), (14.6, 1.45), (15.7, .95), (16.4, .45), (16.65, .08)],
      "branco", centro=(0, 0, C), n=48)
torno([(-17.5, .255), (-16, .627), (-13, 1.207), (-10.2, 1.6)], "cobalto", centro=(0, 0, C), n=48)
for lado in (-1, 1):
    for i in range(34):
        x = 10.6 - i * .56
        if -1.2 < x < -.6:
            continue
        a = math.radians(17)
        y, z = 1.885 * math.cos(a), C + 1.885 * math.sin(a)
        caixa(x - .12, x + .12, lado * y - .03, lado * y + .03, z - .17, z + .17, "vidro_escuro", .05)
    # risca ciano por baixo das janelas
    caixa(-9.5, 12.4, lado * 1.875 - .02, lado * 1.875 + .02, C - .12, C + .02, "ciano")
    caixa(11.6, 12.45, lado * 1.86 - .03, lado * 1.86 + .03, C - .55, C + 1.15, "cinza", .06)
    # vidros do cockpit
    malha([(14.45, lado * .12, C + 1.42), (15.35, lado * .1, C + .98), (14.95, lado * .86, C + .8), (14.2, lado * 1.02, C + 1.22)],
          [(0, 1, 2, 3)], "vidro_escuro", solta=True)
    malha([(14.1, lado * 1.1, C + 1.2), (14.85, lado * .94, C + .78), (14.3, lado * 1.32, C + .58), (13.7, lado * 1.4, C + .95)],
          [(0, 1, 2, 3)], "vidro_escuro", solta=True)
    asa(((3.6, lado * 1.3, C - .95), 5.6, .72, "h"), ((-3.4, lado * 15.5, C + .35), 1.5, .2, "h"), "cinza_claro")
    asa(((-3.4, lado * 15.5, C + .35), 1.5, .2, "h"), ((-4.6, lado * 16, C + 1.9), .7, .1, "h"), "cobalto")
    asa(((-12.6, lado * .5, C + .65), 3, .34, "h"), ((-15.6, lado * 5.7, C + 1.05), 1.2, .14, "h"), "cinza_claro")
    torno([(.2, .5), (1.1, .72), (2.9, .95), (3.75, 1.0), (3.95, .95)], "branco", centro=(.5, lado * 5.2, C - 1.75), n=32)
    torno([(3.9, .97), (4.02, .98), (4.06, .9), (3.6, .84)], "metal", centro=(.5, lado * 5.2, C - 1.75), n=32)
    torno([(3.5, .85), (3.55, .85)], "preto", centro=(.5, lado * 5.2, C - 1.75), n=32)
    torno([(3.5, .22), (3.9, .12), (4, .01)], "metal", centro=(.5, lado * 5.2, C - 1.75), n=16)
    caixa(1.2, 3.8, lado * 5.2 - .12, lado * 5.2 + .12, C - 1, C - .45, "cinza_claro", .05)
    # trem principal
    caixa(-1.15, -.85, lado * 2.5 - .12, lado * 2.5 + .12, .5, C - .8, "metal", .04)
    for d in (-.34, .34):
        torno([(-.17, .5), (-.12, .56), (.12, .56), (.17, .5)], "borracha", "y", (-1, lado * 2.5 + d, .56), 24)
        torno([(-.18, .27), (.18, .27)], "metal", "y", (-1, lado * 2.5 + d, .56), 16)
    caixa(12.2, 12.35, lado * .7, lado * .95, C - 1.9, C - 1.7, "farol", .03)
asa(((-11.2, 0, C + 1.4), 5.2, .42, "v"), ((-15.2, 0, C + 7), 2.3, .2, "v"), "cobalto")
asa(((-13.45, 0, C + 4.3), 3.62, .34, "v"), ((-13.95, 0, C + 5.0), 3.2, .31, "v"), "ciano")
caixa(11.4, 11.6, -.1, .1, .4, C - 1.6, "metal", .03)
for d in (-.24, .24):
    torno([(-.12, .36), (-.08, .41), (.08, .41), (.12, .36)], "borracha", "y", (11.5, d, .41), 20)
exportar("SM_Jato")

# ---------------------------------------------------------------- pista ao longo de X, mar em +Y
S = random.Random(11)
caixa(-2600, 2600, -700, 160, -1, -.06, "relva")
caixa(-5000, 5000, 160, 9000, -3, -1.4, "mar")
caixa(-2600, 2600, 156, 168, -3, .6, "betao")
caixa(-1500, 1500, -30, 30, -1, 0, "asfalto")
caixa(-1500, 1500, -26.3, -25.5, 0, .012, "tinta")
caixa(-1500, 1500, 25.5, 26.3, 0, .012, "tinta")
for i in range(-24, 25):
    caixa(i * 60 - 15, i * 60 + 15, -.45, .45, 0, .012, "tinta")
for i in range(6):
    for lado in (-1, 1):
        caixa(-640, -610, lado * (4 + i * 3.6) - .9, lado * (4 + i * 3.6) + .9, 0, .012, "tinta")
for lado in (-1, 1):
    for d in (9, 13, 17):
        caixa(-330, -290, lado * d - 1.2, lado * d + 1.2, 0, .012, "tinta")
for i in range(-50, 51):
    for lado in (-1, 1):
        caixa(i * 30 - .12, i * 30 + .12, lado * 28 - .12, lado * 28 + .12, 0, .3, "luz_quente")
caixa(-260, 420, -190, -80, -.5, .01, "betao")
# terminal
caixa(-160, 200, -262, -196, 0, 13, "branco", .4)
caixa(-156, 196, -196.2, -195.4, 1.6, 10.6, "vidro_terminal")
for i in range(37):
    caixa(-156 + i * 9.77, -155.6 + i * 9.77, -195.6, -195, 1, 11, "branco")
caixa(-168, 208, -270, -184, 13, 14.2, "cobalto", .3)
caixa(-168, 208, -184.3, -183.9, 13.2, 13.7, "ciano")
for x in (-110, -30, 50, 130):
    caixa(x, x + 4, -196, -160, 5, 8.5, "cinza_claro", .2)
    caixa(x + .5, x + 3.5, -162, -160, 0, 5, "cinza", .1)
torno([(0, 4.2), (34, 3.2), (36, 5.8), (38, 6.6)], "branco", "z", (250, -230, 0), 24)
torno([(38, 6.4), (42, 7.2)], "vidro_terminal", "z", (250, -230, 0), 24)
torno([(42, 7.6), (43, 7.2), (44, 3)], "cobalto", "z", (250, -230, 0), 24)
# cidade do outro lado da água
caixa(-2400, 3200, 1480, 2400, -3, 4, "colina")
for i in range(130):
    x, y = S.uniform(-2000, 2800), S.uniform(1520, 1950)
    w, d, h = S.uniform(22, 52), S.uniform(22, 44), 18 + 150 * S.random() ** 2.6 * math.exp(-((x - 500) / 900) ** 2) + S.uniform(0, 26)
    caixa(x, x + w, y, y + d, 0, h, S.choice(("cidade_a", "cidade_b", "cidade_c")))
    for k in range(int(h / 7)):
        if S.random() < .55:
            a = S.uniform(0, w * .5)
            caixa(x + a, x + a + S.uniform(4, w * .45), y - .5, y, 5 + k * 7, 8 + k * 7, "janela")
for k, (x, r, h) in enumerate(((-2200, 1500, 270), (-300, 1300, 190), (1500, 1700, 330), (3400, 1500, 240))):
    v = [(x, 3400, h)] + [(x + r * math.cos(a) * S.uniform(.9, 1.1), 3400 + r * .6 * math.sin(a), -3) for a in (2 * math.pi * i / 28 for i in range(28))]
    malha(v, [(0, i, i % 28 + 1) for i in range(1, 29)], "colina", True)
exportar("SM_Pista")

# ---------------------------------------------------------------- sala das chegadas: X é o sentido da marcha, balcão em x=5
caixa(-16, 12, -8, 8, -.2, 0, "chao")
for i in range(-15, 12, 3):
    caixa(i - .01, i + .01, -8, 8, 0, .002, "junta")
for j in range(-6, 8, 3):
    caixa(-16, 12, j - .01, j + .01, 0, .002, "junta")
caixa(-12, 3.6, -1.1, 1.1, 0, .006, "alcatifa")
caixa(-12, 3.6, -1.18, -1.1, 0, .008, "ciano")
caixa(-12, 3.6, 1.1, 1.18, 0, .008, "ciano")
caixa(-16, 12, -8.2, -8, 0, 4.6, "parede")
caixa(11.9, 12.1, -8, 8, 0, 4.6, "parede")
caixa(-16.2, -16, -8, 8, 0, 4.6, "parede")
caixa(-16, 12, -8, -7.96, .0, .9, "cobalto")
caixa(-16, 12, -8.2, 8.2, 4.6, 4.8, "teto")
for i in range(-14, 12, 4):
    caixa(i - 1.4, i + 1.4, -5.2, -4.9, 4.54, 4.6, "luz_fria")
    caixa(i - 1.4, i + 1.4, -.15, .15, 4.54, 4.6, "luz_fria")
    caixa(i - 1.4, i + 1.4, 4.9, 5.2, 4.54, 4.6, "luz_fria")
# parede de vidro sobre a placa, em +Y
for i in range(-16, 13, 2):
    caixa(i - .05, i + .05, 7.92, 8.08, 0, 4.6, "cinza")
caixa(-16, 12, 7.92, 8.08, 0, .35, "cinza")
caixa(-16, 12, 7.95, 8.05, 2.7, 2.78, "cinza")
caixa(-16, 12, 10.5, 10.6, -1, 5.5, "ceu_janela")
for x in (-9, -1):
    torno([(0, .34), (4.6, .34)], "branco", "z", (x, 4.2, 0), 32)
    torno([(0, .34), (4.6, .34)], "branco", "z", (x, -4.2, 0), 32)
    for y in (-4.2, 4.2):
        torno([(1.1, .345), (1.25, .345)], "ciano", "z", (x, y, 0), 32)
# baias da fila
for lado in (-1, 1):
    for x in (-8, -5.5, -3, -.5, 2):
        torno([(0, .17), (.02, .17), (.05, .05), (.95, .035), (1, .045), (1.02, .02)], "metal", "z", (x, lado * 1.45, 0), 20)
    for x in (-8, -5.5, -3, -.5):
        caixa(x + .04, x + 2.46, lado * 1.45 - .006, lado * 1.45 + .006, .86, .94, "cobalto")
# bancos
for x in (-12.5, -6, 1):
    caixa(x - 1.1, x + 1.1, -7.2, -6.7, .42, .48, "cobalto", .02)
    caixa(x - 1.1, x + 1.1, -7.3, -7.22, .5, .95, "cobalto", .02)
    for d in (-.9, .9):
        caixa(x + d - .03, x + d + .03, -7.2, -6.75, 0, .42, "metal")
# três balcões, o do meio é o do jogador
for y in (-4.4, 0, 4.4):
    caixa(4.35, 4.75, y - 1.1, y + 1.1, 0, 1.0, "cobalto", .02)
    caixa(4.15, 5.35, y - 1.25, y + 1.25, 1.0, 1.05, "madeira", .012)
    caixa(4.35, 4.39, y - 1.1, y + 1.1, .1, .14, "ciano")
    caixa(6.5, 6.6, y - 1.5, y + 1.5, 0, 2.9, "parede_escura")
    for lado in (-1, 1):
        caixa(4.3, 6.6, y + lado * 1.5 - .04, y + lado * 1.5 + .04, 0, 2.9, "cinza_claro")
    caixa(4.2, 6.6, y - 1.55, y + 1.55, 2.9, 3.3, "cobalto", .02)
    caixa(4.19, 4.21, y - 1.45, y + 1.45, 2.93, 2.96, "luz_ciano")
    caixa(4.78, 4.8, y - 1.46, y - .52, 1.05, 2.9, "vidro")
    caixa(4.78, 4.8, y + .52, y + 1.46, 1.05, 2.9, "vidro")
    caixa(4.95, 5.0, y - .95, y - .45, 1.2, 1.55, "preto", .01)
    caixa(4.96, 5.1, y - .75, y - .65, 1.05, 1.25, "preto")
exportar("SM_Chegadas")

# ---------------------------------------------------------------- passaporte aberto, centrado na dobra. Topo da página em +X
def capa(x0, x1, y0, y1, z0, z1, m):
    caixa(x0, x1, y0, y1, z0, z1, m, .0015)


capa(-.065, .065, -.094, .094, 0, .0022, "capa")
for lado in (-1, 1):
    n, v = 10, []
    for i in range(n + 1):
        t = i / n
        y, z = lado * (.0005 + .0885 * t), .0026 + .0048 * math.sin(math.pi * min(1, t * .62 + .38)) * (1 if t > .02 else .3)
        v += [(.061, y, z), (-.061, y, z)]
    uv = []
    for i in range(n + 1):
        # as duas páginas partilham uma só textura: esquerda 0 a 0,5 e direita 0,5 a 1
        u = .5 + lado * .5 * i / n
        uv += [(u, 1), (u, 0)]
    f = [(2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) for i in range(n)]
    malha(v, f if lado > 0 else [tuple(reversed(q)) for q in f], "pagina", True, uv, solta=False)
    caixa(-.061, .061, min(lado * .001, lado * .089), max(lado * .001, lado * .089), .002, .0026, "papel")
exportar("SM_Passaporte")

caixa(-.065, .065, -.046, .046, 0, .008, "capa", .002)
caixa(-.06, .06, -.043, .0465, .002, .006, "papel")
torno([(.0081, .017), (.0085, .017)], "ouro", "z", (.012, 0, 0), 32)
for x in (-.03, -.04):
    caixa(x - .002, x + .002, -.022, .022, .008, .0084, "ouro")
exportar("SM_PassaporteFechado")

torno([(0, .024), (.012, .024), (.016, .02), (.03, .013), (.06, .011), (.078, .02), (.092, .021), (.1, .012)], "madeira_escura", "z", n=32)
torno([(-.006, .023), (0, .023)], "tinta_carimbo", "z", n=32)
torno([(.012, .0245), (.016, .0245)], "ouro", "z", n=32)
exportar("SM_Carimbo")

# ---------------------------------------------------------------- cabina: a personagem fica em x=0 virada para +X
caixa(-1.6, 4.6, -3, 3, -.2, 0, "chao")
v = []
for i in range(13):
    a = math.pi / 2 * i / 12
    v += [(-.75 - .5 * math.sin(a), y, .5 - .5 * math.cos(a) + .004) for y in (-1.7, 1.7)]
v = [(.4, -1.7, .004), (.4, 1.7, .004)] + v + [(-1.25, -1.7, 3.1), (-1.25, 1.7, 3.1)]
malha(v, [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(len(v) // 2 - 1)], "fundo_foto", True, solta=False)
caixa(-1.7, -1.5, -3, 3, 0, 4, "parede_escura")
caixa(-1.6, 4.6, -3.2, -3, 0, 4, "parede_escura")
caixa(-1.6, 4.6, 3, 3.2, 0, 4, "parede_escura")
caixa(4.5, 4.7, -3, 3, 0, 4, "parede_escura")
caixa(-1.7, 4.7, -3.2, 3.2, 4, 4.1, "teto")
for d in (-.13, .13):
    caixa(-.14, .14, d - .05, d + .05, .004, .008, "ciano", .02)
for lado in (-1, 1):
    torno([(0, .03), (2, .02)], "metal", "z", (1.5, lado * 1.75, 0), 12)
    a = math.radians(38) * lado
    for (w, h, e, m) in ((.42, .55, 0, "preto"), (.39, .52, .05, "softbox")):
        c, s = math.cos(a), math.sin(a)
        v = []
        for px in (-.04 - e, -.02 - e):
            for py in (-w, w):
                for pz in (-h, h):
                    v.append((1.5 + px * c - py * s * 1, lado * 1.75 + px * s * 1 + py * c, 2 + pz))
        malha(v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], m)
for i in range(3):
    a = 2 * math.pi * i / 3
    malha([(2.6 + .02 * math.cos(a + 2) , .02 * math.sin(a + 2), 1.25), (2.6 + .02 * math.cos(a - 2), .02 * math.sin(a - 2), 1.25),
           (2.6 + .42 * math.cos(a), .42 * math.sin(a), 0), (2.6 + .39 * math.cos(a), .39 * math.sin(a), 0)], [(0, 1, 2, 3), (3, 2, 1, 0)], "preto", solta=False)
torno([(1.2, .025), (1.5, .025)], "preto", "z", (2.6, 0, 0), 16)
caixa(2.5, 2.72, -.1, .1, 1.5, 1.66, "preto", .015)
caixa(2.54, 2.66, -.05, .05, 1.66, 1.71, "preto", .01)
torno([(2.34, .062), (2.36, .066), (2.5, .058)], "preto", centro=(0, 0, 1.58), n=32)
torno([(2.335, .05), (2.345, .054)], "vidro_escuro", centro=(0, 0, 1.58), n=32)
exportar("SM_Cabina")

# ---------------------------------------------------------------- bilhete de identidade e impressora
caixa(-.027, .027, -.0428, .0428, -.0008, 0, "papel", .0004)
folha([(.027, -.0428, .0003), (.027, .0428, .0003), (-.027, .0428, .0003), (-.027, -.0428, .0003)], "cartao")
exportar("SM_Bilhete")
caixa(-1.2, 1.2, -1.2, 1.2, -.06, -.012, "madeira")
caixa(.07, .36, -.14, .14, -.012, .15, "preto", .012)
caixa(.066, .071, -.052, .052, .0, .009, "junta")
caixa(.066, .069, -.1, -.085, .1, .106, "luz_ciano")
caixa(.068, .0695, -.02, .1, .085, .115, "vidro_escuro")
caixa(-.06, .07, -.056, .056, -.012, -.0035, "cinza", .002)
exportar("SM_Impressora")

# ---------------------------------------------------------------- saída: a personagem sai por x=0 e anda para +X
caixa(-9, 0, -9, 9, -.2, 0, "chao")
caixa(0, 16, -40, 40, -.25, -.02, "passeio")
for i in range(0, 16, 2):
    caixa(i - .01, i + .01, -40, 40, -.02, -.016, "junta")
for j in range(-40, 41, 2):
    caixa(0, 16, j - .01, j + .01, -.02, -.016, "junta")
caixa(16, 60, -40, 40, -.4, -.14, "asfalto")
for lado in (-1, 1):
    y = sorted((lado * 1.6, lado * 14))
    caixa(-.12, .12, y[0], y[1], 0, .35, "cinza", .01)
    caixa(-.04, .04, y[0], y[1], .35, 3, "vidro_escuro")
    for k in range(7):
        q = lado * (1.6 + k * 2)
        caixa(-.1, .1, q - .06, q + .06, 0, 3.1, "branco")
    y = sorted((lado * 14, lado * 40))
    caixa(-.3, .2, y[0], y[1], 0, 9, "branco")
    palmeira(5.5, lado * 5.6, 5.2, 3 + lado)
    palmeira(3.5, lado * 10.5, 6.1, 8 + lado)
    torno([(-.02, .75), (.5, .82), (.5, .7), (.42, .68)], "cobalto", "z", (5.5, lado * 5.6, 0), 28)
    torno([(-.02, .75), (.5, .82), (.5, .7), (.42, .68)], "cobalto", "z", (3.5, lado * 10.5, 0), 28)
caixa(-.25, .25, -14, 14, 3, 4.3, "cobalto", .02)
caixa(-9, 0, -9, 9, 4.2, 4.3, "teto")
caixa(.24, .27, -14, 14, 3.05, 3.1, "luz_ciano")
caixa(-.3, .2, -40, 40, 4.3, 9, "branco")
caixa(-.1, 3.2, -14, 14, 4.35, 4.6, "branco", .05)
caixa(-9.2, -9, -9, 9, 0, 4.3, "parede")
for y in (-6, -2, 2, 6):
    caixa(-7, -1.5, y - .15, y + .15, 4.14, 4.2, "luz_fria")
caixa(-9, 0, -9.2, -9, 0, 4.3, "parede")
caixa(-9, 0, 9, 9.2, 0, 4.3, "parede")
exportar("SM_Saida")
caixa(-.02, .02, -.8, .8, .06, 2.94, "vidro")
caixa(-.03, .03, -.8, .8, 0, .08, "metal")
caixa(-.03, .03, -.8, .8, 2.9, 3, "metal")
caixa(-.03, .03, -.8, -.75, 0, 3, "metal")
caixa(-.03, .03, .75, .8, 0, 3, "metal")
caixa(-.022, .022, -.74, .74, 1.3, 1.36, "ciano")
exportar("SM_Porta")
