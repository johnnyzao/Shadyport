"""Backpack with an opening lid. From the root:
blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/Backpacks/Duffel/Open/build_open.py [-- views-folder]

Cuts the lid from Duffel.blend along the designed clasp, without touching the rest: closed it is the usual bag.
SM_Duffel_Open carries the body with the mouth and the lining. SM_Duffel_Lid carries the lid and the handles, with the pivot at the fold.
"""
import sys
from math import cos, sin, pi, copysign
from pathlib import Path
import bpy, bmesh
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

out = Path(__file__).resolve().parent
views = Path(sys.argv[sys.argv.index('--') + 1]).resolve() if '--' in sys.argv else None
bpy.ops.wm.open_mainfile(filepath=str(out.parent / 'Duffel.blend'))
bpy.context.preferences.filepaths.save_version = 0
scene = bpy.context.scene
# Levelled space in cm, same as Drop/drop.py: X along the bag, Y towards the pockets, Z towards the lid.
ROT = Matrix.Rotation(.439, 3, 'Y')
def level(p): return .864 * (ROT @ (p * 100 - Vector((0, 0, 19))) + Vector((0, -3.1, 11)))
def worn(p): return (ROT.transposed() @ (p / .864 - Vector((0, -3.1, 11))) + Vector((0, 0, 19))) * .01
CX, CY, A, B, POWER = 0., -1.2, 14.2, 6.3, 3.2
def field(p): return (abs((p.x - CX) / A) ** POWER + abs((p.y - CY) / B) ** POWER) ** (1 / POWER) - 1
def ring(k, i, n):
    t = 2 * pi * i / n
    c, s = cos(t), sin(t)
    return CX + k * A * copysign(abs(c) ** (2 / POWER), c), CY + k * B * copysign(abs(s) ** (2 / POWER), s)

objects = {}
for o in list(scene.objects):
    if o.type != 'MESH' or o.name.startswith('SK_') or o.name == 'Strap_Display':
        bpy.data.objects.remove(o, do_unlink=True)
        continue
    world = o.matrix_world.copy()
    o.parent = None
    o.matrix_world = Matrix.Identity(4)
    o.hide_viewport = o.hide_render = False
    o.hide_set(False)
    for v in o.data.vertices: v.co = level(world @ v.co)
    objects[o.name] = o

body = bmesh.new()
body.from_mesh(objects['Body'].data)
TREE = BVHTree.FromBMesh(body)
body.free()
def top(x, y):
    hit = TREE.ray_cast(Vector((x, y, 40)), Vector((0, 0, -1)))[0]
    return hit.z if hit else None

def part(source, name, keep):
    o = source.copy()
    o.data = source.data.copy()
    o.name = name
    scene.collection.objects.link(o)
    b = bmesh.new()
    b.from_mesh(o.data)
    b.faces.ensure_lookup_table()
    bmesh.ops.delete(b, geom=[f for f in b.faces if not keep(f)], context='FACES')
    b.to_mesh(o.data)
    b.free()
    return o

FLOOR = 14.
def cut(o):
    """Splits the top faces along the clasp line. UVs and colours are interpolated."""
    b = bmesh.new()
    b.from_mesh(o.data)
    bmesh.ops.triangulate(b, faces=[f for f in b.faces if max(v.co.z for v in f.verts) > FLOOR])
    made = []
    for e in list(b.edges):
        u, v = e.verts
        if min(u.co.z, v.co.z) < FLOOR: continue
        fu, fv = field(u.co), field(v.co)
        if fu * fv >= 0 or min(abs(fu), abs(fv)) < 1e-4: continue
        lo, hi = 0., 1.
        for _ in range(24):
            m = (lo + hi) / 2
            if field(u.co.lerp(v.co, m)) * fu > 0: lo = m
            else: hi = m
        made.append(bmesh.utils.edge_split(e, u, lo)[1])
    bmesh.ops.connect_verts(b, verts=made)
    b.to_mesh(o.data)
    b.free()
def inside(f):
    c = f.calc_center_median()
    return field(c) < 0 and min(v.co.z for v in f.verts) > FLOOR

