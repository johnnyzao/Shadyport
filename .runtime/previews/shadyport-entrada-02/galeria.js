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
const E=[
 ['duelo','Duelo','Uma moeda ao ar, duas pistolas e um tiro. Rebenta em notas e vira-se para ser o O do nome.','A moeda continua a girar no ar até o jogo estar pronto.',[.1,.95]],
 ['mala','Mala','A mala cai, os fechos saltam e lá dentro está o saque, com a arma em cima.','A mala fica fechada. Os fechos só saltam quando acaba.',[.8,1.3]],
 ['tambor','Tambor','Oito balas entram no tambor. Cada tiro crava uma letra.','Cada bala é um oitavo do carregamento. É a barra de progresso.',[.42,1.6]],
 ['cortina','Cortina','Uma parede de notas tapa o ecrã. Uma bala rasga-a e deixa o nome à vista.','As notas vão tapando o ecrã. Quando o tapam, há tiro.',[.1,1.3]],
 ['arsenal','Arsenal','As sete armas do jogo encaixam à volta da moeda, com maços pelo meio. Roda e rebenta.','Cada arma que encaixa é uma parte do carregamento.',[.34,1.6]],
 ['antes','Antes','A abertura da série 01, com a placa, a bola e a água. Só para comparar.','A água enche a bola.',[1.6,3.7]]]
const F=[
 ['contentor','Contentor','Archivo Black nos títulos, Barlow Condensed nos botões e números, Barlow no texto.','Letra de chapa de porto. Estreita, por isso cabem preços e nomes compridos.',"--t:Archivo;--tw:400;--tl:-.03em;--x:Barlow;--xw:500;--n:BarlowC;--nw:700;--b:BarlowC;--bw:700;--bu:uppercase;--bs:1.2"],
 ['cartaz','Cartaz','Bricolage em tudo. Nos títulos, estreita e muito grossa.','A mais malandra, e mantém a família que o HUD já usa.',"--t:BricV;--tw:800;--ts:75%;--tl:-.02em;--x:BricV;--xw:500;--n:BricV;--nw:700;--b:BricV;--bw:700;--bs:1"],
 ['marcador','Marcador','Barlow Condensed nos títulos e números, Barlow no texto.','A mais rápida de ler. Também a mais parecida com outros jogos de tiros.',"--t:BarlowC;--tw:700;--x:Barlow;--xw:500;--n:BarlowC;--nw:700;--b:BarlowC;--bw:700;--bu:uppercase;--bs:1.2"],
 ['cofre','Cofre','Geist em tudo, do peso normal ao negro.','Limpa e técnica. Faz lembrar software, e aqui assalta-se gente.',"--t:Geist;--tw:900;--tl:-.05em;--x:Geist;--xw:450;--n:Geist;--nw:700;--b:Geist;--bw:650;--bs:1"],
 ['redonda','Redonda','Rethink Sans em tudo.','Simpática. Os algarismos têm todos a mesma largura de origem.',"--t:Rethink;--tw:800;--tl:-.045em;--x:Rethink;--xw:500;--n:Rethink;--nw:700;--b:Rethink;--bw:700;--bs:1"],
 ['atual','Atual','Archivo Black no título, Bricolage no resto. É o que o jogo usa hoje.','Aqui os algarismos ficam por alinhar, para veres os números a saltar.',"--t:Archivo;--tw:400;--tl:-.03em;--x:Bric;--xw:600;--n:Bric;--nw:600;--b:Bric;--bw:600;--bs:1;--num:proportional-nums"]]
