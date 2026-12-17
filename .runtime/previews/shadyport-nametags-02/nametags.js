const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 aim:'M12 3v4m0 10v4M3 12h4m10 0h4M15 12a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
 repeat:'M17 2l4 4-4 4M3 11V9a3 3 0 0 1 3-3h15M7 22l-4-4 4-4M21 13v2a3 3 0 0 1-3 3H3',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'
}
const svg=k=>'<svg class="i" viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v)),lerp=(a,b,p)=>a+(b-a)*p
const ease=p=>p<.5?2*p*p:1-Math.pow(-2*p+2,2)/2,out=p=>1-Math.pow(1-p,3)
const back=p=>1+2.7*Math.pow(p-1,3)+1.7*Math.pow(p-1,2)
const fmt=v=>v.toFixed(1).replace('.',',')
const esc=s=>s.replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]))

/* ---------- criador de emblemas de clã ----------
   Mesma estrutura dos ícones Bruma: grelha de 96, traço 6,2 arredondado, linhas em Sal e um acento de cor. */
const SHAPES=[
 ['Nenhuma','',1.35,0],
 ['Círculo','<circle class="w" cx="48" cy="48" r="38"/>',1,0],
 ['Escudo','<path class="w" d="M48 8 82 19v27q0 28-34 42Q14 74 14 46V19Z"/>',.92,-3],
 ['Losango','<path class="w" d="M48 6 90 48 48 90 6 48Z"/>',.78,0],
 ['Hexágono','<path class="w" d="M48 7 84 28v40L48 89 12 68V28Z"/>',.9,0],
 ['Estandarte','<path class="w" d="M16 10h64v52L48 86 16 62Z"/>',.82,-6],
 ['Quadrado','<rect class="w" x="10" y="10" width="76" height="76" rx="16"/>',1,0]
]
const star=(cx,cy,R,r)=>{let d='';for(let i=0;i<10;i++){const a=-Math.PI/2+i*Math.PI/5,q=i%2?r:R;d+=(i?'L':'M')+(cx+q*Math.cos(a)).toFixed(1)+' '+(cy+q*Math.sin(a)).toFixed(1)}return d+'Z'}
const SYMBOLS=[
 ['Âncora','<circle class="w" cx="48" cy="29" r="5"/><path class="w" d="M48 34v38M39 42h18M30 58q3 14 18 14t18-14"/>'],
 ['Farol','<path class="w" d="M40 70l3-26h10l3 26M37 44h22M42 44V35h12v9M39 35l9-8 9 8"/>'],
 ['Gaivota','<path class="w" d="M24 52q12-14 24 0q12-14 24 0"/>'],
 ['Onda','<path class="w" d="M22 44q6.5-7 13 0t13 0 13 0 13 0M22 58q6.5-7 13 0t13 0 13 0 13 0"/>'],
 ['Estrela','<path class="w" d="'+star(48,49,23,10)+'"/>'],
 ['Chave','<circle class="w" cx="36" cy="48" r="9"/><path class="w" d="M45 48h27M64 48v9M72 48v6"/>'],
 ['Coroa','<path class="w" d="M27 63V37l10.5 11L48 32l10.5 16L69 37v26Z"/>'],
 ['Peixe','<path class="w" d="M24 48q15-17 34 0q-19 17-34 0M58 48l13-10v20Z"/><circle class="wf" cx="34" cy="46" r="2.6"/>'],
 ['Raio','<path class="w" d="M54 24 36 52h14l-5 22 21-30H51Z"/>'],
 ['Mala','<rect class="w" x="27" y="39" width="42" height="29" rx="6"/><path class="w" d="M40 39v-5a4 4 0 0 1 4-4h8a4 4 0 0 1 4 4v5"/>'],
 ['Agulha','<path class="w" d="M48 24l8 24-8 24-8-24Z"/><circle class="wf" cx="48" cy="48" r="3"/>'],
 ['Monograma','MONO']
]
const ACCENTS=[
 ['Nenhum',''],
 ['Pontos','<circle class="af" cx="36" cy="79" r="3.6"/><circle class="af" cx="48" cy="79" r="3.6"/><circle class="af" cx="60" cy="79" r="3.6"/>'],
 ['Barras','<path class="a" d="M6 30l10 2m64 0 10-2"/>'],
 ['Onda','<path class="a" d="M22 79q6.5-6 13 0t13 0 13 0 13 0"/>'],
 ['Estrela','<path class="af" d="'+star(48,17,8,3.5)+'"/>'],
 ['Corte','<path class="a" d="M24 72 72 24"/>'],
 ['Raios','<path class="a" d="M48 1v7M19 11l5 5M77 11l-5 5"/>']
]
const ACC_COLORS=[['Ciano Sinal','#4AD8E8'],['Dourado','#FFC01A'],['Coral','#FF8FA3'],['Areia','#E8D3A8'],['Violeta','#B9A2FF']]
const CLANS=[
 {n:'Faroleiros',g:'FAR',s:2,y:1,a:2,c:0},{n:'Lota',g:'LOT',s:1,y:7,a:3,c:2},{n:'Gaivotas',g:'GVT',s:3,y:2,a:1,c:3},
 {n:'Âncora',g:'ANC',s:4,y:0,a:0,c:0},{n:'Foz',g:'FOZ',s:5,y:6,a:4,c:1},{n:'Raio',g:'RAI',s:6,y:8,a:5,c:4}
]
function emblem(c){
 const [,shape,s,dy]=SHAPES[c.s]
 let sym=SYMBOLS[c.y][1]
 if(sym==='MONO')sym='<text class="wf" x="48" y="60" text-anchor="middle" font-family="Archivo, Arial Black, sans-serif" font-size="27" stroke="none">'+esc(c.g)+'</text>'
 return (shape?'<g stroke-width="6.2">'+shape+'</g>':'')+
  '<g transform="translate(48 '+(48+dy)+') scale('+s+') translate(-48 -48)" stroke-width="'+(6.2/s).toFixed(2)+'">'+sym+'</g>'+
  (ACCENTS[c.a][1]?'<g stroke-width="6.2">'+ACCENTS[c.a][1]+'</g>':'')
}
const embTag=c=>'<svg class="e" viewBox="0 0 96 96" aria-hidden="true">'+emblem(c)+'</svg>'
function exportSVG(c){
 const acc=ACC_COLORS[c.c][1]
 const body=emblem(c).replace(/class="w"/g,'stroke="#FFFFFF"').replace(/class="wf"/g,'fill="#FFFFFF"').replace(/class="af"/g,'fill="'+acc+'"').replace(/class="a"/g,'stroke="'+acc+'"')
 return '<svg xmlns="http://www.w3.org/2000/svg" width="96" height="96" viewBox="0 0 96 96" fill="none" stroke-linejoin="round" stroke-linecap="round">\n<title>'+esc(c.n)+' · '+esc(c.g)+' · Shadyport</title>\n'+body+'\n</svg>\n'
}

