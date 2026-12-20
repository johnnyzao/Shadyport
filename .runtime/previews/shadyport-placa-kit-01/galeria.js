import * as T from 'three'
import {stage,frame} from './cena.js'
import {ACOES,LISTA,acoes} from './acoes.js'

const $=id=>document.getElementById(id),canvas=$('screen')
const S=await stage(canvas),A=await acoes(S),PRE={placa:0,kit:0},FIM=.35
let sel=LISTA[0],t=0,hold=0,playing=true,series=false,view='',yaw=.6,pitch=.12,zoom=1,last=performance.now(),old=''
const modo=()=>sel.id==='fundo'?0:+$('gait').value,dur=()=>ACOES[sel.acao].dur
const idOf=p=>p.acao+'-'+p.id,img=p=>'<img alt="" data-id="'+idOf(p)+'">'
function card(p,big){
 const b=document.createElement('button');b.className='item';b.dataset.id=idOf(p)
 b.innerHTML=img(p)+'<span>'+p.nome+'<small>'+p.sub+'</small>'+(big?'<p>'+p.desc+'</p>':'<kbd>'+(p.i+1)+'</kbd>')+'</span>'
 b.onclick=()=>{choose(p);gallery(false)};return b}
for(const a in ACOES){const h=document.createElement('h2'),g=document.createElement('div');h.textContent=ACOES[a].frase;g.className='grid';LISTA.filter(p=>p.acao===a).forEach(p=>g.append(card(p,true)));$('collection').append(h,g)}
function gallery(on){$('desk').hidden=on;$('rail').hidden=on;$('collection').hidden=!on;$('one').classList.toggle('on',!on);$('all').classList.toggle('on',on)}
$('one').onclick=()=>gallery(false);$('all').onclick=()=>gallery(true)
const shots={}
const paint=()=>document.querySelectorAll('img[data-id]').forEach(x=>{if(shots[x.dataset.id])x.src=shots[x.dataset.id]})
const mark=()=>document.querySelectorAll('.item').forEach(b=>b.classList.toggle('on',b.dataset.id===idOf(sel)))
function fases(){
 const F=ACOES[sel.acao].fases,d=dur();$('list').replaceChildren();$('marks').replaceChildren()
 F.forEach(([x,n],i)=>{const b=document.createElement('button');b.textContent=n;b.onclick=()=>jump(x+.001,false);$('list').append(b);const m=document.createElement('i');m.style.left=x/d*100+'%';m.title=n;$('marks').append(m)})}
function choose(p){
 const trocou=p.acao!==sel.acao||!$('rail').children.length;sel=p;PRE[p.acao]=p.i
 if(trocou){$('rail').replaceChildren(...LISTA.filter(x=>x.acao===p.acao).map(x=>card(x)));paint();fases();t=0}
 for(const a in ACOES)$('a-'+a).classList.toggle('on',a===p.acao)
 $('name').textContent=p.nome;$('sub').textContent=p.sub;$('desc').textContent=p.desc;$('actname').textContent=ACOES[p.acao].frase
 $('gait').disabled=p.id==='fundo';$('nota').textContent=p.id==='fundo'?'Só parado. A correr, as coxas batem na placa.':p.acao==='kit'?'O interior do kit é provisório.':'O colete é só apoio de estudo.'
 $('iso').textContent=p.acao==='kit'?'Só o kit':'Só a placa';mark();history.replaceState(null,'','#'+idOf(p));if(t>=dur())t=0;hold=0}
