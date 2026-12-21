"""Loot cards for the Shadyport weapons from the 2D concepts (Nano Banana).

Reproducible: python Assets/Equipment/Weapons/Icons2D/build_weapon_cards.py [--preview FOLDER]

1. Cuts out each concept (plain background ~#18181B) to transparent PNG in recortes/.
   The background is modelled by a quadratic surface fitted to the margins; the alpha on the
   edges comes from the distance to that background and the colour is unmixed, to avoid a dark fringe.
2. Composes the cards by rarity in the approved variation, Shadow (cards/shadow/); the other
   four from the study (Saque, Vivo, Moldura, Raios) are only generated with --variantes todas:
   square (256/128/64 px) and 2:1 strip (512x256/256x128/128x64 px).
   The count is drawn at the final size so it stays sharp.

Rarities by weapon class and counts in weapons.json. Generates one card per weapon and rarity.
Requires Pillow, numpy, scipy and opencv-python.
"""
import argparse, glob, json, math, os, shutil
import numpy as np
import cv2
from scipy import ndimage
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageEnhance

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.normpath(os.path.join(AQUI, '..', '..', '..', '..'))
CONCEITOS = os.path.join(RAIZ, 'output', 'concepts')
FONTE = os.path.join(AQUI, 'barlow-condensed-bold.ttf')
# Game textures: 2:1 strip without count (the inventory draws the real ammunition on top).
# Name T_Weapon_<weapon in English>_<rarity 0-5>; the game loads them by Shipyard::Designs[].Name.
JOGO = os.path.join(RAIZ, 'Assets', 'Interface', 'Inventory', 'Weapons')
JOGO_TAM = (512, 256)

# ---------------------------------------------------------------- raridades
# dark top, middle, lit base, vivid edge, glow
RARIDADES = [
# Order from worst to best (player's request, 18/12/2026):
# Common < Uncommon < Rare < Epic < Covert < Legendary. Rarity changes the damage, not the drawing.
    dict(id='comum',    nome='Comum',    en='Common',    top='#101418', mid='#323d48', low='#7a8b9c', edge='#c3d2df', glow='#a4b8ca'),
    dict(id='incomum',  nome='Incomum',  en='Uncommon',  top='#06130a', mid='#0e3b1b', low='#1f8f3d', edge='#5fe27f', glow='#3fd264'),
    dict(id='rara',     nome='Rara',     en='Rare',      top='#050c1e', mid='#0c2a5e', low='#1c60d6', edge='#62a6ff', glow='#3f86ff'),
    dict(id='epica',    nome='Épica',    en='Epic',      top='#10061f', mid='#311060', low='#7630cf', edge='#bf7cff', glow='#a457ff'),
    dict(id='covert',   nome='Covert',   en='Covert',    top='#1b060a', mid='#4a0a13', low='#b5121f', edge='#ff4656', glow='#ff2c3e'),
    dict(id='lendaria', nome='Lendária', en='Legendary', top='#1e1203', mid='#5c3a06', low='#d39214', edge='#ffe07a', glow='#ffc22e'),
]

# ---------------------------------------------------------------- variations
# They all share the same style (gradient by rarity, sharp object, count
# at the bottom right corner). Intensity, bevel, shadow, frame and halo change.
VARIANTES = [
    dict(id='saque',   nome='Saque',   resumo='Base: gradiente vertical da referência, sombra suave por baixo, filete aceso na base. Halo lendário em bloom radial.',
         grad=1.0, radial=False, brilho=.45, bisel=0, sombra='suave', moldura='filete', contorno=0, halo='bloom'),
    dict(id='vivo',    nome='Vivo',    resumo='Gradiente mais saturado e claro, bisel de luz no topo do cartão e rim branco fino à volta da arma. Halo lendário com cintilações.',
         grad=1.35, radial=False, brilho=.65, bisel=1, sombra='suave', moldura='filete', contorno=.55, halo='cintila'),
    dict(id='sombra',  nome='Sombra',  resumo='Gradiente contido e sombra projetada longa, com reflexo da arma no chão do cartão. A lendária é simples como as outras raridades: só muda a cor, sem halo nem moldura a brilhar.',
         grad=.85, radial=False, brilho=.35, bisel=0, sombra='projetada', moldura='filete', contorno=0, halo=None),
    dict(id='moldura', nome='Moldura', resumo='Interior mais escuro e moldura da cor da raridade com cantos cortados. No lendário a moldura brilha e o halo é um bloom largo.',
         grad=.9, radial=False, brilho=.4, bisel=0, sombra='suave', moldura='grossa', contorno=0, halo='moldura'),
    dict(id='raios',   nome='Raios',   resumo='Gradiente radial (centro aceso, cantos escuros) e brilho da cor da raridade à volta da arma. Halo lendário em raios.',
         grad=1.1, radial=True, brilho=.55, bisel=0, sombra='suave', moldura='filete', contorno=.8, halo='raios'),
]