shell, lid = [], []
for name, o in objects.items():
    if name in ('Body', 'Lining'):
        cut(o)
        shell.append(part(o, name + '_Saco', lambda f: not inside(f)))
        lid.append(part(o, name + '_Tampa', inside))
    elif name.startswith('Handle_'):
        # The handles rise with the lid. What drops down the sides, below or beyond the fold, stays on the bag.
        b = bmesh.new()
        b.from_mesh(o.data)
        bmesh.ops.bisect_plane(b, geom=list(b.verts) + list(b.edges) + list(b.faces), plane_co=(0, 0, 17.6), plane_no=(0, 0, 1), dist=1e-5)
        bmesh.ops.bisect_plane(b, geom=list(b.verts) + list(b.edges) + list(b.faces), plane_co=(0, CY + B, 0), plane_no=(0, 1, 0), dist=1e-5)
        b.to_mesh(o.data)
        b.free()
        high = lambda f: f.calc_center_median().z > 17.6 and f.calc_center_median().y < CY + B
        lid.append(part(o, name + '_Tampa', high))
        shell.append(part(o, name + '_Saco', lambda f: not high(f) and field(f.calc_center_median()) > 0))
    else:
        shell.append(o)
        continue
    bpy.data.objects.remove(o, do_unlink=True)

inner = bpy.data.materials.new('M_Duffel_Inside')
inner.use_nodes = True
inner.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.009, .009, .012, 1)
inner.use_backface_culling = True
inner.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = .85
metal = bpy.data.materials['M_Duffel_Metal']
def make(name, verts, faces, mat, smooth=False, facing=0):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    mesh.materials.append(mat)
    mesh.uv_layers.new(name='UVMap')
    b = bmesh.new()
    b.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(b, faces=list(b.faces))
    # Open sheets: the last face (bottom or centre) tells which side they are seen from.
    b.faces.ensure_lookup_table()
    if facing and b.faces[-1].normal.z * facing < 0: bmesh.ops.reverse_faces(b, faces=list(b.faces))
    b.to_mesh(mesh)
    b.free()
    for f in mesh.polygons: f.use_smooth = smooth and len(f.vertices) == 4
    o = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(o)
    return o

# Rim height, read from the bag itself and smoothed along the mouth.
N = 96
rim = [top(*ring(1, i, N)) for i in range(N)]
assert all(z is not None and z > 13 for z in rim), rim
for _ in range(3): rim = [(rim[i - 1] + 2 * rim[i] + rim[(i + 1) % N]) / 4 for i in range(N)]
# Lining: attaches outside the rim, folds over the top and drops to the bottom.
profile = [(1.035, -1.1, None), (1.015, -.35, None), (.995, -.12, None), (.965, -.18, None), (.945, -.7, None), (.93, 0, 12), (.9, 0, 4), (.8, 0, 3)]
verts, faces = [], []
for j, (k, dz, z) in enumerate(profile):
    for i in range(N):
        x, y = ring(k, i, N)
        verts.append(Vector((x, y, rim[i] + dz if z is None else z)))
        if j: faces.append(((j - 1) * N + i, (j - 1) * N + (i + 1) % N, j * N + (i + 1) % N, j * N + i))
faces.append(tuple(range(len(verts) - N, len(verts))))
shell.append(make('Forro_Boca', verts, faces, inner, True, 1))
# Lid binding, with the same line, and the smooth underside of the lid at rim height, which hides the seams.
verts, faces = [], []
for i in range(N):
    x, y = ring(1, i, N)
    n = Vector((x - ring(.9, i, N)[0], y - ring(.9, i, N)[1], 0)).normalized()
    for j in range(6):
        a = j * pi / 3
        verts.append(Vector((x, y, rim[i] + .02)) + n * (.22 * cos(a) - .12) + Vector((0, 0, .2 * sin(a))))
        faces.append((i * 6 + j, i * 6 + (j + 1) % 6, ((i + 1) % N) * 6 + (j + 1) % 6, ((i + 1) % N) * 6 + j))
lid.append(make('Debrum_Tampa', verts, faces, inner, True))
verts, faces, M = [], [], 7
for j in range(M + 1):
    for i in range(N):
        x, y = ring(1 - j / M * .995, i, N)
        k = min(1, j / M)
        verts.append(Vector((x, y, rim[i] * (1 - k) + sum(rim) / N * k - .3)))
        if j: faces.append(((j - 1) * N + i, (j - 1) * N + (i + 1) % N, j * N + (i + 1) % N, j * N + i))
