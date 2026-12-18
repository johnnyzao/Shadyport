// Shadyport · Barra rápida 02 — barra 01 aprovada, sem tambor, e cinco propostas para a zona de efeitos.
// Slot 1: qualquer arma menos pistolas · Slot 2: só pistolas · 3 e 4 livres · 5 granadas · 6 curas.
const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 minus:'M5 12h14',plus:'M5 12h14M12 5v14',reset:'M4 4v6h6M20 12a8 8 0 0 1-14.9 4M4.6 9A8 8 0 0 1 20 12',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6'
}
const svg=k=>'<svg class="i" viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))

// Silhuetas desenhadas para os slots dedicados que não têm textura: granada de gomos (com alavanca e argola) e kit de cura.
const GRENADE='<path fill-rule="evenodd" d="M7.5 20a8.5 9.5 0 1 0 17 0a8.5 9.5 0 1 0-17 0ZM8.8 16.6h14.4v1.1H8.8ZM8.6 22.3h14.8v1.1H8.6ZM15.45 11.6h1.1v5h-1.1ZM15.45 17.7h1.1v4.6h-1.1ZM15.45 23.4h1.1v5h-1.1Z"/>'+
 '<rect x="13" y="4.5" width="7" height="5" rx="1.2"/><rect x="14" y="8.5" width="5" height="3"/>'+
 '<path d="M19 5.4h3.6c1.3 0 2.1.8 2.1 2.1v13.4c0 .8-.5 1.3-1.3 1.3h-.4V8.6c0-.6-.4-1-1-1H19Z"/>'+
 '<rect x="10" y="6.6" width="3.4" height="1.6"/><circle cx="7.6" cy="7.4" r="3" fill="none" stroke="currentColor" stroke-width="1.7"/>'
const HEAL='<path d="M12 9.5V7.4c0-1 .7-1.7 1.7-1.7h4.6c1 0 1.7.7 1.7 1.7v2.1" fill="none" stroke="currentColor" stroke-width="2"/>'+
 '<path fill-rule="evenodd" d="M8 9h16a3 3 0 0 1 3 3v11a3 3 0 0 1-3 3H8a3 3 0 0 1-3-3V12a3 3 0 0 1 3-3ZM14.5 12.5h3V16H21v3h-3.5v3.5h-3V19H11v-3h3.5Z"/>'
const shape=(body,cls,color)=>'<svg class="'+cls+'" viewBox="0 0 32 32"'+(color?' style="color:'+color+'"':'')+'>'+body+'</svg>'
const grenade=(cls,color)=>shape(GRENADE,cls,color)
const X='<svg class="x" viewBox="0 0 16 16"><path d="M3 3l10 10M13 3 3 13"/></svg>'
const BAG='<svg viewBox="0 0 24 24"><path d="M9 6V4.5A1.5 1.5 0 0 1 10.5 3h3A1.5 1.5 0 0 1 15 4.5V6"/><rect x="5" y="6" width="14" height="15" rx="4"/><path d="M9 13h6M9 16.5h6"/></svg>'

// Silhuetas dos slots dedicados vazios: a forma real de uma espingarda, de uma pistola, de uma granada e de um kit.
const GHOST=['<img class="ghost" src="armas/Breaker.png" alt="">','<img class="ghost" src="armas/Ember.png" alt="">',X,X,
 grenade('g'),shape(HEAL,'g')]

const LOADS={
 full:[{img:'armas/Breaker.png',name:'Breaker',mag:24},{img:'armas/Ember.png',name:'Ember',mag:10},
  {img:'itens/18.png',name:'Cocaine',count:3},{img:'itens/19.png',name:'Armor plate',count:5},
  {svg:true,name:'HE grenade',count:2},{img:'itens/17.png',name:'Station 9',count:5}],
 arms:[{img:'armas/Breaker.png',name:'Breaker',mag:24},{img:'armas/Ember.png',name:'Ember',mag:10},null,null,null,null],
 none:[null,null,null,null,null,null]
}

