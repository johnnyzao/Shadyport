import * as T from 'three'
import {GLTFLoader} from './lib/loaders/GLTFLoader.js'
import * as R from './recarga.js'
const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',
 vol:'M4 9v6h4l5 4V5L8 9H4Zm12 0a4 4 0 0 1 0 6m2-9a8 8 0 0 1 0 12',mute:'M4 9v6h4l5 4V5L8 9H4Zm12 1 5 5m0-5-5 5',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'
}
const svg=k=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))
const fmt=s=>s.toFixed(2).replace('.',',')+' s'

// ---------- Dados
const VARIANTS=[
 {id:'basalt',name:'Basalt',sub:'Tambor 12',file:'modelos/Basalt.glb',thumb:'miniaturas/basalt.webp',finish:'Aço anodizado e polímero · tambor de 12 · Tripo + Blender',num:'Estudo 01 · nova'},
 {id:'anterior',name:'Basalto',sub:'Anterior',file:'modelos/Basalto_anterior.glb',thumb:'miniaturas/anterior.webp',finish:'Óxido e madeira · modelo em jogo até à integração',num:'Referência · em jogo'},
]
const ACTIONS=[
 {id:'disparo',name:'Disparar',contacts:true},{id:'vazio',name:'Disparo a vazio'},
 {id:'recarga',name:'Recarga'},{id:'recarga_vazio',name:'Recarga a vazio'},
 {id:'tambor_fora',name:'Tambor fora',drum:true},{id:'tambor_dentro',name:'Tambor dentro',drum:true},{id:'manivela',name:'Manivela',drum:true},
]
const PROPS=['direto','cinema','tambor','seco','mola']
const PROP_NOTE={direto:'Contacto próximo, sem prolongamento. Tomadas ElevenLabs escolhidas (disparo t3, tambor fora t1, dentro t2, manivela t2) nos tempos da Vaga do Direto 06.',
 cinema:'Mais peso grave e uma reflexão curta de sala.',tambor:'Interpretação nova: corpo oco do polímero a 320 Hz, agudos mais baixos.',
 seco:'Interpretação nova: caudas cortadas pelo envelope, ataque mais nítido.',mola:'Interpretação nova: toque secundário 16 ms depois, como a revisão 06 da Duna.',
 anterior:'Referência fora das cinco: Estalo e Direto 06 do Basalto atual (ferrolho, sem tambor).'}
const KEYS_P={q:'direto',w:'cinema',e:'tambor',r:'seco',t:'mola',a:'anterior'}
const LAYERS=[['comb','Combinado'],['shot','Só disparo'],['hit','Só impacto']]
// Dados embutidos em scripts clássicos (dados/*.js): a preview abre com duplo clique (file://), sem servidor.
const b64=s=>{const t=atob(s),u=new Uint8Array(t.length);for(let i=0;i<t.length;i++)u[i]=t.charCodeAt(i);return u.buffer}
const bank=window.BASALT_SOM.banco
const CONTACTS=Object.entries(bank.contactos).map(([id,c])=>({id,...c}))
const state={v:0,act:'recarga',prop:'direto',contact:'parede',layer:'comb',rate:1,loop:false,seq:false,vol:.8,muted:false,eq:true}

// ---------- Cena
const host=$('orbit'),renderer=new T.WebGLRenderer({antialias:true,alpha:true})
renderer.setPixelRatio(Math.min(2,devicePixelRatio));renderer.toneMapping=T.ACESFilmicToneMapping;renderer.toneMappingExposure=1.05
renderer.outputColorSpace=T.SRGBColorSpace;host.appendChild(renderer.domElement)
const scene=new T.Scene(),camera=new T.PerspectiveCamera(24,1,.05,50)
{ // Estúdio simples para os reflexos do metal: painéis emissivos num cubo escuro.
 const env=new T.Scene(),box=new T.Mesh(new T.BoxGeometry(10,10,10),new T.MeshBasicMaterial({color:0x6b726f,side:T.BackSide}));env.add(box)
 for(const [p,s,c] of [[[0,4.9,0],[6,.1,3],2.6],[[-4.9,1,0],[.1,3,5],1.4],[[4.9,1.5,2],[.1,2,3],1.8],[[0,1,4.9],[5,2,.1],1.1]]){
  const m=new T.Mesh(new T.BoxGeometry(...s),new T.MeshBasicMaterial({color:new T.Color(c,c,c)}));m.position.set(...p);env.add(m)}
 scene.environment=new T.PMREMGenerator(renderer).fromScene(env,.04).texture}
