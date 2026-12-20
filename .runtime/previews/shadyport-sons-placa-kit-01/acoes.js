// Gestos da placa e do kit. Unidades em metros, no referencial do peito de quem está de pé
// (X esquerda do corpo, Y altura do chão, Z frente). F = dedos, N = lado da palma.
import * as T from 'three'
import {GLTFLoader} from './loaders/GLTFLoader.js'
import {Layer,Frame,V,Q,D,hq,mixF,num,ramp,win,REST,GRIPS,blendGrip} from './camada.js'
import {weights} from './motor.js'
export {ramp,win}

export const ACOES={
 placa:{nome:'Placa',dur:2,frase:'Aplicar placa balística',fases:[[0,'Largar a arma'],[.2,'Agarrar'],[.48,'Elevar'],[.84,'Alinhar'],[.98,'Enfiar'],[1.36,'Empurrar'],[1.6,'Assentar'],[1.74,'Regressar']],
  props:[
   {id:'arco',nome:'Arco',sub:'Entrada oblíqua · a tua aprovada',desc:'A placa sobe inclinada do lado direito, com as riscas para fora, e endireita-se à boca do colete. A esquerda trava a bolsa.'},
   {id:'prumo',nome:'Prumo',sub:'Vertical · dois impulsos',desc:'Entra a direito. Trava a meio e só um segundo empurrão, com o peso do ombro, a leva ao fundo.'},
   {id:'fundo',nome:'Fundo',sub:'Entra por baixo',desc:'Como nos coletes de abertura inferior. A palma empurra para cima e a placa nunca passa à frente da cara.'},
   {id:'palma',nome:'Palma',sub:'Pancada final',desc:'Larga o bordo, levanta a mão e assenta a placa com uma pancada seca. O peito recua com o golpe.'},
   {id:'duas',nome:'Duas mãos',sub:'Guia simétrica',desc:'A esquerda apanha o outro bordo. Descem as duas a par e a direita fecha o movimento.'}]},
 kit:{nome:'Kit',dur:5,frase:'Usar kit médico',fases:[[0,'Sacar'],[.56,'Abrir'],[1.3,'Escolher'],[1.72,'Levar'],[2.12,'Tratar'],[3.5,'Fechar'],[4.5,'Guardar']],
  props:[
   {id:'costelas',nome:'Costelas',sub:'Compressa · a tua aprovada',desc:'O kit assenta na palma esquerda do princípio ao fim. A direita abre os fechos, tira a compressa e aperta-a contra as costelas.'},
   {id:'ombro',nome:'Ombro',sub:'Cruza o peito',desc:'A compressa sobe na diagonal até ao ombro esquerdo. Lê-se bem de frente e de costas.'},
   {id:'flanco',nome:'Flanco',sub:'Do lado da mão',desc:'A direita estanca o próprio lado direito, com o cotovelo recolhido. É a silhueta mais compacta.'},
   {id:'esterno',nome:'Esterno',sub:'Pressão ao centro',desc:'Pressão contínua a meio do peito. O tronco fecha-se sobre a mão e solta na expiração.'},
   {id:'trapezio',nome:'Trapézio',sub:'Base do pescoço',desc:'A mão cobre a curva entre o pescoço e o ombro esquerdo. A cabeça afasta-se para dar espaço.'}]}}
export const LISTA=Object.entries(ACOES).flatMap(([a,x])=>x.props.map((p,i)=>({...p,acao:a,i})))

const ld=new GLTFLoader(),HALF=V(.0648*2,.0276,.0896)
const box=(p,lo,hi)=>Math.min(p.x-lo[0],hi[0]-p.x,p.y-lo[1],hi[1]-p.y,p.z-lo[2],hi[2]-p.z)
const PADS=V(.132,.032,0),PALM=V(.078,.037,0)

