// Shadyport · Inventário 01 — estudo de disposição. Contentor à esquerda, mochila e equipamento fixos à direita.
const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 minus:'M5 12h14',plus:'M5 12h14M12 5v14',reset:'M4 4v6h6M20 12a8 8 0 0 1-14.9 4M4.6 9A8 8 0 0 1 20 12',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6'
}
const svg=k=>'<svg class="i" viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))

// ---------- Catálogo (nomes e preços do jogo; armas com valores de estudo) ----------
const RARITY=[['Common','#A8BDD0'],['Uncommon','#B8F25A'],['Rare','#4AD8E8'],['Epic','#A47CFF'],['Covert','#FF4F6E'],['Legendary','#FFC01A']]
const D={}
const def=(key,o)=>D[key]=Object.assign({name:key,w:1,h:1,r:0,value:0,stack:1},o)
for(const [k,d,mag,v,w,h,kind] of [
 ['MK4-A','Assault rifle',30,3200,3,2,'long'],['KA-47','Assault rifle',30,2900,3,2,'long'],['AWX','Sniper rifle',5,5200,3,2,'long'],
 ['R-880','Pump shotgun',6,1500,3,2,'long'],['VX-9','Drum shotgun',12,2600,3,2,'long'],
 ['GR-12','Submachine gun',30,1700,2,1,'long'],['MX7','Submachine gun',40,1900,2,1,'long'],
 ['Desert Hawk','Pistol',7,1100,2,1,'pistol'],['PX9-S','Suppressed pistol',12,800,2,1,'pistol']])
 def(k,{img:'armas/'+k.replace(/[- ]/g,'')+'.png',detail:d,mag,value:v,w,h,kind,weapon:true})
const PACKS=[['Pockets',12,2],['Drybag',18,2],['Courier',24,3],['Expedition',36,3],['Saddle',42,4],['Carry-On',54,4]]
const PRICE=[0,1200,5000,9000,15000,40000,4000,7500,10000,15000,40000,2700,12000,750,50,75,125,350,180,180,25000]
PACKS.slice(1).forEach(([k,cap,quick],i)=>def(k,{img:'itens/'+(i+1)+'.png',kind:'pack',cap,quick,r:i,value:PRICE[i+1],detail:'Backpack · '+cap+' slots · '+quick+' quick slots'}))
;['Fishmarket','Harbor','Shift','Lookout','Riverside'].forEach((k,i)=>def(k,{img:'itens/'+(i+6)+'.png',kind:'vest',r:i,value:PRICE[i+6],detail:'Vest · holds armor plates'}))
for(const [k,id,r,stack,d] of [
 ['Comms',11,2,1,'Team radio'],['Pathfinder',12,3,1,'Compass · points to the objective'],['Dockhand',13,1,1,'Vehicle repair kit'],
 ['Spring',14,0,5,'Water'],['Wrap',15,0,10,'Bandage'],['Tin',16,0,5,'Canned food'],['Station 9',17,1,5,'First aid kit'],
 ['Cocaine',18,2,10,'Sprint boost'],['Armor plate',19,1,5,'Restores vest armor'],['Syringe',20,4,3,'Adrenaline']])
 def(k,{img:'itens/'+id+'.png',kind:'use',r,stack,value:PRICE[id],detail:d})
def('Silk',{img:'itens/64.png',r:1,stack:10,value:450,detail:'Fabric · sells at the dock'})
def('Watch',{img:'itens/65.png',r:2,stack:5,value:950,detail:'Jewelry · sells at the dock'})
def('Bag',{img:'itens/66.png',r:3,w:2,h:2,value:1200,detail:'Bank valuables · sells at the dock'})
const SLOTS=[['primary','Primary','1'],['secondary','Secondary','2'],['vest','Vest',''],['pack','Backpack','']]
const accepts=(slot,d)=>slot==='primary'?d.kind==='long':slot==='secondary'?d.kind==='pistol':slot==='vest'?d.kind==='vest':slot==='pack'?d.kind==='pack':d.kind==='use'

