import * as T from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { RoundedBoxGeometry } from 'three/addons/geometries/RoundedBoxGeometry.js';
const $=q=>document.querySelector(q), el=$('#view'), canvas=$('canvas'), name=i=>['Duarte','Leonor'][i];
const scene=new T.Scene(), camera=new T.PerspectiveCamera(29,1,.01,25), renderer=new T.WebGLRenderer({canvas,antialias:true,alpha:true});
renderer.setPixelRatio(Math.min(1.75,Math.max(1.35,devicePixelRatio)));
renderer.shadowMap.enabled=true;renderer.shadowMap.type=T.PCFSoftShadowMap;
scene.background=null;
const reduced=matchMedia('(prefers-reduced-motion: reduce)').matches;
const amb=new T.HemisphereLight(0xfff8ec,0xd3d9e3,1.4);scene.add(amb)
const sun=new T.DirectionalLight(0xfff4e3,2.15);sun.position.set(-2.2,3.8,3);sun.castShadow=true;sun.shadow.mapSize.set(1024,1024);Object.assign(sun.shadow.camera,{top:2.8,bottom:-2,left:-2.2,right:2.2,near:.2,far:12});sun.shadow.normalBias=.006;sun.shadow.bias=-.0002;scene.add(sun)
const edge=new T.DirectionalLight(0xbdeaff,1.75);edge.position.set(1,2,-1);scene.add(edge)
const geom=new Map(),paint=new Map();
function piece(on,k,x,y,z,w,h,d,c,rot=0){
 if(!geom.has(k))geom.set(k,k==='oval'?new T.SphereGeometry(.5,32,20):k==='disc'?new T.CylinderGeometry(.5,.5,1,64):k==='box'?new T.BoxGeometry():new RoundedBoxGeometry(1,1,1,4,.12))
 if(!paint.has(c))paint.set(c,new T.MeshStandardMaterial({color:c,roughness:.83}))
 const m=new T.Mesh(geom.get(k),paint.get(c));m.position.set(x,y,z);m.scale.set(w,h,d);m.rotation.z=rot;m.castShadow=on!==scene;m.receiveShadow=true;on.add(m);return m
}
const fill=new T.DirectionalLight(0xe4f0ff,1.05);fill.position.set(.9,1.3,3.8);scene.add(fill)
const avatar=new T.Group();scene.add(avatar)
const clothes=new T.Group();avatar.add(clothes)
const labels=['Roupa','Cabeça','Extras','Mochilas','Luvas','Calçado'],faces=['Olhos','Pele','Sobrancelhas','Cabelo']
const names=[['Original','Maré Alta','Farol','Oficina','Mercado','Travessia'],['Sem adereço','Boné Docamar','Capacete','Capuz da Doca','Gorro da lota','Viseira','Integral'],['Sem acessório','Rádio do cais','Auscultadores','Ferramentas','Óculos','Carteira da lota','Cruz do cais'],['Sem mochila','Saco estanque','Ferramentas','Estafeta','Tiracolo','Lona'],['Petróleo','Menta','Couro','Coral','Marfim','Ardósia'],['Original','Petróleo','Caramelo','Telha','Marfim','Ardósia'],['Original','Avelã','Verde','Azul','Cinza','Mel'],['Original','Marfim','Areia','Rosado','Mel claro','Porcelana'],...Array(2).fill(['Original','Louro cinza','Castanho','Cobre','Louro','Grisalho'])]
const colors=['5f6c5d 387686 b35842 45646a 7e8262 858097','','','','365566 55998b a16548 cb6959 eaddc6 596479','504337 245764 b97748 b45542 eee0bc 4f596c','73989b 94734a 579677 689cd1 7e8996 bd945a','f0b798 f8d5b6 e9bd98 f1aea2 dfa684 fadecf','855739 b5a483 654032 b55b38 daac60 a8a3a1','855739 b5a483 654032 b55b38 daac60 a8a3a1'].map(x=>x.split(' ').map(a=>'#'+a));
const presets=[[1,1,1,1,0],[2,2,4,5,3],[3,4,3,2,2]],titles=['Maré Alta','Vigia do Farol','Turno da Oficina']
colors[6]='564236 966B45 697A54 507495 89969C C6A465'.split(' ').map(v=>'#'+v)
colors[8]=colors[9]='392920 B5A483 654032 B55B38 DAAC60 A8A3A1 ECE2D6 CBC6BD 89817B 5D534E D1BA90 BC8953 94613D 724F38 AB6D42 824D2D 492E27 352522 241C1F 99533A 853D32 672F34 5E3443 423045 598070 436765 3E596B 41476D 605073 773F62'.split(' ').map(v=>'#'+v)
const pigment=[6,7,5,8,9,0,10,1,4,11,12,13,14,15,2,16,17,18,3,19,20,21,22,23,24,25,26,27,28,29]
const zero=()=>[...Array(10).fill(0),5]
let id=0,mode=1,cat=10,draft=zero(),saved=[zero(),zero()],undo=[],last='',model,rotation=.30,zoom=1,spin=false,anim=false,loadId=0
const cache=[],materials={},key='Shadyport.Bruma.Retrato.01'
try{const m=JSON.parse(localStorage.getItem(key));if(m&&m.saved.length===2&&m.saved.every(row=>row.length===11&&row.every((v,i)=>Number.isInteger(v)&&v>=0&&v<([6,7,7,6,6,6,6,6,30,30,8][i])))){saved=m.saved;id=m.id?1:0;draft=[...saved[id]]}}catch{}
const dirty=()=>draft.some((v,i)=>v!==saved[id][i])
const text=s=>$('#status').textContent=s
const changed=fn=>{const prev=[...draft];fn();if(prev.some((v,i)=>v!==draft[i])){undo.push(prev);if(undo.length>24)undo.shift()}paintUI();outfit()}
function focus(){rotation=(mode===0&&cat===3)?Math.PI-.37:cat===5?.55:mode===1?.105:.25;zoom=1}
const group=i=>{mode=i<2?1:i===4?2:0;cat=[10,9,0,1,0][i];focus();paintUI();outfit()}
const select=i=>{cat=i;mode=i>=6?1:0;focus();paintUI();outfit()}
async function switchTo(i){
 if(dirty()&&i!==id){text('Guarda ou cancela antes de mudar');return}
 id=i;draft=[...saved[i]];undo=[];focus();paintUI()
 const request=++loadId;$('#load').hidden=false
 if(!cache[i]){
  const packed=Uint8Array.from(atob(window.shadyportMeshes[i]),s=>s.charCodeAt(0))
  const stream=new Uint8Array(await new Response(new Blob([packed]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer())
  const glb=new Uint8Array(stream.length)
  let t=0
  for(let b=0;b<4;b++)for(let j=b;j<stream.length;j+=4)glb[j]=stream[t++]
  const {scene:character}=await new GLTFLoader().parseAsync(glb.buffer,'')
  character.updateMatrixWorld(true)
  for(const [side,sign] of [['l',-1],['r',1]]){
    const b=character.getObjectByName('upperarm_'+side)
    if(!b)continue
    const parent=b.parent.getWorldQuaternion(new T.Quaternion()),q=new T.Quaternion().setFromAxisAngle(new T.Vector3(0,0,1),sign*.43)
    b.quaternion.premultiply(parent.clone().invert().multiply(q).multiply(parent))
  }
  cache[i]=character
 }
 if(request!==loadId)return
 if(model)avatar.remove(model)
 model=cache[i];avatar.add(model)
 model.traverse(o=>{if(o.isMesh){o.castShadow=true;o.receiveShadow=true;const m=o.material;materials[m.name.split('_').at(-1)]=m;m.roughness=.83;
 if(m.name.endsWith('Coat')){
  m.onBeforeCompile=shader=>{
   shader.fragmentShader=shader.fragmentShader.replace('#include <map_fragment>',`
    vec4 texel=texture2D(map,vMapUv);
    float amount=clamp((texel.b-texel.r-0.031)*14.0,0.0,1.0);
    diffuseColor=vec4(texel.rgb*mix(vec3(1.),diffuseColor.rgb,amount),texel.a);
   `)
  }
 }
 if(m.name.endsWith('Lash')){m.transparent=true;m.opacity=.6;m.depthWrite=false;m.alphaTest=.09;return}if(m.transparent){m.alphaTest=.26;m.transparent=false;m.depthWrite=true} }})
 outfit();$('#load').hidden=true
}
function outfit(){
 if(!model)return
 model.traverse(o=>{
  if(!o.morphTargetDictionary)return
  for(const [key,i] of Object.entries(o.morphTargetDictionary)){
   if(key.startsWith('Rosto'))o.morphTargetInfluences[i]=Number(Number(key.slice(-2))===draft[10]+1)
  }
 })
 const c=s=>new T.Color(s)
 for(const [k,n] of Object.entries({Coat:0,Gloves:4,Shoes:5,Eyes:6,Skin:7,Brow:8,Hair:9})){
  const m=materials[k],v=draft[n];if(!m)continue
  if(k==='Gloves'){m.color.set(colors[n][v]);continue}
  m.color.set(0xffffff)
  if(!v){
   if(k==='Skin')m.color.setRGB(1.18,1.62,1.83)
   if(k==='Coat')m.color.setRGB(1.18,1.34,1.42)
   if(k==='Eyes')m.color.setRGB(1.15,.88,.72)
   continue
  }
  const to=c(colors[n][v])
  if(n===0){const from=c(id?'#33717d':'#207a8c');m.color.setRGB(to.r/from.r,to.g/from.g,to.b/from.b)}
  else if(n===5){const from=c(id?'#4a3d38':'#504337');m.color.setRGB(to.r/from.r,to.g/from.g,to.b/from.b)}
  else if(n===7)m.color.copy(to.multiply(c('#fffcfc'))).multiply(new T.Color(1.46,2.31,3.54))
  else if(n===6)m.color.copy(to).multiplyScalar(1.65).addScalar(.22)
  else m.color.copy(to).multiply(new T.Color(8.6,12.7,15.3)).addScalar(.04)
 }
 clothes.clear()
 const add=(...args)=>piece(clothes,...args)
 const hat=mode===1?0:draft[1],a=mode===1||([2,4].includes(draft[2])&&hat===6)?0:draft[2],bag=mode===1?0:draft[3],top=id?1.762:1.775,navy=0x20303d,cream=0xffe4bd
 if(materials.Hair)materials.Hair.visible=!hat||hat===5
 if(hat){
  const tone=[0,0x367693,0xdb9844,0x245d72,0xaf5837,0xe6b46d,cream][hat]
  if(hat!==5)add('oval',0,top-.037,-.005,.217,hat===3?.265:.175,.252,tone)
  if(hat===6){add('oval',0,top-.092,0,.269,.342,.305,cream);add('case',0,top-.112,.09,.26,.127,.17,navy);add('case',0,top-.18,.055,.266,.103,.25,0x245569);add('box',0,top-.087,.177,.17,.008,.007,0x93d8d0)}
  else {add('disc',0,top-.065,0,.221,hat===4?.045:.024,.245,hat===4?0x883b22:tone)
    if(hat===1||hat===5)add('oval',0,top-.065,.12,.207,.019,.176,tone)
    if(hat===2){add('case',0,top-.03,.123,.082,.054,.04,navy);add('oval',0,top-.03,.147,.044,.044,.01,cream)}
    if(hat===3)for(let s of [-1,1])add('oval',s*.095,top-.125,.008,.052,.203,.17,tone)
    if([1,4].includes(hat))add('case',0,top-.044,.124,.047,.024,.009,cream)
  }
 }
 if(a===1){add('case',-.136,1.36,.15,.07,.118,.043,navy);add('case',-.136,1.387,.175,.05,.024,.008,0x79c6ab);add('disc',-.15,1.45,.15,.009,.093,.009,navy)}
 if(a===2){for(const s of [-1,1]){add('oval',s*.11,top-.126,0,.055,.118,.092,navy);add('oval',s*.138,top-.126,0,.021,.082,.071,0x65777e);add('case',s*.099,top-.039,0,.017,.127,.036,navy,s*.42)}add('case',0,top+.021,0,.161,.014,.036,navy)}
 if(a===3||a===5){const x=a===3?.145:-.145;add('case',x,.965,.13,.109,.154,.073,0x885136);add('case',x,1.003,.168,.104,.062,.015,0xb87548);add('case',x,.99,.179,.023,.023,.009,cream)}
 if(a===4){add('case',0,top-.121,.106,.183,.053,.055,navy);for(let s of [-1,1]){add('oval',s*.043,top-.121,.138,.074,.039,.013,0x5d8495);add('case',s*.086,top-.113,.046,.008,.016,.143,navy)}}
 if(a===6){for(let s of [-1,1])add('case',s*.04,1.442,.159,.005,.157,.007,0x986949,s*-.56);add('case',0,1.344,.161,.016,.069,.01,cream);add('case',0,1.361,.161,.05,.013,.01,cream)}
 if(bag){
  const tone=[0,0xbd6452,0x526372,0x356993,0xb5804c,0x6e714d][bag],x=bag===4?.08:0,y=bag===4?1.071:1.265
  add('case',x,y,-.211,.327,bag===4?.232:.398,.18,tone)
  add('case',x,y-.062,-.309,.27,.15,.059,navy);add('case',x,y-.034,-.342,.19,.012,.008,cream)
  if(bag===4)add('case',0,1.261,.16,.04,.54,.02,navy,.737)
  else for(let s of [-1,1]){add('case',s*.138,1.332,.138,.042,.32,.022,navy);add('case',s*.138,1.483,0,.047,.038,.3,navy);add('case',s*.138,1.307,.158,.048,.036,.012,0x99978f);add('case',s*.102,y,-.335,.029,.333,.019,navy)}
 }
}
const pic=(slot,v)=>{
 const j=!v&&[1,2,3].includes(slot)?56:(slot===0&&id?48:slot*8)+v-([1,2,3].includes(slot)?1:0)
 return '<span class="pic" style="background-position:'+((j%8)*100/7)+'% '+(Math.floor(j/8)*100/7)+'%"></span>'
}
const sections=['Rosto','Cabelo','Vestuário','Acessórios','Conjuntos']
function button(host,html,caption,picked,fn){
 const b=document.createElement('button')
 b.innerHTML=html;b.setAttribute('aria-label',caption);b.setAttribute('aria-pressed',String(picked))
 if(picked)b.classList.add('on')
 b.onclick=()=>fn();host.appendChild(b);return b
}
const icon=i=>'<i style="--pos:'+i*100/7+'%"></i>'
const clear=q=>{const host=$(q);host.replaceChildren();return host}
function paintUI(){
 const g=mode===2?4:mode===1?(cat===9?1:0):cat>=1&&cat<=3?3:2
 $('h1').textContent=sections[g];$('#editor').dataset.section=g
 $('#name').textContent=name(id)
 const nav=clear('nav'),pair=clear('#personas'),tiles=clear('#tiles'),plate=clear('#palette'),parts=clear('#parts')
 sections.forEach((v,i)=>button(nav,icon(i),v,i===g,()=>group(i)))
 for(const i of [1,0])button(pair,icon(i?6:5),name(i),i===id,()=>{if(id!==i)switchTo(i)})
 $('#undo').disabled=!undo.length
 $('#items').hidden=g===1
 plate.hidden=g>1;parts.hidden=mode!==0;$('#piece').hidden=mode!==0
 tiles.className=mode===2?'sets':mode===0?'clothes':''
 if(g===0){
  for(let i=0;i<8;i++){
   const content='<span class="portrait" style="--x:'+i*100/7+'%;--y:'+id*100+'%"></span>'
   button(tiles,content,'Rosto '+(i+1),draft[10]===i,()=>changed(()=>draft[10]=i))
  }
 }
 if(mode===1){
  for(const [field,title] of (g===1?[[9,'Cor do cabelo']]:[[7,'Pele'],[6,'Olhos'],[8,'Sobrancelhas']])){
   const wrap=document.createElement('section')
   wrap.innerHTML='<h2>'+title+'</h2><div class="swatches"></div>';plate.appendChild(wrap)
   const area=wrap.lastChild
   for(const j of (field>7?pigment:[0,1,2,3,4,5])){
    const b=button(area,'',title+' · '+(j+1),draft[field]===j,()=>changed(()=>draft[field]=j))
    b.style.setProperty('--color',colors[field][j])
   }
  }
 }else if(mode===2){
  presets.forEach((p,i)=>button(tiles,'<b>'+titles[i]+'</b>'+p.map((v,j)=>pic(j,v)).join(''),titles[i],p.every((v,i)=>draft[i]===v),()=>changed(()=>draft.splice(0,5,...p))))
 }else{
  for(const a of g===2?[0,4,5]:[1,2,3])button(parts,labels[a],labels[a],cat===a,()=>select(a))
  const indices=cat===1||cat===2?[1,2,3,4,5,6]:cat===3?[1,2,3,4,5,0]:[0,1,2,3,4,5]
  for(const v of indices)button(tiles,pic(cat,v),names[cat][v],draft[cat]===v,()=>changed(()=>{draft[cat]=g===3&&draft[cat]===v?0:v}))
  $('#piece span').textContent=names[cat][draft[cat]]
  $('#remove').hidden=!draft[cat];$('#remove').textContent=g===3?'Retirar':'Repor original'
 }
 text(dirty()?'Alterações por guardar':'')
}
$('#undo').onclick=()=>{if(!undo.length)return;draft=undo.pop();paintUI();outfit()}
$('#remove').onclick=()=>changed(()=>draft[cat]=0)
$('#clear').onclick=()=>changed(()=>{if(mode===1) draft.splice(6,5,...zero().slice(6));else draft.fill(0,0,6)})
$('#cancel').onclick=()=>{draft=[...saved[id]];undo=[];group(0);text('Alterações canceladas')}
$('#save').onclick=()=>{saved[id]=[...draft];undo=[];paintUI();try{localStorage.setItem(key,JSON.stringify({id,saved}));text('Guardado neste navegador')}catch{text('Guardado nesta sessão')}}
$('#spin').onclick=()=>{spin=!spin;$('#spin').classList.toggle('active',spin);$('#spin').textContent=spin?'Parar':'Rodar'}
$('#animate').onclick=()=>{anim=!anim;$('#animate').classList.toggle('active',anim);$('#animate').textContent=anim?'Pausar':'Animar'}
let prevX=0
canvas.onpointerdown=e=>{canvas.setPointerCapture(e.pointerId);prevX=e.clientX;if(spin)$('#spin').click()}
canvas.onpointermove=e=>{if(canvas.hasPointerCapture(e.pointerId)){rotation+=(e.clientX-prevX)*.013;prevX=e.clientX}}
canvas.onwheel=e=>{e.preventDefault();zoom=T.MathUtils.clamp(zoom*Math.exp(e.deltaY*.0008),.54,1.4)}
canvas.ondblclick=focus
document.addEventListener('keydown',e=>{
 if(e.ctrlKey||e.altKey||e.metaKey||e.target.tagName==='BUTTON'&&['Enter',' '].includes(e.key))return
 const fn={c:()=>group(4),PageUp:()=>switchTo(1-id),PageDown:()=>switchTo(1-id),Escape:()=>$('#cancel').click(),Enter:()=>$('#save').click(),z:()=>$('#undo').click(),r:focus,' ':()=>$('#animate').click(),ArrowRight:()=>next(1),ArrowLeft:()=>next(-1),ArrowUp:()=>category(-1),ArrowDown:()=>category(1)}
 function next(s){const o=Array.from($('#tiles').children),i=o.findIndex(b=>b.classList.contains('on'));o[i<0?0:(i+o.length+s)%o.length].click()}
 function category(s){const o=Array.from($('nav').children),i=o.findIndex(b=>b.classList.contains('on'));if(o.length)o[(i+o.length+s)%o.length].click()}
 if(fn[e.key]){e.preventDefault();fn[e.key]()}
})
const resize=()=>{let w=el.clientWidth,h=el.clientHeight;camera.aspect=w/h;camera.updateProjectionMatrix();renderer.setSize(w,h,false)}
new ResizeObserver(resize).observe(el);resize()
let y=1.536,d=1.34,ang=.105,lastTick=0
function draw(t){
 requestAnimationFrame(draw)
 const dt=Math.min(.05,(t-lastTick)*.001);lastTick=t
 if(spin)rotation+=dt*.79
 const [ty,td]=mode===2?[.794,4.92]:mode===1?[1.536,1.325]:[[.794,4.92],[1.53,1.72],[1.285,2.52],[1.276,2.32],[.906,2.51],[.23,1.7]][cat]
 const f=reduced?1:1-Math.exp(-dt*16)
 y+=(ty-y)*f;d+=(td*zoom*Math.max(1,(mode===1?.89:.53)/camera.aspect)-d)*f;ang+=Math.atan2(Math.sin(rotation-ang),Math.cos(rotation-ang))*f
 camera.position.set(0,y+.045*d,d);camera.lookAt(0,y,0)
 avatar.rotation.y=ang+(anim?.12*Math.sin(t*.0026):0);avatar.position.y=anim?.008*Math.sin(t*.0036):0
 if(model)for(const [bone,sign] of [['upperarm_l',1],['upperarm_r',-1]]){
  const b=model.getObjectByName(bone)
  if(b){b.userData.neutral??=b.quaternion.clone();b.quaternion.copy(b.userData.neutral);if(anim)b.rotateX(sign*.12*Math.sin(t*.0034))}
 }
 renderer.render(scene,camera)
}
switchTo(id).catch(e=>{console.error(e);text('Falha ao carregar o modelo')});requestAnimationFrame(draw)
