// Shadyport · Barra rápida 01 — estudo da barra do canto inferior direito.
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
const PROPOSALS=[
 {id:'p1',name:'01 · Referência',short:'Cópia do exemplo',
  finish:'Cópia direta do exemplo: caixas neutras translúcidas, a arma na mão com contorno lima e as balas no canto, tecla por baixo de cada slot e X nos vazios.'},
 {id:'p2',name:'02 · Cobalto',short:'Paleta do Shadyport',
  finish:'A mesma forma do exemplo na paleta Sal & Cobalto: fundo azul-noite e foco dourado do menu no slot em uso.'},
 {id:'p3',name:'03 · Recorte',short:'Silhuetas sem caixas',
  finish:'Sem caixas: as armas são silhuetas claras sobre o jogo e só a da mão ganha cor, com um traço lima por baixo.'},
 {id:'p4',name:'04 · Quadrados',short:'Seis caixas iguais',
  finish:'Seis quadrados iguais e mais compactos. As armas cabem inteiras na caixa; a barra ocupa menos largura.'},
 {id:'p5',name:'05 · Faixa',short:'Régua contínua',
  finish:'Uma régua contínua com divisórias finas. A ranhura em uso acende por baixo, como uma luz de painel.'}
]

const state={p:0,load:'full',open:6,drum:true,active:0,items:[],ammo:[],reloading:false}
function fill(){
 state.items=LOADS[state.load].map(o=>o&&Object.assign({},o))
 state.ammo=state.items.map(o=>o&&o.mag?o.mag:0)
 if(!state.items[state.active]||state.active>=state.open)state.active=state.items.findIndex((o,i)=>o&&i<state.open)
}

// Desenha a barra de uma proposta num contentor. Usado no visor, na faixa e na coleção.
function render(el,pi,live){
 const p=PROPOSALS[pi]
 el.className='hud '+p.id
 let h=''
 for(let i=0;i<6;i++){
  const open=i<state.open,o=open?state.items[i]:null,on=o&&state.active===i
  let face
  if(o)face=o.svg?grenade('gi','#8f9d63'):'<img src="'+o.img+'" alt="'+o.name+'">'
  // Os slots dedicados mostram sempre o que levam, mesmo bloqueados; o 3 e o 4 ficam com X.
  else face=open||i!==2&&i!==3?GHOST[i]:X
  let n=''
  if(o&&o.mag&&on){const a=state.ammo[i];n='<span class="n'+(a<=3?' low':'')+'">'+a+'<i>|</i>'+o.mag+'</span>'}
  else if(o&&o.count>1)n='<span class="n">'+o.count+'</span>'
  h+='<div class="s '+(i<2?'w':'q')+(on?' on':'')+(open?'':' lock')+(i===5?' last':'')+'" data-i="'+i+'"><div class="face">'+face+n+'</div><kbd>'+(i+1)+'</kbd></div>'
 }
 const used=state.load==='full'?17:state.load==='arms'?6:0
 h+='<div class="div"></div><div class="s bag"><div class="face">'+BAG+'<div class="fill"><b style="width:'+Math.round(used/30*100)+'%"></b></div></div><kbd>B</kbd></div>'
 el.innerHTML=h
 if(live)el.querySelectorAll('.s[data-i]').forEach(s=>s.onclick=e=>{e.stopPropagation();select(+s.dataset.i)})
}

let noteTimer
function note(t){const n=$('note');n.textContent=t;n.classList.add('on');clearTimeout(noteTimer);noteTimer=setTimeout(()=>n.classList.remove('on'),1300)}

function select(i){
 if(i>=state.open){note('Slot '+(i+1)+' locked · bigger backpack');return}
 if(!state.items[i]){note(['Primary weapon','Pistol','Free slot','Free slot','Grenades','Healing'][i]+' · empty');return}
 state.active=i;state.reloading=false;draw()
}
function act(){
 const i=state.active,o=state.items[i]
 if(!o)return
 if(o.mag){
  if(state.reloading)return
  if(state.ammo[i]>0)state.ammo[i]--
  else{note('Empty · R to reload');return}
 }else{
  o.count--;if(o.count<=0){state.items[i]=null;state.active=0}
 }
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
 render($('bar'),state.p,true)
 if(pulse){const s=$('bar').querySelector('.s.on');if(s)s.classList.add('use')}
 $('screen').classList.toggle('notambor',!state.drum)
 $('name').textContent=p.name
 $('finish').textContent=p.finish
 document.querySelectorAll('#rail .item').forEach((e,i)=>e.classList.toggle('on',i===state.p))
 minis()
}
function card(i,grid){
 const p=PROPOSALS[i]
 return '<button class="item" data-p="'+i+'"><div class="mini"><div class="hud"></div></div><span>'+p.name+'<small>'+p.short+'</small></span>'+(grid?'<p>'+p.finish+'</p>':'')+'</button>'
}
function minis(){
 document.querySelectorAll('.item').forEach(e=>{
  const i=+e.dataset.p,box=e.querySelector('.mini'),hud=box.querySelector('.hud')
  render(hud,i,false)
  const k=box.clientWidth/1600*2.15
  hud.style.transform='translate(-'+(32*k)+'px,-'+(22*k)+'px) scale('+k+')'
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
group('drum','d',v=>{state.drum=v==='1'})
$('fire').onclick=act
$('reload').onclick=reload
$('reset').onclick=()=>{state.active=0;state.reloading=false;fill();draw()}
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

const start=PROPOSALS.findIndex(p=>'#'+p.id===location.hash)
state.p=start>=0?start:0
fill();draw();requestAnimationFrame(fit)