// ---------- Modos (variantes do visor) ----------
const MODES=[
 {id:'mala',name:'01 · Mala do carro',bg:'cenas/rua.jpg',title:'Maré GT',owner:['[FOZ]','Rui'],tabs:[['Trunk',48],['Glovebox',6]],
  finish:'Abrir a mala de um carro: o contentor entra à esquerda da mochila e o equipamento fica fixo à direita.',
  seed:[[['KA-47',30,3],['VX-9',12,2],['Bag'],['Bag'],['Watch',5],['Watch',5],['Watch',5],['Watch',4],['Watch',5],['Watch',3],['Silk',10],['Silk',10],['Silk',10],['Silk',7],['Comms'],['Harbor'],['Courier'],['Cocaine',8],['Armor plate',5],['Tin',4],['Watch',5],['Silk',10],['Wrap',6]],
        [['Desert Hawk',7,1],['Cocaine',3],['Station 9',2]]]},
 {id:'saque',name:'02 · Saque de um jogador',bg:'cenas/pe.jpg',title:'Tiago',owner:['[MAR]','Tiago · down'],tabs:[['Bag',24],['Gear',12]],
  finish:'Revistar um jogador caído: a mochila dele à esquerda, a tua à direita.',
  seed:[[['GR-12',30,0],['Silk',4],['Watch',1],['Wrap',2],['Tin',1],['Fishmarket'],['Drybag'],['Spring',2]],[['AWX',5,4],['Lookout'],['Armor plate',2]]]},
 {id:'cofre',name:'03 · Cofre da base',bg:'cenas/pe.jpg',title:'Stash',owner:['','Private base'],tabs:[['Stash',72],['Rack',12]],
  finish:'Guardar na base privada: o cofre é grande e rola dentro do painel.',
  seed:[[['MK4-A',30,5],['KA-47',30,4],['R-880',6,1],['PX9-S',12,5],['Carry-On'],['Saddle'],['Riverside'],['Silk',10],['Silk',10],['Silk',10],['Watch',5],['Watch',5],['Syringe',3],['Station 9',4],['Pathfinder'],['Bag']],
        [['VX-9',12,3],['MX7',40,3],['Desert Hawk',7,4]]]},
 {id:'mochila',name:'04 · Só a mochila',bg:'cenas/pe.jpg',tabs:null,finish:'Tecla B sem nada aberto: só a mochila e o equipamento, a vista fica livre à esquerda.'}
]
const MINI=id=>'mini/'+id+'.jpg'

// ---------- Estado ----------
let uid=0,mode=0,tab=0,state,containers={}
const make=(k,n,r)=>{const d=D[k];return {uid:++uid,d:k,n:d.weapon?undefined:(n||1),ammo:d.weapon?(n??d.mag):undefined,r:r??d.r,rot:false,armor:d.kind==='vest'?70:undefined}}
const size=it=>{const d=D[it.d];return it.rot?[d.h,d.w]:[d.w,d.h]}
function freshGrid(cap,rows){return {cap,rows:rows||Math.ceil(cap/6),items:[]}}
function packOf(){const p=state.eq.pack;return p?PACKS.find(x=>x[0]===p.d):PACKS[0]}
function bagCap(){return packOf()[1]}
function quickCount(){return packOf()[2]}
function reset(){
 uid=0
 state={bag:freshGrid(36,9),eq:{primary:make('MK4-A',30,3),secondary:make('PX9-S',12,1),vest:make('Shift'),pack:make('Expedition'),q:[make('Wrap',3),make('Cocaine',2),make('Syringe',1),null]}}
 state.bag.cap=bagCap()
 for(const s of [['MX7',40,2],['Bag'],['Silk',6],['Watch',2],['Cocaine',5],['Wrap',4],['Comms'],['Spring',2],['Tin',3],['Armor plate',3],['Station 9'],['Dockhand'],['Pathfinder'],['Silk',10],['Watch',5]])
  addTo(state.bag,make(...s))
 containers={}
 for(const m of MODES)if(m.tabs)containers[m.id]=m.tabs.map(([n,cap],i)=>{const g=freshGrid(cap);for(const s of m.seed[i])addTo(g,make(...s));return g})
}

