// Motor de poses do estudo Caído. Cada pose é uma tabela de controlos no espaço do corpo
// (Y para cima, +Z à frente, +X à esquerda do corredor, metros, ângulos em graus).
// O mesmo motor avalia a preview e a gravação para o Unreal (gravar.cjs).
import * as T from 'three'

const V=(...x)=>new T.Vector3(...x), Q=()=>new T.Quaternion(), D2R=Math.PI/180
export const clamp=x=>Math.min(1,Math.max(0,x))
export const smooth=x=>{x=clamp(x);return x*x*(3-2*x)}
export const soft=x=>{x=clamp(x);return x*x*x*(10+x*(6*x-15))}
export const ramp=(x,a,b)=>smooth((x-a)/(b-a))
export const bell=x=>Math.sin(Math.PI*clamp(x))**2
const E=(p,y,r)=>Q().setFromEuler(new T.Euler(p*D2R,y*D2R,r*D2R,'YXZ'))
const SPINE=['spine_01','spine_02','spine_03','spine_04','spine_05'],SHARE=[.16,.2,.22,.22,.2]
export const FINGERS=['index','middle','ring','pinky']
export const CURL=[52,68,44],THUMB=[16,30,34]
// Mão: repouso em cascata (fração de CURL com a mão solta), multiplicador ao fechar, afastamento com a
// mão aberta e convergência fechada (graus, + para o lado do polegar), concha do metacarpo e oposição.
const FREST=[.05,.09,.13,.18],FMUL=[.92,1,1.03,1.08],FSPREAD=[4,1,-3,-7],FJOIN=[-3,0,2,5],FCUP=[0,0,5,12],THOPP=38

export function alignPair(a1,a2,b1,b2){
 a1=a1.clone().normalize();b1=b1.clone().normalize()
 const first=Q().setFromUnitVectors(a1,b1)
 const c=a2.clone().applyQuaternion(first).projectOnPlane(b1),d=b2.clone().projectOnPlane(b1)
 if(c.lengthSq()<1e-10||d.lengthSq()<1e-10)return first
 c.normalize();d.normalize()
 const angle=Math.atan2(b1.dot(c.clone().cross(d)),c.dot(d))
 return Q().setFromAxisAngle(b1,angle).multiply(first)
}

export class Rig{
 constructor(scene){
  this.group=new T.Group();this.model=scene;this.group.add(scene)
  this.group.updateMatrixWorld(true)
  this.b={}
  scene.traverse(o=>{if(o.isBone)this.b[o.name]={o,local:o.quaternion.clone(),q:o.getWorldQuaternion(Q()),p:o.getWorldPosition(V())}})
  const b=this.b,P=n=>b[n].p.clone()
  this.bind={}
  for(const s of ['l','r']){
   const hand=P('hand_'+s),F=P('middle_01_'+s).sub(hand).normalize()
   const N=P('middle_03_'+s).sub(P('middle_01_'+s)).projectOnPlane(F).normalize()
   const up=P('upperarm_'+s),lo=P('lowerarm_'+s)
   this.bind['hand_'+s]={F,N}
   this.bind['arm_'+s]={hinge:hand.clone().sub(up).cross(lo.clone().sub(up)).normalize()}
   this.bind['foot_'+s]={T:P('ball_'+s).sub(P('foot_'+s)).normalize(),U:V(0,1,0)}
   this.bind['len_'+s]={ua:up.distanceTo(lo),la:lo.distanceTo(hand),th:P('thigh_'+s).distanceTo(P('calf_'+s)),ca:P('calf_'+s).distanceTo(P('foot_'+s))}
   for(const f of FINGERS){
    const a=P(f+'_01_'+s),c=P(f+'_03_'+s),dir=c.sub(a).normalize()
    this.bind[f+'_'+s]=dir.clone().cross(N).normalize()
   }
   const t1=P('thumb_01_'+s),t3=P('thumb_03_'+s)
   this.bind['thumb_'+s]=t3.sub(t1).normalize().cross(N).normalize()
   // Afastamento dos dedos (à volta da normal da palma, para o lado do indicador) e oposição do polegar
   // (rotação à volta do eixo longo da mão que leva a ponta para a frente da palma).
   const side=P('index_01_'+s).sub(P('pinky_01_'+s)).normalize()
   this.bind['abd_'+s]=F.clone().cross(side).normalize()
   const tOff=P('thumb_03_'+s).sub(P('thumb_01_'+s)),opp=F.clone()
   if(tOff.clone().applyAxisAngle(opp,.5).sub(tOff).dot(N)<0)opp.negate()
   this.bind['opp_'+s]=opp
   // Lateralidade da mão: o lado do polegar é chir·(N×F).
   this.bind['chir_'+s]=Math.sign(N.clone().cross(F).dot(side))
  }
  this.others={}
  this.hidden=false
 }
 pos(n){return this.b[n].o.getWorldPosition(V()).applyMatrix4(this.group.matrixWorld.clone().invert())}
 quat(o){return this.group.getWorldQuaternion(Q()).invert().multiply(o.getWorldQuaternion(Q()))}
 orient(n,q){const b=this.b[n];if(!b)return;b.o.quaternion.copy(this.quat(b.o.parent).invert().multiply(q).multiply(b.q))}
 delta(n){const b=this.b[n];return this.quat(b.o).multiply(b.q.clone().invert())}
 // Ponto preso a um osso: deslocamento medido na pose de referência (de pé).
 at(n,off){return this.pos(n).add(V(...off).applyQuaternion(this.delta(n)))}
 // Resolve um alvo {s:'osso',p:[...]} ou [x,y,z].
 target(t){return Array.isArray(t)?V(...t):this.at(t.s,t.p)}
 reset(){for(const b of Object.values(this.b))b.o.quaternion.copy(b.local);this.model.position.set(0,0,0)}
 place(rt){this.group.position.set(rt[0],0,rt[1]);this.group.rotation.set(0,rt[2]*D2R,0);this.group.updateMatrixWorld(true)}
 hideHead(on){this.hidden=on;const n=this.b.neck_01?.o;if(n)n.scale.setScalar(on?.001:1);this.skin?.hideHead(on)}

 apply(P){
  this.reset();this.place(P.rt||[0,0,0])
  const b=this.b
  this.model.position.copy(V(...P.hip)).sub(b.pelvis.p)
  const pel=E(P.pel[0],P.pel[1],P.pel[2]).multiply(Q().setFromAxisAngle(V(0,1,0),(P.pel[3]||0)*D2R));this.orient('pelvis',pel)
  let acc=[0,0,0]
  SPINE.forEach((n,i)=>{acc=acc.map((x,j)=>x+P.sp[j]*SHARE[i]);this.orient(n,pel.clone().multiply(E(...acc)))})
  const chest=this.delta('spine_05')
  this.orient('neck_01',chest.clone().multiply(E(...P.nk.map(x=>x*.35))))
  this.orient('neck_02',chest.clone().multiply(E(...P.nk.map(x=>x*.65))))
  this.orient('head',chest.clone().multiply(E(...P.nk)))
  for(const [s,k] of [['l','L'],['r','R']]){
   const leg=P['leg'+k]
   this.legIK(s,V(...leg.a),V(...leg.k),leg.t,leg.u)
  }
  this.armsDone={}
  // Duas voltas: na segunda, o braço esquerdo já evita o direito.
  // Primeira passagem de pose(): só o corpo, para os alvos presos a ossos se resolverem; os braços
  // resolvem-se na segunda.
  if(P.__bodyOnly){this.group.updateMatrixWorld(true);return}
  for(const [s,k] of [['l','L'],['r','R'],['l','L']]){
   const sg=s==='l'?1:-1,arm=P['arm'+k],c=P['cl'+k]||[0,0]
   const hand=this.target(arm.h)
   // Ritmo escapulo-umeral: a clavícula sobe e avança com o braço, como a omoplata real.
   this.orient('clavicle_'+s,chest.clone().multiply(E(0,-sg*c[1],sg*c[0])))
   const v=hand.clone().sub(this.pos('upperarm_'+s)).applyQuaternion(chest.clone().invert()).normalize()
   const lift=Math.max(0,Math.acos(T.MathUtils.clamp(-v.y,-1,1))/D2R-50)
   const el=Math.min(36,lift*.34),pr=Math.min(22,10*Math.max(0,v.z)+22*Math.max(0,-sg*v.x))
   this.orient('clavicle_'+s,chest.clone().multiply(E(0,-sg*(c[1]+pr),sg*(c[0]+el))))
   this.contact=arm.touch||null
   this.solo=!!arm.solo
   this.ulnar=arm.f&&arm.f.fw!=null?arm.ulnar||0:0
   this.args=this.args||{};this.args[s]=[hand.clone(),this.target(arm.e),arm.f,arm.n,arm.g??.25,arm.tc??.3,this.solo,this.contact,Math.max(0,Math.min(1,arm.grip||0)),(arm.chase||0)>1e-3,this.ulnar]
   this.armIK(s,hand,this.target(arm.e),arm.f,arm.n,arm.g??.25,arm.tc??.3)
  }
  this.group.updateMatrixWorld(true);this.posed=true
 }

