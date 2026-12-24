"""Take the skin of a character out of a .blend as plain numbers. The scene is only read.
blender -b <dressed scene>.blend --factory-startup --python-exit-code 1 -P head.py -- "<skin object>" <out.npz> [lowest z in cm]
Writes centimetres, Z up, face towards -Y: P points, T triangles."""
import bpy, sys
import numpy as np

name, out, *rest = sys.argv[sys.argv.index('--') + 1:]
low = float(rest[0]) if rest else -1e9
ob = bpy.data.objects[name]
ev = ob.evaluated_get(bpy.context.evaluated_depsgraph_get())
me = ev.to_mesh()
me.calc_loop_triangles()
P = np.array([ob.matrix_world @ v.co for v in me.vertices]) * 100
T = np.array([t.vertices for t in me.loop_triangles])
T = T[(P[T][:, :, 2] > low).all(1)]
used, T = np.unique(T, return_inverse=True)
P, T = P[used], T.reshape(-1, 3)
np.savez(out, P=P, T=T)
print('HEAD', len(P), 'points', len(T), 'triangles, crown', P[:, 2].max().round(2), 'low', P.min(0).round(1), 'high', P.max(0).round(1))
