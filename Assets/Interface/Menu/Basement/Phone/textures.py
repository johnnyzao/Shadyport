"""Paper textures of the phone page: python textures.py

T_PhoneDesk: the torn note, the notepad and the pencil. T_PhoneInk: every line Ksum's page can show, in pencil, English on
the left and Portuguese on the right. The amounts are read from MissionRules.h; Tests/phone_page.py checks they still match.
"""
import json
import re
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
RULES = (HERE.parents[4] / 'Source/Shadyport/Gameplay/Heists/Missions/MissionRules.h').read_text(encoding='utf-8')
PAY = [int(v) for v in re.search(r'Credits\[\]=\{([\d,]+)\}', RULES)[1].split(',')]
PICKS = int(re.search(r'Picks=(\d+)', RULES)[1])
HAND = 'C:/Windows/Fonts/segoescb.ttf'
cash = lambda n: f'{n:,}'.replace(',', ' ')
# In the order of ShadyportTrust::KsumJobs.
LINES = [
    [('First Night', 'Small house, sell at the dock', f'{cash(PAY[1])} cr + {PICKS} lockpicks'),
     ('Primeira noite', 'Casa pequena, vender no cais', f'{cash(PAY[1])} cr + {PICKS} gazuas')],
    [('Quiet Hands', 'Empty a house, no alarm', f'{cash(PAY[3])} cr'),
     ('Mãos leves', 'Limpar uma casa, sem alarme', f'{cash(PAY[3])} cr')],
    [('Shopping List', 'Cash, lockpick, silk: 3 places', f'{cash(PAY[2])} cr'),
     ('Lista de compras', 'Notas, gazua, seda: 3 sítios', f'{cash(PAY[2])} cr')]]


def write(draw, x, y, text, px, limit=0):
    font = ImageFont.truetype(HAND, px)
    while limit and draw.textlength(text, font=font) > limit:
        px -= 1
        font = ImageFont.truetype(HAND, px)
    draw.text((x, y), text, font=font, fill=255, anchor='lm')


def ink():
    page = Image.new('L', (1024, 512))
    draw = ImageDraw.Draw(page)
    for row, job in enumerate(LINES):
        for column, (name, what, pay) in enumerate(job):
            x, y = column * 512 + 4, row * 128
            write(draw, x, y + 27, name, 44, 500)
            write(draw, x, y + 72, what, 28, 500)
            write(draw, x, y + 108, pay, 28, 500)
    write(draw, 4, 384 + 48, 'KSUM', 65)
    white = Image.new('RGBA', page.size, (255, 255, 255, 0))
    white.putalpha(page)
    white.save(HERE / 'T_PhoneInk.png')
    (HERE / 'ink.json').write_text(json.dumps(dict(pay=[PAY[i] for i in (1, 3, 2)], picks=PICKS)) + '\n', encoding='utf-8')


def desk():
    rng = np.random.default_rng(4)
    grain = np.asarray(Image.fromarray(rng.integers(0, 255, (128, 256), np.uint8)).resize((1024, 512), Image.BICUBIC), float) / 255 - .5
    fine = rng.random((512, 1024)) - .5
    base = np.zeros((512, 1024, 3))
    base[:] = (213, 204, 181)                       # paper
    base[:, 704:768] = (58, 55, 52)                 # card under the pad
    base[:, 768:832] = (74, 74, 80)                 # wire
    base[:, 832:928] = (173, 86, 41)                # pencil
    base[:, 928:] = (181, 144, 102)                 # wood of the tip
    base[448:, 928:] = (40, 38, 38)                 # lead
    base *= (1 + .07 * grain + .05 * fine)[..., None]
    page = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8))
    layer = Image.new('L', page.size)
    draw = ImageDraw.Draw(layer)
    for text, y, px in (('KSUM', 160, 84), ('22 555 0147', 300, 62)):
        draw.text((330, y), text, font=ImageFont.truetype(HAND, px), fill=235, anchor='mm')
    page.paste((38, 35, 31), (0, 0), layer)
    page.save(HERE / 'T_PhoneDesk.png')


ink()
desk()
