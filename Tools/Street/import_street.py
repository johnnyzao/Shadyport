"""Shared helpers of the private import scripts of Hush and Raven, which run this file: asset import and material graphs."""
import os
from pathlib import Path
import unreal as u
DEST='/Game/Shadyport/People/Street'
LIB=u.EditorAssetLibrary;TOOLS=u.AssetToolsHelpers.get_asset_tools();EDIT=u.MaterialEditingLibrary
MP=u.MaterialProperty

def run(task):
    task.automated=True;task.replace_existing=True;task.save=False;TOOLS.import_asset_tasks([task]);assert task.imported_object_paths,task.filename
    return LIB.load_asset(task.imported_object_paths[0])

class Mat:
    def __init__(s,name,**kw):
        p=DEST+'/Materials/'+name
        s.m=LIB.load_asset(p) if LIB.does_asset_exist(p) else TOOLS.create_asset(name,DEST+'/Materials',u.Material,u.MaterialFactoryNew())
        EDIT.delete_all_material_expressions(s.m);s.y=-600
        for k,v in kw.items():s.m.set_editor_property(k,v)
        EDIT.set_material_usage(s.m,u.MaterialUsage.MATUSAGE_SKELETAL_MESH);EDIT.set_material_usage(s.m,u.MaterialUsage.MATUSAGE_MORPH_TARGETS)
    def node(s,t,x=-800,**kw):
        e=EDIT.create_material_expression(s.m,t,x,s.y);s.y+=170
        for k,v in kw.items():e.set_editor_property(k,v)
        return e
    def tex(s,name,asset,kind,uv=None):
        e=s.node(u.MaterialExpressionTextureSampleParameter2D,parameter_name=name,texture=LIB.load_asset(DEST+'/Textures/'+asset),sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
        if uv:assert EDIT.connect_material_expressions(uv,'',e,'UVs')
        return e
    def scalar(s,n,v=0):return s.node(u.MaterialExpressionScalarParameter,parameter_name=n,default_value=v)
    def vector(s,n,c=(0,0,0,1)):return s.node(u.MaterialExpressionVectorParameter,parameter_name=n,default_value=u.LinearColor(*c))
    def custom(s,code,pins,out='CMOT_FLOAT3'):
        a=[]
        for k in pins:
            i=u.CustomInput();i.set_editor_property('input_name',k);a.append(i)
        e=s.node(u.MaterialExpressionCustom,-150,inputs=a,code=code,output_type=getattr(u.CustomMaterialOutputType,out))
        for k,(n,c) in pins.items():assert EDIT.connect_material_expressions(n,c,e,k),k
        return e
    def out(s,n,c,p):assert EDIT.connect_material_property(n,c,p)
    def done(s):EDIT.recompile_material(s.m);assert LIB.save_loaded_asset(s.m,False);return s.m

u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