const CENAS=[['partida','Partida'],['menu','Menu'],['loja','Loja'],['letras','Alfabeto']],DUR=5.18
let modo='E',iE=0,iF=0,cena='partida',t=0,run=false,vel=1,zoom=1,lenta=false,last=0,video=null
const lista=()=>modo==='E'?E:F,idx=()=>modo==='E'?iE:iF,atual=()=>lista()[idx()]
const bot='font-family:var(--b);font-weight:var(--bw);text-transform:var(--bu,none)'
function cenaHTML(){
 if(cena==='menu')return '<div class="abs foto"></div><div class="abs veu"></div><div class="abs tt" style="left:6cqw;top:8cqw;font-size:6.4cqw">Shadyport</div><div class="abs" style="left:6cqw;top:21cqw;'+bot+';display:grid;gap:1.5cqw"><span style="font-size:calc(2.7cqw*var(--bs));color:#4AD8E8">Mapa</span>'+['Vestuário','Zona de testes','Definições','Sair'].map(x=>'<span style="font-size:calc(1.9cqw*var(--bs))">'+x+'</span>').join('')+'</div><div class="abs sombra" style="left:6cqw;bottom:4cqw;font-size:1.3cqw">Enter confirma. Esc volta atrás.</div>'
 if(cena==='loja')return '<div class="abs tt" style="left:5cqw;top:4cqw;font-size:4cqw">Armas</div><div class="abs nn" style="right:5cqw;top:4.4cqw;font-size:3cqw;color:#FFC81A">12 480 €</div><div class="abs" style="left:5cqw;top:13cqw;display:flex;gap:2.6cqw">'+[['Falésia','Espingarda de precisão. Um tiro, uma explicação ao seguro.','4 750 €'],['Brasa','Pistola silenciada, para trabalhos discretos.','1 120 €'],['Duna','Metralhadora de tambor. Discrição não vem incluída.','6 300 €'],['Salina','Compacta e de alcance médio, com carregador atrás.','3 890 €']].map(a=>'<div class="cart"><img src="armas/'+a[0].normalize('NFD').replace(/[^A-Za-z]/g,'')+'.png" alt=""><span style="font-size:calc(2cqw*var(--bs));'+bot+'">'+a[0]+'</span><i>'+a[1]+'</i><span class="nn">'+a[2]+'</span></div>').join('')+'</div>'
 if(cena==='letras')return '<div class="abs tt" style="left:5cqw;top:5cqw;font-size:7cqw">Shadyport</div><div class="abs tt" style="left:5cqw;top:14cqw;font-size:3.1cqw;line-height:1.2">ABCDEFGHIJKLMNOPQRSTUVWXYZ<br>ÁÂÃÀÇÉÊÍÓÔÕÚ</div><div class="abs nn" style="left:5cqw;top:25cqw;font-size:6cqw">0123456789 €</div><div class="abs" style="left:5cqw;top:34cqw;width:62cqw;font-size:1.9cqw;line-height:1.5">Entrega a mala no cais de carga antes que a polícia feche a ponte. O condutor não faz perguntas, mas cobra à parte.</div><div class="abs" style="left:5cqw;top:43.5cqw;font-size:1.25cqw">Texto pequeno: munições, peso e distância, 12 m, 248 m, 1,4 km</div><div class="abs" style="right:5cqw;top:33cqw;background:#4AD8E8;color:#0C1726;border-radius:.6cqw;padding:1.2cqw 2.4cqw;font-size:calc(2cqw*var(--bs));'+bot+'">Comprar</div>'
 return '<div class="abs foto"></div><div class="abs sombra" style="left:4cqw;top:4cqw"><div style="font-size:calc(2cqw*var(--bs));'+bot+'">Entrega a mala no cais</div><div class="nn" style="font-size:1.8cqw;color:#4AD8E8;margin-top:.8cqw"><span id="dist">248</span> m</div></div><div class="abs nn sombra" style="left:0;right:0;top:19cqw;text-align:center;font-size:7cqw;color:#FFC81A"><span id="saque">0</span> €</div><div class="abs sombra" style="left:0;right:0;top:27cqw;text-align:center;font-size:1.7cqw">Saque na mala</div><div class="abs sombra" style="left:4cqw;bottom:4cqw;display:flex;align-items:baseline;gap:1cqw"><span class="nn" style="font-size:3.6cqw">87</span><span style="font-size:1.4cqw">vida</span></div><div class="abs sombra" style="right:4cqw;bottom:4cqw;text-align:right"><div class="nn" style="font-size:4.4cqw"><span id="bala">30</span><span style="font-size:2.2cqw;opacity:.7"> / 120</span></div><div style="font-size:calc(1.5cqw*var(--bs));margin-top:.6cqw;'+bot+'">Salina</div></div>'
}
function conta(){const g=k=>$(k);if(!g('saque'))return
 const p=(performance.now()/1000)%7,v=Math.round(12480*Math.min(1,p/5));g('saque').textContent=String(v).replace(/\B(?=(\d{3})+$)/g,' ')
 g('bala').textContent=30-Math.floor(p*6)%31;g('dist').textContent=248-Math.floor(p*11)}
