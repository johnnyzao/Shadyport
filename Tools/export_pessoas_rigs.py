"""Export the two source rigs used to bind the new characters to the project skeleton."""
import unreal as u
from pathlib import Path
out=Path(__file__).resolve().parents[1]/'.artifacts/human-shadyport'
out.mkdir(parents=True,exist_ok=True)
for name in ['Manny','Quinn']:
    asset=u.EditorAssetLibrary.load_asset('/Game/Characters/Mannequins/Meshes/SKM_'+name+'_Simple')
    t=u.AssetExportTask()
    t.object=asset
    t.filename=str(out/(name+'.fbx'))
    t.automated=True
    t.prompt=False
    t.replace_identical=True
    o=u.FbxExportOption()
    o.set_editor_property('level_of_detail',False)
    o.set_editor_property('collision',False)
    t.options=o
    assert u.Exporter.run_asset_export_task(t)
    print(asset.get_editor_property('skeleton').get_path_name(),t.filename)
