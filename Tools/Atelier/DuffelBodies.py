"""Unreal Python commandlet: exports the street bodies to fit the Duffel strap.

DUFFEL_OUT gives the output folder, inside output/. The bodies come from a licensed pack and stay out of Git.
"""
import unreal as u,os
out=os.environ['DUFFEL_OUT']
for p in ['/Game/Shadyport/People/Street/SK_Street_M']:
    a=u.EditorAssetLibrary.load_asset(p);t=u.AssetExportTask();t.object=a;t.filename=f'{out}/{a.get_name()}.fbx';t.automated=True;t.prompt=False;t.replace_identical=True
    o=u.FbxExportOption();o.export_morph_targets=True;o.level_of_detail=False;o.collision=False;o.vertex_color=False;t.options=o
    u.log('DUFFEL '+p+' '+str(u.Exporter.run_asset_export_task(t)))