/* ---------- revelação pela mira ---------- */
const REV=[
 ['atual','Entrada atual','O efeito da proposta Stencil: o nome cresce de 85 % para o tamanho final enquanto aparece.'],
 ['spray','Jato de spray','O nome é pintado da esquerda para a direita, como uma passagem de lata. Apaga-se no sentido inverso.'],
 ['carimbo','Carimbo','O stencil cai de cima com um ligeiro ressalto e fica. Sai só a desvanecer, sem distrair.'],
 ['escorrer','Escorrer','A tinta desce de cima para baixo e os escorridos crescem no fim. É a mais lenta a ler.'],
 ['letra','Letra a letra','Emblema e sigla primeiro e depois o nome, letra a letra. Dá prioridade ao clã.'],
 ['anterior','Stencil · Estudo 01','Versão anterior: o nome está sempre visível até 25 m, sem depender da mira.']
]
const IN=.16,LINGER=.3,OUTT=.2
const ACTS=[['Sem mira','ponto',0,1],['Apontar','entra',1,1.6],['Manter','nome',1.6,3.2],['Largar','sai',3.2,3.8],['Varrer','passagem',3.8,5]]
const T=5
const SCENES={
 perto:{src:'cenas/perto.jpg',w:1600,h:900,label:'Captura Unreal · Baía, terceira pessoa',
  main:{x:588,y:452,w:150,h:340,d:6},off:[960,380],sweep:[[300,640],[900,600]]},
 rua:{src:'cenas/rua.jpg',w:1600,h:900,label:'Captura Unreal · Pátio, condutor a 12 m e grupo a 40 m',
  main:{x:800,y:500,w:330,h:290,d:12},off:[1180,620],sweep:[[810,286],[1230,290]],
  crowd:[[838,276,'enemy'],[888,277,'friend'],[942,277,'enemy'],[986,276,'enemy'],[1074,278,'friend'],[1118,277,'enemy'],[1192,280,'enemy']]},
 mira:{src:'cenas/mira.png',w:1152,h:720,label:'Captura Unreal · primeira pessoa',f:.85,
  main:{x:1098,y:368,w:200,h:360,d:3},off:[576,360],sweep:[[760,480],[1150,470]]}
}
const CROWD=['Gaivota','Marta.Lota','Tónio_','Sardinha','Bia Ribeira','Kiko99','Ze.Fragata']
const PRESETS={off:['#B8F25A','#FF3D4D'],protan:['#3FA9F5','#FFC01A'],deutan:['#3FA9F5','#FF9E1F'],tritan:['#4AD8E8','#FF3D7F']}
const FRIEND_SW=['#B8F25A','#4AD8E8','#3FA9F5','#FFFFFF'],ENEMY_SW=['#FF3D4D','#FF6B3D','#FFC01A','#FF3D9A']

