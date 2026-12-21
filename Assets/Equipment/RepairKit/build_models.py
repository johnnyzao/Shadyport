"""Blender 4.5 / RepairKit: the screwdriver of the car repair kit. Dimensions in centimetres.

blender -b -P build_models.py            exports SM_RepairKit.fbx and paleta.json next to this file.
Imported with SHADYPORT_EQUIPAMENTO=RepairKit and Tools/import_equipment.py.

The 24 cm and the handle section are those of RepairToolProxy in Anim_RepairCar_ClayGraph.usda (and of the steel cube
the RepairKit used to carry). It stands upright on Z, centred like that cube: with the ShadyportConsume grip (Place 2,0,10)
the hand closes at the bottom of the handle and the shaft rises above the fist.
"""
from pathlib import Path
import json, os
from math import sin, cos, pi, radians as rad
import bpy, bmesh
from mathutils import Matrix, Vector as V

bpy.ops.wm.read_factory_settings(use_empty=True)
root = Path(__file__).resolve().parent
# Handle in the Alert Orange of the Sal & Cobalto palette, to read in the hand at any distance; rubber in ink
# and the metal in the equipment steels.
colors = dict(coral='FF6B3D', ink='212F36', steel='899795', silver='C1C3B3')


def linear(k):
    return [((int(colors[k][i:i + 2], 16) / 255 + .055) / 1.055) ** 2.4 for i in (0, 2, 4)]


mats = {}
for k in colors:
    m = bpy.data.materials.new(k)
    m.use_nodes = True
    m.diffuse_color = (*linear(k), 1)
    m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = m.diffuse_color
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


def lathe(c, profile, n=12, bevel=0, lobes=0, depth=0.):
    """Solid of revolution around Z. profile=[(radius, z), ...] from bottom to top.
    lobes>0 carves flutes into the radius (the faceted handle of screwdrivers)."""
    def radius(r, i):
        return r * (1 - depth * (.5 + .5 * cos(lobes * i * 2 * pi / n))) if lobes else r
    rings = [[(radius(r, i) * cos(i * 2 * pi / n), radius(r, i) * sin(i * 2 * pi / n), z) for i in range(n)]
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


# Cabo: 11 cm, 3,2 cm no bojo, seis caneluras de borracha e as pontas arredondadas.
lathe('coral', [(0, 0), (1.15, .15), (1.5, .7), (1.6, 3.0), (1.55, 7.5), (1.3, 10.2), (.95, 11.0), (0, 11.0)],
      n=18, lobes=6, depth=.12)
for z0 in (2.2, 4.4, 6.6):
    lathe('ink', [(1.63, z0), (1.63, z0 + 1.1)], n=18, lobes=6, depth=.12)
# Steel ferrule, 12 cm shaft and the flat tip.
lathe('steel', [(.62, 10.9), (.62, 11.9), (.38, 12.4)], n=12, bevel=.03)
lathe('silver', [(.3, 12.3), (.3, 22.6)], n=8)
tip = make('silver', [(-.3, -.22, 22.5), (.3, -.22, 22.5), (.3, .22, 22.5), (-.3, .22, 22.5),
                      (-.38, -.05, 24.0), (.38, -.05, 24.0), (.38, .05, 24.0), (-.38, .05, 24.0)],
           [(0, 1, 2, 3), (4, 7, 6, 5), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)])

objects = list(bpy.context.collection.objects)
for ob in objects: ob.select_set(True)
bpy.context.view_layer.objects.active = objects[0]
bpy.ops.object.join()
tool = bpy.context.object
tool.name = 'SM_RepairKit'
mesh = tool.data
centre = sum((V(c) for c in tool.bound_box), V()) / 8
# Centred on the 24 cm, upright on Z, in metres like the rest of the imported equipment.
mesh.transform(Matrix.Scale(.01, 4) @ Matrix.Translation(-centre))
uv = mesh.uv_layers.new(name='Surface')
for f in mesh.polygons:
    a, b = [(1, 2), (0, 2), (0, 1)][max(range(3), key=lambda j: abs(f.normal[j]))]
    for j in f.loop_indices:
        p = mesh.vertices[mesh.loops[j].vertex_index].co
        uv.data[j].uv = p[a] * 4, p[b] * 4
mesh.update()

(root / 'paleta.json').write_text(json.dumps({k: linear(k) for k in colors}))
bpy.ops.object.select_all(action='DESELECT'); tool.select_set(True)
bpy.ops.export_scene.fbx(filepath=str(root / 'SM_RepairKit.fbx'), use_selection=True, axis_forward='-Y', axis_up='Z',
                         bake_anim=False, mesh_smooth_type='FACE', add_leaf_bones=False)
print('ESTIVA_OK', tuple(round(d, 4) for d in tool.dimensions), len(mesh.polygons))