export async function acoes(S){
 const [gasp,kitG,plG,coG]=await Promise.all([fetch('./gasp.json').then(r=>r.json()),...['kit','placa','compressa'].map(n=>ld.loadAsync('./'+n+'.glb'))])
 const giro=await fetch(S.jogo?'./cotovelos-jogo.json':'./cotovelos.json').then(r=>r.ok?r.json():null).catch(()=>null)
 const L=new Layer(S.patient,gasp),r=S.patient,props=new T.Group();S.scene.add(props)
 const shade=o=>o.traverse(m=>{if(m.isMesh){m.castShadow=m.receiveShadow=true;m.frustumCulled=false}})
 // ---- Adereços
 const kit=kitG.scene.getObjectByName('Case'),lid=kit.getObjectByName('Lid'),latL=kit.getObjectByName('LatchL'),latR=kit.getObjectByName('LatchR')
 kit.removeFromParent();for(const o of [kit,lid,latL,latR])o.quaternion.identity()
 const placa=new T.Group(),bb=new T.Box3().setFromObject(plG.scene),bc=bb.getCenter(V());plG.scene.position.sub(bc);placa.add(plG.scene)
 const pad=new T.Group(),co=coG.scene.getObjectByName('Compress');co.removeFromParent();co.position.set(0,0,0);co.quaternion.identity();co.scale.set(1,.5,1)
 {const w=co.getObjectByName('Wrapper');if(w)w.removeFromParent();const b=new T.Box3().setFromObject(co),c=b.getCenter(V()),s=b.getSize(V());co.position.sub(c);pad.userData.size=s}
 pad.add(co);props.add(kit,placa,pad);shade(props)
 const th=pad.userData.size.y/2
 // Mapa de espessura da placa: frente e verso reais da malha a cada 5 mm.
 const NX=42,NY=54,zf=new Float32Array(NX*NY).fill(-9),zb=new Float32Array(NX*NY).fill(9)
 plG.scene.updateMatrixWorld(true);plG.scene.traverse(m=>{if(!m.isMesh||/Fita|Pesponto/.test(m.name))return;const p=m.geometry.attributes.position,v=V()
  for(let i=0;i<p.count;i++){v.fromBufferAttribute(p,i).applyMatrix4(m.matrixWorld);const x=Math.floor((v.x+.105)/.005),y=Math.floor((v.y+.135)/.005);if(x<0||y<0||x>=NX||y>=NY)continue;const k=y*NX+x;zf[k]=Math.max(zf[k],v.z);zb[k]=Math.min(zb[k],v.z)}})
 const dPlaca=p=>{const x=Math.floor((p.x+.105)/.005),y=Math.floor((p.y+.135)/.005);let best=-.05
  if(x<0||y<0||x>=NX||y>=NY)return best;let f=-9,b=9;for(let j=-1;j<2;j++)for(let i=-1;i<2;i++){const k=(y+j)*NX+x+i;if(zf[k]>-9){f=Math.max(f,zf[k]);b=Math.min(b,zb[k])}}
  if(f<-8)return best;return Math.min(f-p.z,p.z-b,.099-Math.abs(p.x),.126-Math.abs(p.y))}
 const dCaixa=p=>box(p,[-.1296,-.0432,-.0905],[.1296,.0125,.0905])
 const dTampa=p=>box(p,[-.1296,-.002,-.004],[.1296,.031,.181])
 const dPad=p=>{const s=pad.userData.size;return box(p,[-s.x/2,-s.y/2,-s.z/2],[s.x/2,s.y/2,s.z/2])}

 // ---- Pegas resolvidas uma vez na malha da mão (o objeto não se mexe dentro da mão).
 L.base(0,0);const c0=L.chest()
 const place=(s,p,F,N,w=1,g=GRIPS.flat,pole)=>L.arm(s,L.chest().mul(new Frame(L.P(p),hq(F,N))),w,g,pole||[s==='l'?.42:-.42,1.12,-.1])
 // Encosta a palma: afasta a mão do objeto ao longo da palma até deixar de entrar nele.
 function seat(s,rel,depth){r.skin.follow();const h=L.handF(s),pts=L.hand[s].filter(([,f,j])=>f==='hand'||j==='metacarpal'||(j==='01'&&f!=='thumb')).map(([i])=>L.skin(i))
  let lo=-.03,hi=.04;for(let k=0;k<14;k++){const m=(lo+hi)/2,o=h.mul(new Frame(rel.p.clone().add(V(0,m,0)),rel.q));let d=-1;for(const p of pts)d=Math.max(d,depth(o.inv(p)));if(d>.0012)lo=m;else hi=m}
  return new Frame(rel.p.clone().add(V(0,hi,0)),rel.q)}
 const G={...GRIPS},REL={},ax=(x,y,z)=>Q().setFromRotationMatrix(new T.Matrix4().makeBasis(V(...x),V(...y),V(...z)))
 const grip=(name,s,rel,depth,pose,opt={})=>{L.base(0,0);place(s,...pose,1,GRIPS.flat);r.skin.follow();const R=opt.fixed?rel:seat(s,rel,depth);REL[name]=R;G[name]=L.solve(s,L.handF(s).mul(R),depth,opt)}
 // Kit pousado na palma esquerda: cima do kit = palma, dobradiça para a ponta dos dedos, fechos para o corpo.
 grip('kit','l',new Frame(V(.066,.08,0),ax([0,0,1],[0,1,0],[-1,0,0])),dCaixa,[[.10,1.06,.24],[-.1,.1,1],[0,1,0]],{max:1})
 // Placa pelo bordo direito: dedos na frente, polegar no verso. x da placa = dedos, frente = costas da palma.
 const tilt=12*D,gp=(sg,a=tilt,y=.052)=>{const q=hq([sg*Math.cos(a),Math.sin(a),0],[0,0,-1]),w=V(-sg*.160,y,.045);return new Frame(w,q)}
 {const g=gp(1),inv=g.rel(new Frame());grip('placaR','r',inv,dPlaca,[[-.12,1.2,.30],[1,.2,0],[0,0,-1]])}
 {const g=gp(-1),inv=g.rel(new Frame());grip('placaL','l',inv,dPlaca,[[.12,1.2,.30],[-1,.2,0],[0,0,-1]])}
 {const g=gp(1,-34*D,.125),inv=g.rel(new Frame());grip('placaB','r',inv,dPlaca,[[-.2,1.05,.30],[.8,-.4,.3],[0,0,-1]])}
 const PG=new Frame().rel(new Frame());const gripR=REL.placaR,gripL=REL.placaL,handOnPlate=(pf,R)=>{const i=R.q.clone().invert();return new Frame(pf.p.clone().sub(R.p.clone().applyQuaternion(pf.q.clone().multiply(i))),pf.q.clone().multiply(i))}
 // Tampa: dedos por fora, polegar debaixo do bordo da frente.
 {const g=new Frame(V(.145,.07,.186),hq([-.86,0,-.5],[0,-1,0]));grip('tampa','r',g.rel(new Frame()),dTampa,[[-.12,1.2,.30],[1,0,.1],[0,-1,0]])}
 const lidHand=new Frame(V(),Q());{const f=handOnPlate(new Frame(),REL.tampa);lidHand.p=f.p;lidHand.q=f.q}
 // Compressa: pinça entre as polpas e o polegar.
 const padIn=new Frame(V(.128,.040+th,-.004),ax([0,0,1],[0,1,0],[-1,0,0]))
 grip('pinca','r',padIn,dPad,[[-.12,1.2,.30],[1,0,.1],[0,-1,0]],{fixed:true})
 G.pressao=G.pinca.map((x,i)=>i<4?x:i===4?[2,10,8]:.15)
 // Ponta do polegar com a mão na tampa, para os fechos.
 L.base(0,0);place('r',[-.12,1.2,.3],[1,0,.1],[0,-1,0],1,G.tampa);r.skin.follow()
 const THUMB=(()=>{const h=L.handF('r'),a=V();let n=0;for(const [i,f,j] of L.hand.r)if(f==='thumb'&&j==='03'){a.add(h.inv(L.skin(i)));n++}return a.divideScalar(n)})()

 {const q=hq([-.86,0,-.5],[0,-1,-.28]),g=new Frame(V(0,.022,.109).sub(THUMB.clone().applyQuaternion(q)),q);L.base(0,0);place('r',[-.12,1.2,.3],[1,0,.1],[0,-1,0],1,GRIPS.flat);r.skin.follow()
  const x=L.solve('r',L.handF('r').mul(g.rel(new Frame())),p=>Math.max(dCaixa(p),dTampa(p.clone().sub(lid.position))),{});G.trinco=x.map((v,i)=>i<4?v:G.tampa[i]);G.solta=G.tampa.map((v,i)=>i<4?v:G.open[i])}

 // ---- Colete: a pele do tronco afastada 13 mm, com bolsa frontal. É só apoio de estudo.
 L.base(0,0);r.skin.follow();const C0=L.chest(),loc=i=>C0.inv(L.skin(i)).add(L.c0)
 const front=(y,x=0)=>{let z=0;for(const i of L.trunk){const p=loc(i);if(Math.abs(p.y-y)<.02&&Math.abs(p.x-x)<.04)z=Math.max(z,p.z)}return z}
 const SEAT=1.215,zU=front(1.31),zD=front(1.12),pk=Math.atan2(zU-zD,.19),PK=new Frame(V(0,SEAT,Math.max(front(1.2),(zU+zD)/2)+.013+.024),Q().setFromAxisAngle(V(1,0,0),pk))
 const vest=colete(L,loc);S.patient.skin.model.add(vest)
 const pocket=new T.Group();bolsa(pocket);props.add(pocket);shade(pocket)
 const chestPt=(C,f)=>C.mul(new Frame(L.P(f.p.toArray()),f.q))
 const plateKey=(k,g=gripR)=>k.h?{f:new Frame(V(...k.h[0]),hq(k.h[1],k.h[2])).mul(g)}:{f:PK.mul(new Frame(V(k.x||0,k.y,k.z||0),Q().setFromEuler(new T.Euler((k.pitch||0)*D,(k.yaw||0)*D,(k.roll||0)*D,'YXZ'))))}
 // y = altura do centro da placa acima do lugar final.
 const side=[{t:0,h:[[-.31,.95,-.04],[0,-1,.05],[1,0,0]]},{t:.2,h:[[-.31,.95,-.04],[0,-1,.05],[1,0,0]],hold:1},{t:.48,h:[[-.31,1.10,.22],[.35,.05,.93],[.93,0,-.35]]}]
 const PL=[
  [...side,{t:.80,y:.262,x:-.035,z:.055,pitch:24,roll:-14},{t:.99,y:.235,z:.012,pitch:9,roll:-2},{t:1.2,y:.118,pitch:0,hold:1},{t:1.36,y:.112,hold:1},{t:1.58,y:0,hold:1},{t:2,y:0}],
  [...side,{t:.80,y:.272,z:.045,pitch:14},{t:.98,y:.235,z:.006,pitch:3},{t:1.18,y:.118,hold:1},{t:1.31,y:.112,hold:1},{t:1.41,y:.055,hold:1},{t:1.49,y:.052,hold:1},{t:1.62,y:0,hold:1},{t:2,y:0}],
  [...side,{t:.80,y:-.262,z:.05,pitch:-16},{t:.98,y:-.232,z:.010,pitch:-4},{t:1.18,y:-.074,hold:1},{t:1.36,y:-.070,hold:1},{t:1.58,y:0,hold:1},{t:2,y:0}],
  [...side,{t:.78,y:.264,x:-.02,z:.05,pitch:20,roll:-7},{t:.95,y:.235,z:.010,pitch:6},{t:1.15,y:.075,hold:1},{t:1.42,y:.070,hold:1},{t:1.48,y:.004,hold:1},{t:1.56,y:0,hold:1},{t:2,y:0}],
  [...side,{t:.74,y:.262,z:.09,pitch:24},{t:.98,y:.235,z:.010,pitch:5},{t:1.22,y:.118,hold:1},{t:1.38,y:.112,hold:1},{t:1.6,y:0,hold:1},{t:2,y:0}]].map((a,n)=>a.map(k=>({t:k.t,hold:k.hold,pose:plateKey(k,n===2?REL.placaB:gripR).f})))
 const top=(s,x=.0,m=0)=>{const sg=s==='r'?1:-1,q=hq([sg*.97,0,.2],[0,-1,0]);return new Frame(V(sg*x,.127,m?.036:.021).sub(V(.106,.040,0).applyQuaternion(q)),q)}
 const under=()=>{const q=hq([.93,-.25,.12],[.2,1,-.1]);return new Frame(V(-.03,-.126,.03).sub(V(.098,.040,0).applyQuaternion(q)),q)}
 const brace=(mode=>{const q=J?hq(J.brF,[0,0,-1]):hq([-.94,.34,0],[0,0,-1]);return PK.mul(new Frame(V(J?J.brP[0]:.075,(J?J.brP[1]:-.03)+(mode?(J?.015:.055):0),.0335).sub(PALM.clone().applyQuaternion(q)),q))})
 const rst=s=>new Frame(V(s==='l'?.30:-.30,1.0,.16),hq([0,-.75,.65],[s==='l'?-1:1,0,0]))

 // ---- Kit
 const KL=[[.2,[.37,.93,-.03],[0,-1,.06],[-1,0,0],1],[.40,[.38,1.01,.22],[-.02,-.15,1],[-.8,.6,0]],[.60,[.095,1.10,.312],[-.16,.08,.97],[.12,1,-.06],1]]
 const OUT=[[.29,1.085,.285],[.265,1.065,.295],[.17,1.08,.30],[.25,1.06,.28],[.25,1.04,.28]]
 const ALVO=[
  {p:[.10,1.245],n:[.42,0,.9],F:[.9,.1,-.42],pole:[-.42,1.16,.16]},
  {p:[.135,1.385],n:[.25,.25,.93],F:[.82,.5,-.36],pole:[-.40,1.15,.22]},
  {p:[-.128,1.182],tilt:.36,n:[-.72,0,.69],F:[.69,.05,.72],pole:[-.46,1.2,-.2]},
  {p:[.0,1.30],n:[0,.1,1],F:[.92,.38,0],pole:[-.42,1.14,.18]},
  {p:[.085,1.44],F:[.74,.60,-.18],pole:[-.42,1.2,.30],tilt:.7}]
 // Pele à volta de cada alvo, para a compressa encostar ao corpo em todos os fotogramas.
 const fz=(x,y)=>{let z=0,w=0;const c=[];for(const i of L.trunk){const p=loc(i),d=Math.hypot(p.x-x,p.y-y);if(d<.022&&p.z>.02)c.push([p.z,d])}const m=Math.max(...c.map(q=>q[0]));for(const [q,d] of c)if(q>m-.03){const k=1.01-d/.022;z+=q*k;w+=k}return z/w}
 const local=([a,b,c,d])=>{const x=b.clone().sub(a).normalize(),y=d.clone().sub(c).addScaledVector(x,-d.clone().sub(c).dot(x)).normalize();return Q().setFromRotationMatrix(new T.Matrix4().makeBasis(x,y,x.clone().cross(y)))}
 for(const a of ALVO){const [x,y]=a.p,h=.025,n=V(-(fz(x+h,y)-fz(x-h,y))/(2*h),-(fz(x,y+h)-fz(x,y-h))/(2*h),1).normalize();a.nv=n;a.fb=V(x,y,fz(x,y))
  a.ids=L.trunk.filter(i=>{const d=loc(i).sub(a.fb),k=d.dot(n);return Math.abs(k)<.03&&d.addScaledVector(n,-k).length()<.028})
  const u=V(1,0,0).addScaledVector(n,-n.x).normalize(),w=n.clone().cross(u),far=(d,g)=>a.viz.reduce((m,j)=>d.dot(loc(j))*g>d.dot(loc(m))*g?j:m);a.viz=L.trunk.filter(i=>{const d=loc(i).sub(a.fb);return Math.abs(d.dot(n))<.05&&d.length()<.065})
  a.tri=[far(u,-1),far(u,1),far(w,-1),far(w,1)];a.q0=local(a.tri.map(loc)).invert()}
 const ABRE=84
 const tampaAng=t=>t<2.5?num([[.93,0],[1.11,64],[1.28,66],[1.38,ABRE+3],[1.44,ABRE]],t):num([[3.78,ABRE],[4.0,66],[4.06,64],[4.30,0]],t)
 const fecho=(t,a,b)=>win(t,a,a+.07,b,b+.07)

 // Ajuste às articulações do jogo (ombros mais estreitos e braços mais curtos).
 const J=S.jogo?{bel:[0.19,1.235,0.275],Fb:[0.199,0.05,0.98],Nb:[-0.461,0.886,0.048],out:[[0.21,1.225,0.275],[0.165,1.218,0.298],[0.141,1.15,0.241]],Fo:[[0.199,0.05,0.98],[-0.38,0.055,0.925],[-0.389,0.0,0.921]],No:[[-0.461,0.886,0.048],[-0.554,0.786,-0.274],[-0.448,0.874,-0.189]],pole:[0.58,0.98,-0.02],sobe:0.11,brF:[-0.825,-0.565,0],brP:[0.06,0.01],tira:0.13,laP:[0.335,0.26,-0.03],laF:[-0.3,-0.447,-0.843],laN:[0.148,-0.894,0.422],poleR:[-.46,1.13,.04],trF:[-.86,0,-.5],trN:[0,-1,-.28],pkF:[-.83,-.56,0],pkN:[.56,-.83,0]}:null
 const cache={}
 const state={contact:{}}
 const api={J,giro,L,state,kit,placa,pad,lid,vest,pocket,REL,G,dPlaca,dCaixa,dTampa,dPad,THUMB,PK}
 api.show=(acao,i,t,mode)=>{
  const K=acao==='kit',dur=ACOES[acao].dur;t=Math.min(dur,Math.max(0,t))
  const g=api.giro?.[acao+i+mode];if(g){const x=t*60,k=Math.min(dur*60-1,Math.floor(x)),f=x-k;r.giro={l:g[0][k]+(g[0][k+1]-g[0][k])*f,r:g[1][k]+(g[1][k+1]-g[1][k])*f}}else r.giro=null
  L.base(mode,t)
  kit.visible=K&&t>=.18&&t<=4.82;pad.visible=K&&t>1.3&&t<4.9;placa.visible=!K&&t>=.18;vest.visible=pocket.visible=!K
  state.contact={}
  if(K)doKit(i,t,mode);else doPlaca(i,t,mode)
  const y=L.finish()
  props.position.y=y;props.updateMatrixWorld(true)
 }
 const spline=(keys,t)=>mixF(weights(keys,t))
 // Duas voltas de correção: se um limite do punho desviar a mão, o alvo compensa e o contacto mantém-se.
 const reach=(s,f,w,g,pole)=>{L.arm(s,f,w,g,pole);if(r.mao){const x=V(1,0,0).applyQuaternion(f.q),n=V(0,1,0).applyQuaternion(f.q);(state.pedido??={})[s]=w>=1?r.pede(s,x.toArray(),n.toArray()):null}}

 function doPlaca(i,t,mode){
  const hit=i===3?win(t,1.47,1.5,1.52,1.66):0,push=win(t,1.3,1.42,1.6,1.74)
  L.torso({pitch:5*win(t,.5,.9,1.62,1.95)+(i===2?-3:5)*push-7*hit,yaw:(i===4?0:5)*win(t,.15,.4,.6,.85),look:(i===2?30:24)*win(t,.45,.75,1.6,1.85),w:1})
  const C=L.chest(),pf=chestPt(C,spline(PL[i],t)),seatT=t>1.65
  const K1=i===2?1.02:i===3?1.16:i===1?1.19:i===4?1.23:1.21,K2=i===3?1.43:i===1?1.31:i===4?1.38:1.36
  const gR=i===2?REL.placaB:gripR,gN=i===2?'placaB':'placaR',grab=handOnPlate(pf,gR),tp=pf.mul(i===2?under():top('r',0,mode)),up=new Frame(tp.p.clone().addScaledVector(V(0,1,0).applyQuaternion(C.q),(i===2?-1:1)*(i===3?.115*win(t,1.18,1.33,1.36,1.445):.02*win(t,K1,K1+.07,K1+.07,K2))),tp.q)
  const k=ramp(t,K1,K2-(i===3?.1:0)),out=chestPt(C,rst('r'))
  let f=mixF([[grab,1-k],[up,k]]);f.p.add(V(-.045*Math.sin(Math.PI*k),.012*Math.sin(Math.PI*k),.085*Math.sin(Math.PI*k)).applyQuaternion(C.q))
  const b=ramp(t,1.68,1.95);f=mixF([[f,1-b],[out,b]]);f.p.add(V(-.03,0,.05).multiplyScalar(Math.sin(Math.PI*b)).applyQuaternion(C.q))
  const gr=blendGrip([[0,'rest'],[.13,'open'],[.22,gN],[K1,gN],[K1+.07,'open'],[K2,'flat'],[1.68,'flat'],[1.9,'rest']],t,G)
  const pole=i===2?[-.58,1.14,.06]:[-.46,1.14+.1*k,.10]
  reach('r',f,ramp(t,.02,.19)*(1-ramp(t,1.74,2)),gr,pole)
  // Esquerda: trava a bolsa, ou apanha o outro bordo.
  let fl=chestPt(C,brace(mode)),gl,wl
  if(i===4){const gL=handOnPlate(pf,gripL),a=ramp(t,.46,.73),z=ramp(t,1.23,1.36),near=mixF([[chestPt(C,mode?new Frame(V(.36,1.2,.25),rst('l').q):rst('l')),1-a],[gL,a]])
   fl=mixF([[near,1-z],[fl,z]]);fl.p.add(V(.06*Math.sin(Math.PI*z),0,.04*Math.sin(Math.PI*z)).applyQuaternion(C.q));gl=blendGrip([[0,'rest'],[.5,'open'],[.74,'placaL'],[1.23,'placaL'],[1.29,'open'],[1.38,'flat'],[1.7,'flat'],[1.9,'rest']],t,G);near.p.add(V(.05,.02,.05).multiplyScalar(Math.sin(Math.PI*a)).applyQuaternion(C.q));wl=ramp(t,.30,.56)*(1-ramp(t,1.7,1.98))}
  else{const n=1-ramp(t,.42,.66);fl.p.add(V(.03*n,-.02*n,.06*n).applyQuaternion(C.q));gl=blendGrip([[0,'rest'],[.4,'open'],[.66,'flat'],[1.7,'flat'],[1.9,'rest']],t,G);wl=ramp(t,.30,.62)*(1-ramp(t,1.7,1.98))}
  reach('l',fl,wl,gl,[.44,1.1,.02])
  // Na mão, a placa é filha da mão. Só passa para a calha do colete quando entra na boca.
  const hp=L.handF('r').mul(gR),rail=ramp(t,.97,1.06)
  const pv=t<K1?mixF([[hp,1-rail],[pf,rail]]):pf;pv.to(placa)
  state.contact.direita=t>.2&&t<K1?L.handF('r').mul(gR).p.distanceTo(placa.position):0
  const boca=i===2?[0,1]:[1,0],open=win(t,.82,.98,1.4,1.58)
  chestPt(C,PK).to(pocket);pocket.userData.painel.rotation.x=(i===2?-1:1)*.11*open;pocket.userData.painel.position.y=i===2?.125:-.125;pocket.userData.folha.position.y=i===2?-.125:.125
 }

 function doKit(i,t,mode){
  const treat=win(t,1.95,2.3,3.5,3.9),a=ALVO[i],pulse=.5+.5*Math.sin((t-2.3)*5.2),press=win(t,2.14,2.32,3.40,3.5)
  L.torso({pitch:[7,4,5,10,3][i]*treat+2*win(t,.5,.8,1.7,2)+2*win(t,3.9,4.1,4.4,4.7)+1.6*pulse*press-(mode===2?9*win(t,.3,.7,4.3,4.8):0),yaw:[-1,6,-9,0,7][i]*treat,roll:[0,2,-4,0,-3][i]*treat,
   look:(mode===2?12:26)*win(t,.45,.72,1.75,2.05)+[14,6,14,16,2][i]*treat+(mode===2?11:24)*win(t,3.85,4.05,4.4,4.65),lookYaw:[10,14,-14,0,-12][i]*treat,w:1})
  const C=L.chest(),e=new T.Euler().setFromQuaternion(C.q,'YXZ'),YQ=Q().setFromAxisAngle(V(0,1,0),e.y),H=new Frame(C.p,YQ.clone().slerp(C.q,.35))
  const lf=(k)=>({t:k[0],hold:k[4],pose:new Frame(H.pt(L.P(k[1])),YQ.clone().multiply(hq(k[2],k[3])))})
  const lift=[0,.02,.03][mode],bel=J?[.60,J.bel,J.Fb,J.Nb,1]:KL[2],No=J?J.No[mode]:[.14,1,0],Fo=J?J.Fo[mode]:[i===2?-.1:.08,.10,.98],O=J&&i===1?J.out[mode]:OUT[i],o=mode&&!J?O.map((x,j)=>bel[1][j]+(x-bel[1][j])*(i?.3:.5)):O
  const up=k=>[k[0],[k[1][0]+(mode&&(k[0]<.3||k[0]>4.7)?.03:0),k[1][1]+(k[0]>.3?lift:0),k[1][2]+(k[0]>.3?[0,.012,.04][mode]:0)],k[2],k[3],k[4]]
  const LK=[[0,...KL[0].slice(1)],KL[0],KL[1],bel,[1.80,...bel.slice(1)],[2.22,o,Fo,No,1],[3.60,o,Fo,No,1],[3.98,...bel.slice(1)],[4.46,...bel.slice(1)],[4.64,...KL[1].slice(1)],[4.80,...KL[0].slice(1)],[5,...KL[0].slice(1)]].map(up).map(lf)
  const wl=ramp(t,.01,.17)*(1-ramp(t,4.78,5))
  reach('l',spline(LK,t),wl,blendGrip([[0,'rest'],[.12,'open'],[.2,'kit'],[4.82,'kit'],[5,'rest']],t,G),J?J.pole:[.58,1.14,.0])
  const KF=L.handF('l').mul(REL.kit);KF.to(kit)
  const ang=tampaAng(t);lid.rotation.x=-ang*D
  latL.rotation.x=1.15*fecho(t,.60,4.40);latR.rotation.x=1.15*fecho(t,.76,4.50)
  const LF=KF.mul(new Frame(lid.position.clone(),lid.quaternion.clone()))
  // Fechos com o polegar; a mão fica por cima da tampa e depois levanta-a pelo mesmo sítio.
  const qF=J?hq(J.trF,J.trN):hq([-.86,0,-.5],[0,-1,-.28]),lat=x=>KF.mul(new Frame(V(x,x>.03?.038:.022,x>.03?.112:.109).sub(THUMB.clone().applyQuaternion(qF)),qF))
  const hov=(f,h,z=0)=>new Frame(f.p.clone().add(V(0,h,z).applyQuaternion(KF.q)),f.q)
  const lidF=LF.mul(lidHand)
  const sai=(x,h,z)=>new Frame(lidF.p.clone().add(V(x,h,z).applyQuaternion(LF.q)),lidF.q)
  const lado=KF.mul(new Frame(J?V(...J.laP):V(.315,.15,-.03),J?hq(J.laF,J.laN):hq([-.95,-.2,0],[.2,-.95,0])))
  const qP=J?hq(J.pkF,J.pkN):hq([-.83,-.56,0],[.56,-.83,0]),padRest=KF.mul(new Frame(V(-.001,-.0432+.034+th,.026))),pick=padRest.mul(new Frame(V().sub(padIn.p.clone().applyQuaternion(qP)),qP))
  // Alvo no corpo: pele medida agora, mais a espessura da compressa.
  r.skin.follow();const qS=local(a.tri.map(j=>L.skin(j))).multiply(a.q0),nW=a.nv.clone().applyQuaternion(qS),base=chestPt(C,new Frame(a.fb)).p;if(a.ids.length){base.set(0,0,0);for(const j of a.ids)base.add(L.skin(j));base.divideScalar(a.ids.length)}let top_=-1
  for(const j of a.ids)top_=Math.max(top_,L.skin(j).sub(base).dot(nW));if(top_<-.5)top_=0
  const surf=base.clone().addScaledVector(nW,top_+th-.001),qT=qS.clone().multiply(hq(a.F,a.nv.clone().negate().toArray()))
  const padT=new Frame(surf.addScaledVector(nW,-.003*pulse*press),qT.clone().multiply(padIn.q)),mao=new Frame(padT.p,qT.clone().multiply(Q().setFromAxisAngle(V(0,0,1),a.tilt||.2))),tr=new Frame(mao.p.clone().sub(padIn.p.clone().applyQuaternion(mao.q)),mao.q),off=d=>new Frame(tr.p.clone().addScaledVector(nW,d),tr.q)
  const R0=chestPt(C,rst('r'));R0.p.add(V(-.02,0,.08).applyQuaternion(C.q));const at=(p,F,N)=>chestPt(C,new Frame(V(...p),hq(F,N)));const rk=[[.0,R0],[.20,R0],[.36,at([-.24,1.19,.40],[.6,.05,.8],[.3,-.95,0])],[.49,hov(lat(-.03),.10,-.035)],[.60,lat(-.073),1],[.67,lat(-.073)],[.73,hov(lat(.0),.03)],[.79,lat(.073),1],[.84,lat(.073)],[.95,lidF,1],[1.12,lidF],[1.22,sai(.10,.035,.06)],[1.32,lado],[1.45,hov(pick,.10)],[1.57,pick,1],[1.64,pick,1],[i===2?1.76:1.80,hov(pick,J?J.tira:i===2?.18:.135)],...(i===2?[[1.91,at([-.27,1.22,.33],[.6,0,.8],[.8,0,-.6])]]:[]),[2.02,new Frame(off(.055).p.add(V(0,J?.02:i?(i===4?.04:0):.055,0)),tr.q)],[2.14,off(.0),1],[3.50,off(.0),1],[3.65,new Frame(off(.085).p.add(V(0,J?J.sobe:[.09,.085,.03,.085,.085][i],0)),tr.q)],[3.81,lado],[3.94,sai(.10,.035,.06)],[4.05,lidF,1],[4.30,lidF,1],[4.39,lat(-.073),1],[4.445,hov(lat(0),.03)],[4.50,lat(.073),1],[4.555,hov(lat(.11),.085)],[4.64,at([-.27,1.16,.36],[.5,.1,.85],[.4,-.9,0])],[4.82,R0],[5,R0]].map(([tt,f,h])=>({t:tt,pose:f,hold:h}))
  let f=spline(rk,t);
  const wr=ramp(t,.12,.36)*(1-ramp(t,4.70,4.98))
  const gr=blendGrip([[0,'rest'],[.4,'trinco'],[.85,'trinco'],[.94,'tampa'],[1.05,'tampa'],[1.13,'solta'],[1.24,'solta'],[1.36,'open'],[1.54,'open'],[1.64,'pinca'],[2.0,'pinca'],[2.12,'pressao'],[3.5,'pressao'],[3.62,'open'],[3.94,'solta'],[4.05,'tampa'],[4.30,'tampa'],[4.37,'trinco'],[4.52,'trinco'],[4.8,'rest']],t,G)
  const pk=ramp(t,1.85,2.12)*(1-ramp(t,3.52,3.85)),p0=J?J.poleR:[-.46,1.13,.04],pole=p0.map((x,j)=>x+(a.pole[j]-x)*pk)
  reach('r',f,wr,gr,pole)
  // Compressa: no kit, na mão, e por fim colada ao corpo.
  const inHand=L.handF('r').mul(padIn);let g=ramp(t,1.57,1.64);const pv=t<1.64?mixF([[padRest,1-g],[inHand,g]]):t<3.5?mixF([[inHand,1-ramp(t,2.05,2.15)],[padT,ramp(t,2.05,2.15)]]):padT;pv.to(pad)
  state.contact.mao=wr>=1?L.handF('r').p.distanceTo(f.p):0
  state.pele=t>2.16&&t<3.48?Math.max(...a.ids.map(j=>L.skin(j).sub(pv.p).dot(nW)))+th:null
 }
 return api
}

