import {T,V,Q,bones,pos,quat,orient,model,scene,clamp,smooth} from './motor.js'
import {catalog,makeObjects} from './modelos.js'
const read=async n=>{let r=await fetch('itens/'+n+'.json');if(!r.ok)throw Error(n);return r.json()}
const [main,extra,models,grips]=await Promise.all([read('poses'),read('extra'),makeObjects(),read('grips')])
export const clips={...main.clips,...extra.clips}
const vector=([x,y,z])=>V(x,z,y).multiplyScalar(.01)
const rotation=(a,i=0)=>Q().set(-a[i],-a[i+2],-a[i+1],a[i+3]).normalize()
const scale=a=>V(a[7],a[9],a[8])
const channels=Object.keys(main.bind).filter(n=>bones[n]&&!/^(thigh|calf|pelvis)/.test(n))
const inv=Object.fromEntries(['pelvis',...channels].map(n=>[n,rotation(main.bind[n]).invert()]))
const chain=['pelvis','spine_01','spine_02','spine_03','spine_04','spine_05','clavicle_r','upperarm_r','lowerarm_r','hand_r']
const hand=bones.hand_r
function decoded(f){
 if(f.pose)return f.pose
 const q={}
 for(const n of ['pelvis',...channels])q[n]=rotation(f.bones[n]).multiply(inv[n]).normalize()
 // World-space joint rotations define rigid offsets from the reference skeleton.
 // Convert the prop to the wrist before any blending, including a reversal.
 let p=vector(f.pelvisPos)
 for(let i=1;i<chain.length;i++){
  const prev=chain[i-1]
  p.add(bones[chain[i]].p.clone().sub(bones[prev].p).applyQuaternion(q[prev]))
 }
 const inverse=q.hand_r.clone().invert()
 return f.pose={q,p:vector(f.item).sub(p).applyQuaternion(inverse),r:inverse.multiply(rotation(f.item)),s:scale(f.item),visible:f.visible,parts:f.parts}
}
function combine(a,b,u){
 if(!a||u>=1)return b
 if(!b||u<=0)return a
 const q={}
 for(const n of channels)q[n]=a.q[n].clone().slerp(b.q[n],u)
 const f=u<.5?a:b
 return {q,p:a.p.clone().lerp(b.p,u),r:a.r.clone().slerp(b.r,u),s:a.s.clone().lerp(b.s,u),visible:f.visible,parts:f.parts}
}
const mod=(a,b)=>((a%b)+b)%b
function sample(rows,t){
 const x=clamp(t/rows.at(-1).time)*(rows.length-1)
 const i=Math.min(rows.length-2,Math.floor(x))
 const mix=combine(decoded(rows[i]),decoded(rows[i+1]),x-i)
 const A=rows[i].parts,B=rows[i+1].parts
 if(Object.keys(A).length&&Object.keys(B).length) return {...mix,parts:{...mix.parts},segment:[A,B,x-i]}
 return mix
}
function loop(rows,t,duration){return sample(rows,mod(t-rows[0].phase,duration))}
// Zero-phase circular filter, evaluated once per captured gait. Keep the
// unfiltered capture intact, and retain its original speed limiter for the untouched right arm.
const stableLoops=new WeakMap()
function steady(rows,t,duration){
 const raw=loop(rows,t,duration)
 if(!stableLoops.has(rows)){
  const N=Math.round(duration*60),samples=Array.from({length:N},(_,i)=>decoded(rows[i]))
  const filtered=channels.filter(n=>n.endsWith('_l'))
  const tracks=[]
  for(let i=0;i<N;i++){
   const frame={}
   for(const n of filtered){
    const ref=samples[i].q[n],sum=Q().set(0,0,0,0)
    const gain=n==='clavicle_l'?.40:n.includes('upperarm')?.54:.64
    for(let j=0;j<N;j++){
     const x=Math.min(Math.abs(i-j),N-Math.abs(i-j)),q=samples[j].q[n]
     const w=(ref.dot(q)<0?-1:1)*((1-gain)/N+gain*Math.exp(-x*x/16)/(Math.sqrt(16*Math.PI)))
     sum.set(sum.x+w*q.x,sum.y+w*q.y,sum.z+w*q.z,sum.w+w*q.w)
    }
    frame[n]=sum.normalize()
   }
   tracks.push(frame)
  }
  stableLoops.set(rows,{tracks,filtered})
 }
 const {tracks,filtered}=stableLoops.get(rows),x=mod(t-rows[0].phase,duration)/duration*tracks.length,i=Math.floor(x)
 const copy={...raw,q:{...raw.q}}
 copy.raw=raw
 for(const n of filtered){
  copy.q[n]=tracks[i][n].clone().slerp(tracks[(i+1)%tracks.length][n],x-i)
 }
 return copy
}
const group=new T.Group();scene.add(group)
const layers=new Map()
let current='',object,previous=null,lastOutput=null,reference=null
function show(item,pose,enabled){
 if(current!==item.id){
  current=item.id;group.clear();layers.clear()
  object=models.objects[item.id]
  if(object)group.add(object)
 }
 group.visible=!!(object&&enabled)
 if(!group.visible)return
 if(item.clip==='bag'){
  group.position.copy(pos(hand.o)).add(V(-.06,-.195,0));group.quaternion.identity();group.scale.setScalar(.68);return
 }
 const delta=quat(hand.o).multiply(hand.q.clone().invert()).normalize()
 const grip=grips[item.clip]
 if(grip){
  const wrist=delta.multiply(rotation(main.bind.hand_r))
  group.position.copy(pos(hand.o)).add(vector(grip).applyQuaternion(wrist))
  group.quaternion.copy(wrist).multiply(rotation(grip,3));group.scale.copy(scale(grip))
 }else{
  group.position.copy(pos(hand.o)).add(pose.p.clone().applyQuaternion(delta))
  group.quaternion.copy(delta).multiply(pose.r);group.scale.copy(pose.s)
 }
 for(const node of layers.values())node.visible=false
 object.visible=pose.visible
 for(const [key,a] of Object.entries(pose.parts)){
  const name=key.replace(/_\d+$/,'')
  if(!models.parts[name])continue
  if(!layers.has(key)){let node=models.parts[name].clone();layers.set(key,node);group.add(node)}
  const node=layers.get(key)
  node.visible=true;node.position.copy(vector(a));node.quaternion.copy(rotation(a,3));node.scale.copy(scale(a))
  if(pose.segment){
   const [A,B,u]=pose.segment
   if(A[key]&&B[key]){
    node.position.copy(vector(A[key])).lerp(vector(B[key]),u)
    node.quaternion.copy(rotation(A[key],3)).slerp(rotation(B[key],3),u)
    node.scale.copy(scale(A[key])).lerp(scale(B[key]),u)
   }
  }
 }
}
// Two-link reach for the free left hand. Work after the captured pose and
// preserve the original right side, spine, lower body and occupied gestures.
const rest=(a,b)=>bones[b].p.clone().sub(bones[a].p)
const upper=rest('upperarm_l','lowerarm_l'),fore=rest('lowerarm_l','hand_l')
const along=rest('hand_l','middle_01_l'),across=rest('pinky_01_l','index_01_l')
const normal=along.clone().cross(across).normalize()
const frame=(a,b)=>{
 const x=a.clone().normalize(),z=x.clone().cross(b).normalize(),y=z.clone().cross(x)
 return Q().setFromRotationMatrix(new T.Matrix4().makeBasis(x,y,z))
}
const handBase=frame(along,normal).invert()
const upperBase=frame(upper,fore).invert()
const foreBase=frame(fore,normal).invert()
const freeBones=channels.filter(n=>n.endsWith('_l'))
// Periodic cubic B-spline. Each row is an original control pose at 1/12
// of the approved Eco cycle. Projection and flexion are independent:
// upper arm pitch, elbow x, forearm pitch, wrist x, scapular turn,
// hand roll, wrist flexion, finger closure. Angles in radians, x in metres.
const pumpKeys=[
 [-.58,.320,1.30,.225,-.12,.50,-.11,.48],
 [-.28,.302,1.46,.163,-.02,.37,-.10,.59],
 [ .01,.265,1.83,.123, .16,.23,-.03,.72],
 [ .19,.245,2.24,.088, .24,.13, .07,.81],
 [ .22,.239,2.25,.082, .22,.14, .12,.89],
 [ .09,.247,1.91,.146, .14,.23, .06,.77],
 [-.115,.260,1.46,.210, .02,.37,-.01,.61],
 [-.425,.284,1.085,.259,-.10,.48,-.08,.49],
 [-.83,.304, .87,.288,-.21,.56,-.12,.40],
 [-1.12,.315, .79,.299,-.26,.55,-.10,.38],
 [-1.02,.316, .94,.291,-.27,.55,-.07,.40],
 [-.82,.313,1.13,.263,-.22,.55,-.08,.46]
]
// Sprint covers the same stride in fewer frames. Slightly soften only
// the high-frequency changes of direction at that cadence.
const sprintKeys=pumpKeys.map((row,i)=>row.map((v,j)=>
 .76*v+.12*(pumpKeys[mod(i-1,12)][j]+pumpKeys[mod(i+1,12)][j])))
