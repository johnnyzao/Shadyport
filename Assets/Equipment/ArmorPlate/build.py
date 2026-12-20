import bpy as b, numpy as np, os, math
from mathutils import Vector
b.ops.wm.read_factory_settings(use_empty=True)
S=b.context.scene
full=os.path.exists('faceC.png')
def material(name,col,p=None):
 m=b.data.materials.new(name);m.use_nodes=True;t=m.node_tree;bs=t.nodes.get('Principled BSDF')
 bs.inputs[0].default_value=(*col,1);bs.inputs['Roughness'].default_value=.78
 def link(a,c):t.links.new(a,c)
 if p and full:
  for i,key in enumerate('CNR'):
   n=t.nodes.new('ShaderNodeTexImage');n.location=(-800,400-i*350);n.image=b.data.images.load(os.path.abspath(p+key+'.png'))
   if i:n.image.colorspace_settings.name='Non-Color'
   out=n.outputs[0]
   if i==0:link(out,bs.inputs[0])
   if i==1:
    a=t.nodes.new('ShaderNodeNormalMap');a.location=(-350,0);link(out,a.inputs['Color']);link(a.outputs[0],bs.inputs['Normal'])
   if i==2:
    a=t.nodes.new('ShaderNodeSeparateColor');a.location=(-350,-350);link(out,a.inputs[0]);link(a.outputs[1],bs.inputs['Roughness']);link(a.outputs[2],bs.inputs['Metallic'])
 return m
fabric=material('Grafite',(.08,)*3,'face');blue=material('Cobalto',(.02,.05,.22),'tab');thread=material('Linha',(.19,)*3);black=material('Pesponto',(.009,)*3)
def mesh(name,v,f,uv,m):
 d=b.data.meshes.new(name);d.from_pydata(np.array(v)*.001,[],f);d.update();o=b.data.objects.new(name,d);S.collection.objects.link(o);d.materials.append(m)
 l=d.uv_layers.new()
 for a in d.loops:l.data[a.index].uv=uv[a.vertex_index]
 for a in d.polygons:a.use_smooth=True
 return o
def bend(x,z):return 18*(z/125)**2+5*z/125+6*(x/100)**2
P=np.array([[-56,125],[56,125],[99,58],[99,-109],[97,-120],[90,-125],[-90,-125],[-97,-120],[-99,-109],[-99,58]],float)
for _ in range(5):P=np.array([a for x,y in zip(P,np.roll(P,-1,0)) for a in [.84*x+.16*y,.16*x+.84*y]])
def ring(r):return P*[1-r/99,1-r/125]
def point(x,z,s,h):return (x,bend(x,z)+s*h,z)
def grid(v,f,n,k,rev=False):
 for j in range(n):
  a=k+j;c=k+(j+1)%n;Q=(a,c,c+n,a+n);f.append(Q[::-1] if rev else Q)
for s in [-1,1]:
 v=[];f=[];uv=[];n=len(P)
 for r,h in [(0,0),(.35,2),(1,4),(2,6),(4,7.3),(6,7.55),(8,7.2),(9,6.6),(10,6),(11,6.7),(12,7)]+[(r,7+.7*(1-r/99)) for r in range(14,99,2)]:
  if v:grid(v,f,n,len(v)-n,s<0)
  for x,z in ring(r):
   w=.55*math.sin(x*1.6+z*.8)*max(0,1-r/12)*max(0,1-min(abs(z-65),abs(z+116),abs(z-116))/13)
   v.append(point(x,z,s,h+w));uv.append(((.25 if s<0 else .75)-s*x/420,.5+z/266))
 k=len(v);v.append(point(0,0,s,7));uv.append((.25 if s<0 else .75,.5))
 for i in range(n):f.append((k-n+i,k-n+(i+1)%n,k)[::s])
 mesh('Frente' if s<0 else 'Verso',v,f,uv,fabric)
def export(name):
 b.ops.export_scene.gltf(filepath=os.path.abspath(name+'.glb'),export_tangents=True,export_yup=True)
if not full:
 export('baseUV')
else:
 path=[(-8,z) for z in range(114,125)]+[(-8*math.cos(a),124+3*math.sin(a)) for a in np.linspace(.08,math.pi-.08,36)]+[(8,z) for z in range(124,54,-1)]
 v=[];uv=[];f=[]
 for j,(y,z) in enumerate(path):
  for i,x in enumerate(np.linspace(-15,15,17)):
   v.append((x,bend(x,min(z,124))+y,z));uv.append((i/16,j/(len(path)-1)))
   a=len(v)-1
   if i*j:f.append((a-18,a-17,a,a-1))
 o=mesh('Fita',v,f,uv,blue);b.context.view_layer.objects.active=o
 for typ in ['SOLIDIFY','BEVEL']:
  mod=o.modifiers.new(typ,typ)
  if typ=='SOLIDIFY':mod.thickness=.00085;mod.offset=1
  else:mod.width=.00035;mod.segments=3
  b.ops.object.modifier_apply(modifier=mod.name)
 def sew(lines,m):
  v=[];f=[];uv=[]
  for A,B in lines:
   A=Vector(A);B=Vector(B);D=(B-A).normalized();u=D.cross(Vector((0,1,0))).normalized();w=D.cross(u)
   for j,t in enumerate([0,.12,.88,1]):
    if j:grid(v,f,6,len(v)-6)
    for i in range(6):
     a=i*math.pi/3;v.append(A.lerp(B,t)+(.25 if j in [1,2] else .105)*(u*math.cos(a)+w*math.sin(a)));uv.append((i/6,t))
  mesh(m.name,v,f,uv,m)
 def dots(p,step):
  d=np.r_[0,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))];t=np.linspace(0,d[-1],round(d[-1]/step)+1)
  def at(x):return [np.interp(x,d,q) for q in np.array(p).T]
  return [(at(a),at(.16*a+.84*c)) for a,c in zip(t,t[1:])]
 L=[]
 for s in [-1,1]:
  p=[point(x,z,s,7.47) for x,z in ring(7.6)];L+=dots(p+p[:1],4.6)
 sew(L,thread)
 X=[(-12,58),(12,58),(12,82),(-12,82)]
 sew(sum([dots([point(x,z,1,8.92) for x,z in [A,B]],2.8) for A,B in zip(X+X[:2],X[1:]+X[:1]+X[2:])],[]),black)
 b.ops.file.pack_all();b.ops.wm.save_as_mainfile(filepath=os.path.abspath('ArmorPlate.blend'));export('ArmorPlate')
