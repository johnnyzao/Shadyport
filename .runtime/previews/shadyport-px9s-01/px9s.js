// Shadyport · PX9-S 01 · preview com ações (base Estaleiro 07, só Chrome de desktop).
import * as T from 'three'
import {GLTFLoader} from './loaders/GLTFLoader.js'
const $=id=>document.getElementById(id)
const shapes={replay:'M3 11a9 9 0 1 1 3 8M3 4v7h7',box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10',grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'}
const svg=k=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(e=>e.insertAdjacentHTML('afterbegin',svg(e.dataset.icon)))
const V=(...x)=>new T.Vector3(...x),Q=()=>new T.Quaternion()
const params=new URLSearchParams(location.search)

// ---------------------------------------------------------------- cena
const canvas=$('screen'),main=$('viewer')
const renderer=new T.WebGLRenderer({canvas,antialias:true,alpha:true,preserveDrawingBuffer:true})
renderer.setPixelRatio(Math.min(2,devicePixelRatio));renderer.outputColorSpace=T.SRGBColorSpace;renderer.toneMapping=T.ACESFilmicToneMapping;renderer.toneMappingExposure=1.05
const scene=new T.Scene(),camera=new T.PerspectiveCamera(30,1,.01,50)
scene.add(new T.HemisphereLight(0xfffaf0,0xb8c2c6,1.6))
for(const [x,y,z,k] of [[2,4,3,2.4],[-3,2,-2,1.4],[0,-2,2,.5]]){const l=new T.DirectionalLight(0xfff6ea,k);l.position.set(x,y,z);scene.add(l)}
const pmrem=new T.PMREMGenerator(renderer)
{const env=new T.Scene();env.add(new T.Mesh(new T.SphereGeometry(5,24,12),new T.MeshBasicMaterial({color:0xdfe4df,side:T.BackSide})))
 const strip=new T.Mesh(new T.PlaneGeometry(6,1.2),new T.MeshBasicMaterial({color:0xffffff}));strip.position.set(0,3,0);strip.rotation.x=Math.PI/2;env.add(strip)
 scene.environment=pmrem.fromScene(env,.04).texture}
const floor=new T.GridHelper(4,80,0x69756f,0x79867f);floor.material.transparent=true;floor.material.opacity=.12;scene.add(floor)

// ---------------------------------------------------------------- dados
const load=url=>new GLTFLoader().loadAsync(url)
const [px9sG,previousG,ladraoG,pist,man]=await Promise.all([load('modelos/SM_PX9S.glb'),load('modelos/PX9S_atual.glb'),load('modelos/Ladrao.glb'),
 fetch('modelos/pistola.json').then(r=>r.json()),fetch('som/manifesto.json').then(r=>r.json())])
$('loading').remove()

// UE (cm, X à frente, Z para cima) -> three (m, Y para cima), como no Gesto 11.
const vector=([x,y,z])=>V(x,z,y).multiplyScalar(.01)
const rotation=(a,i=0)=>Q().set(-a[i],-a[i+2],-a[i+1],a[i+3]).normalize()
// O GLB (cano em -X, Y para cima) entra no referencial do item (UE) com 180° em Y.
const GLB_TO_ITEM=Q().setFromAxisAngle(V(0,1,0),Math.PI)

function parts(root){const out={};root.traverse(o=>{if(o.isMesh){const k=(o.name.match(/(Body|Slide|Suppressor|Mag)/)||[])[1];if(k)out[k]=o}});return out}
const px9sParts=parts(px9sG.scene)
for(const m of Object.values(px9sParts)){m.material.envMapIntensity=.9}
// Ponto da palma da PX9-S no espaço do modelo (cm UE): -Estaleiro::Designs[1].Centre.
const PX9S_SOCKET=[-15,0,-3]
const SPEC={dx:0,dz:0,pitch:0}   // ajuste extra da pega (cm UE e graus) para ensaios; o pivot do SM_PX9S.glb já é a palma escolhida no ensaio ?ensaio=pegas (ver HANDOFF.md)
function px9sInItem(spec=SPEC){
 const g=new T.Group(),inner=px9sG.scene.clone(true)
 inner.quaternion.copy(GLB_TO_ITEM);g.add(inner)
 const pivot=new T.Group();pivot.add(g)
 pivot.position.copy(vector([PX9S_SOCKET[0]+spec.dx,0,PX9S_SOCKET[2]+spec.dz]))
 pivot.quaternion.setFromAxisAngle(V(0,0,1),T.MathUtils.degToRad(spec.pitch))
 return {root:pivot,parts:parts(inner)}
}
function previousInItem(){const g=previousG.scene.clone(true);g.quaternion.copy(GLB_TO_ITEM);const r=new T.Group();r.add(g);return r}