# Variation approved by the player on 18/12/2026. The others stay as reference (--variantes).
FINAL = ['sombra']
PASTAS = {'sombra': 'shadow'}  # folder of a variant when it is not its id

QUADRADO = [256, 128, 64]
TIRA = [(512, 256), (256, 128), (128, 64)]
MESTRE_Q = (768, 768)
MESTRE_T = (1536, 768)


def hexrgb(h):
    h = h.lstrip('#')
    return np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], np.float32)


# ================================================================== recorte
def modelo_fundo(img, banda=36):
    """Quadratic surface per channel fitted to the image margins."""
    H, W, _ = img.shape
    m = np.zeros((H, W), bool)
    m[:banda] = m[-banda:] = True
    m[:, :banda] = m[:, -banda:] = True
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    x, y = xx / W - .5, yy / H - .5
    A = np.stack([np.ones_like(x), x, y, x * x, y * y, x * y], -1)
    fundo = np.empty_like(img)
    for c in range(3):
        coef, *_ = np.linalg.lstsq(A[m], img[..., c][m], rcond=None)
        fundo[..., c] = A @ coef
    return fundo


def recortar(caminho, margem=12):
    img = np.asarray(Image.open(caminho).convert('RGB')).astype(np.float32)
    H, W, _ = img.shape
    fundo = modelo_fundo(img)
    d = img - fundo
    dist = np.abs(d).max(-1)
    parecido = dist <= 7.0

    # background components: those that touch the margin and the uniform holes (trigger guard, stock)
    n, lab, stats, _ = cv2.connectedComponentsWithStats(parecido.astype(np.uint8), connectivity=4)
    eh_fundo = np.zeros(n, bool)
    medio = ndimage.mean(dist, lab, np.arange(n))
    desvio = ndimage.standard_deviation(dist, lab, np.arange(n))
    for i in range(1, n):
        x, y, w, h, area = stats[i]
        toca = x == 0 or y == 0 or x + w == W or y + h == H
        if toca or (area >= 40 and medio[i] < 3.2 and desvio[i] < 2.2):
            eh_fundo[i] = True
    bg = eh_fundo[lab] & parecido
    fg = ~bg
    # limpa salpicos isolados
    n2, lab2, st2, _ = cv2.connectedComponentsWithStats(fg.astype(np.uint8), connectivity=8)
    grande = np.zeros(n2, bool)
    grande[1:] = st2[1:, cv2.CC_STAT_AREA] >= 60
    fg = grande[lab2]

    # alpha: 1 inside; on the edge, proportional to the distance to the background (outline ~18 below the background)
    interior = ndimage.binary_erosion(fg, iterations=2)
    orla = ndimage.binary_dilation(fg, iterations=1) & ~interior
    alfa = np.zeros((H, W), np.float32)
    alfa[interior] = 1
    alfa[orla] = np.clip((dist[orla] - 2.5) / 15.5, 0, 1)
    # unmixing: C = F + d/alpha  (removes the blend with the background at the edges)
    cor = img.copy()
    a = np.maximum(alfa, 1e-3)[..., None]
    un = fundo + d / a
    cor[orla] = np.clip(un[orla], 0, 255)
    # on very transparent edges the colour is unreliable: pulls towards the outline tone
    fraco = orla & (alfa < .35)
    cor[fraco] = cor[fraco] * .4 + np.array([8, 8, 12], np.float32) * .6

    ys, xs = np.nonzero(alfa > .02)
    y0, y1 = max(0, ys.min() - margem), min(H, ys.max() + margem + 1)
    x0, x1 = max(0, xs.min() - margem), min(W, xs.max() + margem + 1)
    rgba = np.dstack([cor, alfa * 255])[y0:y1, x0:x1]
    return Image.fromarray(rgba.round().astype(np.uint8), 'RGBA')


