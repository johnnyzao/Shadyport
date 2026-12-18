// Shadyport · Crag 01. Base Estaleiro 07 com painel de ações. Unidades: metros; referencial do punho
// (glTF: X para o cano, Y para cima, Z = −Y do Blender, logo a esquerda da arma fica em −Z).
import * as THREE from 'three'
import {GLTFLoader} from './loaders/GLTFLoader.js'

const $=id=>document.getElementById(id)
// Modo offline (file://): o GLB, os WAV e o banco vêm embutidos em offline/*.js, porque o Chrome bloqueia fetch fora de um servidor.
const OFF=window.CRAG_OFFLINE||{}
const ab=s=>{const b=atob(s),u=new Uint8Array(b.length);for(let i=0;i<b.length;i++)u[i]=b.charCodeAt(i);return u.buffer}
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'}
const svg=k=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))
const toggle=(el,on)=>{el=typeof el==='string'?$(el):el;el.classList.toggle('on',on);el.setAttribute('aria-pressed',String(on))}
const clamp=(x,a=0,b=1)=>Math.min(b,Math.max(a,x)),S=(a,b,t)=>{const x=clamp((t-a)/(b-a));return x*x*(3-2*x)},D=Math.PI/180

// ---------- objetos ----------
const ITEMS=[
 {id:'crag',name:'Crag',sub:'01',file:'modelos/Crag.glb',img:'img/crag.png',finish:'Verde-oliva e aço · 118 cm · 18 372 triângulos',parts:true,eyeZ:.157,eyeX:-.10},
 {id:'falesia',name:'Falésia',sub:'anterior',file:'modelos/Falesia-anterior.glb',img:'img/falesia.png',finish:'Modelo atual do jogo · referência fora das propostas',parts:false,eyeZ:.1355,eyeX:-.06},
]
let index=0
// ---------- cena ----------
const orbit=$('orbit'),renderer=new THREE.WebGLRenderer({antialias:true,alpha:true})
renderer.setPixelRatio(Math.min(2,devicePixelRatio));renderer.outputColorSpace=THREE.SRGBColorSpace
renderer.toneMapping=THREE.ACESFilmicToneMapping;renderer.toneMappingExposure=1.05;renderer.shadowMap.enabled=true;renderer.shadowMap.type=THREE.PCFSoftShadowMap
orbit.appendChild(renderer.domElement)
const scene=new THREE.Scene(),camera=new THREE.PerspectiveCamera(30,1,.005,50)
{ // estúdio para reflexos: sala clara com painéis
 const env=new THREE.Scene(),room=new THREE.Mesh(new THREE.BoxGeometry(10,6,10),new THREE.MeshBasicMaterial({color:0x8d9490,side:THREE.BackSide}));env.add(room)
 for(const [x,y,z,w,h,c] of [[0,2.9,0,6,.2,6],[-4.9,1,0,.2,3,3],[4.9,1.5,2,.2,2,2.5],[0,1,-4.9,4,2,2]]){
  const m=new THREE.Mesh(new THREE.BoxGeometry(w,h,.2),new THREE.MeshBasicMaterial({color:new THREE.Color(c,c,c)}));m.position.set(x,y,z);if(Math.abs(x)>4)m.rotation.y=Math.PI/2;if(y>2.5)m.rotation.x=Math.PI/2;env.add(m)}
 const pm=new THREE.PMREMGenerator(renderer);scene.environment=pm.fromScene(env,.04).texture
}
const key=new THREE.DirectionalLight(0xffffff,1.6);key.position.set(.6,2.2,-1.2);key.castShadow=true
key.shadow.mapSize.set(2048,2048);Object.assign(key.shadow.camera,{left:-.9,right:.9,top:.9,bottom:-.9,near:.1,far:5});key.shadow.radius=6;scene.add(key,key.target)
key.target.position.set(.26,0,0)
const floor=new THREE.Mesh(new THREE.PlaneGeometry(4,4),new THREE.ShadowMaterial({opacity:.16}));floor.rotation.x=-Math.PI/2;floor.position.y=-.16;floor.receiveShadow=true;scene.add(floor)
const rig=new THREE.Group();scene.add(rig)
const flash=new THREE.PointLight(0xffb070,0,1.5);rig.add(flash)
const flashSprite=new THREE.Mesh(new THREE.PlaneGeometry(.16,.07),new THREE.MeshBasicMaterial({color:0xffc27a,transparent:true,opacity:0,blending:THREE.AdditiveBlending,depthWrite:false}))
rig.add(flashSprite)
const guides=new THREE.Group();guides.visible=false;rig.add(guides)
const loader=new GLTFLoader(),models={}
function prepare(it,g){
 g.traverse(o=>{if(o.isMesh){o.castShadow=true;o.receiveShadow=true}})
 const m={root:g,body:null,mag:null,bolt:null}
 if(it.parts){
  m.body=g.getObjectByName('Crag_Body');m.mag=g.getObjectByName('Crag_Magazine');m.bolt=g.getObjectByName('Crag_Bolt')
  m.magHome=m.mag.position.clone();m.boltHome=m.bolt.position.clone()
  m.loose=m.mag.clone();m.loose.visible=false;scene.add(m.loose)
 }else{ // referencial antigo: rodado 180° e com o punho em (−22, 0, −6) cm
  const p=new THREE.Group();g.rotation.y=Math.PI;g.position.set(.22,.06,0);p.add(g);m.root=p
 }
 return m
}
function load(i){
 const it=ITEMS[i]
 if(models[it.id])return Promise.resolve(models[it.id])
 return new Promise((ok,bad)=>{const done=gl=>ok(models[it.id]=prepare(it,gl.scene));if(OFF.glb&&OFF.glb[it.file])loader.parse(ab(OFF.glb[it.file]),'',done,bad);else loader.load(it.file,done,undefined,bad)})
}
function buildGuides(){
 guides.clear()
 const dot=(p,c,r=.006)=>{const s=new THREE.Mesh(new THREE.SphereGeometry(r,16,10),new THREE.MeshBasicMaterial({color:c,depthTest:false}));s.position.set(...p);s.renderOrder=9;guides.add(s);return s}
 dot([0,0,0],0xef522b,.008);dot([.039,0,0],0x006f78)
 const it=ITEMS[index]
 const line=new THREE.Line(new THREE.BufferGeometry().setFromPoints([new THREE.Vector3(it.eyeX,it.eyeZ,0),new THREE.Vector3(1.2,it.eyeZ,0)]),new THREE.LineBasicMaterial({color:0x006f78,depthTest:false}))
 line.renderOrder=9;guides.add(line)
 const m=models[it.id]
 if(m&&m.bolt){const k=new THREE.Mesh(new THREE.SphereGeometry(.011,16,10),new THREE.MeshBasicMaterial({color:0xef522b,wireframe:true}));k.position.set(-.0072,-.0258,-.0652);k.visible=guides.visible;m.bolt.add(k);guides.userData.knob=k}
}
// ---------- vista ----------
let view={yaw:-.55,pitch:.2,dist:1.75,mode:'spin'},zoom=1,auto=false,drag=null
const target=new THREE.Vector3(.26,.05,0)
function place(){
 const it=ITEMS[index]
 if(view.mode==='eye'){camera.fov=24;camera.position.set(it.eyeX-.25/zoom,it.eyeZ,0);camera.lookAt(5,it.eyeZ,0)}
 else{
  camera.fov=30
  let yaw=view.yaw,pitch=view.pitch
  if(view.mode==='side'){yaw=Math.PI;pitch=.02}
  if(view.mode==='top'){yaw=Math.PI;pitch=1.5}
  const d=view.dist/zoom
  camera.position.set(target.x+d*Math.sin(yaw)*Math.cos(pitch),target.y+d*Math.sin(pitch),target.z+d*Math.cos(yaw)*Math.cos(pitch))
  camera.up.set(0,1,0);camera.lookAt(target)
 }
 camera.updateProjectionMatrix()
}
function resize(){const w=orbit.clientWidth,h=orbit.clientHeight;renderer.setSize(w,h,false);camera.aspect=w/h;view.dist=1.18*Math.max(1.3,1.9/camera.aspect);place()}
new ResizeObserver(resize).observe(orbit)
function styleView(k){view.mode=k;for(const b of ['spin','side','top','eye'])toggle(b,k===b);$('hint').lastElementChild.textContent=k==='eye'?'Mira pelo eixo da luneta':'Arrasta para rodar'}
function setZoom(z){zoom=clamp(z,.75,3);$('scale').textContent=Math.round(zoom*100)+'%';place()}
orbit.onpointerdown=e=>{if(e.button!==0)return;stopAuto();orbit.setPointerCapture(e.pointerId);drag={x:e.clientX,y:e.clientY,yaw:view.yaw,pitch:view.pitch}}
orbit.onpointermove=e=>{if(!drag)return;if(view.mode!=='spin')styleView('spin');view.yaw=drag.yaw-(e.clientX-drag.x)*.008;view.pitch=clamp(drag.pitch+(e.clientY-drag.y)*.006,-.6,1.45);place()}
orbit.onlostpointercapture=()=>drag=null
orbit.ondblclick=()=>setZoom(zoom===1?1.75:1)
orbit.onwheel=e=>{e.preventDefault();setZoom(zoom-Math.sign(e.deltaY)*.25)}
function stopAuto(){auto=false;toggle('play',false);$('play').innerHTML=svg('play')}
function autoplay(){if(auto)return stopAuto();if(view.mode!=='spin')styleView('spin');auto=true;toggle('play',true);$('play').innerHTML=svg('pause')}
for(const k of ['spin','side','top','eye'])$(k).onclick=()=>{stopAuto();styleView(k);setZoom(1)}
$('play').onclick=autoplay
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1)
$('guides').onclick=()=>{guides.visible=!guides.visible;if(guides.userData.knob)guides.userData.knob.visible=guides.visible;toggle('guides',guides.visible)}
function full(){const on=document.body.classList.toggle('full');$('full').innerHTML=svg(on?'exit':'full');setTimeout(resize,30)}
$('full').onclick=full
// ---------- coleção e faixa ----------
for(const parent of ['rail','grid'])ITEMS.forEach((it,i)=>{
 const b=document.createElement('button');b.className='item'
 b.innerHTML='<img draggable="false" alt="" src="'+it.img+'"><span>'+it.name+'<small>'+it.sub+'</small></span>'
 b.onclick=()=>{collection(false);select(i)};$(parent).appendChild(b)})