// Efeitos do jogo: cocaína (+15% de sprint durante 10 s, nova dose só 30 s depois), proteção ao reaparecer (2,5 s) e procurado.
const BOOST=10,WAIT=30,SHIELD=2.5
const SHIELD_SVG='<svg viewBox="0 0 24 24" style="fill:#4AD8E8"><path d="M12 2.5 4 5.5v6c0 5 3.4 8.6 8 10 4.6-1.4 8-5 8-10v-6Z"/></svg>'
const FX={
 coke:{icon:'<img src="itens/18.png" alt="">',lab:'Sprint',val:'+15%',c:'#B8F25A',dur:BOOST},
 shield:{icon:SHIELD_SVG,lab:'Protected',val:'',c:'#4AD8E8',dur:SHIELD},
 wanted:{icon:'<span class="bang">!</span>',lab:'Wanted',val:'',c:'#FF6B3D',dur:0}
}
const PROPOSALS=[
 {id:'e1',name:'01 · Cartões',short:'Ícone, nome e segundos',
  finish:'Cartões com a linguagem da barra: ícone, efeito e segundos, e um fio que se esvazia por baixo.'},
 {id:'e2',name:'02 · Anéis',short:'Contagem em anel',
  finish:'Um círculo por efeito com o anel a esvaziar no sentido dos ponteiros, como a cocaína já faz hoje, e os segundos por baixo.'},
 {id:'e3',name:'03 · Texto',short:'Linhas sem caixa',
  finish:'Só ícone e texto sobre o jogo, uma linha por efeito, alinhadas à direita como o resto do HUD.'},
 {id:'e4',name:'04 · Caixas',short:'Quadrados da barra',
  finish:'Os efeitos usam as mesmas caixas da barra: o quadrado escurece de cima para baixo e os segundos ficam no canto, como os números dos slots.'},
 {id:'e5',name:'05 · Destaque',short:'O efeito ativo em grande',
  finish:'O efeito com tempo ocupa o lugar do tambor com os segundos em grande; os restantes ficam em círculos pequenos ao lado.'}
]

const state={p:0,load:'full',open:6,active:0,items:[],ammo:[],reloading:false,fx:[],cokeReady:0}
const now=()=>performance.now()/1000
function fill(){
 state.items=LOADS[state.load].map(o=>o&&Object.assign({},o))
 state.ammo=state.items.map(o=>o&&o.mag?o.mag:0)
 if(!state.items[state.active]||state.active>=state.open)state.active=state.items.findIndex((o,i)=>o&&i<state.open)
}

// Barra 01 aprovada. O slot da cocaína escurece de cima enquanto espera pela próxima dose.
function renderBar(el,live){
 el.className='hud p1'
 const wait=state.cokeReady-now()
 let h=''
 for(let i=0;i<6;i++){
  const open=i<state.open,o=open?state.items[i]:null,on=o&&state.active===i
  let face
  if(o)face=o.svg?grenade('gi','#8f9d63'):'<img src="'+o.img+'" alt="'+o.name+'">'
  else face=open||i!==2&&i!==3?GHOST[i]:X
  let n=''
  if(o&&o.mag&&on){const a=state.ammo[i];n='<span class="n'+(a<=3?' low':'')+'">'+a+'<i>|</i>'+o.mag+'</span>'}
  else if(o&&o.count>1)n='<span class="n">'+o.count+'</span>'
  let cool=''
  if(o&&o.name==='Cocaine'&&wait>0&&live)cool='<div class="cool" style="transform:scaleY('+(wait/WAIT)+')"></div><span class="n" style="right:auto;left:50%;bottom:auto;top:50%;transform:translate(-50%,-50%);color:#FFC01A">'+Math.ceil(wait)+' s</span>'
  h+='<div class="s '+(i<2?'w':'q')+(on?' on':'')+(open?'':' lock')+'" data-i="'+i+'"><div class="face">'+face+n+cool+'</div><kbd>'+(i+1)+'</kbd></div>'
 }
 const used=state.load==='full'?17:state.load==='arms'?6:0
 h+='<div class="div"></div><div class="s bag"><div class="face">'+BAG+'<div class="fill"><b style="width:'+Math.round(used/30*100)+'%"></b></div></div><kbd>B</kbd></div>'
 el.innerHTML=h
 if(live)el.querySelectorAll('.s[data-i]').forEach(s=>s.onclick=e=>{e.stopPropagation();select(+s.dataset.i)})
}