 twoBone(root,target,pole,a,c,floor=-9,straighten=true){
  // A articulação do meio dobra no máximo maxFlex graus (joelho 150, cotovelo 145).
  const minD=Math.sqrt(a*a+c*c-2*a*c*Math.cos((180-this.maxFlex)*D2R))
  const line=target.clone().sub(root);let d=T.MathUtils.clamp(line.length(),minD,a+c-.0015)
  const dir=line.normalize(),pl=pole.clone().sub(root).projectOnPlane(dir)
  if(pl.lengthSq()<1e-8)pl.set(0,0,1).projectOnPlane(dir)
  pl.normalize()
  let along=(a*a-c*c+d*d)/(2*d),h=Math.sqrt(Math.max(0,a*a-along*along))
  let base=root.clone().addScaledVector(dir,along)
  // No chão, a articulação do meio estica (a rótula pousa) antes de rodar o membro para o lado.
  // Soluções exatas (bissecção e ângulo analítico), sem passos: o membro não salta entre fotogramas.
  const at=(dd)=>{const al=(a*a-c*c+dd*dd)/(2*dd),hh=Math.sqrt(Math.max(0,a*a-al*al));return root.y+dir.y*al+pl.y*hh}
  // Só as pernas esticam (a rótula pousa); o cotovelo de bruços fica no chão e apenas roda.
  if(straighten&&at(d)<floor&&pl.y<0){
   const dMax=a+c-.0015
   if(at(dMax)>=floor){let lo=d,hi=dMax;for(let i=0;i<22;i++){const m=(lo+hi)/2;if(at(m)<floor)lo=m;else hi=m}d=hi}else d=dMax
   along=(a*a-c*c+d*d)/(2*d);h=Math.sqrt(Math.max(0,a*a-along*along));base=root.clone().addScaledVector(dir,along)
  }
  if(base.y+pl.y*h<floor-1e-5&&h>1e-4){
   const w=dir.clone().cross(pl),R=Math.hypot(pl.y,w.y),phi=Math.atan2(w.y,pl.y),Tt=(floor-base.y)/h
   let th=phi
   if(R>1e-6&&Math.abs(Tt)<R){const k=Math.acos(Tt/R),c1=phi+k,c2=phi-k,n=x=>Math.atan2(Math.sin(x),Math.cos(x));th=Math.abs(n(c1))<Math.abs(n(c2))?n(c1):n(c2)}
   pl.applyAxisAngle(dir,th)
  }
  const mid=base.addScaledVector(pl,h)
  return {mid,end:root.clone().addScaledVector(dir,d),hinge:dir.clone().cross(pl).normalize()}
 }
 legIK(s,ankle,knee,toe,up){
  const L=this.bind['len_'+s],b=this.b,sg=s==='l'?1:-1
  const bt=b['calf_'+s].p.clone().sub(b['thigh_'+s].p),bc=b['foot_'+s].p.clone().sub(b['calf_'+s].p)
  const H0=V(0,-1,0).cross(V(0,0,1))
  ankle=ankle.clone();knee=knee.clone()
  for(let pass=0;pass<4;pass++){
   const root=this.pos('thigh_'+s)
   this.maxFlex=150
   const r=this.twoBone(root,ankle,knee,L.th,L.ca,.056)
   // Rotação da anca dentro de ±40°: a dobradiça do joelho não pode girar mais do que a cabeça do fémur.
   const pel=this.delta('pelvis').invert(),th=r.mid.clone().sub(root).applyQuaternion(pel).normalize()
   const hn=H0.clone().applyQuaternion(Q().setFromUnitVectors(bt.clone().normalize(),th)).projectOnPlane(th).normalize()
   const h=r.hinge.clone().applyQuaternion(pel).projectOnPlane(th).normalize()
   const tw=Math.atan2(th.dot(hn.clone().cross(h)),hn.dot(h))/D2R,lim=40
   if(Math.abs(tw)>lim+1&&pass<3){
    const axis=ankle.clone().sub(root).normalize()
    knee=root.clone().add(knee.clone().sub(root).applyAxisAngle(axis,-(tw-Math.sign(tw)*lim)*D2R*.9))
    continue
   }
   this.orient('thigh_'+s,alignPair(bt,H0,r.mid.clone().sub(root),r.hinge))
   this.orient('calf_'+s,alignPair(bc,H0,r.end.clone().sub(r.mid),r.hinge))
   for(const n of ['thigh_twist_01_','thigh_twist_02_'])this.orient(n+s,this.delta('thigh_'+s))
   for(const n of ['calf_twist_01_','calf_twist_02_'])this.orient(n+s,this.delta('calf_'+s))
   this.footPose(s,toe,up)
   // O pé não atravessa o chão: sobe o tornozelo o que faltar e volta a resolver.
   const low=this.footLow(s)
   if(low<.012&&pass<3){ankle.y+=.014-low;continue}
   break
  }
 }
 // Tornozelo: dorsiflexão 20°, flexão plantar 50°, inversão/eversão 20°, sem torção do pé na perna.
 footPose(s,toe,up){
  const F=this.bind['foot_'+s],calf=this.delta('calf_'+s),inv=calf.clone().invert()
  const t=V(...toe).normalize().applyQuaternion(inv),u=V(...up).normalize().applyQuaternion(inv)
  const p0=Math.atan2(-F.T.y,F.T.z),y0=Math.asin(F.T.x)
  let pitch=Math.atan2(-t.y,Math.hypot(t.z,t.x)*Math.sign(t.z||1))-p0,yaw=Math.asin(T.MathUtils.clamp(t.x,-1,1))-y0
  pitch=T.MathUtils.clamp(pitch,-20*D2R,50*D2R);yaw=T.MathUtils.clamp(yaw,-15*D2R,15*D2R)
  const P=p0+pitch,Y=y0+yaw,tc=V(Math.sin(Y),-Math.sin(P)*Math.cos(Y),Math.cos(P)*Math.cos(Y)).normalize()
  // Inversão: rolar o pé à volta do seu eixo no máximo 20° a partir do neutro.
  const swing=Q().setFromUnitVectors(F.T,tc),n0=F.U.clone().applyQuaternion(swing).projectOnPlane(tc).normalize()
  const un=u.projectOnPlane(tc).normalize()
  let roll=un.lengthSq()>.5?Math.atan2(tc.dot(n0.clone().cross(un)),n0.dot(un)):0
  roll=T.MathUtils.clamp(roll,-20*D2R,20*D2R)
  const q=calf.clone().multiply(Q().setFromAxisAngle(tc,roll).multiply(swing))
  this.orient('foot_'+s,q)
  // Dedos: dobram no metatarso para assentar no chão em vez de o atravessar (até 60°).
  const side=V(1,0,0).applyQuaternion(q)
  let best=q
  for(let a=0;a<=60;a+=6){
   const qa=Q().setFromAxisAngle(side,-a*D2R).multiply(q)
   this.orient('ball_'+s,qa)
   best=qa
   if(this.at('ball_'+s,[0,-.012,.05]).y>.012)break
  }
 }
 footLow(s){
  // Calcanhar, planta e ponta, medidos na malha em pé.
  // Também o peito do pé e o dorso dos dedos, que tocam o chão quando se está de bruços.
  return Math.min(this.at('foot_'+s,[0,-.07,-.05]).y,this.at('foot_'+s,[0,-.075,.02]).y,this.at('ball_'+s,[0,-.015,0]).y,this.at('ball_'+s,[0,-.012,.05]).y,
   this.at('foot_'+s,[0,.03,.07]).y-.02,this.at('foot_'+s,[0,0,.12]).y-.02,this.at('ball_'+s,[0,.02,.02]).y-.012)
 }
 // Volumes que os braços não podem atravessar: tronco, bacia, pernas, cabeça, o outro braço
 // e o corpo do parceiro. Cápsulas presas aos ossos, medidas na malha de rua em pé.
 capsules(rig,skipArm){
  const C=[],cap=(a,pa,b,pb,r)=>C.push([rig.at(a,pa),rig.at(b,pb),r])
  // Tronco e bacia: duas cápsulas lado a lado dão a secção oval (largura ±0,2 m, peito +0,16 m).
  for(const x of [-.075,.075]){cap('spine_03',[x,-.02,.035],'spine_05',[x,.04,.03],.13);cap('pelvis',[x*.9,-.04,.045],'spine_03',[x*.9,0,.045],.125)}
  cap('neck_01',[0,0,0],'head',[0,0,.01],.06);cap('head',[0,.02,.03],'head',[0,.12,.04],.1)
  for(const s of ['l','r']){
   if(!(rig===this&&this.contact?.includes('thigh_'+s)))cap('thigh_'+s,[0,-.04,0],'calf_'+s,[0,0,0],.085);cap('calf_'+s,[0,0,0],'foot_'+s,[0,.02,0],.05);cap('foot_'+s,[0,-.03,0],'ball_'+s,[0,0,.04],.04)
   if(s===skipArm)continue
   if(rig.armsDone?.[s]){cap('upperarm_'+s,[0,0,0],'lowerarm_'+s,[0,0,0],.045);cap('lowerarm_'+s,[0,0,0],'hand_'+s,[0,0,0],.035);if(!rig.__noHands)cap('hand_'+s,[0,0,0],'middle_02_'+s,[0,0,0],.03)}
  }
  return C
 }
 obstacles(s){
  const C=this.capsules(this,s)
  // Uma mão que segura a do outro (solo) não o evita: só quem persegue se ajusta (regra das pegas).
  if(!this.solo)for(const o of Object.values(this.others)){
   if(!o.group.visible||!o.posed)continue
   const m=o.group.matrixWorld,back=this.group.matrixWorld.clone().invert()
   // As mãos do colega podem agarrar as nossas: só os braços e o corpo dele empurram.
   o.__noHands=true;const oc=this.capsules(o,null);o.__noHands=false
   for(const [a,b,r] of oc)C.push([a.applyMatrix4(m).applyMatrix4(back),b.applyMatrix4(m).applyMatrix4(back),r])
  }
  return C
 }
 // Punho: flexão 75°, extensão 70°, desvio 25°, prono-supinação 95° a partir do antebraço.
 wrist(s,lo,fd,nd){
  if(this.mao&&fd.fw==null)return this.punhoMao(s,lo,fd,nd)
  const B=this.bind['hand_'+s],inv=lo.clone().invert(),S=B.F.clone().cross(B.N).normalize()
  // 'fore': dedos na linha do próprio antebraço, com o desvio cubital pedido (ulnar).
  const u=(this.ulnar||0)*D2R,fore=B.F.clone().multiplyScalar(Math.cos(u)).addScaledVector(S,Math.sin(u)*this.bind['chir_'+s])
  const f=fd.fw!=null?V(...fd.fv).applyQuaternion(inv).addScaledVector(fore,fd.fw).normalize():V(...fd).normalize().applyQuaternion(inv),n=V(...nd).normalize().applyQuaternion(inv)
  const fx=T.MathUtils.clamp(Math.atan2(f.dot(B.N),f.dot(B.F)),-70*D2R,75*D2R),dv=T.MathUtils.clamp(Math.atan2(f.dot(S),f.dot(B.F)),-25*D2R,25*D2R)
  const fc=B.F.clone().add(B.N.clone().multiplyScalar(Math.tan(fx))).add(S.clone().multiplyScalar(Math.tan(dv))).normalize()
  const sw=Q().setFromUnitVectors(B.F,fc),n0=B.N.clone().applyQuaternion(sw).projectOnPlane(fc).normalize(),nn=n.projectOnPlane(fc).normalize()
  const roll=nn.lengthSq()>.5?T.MathUtils.clamp(Math.atan2(fc.dot(n0.clone().cross(nn)),n0.dot(nn)),-95*D2R,95*D2R):0
  return lo.clone().multiply(Q().setFromAxisAngle(fc,roll).multiply(sw))
 }
 // Punho visto na própria mão: a palma roda com o rádio, por isso a flexão e o desvio não dependem da pronação.
 palma(s,lo,h){
  const B=this.bind['hand_'+s],S=B.F.clone().cross(B.N).normalize(),bl=this.b['hand_'+s].p.clone().sub(this.b['lowerarm_'+s].p).normalize()
  const a=bl.clone().applyQuaternion(lo).applyQuaternion(h.clone().invert())
  return {fx:-Math.atan2(a.dot(B.N),a.dot(B.F))/D2R,dv:-Math.asin(T.MathUtils.clamp(a.dot(S),-1,1))/D2R,a,B,S,bl}
 }
 pede(s,fd,nd){
  const B=this.bind['hand_'+s],base=(f,n)=>{const x=f.clone().normalize(),y=n.clone().addScaledVector(x,-n.dot(x)).normalize();return Q().setFromRotationMatrix(new T.Matrix4().makeBasis(x,y,x.clone().cross(y)))}
  return base(V(...fd),V(...nd)).multiply(base(B.F,B.N).invert())
 }
 punhoMao(s,lo,fd,nd){
  let h=this.pede(s,fd,nd);const p=this.palma(s,lo,h),{B,S,bl}=p,fx=T.MathUtils.clamp(p.fx,-70,75)*D2R,dv=T.MathUtils.clamp(p.dv,-25,25)*D2R
  const c=B.F.clone().multiplyScalar(Math.cos(fx)).addScaledVector(B.N,-Math.sin(fx)).multiplyScalar(Math.cos(dv)).addScaledVector(S,-Math.sin(dv)).normalize()
  h.multiply(Q().setFromUnitVectors(c,p.a))
  const rel=lo.clone().invert().multiply(h),w=this.pronacao(rel,bl),k=T.MathUtils.clamp(w,-95,95)-w
  return k?lo.clone().multiply(Q().setFromAxisAngle(bl,k*D2R)).multiply(lo.clone().invert()).multiply(h):h
 }
 pronacao(rel,bl){const w=2*Math.atan2(V(rel.x,rel.y,rel.z).dot(bl),rel.w)/D2R;return w>180?w-360:w<-180?w+360:w}
 static depth(C,p,r){
  // Empurrão para fora de todas as cápsulas (soma dos piores por cápsula).
  const out=V(),seg=new T.Line3(),cp=V();let pen=0
  for(const [a,b,R] of C){seg.set(a,b);seg.closestPointToPoint(p,true,cp);const d=cp.distanceTo(p),k=R+r-d;if(k>0){pen+=k;out.addScaledVector(d>1e-6?p.clone().sub(cp).divideScalar(d):V(0,1,0),k)}}
  return {pen,out}
 }
 armIK(s,hand,elbow,fd,nd,curl,thumb){
  const L=this.bind['len_'+s],b=this.b,root=this.pos('upperarm_'+s)
  this.maxFlex=145
  const C=this.obstacles(s)
  // Pele do colega só à volta do alcance desta mão (40 cm), deformada uma vez por braço.
  if(!this.solo)for(const o of Object.values(this.others))if(o.surf&&o.group.visible&&o.posed){o.skin?.follow?.();this.group.updateMatrixWorld(true);o.surf.nearSkin(hand.clone().applyMatrix4(this.group.matrixWorld),.4)}
  let H=hand.clone(),E=elbow.clone(),r=null;const E0=elbow.clone()
  // Custo de rotação: úmero fora de -80° (externa) a 60° (interna). Entra na
  // escolha do cotovelo para o braço não torcer sobre si próprio quando estica.
  const bu0=b['lowerarm_'+s].p.clone().sub(b['upperarm_'+s].p),bl0=b['hand_'+s].p.clone().sub(b['lowerarm_'+s].p),ax0=bu0.clone().normalize()
  const Hh=this.bind['arm_'+s].hinge.clone(),clI=this.delta('clavicle_'+s).invert(),sgn=s==='l'?1:-1
  const ex=(x,lo,hi,k)=>x>hi?((x-hi)/k)**2:x<lo?((lo-x)/k)**2:0
  const rotCost=(rk)=>{
   const up=alignPair(bu0,Hh,rk.mid.clone().sub(root),rk.hinge),rel=clI.clone().multiply(up);if(rel.w<0)rel.set(-rel.x,-rel.y,-rel.z,-rel.w)
   const tw=2*Math.atan2(V(rel.x,rel.y,rel.z).dot(ax0),rel.w)/D2R*sgn
   let c=ex(tw,-80,60,30)
   if(this.exact){
    c=ex(tw,-70,45,12)
    const B=this.bind['hand_'+s],lo=alignPair(bl0,Hh,rk.end.clone().sub(rk.mid),rk.hinge),inv=lo.clone().invert(),S=B.F.clone().cross(B.N).normalize()
    const f=V(...fd).normalize().applyQuaternion(inv),n=V(...nd).normalize().applyQuaternion(inv)
    const fx=Math.atan2(f.dot(B.N),f.dot(B.F))/D2R,dv=Math.atan2(f.dot(S),f.dot(B.F))/D2R
    const sw2=Q().setFromUnitVectors(B.F,f),n0=B.N.clone().applyQuaternion(sw2).projectOnPlane(f).normalize(),nn=n.projectOnPlane(f).normalize()
    const roll=Math.atan2(f.dot(n0.clone().cross(nn)),n0.dot(nn))/D2R
    if(this.mao){const p=this.palma(s,lo,this.pede(s,fd,nd));c+=ex(p.fx,-45,50,25)+ex(p.dv,-14,14,12)+ex(this.pronacao(lo.clone().invert().multiply(this.pede(s,fd,nd)),p.bl),-70,70,15)}
    else c+=ex(fx,-45,50,25)+ex(dv,-14,14,12)+ex(roll,-70,70,30)
   }
   return .01*c}
  const armPen=(r)=>{let pen=0
   for(const t of [.55,.85])pen+=Rig.depth(C,root.clone().lerp(r.mid,t),this.exact?.06:.035).pen
   for(const t of [.2,.5,.85])pen+=Rig.depth(C,r.mid.clone().lerp(r.end,t),this.exact?.045:.03).pen
   return pen}
  for(let it=0;it<8;it++){
   // O polo parte sempre do pedido (E0), sem acumular rotações entre iterações.
   E=E0.clone();r=this.twoBone(root,H,E,L.ua,L.la,.045,false)
   let pen=armPen(r)
   // Cotovelo: roda à volta da linha ombro-mão para sair do corpo. Escolha contínua (média
   // ponderada pelos custos), para o braço não saltar entre soluções de um fotograma para outro.
   {
    const axis=H.clone().sub(root).normalize(),tau=.001,cs=[],dado=this.exact&&this.giro?this.giro[s]:null
    for(let k=-30;k<=30&&dado==null;k++){
     const ang=k*3,Ek=k?root.clone().add(E.clone().sub(root).applyAxisAngle(axis,ang*D2R)):E
     const rk=k?this.twoBone(root,H,Ek,L.ua,L.la,.045,false):r
     cs.push([ang,(k?armPen(rk):pen)+rotCost(rk)+.0001*(ang/9)**2])
    }
    const cmin=Math.min(...cs.map(x=>x[1]));let sw=0,sa=0
    for(const [a2,c] of cs){const w=Math.exp(-(c-cmin)/tau);sw+=w;sa+=w*a2}
    const ang=dado??sa/sw;(this.giroDe??={})[s]=ang
    if(Math.abs(ang)>.05){E=root.clone().add(E.clone().sub(root).applyAxisAngle(axis,ang*D2R));r=this.twoBone(root,H,E,L.ua,L.la,.045,false)}
   }
   // O antebraço que ainda toca num volume empurra a mão para fora pela mesma normal.
   const fpush=V();for(const t of [.35,.65,.9])fpush.add(Rig.depth(C,r.mid.clone().lerp(r.end,t),.032).out)
   // Mão: pulso, palma e dedos ficam à superfície do que tocam.
   // Orientação real da mão (com o punho já limitado) para a palma e os dedos.
   const blo=b['hand_'+s].p.clone().sub(b['lowerarm_'+s].p),H0a=this.bind['arm_'+s].hinge.clone()
   const hq=this.wrist(s,alignPair(blo,H0a,r.end.clone().sub(r.mid),r.hinge),fd,nd),B=this.bind['hand_'+s]
   const dir=B.F.clone().applyQuaternion(hq),palm=B.N.clone().applyQuaternion(hq),push=V()
   // Pontas dos dedos já dobradas pelo fecho da mão (g): é aí que tocam o chão ao puxar.
   const pts=[[r.end.clone(),.034],[r.end.clone().addScaledVector(dir,.06).addScaledVector(palm,.012),.035],[r.end.clone().addScaledVector(dir,.11).addScaledVector(palm,.02),.025],[r.end.clone().addScaledVector(dir,.12-.05*curl).addScaledVector(palm,.025+.06*curl),.012]]
   for(const [p,rad] of pts){const d=Rig.depth(C,p,rad);push.add(d.out)}
   // Tronco do colega pela malha real (fatias da pele), não só pela cápsula.
   if(!this.solo)for(const o of Object.values(this.others)){
    if(!o.surf||!o.group.visible||!o.posed)continue
    this.group.updateMatrixWorld(true)
    const m=this.group.matrixWorld,iq=this.group.getWorldQuaternion(Q()).invert()
    for(const [p,rad] of [...pts,...[.35,.65,.9].map(t=>[r.mid.clone().lerp(r.end,t),.032])]){
     const w=o.surf.skinPush(p.clone().applyMatrix4(m),rad+.006);if(w)push.add(w.applyQuaternion(iq))}
   }
   // Margem para a mão mais comprida dos corpos de rua (até 4 cm além do SK_Ladrao).
   const lo=Math.min(...pts.map(([p,rad])=>p.y-rad*.8))-.02
   if(lo<0)push.y+=-lo
   push.addScaledVector(fpush,.7)
   // Passo amortecido: o empurrão converge em vez de oscilar entre contactos.
   if(this.exact)break
   H.addScaledVector(push,.55)
  }
  this.armsDone=this.armsDone||{};this.armsDone[s]=true
  const bu=b['lowerarm_'+s].p.clone().sub(b['upperarm_'+s].p),bl=b['hand_'+s].p.clone().sub(b['lowerarm_'+s].p)
  // The bind hinge is measured with the elbow on the pole side, the same convention as twoBone.
  const H0=this.bind['arm_'+s].hinge.clone()
  const up=alignPair(bu,H0,r.mid.clone().sub(root),r.hinge)
  this.orient('upperarm_'+s,up)
  // O úmero roda dentro do ombro; a pele do deltoide só acompanha metade (twist_01) e três quartos (twist_02).
  {const cl=this.delta('clavicle_'+s),rel=cl.clone().invert().multiply(up),ax=bu.clone().normalize()
   const pr=V(rel.x,rel.y,rel.z).projectOnVector(ax),tw=Q().set(pr.x,pr.y,pr.z,rel.w).normalize(),swing=rel.clone().multiply(tw.clone().invert())
   for(const [t,k] of [['upperarm_twist_01_',.5],['upperarm_twist_02_',.75]])this.orient(t+s,cl.clone().multiply(swing).multiply(Q().slerp(tw,k)))}
  const lo=alignPair(bl,H0,r.end.clone().sub(r.mid),r.hinge)
  this.orient('lowerarm_'+s,lo)
  const hq=this.wrist(s,lo,fd,nd)
  // Spread the wrist roll over the forearm twist bones so the skin does not wrap.
  const axis=bl.clone().normalize(),rel=lo.clone().invert().multiply(hq)
  const proj=V(rel.x,rel.y,rel.z).projectOnVector(axis),tw=Q().set(proj.x,proj.y,proj.z,rel.w).normalize()
  for(const [t,k] of [['lowerarm_twist_02_',.35],['lowerarm_twist_01_',.7]])this.orient(t+s,lo.clone().multiply(Q().slerp(tw,k)))
  this.orient('hand_'+s,hq)
  this.hands=this.hands||{};this.hands[s]={hq,curl,thumb}
  this.fingers(s)
 }
 // Fecho nominal de cada dedo (indicador, médio, anelar, mindinho) e do polegar.
 fingerC(s){const {curl,thumb}=this.hands[s];return [...FINGERS.map((f,i)=>Math.min(1.1,FREST[i]*(1-curl)+curl*FMUL[i])),thumb]}
 // Mão anatómica: cascata de repouso (do indicador ao mindinho cada dedo dobra mais), dedos que se
 // afastam com a mão aberta e se juntam ao fechar, concha dos metacarpos do anelar e do mindinho
 // ao agarrar, e polegar que se opõe à palma em vez de só dobrar num plano. over: fecho por dedo.
 fingers(s,over,only){
  const {hq,curl,thumb}=this.hands[s],abd=this.bind['abd_'+s],sgA=1,cn=this.fingerC(s)
  FINGERS.forEach((f,i)=>{
   if(only!=null&&only!==i)return
   const ax=this.bind[f+'_'+s],c=over?.[i]??cn[i],J=Array.isArray(c)?c:null
   const cup=Q().setFromAxisAngle(ax,FCUP[i]*curl*D2R),meta=hq.clone().multiply(cup)
   this.orient(f+'_metacarpal_'+s,meta)
   const ab=Q().setFromAxisAngle(abd,sgA*(FSPREAD[i]*(1-curl)+FJOIN[i]*curl)*D2R),base=meta.clone().multiply(ab)
   let a=0
   ;['01','02','03'].forEach((j,k)=>{a+=J?J[k]:CURL[k]*c;this.orient(f+'_'+j+'_'+s,base.clone().multiply(Q().setFromAxisAngle(ax,a*D2R)))})
  })
  if(only!=null&&only!==4)return
  const th=over?.[4]??thumb,TJ=Array.isArray(th)?th:null
  const op=Q().setFromAxisAngle(this.bind['opp_'+s],THOPP*(over?.[5]??(.2+.8*Math.min(1,TJ?thumb:th)))*D2R),tb=hq.clone().multiply(op)
  let a=0
  ;['01','02','03'].forEach((j,i)=>{a+=TJ?TJ[i]:THUMB[i]*Math.min(1.2,.12+th);this.orient('thumb_'+j+'_'+s,tb.clone().multiply(Q().setFromAxisAngle(this.bind['thumb_'+s],a*D2R)))})
 }
 // Volta a resolver um braço com outro alvo da mão (pega: quem persegue afasta-se do outro).
 rearm(s,hand){const a=this.args[s];this.solo=a[6];this.contact=a[7];this.ulnar=a[10];this.armIK(s,hand.clone(),a[1],a[2],a[3],a[4],a[5]);this.group.updateMatrixWorld(true);this.skin?.follow()}
}

