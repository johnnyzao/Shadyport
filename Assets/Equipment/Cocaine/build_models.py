"""Blender 4.5 / Cocaine · 4 × 5 cm zip bag, approved proposal «Do bolso» ("From the pocket") (17/12/2026).

blender -b -P build_models.py
  exports SM_Cocaine.fbx, SM_Cocaine.glb, paleta.json and the inventory icon.
Optional variables: COCAINE_ICON (PNG destination; by default ../../Interface/Inventory/T_Field_18.png), COCAINE_FBX=0 (icon only).
The five proposals of the study are in output/coca-item-1217/preview/modelar.py.

Dimensions in centimetres, converted to metres on export. The bag stands upright as in the animation study
(aderecos.js): width on X, height on Z (clasp on top), thickness on Y, origin at the
centre of the 4 × 5 cm box. In glTF (Y up) the clasp is at +Y, like the g.bag group.
"""
from pathlib import Path
from math import sin, cos, pi, radians as rad, hypot
import bpy, bmesh
from mathutils import Matrix, Euler, Vector as V

bpy.ops.wm.read_factory_settings(use_empty=True)
root = Path(__file__).resolve().parent
import json, os

W, H = 4.0, 5.0                     # saco
ZIP0, ZIP1 = H / 2 - .78, H / 2 - .38  # faixa do fecho (a 4 mm do topo)
colors = dict(
    film='CFD9DB', warm='DDD6C6', powder='F7F7F2',
    coral='D8524A', cobalt='285990', lagoon='397F88', ink='212F36', wine='713632',
    paper='FBF0D8', sand='C6AB82', mark='DB6346')


