import * as T from 'three'
import {stage,frame} from './cena.js'
import {acoes} from './acoes.js'

// Tempos do jogo: os dois gestos guardam a arma nos primeiros 0,28 s e sacam-na nos últimos 0,2 s.
const GUARDA=.28,ASSENTA=1.64,ombro=t=>{const u=Math.min(1,Math.max(0,(t-GUARDA)/4.52));return u<.885?4.54*u/.885:4.54+(u-.885)/.115*.36+Math.max(0,t-4.8)*.5},gesto=(a,t)=>a==='kit'?ombro(t):t<ASSENTA?Math.max(0,t-GUARDA)*ASSENTA/(ASSENTA-GUARDA):t,GESTO={placa:3,kit:1}
const ACOES={
 placa:{nome:'Placa',dur:2,frase:'Aplicar placa · Palma',fases:[[0,'Guardar a arma'],[.4,'Agarrar'],[.68,'Elevar'],[1.07,'Enfiar'],[1.26,'Levantar a mão'],[1.47,'Pancada'],[1.8,'Sacar a arma']],props:[
  {id:'direto',nome:'Direto',sub:'Seco e próximo',desc:'Só o que as mãos fazem. Pano, placa a raspar no bolso e uma pancada cheia, sem sala nem efeitos.'},
  {id:'cinema',nome:'Cinema',sub:'Peso e sala curta',desc:'A pancada ganha corpo grave e um resto de sala. É a mais pesada.'},
  {id:'blindagem',nome:'Blindagem',sub:'Cerâmica à frente',desc:'Ouve-se a placa rígida a encaixar. O tecido fica atrás.'},
  {id:'cordura',nome:'Cordura',sub:'Tecido e velcro',desc:'O colete manda. Raspar forte no nylon e fecho de velcro, com pancada abafada.'},
  {id:'sinal',nome:'Sinal',sub:'Confirma que entrou',desc:'Menos pormenor e um toque curto de madeira quando a placa assenta.'}]},
 kit:{nome:'Kit',dur:5,frase:'Usar kit médico · Ombro',fases:[[0,'Guardar a arma'],[.28,'Tirar'],[.77,'Dois fechos'],[1.12,'Abrir a tampa'],[1.6,'Compressa'],[2.13,'Tratar'],[3.36,'Fechar a tampa'],[4.16,'Dois fechos'],[4.38,'Guardar a mala'],[4.8,'Sacar a arma']],props:[
  {id:'direto',nome:'Direto',sub:'Seco e próximo',desc:'Dois trincos, tampa, invólucro, gaze no ombro e tudo a fechar pela mesma ordem.'},
  {id:'cinema',nome:'Cinema',sub:'Peso e sala curta',desc:'A caixa pesa na mão e a pressão no ombro tem corpo.'},
  {id:'clinico',nome:'Clínico',sub:'Plástico e invólucro',desc:'Trincos nítidos e papel esterilizado. Quase sem roupa.'},
  {id:'pano',nome:'Pano',sub:'Macio e abafado',desc:'Gaze e tecido à frente, trincos suaves. É a mais discreta.'},
  {id:'sinal',nome:'Sinal',sub:'Confirma que acabou',desc:'Menos pormenor e um toque curto de madeira quando os trincos fecham.'}]}}
const LISTA=Object.entries(ACOES).flatMap(([a,x])=>x.props.map((p,i)=>({...p,acao:a,i})))
// ---- Som
const AC=new AudioContext(),vol=AC.createGain();vol.connect(AC.destination);const BUF={},GANHO={}
const chave=(a,id,k)=>a+'-'+id+'-'+(a==='kit'?50:20)+'-'+'ABC'[k]
await Promise.all(Object.keys(ACOES).flatMap(a=>['atual',...ACOES[a].props.map(p=>p.id)].flatMap(id=>[0,1,2].map(async k=>{
 const n=chave(a,id,k),b=BUF[n]=await AC.decodeAudioData(await(await fetch('./sons/'+n+'.wav')).arrayBuffer()),d=b.getChannelData(0);let e=0;for(const v of d)e+=v*v;GANHO[n]=Math.min(2,.0398/Math.sqrt(e/d.length))}))))
let voz=null,volta=0,atual=false,mudo=false,igual=true
const somId=()=>atual?'atual':sel.id,tomada=()=>+$('take').value<0?volta%3:+$('take').value,nome=()=>chave(sel.acao,somId(),tomada())
const cala=()=>{if(voz){try{voz.n.stop()}catch{}voz=null}}
const aplica=()=>{vol.gain.value=mudo?0:$('vol').value/100;if(voz)voz.g.gain.value=igual?GANHO[voz.k]:1}
// O gesto segue o relógio do som. Recomeça se a proposta, a tomada, a velocidade ou a posição mudarem.
const onde=()=>voz.t0+Math.max(0,AC.currentTime-voz.em-(AC.outputLatency||0))*voz.r
function toca(){
 const r=+$('rate').value,k=nome();if(!playing||t>=dur()||!$('collection').hidden||AC.state!=='running'){cala();return}
 if(voz&&voz.k===k&&voz.r===r)return
 cala();const n=AC.createBufferSource(),g=AC.createGain();n.buffer=BUF[k];n.playbackRate.value=r;n.connect(g).connect(vol);n.start(0,t);voz={n,g,k,r,t0:t,em:AC.currentTime};aplica()}
