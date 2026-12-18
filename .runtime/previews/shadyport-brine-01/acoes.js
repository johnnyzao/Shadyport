// Painel de ações da Brine: som, linha de tempo e visor sincronizados
(()=>{
const $=id=>document.getElementById(id)
const FPS=24,PUMP_DUR=.48,PUMP_N=34
const NOME={disparo:'Disparo',vazio:'Disparo a vazio',bomba:'Bomba',recarga:'Recarga a vazio'}
const COR={disparo:'#ef522b',vazio:'#8a6d1f',bomba:'#006f78',recarga:'#2d5f9a'}
const ACOES={
 disparo:{camadas:[{set:'disparo',t:0}]},
 vazio:{camadas:[{set:'vazio',t:0}]},
 bomba:{camadas:[{set:'bomba',t:0,marcas:[[4,'f4 atrás'],[9,'f9 frente']],bomba:true}]},
 recarga:{camadas:[{set:'recarga',t:0,marcas:[[1,'f1 carga'],[4,'f4 atrás'],[9,'f9 frente']],bomba:true}]},
 sequencia:{camadas:[{set:'disparo',t:0},{set:'bomba',t:.45,marcas:[[4,'f4 atrás'],[9,'f9 frente']],bomba:true}]}
}
const ss=(a,b,t)=>t<=a?0:t>=b?1:((t-a)/(b-a))**2*(3-2*(t-a)/(b-a))
const sweep=T=>ss(.09,.36,T)-ss(.49,.78,T)
const fmt=s=>s.toFixed(3).replace('.',',')+' s'

let ctx=null,master=null,buf={},peaks={},ready=null
let acao='bomba',escolha={},ativo={},rate=1,rep=false,muted=false
let fontes=[],t0=0,from=0,playing=false,raf=0,override=false,lastSet=null
for(const s in SOM)escolha[s]=SOM[s][0].id

// ---- áudio
function b64(s){const b=atob(s),u=new Uint8Array(b.length);for(let i=0;i<b.length;i++)u[i]=b.charCodeAt(i);return u.buffer}
function init(){
 if(ready)return ready
 ctx=new AudioContext();master=ctx.createGain();master.connect(ctx.destination);setGain()
 ready=Promise.all(Object.entries(SOM).flatMap(([s,ps])=>ps.map(async p=>{
  const k=s+'/'+p.id;buf[k]=await ctx.decodeAudioData(b64(p.b64))
  const d=buf[k].getChannelData(0),n=200,pk=new Float32Array(n),step=Math.ceil(d.length/n)
  for(let i=0;i<n;i++){let m=0;for(let j=i*step;j<Math.min(d.length,(i+1)*step);j++)m=Math.max(m,Math.abs(d[j]));pk[i]=m}
  peaks[k]=pk})))
 return ready.then(()=>{props();timeline(0)})
}
const gainOf=(s,id)=>{if(!$('eq').checked)return 1;const ps=SOM[s],min=Math.min(...ps.map(p=>p.lufs));return 10**((min-ps.find(p=>p.id===id).lufs)/20)}
function setGain(){if(master)master.gain.value=muted?0:+$('gain').value}
const camadas=()=>ACOES[acao].camadas
const dur=()=>Math.max(...camadas().map(L=>{const b=buf[L.set+'/'+escolha[L.set]];return L.t+Math.max(b?b.duration:.7,L.bomba?PUMP_DUR:0)}))+.05

function stopAudio(){for(const f of fontes){try{f.stop()}catch(e){}}fontes=[]}
async function play(at=0){
 await init();await ctx.resume()
 stopAudio();cancelAnimationFrame(raf)
 from=Math.max(0,Math.min(at,dur()-.01));const now=ctx.currentTime+.03
 camadas().forEach((L,i)=>{
  if(ativo[i]===false)return
  const b=buf[L.set+'/'+escolha[L.set]];if(!b||from>=L.t+b.duration)return
  const src=ctx.createBufferSource(),g=ctx.createGain();src.buffer=b;src.playbackRate.value=rate;g.gain.value=gainOf(L.set,escolha[L.set])
  src.connect(g).connect(master);src.start(now+Math.max(0,L.t-from)/rate,Math.max(0,from-L.t));fontes.push(src)})
 t0=now;playing=true;beginVisual();setPlayIcon();tick()
}
function pause(){stopAudio();playing=false;cancelAnimationFrame(raf);endVisual();setPlayIcon()}
function now(){return playing?Math.max(0,(ctx.currentTime-t0)*rate)+from:from}
function tick(){
 const t=now(),D=dur()
 visual(t);timeline(t);$('ttime').textContent=fmt(Math.min(t,D))
 if(t>=D){if(rep){play(0);return}playing=false;from=0;endVisual();setPlayIcon();timeline(D);return}
 raf=requestAnimationFrame(tick)
}

// ---- visor
const pumpImgs=[];for(let i=0;i<=PUMP_N;i++){const im=new Image();im.src='pump/'+i+'.webp';pumpImgs.push(im)}
const hero=GAL.hero,flash=$('flash')
function beginVisual(){
 override=false
 const temBomba=camadas().some(L=>L.bomba&&ativo[camadas().indexOf(L)]!==false)
 if(temBomba&&GAL.index===0){GAL.stop();GAL.draw(3);GAL.styleView('spin');override=true}
}
window.acoesSolta=()=>{override=false}
function endVisual(){
 hero.style.translate='';hero.style.rotate='';flash.style.opacity=0
 if(override){override=false;GAL.draw(3)}
}
function visual(t){
 let k=0,fl=0
 camadas().forEach((L,i)=>{
  if(ativo[i]===false)return
  const u=(t-L.t)
  if((L.set==='disparo'||L.set==='vazio')&&u>=0&&u<.25){const a=L.set==='disparo'?1:.12;k=Math.max(k,a*Math.exp(-u*22)*Math.min(1,u*90));if(L.set==='disparo')fl=Math.max(fl,Math.exp(-u*40))}
  if(L.bomba&&override&&u>=0&&u<=PUMP_DUR){const i2=Math.round(Math.min(1,u/PUMP_DUR)*PUMP_N);const s='pump/'+i2+'.webp';if(!hero.src.endsWith(s))hero.src=s}
 })
 hero.style.translate=(-k*16)+'px '+(-k*6)+'px';hero.style.rotate=(-k*1.8)+'deg';flash.style.opacity=fl
}

// ---- linha de tempo
const tl=$('tl'),g2=tl.getContext('2d')
function timeline(t){
 const W=tl.width,H=tl.height,D=dur(),x=s=>s/D*W
 g2.clearRect(0,0,W,H);g2.font='600 19px Consolas,monospace'
 for(let s=0;s<D;s+=.1){g2.fillStyle=Math.round(s*10)%5===0?'#1a222433':'#1a222414';g2.fillRect(x(s),0,1,H)}
 camadas().forEach((L,i)=>{
  const k=L.set+'/'+escolha[L.set],b=buf[k],pk=peaks[k],off=ativo[i]===false
  if(b&&pk){const w=x(b.duration),y0=H*.56;g2.fillStyle=COR[L.set]+(off?'33':'cc')
   for(let j=0;j<pk.length;j++){const h=pk[j]*gainOf(L.set,escolha[L.set])*H*.4;g2.fillRect(x(L.t)+j/pk.length*w,y0-h,Math.max(1,w/pk.length-.5),h*2)}}
  if(L.bomba){g2.strokeStyle='#006f7899';g2.lineWidth=2;g2.beginPath()
   for(let j=0;j<=60;j++){const T=j/60,px=x(L.t+T*PUMP_DUR),py=H*.14+sweep(T)*H*.16;j?g2.lineTo(px,py):g2.moveTo(px,py)}g2.stroke()}
  for(const [f,lab] of L.marcas||[]){const px=x(L.t+f/FPS);g2.fillStyle='#1a2224';g2.fillRect(px,H*.1,2,H*.84);g2.fillText(lab,Math.min(px+5,W-120),H*.96)}
 })
 g2.fillStyle='#ef522b';g2.fillRect(x(Math.min(t,D))-1,0,3,H)
 $('tlinfo').textContent=(GAL.index===1&&camadas().some(L=>L.bomba)?'Salina sem sequência da bomba · ':'')+fmt(D)+(rate!==1?' · '+String(rate).replace('.',',')+'×':'')
}
tl.onclick=e=>{const r=tl.getBoundingClientRect();play((e.clientX-r.left)/r.width*dur())}

// ---- camadas (combinado e isolado)
function layers(){
 const box=$('layers');box.innerHTML=''
 camadas().forEach((L,i)=>{
  const p=SOM[L.set].find(p=>p.id===escolha[L.set]),lb=document.createElement('label')
  lb.innerHTML='<input type="checkbox" '+(ativo[i]===false?'':'checked')+'><i style="background:'+COR[L.set]+'"></i>'+NOME[L.set]+' · '+p.nome
  lb.querySelector('input').onchange=e=>{ativo[i]=e.target.checked;timeline(now());if(playing)play(now())}
  box.appendChild(lb)
  if(camadas().length>1){const b=document.createElement('button');b.textContent='Isolar';b.style.cssText='font-size:12px;border:1px solid var(--line);border-radius:6px;padding:2px 8px'
   b.onclick=()=>{camadas().forEach((_,j)=>ativo[j]=j===i);layers();play(0)};box.appendChild(b)}
 })
 if(camadas().length>1){const b=document.createElement('button');b.textContent='Combinado';b.style.cssText='font-size:12px;border:1px solid var(--line);border-radius:6px;padding:2px 8px'
  b.onclick=()=>{ativo={};layers();play(0)};box.appendChild(b)}
}

// ---- propostas
function props(){
 const box=$('propsbox');box.innerHTML=''
 for(const s of [...new Set(camadas().map(L=>L.set))]){
  const d=document.createElement('div'),ps=SOM[s],n=ps.filter(p=>!p.ref).length
  d.innerHTML='<h3><span>Propostas · '+NOME[s]+'</span><span>'+n+(ps.some(p=>p.ref)?' + anterior':'')+'</span></h3>'
  const list=document.createElement('div');list.className='props'
  ps.forEach((p,i)=>{
   const b=document.createElement('button');b.className='prop'+(p.id===escolha[s]?' on':'')+(p.ref?' ref':'');b.setAttribute('aria-pressed',String(p.id===escolha[s]))
   b.innerHTML='<span class="n">'+(p.ref?'REF':String(i+1).padStart(2,'0'))+'</span><b>'+p.nome+'</b><canvas width="184" height="52"></canvas><em>'+p.desc+' · '+String(p.lufs).replace('.',',')+' LUFS · '+p.ms+' ms</em>'
   b.onclick=()=>{escolha[s]=p.id;lastSet=s;props();layers();play(0)}
   list.appendChild(b);mini(b.querySelector('canvas'),s+'/'+p.id,COR[s])})
  d.appendChild(list);box.appendChild(d)}
}
function mini(cv,k,c){const g=cv.getContext('2d'),pk=peaks[k];if(!pk)return;g.fillStyle=c;const W=cv.width,H=cv.height
 for(let i=0;i<pk.length;i++){const h=pk[i]*H*.48;g.fillRect(i/pk.length*W,H/2-h,W/pk.length+.3,h*2)}}

// ---- controlos
window.acoesModelo=()=>timeline(now())
function setAcao(a,go){
 acao=a;ativo={};pause();from=0
 document.querySelectorAll('#acts button').forEach(b=>{b.classList.toggle('on',b.dataset.a===a);b.setAttribute('aria-pressed',String(b.dataset.a===a))})
 props();layers();timeline(0);$('ttime').textContent=fmt(0)
 if(go)play(0)
}
function setPlayIcon(){const b=$('tplay'),k=playing?'pause':'play';b.innerHTML='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+(k==='play'?'M6 4v16l13-8Z':'M8 5v14m8 0V5')+'"/></svg>';b.classList.toggle('on',playing)}
document.querySelectorAll('#acts button').forEach(b=>b.onclick=()=>setAcao(b.dataset.a,true))
$('tplay').onclick=()=>playing?pause():play(from>=dur()-.02?0:from)
$('trep').onclick=()=>{rep=!rep;$('trep').classList.toggle('on',rep)}
$('tspd').onclick=()=>{rate=rate===1?.5:rate===.5?.25:1;$('tspd').textContent=String(rate).replace('.',',')+'×';timeline(now());if(playing)play(now())}
$('mute').onclick=()=>{muted=!muted;$('mute').classList.toggle('on',muted);$('mute').style.background=muted?'var(--ink)':'';$('mute').style.color=muted?'#fff':'';setGain()}
$('gain').oninput=setGain
$('eq').onchange=()=>{timeline(now());if(playing)play(now())}
window.acoesTecla=e=>{
 if(e.target.type==='range'&&e.key.startsWith('Arrow'))return
 const n='12345'.indexOf(e.key);if(n>=0){e.preventDefault();setAcao(Object.keys(ACOES)[n],true);return}
 if(e.key==='Enter'&&!e.target.closest('button,a')){e.preventDefault();$('tplay').click()}
 if(e.key==='r'||e.key==='R')$('trep').click()
 if(e.key==='v'||e.key==='V')$('tspd').click()
 if(e.key==='m'||e.key==='M')$('mute').click()
 if(e.key==='ArrowUp'||e.key==='ArrowDown'){e.preventDefault();const s=lastSet&&camadas().some(L=>L.set===lastSet)?lastSet:camadas()[camadas().length-1].set,ps=SOM[s],i=ps.findIndex(p=>p.id===escolha[s])
  escolha[s]=ps[(i+(e.key==='ArrowDown'?1:-1)+ps.length)%ps.length].id;lastSet=s;props();layers();play(0)}
}
window.ACOES_ESTADO=()=>({acao,escolha:{...escolha},rate,rep,muted,playing,t:now(),dur:dur(),ctx:ctx&&ctx.state,buffers:Object.keys(buf).length,ganho:camadas().map(L=>+gainOf(L.set,escolha[L.set]).toFixed(3)),hero:hero.src.split('/').slice(-2).join('/')})
setAcao('bomba',false);init()
})()
