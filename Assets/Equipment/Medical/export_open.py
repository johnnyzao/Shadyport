"""Exports the open medical kit from study shadyport-placa-kit-01 to FBX, ready for import_open.py.

blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/Medical/export_open.py -- output/kit-aberto

Hollow box with PROVISIONAL interior, lid, two clasps and the compress of the Ombro gesture (ShoulderKit.bin). Each part comes out at its
pivot. GLB (x, y, z) becomes (x, z, y) in Unreal, the same swap as Tools/Atelier/BakeGestures.cjs.
"""
import json
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[3]
STUDY = ROOT / ".runtime/previews/shadyport-placa-kit-01"
OUT = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
OUT.mkdir(parents=True, exist_ok=True)
POSTO, PILLS, SERINGA = (f"/Game/Shadyport/Equipment/{n}/" for n in ("MedicKit", "Pills", "Syringe"))
# Finishes already approved in the game; the rest are constants read from the study.
KNOWN = {"kit": POSTO + "M_MedicKit_HD", "pills": PILLS + "M_Pills_HD", "Inox": SERINGA + "M_Syringe_Inox",
         "Champagne": SERINGA + "M_Syringe_Champagne", "Scale": SERINGA + "M_Syringe_Scale",
         "Nitrile": SERINGA + "M_Syringe_Nitrile", "Patina": SERINGA + "M_Syringe_Patina",
         "Patina.001": SERINGA + "M_Syringe_PatinaB", "Cotton": POSTO + "M_MedicKit_Cotton", "Rubber": POSTO + "M_MedicKit_Rubber",
         "Seal": POSTO + "M_MedicKit_Seal", "Pull": POSTO + "M_MedicKit_Pull", "Rescue": POSTO + "M_MedicKit_Rescue"}
# The stored syringe's glass is translucent and does not fit Nanite: the opaque serum stays.
DROP = {"Glass", "Air"}
AMBER = (.42, .15, .02)  # in the study the colour comes from a translucent texture
manifest = {"meshes": {}, "materials": {}}


def load(name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(STUDY / f"{name}.glb"))
    return {o.name: o for o in bpy.context.scene.objects}


def finish(material):
    name = material.name.split(" ")[0]
    if name in KNOWN:
        slot = KNOWN[name].rsplit("/", 1)[1]
        manifest["materials"][slot] = dict(path=KNOWN[name])
        return slot
    bsdf = next(n for n in material.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    base = AMBER if name == "Amber" else bsdf.inputs["Base Color"].default_value[:3]
    slot = "M_Kit_" + name.replace(".", "_")
    manifest["materials"][slot] = dict(path=POSTO + slot, base=[round(x, 4) for x in base],
                                       roughness=round(bsdf.inputs["Roughness"].default_value, 4),
                                       metallic=round(bsdf.inputs["Metallic"].default_value, 4))
    return slot


def export(name, objects, matrix):
    pieces = []
    for obj in objects:
        piece = bpy.data.objects.new(name, obj.data.copy())
        bpy.context.scene.collection.objects.link(piece)
        piece.data.transform(matrix @ obj.matrix_world)
        pieces.append(piece)
    bpy.ops.object.select_all(action="DESELECT")
    for piece in pieces:
        piece.select_set(True)
    merged = bpy.context.view_layer.objects.active = pieces[0]
    if len(pieces) > 1:
        bpy.ops.object.join()
    mesh = merged.data
    gone = {i for i, s in enumerate(merged.material_slots) if s.material.name in DROP}
    if gone:
        import bmesh
        work = bmesh.new()
        work.from_mesh(mesh)
        bmesh.ops.delete(work, geom=[f for f in work.faces if f.material_index in gone], context="FACES")
        work.to_mesh(mesh)
        work.free()
        bpy.context.view_layer.objects.active = merged
        for index in sorted(gone, reverse=True):
            merged.active_material_index = index
            bpy.ops.object.material_slot_remove()
    if not mesh.uv_layers:
        mesh.uv_layers.new()
    slots = []
    for slot in merged.material_slots:
        target = finish(slot.material)
        copy = bpy.data.materials.get(target) or slot.material.copy()
        copy.name = target
        slot.material = copy
        slots.append(target)
    merged.name = mesh.name = name
    bpy.ops.object.select_all(action="DESELECT")
    merged.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(OUT / f"{name}.fbx"), use_selection=True, axis_forward="-Y", axis_up="Z",
                             bake_anim=False, mesh_smooth_type="FACE", add_leaf_bones=False, path_mode="STRIP", use_tspace=True)
    points = [Vector((v.co.x, -v.co.y, v.co.z)) * 100 for v in mesh.vertices]
    mesh.calc_loop_triangles()
    manifest["meshes"][name] = dict(materials=slots, triangles=len(mesh.loop_triangles),
                                    bounds_cm=[[round(f(p[i] for p in points), 3) for i in range(3)] for f in (min, max)])
    bpy.data.objects.remove(merged, do_unlink=True)


scene = load("kit")
for source, name in (("Case", "SM_OpenKit_Case"), ("Lid", "SM_OpenKit_Lid"),
                     ("LatchL", "SM_OpenKit_LatchL"), ("LatchR", "SM_OpenKit_LatchR")):
    export(name, [scene[source]], scene[source].matrix_world.inverted())

scene = load("compressa")
compress, wrapper = scene["Compress"], set(scene["Wrapper"].children_recursive)
parts = [o for o in compress.children_recursive if o.type == "MESH" and o not in wrapper]
half = Matrix.Diagonal((1, 1, .5, 1)) @ compress.matrix_world.inverted()
points = [half @ o.matrix_world @ v.co for o in parts for v in o.data.vertices]
centre = Vector([(min(p[i] for p in points) + max(p[i] for p in points)) / 2 for i in range(3)])
export("SM_OpenKit_Pad", parts, Matrix.Translation(-centre) @ half)
(OUT / "manifest.json").write_text(json.dumps(manifest, indent=1, ensure_ascii=False), encoding="utf-8")
print("KIT_ABERTO_EXPORT PASS", json.dumps(manifest, ensure_ascii=False))
