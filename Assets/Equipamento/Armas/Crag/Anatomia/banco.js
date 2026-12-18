// Banco de anatomia da Crag (Falesia, design 3) sobre o corredor do estudo Caído (SK_Ladrao a conduzir o corpo de rua SK_Rua_M).
// Arma: Crag.glb (glTF +Y cima). Referencial do punho (Crag_Spec.json): cm, X cano, Y esquerda da arma, Z cima, origem = HandGrip_R.
// Mede: amplitudes (anatomia.js + punho pedido antes do limite do motor), pele contra pele, pele contra cada peça da arma
// (campo de distância com sinal de 3 mm), folga da bola do ferrolho, alcance do gatilho e posição do olho na mira.
import * as T from 'three'
import {stage,frame} from './cena.js'
import {pose} from './motor.js'
import {STAND,clone} from './poses.js'
import {GLTFLoader} from './loaders/GLTFLoader.js'
const V=(...a)=>new T.Vector3(...a),D2R=Math.PI/180,TOL=.012
const P=new URLSearchParams(location.search)
const say=s=>{window.progress=s;console.log(s)}
say('palco')
const S=await stage(document.getElementById('c'));S.helper.group.visible=false;S.syringe.visible=false
const rig=S.patient,ana=rig.surf
const glb=(await new GLTFLoader().loadAsync('./Crag.glb')).scene
const G=new T.Group();G.add(glb);rig.group.add(G)
const node=n=>glb.getObjectByName(n)
const NODES={corpo:node('Crag_Body'),carregador:node('Crag_Magazine'),ferrolho:node('Crag_Bolt')}
for(const o of Object.values(NODES)){o.updateMatrix();o.userData.rest=o.matrix.clone();o.matrixAutoUpdate=false}
// ---- referencial do punho (cm, Blender) -> local G (glTF, m) e de volta
const C=new T.Matrix4().set(.01,0,0,0, 0,0,.01,0, 0,-.01,0,0, 0,0,0,1),Ci=C.clone().invert()
const g=(x,y,z)=>V(x,y,z).applyMatrix4(C)
const inB=m=>C.clone().multiply(m).multiply(Ci) // movimento no punho (cm) -> movimento em G
// ---- campo de distância com sinal por peça, no referencial do nó em repouso
function sdf(nd,h=.003){
 glb.updateMatrixWorld(true);const inv=new T.Matrix4().copy(nd.matrixWorld).invert(),P_=[]
 nd.traverse(o=>{if(!o.isMesh)return;const gg=o.geometry.index?o.geometry.toNonIndexed():o.geometry,p=gg.attributes.position,M=inv.clone().multiply(o.matrixWorld)
  for(let i=0;i<p.count;i++)P_.push(V().fromBufferAttribute(p,i).applyMatrix4(M))})
 const bb=new T.Box3().setFromPoints(P_);bb.expandByScalar(.03)
 const nx=Math.ceil((bb.max.x-bb.min.x)/h),ny=Math.ceil((bb.max.y-bb.min.y)/h),nz=Math.ceil((bb.max.z-bb.min.z)/h),id=(i,j,k)=>(k*ny+j)*nx+i
 const fill=(axis)=>{const [a,b,c]=axis==='x'?['y','z','x']:axis==='y'?['z','x','y']:['x','y','z'],na={x:nx,y:ny,z:nz},rows=new Map()
  for(let t=0;t<P_.length;t+=3){const A=P_[t],B=P_[t+1],Cc=P_[t+2]
   const lo1=Math.max(0,Math.floor((Math.min(A[a],B[a],Cc[a])-bb.min[a])/h)),hi1=Math.min(na[a]-1,Math.ceil((Math.max(A[a],B[a],Cc[a])-bb.min[a])/h))
   const lo2=Math.max(0,Math.floor((Math.min(A[b],B[b],Cc[b])-bb.min[b])/h)),hi2=Math.min(na[b]-1,Math.ceil((Math.max(A[b],B[b],Cc[b])-bb.min[b])/h))
   const d=(B[a]-A[a])*(Cc[b]-A[b])-(Cc[a]-A[a])*(B[b]-A[b]);if(Math.abs(d)<1e-14)continue
   for(let u=lo1;u<=hi1;u++)for(let v=lo2;v<=hi2;v++){const pu=bb.min[a]+(u+.5)*h,pv=bb.min[b]+(v+.5)*h
    const l1=((B[a]-pu)*(Cc[b]-pv)-(Cc[a]-pu)*(B[b]-pv))/d,l2=((Cc[a]-pu)*(A[b]-pv)-(A[a]-pu)*(Cc[b]-pv))/d,l3=1-l1-l2
    if(l1<0||l2<0||l3<0)continue;const key=u*65536+v;(rows.get(key)||rows.set(key,[]).get(key)).push(l1*A[c]+l2*B[c]+l3*Cc[c])}}
  const out=new Uint8Array(nx*ny*nz)
  for(const [key,xs] of rows){xs.sort((m,n)=>m-n);const u=Math.floor(key/65536),v=key%65536
   for(let q=0;q+1<xs.length;q+=2){const s0=Math.ceil((xs[q]-bb.min[c])/h-.5),s1=Math.floor((xs[q+1]-bb.min[c])/h-.5)
    for(let w=Math.max(0,s0);w<=Math.min(na[c]-1,s1);w++){const ijk={};ijk[a]=u;ijk[b]=v;ijk[c]=w;out[id(ijk.x,ijk.y,ijk.z)]=1}}}
  return out}
 // Malha não estanque: dentro só se pelo menos dois dos três eixos concordam.
 const ix=fill('x'),iy=fill('y'),iz=fill('z'),inside=new Uint8Array(nx*ny*nz);for(let q=0;q<inside.length;q++)inside[q]=ix[q]+iy[q]+iz[q]>=2?1:0
 const dist=(target)=>{const d=new Float32Array(nx*ny*nz).fill(1e9);for(let q=0;q<d.length;q++)if(inside[q]!==target)d[q]=0
  const W=[];for(let dk=-1;dk<=1;dk++)for(let dj=-1;dj<=1;dj++)for(let di=-1;di<=1;di++){if(di||dj||dk)W.push([di,dj,dk,Math.hypot(di,dj,dk)*h])}
  const fw=W.filter(([di,dj,dk])=>dk<0||(dk===0&&(dj<0||(dj===0&&di<0)))),bw=W.filter(w=>!fw.includes(w))
  for(const [pass,ws] of [[1,fw],[-1,bw]]){
   for(let kk=0;kk<nz;kk++){const k=pass>0?kk:nz-1-kk;for(let jj=0;jj<ny;jj++){const j=pass>0?jj:ny-1-jj;for(let ii=0;ii<nx;ii++){const i=pass>0?ii:nx-1-ii
    const q=id(i,j,k);let v=d[q];if(!v)continue
    for(const [di,dj,dk,w] of ws){const a=i+di,b=j+dj,c=k+dk;if(a<0||b<0||c<0||a>=nx||b>=ny||c>=nz)continue;const t=d[id(a,b,c)]+w;if(t<v)v=t}d[q]=v}}}}
  return d}
 const din=dist(1),dout=dist(0)
 return {sample(p){const i=Math.floor((p.x-bb.min.x)/h),j=Math.floor((p.y-bb.min.y)/h),k=Math.floor((p.z-bb.min.z)/h)
   if(i<0||j<0||k<0||i>=nx||j>=ny||k>=nz)return .05;const q=id(i,j,k);return inside[q]?-din[q]+h*.5:dout[q]-h*.5},cells:inside.reduce((s,x)=>s+x,0)}
}
say('SDF')
const SDF={corpo:sdf(NODES.corpo),carregador:sdf(NODES.carregador),ferrolho:sdf(NODES.ferrolho)}
// ---- movimento das peças (referencial do punho, cm). UE: FRotator(Pitch,Yaw,Roll), Y_UE=-Y_punho.
function ueRot(p,y,r){p*=D2R;y*=D2R;r*=D2R;const SP=Math.sin(p),CP=Math.cos(p),SY=Math.sin(y),CY=Math.cos(y),SR=Math.sin(r),CR=Math.cos(r)
 const R0=[CP*CY,CP*SY,SP],R1=[SR*SP*CY-CR*SY,SR*SP*SY+CR*CY,-SR*CP],R2=[-(CR*SP*CY+SR*SY),CY*SR-CR*SP*SY,CR*CP]
 return new T.Matrix4().set(R0[0],R1[0],R2[0],0, R0[1],R1[1],R2[1],0, R0[2],R1[2],R2[2],0, 0,0,0,1)}
