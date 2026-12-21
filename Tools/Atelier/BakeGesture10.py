"""Bake the approved Gesture 10 rotations. Run with the UE 5.9 Python commandlet
in Shadyport.uproject, -run=pythonscript -script=<absolute path to this file> -NullRHI.
Reads the four source clips without modifying them. Output order is large, small,
then standing, 12 walking and 18 running phases, 16 gesture and 7 transition keys.
"""
import unreal as u, math, os
from pathlib import Path
out=Path(__file__).resolve().parents[2]/'Source/Shadyport/Visuals/Characters'
V,R=u.Vector,u.Rotator
clip=u.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd')
from math import sin,cos,pi,radians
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

def solve(d,stage):
 # Right hand enters first. Reverse playback releases the left first.
 # Shared trajectory for the two outer contacts of the clay volume.
 x=max(0,(stage-6)/9)
 weight=min(1,stage/6)
 hip=d['pelvis'][0]
 for side,sign in [('r',-1),('l',1)]:
  upper,lower,hand=['%s_%s'%(b,side) for b in ('upperarm','lowerarm','hand')]
  shoulder,base=fk(d,chain[:7]+['clavicle_'+side])
  shoulder=add(shoulder,rot(base,d[upper][0]))
  if side=='r':
   weight=min(1,stage/6)
   wrist=add(hip,(-22+4*x,6+17*x+2*sin(pi*x),7+17*x+3*sin(pi*x)))
  else:
   weight=max(0,min(1,(stage-6)/6))
   weight=weight*weight*(3-2*weight)
   wrist=add(hip,(16.5+3*(1-x),22+9*x,18+7*x))
  target=sub(wrist,shoulder)
  direction=unit(target)
  dist=min(norm(target),54.9)
  pole=(sign*.72,-1,-.3)
  pole=unit(sub(pole,mul(direction,dot(pole,direction))))
  a=norm(d[lower][0]);b=norm(d[hand][0])
  along=(a*a+dist*dist-b*b)/(2*dist)
  arm=add(mul(direction,along),mul(pole,sqrt(max(0,a*a-along*along))))
  fore=sub(mul(direction,dist),arm)
  axis=unit(arm)
  q0=qm(base,rest[upper][1])
  q=qm(align(rot(q0,unit(d[lower][0])),axis),q0)
  tangent=rot(q,(0,sign,0))
  goal=unit(sub(fore,mul(axis,dot(fore,axis))))
  roll=math.degrees(atan2(dot(axis,cross(tangent,goal)),dot(tangent,goal)))
  q=qm(turn(axis,roll),q)
  bend=math.degrees(acos(max(-1,min(1,dot(axis,unit(fore))))))
  h0=fk(rest,chain[:7]+['clavicle_'+side,upper,lower,hand])[1]
  palm=qm(align(rot(h0,(sign,0,0)),unit((-sign*.12,1,-.15+.24*x))),h0)
  if side=='r':right_palm=palm
  else:palm=qm(turn(X,180),right_palm)
  for bone,r in [(upper,qm(inv(base),q)),(lower,turn(Z,bend)),(hand,qm(inv(qm(q,turn(Z,bend))),palm))]:
   setrot(d,bone,blend(d[bone][1],r,weight))
 return hip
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
 target=solve(d,stage)
 return d,target
ends=[sample(u.load_asset('/Game/Characters/Mannequins/Anims/'+name+'/MF_'+name+'_Idle_ADS'),0) for name in ['Rifle','Pistol']]
def endpoint(d,big,x):
 for bone in bones:
  if bone.startswith(('root','pelvis','thigh','calf','foot','ball')):continue
  p,r=d[bone];q,t=ends[0 if big else 1][bone]
  if bone=='spine_01':
   t=qm(inv(fk(d,chain[:2])[1]),fk(ends[0 if big else 1],chain[:3])[1])
  d[bone]=(p,blend(r,t,x))
