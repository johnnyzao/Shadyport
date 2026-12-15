import unreal as u, math, json
from pathlib import Path
from math import sin,cos,pi,radians
R=u.Rotator
clip=u.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd')
idle=u.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle')
ext=u.AnimPoseExtensions

from math import sqrt,atan2,acos
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,x):return tuple(i*x for i in a)
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def norm(a):return sqrt(dot(a,a))
def unit(a):return mul(a,1/max(1e-8,norm(a)))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def mix(a,b,x):return add(mul(a,1-x),mul(b,x))
def qm(a,b):return add(add(mul(a[:3],b[3]),mul(b[:3],a[3])),cross(a,b))+(a[3]*b[3]-dot(a[:3],b[:3]),)
def inv(q):return mul(q[:3],-1)+(q[3],)
def rot(q,v):return qm(qm(q,v+(0,)),inv(q))[:3]
def turn(axis,deg):
 t=radians(deg)/2
 return mul(axis,sin(t))+(cos(t),)
def blend(a,b,t):return unit(mix(a,mul(b,-1) if dot(a,b)<0 else b,t))
def align(a,b):return unit(cross(a,b)+(1+dot(a,b),))
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
chain='root pelvis spine_01 spine_02 spine_03 spine_04 spine_05 clavicle_r upperarm_r lowerarm_r hand_r'.split()
bones=chain+' neck_01 neck_02 head clavicle_l upperarm_l lowerarm_l hand_l thigh_l calf_l foot_l ball_l thigh_r calf_r foot_r ball_r'.split()
bones.extend(f'{finger}_0{i}_{side}' for side in ['r','l'] for finger in ['index','middle','ring','pinky','thumb'] for i in [1,2,3])
def sample(anim,t):
 pose=ext.get_anim_pose_at_time(anim,t,u.AnimPoseEvaluationOptions())
 d={}
 for b in bones:
  tr=ext.get_bone_pose(pose,b)
  d[b]=(tr.translation.to_tuple(),tr.rotation.to_tuple())
 return d
def fk(d,chain):
 pos,q=(0,0,0),(0,0,0,1)
 for b in chain:
  p,r=d[b]
  pos=add(pos,rot(q,p));q=qm(q,r)
 return pos,q
def adjust(d,b,r):d[b]=(d[b][0],qm(d[b][1],r))
def setrot(d,b,r):d[b]=(d[b][0],r)

rest=sample(idle,0)
runs=[sample(clip,i/30) for i in range(18)]
def pose(action,k,n,stage):
 phase=k/n
 s=2*pi*phase
 d=runs[k].copy() if action==2 else rest.copy()
 if action==2:d['root']=rest['root']
 if action==1:
  # Procedural walk, alternating heels, foot roll and opposite arm swing.
  d['pelvis']=((1.7*sin(s),0,93.1-1.6*cos(2*s)),qm(turn(Z,4*cos(s)),rest['pelvis'][1]))
  for side,sign in [('r',1),('l',-1)]:
   f=s if sign==1 else s+pi
   thigh,calf,foot=['%s_%s'%(x,side) for x in ('thigh','calf','foot')]
   thigh_origin=fk(d,['root','pelvis',thigh])[0]
   lift=max(0,-sin(f))
   target=(-10*sign,25*cos(f),8.6+10*lift**1.5)
   delta=sub(target,thigh_origin)
   direction=unit(delta)
   dist=norm(delta)
   a,b=norm(d[calf][0]),norm(d[foot][0])
   along=(a*a+dist*dist-b*b)/(2*dist)
   pole=unit(sub(Y,mul(direction,dot(Y,direction))))
   thigh_vec=add(mul(direction,along),mul(pole,sqrt(max(0,a*a-along*along))))
   calf_vec=sub(delta,thigh_vec)
   thigh_base=qm(rest['pelvis'][1],rest[thigh][1])
   calf_base=qm(thigh_base,rest[calf][1])
   thigh_q=qm(align(rot(thigh_base,unit(d[calf][0])),unit(thigh_vec)),thigh_base)
   calf_q=qm(align(rot(calf_base,unit(d[foot][0])),unit(calf_vec)),calf_base)
   setrot(d,thigh,qm(inv(d['pelvis'][1]),thigh_q))
   setrot(d,calf,qm(inv(thigh_q),calf_q))
   foot_q=qm(turn(X,-10*lift),qm(calf_base,rest[foot][1]))
   setrot(d,foot,qm(inv(calf_q),foot_q))
   arm='upperarm_'+side
   base=fk(d,chain[:7]+['clavicle_'+side])[1]
   setrot(d,arm,qm(inv(base),qm(turn(X,-18*cos(f)),qm(base,rest[arm][1]))))
 twist,side,bend,delay=[(3,1,6,.10),(6,2,2,.08),(18,3,5,.25)][action]
 for bone,offset,factor in [('spine_03',0,1),('spine_05',.35,.32),('neck_01',.7,-.78)]:
  angle=s-2*pi*delay*offset
  adjust(d,bone,R(factor*twist*sin(angle),factor*side*cos(angle),factor*bend*(1+.45*sin(2*angle))).quaternion().to_tuple())

 return d

def export(action,n):
 frames=[]
 for k in range(n):
  d=pose(action,k,n,0)
  p=ext.get_anim_pose_at_time(idle,0,u.AnimPoseEvaluationOptions())
  frame={}
  chains=[chain[:7]+['neck_01','neck_02','head']]
  for side in ['l','r']:
   chains.append(chain[:7]+[a+'_'+side for a in ['clavicle','upperarm','lowerarm','hand']])
   chains.append(['root','pelvis']+[a+'_'+side for a in ['thigh','calf','foot','ball']])
  for path in chains:
   for j,b in enumerate(path[1:],1):
    if b in frame:continue
    ref=ext.get_ref_bone_pose(p,b,u.AnimPoseSpaces.WORLD)
    loc,q=fk(d,path[:j+1])
    x,y,z,w=qm(q,inv(ref.rotation.to_tuple()))
    frame[b]=[round(v,7) for v in (-x,-z,-y,w)]
    if b=='pelvis':
     x,y,z=loc
     frame['hip']=[x/100,z/100,y/100]
  frames.append(frame)
 return frames
Path(__file__).with_name('ciclos.json').write_text(json.dumps({'lastro':export(0,84),'eco':export(2,18),'andar':export(1,48)},separators=(',',':')))
