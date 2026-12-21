"""Imports SM_Duffel_Open and SM_Duffel_Lid. Uses the editor with -RenderOffscreen and -ExecutePythonScript."""
from pathlib import Path
import time
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
SRC = next(p for p in (ROOT, ROOT.parents[2]) if (p / 'Assets/Equipment/Backpacks/Duffel/Open/SM_Duffel_Open.fbx').is_file()) / 'Assets/Equipment/Backpacks/Duffel/Open'
DEST = '/Game/Shadyport/Equipment/Duffel'
LIB = u.EditorAssetLibrary
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')


def put(o, **kw):
    for k, v in kw.items(): o.set_editor_property(k, v)
    return o


def save(o):
    for _ in range(20):
        if LIB.save_loaded_asset(o, False): return
        time.sleep(2)
    raise AssertionError(f'{o} is in use by another Unreal')


SLOTS = {k: LIB.load_asset(f'{DEST}/{k}') for k in ('M_Duffel', 'M_Duffel_Metal', 'M_Duffel_Inside')}
assert all(SLOTS.values())
for name in ('SM_Duffel_Open', 'SM_Duffel_Lid'):
    o = put(u.FbxImportUI(), automated_import_should_detect_type=False, import_as_skeletal=False, import_mesh=True,
            mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_materials=False, import_textures=False, import_animations=False)
    put(o.get_editor_property('static_mesh_import_data'), combine_meshes=True, auto_generate_collision=False,
        generate_lightmap_u_vs=False, normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    job = put(u.AssetImportTask(), filename=str(SRC / f'{name}.fbx'), destination_path=DEST, automated=True, replace_existing=True,
              replace_existing_settings=True, save=False, options=o)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([job])
    mesh = LIB.load_asset(f'{DEST}/{name}')
    assert mesh, name
    for i, s in enumerate(mesh.get_editor_property('static_materials')):
        mesh.set_material(i, SLOTS[str(s.get_editor_property('material_slot_name'))])
    u.get_editor_subsystem(u.StaticMeshEditorSubsystem).remove_collisions(mesh)
    save(mesh)
    b = mesh.get_bounds()
    u.log(f'ABERTA {name} tris={mesh.get_num_triangles(0)} centre={b.origin} extent={b.box_extent}')
    assert 12 < b.box_extent.x < 32, 'escala'
# The bundle in hand and the loose ones on the table use instances. Without this permission the game shows the grey material.
notes = LIB.load_asset('/Game/Shadyport/Equipment/Cash/M_CashStack')
if not notes.get_editor_property('used_with_instanced_static_meshes'):
    put(notes, used_with_instanced_static_meshes=True)
    u.MaterialEditingLibrary.recompile_material(notes)
    save(notes)
u.log('DUFFEL_ABERTA_OK')
u.SystemLibrary.quit_editor()