# ================================================================== camadas
def gradiente_vertical(W, H, r, v):
    t = np.linspace(0, 1, H, dtype=np.float32)[:, None]
    top, mid, low, edge = (hexrgb(r[k]) for k in ('top', 'mid', 'low', 'edge'))
    k = v['grad']
    # stops as in the reference: dark at the top, lights up towards the bottom edge
    stops = [(0, top), (.40, mid * .85 + top * .15), (.74, mid * .5 + low * .5), (.92, low), (1.0, low * .55 + edge * .45)]
    out = np.zeros((H, 1, 3), np.float32)
    for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
        m = (t >= t0) & (t <= t1)
        f = ((t - t0) / max(t1 - t0, 1e-6))[..., None]
        seg = c0 + (c1 - c0) * f
        out[m[:, 0]] = seg[m[:, 0]]
    base = np.repeat(out, W, 1)
    escuro = np.repeat(np.repeat(top[None, None], H, 0), W, 1)
    return escuro + (base - escuro) * k


def gradiente_radial(W, H, r, v):
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    rr = np.sqrt(((xx - W * .5) / (W * .62)) ** 2 + ((yy - H * .55) / (H * .78)) ** 2)
    t = np.clip(rr, 0, 1)[..., None]
    top, mid, low = (hexrgb(r[k]) for k in ('top', 'mid', 'low'))
    c = low * (1 - t) ** 1.4 + mid * (1 - (1 - t) ** 1.4)
    c = c * (1 - t ** 3) + top * t ** 3
    escuro = top[None, None]
    return escuro + (c - escuro) * v['grad']


def brilho_baixo(W, H, r, v):
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    rr = np.sqrt(((xx - W * .5) / (W * .6)) ** 2 + ((yy - H * 1.05) / (H * .75)) ** 2)
    a = np.clip(1 - rr, 0, 1) ** 1.6 * v['brilho']
    return a[..., None], hexrgb(r['glow'])


def vinheta(W, H, forca=.55):
    x = np.linspace(0, 1, W, dtype=np.float32)[None, :]
    l = np.clip(1 - x / .2, 0, 1) ** 1.5 + np.clip((x - .8) / .2, 0, 1) ** 1.5
    return (l * forca)[..., None]


def fundo_cartao(W, H, r, v):
    c = gradiente_radial(W, H, r, v) if v['radial'] else gradiente_vertical(W, H, r, v)
    a, g = brilho_baixo(W, H, r, v)
    c = c * (1 - a) + g * a
    c = c * (1 - vinheta(W, H, .5 if not v['radial'] else .2))
    if v['moldura'] == 'grossa':
        c *= .82
    return np.clip(c, 0, 255)


def halo(W, H, r, v, cx, cy, raio):
    """Additive RGBA layer of the legendary halo."""
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    rr = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2) / raio
    ouro = hexrgb('#ffd45c')
    branco = hexrgb('#fff4c8')
    tipo = v['halo']
    a = np.clip(1 - rr, 0, 1) ** 2.2 * .85
    if tipo == 'moldura':
        a = np.clip(1 - rr / 1.25, 0, 1) ** 1.8 * .75
    if tipo == 'anel':
        a = a * .55 + np.exp(-((rr - .72) / .05) ** 2) * .55
    if tipo == 'raios':
        ang = np.arctan2(yy - cy, xx - cx)
        raios = (np.cos(ang * 14) * .5 + .5) ** 6
        a = a * .55 + raios * np.clip(1 - rr / 1.5, 0, 1) ** 1.3 * .55
    col = branco * np.clip(1 - rr * 1.6, 0, 1)[..., None] + ouro * (1 - np.clip(1 - rr * 1.6, 0, 1))[..., None]
    lay = np.dstack([col, np.clip(a, 0, 1) * 255]).astype(np.uint8)
    img = Image.fromarray(lay, 'RGBA')
    if tipo == 'raios':
        img = img.filter(ImageFilter.GaussianBlur(raio * .02))
    return img


def cintilas(base, W, H, seed=7):
    rng = np.random.default_rng(seed)
    d = ImageDraw.Draw(base, 'RGBA')
    for _ in range(9):
        x, y = rng.uniform(.08, .92) * W, rng.uniform(.08, .7) * H
        s = rng.uniform(.012, .03) * min(W, H)
        for k, alpha in ((1.0, 230), (.45, 255)):
            pts = [(x, y - s * 2.4 * k), (x + s * .35 * k, y - s * .35 * k), (x + s * 2.4 * k, y), (x + s * .35 * k, y + s * .35 * k),
                   (x, y + s * 2.4 * k), (x - s * .35 * k, y + s * .35 * k), (x - s * 2.4 * k, y), (x - s * .35 * k, y - s * .35 * k)]
            d.polygon(pts, fill=(255, 240, 190, alpha))