const F=new T.Matrix4().makeScale(1,-1,1)
function about(piv,delta,rot){ // no referencial UE do punho
 return new T.Matrix4().makeTranslation(piv[0]+delta[0],piv[1]+delta[1],piv[2]+delta[2]).multiply(rot).multiply(new T.Matrix4().makeTranslation(-piv[0],-piv[1],-piv[2]))}
const sm=(a,b,t)=>{const x=Math.min(1,Math.max(0,(t-a)/(b-a)));return x*x*(3-2*x)}
const MAGC=[15.76,0.08,-1.48],PIV_U=[MAGC[0],-MAGC[1],MAGC[2]],TRAVEL=9
// Recarga da Falésia (ShadyportReloadView::Update, design 3): matriz da peça no punho (cm) e se está escondida.
function magPose(t){
 let M
 if(t<.23){const k=sm(.10,.23,t);M=about(PIV_U,[1*k,-2*k,-TRAVEL*.38*k],ueRot(-5*k,0,0))}
 else{const L=1-sm(.43,.73,t),Se=sm(.68,.73,t)-sm(.73,.78,t);M=about(PIV_U,[3*L,-10*L,-(TRAVEL+12)*L+1.1*Se],ueRot(-15*L,6*L,9*L))}
 return {M:F.clone().multiply(M).multiply(F),hidden:t>=.23&&t<.43}
}
// Ferrolho: levanta 65° sobre o eixo [8.2,0,9.1] e recua 9 cm. Sweep=S(.78,.86)-S(.89,.96) como o fecho da Falésia.
// Repartição assumida: 0-45% do Sweep levanta, 45-100% recua (no regresso: avança e depois baixa).
const BOLT={piv:[8.2,0,9.1],knob:[7.48,6.52,6.52],root:[8.6,1.8,9.1],r:1.0,lift:65,travel:9}
const sweep=t=>sm(.78,.86,t)-sm(.89,.96,t)
const boltLT=s=>[Math.min(1,s/.45),Math.max(0,(s-.45)/.55)]
function boltPose(lift,travel){const p=BOLT.piv
 return new T.Matrix4().makeTranslation(-BOLT.travel*travel,0,0).multiply(new T.Matrix4().makeTranslation(...p)).multiply(new T.Matrix4().makeRotationX(BOLT.lift*lift*D2R)).multiply(new T.Matrix4().makeTranslation(-p[0],-p[1],-p[2]))}
const pt=(M,a)=>V(...a).applyMatrix4(M)
// ---- aplicar movimentos aos nós e às consultas
const MOT={corpo:new T.Matrix4(),carregador:new T.Matrix4(),ferrolho:new T.Matrix4()},HID={}
function setParts(magB,boltB,magHidden){MOT.carregador=magB?inB(magB):new T.Matrix4();MOT.ferrolho=boltB?inB(boltB):new T.Matrix4();HID.carregador=!!magHidden
 for(const k of ['carregador','ferrolho']){NODES[k].matrix.copy(MOT[k]).multiply(NODES[k].userData.rest);NODES[k].visible=!HID[k]}
 glb.updateMatrixWorld(true)}
