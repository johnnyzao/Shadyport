// Shadyport · Seringa GASPALS v6. The same transformations as the approved
// Chrome study, without its UI, renderer, second actor or decorative geometry.
import * as T from 'three'
import {GLTFLoader} from './loaders/GLTFLoader.js'
const V=(...x)=>new T.Vector3(...x),Q=(...x)=>new T.Quaternion(...x)
class Rig{
 constructor(scene){
  this.group=new T.Group();this.model=scene;this.group.add(scene)
  this.group.updateMatrixWorld(true)
  this.b={}
  scene.traverse(o=>{if(o.isBone)this.b[o.name]={o,q:o.getWorldQuaternion(Q()),p:o.getWorldPosition(V())}})
 }
 pos(n){return this.b[n].o.getWorldPosition(V()).applyMatrix4(this.group.matrixWorld.clone().invert())}
 quat(o){return this.group.getWorldQuaternion(Q()).invert().multiply(o.getWorldQuaternion(Q()))}
 orient(n,q){const b=this.b[n];if(!b)return;b.o.quaternion.copy(this.quat(b.o.parent).invert().multiply(q).multiply(b.q))}
 delta(n){const b=this.b[n];return this.quat(b.o).multiply(b.q.clone().invert())}
}
class Skin{
 constructor(scene,rig){
  this.model=scene;rig.group.add(scene);rig.model.visible=false;rig.group.updateMatrixWorld(true)
  this.b={};this.order=[]
  scene.traverse(o=>{if(o.isBone){this.b[o.name]={o,q:o.getWorldQuaternion(new T.Quaternion()),p:o.getWorldPosition(new T.Vector3())};this.order.push(o.name)}})
  this.rig=rig
 }
 follow(){
  const r=this.rig,gq=r.group.getWorldQuaternion(new T.Quaternion()).invert()
  this.model.position.copy(r.pos('pelvis')).sub(this.b.pelvis.p)
  this.model.updateMatrixWorld(true)
  for(const n of this.order){
   const b=this.b[n];if(!r.b[n])continue
   const want=r.delta(n).multiply(b.q)
   const parent=gq.clone().multiply(b.o.parent.getWorldQuaternion(new T.Quaternion()))
   b.o.quaternion.copy(parent.invert().multiply(want))
   b.o.updateMatrixWorld(true)
  }
 }
 // Só alguns ossos (ex.: um dedo), pela ordem dada: do mais perto do corpo para a ponta.
 followSome(names){
  const r=this.rig,gq=r.group.getWorldQuaternion(new T.Quaternion()).invert()
  for(const n of names){const b=this.b[n];if(!b||!r.b[n])continue
   const parent=gq.clone().multiply(b.o.parent.getWorldQuaternion(new T.Quaternion()))
   b.o.quaternion.copy(parent.invert().multiply(r.delta(n).multiply(b.q)));b.o.updateMatrixWorld(true)}
 }
 hideHead(on){const n=this.b.neck_01?.o;if(n)n.scale.setScalar(on?.001:1)}
}

function fit(driver,body){
 driver.updateMatrixWorld(true);body.updateMatrixWorld(true)
 const want={};body.traverse(o=>{if(o.isBone)want[o.name]=o.getWorldPosition(new T.Vector3())})
 const order=[];driver.traverse(o=>{if(o.isBone)order.push(o)})
 for(const o of order){
  const w=want[o.name];if(!w||!o.parent)continue
  o.parent.updateMatrixWorld(true)
  o.position.copy(o.parent.worldToLocal(w.clone()))
  o.updateMatrixWorld(true)
 }
}

