"""python verify.py   Sizes, wrap on both axes, means, neutrality, roughness, metal and normals. Exit 1 on any failure."""
import sys
import cv2
import numpy as np
from make_textures import N, OUT, SIZE, TINTED

bad = 0
def check(ok, text):
    global bad; bad += not ok; print('  ok  ' if ok else ' FAIL ', text)
load = lambda n, t: cv2.imread(str(OUT/f'T_Town_{n}_{t}.png'), -1)
for n in SIZE:
    print(f'{n}, {SIZE[n]:g} x {SIZE[n]:g} m')
    maps = {t: load(n, t) for t in ('BaseColor', 'Normal', 'ORM')}
    check(all(m is not None and m.shape == (N, N, 3) and m.dtype == np.uint8 for m in maps.values()), 'three maps, 1024 x 1024 x 3, 8 bit')
    for t, m in maps.items():                                                    # the step across the edge must be an ordinary step
        a = m.astype('f4').mean(2)
        for axis, name in ((1, 'X'), (0, 'Y')):
            step = np.abs(np.roll(a, -1, axis) - a).mean(1 - axis); wrap, inner = step[-1], step[:-1]
            rank = (inner < wrap).mean()*100                                     # aligned joints make some inner lines strong, so compare with the spread
            check(wrap <= np.percentile(inner, 99.5) + .3, f'{t} wraps in {name}: step {wrap:.2f}, inside median {np.median(inner):.2f}, percentile {rank:.0f}')
    b = maps['BaseColor'][..., ::-1].astype('f8')/255; lin = np.where(b <= .04045, b/12.92, ((b + .055)/1.055)**2.4); mean = lin.mean((0, 1))
    if n in TINTED:
        check(np.abs(mean - .5).max() < .01, 'linear mean ' + ' '.join(f'{v:.3f}' for v in mean) + ' (target .5)')
        check((b > .996).mean() < .002, f'white clipping {100*(b > .996).mean():.2f} %')
    else:
        want = dict(Asphalt=(86, 93, 104), Paving=(201, 194, 180))[n]; med = np.median(b.reshape(-1, 3), 0)*255
        check(np.abs(med - want).max() < 12, 'median sRGB ' + ' '.join(f'{v:.0f}' for v in med) + f' (target {want}), mean ' + ' '.join(f'{v:.0f}' for v in b.mean((0, 1))*255))
    g = cv2.resize(lin.mean(2), (int(SIZE[n]*96),)*2, interpolation=cv2.INTER_AREA); g15 = cv2.resize(lin.mean(2), (int(SIZE[n]*64),)*2, interpolation=cv2.INTER_AREA)
    print(f'  info colour contrast left at 10 m {100*g.std()/g.mean():.1f} %, at 15 m {100*g15.std()/g15.mean():.1f} %')
    o = maps['ORM'][..., ::-1]; check(o[..., 2].max() == 0 and np.percentile(o[..., 1], 1) >= .70*255, f'metal 0, roughness {np.percentile(o[..., 1], 1)/255:.2f} to {np.percentile(o[..., 1], 99)/255:.2f}, occlusion mean {o[..., 0].mean()/255:.2f}')
    v = maps['Normal'][..., ::-1]/127.5 - 1; check(np.abs(np.linalg.norm(v, axis=2) - 1).max() < .03 and v[..., 2].min() > 0 and np.abs(v[..., :2].mean((0, 1))).max() < .035, f'normals unit length, lean under 2 degrees (roof lips cause 1.8), mean tilt {np.degrees(np.arccos(v[..., 2].clip(-1, 1))).mean():.0f} degrees')
print('ALL OK' if not bad else f'{bad} FAILED'); sys.exit(bool(bad))
