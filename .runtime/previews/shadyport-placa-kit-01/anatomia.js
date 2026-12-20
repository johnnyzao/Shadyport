// Verificação anatómica do estudo Caído. Mede, numa pose já aplicada:
//  - ângulos das articulações contra amplitudes humanas ativas de referência (AAOS);
//  - pele que entra noutra parte do mesmo corpo (excluindo vizinhas), no chão ou no outro corpo.
// Os volumes de cada segmento são cápsulas medidas na própria malha em pose de referência.
import * as T from 'three'

const V=(...x)=>new T.Vector3(...x),D=180/Math.PI
const deg=r=>r*D

// Amplitudes ativas de referência (graus). Valores conservadores para um adulto treinado.
export const ROM={
 hipFlex:[-20,120],hipAbd:[-25,45],hipRot:[-40,40],
 knee:[0,145],elbow:[0,145],
 ankleFlex:[-20,50],ankleSide:[-20,20],
 wristFlex:[-70,75],wristDev:[-20,30],
 neckPitch:[-60,50],neckYaw:[-75,75],neckRoll:[-40,40],
 spinePitch:[-35,70],spineYaw:[-40,40],spineRoll:[-35,35],
 shoulderExt:60,
}

// Segmentos: [nome, osso inicial, osso final ou ponto, raio só para o que não tem pele própria]
const SEGS=s=>[
 ['coxa_'+s,'thigh_'+s,'calf_'+s],['perna_'+s,'calf_'+s,'foot_'+s],['pe_'+s,'foot_'+s,'ball_'+s],
 ['braco_'+s,'upperarm_'+s,'lowerarm_'+s],['antebraco_'+s,'lowerarm_'+s,'hand_'+s],['mao_'+s,'hand_'+s,'middle_02_'+s],
]
const ALL=[['bacia','pelvis','spine_02'],['tronco','spine_02','spine_05'],['pescoco','neck_01','head'],['cabeca','head',null],...SEGS('l'),...SEGS('r')]

// Osso dominante de um vértice → segmento.
function segOf(name){
 const s=name.endsWith('_l')?'l':name.endsWith('_r')?'r':''
 if(/^(thigh)/.test(name))return 'coxa_'+s
 if(/^calf/.test(name))return 'perna_'+s
 if(/^(foot|ball)/.test(name))return 'pe_'+s
 if(/^upperarm/.test(name))return 'braco_'+s
 if(/^lowerarm/.test(name))return 'antebraco_'+s
 if(/^(hand|index|middle|ring|pinky|thumb)/.test(name))return 'mao_'+s
 if(/^clavicle/.test(name))return 'tronco'
 if(/^(spine_0[45])/.test(name))return 'tronco'
 if(/^(spine_0[123]|pelvis|root)/.test(name))return 'bacia'
 if(/^neck/.test(name))return 'pescoco'
 if(/^head/.test(name))return 'cabeca'
 return null
}
// Pares que se tocam por natureza na articulação.
const NEAR=new Set()
const near=(a,b)=>{NEAR.add(a+'|'+b);NEAR.add(b+'|'+a)}
for(const s of ['l','r']){
 near('coxa_'+s,'perna_'+s);near('perna_'+s,'pe_'+s);near('coxa_'+s,'bacia')
 near('braco_'+s,'antebraco_'+s);near('antebraco_'+s,'mao_'+s);near('braco_'+s,'tronco')
}
near('bacia','tronco');near('tronco','pescoco');near('pescoco','cabeca')

