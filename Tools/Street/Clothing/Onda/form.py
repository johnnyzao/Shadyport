from pathlib import Path
import numpy as np
from scipy.interpolate import CubicSpline, RegularGridInterpolator
from scipy.ndimage import gaussian_filter, maximum_filter
from scipy.spatial import cKDTree
import trimesh

D = Path(__file__).parent


def curve(a, n, loop=False):
    a = np.array(a, float)
    if loop:
        a = np.vstack([a, a[0]])
    t = np.r_[0, np.cumsum(np.linalg.norm(np.diff(a, axis=0), axis=1))]
    return CubicSpline(t, a, bc_type="periodic" if loop else "natural")(
        np.linspace(0, t[-1], n, endpoint=not loop)
    )


for sex in "FM":
    data = np.load(D / (sex + ".npz"))
    p = data["p"]
    skin = p[data["mat"] == 0]
    eye = p[(data["mat"] == 1) & (p[:, 0] > 0)].mean(0)
    print(sex, eye)
    sx, sz, cy = (8.0, 1, -2) if sex == "F" else (8.6, 1.055, -3.3)
    z0 = eye[2]
    verts = []
    faces = []
    slots = []
    uv = []
    # Envelope of face and brow, sampled in arc length and height.
    q = p[(p[:, 2] > z0 - 12) & (data["mat"] < 4)]
    u = np.arctan2(abs(q[:, 0]), cy - q[:, 1]) * 8
    v = (q[:, 2] - z0) / sz
    r = np.hypot(q[:, 0], q[:, 1] - cy)
    grid = np.zeros((254, 260))
    idx = np.rint(u * 10).astype(int)
    idy = np.rint(10 * (v + 12)).astype(int)
    np.maximum.at(grid, (idx, idy), r)
    from scipy.ndimage import distance_transform_edt

    grid = grid[
        tuple(
            distance_transform_edt(
                grid == 0, return_distances=False, return_indices=True
            )
        )
    ]
    grid = gaussian_filter(maximum_filter(grid, size=(7, 8)), (4, 4))
    lookup = RegularGridInterpolator(
        (np.arange(254) * 0.1, np.arange(260) * 0.1 - 12),
        grid,
        bounds_error=False,
        fill_value=None,
    )

    def xyz(a, side):
        a = np.array(a)
        t = a[:, 0] / 8
        z = a[:, 1]
        radius = lookup(a[:, :2]) + a[:, 2]
        return np.stack(
            (side * radius * np.sin(t), cy - radius * np.cos(t), z0 + z * sz), 1
        )

    def mesh(a, fs, m, side):
        base = len(verts)
        verts.extend(xyz(a, side))
        uv.extend(np.array(a)[:, :2] / [26, 22] + [0, 0.55])
        faces.extend([[base + j for j in f] for f in fs])
        slots.extend([m] * len(fs))

    def tube(path, w, dep, m, side, loop=False, k=5):
        path = np.array(path)
        n = len(path)
        d = np.roll(path, -1, 0) - np.roll(path, 1, 0)
        if not loop:
            d[0] = path[1] - path[0]
            d[-1] = path[-1] - path[-2]
        d /= np.linalg.norm(d, axis=1)[:, None]
        normal = np.stack([-d[:, 1], d[:, 0]], 1)
        a = []
        fs = []
        for i in range(n):
            rr = (
                w
                if loop
                else w * (0.35 + 0.65 * abs(np.sin(np.pi * i / (n - 1))) ** 0.55)
            )
            for j in range(k):
                t = j * 2 * np.pi / k
                a.append(
                    [*(path[i] + normal[i] * rr * np.cos(t)), dep + rr * np.sin(t)]
                )
                if loop or i < n - 1:
                    h = (i + 1) % n
                    l = (j + 1) % k
                    fs.append([i * k + j, h * k + j, h * k + l, i * k + l])
        if not loop:
            fs.extend([list(range(k)), list(range((n - 1) * k, n * k))])
        mesh(a, fs, m, side)

    def shell(inside, outside, rows, back, front, m, side):
        n = len(inside)
        fs = []
        a = []
        for d in [back, front]:
            for i in range(rows):
                for point in inside + (outside - inside) * i / (rows - 1):
                    a.append([*point, d])
        b = rows * n
        for j in range(n):
            l = (j + 1) % n
            for i in range(rows - 1):
                h = i * n
                for o in [0, b]:
                    fs.append([o + h + j, o + h + l, o + h + l + n, o + h + j + n])
            for h in [0, b - n]:
                fs.append([h + j, h + l, h + l + b, h + j + b])
        mesh(a, fs, m, side)

    outer = curve(
        [
            [0.65, -0.15],
            [1.35, 2.1],
            [3.6, 4.87],
            [4.4, 5.25],
            [5.3, 4.84],
            [8.65, 2.1],
            [9.2, 1.35],
            [8.6, -1.7],
            [7.25, -4.95],
            [5.4, -7.95],
            [4.65, -8.33],
            [4.1, -7.42],
            [3.55, -4.5],
            [1.75, -2.14],
        ],
        48,
        True,
    )
    # Map outer contour to an almond aperture using the same polar order.
    ang = np.arctan2((outer[:, 1] - 0.02) / 1.32, (outer[:, 0] - 3.27) / 2.23)
    inner = np.stack(
        [
            3.27 + 2.23 * np.cos(ang),
            0.02
            + 1.32 * np.sin(ang) * (0.72 + 0.28 * abs(np.sin(ang)))
            + 0.16 * np.cos(ang),
        ],
        1,
    )
    for side in (-1, 1):
        shell(inner, outer, 6, 0.12, 0.32, 0, side)
        for line in (inner, outer):
            tube(line, 0.085, 0.335, 1, side, True)
        for path, w in [
            (
                [
                    (8.55, 1.47),
                    (6.9, 1.9),
                    (5.5, 2.98),
                    (4.1, 3.54),
                    (3.1, 2.98),
                    (3.28, 2.41),
                    (3.85, 2.55),
                    (3.74, 2.84),
                ],
                0.15,
            ),
            (
                [(7.94, 1.11), (6, 1.95), (4.75, 2.33), (3.08, 1.91), (1.54, 1.36)],
                0.085,
            ),
            ([(6.63, 3.07), (5.34, 4.04), (4.3, 4.54), (3.79, 4.17)], 0.085),
            (
                [
                    (5.02, -7.77),
                    (5.3, -5.64),
                    (6.56, -3.08),
                    (6.1, -1.87),
                    (4.87, -1.72),
                    (4.36, -2.45),
                    (4.97, -2.89),
                    (5.37, -2.46),
                    (5.06, -2.29),
                ],
                0.17,
            ),
            (
                [
                    (4.69, -6.76),
                    (4.37, -4.41),
                    (3.31, -3.04),
                    (2.99, -2.19),
                    (3.58, -1.79),
                ],
                0.105,
            ),
            (
                [
                    (5.71, -6.43),
                    (6.96, -3.94),
                    (7.13, -2.53),
                    (6.29, -1.16),
                    (5.25, -0.94),
                ],
                0.08,
            ),
            ([(4.81, -5.42), (4.75, -4.25), (5.36, -3.4), (5.83, -3.63)], 0.09),
            ([(7.74, 0.56), (6.8, 0.26), (6.23, 0.33), (6.1, 0.78)], 0.09),
        ]:
            tube(curve(path, 24 if w > 0.12 else 14), w, 0.35, 1, side)
        for path in [
            [(7.7, 1.56), (6.63, 2.1), (5.5, 2.93), (4.36, 3.2), (3.86, 3.01)],
            [(5.35, -7.12), (5.81, -5.46), (6.69, -3.35), (6.57, -2.14), (5.98, -1.58)],
            [(4.69, -6.03), (4.79, -4.58), (4.28, -3.13), (3.83, -2.46)],
        ]:
            tube(curve(path, 14), 0.038, 0.325, 1, side, k=4)
        tube(
            curve(
                [(1.27, 1.28), (2.71, 2.52), (4.3, 2.71), (5.72, 2.03), (7.81, 1.61)],
                19,
            ),
            0.093,
            0.155,
            2,
            side,
        )
        for cx, cz in [(3.49, 2.77), (5.10, -2.36)]:
            for j in range(3):
                dx = 0.18 * j
                tube(
                    curve(
                        [
                            (cx + 0.85 + dx, cz + 0.59 - dx),
                            (cx + 0.41 + dx, cz + 0.36 - dx),
                            (cx + 0.30 + dx, cz + 0.07 - dx),
                        ],
                        6,
                    ),
                    0.065,
                    0.345,
                    1,
                    side,
                )
        for x, y in [(8.38, 1.65), (8.12, 0.03), (7.85, -1.37), (7.55, -2.72)]:
            line = np.array(
                [
                    [x + 0.195 * np.cos(t), y + 0.195 * np.sin(t)]
                    for t in np.arange(12) * np.pi / 6
                ]
            )
            shell([x, y] + (line - [x, y]) * 0.04, line, 2, 0.315, 0.485, 1, side)
        # Closed strap section, continues over the ear to a rear slide.
        a = []
        fs = []
        n = 34
        for i, u0 in enumerate(np.linspace(8.35, 8 * np.pi, n)):
            h = 1.65 + 0.74 * np.sin(np.pi * i / (n - 1)) - 0.5 * i / (n - 1)
            for dz, d in [(-0.56, 0.18), (0.56, 0.18), (0.56, 0.39), (-0.56, 0.39)]:
                a.append([u0, h + dz, d])
            if i:
                for j in range(4):
                    x = i * 4 + j
                    y = i * 4 + (j + 1) % 4
                    fs.append([x - 4, y - 4, y, x])
        fs.extend([[0, 1, 2, 3], list(range(4 * n - 4, 4 * n))])
        mesh(a, fs, 2, side)
        tube(
            curve(
                [
                    [25.13, 0.37],
                    [24.35, 0.37],
                    [24.25, 0.51],
                    [24.25, 1.82],
                    [24.35, 1.93],
                    [25.13, 1.93],
                ],
                12,
            ),
            0.115,
            0.46,
            1,
            side,
        )

    tri = []
    mats = []
    for f, m in zip(faces, slots):
        for i in range(1, len(f) - 1):
            tri.append([f[0], f[i], f[i + 1]])
            mats.append(m)
    t = trimesh.Trimesh(verts, tri, process=False)
    t.fix_normals(multibody=True)
    assert np.isfinite(t.vertices).all() and t.is_watertight
    print(t.is_watertight, len(t.faces), t.bounds)
    np.savez(D / (sex + "plate.npz"), p=t.vertices, f=t.faces, mat=mats, uv=uv)