// ---------------------------------------------------------------- personagem
const rig=ladraoG.scene;rig.updateMatrixWorld(true)
const bones={},pos=o=>o.getWorldPosition(V()),quat=o=>o.getWorldQuaternion(Q())
rig.traverse(o=>{if(o.isBone)bones[o.name]={o,q:quat(o),p:pos(o),local:o.quaternion.clone()}})
rig.traverse(o=>{if(o.isMesh){o.frustumCulled=false;if(o.material)o.material.envMapIntensity=.6}})
const channels=Object.keys(pist.bind).filter(n=>bones[n]&&!/^(thigh|calf|pelvis)/.test(n))
const inv=Object.fromEntries(channels.map(n=>[n,rotation(pist.bind[n]).invert()]))
function orient(n,q){const b=bones[n];b.o.quaternion.copy(quat(b.o.parent).invert().multiply(q).multiply(b.q))}
const decodeCache=new WeakMap()
function decoded(f){if(decodeCache.has(f))return decodeCache.get(f);const q={};for(const n of channels)q[n]=rotation(f.bones[n]).multiply(inv[n]).normalize()
 const d={q,visible:f.visible,parts:f.parts};decodeCache.set(f,d);return d}
function sampleClip(rows,t){
 const end=rows.at(-1).time,x=Math.min(1,Math.max(0,t/end))*(rows.length-1),i=Math.min(rows.length-2,Math.floor(x)),u=x-i
 const a=decoded(rows[i]),b=decoded(rows[i+1]),q={}
 for(const n of channels)q[n]=a.q[n].clone().slerp(b.q[n],u)
 const pa=rows[i].parts,pb=rows[i+1].parts,partsOut={}
 for(const k of Object.keys(u<.5?pa:pb)){const A=pa[k],B=pb[k];if(A&&B)partsOut[k]=[vector(A).lerp(vector(B),u),rotation(A,3).slerp(rotation(B,3),u)];else{const C=A||B;partsOut[k]=[vector(C),rotation(C,3)]}}
 return {q,visible:(u<.5?a:b).visible,parts:partsOut}
}
function poseRig(p){for(const n of channels)orient(n,p.q[n]);rig.updateMatrixWorld(true)}
const hand=bones.hand_r
const itemGroup=new T.Group()
function placeItem(){
 const delta=quat(hand.o).multiply(hand.q.clone().invert()).normalize(),wrist=delta.multiply(rotation(pist.bind.hand_r))
 itemGroup.position.copy(pos(hand.o)).add(vector(pist.grip).applyQuaternion(wrist))
 itemGroup.quaternion.copy(wrist).multiply(rotation(pist.grip,3));itemGroup.updateMatrixWorld(true)
}

// ---------------------------------------------------------------- variantes
const held=px9sInItem(),heldPrevious=previousInItem();heldPrevious.visible=false
itemGroup.add(held.root,heldPrevious)
// Carregadores que seguem as peças da recarga da PX9-S (Piece_2 entra, Piece_3 sai e cai).
const magNodes={}
for(const k of ['SM_PX9S_Piece_2','SM_PX9S_Piece_3']){const n=new T.Group(),m=px9sInItem();for(const [p,o] of Object.entries(m.parts))o.visible=p==='Mag';n.add(m.root);n.visible=false;itemGroup.add(n);magNodes[k]=n}
const charRoot=new T.Group();charRoot.add(rig,itemGroup)
const solo=new T.Group(),soloPX9S=px9sG.scene.clone(true),soloPrevious=previousG.scene.clone(true),ghost=previousG.scene.clone(true)
const soloParts=parts(soloPX9S)
ghost.traverse(o=>{if(o.isMesh){o.material=new T.MeshBasicMaterial({color:0xef522b,transparent:true,opacity:.22,depthWrite:false})}})
solo.add(soloPX9S,soloPrevious,ghost);scene.add(solo,charRoot)
// Fantasma da PX9-S alinhado pelo ponto da palma: o pivot da PX9-S é a palma, o da PX9-S o centro.
// Palma da PX9-S no GLB (cano em -X) = (+15, -3) cm; o pivot da PX9-S já é a palma.
// Com o ajuste SPEC, a palma da PX9-S fica em pivot - (dx, dz) cm (UE) = (+dx, -dz) no GLB.
ghost.position.set(-.15+SPEC.dx*.01,.03-SPEC.dz*.01,0)
// Centra a PX9-S no visor (caixa: -4,66…32,46 cm à frente da palma, -6,05…11,45 cm de altura).
solo.position.set(.159,-.002,0);soloPrevious.position.set(-.159,.002,0)

