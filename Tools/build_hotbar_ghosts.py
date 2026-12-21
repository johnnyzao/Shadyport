"""Build the flat white hotbar silhouettes from the approved 2D item cutouts.

Each picture is the outline of the item with a few wide cuts for the parts that identify it. The square
pictures share one visual size (geometric mean of width and height), so the HUD draws them all in the
same area. Import with Tools/import_hotbar_icons.py.
"""

from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter

root = Path(__file__).resolve().parents[1] / 'Assets'
output = root / 'Interface/HUD/Hotbar'
SIDE = 128
VISUAL = 96


def outline(path, scale=1, smooth=1):
    """The cutout trimmed to its content, and its opacity as a solid shape."""
    image = Image.open(root / path).convert('RGBA')
    image = image.crop(image.getchannel('A').point(lambda a: 255 if a > 24 else 0).getbbox())
    image = image.resize((image.width * scale, image.height * scale), Image.Resampling.LANCZOS)
    # A wide median drops the nicks that the painted edge leaves on a flat shape.
    return image, image.getchannel('A').filter(ImageFilter.MedianFilter(smooth))


def line(draw, points, width, fill=0):
    draw.line(points, fill=fill, width=width, joint='curve')
    for x, y in (points[0], points[-1]):
        draw.ellipse((x - width / 2, y - width / 2, x + width / 2, y + width / 2), fill=fill)


def grenade():
    _, mask = outline('Grenades/Caldera/Icons2D/cutouts/tremor.png')
    draw = ImageDraw.Draw(mask)
    line(draw, [(-20, 316), (120, 326), (250, 326), (345, 316)], 20)
    line(draw, [(90, 184), (200, 184)], 18)
    x, y = 258, 130
    for radius, fill in ((94, 0), (76, 255), (50, 0)):
        draw.ellipse((x - radius, y - radius, x + radius, y + radius), fill=fill)
    return mask


def medic_kit():
    image, mask = outline('Equipment/Medical/Icons2D/cutouts/medickit.png', smooth=31)
    lid = Image.new('L', mask.size, 0)
    ImageDraw.Draw(lid).rectangle((380, 60, 700, 250), fill=255)
    cross = Image.fromarray(((np.asarray(image)[..., :3].min(axis=2) > 140) * 255).astype(np.uint8))
    cross = ImageChops.multiply(cross, lid).filter(ImageFilter.MedianFilter(9))
    left, top, right, bottom = cross.getbbox()
    cross = cross.crop((left, top, right, bottom)).resize((round((right - left) * 1.6), round((bottom - top) * 1.6)))
    centre = (left + right) // 2, (top + bottom) // 2 + 14
    mask.paste(0, (centre[0] - cross.width // 2, centre[1] - cross.height // 2), cross)
    draw = ImageDraw.Draw(mask)
    line(draw, [(-20, 296), (745, 520), (1100, 300)], 40)
    return mask


def bag():
    _, mask = outline('Equipment/Backpacks/Duffel/Icon2D/T_Duffel_Icon2D.png', 4, 21)
    draw = ImageDraw.Draw(mask)
    at = lambda *points: [(x * 4, y * 4) for x, y in points]
    draw.polygon(at((112, 24), (142, 24), (150, 46), (104, 42)), fill=0)
    line(draw, at((-5, 66), (188, 92), (250, 62)), 34)
    line(draw, at((188, 92), (188, 175)), 30)
    line(draw, at((44, 98), (44, 124), (50, 131), (132, 144), (138, 138), (138, 111)), 26)
    line(draw, at((44, 98), (138, 111)), 26)
    return mask


def white(mask, size):
    """Resize the opacity alone: the colour is white everywhere."""
    picture = Image.new('RGBA', size, (255, 255, 255, 0))
    picture.putalpha(mask.resize(size, Image.Resampling.LANCZOS))
    return picture


def square(mask, squeeze=1.0):
    """Same visual size for all, centred halfway between the limits of the shape and its centre of mass."""
    mask = mask.crop(mask.getbbox())
    width = mask.width * squeeze
    scale = VISUAL / (width * mask.height) ** .5
    small = mask.resize((round(width * scale), round(mask.height * scale)), Image.Resampling.LANCZOS)
    ink = np.asarray(small, dtype=np.float32)
    mass = [(ink.sum(axis=axis) * (np.arange(length) + .5)).sum() / ink.sum() for axis, length in enumerate(small.size)]
    left, top = (round(SIDE / 2 - (length / 2 + centre) / 2) for length, centre in zip(small.size, mass))
    assert min(left, top) >= 0 and left + small.width <= SIDE and top + small.height <= SIDE, (left, top, small.size)
    card = Image.new('L', (SIDE, SIDE), 0)
    card.paste(small, (left, top))
    print(small.size, (left, top))
    return white(card, card.size)


if __name__ == '__main__':
    _, rifle = outline('Equipment/Weapons/Icons2D/cutouts/ak47.png')
    pictures = {
        'Rifle': white(rifle, (384, round(384 * rifle.height / rifle.width))),
        'Frag': square(grenade()),
        'Medkit': square(medic_kit(), .84),
        'Bag': square(bag(), .84),
    }
    for name, picture in pictures.items():
        picture.save(output / f'T_Hotbar_Ghost_{name}.png')
