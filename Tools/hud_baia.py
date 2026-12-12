"""Bake the matte-clay map of Baía with Python, Pillow and NumPy.

Projection is shared with the HUD: +X up, +Y right, three px per metre.
"""
from pathlib import Path
from random import Random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

from baia import district

WIDTH, HEIGHT = 1440, 1104
OUTPUT = Path(__file__).resolve().parents[1] / "Assets/Interface/HUD" / "Baia.png"

ROOFS = (
    (177, 86, 66), (174, 101, 73), (198, 122, 85), (160, 79, 67),
    (187, 111, 77), (161, 98, 80), (193, 113, 89), (147, 84, 74),
)
STONE = (226, 200, 160)
CHALK = (241, 220, 178)
PAVEMENT = (195, 176, 143)
ROAD = (94, 122, 124)
PETROL = (53, 89, 99)
MINT = (105, 163, 142)
CORAL = (207, 123, 102)


def project(x, y):
    return (y + 240) * 3, (190 - x) * 3


def footprint(box):
    left, top = project(box.x + box.dx / 2, box.y - box.dy / 2)
    right, bottom = project(box.x - box.dx / 2, box.y + box.dy / 2)
    return left, top, right, bottom


def resize_rect(rect, pad=0, dx=0, dy=0):
    left, top, right, bottom = rect
    return left - pad + dx, top - pad + dy, right + pad + dx, bottom + pad + dy


def tone(rgb, amount):
    return tuple(max(0, min(255, v + amount)) for v in rgb)


def rounded(draw, rect, radius, colour):
    draw.rounded_rectangle(rect, radius=radius, fill=colour)


def slab(draw, rect, colour, depth=4, radius=6, rim=2):
    """Round the exposed edges and offset only the wall by the apparent height."""
    rounded(draw, resize_rect(rect, dx=depth * .55, dy=depth), radius, tone(colour, -46))
    rounded(draw, rect, radius, tone(colour, 21))
    if min(rect[2] - rect[0], rect[3] - rect[1]) > 2 * rim:
        rounded(draw, resize_rect(rect, -rim, dx=1, dy=1), max(1, radius - 1), colour)


def sea():
    yy, xx = np.mgrid[:HEIGHT, :WIDTH].astype(np.float32)
    across = (xx / WIDTH + yy / HEIGHT) / 2
    waves = np.sin(yy * .31 + np.sin(xx * .018 + yy * .036) * 1.7)
    waves *= np.clip(np.sin(xx * .018 - yy * .007), 0, 1)
    mottling = np.sin(xx * .019 + yy * .012) * np.sin(yy * .023)
    surface = 1.8 * waves + 2.4 * mottling
    cold = np.array([36, 88, 98], dtype=np.float32)
    light = np.array([53, 143, 143], dtype=np.float32)
    rgb = light[None, None, :] + across[:, :, None] * (cold - light)
    return Image.fromarray(np.uint8(rgb + surface[:, :, None]))


def draw_water_lines(draw, rng):
    # Broken crests are faint well offshore, with a tighter wash by the quays.
    for _ in range(220):
        x, y = rng.randrange(WIDTH), rng.randrange(HEIGHT)
        length = rng.randrange(6, 32)
        draw.arc((x, y, x + length, y + rng.randrange(3, 10)), 25, 167,
                 fill=(79, 154, 151), width=1)
    for offset, colour in ((31, (88, 160, 153)), (16, (106, 175, 161)),
                           (8, (117, 184, 169))):
        for start, end in ((56, 512), (928, 1382)):
            draw.line((start, 129 - offset, end, 129 - offset),
                      fill=colour, width=1)
    for x in (677, 765):
        for i in range(3):
            draw.arc((x - i * 5, 43 - i * 4, x + 23 + i * 5, 74 + i * 5),
                     194, 335, fill=(122, 185, 171), width=1)