function W2part(k){G.updateMatrixWorld(true);return new T.Matrix4().copy(G.matrixWorld).multiply(MOT[k]).multiply(NODES[k].userData.rest).invert()}
function partInv(){return {corpo:W2part('corpo'),carregador:HID.carregador?null:W2part('carregador'),ferrolho:W2part('ferrolho')}}
// ---- regiões da pele por osso dominante
let skinMesh;rig.skin.model.traverse(o=>{if(o.isSkinnedMesh)skinMesh=o})
const sg=skinMesh.geometry,si=sg.attributes.skinIndex,sw=sg.attributes.skinWeight,names=skinMesh.skeleton.bones.map(b=>b.name)
const REG={}
for(let i=0;i<sg.attributes.position.count;i++){let best=0,bw=-1;for(let k=0;k<4;k++){const w=sw.getComponent(i,k);if(w>bw){bw=w;best=si.getComponent(i,k)}}
 const n=names[best];let m=n.match(/^(hand|index|middle|ring|pinky|thumb|lowerarm|upperarm)[_a-z]*?(?:_(0[123]))?_(l|r)$/)
 if(m){const key=m[3]+':'+(m[1]==='hand'?'palma':m[1]==='lowerarm'?'antebraco':m[1]==='upperarm'?'braco':m[1]);(REG[key]??=[]).push(i);if(m[2])(REG[key+m[2]]??=[]).push(i);continue}
 if(/^head|^neck/.test(n))(REG.cabeca??=[]).push(i)
 else if(/^(spine|clavicle|pelvis)/.test(n))(REG.tronco??=[]).push(i)}
function skinPts(key,stride=1){skinMesh.updateMatrixWorld(true);const o=[],L=REG[key]||[];for(let q=0;q<L.length;q+=stride)o.push(skinMesh.getVertexPosition(L[q],V()).applyMatrix4(skinMesh.matrixWorld));return o}
function regionDist(key,pz,only,stride=1){let min=1e9,at=null,where=null
 for(const p of skinPts(key,stride))for(const nm of only||['corpo','carregador','ferrolho']){const M=pz[nm];if(!M)continue;const d=SDF[nm].sample(p.clone().applyMatrix4(M));if(d<min){min=d;at=nm;where=p}}
 return {min,at,where}}
const toGrip=p=>p.clone().applyMatrix4(new T.Matrix4().copy(G.matrixWorld).invert()).applyMatrix4(Ci) // mundo -> punho (cm)
// ---- arma no corpo: X do punho -> +Z do corpo, Y do punho -> +X (esquerda), Z -> Y
// Arma por base: f = direção do cano no corpo, roll>0 levanta o lado esquerdo da arma, S = onde fica o ponto 'at' do punho (cm).
function placeBasis(f,roll,S,at){f=f.clone().normalize();const l0=V(0,1,0).cross(f).normalize(),u0=f.clone().cross(l0),r=roll*D2R
 const up=u0.clone().multiplyScalar(Math.cos(r)).addScaledVector(l0,-Math.sin(r)),left=l0.clone().multiplyScalar(Math.cos(r)).addScaledVector(u0,Math.sin(r))
 G.matrixAutoUpdate=false;G.matrix.makeBasis(f,up,left.clone().negate());const o=g(...at).applyMatrix4(new T.Matrix4().extractRotation(G.matrix))
 G.matrix.setPosition(S.clone().sub(o));G.updateMatrixWorld(true)}
const dirYP=(yaw,pitch)=>V(Math.sin(yaw*D2R)*Math.cos(pitch*D2R),Math.sin(pitch*D2R),Math.cos(yaw*D2R)*Math.cos(pitch*D2R))
const toBody=(x,y,z)=>g(x,y,z).applyMatrix4(G.matrix)
const dirBody=(x,y,z)=>g(x,y,z).normalize().transformDirection(G.matrix)
// ---- punho pedido (antes do limite do motor): flexão, desvio e prono-supinação do alvo face ao antebraço
function wristReq(s,Fw,Nw){const B=rig.bind['hand_'+s],inv=rig.delta('lowerarm_'+s).invert(),Sx=B.F.clone().cross(B.N).normalize()
 const f=Fw.clone().applyQuaternion(inv),n=Nw.clone().applyQuaternion(inv)
 const fx=Math.atan2(f.dot(B.N),f.dot(B.F)),dv=Math.atan2(f.dot(Sx),f.dot(B.F))
 const fc=B.F.clone().add(B.N.clone().multiplyScalar(Math.tan(fx))).add(Sx.clone().multiplyScalar(Math.tan(dv))).normalize()
 const sw_=new T.Quaternion().setFromUnitVectors(B.F,fc),n0=B.N.clone().applyQuaternion(sw_).projectOnPlane(fc).normalize(),nn=n.projectOnPlane(fc).normalize()
 const roll=Math.atan2(fc.dot(n0.clone().cross(nn)),n0.dot(nn))
 return {flexao:+(fx/D2R).toFixed(1),desvio:+(dv/D2R).toFixed(1),pronosup:+(roll/D2R).toFixed(1)}}
// ---- pega: recua o pulso até a palma tocar sem entrar, depois fecha cada dedo até ao contacto
function hold(P0,s,Cc,Fw,Nw,elbow,pz,opts={}){
 const Pp=clone(P0),arm=s==='r'?'armR':'armL';let best=null
 for(let b=0;b<=.08;b+=.004){const Wr=Cc.clone().addScaledVector(Fw,-.05).addScaledVector(Nw,-b)
  Pp[arm]={...Pp[arm],h:Wr.toArray(),e:elbow.toArray(),f:Fw.toArray(),n:Nw.toArray(),g:0,tc:.2};pose(rig,Pp)
  const d=regionDist(s+':palma',pz,null,2).min;if(d>-TOL*.5){best={b,Wr,d};break}}
 if(!best){best={b:.08,Wr:Cc.clone().addScaledVector(Fw,-.05).addScaledVector(Nw,-.08)};Pp[arm]={...Pp[arm],h:best.Wr.toArray(),e:elbow.toArray(),f:Fw.toArray(),n:Nw.toArray(),g:0,tc:.2};pose(rig,Pp)}
 // Dedos: o fecho mais apertado que não entra na arma; se nenhum serve, o que menos entra.
 const curls=[0,0,0,0,0]
 ;['index','middle','ring','pinky','thumb'].forEach((f,i)=>{
  if(opts.trigger&&f==='index')return
  let ok=-1,bestD=-9,bestC=0
  for(let c=0;c<=1.1001;c+=.1){const t=curls.slice();t[i]=c;rig.fingers(s,t);rig.skin.follow();const d=regionDist(s+':'+f,pz,null,2).min
   if(d>=-TOL*.5)ok=c;if(d>bestD){bestD=d;bestC=c}}
  curls[i]=ok>=0?ok:bestC;rig.fingers(s,curls);rig.skin.follow()})
 return {P:Pp,curls,b:best.b}}
