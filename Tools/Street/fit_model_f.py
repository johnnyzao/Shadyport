"""Put a new export of Raven on the skeleton of the game (UE 5.9 Python commandlet).

SK_Model_F is Raven and also the invisible skeleton of every player, so its joints and axes must never change:
every pose, grip and clip in Content/Shadyport/Motion was made on them. Her modelling file has its own axes and
arms 2.1 cm further in. This stores the mesh the way the match draws it and keeps the skeleton of the game.

    import the FBX as another asset, close the editor, then run with
    SHADYPORT_MODEL_F_SOURCE=/Game/Shadyport/People/Street/<new asset>

Generate the two far levels again afterwards, with Remap Morph Targets on: writing them here loses her face shapes.
"""
import os
import unreal as ue

GAME = "/Game/Shadyport/People/Street/SK_Model_F"
ASSETS, WEIGHTS = ue.GeometryScript_AssetUtils, ue.GeometryScript_BoneWeights
QUERIES, EDITS = ue.GeometryScript_MeshQueries, ue.GeometryScript_MeshEdits


def bones(mesh):
    reader = ue.SkeletonModifier()
    if not reader.set_skeletal_mesh(mesh):
        raise RuntimeError(f"Cannot read {mesh.get_name()}")
    return reader, {str(n): reader.get_bone_transform(n, True) for n in reader.get_all_bone_names()}


def level(kind, index):
    lod = kind()
    lod.set_editor_property("lod_index", index)
    if kind is ue.GeometryScriptMeshReadLOD:
        lod.set_editor_property("lod_type", ue.GeometryScriptLODType.SOURCE_MODEL)
    return lod


def fit(mesh, want):
    reader, own = bones(mesh)
    names = list(reader.get_all_bone_names())
    if set(own) != set(want):
        raise RuntimeError("The new mesh does not have the bones of the game")
    move = [ue.Vector() if str(n).startswith("ik_") else want[str(n)].translation - own[str(n)].translation for n in names]
    options = ue.GeometryScriptCopyMeshToAssetOptions()
    for name in ("enable_recompute_normals", "enable_recompute_tangents", "replace_materials", "emit_transaction"):
        options.set_editor_property(name, False)
    for index in range(ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem).get_lod_count(mesh)):
        part = ue.DynamicMesh()
        ASSETS.copy_mesh_from_skeletal_mesh(mesh, part, ue.GeometryScriptCopyMeshFromAssetOptions(), level(ue.GeometryScriptMeshReadLOD, index))
        for vertex in range(QUERIES.get_num_vertex_i_ds(part)):
            found = WEIGHTS.get_vertex_bone_weights(part, vertex)
            weights = next(x for x in (found if isinstance(found, tuple) else (found,)) if isinstance(x, ue.Array))
            total = sum(w.get_editor_property("weight") for w in weights) or 1
            offset = ue.Vector()
            for w in weights:
                offset += move[w.get_editor_property("bone_index")] * (w.get_editor_property("weight") / total)
            if offset.length() > 1e-6:
                place = QUERIES.get_vertex_position(part, vertex)
                EDITS.set_vertex_position(part, vertex, (place[0] if isinstance(place, tuple) else place) + offset)
        ASSETS.copy_mesh_to_skeletal_mesh(part, mesh, options, level(ue.GeometryScriptMeshWriteLOD, index))
    reader, _ = bones(mesh)
    plain = {n: ue.Transform(location=t.translation, rotation=t.rotation.rotator(), scale=t.scale3d) for n, t in want.items()}
    local = [plain[str(n)].make_relative(plain[str(reader.get_parent_name(n))]) if str(reader.get_parent_name(n)) in plain else plain[str(n)]
             for n in names]
    if not reader.set_bones_transforms(names, local, False) or not reader.commit_skeleton_to_skeletal_mesh():
        raise RuntimeError("The skeleton was not stored")
    _, now = bones(mesh)
    worst = max((now[n].translation - want[n].translation).length() for n in want)
    if worst > 1e-3:
        raise RuntimeError(f"Joints {worst:.4f} cm away from the game")


source = ue.load_asset(os.environ["SHADYPORT_MODEL_F_SOURCE"])
_, game = bones(ue.load_asset(GAME))
fit(source, game)
if not ue.EditorAssetLibrary.save_loaded_asset(source, False):
    raise RuntimeError("Not saved")
ue.log(f"MODEL_F ready: {source.get_path_name()}. Replace SK_Model_F with it.")