// Zona de efeitos de uma proposta. list: [{k,left}] com left em segundos (0 = sem tempo).
function renderFx(el,pi,list){
 el.className='fx '+PROPOSALS[pi].id
 const firstTimed=list.findIndex(x=>FX[x.k].dur)
 el.innerHTML=list.map((x,n)=>{
  const d=FX[x.k],f=d.dur?Math.max(0,x.left/d.dur):1
  const t=d.dur?(x.left<10?x.left.toFixed(1):Math.ceil(x.left))+' s':''
  const style='--c:'+d.c+';--f:'+f.toFixed(3)
  const lab='<span class="lab">'+(d.val?'<span class="val">'+d.val+'</span> ':'')+d.lab+'</span>'
  const tt=t?'<span class="t">'+t+'</span>':''
  const cls='e'+(x.fresh?' new':'')+(x.ending?' end':'')
  switch(pi){
   case 0:return '<div class="'+cls+'" style="'+style+'"><div class="ic">'+d.icon+'</div>'+lab+tt+(d.dur?'<div class="bar"><b style="width:'+f*100+'%"></b></div>':'')+'</div>'
   case 1:return '<div class="'+cls+'" style="'+style+'"><div class="ring"><div class="ic">'+d.icon+'</div></div>'+(t?'<span class="t">'+t+'</span>':'<span class="t lab" style="color:var(--c)">'+d.lab+'</span>')+'</div>'
   case 2:return '<div class="'+cls+'" style="'+style+'"><div class="ic">'+d.icon+'</div>'+lab+tt+'</div>'
   case 3:return '<div class="'+cls+'" style="'+style+'">'+(d.dur?'<div class="drain"></div>':'')+'<div class="ic">'+d.icon+'</div>'+tt+'</div>'
   default:{
    const big=n===firstTimed
    if(big)return '<div class="'+cls+' big" style="'+style+'"><div class="stack"><span class="t">'+(x.left<10?x.left.toFixed(1):Math.ceil(x.left))+'<small>s</small></span>'+lab+'</div><div class="ic">'+d.icon+'</div></div>'
    return '<div class="'+cls+' small" style="'+style+'"><div class="ic">'+d.icon+'</div></div>'
   }
  }
 }).join('')
}
const liveFx=()=>state.fx.map(x=>({k:x.k,left:FX[x.k].dur?Math.max(0,x.until-now()):0,fresh:now()-x.start<.3,ending:FX[x.k].dur&&x.until-now()<.25}))
const DEMO=[{k:'coke',left:6.4},{k:'shield',left:1.8},{k:'wanted',left:0}]

function start(k){
 if(k==='wanted'){
  const i=state.fx.findIndex(x=>x.k==='wanted')
  if(i>=0)state.fx.splice(i,1);else state.fx.push({k,start:now(),until:0})
  return
 }
 state.fx=state.fx.filter(x=>x.k!==k)
 state.fx.unshift({k,start:now(),until:now()+FX[k].dur})
}

