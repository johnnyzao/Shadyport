"""Pictures of the hard case of the STORE page.  python textures.py

T_StoreSkin: every solid piece, alpha = metal. T_StoreArt: what the game prints on the sheets, and the pencil of the tag.
cutouts.json: outline of each weapon in the foam. ink.json: where each pencil word is in T_StoreArt.
The pencil needs segoescb.ttf, a font of Windows, like the phone. Only the finished picture enters the game, never the font.
"""
import json
from pathlib import Path
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[4]
STUDY, PREVIEW = ROOT / 'output/loja-menu-02', ROOT / '.runtime/previews/shadyport-loja-01/img'
SOURCE = HERE / 'source'       # the pictures of the approved preview, kept here
WORDS = [*'0123456789', 'SC short', 'faltam', 'SC',
         'payment declined', 'payment pending', 'not eligible', 'already owned', 'unavailable',
         'pagamento recusado', 'pagamento pendente', 'não elegível', 'já adquirido', 'indisponível']
LONG = dict(MK4A=.7812, AWX=.80, DesertHawk=.42, KA47=.79, MX7=.62, R880=.80)


def keep():
    SOURCE.mkdir(exist_ok=True)
    for name in [f'placa{i}.webp' for i in range(6)] + ['kraft.webp', 'papel.webp']:
        if not (SOURCE / name).exists():
            (SOURCE / name).write_bytes((PREVIEW / name).read_bytes())
    cuts = {}
    for name in LONG:
        k, side = (.93, 1) if name == 'MK4A' else (1, -1)
        points = np.array(json.loads((STUDY / f'sil/{name}.json').read_text()), 'float32') * k
        thin = cv2.approxPolyDP((points * 10000).astype('int32'), 11, True)[:, 0] / 10000
        cuts[name] = [[round(float(x) * side, 4), round(float(y), 4)] for x, y in thin][::side]
        print(name, len(points), '->', len(thin))
    (HERE / 'cutouts.json').write_text(json.dumps(dict(long=LONG, outline=cuts)) + '\n')


def srgb(v):
    v = np.clip(v, 0, 1)
    return np.where(v <= .0031308, v * 12.92, 1.055 * v ** (1 / 2.4) - .055)


