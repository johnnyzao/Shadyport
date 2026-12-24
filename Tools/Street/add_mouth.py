"""Adds the "Mouth" morph from mouth.py to the street meshes, without reimporting them (UnrealEditor-Cmd -run=pythonscript).

Needs -EnablePlugins=GeometryScripting. SHADYPORT_MOUTH points to the folder of the .json files. The meshes are the ones in
/Game/Shadyport/People/Street.
SHADYPORT_MOUTH_DUMP=1 only writes the mesh positions (<mesh>.rest) for mouth.py to use.
"""
import json
import os
from array import array
from fnmatch import fnmatch
from pathlib import Path

import unreal as u

SRC = Path(os.environ["SHADYPORT_MOUTH"])
LIB = u.EditorAssetLibrary
ASSET, QUERY, EDIT = u.GeometryScript_AssetUtils, u.GeometryScript_MeshQueries, u.GeometryScript_MeshEdits
NAME = "Mouth"
locked = []


def add(file, path):
    mesh = u.load_object(None, f"{path}.{path.rsplit('/', 1)[1]}")
    assert mesh, path
    data = json.loads(file.read_text(encoding="utf-8"))
    before = {str(t.get_name()) for t in mesh.get_editor_property("morph_targets")}
    shape = u.DynamicMesh()
    lod = u.GeometryScriptMeshReadLOD()
    result = ASSET.copy_mesh_from_skeletal_mesh(mesh, shape, u.GeometryScriptCopyMeshFromAssetOptions(), lod)
    assert u.GeometryScriptOutcomePins.SUCCESS in (result if isinstance(result, tuple) else (result,)), result
    values = QUERY.get_all_vertex_positions(shape, False)
    vectors = next(v for v in values if isinstance(v, u.GeometryScriptVectorList)) if isinstance(values, tuple) else values
    points = u.GeometryScript_List.convert_vector_list_to_array(vectors)
    if os.environ.get("SHADYPORT_MOUTH_DUMP"):
        array("f", (c for v in points for c in (v.x, v.y, v.z))).tofile(open(SRC / f"{file.stem}.rest", "wb"))
        return
    # Same vertex order as Blender. By proximity, touching lips would swap parts.
    assert len(points) == data["count"], (file.stem, len(points), data["count"])
    out, gap = list(points), 0
    for i, q, d in zip(data["index"], data["rest"], data["delta"]):
        p = (points[i].x, points[i].y, points[i].z)
        gap = max(gap, max(abs(a - b) for a, b in zip(p, q)))
        out[i] = u.Vector(*(a + b for a, b in zip(p, d)))
    u.log(f"MOUTH_MATCH {file.stem} vertices={len(points)} moved={len(data['index'])} gap_cm={gap:.4f}")
    assert gap < .01, file.stem
    EDIT.set_all_mesh_vertex_positions(shape, u.GeometryScript_List.convert_array_to_vector_list(out))
    options = u.GeometryScriptCopyMorphTargetToAssetOptions()
    options.set_editor_property("overwrite_existing_target", True)
    options.set_editor_property("emit_transaction", False)
    result = ASSET.copy_morph_target_to_skeletal_mesh(shape, mesh, NAME, options, u.GeometryScriptMeshWriteLOD())
    assert u.GeometryScriptOutcomePins.SUCCESS in (result if isinstance(result, tuple) else (result,)), result
    after = {str(t.get_name()) for t in mesh.get_editor_property("morph_targets")}
    assert after == before | {NAME}, (before, after)
    if not LIB.save_loaded_asset(mesh, False):
        locked.append(file.stem)
        return
    u.log(f"MOUTH_ADDED {file.stem} morphs={len(after)}")


only = os.environ.get("SHADYPORT_MOUTH_ONLY", "*")
files = [f for f in sorted(SRC.glob("SK_*.json")) if fnmatch(f.stem, only)]
assert files, f"No mesh matches {only}"
for file in files:
    add(file, f"/Game/Shadyport/People/Street/{file.stem}")
assert not locked, f"Meshes locked by an open game: {locked}"
u.log("MOUTH_PASS")
