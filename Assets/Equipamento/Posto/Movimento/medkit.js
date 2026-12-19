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

const [clay,gasp,props]=await Promise.all([fetch('clay.json').then(r=>r.json()),fetch('gasp.json').then(r=>r.json()),new GLTFLoader().loadAsync('props/medkit.glb')])
const kit=props.scene.getObjectByName('Kit'),pad=props.scene.getObjectByName('Compress'),lid=kit.getObjectByName('Lid'),wrapper=pad.getObjectByName('Wrapper')
scene.add(kit,pad);kit.scale.x=-1
const old=new T.Mesh(new T.BoxGeometry(.20,.07,.14),new T.MeshStandardMaterial({color:0xb5271d}));scene.add(old)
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
 if(s>0&&weight<1){
 goal=mix(at(c),goal,weight).add(V(.085*sin(PI*weight),0,0))
 weight=ramp(weight,0,.24)
 }
 let shoulder=at(a),d=goal.clone().sub(shoulder),l=bones[a].p.distanceTo(bones[b].p),m=bones[b].p.distanceTo(bones[c].p),D=T.MathUtils.clamp(d.length(),.174,l+m-.0004)
 d.normalize()
 let pole=V(s*flare,-1,-.13+Math.max(0,flare-1.42)*.74);pole.addScaledVector(d,-pole.dot(d)).normalize()
 let x=(D*D+l*l-m*m)/(2*D),elbow=shoulder.clone().addScaledVector(d,x).addScaledVector(pole,Math.sqrt(Math.max(0,l*l-x*x)))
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
const hashes=['costelas','ombro','flanco','esterno','antebraco','atual']
const names=['Costelas','Ombro','Flanco','Esterno','Antebraço','Atual']
const notes=['Rasga com os dentes, comprime as costelas e alisa a gaze.','Puxa a gaze em diagonal e segura o ombro oposto.','Abre para fora e estanca o flanco com duas pressões curtas.','Leva a compressa ao peito e mantém a pressão durante a expiração.','Eleva o estojo e envolve o antebraço esquerdo com a mão direita.','Reconstituição da fórmula do jogo com o bloco vermelho na direita.']
// Skin probes for the grip, in closed case coordinates.
const probes=[],fingers={l:[],r:[]}
model.traverse(m=>{
 if(!m.isSkinnedMesh)return
 const g=m.geometry.attributes
 for(let i=0;i<g.position.count;i+=5){
 const n=m.skeleton.bones[g.skinIndex.getX(i)].name
 if(/^(hand|middle|index|thumb|pinky|ring).*_[lr]$/.test(n))fingers[n.at(-1)].push([m,i])
 if(/^(hand|middle|index|thumb|pinky|ring|lowerarm).*_l$/.test(n))probes.push([m,i])
 }
})
// In the final skinned pose find the shortest separation between a finger
// and the oriented contact surface. Move the rigid object, never the skeleton.
function seat(object,contact,side,half,weight=1){
 if(weight<=0)return
 model.updateMatrixWorld(true)
 contact.updateWorldMatrix(true,false)
 const world=contact.matrixWorld,inv=world.clone().invert(),x=V(),gap=V(),delta=V()
 let best=Infinity
 for(const [m,i] of fingers[side]){
 x.fromBufferAttribute(m.geometry.attributes.position,i)
 m.applyBoneTransform(i,x).applyMatrix4(m.matrixWorld).applyMatrix4(inv)
 gap.set(x.x-T.MathUtils.clamp(x.x,-half.x,half.x),x.y-T.MathUtils.clamp(x.y,-half.y,half.y),x.z-T.MathUtils.clamp(x.z,-half.z,half.z))
 const d=gap.lengthSq()
 if(d<best){best=d;delta.copy(gap);if(d<.00000025)return}
 }
 delta.applyMatrix4(world).sub(V().setFromMatrixPosition(world))
 object.position.addScaledVector(delta,weight*(1+.001/Math.max(.001,delta.length())))
}
function gripCorrection(){
 model.updateMatrixWorld(true)
 const inv=kit.matrixWorld.clone().invert(),x=V()
 let edge=-1
 for(const [m,i] of probes){
 x.fromBufferAttribute(m.geometry.attributes.position,i)
 m.applyBoneTransform(i,x).applyMatrix4(m.matrixWorld).applyMatrix4(inv)
 if(x.y>-.064&&x.y<.03&&Math.abs(x.z)<.091)edge=Math.max(edge,x.x)
 }
 return T.MathUtils.clamp(edge+.106,-.016,.063)
}
function sample(v,w,t){
 const track=j=>curve(t,clay.map(k=>[k[0],j===3||j===4?V(...k[j]):k[j]]))
 const ikLeft=track(3),ikRight=track(4)
 base(w,t)
 let ref=v===5,enter=ramp(t,0,.24),exit=1-ramp(t,4.76,5),weight=enter*exit,active=ramp(t,1.8,2.52)*(1-ramp(t,3.79,4.13)),treat=ramp(t,1.1,1.6)*(1-ramp(t,3.9,4.4))
 const bow=ref?16-6*treat:track(1)+active*[0,-4,1,-1,-3,0][v]
 for(let n of ['spine_03','spine_04','spine_05','neck_01','head']){
 let head=n==='neck_01'||n==='head',angle=head?(track(2)*.68+active*2):bow/3
 let q=Q().setFromEuler(new T.Euler(angle*weight*PI/180,head?0:active*([-.035,.050,-.044,0,.05,0][v]),head?0:active*[.018,-.02,.016,0,-.013,0][v]))
 orient(n,q.multiply(quat(bone(n))).multiply(bones[n].q.clone().invert()))
 }
 let center=at('spine_05'),B=quat(bone('spine_05')).multiply(bones.spine_05.q.clone().invert()),P=(x,y,z)=>V(x,y,z).applyQuaternion(B).add(center),D=(x,y,z)=>V(x,y,z).applyQuaternion(B)
 old.visible=ref;kit.visible=!ref&&t>.14&&t<4.9;pad.visible=kit.visible&&t<3.96
 if(ref){
 let a=sin(t*11)*.015*(1-treat)
 arm(1,mix(P(.12,-.42+a,.36),P(.21,-.44,.12),treat),D(0,-1,1),.6,weight,.6)
 arm(-1,mix(P(-.12,-.42-a,.36),P(.15,-.17,.09+.03*sin(t*6.91)**2),treat),D(1,-1,0),.7,weight,.8)
 old.position.copy(at('hand_r')).add(D(.02,-.04,.035));old.quaternion.copy(B);model.updateMatrixWorld(true);return
 }
 let rest=P(.31,-.34,-.105),carry=P(.078,-.195,.318),out=P(.334,-.233,.21),hold=P([.15,.167,.178,.14,.118][v],[-.207,-.21,-.195,-.205,-.225][v],.34)
 kit.position.copy(curve(t,[[0,rest],[.17,rest],[.36,out],[.61,carry],[1.67,carry],[2.23,hold],[3.8,hold],[4.12,carry],[4.58,carry],[4.76,out],[4.91,rest],[5,rest]]))
 let clayLeft=D((ikLeft.x-15.7)/100,(ikLeft.y-139)/100,(ikLeft.z+7.2)/100).add(center)
 kit.position.lerp(clayLeft,.19*(1-active));kit.position.add(D(0,.128,.061).multiplyScalar(w===2?1:w===1?.48:0))
 kit.quaternion.copy(B);kit.rotateZ(-.13*active);kit.rotateX(.12*active)
 const drawWeight=1-ramp(t,.36,.61)+ramp(t,4.58,4.76)
 if(drawWeight>0){
 const shoulder=at('upperarm_l'),travel=ramp(t,.16,.37)*(1-ramp(t,4.76,4.91))
 const swing=shoulder.clone().add(V(.228+.014*travel,-.358+.096*travel,-.084+.359*travel))
 const rot=Q().setFromEuler(new T.Euler(.12,.12,.87))
 kit.quaternion.slerp(rot,drawWeight)
 kit.position.lerp(swing,drawWeight)
 }
 let opening=ramp(t,.73,1.19)*(1-ramp(t,4.13,4.51))
 lid.rotation.x=-1.52*opening
 let K=(x,y,z)=>kit.localToWorld(V(x,y,z)),latch=lid.localToWorld(V(0,.01,.195)),inside=K(0,.016,0)
 let left=K(-.177,.002,-.059)
 arm(1,left,D(-.48,.06,1),ramp(t,.05,.22)*(1-ramp(t,4.81,5)),ramp(t,0,.14)*(1-ramp(t,4.9,5)),.8+active*.35)
 const correction=gripCorrection()
 kit.position.addScaledVector(V(-1,0,0).applyQuaternion(kit.quaternion),correction)
 seat(kit,kit.getObjectByName('Handle'),'l',V(.0095,.011,.063))
 latch=lid.localToWorld(V(0,.01,.195));inside=K(0,.016,0)
 let bite=at('head').add(D(-.035,-.058,.125)),fore=mix(at('lowerarm_l'),at('hand_l'),.54).add(D(-.196,.109,.058))
 let actions=[
 [[2.08,bite],[2.21,bite],[2.37,P(-.19,.023,.24)],[2.61,P(-.111,-.093,.134)],[3.15,P(-.111,-.093,.134)],[3.52,P(-.05,-.135,.15)],[3.77,P(-.05,-.135,.15)]],
 [[2.05,P(-.21,-.065,.31)],[2.38,P(.124,.049,.153)],[2.74,P(.124,.049,.153)],[3.13,P(.085,-.018,.179)],[3.77,P(.085,-.018,.179)]],
 [[2.05,P(-.29,-.143,.26)],[2.38,P(-.178,-.124,.195)],[2.77,P(-.178,-.124,.195)],[2.96,P(-.201,-.16,.19)],[3.16,P(-.173,-.122,.194)],[3.77,P(-.173,-.122,.194)]],
 [[2.1,bite],[2.28,P(-.098,.013,.28)],[2.47,P(0,-.032,.186)],[3.27,P(0,-.032,.186)],[3.77,P(0,-.101,.179)]],
 [[2.13,P(-.12,-.02,.34)],[2.49,fore],[2.95,fore],[3.47,fore.clone().add(D(-.02,.022,.032))],[3.77,fore.clone().add(D(-.02,.022,.032))]]]
 pad.position.copy(curve(t,[[0,inside],[1.57,inside],[1.83,P(-.04,-.036+.08*w/2,.39)],...actions[v],[5,actions[v].at(-1)[1]]]))
 pad.quaternion.copy(B);pad.rotateX(1.48*ramp(t,1.62,2.04));pad.rotateZ(v===1?.7*active:0);wrapper.visible=t<[2.23,1.94,1.9,2.13,2.01][v]
 let target=curve(t,[[0,P(-.27,-.38,.1)],[.32,P(-.28,-.255,.29)],[.68,latch],[1.19,latch],[1.37,K(.01,.115,.049)],[1.56,pad.position],[3.76,pad.position],[4.1,latch],[4.55,latch],[4.78,P(-.215,-.27,.28)],[5,P(-.27,-.39,.12)]])
 let press=ramp(t,1.62,2.02)*(1-ramp(t,3.8,4.1))
 let right=target.clone().add(D(-.056,.026-.053*press+.045*ramp(t,1.22,1.49)*(1-ramp(t,1.79,1.96)),.000+.062*press+.082*ramp(t,4.52,4.63)*(1-ramp(t,4.65,4.82))))
 right.add(D(-.035,.035,.086).multiplyScalar(ramp(t,.37,.518)*(1-ramp(t,.54,.66))))
 if(v===0&&w>0)right.add(D(0,.009,.017).multiplyScalar(ramp(t,2.38,2.58)*(1-ramp(t,3.54,3.78))))
 if(w>0){
 const lift=ramp(t,3.62,3.83)*(1-ramp(t,3.9,4.09))
 right.add(D(-.035,.069,.009).multiplyScalar(lift))
 if(v===4||v===1)right.add(D(-.017,.076,-.022).multiplyScalar(ramp(t,1.85,2.1)*(1-ramp(t,2.22,2.46))))
 if(v===2)right.add(D(-.022,.025,.009).multiplyScalar(active))
 }
 if(w===2)right.add(D(0,-.007,0).multiplyScalar(opening*(1-ramp(t,1.18,1.32)+ramp(t,4.04,4.15))))
 let clayRight=D(ikRight.x/100,(ikRight.y-141)/100,ikRight.z/100).add(center)
 right.lerp(clayRight,.58*(1-ramp(t,.32,.6))+ .6*ramp(t,4.58,4.82))
 arm(-1,right,D(1,-.48+.92*press,-.29),.18+.63*track(5)*ramp(t,.48,.68)*(1-ramp(t,4.53,4.73)),ramp(t,.035,.36)*(1-ramp(t,4.61,5)),.96+active*[.37,1.4,.48,.1,1.24][v])
 seat(pad,pad,'r',V(.039,.007,.029),ramp(t,1.49,1.56)*(1-ramp(t,3.8,3.95)))
 scene.updateMatrixWorld(true)
}
window.medkit={base,sample,model,bones,kit,pad,scene,renderer,camera}
let last=performance.now(),focus=1
const stages=['Sacar','Abrir','Escolher','Tratar','Fechar','Guardar'],timings=[0,.6,1.2,1.9,4,4.6]
function choose(i){
 if(i<5)previous=i
 if(location.hash!=='#'+hashes[i])history.pushState(null,'','#'+hashes[i]);variant=i;mark('cards',i);$('name').textContent=names[i];$('note').textContent=notes[i];$('old').classList.toggle('on',i===5);$('return').disabled=i!==5;gallery(false)
}
buttons('cards',names,choose)
Array.from($('cards').children).forEach((el,i)=>el.innerHTML='<img alt="" src="pose'+i+'.jpg"><div><small>'+(i<5?'0'+(i+1)+' / Posto':'Referência')+'</small>'+names[i]+'</div>')
buttons('walk',['Parado','Correr','Sprint'],i=>{walk=i;mark('walk',i)})
buttons('beats',stages,i=>{t=[.35,.96,1.59,2.7,4.29,4.76][i];playing=false})
buttons('focus',['Corpo inteiro','Tratamento'],i=>{focus=i;zoom=1;mark('focus',i)})
$('old').onclick=()=>choose(5);$('return').onclick=()=>choose(previous)
$('one').onclick=()=>gallery(false);$('all').onclick=()=>gallery(true)
$('play').onclick=()=>{if(t>=5)t=0;playing=!playing};$('again').onclick=()=>{t=0;playing=true}
seek.oninput=()=>{playing=false;t=+seek.value/200}
window.onkeydown=e=>{if(e.code==='Space'){e.preventDefault();$('play').click()}if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();playing=false;t=Math.min(5,Math.max(0,t+(e.key==='ArrowRight'?1:-1)/60))}}
$('front').onclick=()=>{yaw=0;pitch=.03};$('side').onclick=()=>{yaw=-1.57;pitch=.05};$('back').onclick=()=>{yaw=-2.79;pitch=.13}
$('leftback').onclick=()=>{yaw=2.61;pitch=.12}
window.onhashchange=()=>choose(Math.max(0,hashes.indexOf(location.hash.slice(1))));window.onhashchange();mark('focus',focus);mark('walk',walk)
function frame(now){
 if(playing){t+=Math.max(0,Math.min(.075,(now-last)/1000))*parseFloat($('rate').value);if(t>5){if($('loop').checked)t%=5;else{playing=false;t=5}}}
 last=now;sample(variant,walk,t)
 let width=stage.clientWidth,height=stage.clientHeight
 if(width&&height){
 if(canvas.width!==Math.floor(width*renderer.getPixelRatio())||canvas.height!==Math.floor(height*renderer.getPixelRatio()))renderer.setSize(width,height,false)
 camera.aspect=width/height;camera.updateProjectionMatrix()
 let d=(focus?2.36:4.04)/zoom,cy=focus?1.248:.9
 camera.position.set(d*sin(yaw)*cos(pitch),cy+d*sin(pitch),d*cos(yaw)*cos(pitch)+.075);camera.lookAt(0,cy,.075);renderer.render(scene,camera)}
 let phase=timings.findLastIndex(a=>t>=a)
 mark('beats',variant===5?-1:phase);$('desc').textContent=variant===5?'Referência aproximada':stages[phase]
 seek.value=t*200;$('clock').textContent=t.toFixed(2)+' / 5.00 s';$('play').textContent=playing?'Pausa':'Reproduzir';requestAnimationFrame(frame)
}
requestAnimationFrame(frame)
