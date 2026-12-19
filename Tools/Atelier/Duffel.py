"""Duffel · acabamento do saco do Tripo e correia ajustada aos dez corpos de rua (Blender 4.5).

blender -b --factory-startup --python-exit-code 1 -P Tools/Atelier/Duffel.py -- <pasta com SK_Rua_M.fbx e SK_Rua_F.fbx>

Escreve em Assets/Equipamento/Mochilas/Duffel: Duffel.blend, SM_Duffel.fbx (saco), SM_Duffel_Display.fbx
(saco com a correia montada, para a loja), SK_Duffel_Strap_M/F.fbx (correia com pesos e uma forma por corpo),
Duffel.glb e Duffel.json (posição do saco em cada corpo e eixo dos dois mosquetões).

Referencial: o do corpo em repouso, em metros, costas para +Y. O saco fica nas costas, com a ponta alta no
ombro esquerdo e a baixa no lado direito, como o conceito.
"""
import bpy, bmesh, json, sys
from math import cos, sin, pi, tau
from pathlib import Path
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parents[2] / 'Assets/Equipamento/Mochilas/Duffel'
BODIES = Path(sys.argv[sys.argv.index('--') + 1]).resolve()
SCALE = .62                # 1 unidade do Tripo = 62 cm: 48 cm de saco na horizontal
GAP = .006                 # folga entre o saco e as costas
WIDTH, THICK = .042, .0034 # fita
PAD_WIDTH, PAD_THICK, PAD_LENGTH = .062, .011, .23
STEPS, PAD_STEPS = 64, 18
KEEP = ['root', 'pelvis', 'spine_01', 'spine_02', 'spine_03', 'spine_04', 'spine_05', 'clavicle_l', 'clavicle_r', 'neck_01']
KEEP += ['neck_02'] + [f'{n}_{s}' for s in 'lr' for n in ('upperarm', 'upperarm_twist_01', 'upperarm_twist_02')]
WEIGHTED = KEEP[1:]
SIZE = {'M': .9, 'F': .795}   # 48 e 42 cm: com 53 cm os braços entravam nos cantos a correr e a recarregar
MOUNT = 'spine_04'            # o osso que acompanha a zona das costas onde o saco assenta
V = Vector


def arr(v): return np.array(v, float)
def unit(v): return v / max(np.linalg.norm(v), 1e-9)


# ---------------------------------------------------------------- materiais
def image(name, color):
    im = bpy.data.images.load(str(HERE / name))
    im.colorspace_settings.name = 'sRGB' if color else 'Non-Color'
    im.filepath = bpy.path.relpath(str(HERE / name)) if bpy.data.filepath else str(HERE / name)
    return im


def material(name, color, rough, metal=0, normal=None, rm=None):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    t = m.node_tree
    b = t.nodes['Principled BSDF']
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    if isinstance(color, str):
        n = t.nodes.new('ShaderNodeTexImage'); n.image = image(color, True)
        t.links.new(n.outputs[0], b.inputs['Base Color'])
    else:
        b.inputs['Base Color'].default_value = (*color, 1)
    if rm:
        n = t.nodes.new('ShaderNodeTexImage'); n.image = image(rm, False)
        s = t.nodes.new('ShaderNodeSeparateColor')
        t.links.new(n.outputs[0], s.inputs[0]); t.links.new(s.outputs[1], b.inputs['Roughness'])
    if normal:
        n = t.nodes.new('ShaderNodeTexImage'); n.image = image(normal, False)
        k = t.nodes.new('ShaderNodeNormalMap')
        t.links.new(n.outputs[0], k.inputs['Color']); t.links.new(k.outputs[0], b.inputs['Normal'])
    return m


# ---------------------------------------------------------------- saco
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(HERE / 'Original.glb'))
source = next(o for o in bpy.data.objects if o.type == 'MESH')
source.data.transform(source.matrix_world)
# Meia volta: o lado liso encosta às costas. A ponta alta vai para o ombro esquerdo (+X).
source.data.transform(Matrix.Scale(SCALE, 4) @ Matrix.Rotation(pi, 4, 'Z'))
source.parent = None
source.matrix_world = Matrix.Identity(4)
FABRIC = material('M_Duffel', 'T_Duffel_Color.png', .8, normal='T_Duffel_Normal.png', rm='T_Duffel_RM.png')
WEB = material('M_Duffel_Webbing', 'T_Duffel_Webbing_Color.png', .82, normal='T_Duffel_Webbing_Normal.png')
METAL = material('M_Duffel_Metal', (.075, .078, .082), .36, .9)

bm = bmesh.new()
bm.from_mesh(source.data)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
bm.faces.ensure_lookup_table()
seen, islands = set(), []
for face in bm.faces:
    if face in seen: continue
    stack, group = [face], []
    seen.add(face)
    while stack:
        f = stack.pop(); group.append(f)
        for e in f.edges:
            for g in e.link_faces:
                if g not in seen: seen.add(g); stack.append(g)
    islands.append(group)
islands.sort(key=len, reverse=True)
assert len(islands) >= 38 and len(islands[0]) == 9560, 'A malha de origem mudou: rever as ilhas.'

