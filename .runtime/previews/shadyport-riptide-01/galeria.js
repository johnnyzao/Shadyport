// Shadyport · Riptide (id interno proposto Corrente) · estudo 01 — base Estaleiro 07 com painel de ações (só PC, Chrome desktop).
const $=id=>document.getElementById(id)
const shapes={
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10',
 loop:'M17 2l4 4-4 4M3 11V9a3 3 0 0 1 3-3h15M7 22l-4-4 4-4M21 13v2a3 3 0 0 1-3 3H3',list:'M8 6h13M8 12h13M8 18h13M3 6h.01M3 12h.01M3 18h.01'
}
const svg=k=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[k]+'"/></svg>'
document.querySelectorAll('[data-icon]').forEach(el=>el.insertAdjacentHTML('afterbegin',svg(el.dataset.icon)))
const pad=n=>String(n).padStart(2,'0'),fmt=t=>t.toFixed(3).replace('.',',')+' s'

// ---------- Modelos ----------
const ITEMS=[
 {id:'riptide',name:'Riptide',dir:'Riptide',kicker:'SMG · id interno proposto Corrente',sub:'Tripo HD 3.1 · 19 198 tri',
  finish:'Superior prateado e inferior em polímero · silenciador, guarda M-LOK e punho de apoio · 0,84 m · carregador e manivela separados',glb:'modelos/SM_Riptide.glb',actions:true},
 {id:'carregador',name:'Carregador',dir:'Carregador',kicker:'Peça móvel · SM_Riptide_Mag',sub:'228 tri',
  finish:'Carregador reto de 9 mm · origem no topo, ao centro · desce 0,3 mm abaixo do poço para o Unreal o separar',glb:'modelos/SM_Riptide.glb',actions:false},
 {id:'manivela',name:'Manivela',dir:'Manivela',kicker:'Peça móvel · SM_Riptide_ChargingHandle',sub:'714 tri',
  finish:'Manivela de armar AR · origem na face da frente · recua 0,3 mm · ainda sem uso na recarga da Norte',glb:'modelos/SM_Riptide.glb',actions:false}
]
const CMP=[['Comprimento total','84,0 cm','76,0 cm'],['Altura (fundo do carregador → mira)','30,6 cm','32,9 cm'],['Largura máx. (asas da manivela)','9,0 cm','7,1 cm'],
 ['Carregador (prof. × alt. × larg.)','7,5 × 13,0 × 4,1 cm','6,4 × 9,6 × 4,1 cm'],['Cano à frente do ponto da mão','59,5 cm','40,5 cm'],
 ['Inclinação do punho','≈ 20° da vertical','≈ 10° (Norte)'],['Linha de mira acima da mão','≈ 17,8 cm','16,7 cm'],
 ['Triângulos','19 198 (corpo 18 256 + carregador 228 + manivela 714)','17 259'],['Pivot','ponto da mão no punho (Centre proposto −0,3, 0, −0,8)','ponto da mão (Centre 0,0,0)']]
