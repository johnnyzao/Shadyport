import * as T from 'three'
const bank=await fetch('./layered.json').then(r=>r.json())
const clips=new Map(bank.clips.map(c=>[c.slot,c]))
const q=()=>new T.Quaternion(),v=()=>new T.Vector3(),rad=Math.PI/180
const smooth=(x,a,b)=>T.MathUtils.smoothstep(x,a,b)
for(const clip of clips.values()){
 clip.mean=bank.names.map((_,j)=>{
  const m=q().fromArray(clip.frames[0].q[j])
  clip.frames.forEach((f,i)=>m.slerp(q().fromArray(f.q[j]),1/(i+1)))
  return m
 })
}
function sample(slot,u){
 const clip=clips.get(slot),x=T.MathUtils.clamp(u,0,1)*(clip.frames.length-1)
 const i=Math.min(Math.floor(x),clip.frames.length-2),a=clip.frames[i],b=clip.frames[i+1]
 return {clip,p:v().fromArray(a.p).lerp(v().fromArray(b.p),x-i),at:j=>q().fromArray(a.q[j]).slerp(q().fromArray(b.q[j]),x-i)}
}
export function overlay(bone,time,side,phase,travel,step,dx){
 const turning=side<0?19:18,walking=dx>0?5:6
 const load=sample(7,(time%5)/5),turn=sample(turning,Math.min(1,phase*1.35))
 const gait=sample(walking,step?time/step%1:0)
 const stride=step?smooth(time,0,.16)*(1-smooth(time,step-.16,step)):0
 const weight=travel*(1-stride)
 const support=side<0?'_l':'_r'
 bank.names.forEach((n,j)=>{
  const b=bone(n),low=/^(pelvis|thigh_|calf_|foot_|ball_)/.test(n)
  if(low){
   const gain=n==='pelvis'?.04:.062
   b.quaternion.slerp(load.at(j),gain*weight)
   if(n==='pelvis')b.position.lerp(load.p,.047*weight)
   if(stride>0)b.quaternion.slerp(gait.at(j),stride*(n==='pelvis'?.14:.24))
   return
  }
  const [gain,limit]=n.startsWith('spine')?[.38,1.8]:n.startsWith('neck')?[.28,1.5]:
    n.startsWith('clavicle')?(n.endsWith(support)?[.48,3]:[.2,1.5]):
    n.startsWith('upperarm')?[.30,8]:n.startsWith('lowerarm')?[.18,4]:[0,0]
  if(!gain)return
  const delta=turn.clip.mean[j].clone().invert().multiply(turn.at(j))
  const gaitDelta=gait.clip.mean[j].clone().invert().multiply(gait.at(j))
  delta.slerp(gaitDelta,stride)
  const f=Math.min(gain*(weight+stride),limit*rad/Math.max(.00001,delta.angleTo(q())))
  b.quaternion.multiply(q().slerp(delta,f))
 })
 return {turning,walking,stride,weight}
}