// ---- Interpolação de poses -------------------------------------------------------------
// Uma pose é uma árvore de números. Os alvos podem estar presos a um osso: {s,p}.
export function clone(x){return JSON.parse(JSON.stringify(x))}
export function merge(base,over){
 const out=clone(base)
 for(const [k,v] of Object.entries(over||{})){
  if(v&&typeof v==='object'&&!Array.isArray(v)&&out[k]&&typeof out[k]==='object'&&!Array.isArray(out[k])&&!('s' in v))out[k]=merge(out[k],v)
  else out[k]=clone(v)
 }
 return out
}
// Combinação linear de chaves: w = [[pose,peso],...]. Os alvos presos a ossos guardam a lista.
function comb(list){
 const [a]=list[0]
 const target=x=>x&&typeof x==='object'&&!Array.isArray(x)&&('s' in x||'mix' in x||'arm' in x||'toward' in x||'line' in x||'fore' in x)
 if(list.some(([x])=>target(x)))return {mix:list}
 if(typeof a==='number')return list.reduce((s,[x,w])=>s+x*w,0)
 if(Array.isArray(a))return a.map((_,i)=>comb(list.map(([x,w])=>[x[i],w])))
 if(a&&typeof a==='object'){
  const G=k=>k==='grip'||k==='chase'||k==='ulnar',o={}
  for(const k in a)o[k]=comb(list.map(([x,w])=>[k in x?x[k]:G(k)?0:a[k],w]))
  // A pega entra e sai aos poucos: uma chave sem ela conta como 0.
  for(const k of ['grip','chase','ulnar'])if(!(k in a)&&list.some(([x])=>x&&typeof x==='object'&&k in x))o[k]=comb(list.map(([x,w])=>[x&&k in x?x[k]:0,w]))
  return o
 }
 return list.reduce((best,x)=>x[1]>best[1]?x:best)[0]
}
// Resolve os alvos depois de o corpo estar colocado. {r:'outro'} usa o esqueleto do parceiro.
export function resolve(rig,t){
 if(Array.isArray(t))return t
 // Direções com 'fore' (linha do antebraço, só conhecida depois do IK) misturam-se por peso: {fv,fw}.
 if(t.mix){const rs=t.mix.map(([x,w])=>[resolve(rig,x),w])
  if(rs.some(([x])=>x&&x.fw!=null)){const fv=V();let fw=0;for(const [x,w] of rs){if(x.fw!=null){fv.addScaledVector(V(...x.fv),w);fw+=x.fw*w}else fv.addScaledVector(V(...x),w)}return {fv:fv.toArray(),fw}}
  return rs.reduce((s,[x,w])=>s.addScaledVector(V(...x),w),V()).toArray()}
 // Punho neutro {arm:1}: os dedos seguem a linha ombro→mão, sem dobrar o punho.
 if(t.arm)return rig.__reach.clone().normalize().toArray()
 if(t.fore)return {fv:[0,0,0],fw:1}
 // Direção da mão para um ponto (ex.: o ombro de quem puxa): {toward:{s,p,r}}.
 // Ponto na linha entre o próprio ombro e outro alvo (ex.: o ombro de quem puxa), a ext do comprimento
 // do braço: o braço fica esticado na linha do puxão. {line:{a:osso,b:alvo,ext}}
 if(t.line){const A=rig.pos(t.line.a),B=V(...resolve(rig,t.line.b)),L=rig.bind['len_'+t.line.a.slice(-1)];const D=B.sub(A),d=Math.min((L.ua+L.la)*(t.line.ext??.9),D.length()*(t.line.share??1));return A.addScaledVector(D.normalize(),d).toArray()}
 if(t.toward){const p=V(...resolve(rig,t.toward));return p.sub(rig.__reachHand).normalize().toArray()}
 const R=t.r?rig.others[t.r]:rig
 // Ponto no prolongamento de um osso até outro: {s,to,k} (k=1 é o próprio 'to').
 if(t.to){const p=R.pos(t.s).lerp(R.pos(t.to),t.k??1).applyMatrix4(R.group.matrixWorld);return p.applyMatrix4(rig.group.matrixWorld.clone().invert()).toArray()}
 // Direção presa a um osso: {s,d}.
 if(t.d){const q=R.group.getWorldQuaternion(Q()).multiply(R.delta(t.s));return V(...t.d).applyQuaternion(q).applyQuaternion(rig.group.getWorldQuaternion(Q()).invert()).toArray()}
 const p=R.at(t.s,t.p).applyMatrix4(R.group.matrixWorld)
 return p.applyMatrix4(rig.group.matrixWorld.clone().invert()).toArray()
}
// Chaves [{t,pose,hold}] numa spline de Hermite com tangentes pelo tempo. hold pára na chave.
export function weights(keys,t){
 const n=keys.length
 if(t<=keys[0].t)return [[keys[0].pose,1]]
 if(t>=keys[n-1].t)return [[keys[n-1].pose,1]]
 let i=0;while(keys[i+1].t<t)i++
 const k0=keys[i-1],k1=keys[i],k2=keys[i+1],k3=keys[i+2]
 let f=(t-k1.t)/(k2.t-k1.t)
 if(k2.e==='l')return [[k1.pose,1-f],[k2.pose,f]]
 const span=k2.t-k1.t
 const s1=!k0||k1.hold?0:span/(k2.t-k0.t),s2=!k3||k2.hold?0:span/(k3.t-k1.t)
 const f2=f*f,f3=f2*f,h00=2*f3-3*f2+1,h10=f3-2*f2+f,h01=-2*f3+3*f2,h11=f3-f2
 const w=[[k1.pose,h00-h11*s2],[k2.pose,h01+h10*s1]]
 if(k0&&s1)w.push([k0.pose,-h10*s1])
 if(k3&&s2)w.push([k3.pose,h11*s2])
 return w
}
export function sample(keys,t){return comb(weights(keys,t))}
export function blend(list){return comb(list)}
// Aplica uma pose com alvos mistos: o corpo primeiro, os braços depois.
export function pose(rig,P){
 const arms={L:P.armL,R:P.armR},flat=clone(P)
 rig.apply({...flat,__bodyOnly:true})
 // Ossos do próprio corpo em que a mão pousa de propósito (ex.: mão na coxa): não a empurram.
 const touchOf=h=>!h||Array.isArray(h)?[]:h.mix?h.mix.flatMap(([x])=>touchOf(x)):(!h.r&&h.s?[h.s]:[])
 const fix=k=>{const h=resolve(rig,arms[k].h);rig.__reach=V(...h).sub(rig.pos(k==='L'?'upperarm_l':'upperarm_r'));rig.__reachHand=V(...h)
  return {...arms[k],touch:touchOf(arms[k].h),h,e:resolve(rig,arms[k].e),f:resolve(rig,arms[k].f),n:resolve(rig,arms[k].n)}}
 // ulnar: os dedos rodam na palma para o lado do mindinho (desvio cubital do punho), como ao segurar
 // uma corda que passa na diagonal da palma.
 const uln=(k,a)=>{const g=a.ulnar||0;if(Math.abs(g)<1e-3||a.f.fw!=null)return a
  const n=V(...a.n).normalize(),f=V(...a.f),fp=f.addScaledVector(n,-f.dot(n)).normalize(),sr=n.clone().cross(fp).multiplyScalar(rig.bind['chir_'+(k==='L'?'l':'r')])
  return {...a,f:fp.multiplyScalar(Math.cos(g*D2R)).addScaledVector(sr,-Math.sin(g*D2R)).toArray()}}
 rig.apply({...flat,armL:uln('L',fix('L')),armR:uln('R',fix('R'))})
 if(rig.skin)rig.skin.follow()
}

