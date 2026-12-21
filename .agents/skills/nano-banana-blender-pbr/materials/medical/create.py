import bpy as b, os,time
from math import *
from pathlib import Path
os.chdir(Path(__file__).parent)
R=(.44,.029,.026);D=(.024,.025,.033);W=(.86,.84,.79);O=(.89,.215,.025);S=(.21,.2,.18);A=(.33,.075,.018);B=(.032,.094,.38);P=(.84,.77,.62)
def start(id):
 global out,name,tm
 tm=time.perf_counter();name=id;out=[]
 b.ops.wm.read_factory_settings(use_empty=True)
def end():
 Path(name+'.bob').write_text('\n'.join(out)+'\n')
 b.context.preferences.filepaths.save_version=0
 b.ops.wm.save_as_mainfile(filepath=os.path.abspath(name+'.blend'))
 b.ops.export_scene.gltf(filepath=os.path.abspath(name+'-blender.glb'),export_apply=True)
 print(name,time.perf_counter()-tm)
def arc(x,y,r,a,d,n=12):
 return [(x+r*cos(radians(a+d*i/n)),y+r*sin(radians(a+d*i/n))) for i in range(n+1)]
def rect(w,h,r):
 return sum([arc(i*(w/2-r),j*(h/2-r),r,k*90,90,8) for k,(i,j) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)])],[])
def nums(p):return '('+', '.join(str(round(x,6)) for x in p)+')'
def make(tag,c,p,h,x=0,y=0,z=0,e=0,rx=0,rz=0,hole=None):
 n=len(p);q=p+(hole or []);l=len(q)
 v=[(u/1000,w/1000,t*h/2000) for t in [-1,1] for u,w in q]
 f=[]
 for i in range(n):
  j=(i+1)%n;f.append((i,j,j+l,i+l))
  if hole:f.extend([(j+n,i+n,i+n+l,j+n+l),(i+l,j+l,j+n+l,i+n+l),(j,i,i+n,j+n)])
 if not hole:f.extend([tuple(reversed(range(n))),tuple(range(n,2*n))])
 mesh=b.data.meshes.new(tag);mesh.from_pydata(v,[],f);mesh.update()
 ob=b.data.objects.new(tag,mesh);b.context.collection.objects.link(ob)
 ob.location=(x/1000,y/1000,z/1000);ob.rotation_euler=(radians(rx),0,radians(rz))
 mat=b.data.materials.get(str(c)) or b.data.materials.new(str(c))
 mat.diffuse_color=(*c,1);mat.roughness=rough=.32 if c in [A,S] else .46 if c in [R,O] else .57
 mat.metallic=metal=.68 if c==S else 0
 mesh.materials.append(mat)
 if e:
  m=ob.modifiers.new('Round','BEVEL');m.width=e*.87/1000;m.segments=5;m.harden_normals=True
 for a in mesh.polygons:a.use_smooth=True
 ob.modifiers.new('Normals','WEIGHTED_NORMAL')
 def pts(a):return '['+','.join(map(nums,a))+']'
 cut=',holes=['+pts(hole)+']' if hole else ''
 expr=f'extrude2d({pts(p)},{-h/2},{h/2}{cut})'
 if e:expr+=f' | bevel(all,{e},segs=4)'
 out.append(f'{tag}{len(out)} = {expr} | smooth() | rot({rx},0,{rz}) | move{nums((x,y,z))} | scale(0.001) | mat(color={c},roughness={rough},metallic={metal})')
def box(tag,c,w,d,h,r,*args,**kw):make(tag,c,rect(w,d,r),h,*args,**kw)
def disc(tag,c,r,h,*args,**kw):make(tag,c,arc(0,0,r,0,360,80)[:-1],h,*args,**kw)
start('kit')
box('Base',R,316,222,70,26,z=-19,e=10)
box('Lid',R,320,226,40,28,z=32,e=13)
for z,c,h in [(10,R,8),(15,D,3),(20,R,8)]:box('Seal',c,324,230,h,29,z=z,e=1)
box('Border',R,298,205,3,20,z=52,e=.5,hole=rect(237,152,11))
cross=[(-15,-45),(15,-45),(15,-15),(45,-15),(45,15),(15,15),(15,45),(-15,45),(-15,15),(-45,15),(-45,-15),(-15,-15)]
# raised face around recessed inlay
for i in [-1,1]:
 box('Panel',R,236,30,2,3,0,i*60,52.4,.36)
 box('Panel',R,72,92,2,2,i*81,0,52.4,.36)
 for j in [-1,1]:box('Panel',R,30,30,2,1,i*30,j*30,52.4,.36)
