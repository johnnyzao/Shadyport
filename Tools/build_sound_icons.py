"""Build the white silhouettes of the visual sound indicator, in the style of the hotbar ones.

Each picture is the outline of a painted cutout with a few wide cuts, as in build_hotbar_ghosts.py. The strip has
64 px cells in the order of EShadyportCue and is embedded in Source/Shadyport/UI/ShadyportArcIcons.inl.
"""

import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage

root = Path(__file__).resolve().parents[1]
cutouts = root / 'Assets/Interface/HUD/Sound'
target = root / 'Source/Shadyport/UI/ShadyportArcIcons.inl'
CELL = 64
VISUAL = 50
LIMIT = 60
S = 4


class Shape:
    """Opacity of a 256-unit cutout, with cuts given in the same units."""

    def __init__(self, name, smooth=9):
        image = Image.open(cutouts / f'{name}.png').convert('RGBA')
        big = image.resize((image.width * S, image.height * S), Image.Resampling.LANCZOS)
        mask = np.asarray(big.getchannel('A').filter(ImageFilter.MedianFilter(smooth))) > 128
        self.mask = Image.fromarray((ndimage.binary_fill_holes(mask) * 255).astype(np.uint8))
        self.draw = ImageDraw.Draw(self.mask)

    def poly(self, *points, fill=0):
        self.draw.polygon([(x * S, y * S) for x, y in points], fill=fill)

    def line(self, *points, width=9, fill=0):
        points = [(x * S, y * S) for x, y in points]
        self.draw.line(points, fill=fill, width=round(width * S), joint='curve')
        half = width * S / 2
        for x, y in (points[0], points[-1]):
            self.draw.ellipse((x - half, y - half, x + half, y + half), fill=fill)

    def disc(self, x, y, rx, ry=None, fill=0):
        ry = ry or rx
        self.draw.ellipse(((x - rx) * S, (y - ry) * S, (x + rx) * S, (y + ry) * S), fill=fill)


def steps():
    s = Shape('Steps')
    s.line((-8, 172), (44, 160), (100, 176), (150, 178), (190, 158), (262, 148), width=10)
    for x, y in ((160, 52), (152, 80), (138, 108)):
        s.line((x - 34, y + 6), (x + 14, y - 2), width=9)
    return s


def car():
    s = Shape('Car', 21)
    s.poly((90, 26), (128, 14), (166, 15), (148, 62), (62, 60))
    s.poly((180, 18), (198, 15), (202, 50), (168, 58))
    s.poly((210, 16), (222, 18), (234, 44), (212, 48))
    s.poly((20, 98), (74, 108), (72, 122), (18, 112))
    s.line((104, 112), (124, 102), width=11)
    s.disc(150, 136, 24, 36)
    s.disc(150, 137, 14, 25, 255)
    s.disc(240, 96, 9, 17)
    return s


def motorcycle():
    s = Shape('Motorcycle')
    # The space between the wheels and the frame was filled with the holes.
    s.mask = Image.open(cutouts / 'Motorcycle.png').convert('RGBA').getchannel('A')
    s.mask = s.mask.resize((s.mask.width * S, s.mask.height * S), Image.Resampling.LANCZOS).filter(ImageFilter.MedianFilter(15))
    s.draw = ImageDraw.Draw(s.mask)
    for x, y, r in ((38, 130, 26), (210, 138, 34)):
        s.disc(x, y, r)
        s.disc(x, y, r * .42, fill=255)
    s.line((38, 130), (84, 118), width=9, fill=255)
    s.line((210, 138), (172, 70), width=11, fill=255)
    s.disc(100, 116, 12)
    s.line((56, 74), (92, 80), (138, 62), width=8)
    return s


def blast(x, y, points, outer, inner, turn=-90.0):
    return [(x + math.cos(math.radians(turn + 180 * i / points)) * (inner if i % 2 else outer),
             y + math.sin(math.radians(turn + 180 * i / points)) * (inner if i % 2 else outer)) for i in range(points * 2)]


def explosion():
    s = Shape('Explosion', 31)
    s.poly(*blast(126, 104, 9, 84, 44))
    s.poly(*blast(126, 104, 9, 62, 30), fill=255)
    return s


def glass():
    s = Shape('Glass', 5)
    s.poly((106, 72), (128, 66), (146, 70), (158, 62), (168, 90), (180, 116), (172, 140), (150, 134), (128, 128), (100, 134), (106, 112), (96, 98))
    for line in (((36, 48), (102, 82)), ((104, 24), (122, 68)), ((168, 10), (158, 66)), ((166, 90), (206, 64)),
                 ((178, 116), (216, 104)), ((150, 134), (148, 184)), ((104, 128), (54, 190)), ((34, 118), (98, 100))):
        s.line(*line, width=7)
    return s


def door():
    s = Shape('Door', 21)
    s.poly((62, 78), (112, 24), (216, 14), (222, 86), (104, 104), (98, 88))
    s.line((4, 132), (92, 128), (250, 92), width=8)
    s.line((202, 126), (232, 120), width=12)
    return s