def preparar_arma(rec, inclinar):
    a = rec
    # sharpness and brightness of the object: a little more contrast and light, to read when small
    rgb = a.convert('RGB')
    rgb = ImageEnhance.Contrast(rgb).enhance(1.12)
    rgb = ImageEnhance.Brightness(rgb).enhance(1.10)
    a = Image.merge('RGBA', (*rgb.split(), a.split()[3]))
    if inclinar:
        a = a.rotate(inclinar, resample=Image.BICUBIC, expand=True)
    bb = a.split()[3].getbbox()
    return a.crop(bb)


def colocar(arma, W, H, quadrado, reflexo=False):
    if quadrado and reflexo:
        # raises the weapon a little so the reflection fits before the card edge
        box = (W * .06, H * .04, W * .88, H * .64)
    elif quadrado:
        box = (W * .05, H * .06, W * .90, H * .70)
    else:
        box = (W * .05, H * .08, W * .84, H * .70)
    s = min(box[2] / arma.width, box[3] / arma.height)
    w, h = max(1, round(arma.width * s)), max(1, round(arma.height * s))
    x = round(box[0] + (box[2] - w) / 2)
    y = round(box[1] + (box[3] - h) / 2)
    return arma.resize((w, h), Image.LANCZOS), x, y


def sombra_de(alfa, W, H, x, y, dx, dy, blur, op):
    sh = Image.new('L', (W, H), 0)
    sh.paste(alfa, (x + dx, y + dy))
    sh = sh.filter(ImageFilter.GaussianBlur(blur)).point(lambda p: int(p * op))
    return sh


def compor(W, H, arma0, r, v, quadrado, lendario):
    bg = fundo_cartao(W, H, r, v)
    card = Image.fromarray(bg.astype(np.uint8), 'RGB').convert('RGBA')
    arma, x, y = colocar(arma0, W, H, quadrado, v['sombra'] == 'projetada')
    alfa = arma.split()[3]
    cx, cy = x + arma.width / 2, y + arma.height / 2
    if lendario and v['halo']:
        raio = max(arma.width, arma.height) * (.62 if quadrado else .5) + min(W, H) * .18
        card = Image.alpha_composite(card, halo(W, H, r, v, cx, cy, raio))
        if v['halo'] == 'cintila':
            cintilas(card, W, H)
    S = min(W, H)
    if v['sombra'] == 'projetada':
        # reflection on the floor and long shadow
        refl = arma.transpose(Image.FLIP_TOP_BOTTOM)
        ra = refl.split()[3]
        grad = Image.linear_gradient('L').resize(refl.size).point(lambda p: int(max(0, 255 - p * 3.4) * .30))
        ra = Image.fromarray((np.asarray(ra, np.float32) * np.asarray(grad, np.float32) / 255).astype(np.uint8))
        refl.putalpha(ra)
        ry = y + arma.height + round(S * .01)
        if ry < H:
            card.alpha_composite(refl, (x, ry))
        sh = sombra_de(alfa, W, H, x, y, round(S * .03), round(S * .06), S * .03, .85)
    else:
        sh = sombra_de(alfa, W, H, x, y, round(S * .008), round(S * .03), S * .028, .7)
    preto = Image.new('RGBA', (W, H), (0, 0, 0, 255))
    preto.putalpha(sh)
    card = Image.alpha_composite(card, preto)
    if v['contorno']:
        # rim fino: branco no Vivo, cor da raridade nos Raios
        cor = (255, 255, 255) if v['id'] == 'vivo' else tuple(int(c) for c in hexrgb(r['edge']))
        larg = S * (.006 if v['id'] == 'vivo' else .02)
        g = Image.new('L', (W, H), 0)
        g.paste(alfa, (x, y))
        g = g.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(larg)).point(lambda p: int(min(255, p * 1.8 * v['contorno'])))
        lay = Image.new('RGBA', (W, H), cor + (255,))
        lay.putalpha(g)
        card = Image.alpha_composite(card, lay)
    card.alpha_composite(arma, (x, y))
    return card


