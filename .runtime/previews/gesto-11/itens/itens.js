import {T,GLTFLoader,scene,model,shadow,floor,bones,V,clamp,smooth,applyClip,lowerPose,travelPose,runningJump,jumpContact,render,cameraView,svg} from './motor.js'
import {catalog} from './modelos.js'
import {clips,applyItem,isGun,clearPose,face} from './poses.js'
const $=n=>document.getElementById(n),car=(await new GLTFLoader().loadAsync('itens/modelos/Vertice.glb')).scene
scene.add(car)
const allBones=Object.values(bones),keys=new Set(),byID=id=>catalog.find(a=>a.id===id)||catalog[0]
const walkModes=[[0,'Parado'],[2,'Correr'],[3,'Sprint'],[7,'Agachado'],[9,'Ctrl + A'],[10,'Ctrl + D'],[1,'Andar'],[27,'Saltar a correr']]
const modeName=id=>walkModes.find(a=>a[0]===id)?.[1]||({4:'Recuar',5:'Esquerda',6:'Direita',8:'Marcha baixa'})[id]
const tests=[['Corrida → Mira',5.2],['Trocas rápidas',5.4],['Salto e retoma',4.2],['Ctrl + A / D · carro',5.1],['Ação completa',5],['Combinação livre',7.4],['Spam de mira',5.4],['Repouso',4],['Corrida',4.2],['Marcha',3.84],['Marcha e corrida',7.68]]
const initialTest=new URLSearchParams(location.search).get('ensaio')
let previousLong=catalog[0]
let s,selected=byID(location.hash.slice(1)),playing=true,test=-1,elapsed=0,baseItem=selected,last=performance.now(),activeKeys=[],manual=0,manualAim=false,keyboard=false
let hasBody=false,animation=null
const step=(v,target,d)=>v+Math.max(-d,Math.min(d,target-v))
const ease=(v,target,dt,k)=>v+(target-v)*(1-Math.exp(-dt*k))
const modeDuration=m=>({0:1.4,1:1.28,2:.6,3:.51,4:1.32,5:1.12,6:1.12,27:1.8+6/13})[m]||2
const duration=()=>test===4?(clips[baseItem.clip]?.use?.at(-1).time||1.6)+2.4:test>=0?tests[test][1]:Math.max(3,clips[selected.clip]?.use?.at(-1).time||0)
function create(item){
 return {held:item,target:item,move:0,phase:0,armClock:0,runDrive:0,sprintSoft:0,walkDrive:0,runPhase:0,walkPhase:0,focus:0,aimGoal:0,aimBase:0,edges:[],damper:0,balance:0,strafe:0,equip:item.clip==='free'?0:1,walkWeight:0,reload:-1,using:-1,recover:0,jump:-1,lateral:0,velocity:0,bodyYaw:0,car:false,show:true,wantAim:false,mode:0,pressed:'',pending:false}
}
function select(item,link=true){
 selected=item
 if(isGun(item)&&item!==catalog[1])previousLong=item
 $('name').textContent=item.name;$('item').value=item.id
 $('aim').disabled=!isGun(item)
 $('action').disabled=['bag','free'].includes(item.clip)
 $('action').innerHTML=(isGun(item)?'Recarregar':item.clip==='utility'?'Exibir':'Usar')+' <kbd>R</kbd>'
 $('draw').disabled=$('stow').disabled=item.clip==='free'
 if(link)history.replaceState(null,'',location.pathname+(test===3?'?ensaio=carro':test===6?'?ensaio=mira':test===7?'?ensaio=repouso':test===8?'?ensaio=corrida':test===9?'?ensaio=marcha':test===10?'?ensaio=passada':'')+'#'+item.id)
 for(const b of $('cards').children)b.classList.toggle('on',b.dataset.id===item.id)
 const btn=$('cards').querySelector('.on')
 if(btn&&!$('cards').classList.contains('large'))btn.scrollIntoView({block:'nearest',inline:'nearest'})
}
function request(item,show=true){
 s.target=item;s.show=show&&item.clip!=='free'
 if(s.target!==s.held||!s.show){if(s.reload>=0||s.using>=0)s.recover=.16;s.reload=-1;s.using=-1;s.pending=false}
}
function toggleItem(item){
 manualControl();if(item===selected&&s.show){request(item,false);return}
 select(item);request(item);manualAim=false
}
function action(){
 if(!s.show||s.held!==s.target||s.equip<1){s.show=true;s.pending=true;return}
 const clip=clips[s.held.clip]
 if(clip?.reload&&s.reload<0){s.reload=0;s.using=-1}
 if(clip?.use&&s.using<0){s.using=0;s.recover=.12}
 if(s.held.clip==='utility'){s.show=false;s.reveal=true}
}
function startJump(){if(s.jump<0){s.jump=0;s.phase=0}}
function manualControl(){
 if(test>=0){manual=s.mode===27?2:s.mode;manualAim=s.wantAim;elapsed=0;test=-1;select(s.target);highlight()}
 playing=true
}
function start(n){
 test=n;baseItem=selected
 if((n===0||n===1||n===5||n===6)&&!isGun(baseItem))baseItem=byID('vaga')
 selected=baseItem
 reset();playing=true
}
function reset(){
 s=create(baseItem);elapsed=0;animation=null;hasBody=false;manualAim=false;manual=0
 keys.clear();keyboard=false;clearPose();select(baseItem)
 if(test===3||test===5){s.car=true;cameraView(-2.23,.19,1.04)}
 if(test===4||test===1||test===5)s.equip=0
 if(test===4)s.show=true
 $('car').checked=s.car;highlight()
}
function highlight(){
 $('sequenceName').textContent=test<0?'Livre':tests[test][0]
 ;[...$('tests').children].forEach((b,i)=>b.classList.toggle('on',test===i))
}
function sequence(t,prev){
 const trigger=when=>prev<when&&t>=when
 let mode=0,aim=false,show=true,target=baseItem,pressed=''
 switch(test){
 case 7:mode=0;break
 case 8:mode=2;break
 case 9:mode=1;break
 case 10:mode=t<1.92||t>=6.12?1:2;break
 case 6:
  mode=2;aim=t>=.72&&t<3.36&&Math.floor((t-.72)/.12)%2===0||t>=3.65&&t<4.52;break
 case 0:
  mode=2;aim=t>1.08&&t<3.48;break
 case 1:
  mode=2
  for(const [stamp,id] of [[.84,1],[.98,0],[1.14,1],[1.24,0],[1.45,1],[2.67,0],[2.79,1],[2.97,0],[4.18,1],[4.35,0]])if(t>=stamp)target=id?(baseItem.id==='brasa'?catalog[0]:catalog[1]):baseItem
  break
 case 2:
  mode=2;if(trigger(.9))startJump();break
 case 3:{
  const direction=t<.48?0:t<3.74?(Math.floor((t-.48)/.12)%2?-1:1):t<4.2?1:t<4.65?-1:0
  mode=direction===1?9:direction===-1?10:7;pressed=direction?'Ctrl '+(direction===1?'A':'D'):'Ctrl'
  aim=t>.96&&t<2.8;break}
 case 4:
  if(trigger(1))action()
  show=t<duration()-(clips[baseItem.clip]?.use?1.4:.72);break
 case 5:
  mode=t<1.6?2:t<4.1?(Math.floor(t/.12)%2?9:10):2
  aim=(t>.87&&t<1.25)||(t>1.55&&t<3.83&&Math.floor(t/.16)%2===0)||t>6.35
  show=!(t>1.31&&t<1.47||t>1.85&&t<1.99)
  if(t>2.25&&t<4.42)target=baseItem===catalog[1]?catalog[0]:catalog[1]
  if(trigger(4.72))startJump();break
 }
 if(target!==s.target)select(target,false)
 request(target,show)
 s.mode=mode;s.wantAim=aim;s.pressed=pressed
}
function poll(){
 let m=manual
 if(keyboard){
  const ctrl=keys.has('KeyC')||keys.has('ControlLeft')||keys.has('ControlRight'),shift=keys.has('ShiftLeft')||keys.has('ShiftRight')
  const slow=keys.has('AltLeft')||keys.has('AltRight')
  const x=+keys.has('KeyA')-Number(keys.has('KeyD')),z=+keys.has('KeyW')-Number(keys.has('KeyS'))
  m=ctrl?(x>0?9:x<0?10:z?8:7):x>0?5:x<0?6:z>0?(shift?3:slow?1:2):z<0?4:0
  s.pressed=[ctrl?'Ctrl':'',shift?'Shift':'',x>0?'A':x<0?'D':'',z>0?'W':z<0?'S':''].filter(Boolean).join(' ')
 }else s.pressed=''
 s.mode=m;s.wantAim=manualAim
}
// Finite causal response. A solitary edge reaches its target in 215 ms.
// Every reversal preserves both value and derivative of all pending edges.
function edgeWeight(t){
 const ramp=.14
 if(t>1-ramp)return 1-edgeWeight(1-t)
 return (t<ramp?t*t/(2*ramp):t-ramp/2)/(1-ramp)
}
function focusAt(target,dt){
 if(target!==s.aimGoal){s.edges.push({age:0,delta:target-s.aimGoal,rapid:s.edges.length>0});s.aimGoal=target}
 for(const e of s.edges)e.age+=dt
 while(s.edges.length&&s.edges[0].age>=.215)s.aimBase+=s.edges.shift().delta
 const raw=clamp(s.edges.reduce((v,e)=>v+e.delta*edgeWeight(e.age/.215),s.aimBase))
 // In a burst, absorb the residual oscillation. The final edge releases
 // the damper continuously and reaches exactly the same endpoint on time.
 const damping=1-s.edges.reduce((v,e)=>e.rapid?v*(1-smooth(e.age/.065)*smooth((.215-e.age)/.086)):v,1)
 if(damping>0){
  s.damper=ease(s.damper,raw,dt,27)
  s.balance=ease(s.balance,s.damper,dt,27)
  s.focus=raw+(s.balance-raw)*damping
 }else s.focus=s.balance=s.damper=raw
}
const crouched=m=>m===7||m===9||m===10
function tick(dt){
 const old=elapsed;elapsed+=dt
 if(test>=0)sequence(elapsed,old);else poll()
 const motion=s.mode,stepDir=[5,9].includes(motion)?1:[6,10].includes(motion)?-1:0
 const blocked=s.car&&[1,2,3,8].includes(motion)&&s.jump<0
 const dir=stepDir&&s.car&&stepDir*s.lateral>=.46?0:stepDir
 s.velocity=ease(s.velocity,dir,dt,13)
 s.lateral=s.car?Math.max(-.46,Math.min(.46,s.lateral+s.velocity*dt*.94)):ease(s.lateral,0,dt,9)
 if(s.car&&s.lateral*s.velocity>0&&Math.abs(s.lateral)>=.46)s.velocity=0
 let m=motion
 if(blocked)m=motion===8?7:0
 if(stepDir)m=Math.abs(s.velocity)<.16?(motion>=9?7:0):s.velocity>0?(motion>=9?9:5):(motion>=9?10:6)
 if(s.jump>=0){s.jump+=dt;if(s.jump>=modeDuration(27)){s.jump=-1;s.phase=0}else m=27}
 if(crouched(motion)&&s.jump<0)m=Math.abs(s.velocity)<.01&&!dir?7:s.velocity>0?9:10
 s.strafe=ease(s.strafe,crouched(m)?s.velocity:0,dt,17)
 const moving=![0,7].includes(m)
 if(s.move!==m){
  const sameLow=crouched(m)&&crouched(s.move)
  if(!sameLow)s.recover=.115
  if(hasBody&&!sameLow)animation={t:0,pose:allBones.map(b=>b.o.quaternion.clone()),point:model.position.clone()}
  s.phase=s.phase/modeDuration(s.move)*modeDuration(m)
  s.move=m
 }
 if(animation)animation.t+=dt
 s.phase=m===27?s.jump:(s.phase+dt*(crouched(m)?.42+.58*Math.abs(s.strafe):stepDir&&moving?Math.max(.25,Math.abs(s.velocity)):1))%modeDuration(m)
 s.armClock=(s.armClock+dt/(m===3?.51:.6))%1
 // Phase follows the approved gait. Advance the outgoing swing through a
 // stop instead of freezing its last frame or restarting it at phase zero.
 const run=m===2||m===3,walk=m===1
 const sync=(previous,period,active,drive)=>{
  const predicted=(previous+dt/period)%1
  if(!active)return predicted
  const exact=s.phase/period
  if(drive<=0)return exact
  const error=(exact-predicted+1.5)%1-.5
  return (predicted+step(0,error,dt*.93)+1)%1
 }
 s.runPhase=sync(s.runPhase,m===3?.51:.6,run,s.runDrive)
 s.walkPhase=sync(s.walkPhase,1.28,walk,s.walkDrive)
 s.sprintSoft=step(s.sprintSoft,m===3?1:0,dt/.14)
 s.runDrive=step(s.runDrive,run?1:0,dt/.265)
 s.walkDrive=step(s.walkDrive,walk?1:0,dt/.265)
 s.bodyYaw=ease(s.bodyYaw,crouched(m)?.13*s.strafe:stepDir?.16*s.velocity:0,dt,11)
 s.walkWeight=ease(s.walkWeight,crouched(m)?Math.min(1,s.strafe*s.strafe):moving?1:0,dt,15)
 s.recover=Math.max(0,s.recover-dt)
 const equipped=s.show&&s.target===s.held
 const d=clips[s.held.clip]?.draw?.at(-1).time||.37
 s.equip=step(s.equip,equipped?1:0,dt/d)
 if(!s.equip&&s.target!==s.held){s.held=s.target;clearPose()}
 if(s.pending&&s.equip===1&&s.show){s.pending=false;action()}
 if(s.reveal&&s.held.clip==='utility'&&!s.equip){s.show=true;s.reveal=false}
 focusAt(s.wantAim&&isGun(s.held)&&equipped&&s.equip>.78&&s.reload<0?1:0,dt)
 const clip=clips[s.held.clip]
 if(s.reload>=0&&(s.reload+=dt)>=clip.reload.at(-1).time)s.reload=-1
 if(s.using>=0&&(s.using+=dt)>=clip.use.at(-1).time){s.using=-1;s.show=false;s.recover=.15}
 s.blocked=blocked||!!(stepDir&&!dir)
}

