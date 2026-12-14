const $=id=>document.getElementById(id)
const shapes={
 inspect:'M4 10a6 6 0 1 1 12 0 6 6 0 1 1-12 0ZM15 15l6 6',map:'M3 5l6-2 6 2 6-2v16l-6 2-6-2-6 2ZM9 3v16m6-14v16',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',

 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',


}
function svg(key){return '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[key]+'"/></svg>'}
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))
const items=[
 ['bruma','Bruma','O traço original em Branco Sal, com os sinais de orientação em ciano.'],
 ['recorte-1','Recorte 1','Versão inclinada. As aberturas recortam a silhueta numa só cor.'],
 ['recorte','Recorte 2','Versão direita. As cinco silhuetas assentam no eixo central.'],
 ['barro','Barro','O volume das miniaturas em Sal e Cobalto, com reflexos de ciano.']
]
const subjects=[
 ['mala','Mala',37,55],['mare-gt','Maré GT',70,72],['ferry','Ferry',64,18],
 ['farol','Farol',20,23],['bussola','Bússola',87,29]
]
const number=i=>String(i+1).padStart(2,'0'),views=['cobalto','sal','carta']
let index=0,focus=2,view=views[0],size=0,mapSize=24
const sizes=[16,24,32]
function path(i,j,light=false){
 const variant=light && items[i][0]!=='barro'?'-tinta':''
 return 'svg/'+items[i][0]+variant+'/'+subjects[j][0]+'.svg'
}
function glyph(i,j,light=false){
 return '<img class="glyph" draggable="false" alt="" src="'+path(i,j,light)+'">'
}
function toggle(el,on){
 if(typeof el==='string')el=$(el)
 el.classList.toggle('on',on);el.setAttribute('aria-pressed',String(on))
}
function button(parent,cls,html,cb){
 const b=document.createElement('button');b.className=cls;b.innerHTML=html;b.onclick=cb
 $(parent).appendChild(b);return b
}
$('grid').innerHTML='<div class="line labels"><span></span>'+subjects.map(s=>'<div>'+s[1]+'</div>').join('')+'</div>'
items.forEach((v,i)=>{
 const cb=()=>{collection(false);select(i)}
 const label='<span>'+v[1]+'<small>'+number(i)+'</small></span>'
 button('rail','item',glyph(i,focus)+label,cb)
 button('grid','line','<span><small>'+number(i)+'</small>'+v[1]+'</span>'+subjects.map((s,j)=>glyph(i,j)).join(''),cb)
})
const picks=subjects.map(([id,label,x,y],j)=>{
 const b=button('orbit','pick','<span class="art"></span><span class="caption">'+label+'</span>',()=>{
  focus=j;draw()
 })
 b.style.cssText='--x:'+x+'%;--y:'+y+'%'
 b.title='Ver '+label+' à escala'
 return b
})
const sample=document.createElement('span');sample.className='viewer-name';$('sizes').appendChild(sample)
const units=sizes.map(n=>{
 const b=button('sizes','unit','',()=>{
  if(view==='carta')mapSize=n
  else size=size===n?0:n
  draw()
 })
 b.style.setProperty('--unit',n+'px')
 return b
})
button('sizes','reset','Repor',()=>{size=0;draw()})
// Chrome abre algumas imagens em vez de as guardar quando a galeria corre em file://.
const offline=location.protocol==='file:'
const blobs=new Map()
function downloadPath(src){
 const master=window.svgLocais?.[src]
 if(!master)return src
 if(!blobs.has(src))blobs.set(src,URL.createObjectURL(new Blob([master],{type:'image/svg+xml;charset=utf-8'})))
 return blobs.get(src)
}
function draw(){
 const map=view==='carta',light=view==='sal',unit=map?mapSize:size
 $('viewer').className=view+(unit?' sized':'')
 $('viewer').style.setProperty('--size',(unit||24)+'px')
 $('name').textContent=items[index][1]
 $('number').textContent='Sal & Cobalto · '+number(index)+' / 04'+(map?' · Simulação na carta':'')
 $('finish').textContent=items[index][2]
 for(const mode of views)toggle(mode,view===mode)
 picks.forEach((b,j)=>{
  toggle(b,j===focus);b.firstChild.innerHTML=glyph(index,j,light)
 })
 for(const [i,b] of Array.from($('rail').children).entries()){
  toggle(b,i===index);toggle($('grid').children[i+1],i===index)
  if(b.dataset.focus!==String(focus)){
   b.firstElementChild.outerHTML=glyph(i,focus);b.dataset.focus=String(focus)
  }
 }
 sample.textContent=subjects[focus][1]
 units.forEach((b,i)=>{
  const n=sizes[i]
  b.innerHTML=glyph(index,focus,light)+'<span>'+n+' px</span>'
  b.title=(!map&&n===unit)?'Repor ampliação':'Ver os cinco ícones a '+n+' px'
  b.setAttribute('aria-label',b.title);toggle(b,n===unit)
 })
 const a=$('asset'),src=path(index,focus,light)
 a.href=downloadPath(src)
 a.download='FUGA-'+src.slice(4).replace('/','-')
 a.querySelector('span').textContent=subjects[focus][1]+' · SVG'
 a.title='Descarregar '+subjects[focus][1]+' em SVG'
 a.setAttribute('aria-label',a.title)
}
function select(i){
 index=(i+items.length)%items.length
 draw()
 const rail=$('rail'),chosen=rail.children[index]
 if(rail.scrollWidth>rail.clientWidth)rail.scrollLeft+=chosen.getBoundingClientRect().left+(chosen.offsetWidth-rail.clientWidth)/2
 const hash='#'+items[index][0]
 if(location.hash!==hash)history.replaceState(null,'',hash)
}
function collection(on){
 $('collection').hidden=!on;$('viewer').hidden=on;$('rail').hidden=on
 toggle('one',!on);toggle('all',on)
}
function full(){
 const on=document.body.classList.toggle('full')
 $('full').innerHTML=svg(on?'exit':'full');$('full').title=on?'Repor vista':'Expandir vista';$('full').setAttribute('aria-label',$('full').title)
}
for(const v of views)$(v).onclick=()=>{view=v;draw()}
$('prev').onclick=()=>select(index-1);$('next').onclick=()=>select(index+1)
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('full').onclick=full
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey)return
 if(e.key==='Escape'){
  if(document.body.classList.contains('full'))full()
  else if(!$('collection').hidden)collection(false)
  else {size=0;view=views[0];draw()}
  return
 }
 if($('viewer').hidden)return
 if(e.key==='ArrowRight'||e.key==='ArrowLeft'){
  e.preventDefault();const d=e.key==='ArrowRight'?1:-1
  if(e.shiftKey){focus=(focus+d+subjects.length)%subjects.length;draw()}else select(index+d)
 }
}
function fromURL(){
 const id=location.hash==='#recorte-2'?'recorte':location.hash.slice(1)
 collection(false)
 select(Math.max(0,items.findIndex(i=>i[0]===id)))
}
window.onhashchange=fromURL
fromURL()

if(offline){
 const local=document.createElement('script')
 local.src='svg-locais.js'
 local.onload=draw
 document.head.appendChild(local)
}