function segOf(name){
 const s=name.endsWith('_l')?'l':name.endsWith('_r')?'r':''
 if(/^(thigh)/.test(name))return 'coxa_'+s
 if(/^calf/.test(name))return 'perna_'+s
 if(/^(foot|ball)/.test(name))return 'pe_'+s
 if(/^upperarm/.test(name))return 'braco_'+s
 if(/^lowerarm/.test(name))return 'antebraco_'+s
 if(/^(hand|index|middle|ring|pinky|thumb)/.test(name))return 'mao_'+s
 if(/^clavicle/.test(name))return 'tronco'
 if(/^(spine_0[45])/.test(name))return 'tronco'
 if(/^(spine_0[123]|pelvis|root)/.test(name))return 'bacia'
 if(/^neck/.test(name))return 'pescoco'
 if(/^head/.test(name))return 'cabeca'
 return null
}

const loader=new GLTFLoader()
const [driver,body,ref,A,B,hinge]=await Promise.all([
 loader.loadAsync('Ladrao.glb'),loader.loadAsync('Street_M.glb'),
 fetch('thief.json').then(r=>r.json()),fetch('syringe.bin').then(r=>r.arrayBuffer()),
 fetch('base.bin').then(r=>r.arrayBuffer()),fetch('hinge.json').then(r=>r.json())])
fit(driver.scene,body.scene)
const r=new Rig(driver.scene),S={syringe:new T.Group()}
r.skin=new Skin(body.scene,r)
let mesh
body.scene.traverse(o=>{if(o.isSkinnedMesh)mesh=o})
const geo=mesh.geometry,verts=[],weights=geo.attributes.skinWeight,ids=geo.attributes.skinIndex
for(let i=0;i<geo.attributes.position.count;i+=3){
 let k=0
 for(let j=1;j<4;j++)if(weights.getComponent(i,j)>weights.getComponent(i,k))k=j
 if(segOf(mesh.skeleton.bones[ids.getComponent(i,k)].name))verts.push(i)
}
function decode(data){
 const dv=new DataView(data),idx={},read=new TextDecoder()
 let p=24
 for(let j=0;j<88;j++){
  const n=dv.getUint16(p,true);p+=2
  idx[read.decode(new Uint8Array(data,p,n))]=4+j*4;p+=n
 }
 return Array.from({length:241},(_,i)=>{
 const f=new Float32Array(data.slice(p+i*1448,p+(i+1)*1448)),world={},rot={}
 for(const [n,b] of Object.entries(ref)){
 const k=idx[n],q=k?Q(...f.slice(k,k+4)):Q(...b.local)
 world[n]=q.premultiply(world[b.parent]||Q()).normalize()
 if(k){const {x,y,z,w}=q.clone().multiply(Q(...b.world).invert());rot[n]=Q(-x,-z,-y,w)}
 }
 const [x,y,z]=ref.pelvis.position
 return {rot,pos:V(f[1]-x,f[3]-z,f[2]-y).multiplyScalar(.01)}
 })
}
const clips=[decode(A),decode(B)],pos=n=>r.skin.b[n].o.getWorldPosition(V())
const smooth=(a,b,t)=>{const u=T.MathUtils.clamp((t-a)/(b-a),0,1);return u*u*(3-2*u)}
const basis=(x,y,z)=>Q().setFromRotationMatrix(new T.Matrix4().makeBasis(x,y,z))
const arrow=(from,to)=>Q().setFromUnitVectors(from.clone().normalize(),to.clone().normalize())
const digit=/^(index|middle|ring|pinky|thumb)_/
const idsThigh=new Set(),triangles=[],indices=geo.index
for(let k=0;k<geo.attributes.position.count;k++){
 for(let j=0;j<4;j++)if(geo.attributes.skinWeight.getComponent(k,j)>.2&&mesh.skeleton.bones[geo.attributes.skinIndex.getComponent(k,j)].name.startsWith('thigh')&&mesh.skeleton.bones[geo.attributes.skinIndex.getComponent(k,j)].name.endsWith('_r'))idsThigh.add(k)
}
for(let i=0;i<(indices?.count||geo.attributes.position.count);i+=3){
 const f=[0,1,2].map(j=>indices?indices.getX(i+j):i+j)
 if(f.some(k=>idsThigh.has(k)))triangles.push(f)
}
function skinTarget(o,axis){
 const ray=new T.Ray(o.clone().addScaledVector(axis,-.28),axis),verts=[],v=k=>verts[k]??=mesh.getVertexPosition(k,V()).applyMatrix4(mesh.matrixWorld)
 const p=V();let near=Infinity
 for(const [a,b,c] of triangles)if(ray.intersectTriangle(v(a),v(b),v(c),false,p))near=Math.min(near,p.distanceTo(ray.origin))
 return near<Infinity?ray.at(near,V()):null
}
function palm(){
 const H=pos('hand_r'),M=pos('middle_01_r'),a=pos('pinky_01_r').sub(pos('index_01_r')).normalize(),x=M.clone().sub(H).projectOnPlane(a).normalize(),y=a.clone().cross(x)
 const C=M.clone().addScaledVector(x,-.018).addScaledVector(y,-.029).addScaledVector(a,.026)
 return {H,M,C,x,y,a}
}
function setDir(n,end,dir,weight){
 const q=r.delta(n),turn=arrow(pos(end).sub(pos(n)),dir)
 r.orient(n,q.clone().slerp(turn.multiply(q),weight));r.skin.followSome([n])
}

