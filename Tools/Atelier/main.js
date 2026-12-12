import * as T from 'three'
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js'
import {RoomEnvironment} from 'three/addons/environments/RoomEnvironment.js'
import {RoundedBoxGeometry} from 'three/addons/geometries/RoundedBoxGeometry.js'
const $=q=>document.querySelector(q), main=$('main'),canvas=$('#scene'),ui=$('#ui'),aside=$('aside'),foot=$('footer'),back=$('#back'),status=$('#status'),fx=$('#fx'),pen=fx.getContext('2d')
const pages=['Menu','HUD','Personagens','Arsenal','Mãos','Garagem','Campo de ensaio','Som']
const cars=['Faisca','Vertice','Alisio','Linha-de-Agua','Estiva','Cabra-Montez','Quebra-Mar'],carLabels=['Faísca','Vértice','Alísio','Linha de Água','Estiva','Cabra-Montez','Quebra-Mar']
const runners=['Rybo','Maya'],props=['Marola','Pisco'],moves=['Andar','Recolher','Agachar','Deslizar'],packs=['barro','vidro','cais'],events=['corpo','cabeca','kill']
let inspect=false,page=0,person=0,prop=0,car=0,move=0,anim=0,pack=0,hud=0,menu=0,paused=false,slow=false,muted=false,vol=.7,auto=false,angle=0,pitch=0,zoom=1,drag,tm=0,duration=2.4,elapsed=0,stamp=0,hit=-1,variant=0,seq=false,hitTime=100,reduce=matchMedia('(prefers-reduced-motion: reduce)').matches,activeWav
const icon=(d)=>'<svg viewBox="0 0 24 24"><path d="'+d+'"/></svg>'
function soundIcon(){$('#sound').innerHTML=icon('M3 9h4l5-4v14l-5-4H3z '+(muted?'M16 9l6 6m0-6-6 6':'M16 8q4 4 0 8m3-11q7 7 0 14'))}
soundIcon()
function play(key,gain=1){
 if(muted||!window.audioFiles[key])return
 const wav=new Audio('data:audio/wav;base64,'+window.audioFiles[key]);wav.volume=gain*vol
 wav.play().catch(()=>{status.textContent='O navegador bloqueou o áudio.'});return wav
}
const renderer=new T.WebGLRenderer({canvas,antialias:true,alpha:true})
const scene=new T.Scene(),eye=new T.PerspectiveCamera(35,1,.01,90)
const sun=new T.DirectionalLight(0xffedcd,2.1);sun.position.set(4,6,5)
const rim=new T.DirectionalLight(0xffd5a1,2.3);rim.position.set(-4,3,-4)
scene.add(sun,rim,new T.HemisphereLight(0xfff9ef,0xf1cfbb,1.42))
const studio=new RoomEnvironment(),pmrem=new T.PMREMGenerator(renderer)
scene.environment=pmrem.fromScene(studio,.035).texture;scene.environmentIntensity=.35;studio.dispose();pmrem.dispose()
const stage=new T.Group(),pivot=new T.Group(),fps=new T.Group()
scene.add(stage,fps);stage.add(pivot)
let w,h,mobile,model=null,rig=null,target=null,mixer=null,clip=null,gun=null,asset='',focusHeight=1,ratio=1
const cache=new Map(),loader=new GLTFLoader()
window.shapes={}
const unzipped={}
function raw(k){return unzipped[k]}
function loadModel(k){
 if(!cache.has(k))cache.set(k,new Promise((resolve,reject)=>{
  const el=document.createElement('script');el.src=k+'.js';el.onerror=reject
  el.onload=async()=>{
   try{
    const compressed=Uint8Array.from(atob(window.shapes[k]),x=>x.charCodeAt(0))
    const stream=new Blob([compressed]).stream().pipeThrough(new DecompressionStream('gzip'))
    unzipped[k]=new Uint8Array(await new Response(stream).arrayBuffer())
    loader.parse(raw(k).buffer,'',resolve,reject)
   }catch(e){reject(e)}
  };document.head.append(el)
 }))
 return cache.get(k)
}
function resize(){
 w=main.clientWidth;h=main.clientHeight;mobile=w<621&&w<h;ratio=Math.min(devicePixelRatio,1.65)
 renderer.setPixelRatio(ratio);renderer.setSize(w,h,false);fx.width=Math.round(w*ratio);fx.height=Math.round(h*ratio);pen.setTransform(ratio,0,0,ratio,0,0)
 eye.aspect=w/h;eye.updateProjectionMatrix();frame()
}
new ResizeObserver(resize).observe(main)
function frame(){
 if(!w)return
 const range=page===6,first=range||page===1||page===4
 const center=page===0?(mobile?.708:.653):mobile?.5:.621
 eye.fov=first?52:32
 eye.position.set(0,0,first?0:4);eye.updateProjectionMatrix()
 const view=8*Math.tan(eye.fov*Math.PI/360)
 const floor=page===0?(mobile?.885:.912):mobile?.9:.86
 const height=page===0?(mobile?.636:.835):mobile?.575:.726
 stage.position.set((center-.5)*view*eye.aspect,(.5-floor+height/2)*view,0)
 if(page===3||page===5)stage.position.y=mobile?-.094*view:.025*view
 stage.scale.setScalar(zoom*view*(page===3||page===5?Math.min(mobile?.86:.596,.87/eye.aspect)*eye.aspect:height)/focusHeight||1)
 const shade=$('#shadow');shade.style.left=center*100+'%';shade.style.top=(page===5?(mobile?68:66):floor*100)+'%';shade.style.width=page===5?'54vw':mobile?'46vw':'34vh'
 shade.hidden=![0,2].includes(page)
}
function footprint(){
 const map=document.createElement('canvas');map.width=512;map.height=256
 const ctx=map.getContext('2d')
 function spot(x,y,a,b,o){
  ctx.save();ctx.translate(x,y);ctx.scale(a,b)
  const g=ctx.createRadialGradient(0,0,.03,0,0,1);g.addColorStop(0,'rgba(8,19,30,'+o+')');g.addColorStop(1,'rgba(8,19,30,0)')
  ctx.fillStyle=g;ctx.fillRect(-1,-1,2,2);ctx.restore()
 }
 spot(256,128,255,124,.86)
 for(let s of [-1,1])for(let t of [-1,1])spot(256+s*118,128+t*55,54,22,.86)
 const plane=new T.Mesh(new T.PlaneGeometry(1,1),new T.MeshBasicMaterial({map:new T.CanvasTexture(map),transparent:true,depthWrite:false}))
 plane.rotation.x=-Math.PI*.5;return plane
}
const groundShade=footprint()
function dummy(){
 const d=new T.Group()
 function clay(x,y,z,a,b,c,color,r){
  const piece=new T.Mesh(r?new RoundedBoxGeometry(a,b,c,3,r):new T.SphereGeometry(.5,32,20),new T.MeshStandardMaterial({color,roughness:.89}))
  if(!r)piece.scale.set(a,b,c);piece.position.set(x,y,z);d.add(piece)
 }
 clay(0,-.565,0,.62,.092,.35,0x213c49,.045)
 clay(0,-.34,0,.079,.45,.09,0x254655,.03)
 clay(0,0,0,.586,.51,.22,0xe86145,.105)
 clay(0,.35,0,.184,.24,.135,0x203847,.04)
 clay(0,.431,0,.354,.33,.31,0xffcb61)
 clay(0,.411,.113,.276,.112,.119,0x122c39,.045)
 for(let s of [-1,1])clay(.065*s,.416,.171,.035,.043,.018,0xfdefcc)
 for(let i=0;i<3;i++)clay(0,.012,.112+i*.01,.305-i*.103,.305-i*.103,.024,[0xffeed1,0x1b5b67,0xffca4e][i])
 return d
}
const targetSculpt=dummy()
function track(data,name){
 const c=data.animations.find(a=>a.name===name)
 if(!c)throw new Error('Clip '+name)
 mixer=new T.AnimationMixer(data.scene);clip=mixer.clipAction(c);clip.play();duration=c.duration
}
async function setStage(){
 const id=++stamp
 if(gun)gun.removeFromParent();mixer?.stopAllAction();mixer=null;clip=null;model=null;gun=null;rig=null;target=null;focusHeight=1
 pivot.clear();fps.clear();pivot.position.set(0,0,0);stage.rotation.set(0,0,0);stage.visible=false;fps.visible=false
 if(page===7){renderer.clear();pen.clearRect(0,0,w,h);status.textContent='';return}
 status.textContent='A carregar…'
 try{
  if([1,4,6].includes(page)){
   const [arms,obj]=await Promise.all([loadModel('Gesto'),loadModel(props[prop])])
   if(id!==stamp)return
   rig=arms.scene.getObjectByName('Gesto');gun=obj.scene
   gun.rotation.set(0,0,0);gun.position.set(0,0,0);gun.scale.setScalar(1)
   rig.add(gun);fps.add(arms.scene);fps.visible=true
   track(arms,moves[page===4?move:0])
   if(page===6){target=targetSculpt;fps.add(target);duration=seq?2.36:1.04}
   if(page===4)asset='Gesto'
  }else{
   asset=page===5?cars[car]:page===3?props[prop]:runners[person]
   const data=await loadModel(asset)
   if(id!==stamp)return
   model=data.scene;model.rotation.set(0,0,0);model.position.set(0,0,0);model.scale.setScalar(1);model.removeFromParent()
   const size=new T.Box3().setFromObject(model,true)
   pivot.add(model);const extent=size.getSize(new T.Vector3())
   focusHeight=page===3||page===5?extent.x:extent.y
   pivot.position.copy(size.getCenter(new T.Vector3())).negate()
   if(page===5){groundShade.scale.set(extent.x*1.34,extent.z*1.76,1);groundShade.position.y=size.min.y-.002;pivot.add(groundShade)}
   if(page===0||page===2)track(data,page===2&&anim?'Run':'Idle')
   stage.visible=true
  }
  status.textContent='';frame()
 }catch(e){if(id===stamp)status.textContent='Erro ao abrir o modelo.';console.error(e)}
}
function buttons(key,items,sel,nums=false){
 return items.map((name,i)=>'<button data-'+key+'="'+i+'" class="'+(sel===i?'on':'')+'" aria-pressed="'+(sel===i)+'">'+(nums?'<span>0'+(i+1)+'</span>':'')+name+'</button>').join('')
}
const gap='<div class="spacer"></div>',sep='<div class="sep"></div>',arrow=icon('M3 10H15L11 6L14 3L23 12L14 21L11 18L15 14H3Z')
function timeline(){
 return '<button id="pause">'+(paused?'Retomar':'Pausa')+'</button><input id="seek" aria-label="Posição da animação" type="range" min="0" max="1000" value="0"><button id="slow" class="'+(slow?'on':'')+'">0,25×</button>'
}
function picker(k,list,num,title,copy){
 aside.innerHTML='<div><div class="kicker">'+title+'</div><h2>'+list[num]+'</h2><div class="stack">'+buttons(k,list,num,true)+'</div><p class="info">'+copy+'</p><button class="download" id="download">↓ Guardar GLB</button></div>'
}
function hudHtml(){
 const plus=icon('M9 2h6v7h7v6h-7v7H9v-7H2V9h7Z')
 const bag=icon('M9 4h6v3H9V4ZM7 7V2h10v5h3q2 0 2 2v10q0 2-2 2H4q-2 0-2-2V9q0-2 2-2Z')
 return '<div class="score"><b>2</b><span id="time">02:48</span><b>1</b></div><div class="obj">'+bag+' Mala em jogo</div><div class="health">'+plus+'<span class="nums">100</span><i class="pips"></i></div><div class="ammo"><span class="nums" id="ammo">'+(prop?10:24)+'</span><small>'+props[prop]+'<br> / '+(prop?36:72)+'</small></div><div class="centre">+</div>'+(page===1?'<div class="mark">'+bag+' 24 m</div>':'')
}
function settings(){
 $('#options').innerHTML='<div class="kicker">Mostruário</div><h2>Definições</h2><label>Volume do ensaio<input id="vol" type="range" min="0" max="1" value="'+vol+'" step=".05"></label><label>Movimento reduzido<input id="reduce" type="checkbox" '+(reduce?'checked':'')+'></label><p>Estas opções aplicam-se à preview. Na partida, abre as definições com Esc para consultar os controlos e ajustar a imagem e o som.</p><div class="row"><button data-shot="Definicoes">Menu do jogo</button><button data-shot="Controlos">Controlos</button></div><div id="shot"></div>'
 $('#vol').oninput=e=>{vol=+e.target.value;muted=!vol;soundIcon()}
 $('#vol').onchange=()=>play('MenuConfirm')
 $('#reduce').onchange=e=>{reduce=e.target.checked;document.body.classList.toggle('reduced',reduce);if(reduce)auto=false}
 $('dialog').showModal()
}
function draw(){
 document.body.dataset.p=page;document.body.classList.toggle('reduced',reduce)
 $('nav').innerHTML=buttons('go',pages,page)
 $('nav .on').scrollIntoView({block:'nearest',inline:'nearest'})
 ui.innerHTML=aside.innerHTML=foot.innerHTML=$('#decor').innerHTML='';ui.className=''
 back.style.backgroundImage='';back.style.transform=''
 if(page===0){
  back.style.backgroundImage='url('+(menu?'Rua':'Cais')+'.png)'
  $('#decor').innerHTML='<svg class="gulls" width="115" height="65" viewBox="0 0 115 65"><path d="M3 26q18-6 26 6q6-13 22-13M74 13q10-2 15 5q6-8 16-8M58 54q7-2 12 4q4-6 13-6" fill="none" stroke="currentColor" stroke-width="4" stroke-linecap="round"/></svg>'
  ui.innerHTML='<div class="lobby"><div class="kicker">Último Ferry &nbsp; / &nbsp; 3 × 3</div><h1>Fuga</h1><div class="links"><button class="play" data-go="1">Jogar '+arrow+'</button><button data-go="6">Campo de ensaio</button><button data-go="2">Mostruário</button><button id="prefs">Definições</button></div></div><div class="call"><small>Equipa '+(person?'Poente':'Nascente')+'</small><button data-person="'+(1-person)+'">‹ &nbsp; '+runners[person]+' &nbsp; ›</button></div>'
  foot.innerHTML='<small>Cenário</small>'+buttons('menu',['Cais','Mercado'],menu)+gap+'<small>Menu em estudo</small><button data-go="6">Experimentar efeitos ↗</button>'
 }
 if([1,4,6].includes(page)){
  back.style.backgroundImage='url('+(page===6?'Mercado':'Rua')+'.png)'
  ui.className=hud?'slim':''
  ui.innerHTML=(page!==1?'<div class="panel">'+buttons('prop',props,prop)+'</div>':'')+(page===4?'':hudHtml())
  if(page===1)foot.innerHTML='<small>HUD</small>'+buttons('hud',['Bloco','Fino'],hud)+gap+buttons('prop',props,prop)+sep+'<button data-go="6">Campo de ensaio ↗</button>'
  if(page===4)foot.innerHTML='<button id="inspect" class="'+(inspect?'on':'')+'">Perfil</button>'+buttons('move',['Andar','Recarregar','Agachar','Deslizar'],move)+gap+timeline()+sep+'<button id="download">↓ Luvas GLB</button>'
  if(page===6)foot.innerHTML='<select id="pack" aria-label="Pacote">'+['01 · Barro','02 · Vidro','03 · Cais'].map((l,i)=>'<option '+(i===pack?'selected':'')+' value="'+i+'">'+l+'</option>').join('')+'</select>'+buttons('hit',['Corpo','Cabeça','Eliminação','Sequência'],seq?3:hit)+gap+timeline()
 }
 if([2,3,5].includes(page)){
  const fleet=page===5
  if(page===2)picker('person',runners,person,'Corredores',person?'Poente · Maya':'Nascente · Rybo')
  if(page===3)picker('prop',props,prop,'Adereços de barro',prop?'Volume compacto em verde-mar, com o selo da gaivota.':'Silhueta longa em terracota, marfim e ardósia.')
  if(fleet)picker('car',carLabels,car,'Frota · Estudo GT','')
  aside.querySelector('.on')?.scrollIntoView({block:'nearest',inline:'nearest'})
  $('#decor').innerHTML='<div class="word">'+(fleet?'GT 0'+(car+1):page===2?runners[person]:props[prop])+'</div>'
  if(fleet)back.style.backgroundImage='radial-gradient(ellipse at 63% 45%,#83999b,#354c59 60%,#192e39)'
  if(page===3)back.style.backgroundImage='radial-gradient(ellipse at 63% 45%,#d89f79,#a8533e 60%,#622d2b)'
  foot.innerHTML=buttons('view',['Frente','Perfil','Costas'], -1)+'<button id="spin" class="'+(auto?'on':'')+'">360°</button>'+gap+(page===2?buttons('anim',['Repouso','Corrida'],anim)+sep+timeline():fleet?'<button data-shot="Garagem">GT em jogo ↗</button><button data-shot="Derrapagem">Derrapagem ↗</button>':'<button data-go="6">Campo de ensaio ↗</button>')
 }
 if(page===7){
  ui.innerHTML='<div class="audioBox"><div class="kicker">Som · Comparação A/B</div><h2>À escuta</h2><div class="audgrid"><i></i><small>Jogo atual</small><small>Amostras</small>'+['MenuMove','MenuConfirm','CaseBounce','CaseCatch','CaseThrow'].map((k,i)=>'<span>'+['Navegar','Confirmar','Ressalto da mala','Receção','Lançamento'][i]+'</span><button data-wav="old'+k+'">▷ &nbsp; A</button><button data-wav="'+k+'">▷ &nbsp; B</button>').join('')+'</div><p>Novas misturas com sons de madeira, tecido e metal de <a href="https://kenney.nl/assets/impact-sounds" target="_blank" rel="noopener">Kenney</a> · CC0</p></div>'
  foot.innerHTML='<small>Impactos</small>'+buttons('pack',['Barro','Vidro','Cais'],pack)+gap+buttons('sample',['▷ Corpo','▷ Cabeça','▷ Eliminação'],-1)+'<button data-go="6">Ver em ação ↗</button>'
 }
 resize();setStage()
}
function switchPage(p){
 page=p;hit=-1;hitTime=100;seq=false;paused=false;tm=0;elapsed=0;auto=false;zoom=1
 angle=page===5?-.87:page===3?-.28:-.24;pitch=page===5?.21:page===3?.16:0
 draw()
}
function burst(i,sound=true){
 hit=i;hitTime=0
 if(sound)play(packs[pack]+'-'+events[i]+(i===0?variant++%3:''))
}
function fire(i){
 seq=i===3;duration=seq?2.36:1.04;paused=false;tm=0
 burst(seq?0:i)
 $('#pause').textContent='Pausa'
 document.querySelectorAll('[data-hit]').forEach((el,j)=>{el.classList.toggle('on',i===j);el.setAttribute('aria-pressed',String(i===j))})
}
function scrub(t,sound=false){
 if(page===6){
  const i=seq?t<.55?0:t<1.17?1:2:Math.max(hit,0)
  if(hit!==i)burst(i,sound)
  hitTime=t-(seq?[0,.55,1.17][i]:0)
 }
 tm=t
}
function download(){
 if(!window.shapes[asset])return
 const link=document.createElement('a');link.download=asset+'.glb';link.href=URL.createObjectURL(new Blob([raw(asset)],{type:'model/gltf-binary'}));link.click();setTimeout(()=>URL.revokeObjectURL(link.href),4000)
}
document.addEventListener('click',e=>{
 const b=e.target.closest('button');if(!b)return
 const d=b.dataset
 if(b.id==='sound'){muted=!muted;if(!muted){if(!vol)vol=.7;play('MenuConfirm',.6)}soundIcon();return}
 if(b.id==='settings'||b.id==='prefs')return settings()
 if(b.id==='close')return $('dialog').close()
 if(d.shot){
  if(!$('dialog').open){$('#options').innerHTML='<div class="kicker">Partida · Unreal</div><h2>Maré GT</h2><div id="shot"></div>';$('dialog').showModal()}
  $('#shot').innerHTML='<br><a href="'+d.shot+'.png" target="_blank"><img alt="'+d.shot+'" src="'+d.shot+'.png"></a>';return
 }
 if('sample' in d||d.wav){
  if(muted||!vol){muted=false;if(!vol)vol=.7;soundIcon()}
  activeWav?.pause();$('.active')?.classList.remove('active');b.classList.add('active')
  activeWav=play(d.wav||packs[pack]+'-'+events[+d.sample]+(+d.sample===0?variant++%3:''))
  if(activeWav)activeWav.onended=()=>b.classList.remove('active')
  return
 }
 if('hit' in d)return fire(+d.hit)
 if('go' in d){play('MenuConfirm',.57);return switchPage(+d.go)}
 if('view' in d){auto=false;$('#spin').classList.remove('on');angle=[0,-Math.PI/2,Math.PI][+d.view]+(page===5? -Math.PI/2:0);pitch=page===5?.12:0;zoom=1;frame();return}
 if(b.id==='inspect'){inspect=!inspect;b.classList.toggle('on',inspect);return}
 if(b.id==='spin'){auto=!auto;b.classList.toggle('on',auto);return}
 if(b.id==='pause'){
  if(page===6&&(!paused&&tm>=duration||hit<0)){fire(seq?3:Math.max(hit,0));return}
  paused=!paused;b.textContent=paused?'Retomar':'Pausa';return
 }
 if(b.id==='slow'){slow=!slow;b.classList.toggle('on',slow);return}
 if(b.id==='download')return download()
 if('menu' in d)menu=+d.menu
 if('person' in d)person=+d.person
 if('car' in d)car=+d.car
 if('prop' in d)prop=+d.prop
 if('move' in d)move=+d.move
 if('anim' in d)anim=+d.anim
 if('pack' in d)pack=+d.pack
 if('hud' in d)hud=+d.hud
 tm=0;paused=false;hit=-1;seq=false;hitTime=100
 play('MenuMove',.44);draw()
})
foot.addEventListener('input',e=>{
 if(e.target.id==='pack'){pack=+e.target.value;fire(seq?3:Math.max(0,hit))}
 if(e.target.id==='seek'){paused=true;$('#pause').textContent='Retomar';scrub(duration*e.target.value/1000)}
})
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&!$('dialog').open)settings()})
canvas.onpointerdown=e=>{
 const x=e.offsetX,y=e.offsetY
 if(page===6){
  const r=Math.min(h,w*1.35)
  if(Math.hypot(x-w/2,y-(h/2-r*.16))<r*.072)fire(1)
  else if(Math.abs(x-w/2)<r*.115&&Math.abs(y-h/2)<r*.12)fire(0)
  return
 }
 if([0,2,3,5].includes(page)){drag=[x,y,angle,pitch];canvas.setPointerCapture(e.pointerId);auto=false;$('#spin')?.classList.remove('on')}
}
canvas.onpointermove=e=>{if(drag){angle=drag[2]+(e.offsetX-drag[0])*.009;pitch=T.MathUtils.clamp(drag[3]+(e.offsetY-drag[1])*.007,-.84,.84)}}
canvas.onlostpointercapture=canvas.onpointercancel=canvas.onpointerup=()=>drag=null
canvas.onwheel=e=>{if([2,3,5].includes(page)){zoom=T.MathUtils.clamp(zoom*Math.exp(-e.deltaY*.001),.64,1.95);frame()}}
function effect(){
 if(hit<0||hitTime>1)return
 const t=hitTime,r=Math.min(h,w*1.35),unit=T.MathUtils.clamp(r/650,.62,1.5)
 const kill=hit===2,head=hit===1,scale=kill?1.12:head?1:.76
 const colors=[['#ff6948','#ffdb83','#fff2d6'],['#39ceb4','#b1fff3','#faffff'],['#f5ae32','#ffec93','#fff8dd']][pack]
 const fade=1-T.MathUtils.smoothstep(t,kill?.65:.25,kill?1:.56)
 if(fade<=0)return
 pen.save();pen.translate(w/2,h/2-(head?.16*r:0));pen.scale(unit*scale,unit*scale)
 pen.globalAlpha=fade;pen.lineCap='round';pen.lineJoin='round'
 const f=reduce?1:1-Math.pow(1-Math.min(1,t/.36),3)
 const ink='#13313d'
 if(!reduce){
  for(let i=0;i<(kill?22:head?16:10);i++){
   const a=i*2.4+.3*pack,b=18+f*(29+((i*71)%80))
   pen.save();pen.translate(Math.cos(a)*b,Math.sin(a)*b+t*t*166);pen.rotate(a+t*(i%2?7:-8))
   pen.fillStyle=colors[i%3];pen.strokeStyle=ink;pen.lineWidth=1.2;pen.beginPath()
   const q=3+(i%5)*(1-.9*f)
   if(pack===0)pen.ellipse(0,0,q*1.6,q,0,0,7)
   if(pack===1){pen.moveTo(-q*2,-q);pen.lineTo(q*2,0);pen.lineTo(-q,q*1.3);pen.closePath()}
   if(pack===2)pen.roundRect(-q*2,-2,q*4,4,2)
   pen.fill();pen.stroke();pen.restore()
  }
 }
 if(pack===2||kill){
  pen.beginPath();pen.arc(0,0,17+f*32,0,Math.PI*2);pen.lineWidth=5*(1-f)+2;pen.strokeStyle=colors[1];pen.stroke()
 }
 if(kill||head){
  pen.save()
  const radius=(kill?57:41)*(reduce?1:.54+.46*f)
  pen.rotate(reduce?0:(1-f)*(pack===2?-2:1))
  pen.lineWidth=3.5;pen.strokeStyle=colors[0];pen.fillStyle=colors[1]
  if(pack===0){
   pen.beginPath()
   for(let j=0;j<28;j++){
    const a=2*Math.PI*j/28,d=radius*(j%2?1:.81)
    pen.lineTo(Math.cos(a)*d,Math.sin(a)*d)
   }
   pen.closePath();pen.stroke()
  }else if(pack===1){
   for(let j=0;j<4;j++){
    pen.rotate(Math.PI/2)
    pen.beginPath();pen.moveTo(-radius*.49,-radius*.64)
    pen.lineTo(0,-radius*1.3);pen.lineTo(radius*.48,-radius*.64)
    pen.lineTo(0,-radius*.91);pen.closePath();pen.fill();pen.stroke()
   }
  }else{
   for(let j=0;j<8;j++){
    pen.rotate(Math.PI/4)
    pen.beginPath();pen.moveTo(-6,-radius);pen.lineTo(0,-radius*(j%2?1.12:1.38));pen.lineTo(6,-radius);pen.stroke()
   }
  }
  pen.restore()
 }
 pen.rotate(pack===1?Math.PI/4:0)
 for(let i=0;i<4;i++){
  pen.rotate(Math.PI/2)
  pen.beginPath();pen.moveTo(9,9);pen.lineTo(22+7*f,22+7*f)
  pen.strokeStyle=ink;pen.lineWidth=9;pen.stroke();pen.strokeStyle=head?'#ffcd49':colors[2];pen.lineWidth=5;pen.stroke()
 }
 pen.restore()
 if(kill||head){
  const title=head?'NA CABEÇA':pack===0?'FORA DE JOGO':pack===1?'ELIMINAÇÃO':'À ÁGUA!'
  pen.save();pen.globalAlpha=fade;pen.translate(w/2,h*.705+(1-f)*12);pen.scale(unit,unit)
  if(pack===0)pen.rotate(-.05)
  pen.font='18px A';pen.textAlign='center';pen.textBaseline='middle'
  const bw=pen.measureText(title).width+44
  pen.fillStyle=ink;pen.beginPath();pen.roundRect(-bw/2,-19,bw,43,pack===2?22:8);pen.fill()
  pen.fillStyle=colors[0];pen.beginPath();pen.roundRect(-bw/2,-23,bw,41,pack===2?20:8);pen.fill()
  pen.fillStyle=ink;pen.fillText(title,0,-1);pen.restore()
 }
}
let last=performance.now()
function tick(now){
 const dt=Math.min(.09,(now-last)/1000);last=now
 const step=paused?0:dt*(slow?.25:1)
 if(page===7){requestAnimationFrame(tick);return}
 elapsed+=dt
 if(page===6){
  if(!paused&&tm<duration&&hit>=0){scrub(Math.min(tm+step,duration),true);if(tm===duration)$('#pause').textContent='Repetir'}
 }else tm=(tm+step)%duration
 if(auto&&!drag)angle+=dt*.68
 stage.rotation.set(pitch,angle+(!reduce&&page===0?.08*Math.sin(elapsed*.66):0),0,'XYZ')
 if(mixer)mixer.setTime(page===6?0:reduce&&page!==4&&page!==2?0:tm)
 if(fps.visible){
  const k=page===6&&hitTime<.28&&!reduce?Math.sin(Math.PI*Math.min(1,hitTime/.28))*(1-hitTime/.28)**2:0
  const arms=rig.parent
  arms.rotation.set(.02+k*.125,-1.34,.005,'YXZ')
  arms.position.set(Math.min(.238,.155*eye.aspect),-.17,-.683+k*.045)
  if(page===4&&inspect){arms.position.set(.03,.055,-Math.max(.97,1/eye.aspect));arms.rotation.set(.16,-.33,0,'YXZ')}
  const left=rig.getObjectByName('LuvaE')
  if(prop){
   const b=page===4&&move===1?Math.sin(Math.PI*tm/duration)**2:0
   left.position.set(.024+.135*b,-.115-.18*b,-.044-.055*b)
  }
  if(page===4&&!reduce){
   const b=Math.sin(Math.PI*tm/duration)**2
   back.style.transform='scale(1.12) translateY('+(move===0?Math.sin(4*Math.PI*tm/duration)*.45:move>1?-4*b:0)+'%) rotate('+(move===3?-2*b:0)+'deg)'
  }
  if(target){
   target.position.set(0,0,-2.77);target.scale.setScalar(Math.min(1,eye.aspect*1.35))
   target.rotation.y=reduce?0:k*.32
   const z=hit===2?Math.sin(Math.PI*T.MathUtils.smoothstep(hitTime,.06,.94)):0
   target.rotation.z=reduce?0:-z*.23;target.position.y=reduce?0:-z*.31
  }
  if($('#time'))$('#time').textContent='0'+Math.floor((168-Math.floor(elapsed)%168)/60)+':'+String((168-Math.floor(elapsed)%168)%60).padStart(2,'0')
 }
 const seek=$('#seek');if(seek)seek.value=1000*tm/duration
 pen.clearRect(0,0,w,h);if(page===6)effect()
 renderer.render(scene,eye);requestAnimationFrame(tick)
}
switchPage(0);requestAnimationFrame(tick)
