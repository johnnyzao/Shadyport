const canvas=document.getElementById('screen'),stage=document.getElementById('stage'),seek=document.getElementById('seek');let zoom=1,yaw=-.48,pitch=.12,t=0,playing=true,variant=0,walk=1,previous=0;const $=id=>document.getElementById(id)
const shapes={
 replay:'M3 11a9 9 0 1 1 3 8M3 4v7h7',back:'M21 12H3m7-7-7 7 7 7',
 box:'M12 2 2.8 7v10l9.2 5 9.2-5V7L12 2ZM3 7l9 5 9-5M12 12v10M7.5 4.5l9 5',
 grid:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z',
 down:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',left:'M15 5l-7 7 7 7',right:'M9 5l7 7-7 7',
 play:'M6 4v16l13-8Z',pause:'M8 5v14m8 0V5',minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 full:'M3 9V3h6m6 0h6v6m0 6v6h-6m-6 0H3v-6',exit:'M9 3v6H3m18 0h-6V3m0 18v-6h6M3 15h6v6',
 drag:'M7 6C1 7 0 11 3 14c3 3 15 3 18 0s2-7-4-8M9 12l4 4-4 4M12 2v7',
 aperture:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M14 2l-6 10m12-6H10M21 16 15 6M10 22l6-10M4 18h10M3 8l6 10'
}
function svg(key){return '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+shapes[key]+'"/></svg>'}
import * as T from 'three'
import {GLTFLoader} from './loaders/GLTFLoader.js'
function buttons(id,a,cb){a.forEach((x,i)=>{let b=document.createElement('button');b.textContent=x;b.onclick=()=>cb(i);$(id).append(b)})}
function mark(id,n){[...$(id).children].forEach((b,i)=>b.classList.toggle('on',i===n))}
function gallery(on){$('desk').hidden=on;$('cards').classList.toggle('large',on);$('one').classList.toggle('on',!on);$('all').classList.toggle('on',on)}
document.querySelectorAll('[data-icon]').forEach(b=>b.insertAdjacentHTML('afterbegin',svg(b.dataset.icon)))
$('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():stage.requestFullscreen()
function scale(d){zoom=T.MathUtils.clamp(zoom+d,.7,2.5)}
$('less').onclick=()=>scale(-.15);$('more').onclick=()=>scale(.15);canvas.onwheel=e=>scale(-Math.sign(e.deltaY)*.1)
canvas.onpointerdown=e=>canvas.setPointerCapture(e.pointerId);canvas.onpointermove=e=>{if(canvas.hasPointerCapture(e.pointerId)){yaw-=e.movementX*.01;pitch=T.MathUtils.clamp(pitch+e.movementY*.01,-.25,1.565)}}
const V=(...x)=>new T.Vector3(...x),Q=()=>new T.Quaternion(),scene=new T.Scene(),camera=new T.PerspectiveCamera(32,1,.02,60),renderer=new T.WebGLRenderer({canvas,alpha:true,antialias:true,preserveDrawingBuffer:true})
renderer.setPixelRatio(Math.min(1.5,devicePixelRatio))
scene.add(new T.HemisphereLight(0xfffaf0,0xc0c8cc,1.8))
for(const [x,z,k] of [[3,4,2],[-3,-4,2.6]]){let l=new T.DirectionalLight(0xfff8ed,k);l.position.set(x,5,z);scene.add(l)}
let floor=new T.GridHelper(12,48,0x69756f,0x79867f);floor.material.transparent=true;floor.material.opacity=.13;scene.add(floor)
let shadow=new T.Mesh(new T.CircleGeometry(1,64),new T.MeshBasicMaterial({color:0x273431,transparent:true,opacity:.14}));shadow.rotation.x=-Math.PI/2;shadow.scale.set(.44,.33,1);scene.add(shadow)
const model=(await new GLTFLoader().loadAsync('./Ladrao.glb')).scene;scene.add(model);model.updateMatrixWorld(true)
const bones={},pos=o=>o.getWorldPosition(V()),quat=o=>o.getWorldQuaternion(Q())
model.traverse(o=>{if(o.isBone)bones[o.name]={o,q:quat(o),p:pos(o),local:o.quaternion.clone()}})
function orient(n,q){let b=bones[n];b.o.quaternion.copy(quat(b.o.parent).invert().multiply(q).multiply(b.q))}
function aim(n,end,dir){orient(n,Q().setFromUnitVectors(bones[end].p.clone().sub(bones[n].p).normalize(),dir.normalize()))}
const {sin,cos,PI}=Math,clamp=x=>Math.min(1,Math.max(0,x)),smooth=x=>clamp(x)**2*(3-2*clamp(x))

const [gasp,asset]=await Promise.all([fetch('gasp.json').then(r=>r.json()),new GLTFLoader().loadAsync('Cash.glb')])
const bone=n=>bones[n].o,at=n=>pos(bone(n)),mix=(a,b,x)=>a.clone().lerp(b,x),ramp=(t,a,b)=>smooth((t-a)/(b-a)),X=V(1,0,0),Y=V(0,1,0),Z=V(0,0,1)
function curve(t,keys){
 let i=1;while(i<keys.length-1&&t>keys[i][0])i++
 let [a,u]=keys[i-1],[b,v]=keys[i],w=ramp(t,a,b)
 return typeof u==='number'?u+(v-u)*w:mix(u,v,w)
}
function base(w,t){
 let {duration,frames}=gasp.clips[w],u=Math.max(0,t)%duration,i=Math.min(frames.length-2,Math.floor(u/duration*(frames.length-1))),a=frames[i],b=frames[i+1],f=clamp((u-a.t)/(b.t-a.t))
 bone('pelvis').position.fromArray(a.p).lerp(V().fromArray(b.p),f)
 gasp.names.forEach((n,j)=>bone(n).quaternion.fromArray(a.q[j]).slerp(Q().fromArray(b.q[j]),f))
 floor.position.z=-(t*[0,3.8,6.1][w])%.25
}
function arm(s,goal,direction,grip,weight,flare){
 const k=s>0?'_l':'_r',a='upperarm'+k,b='lowerarm'+k,c='hand'+k,h='middle_01'+k
 const before=[a,b,c].map(n=>bone(n).quaternion.clone())
 if(weight<1){
 goal=mix(at(c),goal,weight).add(V(s*.085*sin(PI*weight),0,0))
 weight=ramp(weight,0,.24)
 }
 let shoulder=at(a),d=goal.clone().sub(shoulder),l=bones[a].p.distanceTo(bones[b].p),m=bones[b].p.distanceTo(bones[c].p),D=T.MathUtils.clamp(d.length(),.174,l+m-.0004)
 d.normalize()
 let pole=variant===1&&s<0?V(-1.6,-1,-.82):V(s*flare,-1,-.13+Math.max(0,flare-1.42)*.74);pole.addScaledVector(d,-pole.dot(d)).normalize()
 const along=(D*D+l*l-m*m)/(2*D),bend=Math.sqrt(Math.max(0,l*l-along*along))
 const elbowAt=angle=>d.clone().multiplyScalar(along).addScaledVector(pole.clone().applyAxisAngle(d,angle),bend)
 const frame=rig.delta('spine_05').invert()
 function extension(v){
  const q=v.clone().applyQuaternion(frame)
  return Math.atan2(-q.z,q.y<0?-q.y:Math.hypot(q.x,q.y))
 }
 let ray=elbowAt(0)
 if(extension(ray)>.93){
  for(let i=1;i<=64;i++){
   const u=elbowAt(-s*i*PI/64),v=elbowAt(s*i*PI/64)
   const pick=extension(u)<.92?u:extension(v)<.92?v:null
   if(pick){ray=pick;break}
  }
 }
 if(variant===1&&s===1&&weight>.92){
  const high=ramp(goal.y,.89,1.03)
  if(high>0){
   let best=Infinity,chosen=ray
   for(let i=-48;i<=48;i++){
    const v=elbowAt(i*PI/48)
    if(extension(v)>.97)continue
    const world=v.clone().add(shoulder)
    const clearance=Math.hypot(Math.max(0,world.x-model.position.x),(world.z+.56)*.60)
    const c=v.distanceToSquared(ray)+high*220*Math.max(0,.335-clearance)**2+high*25*Math.max(0,.045-v.z)**2
    if(c<best){best=c;chosen=v}
   }
   ray=chosen
  }
 }
 const elbow=shoulder.clone().add(ray)
 aim(a,b,elbow.clone().sub(shoulder));aim(b,c,shoulder.addScaledVector(d,D).sub(elbow))
 let f=at(c).sub(at(b)).normalize(),v=direction.clone().normalize(),q=Q().setFromUnitVectors(f,v)
 if(q.angleTo(Q())>.392)q=Q().slerp(q,.392/q.angleTo(Q()))
 aim(c,h,f.applyQuaternion(q))
 ;[a,b,c].forEach((n,i)=>bone(n).quaternion.slerp(before[i],1-weight))
 let rel=bones[c].local.clone().invert().multiply(bone(c).quaternion)
 let angle=rel.angleTo(Q())
 if(angle>.394)bone(c).quaternion.copy(bones[c].local).multiply(Q().slerp(rel,.394/angle))
 for(let finger of ['index','middle','ring','pinky','thumb'])for(let j=1;j<=3;j++){
 let n=finger+'_0'+j+k;if(!bones[n])continue
 let o=bone(n);o.quaternion.copy(bones[n].local)
 let axis=V(0,0,1).applyQuaternion(bones[n].q.clone().invert())
 o.rotateOnAxis(axis,-s*weight*grip*(finger==='thumb'?.34:j===2?.94:.54))
 }
}
import {Anatomy} from './anatomia.js'
const rig={skin:{b:bones,model},b:bones,pos:at,delta:n=>quat(bone(n)).multiply(bones[n].q.clone().invert())}
// The original GLB is a single continuous jacket and pouch skin. Fold its
// rear volume onto the jacket envelope without opening a seam in the skin.
let jacket,originalJacket,originalMaterial,cleanMaterial
model.traverse(m=>{
 if(!m.isSkinnedMesh||m.material.name!=='Corpo')return
 jacket=m;originalJacket=m.geometry;m.geometry=m.geometry.clone()
 originalMaterial=m.material;cleanMaterial=m.material.clone()
 const mask=new Float32Array(m.geometry.attributes.position.count)
 m.geometry.setAttribute('jacketMask',new T.BufferAttribute(mask,1))
 cleanMaterial.onBeforeCompile=shader=>{
  shader.vertexShader='attribute float jacketMask; varying float mask;\n'+shader.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\n mask=jacketMask;')
  shader.fragmentShader='varying float mask;\n'+shader.fragmentShader.replace('#include <map_fragment>',`#include <map_fragment>
  float dark=1.-smoothstep(.028,.115,max(diffuseColor.r,diffuseColor.g));
  diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.76,.435,.081),mask*dark);`)
 }
 const v=m.geometry.attributes.position
 for(let i=0;i<v.count;i++){
  const x=v.getX(i),y=v.getY(i),z=v.getZ(i)
  if(y>.908&&y<1.53&&Math.abs(x)<.245)mask[i]=1
  if(y<.875||y>1.34||z>-.07)continue
  const k=ramp(y,.875,.94)*(1-ramp(y,1.20,1.34))*ramp(-z,.060,.121)
  const xx=T.MathUtils.clamp(x,-.147,.147)
  const back=-.113*Math.sqrt(Math.max(.04,1-(xx/.175)**2))
  v.setXYZ(i,x+(xx-x)*k,y,z+(Math.max(z,back)-z)*k)
 }
 m.geometry.computeVertexNormals()
})
const cleanJacket=jacket?.geometry
const anatomy=new Anatomy(rig)
const mesh=asset.scene.getObjectByProperty('isMesh',true)
const geom=mesh.geometry.clone()
geom.computeBoundingBox()
const size=geom.boundingBox.getSize(V()),center=geom.boundingBox.getCenter(V())
geom.translate(-center.x,-geom.boundingBox.min.y,-center.z)
geom.scale(.15/size.x,.018/size.y,.07/size.z)
mesh.material.metalness=0
mesh.material.roughness=1
const piles=new T.InstancedMesh(geom,mesh.material,50),carry=new T.InstancedMesh(geom,mesh.material,5)
for(const obj of [piles,carry]){scene.add(obj);obj.frustumCulled=false;obj.castShadow=obj.receiveShadow=true}
renderer.shadowMap.enabled=true
renderer.shadowMap.type=T.PCFSoftShadowMap
const key=scene.children.find(x=>x.isDirectionalLight)
key.castShadow=true;key.shadow.mapSize.set(2048,2048)
Object.assign(key.shadow.camera,{left:-1.6,right:1.6,top:2.1,bottom:-1,near:.1,far:12})
key.shadow.camera.updateProjectionMatrix();key.shadow.bias=-.00015;key.shadow.normalBias=.001
model.traverse(m=>{if(m.isMesh)m.castShadow=m.receiveShadow=true})
const desk=new T.Group();scene.add(desk)
function slab(x,y,z,w,h,d,color){
 const o=new T.Mesh(new T.BoxGeometry(w,h,d),new T.MeshStandardMaterial({color,roughness:.72}))
 o.position.set(x,y,z);o.castShadow=o.receiveShadow=true;desk.add(o)
}
slab(0,.76,0,1.54,.04,.34,0x92745b)
for(const x of [-.70,.70])for(const z of [-.13,.13])slab(x,.37,z,.05,.74,.05,0x35434c)
const ground=new T.Mesh(new T.PlaneGeometry(10,10),new T.ShadowMaterial({opacity:.16}))
ground.rotation.x=-PI/2;ground.receiveShadow=true;scene.add(ground)
const matrix=new T.Object3D()
function stack(obj,value,x,y,z,i){
 for(let j=0;value>0;j++,value-=10){
  const k=412+i*31+j
  matrix.position.set(x+.0018*sin(33*k),y+j*.018,z+.0014*sin(11*k))
  matrix.rotation.y=.034*sin(16*k)
  matrix.scale.set(1,Math.min(1,value/10),1)
  matrix.updateMatrix();obj.setMatrixAt(obj.count++,matrix.matrix)
 }
 obj.instanceMatrix.needsUpdate=true
}
const slot=i=>V([0,-1,1,-2,2][i%5]*.23,.78,i<5?.02:-.11)
let table=-1,layout=Array(10).fill(0),before=layout.slice(),after=layout.slice()
function applyLayout(source,delta){
 const out=source.slice()
 let index=-1
 while(delta){
  const k=delta<0?[out.findLastIndex(x=>x===-delta),out.findLastIndex(x=>x>0&&x<50),out.findLastIndex(x=>x>0)]:
   [delta<50?out.findIndex(x=>x>0&&x<50):-1,out.indexOf(0)]
  const i=k.find(x=>x>=0)
  if(i===undefined)break
  if(index<0)index=i
  const n=T.MathUtils.clamp(delta,-out[i],50-out[i])
  delta-=n;out[i]+=n
 }
 return {out,index}
}
function tableAt(n,plan){
 if(n===table&&plan===layout)return
 table=n;layout=plan||applyLayout(Array(10).fill(0),Math.min(500,n)).out;piles.count=0
 layout.forEach((value,i)=>{let p=slot(i);stack(piles,value,p.x,p.y,p.z,i)})
 $('total').textContent=(table*1000).toLocaleString('pt-PT')
 $('ticks').innerHTML=Array.from({length:10},(_,i)=>'<i style="background:linear-gradient(to right,#255fcc '+clamp((table-i*50)/50)*100+'%,#152e411c 0)"></i>').join('')
 $('count').textContent=piles.count+' / 50 maços'
}
const fingers={l:[],r:[]}
model.traverse(m=>{
 if(!m.isSkinnedMesh)return
 const g=m.geometry.attributes
 for(let i=0;i<g.position.count;i++){
  const n=m.skeleton.bones[g.skinIndex.getX(i)].name
  if(/^(hand|middle|index|thumb|pinky|ring).*_[lr]$/.test(n))fingers[n.at(-1)].push([m,i])
 }
})
const cashCorrection=V(),tabCorrection=V()
function handGap(s,skip=2){
 const v=V(),inv=carry.quaternion.clone().invert(),pts=fingers[s>0?'l':'r']
 let gap=1,deskGap=1
 for(let j=0;j<pts.length;j+=skip){
  const [m,i]=pts[j];m.getVertexPosition(i,v).applyMatrix4(m.matrixWorld)
  if(Math.abs(v.z)<.17&&Math.abs(v.x)<.77)deskGap=Math.min(deskGap,v.y-.78)
  v.sub(point).applyQuaternion(inv)
  const d=Math.max(Math.abs(v.x)-.075,Math.abs(v.y)-qty*.0009,Math.abs(v.z)-.035)
  if(d<gap){
   gap=d;cashCorrection.set(T.MathUtils.clamp(v.x,-.075,.075)-v.x,T.MathUtils.clamp(v.y,-qty*.0009,qty*.0009)-v.y,T.MathUtils.clamp(v.z,-.035,.035)-v.z).applyQuaternion(carry.quaternion)
  }
 }
 return [gap,deskGap]
}
import {makeBag,sling} from './bag.js'
const strap=sling(scene)
const duffel=await makeBag(scene),bag=duffel.bag
let shoulder='right',cameraSign=-1,handle=V()
const sideSign=-1
const variants=[
 ['Anterior','Referência',1.30,.08,0,0,.72],
 ['Cadência','Na anca direita',2.52,.086,.038,.12,.88,1.96],
 ['Lombar','Acesso atrás',3.10,.062,.012,.12,.87,1.03],
 ['Diagonal','À cintura',4.04,.045,.026,-.18,.66,2.52],
 ['Anca','Giro curto',3.52,.065,.023,.04,.81,1.98],
 ['Volta','Até à frente',4.48,.065,-.010,-.19,.71,3.54]]
import {overlay} from './layered.js'
let layerState={},orbit={draw:0,angle:0},phaseName='Repouso',actionP=0
function bagPhase(p){
 const draw=ramp(p,.055,.235)*(1-ramp(p,.765,.945))
 const angle=variants[variant][7]*draw
 const bob=sin(PI*draw),forward=.010*bob
 return {draw,angle,bob,forward}
}
function setShoulder(name){
 shoulder=name==='left'?'left':'right';cameraSign=shoulder==='right'?-1:1
 mark('shoulders',cameraSign<0?0:1)

 if(['bag','grip','front','back','side'].includes(mode))view(mode)
 selectAmount(amount)
 sample(t)
}
$('rightShoulder').onclick=()=>setShoulder('right')
$('leftShoulder').onclick=()=>setShoulder('left')
let amount=50,from=200,dir=1,qty=50,held=0,sequence=false,mode='front',debug=false,active=true
let bridge=null,bridging=false,repeats=0,baseTime=0
let target=slot(4),point=V(),lastX=0,step=0,progress=0,reach=0
const duration=()=>variants[variant][2]+step
function prepare(n,d,q,previousX,chain=false){
 if(!chain){bridge=null;bridging=false;repeats=0;baseTime=0}
 from=n;dir=d;qty=Math.min(q,d>0?q:n)
 if(!qty){playing=false;active=false;held=0;sequence=false;$('status').textContent=d>0?'Mesa cheia. Retira dinheiro para continuar.':'Mesa vazia. Coloca dinheiro para continuar.';return false}
 const low=d>0?n:n-qty
 before=layout.slice()
 const diff=Math.min(500,n+qty*d)-Math.min(500,n),result=applyLayout(before,diff)
 after=result.out
 const index=Math.max(0,result.index)
 target=low>=500?V(.67,.78,-.11):slot(index)
 if(low<500)target.y+=(d>0?before:after)[index]*.0018
 lastX=previousX??target.x;step=Math.abs(target.x-lastX)<.01?0:Math.max(.34,Math.abs(target.x-lastX)/.92)
 t=0;playing=active=true;carry.count=0;stack(carry,qty,0,-qty*.0009,0,index)
 if(chain){
  step=Math.max(.31,Math.abs(target.x-lastX)/1.20)
  bridge={duration:step,elapsed:0}
  bridging=true;repeats++
 }
 $('status').textContent='';sample(0);return true
}
function run(d){sequence=false;prepare(table,d,amount,model.position.x)}
function legIK(b,ankle,pole,angle,shoe=null){
 const n='thigh'+b,k='calf'+b,f='foot'+b
 const root=pos(bones[n].o),a=bones[n].p.distanceTo(bones[k].p),c=bones[k].p.distanceTo(bones[f].p)
 const line=ankle.clone().sub(root),d=T.MathUtils.clamp(line.length(),.27,a+c-.002)
 line.normalize();pole.addScaledVector(line,-pole.dot(line)).normalize()
 const along=(a*a-c*c+d*d)/(2*d),height=Math.sqrt(Math.max(0,a*a-along*along))
 const thigh=line.clone().multiplyScalar(along).addScaledVector(pole,height)
 aim(n,k,thigh.clone());aim(k,f,line.multiplyScalar(d).sub(thigh))
 orient(f,shoe||Q().setFromAxisAngle(V(0,1,0),angle))
}

function sidestep(time){
 const diff=target.x-lastX,sign=Math.sign(diff),steps=Math.ceil(Math.abs(diff)/.235)
 const phase=clamp(time/step)*steps,i=Math.min(steps-1,Math.floor(phase)),f=phase-i
 const x0=lastX+diff*i/steps,dx=diff/steps
 model.position.x=x0+dx*smooth(f)
 model.position.y=-.024*sin(PI*f)
 for(const s of [-1,1]){
  const b=s===1?'_l':'_r',q=clamp((f-(s===sign?0:.46))/.54)
  const foot=at('foot'+b)
  foot.x+=dx*(smooth(q)-smooth(f))
  foot.y+=.043*sin(PI*q)-model.position.y
  legIK(b,foot,V(s*.15,0,1),0,rig.delta('foot'+b))
  const ankle=rig.delta('foot'+b),leg=rig.delta('calf'+b)
  const angle=ankle.angleTo(leg)
  if(angle>.30)orient('foot'+b,leg.slerp(ankle,.30/angle))
 }
}
function sample(time){
 const [, ,seconds,arc,deviation,twist,flare]=variants[variant]
 let u=clamp((time-step)/seconds),p=dir>0?u:1-u
 if(bridging&&bridge){
  const k=smooth(bridge.elapsed/bridge.duration)
  u=.674-.348*k;p=dir>0?u:1-u
 }
 progress=p
 let e=ramp(p,.18,.73)
 if(variant===5)e=1-(1-e)**1.8
 reach=e
 const moving=step>0&&time<step,walkP=moving?smooth(time/step):1
 model.position.set(T.MathUtils.lerp(lastX,target.x,walkP),0,-.59)
 base(0,Math.max(0,time+baseTime))
 actionP=variant?clamp((p-.22)/.56):p
 orbit=variant?bagPhase(active?p:0):{draw:0,angle:0}
 layerState=overlay(bone,time,sideSign,p,orbit.draw,step,target.x-lastX)
 if(moving)sidestep(time)
 model.position.y+=.005*orbit.draw
 const x=model.position.x
 shadow.position.set(x,.001,-.59)
 bag.visible=variant!==0
 if(jacket){jacket.geometry=bag.visible?cleanJacket:originalJacket;jacket.material=bag.visible?cleanMaterial:originalMaterial}
 if(!variant)strap(bag)
 if(variant){
  transfer(actionP,dir>0?actionP:1-actionP,x,arc,deviation,twist,flare)
  return
 }
 const w=active?ramp(p,0,.19)*(1-ramp(p,.78,1)):0
 const swing=sin(PI*e)
 point.set(x+deviation*swing,.92,-.31).lerp(target.clone().add(V(0,qty*.0009,0)),e)
 point.y+=arc*swing
 if(variant===1){point.y+=.072*sin(PI*lift);point.z+=.100*swing+.118*lift*(1-e)+(s>0?.045:0)*lift*(1-e);point.x+=s*.025*lift*(1-e)}+ramp(p,.75,1)*.12
 carry.position.copy(point);carry.rotation.y=twist*swing
 carry.visible=active&&p>=.15&&(dir>0?p<.73:p<=.73)
 if(active&&!bridging){let done=dir>0?u>=.73:u>=.27;tableAt(from+done*qty*dir,done?after:before)}
 const thighs=['thigh_l','thigh_r'].map(n=>rig.delta(n))
 orient('pelvis',Q().setFromAxisAngle(X,.34*w*e).multiply(rig.delta('pelvis')))
 for(const [i,n] of ['thigh_l','thigh_r'].entries())orient(n,thighs[i])
 for(const n of ['spine_01','spine_02','spine_03','spine_04','spine_05','neck_01','head']){
  let a=(n.startsWith('spine')?(.20+e*.29)/5:.145)*w
  orient(n,Q().setFromAxisAngle(X,a).multiply(rig.delta(n)))
 }
 for(let s of [-1,1]){
  const both=qty>20
  if(!both&&s===1)continue
  const side=s>0?'_l':'_r'
  const grip=V(s*.135,.065+(.045-qty*.0009)*-.35,-.056).applyQuaternion(carry.quaternion)
  const goal=point.clone().add(grip)
  const direction=V(-s*.26,-.54,.82).applyQuaternion(carry.quaternion)
  arm(s,goal,direction,.48,w,flare)
  if(w>.75){
   for(let it=0;it<5;it++){
    model.updateMatrixWorld(true)
    const [gap,floor]=handGap(s,1)
    if((Math.abs(gap+.001)<.002||p>.73&&gap>0)&&floor>-.003)break
    if(floor<-.003)goal.y-=floor;else if(gap>.001&&qty<=10)goal.y-=Math.min(gap,.009)
    goal.addScaledVector(V(s,0,0).applyQuaternion(carry.quaternion),T.MathUtils.clamp(-gap-.002,-.021,.031))
    arm(s,goal,direction,.48,w,flare)
   }
  }
 }
 model.updateMatrixWorld(true)
}

function gapToHandle(){
 const pts=fingers[variant===1?'r':'l'],v=V()
 let gap=1
 for(const [m,i] of pts){
  m.getVertexPosition(i,v).applyMatrix4(m.matrixWorld).sub(handle)
  const d=Math.max(Math.abs(v.x)-.009,Math.abs(v.y)-.020,Math.abs(v.z)-.005)
  if(d<gap){
   gap=d;tabCorrection.set(T.MathUtils.clamp(v.x,-.009,.009)-v.x,T.MathUtils.clamp(v.y,-.020,.020)-v.y,T.MathUtils.clamp(v.z,-.005,.005)-v.z)
  }
 }
 return gap
}
function transfer(p,u,x,arc,deviation,twist,flare){
 const cradle=variant===1,s=cradle?1:sideSign,reachBag=variant===2?.214:variant===3?.315:.27
 const moving=orbit.draw,load=active?ramp(progress,.018,.088)*(1-ramp(progress,.912,.982)):0
 const transit=sin(PI*moving)
 phaseName=!active||progress<.018||progress>.982?'Repouso':progress<.235?(dir>0?'Puxar a alça':'Às costas'):progress>.765?(dir>0?'Às costas':'Puxar a alça'):p<.22?(dir>0?'Abrir a mala':'Fechar a mala'):p<.42?(dir>0?'Retirar':'Guardar'):p<.73?'Transporte':p<.80?'Contacto':dir>0?'Fechar a mala':'Abrir a mala'
 const lift=ramp(p,reachBag,reachBag+.142)
 let e=ramp(p,reachBag+.095,.73)
 if(variant===5)e=1-(1-e)**1.62
 if(variant===2)e=e**.76
 reach=e
 const swing=sin(PI*e)
 if(bridging)phaseName='Próximo maço'
 const w=active?ramp(p,0,.175)*(1-ramp(p,.79,1)):0
 const opening=active?ramp(p,.075,reachBag-.012)*(1-ramp(p,.772,.965)):0
 bag.userData.draw=moving
 const zip=duffel.pose(x,sideSign,opening,w,e*w,orbit)
 const inside=bag.localToWorld(V(cradle?-.104:s*.051,(cradle?.155:.118)+qty*.0009,0))
 const height=1.124+(variant===1?.074:variant===5?-.023:0)+(variant===3?-.034:0)
 point.copy(inside);point.y+=(height-inside.y)*lift
 point.lerp(target.clone().add(V(0,qty*.0009,0)),e)
 point.x+=s*deviation*swing
 point.z+=(.079+(variant===2?.065:0))*lift*(1-e)
 point.y+=arc*swing
 if(variant===1){point.y+=.072*sin(PI*lift);point.z+=.100*swing+.118*lift*(1-e)+(s>0?.045:0)*lift*(1-e);point.x+=s*.025*lift*(1-e)}
 if(variant===3)point.z-=.026*swing
 carry.position.copy(point);carry.rotation.set(-.04*(1-e),s*twist*swing-sideSign*(orbit.angle*(1-ramp(p,reachBag+.07,reachBag+.23))),s*.045*(1-e))
 carry.visible=active&&!bridging&&opening>.38&&(dir>0?p<.73:p<=.73)
 if(active&&!bridging){let done=dir>0?u>=.73:u>=.27;tableAt(from+done*qty*dir,done?after:before)}
 const thighs=['thigh_l','thigh_r'].map(n=>rig.delta(n))
 const lean=.064+.296*e-.033*lift*(1-e)
 orient('pelvis',Q().setFromAxisAngle(X,lean*w).multiply(rig.delta('pelvis')))
 for(const [i,n] of ['thigh_l','thigh_r'].entries())orient(n,thighs[i])
 const turn=(cradle?-.21:s*.24)*transit+(cradle?-.38:s*.24)*moving*(1-e) -s*(.26*e+.04*swing)*w
 for(const n of ['spine_01','spine_02','spine_03','spine_04','spine_05']){
  const a=(.139+.275*e-.064*lift*(1-e))*w+.074*transit
  orient(n,Q().setFromEuler(new T.Euler(a/5,turn/5,s*.008*w)).multiply(rig.delta(n)))
 }
 const supportSide='_l'
 handle=strap(bag,at('upperarm'+supportSide),at('spine_04'),at('spine_01'),sideSign)
 if(cradle){
  const rim=bag.localToWorld(V(-.182,.16,-.091))
  handle.set(x-.21,1.18,-.34).lerp(rim,moving)
  handle.x-=.09*transit
 }
 const gaze=variant===1?mix(handle,point,ramp(p,.09,.26)).lerp(target,.12):mix(handle,point,ramp(p,.12,reachBag))
 const direction=gaze.sub(at('head')).normalize()
 const headPitch=T.MathUtils.clamp(Math.atan2(-direction.y,Math.hypot(direction.z,direction.x)),.12,1.15)
 const headYaw=T.MathUtils.clamp(Math.atan2(direction.x,direction.z),-.76,.76)
 const ref=rig.delta('spine_05')
 const look=Q().setFromEuler(new T.Euler(headPitch,headYaw,0,'YXZ'))
 const q=ref.clone().invert().multiply(look),angles=new T.Euler().setFromQuaternion(q,'YXZ')
 angles.x=T.MathUtils.clamp(angles.x,-.74,.77);angles.y=T.MathUtils.clamp(angles.y,-.92,.92);angles.z=T.MathUtils.clamp(angles.z,-.24,.24)
 const desired=ref.multiply(Q().setFromEuler(angles))
 for(const [n,k] of [['neck_01',.48],['neck_02',.51],['head',1]])orient(n,rig.delta(n).slerp(desired,k*(w+.55*transit)))
 const openWeight=load
 const hold=handle.clone().add(cradle?V(-.074,.020,-.090):V(-s*.100,-.057,.042)),axis=cradle?V(.75,-.08,.64):V(s*.83,.23,-.27)
 arm(-s,hold,axis,.72,openWeight,.84)
 if(openWeight>.95){
  const origin=hold.clone()
  let best=Infinity,bestPoint=hold.clone(),bestFlare=1.22
  for(const spread of cradle?[2.1,1.75,1.4]:[1.22,1.37,1.08,.96,.84]){
   hold.copy(origin)
   for(let i=0;i<5;i++){
    arm(-s,hold,axis,.72,1,spread)
    model.updateMatrixWorld(true)
    const gap=gapToHandle()
    if(Math.abs(gap+.001)<best){best=Math.abs(gap+.001);bestPoint.copy(hold);bestFlare=spread}
    if(best<.0055)break
    if(gap>0)hold.addScaledVector(tabCorrection,.8)
    else hold.addScaledVector(axis.clone().normalize(),T.MathUtils.clamp(gap+.002,-.009,.022))
   }
   if(best<.0055)break
  }
  arm(-s,bestPoint,axis,.72,1,bestFlare)
 }
 const weight=active?ramp(p,.035,reachBag-.005)*(1-ramp(p,.78,.997)):0
 const approach=.082*sin(PI*ramp(p,.025,reachBag))
 const wrist=V(s*.115,.063+(.045-qty*.0009)*-.35,-.040)
 const goal=point.clone().add(wrist)
 goal.x+=s*(.019*e+.012*(1-e));goal.z-=.016*e
 goal.x+=s*.025*sin(PI*ramp(p,.035,reachBag))
 goal.y+=approach+.024*(1-lift)+.128*ramp(p,.73,.81)
 goal.x+=s*(.035*ramp(p,.73,.775)+(s===1?.013:0))
 const dirHand=V(-s*.30,-.54,.82)
 if(variant===1&&weight>.9){
  const high=ramp(point.y,1.05,1.26)
  for(let i=0;i<2&&high>0;i++){
   arm(s,goal,dirHand,.62,1,flare)
   const knuckle=at('middle_01'+(s===1?'_l':'_r'))
   const seat=point.clone().add(V(s*.084,.026,-.036))
   const adjust=seat.sub(knuckle).clampLength(0,.085)
   goal.addScaledVector(adjust,.82*high)
  }
 }
 arm(s,goal,dirHand,.52,weight,flare)
 if(weight>.96&&p<=.775){
  let best=Infinity,save=goal.clone(),bestFlare=flare
  const origin=goal.clone()
  for(const spread of [flare,flare+.13,flare-.12]){
   goal.copy(origin)
   for(let it=0;it<7;it++){
    arm(s,goal,dirHand,.52,1,spread)
    model.updateMatrixWorld(true)
    const [gap,floor]=handGap(s,1)
    const cost=Math.abs(p>.73?Math.min(0,gap):gap+.001)+Math.max(0,-floor-.003)
    if(cost<best){best=cost;save.copy(goal);bestFlare=spread}
    if(best<.003)break
    if(floor<-.003)goal.y-=floor
    if(gap>.001)goal.addScaledVector(cashCorrection,.92)
    else goal.x+=s*T.MathUtils.clamp(-gap-.002,-.021,.031)
   }
   if(best<.005)break
  }
  arm(s,save,dirHand,.52,1,bestFlare)
 }

 // Calibrated against the visible hand in its local frame, including the
 // thumb, index, middle and outer fingers of the 50k grip.
 if(variant===1&&qty===50&&carry.visible){
  const high=ramp(progress,.40,.447)*(1-ramp(progress,.524,.574))
  if(high>0){
   const hand=bone(s===1?'hand_l':'hand_r')
   const center=s<0?V(-.10337689,-.07481353,.0615092):V(.0831394,.09349437,-.05102712)
   const orientation=s<0?new T.Quaternion(.19994806,-.68903872,.26075114,.64595298):new T.Quaternion(-.36377147,-.14518635,-.7370076,.55082759)
   point.lerp(center.applyQuaternion(quat(hand)).add(pos(hand)),high)
   carry.quaternion.slerp(quat(hand).multiply(orientation),high)
   if(high<1){
    model.updateMatrixWorld(true)
    const start=point.clone(),away=point.clone().sub(pos(hand)).normalize()
    if(handGap(s,1)[0]<-.007){
     let lo=0,hi=.075
     for(let i=0;i<7;i++){
      const move=(lo+hi)/2
      point.copy(start).addScaledVector(away,move)
      if(handGap(s,2)[0]<-.005)lo=move;else hi=move
     }
     point.copy(start).addScaledVector(away,hi)
    }
   }
   carry.position.copy(point)
  }
 }

 model.updateMatrixWorld(true)
}
const views={back:[-2.26,.39,3.36],bag:[-1.10,.72,1.48],front:[-.88,.32,3.48],side:[-1.54,.18,2.7],top:[0,1.42,2.0],grip:[-.64,.51,.93]}
function view(name){stage.classList.toggle('close',name==='grip'||name==='bag');mode=name;[yaw,pitch]=views[name];if(['grip','bag','front','back','side'].includes(name))yaw*=-cameraSign;zoom=1;for(const id in views)$(id).classList.toggle('on',name===id)}
for(const id in views)$(id).onclick=()=>view(id)
function render(){
 let w=stage.clientWidth,h=stage.clientHeight;if(!w||!h)return
 if(canvas.width!==Math.floor(w*renderer.getPixelRatio())||canvas.height!==Math.floor(h*renderer.getPixelRatio()))renderer.setSize(w,h,false)
 camera.aspect=w/h;camera.updateProjectionMatrix()
 let center=mode==='back'?V(model.position.x*.67,.98,-.28):mode==='bag'?bag.position.clone().add(V(sideSign*.045,.241,0)):mode==='grip'?point.clone():mode==='top'?V(0,.78,-.03):V(model.position.x*.45,.91,-.22)
 let d=views[mode][2]/zoom*Math.max(1,1.45/camera.aspect)
 let orbitYaw=yaw+(mode==='bag'&&variant?sideSign*(1-orbit.draw)*1.57:0)
 camera.position.set(d*sin(orbitYaw)*cos(pitch),d*sin(pitch),d*cos(orbitYaw)*cos(pitch)).add(center);camera.lookAt(center)
 renderer.render(scene,camera)
}
function update(){
 $('play').textContent=playing?'Pausa':'Reproduzir'
 $('clock').textContent=(variant?phaseName:(dir>0?'Colocar':'Tirar'))+' · '+t.toFixed(2)+' / '+duration().toFixed(2)+' s'
 $('seek').value=1000*t/duration()
 $('desc').textContent=active?(dir>0?'Colocar':'Tirar')+' · '+qty+' mil · '+(variant?(variant===1?'Mão esquerda':'Mão direita'):(qty>20?'Duas mãos':'Uma mão')):'Em repouso'
 if(debug){let j=anatomy.joints();$('debugInfo').textContent='Cotovelo E / D   '+j.cotovelo_l.toFixed(1)+'° / '+j.cotovelo_r.toFixed(1)+'°\nColuna           '+j.coluna_pitch.toFixed(1)+'°\nAlcance          '+Math.round(100*reach)+' %\nNa mão           '+(carry.visible?carry.count:0)+' maços'+'\nMala             '+Math.round(duffel.opening*100)+' %'+'\nGiro             '+Math.round(orbit.angle*180/PI)+'°'}
}
function restart(){bridge=null;bridging=false;baseTime=0;repeats=0;if(active){t=0;playing=true;sample(0)}else run(table===500?-1:1)}
function choose(i){variant=i;selectAmount(amount);mark('cards',i);$('name').textContent=variants[i][0];gallery(false);if(active)restart();else run(table===500?-1:1)}
function selectAmount(n){amount=n;mark('amount',[5,10,20,25,30,40,50].indexOf(n));$('note').textContent=n+' mil · '+Math.ceil(n/10)+(n<=10?' maço':' maços')+(n%10?' · último a metade':'')+' · '+(variant?(variant===1?'braço direito na mala':'esquerda na alça'):(n>20?'duas mãos':'uma mão'))}
function reset(n){bridge=null;bridging=false;baseTime=0;repeats=0;active=playing=sequence=false;held=0;from=n;t=step=0;tableAt(n);target=slot(0);lastX=0;dir=1;$('status').textContent='';sample(0)}
function jump(p){bridge=null;bridging=false;if(!active)run(table===500?-1:1);playing=false;t=step+(dir>0?p:1-p)*variants[variant][2];sample(t)}
function toggle(){if(!active||t>=duration())restart();else playing=!playing}
$('one').onclick=()=>gallery(false);$('all').onclick=()=>{playing=false;gallery(true)}
$('play').onclick=toggle;$('again').onclick=restart
$('compare').onclick=()=>{if(variant){previous=variant;choose(0)}else choose(previous||1)}
$('debug').onclick=()=>{debug=!debug;$('debugInfo').hidden=!debug;$('debug').classList.toggle('on',debug)}
$('seek').oninput=()=>{bridge=null;bridging=false;let value=+$('seek').value;if(!active)run(table===500?-1:1);playing=false;t=duration()*value/1000;sample(t)}
$('empty').onclick=()=>reset(0);$('fill').onclick=()=>reset(500);$('reset').onclick=()=>{reset(500);selectAmount(50);view('back');choose(1);setShoulder('right')}
$('sequence').onclick=()=>{run(table===500?-1:1);sequence=true}
$('start').onclick=()=>jump(variant?.355:0);$('mid').onclick=()=>jump(variant?.475:.455);$('touch').onclick=()=>jump(variant?.6288:.73)
$('rest').onclick=()=>jump(dir>0?0:1);$('pull').onclick=()=>jump(dir>0?.16:.84);$('returnBag').onclick=()=>jump(dir>0?.845:.155)
for(const [id,d] of [['put',1],['take',-1]]){
 $(id).onpointerdown=e=>{e.preventDefault();$(id).setPointerCapture(e.pointerId);held=d;run(d)}
 $(id).onclick=e=>{if(!e.detail)run(d)}
}
window.onpointerup=window.onpointercancel=window.onblur=()=>held=0
window.onkeydown=e=>{
 if(e.repeat||e.ctrlKey||e.altKey||e.metaKey)return
 let k=e.key.toLowerCase()
 if(k==='n')setShoulder(cameraSign<0?'left':'right')
 if(k==='e'||k==='r'){held=k==='e'?1:-1;run(held)}
 if(k===' '){e.preventDefault();toggle()}
 if(k==='arrowleft'||k==='arrowright'){e.preventDefault();playing=false;t=T.MathUtils.clamp(t+(k==='arrowleft'?-1:1)/30,0,duration());sample(t)}
}
window.onkeyup=e=>{if(['e','r'].includes(e.key.toLowerCase()))held=0}
buttons('amount',[5,10,20,25,30,40,50].map(n=>n+' mil'),i=>selectAmount([5,10,20,25,30,40,50][i]))
for(const [i,[name,label]] of variants.entries()){
 const b=document.createElement('button');b.innerHTML='<img alt=""><span>'+name+'<small>'+label+'</small></span>';b.onclick=()=>choose(i);$('cards').append(b)
}
selectAmount(50);tableAt(500);prepare(500,-1,50);view('grip')
for(let i=0;i<6;i++){
 variant=i;sample(duration()*(i?.562:.535));yaw=[-.75,-1.88,-1.4,-.23,-.45,.42][i];render()
 let img=document.createElement('canvas');img.width=360;img.height=300
 let ctx=img.getContext('2d'),h=canvas.height,w=h*1.2;ctx.drawImage(canvas,(canvas.width-w)/2,0,w,h,0,0,360,300)
 $('cards').children[i].querySelector('img').src=img.toDataURL()
}
view('back');choose(1);setShoulder('right')
window.cash={bag,setShoulder,gapToHandle,handGap,sample,anatomy,bones,model,carry,piles,prepare,render,choose,jump,view,get state(){return {bridging,repeats,held,mode,phaseName,actionP,orbit,layerState,shoulder,opening:variant?duffel.opening:0,layout,table,amount,dir,qty,t,playing,variant,step,progress}}}
let last=performance.now()
function frame(now){
 let dt=T.MathUtils.clamp((now-last)/1000,0,.12);last=now
 if(playing){
  const delta=dt*parseFloat($('rate').value)
  if(bridging&&bridge){
   bridge.elapsed=Math.min(bridge.duration,bridge.elapsed+delta)
   t=bridge.elapsed
   if(bridge.elapsed>=bridge.duration){
    bridging=false;bridge=null
    baseTime-=variants[variant][2]*.326
    t=step+variants[variant][2]*.326
   }
   sample(t)
  }else{
   const chain=variant===1&&held===dir&&(dir>0||from>qty)
   const end=chain?step+variants[variant][2]*.674:duration()
   t=Math.min(end,t+delta);sample(t)
   if(t>=end){
    if(chain){
     baseTime+=t
     prepare(table,dir,amount,model.position.x,true)
    }else if(held&&(dir>0||table>0))run(held)
    else if(sequence){sequence=false;prepare(table,-dir,qty,model.position.x)}
    else if($('loop').checked)restart()
    else playing=false
   }
  }
 }
 update();render();requestAnimationFrame(frame)
}
requestAnimationFrame(frame)