// Indicador direito ao gatilho: fecho que mais aproxima a falange distal da face do gatilho (3.9, 0, 0).
function triggerReach(curls){const tp=toBody(3.9,0,0);let best={d:9,c:0}
 for(let c=0;c<=1.1;c+=.025){const t=curls.slice();t[0]=c;rig.fingers('r',t);rig.skin.follow()
  let d=9;for(const p of skinPts('r:index03'))d=Math.min(d,p.distanceTo(tp));if(d<best.d)best={d,c}}
 const t=curls.slice();t[0]=best.c;rig.fingers('r',t);rig.skin.follow()
 // penetração do indicador na arma com esse fecho (o gatilho é contacto previsto)
 const pz=partInv(),d=regionDist('r:index',pz,['corpo'])
 return {dist_cm:+(best.d*100).toFixed(2),fecho:+best.c.toFixed(3),indicador_min_cm:+(d.min*100).toFixed(2),onde:d.where?toGrip(d.where).toArray().map(x=>+x.toFixed(1)):null}}
// ---- medição
const R1=x=>+(+x).toFixed(1)
function measure(label,extra={}){
 const pz=partInv(),reg={}
 for(const s of ['r','l'])for(const r of ['palma','index','middle','ring','pinky','thumb','antebraco']){const d=regionDist(s+':'+r,pz);reg[s+':'+r]={cm:+(d.min*100).toFixed(2),peca:d.at,onde_punho_cm:d.where?toGrip(d.where).toArray().map(R1):null}}
 for(const r of ['cabeca','tronco','r:braco','l:braco']){const d=regionDist(r,pz,null,2);reg[r]={cm:+(d.min*100).toFixed(2),peca:d.at,onde_punho_cm:d.where?toGrip(d.where).toArray().map(R1):null}}
 const lim=ana.limits(),col=ana.collisions(null,TOL),j=ana.joints()
 const pen=Object.entries(reg).filter(([k,v])=>v.cm<-TOL*100).map(([k,v])=>k+' '+v.cm+' cm em '+v.peca)
 return {label,limites:lim,colisoes:Object.fromEntries(Object.entries(col).map(([k,v])=>[k,+(v.d*100).toFixed(2)])),penetracao_arma:pen,regioes:reg,
  ang:{cotovelo:[R1(j.cotovelo_l),R1(j.cotovelo_r)],ombro_ext:[R1(j.ombro_extensao_l),R1(j.ombro_extensao_r)],ombro_rot:[R1(j.ombro_rotacao_l||0),R1(j.ombro_rotacao_r||0)],
   pescoco:[R1(j.pescoco_pitch),R1(j.pescoco_yaw),R1(j.pescoco_roll)],coluna:[R1(j.coluna_pitch),R1(j.coluna_yaw),R1(j.coluna_roll)],
   anca:[R1(j.anca_flexao_l),R1(j.anca_flexao_r)],joelho:[R1(j.joelho_l),R1(j.joelho_r)]},...extra}}
// ---- olho direito (malha: vértice mais à frente na faixa do olho direito) e bolsa do ombro direito (pele frontal), presos aos ossos
const base=clone(STAND);pose(rig,base)
const SB=rig.skin.b,wq=o=>o.getWorldQuaternion(new T.Quaternion()),wp=o=>o.getWorldPosition(V())
const hv=skinPts('cabeca');let nose=hv[0];for(const p of hv)if(Math.abs(p.x)<.01&&p.z>nose.z)nose=p
let eye=null;for(const p of hv)if(p.x<-.022&&p.x>-.042&&p.y>nose.y+.018&&p.y<nose.y+.05&&(!eye||p.z>eye.z))eye=p
const eyeOff=eye.clone().sub(wp(SB.head.o)).applyQuaternion(wq(SB.head.o).invert())
const eyeNow=()=>eyeOff.clone().applyQuaternion(wq(SB.head.o)).add(wp(SB.head.o))
const sh0=rig.pos('upperarm_r'),pk=V(sh0.x+.035,sh0.y-.045,0)
let pocket=null;for(const p of [...skinPts('tronco'),...skinPts('r:braco')])if(Math.hypot(p.x-pk.x,p.y-pk.y)<.02&&(!pocket||p.z>pocket.z))pocket=p
const pocketOff=pocket.clone().sub(wp(SB.clavicle_r.o)).applyQuaternion(wq(SB.clavicle_r.o).invert())
const pocketNow=()=>pocketOff.clone().applyQuaternion(wq(SB.clavicle_r.o)).add(wp(SB.clavicle_r.o))
const BUTT=[-32.8,0,.8],SCOPE=(R)=>[-3.94-R,-.02,15.7]
const results=[],shots={},chosen={},alcance={}
const lim=(v,lo,hi)=>v<lo?lo-v:v>hi?v-hi:0
const wristExcess=w=>lim(w.flexao,-70,75)+lim(w.desvio,-25,25)+lim(w.pronosup,-95,95)
function shot(label,yaw=-.9,pitch=.15,dist=1.25,at=[10,0,5]){frame(S,960,600,{yaw,pitch},toBody(...at),dist);shots[label]=document.getElementById('c').toDataURL('image/jpeg',.85)}
// ---- mão direita: F = eixo da mão (pulso->nós) inclinado alfa para baixo do cano e rodado beta para a esquerda (envolve o punho)
function rightSpec(a,b,dx=0,dz=0){const Fw=dirBody(Math.cos(a*D2R)*Math.cos(b*D2R),Math.sin(b*D2R),-Math.sin(a*D2R)*Math.cos(b*D2R)).normalize()
 const Nw=dirBody(0,1,0).projectOnPlane(Fw).normalize();return {C:toBody(-.6+dx,0,-1.5+dz),F:Fw,N:Nw}}
