// Palco comum: luz, chão, dois corredores (caído e quem reanima) e câmaras.
import * as T from 'three'
import {GLTFLoader} from './loaders/GLTFLoader.js'
import {Rig} from './motor.js'
import {Anatomy} from './anatomia.js'

export async function stage(canvas){
 const renderer=new T.WebGLRenderer({canvas,antialias:true,alpha:true,preserveDrawingBuffer:true})
 renderer.setPixelRatio(Math.min(1.5,devicePixelRatio))
 renderer.shadowMap.enabled=true;renderer.shadowMap.type=T.PCFSoftShadowMap
 const scene=new T.Scene(),camera=new T.PerspectiveCamera(32,1,.02,80)
 scene.add(new T.HemisphereLight(0xfffaf0,0xb9c2c3,1.7))
 const sun=new T.DirectionalLight(0xfff6e8,2.5);sun.position.set(2.5,6,3.5);sun.castShadow=true
 sun.shadow.mapSize.set(2048,2048);Object.assign(sun.shadow.camera,{left:-3,right:3,top:3,bottom:-3,near:.5,far:20});sun.shadow.bias=-.0004;sun.shadow.normalBias=.02
 scene.add(sun,sun.target)
 const fill=new T.DirectionalLight(0xe8f0ff,.9);fill.position.set(-3,3,-4);scene.add(fill)
 const ground=new T.Mesh(new T.PlaneGeometry(40,40),new T.ShadowMaterial({opacity:.22}));ground.rotation.x=-Math.PI/2;ground.receiveShadow=true;scene.add(ground)
 const grid=new T.GridHelper(40,160,0x69756f,0x79867f);grid.material.transparent=true;grid.material.opacity=.16;scene.add(grid)
 const loader=new GLTFLoader()
 const load=async()=>{const s=(await loader.loadAsync('./Ladrao.glb')).scene;s.traverse(o=>{if(o.isMesh){o.castShadow=true;o.receiveShadow=true;o.frustumCulled=false}});return s}
 const [a,b,c,d]=await Promise.all([load(),load(),body(loader,0xb07a55),body(loader,0x8a5a3c)])
 // A IK calcula com as proporções do corpo que se vê: as articulações do condutor passam para as do
 // corpo de rua (as rotações de referência do SK_Ladrao mantêm-se, por isso a gravação não muda).
 if(c&&d){fit(a,c);fit(b,d)}
 const patient=new Rig(a),helper=new Rig(b)
 if(c&&d){patient.skin=new Skin(c,patient);helper.skin=new Skin(d,helper)
  // Superfície real do tronco de cada corpo: as mãos do outro param à pele.
  patient.surf=new Anatomy(patient);helper.surf=new Anatomy(helper)}
 patient.others.r=helper;helper.others.p=patient
 scene.add(patient.group,helper.group)
 // Seringa: autoinjetor de 13 cm, preso à mão direita como o HandGrip_R do jogo.
 const syringe=new T.Group()
 const barrel=new T.Mesh(new T.CylinderGeometry(.011,.011,.105,16),new T.MeshStandardMaterial({color:0xe8e4da,roughness:.45}))
 const cap=new T.Mesh(new T.CylinderGeometry(.0125,.0125,.03,16),new T.MeshStandardMaterial({color:0xef522b,roughness:.5}));cap.position.y=.066
 const tip=new T.Mesh(new T.CylinderGeometry(.008,.011,.018,16),new T.MeshStandardMaterial({color:0x2a7f83,roughness:.4}));tip.position.y=-.06
 syringe.add(barrel,cap,tip);syringe.traverse(o=>{if(o.isMesh)o.castShadow=true})
 scene.add(syringe)
 return {renderer,scene,camera,patient,helper,syringe,grid,sun}
}

// Coloca a seringa na mão direita: eixo ao longo do punho fechado, ponta para o lado do mindinho.
export function holdSyringe(S,rig,on,thrown){
 rig=rig.skin||rig
 S.syringe.visible=on
 if(!on)return
 if(thrown){S.syringe.position.set(...thrown.p);S.syringe.quaternion.setFromEuler(new T.Euler(...thrown.r));return}
 const hand=rig.b.hand_r.o,m=rig.b.middle_01_r.o,p=rig.b.pinky_01_r.o,i=rig.b.index_01_r.o
 const w=o=>o.getWorldPosition(new T.Vector3())
 const H=w(hand),M=w(m),P=w(p),I=w(i)
 const across=I.clone().sub(P).normalize(),fwd=M.clone().sub(H).normalize()
 const palm=fwd.clone().cross(across).normalize()
 const center=H.clone().addScaledVector(fwd,.055).addScaledVector(palm,-.028)
 S.syringe.position.copy(center)
 const m4=new T.Matrix4().makeBasis(fwd.clone().cross(across.clone().negate()).normalize(),across.clone().negate(),fwd)
 S.syringe.quaternion.setFromRotationMatrix(m4)
}

export function frame(S,w,h,view,target,dist){
 const {renderer,camera,scene}=S
 renderer.setSize(w,h,false);camera.aspect=w/h
 if(view.fp){
  camera.fov=2*Math.atan(Math.tan(47*Math.PI/180)/camera.aspect)*180/Math.PI
  camera.position.copy(view.eye);camera.up.set(0,1,0);camera.lookAt(view.look)
 }else{
  camera.fov=32
  const {yaw,pitch}=view,d=dist
  camera.position.set(target.x+d*Math.sin(yaw)*Math.cos(pitch),target.y+d*Math.sin(pitch),target.z+d*Math.cos(yaw)*Math.cos(pitch))
  camera.lookAt(target)
 }
 camera.near=view.fp?.03:.05
 camera.updateProjectionMatrix();renderer.render(scene,camera)
}

// Corpo de rua (SK_Rua_M) a seguir o esqueleto SK_Ladrao, como no jogo: cada osso recebe a rotação
// do condutor em relação à pose de referência e mantém as suas próprias articulações.
async function body(loader,skin){
 let s
 try{s=(await loader.loadAsync('./Rua_M.glb')).scene}catch{return null}
 s.traverse(o=>{
  if(!o.isMesh)return
  o.castShadow=o.receiveShadow=true;o.frustumCulled=false
  const g=o.geometry,pos=g.attributes.position,col=new Float32Array(pos.count*3),v=new T.Vector3()
  const a=new T.Color(skin),short=new T.Color(0xd9602e)
  g.computeBoundingBox();const bb=g.boundingBox,ax=bb.max.y-bb.min.y>bb.max.z-bb.min.z?'y':'z',lo=bb.min[ax],H=bb.max[ax]-lo
  for(let i=0;i<pos.count;i++){
   v.fromBufferAttribute(pos,i)
   const h=(v[ax]-lo)/H,x=Math.abs(v.x)/H
   const c=h>.305&&h<.555&&x<.13?short:a
   col.set([c.r,c.g,c.b],i*3)
  }
  g.setAttribute('color',new T.BufferAttribute(col,3))
  o.material=new T.MeshStandardMaterial({vertexColors:true,roughness:.82,metalness:0})
 })
 return s
}
export class Skin{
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
