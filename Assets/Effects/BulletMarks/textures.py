"""Paint the shared sheet of the bullet marks: python textures.py

One 1024 sheet, 4 x 4 tiles. Rows: stone, metal, glass, wood (the order of ShadyportContact::ESurface).
Columns 0 to 2: three breaks per surface. Column 3: eight flat finishes for the rounds.
Each break is a height field; its normal, occlusion and colours come from the same relief.
"""
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, zoom
from scipy.spatial import cKDTree

HERE, TILE, SS = Path(__file__).parent, 256, 2
N = TILE * SS
Y, X = np.mgrid[0:N, 0:N]
X, Y = (X + .5) / N * 2 - 1, 1 - (Y + .5) / N * 2
R, A = np.hypot(X, Y), np.arctan2(Y, X)


def noise(rng, cells):
    n = zoom(rng.random((cells + 3, cells + 3)), N / cells, order=3)[:N, :N]
    return (n - .5) * 2


def ring(rng, points, low, high):
    """Broken outline: straight chords between uneven points around the centre."""
    angle = np.sort((np.arange(points) + rng.uniform(-.32, .32, points)) / points * 2 * np.pi - np.pi)
    size = rng.uniform(low, high, points)
    a, s = np.r_[angle, angle[0] + 2 * np.pi], np.r_[size, size[0]]
    turn = np.where(A < a[0], A + 2 * np.pi, A)
    i = np.clip(np.searchsorted(a, turn, side='right') - 1, 0, points - 1)
    p, q = np.stack([s[i] * np.cos(a[i]), s[i] * np.sin(a[i])]), np.stack([s[i + 1] * np.cos(a[i + 1]), s[i + 1] * np.sin(a[i + 1])])
    d, e = np.stack([np.cos(A), np.sin(A)]), q - p
    return np.abs((p[0] * e[1] - p[1] * e[0]) / (d[0] * e[1] - d[1] * e[0] + 1e-9))


def facets(rng, count):
    """Chipped planes: every cell is a small tilted face."""
    seed = rng.uniform(-1, 1, (count, 2))
    _, k = cKDTree(seed).query(np.stack([X, Y], -1).reshape(-1, 2))
    k = k.reshape(N, N)
    tilt = rng.uniform(-1, 1, (count, 2))
    return (X - seed[k, 0]) * tilt[k, 0] + (Y - seed[k, 1]) * tilt[k, 1], rng.uniform(-1, 1, count)[k]


def ray(angle, start, end, width, rng, bend=.05):
    """Tapering crack. Returns its mask."""
    along = X * np.cos(angle) + Y * np.sin(angle)
    side = -X * np.sin(angle) + Y * np.cos(angle)
    path = np.interp(along, np.linspace(start, end, 6), np.r_[0, rng.uniform(-bend, bend, 5)])
    taper = np.clip((end - along) / (end - start), 0, 1)
    return (along > start) & (along < end) & (np.abs(side - path) < width * (.35 + .65 * taper))


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t): return a + (np.asarray(b) - a) * t[..., None]


def stone(rng):
    outer, inner, hole = ring(rng, 15, .56, .86), ring(rng, 11, .34, .50), ring(rng, 9, .15, .19)
    tilt, tone = facets(rng, 130)
    grain = noise(rng, 70) * .5 + noise(rng, 26) * .5
    alpha = R < outer
    for a in rng.uniform(-np.pi, np.pi, 4): alpha |= ray(a, .5, rng.uniform(.82, .97), .017, rng)
    flake = smooth(0, .05, outer - R)                       # The render comes off in a thin step.
    bowl = np.clip((inner - R) / (inner - hole + 1e-6), 0, 1)
    h = -.05 * flake - .30 * bowl ** .8 + tilt * .30 * (.35 + bowl) + grain * .012
    h = np.where(R < hole, -.75, h)
    c = np.broadcast_to(np.array([.80, .755, .68]), (N, N, 3)) * (1 + .10 * tone + .07 * grain)[..., None]
    c = mix(c, np.array([.50, .475, .44]) * (1 + .22 * tone + .10 * grain)[..., None], smooth(0, .14, inner - R + noise(rng, 14) * .05))
    c = mix(c, [.16, .145, .13], smooth(.12, 0, R - hole) * .75)
    c = mix(c, [.018, .016, .015], (R < hole).astype(float))
    crack = alpha & (R > outer)
    c = mix(c, [.25, .225, .20], crack.astype(float))
    return h, c, alpha, np.where(R < hole, 1, .93), np.zeros((N, N))