function body(){
 const m=s.move,t=s.phase,u=t/modeDuration(m)
 floor.position.set(0,0,0)
 if(m===27){runningJump(t);jumpContact()}
 else if(m===0||m===2||m===3){applyClip(m?'eco':'lastro',u);if(m)floor.position.z=-u*3.25}
 else if(crouched(m)){
  lowerPose(7,t)
  const w=smooth(Math.abs(s.strafe))
  if(w>0){
   const rest=allBones.map(b=>b.o.quaternion.clone()),origin=model.position.clone()
   lowerPose(s.strafe>0?9:10,t)
   model.position.lerp(origin,1-w)
   allBones.forEach((b,i)=>b.o.quaternion.slerp(rest[i],1-w))
  }
 }
 else if(m===8)lowerPose(m,t)
 else travelPose(m,u)
 if(animation){
  const k=1-smooth(animation.t/.17)
  if(k<=0)animation=null
  else{
   model.position.lerp(animation.point,k)
   allBones.forEach((b,i)=>b.o.quaternion.slerp(animation.pose[i],k))
  }
 }
 hasBody=true
}
function draw(dt){
 body()
 applyItem(s,dt)
 car.visible=s.car
 car.position.set(-.29-s.lateral,0,1.93)
 if(s.car){
  floor.position.x=-s.lateral;floor.position.z=0

 }
 const cameraTarget=V(0,s.move===27?1.01:.84,0)
 face(s.bodyYaw);render(cameraTarget,s.move===27?5.28:s.car?4.95:4.42);face(-s.bodyYaw)
 const show=s.equip>.001&&s.held.clip!=='free'
 const act=s.reload>=0?'Recarga':s.using>=0?'A usar':!show?'Mãos livres':s.equip<1?(s.target!==s.held||!s.show?'A guardar':'A sacar'):s.focus>.92?'A apontar':s.focus>0?'Transição':isGun(s.held)?'Postura baixa':'Em mão'
 $('desc').textContent=(show&&s.held!==selected?s.held.name+' · ':'')+act
 $('state').textContent=s.blocked?'Sem avanço · porta':modeName(s.move)
 const keyLabel=s.pressed+(s.wantAim?' MD':'')
 if(keyLabel!==activeKeys){activeKeys=keyLabel;$('keys').replaceChildren();for(const key of keyLabel.trim().split(' ').filter(Boolean)){const k=document.createElement('kbd');k.textContent=key;$('keys').append(k)}}
 $('draw').classList.toggle('on',s.show&&s.equip>0)
 $('stow').classList.toggle('on',!s.show)
 $('aim').classList.toggle('on',s.wantAim)
 $('action').classList.toggle('on',s.reload>=0||s.using>=0)
 for(const [i,b] of [...$('motions').children].entries())b.classList.toggle('on',walkModes[i][0]===s.move)
 $('play').textContent=playing?'Pausa':'Reproduzir'
 const span=duration()
 $('clock').textContent=test<0?elapsed.toFixed(2)+' s':elapsed.toFixed(2)+' / '+span.toFixed(2)+' s'
 $('seek').value=1000*(test<0?(elapsed%span)/span:elapsed/span)
}
function update(now){
 const dt=playing?Math.min(.075,(now-last)/1000)*parseFloat($('rate').value):0
 last=now
 if(dt>0){
  if(test>=0&&elapsed>=duration()){
   if(!$('loop').checked)playing=false
   else if(test===3||test>=6)elapsed=0
   else reset()
  }
  if(playing){
   const parts=Math.ceil(dt*120)
   for(let i=0;i<parts;i++)tick(test<0?dt/parts:Math.min(dt/parts,Math.max(0,duration()-elapsed)))
  }
 }
 if(!$('desk').hidden)draw(dt)
 requestAnimationFrame(update)
}
function buttons(id,labels,handler){
 labels.forEach((name,i)=>{const b=document.createElement('button');b.textContent=name;b.onclick=()=>handler(i);$(id).append(b)})
}
buttons('motions',walkModes.map(x=>x[1]),i=>{
 manualControl();keyboard=false;manual=walkModes[i][0]
 if(manual===27){manual=2;startJump()}
})
buttons('tests',tests.map(x=>x[0]),start)
function section(all){
 $('all').classList.toggle('on',all);$('one').classList.toggle('on',!all)
 $('cards').classList.toggle('large',all);$('desk').hidden=all
 $('cards').scrollTop=0
}
$('one').onclick=()=>section(false);$('all').onclick=()=>section(true)
for(const [id,icon] of [['one','box'],['all','grid']])$(id).insertAdjacentHTML('afterbegin',svg(icon))
for(const item of catalog){
 const b=document.createElement('button');b.dataset.id=item.id
 const image=item.mesh?'itens/miniaturas/'+item.id+'.webp':item.id==='colete'?'baixo.jpg':'repouso.jpg'
 b.innerHTML='<img src="'+image+'" alt=""><span>'+item.name+'<small>'+item.group+'</small></span>'
 b.onclick=()=>{section(false);manualControl();select(item);request(item);manualAim=false}
 $('cards').append(b)
 let optgroup=[...$('item').children].find(x=>x.label===item.group)
 if(!optgroup){optgroup=document.createElement('optgroup');optgroup.label=item.group;$('item').append(optgroup)}
 optgroup.append(new Option(item.name,item.id))
}
$('cards').onwheel=e=>{if(!$('desk').hidden){e.preventDefault();$('cards').scrollLeft+=e.deltaY}}
$('item').onchange=()=>{const item=byID($('item').value);manualControl();select(item);request(item);manualAim=false;$('item').blur()}
$('rear').onclick=()=>cameraView(-2.87)
$('car').onchange=()=>{manualControl();s.car=$('car').checked;cameraView(s.car?-2.28:-1.05)}
$('draw').onclick=()=>{manualControl();request(selected)}
$('stow').onclick=()=>{manualControl();manualAim=false;request(selected,false)}
$('aim').onclick=()=>{manualControl();request(selected);manualAim=!manualAim}
$('action').onclick=()=>{manualControl();action()}
$('play').onclick=()=>{if(test>=0&&elapsed>=duration())reset();playing=!playing}
$('again').onclick=()=>{if(test>=0)reset();else{elapsed=0;s.phase=0;s.jump=-1;if(s.using>=0)s.using=0;if(s.reload>=0)s.reload=0}playing=true}
$('seek').oninput=()=>{
 const u=$('seek').value/1000;playing=false
 if(test>=0){
  const end=duration()*u;reset()
  const step=1/120
  while(elapsed+1e-6<end){tick(Math.min(step,end-elapsed));if(end-elapsed<.2)body()}
 }else{
  elapsed=u*duration();s.phase=u*modeDuration(s.move);if(s.jump>=0)s.jump=s.phase
  if(s.move===2||s.move===3)s.runPhase=u
  if(s.move===1)s.walkPhase=u
  const clip=clips[s.held.clip]
  if(s.using>=0)s.using=u*clip.use.at(-1).time
  if(s.reload>=0)s.reload=u*clip.reload.at(-1).time
  if(s.equip>0&&s.equip<1)s.equip=u
 }
 animation=null;clearPose();draw(0)
}
const down=e=>{
 if(e.target.tagName==='SELECT')return
 if(['KeyW','KeyS','KeyA','KeyD','KeyC','AltLeft','AltRight','ControlLeft','ControlRight','ShiftLeft','ShiftRight'].includes(e.code)){
  if(e.ctrlKey&&!['KeyA','KeyD','KeyW','KeyS','ControlLeft','ControlRight'].includes(e.code))return
  e.preventDefault();manualControl();keyboard=true;keys.add(e.code);return
 }
 if(e.repeat)return
 if(e.code==='Space'){e.preventDefault();manualControl();startJump();manual=2}
 else if(e.code==='KeyQ')toggleItem(selected===catalog[1]?previousLong:catalog[1])
 else if(e.code==='KeyP')$('play').click()
 else if(e.code==='KeyR')$('action').click()
 else if(e.code==='KeyF')$('draw').click()
 else if(e.code==='KeyG')$('stow').click()
 else if(/^Digit[1-7]$/.test(e.code))toggleItem(catalog[Number(e.code.at(-1))-1])
}
window.addEventListener('keydown',down);window.addEventListener('keyup',e=>keys.delete(e.code))
window.addEventListener('blur',()=>{keys.clear();manualAim=false})
const canvas=$('screen')
const beginDrag=canvas.onpointerdown
canvas.onpointerdown=e=>{if(e.button===0)beginDrag(e)}
canvas.oncontextmenu=e=>e.preventDefault()
canvas.addEventListener('pointerdown',e=>{if(e.button===2&&isGun(selected)){e.preventDefault();manualControl();request(selected);manualAim=true}})
window.addEventListener('pointerup',e=>{if(e.button===2)manualAim=false})
window.addEventListener('hashchange',()=>{
 const item=byID(location.hash.slice(1))
 const mode={marcha:9,passada:10,repouso:7,corrida:8,carro:3,mira:6}[new URLSearchParams(location.search).get('ensaio')]
 if(mode!==undefined){selected=item;start(mode);return}
 manualControl();select(item);request(item)
})
cameraView(['repouso','corrida','marcha','passada'].includes(initialTest)?.76:-1.13,.09)
start(initialTest==='marcha'?9:initialTest==='passada'?10:initialTest==='repouso'?7:initialTest==='corrida'?8:initialTest==='carro'?3:initialTest==='mira'?6:isGun(selected)?0:selected.clip==='free'?2:4)
last=performance.now();requestAnimationFrame(update)




