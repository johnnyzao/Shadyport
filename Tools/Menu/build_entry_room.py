"""What the metal of the opening reflects: a dark basement, one warm lamp, a low warm band and a cold strip.

    python Tools/Menu/build_entry_room.py

T_EntryRoom.png holds sqrt(light / 4) by direction (U round the vertical, V from the top), already blurred for the roughness
of the pieces. X right, Y up, Z toward the viewer. The project renders without global reflections.
"""
from pathlib import Path
import cv2
import numpy as np

W, H, TOP = 256, 128, 4.
srgb = lambda c: np.array([(v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4) for v in (int(c[i:i + 2], 16) / 255 for i in (0, 2, 4))])
u, v = np.meshgrid((np.arange(W) + .5) / W, (np.arange(H) + .5) / H)
a, e = (u - .5) * 2 * np.pi, v * np.pi
# atan2(x, z) grows with U, so the seam is behind the pieces.
d = np.dstack([np.sin(e) * np.sin(a), np.cos(e), np.sin(e) * np.cos(a)]).reshape(-1, 3)
light = np.tile(np.array([.012, .011, .010]), (len(d), 1))
for colour, power, at, w, h in (('ffd9a6', 9, (-3, 4, 3), 2.6, 1.6), ('ffcf95', 2.2, (0, .6, 6), 7, 1.1),
                                ('7fa4ff', 1.4, (6, 2, 2), 1.4, 5), ('8a5a30', .7, (0, -4, 1), 9, 5)):
    p = np.array(at, float)
    n = p / np.linalg.norm(p)
    x = np.cross((0, 1, 0), n); x /= np.linalg.norm(x)
    y = np.cross(n, x)
    t = np.linalg.norm(p) / np.maximum(d @ n, 1e-6)
    hit = d * t[:, None] - p
    light[(d @ n > 0) & (abs(hit @ x) < w / 2) & (abs(hit @ y) < h / 2)] = srgb(colour) * power
area = np.sin(e).reshape(-1)
out = np.empty_like(light)
for i in range(0, len(d), 2048):
    k = np.exp((d[i:i + 2048] @ d.T - 1) / .24 ** 2) * area
    out[i:i + 2048] = k @ light / k.sum(1, keepdims=True)
print('ENTRY_ROOM max', out.max(0).round(2), 'mean', out.mean(0).round(3))
cv2.imwrite(str(Path(__file__).resolve().parents[2] / 'Assets/Interface/Menu/Entry/T_EntryRoom.png'),
            (np.sqrt(np.clip(out / TOP, 0, 1)) * 255).round().astype('uint8').reshape(H, W, 3)[..., ::-1])