def small_solve(d,stage):
 # Right arm follows a free elbow arc between relaxed, waist and presentation.
 shoulder,base=fk(d,chain[:-3])
 shoulder=add(shoulder,rot(base,d['upperarm_r'][0]))
 hip=d['pelvis'][0]
 x=max(0,(stage-6)/9)
 weight=min(1,stage/6)
 wrist=add(hip,(-21-5*sin(pi*x)+3*x,1+35*x,10+11*x+6*sin(pi*x)))
 target=sub(wrist,shoulder)
 direction=unit(target)
 dist=min(norm(target),54.9)
 pole=(-.53,-1,.0)
 pole=unit(sub(pole,mul(direction,dot(pole,direction))))
 a=norm(d['lowerarm_r'][0]);b=norm(d['hand_r'][0])
 along=(a*a+dist*dist-b*b)/(2*dist)
 arm=add(mul(direction,along),mul(pole,sqrt(max(0,a*a-along*along))))
 lower=sub(mul(direction,dist),arm)
 # Local -X follows each segment. Rotate the hinge plane around the humerus.
 axis=unit(arm)
 q0=qm(base,rest['upperarm_r'][1])
 q=qm(align(rot(q0,(-1,0,0)),axis),q0)
 tangent=rot(q,(0,-1,0))
 goal=unit(sub(lower,mul(axis,dot(lower,axis))))
 roll=math.degrees(atan2(dot(axis,cross(tangent,goal)),dot(tangent,goal)))
 q=qm(turn(axis,roll),q)
 bend=math.degrees(acos(max(-1,min(1,dot(axis,unit(lower))))))
 for b,r in [('upperarm_r',qm(inv(base),q)),('lowerarm_r',turn(Z,bend)),('hand_r',rest['hand_r'][1])]:
  setrot(d,b,blend(d[b][1],r,weight))
 return wrist

initial=pose
def pose(action,k,n,stage):
 small=stage>=23
 d,_=initial(action,k,n,0 if small else min(15,stage))
 if stage==14:
  # Stagger the final approach to the carry pose as well as the game pose.
  ahead,_=initial(action,k,n,15)
  for b in ['upperarm_r','lowerarm_r','hand_r']:d[b]=ahead[b]
 if small:small_solve(d,15)
 alpha=max(0,min(1,(stage-(22 if small else 15))/7))
 alpha=alpha*alpha*(3-2*alpha)
 if stage==21:
  # Only the left branch completes its arc on the last sample.
  waiting=d.copy()
  endpoint(d,True,1.)
  endpoint(waiting,True,.89)
  for b in bones:
   if b.endswith('_l') and not b.startswith(('thigh','calf','foot','ball')):d[b]=waiting[b]
 elif alpha:endpoint(d,not small,alpha)
 return d,alpha
names=[b for b in bones if not b.startswith(('root','pelvis','thigh','calf','foot','ball'))]
with (out/'ShadyportGesture10Data.inl').open('w',newline='\n') as f:
 f.write('// Gesture 10, UE 5.9. Upper-body tracks in local space except spine_01 (component).\n')
 f.write('static const FName Tracks[]={'+','.join('TEXT("'+b+'")' for b in names)+'};\n')
 f.write('static constexpr int16 Keys[2][31][23]['+str(len(names)*4)+']={\n')
 for small in (False,True):
  f.write('{\n')
  for a,n in enumerate((1,12,18)):
   for k in range(n):
    f.write('{\n')
    for s in range(23):
     if small and s<=15:
      d,_=initial(a,k,n,0)
      small_solve(d,s)
     else:d,_=pose(a,k,n,s+7 if small else s)
     vals=[]
     for b in names:
      q=fk(d,chain[:3])[1] if b=='spine_01' else d[b][1]
      vals.extend(round(x*32767) for x in unit(q))
     f.write('{'+','.join(map(str,vals))+'},\n')
    f.write('},\n')
  f.write('},\n')
 f.write('};\n')