const ELB_R={baixo:[-.16,-.28,-.06],medio:[-.24,-.17,-.05],alto:[-.30,-.04,-.03]}
function elbowR(k){return rig.pos('upperarm_r').add(V(...ELB_R[k]))}
// ---- mão esquerda sob o guarda-mão (3 pegas)
const LEFT_FORE={
 palma_cima:{F:[Math.cos(20*D2R),-Math.sin(20*D2R),0],N:[0,-.17,1]},
 concha_lado:{F:[1,-.15,.1],N:[0,-.8,.6]},
 polegar_cima:{F:[.9,-.2,.4],N:[0,-1,.15]}}
const ELB_L={baixo:[.14,-.30,-.10],fora:[.24,-.18,-.06]}
function leftFore(x,k){const c=LEFT_FORE[k],Fw=dirBody(...c.F).normalize(),Nw=dirBody(...c.N).projectOnPlane(Fw).normalize()
 const C0=k==='palma_cima'?toBody(x,0,3.34):k==='concha_lado'?toBody(x,1.5,4.2):toBody(x,3.1,6.5);return {C:C0,F:Fw,N:Nw}}
// Alcance geométrico da mão esquerda ao longo da face inferior do guarda-mão (pulso = palma - 5 cm pelos dedos - 2 cm pela normal).
function reachScan(Pb){pose(rig,Pb);const L=rig.bind.len_l,arm=(L.ua+L.la)*.99,sL=rig.pos('upperarm_l');let maxX=null;const row=[]
 for(let x=14;x<=50;x+=2){const c=leftFore(x,'palma_cima'),w=c.C.clone().addScaledVector(c.F,-.05).addScaledVector(c.N,-.02),d=w.distanceTo(sL)
  row.push([x,+((d-arm)*100).toFixed(1)]);if(d<=arm)maxX=x}
 return {x_max_alcance:maxX,braco_cm:+(arm*100).toFixed(1),falta_cm_por_x:row.filter(r=>r[0]%4===0)}}
// ---- pose completa (mão direita + esquerda), devolve medição e custo
function solveWith(label,Pb,R,Re,L,Le,extra={}){
 const pz=partInv()
 const h1=hold(Pb,'r',R.C,R.F,R.N,Re,pz,{trigger:true})
 const hl=hold(h1.P,'l',L.C,L.F,L.N,Le,pz)
 const hr=hold(hl.P,'r',R.C,R.F,R.N,Re,pz,{trigger:true})
 rig.fingers('l',hl.curls);rig.skin.follow()
 const tr=triggerReach(hr.curls)
 const wr={r:wristReq('r',R.F,R.N),l:wristReq('l',L.F,L.N)}
 const er={r:+(rig.pos('hand_r').distanceTo(V(...hr.P.armR.h))*100).toFixed(2),l:+(rig.pos('hand_l').distanceTo(V(...hr.P.armL.h))*100).toFixed(2)}
 const m=measure(label,{...extra,gatilho:tr,punho_pedido:wr,pulso_erro_cm:er,recuo_palma_cm:{r:+(hr.b*100).toFixed(1),l:+(hl.b*100).toFixed(1)},dedos_l:hl.curls.map(x=>+x.toFixed(2)),dedos_r:hr.curls.map(x=>+x.toFixed(2))})
 const penL=Math.max(0,...['palma','index','middle','ring','pinky','thumb','antebraco'].map(r=>-m.regioes['l:'+r].cm-1.2))
 const penR=Math.max(0,...['palma','middle','ring','pinky','thumb','antebraco'].map(r=>-m.regioes['r:'+r].cm-1.2))
 m.custo={punho_l:+wristExcess(wr.l).toFixed(1),punho_r:+wristExcess(wr.r).toFixed(1),pen_l:+penL.toFixed(2),pen_r:+penR.toFixed(2),alcance_l:er.l,alcance_r:er.r,gatilho:tr.dist_cm}
 m.custo.total=+(m.custo.punho_l+m.custo.punho_r+5*(penL+penR)+3*(er.l+er.r)+4*Math.max(0,tr.dist_cm-.6)+3*Object.keys(m.colisoes).length).toFixed(2)
 return m}
const costR=m=>m.custo.punho_r+5*m.custo.pen_r+3*m.custo.alcance_r+4*Math.max(0,m.custo.gatilho-.6)
// Mão direita: orientação e cotovelo, depois o ponto de contacto da palma (dx, dz em cm a partir de (-0.6, 0, -1.5)).
function pickRight(Pb,Lspec,Le){let best=null,log=[]
 for(const a of [0,12,24,36,48])for(const b of [10,30,50])for(const e of Object.keys(ELB_R)){
  pose(rig,Pb);const m=solveWith('r',Pb,rightSpec(a,b),elbowR(e),Lspec,Le),c=costR(m)
  if(!best||c<best.c)best={c:+c.toFixed(2),a,b,e,dx:0,dz:0,gatilho:m.custo.gatilho,punho:m.punho_pedido.r}}
 for(const dx of [-1,0,1,2])for(const dz of [-1,0,1,2]){if(!dx&&!dz)continue
  pose(rig,Pb);const m=solveWith('r',Pb,rightSpec(best.a,best.b,dx,dz),elbowR(best.e),Lspec,Le),c=costR(m);log.push([dx,dz,+c.toFixed(2),m.custo.gatilho,m.custo.pen_r])
  if(c<best.c)best={...best,c:+c.toFixed(2),dx,dz,gatilho:m.custo.gatilho,punho:m.punho_pedido.r}}
 best.varrimento_contacto=log;return best}
