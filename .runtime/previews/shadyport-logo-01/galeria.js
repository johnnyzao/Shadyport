const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6'
}
const icon=k=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',icon(el.dataset.icon)))
const items=[
 ['direto','Direto','As letras do menu atual, apertadas à mão. Sem truques.'],
 ['olhar','Olhar','O O de PORT é a cara do ladrão, a espreitar de lado.'],
 ['penso','Penso','O Y, a letra do meio, partiu-se. O penso do Lookout segura-o.'],
 ['cais','Cais','Letras de estêncil próprias, pintadas na chapa de um contentor.'],
 ['lacre','Lacre','As letras crescem até à fratura. O nome já nasce partido ao meio.'],
 ['atual','FUGA','Título atual, só para comparação. Não conta como proposta.']]
const views=[['h','Horizontal'],['s','Empilhado'],['m','Uma cor'],['p','Pequeno'],['menu','Menu'],['abertura','Abertura']]
const hints={h:'Versão principal.',s:'Para capas, avatares e ecrãs estreitos.',m:'Uma só tinta, sem apoio da cor.',p:'Tamanhos reais, em píxeis do ecrã.',menu:'Montagem sobre o fundo do menu. Não é captura do jogo.',abertura:'Simulação da abertura no browser. Não é captura do jogo.'}
const cores={
 noite:{f:'#0C1726',ink:'#fff',eye:'#FFC81A',tape:'#FFC81A',plate:'#FFC81A',stencil:'#0C1726',crack:'#FF6B3D'},
 sal:{f:'#fff',ink:'#0C1726',eye:'#0C1726',tape:'#E8A800',plate:'#0C1726',stencil:'#fff',crack:'#FF6B3D'},
 sol:{f:'#FFC81A',ink:'#0C1726',eye:'#0C1726',tape:'#fff',plate:'#0C1726',stencil:'#FFC81A',crack:'#D9431A'}}