const route=()=>choose(LISTA.find(p=>'#'+idOf(p)===location.hash)||LISTA[0])
onhashchange=()=>{gallery(false);route()}
for(const a in ACOES)$('a-'+a).onclick=()=>choose(LISTA.find(p=>p.acao===a&&p.i===PRE[a]))
function jump(x,play=playing){t=Math.max(0,Math.min(x,dur()));hold=0;playing=play}
const modoSerie=v=>{series=v;$('seq').classList.toggle('on',v);$('solo').classList.toggle('on',!v);jump(0,true)}
$('seq').onclick=()=>modoSerie(true);$('solo').onclick=()=>modoSerie(false)
$('again').onclick=()=>jump(0,true);$('play').onclick=()=>jump(t>=dur()?0:t,!playing)
$('seek').oninput=()=>jump($('seek').value/1000*dur(),false)
$('step').onclick=()=>jump(t+1/60,false);$('back').onclick=()=>jump(t-1/60,false)
const views={vtq:[.6,.12],vfront:[0,.06],vside:[-Math.PI/2,.04],vtop:[0,1.5],vback:[2.75,.2]}
function setView(id){view=id;[yaw,pitch]=views[id];for(const k in views)$(k).classList.toggle('on',k===id)}
for(const id in views)$(id).onclick=()=>setView(id)
const solta=()=>{view='';for(const k in views)$(k).classList.remove('on')}
$('iso').onclick=()=>{const on=$('iso').classList.toggle('on');zoom=1;if(on){if(sel.acao==='kit'){jump(1.4,false);yaw=Math.PI-.5;pitch=.75}else{jump(.9,false);yaw=.4;pitch=.1}solta()}else setView('vtq')}
const scale=d=>zoom=T.MathUtils.clamp(zoom*d,.45,4)
$('less').onclick=()=>scale(.85);$('more').onclick=()=>scale(1.18);$('full').onclick=()=>document.body.classList.toggle('full')
canvas.onwheel=e=>{e.preventDefault();scale(e.deltaY<0?1.1:.91)}
canvas.onpointerdown=e=>canvas.setPointerCapture(e.pointerId)
canvas.onpointermove=e=>{if(canvas.hasPointerCapture(e.pointerId)){yaw-=e.movementX*.01;pitch=T.MathUtils.clamp(pitch+e.movementY*.01,-.4,1.53);solta()}}
onkeydown=e=>{
 if(/SELECT/.test(e.target.tagName)||e.ctrlKey||e.metaKey||e.altKey)return
 const id={Space:'play',ArrowLeft:'back',ArrowRight:'step',KeyR:'again',KeyI:'iso',KeyF:'full',KeyP:'a-placa',KeyK:'a-kit'}[e.code]
 if(e.code==='KeyV'){const k=Object.keys(views);setView(k[(k.indexOf(view)+1)%k.length])}
 else if(e.code==='Escape')document.body.classList.remove('full')
 else if(/^[1-5]$/.test(e.key))choose(LISTA.find(p=>p.acao===sel.acao&&p.i===+e.key-1))
 else if(id){e.preventDefault();$(id).click()}}
const alvo=new T.Vector3(),centro=()=>{
 if($('iso').classList.contains('on')){(sel.acao==='kit'?A.kit:A.placa).getWorldPosition(alvo);if(sel.acao==='kit')alvo.y+=.05;return .85}
 const run=modo();alvo.set(0,run?1.14:1.27,run?.22:.1);return run?2.7:2.3}
S.scene.background=new T.Color(0xe4e8df)
for(const p of LISTA){A.show(p.acao,p.i,p.acao==='kit'?2.7:p.id==='duas'?.95:p.id==='palma'?1.38:p.id==='fundo'?1.02:p.id==='prumo'?1.16:.84,0);S.renderer.setPixelRatio(1)
 frame(S,420,300,{yaw:p.id==='flanco'?-.75:.5,pitch:.1},new T.Vector3(0,1.3,.1),1.45);shots[idOf(p)]=canvas.toDataURL('image/jpeg',.86)}
S.scene.background=null;S.renderer.setPixelRatio(Math.min(1.5,devicePixelRatio))
$('loading').remove();setView('vtq');route();paint()
function draw(now){
 const dt=Math.min(.1,Math.max(0,now-last)*.001)*+$('rate').value,d=dur();last=now
 if(playing&&$('collection').hidden){
  if(t<d)t=Math.min(d,t+dt)
  else if((hold+=dt)>FIM){if(series)choose(LISTA.find(p=>p.acao===sel.acao&&p.i===(sel.i+1)%5)),t=0;else if($('loop').checked)jump(0);else playing=false}}
 $('time').textContent=t.toFixed(3).replace('.',',')+' / '+d.toFixed(3).replace('.',',')+' s';$('stamp').textContent='F '+Math.round(t*60)+' / '+d*60
 $('seek').value=t/d*1000;$('seek').style.setProperty('--p',t/d*100+'%');$('play').textContent=playing?'Pausa':'Reproduzir'
 const k=ACOES[sel.acao].fases.findLastIndex(f=>t>=f[0]);$('label').textContent=ACOES[sel.acao].fases[k][1];[...$('list').children].forEach((b,i)=>b.classList.toggle('on',i===k))
 const iso=$('iso').classList.contains('on'),key=[idOf(sel),t,yaw,pitch,zoom,canvas.clientWidth,canvas.clientHeight,modo(),iso].join()
 if(!$('desk').hidden&&key!==old){old=key
  A.show(sel.acao,sel.i,t,modo());S.patient.group.visible=!iso;if(iso&&sel.acao==='placa')A.pocket.visible=false
  S.grid.position.z=-(t*[0,3.2,5.6][modo()]%.25)
  const r=centro();frame(S,canvas.clientWidth,canvas.clientHeight,{yaw,pitch},alvo,r/zoom)}
 requestAnimationFrame(draw)}
requestAnimationFrame(draw);window.pronto=true