let rev=0,scene='perto',t=2,playing=false,range=null,loop=true,speed=1,zoom=1,tx=0,ty=0,drag=null,last=0
let mode='script',mouse=null   /* script: a ação guiada; live: a mira segue o rato */
let me={n:'Zarolho',rel:'enemy'},clan={...CLANS[0]}
let set={cb:'off',friend:PRESETS.off[0],enemy:PRESETS.off[1],vision:''}
let targets=[],W=0,H=0

/* ---------- alvos ---------- */
function makeTag(info){
 const el=document.createElement('div')
 el.className='tg rel-'+info.rel
 const letters=[...info.n].map(ch=>'<i>'+esc(ch)+'</i>').join('')
 el.innerHTML='<i class="dot"></i><div class="nm">'+embTag(info.clan)+'<b class="sg">'+esc(info.clan.g)+'</b><span class="n">'+letters+'</span></div>'
 return {el,dot:el.firstChild,nm:el.lastChild,letters:el.querySelectorAll('.n i'),rel:info.rel}
}
function color(rel){return rel==='friend'?set.friend:set.enemy}
function applyRev(tg,p,dir,v,d){
 const nm=tg.nm,e=out(p)
 tg.el.style.setProperty('--c',color(tg.rel))
 let dotA=1-clamp(p*2.5,0,1)
 if(v==='anterior'){p=d<=25?1:0;dotA=p?0:1}
 tg.dot.style.opacity=dotA
 if(p<=.001){nm.style.visibility='hidden';return}
 nm.style.visibility='visible'
 let tf='translateX(calc(-50% + '+(tg.shift||0)+'px))',op=1,clip='none',dr=1
 tg.letters.forEach(l=>l.style.opacity='')
 if(v==='atual'){op=p;tf+=' scale('+(.85+.15*e)+')'}
 else if(v==='spray'){op=Math.min(1,p*5);clip='inset(-40% '+((1-e)*100).toFixed(1)+'% -80% -10%)'}
 else if(v==='carimbo'){if(dir>=0){tf+=' scale('+(1+.4*(1-back(clamp(p,0,1)))).toFixed(3)+')';op=Math.min(1,p*6)}else op=p}
 else if(v==='escorrer'){clip='inset(-40% -10% '+((1-e)*100).toFixed(1)+'% -10%)';dr=e}
 else if(v==='letra'){const n=tg.letters.length;tg.letters.forEach((l,i)=>l.style.opacity=clamp(p*(n+2)-i-1,0,1))}
 nm.style.opacity=op;nm.style.transform=tf;nm.style.clipPath=clip;nm.style.setProperty('--dr',dr)
}
const kOf=d=>clamp(1.15-d*.012,.6,1.1)

