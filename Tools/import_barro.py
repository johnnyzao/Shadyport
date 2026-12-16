"""Run via the Unreal Python commandlet after barro_meshes.py."""
from pathlib import Path
import unreal as ue

lib=ue.EditorAssetLibrary
tools=ue.AssetToolsHelpers.get_asset_tools()
folder="/Game/Shadyport/Art/Palette"
edit=ue.MaterialEditingLibrary
def clay():
    if lib.does_asset_exist(folder+"/M_Clay"):
        mat=lib.load_asset(folder+"/M_Clay")
        edit.delete_all_material_expressions(mat)
    else:
        mat=tools.create_asset("M_Clay",folder,ue.Material,ue.MaterialFactoryNew())
    tint=edit.create_material_expression(mat,ue.MaterialExpressionVectorParameter,-550,0)
    tint.set_editor_property("parameter_name","Tint")
    tint.set_editor_property("default_value",ue.LinearColor(.9,.7,.5,1))
    assert edit.connect_material_property(tint,"",ue.MaterialProperty.MP_BASE_COLOR)
    # Soft ambient bounce keeps faces readable in deep shade without a runtime light.
    mid=edit.create_material_expression(mat,ue.MaterialExpressionMultiply,-260,-185)
    mid.set_editor_property("const_b",.19)
    assert edit.connect_material_expressions(tint,"",mid,"A")
    assert edit.connect_material_property(mid,"",ue.MaterialProperty.MP_EMISSIVE_COLOR)
    for i,(prop,val) in enumerate(((ue.MaterialProperty.MP_ROUGHNESS,.82),(ue.MaterialProperty.MP_SPECULAR,.22))):
        node=edit.create_material_expression(mat,ue.MaterialExpressionConstant,-320,250+i*95)
        node.set_editor_property("r",val)
        assert edit.connect_material_property(node,"",prop)
    if not lib.save_loaded_asset(mat): raise RuntimeError("Clay material")
clay()
for file in sorted((Path(__file__).resolve().parents[1]/"Assets/Ambientes/Foz/Modelos/Barro").glob("SM_*.fbx")):
    settings=ue.FbxImportUI()
    settings.set_editor_property("automated_import_should_detect_type",False)
    settings.set_editor_property("mesh_type_to_import",ue.FBXImportType.FBXIT_STATIC_MESH)
    for k in ("import_materials","import_textures","import_as_skeletal","import_animations"):
        settings.set_editor_property(k,False)
    data=settings.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes",True)
    data.set_editor_property("auto_generate_collision",False)
    data.set_editor_property("normal_import_method",ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    task=ue.AssetImportTask()
    for k,v in dict(filename=str(file), destination_path="/Game/Shadyport/Art/Barro", automated=True, save=False,
                    replace_existing=True, options=settings).items():
        task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
    mesh=lib.load_asset("/Game/Shadyport/Art/Barro/"+file.stem)
    if not mesh: raise RuntimeError(file.name)
    bounds=mesh.get_bounding_box()
    size=bounds.max-bounds.min
    if not all(98<v<102 for v in (size.x,size.y,size.z)): raise RuntimeError(str(size))
    if not lib.save_loaded_asset(mesh): raise RuntimeError(file.stem)
    ue.log("CLAY_IMPORT "+file.stem+" "+str(size))