# Ilhas do original: peça, triângulos no fim, material.
PARTS = {'Body': ([0, 27, 28, 34, 35], 5400, FABRIC), 'Pocket_Zip': ([30], 100, FABRIC),
         'Handle_Front.L': ([18], 190, FABRIC), 'Handle_Front.R': ([16], 190, FABRIC),
         'Handle_Back.L': ([20], 190, FABRIC), 'Handle_Back.R': ([23], 190, FABRIC), 'End_Loop': ([6], 260, FABRIC),
         'Pull_Cord_End.L': ([9], 130, FABRIC), 'Pull_Cord_End.R': ([5], 130, FABRIC), 'Pull_Cord_Pocket': ([8], 130, FABRIC),
         'Pull_Cord_Top.L': ([7], 130, FABRIC), 'Pull_Cord_Top.R': ([10], 130, FABRIC), 'Pull_Cord_Back.L': ([3], 130, FABRIC),
         'Slider_End.L': ([25, 33, 37], 150, METAL), 'Slider_End.R': ([26, 32, 36], 150, METAL),
         'Slider_Pocket': ([17], 110, METAL), 'Slider_Top': ([15, 19], 240, METAL), 'Slider_Back.R': ([24, 31], 120, METAL)}
HARDWARE = {'High': (13, 4, 11), 'Low': (14, 2, 12)}   # argola, mosquetão e passador de cada ponta
SLIDER = 21


def extract(ids, body=False):
    chosen = {f for i in ids for f in islands[i]}
    part = bmesh.new()
    uv_in, uv = bm.loops.layers.uv.active, part.loops.layers.uv.new('UVMap')
    table = {}
    for f in chosen:
        for v in f.verts:
            if v not in table: table[v] = part.verts.new(v.co)
        try: g = part.faces.new([table[v] for v in f.verts])
        except ValueError: continue
        g.smooth = True
        for a, b in zip(f.loops, g.loops): b[uv].uv = a[uv_in].uv
    filled = 0
    if any(len(e.link_faces) == 1 for e in part.edges):
        # Triângulos em falta. No corpo, só os vãos pequenos: o forro tapa o resto. As peças soltas fecham por completo.
        edges = [e for e in part.edges if len(e.link_faces) == 1]
        before = set(part.faces)
        bmesh.ops.holes_fill(part, edges=edges, sides=8 if body else 0)
        for f in [f for f in part.faces if f not in before]:
            if body and f.calc_perimeter() > .16 * SCALE * 1.6: part.faces.remove(f); continue
            f.smooth = True; filled += 1
            near = next(g for e in f.edges for g in e.link_faces if g in before)
            lookup = {l.vert: l[uv].uv.copy() for l in near.loops}
            base = next(iter(lookup.values()))
            for l in f.loops: l[uv].uv = lookup.get(l.vert, base)
        bmesh.ops.recalc_face_normals(part, faces=[f for f in part.faces if f not in before])
        bmesh.ops.triangulate(part, faces=[f for f in part.faces if len(f.verts) > 3])
    return part, filled


def link(name, mesh, mat):
    mesh.materials.clear(); mesh.materials.append(mat)
    o = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(o)
    return o


def apply(o, kind, **kw):
    m = o.modifiers.new(kind, kind)
    for k, v in kw.items(): setattr(m, k, v)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.modifier_apply(modifier=m.name)


def tris(o): return sum(len(p.vertices) - 2 for p in o.data.polygons)


bag = []
for name, (ids, goal, mat) in PARTS.items():
    part, filled = extract(ids, body=name == 'Body')
    mesh = bpy.data.meshes.new(name); part.to_mesh(mesh); part.free()
    o = link(name, mesh, mat)
    before = tris(o)
    if before > goal: apply(o, 'DECIMATE', ratio=goal / before, use_collapse_triangulate=True)
    # A direção da superfície continua a ser a do original, para o mapa de relevo assentar.
    apply(o, 'DATA_TRANSFER', object=source, use_loop_data=True, data_types_loops={'CUSTOM_NORMAL'},
          loop_mapping='POLYINTERP_NEAREST', use_max_distance=True, max_distance=.006)
    o.data.validate(clean_customdata=False)
    print('PART', name, before, tris(o), 'vãos', filled)
    bag.append(o)
bag_points = np.concatenate([arr([v.co for v in o.data.vertices]) for o in bag])


