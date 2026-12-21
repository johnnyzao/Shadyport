"""Export the syringe's fixed body and moving plunger in Blender 4.5.

Run blender -b --python Tools/Atelier/SyringeParts.py. Both FBXs are
written to output/syringe-gasp/pistao. Import them with SyringePartsImport.py.
Both pieces retain the assembled syringe's pivot, with +X towards the needle.
"""
from pathlib import Path

import bpy


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "Assets/Equipment/Syringe/build_models.py"
OUT = ROOT / "output/syringe-gasp/pistao"


def export_parts():
    # Evaluate the model's dimensions and create its parts, stopping before
    # the join and the export/render side effects of the original script.
    code = SOURCE.read_text(encoding="utf-8")
    geometry, separator, _ = code.partition("objects = list(bpy.context.collection.objects)")
    if not separator:
        raise RuntimeError("The syringe source no longer exposes separate components")
    model = {"__file__": str(SOURCE)}
    exec(compile(geometry, str(SOURCE), "exec"), model)
    vector, matrix, radians = (model[name] for name in ("V", "Matrix", "rad"))
    objects = list(bpy.context.collection.objects)
    z_limit = model["length"] - 2.28
    plunger = [
        obj for obj in objects
        if min(v.co.z for v in obj.data.vertices) >= z_limit - 1e-4
        or (obj.data.materials[0].name == "ink"
            and abs(max(v.co.z for v in obj.data.vertices) - 8.63) < 1e-4)
    ]
    if [obj.data.materials[0].name for obj in plunger] != ["ink", "steel", "gold"]:
        raise RuntimeError("Expected the rubber piston, steel stem and gold thumb pad")
    points = [v.co for obj in objects for v in obj.data.vertices]
    centre = vector([(min(p[i] for p in points) + max(p[i] for p in points)) * .5 for i in range(3)])
    lay = matrix.Rotation(radians(180), 4, "Z") @ matrix.Rotation(radians(90), 4, "Y") @ matrix.Rotation(radians(90), 4, "Z")
    transform = lay @ matrix.Scale(.01, 4) @ matrix.Translation(-centre)
    OUT.mkdir(parents=True, exist_ok=True)
    for name, group in (("SM_SyringeBarrel", [obj for obj in objects if obj not in plunger]),
                        ("SM_SyringePlunger", plunger)):
        bpy.ops.object.select_all(action="DESELECT")
        for obj in group:
            obj.select_set(True)
        bpy.context.view_layer.objects.active = group[0]
        bpy.ops.object.join()
        mesh = group[0].data
        group[0].name = name
        mesh.transform(transform)
        uv = mesh.uv_layers.new(name="Surface")
        for face in mesh.polygons:
            a, b = [(1, 2), (0, 2), (0, 1)][max(range(3), key=lambda j: abs(face.normal[j]))]
            for index in face.loop_indices:
                pos = mesh.vertices[mesh.loops[index].vertex_index].co
                uv.data[index].uv = pos[a] * 4, pos[b] * 4
        mesh.update()
        bpy.ops.export_scene.fbx(filepath=str(OUT / f"{name}.fbx"), use_selection=True,
                                 axis_forward="-Y", axis_up="Z", bake_anim=False,
                                 mesh_smooth_type="FACE", add_leaf_bones=False)
        print(name, tuple(round(d, 5) for d in group[0].dimensions))


if __name__ == "__main__":
    export_parts()
