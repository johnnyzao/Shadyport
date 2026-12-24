"""Lays out the texture of the light skin and bakes the detail of the sculpt into it.
blender -b --factory-startup <light>.blend --python-exit-code 1 -P skin_map.py -- "<sculpt skin>" <out>.blend [size]
The head keeps the layout of the base, so painted skins, beards and make-up still fit. The body is laid out again on the right half.
Writes <out>-Normal.png (OpenGL: turn green over in Unreal) and reports flipped, empty and overlapping parts."""
import sys
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Vector
from mathutils.interpolate import poly_3d_calc

sys.path.insert(0, str(Path(__file__).resolve().parent))
from body import *

sculpt, out, *rest = args()
SIZE = int(rest[0]) if rest else 2048
D, S = bpy.data.objects, bpy.context.scene
hi, low = D[sculpt], D['Light skin']
me, hm = low.data, hi.data
normals = [tuple(c.vector) for c in me.corner_normals]
P, W = points(hi), points(low)
hm.calc_loop_triangles()
tv = np.array([t.vertices[:] for t in hm.loop_triangles])
tl = np.array([t.loops[:] for t in hm.loop_triangles])
tp = [t.polygon_index for t in hm.loop_triangles]
uv = np.empty(len(hm.loops) * 2)
hm.uv_layers.active.data.foreach_get('uv', uv)
uv = uv.reshape(-1, 2)

# islands of the sculpt layout
parent = list(range(len(hm.polygons)))


def find(a):
    while parent[a] != a:
        parent[a] = parent[parent[a]]
        a = parent[a]
    return a


edge = {}
for p in hm.polygons:
    L = list(p.loop_indices)
    for i, l in enumerate(L):
        k = L[(i + 1) % len(L)]
        a, b = hm.loops[l].vertex_index, hm.loops[k].vertex_index
        q = (uv[l], uv[k]) if a < b else (uv[k], uv[l])
        e = (min(a, b), max(a, b))
        if e in edge:
            o, r = edge[e]
            if abs(r[0] - q[0]).max() < 1e-4 and abs(r[1] - q[1]).max() < 1e-4:
                parent[find(p.index)] = find(o)
        else:
            edge[e] = (p.index, q)
island_of = np.array([find(a) for a in tp])
near = tree(P, tv)
isl, cu = [], []
for p in me.polygons:
    k = near.find_nearest(Vector(W[list(p.vertices)].mean(0)))[2]
    isl.append(island_of[k])
    cu.append(uv[tl[k]].mean(0))
cu = np.array(cu)
bm = bmesh.new()
bm.from_mesh(me)
bm.faces.ensure_lookup_table()
for _ in range(6):                                  # no specks: a face follows most of its neighbours
    for f in bm.faces:
        q = [isl[h.index] for e in f.edges for h in e.link_faces if h != f]
        m = max(set(q), key=q.count)
        if m != isl[f.index] and q.count(m) >= len(q) / 2 + .4:
            isl[f.index] = m
inner, jump = [], []
for e in bm.edges:
    if len(e.link_faces) != 2:
        e.seam = True
        continue
    a, b = [f.index for f in e.link_faces]
    e.seam = isl[a] != isl[b]
    if not e.seam:
        w = np.linalg.norm(W[[v.index for v in e.link_faces[0].verts]].mean(0) - W[[v.index for v in e.link_faces[1].verts]].mean(0))
        inner.append(e)
        jump.append(np.linalg.norm(cu[a] - cu[b]) / max(w, 1e-4))
for e, d in zip(inner, jump):
    if d > np.median(jump) * 8:
        e.seam = True
body = cu[:, 0] > .5                                # the base keeps the body on the right half of its sheet
bm.to_mesh(me)
bm.free()
only(low)


def edit(f):
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_mode(type='FACE')
    bpy.ops.uv.select_all(action='SELECT')
    f()
    bpy.ops.object.mode_set(mode='OBJECT')