def lining(shell, parts, step=.003, seal=.009, depth=.004, goal=.3):
    """Forro 4 mm por dentro do tecido, atrás das fendas. O corpo do Tripo são retalhos soltos, e via-se através do saco.

    O que o exterior não alcança com as fendas vedadas é o interior. Recua-se daí a mesma distância, mais a profundidade."""
    tree = BVHTree.FromPolygons([v.co[:] for v in shell.data.vertices], [p.vertices[:] for p in shell.data.polygons])
    p = arr([v.co for v in shell.data.vertices]); low = p.min(0) - .03
    size = np.ceil((p.max(0) + .03 - low) / step).astype(int)
    free = np.zeros(size, bool)
    for i in np.ndindex(*size): free[i] = tree.find_nearest(V(low + (np.array(i) + .5) * step), seal)[0] is None
    out = np.zeros(size, bool); out[0] = out[-1] = out[:, 0] = out[:, -1] = out[:, :, 0] = out[:, :, -1] = True
    count = 0
    while count != out.sum():
        count = out.sum()
        for k in range(3):
            for flip in (False, True):
                a, f = (np.moveaxis(x, k, 0) for x in (out, free))
                if flip: a, f = a[::-1], f[::-1]
                for n in range(1, len(a)): a[n] |= a[n - 1] & f[n]
    reach = (seal + depth) / step
    grid = np.stack(np.meshgrid(*(np.fft.fftfreq(n) * n for n in size), indexing='ij'))
    ball = (grid ** 2).sum(0) <= reach ** 2
    near = np.fft.irfftn(np.fft.rfftn(out.astype(float)) * np.fft.rfftn(ball.astype(float)), s=size) > .5
    solid = ~near
    assert solid.sum() * step ** 3 > .008, 'O forro não fechou: há um vão maior do que a vedação.'
    made = bmesh.new(); verts = {}
    for k in range(3):
        for sign in (-1, 1):
            edge = solid & ~np.roll(solid, -sign, k)
            for c in np.argwhere(edge):
                a, b = (k + 1) % 3, (k + 2) % 3
                ring = []
                for da, db in ((0, 0), (1, 0), (1, 1), (0, 1))[::sign]:
                    q = c.copy(); q[k] += sign > 0; q[a] += da; q[b] += db; q = tuple(int(x) for x in q)
                    if q not in verts: verts[q] = made.verts.new(low + np.array(q) * step)
                    ring.append(verts[q])
                made.faces.new(ring)
    mesh = bpy.data.meshes.new('Lining'); made.to_mesh(mesh); made.free()
    o = link('Lining', mesh, FABRIC)
    apply(o, 'REMESH', mode='VOXEL', voxel_size=step * 1.2)
    apply(o, 'SMOOTH', factor=.5, iterations=6)

    def tuck():
        # Nos vincos e à volta dos bolsos, a vedação passa por cima do tecido: volta para trás dele.
        for v in o.data.vertices:
            hit, n, _, _ = tree.find_nearest(v.co, seal * 2)
            if hit and (v.co - hit).dot(n) > -depth: v.co = hit - n * depth
    for _ in range(3):
        tuck(); apply(o, 'SMOOTH', factor=.3, iterations=1)
    tuck()
    # Só fica o que se vê de fora por uma fenda, com 1 cm à volta.
    base, points, faces = 0, [], []
    for q in parts:
        points += [v.co[:] for v in q.data.vertices]
        faces += [[base + i for i in f.vertices] for f in q.data.polygons]; base = len(points)
    cloth = BVHTree.FromPolygons(points, faces)

    def covered(at, way, reach):
        """Há tecido virado para quem olha, entre este ponto e quem olha?"""
        at = at.copy()
        while True:
            hit, n, _, d = cloth.ray_cast(at + way * 1e-5, way, reach)
            if hit is None: return False
            if n.dot(way) > 0: return True
            at = hit; reach -= d
            if reach <= 0: return False
    looks = [V((cos(i * 2.39996) * (1 - z * z) ** .5, sin(i * 2.39996) * (1 - z * z) ** .5, z)) for i in range(96) for z in [1 - (2 * i + 1) / 96]]
    made = bmesh.new(); made.from_mesh(o.data); made.normal_update()

    def ahead(f):
        """O forro está à frente do tecido: ao recuar, encontra logo a face de fora."""
        hit, n, _, _ = cloth.ray_cast(f.calc_center_median(), -f.normal, .025)
        return hit is not None and n.dot(f.normal) > 0
    good = {f for f in made.faces if not ahead(f)}
    keep = {f for f in good if any(w.dot(f.normal) > .1 and not covered(f.calc_center_median(), w, 1.) for w in looks)}
    for _ in range(3): keep |= {g for f in keep for v in f.verts for g in v.link_faces if g in good}
    bmesh.ops.delete(made, geom=[f for f in made.faces if f not in keep], context='FACES')
    made.to_mesh(o.data); made.free()
    apply(o, 'DECIMATE', ratio=goal, use_collapse_triangulate=True)
    # Cada triângulo usa o bocado de tecido que tem à frente.
    uv, map = o.data.uv_layers.new(name='UVMap'), shell.data.uv_layers.active.data
    for f in o.data.polygons:
        f.use_smooth = True
        _, _, i, _ = tree.find_nearest(f.center)
        g = shell.data.polygons[i]
        tri, at = arr([shell.data.vertices[v].co for v in g.vertices]), arr([map[l].uv for l in g.loop_indices])
        for l, v in zip(f.loop_indices, f.vertices):
            w = np.linalg.lstsq(np.r_[tri.T, [[1, 1, 1]]], np.r_[arr(o.data.vertices[v].co), 1], rcond=None)[0].clip(0, 1)
            uv.data[l].uv = w / w.sum() @ at
    print('PART', 'Lining', tris(o), 'litros', round(solid.sum() * step ** 3 * 1000, 1))
    return o


