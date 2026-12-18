const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',restart:'M4 4v6h6M4.6 15a8 8 0 1 0 1.9-8.3L4 10',
 sound:'M4 9v6h4l5 4V5L8 9H4Zm12 0a4 4 0 0 1 0 6m2.5-8.5a7.5 7.5 0 0 1 0 11',mute:'M4 9v6h4l5 4V5L8 9H4Zm12 1 5 5m0-5-5 5',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'}
const svg=k=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))
const pad=n=>String(n).padStart(2,'0'),FPS=24,AUTO_NAME='Barqueiro'

/* ---------- Som (ElevenLabs): efeitos alinhados pelo pico e música de fundo em quatro takes ---------- */
let ac=null,master=null,bus={},muted=false,hum=null,music=null,take=+(localStorage.getItem('shadyport.ficha.take')||1)
const FILES=['cela','tubos','zumbido','flash','letra','interruptor','carimbo','whoosh','musica-1','musica-2','musica-3','musica-4'],BUF={},PEAK={}
const MIX={sfx:.9,hum:.22,music:.38}
function audio(){
 if(!ac){ac=new AudioContext();master=ac.createGain();master.connect(ac.destination)
  for(const k in MIX){bus[k]=ac.createGain();bus[k].gain.value=MIX[k];bus[k].connect(master)}
  setVol();FILES.forEach(load)}
 if(ac.state==='suspended')ac.resume();return ac}
function bytes(k){const t=atob(window.SONS[k]),u=new Uint8Array(t.length);for(let i=0;i<t.length;i++)u[i]=t.charCodeAt(i);return u.buffer}
async function load(k){try{const raw=window.SONS&&window.SONS[k]?bytes(k):await(await fetch('audio/'+k+'.mp3')).arrayBuffer();const b=await ac.decodeAudioData(raw);BUF[k]=b
 const d=b.getChannelData(0);let m=0,i0=0;for(let i=0;i<d.length;i++){const v=Math.abs(d[i]);if(v>m){m=v;i0=i}}PEAK[k]=i0/b.sampleRate
 if(k==='zumbido'&&wantHum&&!hum)humOn(true);if(k==='musica-'+take&&wantMusic)musicOn(true)}catch(e){console.warn('som',k,e)}}
function setVol(){if(master)master.gain.value=muted?0:+$('vol').value}
const live=()=>ac&&ac.state!=='closed'
function snd(k,{offset=0,loop=false,to='sfx',gain=1}={}){
 if(!live()||!BUF[k])return null
 const s=ac.createBufferSource(),g=ac.createGain();s.buffer=BUF[k];s.loop=loop;g.gain.value=gain;s.connect(g);g.connect(bus[to]);s.start(0,Math.max(0,Math.min(offset,BUF[k].duration-.01)));return{s,g}}
function fade(n,t=.4){if(!n)return;n.g.gain.setTargetAtTime(0,ac.currentTime,t/3);setTimeout(()=>{try{n.s.stop()}catch{}},t*1000+200)}
// lead: quanto tempo antes do pico o som deve começar (o pico cai no instante da ação).
const sfx=(k,lead=.03)=>snd(k,{offset:(PEAK[k]||0)-lead})
let wantHum=false,wantMusic=false
function humOn(on){wantHum=on;if(on&&!hum)hum=snd('zumbido',{loop:true,to:'hum'});if(!on&&hum){fade(hum,.15);hum=null}}
function musicOn(on){wantMusic=on;if(on&&!music)music=snd('musica-'+take,{loop:true,to:'music'});if(!on&&music){fade(music,1.2);music=null}}
function setTake(n){take=n;localStorage.setItem('shadyport.ficha.take',n);document.querySelectorAll('.take').forEach(b=>b.classList.toggle('on',+b.dataset.t===n));if(music){fade(music,.3);music=null;if(playing&&idx<7)musicOn(true)}}

