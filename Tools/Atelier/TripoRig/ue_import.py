import unreal as u
FBX=r'C:/Users/guiga/Projects/Shadyport/output/conceito-personagens/tripo_femea_h35/SK_Rua_F_Tripo.fbx'
DEST='/Game/Shadyport/Pessoas/Rua'
LIB=u.EditorAssetLibrary; TOOLS=u.AssetToolsHelpers.get_asset_tools()
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
old=LIB.load_asset(DEST+'/SK_Rua_F_Tripo')
slots_old=[(str(s.material_slot_name),s.material_interface) for s in old.get_editor_property('materials')] if old else []
phys_old=old.get_editor_property('physics_asset') if old else None
u.log(f"TRIPO_OLD slots={[(n,m.get_path_name() if m else None) for n,m in slots_old]} phys={phys_old.get_path_name() if phys_old else None}")
sk=LIB.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
o=u.FbxImportUI()
for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,import_as_skeletal=True,import_mesh=True,import_materials=False,import_textures=False,import_animations=False,create_physics_asset=False,skeleton=sk).items():o.set_editor_property(k,v)
d=o.get_editor_property('skeletal_mesh_import_data')
for k,v in dict(normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,update_skeleton_reference_pose=False,use_t0_as_ref_pose=False,import_morph_targets=False).items():d.set_editor_property(k,v)
t=u.AssetImportTask();t.filename=FBX;t.destination_path=DEST;t.destination_name='SK_Rua_F_Tripo';t.options=o;t.automated=True;t.replace_existing=True;t.save=False
TOOLS.import_asset_tasks([t]); assert t.imported_object_paths
m=LIB.load_asset(DEST+'/SK_Rua_F_Tripo')
mat=LIB.load_asset(DEST+'/Materiais/M_Femea_Tripo')
slots=list(m.get_editor_property('materials'))
for i,s in enumerate(slots):
    s.set_editor_property('material_interface',dict(slots_old).get(str(s.material_slot_name)) or mat); slots[i]=s
m.set_editor_property('materials',slots)
m.set_editor_property('physics_asset',phys_old or LIB.load_asset('/Game/Characters/Mannequins/Rigs/PA_Mannequin'))
assert m.get_editor_property('skeleton')==sk
ref=m.get_editor_property('skeleton')
b=m.get_bounds()
u.log(f"TRIPO_NEW slots={[(str(s.material_slot_name),s.material_interface.get_path_name()) for s in slots]} z={b.box_extent.z:.1f}")
assert LIB.save_loaded_asset(m,False)
u.log("TRIPO_SAVED")
