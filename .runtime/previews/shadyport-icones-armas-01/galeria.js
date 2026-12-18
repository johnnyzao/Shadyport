const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7'
}
const svg=k=>'<svg class="i" viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))
const V=DADOS.variantes,A=DADOS.armas,R=DADOS.raridades
const pad=n=>String(n).padStart(2,'0')
// raridades do melhor para o pior, como o jogador as ordena
const ORD=R.slice().reverse()
const rid=id=>R.find(r=>r.id===id)
// cada arma tem a sua raridade selecionada; arranca em raridades variadas para o inventário
const sel=A.map((a,i)=>a.raridades[(a.raridades.length-1-i%a.raridades.length+a.raridades.length)%a.raridades.length])
const q=(v,a,s,r)=>'cartoes/'+V[v].id+'/'+A[a].id+'_'+(r||sel[a])+'_q'+s+'.png'
const t=(v,a,h,r)=>'cartoes/'+V[v].id+'/'+A[a].id+'_'+(r||sel[a])+'_t'+h+'.png'
const nome=a=>A[a].nome&&A[a].nome!=='?'?A[a].nome:'Sem nome'
const rar=a=>rid(sel[a])
let fundo='dark',vi=0,ai=0,mode='cartao',zoom=1,tx=0,ty=0,drag=null,loop=0
const stage=$('stage'),orbit=$('orbit')
function toggle(el,on){el=typeof el==='string'?$(el):el;el.classList.toggle('on',on);el.setAttribute('aria-pressed',String(on))}
function im(src,cls,alt,w,h){return '<img src="'+src+'"'+(cls?' class="'+cls+'"':'')+' alt="'+(alt||'')+'"'+(w?' width="'+w+'"':'')+(h?' height="'+h+'"':'')+'>'}
const label=a=>nome(a)+' · '+A[a].tipo+' · '+rar(a).nome

// faixa inferior: as raridades que a arma atual pode ter, da melhor para a pior
const rarsDe=a=>ORD.filter(r=>A[a].raridades.includes(r.id))
function rail(){
 $('rail').innerHTML=rarsDe(ai).map((r,k)=>'<button class="item'+(r.id===sel[ai]?' on':'')+'" data-r="'+r.id+'" title="'+r.nome+' · tecla '+(k+1)+'"><div class="thumbs">'+im(q(vi,ai,128,r.id),'',nome(ai)+' · '+r.nome)+'</div><span><b><i style="background:'+r.edge+'"></i>'+r.nome+'</b><small>'+(k+1)+'</small></span></button>').join('')+'<div class="classe"><small>'+DADOS.classes[A[ai].classe]+'</small>'+rarsDe(ai).length+' de 6 raridades</div>'
 $('rail').querySelectorAll('[data-r]').forEach(b=>b.onclick=()=>{sel[ai]=b.dataset.r;render()})
}
A.forEach((a,i)=>{
 const b=document.createElement('button');b.innerHTML='<b></b>'+(a.nome==='?'?a.id.replace(/_/g,' '):a.nome.replace('?',''))
 b.title=label(i)+' · conceito '+a.conceito
 b.onclick=()=>{ai=i;render()}
 $('chips').appendChild(b)
})
// coleção
ORD.forEach(r=>$('legend').insertAdjacentHTML('beforeend','<span><b style="background:'+r.edge+'"></b>'+r.nome+'</span>'))
V.forEach((v,i)=>{
 const s=document.createElement('section');s.className='prop';s.id='col-'+v.id
 s.innerHTML='<header><h3>'+v.nome+'</h3><p>'+v.resumo+' <strong>Aprovada pelo jogador.</strong></p><a href="downloads/cartoes-'+v.id+'.zip" download>PNG · '+v.nome+'</a></header><div class="cards"></div>'
 A.forEach((a,j)=>ORD.forEach(r=>{
  if(!a.raridades.includes(r.id)){s.querySelector('.cards').insertAdjacentHTML('beforeend','<div class="vazio"></div>');return}
  const b=document.createElement('button')
  b.innerHTML=im(q(i,j,128,r.id),'',nome(j)+' · '+r.nome).replace('<img','<img loading="lazy"')+'<span>'+nome(j)+'<small>'+r.nome+'</small></span>'
  b.onclick=()=>{vi=i;ai=j;sel[j]=r.id;mode='cartao';collection(false)}
  s.querySelector('.cards').appendChild(b)
 }))
 $('props').appendChild(s)
})