/* ---------- Planos (renderizados no Blender) ---------- */
const sub=(t,who)=>()=>{$('sub').innerHTML=(who?'<em>'+who+'</em>':'')+t;$('sub').classList.add('on')}
const unsub=()=>$('sub').classList.remove('on')
const pop=()=>{const f=$('flash');f.classList.remove('pop');void f.offsetWidth;f.classList.add('pop')}
const SHOTS=[
 {id:'chegada',label:'Chegada',d:'As luzes acendem a piscar. Ele espera de cabeça baixa, levanta-a e ergue a placa enquanto a câmara entra ao ombro.',
  cue:[[0,()=>{snd('cela');musicOn(true)}],[.4,()=>snd('tubos')],[.96,()=>humOn(true)],[1.2,()=>$('slate').classList.add('on')],[2.3,sub('Next.','Officer')]]},
 {id:'detalhe',label:'Rosto',d:'Grande plano em arco: ergue o queixo para a lente e pestaneja.',
  cue:[[0,()=>{$('slate').classList.remove('on');unsub()}],[.3,sub('Chin up. Eyes on the lens.','Officer')]]},
 {id:'visual',label:'Visual',d:'Respira, passa o peso de um pé para o outro e a placa acompanha as mãos. Segue sem parar para o nome.',
  cue:[[0,unsub]]},
 {id:'nome',label:'Nome',hold:1,d:'A câmara assenta na placa e o nome entra letra a letra.',
  cue:[[0,unsub],[.2,sub('Name. Letters on the board.','Officer')],[1.9,openNamer]]},
 {id:'frente',label:'Frente',d:'Ponto de vista da câmara de cadastro. Flash.',
  cue:[[0,()=>{unsub();$('namer').hidden=true;sfx('flash',1/speed)}],[.05,sub('Front.','Officer')],[1,pop]]},
 {id:'perfil',label:'Perfil',d:'Vira o corpo para a esquerda, a cabeça primeiro. Segundo flash, encolhe-se e semicerra os olhos.',
  cue:[[0,()=>{sub('Turn left.','Officer')();sfx('flash',1.583/speed)}],[1.583,pop]]},
 {id:'saida',label:'Saída',d:'As luzes apagam-se uma a uma, a porta de grades abre e a luz dura do corredor deixa-lhe meia cara na sombra. Meio sorriso.',
  cue:[[0,unsub],[.15,sub('You\'re free to go. For now.','Officer')],[.875,()=>sfx('interruptor')],[1.62,()=>{sfx('interruptor');humOn(false)}],[2.1,()=>{unsub();sfx('whoosh',.6)}]]},
 {id:'base',label:'Base',d:'Corte para a base privada. O nome cai como carimbo da nametag.'}
]
let Q={}
const vids=SHOTS.slice(0,7).map(s=>{const v=document.createElement('video');v.src='planos/'+s.id+'.mp4';v.preload='auto';v.muted=true;v.playsInline=true;$('videos').appendChild(v);return v})
if(window.QUADS)Q=window.QUADS;else fetch('planos/quads.json').then(r=>r.json()).then(j=>Q=j).catch(()=>{})

