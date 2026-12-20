// Camada do gesto sobre a locomoção, pelo princípio do GASPALS:
//  1. GASP dá a bacia, as pernas, a coluna e o balanço dos braços (mocap a 60 Hz).
//  2. O gesto soma-se à coluna e à cabeça e substitui cada braço com peso próprio.
//  3. O cotovelo é uma dobradiça comum ao úmero e ao antebraço; a pronação reparte-se pelos ossos de torção.
//  4. Dedos relativos à mão, fechados sobre a malha do objeto. Contactos resolvidos na pose final.
import * as T from 'three'
import {CURL,FINGERS,clamp,smooth,weights} from './motor.js'
export const V=(...x)=>new T.Vector3(...x),Q=(...x)=>new T.Quaternion(...x),D=Math.PI/180
const E=(p,y,r)=>Q().setFromEuler(new T.Euler(p*D,y*D,r*D,'YXZ'))
export const ramp=(t,a,b)=>smooth((t-a)/(b-a))
export const win=(t,a,b,c,d)=>ramp(t,a,b)*(1-ramp(t,c,d))
// Base da mão: X=F (dedos), Y=N (palma), Z=F×N.
export const hq=(F,N)=>{const f=V(...F).normalize(),n=V(...N).projectOnPlane(f).normalize();return Q().setFromRotationMatrix(new T.Matrix4().makeBasis(f,n,f.clone().cross(n)))}
export class Frame{constructor(p=V(),q=Q()){this.p=p;this.q=q}
 pt(v){return v.clone().applyQuaternion(this.q).add(this.p)}
 inv(v){return v.clone().sub(this.p).applyQuaternion(this.q.clone().invert())}
 mul(f){return new Frame(this.pt(f.p),this.q.clone().multiply(f.q))}
 rel(f){const i=this.q.clone().invert();return new Frame(f.p.clone().sub(this.p).applyQuaternion(i),i.multiply(f.q))}
 to(o){o.position.copy(this.p);o.quaternion.copy(this.q)}}
// Média pesada de referenciais com os pesos da spline de Hermite do motor.
export function mixF(list){
 const p=V(),a=list.reduce((m,x)=>x[1]>m[1]?x:m)[0].q;let x=0,y=0,z=0,w=0
 for(const [f,k] of list){p.addScaledVector(f.p,k);const s=f.q.dot(a)<0?-k:k;x+=f.q.x*s;y+=f.q.y*s;z+=f.q.z*s;w+=f.q.w*s}
 return new Frame(p,Q(x,y,z,w).normalize())}
export const num=(keys,t)=>weights(keys.map(k=>({t:k[0],pose:k[1],hold:k[2]!==0})),t).reduce((s,[v,w])=>s+v*w,0)

const ARM=s=>['clavicle_','upperarm_','lowerarm_','hand_'].map(n=>n+s)
export const REST=[[5,7,4],[9,12,8],[13,17,11],[17,22,14],[6,10,10],.35]
export const GRIPS={rest:REST,open:[[2,6,4],[3,8,5],[5,10,7],[8,12,8],[0,4,4],.12],flat:[[4,9,7],[4,9,7],[5,10,8],[7,12,9],[2,6,6],.1],
 point:[[18,24,16],[26,36,24],[32,44,30],[36,48,32],[14,26,26],.7]}
const mixG=(a,b,k)=>a.map((x,i)=>Array.isArray(x)?x.map((y,j)=>y+(b[i][j]-y)*k):x+(b[i]-x)*k)

