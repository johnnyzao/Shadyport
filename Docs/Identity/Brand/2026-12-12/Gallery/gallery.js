const $=id=>document.getElementById(id)
const shapes={
 box:'M18 10a7 7 0 1 1-14 0 7 7 0 0 1 14 0Zm-2 5 5 6',
 moon:'M20 14A9 9 0 0 1 10 3a9 9 0 1 0 10 11Z',sun:'M12 7a5 5 0 1 1 0 10 5 5 0 0 1 0-10M12 1v2m0 18v2M1 12h2m18 0h2M4 4l1.5 1.5m13 13L20 20M4 20l1.5-1.5m13-13L20 4',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'
}
function svg(key){return '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[key]+'"/></svg>'}
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))
const items=[
 ['Hot Case','A mala amarela do banco com o S de STASHOUT gravado na frente.'],
 ['Lookout','Um olhar de soslaio para ver se a polícia já dobrou a esquina.'],
 ['Switchback','O S transforma-se numa curva apertada a caminho da saída.'],
 ['Hot Pursuit','A sirene marca o instante em que o assalto se torna perseguição.'],
 ['Bandit','Um guaxinim de gorro amarelo dá cara ao ladrão da Baía.'],
 ['Deadline','Dois traços para os dois segundos que tens de aguentar no ferry.'],
 ['Vault','A porta do cofre guarda o saque mais valioso da cidade.'],
 ['Getaway','O carro de fuga inclina-se na última curva antes do cais.'],
 ['Grab','O instante em que a mala muda de mãos.'],
 ['Undertow','O S desenhado pelas ondas da Baía ao pôr do sol.']
].map(([name,desc])=>({name,desc,id:name.toLowerCase().replaceAll(' ','-')}))
const pad=n=>String(n).padStart(2,'0'),path=i=>'icons/'+items[i].id+'.png'
let index=0,zoom=1,tx=0,ty=0,drag=null,loop=0
const hero=$('hero'),orbit=$('orbit')
function toggle(el,on){$(el).classList.toggle('on',on);$(el).setAttribute('aria-pressed',String(on))}
for(const parent of ['rail','grid'])items.forEach((v,i)=>{
 const b=document.createElement('button');b.className='item'
 const img='<img draggable="false" alt="" src="'+path(i)+'">'
 b.innerHTML=(parent==='grid'?'<div class="art">'+img+'</div>':img)+'<span>'+v.name+'<small>'+pad(i+1)+'</small></span>'
 b.onclick=()=>{collection(false);select(i);if(parent==='grid')orbit.focus({preventScroll:true})}
 $(parent).appendChild(b)
})
function select(i,auto=false){
 if(!auto)stop()
 index=(i+items.length)%items.length
 const v=items[index]
 $('name').textContent=v.name;$('number').textContent='Ícone '+pad(index+1)+' / 10'
 $('finish').textContent=v.desc
 const a=$('download');a.href=path(index);a.download='STASHOUT-'+v.id+'.png';a.title='Descarregar '+v.name+' em PNG';a.setAttribute('aria-label',a.title)
 hero.alt=v.name+' · '+v.desc;hero.src=path(index)
 document.querySelectorAll('.samples img').forEach(el=>el.src=path(index))
 for(const parent of ['rail','grid'])Array.from($(parent).children).forEach((b,j)=>{b.classList.toggle('on',parent==='rail'&&j===index);if(parent==='rail')b.setAttribute('aria-pressed',String(j===index))})
 const rail=$('rail'), chosen=rail.children[index]
 rail.scrollLeft=chosen.offsetLeft-(rail.clientWidth-chosen.offsetWidth)/2
 setZoom(1)
 if(!matchMedia('(prefers-reduced-motion: reduce)').matches)hero.animate([{opacity:.55,translate:'0 5px'},{opacity:1,translate:'0 0'}],{duration:190,easing:'ease-out'})
 history.replaceState(null,'','#'+v.id)
}
function collection(on){
 stop()
 $('collection').hidden=!on;$('viewer').hidden=on;$('rail').hidden=on;$('download').hidden=on
 toggle('one',!on);toggle('all',on)
 if(on)history.replaceState(null,'','#collection')
 else layout()
}
function styleView(key){
 $('viewer').dataset.mask=key
 for(const k of ['soft','square','circle'])toggle(k,key===k)
}
function stop(){
 clearInterval(loop);loop=0;toggle('play',false)
 $('play').innerHTML=svg('play');$('play').title='Percorrer ícones';$('play').setAttribute('aria-label',$('play').title)
}
function autoplay(){
 if(loop)return stop()
 toggle('play',true);$('play').innerHTML=svg('pause');$('play').title='Pausar';$('play').setAttribute('aria-label','Pausar')
 loop=setInterval(()=>select(index+1,true),2300)
}
function layout(){
 if($('viewer').hidden)return
 const w=orbit.clientWidth,h=orbit.clientHeight,compact=w<=790
 const top=compact?Math.max(document.querySelector('.info').offsetTop+document.querySelector('.info').offsetHeight,document.querySelector('.status').offsetTop+document.querySelector('.status').offsetHeight)+12:18
 const bottom=$('viewer').querySelector('.tools').offsetTop-14
 const size=Math.max(70,Math.min(w*(compact?(w<=620?.76:.68):.427),bottom-top,900))
 const maxX=Math.max(0,(size*zoom-size)/2),maxY=maxX
 tx=Math.max(-maxX,Math.min(tx,maxX));ty=Math.max(-maxY,Math.min(ty,maxY))
 hero.style.width=size+'px';hero.style.height=size+'px';hero.style.left='50%';hero.style.top=((top+bottom)/2)+'px'
 hero.style.transform='translate(-50%,-50%) translate('+tx+'px,'+ty+'px) scale('+zoom+')'
 document.querySelectorAll('.side').forEach(el=>el.style.top=(top+bottom)/2+'px')
}
function setZoom(z){
 zoom=Math.max(.5,Math.min(3,z))
 if(zoom<=1){tx=ty=0}
 $('scale').textContent=Math.round(zoom*100)+'%'
 orbit.classList.toggle('zoom',zoom>1);$('viewer').classList.toggle('large',zoom>1)
 layout()
}
orbit.onpointerdown=e=>{
 if(e.button!==0)return
 stop();orbit.setPointerCapture(e.pointerId)
 drag={x:e.clientX,y:e.clientY,tx,ty,id:e.pointerId}
}
orbit.onpointermove=e=>{
 if(!drag||drag.id!==e.pointerId||zoom<=1)return
 tx=drag.tx+e.clientX-drag.x;ty=drag.ty+e.clientY-drag.y;layout()
}
orbit.onpointerup=e=>{
 if(!drag||drag.id!==e.pointerId||zoom>1)return
 let d=e.clientX-drag.x;if(Math.abs(d)>45&&Math.abs(d)>Math.abs(e.clientY-drag.y))select(index-Math.sign(d))
}
orbit.onlostpointercapture=()=>drag=null
orbit.ondblclick=()=>setZoom(zoom===1?1.75:1)
orbit.onwheel=e=>{e.preventDefault();setZoom(zoom-Math.sign(e.deltaY)*.25)}
function full(){
 const on=document.body.classList.toggle('full')
 $('full').innerHTML=svg(on?'exit':'full');$('full').title=on?'Repor vista':'Expandir vista';$('full').setAttribute('aria-label',$('full').title);layout()
}
for(const k of ['soft','square','circle'])$(k).onclick=()=>styleView(k)
$('prev').onclick=()=>select(index-1);$('next').onclick=()=>select(index+1)
$('one').onclick=()=>{collection(false);select(index)};$('all').onclick=()=>collection(true)
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1)
$('play').onclick=autoplay;$('full').onclick=full
$('theme').onclick=()=>{
 const on=$('viewer').classList.toggle('dark')
 $('theme').innerHTML=svg(on?'sun':'moon')+'<span>Fundo '+(on?'claro':'escuro')+'</span>';toggle('theme',on)
}
for(const btn of document.querySelectorAll('#sizes button'))btn.onclick=()=>{
 $('grid').dataset.size=btn.dataset.size
 for(const b of document.querySelectorAll('#sizes button')){b.classList.toggle('on',b===btn);b.setAttribute('aria-pressed',String(b===btn))}
}
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||$('viewer').hidden)return
 if(e.key==='Escape'){if(document.body.classList.contains('full'))full();else if(zoom!==1)setZoom(1);else collection(true);return}
 if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();select(index+(e.key==='ArrowRight'?1:-1))}
 if(e.key==='+'||e.key==='-')setZoom(zoom+(e.key==='+'?.25:-.25))
 if(e.code==='Space'&&!e.target.closest('button,a')){e.preventDefault();autoplay()}
}
function route(){
 const i=items.findIndex(v=>v.id===location.hash.slice(1))
 collection(i<0);if(i>=0)select(i)
}
window.onresize=layout;window.onhashchange=route
document.onvisibilitychange=()=>{if(document.hidden)stop()}
styleView('soft');route();document.fonts.ready.then(layout)