function pumpAt(u,sprint){
 const blend=smooth(sprint)
 const t=mod(u,1)*pumpKeys.length,i=Math.floor(t),x=t-i
 const k=[(1-x)**3,4-6*x*x+3*x**3,1+3*x+3*x*x-3*x**3,x**3]
 return pumpKeys[0].map((_,c)=>k.reduce((a,b,j)=>{
  const row=mod(i+j-1,pumpKeys.length)
  return a+b*T.MathUtils.lerp(pumpKeys[row][c],sprintKeys[row][c],blend)/6
 },0))
}
const axisTurn=(q,along,radians)=>Q().setFromAxisAngle(along.clone().normalize(),radians).multiply(q)
function freeArm(s,clip,dt){
 // The contact is unchanged. The longer return to the belt starts only
 // once the original captured contact has finished.
 const remain=s.reload<0?Infinity:clip.reload.at(-1).time-s.reload
 if(s.reload>=.105&&remain>=.135){
  s.exitPose={q:freeBones.map(n=>quat(bones[n].o)),age:0,item:s.held}
 }else if(s.reload>=0&&s.reload<.105)s.exitPose=null
 else if(s.exitPose){
  s.exitPose.age+=dt
  if(s.exitPose.age>=.235||s.held!==s.exitPose.item)s.exitPose=null
 }
 const tail=s.exitPose&&s.exitPose.age>0?s.exitPose:null
 const weight=smooth((s.equip-.65)/.35)*(1-s.focus)
 const load=tail?0:s.reload<0?0:smooth(s.reload/.105)*smooth(remain/.135)
 const w=weight*(1-load)
 if(w<1e-6)return
 const prev=w<1?freeBones.map(n=>quat(bones[n].o)):null
 const center=pos(bones.pelvis.o),belt=pos(bones.spine_02.o)
 const flow=s.walkWeight
 const beat=flow*Math.sin(2*Math.PI*s.armClock)
 const run=smooth(s.runDrive),walk=smooth(s.walkDrive)
 const swing=run+walk
 const tau=2*Math.PI
 // The upper arm leads the wrist. The hand passes the hip behind the
 // left knee's forward swing, then rises as the opposite knee advances.
 const g=tau*(s.walkPhase-.52)
 const [lead,elbowX,trail,handX,turn,roll,bend,grip]=pumpAt(s.runPhase+.032,s.sprintSoft),pendulum=Math.cos(g)
 const clav=rest('clavicle_l','upperarm_l')
 const clavDir=V(1,-.31+.023*beat,.25-.17*flow+.05*beat).normalize()
 // Steer the clavicle from the actual moving sternum while keeping its
 // anatomical length. Compensate for small vertical and fore/aft bob.
 const anchor=pos(bones.clavicle_l.o).sub(center)
 const dy=.433+.005*turn-anchor.y,dz=.098+.18*turn-anchor.z
 const runningClav=V(Math.sqrt(Math.max(.001,rest('clavicle_l','upperarm_l').lengthSq()-dy*dy-dz*dz)),dy,dz).normalize()
 if(swing>0)clavDir.multiplyScalar(1-swing)
  .addScaledVector(runningClav,run)
  .addScaledVector(V(1,-.30,.035+.13*Math.cos(g+.25)).normalize(),walk).normalize()
 orient('clavicle_l',Q().setFromUnitVectors(clav.normalize(),clavDir))
 const shoulder=pos(bones.upperarm_l.o)
 const wrist=center.clone().lerp(belt,.55).add(V(.188+.004*beat,.063+.012*flow+.007*beat,.086+.012*flow+.005*beat))
 const axis=wrist.clone().sub(shoulder),d=axis.length();axis.normalize()
 const a=upper.length(),b=fore.length(),h=(a*a-b*b+d*d)/(2*d)
 const pole=V(.50,-.28,-1)
 pole.addScaledVector(axis,-pole.dot(axis)).normalize()
 const elbow=shoulder.clone().addScaledVector(axis,h).addScaledVector(pole,Math.sqrt(Math.max(0,a*a-h*h)))
 const arm=elbow.clone().sub(shoulder),sleeve=wrist.clone().sub(elbow)
 // Blend fully constructed segment frames. Mixing the palm normal with
 // a changing forearm direction before orthogonalization can collapse
 // the frame at walk-in, causing a sudden roll of the hand.
 const limb=(u,f,p,tip,twist=0)=>[
  frame(u,f).multiply(upperBase),
  frame(f,p).multiply(foreBase),
  axisTurn(frame(tip,p).multiply(handBase),tip,twist)
 ]
 const settled=limb(arm,sleeve,V(-.12,-1,0),sleeve.clone().normalize().lerp(V(-.75,-.30,.53),.33).normalize())
 if(swing>0){
  const vector=(theta,x)=>V(x,-Math.cos(theta),Math.sin(theta)).normalize()
  const link=(pitch,dx,length)=>{
   const x=T.MathUtils.clamp(dx/length,-.9,.9),radius=Math.sqrt(1-x*x)
   return V(x,-radius*Math.cos(pitch),radius*Math.sin(pitch))
  }
  const lateral=shoulder.x-center.x
  const shoulderRef=.167+.020*Math.cos(2*Math.PI*(s.runPhase-.24))
  const gaitArm=link(lead,elbowX-.65*lateral-.35*shoulderRef,a)
  const gaitFore=link(trail,handX-elbowX,b)
  const palm=V(-Math.cos(roll),-Math.sin(roll),0)
  const tip=gaitFore.clone().applyAxisAngle(gaitFore.clone().cross(palm).normalize(),bend)
  const running=limb(gaitArm,gaitFore,palm,tip,(roll-.31)*.39)
  const slowArm=vector(-.24+.32*pendulum,.246)
  const slowFore=vector(.26+.32*Math.cos(g-.22),-.047)
  const walking=limb(slowArm,slowFore,V(-1,-.08,.04),slowFore.clone().add(V(-.055,-.065,.01)).normalize())
  for(let i=0;i<3;i++)settled[i].slerp(walking[i].slerp(running[i],run/swing),swing)
 }
 const [armQ,foreQ,palmQ]=settled
 arm.copy(upper).applyQuaternion(armQ)
 sleeve.copy(fore).applyQuaternion(foreQ)
 const pronation=run*(roll-.30)*.57
 orient('upperarm_l',armQ);orient('lowerarm_l',foreQ);orient('hand_l',palmQ)
 for(const n of freeBones){
  if(n.includes('_twist_')){
   const upperTwist=n.startsWith('upperarm')
   const portion=n.includes('_01_')?1/3:2/3
   orient(n,upperTwist?axisTurn(armQ,arm,turn*run*.43*(1-portion)):axisTurn(foreQ,sleeve,-pronation*portion))
  }
  else if(/^(thumb|index|middle|ring|pinky)/.test(n)){
   const joint=bones[n]
   joint.o.quaternion.copy(joint.local)
   if(run>0&&!n.startsWith('thumb')){
    const bend=along.clone().cross(normal).normalize().applyQuaternion(joint.q.clone().invert())
    const curl=n.includes('01')?.31+.29*grip:n.includes('02')?.48+.52*grip:.30+.23*grip
    joint.o.quaternion.multiply(Q().setFromAxisAngle(bend,curl*run))
   }
  }
 }
 if(w<1||tail){
  const next=freeBones.map(n=>quat(bones[n].o))
  freeBones.forEach((n,i)=>{
   const parent=quat(bones[n].o.parent).invert()
   if(prev)next[i].slerp(prev[i],1-w)
   if(tail)next[i].slerp(tail.q[i],1-smooth(tail.age/.235))
   bones[n].o.quaternion.copy(parent.multiply(next[i]))
  })
 }
}

