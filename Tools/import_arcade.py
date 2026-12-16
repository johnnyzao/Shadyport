"""Import the original arcade exhibits using the existing Baia palette."""
import os
from pathlib import Path
import unreal as ue

src=Path(os.environ["SHADYPORT_ARCADE_SRC"])
lib=ue.EditorAssetLibrary
for file in sorted(src.glob("SM_*.fbx")):
    settings=ue.FbxImportUI()
    settings.set_editor_property("automated_import_should_detect_type",False)
    settings.set_editor_property("mesh_type_to_import",ue.FBXImportType.FBXIT_STATIC_MESH)
    for k in ("import_materials","import_textures","import_as_skeletal","import_animations"):
        settings.set_editor_property(k,False)
    data=settings.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes",True)
    data.set_editor_property("auto_generate_collision",False)
    task=ue.AssetImportTask()
    for k,v in dict(filename=str(file), destination_path="/Game/Shadyport/Arcade", automated=True, save=False,
                    replace_existing=True, options=settings).items():
        task.set_editor_property(k,v)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh=lib.load_asset("/Game/Shadyport/Arcade/"+file.stem)
    if not mesh: raise RuntimeError(file.name)
    for i,slot in enumerate(mesh.get_editor_property("static_materials")):
        name=str(slot.get_editor_property("material_slot_name")).split(".")[0]
        mat=lib.load_asset("/Game/Shadyport/Art/Palette/M_"+name)
        if not mat: raise RuntimeError(name)
        mesh.set_material(i,mat)
    box=mesh.get_bounding_box()
    size=box.max-box.min
    if not 30<max(size.x,size.y)<120: raise RuntimeError(str(size))
    if not lib.save_loaded_asset(mesh): raise RuntimeError(file.stem)
    ue.log("ARCADE_IMPORT "+file.stem+" "+str(size))