// ---------- Regras da grelha ----------
function fits(g,it,x,y,ignore){
 const [w,h]=size(it)
 if(x<0||y<0||x+w>6)return false
 for(let j=0;j<h;j++)for(let i=0;i<w;i++)if((y+j)*6+x+i>=g.cap)return false
 for(const o of g.items){
  if(o.uid===it.uid||o.uid===ignore)continue
  const [ow,oh]=size(o)
  if(x<o.x+ow&&x+w>o.x&&y<o.y+oh&&y+h>o.y)return false
 }
 return true
}
function firstFit(g,it){
 for(const rot of D[it.d].w!==D[it.d].h?[it.rot,!it.rot]:[it.rot]){
  const was=it.rot;it.rot=rot
  for(let c=0;c<g.cap;c++){const x=c%6,y=Math.floor(c/6);if(fits(g,it,x,y)){return {x,y}}}
  it.rot=was
 }
 return null
}
// Junta às pilhas iguais e depois procura espaço. Devolve o que sobrou (0 = entrou tudo).
function addTo(g,it){
 const d=D[it.d]
 if(d.stack>1)for(const o of g.items)if(o.d===it.d&&o.uid!==it.uid&&o.n<d.stack){const m=Math.min(d.stack-o.n,it.n);o.n+=m;it.n-=m;if(!it.n)return 0}
 const p=firstFit(g,it)
 if(!p)return d.stack>1?it.n:1
 it.x=p.x;it.y=p.y;g.items.push(it);return 0
}
const removeFrom=(g,it)=>{const i=g.items.indexOf(it);if(i>=0)g.items.splice(i,1)}
const value=it=>{const d=D[it.d];return Math.round(d.value*(d.weapon?1+.35*it.r:1)*(it.n||1))}
const sum=items=>items.reduce((a,it)=>a+value(it),0)
const fmt=n=>n.toLocaleString('en-US')
function current(){const m=MODES[mode];return m.tabs?containers[m.id][tab]:null}

// ---------- Desenho ----------
const inv=$('inv'),screen=$('screen')
const CELL=72,GAP=4,STEP=CELL+GAP
const px=n=>n*STEP-GAP
function itemEl(it,where){
 const d=D[it.d],e=document.createElement('div')
 e.className='it'+(it.rot?' rot':'');e.style.setProperty('--r',RARITY[it.r][1]);e.dataset.uid=it.uid
 let extra=''
 if(d.weapon)extra='<div class="n">'+it.ammo+'<i></i></div>'
 else if(d.kind==='vest')extra='<div class="bar"><b style="width:'+it.armor+'%"></b></div>'
 else if(d.kind==='pack'&&where==='slot')extra='<div class="n">'+state.bag.items.reduce((a,o)=>{const [w,h]=size(o);return a+w*h},0)+' / '+d.cap+'</div>'
 else if(it.n>1)extra='<div class="n">'+it.n+'</div>'
 e.innerHTML='<img alt="" draggable="false" src="'+d.img+'">'+extra
 if(where==='grid'){const [w,h]=size(it);Object.assign(e.style,{left:it.x*STEP+'px',top:it.y*STEP+'px',width:px(w)+'px',height:px(h)+'px'})}
 e._it=it
 return e
}
function gridEl(g,id){
 const wrap=document.createElement('div');wrap.className='grid';wrap.id=id;wrap._g=g
 wrap.style.gridTemplateRows='repeat('+g.rows+',72px)'
 for(let c=0;c<g.rows*6;c++){const e=document.createElement('div');e.className='cell'+(c>=g.cap?' locked':'');wrap.appendChild(e)}
 const cells=wrap.children
 for(const it of g.items){const [w,h]=size(it);for(let j=0;j<h;j++)for(let i=0;i<w;i++)cells[(it.y+j)*6+it.x+i].classList.add('under')}
 for(const it of g.items)wrap.appendChild(itemEl(it,'grid'))
 return wrap
}
function footKey(k,label,id,dim){return '<span class="key'+(dim?' dim':'')+'"'+(id?' id="'+id+'"':'')+'><kbd>'+k+'</kbd>'+label+'</span>'}
function render(){
 const m=MODES[mode],hasC=!!m.tabs
 state.bag.cap=bagCap()
 inv.innerHTML=''
 // Contentor
 if(hasC){
  const gs=containers[m.id],p=document.createElement('section')
  p.className='panel cont';p.style.cssText='left:830px;width:480px'
  p.innerHTML='<div class="ph"><h3>'+m.title+'</h3><div class="val"><b>'+fmt(gs.reduce((a,g)=>a+sum(g.items),0))+'</b> cr</div></div>'+
   '<div class="tabs">'+m.tabs.map(([n],i)=>'<div class="tab'+(i===tab?' on':'')+'" data-tab="'+i+'">'+n+'<b>'+gs[i].items.length+'</b></div>').join('')+'</div>'+
   '<div class="body"><div class="scroll"></div></div>'+
   '<div class="pf"><span class="who">'+(m.owner[0]?'<em>'+m.owner[0]+'</em> ':'')+m.owner[1]+'</span>'+footKey('E','Take all','takeAll')+'</div>'
  p.querySelector('.scroll').appendChild(gridEl(gs[tab],'gC'))
  p.querySelectorAll('.tab').forEach(t=>t.onclick=()=>{tab=+t.dataset.tab;render()})
  inv.appendChild(p)
  p.querySelector('#takeAll').onclick=takeAll
 }
 // Mochila
 const b=document.createElement('section')
 b.className='panel bag';b.style.cssText='left:340px;width:480px'
 b.innerHTML='<div class="ph"><h3>Backpack</h3><div class="val"><b>'+fmt(sum(state.bag.items))+'</b> cr<span class="help" title="Value at the dock">?</span></div></div>'+
  '<div class="body"></div><div class="pf">'+footKey('1×','Click transfer',null,true)+'<span>'+packOf()[0]+'</span></div>'
 b.querySelector('.body').appendChild(gridEl(state.bag,'gB'))
 inv.appendChild(b)
 // Equipamento
 const e=document.createElement('section')
 e.className='panel eq';e.style.cssText='left:0;width:330px'
 e.innerHTML='<div class="ph"><h3>Equipment</h3></div><div class="body"><div class="slots">'+
  '<div class="slot" data-slot="primary"></div><div class="slot" data-slot="secondary"></div>'+
  '<div class="two"><div class="slot" data-slot="vest"></div><div class="slot" data-slot="pack"></div></div></div>'+
  '<div class="sub">Quick<span>'+quickCount()+' / 4</span></div><div class="quick">'+[0,1,2,3].map(i=>'<div class="slot'+(i>=quickCount()?' locked':'')+'" data-slot="q'+i+'"><span class="kb">'+(i+3)+'</span></div>').join('')+'</div></div>'+
  '<div class="pf">'+footKey('Esc','Close','closeInv')+'<span></span></div>'
 for(const [s,label,k] of SLOTS){
  const el=e.querySelector('[data-slot="'+s+'"]'),it=state.eq[s]
  if(it){const ie=itemEl(it,'slot');if(k)ie.insertAdjacentHTML('beforeend','<span class="k">'+k+'</span>');el.appendChild(ie)}
  else el.innerHTML='<div class="ghost">'+(k?k+' · ':'')+label+'</div>'
 }
 state.eq.q.forEach((it,i)=>{if(it)e.querySelector('[data-slot="q'+i+'"]').appendChild(itemEl(it,'slot'))})
 inv.appendChild(e)
 e.querySelector('#closeInv').onclick=()=>openInv(false)
 bindItems()
 syncPacks()
}

