import bpy,os
os.chdir(os.path.dirname(os.path.abspath(__file__)));bpy.ops.wm.open_mainfile(filepath=os.path.abspath('mesa-uv.blend'));bpy.context.preferences.filepaths.save_version=0
for k in('Madeira','Metal'):
 m=bpy.data.materials[k];m.name='M_CashTable_'+{'Madeira':'Wood'}.get(k,k);m.use_nodes=True;t=m.node_tree;b=t.nodes['Principled BSDF'];l=t.links.new
 g=bpy.data.node_groups.get('glTF Material Output') or bpy.data.node_groups.new('glTF Material Output','ShaderNodeTree')
 if not g.interface.items_tree:g.interface.new_socket('Occlusion',in_out='INPUT',socket_type='NodeSocketFloat')
 for j,s in enumerate(('BaseColor','Normal','ORM')):
  n=t.nodes.new('ShaderNodeTexImage');n.location=(-800,-320*j);n.image=bpy.data.images.load(os.path.abspath(f'T_CashTable_{ {'Madeira':'Wood'}.get(k,k)}_{s}.png'))
  if j:n.image.colorspace_settings.name='Non-Color'
  n.image.pack()
  if j==0:l(n.outputs[0],b.inputs['Base Color'])
  elif j==1:q=t.nodes.new('ShaderNodeNormalMap');q.location=(-450,-320);l(n.outputs[0],q.inputs[1]);l(q.outputs[0],b.inputs['Normal'])
  else:
   q=t.nodes.new('ShaderNodeSeparateColor');q.location=(-450,-640);l(n.outputs[0],q.inputs[0]);l(q.outputs[1],b.inputs['Roughness']);l(q.outputs[2],b.inputs['Metallic'])
   h=t.nodes.new('ShaderNodeGroup');h.node_tree=g;h.location=(0,-640);l(q.outputs[0],h.inputs[0])
for o in bpy.data.objects:
 while o.data.color_attributes:o.data.color_attributes.remove(o.data.color_attributes[0])
 o.modifiers.new('t','TRIANGULATE').keep_custom_normals=True
bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath('SM_CashTable.blend'))
bpy.ops.export_scene.gltf(filepath=os.path.abspath('SM_CashTable.glb'),export_apply=True,export_tangents=True)
