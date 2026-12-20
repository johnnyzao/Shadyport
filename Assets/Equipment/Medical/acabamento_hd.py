"""Prepare the approved medical PBR studies for Unreal 5.9 without changing their geometry or UVs.

blender -b --factory-startup --python-exit-code 1 -P Assets/Equipment/Medical/acabamento_hd.py -- <out>

Writes FBX meshes, the original packed PNG maps and manifest.json (materials, bounds, triangles) to <out>.
Each FBX keeps the local frame of the asset it replaces, so the existing hand clips and pivots still apply.
"""
import json
import sys
from math import radians
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix, Vector

HERE = Path(__file__).resolve().parent
SOURCES = HERE / "Sources"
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


def describe(material, name, maps):
    tree = material.node_tree
    bsdf = next(n for n in tree.nodes if n.type == "BSDF_PRINCIPLED")
    entry = dict(
        blend="translucent" if material.blend_method == "BLEND" else "opaque",
        base=[round(x, 4) for x in bsdf.inputs["Base Color"].default_value[:3]],
        roughness=round(bsdf.inputs["Roughness"].default_value, 4),
        metallic=round(bsdf.inputs["Metallic"].default_value, 4),
        opacity=round(bsdf.inputs["Alpha"].default_value, 4),
    )
    for link in tree.links:
        node = link.from_node
        if node.type != "TEX_IMAGE":
            continue
        role = {"kitColor": "BaseColor", "pillsColor": "BaseColor", "brass": "BaseColor", "iron": "BaseColor",
                "honey": "BaseColor", "silica": "BaseColor", "kitRM": "RM", "pillsRM": "RM", "rm": "RM",
                "kitNormal": "Normal", "pillsNormal": "Normal", "normal": "Normal"}[node.image.name]
        entry[role] = maps[node.image.name]
        if link.to_socket.name == "Alpha" or (link.to_node.type == "MATH" and link.from_socket.name == "Alpha"):
            entry["opacity_from_alpha"] = True
    if name == "M_Syringe_Amber":
        # make.py: Alpha 0.93 multiplied by the honey map's alpha.
        entry["opacity"] = .93
    manifest["materials"][name] = entry
    material.name = name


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


# MedicKit: the hinge of SM_MedicKit_Lid sits at (0,-9.5,2.5) cm of SM_MedicKit_Kit in Unreal and turns about X (Props/README.md).
# Uniform 0.8 keeps the old kit's 26 cm span; the lid extends towards Unreal +Y from the hinge, as before.
meshes = load(SOURCES / "MedicKit/kit-pbr.glb")
material, = {s.material for o in meshes for s in o.material_slots}
images = {n.image.name: texture(n.image, {"kitColor": "T_MedicKit_HD_BaseColor", "kitRM": "T_MedicKit_HD_RM",
                                          "kitNormal": "T_MedicKit_HD_Normal"}[n.image.name])
          for n in material.node_tree.nodes if n.type == "TEX_IMAGE"}
describe(material, "M_MedicKit_HD", images)
hinges = [o for o in meshes if o.name.startswith("Hinge")]
low, high = bounds(hinges)
hinge = Vector((0, (low.y + high.y) / 2, (low.z + high.z) / 2))
SCALE = .8
to_hinge = Matrix.Scale(SCALE, 4) @ Matrix.Translation(-hinge)
in_kit = Matrix.Translation((0, .095, .025)) @ to_hinge

def split(obj, height):
    """Cut a piece that spans the parting line in two capped halves: the top one opens with the lid."""
    top = obj.copy()
    top.data = obj.data.copy()
    top.name = obj.name + "_Top"
    bpy.context.scene.collection.objects.link(top)
    for piece, keep_above in ((obj, False), (top, True)):
        geo = bmesh.new()
        geo.from_mesh(piece.data)
        cut = bmesh.ops.bisect_plane(geo, geom=geo.verts[:] + geo.edges[:] + geo.faces[:], dist=1e-7,
                                     plane_co=(0, 0, height), plane_no=(0, 0, 1),
                                     clear_inner=keep_above, clear_outer=not keep_above)
        edges = [e for e in cut["geom_cut"] if isinstance(e, bmesh.types.BMEdge)]
        bmesh.ops.holes_fill(geo, edges=edges, sides=0)
        geo.to_mesh(piece.data)
        geo.free()
        piece.data.update()
    return top