let index=0,view='h',fundo='noite',zoom=1,tx=0,ty=0,drag=null,simbolo=false,fuga=false,t=0,vel=1,run=false,last=0,uid=0
const DUR=5
/* desenha uma marca dentro de uma caixa; ax: 0 esquerda, .5 centro, 1 direita */
function marca(a,x,y,w,h,c,{ax=.5,ay=.5,mono,max=h}={}){
 const s=Math.min(w/a.w,max/a.h),X=x+(w-a.w*s)*ax,Y=y+(h-a.h*s)*ay
 const p=(r,d,f)=>'<path fill="'+f+'" fill-rule="'+(r==='stencil'?'nonzero':'evenodd')+'" d="'+d+'"/>'
 let b='',defs=''
 const st=mono&&a.p.find(q=>q[0]==='stencil')
 if(st){const id='k'+(++uid);defs='<mask id="'+id+'" maskUnits="userSpaceOnUse" x="0" y="0" width="'+a.w+'" height="'+a.h+'"><rect width="'+a.w+'" height="'+a.h+'" fill="#fff"/>'+p('stencil',st[1],'#000')+'</mask>'
  b=defs+'<g mask="url(#'+id+')">'+p('plate',a.p.find(q=>q[0]==='plate')[1],c.ink)+'</g>'
 }else b=a.p.map(q=>p(q[0],q[1],mono?c.ink:c[q[0]])).join('')
 return '<g transform="translate('+X+','+Y+') scale('+s+')">'+b+'</g>'
}
const cara=(x,y,d)=>'<image href="lookout.png" x="'+x+'" y="'+y+'" width="'+d+'" height="'+d+'"/>'
const texto=(x,y,s,v,f,o=1,fam='Barlow',extra='')=>'<text x="'+x+'" y="'+y+'" font-size="'+s+'" fill="'+f+'" opacity="'+o+'" font-family="'+fam+'" '+extra+'>'+v+'</text>'
const id=()=>fuga?'atual':items[index][0]
function conjunto(m,x,y,w,h,c,op={}){ /* Lookout + nome */
 const a=m.h,d=h,g=h*.2,s=Math.min((w-d-g)/a.w,h*.72/a.h),W=d+g+a.w*s,X=x+(w-W)/2
 return cara(X,y,d)+marca(a,X+d+g,y,a.w*s,h,c,op)
}
function menu(m,nome=1){
 const L=76,c=cores.noite,rows=[['MAPA',214,64,23,12],['VESTUÁRIO',289,40,18,7],['ZONA DE TESTES',335,40,18,7],['DEFINIÇÕES',381,40,18,7],['SAIR',431,40,15,7]]
 let o='<defs><linearGradient id="veu"><stop stop-color="#0C1726" stop-opacity=".86"/><stop offset=".62" stop-color="#0C1726" stop-opacity="0"/></linearGradient></defs><image href="baia.jpg" width="1280" height="720" preserveAspectRatio="xMidYMid slice"/><rect width="1280" height="720" fill="url(#veu)"/>'
 const chapa=id()==='cais'
 o+=marca(m.h,L,chapa?84:100,fuga||id()==='atual'?180:430,chapa?84:60,c,{ax:0,ay:.5})
 o+='<rect x="76" y="218" width="1.2" height="249" fill="#fff" opacity=".22"/><rect x="75" y="222" width="3" height="48" rx="1.5" fill="#4AD8E8"/><path d="M98 240l4.5 4.5-4.5 4.5-4.5-4.5z" fill="#4AD8E8"/>'
 rows.forEach((r,i)=>o+=texto(i?96:110,r[1]+r[4]+r[3],r[3],r[0],i?'#fff':'#4AD8E8',i?.7:1,'Bric','font-weight="700"'))
 return o+texto(76,680,11,'↑ ↓  NAVEGAR      ENTER  CONFIRMAR','#A8BDD0',.8,'Barlow','font-weight="600" xml:space="preserve"')
}
const sm=(a,b,v)=>{v=Math.max(0,Math.min(1,(v-a)/(b-a)));return v*v*(3-2*v)}
function abertura(m){
 const c=cores.noite,k=id(),racha=sm(.55,1.5,t),fora=1-sm(1.15,1.65,t),orb=sm(1.2,1.9,t),agua=sm(1.6,3.7,t),wipe=sm(4,4.75,t)
 const W=1280*(1-wipe)
 let o=wipe>0?menu(m):''
 if(W<1)return o
 o+='<defs><clipPath id="cort"><rect width="'+W+'" height="720"/></clipPath><clipPath id="bola"><circle cx="640" cy="350" r="101"/></clipPath></defs><g clip-path="url(#cort)">'+(agua>0?'<image href="baia.jpg" width="1280" height="720" preserveAspectRatio="xMidYMid slice"/>':'')+'<rect width="1280" height="720" fill="#060D18" opacity="'+(1-.5*agua)+'"/>'
 if(fora>0){
  const dx=racha*330,solto=k==='cais'||k==='lacre',ent=sm(0,.4,t)
  const lado=(esq)=>{
   const s=esq?-1:1,a=esq?m.l:m.r,n=k==='atual'
   const w=n?150:300,h=solto?(k==='cais'?176:190):n?150:150
   let g=''
   if(!solto){const X=q=>640+s*q,q=n?[0,96,146,96,0]:[0,330,382,330,0];g='<path d="M'+X(q[0])+' 268H'+X(q[1])+'L'+X(q[2])+' 350L'+X(q[3])+' 432H'+X(q[4])+'Z" fill="#0C1726" stroke="#4AD8E8" stroke-width="2.5"/>'+(racha>0||ent>.9?'<path d="M640 268V432" stroke="#FF6B3D" stroke-width="3"/>':'')}
   const tw=n?62:290,th=n?60:76
   if(solto){const r=k==='cais'?372:350,gap=k==='cais'?1.5:12;g+=marca(a,esq?640-gap-r:640+gap,255,r,190,c,{ax:esq?1:0})}
   else g+=marca(a,esq?640-(n?20:18)-tw:640+(n?20:18),350-th/2,tw,th,c,{ax:esq?1:0})
   return '<g opacity="'+ent*fora+'" transform="translate('+s*dx+',0)">'+g+'</g>'
  }
  o+=lado(true)+lado(false)
 if(racha<.5){const f=sm(.4,.6,t)*(1-sm(.8,1.1,t));o+='<rect x="638" y="235" width="4" height="230" rx="2" fill="#4AD8E8" opacity="'+f+'"/>'}
 }
 if(orb>0){
  const y=451-202*agua;let on='M539 '+y;for(let x=539;x<=741;x+=6)on+='L'+x+' '+(y+Math.sin(x*.05+t*5)*5)
  o+='<g opacity="'+orb+'"><circle cx="640" cy="350" r="101" fill="#0C1726" opacity=".6"/><path clip-path="url(#bola)" d="'+on+'V460H539Z" fill="#2aa9c4" opacity=".75"/><circle cx="640" cy="350" r="101" fill="none" stroke="#4AD8E8" stroke-width="2.5"/>'+cara(602,312,76)+texto(640,484,12,String(Math.round(agua*100)).padStart(2,'0')+'%','#fff',.9,'Barlow','text-anchor="middle" font-weight="600"')+'</g>'
 }
 if(wipe>0)o+='<rect x="'+(W-2.5)+'" width="2.5" height="720" fill="#4AD8E8"/>'
 return o+'</g>'
}
function pequeno(m){
 const r=$('stage').parentNode.getBoundingClientRect(),e=1/Math.min(r.width/1280,r.height/720)
 let o='';const f=['noite','sal','sol'],P=350*e,G=16*e,X0=640-(3*P+2*G)/2,k=id()==='cais'?.8:.5
 const alt=[48,32,24,16],H=(120+84)*e,Y0=380-H/2
 f.forEach((n,i)=>{const c=cores[n],X=X0+i*(P+G)
  o+='<rect x="'+X+'" y="'+Y0+'" width="'+P+'" height="'+H+'" rx="'+10*e+'" fill="'+c.f+'" stroke="#7d8b9a" stroke-opacity=".35"/>'
  let y=Y0+18*e;for(const px of alt){const h=px*e
   o+=cara(X+18*e,y,h)+marca(m.h,X+18*e+h*1.2,y,P-64*e-h*1.2,h,c,{ax:0,max:h*k})
   o+=texto(X+P-14*e,y+h/2+4*e,11*e,px,c.ink,.6,'Consolas','text-anchor="end"');y+=h+16*e}
 })
 return o
}
function draw(){
 const k=id(),m=MARCAS[k],cena=view==='menu'||view==='abertura',c=cores[cena?'noite':fundo],st=$('stage');uid=0
 let o
 if(view==='menu')o=menu(m);else if(view==='abertura')o=abertura(m);else if(view==='p')o=pequeno(m)
 else{
  const mono=view==='m',f=view==='s'?'s':'h'
  if(simbolo)o=f==='h'?conjunto(m,130,275,1020,170,c,{mono}):cara(540,130,200)+marca(m.s,390,355,500,235,c,{mono})
  else o=marca(m[f],f==='h'?170:340,f==='h'?230:165,f==='h'?940:600,f==='h'?260:390,c,{mono})
 }
 st.innerHTML=(cena?'<defs><clipPath id="q"><rect width="1280" height="720" rx="10"/></clipPath></defs><g clip-path="url(#q)">'+o+'</g>':o)
 st.setAttribute('aria-label','Logótipo '+(k==='atual'?'FUGA':'Shadyport, proposta '+items[index][1]))
 const v=$('viewer');v.className=(cena||fundo==='noite'?'noite escura ':'')+(cena?'cena':'');v.style.setProperty('--fundo',cena?'#0a1220':cores[fundo].f)
 $('tempo').hidden=view!=='abertura';$('linha').value=t;$('seg').textContent=t.toFixed(2).replace('.',',')+' s'
 $('opcoes').querySelectorAll('.cor').forEach(b=>{on(b,b.dataset.fundo===fundo)});$('fundos').hidden=cena||view==='p';$('simbolo').hidden=cena||view==='p';$('comparar').hidden=items[index][0]==='atual'
 on($('simbolo'),simbolo);on($('comparar'),fuga);layout()
}
function on(el,v){el.classList.toggle('on',v);el.setAttribute('aria-pressed',String(v))}
function layout(){
 const cena=view==='menu'||view==='abertura',o=$('orbit');o.style.inset=cena?'12px 90px '+(view==='abertura'?'calc(clamp(14px,3.3vh,39px) + 104px)':'calc(clamp(14px,3.3vh,39px) + 54px)')+' 90px':'0'
 if(zoom<=1)tx=ty=0
 o.classList.toggle('mover',zoom>1);$('stage').style.transform='translate('+tx+'px,'+ty+'px) scale('+zoom+')'
 $('scale').textContent=Math.round(zoom*100)+'%'
}
function setZoom(z){zoom=Math.max(.5,Math.min(4,z));layout()}
function setView(v){stop();view=v;fuga=false;setZoom(1);Array.from($('views').children).forEach((b,i)=>on(b,views[i][0]===v));$('hint').lastElementChild.textContent=hints[v];if(v==='abertura'){t=0;play()}link();draw();if(v==='p')draw()}
function link(){const k=items[index][0],a=$('download');a.hidden=k==='atual';if(k!=='atual'){const f=view==='s'?'empilhado':'horizontal',c=view==='m'?'uma-cor':fundo==='noite'||view==='menu'||view==='abertura'?'claro':'escuro';a.href='svg/'+k+'-'+f+'-'+c+'.svg';a.title='Descarregar '+items[index][1]+' · '+f+' · '+c.replace('-',' ')}}
function select(i){
 index=(i+items.length)%items.length;fuga=false
 const ref=items[index][0]==='atual'
 $('number').textContent=ref?'Referência':'Proposta 0'+(index+1)+' / 05';$('name').textContent=items[index][1];$('finish').textContent=items[index][2]
 for(const p of ['rail','grid'])Array.from($(p).children).forEach((b,j)=>on(b,j===index))
 history.replaceState(null,'','#'+items[index][0]);link();draw()
}
function collection(v){stop();$('collection').hidden=!v;$('viewer').hidden=v;$('rail').hidden=v;on($('one'),!v);on($('all'),v);if(!v)draw()}
function tick(n){if(!run)return;t=Math.min(DUR,t+(n-last)/1000*vel);last=n;if(t>=DUR)stop();draw();if(run)requestAnimationFrame(tick)}
function play(){if(run)return stop();if(t>=DUR)t=0;run=true;last=performance.now();botao();requestAnimationFrame(tick)}
function stop(){run=false;botao()}
function botao(){$('play').innerHTML=icon(run?'pause':'play');$('play').title=run?'Pausar (Espaço)':'Reproduzir (Espaço)';$('play').setAttribute('aria-label',run?'Pausar':'Reproduzir')}
items.forEach((v,i)=>{
 const a=MARCAS[v[0]].s,pic='<div class="thumb"><svg viewBox="0 0 '+a.w+' '+a.h+'">'+marca(a,0,0,a.w,a.h,cores.noite)+'</svg></div>',n=v[0]==='atual'?'Atual':'0'+(i+1)
 for(const p of ['rail','grid']){const b=document.createElement('button');b.className='item'+(v[0]==='atual'?' ref':'');b.innerHTML=pic+'<span>'+v[1]+'<small>'+n+'</small></span>'+(p==='grid'?'<p>'+v[2]+'</p>':'');b.onclick=()=>{if(p==='grid')collection(false);select(i);if(view==='abertura'){t=0;if(!run)play()}};$(p).appendChild(b)}
})
views.forEach(v=>{const b=document.createElement('button');b.textContent=v[1];b.onclick=()=>setView(v[0]);$('views').appendChild(b)})
$('fundos').onclick=e=>{const f=e.target.closest('[data-fundo]');if(f){fundo=f.dataset.fundo;link();draw()}}
$('simbolo').onclick=()=>{simbolo=!simbolo;draw()};$('comparar').onclick=()=>{fuga=!fuga;draw()}
const passo=d=>{select(index+d);if(view==='abertura'){t=0;if(!run)play()}}
$('prev').onclick=()=>passo(-1);$('next').onclick=()=>passo(1)
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1)
$('play').onclick=play;$('rep').onclick=()=>{t=0;if(!run)play()};$('linha').oninput=e=>{stop();t=+e.target.value;draw()}
$('vel').onclick=()=>{vel=vel===1?.5:vel===.5?.25:1;$('vel').textContent=String(vel).replace('.',',')+'×'}
$('full').onclick=()=>{const v=document.body.classList.toggle('full');$('full').innerHTML=icon(v?'exit':'full');$('full').title=v?'Repor vista':'Expandir vista';$('full').setAttribute('aria-label',$('full').title);draw()}
const orbit=$('orbit')
orbit.onwheel=e=>{e.preventDefault();setZoom(zoom-Math.sign(e.deltaY)*.25)};orbit.ondblclick=()=>setZoom(zoom===1?2:1)
orbit.onpointerdown=e=>{if(e.button===0&&zoom>1){orbit.setPointerCapture(e.pointerId);drag={x:e.clientX-tx,y:e.clientY-ty}}}
orbit.onpointermove=e=>{if(drag){tx=e.clientX-drag.x;ty=e.clientY-drag.y;layout()}};orbit.onlostpointercapture=()=>drag=null
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey)return
 if(e.key==='Escape'){if(document.body.classList.contains('full'))$('full').click();else if(!$('collection').hidden)collection(false);return}
 if($('viewer').hidden||e.target.matches('input'))return
 const k=e.key.toLowerCase()
 if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();passo(e.key==='ArrowRight'?1:-1)}
 else if(+k>=1&&+k<=6)setView(views[k-1][0])
 else if(k==='l')$('simbolo').click();else if(k==='c')$('comparar').click()
 else if(k==='r'&&view==='abertura')$('rep').click()
 else if(k==='+'||k==='-')setZoom(zoom+(k==='+'?.25:-.25))
 else if(e.code==='Space'&&view==='abertura'&&!e.target.closest('button,a')){e.preventDefault();play()}
}
window.onresize=draw;document.onvisibilitychange=()=>{if(document.hidden)stop()}
index=Math.max(0,items.findIndex(i=>i[0]===location.hash.slice(1)))
window.onhashchange=()=>{const i=items.findIndex(i=>i[0]===location.hash.slice(1));if(i>=0&&i!==index)select(i)}
select(index);setView('h')
