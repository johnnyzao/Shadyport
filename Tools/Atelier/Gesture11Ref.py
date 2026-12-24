"""Read the actual player mesh's bind pose in a UE 5.9 Python commandlet."""
import json
import os
from pathlib import Path
import unreal as ue

mesh = ue.load_asset("/Game/Shadyport/People/Street/SK_Model_F")
if not mesh:
    raise RuntimeError("Missing SK_Model_F")
reader = ue.SkeletonModifier()
if not reader.set_skeletal_mesh(mesh):
    raise RuntimeError("Cannot read SK_Model_F reference skeleton")
data = {}
for bone in reader.get_all_bone_names():
    local = reader.get_bone_transform(bone, False)
    world = reader.get_bone_transform(bone, True)
    data[str(bone)] = {
        "parent": str(reader.get_parent_name(bone)),
        "offset": local.translation.to_tuple(),
        "local": local.rotation.to_tuple(),
        "scale": local.scale3d.to_tuple(),
        "position": world.translation.to_tuple(),
        "world": world.rotation.to_tuple(),
    }
Path(os.environ["SHADYPORT_GESTURE11_REF"]).write_text(json.dumps(data), encoding="utf-8")
