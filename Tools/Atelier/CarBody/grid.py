"""Zoomed sheet with a grid in centimetres, to read the coordinates of design lines.

python -B grid.py work side|top|front|rear a0 a1 b0 b1 out.png [--colour] [--lines car.py]
a is the horizontal axis of the sheet and b the vertical one, both in game centimetres.
"""
import argparse
import importlib.util
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

ORIGIN = {"side": (256, 168, -1), "top": (-258, 112, 1), "front": (-112, 168, 1), "rear": (-112, 168, 1)}


def pixel(sheet, a, b):
    left, top, sign = ORIGIN[sheet]
    return (np.asarray(a) - left) * sign * 4, (top - np.asarray(b)) * 4


def main():
    p = argparse.ArgumentParser()
    p.add_argument("work", type=Path)
    p.add_argument("sheet", choices=ORIGIN)
    p.add_argument("box", type=float, nargs=4)
    p.add_argument("out")
    p.add_argument("--colour", action="store_true")
    p.add_argument("--lines")
    p.add_argument("--width", type=int, default=1500)
    p = p.parse_args()
    a0, a1, b0, b1 = p.box
    im = Image.open(p.work / f"{'colour' if p.colour else 'relief'}_{p.sheet}.png")
    x, y = pixel(p.sheet, [a0, a1], [b0, b1])
    x0, x1, y0, y1 = min(x), max(x), min(y), max(y)
    k = p.width / (x1 - x0)
    im = im.crop((round(x0), round(y0), round(x1), round(y1))).resize((p.width, round((y1 - y0) * k)), Image.LANCZOS)
    d = ImageDraw.Draw(im)
    to = lambda a, b: tuple(((np.array(pixel(p.sheet, a, b)) - [x0, y0]) * k).tolist())
    for axis, lo, hi in ((0, a0, a1), (1, b0, b1)):
        for v in range(int(np.ceil(min(lo, hi) / 5) * 5), int(max(lo, hi)) + 1, 5):
            s, e = (to(v, b0), to(v, b1)) if axis == 0 else (to(a0, v), to(a1, v))
            d.line([s, e], fill=(255, 255, 255) if v % 10 == 0 else (120, 120, 120), width=1)
            if v % 10 == 0:
                d.text((s[0] + 2, 2) if axis == 0 else (2, s[1] + 1), str(v), fill=(255, 255, 0))
    if p.lines:
        spec = importlib.util.spec_from_file_location("car", p.lines)
        car = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(car)
        for sheet, q in car.preview():
            if sheet == p.sheet:
                d.line([to(*v) for v in q], fill=(255, 0, 0), width=2)
    im.save(p.out)


if __name__ == "__main__":
    main()