scene.add(new T.HemisphereLight(0xfffaf0,0x9aa4a3,.9))
const key=new T.DirectionalLight(0xfff4e6,2.2);key.position.set(1.5,3,2.5);scene.add(key)
const rim=new T.DirectionalLight(0xdfe9ff,1.1);rim.position.set(-2.5,1.5,-2);scene.add(rim)
const pivot=new T.Group(),kick=new T.Group();scene.add(pivot);pivot.add(kick)
const flash=new T.PointLight(0xffb36b,0,1.2);kick.add(flash)
const flashMesh=new T.Mesh(new T.SphereGeometry(.03,12,8),new T.MeshBasicMaterial({color:0xffc27a,transparent:true,opacity:0}));kick.add(flashMesh)
const loader=new GLTFLoader(),models={}
async function getModel(i){
 if(models[i])return models[i]
 const emb=window.BASALT_GLB&&window.BASALT_GLB[VARIANTS[i].file]
 const g=emb?await loader.parseAsync(b64(emb),''):await loader.loadAsync(VARIANTS[i].file),root=g.scene
 const box=new T.Box3().setFromObject(root),c=box.getCenter(new T.Vector3())
 const holder=new T.Group();root.position.sub(c);holder.add(root)
 const m={holder,size:box.getSize(new T.Vector3()),centre:c,min:box.min.clone(),
  body:root.getObjectByName('Basalt_Body'),drum:root.getObjectByName('Basalt_Drum'),knob:root.getObjectByName('Basalt_ChargingHandle')}
 if(m.drum){m.drumP=m.drum.position.clone();m.drumQ=m.drum.quaternion.clone();m.knobP=m.knob.position.clone()}
 // Ponta do cano (cano em -X): para o clarão.
 m.muzzle=new T.Vector3(box.min.x-c.x,0,0)
 {const pos=[];root.traverse(o=>{if(o.isMesh){o.geometry.computeBoundingBox()}});m.muzzle.y=(i===0?.0:.02)}
 models[i]=m;return m
}
let cur=null
const view={yaw:0,pitch:0,zoom:1,mode:'spin',spin:0}
function frame(){
 const w=host.clientWidth,h=host.clientHeight;renderer.setSize(w,h,false);camera.aspect=w/h
 const fit=1.25/(2*Math.tan(camera.fov*Math.PI/360))/Math.min(1,camera.aspect/1.6)
 const d=fit/view.zoom,p=view.mode==='top'?-89.9:view.pitch
 const r=p*Math.PI/180;camera.position.set(0,Math.sin(-r)*d,Math.cos(r)*d);camera.lookAt(0,0,0)
 camera.updateProjectionMatrix()}
window.onresize=frame

