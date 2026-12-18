// Shadyport · Breaker · painel de ações. Som por WebAudio a partir de banco.js (WAV PCM16 mono 48 kHz embebidos).
// As imagens das ações são renderizadas a 24 fps; a linha de tempo e o som partilham o mesmo relógio.
(()=>{
const FPS=24, IMPACT_AT=.045
const ACOES=[
 ['disparo','Disparo','F'],['vazio','Disparo a vazio','V'],['recarga','Recarga','R'],['sequencia','Sequência','Q']]
const PROPOSTAS={
 disparo:[['direto','Direto · Estalo'],['cinema','Cinema'],['el01','ElevenLabs · Seco'],['el03','ElevenLabs · Duplo'],['el04','ElevenLabs · Cheio']],
 recarga:[['direto','Direto 06'],['cinema','Cinema'],['polpa','Polpa'],['trinco','Trinco'],['camurca','Camurça']]}
const SUB={
 disparo:['Estalo aprovado, cópia exata (tomada A ou B pela variação).','Peso grave e três reflexões curtas de sala.','ElevenLabs EL01: um só pico e cauda curta (tomada B = EL02, mais baixa e áspera). Por aprovar.','ElevenLabs EL03: estalo com segundo pico aos 50 ms. Por aprovar.','ElevenLabs EL04: corpo mais cheio, três picos até 80 ms. Aprovado pelo jogador a 18/12. Só tem uma tomada.'],
 recarga:['Direto 06 · referência obrigatória da partida, aprovada para a Breaker. Marcas 6 e 20.','Mais peso grave e uma breve reflexão de sala.','Compressão húmida em primeiro plano.','Roquete e cliques mais destacados.','Tecido em primeiro plano e fecho amortecido.']}
// Contactos: k = som base, os restantes campos derivam um som provisório no browser (der:true).
const CONTACTOS=[
 ['ar','Ar',null],
 ['personagem','Personagem',{k:'impacto-person'}],
 ['parede','Parede',{k:'impacto-wall'}],
 ['metal','Metal',{k:'impacto-metal'}],
 ['madeira','Madeira',{k:'impacto-wood'}],
 ['vidro','Vidro',{k:'impacto-glass'}],
 ['pedra','Pedra',{k:'impacto-wall',hp:900,g:1.1,der:1}],
 ['desconhecido','Desconhecido',{k:'impacto-wall',lp:1800,g:.7,der:1}],
 ['chapa','Chapa',{k:'impacto-metal',lp:2600,peak:[480,7],der:1}],
 ['janela','Janela do veículo',{k:'impacto-glass',lp:3200,peak:[900,4],g:.85,der:1}],
 ['pneu','Pneu',{k:'impacto-person',lp:700,g:1.25,der:1}],
 ['farol','Farol',{k:'impacto-glass',hp:1800,rate:1.15,g:.9,der:1}],
 ['cabeca','Cabeça',{k:'impacto-head'}],
 ['corpo','Corpo',{k:'impacto-body'}],
 ['protecao','Proteção',{k:'impacto-body',layer:'impacto-metal',lg:.45,g:.8,der:1}]]
const DOWNLOADS=[
 ['som/vazio-el01.wav','Disparo a vazio · ElevenLabs EL01 (WAV)'],
 ['downloads/Breaker_Vazio_EL01.mp3','Disparo a vazio · original ElevenLabs (MP3)'],
 ['som/disparo-direto.wav','Disparo · Estalo A (aprovado)'],['som/disparo-direto-b.wav','Disparo · Estalo B (aprovado)'],
 ['som/disparo-el01.wav','Disparo · ElevenLabs EL01 (WAV)'],['som/disparo-el02.wav','Disparo · ElevenLabs EL02 (WAV)'],
 ['som/disparo-el03.wav','Disparo · ElevenLabs EL03 (WAV)'],['som/disparo-el04.wav','Disparo · ElevenLabs EL04 (WAV)'],
 ['downloads/Breaker_Disparo_EL.zip','Disparo · originais ElevenLabs (4 MP3)'],
 ['som/recarga-direto.wav','Recarga · Direto 06 (aprovada)'],
 ['downloads/CREDITOS.md','Prompts e créditos'],['downloads/HANDOFF.md','Entrega técnica (pegas, offsets, contactos)']]

const state={acao:'disparo',prop:0,anterior:false,contacto:'parede',iso:'mix',variacao:0,vol:.8,mute:false,eq:false,rep:false,speed:1}
let ctx=null,master=null,buffers={},rms={},timeline=null,playing=false,t0=0,offset=0,sources=[],raf=0,ready=null

// ---------- Construção das linhas de tempo ----------
const frames=(prefix,n)=>Array.from({length:n},(_,i)=>'acoes/'+prefix+String(i).padStart(2,'0')+'.webp')
const SEQ={disparo:frames('d',8),recarga:frames('r',31),vazio:['acoes/d07.webp']}
const preload=[...SEQ.disparo,...SEQ.recarga].map(s=>{const i=new Image();i.src=s;return i})
function shotKey(){
 if(state.anterior)return 'disparo-direto'
 const p=PROPOSTAS.disparo[state.prop][0]
 if(state.variacao&&p==='direto')return 'disparo-direto-b'
 if(state.variacao&&p==='el01')return 'disparo-el02'
 return 'disparo-'+p
}
function reloadKey(){return state.anterior?'recarga-anterior':'recarga-'+PROPOSTAS.recarga[state.prop][0]}
function dur(k){return buffers[k]?buffers[k].duration:0}
function segment(acao,at){
 if(acao==='disparo'){
  const ev=[{k:shotKey(),at,role:'arma',group:'disparo'}]
  const c=CONTACTOS.find(c=>c[0]===state.contacto)[2]
  if(c)ev.push({k:c.k+'-'+state.variacao,at:at+IMPACT_AT,role:'impacto',fx:c})
  const end=Math.max(at+dur(ev[0].k),c?at+IMPACT_AT+dur(ev[1].k):0,at+8/FPS)
  return {start:at,end,frames:SEQ.disparo,ev}
 }
 if(acao==='vazio')return {start:at,end:at+Math.max(dur('vazio-el01'),.3),frames:SEQ.vazio,ev:[{k:'vazio-el01',at,role:'arma'}]}
 if(acao==='recarga'){const k=reloadKey();return {start:at,end:at+Math.max(dur(k),31/FPS),frames:SEQ.recarga,ev:[{k,at,role:'arma',group:'recarga'}],marks:[at+6/FPS,at+20/FPS]}}
}
function build(){
 let segs=[]
 if(state.acao==='sequencia'){
  let t=0
  for(let i=0;i<3;i++){const s=segment('disparo',t);segs.push(s);t+=.125}
  t=segs[2].start+.5;segs.push(segment('vazio',t));t=segs[3].end+.25;segs.push(segment('recarga',t))
 }else segs=[segment(state.acao,0)]
 const end=Math.max(...segs.map(s=>s.end))+.12
 timeline={segs,end}
 drawWave()
}

// ---------- Áudio ----------
function b64(s){const bin=atob(s),u=new Uint8Array(bin.length);for(let i=0;i<bin.length;i++)u[i]=bin.charCodeAt(i);return u.buffer}
function activeRms(buf){
 const d=buf.getChannelData(0);let s=0,n=0
 for(let i=0;i<d.length;i++){const v=d[i];if(Math.abs(v)>.003){s+=v*v;n++}}
 return Math.sqrt(s/Math.max(1,n))
}
function initAudio(){
 if(ready)return ready
 ctx=new AudioContext({sampleRate:48000});master=ctx.createGain();master.connect(ctx.destination);applyVol()
 ready=Promise.all(Object.entries(BANCO).map(async([k,v])=>{buffers[k]=await ctx.decodeAudioData(b64(v));rms[k]=activeRms(buffers[k])}))
 return ready
}
function eqGain(e){
 if(!state.eq||!e.group)return 1
 const ref=e.group==='disparo'?'disparo-direto':'recarga-direto'
 return rms[ref]/rms[e.k]
}
function play(from){
 stopSources()
 if(!timeline)build()
 offset=Math.max(0,Math.min(from??offset,timeline.end))
 if(offset>=timeline.end-.01)offset=0
 const now=ctx.currentTime+.02,sp=state.speed
 t0=now-offset/sp
 for(const s of timeline.segs)for(const e of s.ev){
  if(state.iso!=='mix'&&state.iso!==e.role)continue
  const buf=buffers[e.k];if(!buf)continue
  const rate=(e.fx&&e.fx.rate||1)*sp
  const startAt=e.at,len=buf.duration/(e.fx&&e.fx.rate||1)
  if(startAt+len<=offset)continue
  const src=ctx.createBufferSource();src.buffer=buf;src.playbackRate.value=rate
  let node=src
  const g=ctx.createGain();g.gain.value=eqGain(e)*(e.fx&&e.fx.g||1)
  if(e.fx){
   if(e.fx.lp){const f=ctx.createBiquadFilter();f.type='lowpass';f.frequency.value=e.fx.lp;node.connect(f);node=f}
   if(e.fx.hp){const f=ctx.createBiquadFilter();f.type='highpass';f.frequency.value=e.fx.hp;node.connect(f);node=f}
   if(e.fx.peak){const f=ctx.createBiquadFilter();f.type='peaking';f.frequency.value=e.fx.peak[0];f.gain.value=e.fx.peak[1];f.Q.value=2.5;node.connect(f);node=f}
  }
  node.connect(g);g.connect(master)
  const skip=Math.max(0,offset-startAt)*(e.fx&&e.fx.rate||1)
  src.start(t0+startAt/sp+Math.max(0,offset-startAt)/sp,skip);sources.push(src)
  if(e.fx&&e.fx.layer){
   const l=ctx.createBufferSource();l.buffer=buffers[e.fx.layer+'-'+state.variacao];l.playbackRate.value=sp
   const lg=ctx.createGain();lg.gain.value=e.fx.lg;l.connect(lg);lg.connect(master)
   l.start(t0+startAt/sp+Math.max(0,offset-startAt)/sp,skip);sources.push(l)
  }
 }
 playing=true;setPlayIcon();cancelAnimationFrame(raf);tick()
}
function stopSources(){for(const s of sources){try{s.stop()}catch(e){}}sources=[]}
function pause(){if(!playing)return;offset=now();stopSources();playing=false;setPlayIcon();cancelAnimationFrame(raf);render(offset)}
function now(){return playing?Math.max(0,Math.min((ctx.currentTime-t0)*state.speed,timeline.end)):offset}
function tick(){
 const t=now();render(t)
 if(t>=timeline.end-.001){
  stopSources();playing=false
  if(state.rep){offset=0;play(0);return}
  offset=timeline.end;setPlayIcon();setTimeout(()=>{if(!playing)window.showActionFrame(null)},450);return
 }
 raf=requestAnimationFrame(tick)
}
function applyVol(){if(master)master.gain.value=state.mute?0:state.vol}

// ---------- Imagem e linha de tempo ----------
function frameAt(t){
 let pick=null
 for(const s of timeline.segs)if(t>=s.start-1e-6)pick=s
 if(!pick)return timeline.segs[0].frames[0]
 const i=Math.min(pick.frames.length-1,Math.floor((t-pick.start)*FPS))
 return pick.frames[Math.max(0,i)]
}
function render(t){
 window.showActionFrame(frameAt(t))
 $('scrub').value=Math.round(t/timeline.end*1000)
 $('time').textContent=fmt(t)+' / '+fmt(timeline.end)+' s'
 drawWave(t)
}
const fmt=v=>v.toFixed(3).replace('.',',')
function drawWave(t){
 const c=$('wave'),g=c.getContext('2d'),W=c.width,H=c.height
 g.clearRect(0,0,W,H)
 if(!timeline||!ready)return
 const mid=H/2,end=timeline.end
 for(const role of ['arma','impacto']){
  const col=new Float32Array(W)
  for(const s of timeline.segs)for(const e of s.ev){
   if(e.role!==role||!buffers[e.k])continue
   if(state.iso!=='mix'&&state.iso!==role)continue
   const d=buffers[e.k].getChannelData(0),k=eqGain(e)*(e.fx&&e.fx.g||1)*(state.mute?0:1)
   const x0=Math.floor(e.at/end*W),spp=48000*end/W
   for(let x=x0;x<W;x++){
    const a=Math.floor((x-x0)*spp),b=Math.min(d.length,Math.floor((x-x0+1)*spp));if(a>=d.length)break
    let m=0;for(let i=a;i<b;i+=4){const v=Math.abs(d[i]);if(v>m)m=v}
    col[x]=Math.max(col[x],m*k)
   }
  }
  g.fillStyle=role==='arma'?'#1a2224':'#ef522bdd'
  for(let x=0;x<W;x++){const h=Math.min(1,col[x])*(mid-6);if(h>.5)g.fillRect(x,mid-h,1,h*2)}
 }
 g.fillStyle='#006f78'
 for(const s of timeline.segs)for(const m of (s.marks||[])){const x=m/end*W;g.fillRect(x-1,0,2,H);g.font='600 18px Consolas';g.fillText(String(Math.round((m-s.start)*FPS)),x+5,20)}
 if(t!=null){g.fillStyle='#ef522b';g.fillRect(t/end*W-1.5,0,3,H)}
}

// ---------- Interface ----------
const $=id=>document.getElementById(id)
function chips(id,list,cur,onpick,extra){
 const el=$(id);el.innerHTML=''
 list.forEach((v,i)=>{
  const b=document.createElement('button');b.className='chip'+(extra&&extra(v,i)?' '+extra(v,i):'')
  b.innerHTML=(v.kbd?'<kbd>'+v.kbd+'</kbd>':'')+v.label;b.onclick=()=>onpick(v,i)
  b.classList.toggle('on',cur(v,i));b.setAttribute('aria-pressed',String(cur(v,i)));el.appendChild(b)
 })
}
function propGroup(){return state.acao==='recarga'?'recarga':state.acao==='vazio'?'vazio':'disparo'}
function ui(){
 chips('act-list',ACOES.map(a=>({id:a[0],label:a[1],kbd:a[2]})),v=>v.id===state.acao,v=>start(()=>state.acao=v.id))
 const grp=propGroup()
 if(grp==='vazio'){
  $('prop-list').innerHTML='<button class="chip on" aria-pressed="true">ElevenLabs EL01</button>'
  $('prop-sub').textContent='Uma tomada ElevenLabs (EL01), aprovada pelo jogador a 18/12.'
 }else{
  const list=PROPOSTAS[grp].map((p,i)=>({label:p[1],kbd:String(i+1)})).concat([{label:'Anterior',kbd:'0',ant:1}])
  chips('prop-list',list,(v,i)=>v.ant?state.anterior:!state.anterior&&i===state.prop,(v,i)=>start(()=>{if(v.ant)state.anterior=true;else{state.anterior=false;state.prop=i}}))
  $('prop-sub').textContent=state.anterior?(grp==='recarga'?'Anterior · a recarga que precedeu a seleção de 13/12, fora das cinco propostas.':'O disparo anterior da Vaga é o próprio Estalo aprovado.'):(state.acao==='sequencia'?'Sequência · disparo: '+PROPOSTAS.disparo[state.prop][1]+' · recarga: '+PROPOSTAS.recarga[state.prop][1]+'. ':'')+SUB[grp][state.prop]
 }
 chips('hit-list',CONTACTOS.map(c=>({id:c[0],label:c[1],der:c[2]&&c[2].der})),v=>v.id===state.contacto,v=>start(()=>state.contacto=v.id),v=>v.der?'der':'')
 chips('iso-list',[{id:'mix',label:'Combinado'},{id:'arma',label:'Só a arma'},{id:'impacto',label:'Só o impacto',kbd:'I'}],v=>v.id===state.iso,v=>start(()=>state.iso=v.id))
 const temB=grp==='disparo'&&!state.anterior&&['direto','el01'].includes(PROPOSTAS.disparo[state.prop][0])
 chips('var-list',[{label:'Tomada A'},{label:temB?'Tomada B':'Tomada B (igual à A)',kbd:'B'}],(v,i)=>i===state.variacao,(v,i)=>start(()=>state.variacao=i))
 $('mute').classList.toggle('on',state.mute);$('eq').classList.toggle('on',state.eq);$('a-rep').classList.toggle('on',state.rep)
}
function setPlayIcon(){$('a-play').innerHTML=svg(playing?'pause':'play');$('a-play').classList.toggle('on',playing)}
// Mudar de ação, proposta, contacto ou variação repete a mesma ação desde o início, para comparar.
async function start(mut){
 mut&&mut();await initAudio();if(ctx.state==='suspended')await ctx.resume()
 if(window.galleryIndex()!==0)window.selectModel(0)
 build();ui();offset=0;play(0)
}
window.stopAction=()=>{if(timeline&&(playing||window.galleryIndex()===0)){pause();offset=0;window.showActionFrame(null)}}
window.onModelChange=i=>{if(i!==0){if(playing){offset=now();stopSources();playing=false;setPlayIcon();cancelAnimationFrame(raf)}window.showActionFrame(null)}}
$('a-play').onclick=async()=>{await initAudio();if(ctx.state==='suspended')await ctx.resume();if(!timeline)build();if(!playing&&window.galleryIndex()!==0)window.selectModel(0);playing?pause():play()}
$('a-rep').onclick=()=>{state.rep=!state.rep;ui()}
$('a-speed').onchange=e=>{const t=now();state.speed=+e.target.value;if(playing)play(t)}
$('scrub').oninput=async e=>{await initAudio();if(!timeline)build();if(window.galleryIndex()!==0)window.selectModel(0);const t=e.target.value/1000*timeline.end;if(playing)play(t);else{offset=t;render(t)}}
$('wave').onclick=async e=>{await initAudio();if(!timeline)build();if(window.galleryIndex()!==0)window.selectModel(0);const r=e.target.getBoundingClientRect();const t=(e.clientX-r.left)/r.width*timeline.end;play(t)}
$('vol').oninput=e=>{state.vol=e.target.value/100;$('vol-v').textContent=e.target.value;applyVol()}
$('mute').onclick=()=>{state.mute=!state.mute;applyVol();ui();drawWave(playing?now():offset)}
$('eq').onclick=()=>start(()=>state.eq=!state.eq)
$('dl').innerHTML=DOWNLOADS.map(d=>'<a href="'+d[0]+'" download>'+svg('down')+d[1]+'</a>').join('')
window.addEventListener('keydown',e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||e.target.matches('input,select'))return
 const k=e.key.toLowerCase(),a={f:'disparo',v:'vazio',r:'recarga',q:'sequencia'}[k]
 if(a){e.preventDefault();start(()=>state.acao=a);return}
 if(k>='1'&&k<='5'&&propGroup()!=='vazio'){start(()=>{state.anterior=false;state.prop=+k-1});return}
 if(k==='0'&&propGroup()!=='vazio'){start(()=>state.anterior=true);return}
 if(k==='p'){$('a-play').onclick();return}
 if(k==='l'){$('a-rep').onclick();return}
 if(k==='m'){$('mute').onclick();return}
 if(k==='e'){$('eq').onclick();return}
 if(k==='b'){start(()=>state.variacao=1-state.variacao);return}
 if(k==='i'){start(()=>state.iso=state.iso==='impacto'?'mix':'impacto');return}
})
window.__breaker=()=>({playing,ctx:ctx&&ctx.state,clock:ctx?ctx.currentTime:0,t:timeline?now():0,end:timeline?timeline.end:0,frame:timeline?frameAt(timeline?now():0):null,sources:sources.length})
ui();setPlayIcon()
})()