// ---------- Avisos e dica ----------
let noteT=0
function note(text,warn){const n=$('note');n.textContent=text;n.className='on'+(warn?' warn':'');clearTimeout(noteT);noteT=setTimeout(()=>n.className='',2200)}
let tipT=0
function showTip(el){
 clearTimeout(tipT)
 tipT=setTimeout(()=>{
  if(drag)return
  const it=el._it,d=D[it.d],t=$('tip'),[w,h]=size(it)
  t.style.setProperty('--r',RARITY[it.r][1])
  const use=d.kind?'Drag to equip':''
  t.innerHTML='<h4>'+d.name+'</h4><div class="rar">'+RARITY[it.r][0]+'</div><p>'+d.detail+'</p>'+
   '<div class="stats"><span>'+(d.weapon?'Mag <b>'+it.ammo+'</b> / '+d.mag:d.stack>1?'Stack <b>'+it.n+'</b> / '+d.stack:'Size <b>'+w+' × '+h+'</b>')+'</span><span><b>'+fmt(value(it))+'</b> cr</span></div>'+
   '<div class="hint">Click transfer'+(use?' · '+use:'')+(w!==h?' · R rotate':'')+'</div>'
  const r=rel(el.getBoundingClientRect())
  let x=r.x+r.w+10,y=r.y
  if(x+262*K>1590)x=r.x-272*K
  y=Math.min(y,900-t.offsetHeight*K-10)
  t.style.left=x+'px';t.style.top=y+'px';t.classList.add('on')
 },260)
}
function hideTip(){clearTimeout(tipT);$('tip').classList.remove('on')}

// ---------- Coordenadas do ecrã (o ecrã está escalado) ----------
let scale=1
// Inventory scale (CSS --k): the panels, the dragged item and the tooltip are drawn at this size.
const K=.82
function rel(r){const s=screen.getBoundingClientRect();return {x:(r.left-s.left)/scale,y:(r.top-s.top)/scale,w:r.width/scale,h:r.height/scale}}
function toScreen(cx,cy){const s=screen.getBoundingClientRect();return [(cx-s.left)/scale,(cy-s.top)/scale]}