if(location.protocol.startsWith('http')){
 const list=[["icons/bandit.png","UEsDBBQAAAAAAAuejF2Kn3//Tj0dAE49HQAQAAAAaWNvbnMvYmFuZGl0LnBuZw==",1916238],["icons/deadline.png","UEsDBBQAAAAAAAKejF2rr/gQCEkTAAhJEwASAAAAaWNvbnMvZGVhZGxpbmUucG5n",1263880],["icons/getaway.png","UEsDBBQAAAAAADOejF1HMkuB1hEcANYRHAARAAAAaWNvbnMvZ2V0YXdheS5wbmc=",1839574],["icons/grab.png","UEsDBBQAAAAAABWejF3YBqreD7gaAA+4GgAOAAAAaWNvbnMvZ3JhYi5wbmc=",1751055],["icons/hot-case.png","UEsDBBQAAAAAAOadjF0ZBMvtUywYAFMsGAASAAAAaWNvbnMvaG90LWNhc2UucG5n",1584211],["icons/hot-pursuit.png","UEsDBBQAAAAAAPidjF2QfBonf3gZAH94GQAVAAAAaWNvbnMvaG90LXB1cnN1aXQucG5n",1669247],["icons/lookout.png","UEsDBBQAAAAAANmdjF1+RjexYxYaAGMWGgARAAAAaWNvbnMvbG9va291dC5wbmc=",1709667],["icons/switchback.png","UEsDBBQAAAAAAO6djF36MFXUFRQVABUUFQAUAAAAaWNvbnMvc3dpdGNoYmFjay5wbmc=",1381397],["icons/undertow.png","UEsDBBQAAAAAACqejF3yZW6rjIQZAIyEGQASAAAAaWNvbnMvdW5kZXJ0b3cucG5n",1672332],["icons/vault.png","UEsDBBQAAAAAACCejF0HPQZ5g+saAIPrGgAPAAAAaWNvbnMvdmF1bHQucG5n",1764227],["prompts.txt","UEsDBBQAAAAAADiejF0eSCl44zkAAOM5AAALAAAAcHJvbXB0cy50eHQ=",14819]], end='UEsBAhQAFAAAAAAAC56MXYqff/9OPR0ATj0dABAAAAAAAAAAAAAAAAAAAAAAAGljb25zL2JhbmRpdC5wbmdQSwECFAAUAAAAAAACnoxdq6/4EAhJEwAISRMAEgAAAAAAAAAAAAAAAAB8PR0AaWNvbnMvZGVhZGxpbmUucG5nUEsBAhQAFAAAAAAAM56MXUcyS4HWERwA1hEcABEAAAAAAAAAAAAAAAAAtIYwAGljb25zL2dldGF3YXkucG5nUEsBAhQAFAAAAAAAFZ6MXdgGqt4PuBoAD7gaAA4AAAAAAAAAAAAAAAAAuZhMAGljb25zL2dyYWIucG5nUEsBAhQAFAAAAAAA5p2MXRkEy+1TLBgAUywYABIAAAAAAAAAAAAAAAAA9FBnAGljb25zL2hvdC1jYXNlLnBuZ1BLAQIUABQAAAAAAPidjF2QfBonf3gZAH94GQAVAAAAAAAAAAAAAAAAAHd9fwBpY29ucy9ob3QtcHVyc3VpdC5wbmdQSwECFAAUAAAAAADZnYxdfkY3sWMWGgBjFhoAEQAAAAAAAAAAAAAAAAAp9pgAaWNvbnMvbG9va291dC5wbmdQSwECFAAUAAAAAADunYxd+jBV1BUUFQAVFBUAFAAAAAAAAAAAAAAAAAC7DLMAaWNvbnMvc3dpdGNoYmFjay5wbmdQSwECFAAUAAAAAAAqnoxd8mVuq4yEGQCMhBkAEgAAAAAAAAAAAAAAAAACIcgAaWNvbnMvdW5kZXJ0b3cucG5nUEsBAhQAFAAAAAAAIJ6MXQc9BnmD6xoAg+saAA8AAAAAAAAAAAAAAAAAvqXhAGljb25zL3ZhdWx0LnBuZ1BLAQIUABQAAAAAADiejF0eSCl44zkAAOM5AAALAAAAAAAAAAAAAAAAAG6R/ABwcm9tcHRzLnR4dFBLBQYAAAAACwALALMCAAB6y/wAAAA='
 const bytes=src=>Uint8Array.from(atob(src),c=>c.charCodeAt(0))
 const pack=$('pack')
 let busy=false
 pack.onclick=async e=>{
   e.preventDefault()
   if(busy)return
   busy=true
   const label=pack.innerHTML;pack.textContent='A preparar…'
   try{
     const chunks=await Promise.all(list.map(async ([name,header,len])=>{
       const r=await fetch(name),data=await r.arrayBuffer()
       if(!r.ok||data.byteLength!==len)throw Error(name)
       return [bytes(header),data]
     }))
     const a=document.createElement('a')
     a.download='STASHOUT.zip'
     a.href=URL.createObjectURL(new Blob([...chunks.flat(),bytes(end)],{type:'application/zip'}))
     document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),60000)
   }catch{alert('Não foi possível reunir os ficheiros. Podes descarregar o PNG de cada ícone na Inspeção.')}
   finally{pack.innerHTML=label;busy=false}
 }
}