// Dois corpos que se agarram dependem um do outro: resolve-se duas vezes para os contactos fecharem.
// fast: uma passagem por corpo; o caído vê o colega do fotograma anterior (pré-visualização ao vivo).
export function poseBoth(a,P,b,R,fast,ck){
 b.group.visible=!!R
 if(!R){b.posed=false;pose(a,P);return}
 if(fast){pose(a,P);pose(b,R);gripSolve(a,b,ck);return}
 pose(a,P);pose(b,R);pose(a,P);pose(b,R);gripSolve(a,b)
}

// ---- Pega: uma mão agarra o pulso do outro ----------------------------------------------
// O antebraço e a palma de cada corpo viram um volume medido na própria malha visível: fatias de
// 1 cm ao longo do osso, com o raio da pele a cada 15°. Quem persegue afasta a mão até nenhuma palma
// nem antebraço entrar no outro; depois cada dedo, nas duas mãos, fecha até tocar na pele, sem a
// atravessar. Só quem persegue se mexe; o outro mantém o alvo.
const GTOL=.003,GM=.25
export function gripData(rig){
 if(rig.__grip!==undefined)return rig.__grip
 const meshes=[];rig.skin?.model.traverse(o=>{if(o.isSkinnedMesh)meshes.push(o)})
 if(!meshes.length)return rig.__grip=null
 rig.skin.model.updateMatrixWorld(true)
 const G={meshes,side:{}}
 for(const s of ['l','r']){
  const reF=new RegExp('^(index|middle|ring|pinky|thumb)_0[123]_'+s+'$'),rePalm=new RegExp('^(hand_'+s+'|[a-z]+_metacarpal_'+s+')$'),reFore=new RegExp('^lowerarm(_twist_0\\d)?_'+s+'$')
  const pts={palm:[],fore:[],base:[],index:[],middle:[],ring:[],pinky:[],thumb:[]},raw={palm:[],fore:[]},prox=[]
  meshes.forEach((m,mi)=>{
   const g=m.geometry,P=g.attributes.position,si=g.attributes.skinIndex,sw=g.attributes.skinWeight,names=m.skeleton.bones.map(b=>b.name),bi=m.skeleton.boneInverses
   const cnt={}
   for(let i=0;i<P.count;i++){
    let j=0,w=-1;for(let k=0;k<4;k++){const x=sw.getComponent(i,k);if(x>w){w=x;j=si.getComponent(i,k)}}
    const n=names[j],mf=n.match(reF),k=mf?mf[1]:rePalm.test(n)?'palm':reFore.test(n)?'fore':null
    if(!k)continue
    if(k==='palm'||k==='fore')raw[k].push([mi,i])
    cnt[k]=(cnt[k]||0)+1
    if(cnt[k]%(k==='fore'?4:k==='palm'?2:3))continue
    pts[k].push([mi,j,V().fromBufferAttribute(P,i).applyMatrix4(m.bindMatrix).applyMatrix4(bi[j])])
    // Falanges proximais: quase não fecham, por isso contam como palma ao afastar as mãos.
    if(mf&&n.includes('_01_')&&mf[1]!=='thumb')pts.base.push(pts[k][pts[k].length-1])
   }
  })
  for(const [part,bn,cn,s0,s1] of [['fore','lowerarm_'+s,'hand_'+s,.35,1.06],['palm','hand_'+s,'middle_01_'+s,-.2,1.1]]){
   const byMesh={};for(const [mi,i] of raw[part])(byMesh[mi]??=[]).push(i)
   for(const mi in byMesh){const px=buildProx(meshes[mi],+mi,bn,cn,byMesh[mi],s0,s1);if(px)prox.push(px)}
  }
  // Antebraço: só a metade junto ao pulso entra no teste (é aí que a outra mão agarra).
  const fp=prox.find(p=>p.part==='fore')
  if(fp)pts.fore=pts.fore.filter(([mi,j,L])=>{const m=meshes[mi],x=L.clone().applyMatrix4(m.skeleton.boneInverses[j].clone().invert()).applyMatrix4(m.skeleton.boneInverses[fp.j]);return x.dot(fp.A)/fp.Lax>.45})
  // Dedos do outro como cápsulas por falange (raio mediano da própria pele): os dedos das duas mãos
  // não se atravessam.
  const caps=[],m0=meshes[0]
  for(const f of ['index','middle','ring','pinky','thumb'])['01','02','03'].forEach((j,k)=>{
   const n=f+'_'+j+'_'+s,nx=k<2?f+'_0'+(k+2)+'_'+s:null
   let best=null;meshes.forEach((m,mi)=>{const names=m.skeleton.bones.map(b=>b.name),bj=names.indexOf(n);if(bj<0)return
    const bi=m.skeleton.boneInverses,inv=x=>V().applyMatrix4(bi[x].clone().invert()).applyMatrix4(bi[bj])
    const ax=nx?inv(names.indexOf(nx)):inv(names.indexOf(f+'_02_'+s)).negate(),A=ax.clone().normalize(),P=m.geometry.attributes.position,si=m.geometry.attributes.skinIndex,sw=m.geometry.attributes.skinWeight
    const rs=[];let len=nx?ax.length():0
    for(let i=0;i<P.count;i++){let b=0,w=-1;for(let q=0;q<4;q++){const x=sw.getComponent(i,q);if(x>w){w=x;b=si.getComponent(i,q)}}if(b!==bj)continue
     const x=V().fromBufferAttribute(P,i).applyMatrix4(m.bindMatrix).applyMatrix4(bi[bj]),t=x.dot(A);if(!nx)len=Math.max(len,t);rs.push(x.addScaledVector(A,-t).length())}
    if(rs.length>5){rs.sort((x,y)=>x-y);const sc=m.skeleton.bones[bj].getWorldPosition(V()).distanceTo(m.skeleton.bones[names.indexOf(nx||f+'_02_'+s)].getWorldPosition(V()))/(nx?ax.length():ax.length())
     best={mi,j:bj,A,len,r:rs[Math.floor(rs.length*.5)],sc}}})
   if(best){best.base=j==='01'||(f==='thumb'&&j==='02');caps.push(best)}})
  G.side[s]={pts,prox,caps}
 }
 return rig.__grip=G
}
function buildProx(m,mi,bn,cn,verts,s0,s1){
 const names=m.skeleton.bones.map(b=>b.name),j=names.indexOf(bn),jc=names.indexOf(cn);if(j<0||jc<0)return null
 const bi=m.skeleton.boneInverses,end=V().applyMatrix4(bi[jc].clone().invert()).applyMatrix4(bi[j]),Lax=end.length(),A=end.clone().normalize()
 const sc=m.skeleton.bones[j].getWorldPosition(V()).distanceTo(m.skeleton.bones[jc].getWorldPosition(V()))/Lax
 const U=Math.abs(A.x)<.9?V(1,0,0):V(0,1,0);U.addScaledVector(A,-U.dot(A)).normalize();const W=A.clone().cross(U)
 const nS=Math.max(2,Math.ceil((s1-s0)*Lax*sc/.01)),nB=24,bins=Array.from({length:nS},()=>[]),P=m.geometry.attributes.position
 for(const i of verts){const x=V().fromBufferAttribute(P,i).applyMatrix4(m.bindMatrix).applyMatrix4(bi[j]),t=x.dot(A)/Lax;if(t<s0||t>s1)continue
  bins[Math.min(nS-1,Math.floor((t-s0)/(s1-s0)*nS))].push([x.dot(U),x.dot(W)])}
 const cen=[],R=[]
 for(const p of bins){
  if(p.length<8){cen.push(null);R.push(null);continue}
  const cu=p.reduce((a,x)=>a+x[0],0)/p.length,cw=p.reduce((a,x)=>a+x[1],0)/p.length,r=new Array(nB).fill(0)
  for(const [u,w] of p){const b=((Math.round(Math.atan2(w-cw,u-cu)/(2*Math.PI)*nB)%nB)+nB)%nB;r[b]=Math.max(r[b],Math.hypot(u-cu,w-cw))}
  if(!r.some(x=>x)){cen.push(null);R.push(null);continue}
  const f=r.slice();for(let b=0;b<nB;b++)if(!r[b]){let l=1;while(!r[(b-l+nB)%nB])l++;let h=1;while(!r[(b+h)%nB])h++;f[b]=(r[(b-l+nB)%nB]*h+r[(b+h)%nB]*l)/(l+h)}
  cen.push([cu,cw]);R.push(f)
 }
 for(let k=0;k<nS;k++)if(!R[k])for(let d=1;d<nS;d++){const q=R[k-d]?k-d:R[k+d]?k+d:-1;if(q>=0){R[k]=R[q];cen[k]=cen[q];break}}
 if(!R.some(Boolean))return null
 return {part:bn.startsWith('hand')?'palm':'fore',mi,j,A,U,W,Lax,sc,s0,s1,nS,nB,cen,R}
}
const boneM=(m,j)=>m.matrixWorld.clone().multiply(m.bindMatrixInverse).multiply(m.skeleton.bones[j].matrixWorld)
export function gripPts(G,list){const c=new Map();return list.map(([mi,j,L])=>{const k=mi*4096+j;let M=c.get(k);if(!M){M=boneM(G.meshes[mi],j);c.set(k,M)}return L.clone().applyMatrix4(M)})}
// Volume do outro num instante: as matrizes de cada parte, para muitos pontos.
export function gripVol(G,s,noCaps){
 const v=G.side[s].prox.map(px=>{const M=boneM(G.meshes[px.mi],px.j);return [px,M.clone().invert(),M]})
 // Cápsulas dos dedos em mundo: [null,a,b,raio].
 // noCaps: só as falanges que quase não mexem ao fechar (proximais e base do polegar), para afastar as mãos.
 for(const c of G.side[s].caps||[]){if(noCaps&&!c.base)continue;const M=boneM(G.meshes[c.mi],c.j),a=V().applyMatrix4(M),b=c.A.clone().multiplyScalar(c.len).applyMatrix4(M);v.push([null,a,b,c.r*c.sc])}
 return v}
