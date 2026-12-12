"""Unreal 5.9 -run=pythonscript. Import the approved Facetas art and synchronized WAV cues."""
import unreal as u
import json
import hashlib
import zipfile
from pathlib import Path
D=Path(__file__).resolve().parents[1]
src=D/'Assets/Facas/Facetas/Modelos/02'
folder='/Game/Fuga/Facetas/Approved'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
def setp(obj,**props):
 for k,value in props.items():obj.set_editor_property(k,value)
 return obj
def make(name,cls,factory):
 path=folder+'/'+name
 return lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,folder,cls,factory())
def palette():
 base=make('M_Facetas',u.Material,u.MaterialFactoryNew)
 edit.delete_all_material_expressions(base)
 setp(base,shading_model=u.MaterialShadingModel.MSM_UNLIT)
 def expr(c,x,y,**kwargs):return setp(edit.create_material_expression(base,c,x,y),**kwargs)
 color=expr(u.MaterialExpressionVectorParameter,-540,0,parameter_name='Color',default_value=u.LinearColor(.3,.4,.5,1))
 kind=expr(u.MaterialExpressionScalarParameter,-540,180,parameter_name='Finish',default_value=1)
 inputs={'NN':expr(u.MaterialExpressionPixelNormalWS,-540,-400),'VV':expr(u.MaterialExpressionCameraVectorWS,-540,-260),'UV':expr(u.MaterialExpressionTextureCoordinate,-540,-130),'Tint':color,'Kind':kind}
 mat=expr(u.MaterialExpressionCustom,-220,0,inputs=[setp(u.CustomInput(),input_name=k) for k in inputs],code=(src/'studio.hlsl').read_text(encoding='utf-8-sig'),output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
 for key,node in inputs.items():assert edit.connect_material_expressions(node,'',mat,key),key
 assert edit.connect_material_property(mat,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 edit.recompile_material(base)
 lib.save_loaded_asset(base,False)
 pal={}
 for name,(h,f) in json.loads((src/'palette.json').read_text()).items():
  mi=make('MI_'+name,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew)
  edit.set_material_instance_parent(mi,base)
  assert edit.set_material_instance_vector_parameter_value(mi,'Color',u.LinearColor(*[(int(h[i:i+2],16)/255)**2.2 for i in [0,2,4]],1.))
  assert edit.set_material_instance_scalar_parameter_value(mi,'Finish',f)
  edit.update_material_instance(mi)
  lib.save_loaded_asset(mi,False)
  pal[name]=mi
 return pal
def import_scene():
 pal=palette()
 for file in sorted(src.glob('*.fbx')):
  task=setp(u.AssetImportTask(),filename=str(file),destination_path=folder,destination_name='SM_'+file.stem,automated=True,save=True,replace_existing=True,replace_existing_settings=True)
  settings=setp(u.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_as_skeletal=False,import_animations=False)
  data=setp(settings.get_editor_property('static_mesh_import_data'),combine_meshes=True,auto_generate_collision=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,generate_lightmap_u_vs=False)
  setp(task,options=settings)
  tools.import_asset_tasks([task])
  mesh=lib.load_asset(folder+'/SM_'+file.stem)
  assert mesh and task.get_objects()
  for i,slot in enumerate(mesh.get_editor_property('static_materials')):
   key=str(slot.get_editor_property('material_slot_name')).split('.')[0]
   mesh.set_material(i,pal[key])
  lib.save_loaded_asset(mesh,False)
  box=mesh.get_bounding_box()
  u.log(f'ART {file.stem} {box.min} {box.max}')
def import_audio():
 base=D/'Assets/Facas/Facetas/Audio'
 sounds=base/'Exports'
 config=json.loads((base/'Direto'/'mix.json').read_text(encoding='utf-8-sig'))
 gain=10**(config['trim_db']/20.)
 expected={k+a for k in ('Vortice','Dueto','Vazante') for a in ('Draw','Inspect')}
 expected.update(k+i for k in ('SwingL','SwingR','Body','Metal','Wood','Stone','Glass') for i in ('1','2'))
 # Verify all 20 sources before touching the first package.
 bank=base/'Direto'/'Facetas03.zip'
 assert hashlib.sha256(bank.read_bytes()).hexdigest()==config['sha256']
 with zipfile.ZipFile(bank) as archive:
  for name in expected:
   assert (sounds/(name+'.wav')).read_bytes()==archive.read('WAV/'+name+'.wav'),name
 for name in sorted(expected):
  file=sounds/(name+'.wav')
  assert file.exists(),file
  task=setp(u.AssetImportTask(),filename=str(file),destination_path=folder+'/Audio',automated=True,save=True,replace_existing=True,replace_existing_settings=True)
  tools.import_asset_tasks([task])
  wave=lib.load_asset(folder+'/Audio/'+name)
  assert isinstance(wave,u.SoundWave),name
  setp(wave,loading_behavior=u.SoundWaveLoadingBehavior.FORCE_INLINE,volume=gain)
  wave.set_sound_asset_compression_type(u.SoundAssetCompressionType.PCM)
  assert lib.save_loaded_asset(wave,False)
  actual=wave.get_editor_property('volume')
  assert abs(actual-gain)<1e-5,name
  u.log(f'FACETAS_WAVE {name} Direto volume={actual:.6f}')
 u.log('FACETAS_AUDIO_OK '+str(len(expected)))
if '-facetasaudioonly' not in u.SystemLibrary.get_command_line().lower().split():
 import_scene()
 u.log('FACETAS_MODELS_OK 5')
import_audio()