def read():
    a = np.empty(len(me.loops) * 2)
    me.uv_layers.active.data.foreach_get('uv', a)
    return a.reshape(-1, 2)


def pick():
    S.tool_settings.mesh_select_mode = (False, False, True)
    held = np.zeros(len(me.vertices), bool)
    for p in me.polygons:
        if body[p.index]:
            held[list(p.vertices)] = True
    me.vertices.foreach_set('select', held)
    me.edges.foreach_set('select', [bool(held[e.vertices[0]] and held[e.vertices[1]]) for e in me.edges])
    me.polygons.foreach_set('select', body)


pick()
edit(lambda: (bpy.ops.uv.unwrap(method='MINIMUM_STRETCH', iterations=40, margin=.002), bpy.ops.uv.average_islands_scale()))
mine = np.zeros(len(me.loops), bool)
for p in me.polygons:
    mine[list(p.loop_indices)] = body[p.index]
U = read()
U[mine, 0] *= 2
me.uv_layers.active.data.foreach_set('uv', U.ravel())
pick()
edit(lambda: bpy.ops.uv.pack_islands(margin=.006, rotate=False, scale=True))
U = read()
U[mine, 0] = U[mine, 0] * .495 + .5035
C = P[tv].mean(1)
crown = P[:, 2].max()
trees = {}
for p in me.polygons:
    if body[p.index]:
        continue
    c = W[list(p.vertices)].mean(0)
    k = (isl[p.index], 1 if c[0] >= 0 else -1)
    if k not in trees:                              # nothing is read across the seam at the back of the head
        ix = np.flatnonzero((island_of == k[0]) & ~((C[:, 1] > 0) & (C[:, 0] * k[1] < 0)))
        trees[k] = ix, tree(P, tv[ix])
    ix, t = trees[k]
    for l in p.loop_indices:
        h = t.find_nearest(Vector(W[me.loops[l].vertex_index] * .97 + c * .03))
        a = ix[h[2]]
        w = poly_3d_calc([Vector(P[v]) for v in tv[a]], h[0])
        U[l] = sum(x * uv[y] for x, y in zip(w, tl[a]))
# points of one island that landed almost together become one, or their shading splits into visible edges
by = {}
for l in me.loops:
    if not mine[l.index]:
        by.setdefault(l.vertex_index, []).append(l.index)
for L in by.values():
    while L:
        g = [l for l in L if abs(U[l] - U[L[0]]).max() < 5 / SIZE]
        U[g] = U[g].mean(0)
        L = [l for l in L if l not in g]
# head triangles that came out turned over: their points move to the middle of their neighbours in the texture
me.calc_loop_triangles()
LT = np.array([t.loops[:] for t in me.loop_triangles])
LT = LT[~mine[LT[:, 0]]]
owner = np.array([l.vertex_index for l in me.loops])
key, cid = {}, np.empty(len(U), int)
for l, (v, q) in enumerate(zip(owner, U)):
    cid[l] = key.setdefault((v, round(q[0] * 4096), round(q[1] * 4096)), len(key))
K = np.zeros((len(key), 2))
K[cid] = U
whose = np.empty(len(key), int)
whose[cid] = owner
free = np.bincount(whose, minlength=len(W))[whose] == 1
T3 = cid[LT]
E2 = np.unique(np.sort(np.r_[T3[:, :2], T3[:, 1:], T3[:, [2, 0]]], 1), axis=0)
count = np.maximum(np.bincount(E2.ravel(), minlength=len(K)), 1)[:, None]


def turned():
    a, b = K[T3[:, 1]] - K[T3[:, 0]], K[T3[:, 2]] - K[T3[:, 0]]
    return a[:, 0] * b[:, 1] - a[:, 1] * b[:, 0] <= 0