// ---------- Origem, transferências e equipamento ----------
function where(it){
 for(const [s] of SLOTS)if(state.eq[s]===it)return {slot:s}
 const qi=state.eq.q.indexOf(it);if(qi>=0)return {slot:'q'+qi}
 if(state.bag.items.includes(it))return {g:state.bag}
 const c=current();if(c&&c.items.includes(it))return {g:c}
 return null
}
function take(it){const w=where(it);if(!w)return;if(w.g)removeFrom(w.g,it);else setSlot(w.slot,null)}
const getSlot=s=>s[0]==='q'?state.eq.q[+s[1]]:state.eq[s]
function setSlot(s,v){if(s[0]==='q')state.eq.q[+s[1]]=v;else state.eq[s]=v}
// Uma mochila só troca se o conteúdo couber nas linhas que continuam abertas.
function packAllowed(next,quiet){
 const p=next?PACKS.find(x=>x[0]===next.d):PACKS[0],cap=p[1]
 for(const o of state.bag.items){if(o===next)continue;const [w,h]=size(o);if((o.y+h-1)*6+o.x+w-1>=cap){if(!quiet)note('Empty the crossed rows first',true);return false}}
 for(let i=p[2];i<4;i++)if(state.eq.q[i]){if(!quiet)note('Clear quick slot '+(i+3)+' first',true);return false}
 return true
}
function moveToGrid(it,g){
 const from=where(it)
 if(from&&from.g===g)return false
 if(from&&from.slot==='pack'&&g===state.bag){note("A backpack can't hold itself",true);return false}
 if(from&&from.slot==='pack'&&!packAllowed(null))return false
 const copy=Object.assign({},it)
 const left=addTo(g,copy)
 if(left===(D[it.d].stack>1?it.n:1)){note(g===state.bag?'No space in the backpack':'No space in '+(MODES[mode].tabs?MODES[mode].tabs[tab][0].toLowerCase():'here'),true);return false}
 take(it)
 if(left){const rest=Object.assign({},it,{uid:++uid,n:left});addBack(from,rest);note('Moved part of the stack · '+left+' left',false)}
 return true
}
function addBack(from,it){if(from.g){const p=firstFit(from.g,it);if(p){it.x=p.x;it.y=p.y;from.g.items.push(it)}}else setSlot(from.slot,it)}
function quickMove(it){
 const from=where(it);if(!from)return
 let ok=false
 if(from.slot)ok=moveToGrid(it,state.bag)
 else if(from.g===state.bag){const c=current();if(!c)note('Nothing open to transfer to',true);else ok=moveToGrid(it,c)}
 else ok=moveToGrid(it,state.bag)
 if(ok)sfx()
 render()
}
function equip(it,slot){
 const d=D[it.d],from=where(it)
 if(!slot){
  if(d.kind==='use'){const free=state.eq.q.findIndex((q,i)=>!q&&i<quickCount());if(free<0){note('No free quick slot',true);return false}slot='q'+free}
  else slot=d.kind==='long'?'primary':d.kind==='pistol'?'secondary':d.kind
 }
 if(!slot||!accepts(slot,d)){note("That doesn't go there",true);return false}
 if(slot[0]==='q'&&+slot[1]>=quickCount()){note('Locked by your backpack',true);return false}
 if(from&&from.slot===slot)return false
 if(slot==='pack'&&!packAllowed(it))return false
 const old=getSlot(slot)
 take(it);it.rot=false;setSlot(slot,it)
 if(slot==='pack')state.bag.cap=bagCap()
 if(old){
  if(from&&from.slot&&accepts(from.slot,D[old.d])){setSlot(from.slot,old)}
  else{const target=from&&from.g?from.g:state.bag
   if(addTo(target,old)&&addTo(state.bag,old)){take(it);setSlot(slot,old);addBack(from,it);note('No space to swap',true);return false}}
 }
 state.bag.cap=bagCap()
 return true
}
function takeAll(){
 const c=current();if(!c)return
 let left=0;const before=c.items.length
 for(const it of [...c.items].sort((a,b)=>size(b)[0]*size(b)[1]-size(a)[0]*size(a)[1])){
  const copy=Object.assign({},it),rest=addTo(state.bag,copy)
  removeFrom(c,it)
  if(rest){left++;const back=Object.assign({},it,{n:rest});const p=firstFit(c,back);if(p){back.x=p.x;back.y=p.y}c.items.push(back)}
 }
 if(left<before)sfx()
 render()
 note(left?'Backpack full · '+left+' left behind':'Took everything',!!left)
}
function setPack(k){
 const next=k==='Pockets'?null:make(k)
 if(!packAllowed(next))return
 const old=state.eq.pack
 state.eq.pack=next;state.bag.cap=bagCap()
 if(old&&addTo(state.bag,old)){const c=current();if(!c||addTo(c,old))note('No room for the old backpack',true)}
 render()
}