function hold(i){
 const w=smooth(35,81,i)*(1-smooth(180,202,i))
 const pose=hinge[i],change=Q(...pose.hand_r).multiply(r.delta('hand_r').invert())
 const saved={}
 for(const n in r.b)if(n.endsWith('_r')&&digit.test(n))saved[n]=change.clone().multiply(r.delta(n))
 for(const [n,q] of Object.entries(pose))r.orient(n,Q(...q))
 for(const [n,q] of Object.entries(saved))r.orient(n,q)
 r.skin.follow()
 const {H,M,C,x,y,a}=palm()
 const surface=w>.99?skinTarget(C.clone().addScaledVector(a,.065),a):null
 if(surface){
 const current=surface.sub(C).dot(a)-.065
 const expected=.0004+.082*(1-smooth(88,102,i)*(1-smooth(175,186,i)))
 const contact=smooth(88,101,i)*(1-smooth(176,185,i))
 C.addScaledVector(a,Math.min(current-.0004,(current-expected)*contact))
 }

 S.syringe.position.copy(C)
 S.syringe.quaternion.copy(basis(a,y,x.clone().negate()))
 const grip=smooth(34,45,i)*(1-smooth(194,204,i))
 if(!grip)return
 const stroke=.011*smooth(112,139,i); const disk=C.clone().addScaledVector(a,-.065+stroke)
 const origin=pos('thumb_01_r'),second=pos('thumb_02_r'),third=pos('thumb_03_r')
 const len=origin.distanceTo(second),len2=second.distanceTo(third)
 const end=disk.clone().addScaledVector(a,-.015).addScaledVector(x,-.016)
 const d=end.clone().sub(origin),l=d.length();d.normalize()
 const k=(len*len-len2*len2+l*l)/(2*l)
 const pole=y.clone().negate().projectOnPlane(d).normalize()
 const joint=origin.clone().addScaledVector(d,k).addScaledVector(pole,Math.sqrt(Math.max(0,len*len-k*k)))
 const tipDir=disk.clone().addScaledVector(a,-.011).sub(end)
 const q3=r.delta('thumb_03_r'),old=third.clone().sub(second)
 setDir('thumb_01_r','thumb_02_r',joint.clone().sub(origin),grip)
 setDir('thumb_02_r','thumb_03_r',end.clone().sub(joint),grip)
 r.orient('thumb_03_r',q3.clone().slerp(arrow(old,tipDir).multiply(q3),grip))
 r.skin.follow()
}


