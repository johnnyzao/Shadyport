"""Compose the TestZone shop photographs in the Vértice studio style.

Usage: python -I showroom.py <capture folder> <destination folder>
The capture folder holds Showroom_<n>.png and its custom-depth mask, written by
the Shadyport.Showroom console command. Writes T_Car_<n>.png at 1152x720.
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

W, H = 1152, 720
DARK = np.array((28, 39, 41), float)
LIGHT = np.array((229, 235, 229), float)


def backdrop():
    y = np.linspace(0, 1, H)[:, None]
    x = np.linspace(-1, 1, W)[None, :]
    t = np.clip((y - .08) / (.44 - .08), 0, 1)
    t = t * t * (3 - 2 * t)
    colour = DARK + (LIGHT - DARK) * t[..., None]
    # Soft studio falloff towards the sides, as in the reference.
    return colour * (1 - .10 * x ** 2)[..., None]


def mask_for(capture):
    # HighResShot with the mask enabled stores the custom-depth mask in alpha.
    alpha = np.asarray(Image.open(capture).getchannel('A'), float) / 255
    if not 0.01 < (alpha > .5).mean() < .8:
        raise SystemExit(f'No usable mask in {capture.name}')
    return alpha


def compose(capture, out):
    colour = Image.open(capture).convert('RGB')
    alpha = mask_for(capture)
    ys, xs = np.nonzero(alpha > .5)
    box = (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1)
    car = colour.crop(box)
    # Erode the hard mask so no green key colour survives on the edges.
    a = Image.fromarray((alpha * 255).astype(np.uint8)).filter(ImageFilter.MinFilter(5)).crop(box)
    k = min(W * .80 / car.width, H * .66 / car.height)
    size = (round(car.width * k), round(car.height * k))
    car, a = car.resize(size, Image.LANCZOS), a.resize(size, Image.LANCZOS)
    left, bottom = (W - size[0]) // 2, round(H * .90)
    top = bottom - size[1]

    canvas = backdrop()
    # Contact shadow: the car's footprint squashed onto the floor, then a wide soft pool.
    # Follow the lower contour of the silhouette: wheels touch the floor there and
    # the body casts its shade just behind it.
    m = np.asarray(a, float) > 127
    ground = np.zeros((H, W))
    band = max(3, size[1] // 14)
    for x in np.nonzero(m.any(axis=0))[0]:
        y = top + np.nonzero(m[:, x])[0].max()
        ground[max(0, y - band * 2):min(H, y + 2), left + x] = 255
    shadow = Image.fromarray(ground.astype(np.uint8))
    contact = shadow.filter(ImageFilter.GaussianBlur(5))
    # Wide floor pool over the footprint between near and far wheels.
    pool = Image.new('L', (W, H), 0)
    from PIL import ImageDraw
    cx, cy = left + size[0] * .5, bottom - size[1] * .13
    ImageDraw.Draw(pool).ellipse((cx - size[0] * .47, cy - size[1] * .11, cx + size[0] * .47, cy + size[1] * .11), fill=255)
    pool = pool.filter(ImageFilter.GaussianBlur(26))
    s = np.maximum(np.asarray(pool, float) / 255 * .62, np.asarray(contact, float) / 255 * .9)
    canvas *= (1 - s)[..., None]

    layer = np.zeros((H, W, 3))
    cover = np.zeros((H, W))
    layer[top:bottom, left:left + size[0]] = np.asarray(car, float)
    cover[top:bottom, left:left + size[0]] = np.asarray(a, float) / 255
    canvas = canvas * (1 - cover[..., None]) + layer * cover[..., None]
    Image.fromarray(np.clip(canvas, 0, 255).astype(np.uint8)).save(out)
    print(f'{out.name} car={size[0]}x{size[1]}')


def main():
    source, destination = map(Path, sys.argv[1:3])
    shots = sorted(source.glob('Showroom_[0-9].png'))
    if len(shots) != 6:
        raise SystemExit(f'Expected 6 captures, found {len(shots)}')
    for shot in shots:
        compose(shot, destination / f"T_Car_{shot.stem.split('_')[1]}.png")


if __name__ == '__main__':
    main()
