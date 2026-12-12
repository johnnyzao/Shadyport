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
const items=[['Vortice','Vórtice','Karambit','Azul-petróleo e grafite'],['Dueto','Dueto','Butterfly','Nogueira e carvão'],['Vazante','Vazante','Skeleton','Aço e tecido verde-oliva']]
const pad=n=>String(n).padStart(2,'0'),rad=Math.PI/180
const models=[]
let index=0,mode='hero',rot=0,tilt=-15,zoom=1,tx=0,ty=0,drag=null,spin=false,playing=false,at=0,rate=1,raf=0,prev=0,paint
const canvas=$('hero'),orbit=$('orbit'),track=$('track')
canvas.hidden=true;$('fallback').hidden=false
function toggle(el,on){$(el).classList.toggle('on',on);$(el).setAttribute('aria-pressed',String(on))}
for(const parent of ['rail','grid']){
 items.forEach((v,i)=>{
 const b=document.createElement('button');b.className='item'
 b.innerHTML='<img draggable="false" alt="" src="'+i+'.webp"><span>'+v[1]+'<small>'+v[2]+'</small></span>'
 b.onclick=()=>{collection(false);select(i);launch(0)}
 $(parent).appendChild(b)
 })
}
function updateLink(){
 const id=version==='anterior'?'cinema':version, a=$('download')
 const title='Descarregar '+(id==='cinema'?'Cinema':'Direto')+' · 20 WAV'
 a.dataset.pack=id;a.href=archiveURL(id);a.download='FUGA-Facetas-'+id+'.zip'; a.title=title; a.setAttribute('aria-label',title);a.querySelector('span').textContent=version==='anterior'?'Descarregar Cinema':'Descarregar WAV'
}
function collection(on){
 $("workspace").hidden=on
 stop()
 $('collection').hidden=!on;$('viewer').hidden=on;$('rail').hidden=on;updateLink(on)
 toggle('one',!on);toggle('all',on)
 if(!on)layout()
}
function select(i){
 stop()
 index=(i+3)%3;gesture=0;solo=false;take=0;passCount=[0,0]
 const [id,name,type,finish]=items[index]
 $('name').textContent=name;$('number').textContent='Facetas '+pad(index+1)+' / 03'
 $('finish').textContent=type+' · '+finish
 $('fallback').src=index+'.webp'
 updateLink(false);updatePanel()
 canvas.setAttribute('aria-label',type+' '+name+' em 3D')
 for(const parent of ['rail','grid'])Array.from($(parent).children).forEach((b,j)=>{b.classList.toggle('on',j===index);b.setAttribute('aria-pressed',String(j===index))})
 track.max=poses[index].length-52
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
 for(const k of ['spin','side','top'])toggle(k,key===k||(key==='hero'&&k==='spin'))
 $('deck').hidden=key!=='clip';$('tools').hidden=key==='clip'
 orbit.style.cursor=key==='clip'?'ew-resize':'grab'
}
function change(key){stop();solo=false;styleView(key);if(key==='spin'){rot=0;tilt=-15}setZoom(1)}
function setZoom(z){
 zoom=Math.min(3,Math.max(.75,z))
 if(zoom<=1){tx=ty=0}
 $('scale').textContent=Math.round(zoom*100)+'%'
 $('hint').lastElementChild.textContent=mode==='clip'?(solo?'Impacto isolado':'Arrasta para rever'):zoom>1?'Arrasta para deslocar':'Arrasta para rodar'
 layout()
}
function pose(){
 if(mode==='spin'){
  const yo=rot*rad,h=index===0?1.52:0
  return [tilt,0,rot,-.45*Math.cos(yo)+h*Math.sin(tilt*rad)*Math.sin(yo),h*Math.cos(tilt*rad),1,0,0]
 }
 if(mode==='clip'){
  if(gesture!==1||solo)return alternate(at/48)
  const ps=poses[index],i=Math.min(ps.length-52,Math.floor(at)),p=ps[i+51],next=ps[i+52]||p
  return p.map((c,k)=>c+(next[k]-c)*(at-i))
 }
 return poses[index][mode==='hero'?50:mode==='side'?48:49]
}
function layout(){
 if($('viewer').hidden)return
 const w=orbit.clientWidth,h=orbit.clientHeight
 if(!(w&&h))return
 const small=w<=620,clip=mode==='clip'
 let width=Math.min(w*(small?1.01:.922),h*(clip?1.44:1.76),1740)
 const r=playing||spin?Math.min(1.38,1860/w):Math.min(Math.max(window.devicePixelRatio||1,1.66),2,2480/w)
 let q=pose()
 const delta=[26.5,28.7,30.15][index]/width
 const dy=(small?.05:.028)*h
 tx=Math.max(-width*(zoom-.75)*.5,Math.min(tx,width*(zoom-.75)*.5))
 ty=Math.max(-h*(zoom-.75)*.38,Math.min(ty,h*(zoom-.75)*.38))
 if(paint)paint(index,[q[0],q[1],q[2],q[3]*zoom+tx*delta,q[4]*zoom-(ty+dy)*delta,q[5]*zoom,q[6],q[7]],Math.round(w*r),Math.round(h*r),width/w)
 else {
  let f=clip&&gesture===1&&!solo?51+Math.min(Math.floor(+track.max/2),Math.round(at/2))*2:mode==='spin'?((Math.round(rot/7.5)%48)+48)%48:mode==='hero'?50:mode==='side'?48:49
  const path='seq/'+index+'/'+f+'.webp',img=$('fallback')
  if(img.getAttribute('src')!==path)img.src=path
  img.style.width=width+'px';img.style.maxWidth='none'
  img.style.transform='translate('+tx+'px,'+(ty+dy)+'px) scale('+zoom+')'
  if(clip&&gesture!==1&&!solo){const p=alternate(at/48);img.style.transform='translate('+((p[3]+.28)*width/27)+'px,'+((dy-(p[4]-(index===0?1.35:0))*width/27))+'px) rotate('+(-p[1]-9)+'deg) scale('+p[5]+')'}
  if(spin||playing&&gesture===1)for(let k=1;k<=5;k++){
    const j=clip?f+k*2:(f+k)%48
    if(j>=poses[index].length)continue
    const next=new Image();next.src='seq/'+index+'/'+j+'.webp'
  }
 }
 if(clip){
  track.value=at;track.style.setProperty('--p',100*at/track.max+'%')
  const s=n=>(n/48).toFixed(2).replace('.',',')
  $('clock').textContent=s(at)+' / '+s(+track.max)+' s'
 }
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
 if(e.button===2){e.preventDefault();launch(3);return}if(e.button!==0)return
 orbit.setPointerCapture(e.pointerId)
 drag={x:e.clientX,y:e.clientY,rot:mode==='hero'?-16:mode==='spin'?rot:0,tilt:mode==='top'?-90:mode==='side'?0:mode==='hero'?-19:tilt,tx,ty,at,id:e.pointerId}
}
orbit.onpointermove=e=>{
 if(!drag||drag.id!==e.pointerId)return
 const dx=e.clientX-drag.x,dy=e.clientY-drag.y
 if(!drag.moved && Math.hypot(dx,dy)<5)return
 if(!drag.moved){drag.moved=true;stop()}
 if(mode==='clip')return seek(drag.at+dx/orbit.clientWidth*track.max)
 if(zoom>1&&!e.shiftKey){tx=drag.tx+dx;ty=drag.ty+dy;layout();return}
 if(Math.hypot(dx,dy)>2){
 styleView('spin');rot=drag.rot+dx*360/Math.min(810,orbit.clientWidth);tilt=drag.tilt+dy*.43;layout()
 }
}
orbit.onpointerup=e=>{if(drag&&drag.id===e.pointerId&&!drag.moved)launch(2);drag=null}
orbit.oncontextmenu=e=>e.preventDefault()
orbit.onlostpointercapture=()=>drag=null