function colete(L,loc){
 const m=L.mesh,g=m.geometry,co=new Float32Array(g.attributes.position.count*3),keep=new Uint8Array(g.attributes.position.count)
 for(let i=0;i<keep.length;i++){const p=loc(i);co.set(p.toArray(),i*3);keep[i]=p.y>.98&&p.y<1.62&&Math.abs(p.x)<.24}
 const a=g.index,n=a.count,ix=[];for(let i=0;i<n;i+=3){const f=[0,1,2].map(j=>a.getX(i+j));if(f.every(k=>keep[k]))ix.push(...f)}
 const h=new T.BufferGeometry();for(const k of ['position','normal','skinIndex','skinWeight','uv'])if(g.attributes[k])h.setAttribute(k,g.attributes[k])
 h.setAttribute('co',new T.BufferAttribute(co,3));h.setIndex(ix)
 const p0=V().fromBufferAttribute(g.attributes.position,ix[0]),p1=V().fromBufferAttribute(g.attributes.position,ix[3*200]),sc=L.skin(ix[0]).distanceTo(L.skin(ix[3*200]))/p0.distanceTo(p1)
 const mat=new T.MeshStandardMaterial({color:0x2b3536,roughness:.94,side:T.DoubleSide})
 mat.onBeforeCompile=s=>{
  s.vertexShader='attribute vec3 co;varying vec3 vCo;\n'+s.vertexShader.replace('#include <begin_vertex>','vCo=co;vec3 transformed=position+normal*'+(.013/sc).toFixed(6)+';')
  s.fragmentShader='varying vec3 vCo;\n'+s.fragmentShader.replace('#include <clipping_planes_fragment>',`
   float ax=abs(vCo.x),gola=1.425-.05*smoothstep(.07,.0,ax);bool strap=ax>.06&&ax<.128&&vCo.y<1.6;
   if(vCo.y<1.06||(vCo.y>gola&&!strap)||ax>mix(.20,.134,smoothstep(1.17,1.34,vCo.y))||(vCo.y>1.5&&ax<.075))discard;
   #include <clipping_planes_fragment>`).replace('#include <color_fragment>',`#include <color_fragment>
   if(vCo.y<1.068)diffuseColor.rgb*=.5;
   float rib=step(.5,fract(vCo.y*38.));if(ax>.125&&vCo.y<1.27)diffuseColor.rgb*=mix(.8,1.12,rib);`)}
 const v=new T.SkinnedMesh(h,mat);v.frustumCulled=false;v.castShadow=v.receiveShadow=true;v.bind(m.skeleton,m.bindMatrix);v.position.copy(m.position);v.quaternion.copy(m.quaternion);v.scale.copy(m.scale)
 const w=new T.Group();m.parent.add(v);w.userData.mesh=v;Object.defineProperty(w,'visible',{get:()=>v.visible,set:x=>{v.visible=x}});return w
}
// Bolsa da placa: painel curvo, laterais e precintas. Abre em cima ou em baixo.
function bolsa(g){
 const cloth=new T.MeshStandardMaterial({color:0x364344,roughness:.92,side:T.DoubleSide}),dark=new T.MeshStandardMaterial({color:0x1c2526,roughness:.9,side:T.DoubleSide})
 const bend=x=>-.9*x*x,sheet=(w,h,d,z,y,m)=>{const q=new T.BoxGeometry(w,h,d,24,Math.max(1,Math.round(h/.02)),1),p=q.attributes.position;for(let i=0;i<p.count;i++)p.setZ(i,p.getZ(i)+z+bend(p.getX(i)));q.translate(0,y,0);q.computeVertexNormals();return new T.Mesh(q,m)}
 const P=new T.Group(),F=new T.Group();g.add(P,F);g.userData.painel=P;g.userData.folha=F
 const inner=new T.Group();P.add(inner);g.userData.inner=inner
 inner.add(sheet(.222,.250,.005,.0275,0,cloth))
 for(const y of [-.085,-.045,-.005,.035])inner.add(sheet(.205,.021,.0035,.0315,y,dark))
 for(const x of [-1,1]){const s=new T.Mesh(new T.BoxGeometry(.004,.25,.045),cloth);s.position.set(x*.110,0,.0275+bend(.11)-.022);inner.add(s)}
 F.add(sheet(.214,.012,.007,.0285,0,dark))
 // O painel roda à volta do lado fechado: em baixo quando abre em cima, e ao contrário.
 const set=P.position.set.bind(P.position);Object.defineProperty(P.position,'y',{get(){return this._y||0},set(v){this._y=v;inner.position.y=-v}})
}
