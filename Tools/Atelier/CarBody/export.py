"""Editable copy of a car the game reads: one object per moving part, one material per section.

blender -b --factory-startup -P Tools/Atelier/CarBody/export.py -- <car> [fleet folder] [output folder]

Writes <Car>.blend and <Car>.glb to Assets/Vehicles/<Car>. The game reads the FVC files, never these.
"""
import sys
from pathlib import Path

import bpy
import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))
from fvc import read

car, *rest = sys.argv[sys.argv.index("--") + 1:]
fleet = Path(rest[0]) if rest else ROOT / "Content/Shadyport/Fleet"
out = (Path(rest[1]) if len(rest) > 1 else ROOT / "Assets/Vehicles" / car.capitalize()).resolve()
NAMED = dict(paint=(.62, .63, .64), rubber=(.012,) * 3, onyx=(.012, .013, .015), rim=(.12, .125, .13), ruby=(.55, .01, .01), amber=(.7, .18, .02), aluminium=(.45, .46, .48), window=(.02, .03, .035))
bpy.ops.wm.read_factory_settings(use_empty=True)
materials = {}


def material(slot):
    if slot not in materials:
        m = bpy.data.materials.new(slot)
        m.use_nodes = True
        colour = NAMED.get(slot)
        if colour is None and len(slot) == 9 and slot.startswith("Bay"):  # BayRRGGBB
            s = [int(slot[i:i + 2], 16) / 255 for i in (3, 5, 7)]
            colour = [c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4 for c in s]
        shader = m.node_tree.nodes["Principled BSDF"]
        shader.inputs["Base Color"].default_value = (*(colour or (.2, .2, .2)), 1)
        shader.inputs["Roughness"].default_value = .25 if slot in ("paint", "window") else .6
        materials[slot] = m
    return materials[slot]


for name in (car, car + "Bay"):
    for part, (pivot, sections) in read(fleet / f"{name}.fvc").items():
        rows = np.vstack([v for _, v in sections])
        # FVC is left handed: mirror Y, which also turns the winding round.
        points, first = np.unique(rows[:, :3], axis=0, return_inverse=True)
        faces = first.ravel().reshape(-1, 3)
        slot = np.repeat(np.arange(len(sections)), [len(v) // 3 for _, v in sections])
        good = (faces[:, 0] != faces[:, 1]) & (faces[:, 1] != faces[:, 2]) & (faces[:, 0] != faces[:, 2])
        mesh = bpy.data.meshes.new(f"{name}_{part}")
        mesh.from_pydata((points * [.01, -.01, .01]).tolist(), [], faces[good].tolist())
        for s, _ in sections:
            mesh.materials.append(material(s))
        mesh.polygons.foreach_set("material_index", slot[good].astype("i4"))
        normals = (rows[:, 3:6] * [1, -1, 1]).reshape(-1, 3, 3)[good].reshape(-1, 3)
        mesh.normals_split_custom_set(normals.tolist())
        item = bpy.data.objects.new(f"{name}_{part}", mesh)
        item.location = np.array(pivot) * [.01, -.01, .01]
        bpy.context.collection.objects.link(item)
bpy.ops.wm.save_as_mainfile(filepath=str(out / f"{car.capitalize()}.blend"), compress=True)
bpy.ops.export_scene.gltf(filepath=str(out / f"{car.capitalize()}.glb"))
print("CAR_EXPORT PASS", out, len(bpy.data.objects), "objects")
