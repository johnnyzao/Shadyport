const $=id=>document.getElementById(id)
const shapes={
 replay:'M3 11a9 9 0 1 1 3 8M3 4v7h7',back:'M21 12H3m7-7-7 7 7 7',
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
const items=[['Vaga','Vaga','Grafite e aço'],['Brasa','Brasa','Carvão e nogueira'],['Salina','Salina','Areia e basalto'],['Falesia','Falésia','Nogueira e aço'],['Duna','Duna','Verde-oliva e grafite'],['Norte','Norte','Azul-petróleo e carvão'],['Basalto','Basalto','Óxido e madeira']]
const pic=(i,f)=>items[i][0]+'/'+f+'.webp'
const cached=new Map()
let loop=false
const pad=n=>String(n).padStart(2,'0'),rad=Math.PI/180
const models=[]
let index=0,mode='hero',rot=0,tilt=-15,zoom=1,tx=0,ty=0,drag=null,spin=false,playing=false,at=0,rate=1,raf=0,prev=0,paint
const canvas=$('hero'),orbit=$('orbit'),track=$('track')
const film=$('film')
function toggle(el,on){$(el).classList.toggle('on',on);$(el).setAttribute('aria-pressed',String(on))}
for(const parent of ['rail','grid']){
 items.forEach((v,i)=>{
 const b=document.createElement('button');b.className='item'
 b.innerHTML='<img draggable="false" alt="" src="'+pic(i,48)+'"><span>'+v[1]+'<small>'+pad(i+1)+'</small></span>'
 b.onclick=()=>{collection(false);select(i)}
 $(parent).appendChild(b)
 })
}
function updateLink(){
 const a=$('download')
 a.download='FUGA-Impactos-02-'+mixTitle()+'.zip'
 a.title='Descarregar '+Object.keys(BANK[version]).length+' WAV · '+mixTitle()
 a.setAttribute('aria-label',a.title)
 a.querySelector('span').textContent='WAV · '+mixTitle()
 a.onclick=()=>{a.href=archiveURL(version)}
 $('model').href='modelos/'+items[index][0]+'.glb'
}
function mixTitle(){return document.querySelector('[data-v="'+version+'"]').textContent}
function collection(on){
 $("workspace").hidden=on
 stop()
 $('collection').hidden=!on;$('viewer').hidden=on;$('rail').hidden=on;updateLink(on)
 toggle('one',!on);toggle('all',on)
 if(!on)layout()
}
function select(i){
 stop()
 index=(i+items.length)%items.length
 const [id,name,finish]=items[index]
 $('name').textContent=name;$('number').textContent='Estaleiro '+pad(index+1)+' / 07'
 $('finish').textContent=finish+' · Mate'
 updatePanel()
 canvas.alt='Modelo 3D de '+name+' no Unreal Engine'
 for(const parent of ['rail','grid'])Array.from($(parent).children).forEach((b,j)=>{b.classList.toggle('on',j===index);b.setAttribute('aria-pressed',String(j===index))})
 const rail=$('rail'),active=rail.children[index]
 if(rail.scrollWidth>rail.clientWidth){
  const shift=active.getBoundingClientRect().left-rail.getBoundingClientRect().left
  if(shift<0)rail.scrollLeft+=shift
  else if(shift+active.offsetWidth>rail.clientWidth)rail.scrollLeft+=shift+active.offsetWidth-rail.clientWidth
 }
 track.max=48
 at=0;rot=0;tilt=-15
 change('hero')
 try{history.replaceState(null,'','#'+id.toLowerCase())}catch{}
}
function label(id,key,title){
 $(id).innerHTML=svg(key);$(id).title=title;$(id).setAttribute('aria-label',title)
}
function stop(){
 interrupt()
 playing=false;spin=false;cancelAnimationFrame(raf);raf=0
 label('play','play','Rodar automaticamente');toggle('play',false)
 label('playclip','play',at>=Number(track.max)?'Repetir':'Reproduzir')
}
function styleView(key){
 mode=key
 const clip=key==='clip'
 $('viewer').classList.toggle('cinema',clip)
 canvas.hidden=clip;film.hidden=!clip;$('cliplabel').hidden=!clip
 for(const k of ['spin','side','top'])toggle(k,key===k||(key==='hero'&&k==='spin'))
 $('deck').hidden=key!=='clip';$('tools').hidden=key==='clip'
 orbit.style.cursor=key==='clip'?'ew-resize':'grab'
}
function change(key){stop();styleView(key);if(key==='spin'){rot=0;tilt=-15}setZoom(1)}
function setZoom(z){
 zoom=Math.min(3,Math.max(.75,z))
 if(zoom<=1){tx=ty=0}
 $('scale').textContent=Math.round(zoom*100)+'%'
 $('hint').lastElementChild.textContent=mode==='clip'?(solo?'Impacto isolado':'Arrasta para rever'):zoom>1?'Arrasta para deslocar':'Arrasta para rodar'
 layout()
}
function clipId(){return gesture===1?'reload':surface===1?'body':mats[surface][0]}
function framePath(frame){return 'seq/'+items[index][0].toLowerCase()+'/'+clipId()+'-'+pad(frame)+'.webp'}
function warm(f){
 if(!cached.has(f)){
  const img=new Image();img.src=f;cached.set(f,img)
  if(cached.size>85)cached.delete(cached.keys().next().value)
 }
 return cached.get(f)
}
async function preload(){
 const playId=token
 const paths=Array.from({length:FRAMES[index][clipId()]},(_,j)=>framePath(j))
 async function ready(path){
  for(let n=0;n<3 && token===playId;n++){
   const img=warm(path)
   try{await img.decode();return}
   catch(e){
    if(img.naturalWidth)return
    if(cached.get(path)===img)cached.delete(path)
    if(n===2)throw e
    await new Promise(resolve=>setTimeout(resolve,70*(n+1)))
   }
  }
 }
 // Keep the first view responsive when the local server is opening several files at once.
 for(let i=0;i<paths.length && token===playId;i+=4)await Promise.all(paths.slice(i,i+4).map(ready))
}
function layout(){
 if($('viewer').hidden)return
 const w=orbit.clientWidth,h=orbit.clientHeight
 if(!(w&&h))return
 if(mode==='clip'){
  const last=FRAMES[index][clipId()]-1
  const path=framePath(Math.min(last,Math.floor(at/2)+(solo?2:0)))
  if(film.getAttribute('src')!==path)film.src=path
  track.value=at;track.style.setProperty('--p',100*at/track.max+'%')
  const s=n=>(n/48).toFixed(2).replace('.',',')
  $('clock').textContent=s(at)+' / '+s(+track.max)+' s'
  return
 }
 const frame=mode==='hero'?3:mode==='top'?49:mode==='side'?48:((Math.round(rot/7.5)%48)+48)%48
 const path=pic(index,frame)
 if(canvas.getAttribute('src')!==path)canvas.src=path
 if(frame<48)for(const d of [1,-1,2])warm(pic(index,(frame+48+d)%48))
 const width=Math.min(w*(w<521?1.03:.91),h*1.52,1590)
 const maxX=Math.max(0,(width*zoom-w*.81)/2),maxY=Math.max(0,(width*zoom/2-h*.65)/2)
 tx=Math.max(-maxX,Math.min(tx,maxX));ty=Math.max(-maxY,Math.min(ty,maxY))
 canvas.style.width=width+'px';canvas.style.height=width/2+'px'
 canvas.style.transform='translate('+tx+'px,'+ty+'px) scale('+zoom+')'
}
function tick(now){
 const dt=Math.min(.09,Math.max(0,(now-prev)/1000));prev=now
 if(spin)rot=(rot+dt*47)%360
 if(playing)at=Math.min(+track.max,Math.max(0,(ctx.currentTime-origin)*rate*48))
 layout()
 syncPanel();if(playing&&at>=+track.max){endGesture();return}
 if(spin||playing)raf=requestAnimationFrame(tick)
}
function begin(){prev=performance.now();raf=requestAnimationFrame(tick)}
function autoplay(){
 if(spin)return stop()
 stop()
 if(mode!=='spin'){rot=0;tilt=-15;styleView('spin')}
 spin=true;label('play','pause','Pausar rotação');toggle('play',true);begin()
}
function animate(){
 if(playing){const pending=queue;stop();queue=pending;syncPanel();return}
 if(mode==='clip' && at<+track.max-.01) launch(gesture,{seek:at,isolated:solo,hold:true,rest:queue.length?queue:null})
 else launch(gesture,{isolated:solo,hold:true})
}
function seek(x){stop();at=Math.max(0,Math.min(+track.max,x));layout();syncPanel()}
track.oninput=()=>seek(+track.value)
$('slow').onclick=()=>{let on=playing,where=at;rate=rate===1?.5:rate===.5?.25:1;$('slow').textContent=String(rate).replace('.',',')+'×';if(on)launch(gesture,{seek:where,isolated:solo,hold:true,rest:queue.length?queue:null})}
$('still').onclick=()=>change('hero')
$('playclip').onclick=animate
$('again').onclick=()=>launch(gesture,{isolated:solo,hold:true})

function turn(d){
 stop()
 if(mode!=='spin'){rot=0;tilt=-15;styleView('spin')}
 rot+=d;layout()
}
orbit.onpointerdown=e=>{
 if(e.button===2){e.preventDefault();launch(1);return}if(e.button!==0)return
 orbit.setPointerCapture(e.pointerId)
 drag={x:e.clientX,y:e.clientY,rot:mode==='hero'?22.5:mode==='spin'?rot:0,tilt:mode==='top'?-90:mode==='side'?0:mode==='hero'?-19:tilt,tx,ty,at,id:e.pointerId}
}
orbit.onpointermove=e=>{
 if(!drag||drag.id!==e.pointerId){orbit.style.cursor=mannequinAt(e)?'crosshair':'';return}
 const dx=e.clientX-drag.x,dy=e.clientY-drag.y
 if(!drag.moved && Math.hypot(dx,dy)<5)return
 if(!drag.moved){drag.moved=true;stop()}
 if(mode==='clip')return seek(drag.at+dx/orbit.clientWidth*track.max)
 if(zoom>1&&!e.shiftKey){tx=drag.tx+dx;ty=drag.ty+dy;layout();return}
 if(Math.hypot(dx,dy)>2){
 styleView('spin');rot=drag.rot+dx*360/Math.min(810,orbit.clientWidth);tilt=drag.tilt+dy*.43;layout()
 }
}
function mannequinAt(e){
 if(mode!=='clip'||gesture===1||surface<1||surface>3)return 0
 const r=film.getBoundingClientRect(),k=Math.min(r.width/960,r.height/540)
 const x=Math.abs((e.clientX-r.left-r.width/2)/k),y=(e.clientY-r.top-r.height/2)/k+270
 const high=surface===2
 if(x<=45&&y>=(high?221:103)&&y<=(high?319:199))return 2
 if(x<=92&&y>(high?319:199)&&y<=540)return 3
 return 0
}
orbit.onpointerup=e=>{
 if(drag&&drag.id===e.pointerId&&!drag.moved){
  ouvirZona(mannequinAt(e)||surface)
 }
 drag=null
}
orbit.oncontextmenu=e=>e.preventDefault()
orbit.onlostpointercapture=()=>drag=null

orbit.onwheel=e=>{e.preventDefault();if(mode!=='clip')setZoom(zoom-Math.sign(e.deltaY)*.25)}
function full(){
 const on=document.body.classList.toggle('full')
 label('wide',on?'exit':'full',on?'Repor vista':'Expandir vista');label('full',on?'exit':'full',on?'Repor vista':'Expandir vista');layout()
}
for(const k of ['spin','side','top'])$(k).onclick=()=>change(k==='spin'?'hero':k)
$('prev').onclick=()=>{select(index-1)};$('next').onclick=()=>{select(index+1)}
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1)
$('play').onclick=autoplay;$('full').onclick=$('wide').onclick=full
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||$('about').open||$('listen').open||e.repeat)return
 if(e.key==='Escape'){if(!$('collection').hidden)collection(false);else if(mode==='clip')change('hero');else if(document.body.classList.contains('full'))full();else change('hero');return}
 if($('viewer').hidden||e.target===$('volume')&&e.key.startsWith('Arrow'))return
 if(/^[1-7]$/.test(e.key)){select(+e.key-1);return}
 const k=e.key.toLowerCase()
 if(k==='v'){ouvirProposta(mixes[(mixes.indexOf(version)+1)%5]);return}
 if(k==='h'||k==='c'){ouvirZona(k==='h'?2:3);return}
 if(k==='r'||k==='f'){launch(k==='r'?1:0);return}
 if((e.key==='ArrowRight'||e.key==='ArrowLeft')&&e.target!==track){
 e.preventDefault();let d=e.key==='ArrowRight'?1:-1;stop();if(e.shiftKey){if(mode==='clip')seek(at+d);else turn(d*7.5)}else {select(index+d)}
 }
 if(mode!=='clip'&&(e.key==='+'||e.key==='-'))setZoom(zoom+(e.key==='+'?.25:-.25))
 if(e.code==='Space' && e.target!==$('match') && e.target!==$('volume')){e.preventDefault();animate()}
}
function byHash(){const id=items.findIndex(i=>[i[0].toLowerCase(),i[2].toLowerCase()].includes(location.hash.slice(1).toLowerCase()));if(!$('collection').hidden)collection(false);select(id<0?0:id)}
window.onresize=layout
new ResizeObserver(layout).observe(orbit)
window.onhashchange=byHash
document.onvisibilitychange=()=>{if(document.hidden)stop()}
let version='direto',gesture=0,surface=2,solo=false,take=0
let zonaComparada=2
const eZonaDoManequim=zona=>zona===2||zona===3
function ouvirZona(zona){
 surface=zona
 launch(0,{isolated:solo,hold:true})
}
function ouvirProposta(mistura){
 version=mistura
 launch(gesture,{isolated:solo,hold:true})
}
let ctx,master,origin=0,source=null,bus=null,token=0,timer=0,queue=[],savedVolume=65
const buffers=new Map(),labels=['Disparar','Recarregar']
const mixes=['direto','cinema','arcade','pop','neon']
const diffs={"direto": "Estalo húmido e pancada curta", "cinema": "Rebentamento grave, com cauda", "arcade": "Fibras a partir e tecido rasgado", "pop": "Salpicos densos e som abafado", "neon": "Quebra dupla e impacto pesado", "anterior": "Seco da galeria anterior"}
const mats=[['air','Ar'],['person','Personagem'],['head','Cabeça'],['body','Corpo'],['wall','Parede'],['metal','Metal'],['wood','Madeira'],['glass','Vidro']]
const matPaths=[
 'M3 9h11c4 0 4-6 0-5M2 13h16c4 0 4-5 1-5M5 17h7c4 0 4 5 0 4',
 'M15.5 7.5a3.5 3.5 0 1 1-7 0 3.5 3.5 0 0 1 7 0ZM5 20v-1a7 5 0 0 1 14 0v1Z',
 'M2 5h20v14H2zM2 10h20M2 15h20M9 5v5m6 0v5m-6 0v4',
 'M5 4h14v4h-5v8h5v4H5v-4h5V8H5z',
 'M4 3h16v18H4zM10 3v18m6-18c-5 8 3 10 0 18M7 9v6',
 'M5 4h14v16H5zM10 12l5-5m-4 9 4-4'
]
matPaths.splice(2,0,'M6 17v-6a6 6 0 0 1 12 0v6l-4 4h-4zM7 12h10M12 2v3M3 11h3M18 11h3','M9 4l-6 3v6l3 1 1-3v10h10V11l1 3 3-1V7l-6-3a3 3 0 0 1-6 0Z')
const pointerPaths=['M12 3a7 7 0 0 0-7 7v4a7 7 0 0 0 14 0v-4a7 7 0 0 0-7-7Zm0 0v8M5 11h14','M6 10V9a6 6 0 0 1 5-5v6Z','M18 10V9a6 6 0 0 0-5-5v6Z']
const audioGlyph='M4 9h4l5-4v14l-5-4H4z'
const iconPath=d=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+d+'"/></svg>'
const pointer=i=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+pointerPaths[0]+'"/><path fill="currentColor" d="'+pointerPaths[i]+'"/></svg>'
const buttons=labels.map((title,i)=>{
 const b=document.createElement('button');b.className='act'
 b.setAttribute('aria-label','Reproduzir '+title.toLowerCase());b.title=['Disparar · F ou clique esquerdo','Recarregar · R ou clique direito'][i]
 b.innerHTML='<span class="listen"></span><span class="actname">'+title+'</span><span aria-hidden="true" class="wave"></span><span class="shortcut">'+(i>1?pointer(i-1):'<kbd>'+['F','R'][i]+'</kbd>')+'</span>'
 b.onclick=()=>launch(i,{hold:true});$('gestures').append(b);return b
})
const tiles=mats.map(([m,title],i)=>{
 const b=document.createElement('button')
 b.innerHTML=iconPath(matPaths[i])+'<span>'+title+'</span>';b.title=i?'Ouvir o contacto com '+title.toLowerCase():'Ouvir só o disparo'
 b.classList.toggle('impact-zone',eZonaDoManequim(i))
 b.onclick=()=>ouvirZona(i)
 $('materials').append(b);return b
})
function impact(){return mats[surface][0]+'_'+take}
function hasContact(){return surface!==0 && !!BANK[version][impact()]}
function keysFor(i,iso=false) {
 if(i===1)return [['reload'+index+'_'+take,0]]
 const entries=iso?[]:[['shot'+index+'_'+take,0]]
 if(hasContact()) entries.push([impact(),iso?0:.056])
 return entries
}
function matchGain(k){
 if(!$('match').checked)return 1
 const levels=Object.values(BANK).filter(b=>b[k]).map(b=>b[k][1])
 return Math.min(...levels)/BANK[version][k][1]
}
function pcm(k) {
 const key=version+'-'+k
 if(!buffers.has(key)){
  const bytes=Uint8Array.from(atob(BANK[version][k][0]),c=>c.charCodeAt(0))
  const ints=new Int16Array(bytes.buffer,44)
  buffers.set(key,Float32Array.from(ints,x=>x/32768))
 }
 return buffers.get(key)
}
function renderAudio(i,iso=false){
 const list=keysFor(i,iso),len=Math.max(...list.map(([key,delay])=>pcm(key).length+Math.round(48000*delay)))
 const x=new Float32Array(len)
 for(const [key,d] of list){
  const y=pcm(key),off=Math.round(d*48000),g=matchGain(key)
  for(let t=0;t<y.length;t++)x[t+off]+=y[t]*g
 }
 let peak=0
 for(const y of x)peak=Math.max(peak,Math.abs(y))
 if(peak>.98)for(let j=0;j<x.length;j++)x[j]*=.98/peak
 return x
}
function waveform(b,x){
 const marks=[],N=55,hop=Math.ceil(x.length/N)
 for(let j=0;j<N;j++){
  let peak=0;for(let i=j*hop;i<(j+1)*hop&&i<x.length;i++)peak=Math.max(peak,Math.abs(x[i]))
  const h=Math.min(15,1+19*Math.pow(peak,.84))
  marks.push('M'+(1+j*3)+' '+(16-h).toFixed(1)+'V'+(16+h).toFixed(1))
 }
 const s='<svg viewBox="0 0 165 32" preserveAspectRatio="none"><path d="'+marks.join('')+'"/></svg>'
 b.querySelector('.wave').innerHTML=s+s
}
function updatePanel(){
 updateLink()
 document.querySelectorAll('[data-v]').forEach(b=>{b.classList.toggle('selected',b.dataset.v===version);b.setAttribute('aria-pressed',String(b.dataset.v===version))})
 tiles.forEach((b,j)=>{b.classList.toggle('selected',surface===j);b.setAttribute('aria-pressed',String(surface===j))})
 $('solo').disabled=!hasContact()
 $('solo').setAttribute('aria-pressed',String(solo))
 $('solo').title=solo?'Ouvir impacto com disparo':'Ouvir só o impacto'
 $('tone').textContent=diffs[version]
 $('cliplabel').textContent=items[index][1]+'   /   '+(gesture?'Recarga':(solo?'Impacto · ':'')+mats[surface][1])+'   /   '+mixTitle()
 for(let n=0;n<2;n++)toggle('take'+n,take===n)

 buttons.forEach((b,i)=>waveform(b,renderAudio(i,solo&&i===0)))
 syncPanel()
}
function syncPanel(){
 const active=mode==='clip'
 buttons.forEach((b,i)=>{
  const chosen=i===gesture
  b.classList.toggle('chosen',chosen)
  b.classList.toggle('running',chosen&&playing)
  const kind=chosen&&playing?'replay':'play',k=b.querySelector('.listen')
  if(k.dataset.name!==kind){k.innerHTML=svg(kind);k.dataset.name=kind}
  b.style.setProperty('--pos',(chosen&&active?at*100/(Number(track.max)||1):0)+'%')
 })
 $('demo').classList.toggle('running',queue.length>0)
 $('solo').classList.toggle('running',solo&&playing)
}
function updateVolume(){
 const value=+$('volume').value
 $('volume').style.setProperty('--p',value+'%')
 $('vol').textContent=value+'%'
 const action=value?'Silenciar':'Repor som'
 $('mute').innerHTML=iconPath(audioGlyph+(value?'M16 9a5 5 0 0 1 0 6m3-9a9 9 0 0 1 0 12':'M17 10l5 5m0-5-5 5'))
 $('mute').title=action;$('mute').setAttribute('aria-label',action)
 if(master)master.gain.setTargetAtTime(value*.0089,ctx.currentTime,.008)
}
$('volume').oninput=updateVolume
$('mute').onclick=()=>{const v=+$('volume').value;if(v)savedVolume=v;$('volume').value=v?0:savedVolume;updateVolume()}
updateVolume()
function interrupt(){
 if($('pair').dataset.running){$('pair').innerHTML=svg('play')+'Ouvir par';delete $('pair').dataset.running}
 ++token;clearTimeout(timer);queue=[]
 if(source){
  const t=ctx.currentTime
  bus.gain.cancelScheduledValues(t);bus.gain.setTargetAtTime(0,t,.0035)
  try{source.stop(t+.022)}catch{}source=null
 }
 if($('compare').dataset.running){$('compare').innerHTML=svg('play')+'Comparar 5';delete $('compare').dataset.running}
 if($('demo').dataset.running){$('demo').innerHTML=svg('play')+'Ouvir tudo';delete $('demo').dataset.running}
 queueMicrotask(syncPanel)
}
function resumeAudio(){
 if(!ctx){ctx=new AudioContext({latencyHint:'interactive'});master=ctx.createGain();master.gain.value=+$('volume').value*.0089;master.connect(ctx.destination)}
 return ctx.state==='running'?Promise.resolve():ctx.resume()
}
async function launch(i,opts={}){
 stop()
 const thisPlay=token
 $('notice').textContent=''
 try{
  const ready=resumeAudio()
  gesture=i;solo=!!opts.isolated
  if(i===0&&eZonaDoManequim(surface))zonaComparada=surface
  if(!hasContact()||i===1)solo=false
  if(opts.rest){
   queue=opts.rest
   const duo=opts.duo||queue[0]?.[4]
   const compare=!duo&&(opts.compare||queue[0]?.[2])
   const b=$(duo?'pair':compare?'compare':'demo')
   b.dataset.running='1'
   b.innerHTML='<span class="stop"></span>Parar'+(compare?' · '+(mixes.indexOf(version)+1)+'/5':'')
  }
  const x=renderAudio(i,solo)
  const frames=FRAMES[index][clipId()]*2
  track.max=solo?x.length/1000:Math.max(frames,x.length/1000)
  at=Math.min(opts.seek||0,+track.max-.02)
  styleView('clip');setZoom(1);updatePanel()
  await Promise.all([ready,preload()])
  if(token!==thisPlay)return
  const buffer=ctx.createBuffer(1,x.length,48000);buffer.getChannelData(0).set(x)
  source=ctx.createBufferSource();source.buffer=buffer;source.playbackRate.value=rate
  bus=ctx.createGain();source.connect(bus).connect(master)
  const start=ctx.currentTime+.012
  if(at>0){bus.gain.setValueAtTime(0,start);bus.gain.linearRampToValueAtTime(1,start+.004)}
  origin=start-at/(48*rate)
  if(at/48<buffer.duration)source.start(start,at/48)
  playing=true;label('playclip','pause','Pausar');syncPanel();begin()
 }catch(e){if(token===thisPlay){stop();$('notice').textContent='Não foi possível carregar a ação. Tenta novamente.';console.error(e)}}
}
function endGesture(){
 const remain=queue
 stop()
 if(!remain.length&&loop){timer=setTimeout(()=>launch(gesture,{isolated:solo,hold:true}),240);return}
 if(remain.length){
  const duo=remain[0][4],compare=!duo&&!!remain[0][2],btn=$(duo?'pair':compare?'compare':'demo')
  queue=remain;btn.dataset.running='1';btn.innerHTML='<span class="stop"></span>Parar'+(compare?' · '+(mixes.indexOf(version)+1)+'/5':'')
  timer=setTimeout(()=>{
   const [[g,s,m,iso],...rest]=remain
   if(s!=null)surface=s
   if(m)version=m
   launch(g,{rest,isolated:iso,compare,duo})
  },compare?300:185)
 }
}
$('chooseBody').value='cinema'
$('chooseBody').onchange=$('chooseHead').onchange=stop
$('pair').onclick=()=>{
 if($('pair').dataset.running){stop();return}
 loop=false;toggle('repeat',false)
 version=$('chooseHead').value;surface=2
 launch(0,{duo:true,isolated:solo,rest:[[0,3,$('chooseBody').value,solo,true]]})
}
$('compare').onclick=()=>{
 if($('compare').dataset.running){stop();return}
 loop=false;toggle('repeat',false);version=mixes[0]
 surface=zonaComparada
 launch(0,{compare:true,isolated:solo,rest:mixes.slice(1).map(m=>[0,surface,m,solo])})
}
$('demo').onclick=()=>{
 if($('demo').dataset.running){stop();return}
 loop=false;toggle('repeat',false);surface=0;rate=1;$('slow').textContent='1×';launch(0,{rest:[[0,2],[0,3],[1],[0,1],[0,4],[0,5],[0,6],[0,7]]})
}
$('solo').onclick=()=>{if(hasContact())launch(0,{isolated:!solo,hold:true})}
$('match').onchange=()=>{if(mode==='clip')launch(gesture,{isolated:solo,hold:true});else updatePanel()}
document.querySelectorAll('[data-v]').forEach(b=>b.onclick=()=>ouvirProposta(b.dataset.v))
$('credits').onclick=()=>{stop();$('about').showModal()}
$('close').onclick=()=>$('about').close()