orbit.onwheel=e=>{e.preventDefault();if(mode!=='clip')setZoom(zoom-Math.sign(e.deltaY)*.25)}
function full(){
 const on=document.body.classList.toggle('full')
 label('full',on?'exit':'full',on?'Repor vista':'Expandir vista');layout()
}
for(const k of ['spin','side','top'])$(k).onclick=()=>change(k==='spin'?'hero':k)
$('prev').onclick=()=>{select(index-1);launch(0)};$('next').onclick=()=>{select(index+1);launch(0)}
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1)
$('play').onclick=autoplay;$('full').onclick=full
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||$('about').open||e.repeat)return
 if(e.key==='Escape'){if(!$('collection').hidden)collection(false);else if(mode==='clip')change('hero');else if(document.body.classList.contains('full'))full();else change('hero');return}
 if($('viewer').hidden||e.target===$('volume')&&e.key.startsWith('Arrow'))return
 if('890'.includes(e.key) && e.key.length===1){select('890'.indexOf(e.key));launch(0);return}
 if(e.key.toLowerCase()==='f'||e.key.toLowerCase()==='i'){e.preventDefault();launch(1);return}
 if(e.key.toLowerCase()==='q'){launch(0);return}
 if((e.key==='ArrowRight'||e.key==='ArrowLeft')&&e.target!==track){
 e.preventDefault();let d=e.key==='ArrowRight'?1:-1;stop();if(e.shiftKey){if(mode==='clip')seek(at+d);else turn(d*7.5)}else {select(index+d);launch(0)}
 }
 if(mode!=='clip'&&(e.key==='+'||e.key==='-'))setZoom(zoom+(e.key==='+'?.25:-.25))
 if(e.code==='Space' && e.target!==$('match') && e.target!==$('volume')){e.preventDefault();animate()}
}
function byHash(){const id=items.findIndex(i=>[i[0].toLowerCase(),i[2].toLowerCase()].includes(location.hash.slice(1).toLowerCase()));if(!$('collection').hidden)collection(false);select(id<0?1:id)}
window.onresize=layout
new ResizeObserver(layout).observe(orbit)
window.onhashchange=byHash
document.onvisibilitychange=()=>{if(document.hidden)stop()}
let version='cinema',gesture=0,surface=0,solo=false,take=0,passCount=[0,0]
let ctx,master,origin=0,source=null,bus=null,token=0,timer=0,queue=[],savedVolume=78
const buffers=new Map(),labels=['Sacar','Inspecionar','Golpe rápido','Golpe forte']
const diffs={cinema:'Metal mais presente e graves mais fortes.',direto:'Cliques curtos e próximos, com pouca reverberação.',anterior:'Primeira versão, com efeitos sintetizados.'}
const mats=[['','Ar'],['Body','Personagem'],['Stone','Parede'],['Metal','Metal'],['Wood','Madeira'],['Glass','Vidro']]
const matPaths=[
 'M3 9h11c4 0 4-6 0-5M2 13h16c4 0 4-5 1-5M5 17h7c4 0 4 5 0 4',
 'M15.5 7.5a3.5 3.5 0 1 1-7 0 3.5 3.5 0 0 1 7 0ZM5 20v-1a7 5 0 0 1 14 0v1Z',
 'M2 5h20v14H2zM2 10h20M2 15h20M9 5v5m6 0v5m-6 0v4',
 'M5 4h14v4h-5v8h5v4H5v-4h5V8H5z',
 'M4 3h16v18H4zM10 3v18m6-18c-5 8 3 10 0 18M7 9v6',
 'M5 4h14v16H5zM10 12l5-5m-4 9 4-4'
]
const pointerPaths=['M12 3a7 7 0 0 0-7 7v4a7 7 0 0 0 14 0v-4a7 7 0 0 0-7-7Zm0 0v8M5 11h14','M6 10V9a6 6 0 0 1 5-5v6Z','M18 10V9a6 6 0 0 0-5-5v6Z']
const audioGlyph='M4 9h4l5-4v14l-5-4H4z'
const iconPath=d=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+d+'"/></svg>'
const pointer=i=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+pointerPaths[0]+'"/><path fill="currentColor" d="'+pointerPaths[i]+'"/></svg>'
const buttons=labels.map((title,i)=>{
 const b=document.createElement('button');b.className='act'
 b.setAttribute('aria-label','Reproduzir '+title.toLowerCase());b.title=['Sacar · Q','Inspecionar · F','Botão esquerdo do rato','Botão direito do rato'][i]
 b.innerHTML='<span class="listen"></span><span class="actname">'+title+'</span><span aria-hidden="true" class="wave"></span><span class="shortcut">'+(i>1?pointer(i-1):'<kbd>'+['Q','F'][i]+'</kbd>')+'</span>'
 b.onclick=()=>launch(i);$('gestures').append(b);return b
})
const tiles=mats.map(([m,title],i)=>{
 const b=document.createElement('button')
 b.innerHTML=iconPath(matPaths[i])+'<span>'+title+'</span>';b.title=i?'Ouvir o contacto com '+title.toLowerCase():'Ouvir só o movimento'
 b.onclick=()=>{surface=i;launch(gesture>=2?gesture:2,{hold:true})}
 $('materials').append(b);return b
})
function keysFor(i,iso=false) {
 if(i<2)return [[items[index][0]+(i?'Inspect':'Draw'),0]]
 const entries=iso?[]:[['Swing'+(i===2?'L':'R')+(take+1),0]]
 if(surface)entries.push([mats[surface][0]+(take+1),iso?0:(i===2?.164:.281)])
 return entries
}
function matchGain(k){
 if(!$('match').checked)return 1
 const levels=Object.values(BANK).map(b=>b[k][1])
 return 10**((Math.min(...levels)-BANK[version][k][1])/20)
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
 $('tone').textContent=diffs[version];updateLink()
 document.querySelectorAll('[data-v]').forEach(b=>{b.classList.toggle('selected',b.dataset.v===version);b.setAttribute('aria-pressed',String(b.dataset.v===version))})
 tiles.forEach((b,j)=>{b.classList.toggle('selected',surface===j);b.setAttribute('aria-pressed',String(surface===j))})
 $('solo').disabled=!surface
 buttons.forEach((b,i)=>waveform(b,renderAudio(i)))
 syncPanel()
}
function syncPanel(){
 const active=mode==='clip'
 buttons.forEach((b,i)=>{
  const chosen=i===gesture&&(!solo||!active)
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
 ++token;clearTimeout(timer);queue=[]
 if(source){
  const t=ctx.currentTime
  bus.gain.cancelScheduledValues(t);bus.gain.setTargetAtTime(0,t,.0035)
  try{source.stop(t+.022)}catch{}source=null
 }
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
  if(i>=2&&!opts.hold)take=passCount[i-2]++%2
  if(i<2)take=0
  if(opts.rest){queue=opts.rest;$('demo').dataset.running='1';$('demo').innerHTML='<span class="stop"></span>Parar'}
  const x=renderAudio(i,solo)
  const frames=i===1?poses[index].length-52:i===0?[.72,.90,.67][index]*48:i===2?.49*48:.76*48
  track.max=solo?x.length/1000:Math.max(frames,x.length/1000)
  at=Math.min(opts.seek||0,+track.max-.02)
  styleView('clip');setZoom(1);updatePanel()
  await ready
  if(token!==thisPlay)return
  const buffer=ctx.createBuffer(1,x.length,48000);buffer.getChannelData(0).set(x)
  source=ctx.createBufferSource();source.buffer=buffer;source.playbackRate.value=rate
  bus=ctx.createGain();source.connect(bus).connect(master)
  const start=ctx.currentTime+.012
  if(at>0){bus.gain.setValueAtTime(0,start);bus.gain.linearRampToValueAtTime(1,start+.004)}
  origin=start-at/(48*rate)
  if(at/48<buffer.duration)source.start(start,at/48)
  playing=true;label('playclip','pause','Pausar');syncPanel();begin()
 }catch(e){if(token===thisPlay){stop();$('notice').textContent='O som não arrancou. Volta a carregar no gesto.';console.error(e)}}
}
function endGesture(){
 const remain=queue
 stop()
 if(remain.length){
  queue=remain;$('demo').dataset.running='1';$('demo').innerHTML='<span class="stop"></span>Parar'
  timer=setTimeout(()=>{const [[g,s],...rest]=remain;if(s!=null)surface=s;launch(g,{rest})},185)
 }
}
$('demo').onclick=()=>{
 if($('demo').dataset.running){stop();return}
 surface=0;rate=1;$('slow').textContent='1×';launch(0,{rest:[[1],[2,0],[3,0],[2,1],[3,2],[2,3],[3,4],[2,5]]})
}
$('solo').onclick=()=>{if(surface)launch(gesture>=2?gesture:2,{isolated:true,hold:true})}
$('match').onchange=()=>{if(mode==='clip')launch(gesture,{isolated:solo,hold:true});else updatePanel()}
document.querySelectorAll('[data-v]').forEach(b=>b.onclick=()=>{
 version=b.dataset.v
 launch(gesture,{isolated:solo&&surface!==0,hold:true})
})
$('credits').onclick=()=>{stop();$('about').showModal()}
$('close').onclick=()=>$('about').close()
function alternate(s){
 const p=poses[index][50].slice()
 if(solo)return p
 const ease=(a,b,t)=>{const u=Math.max(0,Math.min(1,(t-a)/(b-a)));return u*u*(3-2*u)}
 const bell=(a,b,c,t)=>ease(a,b,t)-ease(b,c,t)
 if(matchMedia('(prefers-reduced-motion: reduce)').matches)return p
 if(gesture===0){
  const u=Math.min(1,s/[.72,.9,.67][index]),v=1-ease(.04,.83,u),m=bell(.04,.48,.96,u)
  p[3]+=2.8*v;p[4]-=2.4*v;p[5]*=1-.29*v-.14*m
  if(index===0){p[1]-=360*v;p[0]+=22*m;p[5]*=1-.18*m}
  if(index===1){
   const f=(a,b)=>ease(a,b,s)
   p[6]=174*(1-f(.07,.49))+24*(f(.49,.59)-f(.59,.69))+4*(f(.69,.75)-f(.75,.82))
   p[7]=-171*(1-f(.12,.31))-52*(f(.31,.44)-f(.44,.69))-5*(f(.69,.75)-f(.75,.84))
   p[1]+=-42*v+16*m;p[0]+=52*m
  }
  if(index===2){p[0]-=108*v;p[1]-=46*v-17*m;p[2]+=15*m}
 }else{
  const heavy=gesture===3,d=heavy?.281:.164,tot=heavy?.76:.49
  const load=bell(0,d*.46,d,s),sweep=bell(d*.39,d+.034,tot*.88,s),settle=bell(d+.05,tot*.81,tot,s)
  p[3]+=1.7*load-(heavy?3.5:2.4)*sweep+.3*settle
  p[4]+=1.3*load-.59*sweep
  p[0]+=load*18-sweep*(heavy?48:79)
  p[1]+=(heavy?17:9)*load-(heavy?4:18)*sweep
  p[2]+=sweep*(heavy?74:37);p[5]*=1-.093*load+.06*sweep
  if(surface){const hit=bell(d,d+.02,d+.115,s);p[3]+=.34*hit;p[0]-=5*hit}
 }
 return p
}


byHash()
async function start3D(){
 try{
  await Promise.all(packed.map(async(s,i)=>{
   const bytes=Uint8Array.from(atob(s),x=>x.charCodeAt(0))
   const raw=new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'))
   models[i]=new Uint8Array(await new Response(raw).arrayBuffer())
   
  }))
  updateLink(!$('collection').hidden)
  paint=renderer(canvas)
  canvas.hidden=false;$('fallback').hidden=true
  layout()
 }catch(err){
  console.warn(err.message);canvas.hidden=true;$('fallback').hidden=false;paint=null;layout()
 }finally{document.body.dataset.ready='true'}
}
start3D()