// ---------- Animação das peças
const D2R=Math.PI/180,g2n=([x,y,z])=>new T.Vector3(-x,z,y)
function poseParts(act,t){
 const m=cur;if(!m)return
 kick.position.set(0,0,0);kick.rotation.set(0,0,0);flash.intensity=0;flashMesh.material.opacity=0
 if(act==='disparo'){
  const k=t<0?0:t<.035?t/.035:Math.exp(-(t-.035)/.085)
  kick.position.x=.028*k;kick.rotation.z=-5*k*D2R
  const f=t>=0&&t<.045?1-t/.045:0;flash.intensity=6*f;flashMesh.material.opacity=f*.9
  flash.position.copy(m.muzzle).add(new T.Vector3(-.04,0,0));flashMesh.position.copy(flash.position);flashMesh.scale.setScalar(.6+f)
 }
 if(act==='vazio'){const k=t>.04&&t<.12?Math.sin((t-.04)/.08*Math.PI):0;kick.position.x=.002*k}
 if(!m.drum)return
 let T_=0,v='normal'
 if(act==='recarga')T_=t/R.ACTIVE
 else if(act==='recarga_vazio'){T_=t/R.ACTIVE;v='vazio'}
 else if(act==='tambor_fora')T_=Math.min(R.TIMING.normal.release-1e-3,.23+(t-.12)/R.ACTIVE)
 else if(act==='tambor_dentro')T_=Math.max(.5,.71+(t-.12)/R.ACTIVE)
 else if(act==='manivela'){T_=Math.max(.69,.75+(t-.08)/R.ACTIVE);v='vazio'}
 else T_=0
 T_=Math.max(0,Math.min(1,T_))
 const d=R.drum(T_,v),tm=R.TIMING[v]
 let p=d.p.slice(),r=d.r.slice()
 if(d.hidden){ // o tambor largado cai para fora do enquadramento
  const f=(T_-tm.release)/(tm.reappear-tm.release),s=f*.25
  p=[p[0]+.05*s,p[1]+.25*s,p[2]-4.9*s*s-.2*s];r=[r[0]-200*s,r[1]+60*s,r[2]+90*s]
 }
 if(act==='manivela'&&T_<.69)p=[0,0,0]
 m.drum.position.copy(m.drumP).add(g2n(p))
 const qy=new T.Quaternion().setFromAxisAngle(new T.Vector3(0,1,0),r[1]*D2R),qp=new T.Quaternion().setFromAxisAngle(new T.Vector3(0,0,1),r[0]*D2R),qr=new T.Quaternion().setFromAxisAngle(new T.Vector3(-1,0,0),r[2]*D2R)
 m.drum.quaternion.copy(qy.multiply(qp).multiply(qr)).multiply(m.drumQ)
 m.knob.position.copy(m.knobP).add(g2n([-R.KNOB.travel*R.knob(T_,v),0,0]))
}

// ---------- Áudio
let ctx=null,master=null,interacted=false
addEventListener('pointerdown',()=>interacted=true,{capture:true});addEventListener('keydown',()=>interacted=true,{capture:true})
const buffers={}
async function buf(rel){
 if(!ctx){ctx=new AudioContext();master=ctx.createGain();master.connect(ctx.destination)}
 const emb=window.BASALT_SOM.wav[rel]
 if(!buffers[rel])buffers[rel]=(emb?Promise.resolve(b64(emb)):fetch('som/'+rel).then(r=>r.arrayBuffer())).then(a=>ctx.decodeAudioData(a))
 return buffers[rel]}
const propEntry=()=>bank.propostas[state.prop]
const gestEntry=act=>propEntry().gestos[act]
const gain=l=>state.eq&&l!=null?Math.pow(10,(-20-l)/20):1
// Camadas de uma ação: [{rel,at,lufs,kind}]
function layers(act){
 const g=gestEntry(act);if(!g)return []
 const L=[]
 if(act==='disparo'){
  const c=bank.contactos[state.contact]
  if(state.layer!=='hit')L.push({rel:g.f,at:0,lufs:g.lufs,kind:'shot'})
  if(state.layer!=='shot'&&c&&c.f)L.push({rel:c.f,at:.045,lufs:state.layer==='hit'?c.lufs:g.lufs,kind:'hit'})
 }else L.push({rel:g.f,at:0,lufs:g.lufs,kind:'main'})
 return L}