for _ in range(80):
    bad = turned()
    move = np.zeros(len(K), bool)
    move[T3[bad]] = True
    move &= free
    if not move.any():
        break
    N = np.zeros_like(K)
    np.add.at(N, E2[:, 0], K[E2[:, 1]])
    np.add.at(N, E2[:, 1], K[E2[:, 0]])
    K[move] += .6 * (N / count - K)[move]
U = K[cid]
me.uv_layers.active.data.foreach_set('uv', U.ravel())
me.uv_layers.active.name = 'UVMap'
me.normals_split_custom_set(normals)
me.calc_loop_triangles()
T = U[np.array([t.loops[:] for t in me.loop_triangles])]
area = ((T[:, 1] - T[:, 0])[:, 0] * (T[:, 2] - T[:, 0])[:, 1] - (T[:, 1] - T[:, 0])[:, 1] * (T[:, 2] - T[:, 0])[:, 0]) / 2
grid = np.zeros((1024, 1024), np.uint8)
for q in T * 1024:
    a, b = np.floor(q.min(0)).astype(int).clip(0, 1023), np.ceil(q.max(0)).astype(int).clip(0, 1024)
    X, Y = np.meshgrid(np.arange(a[0], b[0]) + .5, np.arange(a[1], b[1]) + .5)
    f = [(q[j, 0] - q[i, 0]) * (Y - q[i, 1]) - (q[j, 1] - q[i, 1]) * (X - q[i, 0]) for i, j in ((0, 1), (1, 2), (2, 0))]
    grid[a[1]:b[1], a[0]:b[0]] += ((f[0] > 0) & (f[1] > 0) & (f[2] > 0)) | ((f[0] < 0) & (f[1] < 0) & (f[2] < 0))
print('MAP flipped', int((area < 0).sum()), 'empty', int((abs(area) < 1e-10).sum()), 'sheet used %', round((grid > 0).mean() * 100, 1),
      'overlap %', round((grid > 1).mean() * 100, 2), 'outside', bool(U.min() < 0 or U.max() > 1))

image = bpy.data.images.new('Skin normal', SIZE, SIZE)
image.colorspace_settings.name = 'Non-Color'
mat = bpy.data.materials.new('Light skin')
mat.use_nodes = True
nodes, link = mat.node_tree.nodes, mat.node_tree.links.new
tex = nodes.new('ShaderNodeTexImage')
tex.image = image
nodes.active = tex
me.materials.clear()
me.materials.append(mat)
me.polygons.foreach_set('material_index', np.zeros(len(me.polygons), 'i'))
S.render.engine, S.cycles.samples, S.cycles.device = 'CYCLES', 1, 'CPU'
for o in D:
    if o.type == 'MESH':
        o.hide_render = o not in (low, hi)
only(hi)
low.select_set(True)
bpy.context.view_layer.objects.active = low
bpy.ops.object.bake(type='NORMAL', use_selected_to_active=True, cage_extrusion=.0025, max_ray_distance=.006, margin=12)
px = np.empty(SIZE * SIZE * 4, 'f')
image.pixels.foreach_get(px)
px = px.reshape(-1, 4)
k = ease((.80 - px[:, 2]) / .12)[:, None]           # rays that hit another surface leave the skin flat, not dented
px[:, :3] = px[:, :3] * (1 - k) + np.array([.5, .5, 1.]) * k
px[:, 3] = 1
image.pixels.foreach_set(px.astype('f').ravel())
target = Path(out).resolve()
image.filepath_raw = str(target.with_suffix('')) + '-Normal.png'
image.file_format = 'PNG'
image.save()
image.pack()
bump_node = nodes.new('ShaderNodeNormalMap')
link(tex.outputs[0], bump_node.inputs['Color'])
link(bump_node.outputs[0], nodes['Principled BSDF'].inputs['Normal'])
print('MAP flat because of wrong rays %', round(float((k > .5).mean() * 100), 2))
bpy.ops.wm.save_as_mainfile(filepath=str(target), copy=True)