make('Inlay',W,cross,1,z=52)
for i in [-1,1]:
 for j in [-1,1]:
  for z,h in [(40,29),(-41,26)]:
   box('Boot',D,54,54,h,17,i*134,j*88,z, min(10,h/2-1))
   disc('Bolt',S,2.7,1,i*128,j*115,z,0,90)
   disc('Socket',D,1.3,1,i*128,j*115.3,z,0,90)
  disc('Bolt',S,2.7,1,i*128,j*90,54.5)
  disc('Socket',D,1.2,1,i*128,j*90,54.8)
  box('Guard',R,3,35,100,1,i*91+j*15,-103,2,1)
  box('Rail',R,3.5,39,4,1,i*91+j*15,-87,52,.65)
 x=i*91
 box('Latch',O,25,11,24,3,x,-116,24,2)
 box('Tongue',O,13,10,37,2,x,-117,2,1.5)
 box('Clip',O,24,10,26,2,x,-115,-5,2)
 box('Pad',O,14,6,23,2,x,-120,-10,1)
 for z in [-6,-10,-14]:box('Grip',O,11,2,1.4,.5,x,-123,z,.4)
 for j in [-1,1]:disc('Pin',S,1,1,x+9*j,-120,4,0,90)
 box('Mount',R,23,14,19,3,53*i,-117,-2,2)
 disc('Pivot',S,5,25,53*i,-124,-3,.5,90,90)
 for j in range(-2,3):disc('Spring',D,5.3,1,53*i+j*2,-124,-3,.2,90,90)
 box('Hinge',R,41,17,18,6,i*91,112,15,3)
disc('Valve',D,10,5,0,-113,-4,1,90)
disc('Plug',S,7,5,0,-114,-4,.8,90)
path=[(-63,3),(-63,-19)]+arc(-42,-19,21,180,90)[1:]+arc(42,-19,21,270,90)+[(63,3),(46,3)]+arc(38,-16,8,0,-90)+arc(-38,-16,8,270,-90)+[(-46,3)]
make('Handle',D,path,14,0,-130,0,2.6,90)
for x in [-24,-8,8,24]:box('Ribs',D,8,16,18,3,x,-130,-32,2)
end()
start('pills')
disc('Amber',A,25,70,z=-10,e=4)
disc('Neck',A,23,7,z=25,e=1)
disc('Band',W,29,3,z=24,e=.6)
disc('Cap',W,27.7,15,z=32,e=1.2)
disc('Top',W,26,3,z=40,e=.6)
disc('Rim',W,25.9,1.2,z=41.5,e=.24,hole=arc(0,0,22.5,0,360,80)[:-1])
for i in range(48):
 a=i*pi/24
 box('Knurl',W,1.65,1.55,12.9,.55,27.65*sin(a),-27.65*cos(a),31.9,.46,0,i*7.5)
def wrap(tag,c,r,h,z):
 make(tag,c,arc(0,0,r,-225,188,100)+arc(0,0,r-.25,-37,-188,100),h,z=z)
wrap('Paper',P,25.32,44,-9)
wrap('Stripe',B,25.42,6,7)
# diagonal capsule mapped onto cylindrical surface in narrow vertical facets
def emblem(c,r,lo,hi,width):
 pts=arc(hi,0,width,-90,180,48)+arc(lo,0,width,90,180,48)
 pts=[((x-y)/sqrt(2),(x+y)/sqrt(2)-12) for x,y in pts]
 for m in range(36):
  left=min(x for x,y in pts);right=max(x for x,y in pts)
  t=left+(right-left)*(m+.5)/36;w=(right-left)/36
  ys=[y+(t-x)*(v-y)/(u-x) for (x,y),(u,v) in zip(pts,pts[1:]+pts[:1]) if min(x,u)<=t<max(x,u)]
  a=t/25.32
  make('Ink',c,[(-w*.51,-.08),(w*.51,-.08),(w*.51,.08),(-w*.51,.08)],max(ys)-min(ys),r*sin(a),-r*cos(a),sum(ys)/2,0,0,degrees(a))
emblem(B,25.37,-7.5,7.5,5.8)
emblem(P,25.46,-7.5,-4.5,4.45)
emblem(W,25.55,2,8,.65)
end()