def back(o, reach=.02):
    """Dá costas às fitas das pegas que o original deixou abertas por trás."""
    own = BVHTree.FromPolygons([v.co[:] for v in o.data.vertices], [p.vertices[:] for p in o.data.polygons])
    bm = bmesh.new(); bm.from_mesh(o.data); uv = bm.loops.layers.uv.active; made = 0
    for f in list(bm.faces):
        hit, n, _, _ = own.ray_cast(f.calc_center_median() - f.normal * 1e-4, -f.normal, reach)
        if hit and n.dot(f.normal) < 0: continue
        g = bm.faces.new([bm.verts.new(v.co - f.normal * 3e-4) for v in reversed(f.verts)]); g.smooth = True; made += 1
        for a, b in zip(reversed(f.loops), g.loops): b[uv].uv = a[uv].uv
    bm.to_mesh(o.data); bm.free()
    print('COSTAS', o.name, made)


for o in bag:
    if o.name.startswith('Handle'): back(o)
bag.append(lining(bag[0], bag))


def points(ids): return arr([v.co for v in {v for i in ids for f in islands[i] for v in f.verts}])


# Cada ponta: base da argola, direção até ao passador, e eixo largo do passador.
ends = {}
for key, (ring, clip, buckle) in HARDWARE.items():
    r, b = points([ring]), points([buckle])
    top = b.mean(0); far = r[np.argsort(((r - top) ** 2).sum(1))[-40:]].mean(0)
    axis = np.linalg.eigh(np.cov((b - top).T))[1][:, 2]
    ends[key] = dict(base=far, top=top, axis=axis, length=float(np.linalg.norm(top - far)), ids=(ring, clip, buckle))
    print('END', key, far.round(3), top.round(3), round(ends[key]['length'], 3))


def frame(direction, side):
    d = unit(direction); s = unit(side - d * (side @ d))
    return np.stack((d, s, np.cross(d, s)), 1)


# ---------------------------------------------------------------- corpos
class Body:
    def __init__(self, sex):
        self.sex = sex
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=str(BODIES / f'SK_Rua_{sex}.fbx'), use_image_search=False, use_anim=False)
        new = [o for o in bpy.data.objects if o not in before]
        o = max((o for o in new if o.type == 'MESH'), key=lambda o: len(o.data.vertices))
        world = arr(o.matrix_world)
        def pos(data):
            a = np.empty(len(o.data.vertices) * 3, 'f'); data.foreach_get('co', a)
            return a.reshape(-1, 3) @ world[:3, :3].T + world[:3, 3]
        self.shapes = {'athletic': pos(o.data.vertices)}
        for k in o.data.shape_keys.key_blocks:
            if 'Corpo_' in k.name: self.shapes[k.name.split('Corpo_')[-1]] = pos(k.data)
        o.data.calc_loop_triangles()
        tri = arr([t.vertices[:] for t in o.data.loop_triangles]).astype(int)
        names = [g.name for g in o.vertex_groups]
        self.weights = np.zeros((len(o.data.vertices), len(WEIGHTED)))
        limb = np.zeros(len(o.data.vertices))
        for v in o.data.vertices:
            for g in v.groups:
                n = names[g.group]
                if n in WEIGHTED: self.weights[v.index, WEIGHTED.index(n)] += g.weight
                if n.startswith(('upperarm', 'lowerarm', 'hand', 'thumb', 'index', 'middle', 'ring', 'pinky')): limb[v.index] += g.weight
        self.tri = tri[limb[tri].max(1) < .55]
        # O corpo completo, para Tests/duffel.py medir a correia contra a pele.
        wi, ww = np.zeros((len(limb), 4), int), np.zeros((len(limb), 4))
        for v in o.data.vertices:
            for i, g in enumerate(sorted(v.groups, key=lambda g: -g.weight)[:4]): wi[v.index, i], ww[v.index, i] = g.group, g.weight
        np.savez(BODIES / f'{sex}.npz', tri=tri, group=names, wi=wi, ww=ww,
                 **{'base' if k == 'athletic' else k: v for k, v in self.shapes.items()})
        rig = o.find_armature()
        self.joints = {b.name: (rig.matrix_world @ b.head_local)[:] for b in rig.data.bones}
        self.joints['root'] = (0, 0, 0)
        self.parents = {b.name: b.parent.name if b.parent else 'root' for b in rig.data.bones}
        for x in new: bpy.data.objects.remove(x)

    def tree(self, shape): return BVHTree.FromPolygons(self.shapes[shape].tolist(), self.tri.tolist())


def outside(tree, p, off):
    """Empurra um ponto para fora da pele até à folga pedida."""
    hit, n, _, d = tree.find_nearest(V(p), .2)
    if hit is None: return p, 1.
    gap = d if (V(p) - hit).dot(n) >= 0 else -d
    if gap < off:
        p = arr(hit) + arr(n) * off if gap <= 0 or d < 1e-6 else arr(hit) + unit(p - arr(hit)) * off
    return p, gap