function view(){
 if(mode==='cartao')return '<div class="hero"><figure>'+im(q(vi,ai,256),'q',label(ai))+'<figcaption>Quadrado · 256 px</figcaption></figure><figure>'+im(t(vi,ai,256),'t',label(ai))+'<figcaption>Tira 2:1 · 512 × 256 px</figcaption></figure></div>'
 if(mode==='tamanhos'){
  const band=cls=>'<div class="band '+cls+'">'+[64,128,256].map(s=>'<figure>'+im(q(vi,ai,s),'','',s,s)+'<figcaption>'+s+' px</figcaption></figure>').join('')+[[128,64],[256,128]].map(([w,h])=>'<figure>'+im(t(vi,ai,h),'','',w,h)+'<figcaption>'+w+' × '+h+'</figcaption></figure>').join('')+'</div>'
  const fs=[['dark','Escuro'],['scene','Cena'],['light','Claro']]
  return '<div class="sizes">'+band(fundo)+'<div class="group" id="fundos">'+fs.map(([k,n])=>'<button data-f="'+k+'" class="'+(k===fundo?'on':'')+'">'+n+'</button>').join('')+'</div><figcaption>Tamanho real (zoom a 100%) · fundo de teste</figcaption></div>'
 }
 if(mode==='inventario'){
  // mochila: armas compridas em tira 2×1, pistolas em quadrado
  let cells=''
  const ordem=[8,6,7,4,5,3,1,2,0]
  let used=0
  ordem.forEach(j=>{
   const longa=!/usps|deagle/.test(A[j].id)
   cells+=longa?im(t(vi,j,64),'w2'+(j===ai?' sel':''),label(j)).replace('<img','<img data-a="'+j+'"'):im(q(vi,j,64),j===ai?'sel':'',label(j)).replace('<img','<img data-a="'+j+'"')
   used+=longa?2:1
  })
  for(let k=used;k<28;k++)cells+='<div></div>'
  const bar=[ai,(ai+1)%A.length,(ai+2)%A.length,(ai+3)%A.length].map((j,k)=>'<div class="'+(k===0?'on':'')+'"><b>'+(k+1)+'</b>'+im(t(vi,j,64),'',label(j))+'</div>').join('')
  return '<div class="inv"><div><h3>Mochila <span>7 × 4 · células de 64 px</span></h3><div class="cells">'+cells+'</div><h3 style="margin-top:22px">Barra rápida <span>tiras 128 × 64</span></h3><div class="bar">'+bar+'</div></div>'+
   '<div class="side-info">'+im(t(vi,ai,256),'',label(ai))+'<strong>'+nome(ai)+'</strong>'+A[ai].tipo+'<br><em style="color:'+rar(ai).edge+'">'+rar(ai).nome+'</em> · '+A[ai].contagem+' no carregador<br><br>Clica numa célula para a selecionar.</div></div>'
 }
 if(mode==='recorte'){
  const s='recortes/'+A[ai].id+'.png'
  return '<div class="cut"><div class="pair"><div class="chk">'+im(s,'',A[ai].id+' recortada')+'</div><div class="org">'+im(s,'',A[ai].id+' sobre laranja')+'</div></div><div class="pair zoom"><div class="wht" style="overflow:hidden;width:min(26vw,420px);height:200px;padding:0"><img src="'+s+'" alt="Aresta ampliada" style="width:300%;max-width:none;transform:translate(-30%,-40%)"></div><figcaption style="align-self:center;max-width:280px">Arestas ampliadas sobre branco: o contorno escuro é do desenho; não deve restar orla do fundo #18181B.</figcaption></div></div>'
 }
}
function render(){
 vi=(vi+V.length)%V.length;ai=(ai+A.length)%A.length
 const r=rar(ai)
 document.documentElement.style.setProperty('--rar',r.edge)
 $('number').textContent=V[vi].nome+' · '+r.nome
 $('name').textContent=nome(ai)
 $('desc').textContent=A[ai].tipo+' · conceito '+A[ai].conceito.replace('icon_','').replace('.jpg','')+(A[ai].nome.includes('?')?' · nome por decidir':'')+' · '+DADOS.classes[A[ai].classe]
 rail()
 document.querySelectorAll('#chips button').forEach((b,i)=>{toggle(b,i===ai);b.querySelector('b').style.background=rar(i).edge})
 ;['cartao','tamanhos','inventario','recorte'].forEach(m=>toggle('v-'+m,m===mode))
 stage.innerHTML=view()
 stage.querySelectorAll('[data-f]').forEach(el=>el.onclick=e=>{e.stopPropagation();fundo=el.dataset.f;render()})
 stage.querySelectorAll('[data-a]').forEach(el=>el.onclick=e=>{e.stopPropagation();ai=+el.dataset.a;render()})
 const dl=$('download');dl.href='downloads/cartoes-'+V[vi].id+'.zip';dl.querySelector('span').textContent='PNG · '+V[vi].nome
 history.replaceState(null,'','#'+V[vi].id+'/'+A[ai].id+'/'+sel[ai]+(mode!=='cartao'?'/'+mode:''))
 apply()
}
function apply(){stage.style.transform='translate('+tx+'px,'+ty+'px) scale('+zoom+')';$('scale').textContent=Math.round(zoom*100)+'%';orbit.classList.toggle('zoomed',zoom>1)}
function setZoom(z){zoom=Math.min(4,Math.max(.5,z));if(zoom<=1){tx=ty=0}apply()}
orbit.addEventListener('wheel',e=>{e.preventDefault();setZoom(zoom*(e.deltaY<0?1.12:1/1.12))},{passive:false})
orbit.addEventListener('pointerdown',e=>{if(zoom>1){drag={x:e.clientX-tx,y:e.clientY-ty};orbit.setPointerCapture(e.pointerId)}})
orbit.addEventListener('pointermove',e=>{if(drag){tx=e.clientX-drag.x;ty=e.clientY-drag.y;apply()}})
orbit.addEventListener('pointerup',()=>drag=null)
$('plus').onclick=()=>setZoom(zoom*1.25);$('minus').onclick=()=>setZoom(zoom/1.25);$('scale').onclick=()=>{zoom=1;tx=ty=0;apply()}
$('prev').onclick=()=>{ai--;render()};$('next').onclick=()=>{ai++;render()}
;['cartao','tamanhos','inventario','recorte'].forEach(m=>$('v-'+m).onclick=()=>{mode=m;zoom=1;tx=ty=0;render()})
function play(on){clearInterval(loop);loop=0;toggle('play',on);$('play').innerHTML=svg(on?'pause':'play');if(on)loop=setInterval(()=>{ai++;render()},1600)}
$('play').onclick=()=>play(!loop)
function full(on){document.body.classList.toggle('full',on);$('full').innerHTML=svg(on?'exit':'full');toggle('full',on)}
$('full').onclick=()=>full(!document.body.classList.contains('full'))
function collection(on){$('viewer').hidden=on;$('rail').hidden=on;$('collection').hidden=!on;toggle('one',!on);toggle('all',on);if(on){play(false);full(false);history.replaceState(null,'','#colecao')}else render()}
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
addEventListener('keydown',e=>{
 if(e.target.closest&&e.target.closest('input,textarea'))return
 if(e.key==='ArrowLeft'){ai--;render()}else if(e.key==='ArrowRight'){ai++;render()}
 else if(/^[1-6]$/.test(e.key)){const r=rarsDe(ai)[+e.key-1];if(r){sel[ai]=r.id;render()}}
 else if(e.key==='f'||e.key==='F')full(!document.body.classList.contains('full'))
 else if(e.key==='Escape')full(false)
 else if(e.key===' '){e.preventDefault();play(!loop)}
})
function fromHash(){
 const h=decodeURIComponent(location.hash.slice(1)).split('/')
 if(h[0]==='colecao'){collection(true);return}
 const v=V.findIndex(x=>x.id===h[0]);if(v>=0)vi=v
 const a=A.findIndex(x=>x.id===h[1]);if(a>=0)ai=a
 let k=2;if(a>=0&&A[a].raridades.includes(h[2])){sel[a]=h[2];k=3}
 if(['cartao','tamanhos','inventario','recorte'].includes(h[k]))mode=h[k]
 collection(false)
}
addEventListener('hashchange',()=>{if(!location.hash.startsWith('#'+V[vi].id+'/'+A[ai].id+'/'+sel[ai]))fromHash()})
fromHash()
