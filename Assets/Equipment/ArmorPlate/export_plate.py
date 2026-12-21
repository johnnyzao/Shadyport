import json
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

HERE = Path(__file__).resolve().parent
OUT = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
OUT.mkdir(parents=True, exist_ok=True)
# Blender +Y becomes Unreal -Y in the FBX import used by the project; the other axes keep their sign.
TO_UE = Matrix.Diagonal((100, -100, 100, 1))
manifest = {"meshes": {}, "materials": {}, "textures": {}}


def load(glb):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.ops.import_scene.gltf(filepath=str(glb))
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    for obj in meshes:
        world = obj.matrix_world.copy()
        obj.parent = None
        obj.matrix_world = world
    bpy.ops.object.select_all(action="DESELECT")
    for obj in meshes:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return meshes


def bounds(objects):
    points = [obj.matrix_world @ v.co for obj in objects for v in obj.data.vertices]
    return (Vector([min(p[i] for p in points) for i in range(3)]),
            Vector([max(p[i] for p in points) for i in range(3)]))


def texture(image, key):
    """Write the packed PNG bytes untouched: colour, normal (OpenGL) and RM stay as authored."""
    assert image.packed_file, image.name
    target = OUT / f"{key}.png"
    target.write_bytes(image.packed_file.data)
    manifest["textures"][key] = dict(source=image.name, size=list(image.size))
    return key


def join(objects, name, matrix):
    copies = []
    for obj in objects:
        copy = obj.copy()
        copy.data = obj.data.copy()
        bpy.context.scene.collection.objects.link(copy)
        copies.append(copy)
    bpy.ops.object.select_all(action="DESELECT")
    for copy in copies:
        copy.select_set(True)
    bpy.context.view_layer.objects.active = copies[0]
    if len(copies) > 1:
        bpy.ops.object.join()
    merged = copies[0]
    merged.name = merged.data.name = name
    merged.data.transform(matrix)
    merged.matrix_world = Matrix.Identity(4)
    merged.data.update()
    return merged


def box(name, merged):
    low, high = bounds([merged])
    mesh = bpy.data.meshes.new(f"UBX_{name}_00")
    corners = [(x, y, z) for x in (low.x, high.x) for y in (low.y, high.y) for z in (low.z, high.z)]
    faces = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    mesh.from_pydata(corners, [], faces)
    obj = bpy.data.objects.new(f"UBX_{name}_00", mesh)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def export(name, objects, matrix, collision=False):
    merged = join(objects, name, matrix)
    merged.data.calc_loop_triangles()
    assert merged.data.uv_layers, name
    selection = [merged] + ([box(name, merged)] if collision else [])
    bpy.ops.object.select_all(action="DESELECT")
    for obj in selection:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = merged
    bpy.ops.export_scene.fbx(filepath=str(OUT / f"{name}.fbx"), use_selection=True, axis_forward="-Y", axis_up="Z",
                             bake_anim=False, mesh_smooth_type="FACE", add_leaf_bones=False, path_mode="STRIP",
                             use_tspace=True)
    points = [TO_UE @ v.co for v in merged.data.vertices]
    manifest["meshes"][name] = dict(
        triangles=len(merged.data.loop_triangles),
        materials=[m.name for m in merged.data.materials],
        bounds_cm=[[round(fn(p[i] for p in points), 3) for i in range(3)] for fn in (min, max)],
        collision=collision,
    )
    for obj in selection:
        bpy.data.objects.remove(obj, do_unlink=True)
objects=load(HERE/'ArmorPlate.glb')
for m in {o.active_material for o in objects}:
    name='M_ArmorPlate_'+m.name
    bs=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
    spec=dict(blend='opaque',base=list(bs.inputs[0].default_value[:3]),roughness=.78,metallic=0,opacity=1)
    for n in m.node_tree.nodes:
        if n.type=='TEX_IMAGE':
            role={'BSDF_PRINCIPLED':'BaseColor','NORMAL_MAP':'Normal','SEPARATE_COLOR':'RM'}[n.outputs[0].links[0].to_node.type]
            spec[role]=texture(n.image,'T_'+name[2:]+'_'+role)
    m.name=name
    manifest['materials'][name]=spec
export('SM_ArmorPlate',objects,Matrix.Identity(4),True)
(OUT/'manifest.json').write_text(json.dumps(manifest,indent=2))
