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
// Desert Hawk é o estudo; a PX9-S (Estaleiro 07) fica como referência de som e de forma.
const items=[['DesertHawk','Desert Hawk','Aço escovado e borracha · pistola pesada'],['PX9S','PX9-S','Carvão e nogueira · referência (Estaleiro 07)']]
const pad=n=>String(n).padStart(2,'0'),path=(i,f)=>items[i][0]+'/'+f+'.webp'
let index=0,frame=3,zoom=1,tx=0,ty=0,drag=null,loop=0,mode='spin',serial=0
const hero=$('hero'),orbit=$('orbit')
function toggle(el,on){$(el).classList.toggle('on',on);$(el).setAttribute('aria-pressed',String(on))}
for(const parent of ['rail','grid']){
 items.forEach((v,i)=>{
 const b=document.createElement('button');b.className='item'
 b.innerHTML='<img draggable="false" alt="" src="'+path(i,i?48:48)+'"><span>'+v[1]+'<small>'+pad(i+1)+'</small></span>'
 b.onclick=()=>{collection(false);select(i)}
 $(parent).appendChild(b)
 })
}
function show(src){const token=++serial,img=new Image();img.onload=()=>{if(token===serial)hero.src=img.src};img.src=src}
function draw(f){
 frame=f;show(path(index,f))
 if(f<48)for(const d of [1,-1,2]){const next=new Image();next.src=path(index,(f+d+48)%48)}
}
// Fotograma de uma ação (só a Desert Hawk tem sequências renderizadas).
window.actionFrame=(name,i)=>{if(index!==0)return;show('DesertHawk/'+name+i+'.webp')}
window.restFrame=()=>draw(frame)
window.modelIndex=()=>index
function select(i){
 stop()
 index=(i+items.length)%items.length
 $('name').textContent=items[index][1];$('number').textContent='Estudo '+pad(index+1)+' / 02'
 $('finish').textContent=items[index][2]
 hero.alt='Modelo 3D de '+items[index][1]
 for(const parent of ['rail','grid'])Array.from($(parent).children).forEach((b,j)=>{b.classList.toggle('on',j===index);b.setAttribute('aria-pressed',String(j===index))})
 setZoom(1);draw(frame)
 if(window.onModel)window.onModel(index)
}
function collection(on){
 stop()
 $('collection').hidden=!on;document.querySelector('.stage').hidden=on;$('rail').hidden=on
 toggle('one',!on);toggle('all',on)
 if(!on)layout()
}
function styleView(key){mode=key;for(const k of ['spin','side','top'])toggle(k,key===k)}
function change(key){stop();styleView(key);setZoom(1);draw(key==='side'?48:key==='top'?49:3)}
function turn(delta){let f=frame>=48?0:frame;styleView('spin');draw((f+delta+4800)%48)}
function stop(){
 clearInterval(loop);loop=0;toggle('play',false)
 $('play').innerHTML=svg('play');$('play').title='Rodar automaticamente';$('play').setAttribute('aria-label',$('play').title)
}
function autoplay(){
 if(loop)return stop()
 if(frame>=48)change('spin')
 toggle('play',true);$('play').innerHTML=svg('pause');$('play').title='Pausar';$('play').setAttribute('aria-label','Pausar')
 loop=setInterval(()=>{if(hero.src.endsWith(path(index,frame)))turn(1)},110)
}
function layout(){
 const w=orbit.clientWidth,h=orbit.clientHeight
 const size=Math.min(w*.9,h*1.5,1500)
 const maxX=Math.max(0,(size*zoom-w*.81)/2),maxY=Math.max(0,(size*zoom/2-h*.65)/2)
 tx=Math.max(-maxX,Math.min(tx,maxX));ty=Math.max(-maxY,Math.min(ty,maxY))
 hero.style.width=size+'px';hero.style.height=size/2+'px'
 hero.style.left='50%';hero.style.top='52%'
 hero.style.transform='translate(-50%,-50%) translate('+tx+'px,'+ty+'px) scale('+zoom+')'
}
function setZoom(z){
 zoom=Math.max(.75,Math.min(3,z))
 if(zoom<=1){tx=ty=0}
 $('scale').textContent=Math.round(zoom*100)+'%'
 $('hint').lastElementChild.textContent=zoom>1?'Arrasta para deslocar':'Arrasta para rodar'
 layout()
}
orbit.onpointerdown=e=>{
 if(e.button!==0)return
 stop();if(window.haltAction)window.haltAction();orbit.setPointerCapture(e.pointerId)
 drag={x:e.clientX,y:e.clientY,f:frame>=48?0:frame,tx,ty,id:e.pointerId}
}
orbit.onpointermove=e=>{
 if(!drag||drag.id!==e.pointerId)return
 const dx=e.clientX-drag.x,dy=e.clientY-drag.y
 if(zoom>1&&!e.shiftKey){tx=drag.tx+dx;ty=drag.ty+dy;layout();return}
 if(Math.abs(dx)>3){styleView('spin');const f=(drag.f+Math.round(dx/Math.min(15,orbit.clientWidth/36))+4800)%48;if(frame!==f)draw(f)}
}
orbit.onlostpointercapture=()=>drag=null
orbit.ondblclick=()=>setZoom(zoom===1?1.75:1)
orbit.onwheel=e=>{e.preventDefault();setZoom(zoom-Math.sign(e.deltaY)*.25)}
function full(){
 const on=document.body.classList.toggle('full')
 $('full').innerHTML=svg(on?'exit':'full');$('full').title=on?'Repor vista':'Expandir vista';$('full').setAttribute('aria-label',$('full').title);layout()
}
for(const k of ['spin','side','top'])$(k).onclick=()=>change(k)
$('prev').onclick=()=>select(index-1);$('next').onclick=()=>select(index+1)
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1)
$('play').onclick=autoplay;$('full').onclick=full
window.galleryKey=e=>{
 if(e.key==='Escape'){if(document.body.classList.contains('full'))full();else if(!$('collection').hidden)collection(false);else change('spin');return true}
 if($('collection').hidden===false)return false
 if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();const d=e.key==='ArrowRight'?1:-1;stop();if(e.shiftKey)turn(d);else select(index+d);return true}
 if(e.key==='+'&&e.shiftKey===false&&e.code==='NumpadAdd'){setZoom(zoom+.25);return true}
 if(e.key==='-'&&e.code==='NumpadSubtract'){setZoom(zoom-.25);return true}
 return false
}
window.onresize=layout
document.onvisibilitychange=()=>{if(document.hidden)stop()}
window.selectModel=select
const start=location.hash.slice(1).split('/')[0]
select(Math.max(0,items.findIndex(i=>i[0].toLowerCase()===start)))
