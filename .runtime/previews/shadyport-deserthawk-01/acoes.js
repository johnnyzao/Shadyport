// Painel de ações da Desert Hawk: disparo, vazio, recarga e sequência, com som sincronizado com os fotogramas (24 fps).
const SR=48000,FPS=24,IMPACT=.058
const PROPS={direto:'Deagle A recortada a 0,55 s: estalo, latido nos médios e cauda curta.',cinema:'Aprovada pelo jogador. Deagle A com mais grave e quatro reflexões curtas de sala.',ancora:'Deagle B com uma camada sub (do disparo anterior) por baixo.',cais:'Magnum B: ataque brilhante e o estalo da corrediça bem audível.',trovao:'Magnum A saturada, seca e curta (0,5 s).',anterior:'Versão anterior (v1, recusada): estrondo grave, 80 % abaixo de 200 Hz. Só para comparar.',px9s:'Referência fora das cinco: o disparo aprovado da PX9-S (Estalo). Sem vazio.'}
const MATS=[['ar','Ar',null],['person','Personagem','Contacto_person'],['head','Cabeça','Contacto_head'],['body','Corpo','Contacto_body'],['protecao','Proteção','Contacto_protecao',1],
 ['wall','Parede','Contacto_wall'],['metal','Metal','Contacto_metal'],['wood','Madeira','Contacto_wood'],['glass','Vidro','Contacto_glass'],['pedra','Pedra','Contacto_pedra',1],
 ['desconhecido','Desconhecido','Contacto_desconhecido',1],['chapa','Chapa','Contacto_chapa',1],['janela','Janela','Contacto_janela',1],['pneu','Pneu','Contacto_pneu',1],['farol','Farol','Contacto_farol',1]]
const SEQ={disparo:['tiro',10],vazio:['vazio',4],recarga:['recarga',26]}
const st={act:'disparo',prop:'cinema',mat:'ar',iso:'ambos',speed:1,loop:false,eq:true,vol:.8,muted:false}
let ctx,gainNode,bufs={},rms={},mix=null,marks=[],timeline=[],src=null,t0=0,off=0,raf=0,playing=false
const $$=s=>document.querySelectorAll(s)
// ---- som
function b64(s){const b=atob(s),u=new Uint8Array(b.length);for(let i=0;i<b.length;i++)u[i]=b.charCodeAt(i);return u.buffer}
async function boot(){
 ctx=new AudioContext({sampleRate:SR});gainNode=ctx.createGain();gainNode.connect(ctx.destination)
 await Promise.all(Object.entries(SONS).map(async([k,v])=>{const a=await ctx.decodeAudioData(b64(v));const d=a.getChannelData(0);bufs[k]=d
  let best=0;for(let i=0;i+2400<=d.length;i+=480){let s=0;for(let j=i;j<i+2400;j++)s+=d[j]*d[j];best=Math.max(best,s/2400)}rms[k]=Math.sqrt(best)}))
 build()
}
const shotKey=p=>p==='px9s'?'PX9S_Disparo_Estalo':'DesertHawk_Disparo_'+p
const dryKey=p=>p==='px9s'?null:'DesertHawk_Vazio_'+(p==='anterior'?'direto':p)
const eqGain=k=>st.eq&&/Disparo|Vazio/.test(k)?Math.min(4,.2/rms[k]):1
function events(act,at=0){
 const E=[]
 if(act==='disparo'){E.push({t:at,k:shotKey(st.prop),kind:'arma'});const m=MATS.find(m=>m[0]===st.mat);if(m[2])E.push({t:at+IMPACT,k:m[2],kind:'impacto'})}
 if(act==='vazio'){const k=dryKey(st.prop);if(k)E.push({t:at,k,kind:'arma'})}
 if(act==='recarga')E.push({t:at,k:'Recarga_Direto06_02-px9s',kind:'arma'})
 return E}
