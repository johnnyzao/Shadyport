const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'
}
function svg(key){return '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[key]+'"/></svg>'}
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))
function toggle(el,on){$(el).classList.toggle('on',on);$(el).setAttribute('aria-pressed',String(on))}
let cursor=null
let index=0,loop=0,zoom=1,tx=0,ty=0,drag=null,clean=false,point=null,timer=0
const orbit=$('orbit'),hero=$('hero'),stage=$('stage'),frame=$('frame')
const pad=n=>String(n).padStart(2,'0')
const views=[
 ['bruma','Bruma','Varanda','Varanda · Unreal 5.9'],
 ['ping','Ping','Ping','Marcação pela mira'],
 ['mapa','Mapa','Carta','Clica no mapa para marcar'],
 ['tabela','Classificações','Classificacoes','Resumo da sessão'],
 ['troca','Equipamento','Troca','Seleção na partida'],
 ['opcoes','Definições','Definicoes','Preferências de jogo'],
 ['controlos','Controlos','Controlos','Escolha do botão de ping'],
 ['garagem','Garagem','HUD','Garagem · Unreal 5.9'],
 ['sinal','No mapa','Mapa','Ping no mapa · Unreal 5.9'],
 ['marcador','Na rua','Marcador','Ping fora do campo de visão'],
 ['arsenal','Arsenal','shortcuts','Doca 07 · Dez espaços ocupados'],
 ['selecao','Seleção','Selecao','Modelo escolhido em jogo'],
 ['primeira','Primeira escolha','dueto','Doca 09 · Uma escolha'],
 ['inventario','Inventário','inventario','Doca 09 · Três espaços ocupados'],
 ['atalhos','As tuas escolhas','atalhos','Doca 09 · Dez atalhos']
]
const src=i=>i>=12?'cenas/'+views[i][2]+'.png':i===10?'cenas/shortcuts.png':'cenas/baia/'+views[i][2]+'.png'
const atHash=()=>Math.max(0,views.findIndex(d=>d[0]===location.hash.slice(1).replace(/^baia-/,'').replace(/^original$/,'bruma')))
function cards(){
 for(const parent of ['rail','grid']){
  $(parent).replaceChildren()
  views.slice(0,parent==='rail'?6:views.length).forEach(([id,name],i)=>{
   const b=document.createElement('button');b.className='item'
   b.innerHTML='<img draggable="false" alt="" src="'+src(i)+'"><span>'+name+'<small>'+pad(i+1)+'</small></span>'
   b.onclick=()=>{collection(false);select(i)}
   $(parent).appendChild(b)
  })
 }
}
function picture(){
 const [id,name]=views[index]
 const photo=$('photo')
 photo.style.objectFit=index>=12&&!clean?'contain':'cover'
 photo.src=clean?'cenas/referencia.jpg':src(index)
 photo.alt=clean?'Bruma 05 aprovado · estudo em HTML':name+' no Unreal Engine 5.9'
 $('number').textContent=clean?'05':pad(index+1)
 $('name').textContent=clean?'Original':name
 $('finish').textContent=clean?'Estudo aprovado · Série 02':views[index][3]
 for(const b of document.querySelectorAll('[data-mode]')){
  const on=!clean&&b.dataset.mode===(['partida','partida','mapa','tabela','partida','opcoes','opcoes','partida','mapa','partida','partida','partida','partida','partida','partida'][index])
  b.classList.toggle('on',on);b.setAttribute('aria-pressed',String(on))
 }
 for(const [key,i] of [['clean',-1],['marker',1],['swap',4],['keys',6],['arsenal',index>=12?index:10]])toggle(key,i<0?clean:!clean&&index===i)
 toggle('baia',!clean&&index!==10&&index<12)
 for(const parent of ['rail','grid'])Array.from($(parent).children).forEach((b,j)=>{
  b.classList.toggle('on',j===index&&!clean);b.setAttribute('aria-pressed',String(j===index&&!clean))
 })
 const hash='#'+(clean?'original':id)
 if(location.hash!==hash)history.replaceState(null,'',hash)
 pins()
}
function place(x,y){
 if(point&&Math.hypot((point.x-x)*480,(point.y-y)*368)<2.5)point=null
 else point={x,y}
 clearTimeout(timer)
 if(point)timer=setTimeout(()=>{point=null;pins()},20000)
 pins()
}
function pins(){
 hero.replaceChildren()
 if(!clean&&[5,6].includes(index)){
  const rect=(css,label,fn)=>{
   const b=document.createElement('button');b.style.cssText='position:absolute;'+css
   b.setAttribute('aria-label',label);b.onclick=fn;hero.appendChild(b)
  }
  rect('left:379px;top:664px;width:411px;height:68px',index===5?'Controlos':'Voltar às definições',()=>select(index===5?6:5))
  if(index===5)rect('left:811px;top:664px;width:411px;height:68px','Voltar à partida',()=>select(0))
 }
 if(clean)return
 if(index===2){
  hero.innerHTML='<div class="map" role="img" aria-label="Carta interativa"></div><button class="leave" aria-label="Voltar à partida"></button>'
  const map=hero.querySelector('.map')
  map.onpointermove=e=>{
   const r=map.getBoundingClientRect()
   cursor=[(e.clientX-r.left)/r.width,(e.clientY-r.top)/r.height]
  }
  map.onpointerleave=()=>{cursor=null}
  map.onpointerdown=e=>{
   if(e.button!==0&&e.button!==1)return
   e.preventDefault();e.stopPropagation();stop()
   const r=map.getBoundingClientRect()
   cursor=[(e.clientX-r.left)/r.width,(e.clientY-r.top)/r.height]
   place(...cursor)
  }
  hero.querySelector('.leave').onclick=()=>select(0)
  if(point){
   const el=document.createElement('div')
   el.className='ping';el.style.left=point.x*100+'%';el.style.top=point.y*100+'%'
   const [x,y]=originBaia
   const meters=Math.hypot((190-point.y*368)-x/100,(point.x*480-240)-y/100)
   el.innerHTML='<span>Tu · '+Math.round(meters)+' m</span>';map.appendChild(el)
  }
 }else if(point&&index===0){
  const [x,y]=originBaia
  const mx=Math.max(0,Math.min(352,y/100+240-64))
  const my=Math.max(0,Math.min(368-128*152/184,190-x/100-64*152/184))
  const u=(point.x*480-mx)*184/128,v=(point.y*368-my)*184/128
  const f=Math.max(1,Math.abs(u-92)/82,Math.abs(v-76)/66)
  const el=document.createElement('div')
  el.className='ping mini';el.style.left=(150+(u-92)/f)+'px';el.style.top=(122+(v-76)/f)+'px';hero.appendChild(el)
 }
}
function select(i,keep=false){
 if(!keep)stop()
 cursor=null;clean=false;index=(i+views.length)%views.length
 setZoom(1);picture()
 if(!keep)orbit.focus({preventScroll:true})
}
function collection(on){
 stop();$('collection').hidden=!on;$('viewer').hidden=on;$('rail').hidden=on
 toggle('one',!on);toggle('all',on)
 if(!on)layout()
}
function stop(){
 clearInterval(loop);loop=0;toggle('play',false)
 $('play').innerHTML=svg('play');$('play').title='Reproduzir sequência';$('play').setAttribute('aria-label',$('play').title)
}
function autoplay(){
 if(loop)return stop()
 toggle('play',true);$('play').innerHTML=svg('pause');$('play').title='Pausar sequência';$('play').setAttribute('aria-label',$('play').title)
 loop=setInterval(()=>select(index+1,true),2700)
}
function layout(){
 if($('viewer').hidden)return
 const w=orbit.clientWidth,h=orbit.clientHeight,full=document.body.classList.contains('full')
 const room=full||w<576?0:w<1141?96:Math.max(140,w*.14)
 const scale=Math.min((w-room)/1600,h/900)
 frame.style.width=1600*scale+'px';frame.style.height=900*scale+'px'
 frame.style.transform='translate(-50%,-50%)'
 const mx=800*scale*(zoom-1),my=450*scale*(zoom-1)
 tx=Math.max(-mx,Math.min(mx,tx));ty=Math.max(-my,Math.min(my,ty))
 stage.style.transform='translate('+(tx-mx)+'px,'+(ty-my)+'px) scale('+zoom*scale+')'
 orbit.classList.toggle('zoom',zoom>1)
}
function setZoom(z){zoom=Math.max(1,Math.min(3,z));$('scale').textContent=Math.round(zoom*100)+'%';$('minus').disabled=zoom===1;$('plus').disabled=zoom===3;layout()}
orbit.onpointerdown=e=>{
 if(e.button!==0||e.target.closest('button'))return
 orbit.setPointerCapture(e.pointerId)
 drag={x:e.clientX,y:e.clientY,tx,ty,id:e.pointerId}
}
orbit.onpointermove=e=>{
 if(!drag||drag.id!==e.pointerId||zoom===1)return
 tx=drag.tx+e.clientX-drag.x;ty=drag.ty+e.clientY-drag.y;layout()
}
orbit.onpointerup=e=>{
 if(drag&&zoom===1&&Math.abs(e.clientX-drag.x)>65)select(index+(e.clientX<drag.x?1:-1))
 drag=null
}
orbit.onlostpointercapture=()=>drag=null
orbit.ondblclick=e=>{if(!e.target.closest('button'))setZoom(zoom===1?1.75:1)}
orbit.onwheel=e=>{e.preventDefault();setZoom(zoom-Math.sign(e.deltaY)*.25)}
function full(){document.body.classList.toggle('full');setZoom(1);orbit.focus({preventScroll:true})}
for(const b of document.querySelectorAll('[data-mode]'))b.onclick=()=>select(({partida:0,mapa:2,tabela:3,opcoes:5})[b.dataset.mode])
$('baia').onclick=()=>select(0)
$('clean').onclick=()=>{stop();clean=!clean;setZoom(1);picture()}
$('marker').onclick=()=>select(index===1?0:1)
$('swap').onclick=()=>select(index===4?0:4)
$('arsenal').onclick=()=>select(({10:12,12:13,13:14,14:0})[index]??10)
$('keys').onclick=()=>select(index===6?5:6)
$('prev').onclick=()=>select(index-1);$('next').onclick=()=>select(index+1)
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1)
$('play').onclick=autoplay;$('full').onclick=$('back').onclick=full
orbit.onauxclick=e=>e.preventDefault()
orbit.addEventListener('pointerdown',e=>{if(e.button===1&&index!==2){e.preventDefault();select(index===1?0:1)}})
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||e.repeat)return
 if(e.key==='Escape'){
  if(!$('collection').hidden)collection(false)
  else if(document.body.classList.contains('full'))full()
  else select(index===6?5:index!==0||clean?0:5)
  return
 }
 if($('viewer').hidden)return
 if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();select(index+(e.key==='ArrowRight'?1:-1))}
 if(e.key==='+'||e.key==='-')setZoom(zoom+(e.key==='+'?.25:-.25))
 if(e.code==='Space'&&!e.target.closest('button,a')){e.preventDefault();autoplay()}
 if(e.code==='KeyM')select(index===2?0:2)
 if(e.code==='KeyK')select(index===13?14:13)
 if(e.code==='KeyQ')select(index===4?0:4)
 if(e.code==='KeyY'){
  if(index===2&&!clean){if(cursor){stop();place(...cursor)}}
  else select(index===1?0:1)
 }
 if(e.key==='Tab'&&!e.shiftKey&&(e.target===document.body||e.target===orbit)){e.preventDefault();const leaving=index===3;select(leaving?0:3);if(leaving)$('next').focus()}
 if(/^[1-9]$/.test(e.key))select(+e.key-1)
}
function init(){
 cards();index=atHash();clean=location.hash==='#original';picture();setZoom(1)
}
window.onhashchange=init
window.onresize=layout
document.onvisibilitychange=()=>{if(document.hidden)stop()}
const originBaia=[880,0]
init()