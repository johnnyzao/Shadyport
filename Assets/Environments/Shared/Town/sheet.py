"""python sheet.py -> sheet.png (3 x 3 repeats, tinted samples) and wall_10m.png (20 m of each surface at the pixel size it has 10 m from a 1080p camera)."""
import cv2, numpy as np
from make_textures import SIZE, TINTED, OUT, linear, srgb
HOUSE = dict(Plaster=[(168, 205, 184), (150, 190, 214), (222, 165, 165), (232, 222, 196)], RoofTile=[(186, 94, 62), (150, 72, 56), (120, 84, 70), (96, 104, 112)],
             Brick=[(176, 92, 70), (205, 170, 140), (222, 165, 165), (120, 100, 92)], Concrete=[(176, 172, 164), (150, 152, 154), (205, 196, 178), (128, 126, 122)])
def read(n, t): return cv2.imread(str(OUT/f'T_Town_{n}_{t}.png'))[..., ::-1].astype('f4')/255
def lit(n, tint, sun=(-.55, -.62, .56), sky=.42):
    c, m, o = linear(*(read(n, 'BaseColor')*255).reshape(-1, 3).T).T.reshape(1024, 1024, 3) if 0 else ((read(n, 'BaseColor') + .055)/1.055)**2.4, read(n, 'Normal')*2 - 1, read(n, 'ORM')
    if tint is not None: c = c*linear(*tint)*2
    s = np.array(sun)/np.linalg.norm(sun); d = np.clip((m*s).sum(2), 0, None)          # DirectX: +y is down, like the image
    return c*(d*1.15 + sky*o[..., 0]*(.75 + .25*m[..., 2]))[..., None]
def view(n, tint, w_m, h_m, ppm):
    s = SIZE[n]; k = int(round(s*ppm)); t = cv2.resize(lit(n, tint), (k, k), interpolation=cv2.INTER_AREA)
    H, W = int(h_m*ppm), int(w_m*ppm); return (np.tile(t, (H//k + 1, W//k + 1, 1))[:H, :W])
def u8(a): return (srgb(np.clip(a, 0, 1))*255).astype('u1')
def label(a, t):
    b = np.full((a.shape[0] + 34, a.shape[1], 3), 255, 'u1'); b[34:] = a; cv2.putText(b, t, (6, 24), 0, .65, (30, 30, 30), 2, cv2.LINE_AA); return b
rows, walls = [], []
for n, s in SIZE.items():
    flat = cv2.resize(np.tile(read(n, 'BaseColor'), (3, 3, 1)), (620, 620), interpolation=cv2.INTER_AREA)
    tints = HOUSE.get(n, [None]); big = label(u8(view(n, tints[0], s*1.0, s*1.0, 620/s))[:620, :620], f'{n}: one tile, {s:g} m, lit')
    row = [label((flat*255).astype('u1'), f'{n}: BaseColor 3 x 3 = {3*s:g} m'), big]
    if n in TINTED:
        q = [u8(view(n, t, 3*s, 3*s, 293/(3*s)))[:293, :293] for t in tints]; q = [cv2.copyMakeBorder(a, 0, 293 - a.shape[0], 0, 293 - a.shape[1], cv2.BORDER_REPLICATE) for a in q]
        t = np.full((620, 620, 3), 255, 'u1')
        for i, a in enumerate(q): t[(i//2)*327:(i//2)*327 + 293, (i % 2)*327:(i % 2)*327 + 293] = a
        row.append(label(t, 'house colours, 3 x 3, lit'))
    else: row.append(label(u8(view(n, None, 3*s, 3*s, 620/(3*s)))[:620, :620], '3 x 3, lit'))
    h = min(a.shape[0] for a in row); rows.append(np.hstack([np.hstack([a[:h], np.full((h, 14, 3), 255, 'u1')]) for a in row]))
    walls.append(label(u8(view(n, tints[0], 20, 5, 96)), f'{n}: 20 x 5 m seen from 10 m'))
cv2.imwrite(str(OUT/'sheet.png'), np.vstack(rows)[..., ::-1]); w = min(a.shape[1] for a in walls); cv2.imwrite(str(OUT/'wall_10m.png'), np.vstack([a[:, :w] for a in walls])[..., ::-1])
