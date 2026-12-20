// Gestos de pegar no dinheiro da mesa. Metros, referencial do jogador (X esquerda, Y altura do chão, Z frente).
// F = dedos, N = lado da palma. A mesa, o maço e as distâncias são os do jogo (tampo a 78 cm, maço a 48 cm do corpo).
import * as T from 'three'
import {GLTFLoader} from './loaders/GLTFLoader.js'
import {Layer,Frame,V,Q,D,hq,mixF,num,ramp,win,GRIPS,blendGrip} from './camada.js'
import {weights} from './motor.js'
export {ramp,win}
export const ACOES={pegar:{nome:'Pegar',frase:'Pegar no dinheiro da mesa',props:[
 {id:'direto',nome:'Direto',sub:'Uma mão · seco',dur:1.5,toma:.46,guarda:.86,desc:'A esquerda roda a mala para a frente e segura-lhe a boca. A direita agarra o maço por cima e larga-o lá dentro.',fases:[[0,'Rodar a mala'],[.30,'Agarrar'],[.52,'Levantar'],[.74,'Largar'],[.96,'Recolher']]},
 {id:'duas',nome:'Duas mãos',sub:'Peso · maço inteiro',dur:1.7,toma:.52,guarda:1.04,desc:'As duas palmas apertam o maço pelos topos e as pernas ajudam a levantar. É o gesto que dá mais peso ao dinheiro.',fases:[[0,'Rodar a mala'],[.34,'Apertar'],[.60,'Levantar'],[.88,'Largar'],[1.10,'Recolher']]},
 {id:'varrer',nome:'Varrer',sub:'Pressa de assalto',dur:1.3,toma:.40,guarda:.78,desc:'A mala encosta à mesa. A direita entra por trás do maço e puxa-o para a borda, de onde cai na boca aberta.',fases:[[0,'Encostar a mala'],[.30,'Entrar por trás'],[.40,'Varrer'],[.60,'Cair'],[.82,'Recolher']]},
 {id:'ombro',nome:'Por cima do ombro',sub:'Braço esticado · arma na mão',dur:1.1,toma:.32,guarda:.64,desc:'A esquerda estica-se até ao maço e atira-o por cima do ombro para a mala aberta nas costas. A direita não larga a arma.',fases:[[0,'Esticar'],[.28,'Agarrar'],[.38,'Levar ao ombro'],[.64,'Largar'],[.80,'Regressar']]},
 {id:'lancar',nome:'Lançar',sub:'Solto · com balanço',dur:1.5,toma:.44,guarda:.94,desc:'A mala abre-se junto à anca esquerda. A direita agarra o maço e atira-o com o pulso, num arco curto.',fases:[[0,'Rodar a mala'],[.28,'Agarrar'],[.50,'Balançar'],[.70,'Voo'],[1.0,'Recolher']]}]}}
// Tempos de autoria em segundos. O ritmo final abranda a volta da mala e o regresso, sem quebras de velocidade.
const RITMO=ACOES.pegar.props.map(p=>{const a={dur:p.dur,toma:p.toma,guarda:p.guarda},N=Math.round(p.dur*480),o=[0];for(let k=0;k<N;k++){const t=(k+.5)/480;o.push(o[k]+(p.id==='ombro'?1:1.6-.45*win(t,a.toma-.16,a.toma+.06,a.guarda+.02,a.guarda+.30))/480)}
 const fora=t=>{const x=t*480,k=Math.min(N-1,Math.floor(x));return o[k]+(o[k+1]-o[k])*(x-k)},dentro=x=>{let l=0,h=N;while(h-l>1){const m=(l+h)>>1;if(o[m]<=x)l=m;else h=m}return Math.min(a.dur,(l+(x-o[l])/(o[h]-o[l]))/480)}
 p.dur=Math.floor(o[N]*60+1e-6)/60;p.toma=fora(a.toma);p.guarda=fora(a.guarda);p.fases=p.fases.map(([t,n])=>[+fora(t).toFixed(3),n]);return {...a,dentro}})
export const LISTA=ACOES.pegar.props.map((p,i)=>({...p,acao:'pegar',i}))
export const MESA=.78,LONGE=.48,ALTO=.09
// O jogador para ao lado do maço, com ele em frente ao ombro que o vai buscar.
export const LADO_OMBRO=.16,ESTICA=.985
const box=(p,c,h)=>Math.min(h[0]-Math.abs(p.x-c[0]),h[1]-Math.abs(p.y-c[1]),h[2]-Math.abs(p.z-c[2]))
const basis=(x,y,z)=>Q().setFromRotationMatrix(new T.Matrix4().makeBasis(V(...x),V(...y),V(...z)))
const eul=(x,y,z)=>Q().setFromEuler(new T.Euler(x*D,y*D,z*D,'YXZ'))
const ld=new GLTFLoader()