/* ---------- mira e simulação ---------- */
function aimAt(tt){
 const sc=SCENES[scene],m=sc.main,on=[m.x,m.y+m.h*.45],off=sc.off
 if(tt<1)return off
 if(tt<1.6){const p=ease((tt-1)/.6);return [lerp(off[0],on[0],p),lerp(off[1],on[1],p)]}
 if(tt<3.2)return [on[0]+Math.sin(tt*7)*6,on[1]+Math.cos(tt*5)*4]
 if(tt<3.8){const p=ease((tt-3.2)/.6);return [lerp(on[0],off[0],p),lerp(on[1],off[1],p)]}
 const p=ease(clamp((tt-3.8)/1.2,0,1)),[a,b]=sc.sweep
 return [lerp(a[0],b[0],p),lerp(a[1],b[1],p)]
}
/* o jogador sob a mira: o mais próximo da câmara entre os atingidos */
function aimed(pt){let best=-1;targets.forEach((o,i)=>{if(hit(o.box,pt)&&(best<0||o.box.d<targets[best].box.d))best=i});return best}
function hit(o,pt){return pt&&pt[0]>o.x-o.w/2&&pt[0]<o.x+o.w/2&&pt[1]>o.y-10&&pt[1]<o.y+o.h}
function step(s,aimed,h,other){
 if(other&&!aimed)s.l=0   /* só um nome de cada vez: se a mira já está noutro jogador, este sai logo */
 if(aimed){s.p=Math.min(1,s.p+h/IN);s.l=LINGER;s.dir=1}
 else if(s.l>0){s.l-=h;s.dir=0}
 else if(s.p>0){s.p=Math.max(0,s.p-h/OUTT);s.dir=-1}
}
function simulate(tt){
 const states=targets.map(()=>({p:0,l:0,dir:0})),h=1/120
 for(let x=0;x<tt;x+=h){const pt=aimAt(x),on=aimed(pt);targets.forEach((o,i)=>step(states[i],i===on,h,on>=0))}
 return states
}

/* ---------- visor ---------- */
const stage=$('stage'),shot=$('shot'),hero=$('hero'),layer=$('layer')
const cross=document.createElement('div');cross.className='cross';stage.appendChild(cross)
function buildLayer(){
 const sc=SCENES[scene]
 layer.innerHTML='';targets=[]
 if(sc.crowd)sc.crowd.forEach(([x,y,rel],i)=>{
  const tg=makeTag({n:CROWD[i],rel,clan:CLANS[i%CLANS.length]})
  tg.box={x,y,w:26,h:34,d:40};tg.state={p:0,l:0,dir:0};layer.appendChild(tg.el);targets.push(tg)
 })
 const tg=makeTag({n:me.n,rel:me.rel,clan});tg.box={...sc.main};tg.main=true;tg.state={p:0,l:0,dir:0}
 layer.appendChild(tg.el);targets.push(tg)
}
function layout(){
 const sc=SCENES[scene],SW=stage.clientWidth,SH=stage.clientHeight
 const f=Math.min(SW/sc.w,SH/sc.h);W=sc.w*f;H=sc.h*f
 const maxX=Math.max(0,(W*zoom-SW)/2),maxY=Math.max(0,(H*zoom-SH)/2)
 tx=clamp(tx,-maxX,maxX);ty=clamp(ty,-maxY,maxY)
 shot.style.width=W+'px';shot.style.height=H+'px'
 shot.style.transform='translate('+((SW-W*zoom)/2+tx)+'px,'+((SH-H*zoom)/2+ty)+'px) scale('+zoom+')'
 shot.style.filter=set.vision?'url(#v-'+set.vision+')':''
 render()
}
const toStage=([x,y])=>{const sc=SCENES[scene],SW=stage.clientWidth,SH=stage.clientHeight;return [(SW-W*zoom)/2+tx+x/sc.w*W*zoom,(SH-H*zoom)/2+ty+y/sc.h*H*zoom]}
function render(){
 if(!targets.length)return
 const sc=SCENES[scene],u=22*W/1920
 const states=mode==='script'?simulate(t):targets.map(o=>o.state)
 targets.forEach((o,i)=>{
  const k=kOf(o.box.d)*(sc.f||1)
  o.el.style.left=(o.box.x/sc.w*W)+'px';o.el.style.top=(o.box.y/sc.h*H)+'px'
  o.el.style.setProperty('--u',(u*k)+'px')
  /* mantém o nome dentro do ecrã */
  const x=o.box.x/sc.w*W,half=o.nm.offsetWidth/2
  o.shift=x+half>W-4?W-4-half-x:x-half<4?4+half-x:0
  applyRev(o,states[i].p,states[i].dir,REV[rev][0],o.box.d)
 })
 const pt=mode==='script'?aimAt(t):mouse
 cross.hidden=!pt||zoom>1&&drag
 if(pt){const [cx,cy]=toStage(pt);cross.style.left=cx+'px';cross.style.top=cy+'px'}
 const main=targets[targets.length-1],ms=states[states.length-1]
 const st=REV[rev][0]==='anterior'?(main.box.d<=25?'nome sempre visível':'ponto'):ms.p>=1?'nome':ms.p<=0?'ponto':ms.dir>0?'a revelar':ms.dir<0?'a esconder':'nome (a segurar)'
 $('status').lastChild.textContent=sc.label+' · '+main.box.d+' m · '+(me.rel==='friend'?'amigo':'inimigo')+' · '+st
 $('time').value=t;$('clock').textContent=mode==='live'?'mira livre':fmt(t)+' s'
 const act=ACTS.findIndex(a=>t>=a[2]&&t<a[3])
 Array.from($('marks').children).forEach((m,i)=>m.classList.toggle('now',mode==='script'&&i===act))
 Array.from($('acts').children).forEach((b,i)=>b.classList.toggle('now',mode==='script'&&i===act))
}
function tick(now){
 const dt=last?Math.min(.05,(now-last)/1000):0;last=now
 if(mode==='live'){const on=aimed(mouse);targets.forEach((o,i)=>step(o.state,i===on,dt*speed,on>=0));render()}
 else if(playing){
  t+=dt*speed
  const end=range?range[1]:T,start=range?range[0]:0
  if(t>=end){if(loop)t=start+(t-end)%(end-start);else{t=end-.001;setPlay(false)}}
  render()
 }
 requestAnimationFrame(tick)
}
function setPlay(on){
 playing=on
 $('play').classList.toggle('on',on);$('play').innerHTML=svg(on?'pause':'play')
 $('play').setAttribute('aria-label',on?'Pausar':'Reproduzir')
 $('seq').classList.toggle('on',on&&!range)
}
function script(){if(mode!=='script'){mode='script';$('hint').lastElementChild.textContent='Passa o rato pelo visor para apontar'}}
function action(i){script();range=[ACTS[i][2],ACTS[i][3]];t=ACTS[i][2];setPlay(true);render()}
function sequence(){script();range=null;if(t>=T-.01)t=0;setPlay(true);render()}
function seek(v){script();setPlay(false);range=null;t=clamp(v,0,T-.001);render()}

