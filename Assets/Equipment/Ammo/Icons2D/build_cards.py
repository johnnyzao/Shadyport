"""2D inventory icons and cards for the Shadyport ammunition.

Reproducible: python Assets/Equipment/Ammo/Icons2D/build_cards.py

1. Cuts out each concept in output/concepts/ (plain background ~#18181B) to transparent PNG
   in cutouts/ using the same quadratic background model and edge unmixing as
   Assets/Equipment/Weapons/Icons2D/build_weapon_cards.py (no dark fringe).
2. Composes the neutral square card in the approved Shadow variation (cards/shadow/):
   256x256, 128x128 and 64x64 px, WITHOUT a baked-in count (the code draws the real stack).
3. Also exports the normalised square transparent cut-outs (256/128/64 px) in
   cutouts/square/ for direct use in the HUD or inventory without a card.

Requires Pillow, numpy, scipy and opencv-python.
"""
import json
import os
import numpy as np
import cv2
from scipy import ndimage
from PIL import Image, ImageDraw, ImageFilter, ImageEnhance

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.normpath(os.path.join(AQUI, '..', '..', '..', '..'))
CONCEITOS = os.path.join(RAIZ, 'output', 'concepts')

# Neutral palette (Common) of the approved Shadow variation (build_weapon_cards.py for weapons)
NEUTRO = dict(
    id='neutro',
    top='#101418',
    mid='#323d48',
    low='#7a8b9c',
    edge='#c3d2df',
    glow='#a4b8ca',
)
SOMBRA = dict(grad=.85, brilho=.35)

TAMANHOS = [256, 128, 64]
MESTRE = 768


def hexrgb(h):
    h = h.lstrip('#')
    return np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], np.float32)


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

    n2, lab2, st2, _ = cv2.connectedComponentsWithStats(fg.astype(np.uint8), connectivity=8)
    grande = np.zeros(n2, bool)
    grande[1:] = st2[1:, cv2.CC_STAT_AREA] >= 60
    fg = grande[lab2]

    interior = ndimage.binary_erosion(fg, iterations=2)
    orla = ndimage.binary_dilation(fg, iterations=1) & ~interior
    alfa = np.zeros((H, W), np.float32)
    alfa[interior] = 1
    alfa[orla] = np.clip((dist[orla] - 2.5) / 15.5, 0, 1)

    cor = img.copy()
    a = np.maximum(alfa, 1e-3)[..., None]
    un = fundo + d / a
    cor[orla] = np.clip(un[orla], 0, 255)
    fraco = orla & (alfa < .35)
    cor[fraco] = cor[fraco] * .4 + np.array([8, 8, 12], np.float32) * .6

    ys, xs = np.nonzero(alfa > .02)
    y0, y1 = max(0, ys.min() - margem), min(H, ys.max() + margem + 1)
    x0, x1 = max(0, xs.min() - margem), min(W, xs.max() + margem + 1)
    rgba = np.dstack([cor, alfa * 255])[y0:y1, x0:x1]
    return Image.fromarray(rgba.round().astype(np.uint8), 'RGBA')


def gradiente_vertical(W, H):
    t = np.linspace(0, 1, H, dtype=np.float32)[:, None]
    top, mid, low, edge = (hexrgb(NEUTRO[k]) for k in ('top', 'mid', 'low', 'edge'))
    stops = [
        (0, top),
        (.40, mid * .85 + top * .15),
        (.74, mid * .5 + low * .5),
        (.92, low),
        (1.0, low * .55 + edge * .45),
    ]
    out = np.zeros((H, 1, 3), np.float32)
    for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
        m = (t >= t0) & (t <= t1)
        f = ((t - t0) / max(t1 - t0, 1e-6))[..., None]
        seg = c0 + (c1 - c0) * f
        out[m[:, 0]] = seg[m[:, 0]]
    base = np.repeat(out, W, 1)
    escuro = np.repeat(np.repeat(top[None, None], H, 0), W, 1)
    return escuro + (base - escuro) * SOMBRA['grad']


def brilho_baixo(W, H):
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    rr = np.sqrt(((xx - W * .5) / (W * .6)) ** 2 + ((yy - H * 1.05) / (H * .75)) ** 2)
    a = np.clip(1 - rr, 0, 1) ** 1.6 * SOMBRA['brilho']
    return a[..., None], hexrgb(NEUTRO['glow'])


def vinheta(W, H, forca=.5):
    x = np.linspace(0, 1, W, dtype=np.float32)[None, :]
    l = np.clip(1 - x / .2, 0, 1) ** 1.5 + np.clip((x - .8) / .2, 0, 1) ** 1.5
    return (l * forca)[..., None]


def fundo_cartao(W, H):
    c = gradiente_vertical(W, H)
    a, g = brilho_baixo(W, H)
    c = c * (1 - a) + g * a
    c = c * (1 - vinheta(W, H, .5))
    return np.clip(c, 0, 255)