function pickLeft(Pb,R,Re,x){let best=null,log=[]
 for(const k of Object.keys(LEFT_FORE))for(const e of Object.keys(ELB_L)){pose(rig,Pb);const L=leftFore(x,k),m=solveWith('l',Pb,R,Re,L,L.C.clone().add(V(...ELB_L[e])))
  const c=m.custo.punho_l+5*m.custo.pen_l+3*m.custo.alcance_l;log.push([k,e,+c.toFixed(1)]);if(!best||c<best.c)best={c:+c.toFixed(2),k,e}}
 best.candidatos=log;return best}
function staticPose(name,Pb,xs,extra={}){
 alcance[name]=reachScan(Pb)
 const L0=leftFore(40,'palma_cima'),rb=pickRight(Pb,L0,L0.C.clone().add(V(...ELB_L.baixo)))
 chosen[name]={direita:rb}
 for(const x of xs){pose(rig,Pb);const R=rightSpec(rb.a,rb.b,rb.dx,rb.dz),Re=elbowR(rb.e),lb=pickLeft(Pb,R,Re,x)
  pose(rig,Pb);const L=leftFore(x,lb.k),m=solveWith(name+'_x'+x,Pb,R,Re,L,L.C.clone().add(V(...ELB_L[lb.e])),{...extra,direita:rb,esquerda:lb})
  results.push(m)}}
function showPose(name,Pb,x){const rb=chosen[name].direita,lb=results.find(r=>r.label===name+'_x'+x).esquerda;pose(rig,Pb)
 const R=rightSpec(rb.a,rb.b,rb.dx,rb.dz),L=leftFore(x,lb.k);solveWith('vis',Pb,R,elbowR(rb.e),L,L.C.clone().add(V(...ELB_L[lb.e])))}
// =========================== MIRA ===========================
// Perfil de atirador: tronco inclinado à frente e rodado para a direita, clavícula direita levantada, cabeça desce, vira e inclina.
// Para cada pose: soleira (X -32.8, Z 0.8) na bolsa do ombro, olho direito no eixo da luneta; R = 28.86 - sqrt(|olho-ombro|² - 14.9²).
// Depois a arma desliza para a frente pelo cano até a soleira não entrar mais de 1.2 cm no ombro (o olho continua no eixo; R cresce).
say('mira: cabeça')
const cand=[]
function adsPlace(Pb){pose(rig,Pb);const E=eyeNow(),Sk=pocketNow(),D=E.clone().sub(Sk),d=D.length()*100;if(d<15.5)return null
 const R=28.86-Math.sqrt(d*d-14.9*14.9),del=Math.atan2(14.9,28.86-R),ax=D.clone().normalize(),hz=V(0,1,0).cross(ax).normalize(),f=ax.clone().applyAxisAngle(hz,del)
 let slide=0,pz,t,a
 for(;slide<=8;slide+=.5){placeBasis(f,0,Sk.clone().addScaledVector(f,slide/100),BUTT);setParts(null,null,false);pz=partInv()
  t=regionDist('tronco',pz,['corpo'],3);a=regionDist('r:braco',pz,['corpo'],3);if(Math.min(t.min,a.min)>-.012)break}
 const c=regionDist('cabeca',pz,['corpo'],1)
 return {R:+R.toFixed(2),deslize_cm:slide,R_final:+(R+slide).toFixed(2),cabeca_cm:+(c.min*100).toFixed(2),cabeca_onde:c.where?toGrip(c.where).toArray().map(R1):null,
  tronco_cm:+(t.min*100).toFixed(2),braco_r_cm:+(a.min*100).toFixed(2),cano_yaw:+(Math.atan2(f.x,f.z)/D2R).toFixed(1),cano_pitch:+(Math.asin(f.y)/D2R).toFixed(1),olho_erro_cm:+toGrip(E).sub(V(...SCOPE(R+slide))).length().toFixed(2)}}
for(const sp of [10,20,30])for(const sy of [-10,-25])for(const np of [15,30,45])for(const ny of [15,35])for(const nr of [10,25])for(const ce of [0,15]){
 const Pb=clone(base);Pb.sp=[sp,sy,0];Pb.nk=[np,ny,nr];Pb.clR=[ce,0];const r=adsPlace(Pb);if(r)cand.push({sp:[sp,sy],nk:[np,ny,nr],clR:ce,...r})}
// Critério: mira nivelada (±8°), alívio de olho final 7-11 cm, cara encostada à coronha (0 a -1.2 cm), soleira sem entrar.
const score=c=>Math.max(0,Math.abs(c.cano_pitch)-8)*.6+lim(c.R_final,7,11)*2+Math.max(0,-c.cabeca_cm-1.2)*4+Math.max(0,c.cabeca_cm)*1.5
cand.sort((a,b)=>score(a)-score(b))
const AD=cand[0];chosen.mira_cabeca=AD;chosen.mira_top6=cand.slice(0,6);chosen.mira_nivelada_melhor_cara=cand.filter(c=>Math.abs(c.cano_pitch)<=8).sort((a,b)=>b.cabeca_cm-a.cabeca_cm).slice(-3)
const Pm=clone(base);Pm.sp=[AD.sp[0],AD.sp[1],0];Pm.nk=AD.nk;Pm.clR=[AD.clR,0]
const placeADS=()=>adsPlace(Pm)
placeADS()
// Cara contra a coronha: só a parte da arma atrás de X -8 (coronha), para separar a bochecha da ocular.
{const pz=partInv();let min=9,at=null;for(const p of skinPts('cabeca')){const gp=toGrip(p);if(gp.x>-8)continue;const d=SDF.corpo.sample(p.clone().applyMatrix4(pz.corpo));if(d<min){min=d;at=gp}}
 let mo=9,ao=null;for(const p of skinPts('cabeca')){const gp=toGrip(p);if(gp.x<=-8)continue;const d=SDF.corpo.sample(p.clone().applyMatrix4(pz.corpo));if(d<mo){mo=d;ao=gp}}
 chosen.mira_cara={coronha_cm:+(min*100).toFixed(2),onde:at&&at.toArray().map(R1),luneta_cm:+(mo*100).toFixed(2),onde_luneta:ao&&ao.toArray().map(R1),crista_z:9.35,eixo_z:15.7}}
