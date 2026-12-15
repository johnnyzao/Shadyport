const $=id=>document.getElementById(id)
const shapes={
 replay:'M3 11a9 9 0 1 1 3 8M3 4v7h7',back:'M21 12H3m7-7-7 7 7 7',
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'
}
function svg(key){return '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[key]+'"/></svg>'}
import * as T from 'three'
import {GLTFLoader} from './loaders/GLTFLoader.js'
const cards=[['Andar','andar',1,'Frente'],['Recuar','recuar',4,'Marcha atrás'],['Corrida','correr',2,'Eco'],['Repouso','repouso',0,'Lastro'],['Agachar','baixo',7,'Postura'],['Deslizar','deslizar',12,'Lateral']]
const moves=['Repouso','Andar para a frente','Correr para a frente','Sprint','Andar para trás','Lateral esquerda','Lateral direita','Agachado','Andar agachado','Agachado à esquerda','Agachado à direita','Deslize frontal','Deslize à esquerda','Deslize à direita','Saltar','Queda','Planar','Arrancar e travar','Virar à esquerda','Virar à direita','Diagonal esquerda','Diagonal direita','Subir obstáculo','Nadar','Correr para trás','Aterrar','Salto completo','Saltar a correr']
let series=false,t=0,playing=true,yaw=-.62,pitch=.12,zoom=1,transition=null,ready=false
const walk=$('walk'),seek=$('seek'),stage=$('stage'),canvas=$('screen')
;[1,4,2,24,27,3,0,...moves.map((_,i)=>i).slice(5,24),25,26].forEach(i=>walk.add(new Option(moves[i],i)));walk.value=1
function buttons(id,a,cb){a.forEach((x,i)=>{let b=document.createElement('button');b.textContent=x;b.onclick=()=>cb(i);$(id).append(b)})}
function mark(id,n){[...$(id).children].forEach((b,i)=>b.classList.toggle('on',i===n))}
const fixed=m=>m===0||(m>=11&&m<=13)
const duration=()=>({0:1.4,1:1.28,4:1.32,2:.6,24:.78,5:1.12,6:1.12,20:1.16,21:1.16,14:.65,15:.38,25:.68,26:1.71,17:3.84,3:.51,11:1.2,12:1.54,13:1.54,27:1.8+6/13})[+walk.value]||2
const groups={march:[1,4],running:[2,24],jumpRun:[27],dirs:[5,6,20,21],air:[14,15,25,26],post:[0,7,8,17],slides:[11,12,13]}
for(const [id,ids] of Object.entries(groups))buttons(id,ids.map(i=>({5:'Lateral esq.',6:'Lateral dir.',20:'Diagonal esq.',21:'Diagonal dir.',26:'Completo',1:'Para a frente',4:'Para trás',2:'Para a frente',24:'Para trás',8:'Marcha baixa',17:'Arrancar e travar',11:'Frente',12:'Esquerda',13:'Direita'})[i]||moves[i]),i=>select(ids[i]))
function select(m,seq=false){series=seq;walk.value=m;restart()}
function restart(){
 if(ready&&![14,15,25,26,27].includes(+walk.value))transition={age:0,p:model.position.clone(),q:Object.values(bones).map(b=>b.o.quaternion.clone())}
 t=0;playing=true
 const m=+walk.value
 if([14,15,25,26,27].includes(m))transition=null
 for(const [id,ids] of Object.entries(groups))mark(id,ids.indexOf(m))
 $('sequence').classList.toggle('on',series);$('solo').classList.toggle('on',!series)
 $('sequence').disabled=![1,4,2,24].includes(m)
 $('note').textContent=series?'Sequência · primeiro para a frente, depois para trás.':m===27?'Eco · impulsão, voo e retoma':m===0?'Lastro · pose de base do Gesto 10':fixed(m)?'Deslize de 0,54 s com entrada e recuperação.':m===2?'Eco · 18 poses em 0,6 s':m===24?'Recuo rápido · impulso e voo':m===4?'Recuo curto · apoio no antepé':moves[m]+' · mãos livres'
 mark('cards',cards.findIndex(c=>c[2]===m))
 $('name').textContent=moves[m];$('desc').textContent=m===0?'Lastro':m===2?'Eco':series?'Sequência':'Individual'
 history.replaceState(null,'','#'+(m===27?'salto-corrida':(cards.find(c=>c[2]===m)?.[1]||'m'+m)))}
$('sequence').onclick=()=>select([2,24].includes(+walk.value)?2:1,true)
$('solo').onclick=()=>select(+walk.value)
walk.onchange=()=>select(+walk.value)
function gallery(on){$('desk').hidden=on;$('cards').classList.toggle('large',on);$('one').classList.toggle('on',!on);$('all').classList.toggle('on',on)}
$('one').onclick=()=>gallery(false);$('all').onclick=()=>gallery(true)
cards.forEach(([n,id,m,desc],i)=>{let b=document.createElement('button');b.innerHTML='<img src="'+id+'.jpg"><span>'+n+'<small>'+desc+'</small></span>';b.onclick=()=>{select(m);gallery(false)};$('cards').append(b)})
function route(){let id=location.hash.slice(1);select(id==='salto-corrida'?27:cards.find(c=>c[1]===id)?.[2]??(/^m\d+$/.test(id)&&moves[+id.slice(1)]?+id.slice(1):1))}
window.onhashchange=route;route()
document.querySelectorAll('[data-icon]').forEach(b=>b.insertAdjacentHTML('afterbegin',svg(b.dataset.icon)))
$('play').onclick=()=>{if(t>=duration())restart();else playing=!playing};$('again').onclick=restart
seek.oninput=()=>{playing=false;t=seek.value*duration()/1000;transition=null}
window.onkeydown=e=>{if(e.target.tagName==='SELECT'&&e.key.startsWith('Arrow'))return;if(e.code==='Space'){e.preventDefault();$('play').click()}if(e.key.startsWith('Arrow')){e.preventDefault();seek.value=+seek.value+(e.key==='ArrowLeft'?-15:15);seek.oninput()}}
$('front').onclick=()=>{yaw=0;pitch=.05};$('side').onclick=()=>{yaw=1.57;pitch=.05};$('top').onclick=()=>pitch=1.565
$('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():stage.requestFullscreen()
function scale(d){zoom=T.MathUtils.clamp(zoom+d,.7,2.5)}
$('less').onclick=()=>scale(-.15);$('more').onclick=()=>scale(.15);canvas.onwheel=e=>scale(-Math.sign(e.deltaY)*.1)
canvas.onpointerdown=e=>canvas.setPointerCapture(e.pointerId);canvas.onpointermove=e=>{if(canvas.hasPointerCapture(e.pointerId)){yaw-=e.movementX*.01;pitch=T.MathUtils.clamp(pitch+e.movementY*.01,-.25,1.565)}}
const V=(...x)=>new T.Vector3(...x),Q=()=>new T.Quaternion(),scene=new T.Scene(),camera=new T.PerspectiveCamera(32,1,.02,60),renderer=new T.WebGLRenderer({canvas,alpha:true,antialias:true,preserveDrawingBuffer:true})
renderer.setPixelRatio(Math.min(1.5,devicePixelRatio))
scene.add(new T.HemisphereLight(0xfffaf0,0xc0c8cc,1.8))
for(const [x,z,k] of [[3,4,2],[-3,-4,2.6]]){let l=new T.DirectionalLight(0xfff8ed,k);l.position.set(x,5,z);scene.add(l)}
let floor=new T.GridHelper(12,48,0x69756f,0x79867f);floor.material.transparent=true;floor.material.opacity=.13;scene.add(floor)
let shadow=new T.Mesh(new T.CircleGeometry(1,64),new T.MeshBasicMaterial({color:0x273431,transparent:true,opacity:.14}));shadow.rotation.x=-Math.PI/2;shadow.scale.set(.44,.33,1);scene.add(shadow)
const model=(await new GLTFLoader().loadAsync('./Ladrao.glb')).scene;scene.add(model);model.updateMatrixWorld(true)
const bones={},pos=o=>o.getWorldPosition(V()),quat=o=>o.getWorldQuaternion(Q())
model.traverse(o=>{if(o.isBone)bones[o.name]={o,q:quat(o),p:pos(o),local:o.quaternion.clone()}})
function orient(n,q){let b=bones[n];b.o.quaternion.copy(quat(b.o.parent).invert().multiply(q).multiply(b.q))}
function aim(n,end,dir){orient(n,Q().setFromUnitVectors(bones[end].p.clone().sub(bones[n].p).normalize(),dir.normalize()))}
const [distanceTrack,soles,clips,idle,tracks]=await Promise.all(['apoio.json','solas.json','ciclos.json','lastro.json','pistas.json'].map(url=>fetch(url).then(r=>r.json())))
const {sin,cos,PI}=Math,clamp=x=>Math.min(1,Math.max(0,x)),smooth=x=>clamp(x)**2*(3-2*clamp(x))
let last=performance.now(),label=''
ready=true
function draw(now){
 const dt=Math.min(.06,(now-last)/1000)*parseFloat($('rate').value);last=now
 if(playing){
  t+=dt
  if(t>duration()){
   if(series&&([1,2].includes(+walk.value)||$('loop').checked)){let next={1:4,4:1,2:24,24:2};select(next[+walk.value],true)}
   else if($('loop').checked){
    if([14,15,25].includes(+walk.value)){t=0;transition=null}else t%=duration()
   }else{t=duration();playing=false}
  }
 }
 const m=+walk.value,u=t/duration()
 label='';floor.position.set(0,0,0)
 if(m===11)basePose(m,t)
 else if(m===0||m===2||m===3){
  applyClip(m===0?'lastro':'eco',u)
  if(m)floor.position.z=-u*3.25
 }else if(m===27){runningJump(t);jumpContact()}
 else if(m===12||m===13)sideSlide(m,t)
 else if([7,8,9,10].includes(m))lowerPose(m,t)
 else if([14,15,25,26].includes(m))airPose(m,t)
 else if([1,4,5,6,20,21,24,17].includes(m))travelPose(m,u)
 else freePose(m,u)
 if(transition){
  if(playing)transition.age+=dt
  const factor=1-smooth(transition.age/.16)
  model.position.lerp(transition.p,factor)
  Object.values(bones).forEach((b,i)=>b.o.quaternion.slerp(transition.q[i],factor))
  if(factor<=0)transition=null
 }
 let width=stage.clientWidth,height=stage.clientHeight
 if(width&&height){if(canvas.clientWidth!==width||canvas.width!==Math.floor(width*renderer.getPixelRatio())||canvas.height!==Math.floor(height*renderer.getPixelRatio()))renderer.setSize(width,height,false)
 camera.aspect=width/height;camera.updateProjectionMatrix();let aerial=[14,15,25,26,27].includes(m),d=(aerial?5.25:4.55)/zoom,cy=aerial?.99:.82;camera.position.set(d*sin(yaw)*cos(pitch),cy+d*sin(pitch),d*cos(yaw)*cos(pitch));camera.lookAt(0,cy,0);renderer.render(scene,camera)}
 seek.value=u*1000;$('clock').textContent=t.toFixed(2)+' / '+duration().toFixed(2)+' s  '+label;$('play').textContent=playing?'Pausa':'Reproduzir';requestAnimationFrame(draw)
}
requestAnimationFrame(draw)


function sample(rows,u){
 const a=clamp(u)*(rows.length-1),i=Math.min(Math.floor(a),rows.length-2)
 return rows[i].map((x,j)=>x+(rows[i+1][j]-x)*(a-i))
}
function basePose(m,t){
 for(const b of Object.values(bones))b.o.quaternion.copy(b.local)
 const frame=(t*60)%84,i=Math.floor(frame),p={}
 for(const [name,v] of Object.entries(idle[i])){
  const [x,y,z]=v.map((q,j)=>q+(idle[(i+1)%84][name][j]-q)*(frame-i))
  p[name]=V(x,z,y).multiplyScalar(.01)
 }
 const age=Math.max(0,t-.23),sgn=m===12?1:m===13?-1:0,front=m===11
 const cut=sample(tracks.Cut,age/.23),drop=sample(tracks.Lower,age/.175)
 let w=0
 if(m)for(let k=1;k<=Math.ceil(age*60);k++){
  const a=Math.min(age,k/60),delta=a-(k-1)/60
  const enter=front?smooth(a/.15):.7*clamp((90-sample(tracks.Lower,a/.175)[0])/30)+.3*smooth(a/.15)
  w+=(enter*(1-smooth((a-.34)/.2))-w)*(1-Math.exp(-(a<=.54?21:14)*delta))
 }
 const plant=sgn?w*(1-smooth((age-.09)/.17)):0,rad=PI/180
 const R=Q().setFromEuler(new T.Euler(((front?-5:4)*w+plant*cut[2]*.35)*rad,-plant*sgn*cut[3]*.4*rad,-(25*sgn*w+plant*drop[4]*.35)*rad))
 let hip=p.pelvis.clone(),fr=sample(tracks.front,(age*60-1)/35),fw=front?smooth(age/.055)*(1-smooth((age-.50)/.28)):0
 const point=k=>V(-fr[k+1],fr[k+2],fr[k]).multiplyScalar(.01)
 if(front)hip.lerp(point(3),fw)
 if(sgn)hip.lerp(V(.11*sgn,.15,-.09).multiplyScalar(1.054),w).add(V(-sgn*cut[1]+drop[1]*.25,(cut[0]-91)*.32,0).multiplyScalar(.01*plant))
 model.position.copy(hip).sub(bones.pelvis.p)
 function link(a,b){if(bones[a]&&bones[b])aim(a,b,p[b].clone().sub(p[a]).applyQuaternion(R))}
 const back=['pelvis','spine_01','spine_02','spine_03','spine_04','spine_05','neck_01','neck_02','head']
 back.slice(1).forEach((b,j)=>link(back[j],b))
 for(const s of [1,-1]){
  const b=s===1?'_l':'_r'
  for(const [a,end] of [['clavicle','upperarm'],['upperarm','lowerarm'],['lowerarm','hand'],['hand','middle_01']])link(a+b,end+b)
  const n='thigh'+b,k='calf'+b,f='foot'+b
  let root=pos(bones[n].o),foot=p[f].clone(),knee=p[k].clone()
  if(front){foot.lerp(point(s===1?12:15),fw);knee.lerp(point(s===1?6:9),fw)}
  if(sgn){
   const lead=sgn*s>0,j=lead?5:13
   foot.lerp(V(s*.13+sgn*(lead?.63:.30),.08,lead?.17:-.15).multiplyScalar(1.054),w)
   foot.lerp(V(sgn*cut[j+1]*.01054,.085,-s*cut[j]*.01054),plant*.48)
   foot.y+=plant*Math.max(0,cut[j+2]-10)*.005
   const axis=foot.clone().sub(root),d=Math.min(.85,axis.length());axis.normalize()
   const pole=V(0,.25,1);pole.addScaledVector(axis,-pole.dot(axis)).normalize()
   let a=bones[n].p.distanceTo(bones[k].p),c=bones[k].p.distanceTo(bones[f].p),along=(a*a-c*c+d*d)/(2*d)
   knee.lerp(root.clone().addScaledVector(axis,along).addScaledVector(pole,Math.sqrt(Math.max(0,a*a-along*along))),smooth(w/.55))
  }
  aim(n,k,knee.clone().sub(root));aim(k,f,foot.clone().sub(knee))
  link(f,'ball'+b)
  if(m){let old=bones[f].o.quaternion.clone();orient(f,Q().setFromEuler(new T.Euler(front?108*rad*w:0,(-s*(10+(front?18*w:0))-sgn*w*(sgn*s>0?-67:-24))*rad,0,'YXZ')));bones[f].o.quaternion.slerp(old,1-smooth(w/.85))}
 }
}


function applyClip(key,u){
 const list=clips[key],x=(u%1)*list.length,i=Math.floor(x),a=list[i],b=list[(i+1)%list.length],f=x-i
 for(const bone of Object.values(bones))bone.o.quaternion.copy(bone.local)
 model.position.copy(V(...a.hip).lerp(V(...b.hip),f)).sub(bones.pelvis.p)
 for(const name in a)if(bones[name])orient(name,Q().fromArray(a[name]).slerp(Q().fromArray(b[name]),f))
}
function legIK(b,ankle,pole,angle,shoe=null){
 const n='thigh'+b,k='calf'+b,f='foot'+b
 const root=pos(bones[n].o),a=bones[n].p.distanceTo(bones[k].p),c=bones[k].p.distanceTo(bones[f].p)
 const line=ankle.clone().sub(root),d=T.MathUtils.clamp(line.length(),.27,a+c-.002)
 line.normalize();pole.addScaledVector(line,-pole.dot(line)).normalize()
 const along=(a*a-c*c+d*d)/(2*d),height=Math.sqrt(Math.max(0,a*a-along*along))
 const thigh=line.clone().multiplyScalar(along).addScaledVector(pole,height)
 aim(n,k,thigh.clone());aim(k,f,line.multiplyScalar(d).sub(thigh))
 orient(f,shoe||Q().setFromAxisAngle(V(0,1,0),angle))
}
function lowerPose(m,t){
 const slide=m>=12,side=[9,12].includes(m)?1:[10,13].includes(m)?-1:0,walkLow=m>=8&&m<=10
 const age=t-.23,load=smooth(age/.19)*smooth((.7-age)/.36),w=slide?load:0,ph=t*2*PI
 const cut=sample(tracks.Cut,age/.23),drop=sample(tracks.Lower,age/.175),plant=w*(1-smooth((age-.09)/.17))
 applyClip('lastro',t/1.4)
 const neutral=slide?1-w:0
 const height=slide?.93-.60*w:.736+.009*cos(ph*2)
 model.position.copy(V(side*.085*w+(walkLow?.025*sin(ph):0)+plant*drop[1]*.0025,height+plant*(cut[0]-91)*.0032,slide?-.065*w:-.105)).sub(bones.pelvis.p)
 orient('pelvis',Q().setFromEuler(new T.Euler(.1*(1-neutral),.16*(1-neutral),-.12*side*w)))
 orient('spine_01',Q().setFromEuler(new T.Euler(slide?.14*w:.43,.16*(1-neutral),-.37*side*w)))
 orient('head',Q().setFromEuler(new T.Euler(-.035,0,-.11*side*w)))
 for(const i of [1,-1]){
  const b=i===1?'_l':'_r',lead=i===side,step=walkLow?i*cos(ph):0,lift=walkLow?Math.max(0,-i*sin(ph))**2:0
  const x=slide?i*.16+w*(side*(lead?.55:.13)+i*.04):i*.195+side*step*.095
  const z=slide?i*.08*(1-w)+(lead?.23:-.47)*w:i*.14+step*(side?.04:.17)
  const ankle=V(x,.083+lift*.07,z)
  legIK(b,ankle,V(i*(.32+(lead?.05:1.55)*w),w*(lead?.68:1.34),1-.76*w*(lead?0:1)),i*.13+side*w*(lead?.91:.39))
  const arm=step*.22
  aim('upperarm'+b,'lowerarm'+b,V(i*(.22+.24*w),-.94,.13+.07*(1-neutral)-arm))
  aim('lowerarm'+b,'hand'+b,V(-i*.38*(1-neutral),-.96*neutral+.08*(1-neutral)+.22*w,.38+.55*(1-neutral)-arm))
 }
}


const fraction=x=>x-Math.floor(x)
const ramp=(x,a,b)=>smooth((x-a)/(b-a))
const bell=x=>sin(PI*clamp(x))**2
const soft=x=>{x=clamp(x);return x*x*x*(10+x*(6*x-15))}
const soleOffsets={}
for(const b of ['_l','_r'])soleOffsets[b]=soles[b].map(p=>V(...p).sub(bones['foot'+b].p))
function support(b,x,z,lift,yaw,roll,pole){
 const shoe=Q().setFromEuler(new T.Euler(roll,yaw,0,'YXZ'))
 let clearance=0
 for(const off of soleOffsets[b])clearance=Math.max(clearance,-off.clone().applyQuaternion(shoe).y)
 const pivot=V(0,-.082,roll>0?.16:-.075),rot=Q().setFromAxisAngle(V(1,0,0),roll)
 const correction=pivot.clone().sub(pivot.clone().applyQuaternion(rot)).applyAxisAngle(V(0,1,0),yaw)
 legIK(b,V(x+correction.x,clearance+lift+.001,z+correction.z),pole,yaw,shoe)
}
function torso(hip,pitch,twist,bank,hipTwist){
 model.position.copy(hip).sub(bones.pelvis.p)
 orient('pelvis',Q().setFromEuler(new T.Euler(pitch*.28,hipTwist,bank*.55)))
 orient('spine_01',Q().setFromEuler(new T.Euler(pitch*.68,twist*.55,bank*.8)))
 orient('spine_03',Q().setFromEuler(new T.Euler(pitch,twist,bank)))
 orient('spine_05',Q().setFromEuler(new T.Euler(pitch*.96,twist*1.08,bank)))
 orient('neck_01',Q().setFromEuler(new T.Euler(.04,.18*twist,.3*bank)))
 orient('head',Q().setFromEuler(new T.Euler(.025,.11*twist,.1*bank)))
}
function armPose(s,swing,bend,spread,side=0){
 const b=s===1?'_l':'_r'
 aim('upperarm'+b,'lowerarm'+b,V(s*spread+side,-cos(swing),sin(swing)))
 aim('lowerarm'+b,'hand'+b,V(-s*.095+side*.4,-cos(swing+bend),sin(swing+bend)))
}
function travelPose(m,u){
 const fast=m===24,back=m===4,side=m===5||m===6,diag=m===20||m===21,stop=m===17
 const dir=m===5||m===20?1:-1
 const dx=side?.5*dir:diag?.5*dir:0,dz=fast?-1.5:back?-.75:side?0:diag?.75:1
 const duty=fast?.38:back?.65:side?.62:diag?.59:.615
 const v=stop?3*u:u
 const distance=x=>!stop?x:x<=.26?0:x<.74?(x-.26)**2/.96:x<2.26?x-.5:x<2.74?2-(2.74-x)**2/.96:2
 const a=stop?ramp(v,0,.67)*(1-ramp(v,2.33,3)):1,ph=fraction(v+.055*(stop?1:0)),cycle=2*PI*ph
 const swing=sin(cycle+.08),sway=sin(cycle-.23),load=cos(2*cycle-.88)
 const shift=(side?.044:fast?.024:.032)*sway*a
 const height=fast?.866+.039*cos(2*cycle+.74):back?.893-.015*load:side?.847-.016*load:diag?.866-.017*load:.892-.018*load
 applyClip('lastro',0)
 torso(V(shift,.923+(height-.923)*a,back?-.008:fast?.012:0),.067+a*(fast?.095:back?.015:side?.16:diag?.13:.052),(.085+(fast?.12:0))*cos(cycle-.54)*a,(-.045*sway-.045*dx)*a,-.093*cos(cycle-.2)*a)
 floor.position.set(-dx*distance(v),0,-dz*distance(v))
 let count=0
 for(const s of [1,-1]){
  const b=s===1?'_l':'_r',p=fraction(ph+(s===1?0:.5)),q=clamp((p-duty)/(1-duty)),stance=clamp(p/duty)
  const contact=v-p+duty*.5
  const travel=distance(contact)+(distance(contact+1)-distance(contact))*soft(q)-distance(v),ground=p<duty
  if(ground)count++
  let lift,roll,drive,flex
  if(fast){
   lift=.178*bell(q)+.055*bell(q*1.62)
   roll=.22*(1-ramp(stance,0,.36))-.145*ramp(stance,.72,1)
   if(!ground)roll=-.145+.365*soft(q)+.18*bell(q)
   drive=.48*cos(cycle+(s===1?0:PI)-.94)-.12;flex=1.28+.17*sin(2*PI*p)
  }else if(back){
   lift=.067*bell(q)*(.82+.35*q)
   roll=.15*(1-ramp(stance,0,.24))-.105*ramp(stance,.77,1)
   if(!ground)roll=-.105+.255*soft(q)
   drive=.235*cos(cycle+(s===1?0:PI)-.42)-.06;flex=.39+.09*sin(2*PI*p+.5)
  }else{
   lift=(side?.074:diag?.091:.105)*bell(q)*(1.12-.24*q)
   roll=side?0:-.118*(1-ramp(stance,0,.22))+.194*ramp(stance,.78,1)
   if(!ground&&!side)roll=.194-.312*soft(q)+.13*bell(q*1.45)
   drive=-(side?.12:diag?.23:.32)*cos(cycle+(s===1?0:PI)-.49)-.075;flex=side?.87:diag?.68:.41+.11*sin(2*PI*p-.3)
  }
  const span=side?.224:diag?.202:fast?.105:.128
  const x=s*span+a*(dx*travel+s*(side?.026:.014)*bell(q))
  support(b,x,dz*travel,lift*a,.095*s+.18*dx,roll*a,V(.135*s+dx*.32,0,1))
  armPose(s,drive*a,.32+(flex-.32)*a,.145+(fast?.065:side?.105:.01)*a,-dx*swing*.17*a)
 }
 label=stop?(u<.32?'Arranque':u<.68?'Passada':'Travagem'):count===2?'Duplo apoio':count===1?'Apoio':'Voo'
}
function airPose(m,t){
 const time=m===15?.65+t:m===25?1.03+t:t
 const dip=ramp(time,.04,.22)*(1-ramp(time,.22,.355)),up=ramp(time,.24,.355)
 const flight=clamp((time-.355)/.675),arc=4*flight*(1-flight),tuck=bell(flight)
 const impact=ramp(time,1.03,1.155)*(1-ramp(time,1.155,1.66)),h=.402*arc
 const drive=up*(1-ramp(time,.65,1.03)),hands=bell((time-.25)/.87)
 const load=.174*dip+.205*impact
 applyClip('lastro',0)
 torso(V(.015*tuck,.92-load+h+.03*drive-.075*tuck,-load*.35),.095+load*1.42+.08*tuck,.13*tuck,0,-.12*tuck)
 for(const s of [1,-1]){
  const b=s===1?'_l':'_r'
  support(b,.146*s+.034*s*tuck,.065*s+tuck*(s===1?.147:-.206),h+tuck*(s===1?.16:.11),s*.13,.26*arc,V(.22*s,0,1))
  armPose(s,-.075-.64*dip+.89*hands+.42*impact+s*.32*tuck,.35+.44*hands+.21*impact,.18+.31*tuck+.14*impact)
 }
 label=time<.23?'Carga':time<.355?'Impulso':time<.69?'Subida':time<1.03?'Queda':time<1.16?'Contacto':'Recuperação'
}
function freePose(m,u){
 applyClip('lastro',u)
 const f=2*PI*u,turn=m===18?1:m===19?-1:0,glide=m===16,swim=m===23,climb=m===22
 torso(V(0,.92+(glide?.2:swim?.12:climb?.24*bell(u):0),0),glide?.51:swim?.85:.06,turn*.7*sin(f),0,turn*.33*sin(f))
 for(const s of [1,-1]){
  const b=s===1?'_l':'_r'
  if(turn)support(b,s*.145,.03*s,0,s*.13,0,V(s*.18,0,1))
  else legIK(b,V(s*.16,.16+(climb?.48*Math.max(0,s*sin(f)):glide?.3:.24),glide?-.42:swim?-.38+s*.15*sin(f):.17),V(.2*s,0,1),.1*s)
  armPose(s,swim?f+s*PI/2:glide?.34:climb?1.04+s*.62*sin(f):-.05,.42,glide?2.8:.22)
 }
}
// Eco touches down on the left just before phase zero and on the right near frame 8.
// The extra flight covers 2.5 m, an integer number of grid cells.
function runningJump(time){
 const extra=6/13,off=.71,land=.85+extra,speed=3.25/.6
 // Horizontal travel is integrated at the active sole contact. During flight the slope is constant.
 const sampleIndex=clamp(time/(1.8+extra))*(distanceTrack.length-1)
 const frame=Math.min(distanceTrack.length-2,Math.floor(sampleIndex))
 const travelled=T.MathUtils.lerp(distanceTrack[frame],distanceTrack[frame+1],sampleIndex-frame)
 floor.position.z=-(travelled%1)
 const a=clamp((time-off)/(land-off)),arc=4*a*(1-a)
 const mix=ramp(time,.545,off)*(1-ramp(time,land,land+.145))
 const load=bell((time-.54)/.17),catchWeight=bell((time-land)/.17)
 label=time<.55?'Eco':time<off?'Impulsão':time<land?'Voo':time<land+.15?'Receção':'Retoma'
 if(mix<1){
  applyClip('eco',fraction((time-(time>=land?extra:0))/.6))
  if(mix===0)return
 }
 const list=Object.values(bones),original=mix<1?list.map(b=>b.o.quaternion.clone()):null,origin=model.position.clone()
 const f=ramp(time,.545,off),impact=ramp(time,land,land+.145)
 const reach=ramp(a,.27,.99),bend=bell(a),rise=.44*arc
 applyClip('lastro',0)
 const hipY=.84+.037*f+rise-.09*load-.122*catchWeight-.036*impact
 torso(V(-.024+.046*a,hipY,-.115),.24+.14*load+.19*catchWeight-.125*bend,.23-.33*reach,-.035+.067*a,-.23+.35*reach)
 const swing=bell((time-.545)/.835)
 const leftZ=time<off?-.66+speed*(off-time):-.66-.084*bell(a*1.65)+.45*reach-.27*impact
 const rightZ=time<off?-.38+.58*f:.2+.21*bend-.10*reach-speed*Math.max(0,time-land)
 const leftLift=rise+.22*bell(a*1.31)+.35*reach+.04*impact
 const rightLift=.29-.16*f+rise+.17*bend-.13*reach+.065*load
 support('_l',.085,leftZ,leftLift,.08,.71*f+.32*bend-.32*reach,V(.12,0,1))
 support('_r',-.088,rightZ,rightLift,-.06,.08+.17*bend-.13*reach+.19*impact,V(-.12,0,1))
 armPose(1,.21+.52*swing-.66*impact,.93+.28*swing,.21)
 armPose(-1,-.77-.17*swing+.68*impact,1.08+.29*reach,.27)
 if(original){
  model.position.lerp(origin,1-mix)
  list.forEach((b,i)=>b.o.quaternion.slerp(original[i],1-mix))
 }
}
// Separate the leading heel, trailing shin and arm counterweight in time.
function sideSlide(m,time){
 const sign=m===12?1:-1
 const drop=ramp(time,.175,.525),recover=ramp(time,.835,1.415)
 const low=drop*(1-recover),reach=ramp(time,.215,.53)*(1-ramp(time,.79,1.19))
 const tuck=ramp(time,.19,.53)*(1-ramp(time,.92,1.32))
 const push=bell((time-.03)/.34),press=bell((time-.79)/.56)
 const carry=ramp(time,.265,.57)*(1-ramp(time,.762,1.245))
 const settle=bell((time-1.22)/.32)
 const hipX=sign*(-.075*push+.108*low+.13*press-.024*settle)
 const hipY=.913-.682*low-.074*push-.035*press-.026*settle+.012*bell((time-.54)/.28)
 const hipZ=-.025-.048*low+.082*press
 const slideTime=clamp((time-.265)/.54)
 floor.position.x=-sign*(.25*ramp(time,0,.33)+1.5*(1-(1-slideTime)**1.8)+.25*ramp(time,.805,1.39))
 applyClip('lastro',0)
 torso(V(hipX,hipY,hipZ),.104+.25*push-.18*carry+.385*press,sign*(.16+.38*carry-.205*press),sign*(.42*carry-.14*press-.085*bell((time-.51)/.37)),sign*(.095+.85*low))
 orient('head',Q().setFromEuler(new T.Euler(.04+.12*low,sign*(.18+.36*carry),sign*.105*carry)))
 for(const s of [1,-1]){
  const lead=s===sign,b=s===1?'_l':'_r'
  if(lead){
   const step=bell((time-.135)/.37)
   support(b,sign*(.172+.792*reach+.105*press),.048+.158*reach+.095*press,.075*step,
    sign*(.15+1.14*reach),(-.5+.082*slideTime)*reach,V(sign*(.25+.47*low),1.08*low,1-.67*low))
  }else{
   // The trailing foot folds across with the hip, then takes the load before the rise.
   const gather=ramp(time,.174,.604)*(1-ramp(time,.86,1.278))
   const follow=ramp(time,.2,.39)*(1-ramp(time,1.09,1.35))
   const x=hipX*follow+sign*(-.172+.432*gather)
   const z=hipZ*follow-.048-.019*gather
   const lift=.046*bell((time-.85)/.32)
   const pole=V(-sign*(.26+.085*gather),.41*gather-.27*gather**3,1)
   support(b,x,z,lift,sign*(-.15+.84*gather),.145*tuck,pole)
  }
  if(lead){
   aim('upperarm'+b,'lowerarm'+b,V(s*(.19+.44*carry),-.96+.42*carry-.14*slideTime*carry,.08+.35*low+.32*press))
   aim('lowerarm'+b,'hand'+b,V(-s*(.12+.31*carry),-.91+1.75*low,.32+.33*push+.45*press))
  }else{
   aim('upperarm'+b,'lowerarm'+b,V(s*(.2+.49*low),-.96,.08-.5*low+.56*press))
   aim('lowerarm'+b,'hand'+b,V(s*(.06+.49*low),-.84,.3-.43*low+.62*press))
  }
 }
 label=time<.22?'Carga':time<.5?'Entrada':time<.805?'Deslize':time<1.28?'Apoio':'Retoma'
}
function jumpContact(){
 // Keep the sampled outsole above the plane only in this action.
 let bottom=Infinity
 for(const b of ['_l','_r']){
  const foot=bones['foot'+b],rot=quat(foot.o).multiply(foot.q.clone().invert()),origin=pos(foot.o)
  for(const sample of soleOffsets[b])bottom=Math.min(bottom,origin.y+sample.clone().applyQuaternion(rot).y)
 }
 model.position.y+=Math.max(0,.001-bottom)
}
