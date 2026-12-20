import bpy as B,json,random
from math import *
from pathlib import Path
P=Path.cwd()
def clear():B.ops.wm.read_factory_settings(use_empty=True)
def export(name):B.ops.export_scene.gltf(filepath=str(P/name),export_format='GLB',export_tangents='pbr' in name,export_apply=True,export_yup=True)
clear()
src=P/'../../Assets/Equipamento/Seringa'
B.ops.import_scene.fbx(filepath=str(src/'SM_Seringa.fbx'))
pal=json.loads((src/'paleta.json').read_text())
for o in B.context.scene.objects:
 print(o.name,o.dimensions[:],o.rotation_euler[:])
 for m in o.data.materials:
  print(m.name);m.use_nodes=True;m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(*pal[m.name],1)
export('seringa-blender.glb')
clear()
def mat(name,c,r=.25,metal=0,alpha=1):
 m=B.data.materials.new(name);m.use_nodes=True;t=m.node_tree;p=t.nodes.get('Principled BSDF').inputs
 for k,v in [('Base Color',(*c,1)),('Roughness',r),('Metallic',metal),('Alpha',alpha)]:p[k].default_value=v
 if alpha<1:m.surface_render_method='BLENDED';m.use_backface_culling=True
 if metal:
  def tex(f,y):
   n=t.nodes.new('ShaderNodeTexImage');n.location=(-950,y);n.image=B.data.images.load(str(P/(f+'.png')),check_existing=True)
   if f in ['normal','rm']:n.image.colorspace_settings.name='Non-Color'
   return n.outputs[0]
  def node(k,y):
   n=t.nodes.new('ShaderNode'+k);n.location=(-470,y);return n
  t.links.new(tex('brass' if name=='Champagne' else 'iron',420),p['Base Color'])
  n=node('SeparateColor',50);t.links.new(tex('rm',50),n.inputs[0]);t.links.new(n.outputs[1],p['Roughness']);t.links.new(n.outputs[2],p['Metallic'])
  n=node('NormalMap',-350);t.links.new(tex('normal',-350),n.inputs[1]);t.links.new(n.outputs[0],p['Normal'])
 if name in ['Glass','Amber']:
  n=t.nodes.new('ShaderNodeTexImage');n.location=(-660,400);n.image=B.data.images.load(str(P/('silica.png' if name=='Glass' else 'honey.png')))
  t.links.new(n.outputs[0],p['Base Color'])
  if name=='Glass':t.links.new(n.outputs[1],p['Alpha'])
 return m
gold=mat('Champagne',(1,.61,.195),metal=1);steel=mat('Inox',(.78,.83,.94),metal=1);black=mat('Nitrile',(.018,.014,.017),.51);ink=mat('Scale',(.005,.007,.012),.55);glass=mat('Glass',(.49,.69,.88),.09,0,.19);oil=mat('Amber',(1,.26,.012),.16,0,.93);air=mat('Air',(1,.72,.26),.08,0,.42)
def mesh(name,verts,faces,m,uvs=None):
 me=B.data.meshes.new(name);me.from_pydata([tuple(i*.001 for i in v) for v in verts],[],faces);me.update();me.materials.append(m);o=B.data.objects.new(name,me);B.context.collection.objects.link(o)
 if uvs:
  u=me.uv_layers.new()
  for f,coords in zip(me.polygons,uvs):
   f.use_smooth=True
   for i,co in zip(f.loop_indices,coords):u.data[i].uv=co
 return o
def lat(name,m,rows,n=96,arc=tau,start=0,cut=False):
 v=[];f=[];uv=[]
 for j,(z,r) in enumerate(rows):
  for i in range(n+1):
   a=start+arc*i/n;v.append((r*cos(a),r*sin(a),z+(2.6*(1-sin(a)) if cut and j in [0,1,4] else 0)))
   if i*j:
    k=len(v)-1;f.append((k-n-2,k-n-1,k,k-1));uv.append([((i-1)/n,(j-1)/(len(rows)-1)),(i/n,(j-1)/(len(rows)-1)),(i/n,j/(len(rows)-1)),((i-1)/n,j/(len(rows)-1))])
 return mesh(name,v,f,m,uv)
