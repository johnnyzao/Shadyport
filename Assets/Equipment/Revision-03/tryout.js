const get=id=>items.find(o=>o.id===id)
const fmt=n=>n.toLocaleString('pt-PT',{maximumFractionDigits:2})
const lab=$('testlab')
const presets={
 ladrao:['bica','shift',{bandage:1,teapot:1,navigator:1}],
 policia:['ripple','capstan',{phone:1,aid:1,jack:1,bandage:1}],
 civil:['spin','fishmarket',{can:1,bandage:1,jack:1,phone:1,navigator:1}],
 limpar:['','',{}]
}
let stock={},ticker
function initPack(k){
 const [p,v,n]=presets[k];$('pack').value=p;$('vest').value=v;stock={...n};calc()
}
for(const [id,cat] of [['pack','Mochilas'],['vest','Coletes']]){
 $(id).add(new Option(id==='pack'?'Sem mochila · 2 espaços':'Sem colete',''))
 for(const o of items.filter(x=>x.categoria===cat))$(id).add(new Option(o.nome+' · '+o.efeito,o.id))
 $(id).onchange=calc
}
const portable=items.slice(10).filter(o=>o.fase!=="Em reserva")
for(const obj of portable){
 const row=document.createElement('div')
 row.className='thing'
 row.innerHTML='<img alt=""><div><b>'+obj.nome+'</b><span></span></div><button aria-label="Retirar '+obj.nome+'">−</button><output>0</output><button aria-label="Adicionar '+obj.nome+'">+</button>'
 row.firstChild.src=imagePath(obj,defaultFrame)
 row.id='qty-'+obj.id
 row.querySelectorAll('button').forEach((el,i)=>el.onclick=()=>{
 stock[obj.id]=Math.max(0,(stock[obj.id]||0)+(i?1:-1));calc()
 })
 $('bag').append(row)
}
function calc(){
 const pack=get($('pack').value), vest=get($('vest').value)
 $('wearHint').textContent=vest?('Vestir '+vest.nome+' · '+vest.movimento.toLowerCase()+'. A regra diz respeito a vestir o colete, não a usá-lo depois.'):'Sem colete equipado.'
 const cap=(pack?.v||2)+(vest?.v||0)
 const spent=portable.reduce((s,o)=>s+(stock[o.id]||0)*o.v,0)-((pack?.id==='workshop'&&stock.jack)?2:0)
 const over=spent>cap
 $('space').innerHTML='<b>'+spent+' / '+cap+' espaços</b><span>'+(over?'Retira '+(spent-cap)+' para caber':spent===cap?'Carga completa':(cap-spent)+' livres')+'</span>'
 $('space').classList.toggle('over',over)
 $('blocks').innerHTML=Array.from({length:Math.max(cap,spent)},(_,i)=>'<i class="'+(i>=cap?'excess':i<spent?'filled':'')+'"></i>').join('')
 const fast=vest?.id==='shift'?2:pack?.id==='bica'?1:0
 $('trade').textContent=[pack?.id==='workshop'?'Primeira Estiva por 1 espaço.':'',fast?'Dobras rápidas disponíveis nesta carga × '+Math.min(fast,stock.bandage||0)+'.':'',pack?.id==='ripple'&&spent>6?'Carga pesada. +0,5 s por consumível fora dos bolsos rápidos.':'',vest?.id==='fishmarket'?'+1 espaço da Lota.':''].filter(Boolean).join(' ')||'A raridade não determina a capacidade.'
 for(const o of portable){
 const row=$('qty-'+o.id),n=stock[o.id]||0,cost=o.id==='jack'&&pack?.id==='workshop'&&!n?1:o.v
 row.querySelector('span').textContent=o.id==='jack'&&pack?.id==='workshop'&&n?'Próxima · 3 espaços':cost+(cost===1?' espaço':' espaços')
 row.querySelector('output').value=n
 const [less,more]=row.querySelectorAll('button')
 less.disabled=n===0; more.disabled=spent+cost>cap
 row.classList.toggle('kept',n>0)
 }
}
document.querySelectorAll('[data-role]').forEach(b=>b.onclick=()=>initPack(b.dataset.role))
function measure(label,n,total,detail,value){
 return '<div class="measure"><div class="flexlab"><b>'+label+'</b><strong>'+value+'</strong></div><div class="line"><i style="width:'+Math.min(100,n/total*100)+'%"></i></div><span>'+detail+'</span></div>'
}
function heal(){
 const hp=+$('life').value,cut=$('hit').checked
 $('lifeValue').textContent=hp+' / 100'
 if($('walktest').checked){
 $('treat').innerHTML=measure('Aplicação bloqueada',hp,100,'Dobra, Conserva e Posto 9 ficam na mochila.',hp+' de vida')
 $('heals').textContent='Nenhuma das três curas atuais é épica ou lendária. Tens de parar para as usar. O efeito gradual da Conserva já aberta continua durante a marcha.'
 return
 }
 const one=Math.min(hp+15,100),three=Math.min(hp+(cut?15:45),100)
 const band=Math.ceil((100-hp)/15)
 $('treat').innerHTML=[['Dobra',one,'1 espaço · 2 s · uma aplicação'],['3 Dobras',three,cut?'1 aplicada e 2 guardadas':'3 espaços · até 6 s, uma de cada vez'],['Posto 9',cut?hp:100,cut?'Interrompido · conservas o kit':'3 espaços · 5 s parado · uma aplicação'],['Conserva',Math.min(100,hp+(cut?5:30)),cut?'Primeira dose recebida · lata gasta':'1 espaço · +5 a cada 2 s durante 12 s']].map(([label,n,sub])=>measure(label,n,100,sub,n+' de vida')).join('')
 $('heals').innerHTML='<b>Esperar ou tratar?</b> Hoje, a pé e sem novo dano, voltas aos 100 em cerca de '+fmt(4+(Math.ceil((100-hp)/5)-1)*.25)+' s. Testaria a regeneração gratuita só até 30. Com '+hp+' de vida e sem regeneração, precisas de '+band+(band===1?' ligadura':' ligaduras')+' ou de um kit para chegar aos 100 com cura direta. Tempos base, sem colete.'
}
$('life').oninput=heal;$('hit').onchange=heal;$('walktest').onchange=heal
function race(){
 const t=+$('timer').value,normal=t*8.6,extra=Math.min(t,15)*8.6*.08
 $('seconds').textContent=t+' s'
 $('distances').innerHTML=measure('Sem café',normal,270,'8,60 m/s',fmt(normal)+' m')+measure('Meia-noite',normal+extra,270,t<15?'Impulso ativo':'Impulso terminado',fmt(normal+extra)+' m')+'<h3>+'+fmt(extra)+' m de vantagem</h3>'
}
function pauseRace(){clearInterval(ticker);ticker=null;$('race').textContent='Reproduzir'}
$('race').onclick=()=>{
 if(ticker)return pauseRace()
 $('timer').value=0;race();$('race').textContent='Pausa'
 ticker=setInterval(()=>{$('timer').stepUp();race();if(+$('timer').value===30)pauseRace()},1000)
}
$('resetRace').onclick=()=>{pauseRace();$('timer').value=15;race()}
$('timer').oninput=()=>{pauseRace();race()}
function ferry(){
 const both=$('public').checked,guide=$('assist').checked,radio=$('voice').checked
 $('sharing').innerHTML=[['Tu',both||guide?'Mapa, seta e distância até ao cais.':'Mapa da Baía. Tens de reconhecer a entrada do cais.'],['Colega sem Norteiro',both?'Mapa, seta e distância.':radio&&guide?'Mapa e as tuas instruções por voz. A seta fica contigo.':'Mapa, sem seta pessoal.'],['Outros jogadores',both?'A mesma seta pública. Não veem a tua localização.':'Mapa da Baía. Não recebem o teu rumo nem ouvem o canal.']].map(([name,value])=>'<p><b>'+name+'</b> '+value+'</p>').join('')
}
for(const k of ['assist','voice','public'])$(k).onchange=ferry
function tab(name){
 pauseRace()
 document.querySelectorAll('[data-tab]').forEach(b=>{
 const show=b.dataset.tab===name
 $(b.dataset.tab).hidden=!show;b.setAttribute('aria-pressed',String(show))
 })
 $('labzone').scrollTop=0
}
document.querySelectorAll('[data-tab]').forEach(b=>b.onclick=()=>tab(b.dataset.tab))
function tryIt(id){
 stop()
 const selected=get(id)
 if(selected?.categoria==='Mochilas'){$('pack').value=id;calc()}
 if(selected?.categoria==='Coletes'){$('vest').value=id;calc()}
 tab(['bandage','can','aid'].includes(id)?'vida':['teapot','jug'].includes(id)?'corrida':['navigator','phone'].includes(id)?'ferry':'carga')
 lab.showModal()
}
$('demo').onclick=()=>tryIt(items[index].id)
$('packLab').onclick=()=>tryIt('')
$('sair').onclick=()=>lab.close()
lab.onclose=pauseRace
lab.addEventListener('keydown',e=>e.stopPropagation())
initPack('ladrao');heal();race();ferry()

