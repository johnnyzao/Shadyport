"""python check_prop.py <piece folder>. Checks the three GLBs against prop.json, needs only numpy.

Size, floor, budget, one material, normals, UVs, faces that would flicker, and every moving part
followed along its whole travel to see that it never cuts through the rest.
"""
import itertools
import json
import struct
import sys
from pathlib import Path
import numpy as np

D = Path(sys.argv[1])
S = json.loads((D / 'prop.json').read_text(encoding='utf-8'))
ID, bad = S['id'], 0


def check(name, ok, info=''):
    global bad
    bad += not ok
    print('OK  ' if ok else 'FAIL', name, info)


def read(lod):
    b = (D / f'SM_{ID}_LOD{lod}.glb').read_bytes()
    n = struct.unpack_from('<I', b, 12)[0]
    d, start = json.loads(b[20:20 + n]), 28 + n

    def acc(i):
        a = d['accessors'][i]
        v = d['bufferViews'][a['bufferView']]
        t, k = {5126: '<f4', 5123: '<u2', 5125: '<u4'}[a['componentType']], {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]
        return np.frombuffer(b, t, a['count']*k, start + v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, k)
    parts = {}
    for node in d['nodes']:
        prims, name = d['meshes'][node['mesh']]['primitives'], node['name'][len(f'SM_{ID}_'):-5]
        check(f'LOD{lod} {name} one material', len(prims) == 1)
        a = prims[0]['attributes']
        P = acc(a['POSITION']).astype('f8') + np.array(node.get('translation', [0, 0, 0]))
        I, U, V = acc(prims[0]['indices']).reshape(-1, 3), acc(a['TEXCOORD_0']), acc(a['NORMAL'])
        t, u = P[I], U[I]
        g = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
        area = np.linalg.norm(g, axis=1)/2
        e, f = u[:, 1] - u[:, 0], u[:, 2] - u[:, 0]
        check(f'LOD{lod} {name} geometry', (area > 1e-8).all() and ((g*V[I].sum(1)).sum(1) > 0).all() and 'TANGENT' in a
              and (abs(e[:, 0]*f[:, 1] - e[:, 1]*f[:, 0])/2 > 1e-9).all() and U.min() >= 0 and U.max() <= 1, f'{len(I)} triangles')
        # To Unreal axes, centimetres: glTF (x, y, z) came from Blender (x, -z, y).
        parts[name] = np.stack([-t[..., 0], -t[..., 2], t[..., 1]], -1)*100
    return parts


def flicker(t):
    g = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
    g /= np.linalg.norm(g, axis=1)[:, None]
    hits = []
    for i in range(len(t)):
        near = np.nonzero((g[i + 1:] @ g[i] > .9999) & (abs((t[i + 1:, 0] - t[i, 0]) @ g[i]) < 2e-3))[0] + i + 1
        for j in near:
            k, over = np.argmax(abs(g[i])), 1e9
            q = [np.delete(v, k, 1) for v in (t[i], t[j])]
            for a in q:
                for e in range(3):
                    n = a[(e + 1) % 3] - a[e]
                    n = np.array([-n[1], n[0]])/np.linalg.norm(n)
                    x, y = q[0] @ n, q[1] @ n
                    over = min(over, min(x.max(), y.max()) - max(x.min(), y.min()))
            if over > .02: hits.append(t[i].mean(0).round(1).tolist())
    return hits


def crossings(a, b, depth=.03):
    """Edges of a that pass through triangles of b by more than depth cm on both sides. Touching does not count."""
    p = a.reshape(-1, 3)
    q = np.roll(a, -1, 1).reshape(-1, 3)
    n = np.cross(b[:, 1] - b[:, 0], b[:, 2] - b[:, 0])
    n /= np.linalg.norm(n, axis=1)[:, None]
    c = (b[:, 0]*n).sum(1)
    dp, dq = p @ n.T - c, q @ n.T - c
    i, j = np.nonzero((dp*dq < 0) & (abs(dp) > depth) & (abs(dq) > depth))
    x = p[i] + (q[i] - p[i])*(dp[i, j]/(dp[i, j] - dq[i, j]))[:, None]
    inside = np.ones(len(i), bool)
    for e in range(3):
        side = b[j, (e + 1) % 3] - b[j, e]
        inward = np.cross(n[j], side)
        inside &= ((x - b[j, e])*inward).sum(1)/np.linalg.norm(inward, axis=1) > depth
    return x[inside]


def moved(t, m, k):
    """roll turns about X, as a wheel on a door; yaw about Z."""
    pivot, out = np.array(m.get('pivot_cm', (0, 0, 0)), 'f8'), t
    out = out - pivot
    c, s = np.cos(np.radians(m.get('roll', 0)*k)), np.sin(np.radians(m.get('roll', 0)*k))
    out = out @ np.array([[1, 0, 0], [0, c, s], [0, -s, c]])
    c, s = np.cos(np.radians(m.get('yaw', 0)*k)), np.sin(np.radians(m.get('yaw', 0)*k))
    return out @ np.array([[c, s, 0], [-s, c, 0], [0, 0, 1]]) + pivot + np.array(m.get('offset_cm', (0, 0, 0)), 'f8')*k


totals = []
for lod in range(3):
    parts = read(lod)
    every = np.concatenate(list(parts.values()))
    size, want = np.ptp(every.reshape(-1, 3), 0), np.array(S['size_cm'])[[1, 0, 2]]
    totals.append(len(every))
    check(f'LOD{lod} size', np.allclose(size, want, atol=.05), f'depth, width, height {size.round(2)}')
    if S.get('mount', 'floor') == 'floor': check(f'LOD{lod} on the floor', abs(every[..., 2].min()) < 1e-3)
    hits = flicker(every)
    check(f'LOD{lod} no flicker', not hits, hits[:4])
    if lod: continue
    check('budget', totals[0] <= S['budget'], f"{totals[0]} of {S['budget']} triangles")
    moves = S.get('moves', {})
    check('every moving part exists', not set(moves) - set(parts), sorted(parts))
    # A part with a parent goes with it, after its own move: bolts are drawn back before the door turns.
    for name, m in moves.items():
        carried = [k for k, v in moves.items() if v.get('parent') == name]
        whole = np.concatenate([parts[name]] + [moved(parts[k], moves[k], 1) for k in carried])
        rest = {k: v for k, v in parts.items() if k != name and k not in carried and k not in m.get('through', [])}
        if m.get('parent') and not set(m) & {'yaw', 'roll', 'offset_cm'}: rest = {m['parent']: parts[m['parent']]}
        found = []
        for k in np.linspace(0, 1, 13):
            t = moved(whole, m, k)
            for other, v in rest.items():
                x = np.concatenate([crossings(t, v), crossings(v, t)])
                if len(x): found.append((round(float(k), 2), other, x[0].round(1).tolist()))
        check(f'{name} moves without cutting through', not found, found[:3])
check('levels get lighter', totals[1] <= totals[0]*.6 and totals[2] <= totals[0]*.35, totals)
print('FAILED' if bad else 'ALL OK', bad)
raise SystemExit(bad > 0)