function collection(on){$('collection').hidden=!on;$('viewer').parentElement.hidden=on;$('rail').hidden=on;toggle('one',!on);toggle('all',on);if(!on)setTimeout(resize,20)}
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
async function select(i){
 index=(i+ITEMS.length)%ITEMS.length;const it=ITEMS[index]
 $('name').textContent=it.name;$('number').textContent=index?'Referência · anterior':'Estudo 01 · precisão';$('finish').textContent=it.finish
 $('download').href=it.file
 for(const p of ['rail','grid'])[...$(p).children].forEach((b,j)=>{b.classList.toggle('on',j===index);b.setAttribute('aria-pressed',String(j===index))})
 history.replaceState(null,'','#'+it.id)
 const m=await load(index)
 for(const k in models)rig.remove(models[k].root)
 rig.add(m.root);buildGuides();resetPose();if(playing||t>0)restart()
}
$('prev').onclick=()=>select(index-1);$('next').onclick=()=>select(index+1)

// ---------- som ----------
const ctx=new AudioContext(),master=ctx.createGain();master.connect(ctx.destination);master.gain.value=.8
let BANK=null;const buffers={}
const PROPS=[['direto','Direto','A'],['cinema','Cinema','S'],['rochedo','Rochedo','D'],['maresia','Maresia','F'],['aco','Aço','G'],['anterior','Anterior · jogo atual','H']]
const GEST=[['disparo','Disparo','1'],['ferrolho','Ferrolho','2'],['recarga','Recarga','3'],['vazio','Vazio','4'],['seq','Sequência','Q']]
const CONT=[['ar','Ar'],['personagem','Personagem'],['cabeca','Cabeça'],['corpo','Corpo'],['protecao','Proteção'],['parede','Parede'],['metal','Metal'],['madeira','Madeira'],['vidro','Vidro'],['pedra','Pedra'],['desconhecido','Desconhecido'],['chapa','Chapa'],['janela','Janela'],['pneu','Pneu'],['farol','Farol']]
const ISO=[['combinado','Combinado'],['arma','Só a arma'],['impacto','Só o impacto']]
const SPEEDS=[.5,.75,1,1.25]
let prop='direto',gesture='disparo',contact='parede',iso='combinado',speed=1,loop=false,match=true,muted=false
const IMPACT_DELAY=.11
async function buf(file){if(!buffers[file])buffers[file]=(OFF.wav&&OFF.wav[file]?Promise.resolve(ab(OFF.wav[file])):fetch(file).then(r=>r.arrayBuffer())).then(a=>ctx.decodeAudioData(a));return buffers[file]}
const gainFor=(m,target)=>match?Math.pow(10,(target-m.rms_db)/20):1
// Segmentos de um gesto: [{g, at}] e a duração total
function plan(){
 const seq=gesture==='seq'?['disparo','ferrolho','disparo','recarga']:[gesture]
 let at=0;const segs=[]
 for(const g of seq){const len=BANK.gestures[prop][g].seconds+(g==='disparo'&&contact!=='ar'?.05:0);segs.push({g,at,len});at+=len+(gesture==='seq'?.18:0)}
 return {segs,total:at}
}
function voices(p){ // fontes a tocar: {file, at, gain, kind}
 const out=[]
 for(const s of p.segs){
  const m=BANK.gestures[prop][s.g]
  if(iso!=='impacto'||s.g!=='disparo')out.push({file:m.file,at:s.at,gain:gainFor(m,-21),kind:'arma'})
  if(s.g==='disparo'&&contact!=='ar'&&iso!=='arma'){const c=BANK.contacts[contact];out.push({file:c.file,at:s.at+IMPACT_DELAY,gain:gainFor(c,-23)*.9,kind:'impacto'})}
 }
 return out
}
// ---------- reprodução sincronizada ----------
let playing=false,t=0,t0=0,live=[],current=null
async function start(from=0){
 stopAudio();await ctx.resume()
 current=plan();const vs=voices(current)
 const loaded=await Promise.all(vs.map(v=>buf(v.file)))
 const when=ctx.currentTime+.04
 vs.forEach((v,i)=>{const end=v.at+loaded[i].duration;if(end/1<=from)return
  const s=ctx.createBufferSource(),g=ctx.createGain();s.buffer=loaded[i];s.playbackRate.value=speed;g.gain.value=v.gain;s.connect(g).connect(master)
  const off=Math.max(0,from-v.at),delay=Math.max(0,v.at-from)/speed;s.start(when+delay,off);live.push(s)})
 t0=when-from/speed;playing=true;$('act').innerHTML=svg('pause')
}
function stopAudio(){for(const s of live)try{s.stop()}catch{}live=[]}
function pause(){if(!playing)return;t=now();stopAudio();playing=false;$('act').innerHTML=svg('play')}
const now=()=>playing?(ctx.currentTime-t0)*speed:t
function restart(){t=0;resetPose();start(0);drawWave()}
$('act').onclick=()=>{if(playing)pause();else{if(!current||t>=current.total)t=0;start(t)}}
$('again').onclick=restart
$('loopb').onclick=()=>{loop=!loop;toggle('loopb',loop)}
// ---------- poses ----------
function resetPose(){
 rig.position.set(0,0,0);rig.rotation.set(0,0,0);flash.intensity=0;flashSprite.material.opacity=0
 const m=models[ITEMS[index].id];if(!m||!m.mag)return
 m.mag.position.copy(m.magHome);m.mag.rotation.set(0,0,0);m.mag.visible=true;m.loose.visible=false
 m.bolt.position.copy(m.boltHome);m.bolt.rotation.set(0,0,0)
}
const MUZZLE=new THREE.Vector3(.86,.09,0)
function boltSet(m,angle,travel){m.bolt.rotation.x=angle*D;m.bolt.position.x=m.boltHome.x-travel}
// Ferrolho: levanta 65°, recua 9 cm (contacto em 0,104 s), avança e fecha (contacto em 0,271 s)
function boltCycle(m,s){
 let a=0,tr=0
 if(s<.05)a=65*S(0,.05,s)
 else if(s<.104){a=65;tr=.09*S(.05,.104,s)}
 else if(s<.19){a=65;tr=.09}
 else if(s<.25){a=65;tr=.09*(1-S(.19,.25,s))}
 else a=65*(1-S(.25,.271,s))
 boltSet(m,a,tr)
}
const RELOAD=1.49 // segundos ativos da recarga (marcas 8, 25, 29, 33 a 24 fps)
// Curvas da ReloadView da Falésia, convertidas de Unreal (cm) para glTF (m): (x,y,z)ue → (x,z,y)
function reloadPose(m,T){
 const P=m.magHome
 m.mag.visible=true;m.loose.visible=false
 if(T<.23){const k=S(.10,.23,T);m.mag.position.set(P.x+.01*k,P.y-.0342*k,P.z-.02*k);m.mag.rotation.set(0,0,-5*k*D)}
 else if(T<.43){m.mag.visible=false}
 else{
  const L=1-S(.43,.73,T),seat=S(.68,.73,T)-S(.73,.78,T)
  m.mag.position.set(P.x+.03*L,P.y+(-.21*L+.011*seat),P.z-.10*L);m.mag.rotation.set(9*L*D,6*L*D,-15*L*D)
 }
 const fall=T-.23
 if(fall>=0&&fall<.55){
  m.loose.visible=true;const base=m.root.matrixWorld
  const p=new THREE.Vector3(P.x+.01+.08*fall,P.y-.0342-.44*fall-4.75*fall*fall,P.z-.02-.26*fall)
  m.loose.position.copy(p.applyMatrix4(base));m.loose.rotation.set(153*fall*D,95*fall*D,(-5+210*fall)*D)
 }
 const sweep=S(.78,.86,T)-S(.89,.96,T)
 boltSet(m,65*clamp(sweep/.35),.09*clamp((sweep-.35)/.65))
}
function pose(time){
 const m=models[ITEMS[index].id];if(!current||!m)return
 rig.position.set(0,0,0);rig.rotation.set(0,0,0);flash.intensity=0;flashSprite.material.opacity=0
 let seg=current.segs[0]
 for(const s of current.segs)if(time>=s.at)seg=s
 const s=time-seg.at
 if(m.mag&&!(seg.g==='recarga'&&s>=0)){m.mag.position.copy(m.magHome);m.mag.rotation.set(0,0,0);m.mag.visible=true;m.loose.visible=false;boltSet(m,0,0)}
 if(seg.g==='disparo'){
  const k=s<.018?s/.018:Math.exp(-(s-.018)/.09)
  rig.position.x=-.032*k;rig.rotation.z=4.2*k*D
  const f=clamp(1-s/.05);flash.position.copy(MUZZLE);flash.intensity=f*4;flashSprite.position.copy(MUZZLE).add(new THREE.Vector3(.07,0,0));flashSprite.material.opacity=f*.95
  flashSprite.quaternion.copy(camera.quaternion)
 }else if(seg.g==='vazio'){rig.rotation.z=.25*D*clamp(1-s/.08)}
 else if(seg.g==='ferrolho'&&m.bolt)boltCycle(m,s)
 else if(seg.g==='recarga'){
  if(m.mag)reloadPose(m,clamp(s/RELOAD,0,1.2))
  else rig.rotation.x=-6*D*Math.sin(Math.PI*clamp(s/RELOAD))**2
 }
}
// ---------- linha de tempo e formas de onda ----------
const tl=$('tl'),tg=tl.getContext('2d');let wave=null
async function mixWave(p,vs){
 const N=704,peaks=new Float32Array(N)
 const loaded=await Promise.all(vs.map(v=>buf(v.file)))
 vs.forEach((v,i)=>{const d=loaded[i].getChannelData(0),sr=loaded[i].sampleRate
  for(let j=0;j<d.length;j+=8){const x=Math.floor((v.at+j/sr)/p.total*N);if(x<N)peaks[x]=Math.max(peaks[x],Math.abs(d[j]*v.gain))}})
 return peaks
}
async function drawWave(){
 if(!BANK)return
 const p=plan(),vs=voices(p);current=current||p
 const peaks=await mixWave(p,vs),imp=new Float32Array(704)
 if(iso!=='arma'&&contact!=='ar'){const pi=await mixWave(p,vs.filter(v=>v.kind==='impacto'));imp.set(pi)}
 wave={p,peaks,imp};drawProps()
}
function paint(){
 const W=tl.width,H=tl.height;tg.clearRect(0,0,W,H)
 if(!wave)return
 const {p,peaks,imp}=wave,mid=H*.55,top=Math.max(.05,...peaks)
 tg.fillStyle='#1a2224'
 for(let x=0;x<704;x++){const h=peaks[x]/top*mid*.86;tg.fillRect(x,mid-h,1,h*2)}
 tg.fillStyle='#ef522bcc'
 for(let x=0;x<704;x++){if(!imp[x])continue;const h=imp[x]/top*mid*.86;tg.fillRect(x,mid-h,1,h*2)}
 tg.font='600 18px Consolas';tg.textBaseline='top'
 for(const s of p.segs){
  const x0=s.at/p.total*W;tg.fillStyle='#50605e';tg.fillText(GEST.find(g=>g[0]===s.g)[1],x0+4,4)
  for(const mk of BANK.marks[s.g]){const x=(s.at+mk)/p.total*W;tg.fillStyle='#006f78';tg.fillRect(x-1,22,2,H-22);tg.beginPath();tg.moveTo(x-6,22);tg.lineTo(x+6,22);tg.lineTo(x,32);tg.fill()}
  if(s.g==='disparo'&&contact!=='ar'){const x=(s.at+IMPACT_DELAY)/p.total*W;tg.fillStyle='#ef522b';tg.fillRect(x-1,22,2,H-22)}
 }
 const x=clamp(now()/p.total)*W;tg.fillStyle='#ef522b';tg.fillRect(x-1.5,0,3,H)
}
tl.onclick=e=>{if(!wave)return;const r=tl.getBoundingClientRect(),f=(e.clientX-r.left)/r.width;t=f*wave.p.total;current=wave.p;if(playing)start(t);else{pose(t)}}
async function drawProps(){
 const g=gesture==='seq'?'disparo':gesture
 for(const [id] of PROPS){
  const c=document.querySelector('#props [data-p="'+id+'"] canvas');if(!c)continue
  const m=BANK.gestures[id][g],b=await buf(m.file),d=b.getChannelData(0),x=c.getContext('2d'),W=c.width,H=c.height,k=gainFor(m,-21)
  x.clearRect(0,0,W,H);x.fillStyle=id===prop?'#ef522b':'#1a2224'
  for(let i=0;i<W;i++){let v=0;const a=Math.floor(i/W*d.length),z=Math.floor((i+1)/W*d.length);for(let j=a;j<z;j+=4)v=Math.max(v,Math.abs(d[j]));const h=Math.min(H/2,v*k*H*.9);x.fillRect(i,H/2-h,1,h*2)}
 }
}
// ---------- painel ----------
function chips(el,list,cur,on,kb=true){$(el).innerHTML='';for(const [id,label,k] of list){const b=document.createElement('button');b.dataset.v=id;b.innerHTML=label+(kb&&k?' <kbd>'+k+'</kbd>':'');b.onclick=()=>on(id);$(el).appendChild(b)}mark(el,cur)}
function mark(el,cur){[...$(el).children].forEach(b=>toggle(b,b.dataset.v===cur))}
function setGesture(g){gesture=g;mark('gestures',g);$('contactbox').style.opacity=(g==='disparo'||g==='seq')?1:.45;links();restart()}
function setProp(p){prop=p;[...$('props').children].forEach(b=>toggle(b,b.dataset.p===p));links();restart()}
function setContact(c){contact=c;mark('contacts',c);restart()}
function setIso(v){iso=v;mark('isolate',v);restart()}
function links(){const g=gesture==='seq'?'disparo':gesture,f=BANK.gestures[prop][g].file;$('wavlink').href=f;$('wavlink2').href=f}
$('speeds').innerHTML=SPEEDS.map(s=>'<button data-s="'+s+'">'+String(s).replace('.',',')+'×</button>').join('')
;[...$('speeds').children].forEach(b=>b.onclick=()=>{speed=+b.dataset.s;[...$('speeds').children].forEach(x=>toggle(x,x===b));if(playing)start(now())})
toggle(document.querySelector('[data-s="1"]'),true)
$('volume').oninput=e=>{master.gain.value=muted?0:+e.target.value}
$('mute').onclick=()=>{muted=!muted;toggle('mute',muted);master.gain.value=muted?0:+$('volume').value}
$('match').onclick=()=>{match=!match;toggle('match',match);restart()}
$('srcnote').innerHTML='<b>Direto aprovado em todos os gestos (18/12).</b> Disparo: tomada A do ElevenLabs (SFX v3, 18/12); o Anterior mantém o Estalo atual da Falésia. Recarga e ferrolho: Direto 06 aprovado (05-falesia, marcas 8 · 25 · 29 · 33). Vazio: toque do fecho recortado do Direto 06. Rochedo, Maresia e Aço são interpretações para comparar. Os contactos Pedra, Desconhecido, Chapa, Janela, Pneu, Farol e Proteção são derivações não aprovadas; os restantes são Estalo e Polpa aprovados.'
// ---------- teclado ----------
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||e.target.tagName==='INPUT')return
 const k=e.key.toLowerCase()
 if(e.key==='Escape'){if(document.body.classList.contains('full'))full();else if(!$('collection').hidden)collection(false);return}
 if(!$('collection').hidden)return
 const g=GEST.find(x=>x[2].toLowerCase()===k);if(g){setGesture(g[0]);return}
 const p=PROPS.find(x=>x[2].toLowerCase()===k);if(p){setProp(p[0]);return}
 if(e.code==='Space'){e.preventDefault();$('act').click()}
 else if(e.key==='Enter'&&!e.target.closest('button,a'))restart()
 else if(k==='l')$('loopb').click()
 else if(k==='c'){const i=CONT.findIndex(c=>c[0]===contact);setContact(CONT[(i+(e.shiftKey?-1:1)+CONT.length)%CONT.length][0])}
 else if(k==='i'){const i=ISO.findIndex(c=>c[0]===iso);setIso(ISO[(i+1)%ISO.length][0])}
 else if(k==='m')$('mute').click()
 else if(k==='n')$('match').click()
 else if(k==='r')autoplay()
 else if(k==='u')$('guides').click()
 else if(k==='x')full()
 else if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();select(index+(e.key==='ArrowRight'?1:-1))}
 else if(e.key==='+'||e.key==='-')setZoom(zoom+(e.key==='+'?.25:-.25))
}
// ---------- ciclo ----------
let last=performance.now()
function frame(ms){
 const dt=(ms-last)/1000;last=ms
 if(auto){view.yaw-=dt*.45;place()}
 if(current){
  let time=now()
  if(playing&&time>=current.total+.15){if(loop){start(0);time=0}else{pause();t=current.total;time=t}}
  pose(time);$('clock').textContent=time.toFixed(2).replace('.',',')+' s / '+current.total.toFixed(2).replace('.',',')+' s'
 }
 if(view.mode==='side'||view.mode==='top'||view.mode==='eye')place()
 renderer.render(scene,camera);paint();requestAnimationFrame(frame)
}
// ---------- arranque ----------
;(async()=>{
BANK=OFF.bank||await fetch('audio/banco.json').then(r=>r.json())
chips('gestures',GEST,gesture,setGesture)
$('props').innerHTML=PROPS.map(([id,l,k])=>'<button data-p="'+id+'"'+(id==='anterior'?' class="ref"':'')+'><span>'+l+'<kbd>'+k+'</kbd></span><canvas width="300" height="52"></canvas></button>').join('')
;[...$('props').children].forEach(b=>b.onclick=()=>setProp(b.dataset.p));toggle(document.querySelector('[data-p="direto"]'),true)
chips('contacts',CONT,contact,setContact,false);chips('isolate',ISO,iso,setIso,false)
links();resize()
await select(Math.max(0,ITEMS.findIndex(i=>i.id===location.hash.slice(1))))
current=plan();drawWave();requestAnimationFrame(frame)
window.__crag={get state(){return {prop,gesture,contact,iso,speed,playing,t:now(),models:Object.keys(models),total:current&&current.total}}}
})()