def preparar_objeto(rec):
    rgb = rec.convert('RGB')
    rgb = ImageEnhance.Contrast(rgb).enhance(1.10)
    rgb = ImageEnhance.Brightness(rgb).enhance(1.08)
    a = Image.merge('RGBA', (*rgb.split(), rec.split()[3]))
    bb = a.split()[3].getbbox()
    return a.crop(bb)


def colocar(obj, W, H):
    # Balanced vertical framing for pairs of cartridges with reflection below
    box = (W * .09, H * .06, W * .82, H * .74)
    s = min(box[2] / obj.width, box[3] / obj.height)
    w, h = max(1, round(obj.width * s)), max(1, round(obj.height * s))
    x = round(box[0] + (box[2] - w) / 2)
    # Aligns by the base of the box so the 5 calibres sit on the same "floor"
    y = round(box[1] + (box[3] - h))
    return obj.resize((w, h), Image.LANCZOS), x, y


def sombra_de(alfa, W, H, x, y, dx, dy, blur, op):
    sh = Image.new('L', (W, H), 0)
    sh.paste(alfa, (x + dx, y + dy))
    sh = sh.filter(ImageFilter.GaussianBlur(blur)).point(lambda p: int(p * op))
    return sh


def compor_sombra(obj0, W=MESTRE, H=MESTRE):
    bg = fundo_cartao(W, H)
    card = Image.fromarray(bg.astype(np.uint8), 'RGB').convert('RGBA')
    obj, x, y = colocar(obj0, W, H)
    alfa = obj.split()[3]
    S = min(W, H)

    # Subtle reflection on the card floor
    refl = obj.transpose(Image.FLIP_TOP_BOTTOM)
    ra = refl.split()[3]
    grad = Image.linear_gradient('L').resize(refl.size).point(lambda p: int(max(0, 255 - p * 3.8) * .26))
    ra = Image.fromarray((np.asarray(ra, np.float32) * np.asarray(grad, np.float32) / 255).astype(np.uint8))
    refl.putalpha(ra)
    ry = y + obj.height + round(S * .006)
    if ry < H:
        card.alpha_composite(refl, (x, ry))

    # Sombra projetada
    sh = sombra_de(alfa, W, H, x, y, round(S * .025), round(S * .05), S * .028, .80)
    preto = Image.new('RGBA', (W, H), (0, 0, 0, 255))
    preto.putalpha(sh)
    card = Image.alpha_composite(card, preto)

    card.alpha_composite(obj, (x, y))

    # Filete superior escuro e inferior da cor neutra (Sombra)
    d = ImageDraw.Draw(card, 'RGBA')
    edge = tuple(int(c) for c in hexrgb(NEUTRO['edge']))
    b = max(1, round(S * .012))
    d.rectangle([0, 0, W, b], fill=(0, 0, 0, 120))
    d.rectangle([0, H - b, W, H], fill=edge + (190,))
    return card


def quadrado_transparente(obj0, tam):
    canvas = Image.new('RGBA', (tam, tam), (0, 0, 0, 0))
    pad = tam * .08
    avail = tam - 2 * pad
    s = min(avail / obj0.width, avail / obj0.height)
    w, h = max(1, round(obj0.width * s)), max(1, round(obj0.height * s))
    resized = obj0.resize((w, h), Image.LANCZOS)
    x = round((tam - w) / 2)
    y = round(tam - pad - h)
    canvas.alpha_composite(resized, (x, y))
    return canvas


def main():
    with open(os.path.join(AQUI, 'ammo.json'), 'r', encoding='utf-8') as f:
        cfg = json.load(f)

    dir_rec = os.path.join(AQUI, 'cutouts')
    dir_rec_q = os.path.join(dir_rec, 'square')
    dir_sombra = os.path.join(AQUI, 'cards', 'shadow')
    os.makedirs(dir_rec_q, exist_ok=True)
    os.makedirs(dir_sombra, exist_ok=True)

    for m in cfg['ammo']:
        mid = m['id']
        src = os.path.join(CONCEITOS, m['conceito'])
        if not os.path.exists(src):
            raise FileNotFoundError(f'Conceito em falta: {src}')

        rec = recortar(src)
        rec.save(os.path.join(dir_rec, f'{mid}.png'))

        obj = preparar_objeto(rec)
        mestre = compor_sombra(obj, MESTRE, MESTRE)

        for tam in TAMANHOS:
            out_card = mestre.resize((tam, tam), Image.LANCZOS).convert('RGB')
            out_card.save(os.path.join(dir_sombra, f'{mid}_q{tam}.png'))

            out_trans = quadrado_transparente(obj, tam)
            out_trans.save(os.path.join(dir_rec_q, f'{mid}_q{tam}.png'))

        print(f'[OK] {mid}: cut-out ({rec.width}x{rec.height}) + Shadow cards {TAMANHOS}')


if __name__ == '__main__':
    main()
