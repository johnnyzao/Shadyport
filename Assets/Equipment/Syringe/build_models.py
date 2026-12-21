"""Blender 4.5 / legendary Syringe. Dimensions in centimetres, as in ../build_models.py.

blender -b -P build_models.py            exports SM_Syringe.fbx, paleta.json and the icon ../../Interface/Inventory/T_Field_20.png
Optional variables: SERINGA_ICON (PNG destination), SERINGA_FBX=0 (icon only).
"""
from pathlib import Path
import json, os
from math import sin, cos, pi, radians as rad
import bpy, bmesh
from mathutils import Matrix, Euler, Vector as V

bpy.ops.wm.read_factory_settings(use_empty=True)
root = Path(__file__).resolve().parent
# Equipment palette; the legendary gold, the amber of the liquid and the glass are specific to the Syringe.
colors = dict(ink='212F36', steel='899795', silver='C1C3B3', gold='DCA03A', brass='99653E',
              amber='F7921E', honey='FFD77A', glass='EEF5F4')


def linear(k):
    return [((int(colors[k][i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)]


mats = {}
for k in colors:
    m = bpy.data.materials.new(k)
    m.use_nodes = True
    m.diffuse_color = (*linear(k), 1)
    bs = m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value = m.diffuse_color
    bs.inputs['Roughness'].default_value = .82
    mats[k] = m


def make(c, verts, faces, bevel=0):
    me = bpy.data.meshes.new(c)
    me.from_pydata(verts, [], faces)
    bm = bmesh.new(); bm.from_mesh(me); bm.normal_update()
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    if bevel:
        rims = [e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > rad(50)]
        bmesh.ops.bevel(bm, geom=rims, offset=bevel, profile=.5, segments=2, affect='EDGES', clamp_overlap=True)
    for f in bm.faces: f.smooth = False
    bm.to_mesh(me); bm.free()
    me.materials.append(mats[c])
    ob = bpy.data.objects.new(c, me)
    bpy.context.collection.objects.link(ob)
    return ob


def lathe(c, profile, n=16, bevel=0, ry=None):
    """Solid of revolution around Z. profile=[(radius, z), ...] from bottom to top."""
    rings = [[(r * cos(i * 2 * pi / n), (r if ry is None else r * ry) * sin(i * 2 * pi / n), z) for i in range(n)]
             for r, z in profile]
    verts = sum(rings, [])
    faces = []
    for j in range(len(rings) - 1):
        for i in range(n):
            a = j * n + i; b = j * n + (i + 1) % n
            faces.append((a, b, b + n, a + n))
    if profile[0][0] > 0: faces.append(tuple(range(n))[::-1])
    if profile[-1][0] > 0: faces.append(tuple(range((len(rings) - 1) * n, len(rings) * n)))
    return make(c, verts, faces, bevel)


def cyl(c, r, z0, z1, n=16, bevel=.06, ry=None):
    return lathe(c, [(r, z0), (r, z1)], n, bevel, ry)


# Needle down (-Z), thumb on top.
z = 0.
lathe('silver', [(0, z), (.13, z + .35), (.13, z + 3.0)], n=8)                    # agulha
z += 3.0
lathe('steel', [(.38, z), (.62, z + .8)], bevel=.04)                               # barrel
z += .8
cyl('gold', .98, z, z + .38)                                                       # anel inferior
z += .38
cyl('amber', .86, z, z + 4.1)                                                      # liquid
lathe('honey', [(.87, z + 3.85), (.87, z + 4.1)], bevel=0)                         # menisco claro
cyl('ink', .875, z + 4.1, z + 4.45, bevel=.03)                                     # rubber plunger
cyl('glass', .86, z + 4.45, z + 6.4)                                               # vidro vazio
for k in range(4):                                                                 # graduations
    zz = z + .9 + k * 1.25
    lathe('ink', [(.885, zz), (.885, zz + .1)], n=16)
z += 6.4
cyl('gold', .98, z, z + .38)                                                       # anel superior
z += .38
cyl('gold', 1.95, z, z + .32, ry=.48)                                              # asas
z += .32
cyl('steel', .3, z, z + 1.9, n=8, bevel=.03)                                       # haste
z += 1.9
cyl('gold', 1.08, z, z + .38)                                                      # polegar
z += .38
length = z

objects = list(bpy.context.collection.objects)
for ob in objects: ob.select_set(True)
bpy.context.view_layer.objects.active = objects[0]
bpy.ops.object.join()
syringe = bpy.context.object
syringe.name = 'SM_Syringe'
mesh = syringe.data
centre = sum((V(c) for c in syringe.bound_box), V()) / 8
# Lying down like the weapons and the rest of the equipment: length on X with the needle at +X, like the barrel of the weapons,
# asas na horizontal (Y).
lay = Matrix.Rotation(rad(180), 4, 'Z') @ Matrix.Rotation(rad(90), 4, 'Y') @ Matrix.Rotation(rad(90), 4, 'Z')
mesh.transform(lay @ Matrix.Scale(.01, 4) @ Matrix.Translation(-centre))
uv = mesh.uv_layers.new(name='Surface')
for f in mesh.polygons:
    a, b = [(1, 2), (0, 2), (0, 1)][max(range(3), key=lambda j: abs(f.normal[j]))]
    for j in f.loop_indices:
        p = mesh.vertices[mesh.loops[j].vertex_index].co
        uv.data[j].uv = p[a] * 4, p[b] * 4
mesh.update()

if os.getenv('SERINGA_FBX', '1') != '0':
    (root / 'paleta.json').write_text(json.dumps({k: linear(k) for k in colors}))
    bpy.ops.object.select_all(action='DESELECT'); syringe.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(root / 'SM_Syringe.fbx'), use_selection=True, axis_forward='-Y', axis_up='Z',
                             bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False)
    print('SERINGA_OK', tuple(round(d, 4) for d in syringe.dimensions))

# Icon in the framing of the weapon photographs: lying down, needle on the left, three-quarter view.
syringe.matrix_world = Matrix.Rotation(rad(90), 4, 'Y') @ Matrix.Rotation(rad(-18), 4, 'X') @ lay.inverted()
scene = bpy.context.scene
# Matte clay: bright ambient light and a sun from above and the front, as in the weapon photographs.
scene.render.engine = 'BLENDER_EEVEE_NEXT'
scene.eevee.taa_render_samples = 32
world = bpy.data.worlds.new('Estudio')
scene.world = world
world.use_nodes = True
world.node_tree.nodes['Background'].inputs['Color'].default_value = (1, 1, 1, 1)
world.node_tree.nodes['Background'].inputs['Strength'].default_value = float(os.getenv('SERINGA_AMBIENT', '.42'))
sun = bpy.data.objects.new('Sol', bpy.data.lights.new('Sol', 'SUN'))
sun.data.energy = float(os.getenv('SERINGA_SUN', '3.2'))
sun.data.angle = rad(20)
sun.rotation_euler = Euler((rad(38), rad(-22), rad(18)), 'XYZ')
scene.collection.objects.link(sun)
scene.render.film_transparent = True
scene.render.resolution_x, scene.render.resolution_y = 864, 864
scene.view_settings.view_transform = 'Standard'
cam = bpy.data.objects.new('Camera', bpy.data.cameras.new('Camera'))
scene.collection.objects.link(cam)
cam.data.type = 'ORTHO'
cam.data.ortho_scale = length * .01 * float(os.getenv('SERINGA_FRAME', '.97'))
cam.rotation_euler = Euler((rad(90 - 14), 0, rad(28)), 'XYZ')
cam.location = cam.rotation_euler.to_matrix() @ V((0, 0, 1))
scene.camera = cam
# Centres the silhouette in the cell: the three-quarter view shifts it up and to the right.
cam.data.shift_x, cam.data.shift_y = .024, .033
# Tilts the framing so the syringe fills the square cell.
cam.rotation_euler.rotate_axis('Z', rad(-38))
scene.render.filepath = os.getenv('SERINGA_ICON', str(root.parents[1] / 'Interface/Inventory/T_Field_20.png'))
bpy.ops.render.render(write_still=True)
print('SERINGA_ICON', scene.render.filepath)
