"""Import the playable mesh after the static study and its materials."""
import unreal as u
from pathlib import Path
src=Path(__file__).resolve().parents[1]/'Assets/Personagens/Modelos/Ladrao1024'
dest='/Game/Shadyport/Pessoas/Ladrao1024'
lib=u.EditorAssetLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
skel=lib.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
phys=lib.load_asset('/Game/Characters/Mannequins/Rigs/PA_Mannequin')
assert skel and phys
opt=u.FbxImportUI()
for key,value in dict(automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,import_as_skeletal=True,import_mesh=True,import_materials=False,import_textures=False,import_animations=False,create_physics_asset=False,skeleton=skel).items():
    opt.set_editor_property(key,value)
data=opt.get_editor_property('skeletal_mesh_import_data')
data.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
data.set_editor_property('update_skeleton_reference_pose',False)
data.set_editor_property('use_t0_as_ref_pose',False)
task=u.AssetImportTask()
task.filename=str(src/'SK_Ladrao.fbx')
task.destination_path=dest+'/Jogavel'
task.automated=True
task.replace_existing=True
task.options=opt
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
assert task.imported_object_paths
mesh=lib.load_asset(task.imported_object_paths[0])
assert mesh.get_path_name()==dest+'/Jogavel/SK_Ladrao.SK_Ladrao'
assert mesh.get_editor_property('skeleton')==skel
slots=list(mesh.get_editor_property('materials'))
assert {str(s.material_slot_name) for s in slots}=={'Corpo','Cabeca'}
for i,s in enumerate(slots):
    m=lib.load_asset(dest+'/M_Ladrao_'+str(s.material_slot_name))
    u.MaterialEditingLibrary.set_material_usage(m,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    lib.save_loaded_asset(m,True)
    s.set_editor_property('material_interface',m)
    slots[i]=s
mesh.set_editor_property('materials',slots)
mesh.set_editor_property('physics_asset',phys)
u.log('LADRAO_BOUNDS '+str(mesh.get_bounds()))
assert 89<mesh.get_bounds().box_extent.z<93
assert lib.save_loaded_asset(mesh,False)
u.log('LADRAO_OK '+mesh.get_path_name())
