import bpy,os
bpy.ops.wm.read_factory_settings(use_empty=True)
p=os.path.abspath('../../Assets/Personagens/Modelos/Ladrao1024/')
bpy.ops.import_scene.fbx(filepath=p+'/SK_Ladrao.fbx')
for o in bpy.context.scene.objects:
 print(o.name,o.type,o.dimensions)
 if o.type=='ARMATURE':
  for b in o.data.bones:
   if b.name in ['pelvis','spine_01','upperarm_l','lowerarm_l','hand_l','thigh_l','calf_l','foot_l','head']:print(b.name,b.head_local,b.tail_local)
for m in bpy.data.materials:print(m.name)
for m in bpy.data.materials:
 m.use_nodes=True
 t=m.node_tree
 a=t.nodes.new('ShaderNodeTexImage');a.image=bpy.data.images.load(p+'/T_Ladrao_'+m.name+'_D.png')
 s=t.nodes.get('Principled BSDF')
 t.links.new(a.outputs[0],s.inputs[0]);s.inputs['Metallic'].default_value=0;s.inputs['Roughness'].default_value=.78
bpy.ops.export_scene.gltf(filepath=os.path.abspath('Ladrao.glb'),export_animations=False,export_image_format='JPEG',export_jpeg_quality=90)
