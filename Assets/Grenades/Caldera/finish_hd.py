"""Preserve original meshes and UVs, then export palm-centred FBX and 2K PBR maps."""
import hashlib
import json
from pathlib import Path
import sys
import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
OUT = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
MODELS = {
    "Nevoa": ("smoke grenade", .162),
    "Sismo": ("he grenade", .101),
    "Lume": ("flashbang", .145),
    "Alga": ("gas grenade", .141),
}

for name, (source, height) in MODELS.items():
    source = HERE / f"{source} 3d model.glb"
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(source))
    obj, = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    world = obj.matrix_world.copy()
    obj.parent = None
    obj.matrix_world = world
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    stem = f"{name}_HD"
    obj.name = obj.data.name = stem
    coords = [v.co for v in obj.data.vertices]
    low = Vector(tuple(min(c[i] for c in coords) for i in range(3)))
    high = Vector(tuple(max(c[i] for c in coords) for i in range(3)))
    centre = (low + high) / 2
    # The existing third-person attachment offsets position this centre in the palm.
    scale = height / (high.z - low.z)
    for vertex in obj.data.vertices:
        vertex.co = (vertex.co - centre) * scale
    obj.data.update()
    obj.data.calc_loop_triangles()
    assert obj.data.uv_layers and len(obj.data.loop_triangles)
    bpy.context.scene.unit_settings.system = "METRIC"
    material, = [m for m in obj.data.materials if m]
    material.name = f"M_{stem}"
    graph = material.node_tree
    bsdf, = [n for n in graph.nodes if n.type == "BSDF_PRINCIPLED"]
    base_node = next(n for n in graph.nodes if n.type == "TEX_IMAGE" and n.image.colorspace_settings.name == "sRGB")
    normal_map, = [n for n in graph.nodes if n.type == "NORMAL_MAP"]
    rm_node = next(n for n in graph.nodes if n.type == "TEX_IMAGE" and n not in (base_node, normal_map.inputs["Color"].links[0].from_node))
    for label, node in (
        ("BaseColor", base_node), ("Normal", normal_map.inputs["Color"].links[0].from_node), ("RM", rm_node)
    ):
        image = node.image
        if tuple(image.size) != (2048, 2048):
            image.scale(2048, 2048)
        image.file_format = "PNG"
        image.filepath_raw = str(OUT / f"T_{stem}_{label}.png")
        image.save()
        if image.packed_file:
            image.unpack(method="REMOVE")
        image.pack()
    for channel, lo, hi in (("Roughness", .36, .86), ("Metallic", .02, .72)):
        link = bsdf.inputs[channel].links[0]
        source_socket = link.from_socket
        mapping = graph.nodes.new("ShaderNodeMapRange")
        mapping.label = f"{channel} finish"
        mapping.inputs["To Min"].default_value = lo
        mapping.inputs["To Max"].default_value = hi
        graph.links.new(source_socket, mapping.inputs["Value"])
        graph.links.new(mapping.outputs["Result"], bsdf.inputs[channel])
    for other in list(bpy.context.scene.objects):
        if other != obj:
            bpy.data.objects.remove(other, do_unlink=True)
    obj["SourceSHA256"] = hashlib.sha256(source.read_bytes()).hexdigest()
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE / "HD" / f"{name}.blend"))
    # FBX primitive collision is available in commandlets without editor subsystems.
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, 0))
    box = bpy.context.object
    box.name = f"UBX_{stem}_00"
    box.dimensions = (high - low) * scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(OUT / f"{stem}.fbx"), use_selection=True,
                             object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
                             apply_scale_options="FBX_SCALE_UNITS", add_leaf_bones=False,
                             mesh_smooth_type="FACE", use_triangles=True)
    print("CALDEIRA_HD", stem, len(obj.data.loop_triangles),
          [round(v * scale * 100, 2) for v in high - low], obj["SourceSHA256"], flush=True)
