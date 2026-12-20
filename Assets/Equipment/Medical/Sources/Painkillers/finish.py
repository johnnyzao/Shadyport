import bpy as b, os
from pathlib import Path
os.chdir(Path(__file__).parent)
for key in ['pills']:
 b.ops.wm.open_mainfile(filepath=os.path.abspath(key+'-uv.blend'))
 b.context.preferences.filepaths.save_version=0
 mat=b.data.materials.new(key+' • PBR');mat.use_nodes=True
 nt=mat.node_tree;bs=nt.nodes.get('Principled BSDF')
 for j,s in enumerate(['Color','Normal','RM']):
  im=nt.nodes.new('ShaderNodeTexImage');im.location=(-850,-350*j)
  im.image=b.data.images.load(os.path.abspath(key+s+'.png'))
  if j:im.image.colorspace_settings.name='Non-Color'
  im.image.pack()
  link=nt.links.new
  if not j:link(im.outputs[0],bs.inputs['Base Color'])
  elif j==1:
   n=nt.nodes.new('ShaderNodeNormalMap');n.location=(-500,-350);link(im.outputs[0],n.inputs[1]);link(n.outputs[0],bs.inputs['Normal'])
  else:
   n=nt.nodes.new('ShaderNodeSeparateColor');n.location=(-500,-700);link(im.outputs[0],n.inputs[0]);link(n.outputs[1],bs.inputs['Roughness']);link(n.outputs[2],bs.inputs['Metallic'])
 for o in b.context.scene.objects:
  o.data.materials[0]=mat
  o.modifiers.new('Triangular','TRIANGULATE').keep_custom_normals=True
 b.ops.wm.save_as_mainfile(filepath=os.path.abspath(key+'.blend'))
 b.ops.export_scene.gltf(filepath=os.path.abspath(key+'-pbr.glb'),export_apply=True,export_tangents=True)
