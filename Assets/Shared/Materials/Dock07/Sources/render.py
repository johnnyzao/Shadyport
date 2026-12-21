import bpy as b,sys,math
from mathutils import Vector
from pathlib import Path
D=Path(__file__).resolve().parent
s=b.context.scene;cam=s.camera
prefs=b.context.preferences.addons['cycles'].preferences;prefs.compute_device_type='OPTIX';prefs.get_devices()
for g in prefs.devices:g.use=g.type=='OPTIX'
s.cycles.samples=12;s.cycles.seed=17
views=[((-4.75,-10.65,2.55),(-.57,-.56,1.9),37),((-4.5,-4.8,1.55),(1,-3.9,0),35),((3.76,-4.4,2.35),(5.5,-.2,2.13),49),((1.27,-4.145,1.32),(-.8,-2.06,.08),44),((-.85,-3.8,1.3),(1.2,-.4,1.2),46),((-5.7,-5.7,4.2),(-3.23,-.5,4.33),48),((6.2,-8.4,1.72),(-1.5,-.65,2.45),30)]
def shoot(i,j):
 pos,t,l=views[j];cam.location=pos;cam.rotation_euler=(Vector(t)-Vector(pos)).to_track_quat('-Z','Y').to_euler();cam.data.lens=l
 s.render.filepath=str(D/f'{i}-{j}.jpg')
 if not Path(s.render.filepath).exists():b.ops.render.render(write_still=True)
for j in range(len(views)):shoot(0,j)
groups={}
for o in s.objects:
 if o.type!='MESH':continue
 k=o.active_material.name;x,y,z=o.location
 if k in ['bin','red'] or (-3.48<x<-1.49 and -1.5<y<-.25 and z<1.35):continue
 if k=='paint' and z<.01:k='stripe'
 if k=='ochre' and z>3.8:k='paint'
 if k=='deck':continue
 if k not in groups:
  a=o.active_material.copy();a.name='D07_'+k;groups[k]=a
 o.data.materials[0]=groups[k]
def build(k,a):
 nt=a.node_tree;nodes=nt.nodes;link=nt.links.new;p=nodes.get('Principled BSDF')
 for n in list(nodes):
  if n!=p and n.type!='OUTPUT_MATERIAL':nodes.remove(n)
 def node(t,x,y):
  n=nodes.new('ShaderNode'+t);n.location=(x,y);return n
 pos=node('NewGeometry',-1900,0).outputs['Position']
 def scale(v,f,y):
  n=node('VectorMath',-1660,y);n.operation='SCALE';link(v,n.inputs[0]);n.inputs['Scale'].default_value=f;return n.outputs[0]
 coord=scale(pos,1/dict(road=3,wall=3,sidewalk=2,gate=2,ochre=.55,stone=.8,glass=1.6,ivory=1.5).get(k,1),300)
 noise=node('TexNoise',-1480,-650);link(pos,noise.inputs[0]);noise.inputs['Scale'].default_value=.48 if k=='road' else 1.65;noise.inputs['Detail'].default_value=6
 ramp=node('ValToRGB',-1200,-660);link(noise.outputs[0],ramp.inputs[0]);e=ramp.color_ramp.elements;e[0].position=.39;e[1].position=.6
 def mix(c,d,f,y,mode='MIX'):
  n=node('MixRGB',-760,y);n.blend_type=mode
  for i,v in enumerate([f,c,d]):
   if hasattr(v,'node'):link(v,n.inputs[i])
   else:n.inputs[i].default_value=v
  return n.outputs[0]
 def tex(t,v,i):
  n=node('TexImage',-1250+i*320,1050-340*['basecolor','roughness','normal','metallic'].index(t))
  src=(D.parent/'rua-vtd' if k in ['road','wall','sidewalk'] else D)/'textures'/f'{k}_{t}.png'
  n.image=b.data.images.load(str(src),check_existing=True);n.projection='BOX';n.projection_blend=.12;link(v,n.inputs[0])
  if t!='basecolor':n.image.colorspace_settings.name='Non-Color'
  return n.outputs[0]
 if k=='road':
  q=node('VectorRotate',-1620,850);q.inputs['Angle'].default_value=1.13;link(scale(pos,.284,690),q.inputs[0]);alt=q.outputs[0]
 def channel(t,i):
  v=tex(t,coord,0)
  return mix(v,tex(t,alt,1),ramp.outputs[0],i) if k=='road' else v
 col=channel('basecolor',1050);rough=channel('roughness',730);normal=channel('normal',410);metal=channel('metallic',100)
 nm=node('NormalMap',-315,-290);link(normal,nm.inputs['Color']);nm.inputs[0].default_value=.65 if k!='glass' else .18;link(nm.outputs[0],p.inputs['Normal']);link(metal,p.inputs['Metallic'])
 tint=node('RGB',-670,-970);tone=mix(col,tint.outputs[0],1.,-300,'MULTIPLY')
 shade=mix(tone,ramp.outputs[0],.22 if k!='road' else .45,-485,'MULTIPLY')
 if k=='glass':
  sep=node('SeparateXYZ',-1420,-1000);link(node('TexCoord',-1650,-1020).outputs['Generated'],sep.inputs[0])
  grad=node('ValToRGB',-1100,-1080);link(sep.outputs[2],grad.inputs[0]);g=grad.color_ramp.elements;g[0].color=(.19,.25,.26,1);g[1].color=(1.8,2.1,2.4,1);g.new(.48).color=(.48,.61,.72,1)
  shade=mix(shade,grad.outputs[0],1.,-810,'MULTIPLY');p.inputs['Coat Weight'].default_value=.48;p.inputs['Coat Roughness'].default_value=.105
 link(shade,p.inputs['Base Color'])
 fac=node('Math',-290,640);fac.operation='MULTIPLY';link(rough,fac.inputs[0]);link(fac.outputs[0],p.inputs['Roughness'])
 return tint.outputs[0],fac.inputs[1]
params={k:build(k,a) for k,a in groups.items()};print('MATERIALS',params.keys(),flush=True)
for i,(wall,accent,road,wet) in enumerate([((1.5,1.34,1.04),(1,1,1),.93,.84),((1.4,.89,.53),(.71,1.1,1.27),1.25,1),((1.02,1.31,1.42),(.54,.91,1.36),.77,.52),((1.72,1.26,.78),(1.7,.74,.36),1.45,.95),((1.16,1.27,1.12),(.45,1.21,.82),.62,.35)],1):
 for k,(t,r) in params.items():
  t.default_value=(*({'wall':wall,'ivory':(1.95,1.78,1.48),'road':(road,)*3,'glass':(1.12,1.24,1.28),'sidewalk':(1.16,1.09,.98)}.get(k,accent if k in ['gate','navy','lamp'] else (1,1,1))),1)
  r.default_value=wet if k in ['road','stone','sidewalk'] else 1
 for j in range(len(views)):
  shoot(i,j)
  if i==1 and j==0:
   b.ops.file.pack_all();b.ops.wm.save_as_mainfile(filepath=str(D/'Doca07.blend'))