const variants=[
 {id:'px9s',name:'PX9-S',tag:'Nova',finish:'USP com silenciador · Tripo + Blender · 16 032 triângulos · 37,0 × 17,4 × 4,6 cm',mode:'solo'},
 {id:'pecas',name:'Peças',tag:'4 peças',finish:'Corpo, corrediça, silenciador e talão do carregador separados, com o mesmo pivot na palma',mode:'solo'},
 {id:'mao',name:'Na mão',tag:'Ladrão',finish:'Captura Unreal da PX9-S (sacar, baixa, mira, recarga) com a PX9-S no ponto da palma',mode:'char'},
 {id:'comparar',name:'Comparar',tag:'Fantasma',finish:'PX9-S sobre a PX9-S atual, alinhadas pelo ponto da palma (HandGrip_R)',mode:'solo'},
 {id:'px9s-anterior',name:'PX9-S',tag:'Atual',finish:'Modelo atual do jogo, para referência · 44,2 × 21,9 × 5,5 cm',mode:'solo'},
]
let current=0,yaw=-.6,pitch=.12,zoom=1,auto=false,view='spin'
function frameFor(v){return v.mode==='char'?{target:V(0,1.18,0),dist:2.5}:{target:V(0,.0,0),dist:.95}}
function setVariant(i){
 current=(i+variants.length)%variants.length;const v=variants[current]
 $('number').textContent=String(current+1).padStart(2,'0')+' / '+String(variants.length).padStart(2,'0')+' · '+v.tag
 $('name').textContent=v.name;$('finish').textContent=v.finish
 solo.visible=v.mode==='solo';charRoot.visible=v.mode==='char';floor.visible=v.mode==='char'
 soloPX9S.visible=['px9s','pecas','comparar'].includes(v.id);soloPrevious.visible=v.id==='px9s-anterior';ghost.visible=v.id==='comparar'
 document.querySelectorAll('.item').forEach((e,k)=>e.classList.toggle('on',k%variants.length===current))
 if(location.hash!=='#'+v.id)history.replaceState(null,'',location.pathname+location.search+'#'+v.id)
 explode=v.id==='pecas'?1:0
}
let explode=0,explodeNow=0
$('prev').onclick=()=>setVariant(current-1);$('next').onclick=()=>setVariant(current+1)