/* ---------- propostas e cenas ---------- */
function select(i){
 rev=(i+REV.length)%REV.length
 $('number').textContent=rev<5?'Proposta '+String(rev+1).padStart(2,'0')+' / 05 · revelação do Stencil':'Referência · versão anterior'
 $('name').textContent=REV[rev][1]
 $('finish').textContent=REV[rev][2]
 Array.from($('rail').querySelectorAll('.item')).forEach((b,j)=>{b.classList.toggle('on',j===rev);b.setAttribute('aria-pressed',String(j===rev))})
 Array.from($('grid').children).forEach((b,j)=>b.classList.toggle('on',j===rev))
 history.replaceState(null,'','#'+REV[rev][0])
 layout()   /* t mantém-se: a mesma ação repete-se na nova proposta */
}
function setScene(k){
 scene=k;hero.src=SCENES[k].src
 for(const s in SCENES)$('sc-'+s).classList.toggle('on',s===k)
 tx=ty=0;setZoom(1);buildLayer();layout()
}
function setZoom(z){
 zoom=clamp(z,1,3);if(zoom===1)tx=ty=0
 $('scale').textContent=Math.round(zoom*100)+'%'
 stage.classList.toggle('pan',zoom>1)
 layout()
}
function full(){const on=document.body.classList.toggle('full');$('full').innerHTML=svg(on?'exit':'full');layout()}
function collection(on){
 $('collection').hidden=!on;document.querySelector('.work').hidden=on;$('rail').hidden=on
 $('one').classList.toggle('on',!on);$('all').classList.toggle('on',on)
 if(on){setPlay(false);cards()}else layout()
}