def resample(p, n):
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]
    return np.stack([np.interp(np.linspace(0, s[-1], n), s, p[:, k]) for k in range(3)], 1), s[-1]


def smooth(a, n, passes=1):
    for _ in range(passes):
        pad = np.concatenate((np.repeat(a[:1], n, 0), a, np.repeat(a[-1:], n, 0)))
        a = np.stack([np.convolve(pad[:, k], np.ones(2 * n + 1) / (2 * n + 1), 'valid') for k in range(a.shape[1])], 1)
    return a


def place(body, shape):
    """Assenta o saco nas costas: a primeira parte do lado liso a tocar decide a distância."""
    tree, k = body.tree(shape), SIZE[body.sex]
    lift = body.joints['spine_05'][2] - 1.376
    z = .935 + lift + (1 - k) * .26
    front = k * bag_points[bag_points[:, 1] < np.quantile(bag_points[:, 1], .35)]
    need = -9.
    for p in front:
        hit, *_ = tree.ray_cast(V((p[0], .6, p[2] + z)), V((0, -1, 0)), .8)
        if hit: need = max(need, hit.y - p[1])
    # As costas da mulher são mais curvas: a mala encosta mais 7 mm, para não ficar afastada ao dobrar o tronco.
    return np.array([0, need + GAP - (.007 if body.sex == 'F' else 0), z]), tree


def diagonal(p, top):
    """Na frente, a fita da mulher segue a reta que a do homem faz (z = 0,98 x + clavícula - 5,3 cm). Sem isto a corda
    escorrega para o meio do peito e enrola por baixo da mama. Esticada no plano, passa por cima dela e faz ponte no meio."""
    n = unit(np.array([-.98, 0, 1])); k = np.clip((-.005 - p[:, 1]) / .05, 0, 1); k = k * k * (3 - 2 * k)
    off = (p - [0, 0, top - .053]) @ n
    return p - (k * off)[:, None] * n


def route(body, tree, offset):
    """Corda esticada entre os dois mosquetões, por cima do ombro esquerdo e por baixo do braço direito."""
    a, b = (ends[e]['base'] * SIZE[body.sex] + offset for e in ('High', 'Low'))
    top = body.joints['clavicle_l'][2]
    way = np.array([a, (.135, .09, top + .04), (.12, 0, top + .09), (.085, -.12, top - .03), (-.02, -.19, top - .16),
                    (-.14, -.13, b[2] + .03), (-.215, 0, b[2]), (-.2, .12, b[2]), b])
    p, _ = resample(way, 110)
    off = THICK / 2 + (.011 if body.sex == 'F' else .003)
    for step in range(900):
        p[1:-1] += .5 * ((p[:-2] + p[2:]) / 2 - p[1:-1])
        if step % 3 == 0 or step > 870:
            for _ in range(3 if body.sex == 'F' else 1):
                for i in range(1, len(p) - 1): p[i], _ = outside(tree, p[i], off)
                if body.sex == 'F': p[1:-1] = diagonal(p, top)[1:-1]
            crest = p[:, 2] > p[:, 2].max() - .05
            if body.sex == 'F': crest &= p[:, 1] > -.015    # daí para a frente manda a reta
            # Atrito do ombro: a fita fica entre o pescoço e o deltoide.
            p[crest, 0] = np.clip(p[crest, 0], .092, .128)
        if step % 60 == 59: p, _ = resample(p, 110)
    return p


def strap(body, shape):
    offset, tree = place(body, shape)
    line = route(body, tree, offset)
    line, length = resample(line, 400)
    s = np.linspace(0, length, 400)
    at = lambda f, t: np.stack([np.interp(t, s, f[:, k]) for k in range(f.shape[1])], 1)
    tangent = smooth(np.gradient(line, axis=0), 8); tangent /= np.linalg.norm(tangent, axis=1)[:, None]
    # Normal da fita: a da pele onde encosta. No vão até ao saco segue a última, sem torcer.
    normal = np.zeros_like(line)
    for i, p in enumerate(line):
        hit, n, _, d = tree.find_nearest(V(p), .3)
        away = unit(p - arr(hit)) if d > 2e-3 else arr(n)
        normal[i] = away if away @ arr(n) > 0 else arr(n)
    normal = smooth(normal, 14, 3)
    normal -= tangent * (normal * tangent).sum(1)[:, None]
    normal /= np.linalg.norm(normal, axis=1)[:, None]
    side = np.cross(tangent, normal)
    crest = s[int(line[:, 2].argmax())]
    pad0, pad1 = crest - PAD_LENGTH * .42, crest + PAD_LENGTH * .58
    # Folga extra: nenhum ponto da largura da fita, nem do chumaço, fica dentro do corpo.
    lift = np.zeros(400)
    for _ in range(5):
        extra = np.zeros(400)
        for i in range(400):
            on = pad0 - .01 < s[i] < pad1 + .01
            half, under = (PAD_WIDTH / 2, PAD_THICK / 2 + .0015) if on else (WIDTH / 2, THICK / 2 + .0015)
            for u in (-1, -.6, 0, .6, 1):
                p = line[i] + normal[i] * lift[i] + side[i] * half * u
                hit, n, _, d = tree.find_nearest(V(p), .2)
                if hit is None: continue
                gap = d if (V(p) - hit).dot(n) >= 0 else -d
                extra[i] = max(extra[i], under - gap)
        if extra.max() < 2e-4: break
        wide = np.array([extra[max(0, i - 10):i + 11].max() for i in range(400)])
        lift = lift + np.convolve(np.pad(wide, 6, 'edge'), np.ones(13) / 13, 'valid')
    line = line + normal * lift[:, None]
    # Peças metálicas das duas pontas, na direção da fita.
    size = SIZE[body.sex]
    start, stop = ends['High']['length'] * size, length - ends['Low']['length'] * size
    hardware = []
    for key, t, sign in (('High', start, 1), ('Low', stop, -1)):
        e = ends[key]
        there = at(line, [t])[0]; root = e['base'] * size + offset
        hardware.append((e, frame(e['top'] - e['base'], e['axis']), frame(there - root, at(side, [t])[0]), root))
    # Corpo da fita.
    t = np.linspace(start, stop, STEPS)
    return dict(offset=offset, tree=tree, t=t, at=at, line=line, normal=normal, side=side, tangent=tangent, length=length,
                pad=(pad0, pad1), hardware=hardware, size=size, slider=pad1 + .045,
                rise=.003 if body.sex == 'F' else 0)    # o chumaço entrava no ombro do corpo Strong a correr