let noteTimer
function note(t){const n=$('note');n.textContent=t;n.classList.add('on');clearTimeout(noteTimer);noteTimer=setTimeout(()=>n.classList.remove('on'),1300)}
function select(i){
 if(i>=state.open){note('Slot '+(i+1)+' locked · bigger backpack');return}
 if(!state.items[i]){note(['Primary weapon','Pistol','Free slot','Free slot','Grenades','Healing'][i]+' · empty');return}
 state.active=i;state.reloading=false;draw()
}
function useCocaine(){
 const i=state.items.findIndex(o=>o&&o.name==='Cocaine')
 if(i<0||i>=state.open){note('No cocaine in the quick slots');return false}
 const wait=state.cokeReady-now()
 if(wait>0){note('Next dose in '+Math.ceil(wait)+' s');return false}
 const o=state.items[i]
 o.count--;if(o.count<=0){state.items[i]=null;if(state.active===i)state.active=0}
 state.cokeReady=now()+WAIT
 start('coke');return true
}
function act(){
 const i=state.active,o=state.items[i]
 if(!o)return
 if(o.mag){
  if(state.reloading)return
  if(state.ammo[i]>0)state.ammo[i]--
  else{note('Empty · R to reload');return}
 }else if(o.name==='Cocaine'){if(!useCocaine())return}
 else{o.count--;if(o.count<=0){state.items[i]=null;state.active=0}}
 draw(true)
}
function reload(){
 const i=state.active,o=state.items[i]
 if(!o||!o.mag||state.reloading||state.ammo[i]===o.mag)return
 state.reloading=true;note('Reloading')
 setTimeout(()=>{if(state.reloading&&state.active===i){state.ammo[i]=o.mag;state.reloading=false;draw()}},1200)
}

function draw(pulse){
 const p=PROPOSALS[state.p]
 renderBar($('bar'),true)
 if(pulse){const s=$('bar').querySelector('.s.on');if(s)s.classList.add('use')}
 renderFx($('fx'),state.p,liveFx())
 $('name').textContent=p.name
 $('finish').textContent=p.finish
 document.querySelectorAll('#rail .item').forEach((e,i)=>e.classList.toggle('on',i===state.p))
 minis()
}
// Relógio: só redesenha enquanto houver efeitos ou espera da dose.
setInterval(()=>{
 const t=now()
 const before=state.fx.length
 state.fx=state.fx.filter(x=>!FX[x.k].dur||x.until>t)
 if(state.fx.length||state.cokeReady>t-0.2||before!==state.fx.length){
  renderFx($('fx'),state.p,liveFx())
  renderBar($('bar'),true)
 }
},100)

function card(i,grid){
 const p=PROPOSALS[i]
 return '<button class="item" data-p="'+i+'"><div class="mini"><div class="hud"></div><div class="fxm"></div></div><span>'+p.name+'<small>'+p.short+'</small></span>'+(grid?'<p>'+p.finish+'</p>':'')+'</button>'
}
function minis(){
 document.querySelectorAll('.item').forEach(e=>{
  const i=+e.dataset.p,box=e.querySelector('.mini'),hud=box.querySelector('.hud'),fx=box.querySelector('.fxm')
  renderBar(hud,false);renderFx(fx,i,DEMO);fx.className+=' fxm'
  const k=box.clientWidth/1600*2.15
  hud.style.transform='translate(-'+(32*k)+'px,-'+(22*k)+'px) scale('+k+')'
  fx.style.transform='translate(-'+(32*k)+'px,-'+(116*k)+'px) scale('+k+')'
  box.style.backgroundSize=(1600*k)+'px auto'
 })
}