let index=0,frame=3,zoom=1,tx=0,ty=0,drag=null,spinLoop=0,mode='spin',serial=0,shown='model'
const hero=$('hero'),orbit=$('orbit')
const toggle=(el,on)=>{const e=typeof el==='string'?$(el):el;e.classList.toggle('on',on);e.setAttribute('aria-pressed',String(on))}
const path=(i,f)=>ITEMS[i].dir+'/'+f+'.webp'
for(const parent of ['rail','grid'])ITEMS.forEach((v,i)=>{
 const b=document.createElement('button');b.className='item'
 b.innerHTML='<img draggable="false" alt="" src="'+path(i,parent==='grid'?3:'thumb')+'"><span>'+v.name+'<small>'+v.sub+'</small></span>'
 b.onclick=()=>{collection(false);select(i)};$(parent).appendChild(b)
})
$('cmp').innerHTML=CMP.map(r=>'<tr><th>'+r[0]+'</th><td>'+r[1]+'</td><td>'+r[2]+'</td></tr>').join('')
const cache={}
function load(src,cb){if(cache[src]&&cache[src].complete){cb(cache[src]);return}const img=cache[src]||new Image();cache[src]=img;img.onload=()=>cb(img);if(!img.src)img.src=src}
function show(src){const token=++serial;load(src,img=>{if(token===serial)hero.src=img.src})}
function draw(f){frame=f;shown='model';show(path(index,f));if(f<48)for(const d of [1,-1,2])load(path(index,(f+d+48)%48),()=>{})}
function select(i,keepAction){
 stopSpin();index=(i+ITEMS.length)%ITEMS.length;const it=ITEMS[index]
 $('name').textContent=it.name;$('number').textContent=it.kicker;$('finish').textContent=it.finish
 $('dl-glb').href=it.glb;$('dl-glb').title=index?'Modelo anterior (referência)':'Modelo com corpo e carregador separados'
 hero.alt='Modelo 3D de '+it.name
 for(const parent of ['rail','grid'])Array.from($(parent).children).forEach((b,j)=>toggle(b,j===index))
 $('acoes').querySelectorAll('button').forEach(b=>{if(!b.dataset.keep)b.disabled=!it.actions||b.dataset.pend==='1'})
 if(!it.actions)stopAudio()
 setZoom(1);draw(frame>=48?3:frame);updateHash()
}
function collection(on){stopSpin();$('collection').hidden=!on;$('bodyrow').hidden=on;toggle('one',!on);toggle('all',on);if(!on)layout()}
function styleView(k){mode=k;for(const v of ['spin','side','top'])toggle(v,k===v)}
function change(k){stopSpin();styleView(k);setZoom(1);draw(k==='side'?48:k==='top'?49:3)}
function turn(d){let f=frame>=48?0:frame;styleView('spin');draw((f+d+4800)%48)}
function stopSpin(){clearInterval(spinLoop);spinLoop=0;toggle('play',false);$('play').innerHTML=svg('play')}
function autoplay(){if(spinLoop)return stopSpin();if(frame>=48||shown!=='model')change('spin');toggle('play',true);$('play').innerHTML=svg('pause');spinLoop=setInterval(()=>turn(1),110)}
function layout(){
 const w=orbit.clientWidth,h=orbit.clientHeight,size=Math.min(w*.9,h*1.6,1500)
 const maxX=Math.max(0,(size*zoom-w*.81)/2),maxY=Math.max(0,(size*zoom/2-h*.65)/2)
 tx=Math.max(-maxX,Math.min(tx,maxX));ty=Math.max(-maxY,Math.min(ty,maxY))
 Object.assign(hero.style,{width:size+'px',height:size/2+'px',left:'50%',top:'52%',transform:'translate(-50%,-50%) translate('+tx+'px,'+ty+'px) scale('+zoom+')'})
}
function setZoom(z){zoom=Math.max(.75,Math.min(3,z));if(zoom<=1)tx=ty=0;$('scale').textContent=Math.round(zoom*100)+'%';$('hint').lastElementChild.textContent=zoom>1?'Arrasta para deslocar':'Arrasta para rodar';layout()}
orbit.onpointerdown=e=>{if(e.button!==0)return;stopSpin();orbit.setPointerCapture(e.pointerId);drag={x:e.clientX,y:e.clientY,f:frame>=48?0:frame,tx,ty,id:e.pointerId}}
orbit.onpointermove=e=>{
 if(!drag||drag.id!==e.pointerId)return;const dx=e.clientX-drag.x,dy=e.clientY-drag.y
 if(zoom>1&&!e.shiftKey){tx=drag.tx+dx;ty=drag.ty+dy;layout();return}
 if(Math.abs(dx)>3){if(playing)stopAudio();styleView('spin');const f=(drag.f+Math.round(dx/Math.min(15,orbit.clientWidth/36))+4800)%48;if(frame!==f||shown!=='model')draw(f)}
}
orbit.onlostpointercapture=()=>drag=null
orbit.ondblclick=()=>setZoom(zoom===1?1.75:1)
orbit.onwheel=e=>{e.preventDefault();setZoom(zoom-Math.sign(e.deltaY)*.25)}
function full(){const on=document.body.classList.toggle('full');$('full').innerHTML=svg(on?'exit':'full');layout()}
for(const k of ['spin','side','top'])$(k).onclick=()=>{stopAudio();change(k)}
$('prev').onclick=()=>select(index-1);$('next').onclick=()=>select(index+1)
$('one').onclick=()=>collection(false);$('all').onclick=()=>collection(true)
$('minus').onclick=()=>setZoom(zoom-.25);$('plus').onclick=()=>setZoom(zoom+.25);$('scale').onclick=()=>setZoom(1)
$('play').onclick=autoplay;$('full').onclick=full
window.onresize=()=>{layout();drawTL()}