# The front guards run across the parting line: their upper part belongs to the lid.
for obj in [o for o in meshes if o.name.startswith("Guard")]:
    meshes.append(split(obj, hinge.z))
lid = []
for obj in meshes:
    lo, hi = bounds([obj])
    # Everything above the hinge axis opens with the lid; the hinge knuckles stay on the case.
    if not obj.name.startswith("Hinge") and (lo.z + hi.z) / 2 > hinge.z:
        lid.append(obj)
case = [o for o in meshes if o not in lid]
manifest["medickit"] = dict(scale=SCALE, hinge_source_m=list(hinge), lid_parts=sorted({o.name.split(".")[0] for o in lid}))
export("SM_MedicKit_Kit", case, in_kit)
export("SM_MedicKit_Lid", lid, to_hinge)
export("SM_MedicKit_Closed", meshes, in_kit, collision=True)

# Pills: real size (87 mm), centred on its box, +Z up, label facing Blender -Y as in the study camera.
meshes = load(SOURCES / "Painkillers/pills-pbr.glb")
material, = {s.material for o in meshes for s in o.material_slots}
images = {n.image.name: texture(n.image, {"pillsColor": "T_Pills_HD_BaseColor", "pillsRM": "T_Pills_HD_RM",
                                          "pillsNormal": "T_Pills_HD_Normal"}[n.image.name])
          for n in material.node_tree.nodes if n.type == "TEX_IMAGE"}
describe(material, "M_Pills_HD", images)
low, high = bounds(meshes)
export("SM_Pills", meshes, Matrix.Translation(-(low + high) / 2), collision=True)

# Syringe: the frame of Tools/Atelier/SyringeParts.py, centred on the assembled box with +X towards the needle.
meshes = load(SOURCES / "Syringe/syringe-pbr.glb")
names = {"brass": "T_Syringe_HD_Brass", "iron": "T_Syringe_HD_Iron", "rm": "T_Syringe_HD_RM",
         "normal": "T_Syringe_HD_Normal", "honey": "T_Syringe_HD_Honey", "silica": "T_Syringe_HD_Silica"}
images = {image.name: texture(image, names[image.name]) for image in bpy.data.images if image.name in names}
for material in list(bpy.data.materials):
    if material.users and material.node_tree:
        describe(material, "M_Syringe_" + material.name.replace(".001", "B"), images)
low, high = bounds(meshes)
lay = Matrix.Rotation(radians(180), 4, "Z") @ Matrix.Rotation(radians(90), 4, "Y") @ Matrix.Rotation(radians(90), 4, "Z")
frame = lay @ Matrix.Translation(-(low + high) / 2)
plunger = []
for obj in meshes:
    lo, hi = bounds([obj])
    # The stem, the rubber rings and the thumb pad ride inside the barrel or above the second collar.
    inside = lo.z >= .0119 and max(hi.x - lo.x, hi.y - lo.y) < .017
    if inside or lo.z >= .062:
        plunger.append(obj)
barrel = [o for o in meshes if o not in plunger]
manifest["syringe"] = dict(span_mm=round((high.z - low.z) * 1000, 2),
                           plunger_parts=sorted({o.name.split(".")[0] for o in plunger}))
export("SM_Syringe", meshes, frame, collision=True)
export("SM_SyringeBarrel", barrel, frame)
export("SM_SyringePlunger", plunger, frame)

(OUT / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
print("MEDICOS_HD_EXPORT PASS", json.dumps({k: v["triangles"] for k, v in manifest["meshes"].items()}))
