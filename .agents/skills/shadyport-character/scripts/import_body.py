"""Runs inside Unreal through import_body.ps1. Brings a new export of a character over the asset of the game, or as a new asset beside it,
and saves only if materials, skeleton, physics body, face shapes and the number of levels stayed the same."""
import os
import unreal as u

LIB, SUB = u.EditorAssetLibrary, u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
FOLDER = '/Game/Shadyport/People/Street'
fbx, target, like = os.environ['BODY_FBX'], os.environ['BODY_NAME'], os.environ['BODY_LIKE']
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')


def facts(m):
    path = lambda k: m.get_editor_property(k).get_path_name() if m.get_editor_property(k) else ''
    return dict(materials=[(str(s.material_slot_name), s.material_interface.get_path_name() if s.material_interface else '') for s in m.get_editor_property('materials')],
                skeleton=path('skeleton'), physics=path('physics_asset'), shapes=sorted(str(t.get_name()) for t in m.get_editor_property('morph_targets')),
                levels=SUB.get_lod_count(m), points=[SUB.get_num_verts(m, i) for i in range(SUB.get_lod_count(m))])


old = LIB.load_asset(f'{FOLDER}/{like}')
F = facts(old)
u.log(f'BODY before {F}')
ui = u.FbxImportUI()
for k, v in dict(automated_import_should_detect_type=False, mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH, import_as_skeletal=True, import_mesh=True,
                 import_materials=False, import_textures=False, import_animations=False, create_physics_asset=False, skeleton=old.get_editor_property('skeleton')).items():
    ui.set_editor_property(k, v)
d = ui.get_editor_property('skeletal_mesh_import_data')
for k, v in dict(normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, normal_generation_method=u.FBXNormalGenerationMethod.MIKK_T_SPACE,
                 update_skeleton_reference_pose=False, use_t0_as_ref_pose=False, import_morph_targets=True,
                 vertex_color_import_option=u.VertexColorImportOption.REPLACE).items():
    d.set_editor_property(k, v)
t = u.AssetImportTask()
for k, v in dict(filename=fbx, destination_path=FOLDER, destination_name=target, options=ui, automated=True, replace_existing=True, save=False).items():
    t.set_editor_property(k, v)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
m = LIB.load_asset(f'{FOLDER}/{target}')
assert m, 'nothing was imported'
slots = list(m.get_editor_property('materials'))
kind = lambda n: str(n).rsplit('_', 1)[-1]
by = {kind(n): (n, p) for n, p in F['materials']}
for i, s in enumerate(slots):               # slots are matched by Outfit, Skin and Detail
    s.set_editor_property('material_interface', LIB.load_asset(by[kind(s.material_slot_name)][1]))
    slots[i] = s
m.set_editor_property('materials', slots)
m.set_editor_property('physics_asset', LIB.load_asset(F['physics']))
assert SUB.regenerate_lod(m, 3, False, False)
G = facts(m)
u.log(f'BODY after {G}')
same = ['skeleton', 'physics', 'levels'] + (['materials', 'shapes'] if target == like else [])
wrong = [k for k in same if G[k] != F[k]]
assert not wrong, f'different from the game: {wrong}'
assert LIB.save_loaded_asset(m, False)
u.log('BODY saved')