export function gripPen(vol,pts){
 let best=-1;const dir=V()
 const seg=new T.Line3(),cp=V()
 for(const p of pts)for(const [px,Mi,M,cr] of vol){
  if(!px){seg.set(Mi,M);seg.closestPointToPoint(p,true,cp);const dd=cp.distanceTo(p),d=cr*.92-dd;if(d>best)best=d;if(d>0&&dd>1e-6)dir.addScaledVector(p.clone().sub(cp).divideScalar(dd),d);continue}
  const x=p.clone().applyMatrix4(Mi),t=x.dot(px.A)/px.Lax;if(t<px.s0||t>px.s1)continue
  const k=Math.min(px.nS-1,Math.floor((t-px.s0)/(px.s1-px.s0)*px.nS)),c=px.cen[k],r=px.R[k]
  const u=x.dot(px.U)-c[0],w=x.dot(px.W)-c[1],rho=Math.hypot(u,w)
  const a=(Math.atan2(w,u)/(2*Math.PI)*px.nB+px.nB)%px.nB,b0=Math.floor(a),f=a-b0
  const d=(r[b0%px.nB]*(1-f)+r[(b0+1)%px.nB]*f-rho)*px.sc
  if(d>best)best=d
  if(d>0&&rho>1e-6)dir.addScaledVector(px.U.clone().multiplyScalar(u/rho).addScaledVector(px.W,w/rho).transformDirection(M),d)
 }
 return {d:best,dir}
}
// Pega já resolvida por instante (pré-visualização): o afastamento e o fecho de cada dedo, a 60 por segundo.
const GCACHE=new Map(),GDEV=22*Math.PI/180,GGAP=.07,GFR=4
const gripNormal=(r,o,s)=>{const nW=o.bind['hand_'+s].N.clone().applyQuaternion(o.group.getWorldQuaternion(Q()).multiply(o.delta('hand_'+s)));return nW.transformDirection(r.group.matrixWorld.clone().invert())}
export function gripSolve(a,b,ck){
 if(!a.group.visible||!b.group.visible)return
 const who=[[a,b],[b,a]].map(([r,o])=>{for(const s of ['r','l']){const g=r.args?.[s];if(g&&g[8]>1e-3)return {r,o,s,w:g[8],chase:g[9]}}return null}).filter(Boolean)
 if(!who.length)return
 const Ga=gripData(a),Gb=gripData(b);if(!Ga||!Gb)return
 const tag=who.map(x=>(x.r===a?'a':'b')+x.s+(x.chase?'c':'')).join()
 if(ck){const q=ck.t*60,fl=Math.floor(q);let q0=null,q1=null
  for(let k=0;k<3&&q0==null;k++)if(GCACHE.has(ck.id+'|'+(fl-k)))q0=fl-k
  for(let k=1;k<4&&q1==null;k++)if(GCACHE.has(ck.id+'|'+(fl+k)))q1=fl+k
  let A0=q0!=null&&GCACHE.get(ck.id+'|'+q0),A1=q1!=null&&GCACHE.get(ck.id+'|'+q1)
  // Junto ao início ou ao fim da pega (o vizinho tem outra pega) ou sem vizinho seguinte: usa a solução
  // guardada mais próxima, se estiver a menos de meio fotograma.
  {const Ex=GCACHE.get(ck.id+'|'+Math.round(q));if(Ex&&Ex.tag===tag&&!(A0&&A1&&A0.tag===tag&&A1.tag===tag)){A0=A1=Ex;q0=Math.round(q);q1=q0+1}}
  if(A0&&A1&&A0.tag===tag&&A1.tag===tag){
   // Entre duas soluções guardadas (até 3 fotogramas de distância): interpola e aplica sem procurar.
   const f=(q-q0)/(q1-q0),L=(x,y)=>x==null||y==null?(x??y):x+(y-x)*f
   // Primeiro a colocação das mãos (palmas frente a frente, cruzamento, aproximação), depois o afastamento.
   // Um só IK por braço: a colocação guardada e, no de quem persegue, o afastamento pela normal.
   const ch=who.find(x=>x.chase),off=ch&&A0.x!=null&&A1.x!=null?L(A0.x,A1.x):null,done=new Set()
   const arm=(r,s,h)=>{if(off!=null&&r===ch.r&&s===ch.s){r.args[s][0]=h;h=h.clone().addScaledVector(gripNormal(ch.r,ch.o,ch.s),off)}r.rearm(s,h);done.add(r.group.uuid+s)}
   if(A0.arms&&A1.arms&&A0.arms.length===A1.arms.length)A0.arms.forEach((m0,k)=>{const m1=A1.arms[k],r=m0[0]==='a'?a:b,g=r.args[m0[1]]
    const LV=(u,v)=>Array.isArray(u)&&Array.isArray(v)?u.map((y,q)=>L(y,v[q])):u
    g[1]=V(...LV(m0[3],m1[3]));g[2]=LV(m0[4],m1[4]);g[3]=LV(m0[5],m1[5]);arm(r,m0[1],V(...LV(m0[2],m1[2])))})
   if(off!=null&&!done.has(ch.r.group.uuid+ch.s))arm(ch.r,ch.s,ch.r.args[ch.s][0].clone())
   who.forEach((x,k)=>{const o0=A0.hands[k],o1=A1.hands[k];x.r.fingers(x.s,o0.map((v,i)=>Array.isArray(v)&&Array.isArray(o1[i])?v.map((y,q)=>L(y,o1[i][q])):L(v,o1[i])))})
   for(const x of [a,b]){x.group.updateMatrixWorld(true);x.skin?.follow()}
   return}}
 const rec={tag,x:null,hands:[]}
 // 0) Aperto de mão para puxar, montado sobre a malha visível (o corpo da rua tem outras proporções
 // que o esqueleto condutor): palmas frente a frente com os polegares para cima, centros encostados.
 // Cada mão chega lá pela rotação do antebraço (±95°) e cruza-se com a outra pelo desvio cubital.
 let s0=false
 const Hq0=who.find(x=>x.chase)
 if(Hq0&&Hq0.w>.02&&Hq0.o.args?.[Hq0.s]){
  const Hq=Hq0,Pq=who.find(x=>!x.chase)||{r:Hq.o,o:Hq.r,s:Hq.s,w:0}
  // Posição e palma do caído: um só peso para os dois (só rodam enquanto a mão do colega chega).
  // A palma do colega segue o peso da sua própria pega: ao largar, desenrola ao ritmo dele.
  const SS=w=>w*w*(3-2*w),kq=SS(Math.min(1,1.5*Math.min(Pq.w,Hq.w))),kH=Hq.w
  const Wd=(r,n)=>r.pos(n).applyMatrix4(r.group.matrixWorld),Wv=(r,n)=>r.skin.b[n].o.getWorldPosition(V())
  const pc=x=>Wv(x.r,'hand_'+x.s).lerp(Wv(x.r,'middle_01_'+x.s),.5)
  const u=Wd(Pq.r,'hand_'+Pq.s).sub(Wd(Pq.r,'lowerarm_'+Pq.s)).normalize()
  const upp=V(0,1,0).addScaledVector(u,-u.y);if(upp.lengthSq()<.01)upp.set(0,0,1).addScaledVector(u,-u.z);upp.normalize()
  const NP=upp.clone().cross(u).normalize()
  const loc=(r,v)=>v.clone().transformDirection(r.group.matrixWorld.clone().invert())
  const turn=(x,d,k=kq)=>{const n0=V(...x.r.args[x.s][3]).normalize();x.r.args[x.s][3]=n0.lerp(loc(x.r,d),k).normalize().toArray()}
  // Aperto de mão a sério: cada mão roda os dedos na palma para o lado do mindinho (desvio cubital,
  // até GDEV), as mãos cruzam-se em X e os dedos de cada um passam o bordo da mão do outro.
  const aim=(x,Nw,k=kq)=>{
   if(k<1e-3)return
   const fa=Wd(x.r,'hand_'+x.s).sub(Wd(x.r,'lowerarm_'+x.s)).projectOnPlane(Nw).normalize()
   const pk=Wv(x.r,'pinky_01_'+x.s).sub(Wv(x.r,'index_01_'+x.s)).projectOnPlane(Nw).projectOnPlane(fa).normalize()
   const want=fa.clone().multiplyScalar(Math.cos(GDEV)).addScaledVector(pk,Math.sin(GDEV)).normalize()
   const gq=x.r.group.getWorldQuaternion(Q()),F0=x.r.bind['hand_'+x.s].F.clone().applyQuaternion(gq.clone().multiply(x.r.delta('hand_'+x.s))).normalize()
   // Parte do pedido da pose quando é uma direção (não do que o punho conseguiu): ao largar, a
   // mão volta exatamente ao que a pose pede, sem salto no último fotograma da pega.
   const f0=x.r.args[x.s][2],FR=Array.isArray(f0)?V(...f0).normalize().transformDirection(x.r.group.matrixWorld):F0
   x.r.args[x.s][2]=loc(x.r,FR.lerp(want,k).normalize()).toArray()
  }
  turn(Pq,NP);Pq.r.rearm(Pq.s,Pq.r.args[Pq.s][0]);Pq.r.group.updateMatrixWorld(true)
  aim(Pq,NP);Pq.r.rearm(Pq.s,Pq.r.args[Pq.s][0]);Pq.r.group.updateMatrixWorld(true)
  // O que o punho do caído conseguiu de facto: é essa palma que o colega encontra.
  NP.copy(Pq.r.bind['hand_'+Pq.s].N).applyQuaternion(Pq.r.group.getWorldQuaternion(Q()).multiply(Pq.r.delta('hand_'+Pq.s))).normalize()
  turn(Hq,NP.clone().negate(),kH)
  Hq.r.rearm(Hq.s,Hq.r.args[Hq.s][0]);aim(Hq,NP.clone().negate(),kH)
  // Dedos abertos enquanto as palmas se encontram; fecham depois, à volta da mão do outro.
  for(const x of [Pq,Hq]){x.r.fingers(x.s,[.05,.05,.05,.05,0]);x.r.skin?.follow()}
  const k=kq,a0=Hq.r.args[Hq.s][0].clone(),e0=Hq.r.args[Hq.s][1].clone(),uL=loc(Hq.r,u)
  const gi=Hq.r.group.getWorldQuaternion(Q()).invert()
  // Duas correções amortecidas e limitadas: se o braço não chega lá (alcance ou obstáculos), a mão
  // fica o mais perto possível em vez de o alvo fugir de fotograma para fotograma.
  Hq.r.__b0=Hq.r.__b0||{};Hq.r.__b0[Hq.s]=a0.clone()
  let tgt=a0.clone()
  for(let it=0;it<2;it++){
   Hq.r.args[Hq.s][1]=e0.clone().add(tgt.clone().sub(a0).multiplyScalar(k))
   Hq.r.rearm(Hq.s,a0.clone().lerp(tgt,k))
   // A mão chega pela normal da palma: vem de mais longe e só encosta no fim da aproximação.
   const dW=pc(Pq).addScaledVector(NP,GGAP+(1-k)*.2).sub(pc(Hq)).applyQuaternion(gi)
   tgt.add(dW);const off=tgt.clone().sub(a0);if(off.length()>.15)tgt.copy(a0).addScaledVector(off.normalize(),.15)
  }
  Hq.r.args[Hq.s][0]=a0.clone().lerp(tgt,k);Hq.r.rearm(Hq.s,Hq.r.args[Hq.s][0])
  // A mão parte de onde a pose a tem (às vezes por trás da do caído): durante a aproximação não pode
  // passar através dela, contorna-a e chega pelo lado da palma.
  {const dn=pc(Hq).sub(pc(Pq)).dot(NP),lift=Math.max(0,GGAP-dn)*SS(Math.min(1,2*k))
   if(lift>1e-4){Hq.r.args[Hq.s][0].add(NP.clone().applyQuaternion(gi).multiplyScalar(lift));Hq.r.rearm(Hq.s,Hq.r.args[Hq.s][0])}
   // O que o braço do colega não alcança, a mão do caído recua (pela mesma normal) e vem ao encontro.
   {const r2=Math.max(0,GGAP-pc(Hq).sub(pc(Pq)).dot(NP))*SS(Math.min(1,1.85*k))
    if(r2>1e-4){const pg=Pq.r.group.getWorldQuaternion(Q()).invert();const dv=NP.clone().applyQuaternion(pg).multiplyScalar(-r2);Pq.r.args[Pq.s][0]=Pq.r.args[Pq.s][0].clone().add(dv);if(Pq.r.args[Pq.s][1]?.isVector3)Pq.r.args[Pq.s][1]=Pq.r.args[Pq.s][1].clone().addScaledVector(dv,.6);Pq.r.rearm(Pq.s,Pq.r.args[Pq.s][0]);Pq.r.group.updateMatrixWorld(true)}}}
  s0=true
  rec.arms=[Pq,Hq].filter(x=>x.r.args?.[x.s]).map(x=>{const g=x.r.args[x.s],A=v=>v?.isVector3?v.toArray():v;return [x.r===a?'a':'b',x.s,A(g[0]),A(g[1]),Array.isArray(g[2])?g[2].slice():g[2],g[3].slice()]})
 }
 // Memória do fotograma anterior só vale se a pega quase não mexeu (reprodução seguida, não saltos).
 for(const x of who){const b0=x.r.__b0?.[x.s]||x.r.args[x.s][0],m=(x.r.__gb??={});if(!m[x.s]||m[x.s].distanceTo(b0)>.06){if(x.r.__gd)delete x.r.__gd[x.s];if(x.r.__fc)delete x.r.__fc[x.s]}m[x.s]=b0.clone()}
 const D=r=>r===a?Ga:Gb
 // 1) Quem persegue afasta a mão ao longo da direção que tira as palmas e os pulsos de dentro do outro.
 const ch=who.find(x=>x.chase)
 if(ch){
  const {r,o,s,w}=ch,Gr=D(r),Go=D(o),body=['palm','fore','base']
  const f=()=>{const A=gripPen(gripVol(Go,s,true),gripPts(Gr,body.flatMap(k=>Gr.side[s].pts[k]))),B=gripPen(gripVol(Gr,s,true),gripPts(Go,body.flatMap(k=>Go.side[s].pts[k])))
   return {d:Math.max(A.d,B.d),dir:A.dir.clone().sub(B.dir)}}
  const f0=f()
  rec.x=0
  // Encosta: afasta se entram uma na outra, aproxima (até 4 cm) se ficou folga. Para no contacto.
  if(Math.abs(f0.d-GTOL)>.001&&f0.d>-.08){
   // Só na normal da palma de quem é agarrado: as palmas empilham-se, a pega não escorrega.
   const nW=o.bind['hand_'+s].N.clone().applyQuaternion(o.group.getWorldQuaternion(Q()).multiply(o.delta('hand_'+s)))
   const im=r.group.matrixWorld.clone().invert(),dirL=nW.transformDirection(im),base=r.args[s][0].clone()
   const mem=(r.__gd??={}),seen=[]
   let last=0;const at=x=>{last=x;r.rearm(s,base.clone().addScaledVector(dirL,x));const y=f().d-GTOL;seen.push([x,y]);return y}
   // Secante a partir do afastamento do fotograma anterior: a penetração muda quase linear com ele.
   // Em reprodução seguida, cada fotograma só afasta ou aproxima até 2 cm a partir do anterior.
   if(s0){
    // Com as mãos frente a frente, a normal só resolve o contacto palma com palma (os dedos e o
    // polegar resolvem-se ao fechar): medir o resto dá curvas planas e saltos de um fotograma.
    // Palma e base dos dedos e do polegar (as eminências tenar encostam uma à outra); o antebraço fica de fora.
    const pv=v=>v.filter(x=>!x[0]||x[0].part==='palm'),PB=G=>[...G.side[s].pts.palm,...G.side[s].pts.base]
    const fp=()=>{const A=gripPen(pv(gripVol(Go,s,true)),gripPts(Gr,PB(Gr))),B=gripPen(pv(gripVol(Gr,s,true)),gripPts(Go,PB(Go)));return Math.max(A.d,B.d)}
    const at=x=>{last=x;r.rearm(s,base.clone().addScaledVector(dirL,x));const y=fp()-GTOL;seen.push([x,y]);return y}
    // Mãos já postas frente a frente: procura sem memória, igual em reprodução seguida ou num salto.
    // O primeiro afastamento livre (com o seguinte também livre) a partir das palmas encostadas.
    let g=null;for(let x=0;x<=.1+1e-6;x+=.02)if(at(x)<=0&&at(x+.01)<=0){g=x;break}
    if(g==null){const b=seen.reduce((p,q)=>q[1]<p[1]?q:p);at(b[0])}
    else{let lo=Math.max(0,g-.02),hi=g;if(g===0)hi=0;else for(let k=0;k<4;k++){const m=(lo+hi)/2;if(at(m)>0)lo=m;else hi=m};at(hi)}
    // Em reprodução seguida, o afastamento muda no máximo 8 mm por fotograma (a mão não salta
    // quando a procura muda de solução durante a aproximação).
    {const m0=mem[s],up=last>m0?.025:.008;if(m0!=null&&Math.abs(last-m0)>up)at(m0+Math.sign(last-m0)*up)}
    mem[s]=last;rec.x=last*Math.min(1,w*3);r.rearm(s,base.clone().addScaledVector(dirL,rec.x))
   }else{
   const m0=mem[s],cl=x=>{x=Math.min(.12,Math.max(-.04,x));return m0!=null?Math.min(m0+.02,Math.max(m0-.02,x)):x}
   let x0=0,y0=f0.d-GTOL,x1=cl(mem[s]!=null&&Math.abs(mem[s])>1e-4?mem[s]:y0),y1=at(x1)
   for(let k=0;k<3&&Math.abs(y1)>.001;k++){const dy=y1-y0;const x2=cl(Math.abs(dy)>1e-6?x1-y1*(x1-x0)/dy:x1+y1);x0=x1;y0=y1;x1=x2;y1=at(x1)}
   if(y1>.002)y1=at(cl(x1+y1))
   // Se a secante não convergiu, bissecção segura entre um ponto livre e um ponto dentro.
   if(Math.abs(y1)>.002){let lo=cl(-.04),hi=cl(.12);for(let k=0;k<7;k++){const m=(lo+hi)/2;if(at(m)>0)lo=m;else hi=m};y1=at(hi)}
   // Se afastar mais não tira as mãos de dentro (outra parte entra), fica o afastamento com menos penetração.
   if(y1>.002){const b=seen.reduce((p,q)=>q[1]<p[1]-1e-4||(Math.abs(q[1]-p[1])<=1e-4&&Math.abs(q[0]-(m0??0))<Math.abs(p[0]-(m0??0)))?q:p);y1=at(b[0])}
   mem[s]=last
   // Ao largar, a correção que separa as mãos só cede no último terço: não voltam a entrar uma na outra.
   const wx=last>0?Math.min(1,w*3):w
   if(wx<.999)r.rearm(s,base.clone().addScaledVector(dirL,last*wx))
   rec.x=last*wx
   }
  }
 }
 // 2) Cada dedo envolve a pele do outro articulação a articulação, como uma mão a agarrar um
 // antebraço: a falange proximal dobra até assentar, depois a média, depois a distal. Uma falange
 // que não chega a tocar fica com o ângulo pedido. Assim os dedos abraçam o pulso em vez de
 // fecharem em bloco (uns esticados, outros em garra).
 for(const {r,o,s,w} of who){
  const Gr=D(r),volAll=gripVol(D(o),s),cn=r.fingerC(s),sk=r.skin,k3=r.args[s][9]?w*w*(3-2*w):Math.min(1,w*3)
  const segs=Gr.side[s].segs??=Object.fromEntries(['index','middle','ring','pinky','thumb'].map(fn=>[fn,['01','02','03'].map(jj=>Gr.side[s].pts[fn].filter(([mi,b])=>Gr.meshes[mi].skeleton.bones[b].name.includes('_'+jj+'_')))]))
  const over=cn.slice()
  // Ângulos pedidos por articulação (graus) e limites anatómicos de cada uma.
  const nomF=c=>CURL.map(x=>x*c),nomT=t=>THUMB.map(x=>x*Math.min(1.2,.12+t))
  const LIM=[[-10,90],[0,105],[0,80]],LIMT=[[-5,40],[0,60],[0,80]],o0=.2+.8*Math.min(1,cn[4])
  ;['index','middle','ring','pinky','thumb'].forEach((fn,i)=>{
   const bones=['01','02','03'].map(jj=>fn+'_'+jj+'_'+s)
   if(!segs[fn][0].length)return
   const b0=sk.b[bones[0]].o.getWorldPosition(V()),sg=new T.Line3(),cq=V()
   const vol=volAll.filter(([px,a,b])=>px||(sg.set(a,b),sg.closestPointToPoint(b0,true,cq).distanceTo(b0)<.12))
   const thumb=i===4,nom=thumb?nomT(cn[4]):nomF(cn[i]),lim=thumb?LIMT:LIM,J=nom.slice()
   const set=()=>{over[i]=J.slice();r.fingers(s,over,i);sk.followSome(bones)}
   // Fecho como nos simuladores de preensão: as três articulações fecham juntas na proporção
   // natural; quando uma falange toca, ela e as anteriores param e as seguintes continuam até tocar.
   // Um dedo que não toca em nada fica com o fecho pedido.
   const R=thumb?THUMB.map(x=>x):CURL,cN=thumb?Math.min(1.2,.12+cn[4]):cn[i],cMax=thumb?1.2:1.3
   const hit=q=>segs[fn][q].length&&gripPen(vol,gripPts(Gr,segs[fn][q])).d>GTOL
   const all=()=>gripPen(vol,gripPts(Gr,[0,1,2].flatMap(q=>segs[fn][q]))).d
   const pose=(c,b0)=>{for(let q=0;q<3;q++)J[q]=Math.min(lim[q][1],Math.max(lim[q][0],R[q]*c));if(b0!=null)J[0]=b0;set()}
   const close=()=>{
    // A) ponto de partida livre: o menor fecho em que o dedo não está dentro do outro (um dedo que
    //    já passou o bordo da mão do outro parte dali e continua a envolvê-la). Sem nenhum, o menos mau.
    let c0=-1,best=[1e9,0,null]
    for(let c=0;c<=cMax+1e-6;c+=.05){pose(c);const d=all();if(d<=GTOL){c0=c;break}if(d<best[0])best=[d,c,null]}
    if(c0<0){pose(0,lim[0][0]);const d=all();if(d<best[0])best=[d,0,lim[0][0]];pose(best[1],best[2]);return}
    // B) fecha as três articulações juntas; a falange que toca fica, com as anteriores, e as seguintes
    //    continuam até tocar. Sem toque nenhum até ao punho fechado, fica o fecho pedido.
    const frozen=[false,false,false];let any=false;pose(c0)
    for(let c=c0+.05;c<=cMax+1e-6;c+=.05){
     if(frozen.every(Boolean))break
     const prev=J.slice()
     for(let q=0;q<3;q++)if(!frozen[q])J[q]=Math.min(lim[q][1],R[q]*c)
     set()
     for(let q=2;q>=0;q--)if(!frozen[q]&&hit(q)){
      const cur=J.slice();let lo=0,hi=1
      for(let b=0;b<4;b++){const m=(lo+hi)/2;for(let z=0;z<3;z++)if(!frozen[z])J[z]=prev[z]+(cur[z]-prev[z])*m;set();if(hit(q))hi=m;else lo=m}
      for(let z=0;z<3;z++)if(!frozen[z])J[z]=prev[z]+(cur[z]-prev[z])*lo
      for(let z=0;z<=q;z++)frozen[z]=true;any=true;set();break}
    }
    if(!any)pose(Math.max(c0,cN))
   }
   if(thumb){
    // O polegar opõe-se à palma; se a base já entra no outro, opõe-se menos.
    let op=o0
    for(const oq of [o0,o0*.6,o0*.3,0]){op=oq;over[5]=oq;J[0]=J[1]=J[2]=0;set();if(!hit(0))break}
    close();over[5]=o0+(op-o0)*k3
   }else close()
   // Em reprodução seguida, cada articulação muda no máximo GFR graus por fotograma: o fecho é um
   // gesto contínuo, sem estalos quando uma falange passa a tocar ou deixa de tocar.
   const fm=((r.__fc??={})[s]??={}),pv=fm[fn],out=nom.map((x,k)=>x+(J[k]-x)*k3).map((x,k)=>pv?Math.min(pv[k]+GFR,Math.max(pv[k]-2*GFR,x)):x)
   fm[fn]=out;over[i]=out;r.fingers(s,over,i);sk.followSome(bones)
  })
  rec.hands.push(over.slice())
  r.group.updateMatrixWorld(true)
 }
 if(ck)GCACHE.set(ck.id+'|'+Math.round(ck.t*60),rec)
}