export class Anatomy{
 constructor(rig){
  this.rig=rig;const sk=rig.skin
  this.bones=sk?sk.b:rig.b
  sk.model.traverse(o=>{if(o.isSkinnedMesh)this.mesh=o})
  const g=this.mesh.geometry,si=g.attributes.skinIndex,sw=g.attributes.skinWeight,names=this.mesh.skeleton.bones.map(b=>b.name)
  this.verts=[];const step=3
  for(let i=0;i<g.attributes.position.count;i+=step){
   let best=0,bw=-1;for(let k=0;k<4;k++){const w=sw.getComponent(i,k);if(w>bw){bw=w;best=si.getComponent(i,k)}}
   const seg=segOf(names[best]);if(seg)this.verts.push([i,seg])
  }
  // Raios: mediana da distância da própria pele ao eixo, em pose de referência.
  this.measure()
  // Tronco e bacia em fatias elípticas (largura e profundidade reais da malha a cada altura).
  const sp=['pelvis','spine_01','spine_02','spine_03','spine_04','spine_05','neck_01']
  const by=sp.map(n=>this.bp(n).y),lo=by[0]-.12,hi=by[6],N=14,band=[]
  for(let k=0;k<N;k++)band.push({xs:[],zs:[]})
  const bindQ={},bindP={}
  for(const n of sp){bindQ[n]=this.bones[n].o.getWorldQuaternion(new T.Quaternion());bindP[n]=this.bp(n)}
  for(const [i,seg] of this.verts){if(seg!=='tronco'&&seg!=='bacia')continue;const p=this.vp[i],k=Math.floor((p.y-lo)/(hi-lo)*N);if(k<0||k>=N)continue;band[k].xs.push(p.x);band[k].zs.push(p.z)}
  const pct=(a,q)=>{a=a.slice().sort((x,y)=>x-y);return a[Math.min(a.length-1,Math.floor(a.length*q))]}
  this.bands=band.map((b,k)=>{if(b.xs.length<20)return null;const y=lo+(k+.5)/N*(hi-lo),x0=(pct(b.xs,.03)+pct(b.xs,.97))/2,z0=(pct(b.zs,.03)+pct(b.zs,.97))/2
   let bone=sp[0],d=9;for(const n of sp.slice(0,6)){const dd=Math.abs(bindP[n].y-y);if(dd<d){d=dd;bone=n}}
   return {y,x0,z0,a:(pct(b.xs,.97)-pct(b.xs,.03))/2,b:(pct(b.zs,.97)-pct(b.zs,.03))/2,bone,h:(hi-lo)/N}})
  this.bindQ=bindQ;this.bindP=bindP;this.lo=lo;this.hi=hi;this.N=N
  const d={};for(const [i,seg] of this.verts){const c=this.caps[seg];if(!c)continue;(d[seg]??=[]).push(c.dist(this.vp[i]))}
  this.R={};for(const k in d){const a=d[k].sort((x,y)=>x-y);this.R[k]=a[Math.floor(a.length*.5)]}
 }
 bp(n){return this.bones[n].o.getWorldPosition(V())}
 // Só a pele perto de um ponto (mundo): deforma apenas os segmentos cujo eixo passa a menos de rad.
 nearSkin(center,rad){
  this.caps||this.measure();this.updateCaps()
  const keep=new Set();for(const k in this.caps)if(this.caps[k].dist(center)<rad+(this.R[k]||.1))keep.add(k)
  const v=V(),near=[]
  for(const [i,seg] of this.verts){if(!keep.has(seg)||seg.startsWith('mao_'))continue
   this.mesh.getVertexPosition(i,v);const w=v.clone().applyMatrix4(this.mesh.matrixWorld)
   if(w.distanceTo(center)<rad)near.push([w,seg])}
  this._near=near
 }
 updateCaps(){this.mesh.updateMatrixWorld(true);const vp=this.vp;this.measure(true);this.vp=vp}
 measure(capsOnly){
  this.mesh.updateMatrixWorld(true);this.caps={}
  for(const [k,a,b] of ALL){
   const A=this.bp(a)
   const B=b?this.bp(b):A.clone().add(V(0,.16,0).applyQuaternion(this.bones[a].o.getWorldQuaternion(new T.Quaternion()).multiply(this.bones[a].o.getWorldQuaternion(new T.Quaternion()).invert())))
   if(!b){const hq=this.bones.head.o.getWorldQuaternion(new T.Quaternion()),nq=this.bones.neck_01.o.getWorldQuaternion(new T.Quaternion());
    const dir=this.bp('head').sub(this.bp('neck_01')).normalize();B.copy(A).addScaledVector(dir,.17)}
   const seg=new T.Line3(A,B)
   this.caps[k]={seg,dist:p=>seg.closestPointToPoint(p,true,V()).distanceTo(p),t:p=>seg.closestPointToPointParameter(p,true)}
  }
  if(capsOnly)return
  this.vp={};const v=V()
  for(const [i] of this.verts){this.mesh.getVertexPosition(i,v);this.vp[i]=v.clone().applyMatrix4(this.mesh.matrixWorld)}
 }
 // Profundidade de um ponto dentro do tronco (fatias elípticas a 85%), no referencial da coluna.
 trunk(p){
  let best=0,where=null
  for(const b of this.bands){if(!b)continue
   const pb=p.clone().sub(b.origin).applyQuaternion(b.inverse).add(this.bindP[b.bone])
   if(Math.abs(pb.y-b.y)>b.h*.5)continue
   const u=(pb.x-b.x0)/(b.a*.85),v=(pb.z-b.z0)/(b.b*.85),r=Math.hypot(u,v)
   if(r<1){const d=(1-r)*Math.min(b.a,b.b)*.85;if(d>best){best=d;where=b.bone}}
  }
  return best
 }
 // Distância com sinal à pele do tronco (positiva por dentro), para empurrar mãos alheias para fora.
 trunkSigned(p){
  let best=-1
  for(const b of this.bands){if(!b)continue
   const o=this.bones[b.bone].o,q=o.getWorldQuaternion(new T.Quaternion()).multiply(this.bindQ[b.bone].clone().invert())
   const pb=p.clone().sub(o.getWorldPosition(new T.Vector3())).applyQuaternion(q.invert()).add(this.bindP[b.bone])
   if(Math.abs(pb.y-b.y)>b.h*.5)continue
   const u=(pb.x-b.x0)/b.a,v=(pb.z-b.z0)/b.b,d=(1-Math.hypot(u,v))*Math.min(b.a,b.b)
   if(d>best)best=d
  }
  return best
 }
 // Vetor (mundo) que afasta uma esfera de raio r da pele real do tronco e da bacia (vértices já
 // deformados por measure()), na direção que sai do eixo da coluna.
 skinPush(p,r){
  const spine=new T.Line3(this.bp('pelvis'),this.bp('neck_01')),best={},tot=V()
  for(const [v,seg] of (this._near||[])){
   if(Math.abs(v.x-p.x)>.08||Math.abs(v.y-p.y)>.08||Math.abs(v.z-p.z)>.08)continue
   const trunk=seg==='tronco'||seg==='bacia'
   const c=trunk?spine.closestPointToPoint(p,true,V()):this.caps[seg].seg.closestPointToPoint(p,true,V())
   const out=p.clone().sub(c),rp=out.length();if(rp<1e-5)continue;out.divideScalar(rp)
   const rel=v.clone().sub(p),along=rel.dot(out),side=Math.sqrt(Math.max(0,rel.lengthSq()-along*along))
   if(side>r)continue
   const k=along+Math.sqrt(r*r-side*side),key=trunk?'tronco':seg
   if(!best[key]||k>best[key][0])best[key]=[k,out]
  }
  for(const [k,out] of Object.values(best))if(k>0)tot.addScaledVector(out,k)
  return tot.lengthSq()>0?tot:null
 }
 // Vetor (mundo) que tira uma esfera de raio r de dentro do tronco.
 pushOut(p,r){
  const f=this.trunkSigned(p)+r;if(f<=0)return null
  const h=.008,g=new T.Vector3()
  for(const [i,ax] of [[0,'x'],[1,'y'],[2,'z']]){const a=p.clone(),c=p.clone();a[ax]+=h;c[ax]-=h;g.setComponent(i,(this.trunkSigned(a)-this.trunkSigned(c))/(2*h))}
  if(g.lengthSq()<1e-8)return null
  return g.normalize().multiplyScalar(-f)
 }
 // Penetrações dentro deste corpo, no chão e (opcional) no outro corpo. tol em metros.
 collisions(other,tol=.012,inner=.8){
  this.measure();if(other)other.measure()
  for(const b of this.bands)if(b){
   const o=this.bones[b.bone].o
   b.origin=o.getWorldPosition(V())
   b.inverse=o.getWorldQuaternion(new T.Quaternion()).multiply(this.bindQ[b.bone].clone().invert()).invert()
  }
  const bounds=[]
  for(const [k,c] of Object.entries(this.caps)){
   if(k==='tronco'||k==='bacia')continue
   const R=this.R[k]*inner,lo=c.seg.start.clone().min(c.seg.end).addScalar(-R),hi=c.seg.start.clone().max(c.seg.end).addScalar(R)
   bounds.push({k,c,lo,hi,R})
  }
  const hits={},put=(k,d,p)=>{if(!hits[k]||hits[k].d<d)hits[k]={d,p:p.toArray().map(x=>+x.toFixed(3))}}
  for(const [i,seg] of this.verts){
   const p=this.vp[i]
   if(p.y< -tol)put('chão·'+seg,-p.y,p)
   for(const {k,c,lo,hi,R} of bounds){
    if(p.x<lo.x||p.x>hi.x||p.y<lo.y||p.y>hi.y||p.z<lo.z||p.z>hi.z||k===seg||NEAR.has(seg+'|'+k))continue
    const d=R-c.dist(p)
    if(d>tol)put(seg+'→'+k,d,p)
   }
   // Tronco: membros e cabeça contra as fatias reais; ombro e anca só longe da articulação.
   if(seg!=='tronco'&&seg!=='bacia'&&seg!=='pescoco'){
    const c=this.caps[seg],tt=c?c.t(p):1
    if(!((seg.startsWith('braco_')&&tt<.35)||(seg.startsWith('coxa_')&&tt<.4))){const d=this.trunk(p);if(d>tol)put(seg+'→tronco',d,p)}
   }
  }
  if(other)for(const [i,seg] of this.verts){
   const p=this.vp[i]
   for(const k in other.caps){if(k==='tronco'||k==='bacia')continue;const R=other.R[k]*inner,d=R-other.caps[k].dist(p);if(d>tol)put('outro:'+seg+'→'+k,d,p)}
   {const d=other.trunk(p);if(d>tol)put('outro:'+seg+'→tronco',d,p)}
  }
  return hits
 }
 // Ângulos articulares do esqueleto condutor (SK_Ladrao).
 joints(){
  const r=this.rig,b=r.b,out={}
  const dir=(a,c)=>r.pos(c).sub(r.pos(a)).normalize()
  const inFrame=(n,v)=>v.clone().applyQuaternion(r.delta(n).invert())
  const bindDir=(a,c)=>b[c].p.clone().sub(b[a].p).normalize()
  for(const s of ['l','r']){
   const sg=s==='l'?1:-1
   out['joelho_'+s]=deg(dir('thigh_'+s,'calf_'+s).angleTo(dir('calf_'+s,'foot_'+s)))
   out['cotovelo_'+s]=deg(dir('upperarm_'+s,'lowerarm_'+s).angleTo(dir('lowerarm_'+s,'hand_'+s)))
   // Anca: coxa no referencial da bacia.
   const th=inFrame('pelvis',dir('thigh_'+s,'calf_'+s)),th0=bindDir('thigh_'+s,'calf_'+s)
   out['anca_flexao_'+s]=deg(Math.atan2(th.z,-th.y))-deg(Math.atan2(th0.z,-th0.y))
   out['anca_abducao_'+s]=deg(Math.asin(sg*th.x))-deg(Math.asin(sg*th0.x))
   // Rotação da anca: dobradiça do joelho no referencial da bacia contra a de referência.
   const kn=inFrame('pelvis',dir('thigh_'+s,'calf_'+s).cross(dir('calf_'+s,'foot_'+s)))
   if(kn.length()>.15){
    const ax=th.clone(),h=kn.normalize().projectOnPlane(ax).normalize()
    const q=new T.Quaternion().setFromUnitVectors(th0,ax),h0=V(sg>0?1:-1,0,0).multiplyScalar(sg).applyQuaternion(q).projectOnPlane(ax).normalize()
    out['anca_rotacao_'+s]=deg(Math.atan2(ax.dot(h0.clone().cross(h)),h0.dot(h)))*sg
   }
   // Tornozelo: pé no referencial da perna.
   const f=inFrame('calf_'+s,dir('foot_'+s,'ball_'+s)),f0=bindDir('foot_'+s,'ball_'+s)
   out['tornozelo_flexao_'+s]=deg(Math.atan2(-f.y,f.z))-deg(Math.atan2(-f0.y,f0.z))
   out['tornozelo_lado_'+s]=deg(Math.asin(T.MathUtils.clamp(f.x,-1,1)))-deg(Math.asin(f0.x))
   // Ombro: braço atrás do tronco (extensão) no referencial do peito.
   const ua=inFrame('spine_05',dir('upperarm_'+s,'lowerarm_'+s))
   // Abaixo do ombro mede-se no plano sagital; acima, só o que fica atrás do plano frontal (um braço
   // erguido de lado tem z≈0 e o plano sagital deixa de o definir: não é extensão).
   out['ombro_extensao_'+s]=Math.max(0,ua.y<=0?deg(Math.atan2(-ua.z,-ua.y)):deg(Math.atan2(-ua.z,Math.hypot(ua.x,ua.y))))
   // Rotação do úmero (interna +): torção do braço em relação à clavícula, a partir da pose de referência.
   {const q=r.delta('clavicle_'+s).invert().multiply(r.delta('upperarm_'+s));if(q.w<0)q.set(-q.x,-q.y,-q.z,-q.w)
    const ax=bindDir('upperarm_'+s,'lowerarm_'+s);out['ombro_rotacao_'+s]=deg(2*Math.atan2(new T.Vector3(q.x,q.y,q.z).dot(ax),q.w))*sg}
  }
  const eul=(a,c)=>{const q=r.delta(a).invert().multiply(r.delta(c));const e=new T.Euler().setFromQuaternion(q,'YXZ');return [deg(e.x),deg(e.y),deg(e.z)]}
  const nk=eul('spine_05','head');out.pescoco_pitch=nk[0];out.pescoco_yaw=nk[1];out.pescoco_roll=nk[2]
  const sp=eul('pelvis','spine_05');out.coluna_pitch=sp[0];out.coluna_yaw=sp[1];out.coluna_roll=sp[2]
  return out
 }
 limits(){
  const j=this.joints(),bad={},chk=(k,[lo,hi])=>{if(j[k]===undefined)return;if(j[k]<lo-1||j[k]>hi+1)bad[k]=+j[k].toFixed(1)}
  for(const s of ['l','r']){
   chk('joelho_'+s,ROM.knee);chk('cotovelo_'+s,ROM.elbow)
   chk('anca_flexao_'+s,ROM.hipFlex);chk('anca_abducao_'+s,ROM.hipAbd);chk('anca_rotacao_'+s,ROM.hipRot)
   chk('tornozelo_flexao_'+s,ROM.ankleFlex);chk('tornozelo_lado_'+s,ROM.ankleSide)
   chk('ombro_extensao_'+s,[0,ROM.shoulderExt])
   chk('ombro_rotacao_'+s,[-90,70])
  }
  chk('pescoco_pitch',ROM.neckPitch);chk('pescoco_yaw',ROM.neckYaw);chk('pescoco_roll',ROM.neckRoll)
  chk('coluna_pitch',ROM.spinePitch);chk('coluna_yaw',ROM.spineYaw);chk('coluna_roll',ROM.spineRoll)
  return bad
 }
}
