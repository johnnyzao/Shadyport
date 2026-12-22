"""Run in the private Fit12 Blender scene. All edits die with this process."""
import bpy,sys,math,json
from pathlib import Path
from mathutils import Vector
out=Path(__file__).resolve().parents[3]/'output/raven-makeup-study'
s=bpy.context.scene
cam=s.camera
cam.data.type='ORTHO'
cam.data.ortho_scale=.193
s.render.resolution_x=s.render.resolution_y=480
s.render.resolution_percentage=100
s.render.use_persistent_data=True
s.render.image_settings.file_format='PNG'
s.cycles.samples=6
s.cycles.use_denoising=True
s.cycles.max_bounces=3
s.cycles.device='CPU'
for ob in s.objects:
 if ob.type=='CURVES':ob.hide_render=True
for name in ['Left eye','Right eye']:
 ob=s.objects[name]
 print('Eye center',ob.matrix_world @ (sum((Vector(c) for c in ob.bound_box),Vector())/8),flush=True)
mat=bpy.data.materials['Character surface']
tree=mat.node_tree
nodes=tree.nodes
link=tree.links.new
uv=nodes['Texture Coordinate'].outputs['UV']
off=nodes.new('ShaderNodeVectorMath')
off.operation='SUBTRACT'
off.inputs[1].default_value=(1024/8192,896/4096,0)
link(uv,off.inputs[0])
scale=nodes.new('ShaderNodeVectorMath')
scale.operation='MULTIPLY'
scale.inputs[1].default_value=(8192/2560,2,1)
link(off.outputs[0],scale.inputs[0])
# Blend the PBR study window into the surrounding original Blender skin.
sep=nodes.new('ShaderNodeSeparateXYZ')
link(scale.outputs[0],sep.inputs[0])
def mathnode(op,x,y):
 n=nodes.new('ShaderNodeMath')
 n.operation=op
 for i,v in enumerate([x,y]):
  if isinstance(v,(int,float)):n.inputs[i].default_value=v
  else:link(v,n.inputs[i])
 return n.outputs[0]
u,v=sep.outputs[0],sep.outputs[1]
edge=mathnode('MINIMUM',mathnode('MINIMUM',u,mathnode('SUBTRACT',1,u)),mathnode('MINIMUM',v,mathnode('SUBTRACT',1,v)))
fade=nodes.new('ShaderNodeMapRange')
fade.interpolation_type='SMOOTHERSTEP'
fade.inputs[2].default_value=.103
link(edge,fade.inputs[0])
def patch(old):
 n=nodes.new('ShaderNodeTexImage')
 n.extension='CLIP'
 link(scale.outputs[0],n.inputs[0])
 mix=nodes.new('ShaderNodeMixRGB')
 source=nodes[old].outputs[0]
 for l in list(source.links):link(mix.outputs[0],l.to_socket)
 link(fade.outputs[0],mix.inputs[0])
 link(source,mix.inputs[1])
 link(n.outputs[0],mix.inputs[2])
 return n
color,orm,normal=[patch('Image Texture'+suf) for suf in ('','.001','.002')]
link(nodes['Principled BSDF.001'].outputs[0],nodes['Material Output'].inputs[0])
def setmap(node,f):
 node.image=bpy.data.images.load(str(out/'maps'/(f+'.png')),check_existing=True)
 if node!=color:node.image.colorspace_settings.name='Non-Color'
args=sys.argv[sys.argv.index('--')+1:]
hair='V26' in args
if hair:
 args.remove('V26')
 path=Path(__file__).resolve().parents[1]/'Hair/RavenV26/RavenV26.blend'
 with bpy.data.libraries.load(str(path)) as (src,dst):dst.objects=src.objects
 curves=[ob for ob in dst.objects if ob.type=='CURVES']
 assert len(curves)==1
 for ob in dst.objects:s.collection.objects.link(ob)
 print('V26',len(curves[0].data.curves),flush=True)
for name in args or [*json.loads((out/'measurements.json').read_text()),'Marked','EyeSwap','LipSwap','Tone']:
 idx='1' if name=='Marked' else '2'
 setmap(normal,'Normal'+idx)
 setmap(orm,'Control'+idx)
 setmap(color,name)
 if name!='Marked':
  bpy.data.materials['Cornea and iris.001'].node_tree.nodes['Image Texture'].image=bpy.data.images['Image_0']
 else:
  bpy.data.materials['Cornea and iris.001'].node_tree.nodes['Image Texture'].image=bpy.data.images['Image_1']
 for deg in ([0] if args or name in ('EyeSwap','LipSwap','Tone') else [0,-42,42]):
  a=math.radians(deg)
  target=Vector((0,-.077,1.565))
  cam.location=target+Vector((2*math.sin(a),-2*math.cos(a),0))
  cam.rotation_euler=(target-cam.location).to_track_quat('-Z','Y').to_euler()
  s.render.filepath=str(out/'renders'/f'{name}_{deg}{"_V26" if hair else ""}.png')
  bpy.ops.render.render(write_still=True)