function onda(c,k,cor='#1a2224',pos=-1){
 const w=c.width=Math.max(2,c.clientWidth*devicePixelRatio|0),h=c.height=Math.max(2,c.clientHeight*devicePixelRatio|0),x=c.getContext('2d'),d=BUF[k].getChannelData(0),g=igual?GANHO[k]:1
 for(let i=0;i<w;i++){let m=0;for(let j=(i/w*d.length)|0,e=((i+1)/w*d.length)|0;j<e;j+=2)m=Math.max(m,Math.abs(d[j]));const y=Math.max(1,Math.min(1,Math.pow(m*g,.6))*h*.92);x.fillStyle=i/w<pos?'#ef522b':cor;x.fillRect(i,(h-y)/2,1,y)}}

const $=id=>document.getElementById(id),canvas=$('screen')
const S=await stage(canvas),A=await acoes(S),PRE={placa:0,kit:0},FIM=.35
let sel=LISTA[0],t=0,hold=0,playing=true,series=false,view='',yaw=.6,pitch=.12,zoom=1,last=performance.now(),old=''
const modo=()=>+$('gait').value,dur=()=>ACOES[sel.acao].dur
const idOf=p=>p.acao+'-'+p.id,img=p=>'<canvas data-onda="'+idOf(p)+'"></canvas>'
function card(p,big){
 const b=document.createElement('button');b.className='item';b.dataset.id=idOf(p)
 b.innerHTML=img(p)+'<span>'+p.nome+'<small>'+p.sub+'</small>'+(big?'<p>'+p.desc+'</p>':'<kbd>'+(p.i+1)+'</kbd>')+'</span>'
 b.onclick=()=>{choose(p);gallery(false)};return b}
for(const a in ACOES){const h=document.createElement('h2'),g=document.createElement('div');h.textContent=ACOES[a].frase;g.className='grid';LISTA.filter(p=>p.acao===a).forEach(p=>g.append(card(p,true)));$('collection').append(h,g)}
function gallery(on){$('desk').hidden=on;$('rail').hidden=on;$('collection').hidden=!on;$('one').classList.toggle('on',!on);$('all').classList.toggle('on',on);cala();paint()}
$('one').onclick=()=>gallery(false);$('all').onclick=()=>gallery(true)
const paint=()=>document.querySelectorAll('canvas[data-onda]').forEach(c=>{const p=LISTA.find(x=>idOf(x)===c.dataset.onda);if(c.clientWidth)onda(c,chave(p.acao,p.id,0))})
const mark=()=>document.querySelectorAll('.item').forEach(b=>b.classList.toggle('on',b.dataset.id===idOf(sel)))
function fases(){
 const F=ACOES[sel.acao].fases,d=dur();$('list').replaceChildren();$('marks').replaceChildren()
 F.forEach(([x,n],i)=>{const b=document.createElement('button');b.textContent=n;b.onclick=()=>jump(x+.001,false);$('list').append(b);const m=document.createElement('i');m.style.left=x/d*100+'%';m.title=n;$('marks').append(m)})}
function choose(p){
 const trocou=p.acao!==sel.acao||!$('rail').children.length;sel=p;PRE[p.acao]=p.i
 if(trocou){$('rail').replaceChildren(...LISTA.filter(x=>x.acao===p.acao).map(x=>card(x)));paint();fases();t=0}
 for(const a in ACOES)$('a-'+a).classList.toggle('on',a===p.acao)
 $('name').textContent=p.nome;$('sub').textContent=p.sub;$('desc').textContent=p.desc;$('actname').textContent=ACOES[p.acao].frase
 $('nota').textContent='A arma só aparece no jogo. Aqui ouves guardá-la e sacá-la.'
 atual=false;$('atual').classList.remove('on');mark();history.replaceState(null,'','#'+idOf(p));if(t>=dur())t=0;hold=0}