const marksOf=act=>act==='recarga'?R.MARKS.normal.map(m=>m.t*R.ACTIVE):act==='recarga_vazio'?R.MARKS.vazio.map(m=>m.t*R.ACTIVE):
 act==='tambor_fora'||act==='tambor_dentro'?[.12]:act==='manivela'?[.08,.08+.11*R.ACTIVE/.9]:act==='vazio'?[.05]:act==='disparo'?[0,.045]:[]
let play=null // {t0, srcs, dur, act}
let clip={act:null,dur:1,L:[],bufs:[]}
async function load(act){
 const L=layers(act),bufs=await Promise.all(L.map(l=>buf(l.rel)))
 const dur=Math.max(.3,...L.map((l,i)=>l.at+bufs[i].duration))
 clip={act,dur,L,bufs};drawWave();$('tdur').textContent=fmt(dur);$('tmarks').textContent=marksOf(act).length+' contactos'
 return clip}
function stopAudio(){if(play){for(const s of play.srcs)try{s.stop()}catch{};play=null}}
let head=0
async function start(from=0){
 stopAudio();const c=await load(state.act);await ctx.resume()
 master.gain.value=state.muted?0:state.vol
 const now=ctx.currentTime+.03,srcs=[]
 c.L.forEach((l,i)=>{const s=ctx.createBufferSource();s.buffer=c.bufs[i];s.playbackRate.value=state.rate
  const g=ctx.createGain();g.gain.value=gain(l.lufs);s.connect(g).connect(master)
  const off=Math.max(0,from-l.at),when=now+Math.max(0,l.at-from)/state.rate
  if(off<c.bufs[i].duration){s.start(when,off);srcs.push(s)}})
 play={t0:now-from/state.rate,srcs,dur:c.dur,act:state.act};setPlaying(true)}
function setPlaying(on){$('go').classList.toggle('on',on)}
function pause(){if(play){head=(ctx.currentTime-play.t0)*state.rate;stopAudio()}setPlaying(false)}
function tick(){
 let t=head
 if(play){t=(ctx.currentTime-play.t0)*state.rate
  if(t>=play.dur){
   if(state.seq){const i=ACTIONS.findIndex(a=>a.id===state.act),list=avail();const n=list[(list.indexOf(ACTIONS[i])+1)%list.length];
    if(list.indexOf(ACTIONS[i])===list.length-1&&!state.loop){state.seq=false;$('seq').classList.remove('on');head=0;stopAudio();setPlaying(false)}
    else{selectAct(n.id,true)}}
   else if(state.loop)start(0)
   else{head=play.dur;stopAudio();setPlaying(false)}
   t=Math.min(t,clip.dur)}
  head=t}
 poseParts(state.act,play?t:head)
 if(view.mode==='spin'&&autoRot)view.yaw+=.35
 pivot.rotation.set(0,view.yaw*D2R,0);frame();renderer.render(scene,camera);drawHead(play?t:head)
 requestAnimationFrame(tick)}

// ---------- Forma de onda
const wave=$('wave'),wctx=wave.getContext('2d')
let waveImg=null
function drawWave(){
 const W=wave.width=wave.clientWidth*devicePixelRatio,H=wave.height=wave.clientHeight*devicePixelRatio
 wctx.clearRect(0,0,W,H);const col={shot:'#1a2224',hit:'#ef522b',main:'#1a2224'}
 clip.L.forEach((l,i)=>{const d=clip.bufs[i].getChannelData(0),sr=clip.bufs[i].sampleRate,g=gain(l.lufs)
  wctx.fillStyle=col[l.kind];wctx.globalAlpha=l.kind==='hit'?.75:.85
  for(let x=0;x<W;x++){const t0=x/W*clip.dur-l.at,t1=(x+1)/W*clip.dur-l.at;if(t1<0||t0>clip.bufs[i].duration)continue
   let mx=0;for(let k=Math.max(0,Math.floor(t0*sr));k<Math.min(d.length,Math.floor(t1*sr));k+=4)mx=Math.max(mx,Math.abs(d[k]))
   const h=Math.min(1,mx*g*1.6)*H*.46;wctx.fillRect(x,H/2-h,1,2*h||1)}})
 wctx.globalAlpha=1;wctx.fillStyle='#006f78'
 for(const m of marksOf(clip.act))wctx.fillRect(m/clip.dur*W-1,0,2,H*.18)
 waveImg=wctx.getImageData(0,0,W,H)}