function build(){
 let E=[],dur=0;timeline=[];marks=[]
 const add=(act,at)=>{const e=events(act,at);E.push(...e);const [name,n]=SEQ[act];timeline.push({at,name,n,act});dur=Math.max(dur,at+n/FPS)
  if(act==='recarga')marks.push([at+5/FPS,'5'],[at+16/FPS,'16'])
  if(act==='disparo'&&st.mat!=='ar')marks.push([at+IMPACT,MATS.find(m=>m[0]===st.mat)[1]])}
 if(st.act==='sequencia'){add('disparo',0);add('disparo',.55);add('vazio',1.1);add('recarga',1.6)}else add(st.act,0)
 E=E.filter(e=>st.iso==='ambos'||(st.iso==='impacto')===(e.kind==='impacto'))
 for(const e of E)dur=Math.max(dur,e.t+bufs[e.k].length/SR)
 mix=new Float32Array(Math.ceil((dur+.05)*SR))
 for(const e of E){const d=bufs[e.k],g=eqGain(e.k),o=Math.round(e.t*SR);for(let i=0;i<d.length&&o+i<mix.length;i++)mix[o+i]+=d[i]*g}
 $('tend').textContent=fmt(mix.length/SR);$('tlabel').textContent=st.act==='recarga'?'contactos 5 · 16':st.act==='sequencia'?'disparo · disparo · vazio · recarga':''
 const wav=st.act==='recarga'?'Recarga_Direto06_02-px9s':st.act==='vazio'?dryKey(st.prop):shotKey(st.prop)
 $('dlwav').href='som/'+(wav||shotKey(st.prop))+'.wav'
 drawWave(0);ui()
}
const fmt=t=>t.toFixed(3).replace('.',',')+' s'
// ---- reprodução
function play(from=0){
 if(!mix)return;if(ctx.state!=='running')ctx.resume()
 halt(true);const b=ctx.createBuffer(1,mix.length,SR);b.copyToChannel(mix,0)
 src=ctx.createBufferSource();src.buffer=b;src.playbackRate.value=st.speed;src.connect(gainNode)
 gainNode.gain.value=st.muted?0:st.vol
 off=from;t0=ctx.currentTime;src.start(0,from);playing=true;src.onended=()=>{if(!playing)return;playing=false;if(st.loop)play(0);else{finish()}}
 $('go').innerHTML=svg('pause');$('go').classList.add('on');tick()
}
function halt(keep){if(src){playing=false;try{src.stop()}catch(e){}src=null}cancelAnimationFrame(raf);if(!keep){$('go').innerHTML=svg('play');$('go').classList.remove('on')}}
function finish(){halt();drawWave(mix.length/SR);if(window.restFrame)setTimeout(()=>{if(!playing)window.restFrame()},500)}
window.haltAction=()=>{if(playing)halt()}
function now(){return off+(ctx.currentTime-t0)*st.speed}
function frameAt(t){let f=null;for(const s of timeline){if(t>=s.at)f={name:s.name,i:Math.min(s.n-1,Math.floor((t-s.at)*FPS))}}return f}
function tick(){const t=now();drawWave(t);const f=frameAt(t);if(f)window.actionFrame(f.name,f.i);$('tnow').textContent=fmt(Math.min(t,mix.length/SR));if(playing)raf=requestAnimationFrame(tick)}
// ---- forma de onda
function drawWave(t){
 const c=$('wave'),g=c.getContext('2d'),W=c.width,H=c.height,n=mix.length,step=n/W;g.clearRect(0,0,W,H)
 let peak=1e-6;for(let i=0;i<n;i++)peak=Math.max(peak,Math.abs(mix[i]))
 g.fillStyle='#1a222418';g.fillRect(0,H/2,W,1)
 for(let x=0;x<W;x++){let lo=0,hi=0;for(let i=Math.floor(x*step);i<Math.min(n,(x+1)*step);i++){const v=mix[i]/peak;if(v<lo)lo=v;if(v>hi)hi=v}
  g.fillStyle=x/W*n/SR<t?'#ef522b':'#50605e';g.fillRect(x,H/2-hi*H*.45,1,Math.max(1,(hi-lo)*H*.45))}
 g.font='20px Consolas';for(const [mt,lab] of marks){const x=mt/(n/SR)*W;g.fillStyle='#006f78';g.fillRect(x,0,2,H);g.fillText(lab,x+5,22)}
 const x=t/(n/SR)*W;g.fillStyle='#1a2224';g.fillRect(x-1,0,2,H)
 $('tmark').textContent=marks.length&&marks.length<3?marks.map(m=>m[1]+' '+fmt(m[0])).join(' · '):''
}
$('wave').onclick=e=>{const r=e.target.getBoundingClientRect();play((e.clientX-r.left)/r.width*mix.length/SR)}
// ---- interface
function ui(){
 $$('#acts button').forEach(b=>b.classList.toggle('on',b.dataset.a===st.act))
 $$('#props button').forEach(b=>b.classList.toggle('on',b.dataset.p===st.prop))
 $$('#mats button').forEach(b=>b.classList.toggle('on',b.dataset.m===st.mat))
 $$('#iso button').forEach(b=>b.classList.toggle('on',b.dataset.i===st.iso))
 $('pdesc').textContent=PROPS[st.prop]+(st.act==='recarga'?' A recarga é a mesma em todas.':'')
 $('speed').textContent=st.speed===1?'1×':'0,5×';$('loop').classList.toggle('on',st.loop);$('mute').textContent=st.muted?'Mudo':'Som';$('eq').checked=st.eq
 history.replaceState(null,'','#'+['deserthawk',st.act,st.prop,st.mat].join('/'))
}
MATS.forEach(([k,l,f,prov])=>{const b=document.createElement('button');b.dataset.m=k;b.textContent=l;if(prov){b.title='Provisório: derivado por filtragem';b.classList.add('ref')}$('mats').appendChild(b)})
const set=(k,v,go=true)=>{st[k]=v;build();if(go)play(0)}
$$('#acts button').forEach(b=>b.onclick=()=>set('act',b.dataset.a))
$$('#props button').forEach(b=>b.onclick=()=>set('prop',b.dataset.p))
$$('#mats button').forEach(b=>b.onclick=()=>{st.mat=b.dataset.m;if(st.act!=='disparo'&&st.act!=='sequencia')st.act='disparo';build();play(0)})
$$('#iso button').forEach(b=>b.onclick=()=>set('iso',b.dataset.i))
$('go').onclick=()=>playing?halt():play(0)
$('stopa').onclick=()=>{halt();drawWave(0);window.restFrame()}
$('loop').onclick=()=>{st.loop=!st.loop;ui()}
$('speed').onclick=()=>{st.speed=st.speed===1?.5:1;ui();if(playing)play(0)}
$('vol').oninput=e=>{st.vol=+e.target.value;if(gainNode)gainNode.gain.value=st.muted?0:st.vol}
$('mute').onclick=()=>{st.muted=!st.muted;if(gainNode)gainNode.gain.value=st.muted?0:st.vol;ui()}
$('eq').onchange=e=>set('eq',e.target.checked,false)
window.onkeydown=e=>{
 if(e.ctrlKey||e.metaKey||e.altKey||e.target.closest('input'))return
 if(window.galleryKey&&window.galleryKey(e))return
 const k=e.key.toLowerCase(),acts={f:'disparo',v:'vazio',r:'recarga',s:'sequencia'},props=['px9s','direto','cinema','ancora','cais','trovao','anterior']
 if(acts[k])return set('act',acts[k])
 if(/^[0-6]$/.test(k))return set('prop',props[+k])
 if(k===' '&&!e.target.closest('button,a')){e.preventDefault();return playing?halt():play(0)}
 if(k==='l'){st.loop=!st.loop;ui()}
 if(k==='m')$('mute').click()
 if(k==='e')set('eq',!st.eq,false)
 if(k==='+'||k==='-'){st.speed=k==='-'?.5:1;ui()}
}
{const h=location.hash.slice(1).split('/');if(SEQ[h[1]]||h[1]==='sequencia')st.act=h[1];if(PROPS[h[2]])st.prop=h[2];if(MATS.some(m=>m[0]===h[3]))st.mat=h[3]}
boot()