const SO=P.get('so')
if(SO==='cara'){window.report={chosen};window.shots={};window.ready=true;throw new Error('so=cara')}
if(!SO){
say('mira: mãos')
staticPose('mira',Pm,[36,40,44],{cabeca:AD})
placeADS();showPose('mira',Pm,40)
shot('mira_lado',-1.3,.1,1.35,[5,0,6]);shot('mira_tras_ombro',-2.6,.25,1.1,[5,0,10]);shot('mira_frente34',-.55,.2,1.4,[15,0,5])
frame(S,960,600,{yaw:-1.35,pitch:.05},toBody(-14,0,12),.42);shots['mira_rosto']=document.getElementById('c').toDataURL('image/jpeg',.85)
frame(S,960,600,{yaw:2.2,pitch:.1},toBody(-14,0,12),.42);shots['mira_rosto_esq']=document.getElementById('c').toDataURL('image/jpeg',.85)
frame(S,960,600,{yaw:-.7,pitch:.25},toBody(0,0,-2),.38);shots['mira_mao_direita']=document.getElementById('c').toDataURL('image/jpeg',.85)
frame(S,960,600,{yaw:.5,pitch:-.3},toBody(40,0,3),.45);shots['mira_mao_esquerda']=document.getElementById('c').toDataURL('image/jpeg',.85)
// =========================== PRONTO (coronha no ombro, cano 30° abaixo) e ANCA ===========================
say('pronto')
const Pp=clone(base);Pp.sp=[10,-20,0];Pp.nk=[15,20,0]
function placePronto(){pose(rig,Pp);placeBasis(dirYP(15,-30),0,pocketNow(),BUTT);setParts(null,null,false)}
placePronto();staticPose('pronto',Pp,[36,40,44],{cano:'30° abaixo, 15° à esquerda, tronco 20° à direita'})
placePronto();showPose('pronto',Pp,40);shot('pronto_lado',-1.2,.1,1.45,[15,0,0]);shot('pronto_frente34',-.6,.2,1.45,[15,0,0])
say('anca')
// anca: soleira encaixada sob a axila direita (entre o braço e as costelas), cano 8° abaixo
const Pa=clone(base);Pa.sp=[0,-10,0]
function placeAnca(){pose(rig,Pa);placeBasis(dirYP(5,-8),0,rig.pos('upperarm_r').add(V(-.005,-.17,-.05)),BUTT);setParts(null,null,false)}
placeAnca();staticPose('anca',Pa,[36,40],{cano:'8° abaixo, soleira sob a axila'})
placeAnca();showPose('anca',Pa,36);shot('anca_lado',-1.2,.1,1.45,[15,0,0])
}
// =========================== RECARGA (fase T, passo 1/48) ===========================
// Arma: pronto alto (cano 10° abaixo, 15° à esquerda, rolada 12° para levantar o lado esquerdo), coronha no ombro, tronco 20° à direita.
const Pr=clone(base);Pr.sp=[10,-20,0];Pr.nk=[20,20,0]
const ROLL=+(P.get('roll')||12),GMZ=+(P.get('gmz')||-1),KNO=(P.get('kno')||'0,0,0').split(',').map(Number),ARC=+(P.get('arc')||0)
function placeReload(){pose(rig,Pr);placeBasis(dirYP(15,-10),ROLL,pocketNow(),BUTT)}
placeReload();setParts(null,null,false);alcance.recarga=reachScan(Pr)
const XR=Math.min(40,alcance.recarga.x_max_alcance||40)
const REST=leftFore(XR,'palma_cima')
const GRIP_MAG=[0,2.5,GMZ] // Centre+(0,-2.5,-1) UE -> lado esquerdo da arma, 1 cm abaixo do centro do carregador
const MAG_ORI={dedos_frente:{F:[1,0,-.3],N:[0,-1,0]},dedos_baixo:{F:[.3,0,-1],N:[0,-1,0]},palma_baixo:{F:[.6,-.8,0],N:[0,0,1]},polegar_frente:{F:[.2,-.3,-1],N:[-.7,-.7,0]},lado_cima:{F:[1,0,0],N:[0,-.7,.7]}}
const BOLT_ORI={palma_cima:{F:[.25,-1,0],N:[0,-.25,1]},pinca_lado:{F:[1,0,.2],N:[0,-1,0]},gancho:{F:[.2,-.6,.75],N:[-1,0,.1]}}
let MAGK='dedos_frente',BOLTK='palma_cima',ELR={}
const recarga=[],folga=[],N=+P.get('n')||48
// Folga da bola (esfera r=1) e da haste fora da silhueta da caixa (raio > 4 cm do eixo) ao corpo da arma.
function boltClear(bp,pz){const kn=pt(bp,BOLT.knob),root=pt(bp,BOLT.root),toB=a=>a.clone().applyMatrix4(C).applyMatrix4(G.matrixWorld).applyMatrix4(pz.corpo)
 const bola=SDF.corpo.sample(toB(kn))*100-BOLT.r;let haste=9,hw=null
 for(let q=0;q<10;q++){const a=root.clone().lerp(kn,q/10),rad=.55-.13*q/10;if(Math.hypot(a.y-BOLT.piv[1],a.z-BOLT.piv[2])<4)continue
  const d=SDF.corpo.sample(toB(a))*100-rad;if(d<haste){haste=d;hw=a.toArray().map(R1)}}
 return {bola:+bola.toFixed(2),haste:+haste.toFixed(2),haste_onde:hw,centro:kn.toArray().map(R1)}}
