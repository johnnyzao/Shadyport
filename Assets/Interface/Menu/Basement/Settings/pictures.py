"""Pictures of the Settings panel, cut from the approved renders.  python pictures.py

Reads output/settings-menu-01/jogavel (Blender renders, one pixel for each unit of the 1920 by 1080 plane of the panel) and writes
T_Panel*.png here and Source/Shadyport/UI/ShadyportSettingsParts.inl, with the place of every piece on its picture and on the plane.
"""
import os
from PIL import Image, ImageChops, ImageFilter
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(os.path.join(HERE, *['..'] * 5)); R = os.path.join(ROOT, 'output/settings-menu-01/jogavel')
load = lambda p: Image.open(os.path.join(R, p + '.png')).convert('RGBA')
OUT, ROWS = {}, []


def slide(im, dx): return im.transform(im.size, Image.AFFINE, (1, 0, dx, 0, 1, 0))
def row(name, sheet, x, y, w, h, px, py, pw, ph): ROWS.append(f'PANEL_PART({name},{sheet}, {x},{y},{w},{h}, {px},{py},{pw},{ph})')
four = lambda v: -(-v // 4) * 4

# What lies behind everything: the plate of the menu, and the whole panel of the match.
OUT['Plate'] = load('menu/plano').convert('RGB').crop((170, 92, 1750, 1008)); row('Plate', 'Plate', 0, 0, 1580, 916, 170, 92, 1580, 916)
OUT['Match'] = load('match/plano').crop((154, 76, 1338, 1024)); row('Body', 'Match', 0, 0, 1184, 948, 154, 76, 1184, 948)

# The lid of the match, outside and inside. Its plane is its own: from the hinge, and from its middle.
lid = Image.new('RGBA', (1776, 708))
for i, n in enumerate(('fora', 'dentro')): lid.paste(load(f'match/tampa-{n}').crop((367, 67, 1553, 1013)).resize((888, 708), Image.LANCZOS), (i * 888, 0))
OUT['Lid'] = lid; row('LidOut', 'Lid', 0, 0, 888, 708, 0, 0, 1186, 946); row('LidIn', 'Lid', 888, 0, 888, 708, 0, 0, 1186, 946)

# Switches, knobs and lamps, at two pixels for each unit. The middle of each one is its place on the plane.
P = load('menu/pecas')
CELL = [('Blank', 720, 580, 396, 34)] + [(f'Lever{i}', 300 + i * 130, 400, 52, 56) for i in range(5)] + [('Knob', 1000, 400, 52, 52), ('Slide', 1120, 400, 34, 38)] + \
    [('Off', 300, 220, 48, 60), ('On', 420, 220, 48, 60), ('QuitOn', 550, 220, 58, 66), ('QuitOff', 690, 220, 58, 66), ('Window', 1040, 220, 100, 38), ('LampOff', 800, 220, 22, 22), ('LampOn', 870, 220, 30, 30)]
parts = Image.new('RGBA', (1600, 660)); x = y = high = 0
for n, cx, cy, w, h in CELL:
    a, b = w * 4, h * 4
    if x + a > 1600: x, y, high = 0, y + high + 8, 0
    parts.paste(P.crop(((cx - w) * 2, (cy - h) * 2, (cx + w) * 2, (cy + h) * 2)), (x, y)); row(n, 'Parts', x, y, a, b, -w, -h, w * 2, h * 2); x += a + 8; high = max(high, b)
assert y + high <= 660; OUT['Parts'] = parts


def sheet(name, piece, x, y, w, h, dx=0):
    """A sheet with its shadow: middle and size of the paper."""
    im = slide(load(name), dx); edge = Image.new('L', im.size); edge.paste(255, (x - w // 2 - 14, y - h // 2 - 14, x + w // 2 + 30, y + h // 2 + 36)); edge = edge.filter(ImageFilter.GaussianBlur(5))
    im.putalpha(ImageChops.multiply(im.getchannel('A').point(lambda v: 0 if v < 4 else v), edge)); b = im.getbbox(); b = (b[0], b[1], b[0] + four(b[2] - b[0]), b[1] + four(b[3] - b[1]))
    return piece, im.crop(b), b


def pack(target, wide, items):
    x = y = high = 0; at = []
    for piece, im, b in items:
        if x and x + im.width > wide: x, y, high = 0, y + high + 4, 0
        at.append((x, y)); x += im.width + 4; high = max(high, im.height)
    out = Image.new('RGBA', (wide, four(y + high)))
    for (piece, im, b), (x, y) in zip(items, at): out.paste(im, (x, y)); row(piece, target, x, y, im.width, im.height, b[0], b[1], im.width, im.height)
    OUT[target] = out


keys, sight, note = sheet('menu/teclas', 'KeySheet', 1106, 550, 1240, 890), sheet('menu/mira', 'Sight', 1536, 550, 400, 880), sheet('menu/nota', 'Note', 1536, 340, 400, 270)
wide, strip = sheet('match/larga', 'WideSheet', 896, 545, 830, 890, 402), sheet('match/tira', 'Strip', 900, 914, 790, 120, 402)
pack('Keys', four(keys[1].width), [keys]); pack('Notes', four(sight[1].width + note[1].width + 4), [sight, note]); pack('Sheets', four(max(wide[1].width, strip[1].width)), [wide, strip])
paper = Image.new('RGB', (960, 270))
for i, (m, dx) in enumerate((('menu', 0), ('match', 402))): paper.paste(slide(load(m + '/papel'), dx).convert('RGB').filter(ImageFilter.GaussianBlur(3)).resize((480, 270), Image.LANCZOS), (i * 480, 0))
OUT['Paper'] = paper
# How bright a piece of paper is in each part of the plane: 24 by 14 points, first the menu and then the match.
grid = [[round(sum(paper.getpixel((i * 480 + min(479, round(c * 479 / 23)), round(r * 269 / 13)))) / 3 / 2.55) for c in range(24)] for i in (0, 1) for r in range(14)]
for i in (0, 1):  # Outside the paper of the render: the nearest lit point.
    part = [list(r) for r in grid[i * 14:i * 14 + 14]]; lit = [(r, c) for r in range(14) for c in range(24) if part[r][c] > .6 * max(map(max, part))]
    for r in range(14):
        for c in range(24):
            a, b = min(lit, key=lambda q: (q[0] - r) ** 2 + (q[1] - c) ** 2); grid[i * 14 + r][c] = part[a][b] if (r, c) not in lit else part[r][c]
LIGHT = '#ifdef PANEL_LIGHT\n// Light on the plane, in percent: 24 by 14 points, first the menu and then the match.\n' + '\n'.join(','.join(map(str, r)) + ',' for r in grid) + '\n#endif\n'
for n, im in OUT.items(): im.save(os.path.join(HERE, f'T_Panel{n}.png'), optimize=True); print(n, im.size, im.mode)
with open(os.path.join(ROOT, 'Source/Shadyport/UI/ShadyportSettingsParts.inl'), 'w', newline='\n') as f:
    f.write('// Written by Assets/Interface/Menu/Basement/Settings/pictures.py.\n#ifdef PANEL_SHEET\n// Picture and its size in pixels.\n' + '\n'.join(f'PANEL_SHEET({n}, {im.width},{im.height})' for n, im in OUT.items()) +
            '\n#endif\n#ifdef PANEL_PART\n// Piece, picture, place on it in pixels, and place on the plane of the panel. Switches are placed by their middle.\n' + '\n'.join(ROWS) + '\n#endif\n' + LIGHT)