/* ---------- faixa e coleção ---------- */
function frozen(box,v,p,dir,left,top,size){
 const tg=makeTag({n:me.n,rel:me.rel,clan});box.appendChild(tg.el)
 tg.el.style.left=left;tg.el.style.top=top;tg.el.style.setProperty('--u',size)
 applyRev(tg,p,dir,v,6)
}
function rail(){
 $('rail').innerHTML=''
 REV.forEach((r,i)=>{
  if(i===5)$('rail').appendChild(document.createElement('i'))
  const b=document.createElement('button');b.className='item'+(i===5?' prev':'')
  b.innerHTML='<div class="thumb"></div><span>'+r[1]+'<small>'+(i<5?String(i+1).padStart(2,'0'):'ant.')+'</small></span>'
  b.onclick=()=>select(i);$('rail').appendChild(b)
  frozen(b.firstChild,r[0],i===5?1:.55,1,'50%','52%','16px')
 })
 Array.from($('rail').querySelectorAll('.item')).forEach((b,j)=>b.classList.toggle('on',j===rev))
}
function cards(){
 $('grid').innerHTML=''
 REV.slice(0,5).forEach((r,i)=>{
  const c=document.createElement('button');c.className='card'+(i===rev?' on':'')
  const frames=[[0,'Ponto'],[.3,'30 %'],[.65,'65 %'],[1,'Nome']]
  c.innerHTML='<div class="strip">'+frames.map(f=>'<div><em>'+f[1]+'</em></div>').join('')+'</div><span>'+r[1]+'<small>'+String(i+1).padStart(2,'0')+'</small></span><p>'+r[2]+'</p>'
  c.querySelectorAll('.strip>div').forEach((d,j)=>frozen(d,r[0],frames[j][0],1,'50%','60%','14px'))
  c.onclick=()=>{collection(false);select(i)};$('grid').appendChild(c)
 })
}