function drawHead(t){if(!waveImg)return;wctx.putImageData(waveImg,0,0);const W=wave.width,H=wave.height
 wctx.fillStyle='#ef522b';wctx.fillRect(Math.min(W-2,t/clip.dur*W),0,2,H);$('tnow').textContent=fmt(t)}
wave.onpointerdown=e=>{const r=wave.getBoundingClientRect(),t=(e.clientX-r.left)/r.width*clip.dur;head=t;if(play)start(t)}

// ---------- Interface
function chips(id,list,on,click,extra){const el=$(id);el.innerHTML='';for(const it of list){const b=document.createElement('button');b.innerHTML=it.label+(it.kbd?' <kbd>'+it.kbd+'</kbd>':'');b.dataset.id=it.id;if(it.prov)b.classList.add('prov');if(it.cls)b.classList.add(it.cls);if(it.title)b.title=it.title;b.onclick=()=>click(it.id);el.appendChild(b)}mark(id,on)}
function mark(id,on){for(const b of $(id).children){b.classList.toggle('on',b.dataset.id===on);b.setAttribute('aria-pressed',String(b.dataset.id===on))}}
const avail=()=>ACTIONS.filter(a=>!(state.v===1&&(a.drum||!bank.propostas.anterior.gestos[a.id]&&state.prop==='anterior')))
function renderActs(){chips('actions',ACTIONS.map((a,i)=>({id:a.id,label:a.name,kbd:String(i+1)})),state.act,id=>selectAct(id,true))
 for(const b of $('actions').children){const a=ACTIONS.find(x=>x.id===b.dataset.id);b.disabled=!gestEntry(a.id)||(state.v===1&&a.drum)}
 $('contactBox').hidden=state.act!=='disparo'}
function selectAct(id,auto){state.act=id;head=0;renderActs();updateLinks();load(id).then(()=>{if(auto)start(0)})}
function selectProp(id){state.prop=id;mark('props',id);$('propNote').textContent=PROP_NOTE[id]
 if(!gestEntry(state.act))state.act='recarga';renderActs();updateLinks()
 // Mesma ação, mesmo objeto, contacto e variação: repete desde o início para comparar.
 load(state.act).then(()=>{if(interacted)start(0)})}
function selectContact(id){state.contact=id;mark('contacts',id);if(state.act==='disparo')load('disparo').then(()=>{if(interacted)start(0)})}
function updateLinks(){
 const g=gestEntry(state.act),el=$('dls');el.innerHTML=''
 const add=(href,label,title)=>{const a=document.createElement('a');a.href=href;a.download='';a.innerHTML=svg('down')+'<span>'+label+'</span>';a.title=title||label;el.appendChild(a)}
 if(g)add('som/'+g.f,'WAV · '+propEntry().nome,'Gesto atual na proposta selecionada (PCM 16 bits, mono, 48 kHz)')
 if(state.act==='disparo'&&bank.contactos[state.contact].f)add('som/'+bank.contactos[state.contact].f,'WAV · '+bank.contactos[state.contact].nome)
 add('som/creditos.txt','Créditos');add('som/Basalt-Som-Propostas.zip','Todas (.zip)')
 $('credit').textContent='Disparo: ElevenLabs (tomada própria). Tambor e manivela: Direto 06 aprovado (Vaga e Basalto) até haver tomadas ElevenLabs do tambor. Contactos: Estalo e Polpa aprovados.'}