export const isGun=a=>a.group==='Estaleiro'
export function applyItem(s,dt){
 const item=s.held,clip=clips[item.clip]
 if(!clip||s.equip<=0){show(item,null,item.clip==='bag'&&s.equip>.38);previous=null;lastOutput=null;reference=null;return}
 const use=clip.use
 let pose,rawPose,alpha=1
 if(use){
  const progress=s.using<0?.29:clamp(s.using/use.at(-1).time)
  pose=sample(use,Math.max(1/60,progress*use.at(-1).time))
  alpha=smooth(s.equip)
 }else{
  const low=sample(clip.low,.25),cycle=isGun(item)?steady:loop
  const run=clip.run&&cycle(clip.run,s.phase,.6)
  const moving=s.move===3&&clip.sprint?cycle(clip.sprint,s.phase,.51):run
  const active=s.jump>=0&&clip.jump?sample(clip.jump,s.jump):moving
  pose=combine(low,active,s.walkWeight)
  if(clip.aim)pose=combine(pose,sample(clip.aim,.25),s.focus)
  if(active?.raw&&s.equip>=1&&s.reload<0){
   rawPose=combine(low,active.raw,s.walkWeight)
   if(clip.aim)rawPose=combine(rawPose,sample(clip.aim,.25),s.focus)
  }
  if(clip.draw&&s.equip<1){
   const a=sample(clip.draw,s.equip*clip.draw.at(-1).time)
   pose=combine(a,pose,smooth((s.equip-.65)/.35))
   alpha=smooth(s.equip/.48)
  }else if(!clip.draw)alpha=smooth(s.equip)
  if(clip.reload&&s.reload>=0){
   const end=clip.reload.at(-1).time
   const reload=sample(clip.reload,s.reload)
   const w=smooth(s.reload/.105)*smooth((end-s.reload)/.135)
   pose={...combine(pose,reload,w),visible:reload.visible,parts:reload.parts,segment:reload.segment}
  }
 }
 const limit=(a,b)=>{
  const angle=Math.max(...['upperarm_r','lowerarm_r','upperarm_l','lowerarm_l','spine_05'].map(n=>a.q[n].angleTo(b.q[n])))
  return Math.min(1,dt*7/Math.max(1e-6,angle),s.recover>0?1-Math.exp(-dt*30):1)
 }
 if(!dt&&previous&&current===item.id)pose=previous
 if(dt>0&&previous&&current===item.id){
  const src=reference||previous,dst=rawPose||pose
  reference=combine(src,dst,limit(src,dst))
  const fraction=limit(previous,pose)
  if(fraction<1)pose={...combine(previous,pose,fraction),visible:pose.visible,parts:pose.parts,segment:pose.segment}
  if(rawPose){
   const q={...reference.q}
   for(const n of channels)if(n.endsWith('_l'))q[n]=pose.q[n]
   pose={...pose,q}
  }
 }else if(!previous||current!==item.id)reference=rawPose||pose
 for(const n of channels){
  const b=bones[n],start=b.o.quaternion.clone()
  orient(n,pose.q[n])
  if(alpha<1)b.o.quaternion.slerp(start,1-alpha)
 }
 if(lastOutput){
  for(const n of channels){
   const q=bones[n].o.quaternion
   q.copy(lastOutput[n].rotateTowards(q,dt*8))
  }
 }
 lastOutput=Object.fromEntries(channels.map(n=>[n,bones[n].o.quaternion.clone()]))
 if(isGun(item))freeArm(s,clip,dt)
 previous=pose
 show(item,pose,alpha>.08&&(isGun(item)||s.equip>.34))
}
export function face(angle){
 const rotation=Q().setFromAxisAngle(V(0,1,0),angle)
 for(const node of [model,group]){
  node.position.applyQuaternion(rotation);node.quaternion.premultiply(rotation)
 }
}
export function clearPose(){previous=null;lastOutput=null;reference=null}