def metal(rng):
    chip, lip, hole = ring(rng, 13, .46, .74), ring(rng, 10, .30, .38), ring(rng, 8, .185, .225)
    grain = noise(rng, 60)
    alpha = R < chip
    crown = np.exp(-((R - (hole + lip) / 2) / .055) ** 2)   # The sheet folds up around the entry.
    petals = .75 + .25 * np.sin(A * 7 + rng.uniform(0, 6))
    h = .22 * crown * petals - .10 * np.clip(1 - R / .7, 0, 1) - .03 * smooth(0, .03, chip - R) + grain * .004
    h = np.where(R < hole, -.8, h)
    bare = smooth(.10, 0, R - lip - .06 + noise(rng, 18) * .07)
    c = np.broadcast_to(np.array([.27, .275, .29]), (N, N, 3)) * (1 + .10 * grain)[..., None]
    c = mix(c, np.array([.74, .74, .75]) * (1 + .10 * np.sin(A * 46 + noise(rng, 20) * 3))[..., None], bare)
    c = mix(c, [.10, .09, .085], smooth(.045, 0, R - hole) * .7)
    c = mix(c, [.012, .012, .013], (R < hole).astype(float))
    solid = np.where(R < hole, 0, bare)
    return h, c, alpha, np.where(R < hole, 1, .62 - .30 * bare), solid


def glass(rng):
    crush, hole = ring(rng, 13, .15, .24), ring(rng, 9, .085, .11)
    tilt, tone = facets(rng, 420)
    alpha, hair = R < crush, np.zeros((N, N), bool)
    count = 13
    angles = (np.arange(count) + rng.uniform(-.34, .34, count)) / count * 2 * np.pi - np.pi
    ends = rng.uniform(.5, .97, count)
    for a, e in zip(angles, ends): hair |= ray(a, .08, e, .021, rng, .035)
    for radius in (.33, .55):                               # Broken rings between neighbouring rays.
        for i in np.where(rng.random(count) < .55)[0]:
            a, b = angles[i], angles[(i + 1) % count] + (2 * np.pi if i == count - 1 else 0)
            if min(ends[i], ends[(i + 1) % count]) < radius + .08: continue
            p, q = [np.array([np.cos(t), np.sin(t)]) * radius * rng.uniform(.9, 1.1) for t in (a, b)]
            d = q - p
            t = np.clip(((X - p[0]) * d[0] + (Y - p[1]) * d[1]) / (d @ d), 0, 1)
            hair |= np.hypot(X - p[0] - d[0] * t, Y - p[1] - d[1] * t) < .0105
    h = tilt * .5 + np.where(R < hole, -.6, 0)
    c = np.broadcast_to(np.array([.80, .88, .91]), (N, N, 3)) * (1 + .16 * tone)[..., None]
    c = mix(c, [.93, .97, .98], (hair & (R > crush)).astype(float) * .8)
    c = mix(c, [.015, .02, .024], (R < hole).astype(float))
    return h, c, alpha | hair, np.where(R < hole, 1, .28), np.zeros((N, N))