// ---------- Visor: escala, zoom e expansão ----------
let zoom=0
function fit(){
 const st=$('stage'),fr=$('frame'),base=Math.min(st.clientWidth/1600,st.clientHeight/900)
 const s=zoom?base*Math.pow(1.25,zoom):base
 st.classList.toggle('zoomed',zoom>0)
 if(zoom>0){fr.style.left='0';fr.style.top='0';fr.style.transform='scale('+s+')'}
 else{fr.style.left='50%';fr.style.top='50%';fr.style.transform='translate('+(-800*s)+'px,'+(-450*s)+'px) scale('+s+')'}
 $('scale').textContent=Math.round(s*100)+'%'
 if(zoom>0){const sp=st.querySelector('.spacer')||st.appendChild(Object.assign(document.createElement('div'),{className:'spacer'}));sp.style.cssText='width:'+1600*s+'px;height:'+900*s+'px'}
 else st.querySelector('.spacer')?.remove()
 minis()
}
$('plus').onclick=()=>{zoom=Math.min(zoom+1,6);fit()}
$('minus').onclick=()=>{zoom=Math.max(zoom-1,0);fit()}
$('scale').onclick=()=>{zoom=0;fit()}
$('full').onclick=()=>{
 const on=document.body.classList.toggle('full')
 $('full').innerHTML=svg(on?'exit':'full');$('full').title=on?'Sair da vista expandida':'Expandir vista'
 fit()
}
addEventListener('resize',fit)

// ---------- Controlos ----------
const group=(id,key,fn)=>$(id).querySelectorAll('button').forEach(b=>b.onclick=()=>{
 $(id).querySelectorAll('button').forEach(x=>x.classList.toggle('on',x===b));fn(b.dataset[key]);draw()})
group('loads','l',v=>{state.load=v;state.reloading=false;fill()})
group('open','o',v=>{state.open=+v;fill()})
$('fxbtn').querySelectorAll('button').forEach(b=>b.onclick=()=>{
 const k=b.dataset.x
 if(k==='clear'){state.fx=[];state.cokeReady=0}
 else if(k==='coke')useCocaine()
 else start(k)
 draw()
})
$('fire').onclick=act
$('reload').onclick=reload
$('reset').onclick=()=>{state.active=0;state.reloading=false;state.fx=[];state.cokeReady=0;fill();draw()}
$('screen').addEventListener('mousedown',e=>{if(e.button===0)act()})
$('screen').addEventListener('wheel',e=>{
 e.preventDefault()
 const dir=e.deltaY>0?1:-1
 for(let k=1;k<=6;k++){const i=(state.active+dir*k+60)%6;if(i<state.open&&state.items[i]){state.active=i;state.reloading=false;break}}
 draw()
},{passive:false})
addEventListener('keydown',e=>{
 if(e.target.closest('input'))return
 if(e.key>='1'&&e.key<='6'){select(+e.key-1)}
 else if(e.key==='r'||e.key==='R')reload()
 else if(e.key==='f'||e.key==='F'||e.key===' '){e.preventDefault();act()}
 else if(e.key==='ArrowRight'||e.key==='ArrowLeft'){go((state.p+(e.key==='ArrowRight'?1:4))%5)}
})

// ---------- Faixa, coleção e ligações por #id ----------
$('rail').innerHTML=PROPOSALS.map((p,i)=>card(i)).join('')
$('grid').innerHTML=PROPOSALS.map((p,i)=>card(i,true)).join('')
function go(i){state.p=i;history.replaceState(null,'','#'+PROPOSALS[i].id);view(true);draw()}
document.querySelectorAll('.item').forEach(e=>e.onclick=()=>go(+e.dataset.p))
function view(one){
 $('viewer').hidden=!one;$('rail').hidden=!one;$('collection').hidden=one
 $('one').classList.toggle('on',one);$('all').classList.toggle('on',!one)
 requestAnimationFrame(()=>{fit();minis()})
}
$('one').onclick=()=>view(true)
$('all').onclick=()=>view(false)
addEventListener('hashchange',()=>{const i=PROPOSALS.findIndex(p=>'#'+p.id===location.hash);if(i>=0&&i!==state.p){state.p=i;draw()}})

const first=PROPOSALS.findIndex(p=>'#'+p.id===location.hash)
state.p=first>=0?first:0
fill();draw();requestAnimationFrame(fit)