def cobbles(draw, rect, base, size=9):
    rounded(draw, rect, 8, base)
    left, top, right, bottom = map(int, rect)
    for row, y in enumerate(range(top + 6, bottom - 4, 6)):
        draw.line((left + 5, y, right - 5, y), fill=tone(base, -9))
        for x in range(left + 5 + row % 2 * (size // 2), right - 4, size):
            draw.line((x, y - 4, x, y - 1), fill=tone(base, -12))


def tiles(draw, rect, colour, pitch=8):
    left, top, right, bottom = rect
    radius = min(7, (bottom - top) / 3)
    slab(draw, rect, colour, depth=2, radius=radius, rim=1)
    centre = (left + right) * .5
    rounded(draw, (left + 2, top + 2, centre + 1, bottom - 2),
            max(1, radius - 2), tone(colour, 11))
    for row, y in enumerate(range(int(top) + 5, int(bottom) - 4, 5)):
        draw.line((left + 4, y, right - 4, y), fill=tone(colour, -9))
        for x in range(int(left) + 5 + pitch // 2 * (row % 2), int(right) - 4, pitch):
            draw.line((x, y - 3, x, y - 1), fill=tone(colour, -14))
    draw.line((centre, top + 3, centre, bottom - 3), fill=tone(colour, 23), width=2)
    draw.line((centre + 2, top + 4, centre + 2, bottom - 4), fill=tone(colour, -18))


def roof(draw, box, index):
    rect = footprint(box)
    left, top, right, bottom = rect
    depth = min(10, box.dz * .65)
    wall = (223, 196, 159) if index % 3 else (190, 201, 188)
    slab(draw, rect, wall, depth=depth + 4, radius=7)
    for x in range(int(left) + 9, int(right) - 7, 11):
        rounded(draw, (x, bottom + depth - 3, x + 4, bottom + depth + 1), 1, PETROL)
        draw.line((x - 1, bottom + depth + 2, x + 6, bottom + depth + 2),
                  fill=tone(wall, 12))
    for y in range(int(top) + 10, int(bottom) - 4, 11):
        rounded(draw, (right + depth * .45 - 1, y + 3, right + depth * .45 + 2, y + 8),
                1, PETROL)
    rounded(draw, resize_rect(rect, 1), 7, tone(wall, 16))
    bays = 5
    height = (bottom - top) / bays
    for bay in range(bays):
        base = top + height * bay
        colour = ROOFS[(index * 5 + bay // 2 + bay) % len(ROOFS)]
        tiles(draw, (left + 2, base + 1, right - 2, base + height - 1), colour)
        if (bay + index) % 3 != 1:
            cx = (left + right) / 2 + ((bay + index) % 4 - 1.5) * 7
            cy = base + 5 + height * .32
            slab(draw, (cx - 3, cy - 3, cx + 3, cy + 3), STONE, radius=2, depth=2, rim=1)
            draw.rectangle((cx - 1, cy - 1, cx + 1, cy + 1), fill=tone(colour, -28))


def garage(draw, box):
    rect = footprint(box)
    left, top, right, bottom = rect
    colour = MINT if box.y < 0 else CORAL
    slab(draw, rect, STONE, radius=7, depth=8)
    slab(draw, resize_rect(rect, -2), tone(colour, -18), radius=6, depth=3)
    for i in range(4):
        x = left + 9 + i * 17
        draw.line((x, top + 4, x, bottom - 4), fill=tone(colour, 33), width=2)
        draw.line((x + 2, top + 4, x + 2, bottom - 4), fill=tone(colour, -33), width=2)
    slab(draw, (left + 3, top, right - 3, top + 8), colour, radius=3, depth=2)
    for y in (top + 35, bottom - 41):
        slab(draw, (left + 23, y, right - 23, y + 6), tone(colour, 27), radius=2, depth=2, rim=1)


def landmarks(draw, boxes):
    def clay(label, colour, depth=4, radius=6):
        for box in boxes[label]:
            slab(draw, footprint(box), colour, depth, radius, rim=1)

    clay("Largo", STONE)
    clay("Câmbio", CHALK, 5)
    clay("Varanda", (109, 145, 153), 4, 4)
    for box in boxes["Escada"] + boxes["Escadaria do largo"]:
        draw.rectangle(footprint(box), fill=tone(STONE, round(box.dz * 6 - 4)))
    for box in boxes["Telheiro"]:
        tiles(draw, footprint(box), ROOFS[0])
    clay("Relógio", CHALK, 10, 4)
    clay("Coroamento", PETROL, 4, 4)
    clay("Mercado do peixe", STONE, 6)
    for index, box in enumerate(boxes["Toldo"] + boxes["Toldo do mercado"]):
        slab(draw, footprint(box), CHALK if index % 2 else CORAL, depth=2, radius=2, rim=1)
    for box in boxes["Alpendre do mercado"]:
        tiles(draw, footprint(box), ROOFS[2], pitch=7)
    clay("Torre do porto", STONE, 9, 4)
    clay("Farol", PETROL, 3, 5)
    clay("Passadeira", STONE, 3, 2)
    clay("Ferry", PETROL, depth=6, radius=12)
    clay("Convés", STONE, depth=1, radius=9)
    clay("Cabine", CHALK, depth=4, radius=4)
    for box in boxes["Convés"]:
        left, top, right, bottom = footprint(box)
        # Recessed lanes on the working deck, split by the boarding ramp.
        for start, end in ((left + 9, left + 40), (right - 40, right - 9)):
            draw.line((start, bottom - 6, end, bottom - 6), fill=tone(STONE, -20), width=2)
            for x in range(int(start), int(end), 6):
                draw.line((x, bottom - 11, x, bottom - 8), fill=tone(CHALK, 9), width=2)
        for x in (left + 9, right - 9):
            slab(draw, (x - 3, top + 8, x + 3, top + 14), PETROL, depth=2, radius=3, rim=1)
    clay("Ponte de comando", PETROL, depth=0, radius=2)
    clay("Chaminé", CORAL, depth=3, radius=3)
    for box in boxes["Amurada"]:
        left, top, right, bottom = footprint(box)
        rail = (left + right) / 2
        draw.line((rail, top + 8, rail, bottom - 8), fill=CHALK, width=2)


def make_map(bruma=False):
    rng = Random(107)
    boxes = {}
    for box in district():
        boxes.setdefault(box.label, []).append(box)

    image = sea()
    draw = ImageDraw.Draw(image)
    draw_water_lines(draw, rng)
    shore = footprint(boxes["Baixa"][0])
    slab(draw, resize_rect(shore, 7), (134, 154, 144), depth=4, radius=17)
    slab(draw, shore, (161, 159, 135), depth=4, radius=14)
    rounded(draw, resize_rect(shore, -5), 11, ROAD)
    for box in boxes["Cais"] + boxes["Passeio"]:
        rect = footprint(box)
        slab(draw, rect, PAVEMENT, depth=3, radius=7)
        cobbles(draw, resize_rect(rect, -1), PAVEMENT)
    for label in ("Linha de berma", "Linha da avenida", "Rota do ferry",
                  "Travessia", "Passadeira do cais", "Marcação marginal"):
        for box in boxes[label]:
            left, top, right, bottom = footprint(box)
            draw.rectangle((left, top, max(left + 1, right), max(top + 1, bottom)),
                           fill=tone(ROAD, 52) if label == "Rota do ferry" else PAVEMENT)

    shadows = Image.new("L", image.size)
    dab = ImageDraw.Draw(shadows)
    for label in ("Quarteirão", "Cobertura", "Telheiro", "Relógio",
                  "Alpendre do mercado", "Ferry", "Torre do porto"):
        for box in boxes[label]:
            depth = max(4, box.dz * .64)
            rounded(dab, resize_rect(footprint(box), 5, dx=depth * .7, dy=depth), 10, 159)
    image.paste((29, 48, 47), mask=shadows.filter(ImageFilter.GaussianBlur(7)))

    draw = ImageDraw.Draw(image)
    for index, box in enumerate(boxes["Quarteirão"]):
        roof(draw, box, index)
    for box in boxes["Cobertura"]:
        garage(draw, box)
    landmarks(draw, boxes)

    # Fine, fixed clay grain ties the paint and stone into the same surface.
    surface = np.asarray(image).astype(np.int16)
    grain = np.random.default_rng(107).normal(0, 1.8, (HEIGHT, WIDTH))
    surface = np.clip(surface + grain[:, :, None], 0, 255).astype(np.uint8)
    if bruma:
        # Match the approved chart's grayscale(.85) sepia(.35) at bake time.
        luma = surface @ np.array([.2126, .7152, .0722], dtype=np.float32)
        stock = .15 * surface + .85 * luma[:, :, None]
        sepia = np.array([[.393, .769, .189], [.349, .686, .168], [.272, .534, .131]])
        surface = np.clip(.65 * stock + .35 * (stock @ sepia.T), 0, 255).astype(np.uint8)
    return Image.fromarray(surface).convert("RGBA")


if __name__ == "__main__":
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    import sys
    if "--bruma" in sys.argv:
        make_map(True).save(OUTPUT.with_name("CartaBruma.png"), optimize=True)
    else:
        make_map().save(OUTPUT, optimize=True)