const RB=pickRight(Pr,REST,REST.C.clone().add(V(...ELB_L.baixo)));chosen.recarga_direita=RB
function frameSpec(t){
 const mp=magPose(t),s=sweep(t),[lf,tv]=boltLT(s),bp=boltPose(lf,tv)
 setParts(mp.M,bp,mp.hidden)
 const w=sm(.01,.14,t)*(1-sm(.76,.97,t))
 const gl=[MAGC[0]+GRIP_MAG[0],MAGC[1]+GRIP_MAG[1],MAGC[2]+GRIP_MAG[2]]
 const tgt=t>=.23&&t<.43?(k=>toBody(gl[0]+1+2*k,gl[1]+2+8*k,gl[2]-5-24*k))(sm(.23,.43,t)):pt(mp.M,gl).applyMatrix4(C).applyMatrix4(G.matrix)
 const rotM=new T.Matrix4().extractRotation(mp.M),toDirB=a=>dirBody(...pt(rotM,a).toArray())
 const mo=MAG_ORI[MAGK]
 let Cc=REST.C.clone().lerp(tgt,w),Fw=REST.F.clone().lerp(toDirB(mo.F),w).normalize(),Nw=REST.N.clone().lerp(toDirB(mo.N),w).normalize()
 let k=0
 if(t>=.78){k=sm(.78,.87,t)*(1-sm(.89,.96,t));const bo=BOLT_ORI[BOLTK],kn=pt(bp,BOLT.knob)
  Cc=Cc.lerp(toBody(kn.x+KNO[0],kn.y+KNO[1],kn.z+KNO[2]),k).add(dirBody(0,1,0).multiplyScalar(ARC/100*Math.sin(Math.PI*k)));Fw=Fw.lerp(dirBody(...bo.F),k).normalize();Nw=Nw.lerp(dirBody(...bo.N),k).normalize()}
 Nw.projectOnPlane(Fw).normalize()
 return {mp,bp,s,lf,tv,w,k,L:{C:Cc,F:Fw,N:Nw},fase:t<.23?'saida':t<.43?'troca':t<.78?'encaixe':'ferrolho'}}
function reloadFrame(t,label){placeReload();const fs=frameSpec(t),R=rightSpec(RB.a,RB.b,RB.dx,RB.dz)
 const Le=fs.L.C.clone().add(V(...(ELR[fs.fase]||ELB_L.baixo)))
 return {fs,m:solveWith(label,Pr,R,elbowR(RB.e),fs.L,Le,{T:+t.toFixed(4),fase:fs.fase,peso_peca:+fs.w.toFixed(3),peso_ferrolho:+fs.k.toFixed(3),sweep:+fs.s.toFixed(3),lift:+fs.lf.toFixed(3),travel:+fs.tv.toFixed(3)})}}
say('recarga: pegas')
if(P.get('magk')){MAGK=P.get('magk');BOLTK=P.get('boltk')||'gancho';ELR={saida:ELB_L.baixo,troca:ELB_L.baixo,encaixe:ELB_L.baixo,ferrolho:ELB_L.baixo};chosen.forcado={MAGK,BOLTK}}else{
{let best=null,log=[];for(const k of Object.keys(MAG_ORI))for(const e of Object.keys(ELB_L)){MAGK=k;ELR={saida:ELB_L[e],troca:ELB_L[e],encaixe:ELB_L[e]}
  const ms=[.20,.65].map(t=>reloadFrame(t,'p').m),c=ms.reduce((s,m)=>s+m.custo.total,0);log.push([k,e,+c.toFixed(1),ms.map(m=>m.punho_pedido.l),ms.map(m=>m.custo)]);if(!best||c<best.c)best={c:+c.toFixed(2),k,e}}
 MAGK=best.k;ELR={saida:ELB_L[best.e],troca:ELB_L[best.e],encaixe:ELB_L[best.e]};best.candidatos=log;chosen.recarga_carregador=best}
{let best=null,log=[];for(const k of Object.keys(BOLT_ORI))for(const e of Object.keys(ELB_L)){BOLTK=k;ELR.ferrolho=ELB_L[e]
  const m=reloadFrame(.875,'p').m,c=m.custo.total;log.push([k,e,+c.toFixed(1),m.punho_pedido.l,m.custo]);if(!best||c<best.c)best={c:+c.toFixed(2),k,e}}
 BOLTK=best.k;ELR.ferrolho=ELB_L[best.e];best.candidatos=log;chosen.recarga_ferrolho=best}}
chosen.parametros_recarga={ROLL,GMZ,KNO,ARC,XR}
const KEYS=[0,.1875,.3125,.5,.7292,.8333,.875,.9167,.9583]
for(let f=0;f<=N;f++){const t=f/N;say('recarga '+f+'/'+N)
 const {fs,m}=reloadFrame(t,'recarga_T'+t.toFixed(4))
 m.ferrolho=boltClear(fs.bp,partInv())
 m.pulso_l_punho_cm=toGrip(rig.pos('hand_l')).toArray().map(R1)
 recarga.push(m)
 if(KEYS.some(x=>Math.abs(x-t)<1e-3)){shot('recarga_T'+t.toFixed(3)+'_lado',-1.0,.15,1.2,[14,0,4]);if(t>=.8)shot('recarga_T'+t.toFixed(3)+'_mao',-.3,.45,.5,[4,5,10]);if(Math.abs(t-.875)<1e-3)shot('recarga_T0.875_mao_tras',-2.7,.35,.5,[2,4,12])}
}
// Varrimento completo do ferrolho (levantar 0-65°, recuar 0-9 cm), independente da repartição do Sweep.
setParts(null,null,false)
{const pz=partInv();for(let a=0;a<=1.0001;a+=.1)for(let b=0;b<=1.0001;b+=.1){const bc=boltClear(boltPose(a,b),pz);folga.push({lift:+a.toFixed(1),travel:+b.toFixed(1),...bc})}}
results.push(...recarga)
window.report={eye_bind:eye.toArray().map(x=>+x.toFixed(3)),pocket_bind:pocket.toArray().map(x=>+x.toFixed(3)),sdf_cells:Object.fromEntries(Object.entries(SDF).map(([k,v])=>[k,v.cells])),chosen,alcance,mira_candidatos:cand.length,results,folga_ferrolho:folga}
window.shots=shots
document.getElementById('out').textContent='FEITO '+results.length
window.ready=true