faces.append(tuple(range(len(verts) - N, len(verts))))
lid.append(make('Avesso_Tampa', verts, faces, inner, True, -1))
# Clasp teeth on the rim, evenly spaced.
def teeth(name, k, dz):
    line = [Vector((*ring(k, i, N), rim[i] + dz)) for i in range(N)]
    spans = [(line[(i + 1) % N] - line[i]).length for i in range(N)]
    pitch, rest, points, quads = sum(spans) / 132, 0., [], []
    for i, span in enumerate(spans):
        a, b = line[i], line[(i + 1) % N]
        along = (b - a).normalized()
        across = along.cross(Vector((0, 0, 1))).normalized()
        while rest < span:
            c, s = a + along * rest, len(points)
            if c.y < CY + B * .86:  # no teeth at the fold
                for h in (-.09, .09):
                    points += [c + along * (u * .17) + across * (v * .17) + Vector((0, 0, h)) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
                quads += [tuple(s + q for q in f) for f in [(0, 3, 2, 1), (4, 5, 6, 7)] + [(q, (q + 1) % 4, (q + 1) % 4 + 4, q + 4) for q in range(4)]]
            rest += pitch
        rest -= span
    return make(name, points, quads, metal)
shell.append(teeth('Dentes_Boca', .975, -.1))

# The fold sits on the pockets side: the lid opens outwards, away from the back.
HINGE = Vector((CX, CY + B, sum(rim[i] for i in range(N) if ring(1, i, N)[1] > CY + B * .97) / sum(ring(1, i, N)[1] > CY + B * .97 for i in range(N))))
MOUTH = Vector((CX, CY, sum(rim) / N))

def join(name, parts):
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    parts[0].name = parts[0].data.name = name
    return parts[0]
shell, lid = join('SM_Duffel_Open', shell), join('SM_Duffel_Lid', lid)
pivot = worn(HINGE)
for o in (shell, lid):
    for v in o.data.vertices: v.co = worn(v.co) - (pivot if o is lid else Vector())
    o.data.update()
lid.location = pivot
axis = (ROT.transposed() @ Vector((1, 0, 0))).normalized()
for label, p in (('DOBRA', pivot), ('BOCA', worn(MOUTH)), ('EIXO', axis), ('CIMA', ROT.transposed() @ Vector((0, 0, 1)))):
    print(label, [round(c * (100 if label in ('DOBRA', 'BOCA') else 1), 4) for c in p])
for o in (shell, lid):
    o.data.calc_loop_triangles()
    print(o.name, len(o.data.loop_triangles), [m.name for m in o.data.materials], [round(d * 100, 1) for d in o.dimensions])
    where = o.location.copy()
    o.location = (0, 0, 0)
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=str(out / f'{o.name}.fbx'), use_selection=True, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', use_tspace=False)
    o.location = where
bpy.ops.file.make_paths_relative()
bpy.ops.wm.save_as_mainfile(filepath=str(out / 'Duffel_Open.blend'), relative_remap=True)

if views:
    sun = bpy.data.objects.new('Sol', bpy.data.lights.new('Sol', 'SUN'))
    sun.data.energy = 4
    sun.rotation_euler = (.5, .3, 0)
    scene.collection.objects.link(sun)
    scene.world = scene.world or bpy.data.worlds.new('Mundo')
    scene.world.use_nodes = True
    scene.world.node_tree.nodes['Background'].inputs[0].default_value = (.8, .8, .8, 1)
    camera = bpy.data.objects.new('Camara', bpy.data.cameras.new('Camara'))
    camera.data.type, camera.data.ortho_scale = 'ORTHO', .62
    scene.collection.objects.link(camera)
    scene.camera = camera
    scene.render.engine = 'BLENDER_EEVEE_NEXT'
    scene.render.resolution_x = scene.render.resolution_y = 480
    scene.view_settings.exposure = 1.5
    up = ROT.transposed() @ Vector((0, 0, 1))
    for angle in (0, 60, 125):
        lid.rotation_mode = 'AXIS_ANGLE'
        lid.rotation_axis_angle = (-angle * pi / 180, *axis)
        for label, d in (('topo', up + Vector((0, .02, 0))), ('fora', up * .7 + Vector((0, 1, 0))), ('lado', Vector((1, .3, .3)))):
            d = d.normalized()
            camera.location = Vector((0, 0, .22)) + d * 2
            camera.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
            scene.render.filepath = str(views / f'{angle}-{label}.png')
            bpy.ops.render.render(write_still=True)
