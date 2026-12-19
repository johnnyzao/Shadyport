"""Commandlet Python do Unreal: exporta os corpos de rua para ajustar a correia do Duffel.

DUFFEL_OUT indica a pasta de saída, dentro de output/. Os corpos são de um pacote licenciado e ficam fora do Git.
"""
import unreal as u,os
out=os.environ['DUFFEL_OUT']
for p in ['/Game/Shadyport/Pessoas/Rua/SK_Rua_M','/Game/Shadyport/Pessoas/Rua/SK_Rua_F','/Game/Shadyport/Pessoas/Ladrao1024/Alfaiataria/SK_Ladrao']:
    a=u.EditorAssetLibrary.load_asset(p);t=u.AssetExportTask();t.object=a;t.filename=f'{out}/{a.get_name()}.fbx';t.automated=True;t.prompt=False;t.replace_identical=True
    o=u.FbxExportOption();o.export_morph_targets=True;o.level_of_detail=False;o.collision=False;o.vertex_color=False;t.options=o
    u.log('DUFFEL '+p+' '+str(u.Exporter.run_asset_export_task(t)))