const route=()=>choose(LISTA.find(p=>'#'+idOf(p)===location.hash)||LISTA[0])
$('atual').onclick=()=>{atual=$('atual').classList.toggle('on');jump(0,true)}
$('mudo').onclick=()=>{mudo=$('mudo').classList.toggle('on');aplica()};$('igual').onclick=()=>{igual=$('igual').classList.toggle('on');aplica();paint()}
$('vol').oninput=()=>{$('vol').style.setProperty('--p',$('vol').value+'%');aplica()};$('vol').oninput();$('take').onchange=()=>jump(0,true)
$('onda').onclick=e=>jump(e.offsetX/$('onda').clientWidth*dur());addEventListener('resize',()=>paint())
// O browser só deixa tocar depois do primeiro clique.
for(const e of ['pointerdown','keydown'])addEventListener(e,()=>{if(AC.state!=='running')AC.resume().then(()=>{if(playing)jump(0,true)})},{capture:true})
onhashchange=()=>{gallery(false);route()}
for(const a in ACOES)$('a-'+a).onclick=()=>choose(LISTA.find(p=>p.acao===a&&p.i===PRE[a]))
function jump(x,play=playing){cala();t=Math.max(0,Math.min(x,dur()));hold=0;playing=play}
const modoSerie=v=>{series=v;$('seq').classList.toggle('on',v);$('solo').classList.toggle('on',!v);jump(0,true)}
$('seq').onclick=()=>modoSerie(true);$('solo').onclick=()=>modoSerie(false)
$('again').onclick=()=>jump(0,true);$('play').onclick=()=>jump(t>=dur()?0:t,!playing)
$('seek').oninput=()=>jump($('seek').value/1000*dur(),false)
$('step').onclick=()=>jump(t+1/60,false);$('back').onclick=()=>jump(t-1/60,false)
const views={vtq:[.6,.12],vfront:[0,.06],vside:[-Math.PI/2,.04],vtop:[0,1.5],vback:[2.75,.2]}
function setView(id){view=id;[yaw,pitch]=views[id];for(const k in views)$(k).classList.toggle('on',k===id)}
for(const id in views)$(id).onclick=()=>setView(id)
const solta=()=>{view='';for(const k in views)$(k).classList.remove('on')}
const scale=d=>zoom=T.MathUtils.clamp(zoom*d,.45,4)
$('less').onclick=()=>scale(.85);$('more').onclick=()=>scale(1.18);$('full').onclick=()=>document.body.classList.toggle('full')
canvas.onwheel=e=>{e.preventDefault();scale(e.deltaY<0?1.1:.91)}
canvas.onpointerdown=e=>canvas.setPointerCapture(e.pointerId)
canvas.onpointermove=e=>{if(canvas.hasPointerCapture(e.pointerId)){yaw-=e.movementX*.01;pitch=T.MathUtils.clamp(pitch+e.movementY*.01,-.4,1.53);solta()}}
onkeydown=e=>{
 if(/SELECT/.test(e.target.tagName)||e.ctrlKey||e.metaKey||e.altKey)return
 const id={Space:'play',ArrowLeft:'back',ArrowRight:'step',KeyR:'again',KeyM:'mudo',Digit0:'atual',KeyF:'full',KeyP:'a-placa',KeyK:'a-kit'}[e.code]
 if(e.code==='KeyV'){const k=Object.keys(views);setView(k[(k.indexOf(view)+1)%k.length])}
 else if(e.code==='Escape')document.body.classList.remove('full')
 else if(/^[1-5]$/.test(e.key))choose(LISTA.find(p=>p.acao===sel.acao&&p.i===+e.key-1))
 else if(id){e.preventDefault();$(id).click()}}
const alvo=new T.Vector3(),centro=()=>{
 const run=modo();alvo.set(0,run?1.14:1.27,run?.22:.1);return run?2.7:2.3}
S.scene.background=null;S.renderer.setPixelRatio(Math.min(1.5,devicePixelRatio))
$('loading').remove();setView('vtq');route();paint()
function draw(now){
 const dt=Math.min(.1,Math.max(0,now-last)*.001)*+$('rate').value,d=dur();last=now
 if(playing&&$('collection').hidden){
  if(t<d)t=Math.min(d,voz&&AC.state==='running'?Math.max(t,onde()):t+dt)
  else if((hold+=dt)>FIM){if(series)choose(LISTA.find(p=>p.acao===sel.acao&&p.i===(sel.i+1)%5)),t=0;else if($('loop').checked){volta++;jump(0)}else playing=false}}
 $('time').textContent=t.toFixed(3).replace('.',',')+' / '+d.toFixed(3).replace('.',',')+' s';$('stamp').textContent='F '+Math.round(t*60)+' / '+d*60
 $('seek').value=t/d*1000;$('seek').style.setProperty('--p',t/d*100+'%');$('play').textContent=playing?'Pausa':'Reproduzir'
 const k=ACOES[sel.acao].fases.findLastIndex(f=>t>=f[0]);$('label').textContent=ACOES[sel.acao].fases[k][1];[...$('list').children].forEach((b,i)=>b.classList.toggle('on',i===k))
 toca();onda($('onda'),nome(),'#50605e',t/d);const key=[idOf(sel),t,yaw,pitch,zoom,canvas.clientWidth,canvas.clientHeight,modo()].join()
 if(!$('desk').hidden&&key!==old){old=key
  A.show(sel.acao,GESTO[sel.acao],gesto(sel.acao,t),modo())
  S.grid.position.z=-(t*[0,3.2,5.6][modo()]%.25)
  const r=centro();frame(S,canvas.clientWidth,canvas.clientHeight,{yaw,pitch},alvo,r/zoom)}
 requestAnimationFrame(draw)}
requestAnimationFrame(draw);window.pronto=true