for(let j=0;j<2;j++)$('take'+j).onclick=()=>{take=j;launch(gesture,{hold:true,isolated:solo})}
$('repeat').innerHTML=iconPath('M4 10V7h15l-3-3m3 3-3 3M20 14v3H5l3 3m-3-3 3-3')
$('repeat').onclick=()=>{loop=!loop;toggle('repeat',loop);if(loop&&!playing)animate();else if(!loop&&!playing&&!queue.length)clearTimeout(timer)}
const reel=$('reel')
// Keep seeking available even when a static server ignores HTTP Range.
const reelReady=location.protocol==='file:'?Promise.resolve():fetch(reel.src)
 .then(response=>{if(!response.ok)throw Error(response.status);return response.blob()})
 .then(wav=>{reel.src=URL.createObjectURL(wav)})
 .catch(()=>{}) // Leave the original WAV URL as a fallback.
let playRequest=0
async function cueReel(i){
 const request=++playRequest
 await reelReady
 if(request!==playRequest||!$('listen').open)return
 reel.currentTime=i*5
 showSelection()
 try{await reel.play()}catch(err){
  if(request===playRequest&&err.name!=='AbortError')$('tryStyle').textContent='Usa o leitor ou guarda o WAV'
 }
}
const sampleIndex=()=>Math.min(4,Math.floor(reel.currentTime/5))
const marks=mixes.map((mix,i)=>{
 const b=document.createElement('button')
 const name=document.querySelector('[data-v="'+mix+'"]').textContent
 b.innerHTML='<small>0:'+String(i*5).padStart(2,'0')+'</small><strong>'+name+'</strong><span>'+diffs[mix]+'</span>'+svg('play')
 b.onclick=()=>cueReel(i)
 $('playlist').append(b)
 return b
})
function showSelection(){
 marks.forEach((b,i)=>b.setAttribute('aria-pressed',String(i===sampleIndex())))
 $('tryStyle').textContent='Testar '+marks[sampleIndex()].querySelector('strong').textContent
}
reel.ontimeupdate=showSelection
$('audition').onclick=()=>{
 stop();$('listen').showModal();reel.volume=+$('volume').value*.0089
 cueReel(0)
}
$('exitListen').onclick=()=>$('listen').close()
$('listen').onclose=()=>{playRequest++;reel.pause()}
$('tryStyle').onclick=()=>{
 version=mixes[sampleIndex()]
 reel.pause();$('listen').close();ouvirZona(zonaComparada)
}
byHash()
document.body.dataset.ready='true'