def linear(k):
    return [((int(colors[k][i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)]


mats = {}
for k in colors:
    m = bpy.data.materials.new(k)  # the importer uses the slot name as the palette key
    m.use_nodes = True
    m.diffuse_color = (*linear(k), 1)
    bs = m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value = m.diffuse_color
    bs.inputs['Roughness'].default_value = .82          # barro mate
    bs.inputs['Specular IOR Level'].default_value = .22
    mats[k] = m


def sm(a, b, x):
    t = min(1, max(0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def edge(x, z):
    """0 at the bag's seal, 1 at 5 mm inwards."""
    d = min(W / 2 - abs(x), H / 2 - abs(z))
    return sm(.08, .55, d)


def powder_flat(x, z):
    # Powder resting at the bottom, rising to ~55% of the height with a slightly wavy surface.
    top = -H / 2 + 2.75 + .18 * sin(x * 1.7 + .6) + .08 * sin(x * 4.1)
    return sm(-.05, .7, top - z) * (.92 + .08 * cos(x * 1.1))


def powder_corner(x, z):
    # Powder gathered in the lower left corner, as if tapping the bag before opening it.
    d = hypot((x + W / 2 - .55) * 1.0, (z + H / 2 - .55) * .85)
    return sm(-.2, 1.0, 2.55 - d)


PROPOSTAS = [
    dict(id='dobra', film='film', zip='cobalt', powder=powder_flat, full=.29, pocket=1),
]


def thickness(p, x, z):
    e = edge(x, z)
    film = .05
    pw = p['powder'](x, z) * p['full']
    ridge = .15 * sm(ZIP0 - .06, ZIP0 + .05, z) * (1 - sm(ZIP1 - .05, ZIP1 + .06, z))
    lip = .03 if z > ZIP1 else 0
    wob = 1 + .07 * sin(x * 2.3 + z * 1.6) * sin(z * 3.1)
    return e * (max(film, pw) * wob + ridge + lip) + .004


def region(p, x, z):
    if ZIP0 <= z <= ZIP1 and abs(x) < W / 2 - .02:
        return p['zip']
    return p['film']


def flat_top(x):
    return -H / 2 + 2.75 + .18 * sin(x * 1.7 + .6) + .08 * sin(x * 4.1)


def powder_layer(p, side):
    """The powder seen through the film: a layer stuck to the face, with the exact outline of the pile."""
    NU, NV = 18, 8
    verts, faces = [], []
    for j in range(NV + 1):
        for i in range(NU + 1):
            s, t = i / NU, j / NV
            if p['powder'] is powder_corner:
                a = s * pi / 2
                r = t * (2.05 + .12 * sin(a * 5 + .4))
                x, z = -W / 2 + .28 + r * cos(a), -H / 2 + .28 + r * sin(a) / .85
            else:
                x = -W / 2 + .3 + s * (W - .6) * (1 - .04 * t)
                x += (W - .6) * .02 * t
                z = -H / 2 + .3 + t * (flat_top(x) - .22 - (-H / 2 + .3))
            y = thickness(p, x, z) * (1 if side > 0 else .85) + .018
            verts.append([x, side * y, z])
    for j in range(NV):
        for i in range(NU):
            a = j * (NU + 1) + i
            q = [a, a + 1, a + NU + 2, a + NU + 1]
            faces.append(q if side > 0 else q[::-1])
    return mesh('Po', verts, faces, ['powder'] * len(faces))


def bag(p):
    NX, NZ = 20, 24
    xs = [-W / 2 + W * i / NX for i in range(NX + 1)]
    # The clasp strip follows grid lines, so the colour edges stay straight.
    zs = [-H / 2 + H * j / NZ for j in range(NZ + 1)]
    zs = sorted([z for z in zs if min(abs(z - ZIP0), abs(z - ZIP1)) > .07] + [ZIP0, ZIP1])
    NZ = len(zs) - 1
    verts, idx = [], {}
    for side in (1, -1):
        for j, z in enumerate(zs):
            for i, x in enumerate(xs):
                border = i in (0, NX) or j in (0, NZ)
                if border and side == -1:
                    idx[(side, i, j)] = idx[(1, i, j)]
                    continue
                y = 0 if border else side * thickness(p, x, z) * (1 if side > 0 else .85)
                idx[(side, i, j)] = len(verts)
                verts.append([x, y, z])
    faces, fmat = [], []
    for side in (1, -1):
        for j in range(NZ):
            for i in range(NX):
                q = [idx[(side, i, j)], idx[(side, i + 1, j)], idx[(side, i + 1, j + 1)], idx[(side, i, j + 1)]]
                faces.append(q if side < 0 else q[::-1])
                fmat.append(region(p, (xs[i] + xs[i + 1]) / 2, (zs[j] + zs[j + 1]) / 2))
    return verts, faces, fmat


def pocket(verts, k):
    """Bag that has been in a pocket: arched across the width and creased horizontally at half height."""
    z0, ang = .55, rad(16 * k)
    for v in verts:
        v[1] += .22 * k * (1 - (v[0] / (W / 2)) ** 2) - .11 * k
        if v[2] > z0:
            dz, dy = v[2] - z0, v[1]
            v[2] = z0 + dz * cos(ang) - dy * sin(ang)
            v[1] = dy * cos(ang) + dz * sin(ang)


def surface(p, x, z):
    return thickness(p, x, z)


def patch(name, p, cx, cz, w, h, ang, color, lift, segs=(8, 5), shape='rect'):
    """Sticker on the front face, following the bag's curvature."""
    ca, sa = cos(rad(ang)), sin(rad(ang))
    nu, nv = segs
    verts, faces = [], []
    for j in range(nv + 1):
        for i in range(nu + 1):
            u, v = (i / nu - .5) * w, (j / nv - .5) * h
            if shape == 'diamond':
                u, v = (u - v) * .7071, (u + v) * .7071
            x, z = cx + u * ca - v * sa, cz + u * sa + v * ca
            x = max(-W / 2 + .1, min(W / 2 - .1, x))
            z = max(-H / 2 + .1, min(H / 2 - .1, z))
            verts.append([x, surface(p, x, z) + lift, z])
    for j in range(nv):
        for i in range(nu):
            a = j * (nu + 1) + i
            faces.append([a, a + nu + 1, a + nu + 2, a + 1])
    # Paper thickness: the back face sits slightly below.
    base = len(verts)
    verts += [[x, y - lift * .6, z] for x, y, z in verts]
    faces += [[base + i for i in f[::-1]] for f in faces]
    rim = [(j * (nu + 1) + i) for i in range(nu + 1) for j in (0,)]
    return mesh(name, verts, faces, [color] * len(faces))


def mesh(name, verts, faces, fmat):
    me = bpy.data.meshes.new(name)
    me.from_pydata([[a * .01 for a in v] for v in verts], [], faces)
    names = sorted(set(fmat), key=fmat.index)
    for k in names:
        me.materials.append(mats[k])
    for f, k in zip(me.polygons, fmat):
        f.material_index = names.index(k)
        f.use_smooth = False
    bm = bmesh.new(); bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new(name, me)
    return ob


scene = bpy.context.scene
objs = {}
for k, p in enumerate(PROPOSTAS):
    col = bpy.data.collections.new('Cocaine_' + p['id'])
    scene.collection.children.link(col)
    v, f, m = bag(p)
    body = mesh('SM_Cocaine_' + p['id'], v, f, m)
    col.objects.link(body)
    parts = [body, powder_layer(p, 1), powder_layer(p, -1)]
    if p.get('label'):
        parts.append(patch('Etiqueta', p, .05, -.85, 2.5, 1.45, -4, 'paper', .03))
        parts.append(patch('Losango', p, -.62, -.85, .62, .62, -4, 'mark', .06, (4, 4), 'diamond'))
        for n, dz in enumerate((-.62, -1.05)):
            parts.append(patch('Linha%d' % n, p, .4, dz - .02 * n, 1.05, .12, -4, 'ink', .055, (6, 1)))
    if p.get('tape'):
        parts.append(patch('Fita', p, 0, -.55, 4.6, 1.05, 24, 'sand', .035, (16, 4)))
        parts.append(patch('Caneta', p, -.25, -.68, 1.1, .16, 24, 'ink', .06, (6, 1)))
        parts.append(patch('Caneta2', p, .62, -.33, .34, .16, 24, 'ink', .06, (2, 1)))
    for o in parts[1:]:
        col.objects.link(o)
    # Joins everything into one mesh per proposal, to import a single Static Mesh into Unreal.
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts:
        o.select_set(True)
    bpy.context.view_layer.objects.active = body
    bpy.ops.object.join()
    body = bpy.context.object
    body.name = 'SM_Cocaine_' + p['id']
    if p.get('pocket'):
        vs = [[c * 100 for c in v.co] for v in body.data.vertices]
        pocket(vs, p['pocket'])
        for v, c in zip(body.data.vertices, vs):
            v.co = [a * .01 for a in c]
    uv = body.data.uv_layers.new(name='Surface')
    for poly in body.data.polygons:
        for li in poly.loop_indices:
            co = body.data.vertices[body.data.loops[li].vertex_index].co
            uv.data[li].uv = (co.x * 20 + .5, co.z * 20 + .5)
    objs[p['id']] = body
    print('COCA', p['id'], tuple(round(d * 100, 2) for d in body.dimensions), len(body.data.polygons))

body = objs['dobra']
body.name = 'SM_Cocaine'
# The mesh stays as in the animation study (upright, clasp on top): the hand grip matches g.bag.
used = sorted({body.data.materials[f.material_index].name for f in body.data.polygons})
if os.getenv('COCAINE_FBX', '1') != '0':
    (root / 'paleta.json').write_text(json.dumps({k: linear(k) for k in used}))
    bpy.ops.object.select_all(action='DESELECT'); body.select_set(True)
    bpy.context.view_layer.objects.active = body
    bpy.ops.export_scene.fbx(filepath=str(root / 'SM_Cocaine.fbx'), use_selection=True, axis_forward='-Y', axis_up='Z',
                             bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False)
    bpy.ops.export_scene.gltf(filepath=str(root / 'SM_Cocaine.glb'), use_selection=True, export_format='GLB',
                              export_yup=True, export_apply=True)
    print('COCAINE_OK', tuple(round(d * 100, 2) for d in body.dimensions), used)

# Photographs for the inventory, in the framing of the weapons and the Syringe: lying down, three-quarter,
# fundo transparente, barro mate.
scene.render.engine = 'BLENDER_EEVEE_NEXT'
scene.eevee.taa_render_samples = 32
world = bpy.data.worlds.new('Estudio'); scene.world = world; world.use_nodes = True
world.node_tree.nodes['Background'].inputs['Color'].default_value = (1, 1, 1, 1)
world.node_tree.nodes['Background'].inputs['Strength'].default_value = .5
sun = bpy.data.objects.new('Sol', bpy.data.lights.new('Sol', 'SUN'))
sun.data.energy = 3.2; sun.data.angle = rad(20)
sun.rotation_euler = Euler((rad(50), 0, rad(180 + 28)), 'XYZ')
scene.collection.objects.link(sun)
scene.render.film_transparent = True
scene.render.resolution_x = scene.render.resolution_y = 864
scene.view_settings.view_transform = 'Standard'
cam = bpy.data.objects.new('Camera', bpy.data.cameras.new('Camera'))
scene.collection.objects.link(cam); scene.camera = cam
cam.data.type = 'ORTHO'
cam.data.ortho_scale = .062
cam.rotation_euler = Euler((rad(90 - 16), 0, rad(180)), 'XYZ')
cam.location = cam.rotation_euler.to_matrix() @ V((0, 0, 1))
for pid, ob in objs.items():
    for o in objs.values():
        o.hide_render = o is not ob
    ob.location = (0, 0, 0)
    # Upright and three-quarter, with the clasp on top: the cell is square and the bag reads better this way.
    ob.rotation_euler = Euler((rad(-8), rad(-9), rad(-30)), 'XYZ')
    scene.render.filepath = os.getenv('COCAINE_ICON', str(root.parents[1] / 'Interface/Inventory/T_Field_18.png'))
    bpy.ops.render.render(write_still=True)
print('COCAINE_ICON', scene.render.filepath)
