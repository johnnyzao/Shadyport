const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',
 repeat:'M17 2l4 4-4 4M3 11V9a3 3 0 0 1 3-3h15M7 22l-4-4 4-4M21 13v2a3 3 0 0 1-3 3H3',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'
}
const svg=k=>'<svg class="i" viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))

/* Emblemas Bruma aprovados (Docs/Identidade/Icones.md), com o branco e o ciano trocados por variáveis */
const EMB=[
 ['farol','Farol','<path class="w" d="M30 66l5-27h26l5 27M27 39h42M35 39V22h26v17M29 22 48 8l19 14" stroke-width="6.2"/><path class="a" d="M10 25l10 2m56 0 10-2M34 57l27-7M11 80q9-7 18 0t19 0 19 0 18 0" stroke-width="6.2"/>'],
 ['mala','Mala','<rect class="w" x="7" y="25" width="82" height="55" rx="10" stroke-width="6.2"/><path class="w" d="M33 25v-6a6 6 0 0 1 6-6h18a6 6 0 0 1 6 6v6M25 26v53M71 26v53" stroke-width="6.2"/><path class="af" d="M48 40l10 12-10 12-10-12Z"/>'],
 ['mare-gt','Maré GT','<path class="w" d="M12 47l8-21q2-6 10-6h36q8 0 10 6l8 21M13 44l-5-5m75 5 5-5M9 55q0-9 10-9h58q10 0 10 9v14H9ZM16 70v7h9v-7m46 0v7h9v-7" stroke-width="6.2"/><path class="a" d="M21 57l9 1m45-1-9 1" stroke-width="6.8"/><path class="a" d="M43 69h10" stroke-width="6.2"/>'],
 ['ferry','Ferry','<path class="w" d="M19 66 8 49l40-8 40 8-11 17M48 42v22M23 45V28h50v17M33 28V18h22M65 27V12" stroke-width="6.2"/><path class="a" d="M11 80q9-7 18 0t19 0 19 0 18 0" stroke-width="6.2"/><path class="af" d="M62 7 85 13 62 20Z"/>'],
 ['bussola','Bússola','<circle class="w" cx="48" cy="48" r="38" stroke-width="6.2"/><path class="w" d="M48 11v6M85 48h-6M48 85v-6M11 48h6" stroke-width="5.5"/><path class="af" d="M68 23 60 58 36 38Z"/><path class="wf" d="M28 73 36 38 60 58Z"/>']
]
const emb=i=>i<0?'':'<svg class="e" viewBox="0 0 96 96" aria-hidden="true">'+EMB[i][2]+'</svg>'
const TALK='<svg class="talk" viewBox="0 0 24 24" aria-hidden="true"><path d="M4 9v6h4l5 4V5L8 9Z"/><path class="wave" d="M16.5 9.5a3.5 3.5 0 0 1 0 5"/><path class="wave" d="M19 7a7 7 0 0 1 0 10"/></svg>'

/* Cores permitidas: o lima fica para os colegas e o laranja para o perigo */
const COLORS=[['Sal','#FFFFFF'],['Ciano Sinal','#4AD8E8'],['Névoa','#A8BDD0'],['Areia','#E8D3A8'],['Coral','#FF8FA3'],['Violeta','#B9A2FF']]
const STYLES=[
 ['bruma','Bruma','Pastilha Cobalto Noite com o nome em Sal e um traço na tua cor. É a mais discreta e segue o HUD.'],
 ['cais','Placa de cais','Chapa aparafusada e carimbada na tua cor, como as matrículas e os contentores da Baía.'],
 ['bagagem','Etiqueta de bagagem','Cartão de papel com o emblema em carimbo. A cor fica na tinta do carimbo.'],
 ['neon','Néon de tasca','Tubo luminoso na tua cor. Acende-se aos soluços e brilha mais quando falas.'],
 ['stencil','Stencil de rua','Nome em spray com escorridos e uma sombra de tinta por trás. Tem a cara da rua.']
]
const ACTS=[['Entrar','45 m',0,1],['Aproximar','45 → 6 m',1,2.5],['Falar','voz',2.5,4],['Parede','oclusão',4,5],['Sair','6 → 60 m',5,6]]
const T=6,NEAR=25,FAR=50
/* Cenas: capturas reais do Unreal; coordenadas na resolução nativa da captura */
const SCENES={
 perto:{src:'cenas/perto.jpg',w:1600,h:900,at:[588,452],label:'Captura Unreal · Baía, terceira pessoa'},
 rua:{src:'cenas/rua.jpg',w:1600,h:900,at:[800,500],label:'Captura Unreal · Pátio, condutor e multidão a 40 m',
  crowd:[[838,276],[888,277],[942,277],[986,276],[1074,278],[1118,277],[1192,280]]},
 mira:{src:'cenas/mira.png',w:1152,h:720,at:[1098,368],f:.85,label:'Captura Unreal · Mira em primeira pessoa'}
}
const CROWD=['Gaivota','Marta.Lota','Tónio_','Sardinha','Bia Ribeira','Kiko99','Ze.Fragata']