/* ---------- Placa: letras deformadas pela homografia da câmara ---------- */
const BW=1000,BH=219
const board=$('board');board.style.width=BW+'px';board.style.height=BH+'px';board.style.fontSize='150px';board.style.left=board.style.top='0';board.style.transformOrigin='0 0'
function adj(m){return[m[4]*m[8]-m[5]*m[7],m[2]*m[7]-m[1]*m[8],m[1]*m[5]-m[2]*m[4],m[5]*m[6]-m[3]*m[8],m[0]*m[8]-m[2]*m[6],m[2]*m[3]-m[0]*m[5],m[3]*m[7]-m[4]*m[6],m[1]*m[6]-m[0]*m[7],m[0]*m[4]-m[1]*m[3]]}
function mm(a,b){const c=[];for(let i=0;i<3;i++)for(let j=0;j<3;j++){let s=0;for(let k=0;k<3;k++)s+=a[3*i+k]*b[3*k+j];c[3*i+j]=s}return c}
function mv(m,v){return[m[0]*v[0]+m[1]*v[1]+m[2]*v[2],m[3]*v[0]+m[4]*v[1]+m[5]*v[2],m[6]*v[0]+m[7]*v[1]+m[8]*v[2]]}
function basis(p){const m=[p[0],p[2],p[4],p[1],p[3],p[5],1,1,1],v=mv(adj(m),[p[6],p[7],1]);return mm(m,[v[0],0,0,0,v[1],0,0,0,v[2]])}
function warp(q){let t=mm(basis(q),adj(basis([0,0,BW,0,BW,BH,0,BH])));t=t.map(x=>x/t[8]);return 'matrix3d('+[t[0],t[3],0,t[6],t[1],t[4],0,t[7],0,0,1,0,t[2],t[5],0,t[8]].join(',')+')'}
let boardText=''
function setBoard(text){
 if(text===boardText)return
 const keep=text.startsWith(boardText)?boardText.length:0
 board.innerHTML=[...text].map((c,i)=>'<i'+(i<keep?' style="animation:none"':'')+'>'+c+'</i>').join('');boardText=text
}
function placeBoard(){
 const s=SHOTS[idx],v=vids[idx],list=s&&Q[s.id]
 const f=list?Math.min(list.length-1,Math.max(0,Math.floor(v.currentTime*FPS))):0
 const show=list&&list[f]&&name&&(s.id!=='nome'||v.currentTime>=1.9)
 board.classList.toggle('on',!!show)
 if(!show)return
 board.style.transform=warp(list[f])
 let light=1
 if(s.id==='saida'){light=v.currentTime>1.62?.14:v.currentTime>.875?.5:1}
 board.style.filter='brightness('+light+')'+(s.id==='saida'?' blur(.4px)':'')
}

/* ---------- Estado e fluxo ---------- */
const store={get:()=>{try{return JSON.parse(localStorage.getItem('shadyport.ficha')||'null')}catch{return null}},set:v=>localStorage.setItem('shadyport.ficha',JSON.stringify(v)),clear:()=>localStorage.removeItem('shadyport.ficha')}
let idx=0,playing=false,mode='play',speed=1,fired=new Set(),name='',typed=0,typeAt=0,lookDone=false
let entry=store.get()?'again':'first'
function go(i,at=0){
 idx=Math.max(0,Math.min(SHOTS.length-1,i));fired=new Set()
 vids.forEach((v,j)=>{if(j!==idx){v.pause();v.classList.remove('on')}})
 $('endcard').classList.remove('on');$('namer').hidden=true;unsub()
 if(idx<1)$('slate').classList.remove('on')
 if(idx<3&&mode==='auto'){name='';setBoard('')}
 if(idx===7)return ending()
 const v=vids[idx];v.classList.add('on');v.loop=false;v.playbackRate=speed
 v.currentTime=at
 for(const [t,fn] of SHOTS[idx].cue)if(t<at)fired.add(t)
 if(idx===3&&at>=1.9)openNamer()
 if(idx>=1&&idx<6)humOn(true);if(idx===0&&at<.96)humOn(false)
 if(playing)v.play().catch(()=>{})
 info();rail()
}
function next(){go(idx+1)}
function openNamer(){
 $('namer').hidden=false;const inp=$('nameIn')
 if(mode==='auto'){inp.readOnly=true;inp.value='';name='';typed=0;typeAt=performance.now()}
 else{inp.readOnly=false;inp.value=name;setTimeout(()=>inp.focus({preventScroll:true}),40)}
 checkName()
}
function ending(){
 humOn(false);$('endcard').classList.add('on')
 const n=name||AUTO_NAME;$('stampName').textContent=n
 const st=$('stamp');st.style.animation='none';void st.offsetWidth;st.style.animation=''
 sfx('carimbo',.51/speed);setTimeout(()=>musicOn(false),2500)
 if(mode==='play'&&entry==='first'){store.set({name:n});entry='again';pill();$('endNote').textContent='Corte para a base privada · ficha guardada. A cinemática não volta a aparecer.'}
 else $('endNote').textContent=entry==='again'&&mode==='play'?'Entrada seguinte: sem cinemática, direto para a base.':'Corte para a base privada.'
 play(false);info();rail()
}
vids.forEach((v,j)=>v.addEventListener('ended',()=>{
 if(j!==idx)return
 if(j===3&&(mode==='play'&&!nameOk()||mode==='auto'&&typed<AUTO_NAME.length))return   // fica no último fotograma
 next()
}))
function tick(){
 if(idx<7){
  const v=vids[idx],t=v.currentTime
  if(playing)for(const [at,fn] of SHOTS[idx].cue)if(!fired.has(at)&&t>=at){fired.add(at);fn()}
  if(mode==='auto'&&idx===3&&!$('namer').hidden&&playing){
   const n=Math.min(AUTO_NAME.length,Math.floor((performance.now()-typeAt)/(130/speed)))
   if(n!==typed){typed=n;name=AUTO_NAME.slice(0,n);$('nameIn').value=name;sfx('letra');setBoard(name.toUpperCase());if(n===AUTO_NAME.length&&v.ended)setTimeout(next,500/speed)}
  }
  placeBoard()
  ;[...$('timeline').children].forEach((b,i)=>b.firstChild.style.transform='scaleX('+(i<idx?1:i>idx?0:Math.min(1,t/(v.duration||1)))+')')
 }else[...$('timeline').children].forEach(b=>b.firstChild.style.transform='scaleX(1)')
 requestAnimationFrame(tick)
}
function play(on){
 playing=on;$('play').classList.toggle('on',on);$('play').innerHTML=svg(on?'pause':'play')
 if(idx<7){on?vids[idx].play().catch(()=>{}):vids[idx].pause()}
 if(!on){humOn(false);musicOn(false)}else{if(idx>=1&&idx<6)humOn(true);if(idx<7)musicOn(true)}
}
function restart(){
 audio()
 if(entry==='again'&&mode==='play'){go(7);return}
 lookDone=false;if(mode==='auto'){name='';setBoard('')}
 playing=true;go(0);play(true)
}
function skip(){
 audio()
 if(idx<3)go(3,1.9)
 else if(idx===3){if(mode==='auto'){name=AUTO_NAME;setBoard(name.toUpperCase())}if(nameOk())go(7)}
 else go(7)
 if(idx<7&&!playing)play(true)
}