// ---------- Ações ----------
const B=window.BANCO||{}
const RELOAD=1.32,NORTE_INTERVAL=.060,IMPACT_DELAY=.055
// Recarga: fases do ShadyportReloadView (saída .10→.23, oculto até .38, entrada .47→.71) em 1,32 s.
// O WAV Direto 06 (marcas aos fotogramas 4 e 14 a 24 fps) é alinhado pelo encaixe: 14/24 s → fase .71.
const WAV_SEAT=14/24,WAV_OUT=4/24,RELOAD_WAV_AT=.71*RELOAD-WAV_SEAT
const ACTIONS=[
 {id:'disparo',name:'Disparo',key:'1',frames:8,dur:.62,desc:'Um tiro: recuo de 2,2° e 1,5 cm, recuperação em 0,25 s (render Blender). O impacto chega 55 ms depois.'},
 {id:'rajada',name:'Rajada',key:'2',frames:8,dur:.9,desc:'Cinco tiros a 0,060 s (1000 tiros/min, cadência proposta, mais alta do que os 857 da Northwind).'},
 {id:'vazio',name:'Disparo a vazio',key:'3',frames:4,dur:.45,desc:'Gatilho sem munição: só o clique do mecanismo (Vazio B), sem impacto.'},
 {id:'recarga',name:'Recarga',key:'4',frames:Math.round(RELOAD*24)+1,dur:RELOAD+.12,desc:'1,32 s com as fases da Norte (sai .10→.23, entra .47→.71). O carregador cai na vertical: sem mãos nesta preview. Som alinhado pelo encaixe.'}
]
const PROPS=[
 {id:'direto',name:'Direto',key:'q',desc:'Tomada A do ElevenLabs, só cortada: baque abafado e curto. Recarga: Direto 06 byte a byte.'},
 {id:'cinema',name:'Cinema',key:'w',desc:'Grave reforçado e três reflexões curtas. Recarga: Cinema da seleção de recargas.'},
 {id:'ferrolho',name:'Ferrolho ✓',key:'e',desc:'Aprovado pelo jogador (18/12/2026) para o disparo, o vazio e a recarga. Tomada B: disparo e clack do ferrolho 50 ms depois. Recarga: Direto 06 com o encaixe mais grave (carregador AR maior).'},
 {id:'abafado',name:'Abafado',key:'r',desc:'Silenciador fechado: passa-baixo a 2,6 kHz, 200 ms, para cadência alta. Recarga: Direto 06 com caudas secas.'},
 {id:'cobalto',name:'Cobalto',key:'t',desc:'Corpo da tomada A com o ataque da B por cima: mais brilho no início. Recarga: Direto 06 com eco de doca a 9 ms.'}
]
const ANT={id:'referencia',name:'Northwind ✓',key:'a',desc:'Referência fora das cinco: disparo Ferrolho aprovado da Northwind (18/12/2026). Serve para confirmar que as duas SMG soam diferentes. Recarga: Direto 06.'}
// Contactos com ficheiro aprovado: Parede, Metal, Madeira, Vidro (Estalo) e Cabeça, Corpo (Polpa).
// Os restantes reaproveitam um aprovado com outra velocidade, só para comparar ritmo (provisório).
const CONTACTS=[
 ['ar','Ar',null,1],['personagem','Personagem','imp_corpo.wav',1],['parede','Parede','imp_parede.wav',1],['metal','Metal','imp_metal.wav',1],
 ['madeira','Madeira','imp_madeira.wav',1],['vidro','Vidro','imp_vidro.wav',1],['pedra','Pedra','imp_parede.wav',.84,'prov'],
 ['desconhecido','Desconhecido','imp_parede.wav',1.08,'prov'],['chapa','Chapa','imp_metal.wav',1.12,'prov'],['janela','Janela','imp_vidro.wav',1.18,'prov'],
 ['pneu','Pneu','imp_corpo.wav',.66,'prov'],['farol','Farol','imp_vidro.wav',1.34,'prov'],
 ['cabeca','Cabeça','imp_cabeca.wav',1,'man'],['corpo','Corpo','imp_corpo.wav',1,'man'],['protecao','Proteção','imp_metal.wav',.8,'man prov']
]
let act=ACTIONS[0],prop=PROPS.find(p=>p.id==='ferrolho'),contact=CONTACTS[2],isolate='combinado',speed=1,looping=false,sequence=false,muted=false,equal=true,vol=.9
const fileFor=(a,p)=>{if(a.id==='recarga')return p.id==='referencia'?'recarga_direto.wav':'recarga_'+p.id+'.wav';if(p.id==='referencia')return a.id==='vazio'?null:'disparo_referencia.wav';return a.id==='vazio'?'vazio_direto.wav':'disparo_'+p.id+'.wav'}
const has=f=>!!(f&&B[f])
function chip(parent,label,key,on,cls){const b=document.createElement('button');b.className='chip'+(cls?' '+cls:'');b.innerHTML=label+(key?' <kbd>'+key.toUpperCase()+'</kbd>':'');parent.appendChild(b);b.onclick=on;return b}
ACTIONS.forEach(a=>a.el=chip($('act'),a.name,a.key,()=>setAct(a)))
;[...PROPS,ANT].forEach(p=>{
 const any=has(fileFor(ACTIONS[0],p))||has(fileFor(ACTIONS[2],p))
 p.el=chip($('props'),p.name+(any?'':' · por gerar'),p.key,()=>setProp(p),(p===ANT?'ref':'')+(any?'':' pend'))
 if(!any&&p!==ANT)p.el.dataset.pend='1'
})
CONTACTS.forEach(c=>c.el=chip($('contacts'),c[1],'',()=>setContact(c),c[4]&&c[4].includes('man')?'ref':''))
;[['combinado','Combinado'],['tiro','Só disparo'],['impacto','Isolar impacto']].forEach(([k,l])=>chip($('isol'),l,'',()=>{isolate=k;refresh()}).dataset.k=k)
;[[.25,'0,25×'],[.5,'0,5×'],[1,'1×']].forEach(([v,l])=>chip($('speeds'),l,'',()=>{speed=v;refresh()}).dataset.v=v)
function setAct(a){stopAudio();act=a;refresh();renderAt(0);updateHash()}
function setProp(p){stopAudio(true);prop=p;refresh();updateHash();if(wasPlaying){wasPlaying=false;start()}}
function setContact(c){stopAudio(true);contact=c;refresh();updateHash();if(wasPlaying){wasPlaying=false;start()}}
function refresh(){
 ACTIONS.forEach(a=>toggle(a.el,a===act));[...PROPS,ANT].forEach(p=>toggle(p.el,p===prop))
 CONTACTS.forEach(c=>toggle(c.el,c===contact))
 $('isol').querySelectorAll('button').forEach(b=>toggle(b,b.dataset.k===isolate))
 $('speeds').querySelectorAll('button').forEach(b=>toggle(b,+b.dataset.v===speed))
 toggle('loop',looping);toggle('seq',sequence);toggle('mute',muted);toggle('eq',equal)
 $('actsub').textContent=act.desc
 const f=fileFor(act,prop)
 $('propsub').textContent=prop.desc+(act.id==='recarga'?'':has(f)?'':' — tomada ainda por gerar no ElevenLabs.')
 $('contactsec').style.opacity=act.id==='disparo'||act.id==='rajada'?1:.45
 $('consub').textContent=!contact[2]?'No ar ouve-se só o disparo.':(contact[4]&&contact[4].includes('prov')?'Provisório: reaproveita '+contact[2].replace('imp_','').replace('.wav','')+' a '+contact[3]+'× até haver tomada própria.':'Impacto aprovado ('+(contact[2].includes('corpo')||contact[2].includes('cabeca')?'Polpa':'Estalo')+').')+(contact[0]==='janela'?' Janela do veículo, distinta do Vidro do cenário.':'')
 const dl=has(f)?f:has(fileFor(ACTIONS[0],prop))?fileFor(ACTIONS[0],prop):'recarga_direto.wav';$('dl-wav').href='som/'+dl;$('dl-wav').title='WAV: '+dl
 $('volv').textContent=Math.round(vol*100)+'%'
 const ln=events().filter(e=>e.file).map(e=>e.file.replace('.wav','')+' '+B[e.file].lufs.toFixed(1)+' LUFS → '+(equal?(g=>(g>=0?'+':'')+g.toFixed(1))(20*Math.log10(gainOf(e.file,1,true)))+' dB':'sem correção'))
 $('lufs').textContent=[...new Set(ln)].join(' · ')||'—'
 drawTL()
}
// Linha de tempo: lista de eventos sonoros e marcas.
function events(a=act,p=prop){
 const ev=[],marks=[]
 const shotF=fileFor(a,p)
 if(a.id==='disparo'||a.id==='rajada'){
  const n=a.id==='rajada'?5:1
  for(let k=0;k<n;k++){const t=k*NORTE_INTERVAL
   if(isolate!=='impacto'&&has(shotF))ev.push({t,file:shotF,kind:'shot'})
   if(isolate!=='tiro'&&contact[2])ev.push({t:t+IMPACT_DELAY,file:contact[2],rate:contact[3],kind:'imp'})
   marks.push({t,kind:'anim',label:'tiro'})}
 }else if(a.id==='vazio'){if(has(shotF))ev.push({t:.02,file:shotF,kind:'shot'});marks.push({t:.02,kind:'anim',label:'gatilho'})}
 else{if(has(shotF))ev.push({t:RELOAD_WAV_AT,file:shotF,kind:'rel'})
  marks.push({t:.23*RELOAD,kind:'anim',label:'sai'},{t:.71*RELOAD,kind:'anim',label:'encaixa'},{t:RELOAD_WAV_AT+WAV_OUT,kind:'wav',label:'f4'},{t:RELOAD_WAV_AT+WAV_SEAT,kind:'wav',label:'f14'})}
 ev.marks=marks;return ev
}
function gainOf(f,rate,force){if(!(equal||force))return 1;return Math.pow(10,(-20-B[f].lufs)/20)}
// ---------- Áudio ----------
let ctx,master,buffers={},playing=false,t0=0,pos=0,raf=0,sources=[],wasPlaying=false
async function ensure(){
 if(!ctx){ctx=new AudioContext();master=ctx.createGain();master.connect(ctx.destination)}
 if(ctx.state==='suspended')await ctx.resume()
 for(const f of Object.keys(B))if(!buffers[f])buffers[f]=await fetch(B[f].data).then(r=>r.arrayBuffer()).then(b=>ctx.decodeAudioData(b))
}
function setMaster(){if(master)master.gain.value=muted?0:vol}
async function start(from=0){
 if(!ITEMS[index].actions)return
 await ensure();stopSources();setMaster();playing=true;pos=from;t0=ctx.currentTime-from/speed
 for(const e of events()){if(!e.file)continue;const r=(e.rate||1)*speed,when=e.t/speed
  const end=e.t+B[e.file].dur/(e.rate||1);if(end<=from)continue
  const s=ctx.createBufferSource();s.buffer=buffers[e.file];s.playbackRate.value=r
  const g=ctx.createGain();g.gain.value=gainOf(e.file,e.rate);s.connect(g).connect(master)
  const off=Math.max(0,(from-e.t)*(e.rate||1));s.start(ctx.currentTime+Math.max(0,when-from/speed),off);sources.push(s)}
 $('go').innerHTML=svg('pause')+'<span>Pausa</span>';tick()
}
function stopSources(){sources.forEach(s=>{try{s.stop()}catch(_){}});sources=[]}
function stopAudio(remember){wasPlaying=remember?playing:false;stopSources();playing=false;cancelAnimationFrame(raf);$('go').innerHTML=svg('play')+'<span>Tocar</span>'}
function tick(){
 pos=(ctx.currentTime-t0)*speed;renderAt(pos);drawTL()
 if(pos>=act.dur){
  if(sequence){const list=[...PROPS,ANT].filter(p=>has(fileFor(act,p)));if(list.length>1){const i=list.indexOf(prop);prop=list[(i+1)%list.length];refresh();setTimeout(()=>start(0),400);playing=false;cancelAnimationFrame(raf);return}}
  if(looping){setTimeout(()=>start(0),250);playing=false;cancelAnimationFrame(raf);return}
  stopAudio();renderAt(act.dur);return}
 raf=requestAnimationFrame(tick)
}
// Fotograma do visor para o tempo t.
function frameAt(t){
 if(act.id==='recarga')return Math.min(act.frames-1,Math.max(0,Math.round(Math.min(t,RELOAD)*24)))
 if(act.id==='vazio')return Math.min(3,Math.max(0,Math.floor(t*24)))
 if(act.id==='rajada'){const k=Math.min(4,Math.floor(t/NORTE_INTERVAL)),lt=t-k*NORTE_INTERVAL;return k<4?Math.min(2,Math.floor(lt*24*1.4)):Math.min(7,Math.floor(lt*24))}
 return Math.min(7,Math.max(0,Math.floor(t*24)))
}
function renderAt(t){
 if(!ITEMS[index].actions)return
 stopSpin();shown='action';styleView('');const f=frameAt(t)
 const name=(act.id==='rajada'?'disparo':act.id)+'_'+pad(f)
 show('Riptide/acoes/'+name+'.webp');$('time').textContent=fmt(Math.max(0,t))
 $('flash').style.opacity=(act.id==='disparo'||act.id==='rajada')&&f===1?1:0
}
// ---------- Forma de onda ----------
function drawTL(){
 const c=$('tl'),g=c.getContext('2d'),W=c.width,H=c.height;g.clearRect(0,0,W,H)
 const D=act.dur,X=t=>8+(W-16)*t/D,ev=events()
 g.strokeStyle='#1c292518';g.lineWidth=1
 for(let t=0;t<=D+1e-6;t+=.1){g.beginPath();g.moveTo(X(t),0);g.lineTo(X(t),H);g.stroke()}
 g.fillStyle='#50605e';g.font='18px Consolas';g.fillText('0',X(0)+2,H-6);g.fillText(fmt(D),W-110,H-6)
 const col={shot:'#1f4e79',imp:'#b8572a',rel:'#2f6b4f'},mid=H*.45
 for(const e of ev){if(!e.file)continue;const b=B[e.file],len=b.dur/(e.rate||1),k=gainOf(e.file,e.rate)*(muted?0:1)
  g.fillStyle=col[e.kind]+'cc';const n=b.peaks.length
  for(let i=0;i<n;i++){const x=X(e.t+len*i/n),w=Math.max(1,X(e.t+len*(i+1)/n)-x),a=Math.min(1,b.peaks[i]*k)*mid*.92;g.fillRect(x,mid-a,w,2*a)}}
 if(!ev.some(e=>e.file)){g.fillStyle='#9a3a12';g.font='20px Barlow';g.fillText('Tomada por gerar: sem som para esta proposta',20,mid)}
 for(const m of ev.marks){g.strokeStyle=m.kind==='anim'?'#ef522b':'#888';g.lineWidth=2;g.setLineDash(m.kind==='anim'?[]:[5,4]);g.beginPath();g.moveTo(X(m.t),m.kind==='anim'?0:H*.12);g.lineTo(X(m.t),H-26);g.stroke();g.setLineDash([])
  g.fillStyle=g.strokeStyle;g.font='16px Consolas';g.fillText(m.label,X(m.t)+3,m.kind==='anim'?16:H*.12+14)}
 g.strokeStyle='#1a2224';g.lineWidth=2;g.beginPath();g.moveTo(X(pos),0);g.lineTo(X(pos),H);g.stroke()
}
$('tl').onclick=e=>{const r=e.target.getBoundingClientRect(),t=Math.max(0,Math.min(act.dur,(e.clientX-r.left-8*r.width/e.target.width)/(r.width*(1-16/e.target.width))*act.dur));pos=t;if(playing)start(t);else{renderAt(t);drawTL()}}
$('go').onclick=()=>playing?stopAudio():start(pos>=act.dur-1e-3?0:pos)
$('loop').onclick=()=>{looping=!looping;refresh()}
$('seq').onclick=()=>{sequence=!sequence;refresh()}
$('mute').onclick=()=>{muted=!muted;setMaster();refresh()}
$('eq').onclick=()=>{equal=!equal;if(playing)start(pos);refresh()}
$('vol').oninput=e=>{vol=+e.target.value;setMaster();refresh()}
$('go').dataset.keep=$('loop').dataset.keep=$('seq').dataset.keep=$('mute').dataset.keep=$('eq').dataset.keep='1'
function step(d){if(playing)stopAudio();pos=Math.max(0,Math.min(act.dur,pos+d/24));renderAt(pos);drawTL()}
// ---------- Estado e ligações ----------
$('estado').innerHTML=[
 'Modelo: Tripo Image-to-3D HD v3.1 → Smart Low Poly P-v4.0 → Blender 4.5 (escala 0,84 m, cano em +X, pivot no punho, carregador e manivela à parte, 19 198 tri).',
 'Render no Blender (EEVEE). <b>Provisório</b>: o Unreal não foi aberto nesta tarefa; falta validar luz da Baía, mira e mãos no motor.',
 '<b>Aprovado: Ferrolho em tudo</b> (disparo Tomada B, vazio B, recarga Direto 06 com o encaixe mais grave).',
 'Disparo e vazio: 4 tomadas do ElevenLabs (eleven_text_to_sound_v3, 2 por gesto, 32 créditos). As cinco propostas de disparo derivam por DSP das tomadas A e B.',
 'Recarga: Direto 06 <code>07-norte.wav</code> (Direto, byte a byte) e Cinema da seleção; as outras três são variações por DSP com as marcas f4 e f14 no mesmo sítio.',
 'Anatomia (verificador em browser): mira e pronto sem penetração da direita, mas a mão direita ainda não fecha no punho. A recarga com a mão esquerda falha os limites. <b>Pendente para Animação</b>.',
 'Impactos: Estalo e Polpa aprovados; Pedra, Desconhecido, Chapa, Janela, Pneu, Farol e Proteção são provisórios.',
 'Ver <a href="creditos.txt">créditos</a> e o <a href="../../../Assets/Equipamento/Armas/Riptide/HANDOFF.md">HANDOFF</a>.'
].map(x=>'<li>'+x+'</li>').join('')
function updateHash(){history.replaceState(null,'','#'+ITEMS[index].id+(ITEMS[index].actions?'/'+act.id+'/'+prop.id+'/'+contact[0]:''))}
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||e.target.tagName==='INPUT')return
 if(e.key==='Escape'){if(document.body.classList.contains('full'))full();else if(!$('collection').hidden)collection(false);else{stopAudio();change('spin')}return}
 if($('bodyrow').hidden)return
 const k=e.key.toLowerCase()
 if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();const d=e.key==='ArrowRight'?1:-1;stopSpin();if(e.shiftKey)turn(d);else select(index+d);return}
 if(e.key==='+'||e.key==='-'){setZoom(zoom+(e.key==='+'?.25:-.25));return}
 if(e.code==='Space'){e.preventDefault();if(shown==='model'&&!ITEMS[index].actions)autoplay();else $('go').click();return}
 if(!ITEMS[index].actions)return
 const a=ACTIONS.find(a=>a.key===k);if(a)return setAct(a)
 const p=[...PROPS,ANT].find(p=>p.key===k);if(p&&!p.el.dataset.pend)return setProp(p)
 if(k==='l')return $('loop').click();if(k==='s')return $('seq').click();if(k==='m')return $('mute').click();if(k==='g')return $('eq').click()
 if(k===',')return step(-1);if(k==='.')return step(1)
 if(k==='z'||k==='x'){const i=CONTACTS.indexOf(contact);setContact(CONTACTS[(i+(k==='x'?1:-1)+CONTACTS.length)%CONTACTS.length])}
}
document.onvisibilitychange=()=>{if(document.hidden){stopSpin();stopAudio()}}
// #riptide/recarga/direto/metal
const [hid,ha,hp,hc]=location.hash.slice(1).split('/')
const hi=ITEMS.findIndex(i=>i.id===hid)
if(ACTIONS.find(a=>a.id===ha))act=ACTIONS.find(a=>a.id===ha)
if([...PROPS,ANT].find(p=>p.id===hp))prop=[...PROPS,ANT].find(p=>p.id===hp)
if(!has(fileFor(ACTIONS[0],prop))&&prop!==ANT&&prop.el.dataset.pend)prop=PROPS.find(p=>!p.el.dataset.pend)||ANT
if(CONTACTS.find(c=>c[0]===hc))contact=CONTACTS.find(c=>c[0]===hc)
select(Math.max(0,hi));refresh()
if(ha&&ITEMS[index].actions)renderAt(0)
