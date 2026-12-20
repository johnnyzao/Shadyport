"""Generate the case with Blender 4.5 in metres.

Run blender --background --python-exit-code 1 --python Tools/mare.py.
"""
from pathlib import Path
import sys

import bpy

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from baia import COLORS


OUT = Path(__file__).resolve().parents[1] / "Assets/Veiculos/Modelos/Mare"
bpy.ops.wm.read_factory_settings(use_empty=True)
palette = {}
for name, color in (COLORS | {"Clay": COLORS["mint"]}).items():
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = tuple((channel / 255)**2.2 for channel in bytes.fromhex(color)) + (1.0,)
    palette[name] = mat


def activate(obj):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def finish_piece(obj, color, label):
    obj.name = label
    obj.data.materials.append(palette[color])
    for face in obj.data.polygons:
        face.use_smooth = True
    return obj


def box(label, color, center, size, radius, rotation=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=center)
    obj = bpy.context.object
    obj.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.rotation_euler = rotation
    bevel = obj.modifiers.new("Rounded edges", "BEVEL")
    bevel.width = radius
    bevel.segments = 4
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    finish_piece(obj, color, label)
    normals = obj.modifiers.new("Face normals", "WEIGHTED_NORMAL")
    bpy.ops.object.modifier_apply(modifier=normals.name)
    return obj


def curve(label, color, points, radius):
    data = bpy.data.curves.new(label, "CURVE")
    data.dimensions = "3D"
    data.resolution_u = 5
    data.bevel_depth = radius
    data.bevel_resolution = 2
    data.use_fill_caps = True
    spline = data.splines.new("BEZIER")
    spline.bezier_points.add(len(points) - 1)
    for point, position in zip(spline.bezier_points, points):
        point.co = position
        point.handle_left_type = point.handle_right_type = "AUTO"
    obj = bpy.data.objects.new(label, data)
    bpy.context.collection.objects.link(obj)
    activate(obj)
    bpy.ops.object.convert(target="MESH")
    return finish_piece(bpy.context.object, color, label)


def export(name):
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = bpy.context.selected_objects[0]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = name
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.export_scene.fbx(filepath=str(OUT / (name+".fbx")), use_selection=True,
                             add_leaf_bones=False, bake_anim=False, mesh_smooth_type="FACE",
                             axis_forward="-Y", axis_up="Z")
    print(name, tuple(round(d, 3) for d in obj.dimensions), len(obj.data.polygons),
          [slot.name for slot in obj.material_slots])
    bpy.ops.object.delete()


def bag():
    # 32 × 68 × 46 cm case, centred on the bag's gameplay origin. Details stay close to the shell.
    box("Case shell", "bag", (0,0,.005), (.31,.68,.45), .067)
    box("Closure seam", "ochre", (.012,0,.005), (.015,.678,.447), .007)
    for side in (-1, 1):
        for z in (-.123,-.034,.055,.144):
            box("Moulded ribs", "bag", (side*.151,0,z), (.019,.501,.023), .009)
        for y in (-.225,.225):
            box("Case feet", "rubber", (side*.079,y,-.217), (.076,.092,.032), .013)
    for y in (-.176,.176):
        box("Latches", "slate", (.019,y,.224), (.062,.054,.024), .009)
    curve("Carry handle", "rubber", [(0,-.137,.227),(0,-.121,.279),(0,-.065,.283),
                                    (0,.065,.283),(0,.121,.279),(0,.137,.227)], .017)
    export("SM_MareBag")


OUT.mkdir(parents=True, exist_ok=True)
bag()