/* ---------- Nome (regra das nametags) ---------- */
const nameRe=/^[A-Za-z0-9_-]{3,10}$/,nameOk=()=>nameRe.test(name)
function checkName(){const v=$('nameIn').value,r=$('nameRule');r.textContent=v.length&&v.length<3?'Too short: 3–10 characters':'3–10 letters, numbers, _ or -';r.classList.toggle('bad',!!v.length&&v.length<3);$('nameOk').disabled=mode==='auto'||!nameRe.test(v)}
$('nameIn').oninput=e=>{
 if(mode==='auto')return
 const c=e.target.value.replace(/[^A-Za-z0-9_-]/g,'').slice(0,10);if(c!==e.target.value)e.target.value=c
 if(c.length>name.length)sfx('letra');name=c;setBoard(c.toUpperCase());checkName()
}
const sign=()=>{if(mode==='play'&&nameOk()){$('nameIn').blur();go(4)}}
$('nameOk').onclick=sign
$('nameIn').onkeydown=e=>{e.stopPropagation();if(e.key==='Enter')sign();if(e.key==='Escape')$('nameIn').blur()}

/* ---------- Faixa, coleção e controlos ---------- */
$('timeline').innerHTML=SHOTS.map((s,i)=>'<button class="'+(s.hold?'hold':'')+'" style="flex:'+(i===7?2.5:[4.5,3,4,3,2,2.5,3.5][i])+'"><b></b>'+pad(i+1)+' · '+s.label+(s.hold?' ◆':'')+'</button>').join('')
;[...$('timeline').children].forEach((b,i)=>b.onclick=()=>{audio();if(i===4&&!name)name=mode==='auto'?AUTO_NAME:name;if(i>3&&!nameOk()&&mode==='play'){go(3,1.9);return}if(i>=3)lookDone=true;playing=true;go(i);play(true)})
const poster=i=>i===7?'planos/saida-a.jpg':'planos/'+SHOTS[i].id+'-'+(i===3||i===0?'z':'a')+'.jpg'
for(const parent of ['rail','grid'])SHOTS.forEach((s,i)=>{
 if(parent==='rail'&&i===7)return
 const b=document.createElement('button');b.className='item'
 b.innerHTML='<img alt="" src="'+poster(i)+'"><span>'+s.label+'<small>'+pad(i+1)+'</small></span>'+(parent==='grid'?'<p>'+s.d+'</p>':'')
 b.onclick=()=>{collection(false);$('timeline').children[i].click()}
 $(parent).appendChild(b)
})
function rail(){[...$('rail').children].forEach((b,j)=>b.classList.toggle('on',j===idx));history.replaceState(null,'','#'+SHOTS[idx].id)}
function info(){$('number').textContent='Plano '+pad(idx+1)+' / 08';$('name').textContent=SHOTS[idx].label;$('finish').textContent=SHOTS[idx].d}
function collection(on){$('collection').hidden=!on;$('viewer').hidden=on;$('rail').hidden=on;$('one').classList.toggle('on',!on);$('all').classList.toggle('on',on);if(on)play(false);fit()}
function setMode(m){mode=m;$('mPlay').classList.toggle('on',m==='play');$('mAuto').classList.toggle('on',m==='auto');lookDone=m==='auto';name='';setBoard('');playing=true;go(0);play(true)}
function pill(){$('entry').classList.toggle('done',entry==='again');$('entry').lastChild.textContent=entry==='first'?'Primeira entrada':'Entrada seguinte';$('entry').title=entry==='first'?'Ainda sem ficha: a cinemática corre. Clica para simular uma entrada seguinte.':'Já há ficha: entra direto na base. Clica para repor a primeira entrada.'}
$('entry').onclick=()=>{audio();if(entry==='again'){store.clear();entry='first'}else{store.set({name:name||AUTO_NAME});entry='again'}pill();mode==='play'&&entry==='again'?go(7):restart()}
function fit(){const m=$('viewer'),full=document.body.classList.contains('full'),s=Math.min((m.clientWidth-2*(full?20:200))/1280,(m.clientHeight-(full?120:190))/720,1.6);$('stage').style.transform='translateY(-34px) scale('+Math.max(.3,s)+')'}
function full(){document.body.classList.toggle('full');$('full').innerHTML=svg(document.body.classList.contains('full')?'exit':'full');fit()}
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('play').onclick=()=>{audio();if(idx===7)return restart();play(!playing)}
$('restart').onclick=restart;$('skip').onclick=skip
$('mPlay').onclick=()=>{audio();setMode('play')};$('mAuto').onclick=()=>{audio();setMode('auto')}
document.querySelectorAll('.spd').forEach(b=>b.onclick=()=>{speed=+b.dataset.s;vids.forEach(v=>v.playbackRate=speed);document.querySelectorAll('.spd').forEach(x=>x.classList.toggle('on',x===b))})
$('mute').onclick=()=>{audio();muted=!muted;setVol();$('mute').innerHTML=svg(muted?'mute':'sound')}
$('vol').oninput=()=>{audio();setVol()}
document.querySelectorAll('.take').forEach(b=>{b.classList.toggle('on',+b.dataset.t===take);b.onclick=()=>{audio();setTake(+b.dataset.t)}})
$('full').onclick=full
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||e.target.tagName==='INPUT')return
 if(e.code==='Space'&&!e.target.closest('button')){e.preventDefault();$('play').click()}
 else if(e.key==='r'||e.key==='R')restart()
 else if(e.key==='Escape'){if(document.body.classList.contains('full'))full();else skip()}
 else if(e.key==='f'||e.key==='F')full()
 else if(e.key==='m'||e.key==='M')$('mute').click()
}
window.onresize=fit
pill();fit();info();audio()
const start=Math.max(0,SHOTS.findIndex(s=>s.id===location.hash.slice(1)))
if(entry==='again')go(7);else go(start)
requestAnimationFrame(tick)
