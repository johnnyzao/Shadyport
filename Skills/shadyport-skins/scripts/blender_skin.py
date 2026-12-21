"""Aplica um atlas opaco em slots explícitos de uma cópia, em Blender 4.5."""
import argparse
import hashlib
import json
import sys
from pathlib import Path
import bpy

parser = argparse.ArgumentParser()
parser.add_argument("source", type=Path)
parser.add_argument("object")
parser.add_argument("--maps", type=Path)
parser.add_argument("--out", type=Path)
parser.add_argument("--slots", nargs="+", type=int)
args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
if not bpy.app.background:
    raise RuntimeError("Usar Blender em background")
source = args.source.resolve()
if source.suffix.lower() == ".blend":
    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False, use_scripts=False)
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    importer = {".fbx": bpy.ops.import_scene.fbx, ".glb": bpy.ops.import_scene.gltf}
    importer[source.suffix.lower()](filepath=str(source))


def digest(rows):
    h = hashlib.sha256()
    for row in rows:
        h.update(repr(row).encode())
    return h.hexdigest()


def inspect():
    obj = bpy.data.objects[args.object]
    mesh = obj.data
    rig = obj.find_armature()
    return {
        "matrix": digest(tuple(r) for r in obj.matrix_world),
        "vertices": digest(tuple(v.co) for v in mesh.vertices),
        "faces": digest((tuple(p.vertices),p.material_index) for p in mesh.polygons),
        "normals": digest(tuple(n.vector) for n in mesh.corner_normals),
        "uv": {uv.name: digest(tuple(c.uv) for c in uv.data) for uv in mesh.uv_layers},
        "groups": [g.name for g in obj.vertex_groups],
        "weights": digest([(g.group,g.weight) for g in v.groups] for v in mesh.vertices),
        "shapes": {k.name: digest(tuple(p.co) for p in k.data)
                   for k in mesh.shape_keys.key_blocks} if mesh.shape_keys else {},
        "bones": digest((b.name,b.parent.name if b.parent else None,
                         [tuple(r) for r in b.matrix_local]) for b in rig.data.bones) if rig else None,
    }


def apply():
    obj = bpy.data.objects[args.object]
    mesh = obj.data
    if not mesh.uv_layers or not args.slots or any(
            i < 0 or i >= len(obj.material_slots) for i in args.slots):
        raise ValueError("Confirmar UV e índices dos slots")
    out = args.out.resolve()
    if out.suffix.lower() != ".blend" or out.exists() or out.with_suffix(".json").exists():
        raise ValueError("Usar um destino .blend novo")
    mat = bpy.data.materials.new("Skin_" + out.stem)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    connect = mat.node_tree.links.new
    shader = nodes.get("Principled BSDF")
    sizes = set()
    for i, name in enumerate(("BaseColor", "NormalGL", "ORM")):
        tex = nodes.new("ShaderNodeTexImage")
        tex.location = (-950, 440-i*340)
        tex.image = bpy.data.images.load(str((args.maps/(name+".png")).resolve()),check_existing=False)
        tex.image.colorspace_settings.name = "sRGB" if not i else "Non-Color"
        sizes.add(tuple(tex.image.size))
        tex.image.pack()
        if not i:
            connect(tex.outputs[0],shader.inputs["Base Color"])
        elif i == 1:
            normal = nodes.new("ShaderNodeNormalMap")
            normal.location = (-510,60)
            connect(tex.outputs[0],normal.inputs["Color"])
            connect(normal.outputs[0],shader.inputs["Normal"])
        else:
            split = nodes.new("ShaderNodeSeparateColor")
            split.location = (-510,-240)
            connect(tex.outputs[0],split.inputs[0])
            connect(split.outputs[1],shader.inputs["Roughness"])
            connect(split.outputs[2],shader.inputs["Metallic"])
    if len(sizes) != 1:
        raise ValueError("Resoluções incompatíveis")
    for i in args.slots:
        slot = obj.material_slots[i]
        slot.link = "OBJECT"
        slot.material = mat
    name = mat.name
    bpy.ops.wm.save_as_mainfile(filepath=str(out),relative_remap=True)
    bpy.ops.wm.open_mainfile(filepath=str(out),load_ui=False,use_scripts=False)
    after = inspect()
    if before != after:
        raise RuntimeError([k for k in before if before[k] != after[k]])
    obj = bpy.data.objects[args.object]
    mat = bpy.data.materials[name]
    if any(obj.material_slots[i].material != mat for i in args.slots):
        raise RuntimeError("Slots alterados")
    images = [n.image for n in mat.node_tree.nodes if n.type == "TEX_IMAGE"]
    if len(images)!=3 or not all(i.packed_file for i in images):
        raise RuntimeError("Mapas externos")
    out.with_suffix(".json").write_text(json.dumps(dict(before=before,after=after,slots=args.slots),indent=2))
    print("PASS",out)


before = inspect()
print(json.dumps(before))
print("Slots",list(enumerate(s.name for s in bpy.data.objects[args.object].material_slots)))
if args.out or args.maps or args.slots:
    if not (args.out and args.maps and args.slots):
        parser.error("Indicar --out, --maps e --slots em conjunto")
    apply()
