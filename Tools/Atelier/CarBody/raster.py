"""Position, normal and owner of every texel of a car's atlas, and the small tools its textures are drawn with."""
import numpy as np
from scipy.ndimage import distance_transform_edt


class Sheet:
    """face: index of the triangle under each texel (-1 outside). p, n: place and direction in car space. cm: size of a texel."""

    def __init__(self, uv, p, n, size, bleed=3):
        self.size = size
        self.face = np.full((size, size), -1, np.int32)
        self.p = np.zeros((size, size, 3), np.float32)
        self.n = np.zeros((size, size, 3), np.float32)
        q = uv * size
        lo = np.clip(np.floor(q.min(1) - .5).astype(int), 0, size - 1)
        hi = np.clip(np.ceil(q.max(1) + .5).astype(int), 1, size)
        a, b, c = q[:, 0], q[:, 1], q[:, 2]
        area = (b[:, 1] - c[:, 1]) * (a[:, 0] - c[:, 0]) + (c[:, 0] - b[:, 0]) * (a[:, 1] - c[:, 1])
        for i in np.flatnonzero(np.abs(area) > 1e-9):
            x, y = np.meshgrid(np.arange(lo[i, 0], hi[i, 0]) + .5, np.arange(lo[i, 1], hi[i, 1]) + .5)
            u = ((b[i, 1] - c[i, 1]) * (x - c[i, 0]) + (c[i, 0] - b[i, 0]) * (y - c[i, 1])) / area[i]
            v = ((c[i, 1] - a[i, 1]) * (x - c[i, 0]) + (a[i, 0] - c[i, 0]) * (y - c[i, 1])) / area[i]
            w = 1 - u - v
            m = (u >= -1e-6) & (v >= -1e-6) & (w >= -1e-6)
            if not m.any():
                continue
            s = np.s_[lo[i, 1]:hi[i, 1], lo[i, 0]:hi[i, 0]]
            k = np.stack([u[m], v[m], w[m]], 1)
            self.face[s][m] = i
            self.p[s][m] = k @ p[i]
            self.n[s][m] = k @ n[i]
        self.own = self.face >= 0
        far, at = distance_transform_edt(~self.own, return_indices=True)
        grow = (far <= bleed) & ~self.own
        self.nearest, self.grow = at, grow
        real = np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1)
        self.cm = np.sqrt(real / np.maximum(np.abs(area), 1e-9))[np.maximum(self.face, 0)]
        self.n /= np.maximum(np.linalg.norm(self.n, axis=2, keepdims=True), 1e-9)

    def spread(self, image):
        """Colours run over the edge of each piece, everywhere, so that small mips do not take in the background."""
        return image[self.nearest[0], self.nearest[1]]

    def relief(self, height):
        """Tangent normal of a height in centimetres. Green points down, as DirectX wants. Steps between pieces are ignored."""
        out = np.zeros((self.size, self.size, 3), np.float32)
        for axis, channel in ((1, 0), (0, 1)):
            total, count = np.zeros_like(height), np.zeros_like(height)
            for way in (-1, 1):
                other = np.roll(height, -way, axis)
                beside = np.linalg.norm(np.roll(self.p, -way, axis) - self.p, axis=2) < 2.5 * self.cm
                beside &= self.own & np.roll(self.own, -way, axis)
                total += np.where(beside, (other - height) * way, 0)
                count += beside
            out[..., channel] = -total / np.maximum(count, 1) / np.maximum(self.cm, 1e-3)
        out[..., 2] = 1
        return out / np.linalg.norm(out, axis=2, keepdims=True)


def step(edge, x, soft=.12):
    return np.clip((x - edge) / soft * .5 + .5, 0, 1)


def honeycomb(a, b, cell):
    """Distance from the wall of a hexagon cell, 0 on the wall and about cell/2 in the middle."""
    h = cell * 3 ** .5
    best = None
    for da, db in ((0, 0), (cell / 2, h / 2)):
        x, y = (a - da + cell / 2) % cell - cell / 2, (b - db + h / 2) % h - h / 2
        d = x * x + y * y
        reach = cell / 2 - np.maximum(abs(x), abs(x) * .5 + abs(y) * 3 ** .5 / 2)
        best = (d, reach) if best is None else (np.minimum(best[0], d), np.where(d < best[0], reach, best[1]))
    return best[1]


def twill(a, b, cell):
    """Two by two weave: height 0 to 1 and which thread is on top."""
    i, j = np.floor(a / cell), np.floor(b / cell)
    over = ((i - j) % 4) < 2
    x, y = a / cell - i - .5, b / cell - j - .5
    return np.where(over, 1 - 1.6 * y * y, 1 - 1.6 * x * x), over


def boxed(p, n):
    """Two coordinates in centimetres on the plane each texel faces."""
    axis = np.abs(n).argmax(-1)
    a = np.where(axis == 0, p[..., 1], p[..., 0])
    b = np.where(axis == 2, p[..., 1], p[..., 2])
    return a, b


def srgb(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= .0031308, x * 12.92, 1.055 * x ** (1 / 2.4) - .055)