// ---------- Arrasto ----------
let press=null,drag=null,hl=[]
function bindItems(){
 inv.querySelectorAll('.it').forEach(el=>{
  el.onpointerdown=e=>{
   if(e.button!==0)return
   hideTip()
   if(e.ctrlKey){e.preventDefault();quickMove(el._it);return}
   const r=el.getBoundingClientRect(),[gx,gy]=[(e.clientX-r.left)/(scale*K),(e.clientY-r.top)/(scale*K)]
   const [w,h]=size(el._it)
   press={el,it:el._it,x:e.clientX,y:e.clientY,cx:Math.min(w-1,Math.floor(gx/STEP)),cy:Math.min(h-1,Math.floor(gy/STEP)),ox:gx,oy:gy,inSlot:!!el.closest('.slot')}
   if(press.inSlot){press.cx=0;press.cy=0}
  }
  el.onpointerenter=()=>{if(!drag)showTip(el)}
  el.onpointerleave=hideTip
 })
}
function startDrag(e){
 const it=press.it,[w,h]=size(it),g=$('drag')
 drag={it,from:where(it),cx:press.cx,cy:press.cy}
 press.el.classList.add('src')
 g.hidden=false;g.innerHTML='';g.appendChild(itemEl(it,'ghost'))
 sizeGhost();moveGhost(e)
}
function sizeGhost(){const [w,h]=size(drag.it),g=$('drag');g.style.width=px(w)+'px';g.style.height=px(h)+'px';g.firstChild.className='it'+(drag.it.rot?' rot':'')}
function clearHl(){for(const c of hl)c.classList.remove('ok','bad');hl=[];inv.querySelectorAll('.panel.drop-ok').forEach(p=>p.classList.remove('drop-ok'))}
function target(e){
 const el=document.elementFromPoint(e.clientX,e.clientY)
 if(!el)return null
 const slot=el.closest('.slot');if(slot&&inv.contains(slot))return {slot:slot.dataset.slot,el:slot}
 const gw=el.closest('.grid')||(el.closest('.panel')&&el.closest('.panel').querySelector('.grid'))
 if(gw&&inv.contains(gw)){
  const r=gw.getBoundingClientRect(),[x,y]=[(e.clientX-r.left)/(scale*K),(e.clientY-r.top)/(scale*K)]
  return {g:gw._g,el:gw,x:Math.floor(x/STEP)-drag.cx,y:Math.floor(y/STEP)-drag.cy,inside:x>=0&&y>=0&&x<6*STEP&&y<gw._g.rows*STEP}
 }
 return null
}
function moveGhost(e){
 const [x,y]=toScreen(e.clientX,e.clientY),g=$('drag')
 g.style.left=(x-(drag.cx*STEP+STEP/2-2)*K)+'px';g.style.top=(y-(drag.cy*STEP+STEP/2-2)*K)+'px'
 clearHl()
 const t=target(e);drag.t=t
 if(!t)return
 if(t.slot){const ok=accepts(t.slot,D[drag.it.d])&&!(t.slot[0]==='q'&&+t.slot[1]>=quickCount());t.el.classList.add(ok?'ok':'bad');hl.push(t.el);return}
 const [w,h]=size(drag.it),ok=canDrop(t),cells=t.el.querySelectorAll('.cell')
 for(let j=0;j<h;j++)for(let i=0;i<w;i++){const xx=t.x+i,yy=t.y+j;if(xx<0||yy<0||xx>5||yy>=t.g.rows)continue;const c=cells[yy*6+xx];c.classList.add(ok?'ok':'bad');hl.push(c)}
}
function stackTarget(t){const d=D[drag.it.d];if(d.stack<2)return null;return t.g.items.find(o=>o!==drag.it&&o.d===drag.it.d&&t.x+drag.cx>=o.x&&t.x+drag.cx<o.x+size(o)[0]&&t.y+drag.cy>=o.y&&t.y+drag.cy<o.y+size(o)[1]&&o.n<d.stack)}
function canDrop(t){return !!stackTarget(t)||fits(t.g,drag.it,t.x,t.y)}
function drop(){
 const t=drag.t,it=drag.it
 let ok=false
 if(t&&t.slot)ok=equip(it,t.slot)
 else if(t){
  const st=stackTarget(t),from=where(it)
  if(st&&t.inside){const m=Math.min(D[it.d].stack-st.n,it.n);st.n+=m;it.n-=m;if(!it.n)take(it);ok=true}
  else if(!t.inside)ok=moveToGrid(it,t.g)
  else if(!fits(t.g,it,t.x,t.y))note('Not enough room there',true)
  else if(from.slot==='pack'&&t.g===state.bag)note("A backpack can't hold itself",true)
  else if(from.slot==='pack'&&!packAllowed(null)){}
  else{take(it);it.x=t.x;it.y=t.y;t.g.items.push(it);state.bag.cap=bagCap();ok=true}
 }
 if(!ok&&drag.rot0!==undefined)it.rot=drag.rot0
 if(ok&&t&&(t.slot||t.g!==(drag.from&&drag.from.g)))sfx(.8)
 render()
}
window.addEventListener('pointermove',e=>{
 if(press&&!drag&&Math.hypot(e.clientX-press.x,e.clientY-press.y)>4)startDrag(e)
 if(drag)moveGhost(e)
})
window.addEventListener('pointerup',()=>{
 if(drag){clearHl();$('drag').hidden=true;drop();drag=null}
 else if(press){const it=press.it;press=null;quickMove(it);return}   // clique simples sem arrastar: transfere
 press=null
})
function cancelDrag(){if(!drag)return;drag.it.rot=drag.rot0??drag.it.rot;clearHl();$('drag').hidden=true;drag=null;press=null;render()}
function rotate(){
 if(!drag)return
 const d=D[drag.it.d];if(d.w===d.h)return
 if(drag.rot0===undefined)drag.rot0=drag.it.rot
 drag.it.rot=!drag.it.rot;const [w,h]=size(drag.it);drag.cx=Math.min(drag.cx,w-1);drag.cy=Math.min(drag.cy,h-1)
 sizeGhost()
}