export class Layer{
 constructor(rig,gasp){
  this.r=rig;this.g=gasp;rig.exact=true
  this.pel0=rig.b.pelvis.o.position.clone()
  // Posição da bacia do mocap em relação à pose de pé, aplicada por cima da medida deste corpo.
  this.p0=V(0,0,0);for(const f of gasp.clips[0].frames)this.p0.add(V(...f.p));this.p0.divideScalar(gasp.clips[0].frames.length)
  this.base(0,0);this.c0=rig.pos('spine_05')
  // Pele das mãos e do tronco, na malha visível.
  const m=this.mesh=rig.surf.mesh,si=m.geometry.attributes.skinIndex,sw=m.geometry.attributes.skinWeight,names=m.skeleton.bones.map(b=>b.name)
  this.hand={l:[],r:[]};this.trunk=[];this.thigh=[]
  for(let i=0;i<si.count;i++){let b=0;for(let k=1;k<4;k++)if(sw.getComponent(i,k)>sw.getComponent(i,b))b=k
   const n=names[si.getComponent(i,b)],x=n.match(/^(hand|index|middle|ring|pinky|thumb)_?(metacarpal|0\d)?.*_([lr])$/)
   if(x&&i%2===0)this.hand[x[3]].push([i,x[1],x[2]||''])
   else if(/^(spine|pelvis|clavicle|neck)/.test(n)&&i%2===0)this.trunk.push(i)
   else if(/^thigh/.test(n)&&i%6===0)this.thigh.push(i)}
 }
 base(mode,t){
  const r=this.r,{duration,frames}=this.g.clips[mode],n=frames.length-1,u=((t%duration)+duration)%duration/duration*n,i=Math.min(n-1,Math.floor(u)),f=u-i,a=frames[i],b=frames[i+1]
  r.reset();r.group.position.set(0,0,0);r.group.updateMatrixWorld(true)
  // Pernas e bacia com a altura real do corpo da rua.
  const d=V(...a.p).lerp(V(...b.p),f).sub(this.p0);r.b.pelvis.o.position.copy(this.pel0).add(d)
  this.g.names.forEach((m,j)=>r.b[m].o.quaternion.fromArray(a.q[j]).slerp(Q().fromArray(b.q[j]),f))
  r.group.updateMatrixWorld(true)
  for(const s of ['l','r'])this.leg(s)
  // Torção do tronco do mocap dentro de ±34° entre a bacia e o peito.
  const rel=r.delta('pelvis').invert().multiply(r.delta('spine_05')),e=new T.Euler().setFromQuaternion(rel,'YXZ'),lim=34*D
  if(Math.abs(e.y)>lim){const x=-(e.y-Math.sign(e.y)*lim);['spine_01','spine_02','spine_03','spine_04','spine_05'].forEach((n,k,all)=>{const q=all.map(m=>r.delta(m));q.forEach((qq,j)=>{if(j>=k)r.orient(all[j],Q().setFromAxisAngle(V(0,1,0),x/5).multiply(qq))})})}
 }
 // Anca e tornozelo do mocap dentro das amplitudes, sem mexer na passada.
 leg(s){
  const r=this.r,j=r.surf?.joints();if(!j)return
  const ex=Math.min(0,j['anca_flexao_'+s]+19)
  if(ex<0){const c=r.delta('calf_'+s);r.orient('thigh_'+s,Q().setFromAxisAngle(V(1,0,0),ex*D).multiply(r.delta('thigh_'+s)));r.orient('calf_'+s,c)}
  const k=Math.min(1,18/Math.max(1,-j['tornozelo_flexao_'+s],Math.abs(j['tornozelo_lado_'+s])))
  if(k<1){const b=r.delta('ball_'+s),q=r.delta('calf_'+s).slerp(r.delta('foot_'+s),k);r.orient('foot_'+s,q);if(k>.5)r.orient('ball_'+s,q.clone().slerp(b,.5))}
 }
 // Coluna somada à corrida; olhar próprio, parte da cabeça do mocap.
 torso({pitch=0,yaw=0,roll=0,look=0,lookYaw=0,w=1}){
  const r=this.r,N=['spine_02','spine_03','spine_04','spine_05'],q0=N.map(n=>r.delta(n)),nk=['neck_01','neck_02','head'].map(n=>r.delta(n)),cl=['l','r'].map(s=>r.delta('clavicle_'+s))
  const B=r.delta('pelvis'),add=k=>B.clone().multiply(E(pitch*k*w,yaw*k*w,roll*k*w)).multiply(B.clone().invert())
  N.forEach((n,i)=>r.orient(n,add((i+1)/4).multiply(q0[i])))
  const A=add(1);['l','r'].forEach((s,i)=>r.orient('clavicle_'+s,A.clone().multiply(cl[i])))
  const ch=r.delta('spine_05');['neck_01','neck_02','head'].forEach((n,i)=>{const k=(i+1)/3,g=A.clone().multiply(nk[i]).slerp(nk[i],.45);r.orient(n,g.slerp(ch.clone().multiply(E(look*k,lookYaw*k,0)),w*(look||lookYaw?1:0)*.85))})
  r.group.updateMatrixWorld(true)
 }
 chest(){const r=this.r;return new Frame(r.pos('spine_05'),r.delta('spine_05'))}
 // Ponto escrito na altura de quem está parado (X esquerda, Y altura, Z frente).
 P(p){return V(...p).sub(this.c0)}
 handF(s){const r=this.r,b=r.bind['hand_'+s],q=r.delta('hand_'+s);return new Frame(r.pos('hand_'+s),hq(b.F.clone().applyQuaternion(q).toArray(),b.N.clone().applyQuaternion(q).toArray()))}
 arm(s,f,w,grip,pole){
  const r=this.r,A=ARM(s),g=A.map(n=>r.b[n].o.quaternion.clone()),sg=s==='l'?1:-1
  if(w>0){
   const C=this.chest(),q=C.q
   const v=f.p.clone().sub(r.pos('upperarm_'+s)).applyQuaternion(q.clone().invert()).normalize()
   const lift=Math.max(0,Math.acos(T.MathUtils.clamp(-v.y,-1,1))/D-50),el=Math.min(30,lift*.3),pr=Math.min(20,9*Math.max(0,v.z)+20*Math.max(0,-sg*v.x))
   r.orient('clavicle_'+s,q.clone().multiply(E(0,-sg*pr,sg*el)))
   const F=V(1,0,0).applyQuaternion(f.q),N=V(0,1,0).applyQuaternion(f.q)
   const e=C.pt(this.P(pole))
   r.solo=true;r.ulnar=0;r.contact=null
   r.armIK(s,f.p.clone(),e,F.toArray(),N.toArray(),.2,.2)
   if(w<1)A.forEach((n,i)=>{const o=r.b[n].o;o.quaternion.copy(g[i].clone().slerp(o.quaternion,w))})
   r.group.updateMatrixWorld(true)
  }
  this.twist(s)
  r.hands=r.hands||{};r.hands[s]={hq:r.delta('hand_'+s),curl:.25,thumb:.3}
  r.fingers(s,w>0?mixG(REST,grip,w):REST)
 }
 twist(s){
  const r=this.r,b=r.b,tw=(rel,ax)=>{const p=V(rel.x,rel.y,rel.z).projectOnVector(ax);return Q(p.x,p.y,p.z,rel.w).normalize()}
  // O mocap também passa pelos limites do punho: sem desvio acima de 22° nem flexão acima de 60°.
  const lo=r.delta('lowerarm_'+s),bl=b['hand_'+s].p.clone().sub(b['lowerarm_'+s].p).normalize()
  const B=r.bind['hand_'+s],h=r.delta('hand_'+s);const q=r.wrist(s,lo,B.F.clone().applyQuaternion(h).toArray(),B.N.clone().applyQuaternion(h).toArray());r.orient('hand_'+s,q)
  const t=tw(lo.clone().invert().multiply(q),bl);for(const [n,k] of [['lowerarm_twist_02_',.35],['lowerarm_twist_01_',.7]])r.orient(n+s,lo.clone().multiply(Q().slerp(t,k)))
  const cl=r.delta('clavicle_'+s),rel=cl.clone().invert().multiply(r.delta('upperarm_'+s)),bu=b['lowerarm_'+s].p.clone().sub(b['upperarm_'+s].p).normalize(),u=tw(rel,bu),sw=rel.clone().multiply(u.clone().invert())
  for(const [n,k] of [['upperarm_twist_01_',.5],['upperarm_twist_02_',.75]])r.orient(n+s,cl.clone().multiply(sw).multiply(Q().slerp(u,k)))
 }
 finish(){
  const r=this.r;r.skin.follow();r.group.position.y=0;r.group.updateMatrixWorld(true)
  this.soles??=r.surf.verts.filter(([i,k])=>k.startsWith('pe_')).map(x=>x[0])
  let low=0;const v=V();for(const i of this.soles)low=Math.min(low,this.mesh.getVertexPosition(i,v).applyMatrix4(this.mesh.matrixWorld).y)
  this.lift=-low;r.group.position.y=-low;r.group.updateMatrixWorld(true);return -low
 }
 skin(i){return this.mesh.getVertexPosition(i,V()).applyMatrix4(this.mesh.matrixWorld).sub(this.r.group.position)}
 // Fecha os dedos sobre o objeto: cada falange dobra até tocar. depth(p)>0 é dentro do objeto (metros).
 solve(s,prop,depth,{thumb=true,max=1.25,tol=.0015,start=REST}={}){
  const r=this.r,out=start.map(x=>Array.isArray(x)?x.slice():x),seg={}
  for(const [i,f,j] of this.hand[s])if(f!=='hand'&&/^0/.test(j))((seg[f]??={})[j]??=[]).push(i)
  const set=k=>{r.fingers(s,out,k);r.skin.followSome(['01','02','03'].map(j=>[...FINGERS,'thumb'][k]+'_'+j+'_'+s))}
  const pen=(f,js)=>{let d=-1;for(const j of js)for(const i of seg[f][j]||[])d=Math.max(d,depth(prop.inv(this.skin(i))));return d}
  r.skin.follow();r.group.updateMatrixWorld(true)
  FINGERS.forEach((f,k)=>{
   const J=out[k],fz=[0,0,0];let z0=-8;J[1]=J[2]=0;do{J[0]=z0;set(k);if(pen(f,['01','02','03'])<tol)break;z0-=4}while(z0>=-24);z0=J[0]
   for(let c=0;c<=max;c+=.03){for(let q=0;q<3;q++)if(!fz[q])J[q]=q?CURL[q]*c:z0+(CURL[0]-z0)*c;set(k)
    for(let q=2;q>=0;q--)if(!fz[q]&&pen(f,['0'+(q+1)])>tol){for(let z=0;z<=q;z++)if(!fz[z]){J[z]-=c>0?(z?CURL[z]:CURL[0]-z0)*.03:0;fz[z]=1}set(k);break}
    if(fz.every(Boolean))break}
  })
  if(thumb){let best=[1e9];for(let op=0;op<=1.3;op+=.13)for(let a=-20;a<=36;a+=7)for(let b=0;b<=48;b+=12){out[5]=op;out[4]=[a,b,b*.7];set(4)
    const d=pen('thumb',['01','02']),e=pen('thumb',['03']),c=Math.max(0,d-tol)*60+Math.max(0,e-tol)*60+Math.abs(Math.min(0,e))*1+(op*op+(a/40)**2+(b/60)**2)*.0012;if(c<best[0])best=[c,op,a,b]}
   out[5]=best[1];out[4]=[best[2],best[3],best[3]*.7];set(4)}
  return out
 }
}
export function blendGrip(keys,t,G){return weights(keys.map(k=>({t:k[0],pose:k[1],hold:1})),t).reduce((a,[n,w])=>{const g=G[n];return a?a.map((x,i)=>Array.isArray(x)?x.map((y,j)=>y+g[i][j]*w):x+g[i]*w):g.map(x=>Array.isArray(x)?x.map(y=>y*w):x*w)},null)}
