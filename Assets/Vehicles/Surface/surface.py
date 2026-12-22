"""Ten tileable finishes shared by every car, one slice each. RG normal (DirectX), B roughness, A shade (0.5 leaves the colour alone).

python -B Assets/Vehicles/Surface/surface.py
Writes maps/<nn>-<name>.png (512, linear) and maps/sheet.png. Procedural, no outside sources.
"""
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
from scipy.spatial import cKDTree

N = 512
OUT = Path(__file__).resolve().parent / "maps"
rng = np.random.default_rng(7)
Y, X = np.mgrid[0:N, 0:N]


def noise(sx, sy=None):
    """Tileable smooth noise, mean 0 and deviation 1."""
    n = gaussian_filter(rng.standard_normal((N, N)), (sx if sy is None else sy, sx), mode="wrap")
    return (n - n.mean()) / n.std()


def cells(count, seed):
    """Distance to the border between tileable Voronoi cells, in pixels."""
    g = np.random.default_rng(seed)
    p = g.random((count, 2)) * N
    grid = np.c_[X.ravel(), Y.ravel()]
    for _ in range(4):  # even out the cells: raw random points look like broken stone
        near = cKDTree(p, boxsize=N).query(grid)[1]
        off = (grid - p[near] + N / 2) % N - N / 2
        size = np.maximum(np.bincount(near, minlength=count), 1)
        p = (p + np.stack([np.bincount(near, off[:, i], count) / size for i in (0, 1)], 1)) % N
    p = (p + g.normal(0, 1.2, p.shape)) % N
    all_ = np.vstack([p + [a * N, b * N] for a in (-1, 0, 1) for b in (-1, 0, 1)])
    d, _ = cKDTree(all_).query(np.c_[X.ravel(), Y.ravel()], k=2)
    return (d[:, 1] - d[:, 0]).reshape(N, N)


def pack(height, rough, shade):
    """height in pixels of the tile"""
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) / 2
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) / 2
    n = np.stack([-dx, -dy, np.ones_like(dx)], 2)
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    shade = np.broadcast_to(shade, (N, N))
    shade = shade * .5 / shade.mean()
    rough = np.broadcast_to(rough, (N, N))
    a = np.dstack([n[..., 0] * .5 + .5, n[..., 1] * .5 + .5, rough, shade])
    return Image.fromarray((a.clip(0, 1) * 255 + .5).astype(np.uint8), "RGBA")


def carbon():
    """2/2 twill, 32 tows across the tile"""
    w = N // 32
    i, j = X // w, Y // w
    warp = (i + j) % 4 < 2
    across = np.where(warp, X % w, Y % w) / (w - 1) * 2 - 1
    crown = np.sqrt(np.clip(1 - .85 * across ** 2, 0, 1))
    fibre = np.where(warp, noise(.6, 9), noise(9, .6))
    return pack(crown * .7, .43 + .035 * fibre, .5 * (np.where(warp, 1.2, .82) * (.72 + .28 * crown) + .05 * fibre))


def leather():
    d = cells(2200, 3)
    crease = np.exp(-(d / 2.2) ** 2)
    return pack(-crease * .8 + .25 * noise(4), .52 + .14 * crease + .02 * noise(14), .5 * (1 - .22 * crease + .03 * noise(20)))


def tread():
    """Block tread: across the tyre is V, along the road is U. One tile is one pitch pair."""
    u, v = X / N, Y / N
    slant = (u + .22 * np.abs(v - .5) * 2) % .5 / .5
    edge = np.minimum(slant, 1 - slant) * N / 2
    rib = np.min([np.abs(v - c) for c in (.2, .4, .6, .8)], 0) * N
    groove = np.maximum(1 / (1 + np.exp((rib - 11) / 1.5)), (1 / (1 + np.exp((edge - 13) / 1.5))) * (np.abs(v - .5) > .1))
    return pack(-groove * 5 + .12 * noise(1), .84 + .02 * noise(3), .5 * (1 - .55 * groove + .03 * noise(6)))


def finishes():
    streak = noise(40, .55)
    return dict(
        plastic=pack(.28 * noise(1.6), .56 + .02 * noise(6), .5 + .012 * noise(9)),
        carbon=carbon(),
        suede=pack(.45 * noise(1.1) + .4 * noise(5), .86 + .02 * noise(8), .5 * (1 + .07 * noise(1.2) + .07 * noise(16))),
        leather=leather(),
        rubber=pack(.18 * noise(1.2), .80 + .03 * noise(10), .5 * (1 + .04 * noise(12))),
        metal=pack(.10 * streak, .34 + .045 * streak, .5 * (1 + .06 * streak)),
        gloss=pack(.06 * noise(12), np.full((N, N), .20), np.full((N, N), .5)),
        carpet=pack(.9 * noise(1.3), .93 + .01 * noise(4), .5 * (1 + .13 * noise(1.3) + .05 * noise(18))),
        tread=tread(),
        paint=pack(.03 * noise(14), np.full((N, N), .47), np.full((N, N), .5)))


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    sheet = Image.new("RGB", (10 * 256, 512))
    for i, (name, im) in enumerate(finishes().items()):
        im.save(OUT / f"{i:02d}-{name}.png")
        a = np.asarray(im).astype(float) / 255
        n = a[..., :2] * 2 - 1
        light = (n @ np.array([-.6, -.6]) + np.sqrt((1 - (n ** 2).sum(2)).clip(0)) * .53).clip(0, 1)
        lit = (light * a[..., 3] * 1.6 * 255).clip(0, 255).astype(np.uint8)
        sheet.paste(Image.fromarray(lit).crop((0, 0, 256, 256)), (i * 256, 0))
        sheet.paste(Image.fromarray((a[..., 2] * 255).astype(np.uint8)).crop((0, 0, 256, 256)), (i * 256, 256))
    sheet.save(OUT / "sheet.png")