// ---------- Som de transferência (ElevenLabs, 4 tomadas) ----------
const TAKES=[1,2,3,4,5].map(n=>'som/transfer_'+n+'.wav?v=22')
let ac=null,buffers=[],takeN=4,mute=false
async function loadSfx(){
 ac=ac||new AudioContext()
 buffers=await Promise.all(TAKES.map(u=>fetch(u).then(r=>r.arrayBuffer()).then(b=>ac.decodeAudioData(b)).then(buf=>{
  return levelSfx(buf)}).catch(()=>null)))
}
// volume igualado por RMS em todas as tomadas (e na referência), limitado a 0,9 de pico
function levelSfx(buf){
 const d=buf.getChannelData(0);let e=0,pk=0;for(let i=0;i<d.length;i++){e+=d[i]*d[i];pk=Math.max(pk,Math.abs(d[i]))}
 buf.gain=Math.min(.18/Math.sqrt(e/d.length||1e-6),.9/(pk||1));return buf}
function sfx(level=1){
 if(mute)return
 if(!ac){loadSfx().then(()=>sfx(level));return}
 if(ac.state==='suspended')ac.resume()
 const b=buffers[takeN];if(!b)return
 const src=ac.createBufferSource(),g=ac.createGain()
 src.buffer=b;src.playbackRate.value=1+(Math.random()-.5)*.06
 g.gain.value=b.gain*level*($('vol')?$('vol').value/100:1)
 src.connect(g).connect(ac.destination);src.start()
}
document.querySelectorAll('#sound [data-t]').forEach(b=>b.onclick=()=>{takeN=+b.dataset.t;mute=false
 document.querySelectorAll('#sound [data-t]').forEach(x=>x.classList.toggle('on',x===b));$('mute').classList.remove('on');sfx()
 $('dl').href=TAKES[takeN]||TAKES[0]})
$('mute').onclick=()=>{mute=!mute;$('mute').classList.toggle('on',mute)}
window.addEventListener('pointerdown',()=>{if(!ac)loadSfx()},{once:true})

// ---------- Abrir e fechar ----------
let isOpen=true
function openInv(on){isOpen=on;screen.classList.toggle('closed',!on);hideTip();if(!on)cancelDrag()}
$('open').onclick=()=>openInv(true)