function monta(){
 const a=atual(),T=$('tela');video=null
 if(modo==='E'){
  if(a[0]==='antes')T.innerHTML='<svg viewBox="0 0 1280 720"></svg>'
  else{T.innerHTML='<video muted playsinline preload="auto" src="video/'+a[0]+'.mp4"></video>';video=T.firstChild;video.currentTime=Math.min(t,DUR);video.playbackRate=ritmo();if(run)video.play().catch(()=>{});video.onended=()=>{t=DUR;run=false;ui()}}
 }else T.innerHTML='<div class="cena" style="'+a[4]+'">'+cenaHTML()+'</div>'
 $('name').textContent=a[1];$('ideia').textContent=a[2];$('espera').innerHTML=modo==='E'?'<b>Enquanto carrega.</b> '+a[3]:a[3]
 const d=$('download');d.hidden=a[0]==='antes';d.href=modo==='E'?'video/'+a[0]+'.mp4':'Shadyport-Fontes.zip';d.querySelector('span').textContent=modo==='E'?'Vídeo MP4':'Fontes em ZIP'
 history.replaceState(null,'','#'+(modo==='F'?'fontes-':'')+a[0]);ui();pinta()}
const ritmo=()=>{const [a,b]=E[iE][4];return vel*(lenta&&t>=a&&t<b?.25:1)}
function ui(){
 $('tempo').hidden=modo!=='E';$('cenas').hidden=modo!=='F';$('mE').classList.toggle('on',modo==='E');$('mF').classList.toggle('on',modo==='F')
 for(const b of [$('mE'),$('mF')])b.style.cssText='padding:0 14px;'+(b.classList.contains('on')?'background:#1a2224;color:#fff':'')
 $('play').innerHTML=icon(run?'pause':'play');$('vel').textContent=String(vel).replace('.',',')+'×';$('lenta').classList.toggle('on',lenta);$('scale').textContent=Math.round(zoom*100)+'%';$('tela').style.transform='scale('+zoom+')'
 document.querySelectorAll('#cenas button').forEach(b=>b.classList.toggle('on',b.dataset.c===cena));document.querySelectorAll('#rail .item').forEach((b,i)=>b.classList.toggle('on',i===idx()))}
function pinta(){$('linha').value=t;$('seg').textContent=t.toFixed(2).replace('.',',')+' s';if(modo==='E'&&!video)$('tela').firstChild.innerHTML=REF(Math.min(5,t))}
function tick(n){const d=Math.min(.1,(n-last)/1000);last=n
 if(modo==='E'&&run){if(video){t=video.currentTime;const r=ritmo();if(video.playbackRate!==r)video.playbackRate=r}else{t+=d*ritmo();if(t>=DUR){t=DUR;run=false;ui()}}pinta()}
 if(modo==='F'&&cena==='partida')conta();requestAnimationFrame(tick)}
