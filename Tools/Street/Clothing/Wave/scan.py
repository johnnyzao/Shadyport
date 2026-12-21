from pathlib import Path
import bpy
import numpy as np

folder = Path(__file__).resolve().parent
src = folder.parents[1] / "Assets/Characters/Models/Street/fbx"
for sex in "M":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(src / f"SK_Street_{sex}.fbx"), use_anim=False)
    obj = next(x for x in bpy.context.scene.objects if x.type == "MESH")
    assert [m.name for m in obj.data.materials][:4] == [
        "Pele",
        "Olhos",
        "Sobrancelhas",
        "Pestanas",
    ]
    positions = np.array([obj.matrix_world @ v.co for v in obj.data.vertices]) * 100
    slots = np.zeros(len(positions))
    for face in obj.data.polygons:
        slots[list(face.vertices)] = face.material_index
    np.savez(folder / (sex + ".npz"), p=positions, mat=slots)