def wood(rng):
    fibre = zoom(rng.random((4, 75)), (N / 4, N / 75), order=1)[:N, :N]
    comb = np.repeat(rng.random(64), N // 64)[None, :].repeat(N, 0)
    comb2 = np.repeat(rng.random(64), N // 64)[None, :].repeat(N, 0)
    half = np.sqrt(np.clip(1 - (X / .37) ** 2, 0, 1))
    reach = half * np.where(Y > 0, .26 + .68 * comb ** 1.4, .26 + .68 * comb2 ** 1.4)   # Every fibre tears at its own length.
    hole = ring(rng, 9, .15, .19)
    alpha = np.abs(Y) < reach
    depth = np.clip(1 - np.abs(Y) / (reach + 1e-6), 0, 1)
    h = -.26 * depth * half + (fibre - .5) * .13 + (comb - .5) * .05
    h = np.where(R < hole, -.75, h)
    c = np.array([.70, .50, .30]) * (.74 + .48 * fibre)[..., None]
    c = mix(c, [.33, .20, .105], np.clip(depth * 1.15 - .25, 0, 1) * .75)
    split = (comb < .13) & alpha & (np.abs(X) < .3)
    c = mix(c, [.13, .075, .04], split * .85)
    c = mix(c, [.022, .015, .011], (R < hole).astype(float))
    return h, c, alpha, np.where(R < hole, 1, .86), np.zeros((N, N))


def shrink(a): return a.reshape(TILE, SS, TILE, SS, *a.shape[2:]).mean((1, 3))


# Linear colour, roughness and metal of the rounds, from the approved ammunition pictures.
FINISH = [((.70, .27, .125), .30, 1), ((.20, .20, .215), .55, 1), ((.022, .023, .026), .24, .4), ((.13, .34, .05), .45, 0),
          ((.36, .19, .075), .32, 1), ((.72, .46, .14), .28, 1), ((.52, .53, .55), .30, 1), ((.10, .10, .105), .6, 1)]

colour, normal, orm = np.zeros((1024, 1024, 4)), np.zeros((1024, 1024, 3)), np.zeros((1024, 1024, 3))
normal[:] = (.5, .5, 1)
for row, make in enumerate((stone, metal, glass, wood)):
    for col in range(3):
        rng = np.random.default_rng(700 + row * 10 + col)
        h, c, alpha, rough, solid = make(rng)
        alpha = alpha & (np.maximum(abs(X), abs(Y)) < .975)
        soft = gaussian_filter(h, 1.1)
        gy, gx = np.gradient(soft, 2 / N)
        n = np.stack([-gx, gy, np.full_like(h, 1.15)], -1)   # OpenGL: green points up.
        n /= np.linalg.norm(n, axis=-1, keepdims=True)
        ao = np.clip(1 - np.clip(gaussian_filter(h, 14) - soft, 0, 1) * 2.6, .25, 1)
        c = np.clip(c, 0, 1) * (.45 + .55 * ao)[..., None]
        # Colour bleeds past the edge, so distant mips never pick up black.
        keep = alpha.astype(float)
        wide, weight = np.zeros_like(c), np.zeros_like(h)
        for s in (2, 8, 40):
            w = gaussian_filter(keep, s)
            fill = np.stack([gaussian_filter(c[..., i] * keep, s) for i in range(3)], -1) / (w[..., None] + 1e-6)
            use = (weight == 0) & (w > .01)
            wide[use], weight[use] = fill[use], 1
        c = np.where(alpha[..., None], c, wide)
        t = np.s_[row * TILE:(row + 1) * TILE, col * TILE:(col + 1) * TILE]
        colour[t] = np.concatenate([shrink(c), shrink(keep)[..., None]], -1)
        m = shrink(n)
        normal[t] = m / np.linalg.norm(m, axis=-1, keepdims=True) * .5 + .5
        orm[t] = np.stack([shrink(ao), shrink(rough * 1.), shrink(solid)], -1)
rng = np.random.default_rng(5)
for i, (tint, rough, solid) in enumerate(FINISH):
    t = np.s_[i * 128:(i + 1) * 128, 768:1024]
    grain = gaussian_filter(rng.normal(size=(128, 256)), (.6, 14))
    grain /= abs(grain).max()
    colour[t] = np.concatenate([np.array(tint) * (1 + .16 * grain)[..., None], np.ones((128, 256, 1))], -1)
    orm[t] = np.stack([np.ones((128, 256)), rough + .10 * grain, np.full((128, 256), solid)], -1)


def srgb(x): return np.where(x <= .0031308, x * 12.92, 1.055 * np.clip(x, 1e-6, 1) ** (1 / 2.4) - .055)


# The breaks were painted as display colours; the finishes as linear light.
colour[:, 768:, :3] = srgb(np.clip(colour[:, 768:, :3], 0, 1))
save = lambda a, name: Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(HERE / name)
save(colour, 'T_BulletMarks_BaseColor.png'); save(normal, 'T_BulletMarks_Normal.png'); save(orm, 'T_BulletMarks_ORM.png')