ROUND = [(-1, 0), (-.94, .9), (0, 1), (.94, .9), (1, 0), (.94, -.9), (0, -1), (-.94, -.9)]
hardware_mesh = {}
for key, ids in {**{k: e['ids'] for k, e in ends.items()}, 'Slider': (SLIDER,)}.items():
    part, _ = extract(ids)
    mesh = bpy.data.meshes.new(key); part.to_mesh(mesh); part.free()
    o = link(key, mesh, METAL); goal = 260 if key != 'Slider' else 170
    apply(o, 'DECIMATE', ratio=min(1, goal / tris(o)), use_collapse_triangulate=True)
    o.data.calc_loop_triangles()
    hardware_mesh[key] = (arr([v.co for v in o.data.vertices]), [tuple(q.vertices) for q in o.data.loop_triangles])
    bpy.data.objects.remove(o)


def solve(c):
    """Vértices na mesma ordem para todos os corpos. Devolve também faces, UV, material e posição na fita."""
    verts, faces, uvs, mats, along = [], [], [], [], []
    def tube(t, half, thick, lift, mat, scale):
        base = len(verts); n = len(ROUND)
        P, N, S = c['at'](c['line'], t), c['at'](c['normal'], t), c['at'](c['side'], t)
        for i in range(len(t)):
            for u, w in ROUND:
                verts.append(P[i] + S[i] * half[i] * u + N[i] * (thick[i] / 2 * w + lift)); along.append(t[i])
        for i in range(len(t) - 1):
            for j in range(n):
                k = (j + 1) % n
                faces.append((base + i * n + j, base + i * n + k, base + (i + 1) * n + k, base + (i + 1) * n + j))
                a, b = [(0 if abs(ROUND[q][0]) > .99 and ROUND[q][0] < 0 else 1 if ROUND[q][0] > .99 else .5 + .47 * ROUND[q][0]) for q in (j, k)]
                v0, v1 = t[i] / scale, t[i + 1] / scale
                uvs.append(((a, v0), (b, v0), (b, v1), (a, v1))); mats.append(mat)
        for ring, flip in ((0, True), (len(t) - 1, False)):
            f = [base + ring * n + j for j in range(n)]
            faces.append(tuple(f[::-1]) if flip else tuple(f)); uvs.append(((.5, t[ring] / scale),) * n); mats.append(mat)
    t = c['t']
    tube(t, np.full(len(t), WIDTH / 2), np.full(len(t), THICK), 0, 0, WIDTH)
    u = np.sin(np.linspace(-pi / 2, pi / 2, PAD_STEPS))
    cap = np.clip(1 - np.abs(u) ** 9, .02, 1) ** .5
    a, b = c['pad']
    tube((a + b) / 2 + u * (b - a) / 2, np.maximum(PAD_WIDTH / 2 * cap, WIDTH * .32), PAD_THICK * (.35 + .65 * cap), c.get('rise', 0), 0, .07)
    def solid(key, move):
        base = len(verts); p, f = hardware_mesh[key]
        q = move(p); verts.extend(q)
        faces.extend([tuple(base + k for k in g) for g in f]); uvs.extend([((0, 0),) * 3] * len(f)); mats.extend([1] * len(f))
        return len(p)
    for (key, t_end), (e, A, B, root) in zip((('High', -1.), ('Low', -2.)), c['hardware']):
        along.extend([t_end] * solid(key, lambda p: (p - e['base']) * c.get('size', 1) @ A @ B.T + root))
    p = hardware_mesh['Slider'][0]; mid = p.mean(0); E = np.linalg.eigh(np.cov((p - mid).T))[1]
    if np.linalg.det(E) < 0: E = E * [-1, 1, 1]
    where = np.array([c['slider']])
    W, N = c['at'](c['side'], where)[0], c['at'](c['normal'], where)[0]
    F = np.stack((N, np.cross(W, N), W), 1)
    if np.linalg.det(F) < 0: F[:, 1] *= -1
    along.extend([c['slider']] * solid('Slider', lambda q: (q - mid) @ E @ F.T + c['at'](c['line'], where)[0]))
    return np.array(verts), faces, uvs, mats, np.array(along)