// ---------- Casca Estaleiro 07: visor, faixa, coleção ----------
for(const parent of ['rail','grid'])MODES.forEach((m,i)=>{
 const b=document.createElement('button');b.className='item'
 b.innerHTML='<img draggable="false" alt="" src="'+MINI(m.id)+'" onerror="this.src=\''+m.bg+'\'"><span>'+m.name.slice(5)+'<small>'+m.name.slice(0,2)+'</small></span>'+(parent==='grid'?'<p>'+m.finish+'</p>':'')
 b.onclick=()=>{collection(false);select(i)}
 $(parent).appendChild(b)
})
function select(i){
 mode=(i+MODES.length)%MODES.length;tab=0
 const m=MODES[mode]
 screen.style.backgroundImage='url('+m.bg+')'
 $('name').textContent=m.name;$('finish').textContent=m.finish
 for(const parent of ['rail','grid'])Array.from($(parent).children).forEach((b,j)=>{b.classList.toggle('on',j===mode);b.setAttribute('aria-pressed',String(j===mode))})
 cancelDrag();openInv(true);render()
 history.replaceState(null,'',location.search+'#'+m.id)
}
function syncPacks(){
 const cur=packOf()[0]
 Array.from($('packs').querySelectorAll('button')).forEach(b=>b.classList.toggle('on',b.dataset.p===cur))
}
PACKS.forEach(([k,cap])=>{const b=document.createElement('button');b.dataset.p=k;b.title=k+' · '+cap+' slots';b.textContent=cap;b.onclick=()=>setPack(k);$('packs').appendChild(b)})
const VEIL={light:[.34,6],mid:[.5,9],dense:[.68,12]}
$('veil').querySelectorAll('button').forEach(b=>b.onclick=()=>{
 const [a,bl]=VEIL[b.dataset.v];document.documentElement.style.setProperty('--a',a);document.documentElement.style.setProperty('--blur',bl+'px')
 $('veil').querySelectorAll('button').forEach(x=>x.classList.toggle('on',x===b))
})
let zoom=1
function layout(){
 const st=$('stage'),fr=$('frame'),W=st.clientWidth,H=st.clientHeight
 const fit=Math.min(W/1600,H/900)
 scale=fit*zoom
 fr.style.width=1600*scale+'px';fr.style.height=900*scale+'px'
 fr.style.left=Math.max(0,(W-1600*scale)/2)+'px';fr.style.top=Math.max(0,(H-900*scale)/2)+'px';fr.style.transform='none'
 screen.style.transform='scale('+scale+')';screen.style.transformOrigin='0 0'
 st.classList.toggle('zoomed',zoom>1)
 $('scale').textContent=Math.round(zoom*100)+'%'
}
function setZoom(z){zoom=Math.max(1,Math.min(2.5,z));layout()}
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1)
$('reset').onclick=()=>{reset();render();note('Contents reset',false)}
function full(){
 const on=document.body.classList.toggle('full')
 $('full').innerHTML=svg(on?'exit':'full');$('full').title=on?'Repor vista':'Expandir vista';$('full').setAttribute('aria-label',$('full').title);layout()
}
$('full').onclick=full
function collection(on){
 $('collection').hidden=!on;$('viewer').hidden=on;$('rail').hidden=on
 $('one').classList.toggle('on',!on);$('all').classList.toggle('on',on)
 if(!on)layout()
}
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
window.addEventListener('keydown',e=>{
 if(e.key==='Control'){return}
 if(e.ctrlKey||e.metaKey||e.altKey)return
 const k=e.key.toLowerCase()
 if(e.key==='Escape'){if(drag)return cancelDrag();if(document.body.classList.contains('full'))return full();if(!$('collection').hidden)return collection(false);return openInv(!isOpen)}
 if($('viewer').hidden)return
 if(k==='r'&&drag){e.preventDefault();rotate();return}
 if(k==='b'){openInv(!isOpen);return}
 if(k==='e'&&isOpen){takeAll();return}
 if(k==='f'){full();return}
 if((e.key==='ArrowRight'||e.key==='ArrowLeft')&&!drag){e.preventDefault();select(mode+(e.key==='ArrowRight'?1:-1))}
})
window.onresize=layout
if(location.search.includes('shot'))document.body.classList.add('shot')
reset()
layout()
select(Math.max(0,MODES.findIndex(m=>m.id===location.hash.slice(1))))