def drawer():
    s = Shape('Drawer', 21)
    s.poly((26, 56), (146, 14), (226, 38), (92, 86))
    s.line((86, 92), (92, 196), width=8)
    s.line((86, 90), (254, 34), width=8)
    s.line((150, 112), (154, 124), (180, 122), (206, 102), (208, 88), width=10)
    return s


def crash():
    s = Shape('Crash', 9)
    s.line((26, 34), (60, 62), (132, 74), (190, 72), (232, 46), width=9)
    s.poly((34, 72), (124, 100), (118, 116), (40, 90))
    s.poly((146, 90), (206, 90), (206, 118), (152, 116))
    s.line((132, 84), (122, 116), (134, 134), (116, 156), (128, 184), width=9)
    s.poly((136, 152), (166, 156), (164, 172), (138, 166))
    return s


def tyre():
    s = Shape('Tyre', 9)
    s.disc(138, 112, 56, 78)
    s.disc(138, 114, 42, 60, 255)
    s.disc(138, 114, 13, 18)
    for a in range(0, 360, 60):
        s.disc(138 + 27 * math.cos(math.radians(a)), 114 + 40 * math.sin(math.radians(a)), 7, 9)
    for y in (50, 84, 118, 152):
        s.line((14 if y in (84, 118) else 26, y + 8), (58, y - 6), width=8)
    s.poly((150, 26), (186, 18), (178, 44), (206, 52), (190, 78), (176, 48), (158, 44))
    return s


def ring(s, x, y, radius):
    for r, fill in ((radius + 7, 0), (radius, 255), (radius - 10, 0)):
        s.disc(x, y, r, fill=fill)


def frag():
    s = Shape('Frag', 21)
    s.line((-8, 168), (90, 174), (186, 164), width=11)
    ring(s, 130, 68, 38)
    return s


def can(name):
    s = Shape(name, 21)
    s.line((-8, 74), (50, 80), (102, 76), width=8)
    ring(s, 86, 44, 28)
    return s


def flash():
    s = can('Flash')
    s.poly((64, 100), (24, 160), (46, 160), (34, 210), (78, 144), (54, 144))
    return s


def smoke():
    s = can('Smoke')
    for x, y, r in ((34, 160, 19), (54, 140, 22), (72, 160, 19), (52, 168, 17)):
        s.disc(x, y, r)
    return s


def gas():
    s = can('Gas')
    s.disc(52, 140, 35, 38)
    s.disc(38, 136, 11, 12, 255)
    s.disc(66, 136, 11, 12, 255)
    s.disc(52, 168, 11, 11, 255)
    return s


def gunfire():
    """Two cartridges, tilted like the ammunition pictures."""
    s = Shape('Frag')
    s.mask = Image.new('L', (256 * S, 256 * S), 0)
    s.draw = ImageDraw.Draw(s.mask)
    for x, top in ((78, 40), (160, 16)):
        s.disc(x, top + 52, 25, 52, 255)
        s.poly((x - 25, top + 52), (x + 25, top + 52), (x + 25, top + 74), (x - 25, top + 74), fill=255)
        s.poly((x - 25, top + 84), (x + 25, top + 84), (x + 33, top + 104), (x + 33, top + 186), (x - 33, top + 186), (x - 33, top + 104), fill=255)
        s.poly((x - 33, top + 196), (x + 33, top + 196), (x + 33, top + 212), (x - 33, top + 212), fill=255)
    s.mask = s.mask.rotate(-24, Image.Resampling.BICUBIC, expand=True)
    return s


def cell(shape):
    """The same visual size for all, centred, never past the edge of the cell."""
    mask = shape.mask.crop(shape.mask.getbbox())
    scale = min(VISUAL / (mask.width * mask.height) ** .5, LIMIT / max(mask.size))
    small = mask.resize((round(mask.width * scale), round(mask.height * scale)), Image.Resampling.LANCZOS)
    card = Image.new('L', (CELL, CELL), 0)
    card.paste(small, ((CELL - small.width) // 2, (CELL - small.height) // 2))
    return card


if __name__ == '__main__':
    order = (steps, car, motorcycle, gunfire, frag, flash, smoke, gas, explosion, glass, door, drawer, crash, tyre)
    strip = Image.new('RGBA', (CELL * len(order), CELL), (255, 255, 255, 0))
    alpha = Image.new('L', strip.size, 0)
    for index, build in enumerate(order):
        alpha.paste(cell(build()), (index * CELL, 0))
    strip.putalpha(alpha)
    strip.save(cutouts / 'T_Sound_Strip.png', optimize=True)
    data = (cutouts / 'T_Sound_Strip.png').read_bytes()
    lines = [','.join(map(str, data[i:i + 24])) for i in range(0, len(data), 24)]
    target.write_text('// Written by Tools/build_sound_icons.py: 64 px per cell, in the order of EShadyportCue.\n' + ',\n'.join(lines) + '\n', newline='\n')
    print(len(order), 'icons', len(data), 'bytes')