def weights(body, c, v, along):
    """Pesos da pele por baixo de cada ponto, incluindo a parte do ombro. As duas pontas acompanham MOUNT, como o saco."""
    skin, used = body.shapes['athletic'], np.unique(body.tri)
    W = np.zeros((len(v), len(WEIGHTED)))
    for i, p in enumerate(v):
        d = np.linalg.norm(skin[used] - p, axis=1); near = np.argpartition(d, 24)[:24]
        w = (body.weights[used[near]] / (d[near][:, None] + .005)).sum(0)
        W[i] = w / max(w.sum(), 1e-6)
    if body.sex == 'F':
        # Na frente a fita está esticada entre o ombro e o flanco: os pesos passam de um ao outro sem degraus.
        # Seguindo a pele ponto a ponto, dobrava a meio do peito assim que o ombro mexia.
        web = np.nonzero(along >= 0)[0]
        near = np.exp(-.5 * ((along[web][:, None] - along[web][None]) / .035) ** 2); near /= near.sum(1)[:, None]
        soft = near @ W[web]
        k = np.clip((-.01 - v[web, 1]) / .05, 0, 1); k = (k * k * (3 - 2 * k))[:, None]
        W[web] = W[web] * (1 - k) + soft * k
    chest = np.zeros(len(WEIGHTED)); chest[WEIGHTED.index(MOUNT)] = 1
    far = np.minimum(along, c['length'] - along)
    k = np.clip((far - .05) / .13, 0, 1); k = (k * k * (3 - 2 * k))[:, None]
    W = W * k + chest * (1 - k)
    W[along < 0] = chest
    slider = slice(len(v) - len(hardware_mesh['Slider'][0]), None)
    W[slider] = W[slider].mean(0)    # o passador é rígido
    for w in W: w[np.argsort(w)[:-8]] = 0
    return W / W.sum(1)[:, None]


def build(name, v, faces, uvs, mats):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(v.tolist(), [], faces)
    mesh.materials.append(WEB); mesh.materials.append(METAL)
    layer = mesh.uv_layers.new(name='UVMap')
    for poly, uv, m in zip(mesh.polygons, uvs, mats):
        poly.material_index = m; poly.use_smooth = True
        for l, q in zip(poly.loop_indices, uv): layer.data[l].uv = q
    mesh.set_sharp_from_angle(angle=pi * .3)
    o = bpy.data.objects.new(name, mesh); bpy.context.scene.collection.objects.link(o)
    b = bmesh.new(); b.from_mesh(mesh)
    bmesh.ops.triangulate(b, faces=b.faces); bmesh.ops.recalc_face_normals(b, faces=b.faces)
    b.to_mesh(mesh); b.free()
    return o


report = {'scale': SCALE, 'size': SIZE, 'offsets': {}, 'high': {}, 'low': {}}
straps, rigs = {}, {}
for sex in 'MF':
    body = Body(sex)
    fits = {shape: strap(body, shape) for shape in body.shapes}
    v0, faces, uvs, mats, along = solve(fits['athletic'])
    o = build(f'SK_Duffel_Strap_{sex}', v0, faces, uvs, mats)
    assert len(o.data.vertices) == len(v0)
    o.shape_key_add(name='Basis')
    for shape, c in fits.items():
        key = f'{sex}_{shape}'
        for k, e in (('high', 'High'), ('low', 'Low')): report[k][key] = (ends[e]['base'] * SIZE[sex] + c['offset']).round(5).tolist()
        report['offsets'][key] = c['offset'].round(5).tolist()
        v = solve(c)[0]
        gaps = []
        for p in v[:(STEPS + PAD_STEPS) * len(ROUND)]:
            hit, n, _, d = c['tree'].find_nearest(V(p)); gaps.append(d if (V(p) - hit).dot(n) >= 0 else -d)
        print('FIT', key, 'saco', c['offset'].round(3), 'correia', round(c['length'], 3), 'm, entrada na pele', round(max(0, -min(gaps)) * 100, 2), 'cm', flush=True)
        if shape != 'athletic':
            k = o.shape_key_add(name='Corpo_' + shape); k.data.foreach_set('co', v.astype('f').ravel())
    W = weights(body, fits['athletic'], v0, along)
    groups = [o.vertex_groups.new(name=n) for n in WEIGHTED]
    for i, w in enumerate(W):
        for g, x in zip(groups, w):
            if x > .004: g.add([i], float(x), 'REPLACE')
    arm = bpy.data.armatures.new('root'); rig = bpy.data.objects.new('root', arm)
    bpy.context.scene.collection.objects.link(rig); bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode='EDIT')
    for n in KEEP[1:]:
        b = arm.edit_bones.new(n); b.head = body.joints[n]; b.tail = b.head + V((0, 0, .06))
        if n != 'pelvis': b.parent = arm.edit_bones[body.parents[n] if body.parents[n] in KEEP else 'spine_05']
    bpy.ops.object.mode_set(mode='OBJECT')
    o.parent = rig; o.modifiers.new('rig', 'ARMATURE').object = rig
    straps[sex], rigs[sex] = o, rig
    np.savez(BODIES / f'strap_{sex}.npz', weights=W, bones=WEIGHTED, joints=arr([body.joints[n] for n in WEIGHTED]), tri=arr([p.vertices[:] for p in o.data.polygons]).astype(int),
             **{s: solve(c)[0] for s, c in fits.items()})