function setVariant(i){
 state.v=(i+VARIANTS.length)%VARIANTS.length;const V=VARIANTS[state.v]
 $('name').textContent=V.name;$('number').textContent=V.num;$('finish').textContent=V.finish
 for(const p of ['rail','grid'])Array.from($(p).children).forEach((b,j)=>{b.classList.toggle('on',j===state.v);b.setAttribute('aria-pressed',String(j===state.v))})
 $('download').href=state.v===0?'modelos/Basalt.glb':'modelos/Basalto_anterior.glb'
 history.replaceState(null,'','#'+V.id+(state.act!=='recarga'?'/'+state.act:''))
 getModel(state.v).then(m=>{if(cur)kick.remove(cur.holder);cur=m;kick.add(m.holder)})
 if(state.v===1){if(ACTIONS.find(a=>a.id===state.act).drum)state.act='recarga';selectProp('anterior')}else if(state.prop==='anterior')selectProp('direto')
 renderActs()}
for(const parent of ['rail','grid'])VARIANTS.forEach((v,i)=>{const b=document.createElement('button');b.className='item'
 b.innerHTML='<img draggable="false" alt="" src="'+v.thumb+'"><span>'+v.name+'<small>'+v.sub+'</small></span>';b.onclick=()=>{collection(false);setVariant(i)};$(parent).appendChild(b)})
chips('props',[...PROPS.map((p,i)=>({id:p,label:bank.propostas[p].nome,kbd:'QWERT'[i]})),{id:'anterior',label:'Anterior',kbd:'A',cls:'ref',title:'Versão anterior, fora das cinco propostas'}],state.prop,selectProp)
chips('contacts',CONTACTS.map(c=>({id:c.id,label:c.nome,prov:c.origem==='derivado',title:c.origem==='derivado'?'Derivado provisório':'Aprovado · '+c.origem})),state.contact,selectContact)
chips('layer',LAYERS.map(([id,label])=>({id,label})),state.layer,id=>{state.layer=id;mark('layer',id);load('disparo').then(()=>start(0))})
$('go').onclick=()=>{if(play)pause();else start(head>=clip.dur?0:head)}
$('pause').onclick=pause
$('seq').onclick=()=>{state.seq=!state.seq;$('seq').classList.toggle('on',state.seq);if(state.seq)selectAct(avail()[0].id,true)}
$('loop').onclick=()=>{state.loop=!state.loop;$('loop').classList.toggle('on',state.loop)}
document.querySelectorAll('[data-rate]').forEach(b=>b.onclick=()=>{state.rate=+b.dataset.rate;document.querySelectorAll('[data-rate]').forEach(x=>x.classList.toggle('on',x===b));if(play)start(head)})
$('vol').oninput=e=>{state.vol=+e.target.value;if(master)master.gain.value=state.muted?0:state.vol}
$('mute').onclick=()=>{state.muted=!state.muted;$('mute').innerHTML=svg(state.muted?'mute':'vol');if(master)master.gain.value=state.muted?0:state.vol}
$('eq').onchange=e=>{state.eq=e.target.checked;drawWave();if(play)start(head)}
// Vista
let drag=null,autoRot=false
function toggle(el,on){$(el).classList.toggle('on',on);$(el).setAttribute('aria-pressed',String(on))}
function styleView(k){view.mode=k;for(const x of ['spin','side','top'])toggle(x,k===x)}
function change(k){stopRot();styleView(k);setZoom(1);if(k==='side'){view.yaw=0;view.pitch=0}if(k==='spin'){view.yaw=-28;view.pitch=-10}}
function stopRot(){autoRot=false;toggle('play',false);$('play').innerHTML=svg('play')}
function autoplay(){if(autoRot)return stopRot();if(view.mode!=='spin')change('spin');autoRot=true;toggle('play',true);$('play').innerHTML=svg('pause')}
function setZoom(z){view.zoom=Math.max(.75,Math.min(3,z));$('scale').textContent=Math.round(view.zoom*100)+'%'}
host.onpointerdown=e=>{if(e.button!==0)return;stopRot();host.setPointerCapture(e.pointerId);drag={x:e.clientX,y:e.clientY,yaw:view.yaw,pitch:view.pitch,id:e.pointerId}}
host.onpointermove=e=>{if(!drag||drag.id!==e.pointerId)return;const dx=e.clientX-drag.x,dy=e.clientY-drag.y
 if(Math.abs(dx)+Math.abs(dy)>3){if(view.mode!=='spin')styleView('spin');view.yaw=drag.yaw+dx*.45;view.pitch=Math.max(-70,Math.min(40,drag.pitch-dy*.25))}}