function pose(i){
 r.group.position.y=0;r.group.updateMatrixWorld(true)
 const {rot,pos:p}=clips[1][i]
 r.model.position.copy(p)
 for(const n in r.b)if(rot[n]){
 const support=/^(thigh|calf|foot|ball).*_l$/.test(n)
 const finger=digit.test(n)&&n.endsWith('_r')
 r.orient(n,support?clips[0][i].rot[n]:finger?rot[n].clone().slerp(clips[0][i].rot[n].clone().premultiply(rot.hand_r.clone().multiply(clips[0][i].rot.hand_r.clone().invert())),smooth(30,45,i)*(1-smooth(195,210,i))):rot[n])
 }
 r.group.updateMatrixWorld(true);r.skin.follow()
 hold(i)
 let low=0
 const v=V()
 for(const k of verts)low=Math.min(low,mesh.getVertexPosition(k,v).applyMatrix4(mesh.matrixWorld).y)
 return Math.max(0,-low-.004)
}

// ERGB v2 · the driver uses UE centimetres. The prop is relative to hand_r,
// with its longitudinal +X axis towards the needle.
function exportPose(){
 const names=Object.keys(ref).filter(n=>n!=='root'&&r.b[n])
 const contacts=['hand_l','hand_r','calf_l','calf_r','ball_l','ball_r']
 const xyz=p=>V(p.x,p.z,p.y).multiplyScalar(100)
 const toUE=q=>Q(-q.x,-q.z,-q.y,q.w).normalize()
 const prior={}, rows=[],grip=[]
 const metrics={flexion:0,hingeError:0,forearmStep:0}
 const bind=n=>r.skin.b[n].p.clone()
 const upper=bind('lowerarm_r').sub(bind('upperarm_r'))
 const fore=bind('hand_r').sub(bind('lowerarm_r'))
 const normal=upper.cross(fore).normalize()
 let previousFore
 function continuous(n,q){
  if(prior[n]&&prior[n].dot(q)<0)q.set(-q.x,-q.y,-q.z,-q.w)
  prior[n]=q
  return q.toArray()
 }
 for(let i=0;i<241;i++){
  // The downed loop has no web floor correction. Ease the height into that loop.
  const lift=pose(i)*smooth(0,6,Math.min(i,240-i))
  const armQ=r.delta('upperarm_r'),foreQ=r.delta('lowerarm_r')
  const elbow=pos('lowerarm_r')
  const flexion=elbow.clone().sub(pos('upperarm_r')).angleTo(pos('hand_r').sub(elbow))
  const hingeError=normal.clone().applyQuaternion(armQ).angleTo(normal.clone().applyQuaternion(foreQ))
  metrics.flexion=Math.max(metrics.flexion,T.MathUtils.radToDeg(flexion))
  metrics.hingeError=Math.max(metrics.hingeError,T.MathUtils.radToDeg(hingeError))
  if(previousFore)metrics.forearmStep=Math.max(metrics.forearmStep,T.MathUtils.radToDeg(previousFore.angleTo(foreQ)))
  previousFore=foreQ
  const world={root:Q(...ref.root.world).normalize()}
  for(const n of names)world[n]=toUE(r.delta(n)).multiply(Q(...ref[n].world)).normalize()
  const pelvis=xyz(r.pos('pelvis').sub(r.b.pelvis.p)).add(V(...ref.pelvis.position))
  pelvis.z+=100*lift
  const row=[i/60,...pelvis.toArray()]
  for(const n of names){
   const q=world[ref[n].parent].clone().invert().multiply(world[n]).normalize()
   row.push(...continuous(n,q))
  }
  for(const n of contacts)row.push(100*(r.pos(n).y+lift))
  rows.push(row)
  const inverse=world.hand_r.clone().invert()
  const offset=xyz(S.syringe.position.clone().sub(pos('hand_r'))).applyQuaternion(inverse)
  const rotation=inverse.multiply(toUE(S.syringe.quaternion)).normalize()
  grip.push([...offset.toArray(),...continuous('prop',rotation)])
 }
 return {names,rows,grip,metrics}
}
window.exportPose=exportPose
