"""Regression test for the vehicle mesh checker, on synthetic panels."""
import sys
from pathlib import Path
import numpy as np
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / ".agents/skills/shadyport-vehicles/scripts"))
from check_car import measure

N = 20
def panel(teeth=False):
    p = np.array([[x, y, 0.] for y in range(N + 1) for x in range(N + 1)])
    if teeth: p[(p[:, 1] == N // 2) & (p[:, 0] % 2 == 1), 1] += .9
    f = [t for y in range(N) for x in range(N) for a in [y * (N + 1) + x] for t in ([a, a + 1, a + N + 2], [a, a + N + 2, a + N + 1])]
    return p, np.array(f), np.repeat(np.arange(N) >= N // 2, 2 * N).astype(int)

p, f, m = panel(); r = measure(p, f, m)
assert (r["duplicate_faces"], r["nonmanifold_pct"], r["sliver_pct"], r["boundary_teeth_pct"]) == (0, 0, 0, 0), r
assert r["boundary_edges_tested"] == N - 2, r
s = measure(p * 100 + 7, f, m); assert s == r, "result depends on scale"
r = measure(p, np.vstack([f, f[:9]]), np.append(m, m[:9])); assert r["duplicate_faces"] == 9 and r["nonmanifold_pct"] > 0, r
r = measure(p, np.vstack([f, f[:9, ::-1]]), np.append(m, m[:9])); assert r["duplicate_faces"] == 0 and r["back_to_back_faces"] == 9, r
r = measure(p, np.vstack([f, [[0, 0, 1]]]), np.append(m, 0)); assert r["degenerate_faces"] == 1, r
r = measure(*panel(True)); assert r["boundary_teeth_pct"] > 50, r
r = measure(p * [1, .05, 1], f, m); assert r["sliver_pct"] == 100, r
print("VEHICLE_CHECK PASS")