function toca(){if(t>=DUR-.02)vai(0);run=!run;if(video)run?video.play().catch(()=>{}):video.pause();ui()}
function vai(v){t=Math.max(0,Math.min(DUR,v));if(video)video.currentTime=t;pinta()}
function repete(){vai(0);run=true;if(video)video.play().catch(()=>{});ui()}
function select(i){const n=lista().length;i=(i+n)%n;modo==='E'?iE=i:iF=i;monta();if(modo==='E')repete()}
let nm=0
const mini=a=>modo==='E'?(a[0]==='antes'?'<svg viewBox="0 0 1280 720" style="width:100%;height:100%">'+REF(2.9).replace(/(id="|url\(#)/g,'$1m'+(++nm))+'</svg>':'<img src="mini/'+a[0]+'.jpg" alt="">'):'<div style="'+a[4]+'"><div class="aa tt">Shadyport</div></div>'
function faixa(){$('rail').innerHTML='';$('grid').innerHTML='';lista().forEach((a,i)=>{for(const g of [$('rail'),$('grid')]){const b=document.createElement('button');b.className='item'+(i===5?' ref':'');b.innerHTML='<div class="thumb">'+mini(a)+'</div><span>'+a[1]+'<small>'+(i===5?(modo==='E'?'Série 01':'Jogo'):'0'+(i+1))+'</small></span>'+(g.id==='grid'?'<p>'+a[2]+'</p>':'');b.onclick=()=>{colecao(false);select(i)};g.append(b)}})}
function colecao(v){$('viewer').hidden=$('rail').hidden=v;$('collection').hidden=!v;$('one').classList.toggle('on',!v);$('all').classList.toggle('on',v);if(v&&video){video.pause();run=false;ui()}}
function muda(m){modo=m;run=false;faixa();monta();if(m==='E')repete()}
CENAS.forEach(c=>{const b=document.createElement('button');b.textContent=c[1];b.dataset.c=c[0];b.onclick=()=>{cena=c[0];monta()};$('cenas').append(b)})
const aumenta=d=>{zoom=Math.max(.5,Math.min(2.5,zoom+d));ui()}
const expande=()=>{document.body.classList.toggle('full')}
$('mE').onclick=()=>muda('E');$('mF').onclick=()=>muda('F');$('one').onclick=()=>colecao(false);$('all').onclick=()=>colecao(true)
$('prev').onclick=()=>select(idx()-1);$('next').onclick=()=>select(idx()+1);$('play').onclick=toca;$('rep').onclick=repete
$('linha').oninput=e=>{run=false;if(video)video.pause();vai(+e.target.value);ui()}
$('vel').onclick=()=>{vel={1:.5,.5:.25,.25:1}[vel];if(video)video.playbackRate=ritmo();ui()};$('lenta').onclick=()=>{lenta=!lenta;repete()}
$('minus').onclick=()=>aumenta(-.1);$('plus').onclick=()=>aumenta(.1);$('scale').onclick=()=>{zoom=1;ui()};$('full').onclick=expande
addEventListener('keydown',e=>{if(e.ctrlKey||e.metaKey||e.altKey||e.target.tagName==='INPUT'||!$('collection').hidden)return
 const k=e.key.toLowerCase();if(k==='arrowleft')select(idx()-1);else if(k==='arrowright')select(idx()+1);else if(k==='f')expande();else if(k==='escape')document.body.classList.remove('full')
 else if(modo==='E'&&k===' '){e.preventDefault();toca()}else if(modo==='E'&&k==='r')repete();else if(modo==='E'&&k==='e')$('lenta').click();else return;if(k!==' ')e.target.blur?.()})
function rota(){const h=location.hash.slice(1),f=h.startsWith('fontes-'),i=(f?F:E).findIndex(a=>a[0]===h.replace('fontes-',''));modo=f?'F':'E';if(i>=0)f?iF=i:iE=i;faixa();monta();if(!f)repete()}
addEventListener('hashchange',rota);rota();requestAnimationFrame(tick)