// ---------------------------------------------------------------- câmara
const views={spin:()=>{},side:()=>{yaw=0;pitch=0},top:()=>{pitch=1.5}}
for(const k of ['spin','side','top'])$(k).onclick=()=>{view=k;views[k]();document.querySelectorAll('#views button').forEach(b=>b.classList.toggle('on',b.id===k))}
$('play').onclick=()=>{auto=!auto;$('play').classList.toggle('on',auto)}
const setZoom=z=>{zoom=T.MathUtils.clamp(z,.5,3);$('scale').textContent=Math.round(zoom*100)+'%'}
$('minus').onclick=()=>setZoom(zoom-.15);$('plus').onclick=()=>setZoom(zoom+.15);$('scale').onclick=()=>setZoom(1)
canvas.onwheel=e=>{e.preventDefault();setZoom(zoom-Math.sign(e.deltaY)*.1)}
canvas.onpointerdown=e=>canvas.setPointerCapture(e.pointerId)
canvas.onpointermove=e=>{if(canvas.hasPointerCapture(e.pointerId)){yaw-=e.movementX*.01;pitch=T.MathUtils.clamp(pitch+e.movementY*.01,-1.2,1.55)}}
$('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen()
document.addEventListener('fullscreenchange',()=>document.body.classList.toggle('full',!!document.fullscreenElement))

// ---------------------------------------------------------------- áudio
const ctx=new AudioContext(),master=ctx.createGain();master.connect(ctx.destination)
const buffers={}
async function buf(file){if(!buffers[file])buffers[file]=fetch(file).then(r=>r.arrayBuffer()).then(b=>ctx.decodeAudioData(b));return buffers[file]}
const PROPS=Object.keys(man.proposals),CONTACTS=[['ar','Ar'],['personagem','Personagem'],['cabeca','Cabeça'],['corpo','Corpo'],['protecao','Proteção'],['parede','Parede'],['metal','Metal'],['madeira','Madeira'],['vidro','Vidro'],['pedra','Pedra'],['desconhecido','Desconhecido'],['chapa','Chapa'],['janela','Janela'],['pneu','Pneu'],['farol','Farol']]
let prop='direto',contact='parede',isolate=false,match=true,muted=false,volume=.8
const TARGET=-23,IMPACT_DELAY=.05
const entry=(p,kind)=>p==='anterior'?man.reference[kind]:man.proposals[p][kind]
function gainFor(info){return match&&info?Math.pow(10,(TARGET-info.lufs)/20):1}
let voices=[]
function stopAudio(){for(const v of voices)try{v.stop()}catch{};voices=[]}
async function playAt(file,info,when,offset,rate){
 const b=await buf(file),s=ctx.createBufferSource(),g=ctx.createGain()
 s.buffer=b;s.playbackRate.value=rate;g.gain.value=gainFor(info);s.connect(g).connect(master)
 const start=ctx.currentTime+Math.max(0,when);s.start(start,Math.max(0,offset));voices.push(s)
}
function updateMaster(){master.gain.value=muted?0:volume}

// ---------------------------------------------------------------- ações
// Cada ação: duração, sons (ficheiro, início em s) e o que se mexe.
const SHOT_MARKS=[0,.021,.068],RELOAD_MARKS=[5/24,16/24]
function actionSounds(id){
 const out=[]
 if(id==='disparo'){
  const s=entry(prop,'shot');if(!isolate)out.push([s,0])
  if(contact!=='ar'){const im=man.impacts[contact];out.push([im,IMPACT_DELAY])}
 }else if(id==='vazio'){const s=entry(prop==='anterior'?'direto':prop,'dry');out.push([s,0])}
 else if(id==='recarga'){out.push([entry(prop,'reload'),0])}
 return out
}
const ACTIONS=[
 {id:'disparo',name:'Disparo',key:'1',dur:.6,clip:'aim'},
 {id:'vazio',name:'Disparo a vazio',key:'2',dur:.45,clip:'aim'},
 {id:'recarga',name:'Recarga',key:'3',dur:pist.clips.reload.at(-1).time+.15,clip:'reload'},
 {id:'sacar',name:'Sacar',key:'4',dur:pist.clips.draw.at(-1).time+.1,clip:'draw'},
]
let action=ACTIONS[0],seq=false,seqIndex=0,playing=false,looping=false,speed=1,time=0,lastNow=0
function chips(host,items,on,click){host.innerHTML='';for(const it of items){const b=document.createElement('button');b.innerHTML=it.html;b.className=(it.cls||'')+(on(it)?' on':'');b.onclick=()=>click(it);b.title=it.title||'';host.appendChild(b)}}
function renderActions(){chips($('actions'),[...ACTIONS.map(a=>({html:a.name+' <kbd>'+a.key+'</kbd>',a})),{html:'Sequência <kbd>S</kbd>',seq:true}],
 it=>it.seq?seq:(!seq&&it.a===action),it=>{if(it.seq){seq=true;seqIndex=0;action=ACTIONS[0]}else{seq=false;action=it.a}renderActions();start()})}
function renderProps(){
 const keys='QWERT'
 chips($('proposals'),[...PROPS.map((p,i)=>({html:man.proposals[p].title+' <kbd>'+keys[i]+'</kbd>',p})),{html:'PX9-S atual <em>anterior</em> <kbd>Y</kbd>',p:'anterior',cls:'ref',title:'Disparo Estalo e recarga Direto 06 em uso hoje (fora das cinco propostas)'}],
  it=>it.p===prop,it=>{prop=it.p;renderProps();start()})
 const notes={direto:'Contacto próximo e seco: abafo curto, ferrolho a 21 ms e retorno a 68 ms. Recarga Direto 06 sem alterações.',cinema:'Mais grave e uma reflexão curta de sala. Recarga Cinema da seleção.',
  polpa:'Abafo húmido em primeiro plano e cauda abafada. Recarga Polpa da seleção.',trinco:'Ferrolho e cliques mais destacados, abafo mais leve. Recarga Trinco da seleção.',
  camurca:'Sopro amortecido, tecido à frente e fecho macio. Recarga Camurça da seleção.',anterior:'PX9-S atual: disparo Estalo (sem silenciador) e recarga Direto 06. O vazio usa o Direto.'}
 $('propnote').textContent=notes[prop]
 const ref=entry(prop,'shot'),r=entry(prop,'reload')
 $('wavlink').href=(action.id==='recarga'?r:action.id==='vazio'?entry(prop==='anterior'?'direto':prop,'dry'):ref).file
 $('levels').textContent='Disparo '+ref.lufs+' LUFS · recarga '+r.lufs+' LUFS'+(match?' → reproduzidos a '+TARGET+' LUFS':' · ganho de origem')
}
function renderContacts(){chips($('contacts'),CONTACTS.map(([k,n])=>({html:n+(man.impacts[k]?.approx?' <em>≈</em>':''),k,title:man.impacts[k]?.approx?'Aproximação a partir do banco aprovado: sem gravação própria':''})),it=>it.k===contact,it=>{contact=it.k;renderContacts();start()})
 $('isolate').classList.toggle('on',isolate);$('combined').classList.toggle('on',!isolate)}
$('isolate').onclick=()=>{isolate=true;renderContacts();start()};$('combined').onclick=()=>{isolate=false;renderContacts();start()}
$('mute').onclick=()=>{muted=!muted;$('mute').classList.toggle('on',muted);updateMaster()}
$('match').onclick=()=>{match=!match;$('match').classList.toggle('on',match);renderProps()}
$('volume').oninput=e=>{volume=+e.target.value;$('volread').textContent=Math.round(volume*100)+'%';updateMaster()}
$('speed').onchange=e=>{speed=+e.target.value;if(playing)start(time)}
$('loop').onclick=()=>{looping=!looping;$('loop').classList.toggle('on',looping)}
$('toggle').onclick=()=>playing?pause():start(time>=action.dur?0:time)
$('replay').onclick=()=>start(0)
$('timeline').oninput=e=>{pause();time=e.target.value/1000*action.dur;drawWave()}
$('wave').onclick=e=>{const r=e.target.getBoundingClientRect();start((e.clientX-r.left)/r.width*action.dur)}
function setToggle(){$('toggle').innerHTML=svg(playing?'pause':'play')}
async function start(t0=0){
 if(ctx.state!=='running')await ctx.resume()
 stopAudio();time=t0;playing=true;lastNow=performance.now();setToggle();renderProps()
 for(const [info,at] of actionSounds(action.id)){const off=time-at;playAt(info.file,info,-off/speed,off,speed)}
 waveCache=null;drawWave()
}
function pause(){playing=false;stopAudio();setToggle()}
function finish(){
 if(seq){seqIndex=(seqIndex+1)%ACTIONS.length;if(seqIndex||looping){action=ACTIONS[seqIndex];renderActions();start(0);return}action=ACTIONS[0];renderActions()}
 if(looping){start(0);return}
 playing=false;time=action.dur;setToggle()
}
// Forma de onda da combinação atual (desenhada a partir dos buffers decodificados).
let waveCache=null
async function drawWave(){
 const c=$('wave'),g=c.getContext('2d'),W=c.width,H=c.height
 if(!waveCache){
  const list=actionSounds(action.id),key=JSON.stringify([action.id,prop,contact,isolate,match])
  const sum=new Float32Array(W*2)
  for(const [info,at] of list){const b=await buf(info.file),d=b.getChannelData(0),k=gainFor(info)
   for(let i=0;i<d.length;i++){const x=Math.floor((at+i/b.sampleRate)/action.dur*W);if(x<0||x>=W)continue;const v=d[i]*k;if(v>sum[x*2])sum[x*2]=v;if(v<sum[x*2+1])sum[x*2+1]=v}}
  waveCache={sum,key}
 }
 g.clearRect(0,0,W,H);g.fillStyle='#1a2224';const s=waveCache.sum
 for(let x=0;x<W;x++){const a=Math.min(1,s[x*2]),b=Math.max(-1,s[x*2+1]);g.fillRect(x,H/2-a*H*.46,1,Math.max(1,(a-b)*H*.46))}
 const marks=action.id==='disparo'?SHOT_MARKS:action.id==='recarga'?RELOAD_MARKS:action.id==='vazio'?[.045]:[]
 g.fillStyle='#ef522b88';for(const m of marks)g.fillRect(m/action.dur*W,0,2,H)
 if(action.id==='disparo'&&contact!=='ar'){g.fillStyle='#006f7888';g.fillRect(IMPACT_DELAY/action.dur*W,0,2,H)}
 g.fillStyle='#ef522b';g.fillRect(time/action.dur*W,0,2,H)
 $('marks').textContent=marks.length?'contactos '+marks.map(m=>(m*1000|0)+' ms').join(' · '):''
}

// ---------------------------------------------------------------- animação dos objetos
function applyAction(dt){
 const v=variants[current],t=time
 // Corrediça: recua 2,4 cm até ao contacto do ferrolho e volta no retorno (21 e 68 ms).
 let slide=0
 if(action.id==='disparo'){slide=t<.021?t/.021:t<.068?1-(t-.021)/.047*.15:Math.max(0,.85-(t-.068)/.03*.85);slide=Math.max(0,Math.min(1,slide))}
 // No GLB o cano aponta para -X: recuar é +X (também dentro do item, que usa o GLB rodado).
 for(const set of [soloParts,held.parts])if(set.Slide)set.Slide.position.x=.024*slide
 // Vista explodida
 explodeNow+=(explode-explodeNow)*Math.min(1,dt*6)
 const e=explodeNow;if(soloParts.Slide){soloParts.Slide.position.y=.04*e;soloParts.Slide.position.x+= .03*e;soloParts.Mag.position.y=-.05*e;soloParts.Suppressor.position.x=-.05*e}
 if(v.mode!=='char')return
 // Personagem: pose da ação
 let pose
 const C=pist.clips
 if(action.id==='recarga')pose=sampleClip(C.reload,t)
 else if(action.id==='sacar')pose=sampleClip(C.draw,t)
 else pose=sampleClip(C.aim,.25)
 poseRig(pose);placeItem()
 const reloading=action.id==='recarga'&&t<C.reload.at(-1).time&&Object.keys(pose.parts).length
 held.parts.Mag.visible=!reloading
 for(const [k,n] of Object.entries(magNodes)){const p=pose.parts[k];n.visible=!!(reloading&&p);if(p){n.position.copy(p[0]);n.quaternion.copy(p[1])}}
 itemGroup.visible=action.id!=='sacar'||pose.visible!==false||t>.1
 // Recuo leve do pulso no disparo
 if(action.id==='disparo'){const k=Math.exp(-t/.06)*Math.min(1,t/.008);itemGroup.rotateZ(.06*k);itemGroup.position.y+=.004*k}
}

// ---------------------------------------------------------------- miniaturas e coleção
function thumb(i){
 const prev=current;setVariant(i);const f=frameFor(variants[i]);const w=renderer.domElement.width,h=renderer.domElement.height
 renderer.setSize(360,220,false);camera.aspect=360/220;camera.updateProjectionMatrix()
 time=i===2?.25:0;applyAction(1);explodeNow=explode
 const yaw0=-.5,dist=f.dist*(variants[i].mode==='char'?1.05:.9);camera.position.copy(f.target).add(V(Math.sin(yaw0)*dist*Math.cos(.1),Math.sin(.1)*dist,Math.cos(yaw0)*dist*Math.cos(.1)));camera.lookAt(f.target)
 renderer.render(scene,camera);const url=renderer.domElement.toDataURL('image/webp',.85)
 renderer.setSize(w,h,false);setVariant(prev);return url
}
const startHash=location.hash
const thumbs=variants.map((_,i)=>thumb(i))
function cards(host,big){host.innerHTML='';variants.forEach((v,i)=>{const b=document.createElement('button');b.className='item';b.innerHTML='<img alt="" src="'+thumbs[i]+'"><span>'+v.name+'<small>'+v.tag+'</small></span>'+(big?'<p>'+v.finish+'</p>':'');b.onclick=()=>{setVariant(i);show(true)};host.appendChild(b)})}
cards($('rail'),false);cards($('grid'),true)
function show(one){$('one').classList.toggle('on',one);$('all').classList.toggle('on',!one);$('viewer').parentElement.hidden=!one;$('rail').hidden=!one;$('collection').hidden=one}
$('one').onclick=()=>show(true);$('all').onclick=()=>show(false)

// ---------------------------------------------------------------- teclado
addEventListener('keydown',e=>{
 if(e.target.tagName==='INPUT'||e.target.tagName==='SELECT'||e.ctrlKey||e.metaKey)return
 const k=e.key.toLowerCase(),a=ACTIONS.find(x=>x.key===k)
 if(a){seq=false;action=a;renderActions();start()}
 else if(k==='s'){seq=true;seqIndex=0;action=ACTIONS[0];renderActions();start()}
 else if(k===' '){e.preventDefault();$('toggle').click()}
 else if(k==='enter')start(0)
 else if(k==='l')$('loop').click()
 else if('qwerty'.includes(k)&&k.length===1){prop=[...PROPS,'anterior']['qwerty'.indexOf(k)];renderProps();start()}
 else if(k==='c'){const i=CONTACTS.findIndex(c=>c[0]===contact);contact=CONTACTS[(i+1)%CONTACTS.length][0];renderContacts();start()}
 else if(k==='i'){isolate=!isolate;renderContacts();start()}
 else if(k==='m')$('mute').click()
 else if(k==='n')$('match').click()
 else if(k==='f')$('full').click()
 else if(k==='arrowleft')setVariant(current-1)
 else if(k==='arrowright')setVariant(current+1)
})

// ---------------------------------------------------------------- ciclo
function resize(){const r=main.getBoundingClientRect();renderer.setSize(r.width,r.height,false);camera.aspect=r.width/r.height;camera.updateProjectionMatrix()}
new ResizeObserver(resize).observe(main);resize()
let prevFrame=performance.now()
function frame(now){
 const dt=Math.min(.05,(now-prevFrame)/1000);prevFrame=now
 if(playing){time+=dt*speed;if(time>=action.dur){time=action.dur;finish()}}
 $('timeline').value=Math.round(time/action.dur*1000);$('clock').textContent=time.toFixed(3).replace('.',',')+' s · '+action.name
 if(playing)drawWave()
 applyAction(dt)
 if(auto&&view==='spin')yaw+=dt*.5
 const f=frameFor(variants[current]),dist=f.dist/zoom
 camera.position.copy(f.target).add(V(Math.sin(yaw)*Math.cos(pitch)*dist,Math.sin(pitch)*dist,Math.cos(yaw)*Math.cos(pitch)*dist));camera.lookAt(f.target)
 renderer.render(scene,camera);requestAnimationFrame(frame)
}
renderActions();renderProps();renderContacts();updateMaster()
const start0=variants.findIndex(v=>'#'+v.id===startHash);setVariant(start0<0?0:start0);show(true);drawWave()
addEventListener('hashchange',()=>{const i=variants.findIndex(v=>'#'+v.id===location.hash);if(i>=0&&i!==current)setVariant(i)})
requestAnimationFrame(frame)
window.__px9s={variants,px9sInItem,previousInItem,sampleClip,poseRig,placeItem,itemGroup,held,heldPrevious,rig,pist,bones,setVariant,get action(){return action},start,man}
if(params.get('ensaio')==='pegas')import('./ensaio.js').then(m=>m.run(window.__px9s))