def band(m,z,h,r,b=.14,name='Ring'):
 return lat(name,m,[(z,.001),(z,r-b),(z+b*.3,r-b*.3),(z+b,r),(z+h-b,r),(z+h-b*.3,r-b*.3),(z+h,r-b),(z+h,.001)])
def grip(z,h,r,n):
 band(gold,z,h,r-.16,.22,'Collar')
 v=[];f=[];u=[]
 for j in range(6):
  for i in range(n):
   a=(i+.5*(j%2))*tau/n;k=len(v)
   for x,y,d in [(-.5,0,0),(0,-1,0),(.5,0,0),(0,1,0),(0,0,.26)]:
    t=a+x*tau/n;v.append(((r-.18+d)*cos(t),(r-.18+d)*sin(t),z+.23+(j+1+y)*(h-.46)/7))
   for q in range(4):f.append((k+q,k+(q+1)%4,k+4));u.append([(i/n,j/6),((i+1)/n,j/6),((i+.5)/n,(j+1)/6)])
 o=mesh('Diamond knurl',v,f,gold,u)
 for p in o.data.polygons:p.use_smooth=False
lat('Cannula',steel,[(-68,.62),(-68,1.08),(-37,1.08),(-37,.62),(-68,.62)],64,cut=True)
lat('Hub',gold,[(-38,1),(-38,3.55),(-37.7,3.95),(-31.5,6.2),(-31,6.2)])
grip(-32,3.7,9.9,92)
lat('Glass',glass,[(-28.5,8),(-28.5,8.75),(-28,9.08),(-27.6,9.16),(34,9.16),(34.5,8.9),(34.5,8.3),(34,8.22),(-28.5,8.22)])
lat('Serum',oil,[(-28,.001),(-28,7.8),(-27.5,8.08),(11,8.08),(11.8,8.03),(11.3,7.8),(10.9,7.4),(10.7,6.8),(10.55,5),(10.53,.001)])
random.seed(4)
for i in range(19):
 r=random.uniform(.12,.6);a=random.uniform(-2.8,-.4);z=random.uniform(-22,10)
 B.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=10,radius=r*.001,location=(.007*cos(a),.007*sin(a),z*.001));o=B.context.object;o.name='Bubble';o.data.materials.append(air);B.ops.object.shade_smooth()
for i in range(31):
 z=-20+i*1.04;w=.49 if i%10==0 else .29
 lat('Scale',ink,[(z,9.19),(z+w,9.19)],20,1.09 if i%10==0 else .46 if i%5==0 else .265,-1.34)
band(gold,12,1.8,8.16);band(black,13.8,6.1,8.02)
for z in [14.2,16.3,18.4]:band(black,z,.96,8.21,.2)
band(steel,19.9,1,7.93);band(steel,20,43.8,3.24,.24,'Piston')
band(gold,34,4,10.05,.35);band(gold,38,3.2,18.7,.37,'Flange')
grip(63,4.35,10.75,100)
B.ops.mesh.primitive_cylinder_add(vertices=96,radius=.01035,depth=.0007,location=(0,0,.06765));o=B.context.object;o.name='Thumb';o.data.materials.append(gold)
for x,y in [(11,3.3),(3.3,11)]:
 B.ops.mesh.primitive_cube_add(size=1,location=(0,0,.068));c=B.context.object;c.dimensions=(x*.001,y*.001,.00075);B.ops.object.transform_apply(location=False,rotation=False,scale=True)
 o=B.data.objects['Thumb'];mod=o.modifiers.new('Engrave','BOOLEAN');mod.object=c;mod.operation='DIFFERENCE';B.context.view_layer.objects.active=o;B.ops.object.modifier_apply(modifier=mod.name);B.data.objects.remove(c,do_unlink=True)
o.modifiers.new('Triangulate','TRIANGULATE')
for x,y in [(10.94,3.24),(3.24,10.94)]:
 B.ops.mesh.primitive_cube_add(size=1,location=(0,0,.06768));c=B.context.object;c.dimensions=(x*.001,y*.001,.00011 if x>y else .00012);c.name='Inlay';c.data.materials.append(mat('Patina',(.105,.05,.009),.58))
B.ops.file.pack_all();B.ops.wm.save_as_mainfile(filepath=str(P/'seringa.blend'));export('seringa-pbr.glb')