/* ---------- clã ---------- */
const SG=/^[A-Z]{3}$/,CN=/^[\p{L}\p{N} '.\-]{3,20}$/u,NAME=/^[\p{L}\p{N} _.\-]{3,16}$/u
const b64e=o=>btoa(unescape(encodeURIComponent(JSON.stringify(o)))).replace(/\+/g,'-').replace(/\//g,'_').replace(/=+$/,'')
const b64d=s=>JSON.parse(decodeURIComponent(escape(atob(s.replace(/-/g,'+').replace(/_/g,'/')+'==='.slice((s.length+3)%4)))))
function clanCode(c){return 'CLA1.'+b64e([c.s,c.y,c.a,c.c,c.n,c.g])}
function clanDecode(s){
 const m=/^CLA1\.([A-Za-z0-9_-]+)$/.exec(s.trim().replace(/=+$/,''));if(!m)return null
 try{const [a,y,ac,co,n,g]=b64d(m[1]);if(a>=0&&a<SHAPES.length&&y>=0&&y<SYMBOLS.length&&ac>=0&&ac<ACCENTS.length&&co>=0&&co<ACC_COLORS.length&&CN.test(n)&&SG.test(g))return {s:a,y,a:ac,c:co,n,g}}catch{}
 return null
}
let blob=''
function clanChanged(){
 const inner=emblem(clan),acc=ACC_COLORS[clan.c][1]
 for(const id of ['big','s32','s24','s16']){$(id).innerHTML=inner;$(id).style.setProperty('--acc',acc)}
 $('clanTitle').textContent=clan.n;$('clanTag').textContent='['+clan.g+']'
 const mark=(id,idx)=>Array.from($(id).children).forEach((b,i)=>b.classList.toggle('on',i===idx))
 mark('shapes',clan.s);mark('symbols',clan.y);mark('accents',clan.a);mark('accColors',clan.c)
 mark('clans',CLANS.findIndex(c=>c.s===clan.s&&c.y===clan.y&&c.a===clan.a&&c.c===clan.c&&c.n===clan.n&&c.g===clan.g))
 $('clanCode').value=clanCode(clan)
 if(blob)URL.revokeObjectURL(blob)
 blob=URL.createObjectURL(new Blob([exportSVG(clan)],{type:'image/svg+xml'}))
 const a=$('download');a.href=blob;a.download='cla-'+clan.g.toLowerCase()+'.svg';a.title='Descarregar o emblema '+clan.n+' em SVG';a.setAttribute('aria-label',a.title)
 /* o símbolo dos botões acompanha a forma atual */
 Array.from($('symbols').children).forEach((b,i)=>b.querySelector('svg').innerHTML=emblem({...clan,y:i}))
 Array.from($('accents').children).forEach((b,i)=>b.querySelector('svg').innerHTML=emblem({...clan,a:i}))
 everything()
}
function everything(){buildLayer();layout();rail();if(!$('collection').hidden)cards()}
function picker(id,list,key){
 list.forEach((it,i)=>{
  const b=document.createElement('button');b.title=it[0];b.setAttribute('aria-label',it[0])
  b.innerHTML='<svg class="emb" viewBox="0 0 96 96" fill="none" stroke-linecap="round" stroke-linejoin="round" style="--acc:#4AD8E8"></svg>'
  b.onclick=()=>{clan[key]=i;clanChanged()};$(id).appendChild(b)
 })
}
picker('shapes',SHAPES,'s');picker('symbols',SYMBOLS,'y');picker('accents',ACCENTS,'a')
Array.from($('shapes').children).forEach((b,i)=>b.querySelector('svg').innerHTML=SHAPES[i][1]||'<path class="w" d="M30 66 66 30" stroke-width="5" opacity=".35"/>')
ACC_COLORS.forEach(([n,h],i)=>{const b=document.createElement('button');b.style.setProperty('--c',h);b.title=n;b.setAttribute('aria-label',n);b.onclick=()=>{clan.c=i;clanChanged()};$('accColors').appendChild(b)})
CLANS.forEach((c,i)=>{
 const b=document.createElement('button');b.title=c.n
 b.innerHTML='<svg class="emb" viewBox="0 0 96 96" fill="none" stroke-linecap="round" stroke-linejoin="round" style="--acc:'+ACC_COLORS[c.c][1]+'">'+emblem(c)+'</svg>'+c.g
 b.onclick=()=>{clan={...c};$('clanName').value=c.n;$('clanSg').value=c.g;$('clanName').classList.remove('bad');$('clanSg').classList.remove('bad');clanMsg('');clanChanged()};$('clans').appendChild(b)
})
function clanMsg(s,err){$('clanMsg').textContent=s;$('clanMsg').classList.toggle('err',!!err)}
$('clanName').oninput=e=>{const v=e.target.value.trim(),ok=CN.test(v);e.target.classList.toggle('bad',!ok);if(ok){clan.n=v;clanMsg('');clanChanged()}else clanMsg('O nome do clã tem de 3 a 20 caracteres.',true)}
$('clanSg').oninput=e=>{const v=e.target.value.toUpperCase().replace(/[^A-Z]/g,'');e.target.value=v;const ok=SG.test(v);e.target.classList.toggle('bad',!ok);if(ok){clan.g=v;clanMsg('');clanChanged()}else clanMsg('A sigla tem exatamente 3 letras, de A a Z.',true)}
$('clanCopy').onclick=()=>navigator.clipboard?.writeText($('clanCode').value).then(()=>clanMsg('Código copiado.'),()=>clanMsg('Seleciona o código e copia-o à mão.',true))
$('clanApply').onclick=()=>{const d=clanDecode($('clanCode').value);if(!d)return clanMsg('Código inválido. Começa por CLA1.',true);clan=d;$('clanName').value=d.n;$('clanSg').value=d.g;clanMsg('Clã aplicado.');clanChanged()}
$('clanCode').onkeydown=e=>{if(e.key==='Enter')$('clanApply').click()}

/* ---------- definições ---------- */
function swatches(id,list,key){
 $(id).innerHTML=''
 list.forEach(h=>{const b=document.createElement('button');b.style.setProperty('--c',h);b.title=h;b.setAttribute('aria-label',h);b.onclick=()=>{set[key]=h;settingsChanged()};$(id).appendChild(b)})
 const inp=document.createElement('input');inp.type='color';inp.title='Cor personalizada';inp.setAttribute('aria-label','Cor personalizada')
 inp.oninput=e=>{set[key]=e.target.value.toUpperCase();settingsChanged()};$(id).appendChild(inp)
}
function settingsChanged(){
 document.body.classList.toggle('cb',set.cb!=='off')
 for(const [id,key] of [['friendColors','friend'],['enemyColors','enemy']]){
  Array.from($(id).querySelectorAll('button')).forEach(b=>b.classList.toggle('on',b.title.toUpperCase()===set[key].toUpperCase()))
  $(id).querySelector('input').value=set[key].toLowerCase()
 }
 Array.from($('cbMode').children).forEach(b=>b.classList.toggle('on',b.dataset.v===set.cb))
 Array.from($('vision').children).forEach(b=>b.classList.toggle('on',b.dataset.v===set.vision))
 layout();rail();if(!$('collection').hidden)cards()
}
function cbMode(m){set.cb=m;[set.friend,set.enemy]=PRESETS[m];
 swatches('friendColors',[...new Set([PRESETS[m][0],...FRIEND_SW])].slice(0,5),'friend')
 swatches('enemyColors',[...new Set([PRESETS[m][1],...ENEMY_SW])].slice(0,5),'enemy');settingsChanged()}
Array.from($('cbMode').children).forEach(b=>b.onclick=()=>cbMode(b.dataset.v))
Array.from($('vision').children).forEach(b=>b.onclick=()=>{set.vision=b.dataset.v;settingsChanged()})
$('reset').onclick=()=>cbMode(set.cb)
Array.from($('rel').children).forEach(b=>b.onclick=()=>{me.rel=b.dataset.v;Array.from($('rel').children).forEach(x=>x.classList.toggle('on',x===b));everything()})
$('nick').value=me.n;$('count').textContent=me.n.length+' / 16'
$('nick').oninput=e=>{const v=e.target.value.trim(),ok=NAME.test(v);e.target.classList.toggle('bad',!ok);$('nickMsg').classList.toggle('err',!ok)
 $('nickMsg').textContent=ok?'':'Entre 3 e 16 caracteres: letras, algarismos, espaço, _ . -';if(ok){me.n=v;$('count').textContent=v.length+' / 16';everything()}}

/* ---------- controlos ---------- */
ACTS.forEach((a,i)=>{
 const b=document.createElement('button');b.innerHTML=a[0]+'<small>'+a[1]+'</small>';b.title=a[0]+' ('+(i+1)+')'
 b.onclick=()=>action(i);$('acts').appendChild(b)
 const m=document.createElement('span');m.style.flex=a[3]-a[2];m.textContent=a[0];$('marks').appendChild(m)
})
$('seq').onclick=sequence;$('pause').onclick=()=>setPlay(false)
$('play').onclick=()=>playing?setPlay(false):(range?(script(),setPlay(true)):sequence())
$('loop').onclick=()=>{loop=!loop;$('loop').classList.toggle('on',loop)};$('loop').classList.toggle('on',loop)
$('speed').onchange=e=>speed=+e.target.value
$('time').oninput=e=>seek(+e.target.value)
for(const s in SCENES)$('sc-'+s).onclick=()=>setScene(s)
$('prev').onclick=()=>select(rev-1);$('next').onclick=()=>select(rev+1)
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1);$('full').onclick=full
function natural(e){
 const r=stage.getBoundingClientRect(),sc=SCENES[scene],SW=stage.clientWidth,SH=stage.clientHeight
 const lx=(e.clientX-r.left-((SW-W*zoom)/2+tx))/zoom,ly=(e.clientY-r.top-((SH-H*zoom)/2+ty))/zoom
 return [lx/W*sc.w,ly/H*sc.h]
}
stage.onpointerdown=e=>{if(e.button!==0||zoom===1)return;stage.setPointerCapture(e.pointerId);drag={x:e.clientX,y:e.clientY,tx,ty,id:e.pointerId}}
stage.onpointermove=e=>{
 if(drag&&drag.id===e.pointerId){tx=drag.tx+e.clientX-drag.x;ty=drag.ty+e.clientY-drag.y;layout();return}
 if(mode!=='live'){mode='live';setPlay(false);targets.forEach(o=>o.state={p:0,l:0,dir:0});$('hint').lastElementChild.textContent='Mira livre · escolhe uma ação para voltar à sequência'}
 mouse=natural(e)
}
stage.onpointerleave=()=>{mouse=null}
stage.onlostpointercapture=()=>drag=null
stage.ondblclick=()=>setZoom(zoom===1?2:1)
stage.onwheel=e=>{e.preventDefault();setZoom(zoom-Math.sign(e.deltaY)*.25)}
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||(e.target.matches&&e.target.matches('input,select')))return
 if(e.key==='Escape'){if(document.body.classList.contains('full'))full();else if(!$('collection').hidden)collection(false);return}
 if(!$('collection').hidden)return
 if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();select(rev+(e.key==='ArrowRight'?1:-1))}
 else if(/^[1-5]$/.test(e.key))action(+e.key-1)
 else if(e.key==='r'||e.key==='R')$('loop').click()
 else if(e.key==='+'||e.key==='-')setZoom(zoom+(e.key==='+'?.25:-.25))
 else if(e.code==='Space'&&!(e.target.closest&&e.target.closest('button,a'))){e.preventDefault();$('play').click()}
}
window.onresize=layout
hero.onload=layout

/* arranque */
$('clanName').value=clan.n;$('clanSg').value=clan.g
Array.from($('rel').children).forEach(x=>x.classList.toggle('on',x.dataset.v===me.rel))
hero.src=SCENES[scene].src;$('sc-perto').classList.add('on')
cbMode('off')
clanChanged()
select(Math.max(0,REV.findIndex(r=>r[0]===location.hash.slice(1))))
requestAnimationFrame(tick)