def moldura(card, r, v, lendario):
    W, H = card.size
    S = min(W, H)
    d = ImageDraw.Draw(card, 'RGBA')
    edge = tuple(int(c) for c in hexrgb(r['edge']))
    if v['bisel']:
        # bisel: luz no topo e lado esquerdo, escuro na base interior
        b = max(1, round(S * .012))
        d.rectangle([0, 0, W, b], fill=(255, 255, 255, 70))
        d.rectangle([0, 0, b, H], fill=(255, 255, 255, 38))
        d.rectangle([W - b, 0, W, H], fill=(0, 0, 0, 70))
    if v['moldura'] == 'grossa':
        t = max(2, round(S * .028))
        c = round(S * .07)
        pts = [(c, 0), (W, 0), (W, H - c), (W - c, H), (0, H), (0, c)]
        lay = Image.new('RGBA', (W, H), (0, 0, 0, 0))
        ld = ImageDraw.Draw(lay)
        ld.polygon(pts, outline=edge + (255,), width=t)
        if lendario:
            glow = lay.filter(ImageFilter.GaussianBlur(S * .02))
            card.alpha_composite(glow)
            card.alpha_composite(glow)
        card.alpha_composite(lay)
        # cuts the corners
        m = Image.new('L', (W, H), 0)
        ImageDraw.Draw(m).polygon(pts, fill=255)
        card.putalpha(m)
    else:
        b = max(1, round(S * .012))
        d.rectangle([0, 0, W, b], fill=(0, 0, 0, 120))
        d.rectangle([0, H - b, W, H], fill=edge + (190,))
        if lendario and v['halo']:
            t = max(1, round(S * .014))
            lay = Image.new('RGBA', (W, H), (0, 0, 0, 0))
            ImageDraw.Draw(lay).rectangle([t // 2, t // 2, W - 1 - t // 2, H - 1 - t // 2], outline=(255, 222, 120, 255), width=t)
            card.alpha_composite(lay.filter(ImageFilter.GaussianBlur(S * .018)))
            card.alpha_composite(lay)
    return card


# ================================================================== contagem
def balas(d, x, base, h, cor):
    w, gap = h * .3, h * .12
    for k in range(2):
        bx = x + k * (w + gap)
        topo = base - h
        corpo = [(bx, base), (bx, base - h * .58)]
        arco = [(bx + w / 2 + (w / 2) * math.cos(math.pi - t * math.pi), base - h * .58 - (h * .42) * math.sin(t * math.pi))
                for t in np.linspace(0, 1, 12)]
        d.polygon(corpo + arco + [(bx + w, base - h * .58), (bx + w, base)], fill=cor)
        d.rectangle([bx - w * .08, base - h * .58, bx + w * 1.08, base - h * .52], fill=cor)
    return 2 * w + gap


def contagem(card, n, quadrado):
    W, H = card.size
    S = min(W, H)
    fs = round(S * (.21 if quadrado else .24))
    if S <= 64:
        fs = round(S * (.25 if quadrado else .30))
    f = ImageFont.truetype(FONTE, fs)
    txt = str(n)
    lay = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    bh = fs * .62
    bw = bh * .72
    margem = S * .07
    direita = W - margem
    base = H - S * .07
    tl, tt, tr, tb = d.textbbox((0, 0), txt, font=f, anchor='ls')
    tw = tr - tl
    tx = direita - bw - fs * .1 - tw
    sh = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    sd = ImageDraw.Draw(sh)
    sd.text((tx, base), txt, font=f, anchor='ls', fill=(0, 0, 0, 230))
    balas(sd, direita - bw, base, bh, (0, 0, 0, 230))
    sh = sh.filter(ImageFilter.GaussianBlur(max(.8, S * .018)))
    card.alpha_composite(sh, (0, max(1, round(S * .008))))
    d.text((tx, base), txt, font=f, anchor='ls', fill=(252, 252, 252, 255),
           stroke_width=max(1, round(S * .006)), stroke_fill=(10, 10, 14, 200))
    balas(d, direita - bw, base, bh, (236, 236, 236, 255))
    card.alpha_composite(lay)
    return card


def reduzir(img, size):
    out = img.resize(size, Image.LANCZOS)
    if min(size) <= 128:
        out = out.filter(ImageFilter.UnsharpMask(radius=.8, percent=70 if min(size) <= 64 else 45, threshold=1))
    return out


# ================================================================== principal
CFG = None


def gerar_arma(a, variantes):
    rec = recortar(os.path.join(CONCEITOS, a['conceito']))
    rec.save(os.path.join(AQUI, 'cutouts', a['id'] + '.png'), optimize=True)
    longa = rec.width / rec.height > 2.3
    arma_t = preparar_arma(rec, 0)
    arma_q = preparar_arma(rec, 24 if longa else 0)
    ids = [r['id'] for r in RARIDADES]
    for rid in a['raridades']:
        r = RARIDADES[ids.index(rid)]
        lend = rid == 'lendaria'
        for v in variantes:
            pasta = os.path.join(AQUI, 'cards', PASTAS.get(v['id'], v['id']))
            os.makedirs(pasta, exist_ok=True)
            mq = moldura(compor(*MESTRE_Q, arma_q, r, v, True, lend), r, v, lend)
            mt = moldura(compor(*MESTRE_T, arma_t, r, v, False, lend), r, v, lend)
            base = os.path.join(pasta, f"{a['id']}_{r['en'].lower()}")
            for s in QUADRADO:
                contagem(reduzir(mq, (s, s)), a['contagem'], True).save(f'{base}_q{s}.png', optimize=True)
            for (w, h) in TIRA:
                contagem(reduzir(mt, (w, h)), a['contagem'], False).save(f'{base}_t{h}.png', optimize=True)
            if v['id'] in FINAL:
                os.makedirs(JOGO, exist_ok=True)
                reduzir(mt, JOGO_TAM).save(os.path.join(JOGO, f"T_Weapon_{a['nome']}_{ids.index(rid)}.png"), optimize=True)
    return a['id'] + ' ' + ','.join(a['raridades'])


def _tarefa(args):
    return gerar_arma(*args)


def main():
    from multiprocessing import Pool
    ap = argparse.ArgumentParser()
    ap.add_argument('--preview', help='preview folder where to copy cut-outs and cards')
    ap.add_argument('--so', help='comma-separated weapon ids')
    ap.add_argument('--variantes', help="comma-separated variation ids, or 'todas' (by default, the approved one: sombra)")
    args = ap.parse_args()
    cfg = json.load(open(os.path.join(AQUI, 'weapons.json'), encoding='utf-8'))
    classes = cfg['classes']
    for a in cfg['armas']:
        a['raridades'] = classes[a['classe']]
    armas = cfg['armas']
    if args.so:
        quer = set(args.so.split(','))
        armas = [a for a in armas if a['id'] in quer]
    quer = FINAL if not args.variantes else [v['id'] for v in VARIANTES] if args.variantes == 'todas' else args.variantes.split(',')
    variantes = [v for v in VARIANTES if v['id'] in quer]
    os.makedirs(os.path.join(AQUI, 'cutouts'), exist_ok=True)
    with Pool(min(len(armas), max(1, (os.cpu_count() or 2) - 1))) as pool:
        for linha in pool.imap_unordered(_tarefa, [(a, variantes) for a in armas]):
            print('ok', linha, flush=True)
    if args.preview:
        dst = os.path.abspath(args.preview)
        # The approved preview keeps its own folder names.
        for origem, sub in (('cutouts', 'recortes'), ('cards', 'cartoes')):
            if os.path.isdir(os.path.join(dst, sub)):
                shutil.rmtree(os.path.join(dst, sub))
            shutil.copytree(os.path.join(AQUI, origem), os.path.join(dst, sub))
        for variante, pasta in PASTAS.items():
            if os.path.isdir(os.path.join(dst, 'cartoes', pasta)):
                os.rename(os.path.join(dst, 'cartoes', pasta), os.path.join(dst, 'cartoes', variante))
        # ... and its own rarity codes in the card names.
        for r in RARIDADES:
            for carta in glob.glob(os.path.join(dst, 'cartoes', '*', f"*_{r['en'].lower()}_*.png")):
                pasta, nome = os.path.split(carta)
                os.replace(carta, os.path.join(pasta, nome.replace(f"_{r['en'].lower()}_", f"_{r['id']}_")))
        dados = dict(raridades=[{k: r[k] for k in ('id', 'nome', 'en', 'edge')} for r in RARIDADES],
                     variantes=[{k: v[k] for k in ('id', 'nome', 'resumo')} for v in VARIANTES
                                if os.path.isdir(os.path.join(AQUI, 'cards', PASTAS.get(v['id'], v['id'])))],
                     classes=cfg['classes_nomes'], armas=cfg['armas'])
        with open(os.path.join(dst, 'dados.js'), 'w', encoding='utf-8') as fh:
            fh.write('const DADOS=' + json.dumps(dados, ensure_ascii=False, indent=1) + '\n')
        print('preview atualizada em', dst)


if __name__ == '__main__':
    main()