def skin():
    rng = np.random.default_rng(4)
    out = np.zeros((1024, 1024, 4))
    def noise(h, w, cells):
        total = np.zeros((h, w))
        for cell, power in cells:
            small = rng.random((h // cell + 2, w // cell + 2)).astype('float32')
            total += cv2.resize(small, (w, h), interpolation=cv2.INTER_LINEAR) * power
        return total / sum(p for _, p in cells)
    # Foam, seen from above over the whole case, and the pebbled shell.
    foam = (.55 + .9 * noise(392, 1024, ((1, .55), (3, .25), (64, .2))))[..., None] * np.array([.032, .032, .035])
    out[:392, :, :3] = srgb(foam)
    shell = (.45 + 1.1 * noise(112, 1024, ((3, .6), (6, .25), (90, .15))))[..., None] * np.array([.022, .024, .027])
    out[396:508, :, :3] = srgb(shell)
    coin = cv2.cvtColor(cv2.imread(str(ROOT / 'Assets/Interface/Menu/Drum/T_UiCoin.png'), -1), cv2.COLOR_BGRA2RGBA)
    box = cv2.boundingRect((coin[..., 3] > 128).astype('uint8'))
    coin = cv2.resize(coin[box[1]:box[1] + box[3], box[0]:box[0] + box[2]], (256, 256), interpolation=cv2.INTER_AREA) / 255.
    gold = srgb(np.array([.80, .46, .08]))
    out[512:768, :256, :3] = coin[..., :3] * coin[..., 3:] + gold * (1 - coin[..., 3:])
    out[512:768, :256, 3] = .35
    # Sixty coins on their edge.
    for y in range(512):
        part = y / 512 * 60 % 1
        out[512 + y, 264:328, :3] = srgb(np.array([.80, .46, .08]) * (.28 if part < .2 else 1.1 if part < .5 else .8))
    out[512:1024, 264:328, 3] = .75
    patches = dict(alu=(.52, .53, .54, .72), steel=(.30, .31, .32, .72), rubber=(.018, .018, .020, 0), deep=(.010, .010, .011, 0),
                   cord=(.42, .36, .27, 0), paper=(.62, .57, .47, 0), kraft=(.40, .28, .15, 0), gold=(.80, .46, .08, .72))
    for i, colour in enumerate(patches.values()):
        x, y = 336 + i % 8 * 72, 512
        grain = (.8 + .4 * noise(200, 64, ((2, .3), (16, .5), (40, .2))))[..., None]
        out[y:y + 200, x:x + 64, :3] = srgb(np.array(colour[:3]) * grain)
        out[y:y + 200, x:x + 64, 3] = colour[3]
    Image.fromarray((np.clip(out, 0, 1) * 255 + .5).astype('uint8')).save(HERE / 'T_StoreSkin.png')


def art():
    sheet = Image.new('RGBA', (2048, 1536), (0, 0, 0, 0))
    def put(name, x, y, w, h, crop=None):
        im = Image.open(SOURCE / name).convert('RGBA')
        sheet.paste((im.crop(crop) if crop else im).resize((w, h), Image.LANCZOS), (x, y))
    for i in range(6):
        put(f'placa{i}.webp', i % 2 * 624, i // 2 * 288, 620, 280)
    put('kraft.webp', 1252, 0, 440, 595)
    put('papel.webp', 1252, 600, 760, 420)
    coin = Image.open(ROOT / 'Assets/Interface/Menu/Drum/T_UiCoin.png').convert('RGBA')
    sheet.paste(coin.resize((320, 320), Image.LANCZOS), (1704, 0))
    # Marks of the finish plates: favourite and in rotation, drawn four times larger.
    big = Image.new('RGBA', (1040, 480), (0, 0, 0, 0))
    pen = ImageDraw.Draw(big)
    for x in (240, 760):
        pen.ellipse((x - 232, 8, x + 232, 472), fill=(240, 234, 220, 255))
    radius = lambda k: 232 * (.31 if k % 2 else .74)
    pen.polygon([(240 + radius(k) * np.sin(k * np.pi / 5), 240 - radius(k) * np.cos(k * np.pi / 5)) for k in range(10)], fill=(222, 150, 10, 255))
    for turn in (.35, .35 + np.pi):
        pen.arc((760 - 136, 240 - 136, 760 + 136, 240 + 136), np.degrees(turn), np.degrees(turn + 2.3), fill=(24, 84, 52, 255), width=40)
        end = turn + 2.45
        x, y, c, s = 760 + 116 * np.cos(end), 240 + 116 * np.sin(end), np.cos(end + np.pi / 2), np.sin(end + np.pi / 2)
        pen.polygon([(x + a * c - b * s, y + a * s + b * c) for a, b in ((65, 0), (-32, -58), (-32, 58))], fill=(24, 84, 52, 255))
    sheet.paste(big.resize((260, 120), Image.LANCZOS), (1704, 330))
    font = ImageFont.truetype('C:/Windows/Fonts/segoescb.ttf', 62)
    draw, x, y, ink = ImageDraw.Draw(sheet), 8, 1036, {}
    for word in WORDS:
        wide = round(draw.textlength(word, font=font))
        if x + wide + 24 > 2040:
            x, y = 8, y + 100
        # White ink; the game gives it the colour of the pencil. 12 pixels of room on both sides, baseline 68 below the top.
        draw.text((x + 12, y + 68), word, font=font, fill=(255, 255, 255, 255), anchor='ls')
        ink[word] = [x, y, wide + 24]
        x += wide + 32
    assert y + 98 <= 1536, y
    # Clear pixels keep the colour of the ink, so that the edge does not darken.
    a = np.array(sheet)
    a[1032:][a[1032:, :, 3] == 0, :3] = 255
    Image.fromarray(a).save(HERE / 'T_StoreArt.png')
    (HERE / 'ink.json').write_text(json.dumps(dict(px=62, room=12, base=68, high=98, words=ink), ensure_ascii=False) + '\n', encoding='utf-8')
    print('ink ends at', y + 98)


keep(); skin(); art()
