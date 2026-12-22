import unreal as u
from pathlib import Path
d=Path(__file__).resolve().parent
assert 'output' in d.parts and (d/'FitLab/FitLab.uplugin').exists()
assert not (d/'FitLab/Content/Groom_Raven_Wolfcut.uasset').exists()
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'output') in d.parents
assert not u.EditorAssetLibrary.does_asset_exist('/FitLab/Groom_Raven_Wolfcut')
task=u.AssetImportTask()
opt=u.GroomImportOptions()
print(opt.get_editor_property('conversion_settings').export_text())
for k,v in dict(filename=str(d/'Groom_Raven_Wolfcut.abc'),destination_path='/FitLab',automated=True,replace_existing=False,save=False,factory=u.HairStrandsFactory(),options=opt).items():task.set_editor_property(k,v)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
g=task.get_objects()[0]
print(g,g.get_editor_property('hair_groups_info')[0].export_text())
assert 'NumCurves=47520,' in g.get_editor_property('hair_groups_info')[0].export_text()
m=u.HairGroupsMaterial()
m.set_editor_property('slot_name','')
m.set_editor_property('material',u.load_asset('/FitLab/M_RR12_Hair'))
g.set_editor_property('hair_groups_materials',[m])
print(g.get_editor_property('hair_groups_rendering')[0].export_text(),m.export_text())
u.EditorAssetLibrary.set_metadata_tag(g,'RavenVersion','V26')
assert u.EditorAssetLibrary.save_loaded_asset(g,False)