host.onlostpointercapture=()=>drag=null
host.ondblclick=()=>setZoom(view.zoom===1?1.75:1)
host.onwheel=e=>{e.preventDefault();setZoom(view.zoom-Math.sign(e.deltaY)*.25)}
function full(){const on=document.body.classList.toggle('full');$('full').innerHTML=svg(on?'exit':'full');$('full').title=on?'Repor vista':'Expandir vista';drawWave()}
function collection(on){$('collection').hidden=!on;document.querySelector('.work').hidden=on;$('rail').hidden=on;toggle('one',!on);toggle('all',on)}
for(const k of ['spin','side','top'])$(k).onclick=()=>change(k)
$('prev').onclick=()=>setVariant(state.v-1);$('next').onclick=()=>setVariant(state.v+1)
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('minus').onclick=()=>setZoom(view.zoom-.25);$('plus').onclick=()=>setZoom(view.zoom+.25);$('scale').onclick=()=>setZoom(1)
$('play').onclick=autoplay;$('full').onclick=full
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||e.target.tagName==='INPUT')return
 const k=e.key.toLowerCase()
 if(e.key==='Escape'){if(document.body.classList.contains('full'))full();else if(!$('collection').hidden)collection(false);else change('spin');return}
 if(/^[1-7]$/.test(e.key)){const a=ACTIONS[+e.key-1];if(!(state.v===1&&a.drum))selectAct(a.id,true);return}
 if(KEYS_P[k]&&!(k==='a'&&state.v===0&&false)){selectProp(KEYS_P[k]);return}
 if(k==='c'){const i=CONTACTS.findIndex(c=>c.id===state.contact);selectContact(CONTACTS[(i+(e.shiftKey?-1:1)+CONTACTS.length)%CONTACTS.length].id);return}
 if(k==='l'){$('loop').click();return}if(k==='s'){$('seq').click();return}if(k==='m'){$('mute').click();return}
 if(e.code==='Space'&&!e.target.closest('button,a')){e.preventDefault();$('go').click();return}
 if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();const d=e.key==='ArrowRight'?1:-1;if(e.shiftKey){styleView('spin');view.yaw+=d*7.5}else setVariant(state.v+d)}
 if(e.key==='+'||e.key==='-')setZoom(view.zoom+(e.key==='+'?.25:-.25))
}
document.onvisibilitychange=()=>{if(document.hidden){pause();stopRot()}}
// Arranque: #basalt, #anterior, #basalt/recarga_vazio …
const [hv,ha]=location.hash.slice(1).split('/')
if(ha&&ACTIONS.find(a=>a.id===ha))state.act=ha
change('spin');selectProp('direto');setVariant(Math.max(0,VARIANTS.findIndex(v=>v.id===hv)))
// Ligações #id seguidas também com a página aberta (miniaturas, links colados, voltar atrás).
addEventListener('hashchange',()=>{const [v,a]=location.hash.slice(1).split('/'),i=VARIANTS.findIndex(x=>x.id===v)
 if(a&&ACTIONS.find(x=>x.id===a)&&a!==state.act)selectAct(a,false);if(i>=0&&i!==state.v)setVariant(i)})
window.__basalt={state,bank,clip:()=>clip,poseParts,start,pause}
requestAnimationFrame(tick)