let style=0,scene='perto',t=2.8,playing=false,range=null,loop=true,speed=1,zoom=1,tx=0,ty=0,drag=null,last=0
let cfg={c:1,e:0,n:'Zarolho',m:0}
const ease=p=>p<.5?2*p*p:1-Math.pow(-2*p+2,2)/2
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v))
const fmt=v=>v.toFixed(1).replace('.',',')

function tagHTML(s,c,o={}){
 const cls='tag t-'+STYLES[s][0]+(o.lod?' lod':'')+(o.mate?' is-mate':'')+(o.talk?' speaking':'')
 const inner=o.lod?'':'<i class="mate"></i>'+emb(c.e)+'<span class="n">'+esc(c.n)+'</span>'+(o.talk?TALK:'')
 return '<div class="'+cls+'" style="--c:'+COLORS[c.c][1]+'">'+inner+'</div>'
}
const esc=s=>s.replace(/[&<>"]/g,ch=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[ch]))

/* Estado da ação no instante t */
function state(t){
 let d,appear=1,talk=false,occ=0,act=0
 if(t<1){d=45;appear=ease(clamp(t/.8,0,1));act=0}
 else if(t<2.5){d=45+(6-45)*ease((t-1)/1.5);act=1}
 else if(t<4){d=6;talk=true;act=2}
 else if(t<5){d=6;occ=clamp(Math.min((t-4)/.2,(5-t)/.2),0,1);act=3}
 else{d=6+(60-6)*ease(clamp(t-5,0,1));act=4}
 return {d,appear,talk,occ,act}
}
function look(st,mate){
 /* devolve LOD, opacidade e fantasma segundo as regras comuns */
 const lod=st.d>NEAR
 let a=st.appear
 if(!mate)a*=1-clamp((st.d-(FAR-2))/4,0,1)
 if(!mate)a*=1-st.occ
 return {lod,a,ghost:mate&&st.occ>.5,k:clamp(1.15-st.d*.012,.6,1.1)}
}

/* ---------- visor ---------- */
const stage=$('stage'),shot=$('shot'),hero=$('hero'),layer=$('layer')
let subject=null,subjectKey='',W=0,H=0
function buildLayer(){
 const sc=SCENES[scene]
 layer.innerHTML=''
 subjectKey=''
 if(sc.crowd)sc.crowd.forEach(([x,y],i)=>{
  const c={c:(i*2+1)%COLORS.length,e:i%EMB.length,n:CROWD[i]}
  layer.insertAdjacentHTML('beforeend',tagHTML(style,c,{lod:true}))
  const el=layer.lastElementChild;el.dataset.x=x;el.dataset.y=y;el.classList.add('crowd')
 })
 subject=null
}
function layout(){
 const sc=SCENES[scene],SW=stage.clientWidth,SH=stage.clientHeight
 const f=Math.min(SW/sc.w,SH/sc.h);W=sc.w*f;H=sc.h*f
 const maxX=Math.max(0,(W*zoom-SW)/2),maxY=Math.max(0,(H*zoom-SH)/2)
 tx=clamp(tx,-maxX,maxX);ty=clamp(ty,-maxY,maxY)
 shot.style.width=W+'px';shot.style.height=H+'px'
 shot.style.transform='translate('+((SW-W*zoom)/2+tx)+'px,'+((SH-H*zoom)/2+ty)+'px) scale('+zoom+')'
 layer.style.setProperty('--u',(22*W/1920)+'px')
 for(const el of layer.querySelectorAll('.crowd')){
  el.style.left=(el.dataset.x/sc.w*W)+'px';el.style.top=(el.dataset.y/sc.h*H)+'px'
  el.style.setProperty('--u',(22*W/1920)+'px');el.style.setProperty('--k',clamp(1.15-40*.012,.6,1.1))
 }
 render()
}
function render(){
 const sc=SCENES[scene],st=state(t),mate=!!cfg.m,lk=look(st,mate)
 const key=style+'|'+lk.lod+'|'+mate+'|'+st.talk+'|'+cfg.c+'|'+cfg.e+'|'+cfg.n
 if(key!==subjectKey){
  if(subject)subject.remove()
  layer.insertAdjacentHTML('beforeend',tagHTML(style,cfg,{lod:lk.lod,mate,talk:st.talk}))
  subject=layer.lastElementChild;subjectKey=key
 }
 let a=lk.a
 if(style===3&&st.appear<1)a*=(Math.sin(t*97)>-.2?1:.2)  /* néon a acender */
 subject.style.setProperty('--u',(22*W/1920)+'px')
 subject.style.setProperty('--k',lk.k*(sc.f||1))
 subject.style.opacity=a
 subject.classList.toggle('ghost',lk.ghost)
 let x=sc.at[0]/sc.w*W,y=sc.at[1]/sc.h*H
 subject.style.left=x+'px';subject.style.top=y+'px'
 const half=subject.offsetWidth*lk.k*(sc.f||1)/2
 if(x+half>W-6)subject.style.left=(W-6-half)+'px'  /* mantém a tag dentro do ecrã */
 if(x-half<6)subject.style.left=(6+half)+'px'
 /* linha de tempo */
 $('time').value=t;$('clock').textContent=fmt(t)+' s'
 Array.from($('marks').children).forEach((m,i)=>m.classList.toggle('now',i===st.act))
 Array.from($('acts').children).forEach((b,i)=>b.classList.toggle('now',i===st.act))
 const vis=a<.05?'escondida':lk.ghost?'fantasma atrás da parede':lk.lod?'marca':'completa'
 $('status').lastChild.textContent=sc.label+' · '+Math.round(st.d)+' m · '+vis
}

/* ---------- reprodução ---------- */
function tick(now){
 const dt=last?(now-last)/1000:0;last=now
 if(playing){
  t+=dt*speed
  const end=range?range[1]:T,start=range?range[0]:0
  if(t>=end){if(loop)t=start+(t-end)%(end-start);else{t=end-.001;setPlay(false)}}
  render()
 }
 requestAnimationFrame(tick)
}
function setPlay(on){
 playing=on
 $('play').classList.toggle('on',on);$('play').innerHTML=svg(on?'pause':'play')
 $('play').setAttribute('aria-label',on?'Pausar':'Reproduzir')
 $('seq').classList.toggle('on',on&&!range)
}
function action(i){range=[ACTS[i][2],ACTS[i][3]];t=ACTS[i][2];setPlay(true);render()}
function sequence(){range=null;if(t>=T-.01)t=0;setPlay(true);render()}
function seek(v){setPlay(false);t=clamp(v,0,T-.001);render()}

/* ---------- propostas, cena, zoom ---------- */
function select(i){
 style=(i+STYLES.length)%STYLES.length
 $('number').textContent='Proposta '+String(style+1).padStart(2,'0')+' / 05'
 $('name').textContent=STYLES[style][1]
 $('finish').textContent=STYLES[style][2]
 for(const p of ['rail','grid'])Array.from($(p).children).forEach((b,j)=>{b.classList.toggle('on',j===style);b.setAttribute('aria-pressed',String(j===style))})
 history.replaceState(null,'','#'+STYLES[style][0]);$('code').value=encode(cfg)
 buildLayer();layout()   /* t mantém-se: a mesma ação repete-se na nova proposta */
}
function setScene(k){
 scene=k;hero.src=SCENES[k].src
 for(const s in SCENES)$('sc-'+s).classList.toggle('on',s===k)
 setZoom(1);buildLayer();layout()
}
function setZoom(z){
 zoom=clamp(z,1,3);if(zoom===1)tx=ty=0
 $('scale').textContent=Math.round(zoom*100)+'%'
 stage.classList.toggle('pan',zoom>1)
 $('hint').lastElementChild.textContent=zoom>1?'Arrasta para deslocar':'Arrasta para percorrer a ação'
 layout()
}
function full(){
 const on=document.body.classList.toggle('full')
 $('full').innerHTML=svg(on?'exit':'full');$('full').title=on?'Repor vista':'Expandir vista';layout()
}
function collection(on){
 $('collection').hidden=!on;document.querySelector('.work').hidden=on;$('rail').hidden=on
 $('one').classList.toggle('on',!on);$('all').classList.toggle('on',on)
 if(on)setPlay(false);else layout()
}

/* ---------- faixa e coleção ---------- */
function thumbs(){
 $('rail').innerHTML='';$('grid').innerHTML=''
 STYLES.forEach((s,i)=>{
  const b=document.createElement('button');b.className='item'
  b.innerHTML='<div class="thumb">'+tagHTML(i,cfg,{})+'</div><span>'+s[1]+'<small>'+String(i+1).padStart(2,'0')+'</small></span>'
  b.onclick=()=>select(i);$('rail').appendChild(b)
  const tg=b.querySelector('.tag');tg.style.left='50%';tg.style.top='58%';tg.style.setProperty('--u','17px')
  const c=document.createElement('button');c.className='card'
  c.innerHTML='<div class="trio"><div>'+tagHTML(i,cfg,{talk:true})+'<em>Perto · a falar</em></div><div>'+tagHTML(i,cfg,{lod:true})+tagHTML(i,{...cfg,n:'x',c:(cfg.c+2)%6},{lod:true})+tagHTML(i,{...cfg,n:'x',c:(cfg.c+4)%6},{lod:true})+'<em>40 m</em></div><div>'+tagHTML(i,cfg,{mate:true})+'<em>Colega na mira</em></div></div><span>'+s[1]+'<small>'+String(i+1).padStart(2,'0')+'</small></span><p>'+s[2]+'</p>'
  const ts=c.querySelectorAll('.tag');const pos=[[50,56],[34,47],[52,48],[70,46],[46,38]]
  ts.forEach((tg,j)=>{tg.style.left=pos[j][0]+'%';tg.style.top=pos[j][1]+'%';tg.style.setProperty('--u',j===0||j===4?'14px':'18px')})
  c.onclick=()=>{collection(false);select(i)};$('grid').appendChild(c)
 })
 for(const p of ['rail','grid'])Array.from($(p).children).forEach((b,j)=>b.classList.toggle('on',j===style))
}

/* ---------- personalização e código ---------- */
const NAME=/^[\p{L}\p{N} _.\-]{3,16}$/u
function encode(c){return 'SPT1.'+btoa(unescape(encodeURIComponent(JSON.stringify([style,c.c,c.e,c.n])))).replace(/\+/g,'-').replace(/\//g,'_').replace(/=+$/,'')}
function decode(s){
 const m=/^SPT1\.([A-Za-z0-9_+\/=-]+)$/.exec(s.trim());if(!m)return null
 try{
  const b=m[1].replace(/=+$/,'').replace(/-/g,'+').replace(/_/g,'/')
  const [st,c,e,n]=JSON.parse(decodeURIComponent(escape(atob(b+'==='.slice((b.length+3)%4)))))
  if(!(st>=0&&st<5&&c>=0&&c<COLORS.length&&e>=-1&&e<EMB.length&&NAME.test(n)))return null
  return {st,c,e,n}
 }catch{return null}
}
function changed(){
 $('code').value=encode(cfg);$('count').textContent=cfg.n.length+' / 16'
 Array.from($('colors').children).forEach((b,i)=>b.classList.toggle('on',i===cfg.c))
 Array.from($('emblems').children).forEach((b,i)=>b.classList.toggle('on',i-1===cfg.e))
 Array.from($('rel').children).forEach((b,i)=>b.classList.toggle('on',i===cfg.m))
 const a=$('download');a.hidden=cfg.e<0
 if(cfg.e>=0){a.href='emblemas/'+EMB[cfg.e][0]+'.svg';a.title='Descarregar o emblema '+EMB[cfg.e][1]+' em SVG';a.setAttribute('aria-label',a.title)}
 thumbs();subjectKey='';buildLayer();layout()
}
function msg(text,err){$('msg').textContent=text;$('msg').classList.toggle('err',!!err)}
COLORS.forEach(([n,h],i)=>{const b=document.createElement('button');b.style.setProperty('--c',h);b.title=n;b.setAttribute('aria-label',n);b.onclick=()=>{cfg.c=i;changed()};$('colors').appendChild(b)})
;[[-1,'Nenhum']].concat(EMB.map((e,i)=>[i,e[1]])).forEach(([i,n])=>{
 const b=document.createElement('button');b.title=n;b.setAttribute('aria-label',n)
 if(i<0){b.className='none';b.textContent='—'}else b.innerHTML='<svg viewBox="0 0 96 96" fill="none" stroke-linecap="round" stroke-linejoin="round" style="--sw:#fff;--sa:#4AD8E8">'+EMB[i][2].replace(/class="w"/g,'stroke="#fff"').replace(/class="a"/g,'stroke="#4AD8E8"').replace(/class="af"/g,'fill="#4AD8E8"').replace(/class="wf"/g,'fill="#fff"')+'</svg>'
 b.onclick=()=>{cfg.e=i;changed()};$('emblems').appendChild(b)
})
Array.from($('rel').children).forEach((b,i)=>b.onclick=()=>{cfg.m=i;changed()})
$('nick').value=cfg.n
$('nick').oninput=e=>{
 const v=e.target.value.trim()
 const ok=NAME.test(v);e.target.classList.toggle('bad',!ok)
 if(ok){cfg.n=v;msg('');changed()}else msg('Entre 3 e 16 caracteres: letras, algarismos, espaço, _ . -',true)
}
$('copy').onclick=()=>{navigator.clipboard?.writeText($('code').value).then(()=>msg('Código copiado.'),()=>msg('Seleciona o código e copia-o à mão.',true))}
$('apply').onclick=()=>{
 const d=decode($('code').value)
 if(!d)return msg('Código inválido. Começa por SPT1.',true)
 cfg={...cfg,c:d.c,e:d.e,n:d.n};$('nick').value=d.n;$('nick').classList.remove('bad');select(d.st);changed();msg('Código aplicado.')
}
$('code').onkeydown=e=>{if(e.key==='Enter')$('apply').click()}

/* ---------- controlos ---------- */
ACTS.forEach((a,i)=>{
 const b=document.createElement('button');b.innerHTML=a[0]+'<small>'+a[1]+'</small>';b.title=a[0]+' ('+(i+1)+')'
 b.onclick=()=>action(i);$('acts').appendChild(b)
 const m=document.createElement('span');m.style.flex=a[3]-a[2];m.textContent=a[0];$('marks').appendChild(m)
})
$('seq').onclick=sequence
$('pause').onclick=()=>setPlay(false)
$('play').onclick=()=>playing?setPlay(false):(range?setPlay(true):sequence())
$('loop').onclick=()=>{loop=!loop;$('loop').classList.toggle('on',loop)}
$('loop').classList.toggle('on',loop)
$('speed').onchange=e=>speed=+e.target.value
$('time').oninput=e=>{range=null;seek(+e.target.value)}
for(const s in SCENES)$('sc-'+s).onclick=()=>setScene(s)
$('prev').onclick=()=>select(style-1);$('next').onclick=()=>select(style+1)
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1)
$('full').onclick=full
stage.onpointerdown=e=>{if(e.button!==0)return;stage.setPointerCapture(e.pointerId);drag={x:e.clientX,y:e.clientY,t,tx,ty,id:e.pointerId};if(zoom===1){range=null;setPlay(false)}}
stage.onpointermove=e=>{
 if(!drag||drag.id!==e.pointerId)return
 const dx=e.clientX-drag.x,dy=e.clientY-drag.y
 if(zoom>1){tx=drag.tx+dx;ty=drag.ty+dy;layout();return}
 seek(drag.t+dx/stage.clientWidth*T)
}
stage.onlostpointercapture=()=>drag=null
stage.ondblclick=()=>setZoom(zoom===1?2:1)
stage.onwheel=e=>{e.preventDefault();setZoom(zoom-Math.sign(e.deltaY)*.25)}
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||(e.target.matches&&e.target.matches('input,select')))return
 if(e.key==='Escape'){if(document.body.classList.contains('full'))full();else if(!$('collection').hidden)collection(false);return}
 if(!$('collection').hidden)return
 if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();select(style+(e.key==='ArrowRight'?1:-1))}
 else if(/^[1-5]$/.test(e.key))action(+e.key-1)
 else if(e.key==='r'||e.key==='R')$('loop').click()
 else if(e.key==='+'||e.key==='-')setZoom(zoom+(e.key==='+'?.25:-.25))
 else if(e.code==='Space'&&!(e.target.closest&&e.target.closest('button,a'))){e.preventDefault();$('play').click()}
}
window.onresize=layout
hero.onload=layout
$('speed').value='1'
const start=Math.max(0,STYLES.findIndex(s=>s[0]===location.hash.slice(1)))
hero.src=SCENES[scene].src;$('sc-perto').classList.add('on')
changed();select(start)
requestAnimationFrame(tick)