export async function acoes(S){
 const [gasp,mG,bG,giro,desvio]=await Promise.all([fetch('./gasp.json').then(r=>r.json()),ld.loadAsync('./maco.glb'),ld.loadAsync('./mala.glb'),fetch('./cotovelos'+(S.jogo?'-jogo':'')+'.json').then(r=>r.ok?r.json():null).catch(()=>null),fetch('./desvios'+(S.jogo?'-jogo':'')+'.json').then(r=>r.ok?r.json():null).catch(()=>null)])
 const r=S.patient,L=new Layer(r,gasp),props=new T.Group(),cena=new T.Group();S.scene.add(props,cena)
 // ---- Maço de cinco notas cintadas, como Add() no jogo, e mesa com o dinheiro que já lá está.
 const src=mG.scene.getObjectByProperty('isMesh',true),geo=src.geometry.clone();geo.computeBoundingBox()
 {const b=geo.boundingBox,s=b.getSize(V()),c=b.getCenter(V());geo.translate(-c.x,-c.y,-c.z);geo.scale(.15/s.x,.018/s.y,.07/s.z)}
 src.material.metalness=0;src.material.roughness=1
 const rnd=n=>{const x=Math.sin(n*91.7+3.1)*43758.5;return x-Math.floor(x)-.5}
 const pilha=seed=>{const g=new T.Group();for(let i=0;i<5;i++){const m=new T.Mesh(geo,src.material);m.position.set(rnd(seed*7+i)*.004,(i-2)*.018,rnd(seed*5+i+40)*.003);m.rotation.y=rnd(seed*3+i+80)*4*D;m.castShadow=m.receiveShadow=true;g.add(m)}return g}
 const maco=pilha(1);props.add(maco)
 const tampo=new T.MeshStandardMaterial({color:0x7d8a86,roughness:.85});const laje=(p,s)=>{const m=new T.Mesh(new T.BoxGeometry(...s),tampo);m.position.set(...p);m.castShadow=m.receiveShadow=true;cena.add(m)}
 const ZM=LONGE+.11;laje([0,MESA-.02,ZM],[1.54,.04,.34]);for(const x of [-.7,.7])for(const z of [-.13,.13])laje([x,.37,ZM+z],[.05,.74,.05])
 for(let k=0;k<10;k++){if(k===5)continue;const c=[0,-1,1,-2,2][k%5],g=pilha(k+2);g.position.set(c*.23,MESA+ALTO/2,k<5?LONGE+.13:LONGE);cena.add(g)}
 // ---- Mala do jogo. A boca fecha por deformação, como no estudo anterior.
 const mala=new T.Group(),pecas=[];bG.scene.traverse(o=>{if(/^SM_Cash|Strap_Display/.test(o.name))o.visible=false})
 bG.scene.traverse(o=>{if(!o.isMesh||!o.visible||!o.parent.visible)return;o.castShadow=o.receiveShadow=true;o.frustumCulled=false;o.material.side=T.DoubleSide
  const a=o.geometry.attributes.position,c=a.clone(),s=(x,u,v)=>T.MathUtils.smoothstep(x,u,v)
  for(let i=0;i<a.count;i++){const x=a.getX(i),y=a.getY(i),z=a.getZ(i),top=.192+.0065*Math.cos(33*x-25*z)-.0045*Math.sin(50*z)+.4*x*x,k=s(y-top,-.085,-.004)*(1-s(Math.abs(x),.16,.225));c.setXYZ(i,x,y+k*.022,z*(1-.956*k))}
  o.geometry.morphAttributes.position=[c];o.updateMorphTargets();pecas.push(o)})
 mala.add(bG.scene);props.add(mala)
 const abrir=k=>{for(const o of pecas)o.morphTargetInfluences[0]=1-k}
 const dMaco=p=>box(p,[0,0,0],[.075,.045,.035])
 // Volume exterior da mala (sem a boca) e bordo do topo esquerdo, onde a mão engancha.
 const dMala=p=>Math.max(box(p,[-.198,.095,-.01],[.028,.092,.075]),box(p,[.198,.095,-.01],[.028,.092,.075]),box(p,[0,.09,-.088],[.17,.10,.012]),box(p,[0,.09,.078],[.17,.10,.012]),box(p,[0,.01,0],[.2,.012,.08]))
 const dPonta=p=>box(p,[-.198,.095,-.01],[.028,.092,.075])
 // ---- Pegas resolvidas na malha da mão.
 const place=(s,f,g=GRIPS.flat)=>L.arm(s,f,1,g,[s==='l'?.42:-.42,1.12,-.1])
 const at=(p,F,N)=>new Frame(V(...p),hq(F,N))
 const G={...GRIPS},REL={}
 function grip(nome,s,rel,depth,pose,opt={}){
  L.base(0,0);place(s,pose);r.skin.follow()
  if(!opt.fixo){const h=L.handF(s),pts=L.hand[s].filter(([,f,j])=>f==='hand'||j==='metacarpal').map(([i])=>L.skin(i));let lo=-.04,hi=.06
   for(let k=0;k<14;k++){const m=(lo+hi)/2,o=h.mul(new Frame(rel.p.clone().add(V(0,m,0)),rel.q));let d=-1;for(const p of pts)d=Math.max(d,depth(o.inv(p)));if(d>.0012)lo=m;else hi=m}
   rel=new Frame(rel.p.clone().add(V(0,hi,0)),rel.q)}
  REL[nome]=rel;G[nome]=L.solve(s,L.handF(s).mul(rel),depth,opt)}
 const inv=R=>{const i=R.q.clone().invert();return new Frame(R.p.clone().negate().applyQuaternion(i),i)}
 const frente=[-.12,1.1,.35]
 // Por cima: palma no topo, dedos na face de lá, polegar na de cá. t inclina os dedos para baixo.
 // Numa pilha alta o antebraço chega mais deitado: a pega 'alto' inclina menos os dedos.
 for(const [nome,graus] of [['cima',38],['meio',26],['alto',20]]){const t=graus*D,q=basis([0,0,1],[-Math.sin(t),-Math.cos(t),0],[Math.cos(t),-Math.sin(t),0]);grip(nome,'r',new Frame(V(.088,.062,.0),q),dMaco,at(frente,[0,-.3,1],[0,-1,-.3]));grip(nome+'E','l',new Frame(V(.088,.062,.0),q.clone()),dMaco,at([.12,1.1,.35],[0,-.3,1],[0,-1,-.3]))}
 // Topos do maço entre as duas palmas.
 for(const [s,sg] of [['r',1],['l',-1]]){const q=basis([0,sg,0],[-.45,0,sg*.89],[.89,0,sg*.45]);const x=V(0,sg,0),y=V(-.45,0,.89*-sg*-1),z=x.clone().cross(y);grip('topo_'+s,s,new Frame(V(.098,.075+.03,0).addScaledVector(y,-.018),Q().setFromRotationMatrix(new T.Matrix4().makeBasis(x,y,z))),dMaco,at([sg*-.2,1.1,.35],[0,-.45,.9],[sg,0,0]),{max:.5})}
 // Por trás: palma virada ao corpo, dedos para baixo.
 {const F=V(.62,-.76,.1).normalize(),N=V(0,0,-1),h=new Frame(V(),hq(F.toArray(),N.toArray()));grip('tras','r',new Frame(h.inv(V(.055,-.088,-.075)),h.q.clone().invert()),dMaco,at([-.2,1.1,.4],F.toArray(),N.toArray()),{max:.35,thumb:false});G.tras=GRIPS.flat}
 // Ponta da mala: palma contra o lado, dedos para a frente e para baixo, polegar por cima.
 {const F=V(-.2,-.5,-.8).normalize(),N=V(.97,-.1,-.15),q=hq(F.toArray(),N.toArray()),h=new Frame(V(-.236,.145,-.005).sub(V(.085,.034,0).applyQuaternion(q)),q);grip('boca','l',inv(h),dMala,at([.3,1.0,.25],[-.1,-.5,.8],[-.97,-.1,-.1]));G.boca=GRIPS.flat}
 G.pousa=GRIPS.flat;G.punhoArma=[[40,50,30],[58,66,36],[60,68,38],[60,66,38],[22,28,26],.7];const PULSO=V(-.085,-.034,0)
 const mao=(obj,R)=>obj.mul(inv(R))

 // ---- Correia: do topo da mala ao ombro direito, colada à pele.
 L.base(0,0);r.skin.follow();const C0=L.chest(),R0={l:C0.rel(L.handF('l')),r:C0.rel(L.handF('r'))},loc=i=>C0.inv(L.skin(i)).add(L.c0)
 // A correia segue vértices da própria pele, por isso dobra com o tronco.
 const perto=(x,y,g)=>{let b=-1,c=9;for(const i of L.trunk){const p=loc(i);if(p.z*g<0)continue;const d=Math.hypot(p.x-x,p.y-y);if(d<c){c=d;b=i}}return b},cimo=x=>{let b=-1,c=-9;for(const i of L.trunk){const p=loc(i);if(Math.abs(p.x-x)<.015&&Math.abs(p.z)<.05&&p.y>c){c=p.y;b=i}}return b}
 const FR=[[.10,1.06],[.06,1.13],[.015,1.20],[-.022,1.27],[-.05,1.34],[-.072,1.40]].map(([x,y])=>perto(x,y,1)),TO=cimo(-.088),TR=[[-.075,1.40],[-.048,1.33],[-.01,1.25],[.04,1.17],[.10,1.09]].map(([x,y])=>perto(x,y,-1))
 const gf=new T.BufferGeometry(),NF=70,pf=new T.BufferAttribute(new Float32Array((NF+1)*6),3),ix=[];for(let i=0;i<NF;i++){const a=2*i;ix.push(a,a+1,a+2,a+1,a+3,a+2)}gf.setAttribute('position',pf);gf.setIndex(ix)
 const correia=new T.Mesh(gf,new T.MeshStandardMaterial({color:0x17191d,roughness:1,side:T.DoubleSide}));correia.frustumCulled=false;correia.castShadow=true;props.add(correia)
 const LACO=[...FR,TO,...TR],PERTO=r.surf.verts.filter(([,x])=>/tronco|bacia|coxa/.test(x)).map(([k])=>k).filter(k=>{const p=loc(k);return p.y>.86&&p.y<1.62&&p.x>-.26&&p.x<.26})
 const NP=40,LADO=V(.185,1.03,-.01)
 function correr(C,B,a){
  const skin=PERTO.map(k=>L.skin(k)),dentro=p=>C.inv(p).add(L.c0),normal=p=>{const q=dentro(p),c=V(T.MathUtils.lerp(0,-.05,T.MathUtils.smoothstep(q.y,1.2,1.4)),Math.min(q.y,1.33),-.01);return q.sub(c).normalize().applyQuaternion(C.q)}
  const pele=LACO.map(k=>L.skin(k)),lado=C.pt(LADO.clone().sub(L.c0)),anel=new T.CatmullRomCurve3([lado,...pele],true,'centripetal')
  // Centro da abertura no laço: costas, anca esquerda e frente são a mesma curva contínua.
  const g=.085,cs=-.17+.30*(1-a/Math.PI),pts=[];for(let k=0;k<=NP;k++){const x=cs+g+(1-2*g)*k/NP;pts.push(anel.getPointAt(((x%1)+1)%1))}
  // Encosta à superfície: cada ponto fica sempre por fora da pele.
  const sobe=pts.map(p=>{const n=normal(p);let h=-.03;for(const v of skin){const d=v.clone().sub(p),k=d.dot(n),lat=d.lengthSq()-k*k;if(lat<.0012&&k>h&&k<.05)h=k}return h+.009})
  for(let r=0;r<3;r++){const c=sobe.slice();for(let k=1;k<NP;k++)sobe[k]=Math.max(c[k],(c[k-1]+c[k]*2+c[k+1])/4)}
  pts.forEach((p,k)=>p.addScaledVector(normal(p),sobe[k]))
  const e1=B.pt(V(.20,.185,-.01)),e2=B.pt(V(-.20,.185,-.01))
  // Junto à mala a fita fica esticada, sem dobras.
  for(let k=0;k<6;k++){const w=(1-k/6)**2*.85;pts[k].lerp(e1.clone().lerp(pts[6],k/6),w);pts[NP-k].lerp(e2.clone().lerp(pts[NP-6],k/6),w)}
  const q=new T.CatmullRomCurve3([e1,...pts.filter((_,k)=>k%2===0),e2],false,'centripetal')
  let prev=null;for(let i=0;i<=NF;i++){const p=q.getPoint(i/NF),d=q.getTangent(i/NF),u=d.clone().cross(normal(p)).normalize();if(prev){if(u.dot(prev)<0)u.negate();u.lerp(prev,.45).normalize()}prev=u;for(let j=0;j<2;j++){const v=p.clone().addScaledVector(u,j?.019:-.019);pf.setXYZ(2*i+j,v.x,v.y,v.z)}}
  pf.needsUpdate=true;gf.computeVertexNormals()}

 // ---- Corpo: bacia recua e desce, pernas resolvidas com os pés no sítio.
 function bacia({x=0,y=0,z=0,pitch=0,yaw=0,passo=null}){
  const leg=['l','r'].map(s=>({s,a:r.pos('foot_'+s),k:r.pos('calf_'+s),f:r.delta('foot_'+s),b:r.delta('ball_'+s)}))
  // Passo curto do pé esquerdo para trás: abre lugar à mala entre as coxas e a mesa.
  if(passo){const d=V(.015,0,-.13).multiplyScalar(passo[0]),h=.035*passo[1];leg[0].a.add(d).y+=h;leg[0].k.add(d).y+=h}
  const p=r.b.pelvis.o,w=r.group.localToWorld(r.pos('pelvis').add(V(x,y,z)));p.position.copy(p.parent.worldToLocal(w));r.orient('pelvis',eul(pitch,yaw,0).multiply(r.delta('pelvis')));r.group.updateMatrixWorld(true)
  for(const {s,a,k,f,b} of leg){const h=r.pos('thigh_'+s),l1=h.distanceTo(r.pos('calf_'+s)),l2=r.pos('calf_'+s).distanceTo(r.pos('foot_'+s)),pole=k.add(V((s==='l'?1:-1)*.02,0,.25))
   const t=r.twoBone(h,a,pole,l1,l2,-9,false),vira=(n,c,to)=>{const d=r.pos(c).sub(r.pos(n)).normalize(),e=to.clone().sub(r.pos(n)).normalize();r.orient(n,Q().setFromUnitVectors(d,e).multiply(r.delta(n)));r.group.updateMatrixWorld(true)}
   vira('thigh_'+s,'calf_'+s,t.mid);vira('calf_'+s,'foot_'+s,t.end);r.orient('foot_'+s,f);r.orient('ball_'+s,b)}
  r.group.updateMatrixWorld(true)}
 const spline=(k,t)=>mixF(weights(k.map(([tt,f,h])=>({t:tt,pose:f,hold:h})),t))
 // Desvios assados a 60 Hz: afastam a mala do corpo e as mãos do que não devem atravessar.
 const amostra=(a,t)=>{if(!a)return V();const x=t*60,k=Math.min(a.length-2,Math.floor(x)),f=Math.min(1,x-k);return V(...a[k]).lerp(V(...a[k+1]),f)}
 const state={contact:{}},api={folga:{},desvio:desvio||{},giro,L,G,REL,state,maco,mala,cena,correia,dMaco,dMala,dCheia:p=>box(p,[0,.1,-.01],[.2,.095,.085]),box}

 // Mala à volta da anca: a=180° nas costas, 90° na anca esquerda, 0° à frente.
 const orbita=(a,y,rx,rz,incl=0)=>{const A=a*D;return new Frame(V(rx*Math.sin(A),y,rz*Math.cos(A)-.02),eul(0,a+180,0).multiply(eul(incl,0,0)))}
 const COSTAS=new Frame(V(0,1.045,-.245),eul(4,0,0)) // nas costas, presa ao peito
 const MALA=[
  {vai:[.0,.45],volta:[.94,1.50],a:0,x:-.10,y:.665,rx:.28,rz:.286,incl:-3},
  {vai:[.0,.44],volta:[1.12,1.70],a:0,x:-.06,y:.665,rx:.28,rz:.30,incl:-3},
  {vai:[.0,.40],volta:[.78,1.30],a:0,x:-.04,y:.575,rx:.28,rz:.291,incl:0},
  null,
  {vai:[.0,.44],volta:[.98,1.50],a:30,y:.69,rx:.37,rz:.32,incl:-4}]
 const chave=()=>{const a=api.alvo||{z:0,y:0};return a.z.toFixed(3)+'/'+a.y.toFixed(3)}
 const CORPO=[
  t=>({k:win(t,.04,.42,.56,1.3),pitch:26,yaw:[0,15],z:-.035,y:-.028,look:14}),
  t=>({k:win(t,.06,.48,.62,1.35),pitch:29,yaw:[0,0],z:-.05,y:-.026,look:12}),
  t=>({k:win(t,.03,.34,.62,1.2),pitch:37,yaw:[0,13],z:-.04,y:-.034,look:10}),
  t=>({k:win(t,.0,.28,.36,.64),pitch:api.inclina?.[chave()]??14,yaw:[0,-15],z:.0,y:-.012,look:16}),
  t=>({k:win(t,.04,.40,.74,1.22),pitch:26,yaw:[0,14],z:-.035,y:-.028,look:14})]

 api.show=(acao,i,t,mode=0)=>{
  const P=RITMO[i],dur=P.dur,tf=Math.min(ACOES.pegar.props[i].dur,Math.max(0,t));t=tf>=ACOES.pegar.props[i].dur?dur:P.dentro(tf);state.t=t
  const g=api.giro?.[acao+i+'0'];if(g){const x=tf*60,k=Math.min(g[0].length-2,Math.floor(x)),f=x-k;r.giro={l:g[0][k]+(g[0][k+1]-g[0][k])*f,r:g[1][k]+(g[1][k+1]-g[1][k])*f}}else r.giro=null
  L.base(0,t)
  // Alvo do jogo: distância e altura da pilha em relação à mesa deste estudo.
  const al=i===3&&api.alvo||{z:0,y:0,mesa:false},B=CORPO[i](t),k=B.k;
  const pega3=['cima','meio','alto'][Math.round(al.y/.09)]+(i===3?'E':''),RC=REL[pega3];G.pega=G[pega3]
  const vira=i===4?win(t,.50,.66,.80,1.05):i===3?win(t,.34,.60,.68,.98):0
  const pa=ramp(t,.04,.30),pv=ramp(t,dur-.34,dur-.04),rec=MALA[i]?win(t,.0,.36,MALA[i].volta[0]+.22,MALA[i].volta[1]):k;bacia({passo:i===3?null:[pa*(1-pv),Math.sin(Math.PI*pa)+Math.sin(Math.PI*pv)],z:(B.z-[.052,.024,.030,0,0][i])*rec,y:B.y*k+(i===1?-.006*win(t,.50,.58,.60,.72):0),pitch:7*k,yaw:i===4?5*vira:i===3?8*vira-4*k:3*k})
  L.torso({pitch:B.pitch*k+(i===1?4*win(t,.88,1.0,1.06,1.2):i===0?3*win(t,.70,.82,.88,1.0):0)-(i===3?4*vira:0),yaw:B.yaw[1]*k+(i===4?7*vira:i===3?15*vira:0),roll:i===3?-4*vira:0,
   look:(B.look*(i===3?win(t,.0,.16,.40,.72):win(t,.0,.22,.66,1.0))+(i===3||i===1?0:6)*win(t,.6,.8,.95,1.15)),lookYaw:i===4?16*vira:i===3?8*win(t,.02,.2,.36,.6)+9*vira:0,w:1})
  const y=L.finish(),C=L.chest(),W=p=>V(p[0],p[1]-y,p[2])
  cena.position.set(i===3?LADO_OMBRO:0,0,0);const LX=cena.position.x;props.position.y=y;state.contact={}
  // ---- Mala
  const m=MALA[i],cs=C.mul(new Frame(COSTAS.p.clone().sub(L.c0),COSTAS.q));let BF=cs,ang=180,u=0
  if(m){u=ramp(t,...m.vai)*(1-ramp(t,...m.volta));ang=180+(m.a-180)*u
   // Uma só curva à volta da anca: alarga a meio e desce já à frente, acima da borda da mesa.
   const e=Math.sin(Math.PI*u)**2,o=orbita(ang,0,m.rx+.09*e,m.rz+.05*e,m.incl*u),d=ramp(u,i===0||i===2?.80:.74,1);o.p.z+=.045*Math.sin(Math.PI*ramp(u,.42,i===1||i===4?.90:.84));o.p.x+=(m.x||0)*ramp(u,.5,1);o.p.y=1.045-.172*ramp(u,0,.5)+(m.y-.873)*d-y
   const w=ramp(u,.0,.35);BF=mixF([[cs,1-w],[o,w]])
   if(i!==2){const imp=win(t,P.guarda,P.guarda+.05,P.guarda+.05,P.guarda+.22);BF.p.y-=.014*imp}}
  const passa=win(t,.04,.19,.21,.37);
  const DV=api.desvio[i]||{};BF.p.add(amostra(DV.m,tf))
  BF.to(mala);const boca=m?ramp(u,.55,.95):win(t,.0,.22,.90,1.1);abrir(boca)
  correr(C,BF,ang*D)
  // ---- Maço: mesa → mão → mala
  const pouso=new Frame(W([LX,MESA+ALTO/2+al.y,LONGE+al.z]),Q()),fundo=BF.mul(new Frame(V(i===4?-.02:0,.075,0),eul(0,180,0)))
  const rest=s=>C.mul(R0[s]),TK=P.toma,GD=P.guarda
  let mf,rf,lf,rg,lg,wr,wl,polo={r:[-.44,1.10,.02],l:[.58,.92,-.16]}
  const sobre=(dx,dy,dz,q=Q())=>new Frame(W([dx,dy,dz]),q),bocaP=V(0,.21,0).applyQuaternion(BF.q).add(BF.p),sobreBoca=(h,q)=>new Frame(bocaP.clone().add(V(0,h,0)),q)
  const fo=api.folga[i]||{l:0,r:0}
  // A palma pousa no topo da mala quando ela chega à anca e vai com ela até à frente. A mão mantém a direção do corpo.
  const CY=Math.atan2(V(0,0,1).applyQuaternion(C.q).x,V(0,0,1).applyQuaternion(C.q).z),topoMala=()=>{const k=ramp(u,.42,1),fr=ramp(u,.42,1),q=Q().setFromEuler(new T.Euler(0,CY,0)).multiply(hq([-.22-.25*fr,-.22-.16*fr,1],[-.12,-1,-.22-.16*fr])),a=V(.15-.335*k,.197,-.01).applyQuaternion(BF.q).add(BF.p),espera=C.pt(V(.32,1.175,.32).sub(L.c0)),h=ramp(u,[.52,.52,.66,0,.72][i],[.86,.86,1,1,1][i]);a.lerp(espera,1-h);a.y+=.05*Math.sin(Math.PI*h)+[.095,.045,.13,0,.06][i]*win(u,.20,.44,.58,.86);return new Frame(a.add(PULSO.clone().applyQuaternion(q)),q)}
  const guia=(fim=m.volta[1])=>{const a=ramp(t,.02,.24)*(1-ramp(t,fim-.30,fim-.02));lf=mixF([[rest('l'),1-a],[topoMala(),a]]);lf.p.add(V(.025,.0,.02).multiplyScalar(Math.sin(Math.PI*a)));lg=blendGrip([[0,'rest'],[.18,'pousa'],[fim-.22,'pousa'],[fim-.02,'rest']],t,G);wl=ramp(t,.01,.16)*(1-ramp(t,fim-.16,Math.min(dur,fim+.0)))}
  if(i===0||i===4){
   const pega=mao(pouso,RC),pre=new Frame(pega.p.clone().add(V(-.02,.10,.045)),pega.q)
   const keys=i===0?[[0,pouso],[TK+.03,pouso,1],[.60,sobre(.02,MESA+.165,.43,eul(8,0,0))],[.78,sobreBoca(.075,eul(16,14,0))],[.86,sobreBoca(.04,eul(12,14,0))],[dur,sobreBoca(.04,eul(12,14,0))]]
    :[[0,pouso],[TK+.03,pouso,1],[.58,sobre(-.06,MESA+.15,.42,eul(4,-10,0))],[.70,sobre(.00,MESA+.24,.41,eul(0,14,-14))],[.80,sobre(.06,MESA+.23,.40,eul(0,20,-22))],[dur,sobre(.06,MESA+.23,.40,eul(0,20,-22))]]
   const path=spline(keys,t),solta=i===0?GD:.70
   const segue=mao(path,RC);rf=mixF([[pre,1-ramp(t,.26,TK-.02)],[segue,ramp(t,.26,TK-.02)]])
   const f=ramp(t,solta+.03,solta+(i===4?.46:.26));if(f>0){const sai=new Frame(segue.p.clone().add(V(-.13,.15,.09).multiplyScalar(Math.sin(Math.PI*Math.min(1,f)))),segue.q);rf=mixF([[sai,1-f],[rest('r'),f]])}
   wr=ramp(t,.03,.34)*(1-ramp(t,solta+.16,dur-.06))
   rg=blendGrip([[0,'rest'],[.18,'open'],[TK-.10,'open'],[TK,'cima'],[solta,'cima'],[solta+.09,'open'],[dur-.1,'rest']],t,G);guia()
   polo.r=[i===4?-.95:-.72,1.18,i===4?.16:.10]
   state.alvo={r:t>TK&&t<solta}
   state.livre=solta
  }else if(i===1){
   const keys=[[0,pouso],[TK+.05,pouso,1],[.74,sobre(0,MESA+.205,.42,eul(6,0,0))],[.92,sobreBoca(.085,eul(16,0,0))],[GD,sobreBoca(.012,eul(10,0,0))],[dur,sobreBoca(.012,eul(10,0,0))]],path=spline(keys,t)
   const ab=s=>{const sg=s==='l'?1:-1,h=mao(path,REL['topo_'+s]),o=fo[s]+.055*(1-ramp(t,TK-.10,TK+.02))+.07*ramp(t,GD-.005,GD+.045);return new Frame(h.p.clone().add(V(sg*o,.35*o,0)),h.q)}
   const f=ramp(t,GD+.06,GD+.32),via=(s)=>{const h=mixF([[ab(s),1-f],[rest(s),f]]);h.p.add(V(s==='l'?.07:-.07,.05,.05).multiplyScalar(Math.sin(Math.PI*f)));return h}
   rf=via('r');lf=via('l');wr=ramp(t,.05,.34)*(1-ramp(t,GD+.18,dur-.08))
   // A esquerda traz a mala, passa ao maço e, depois de o largar, volta a acompanhar a mala.
   const noMaco=ab('l'),e1=ramp(t,.31,.50)*(1-ramp(t,GD+.03,GD+.24));guia();const daMala=lf,gm=lg;lf=mixF([[daMala,1-e1],[noMaco,e1]]);lf.p.y+=.035*Math.sin(Math.PI*e1)
   const gg=s=>blendGrip([[0,'rest'],[.2,'open'],[TK-.08,'open'],[TK,'topo_'+s],[GD,'topo_'+s],[GD+.09,'open'],[dur-.1,'rest']],t,G);rg=gg('r');const gl=gg('l');lg=e1>=1?gl:e1<=0?gm:(e1>.5?gl:gm)
   polo={r:[-.5,1.06,.0],l:[.5,1.04,-.25+.25*e1]};state.livre=GD;state.alvo={r:t>TK&&t<GD,l:t>TK&&t<GD}
  }else if(i===2){
   const zE=LONGE-.175,path=spline([[0,pouso],[TK,pouso,1],[.585,sobre(0,MESA+ALTO/2,zE)],[.66,sobre(0,MESA+ALTO/2,zE-.05)],[dur,sobre(0,MESA+ALTO/2,zE-.05)]],t)
   const pega=mao(path,REL.tras);pega.p.z+=fo.r;const pre=new Frame(pega.p.clone().add(V(-.02,.14,.045)),pega.q),h=1-ramp(t,.22,TK-.02);rf=mixF([[pre,h],[pega,1-h]])
   const f=ramp(t,.64,.90);if(f>0){rf=mixF([[new Frame(pega.p.clone().add(V(-.10,.05,.02).multiplyScalar(Math.sin(Math.PI*f*.9))),pega.q),1-f],[rest('r'),f]])}
   rf.p.add(V(0,.012,.022).multiplyScalar(win(t,.50,.585,.74,.88)))
   wr=ramp(t,.0,.36)*(1-ramp(t,.78,dur-.05));rg=blendGrip([[0,'rest'],[.2,'flat'],[TK-.04,'flat'],[TK,'tras'],[.62,'tras'],[.72,'open'],[dur-.1,'rest']],t,G);guia()
   polo.r=[-.62,1.16,.22];state.livre=.60;state.alvo={r:t>TK&&t<.585}
   // Da borda para a boca: tomba e cai.
   const a=path,q=Math.max(0,t-.555),cai=Math.min(1,q/.2);if(t>.555){const e=new Frame(a.p.clone(),eul(-62*ramp(t,.555,.74),0,0));e.p.y-=Math.max(0,4.9*(t-.585)*Math.abs(t-.585));e.p.y=Math.max(e.p.y,fundo.p.y);const w=ramp(t,.70,.78);mf=mixF([[e,1-w],[fundo,w]])}else mf=a
  }else{
   const pega=mao(pouso,RC)
   if(al.mesa)pega.p.y+=.009+(al.y>.1?.006:al.y>.05?.002:0)
   const cp=(p,F,N)=>C.mul(new Frame(L.P(p),hq(F,N)))
   // Esticar: a palma vai em frente por cima da borda da mesa e cai no maço já com o braço estendido.
   const borda=new Frame(W([.235,1.02+al.y*.75,.30]),hq([-.05,.02,1],[0,-1,.05])),cai=new Frame(pega.p.clone().add(V(.005,.065,-.035)),pega.q)
   // Regresso: o cotovelo dobra, a mão sobe junto à orelha e passa por cima do ombro.
   const sobe=cp([.30,1.27,.36],[-.12,.45,.88],[-.45,-.65,.35]),topo=cp([.30,1.50,.23],[-.05,.97,.06],[-.1,.06,-1]),atras=cp([.255,1.60,.12],[-.08,.78,-.60],[0,-.60,-.78]),volta=cp([.33,1.36,.22],[0,.9,.3],[-.35,.2,-1])
   sobe.q.slerp(topo.q,.40);volta.q.slerp(rest('l').q,.45)
   lf=spline([[0,rest('l')],[.14,borda],[.25,cai],[TK,pega,1],[TK+.03,pega,1],[.47,sobe],[.56,topo],[GD+.01,atras],[GD+.05,atras],[.84,volta],[dur-.02,rest('l')],[dur,rest('l')]],t)
   wl=ramp(t,-.02,.12)*(1-ramp(t,.92,dur));lg=blendGrip([[0,'rest'],[.10,'open'],[TK-.07,'open'],[TK,'pega'],[GD,'pega'],[GD+.07,'open'],[dur-.1,'rest']],t,G)
   // A direita segura a arma ao alto, ao lado da cabeça. No jogo vale a pose de porte da arma que estiver na mão.
   rf=cp([-.285,1.335,.17],[.30,.12,.95],[.95,.05,-.30]);wr=1;rg=G.punhoArma
   const sb=win(t,.36,.56,.70,.95);polo.l=[.60-.06*sb,1.02+.22*sb,.04+.34*sb];polo.r=[-.46,1.0,-.04];state.livre=GD;state.alvo={l:t>TK&&t<GD}}
  const solto=i===1||i===2?0:win(t,state.livre,state.livre+.05,state.livre+.09,state.livre+.26);rf=new Frame(rf.p.clone().addScaledVector(V(0,1,0).applyQuaternion(mao(pouso,RC).q.clone().invert().premultiply(rf.q)),i===3?0:.06*solto).add(amostra(DV.r,tf)).add(V(0,(i===2?.075:i===4?.105:.09)*passa,-.02*passa).multiplyScalar(i===3?0:1)),rf.q);if(i===3)lf.p.addScaledVector(V(0,1,0).applyQuaternion(mao(pouso,RC).q.clone().invert().premultiply(lf.q)),.085*solto);lf=new Frame(lf.p.clone().add(amostra(DV.l,tf)),lf.q)
  L.arm('r',rf,wr,rg,polo.r);L.arm('l',lf,wl,lg,polo.l)
  // O maço é filho da mão entre a tomada e a largada.
  const solta=state.livre
  if(i!==2){const R=i===1?null:L.handF(i===3?'l':'r').mul(RC)
   if(t<TK)mf=pouso
   else if(t<solta){const h=i===1?(()=>{const a=L.handF('r').mul(REL.topo_r),b=L.handF('l').mul(REL.topo_l);return mixF([[a,.5],[b,.5]])})():R;const w=ramp(t,TK,TK+.04);mf=mixF([[pouso,1-w],[h,w]]);api.ult??={};api.ult[i]=h}
   else{const key=i,f0=(api.larga??={})[key]??=calc(i,solta);const q=t-solta
    if(i>=3){const T1=i===3?.34:GD-solta,w=Math.min(1,q/T1),p=f0.p.clone().lerp(fundo.p,w);p.y+=.5*9.81*q*Math.max(0,T1-q);mf=new Frame(p,f0.q.clone().slerp(fundo.q,ramp(w,0,1)).multiply(eul(0,0,-22*Math.sin(Math.PI*w))))}
    else{const p=f0.p.clone();p.y=Math.max(fundo.p.y,p.y-4.9*q*q-1.0*q);const w=ramp(q,.05,.16);mf=mixF([[new Frame(p,f0.q),1-w],[fundo,w]])}}}
  mf.to(maco);maco.visible=t<(i===4?GD+.04:i===3?solta+.35:solta+.15)
  state.mao=rf;state.alvoMao=lf.p.clone();state.BF=BF
  if(state.alvo?.r)state.contact.direita=L.handF('r').p.distanceTo(rf.p)
  if(i!==1&&i!==3&&t>.40&&t<m.volta[0])state.contact.mala=L.handF('l').p.distanceTo(lf.p)
  if(state.alvo?.l)state.contact.esquerda=L.handF('l').p.distanceTo(lf.p)
  L.finish();props.updateMatrixWorld(true);cena.updateMatrixWorld(true)
 }
 // Instante da largada, já no ritmo final.
 const fora=i=>{const alvo=i===4?.70:RITMO[i].guarda;let l=0,h=ACOES.pegar.props[i].dur;for(let k=0;k<30;k++){const m=(l+h)/2;if(RITMO[i].dentro(m)<alvo)l=m;else h=m}return l}
 // Pose do maço no instante da largada, calculada uma vez.
 let dentro=false
 function calc(i,s){if(dentro)return new Frame();dentro=true;const keep=api.larga;api.show('pegar',i,fora(i)-.0005);dentro=false;api.larga=keep;return api.ult[i]}
 const bruto=api.show;api.show=(a,i,t,m)=>{if(i!==2&&!(api.larga??={})[i]){dentro=true;bruto(a,i,fora(i)-.0005,m);dentro=false;api.larga[i]=api.ult[i]}bruto(a,i,t,m)}
 api.limpa=()=>{api.larga={};api.ult={}}
 // Folga medida na pose real: afasta a palma do objeto até a pele deixar de entrar nele.
 const fundura=(s,o,d)=>{const y=r.group.position.y;let m=-1;for(const [j] of L.hand[s]){const p=L.skin(j);p.y+=y;m=Math.max(m,d(o.worldToLocal(p)))}return m}
 for(const i of [0,1,2,4]){const F=api.folga[i]={l:0,r:0},P=ACOES.pegar.props[i];for(let n=0;n<22;n++){api.limpa();api.show('pegar',i,P.toma+.08);let a=0
   const l=i===1?fundura('l',maco,dMaco):fundura('l',mala,dMala),d=i===1||i===2?fundura('r',maco,dMaco):-1
   if(l>.005){F.l+=.003;a=1}if(d>.005){F.r+=.003;a=1}if(!a)break}}
 // Inclinação do tronco que deixa o braço quase direito na pega, para cada distância e altura do maço.
 const puro=api.show;api.show=(a,i,t,m)=>{if(i===3&&!(api.inclina??={})[chave()]){const g=api.giro,d=api.desvio;api.giro=null;api.desvio={};let l=0,h=48;for(let n=0;n<9;n++){const x=(l+h)/2;api.inclina[chave()]=x;api.limpa();puro(a,3,ACOES.pegar.props[3].toma);const o=r.pos('upperarm_l'),c=r.pos('lowerarm_l'),q=r.pos('hand_l'),e=o.distanceTo(state.alvoMao)/(o.distanceTo(c)+c.distanceTo(q));if(e>ESTICA)l=x;else h=x}api.giro=g;api.desvio=d;api.limpa()}puro(a,i,t,m)}
 api.limpa();return api
}
