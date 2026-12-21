from pathlib import Path
import bpy, numpy as np

D = Path(__file__).parent
for sex in "FM":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(D / f"SK_Onda_{sex}.fbx"), use_anim=False)
    o = next(x for x in bpy.context.scene.objects if x.type == "MESH")
    expected = np.load(D / (sex + "plate.npz"))["p"]
    actual = np.array([o.matrix_world @ v.co for v in o.data.vertices]) * 100
    print(
        sex,
        o.name,
        len(actual),
        o.find_armature().name,
        [m.name for m in o.data.materials],
        len(o.data.shape_keys.key_blocks),
        flush=True,
    )
    assert all(
        len(v.groups) == 1
        and o.vertex_groups[v.groups[0].group].name == "head"
        and abs(v.groups[0].weight - 1) < 0.00001
        for v in o.data.vertices
    )
    assert len(o.data.uv_layers) and len(o.data.materials) == 3
    print("max error mm", np.abs(actual - expected).max() * 10, flush=True)
    assert np.allclose(actual, expected, atol=0.0002)