# Correia em arco por cima do saco, para a loja e para o saco pousado.
def arch():
    a, b = ends['High']['base'], ends['Low']['base']
    u = np.linspace(0, pi, 400)[:, None]
    line, length = resample((a + b) / 2 + (a - b) / 2 * np.cos(u) + np.array([.03, -.12, .25]) * np.sin(u) ** .8, 400)
    s = np.linspace(0, length, 400)
    at = lambda f, t: np.stack([np.interp(t, s, f[:, k]) for k in range(3)], 1)
    tangent = smooth(np.gradient(line, axis=0), 6); tangent /= np.linalg.norm(tangent, axis=1)[:, None]
    plane = unit(np.cross(a - b, np.array([.03, -.12, .25])))
    normal = np.cross(tangent, plane); normal /= np.linalg.norm(normal, axis=1)[:, None]
    if normal[200] @ (line[200] - (a + b) / 2) < 0: normal = -normal
    side = np.cross(tangent, normal)
    start, stop = ends['High']['length'], length - ends['Low']['length']
    hardware = [(ends[k], frame(ends[k]['top'] - ends[k]['base'], ends[k]['axis']),
                 frame(at(line, [t])[0] - ends[k]['base'], at(side, [t])[0]), ends[k]['base']) for k, t in (('High', start), ('Low', stop))]
    pad = length * .5 - PAD_LENGTH / 2, length * .5 + PAD_LENGTH / 2
    return dict(t=np.linspace(start, stop, STEPS), at=at, line=line, normal=normal, side=side, pad=pad, hardware=hardware, slider=pad[1] + .045)


display = build('Strap_Display', *solve(arch())[:4])

# ---------------------------------------------------------------- exportação
bpy.data.objects.remove(source)
root = bpy.data.objects.new('Duffel', None); bpy.context.scene.collection.objects.link(root)
for o in bag: o.parent = root
display.parent = root
bpy.context.scene.unit_settings.scale_length = 1
(HERE / 'Duffel.json').write_text(json.dumps(report, indent=1) + '\n')
bpy.ops.wm.save_as_mainfile(filepath=str(HERE / 'Duffel.blend'), relative_remap=True, compress=True)
(HERE / 'Duffel.blend1').unlink(missing_ok=True)


def export(file, objects, **kw):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objects: o.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.export_scene.fbx(filepath=str(HERE / file), use_selection=True, add_leaf_bones=False, bake_anim=False,
                             mesh_smooth_type='FACE', use_tspace=False, **kw)


bpy.ops.object.select_all(action='DESELECT')
for o in [root, display] + bag: o.select_set(True)
bpy.ops.export_scene.gltf(filepath=str(HERE / 'Duffel.glb'), use_selection=True, export_image_format='JPEG')


def joined(name, objects):
    copies = []
    for o in objects:
        c = o.copy(); c.data = o.data.copy(); c.parent = None; bpy.context.scene.collection.objects.link(c); copies.append(c)
    bpy.ops.object.select_all(action='DESELECT')
    for c in copies: c.select_set(True)
    bpy.context.view_layer.objects.active = copies[0]
    bpy.ops.object.join()
    copies[0].name = name
    return copies[0]


worn = joined('SM_Duffel', bag)
shown = joined('SM_Duffel_Display', bag + [display])
export('SM_Duffel.fbx', [worn]); export('SM_Duffel_Display.fbx', [shown])
# As correias saem em centímetros: em metros, o FBX traz escala 100 na raiz e a correia encolhe até desaparecer no jogo.
bpy.context.scene.unit_settings.scale_length = .01
for sex in 'MF':
    straps[sex].data.transform(Matrix.Scale(100, 4), shape_keys=True); rigs[sex].data.transform(Matrix.Scale(100, 4))
    rigs[sex].name = 'root'
    export(f'SK_Duffel_Strap_{sex}.fbx', [rigs[sex], straps[sex]], object_types={'ARMATURE', 'MESH'})
    rigs[sex].name = 'root_' + sex
print('DUFFEL_OK saco', tris(worn), 'correia', tris(straps['M']), 'conjunto', tris(shown), 'peças', len(bag) + 1)
