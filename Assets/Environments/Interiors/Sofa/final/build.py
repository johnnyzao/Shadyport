"""Three-seat sofa: wooden base, cloth body, loose cushions, wooden arm caps. See CONTROL.md."""
import os
import sys
sys.path.append(os.path.dirname(os.path.abspath(__file__)) + '/../../../Shared/HouseKit')
from house_kit import House
kit = House(__file__)
W, D, H = (v/100 for v in kit.spec['size_cm'])
X0, X1, Z, RAIL, SEAT = -D/2, D/2, .289, .100, .590
ARM, CAP, CAPZ, BACK, BZ = .062, .080, .748, .090, .775


def build(lod):
    m = kit.mesh()
    c, r = (.003 if lod == 0 else 0), (.034, .030, 0)[lod]
    z0 = Z + RAIL
    olive = lambda **k: ('olive', dict(ppm=700, **k))
    beam = ('beam', dict(ppm=700))
    faces = {'-x': beam, '+x': beam, '-y': beam, '+y': beam, '+z': 'edge'}
    if lod < 2: faces['-z'] = 'dark'
    kit.panel(m, (X0, -W/2, Z), (X1, W/2, z0), c*1.4, faces, 'worn')
    for x in (X0 + .036, X1 - .036):
        for s in (1, -1): kit.leg(m, lod, x, s*(W/2 - .036), Z, .060, 'plinth')
    # cloth back in three lengths so the weave keeps its scale
    e, n = .012 if lod == 0 else 0, 3 if lod < 2 else 1
    b0, w0 = X1 - BACK, W/2 - .006
    kit.cushion(m, (b0, -w0, z0), (X1 - .006, w0, BZ), e, {'+z': olive(shift=.9), '-x': olive(), '+x': olive(), '-y': olive(turn=True), '+y': olive(turn=True)})
    # arms and their caps
    for s in (1, -1):
        a, b = sorted((s*w0, s*(w0 - ARM)))
        kit.cushion(m, (X0 + .008, a, z0), (b0, b, CAPZ - .026), e, {'-y': olive(shift=.3), '+y': olive(shift=.6), '-x': olive(turn=True)})
        a, b = sorted((s*W/2, s*(W/2 - CAP)))
        cap = {'+z': kit.fitted('beam', 0, 1, (X0, a), (b0 + .004, b), ppm=700), '-x': 'edge', '-y': 'edge', '+y': 'edge'}
        if lod < 2: cap['-z'] = 'edge'
        kit.panel(m, (X0 + .001, a, CAPZ - .026), (b0 + .004, b, CAPZ), c*1.6, cap, 'worn')
    # three seats and three back cushions, the middle one mirrored
    inner = w0 - ARM
    d = 2*inner/3
    x, y, w, h = kit.regions['cushion']
    for i in range(3):
        a, b = -inner + i*d + .003, -inner + (i + 1)*d - .003
        u = lambda q, a=a, b=b, i=i: x + (((b - q[1]) if i != 1 else (q[1] - a))/(b - a))*w
        f, k = X0 + .012, b0 - .150
        seat = lambda q, u=u: (u(q), y + h - (q[0] - f)/(k + .05 - f)*h)
        face = lambda q, u=u: (u(q), y + h - 2 - (q[2] - z0)/(SEAT - z0)*h*.30)
        side = olive(shift=.2*i)
        kit.cushion(m, (f, a, z0), (k + .05, b, SEAT), r, {'+z': seat, '-x': olive(shift=.35*i), **({'-y': side, '+y': side} if lod < 2 else {})}, puff=.012 if lod == 0 else 0, soft=lod == 0)
        back = lambda q, u=u: (u(q), y + (H - q[2])/(H - SEAT + .02)*h)
        kit.cushion(m, (k, a, SEAT - .02), (k + .135, b, H), r, {'-x': back, '+z': olive(shift=.4*i), '-y': olive(turn=True), '+y': olive(turn=True), **({'+x': olive()} if lod == 0 else {})}, puff=.012 if lod == 0 else 0, lean=.045, soft=lod == 0)
    return {'Body': (m, (0, 0, 0))}


kit.finish(build)
