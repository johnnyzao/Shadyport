import * as T from 'three'
import {GLTFLoader} from './loaders/GLTFLoader.js'
import {Rig} from './motor.js'
import {Anatomy} from './anatomia.js'

// jogo: o corpo de rua copia as articulações de SK_Ladrao, como o LeaderPose do Unreal (BakeGestos.cjs).
export async function stage(canvas,{jogo=false}={}){
 const renderer=new T.WebGLRenderer({canvas,antialias:true,alpha:true,preserveDrawingBuffer:true})
 renderer.setPixelRatio(Math.min(1.5,devicePixelRatio))
 renderer.shadowMap.enabled=true;renderer.shadowMap.type=T.PCFSoftShadowMap
 const scene=new T.Scene(),camera=new T.PerspectiveCamera(32,1,.02,80)
 scene.add(new T.HemisphereLight(0xfffaf0,0xb9c2c3,1.7))
 const sun=new T.DirectionalLight(0xfff6e8,2.5);sun.position.set(2.5,6,3.5);sun.castShadow=true
 sun.shadow.mapSize.set(1024,1024);Object.assign(sun.shadow.camera,{left:-3,right:3,top:3,bottom:-3,near:.5,far:20});sun.shadow.bias=-.0004;sun.shadow.normalBias=.02
 scene.add(sun,sun.target)
 const fill=new T.DirectionalLight(0xe8f0ff,.9);fill.position.set(-3,3,-4);scene.add(fill)
 const ground=new T.Mesh(new T.PlaneGeometry(40,40),new T.ShadowMaterial({opacity:.22}));ground.rotation.x=-Math.PI/2;ground.receiveShadow=true;scene.add(ground)
 const grid=new T.GridHelper(40,160,0x69756f,0x79867f);grid.material.transparent=true;grid.material.opacity=.16;scene.add(grid)
 const loader=new GLTFLoader()
 const load=async()=>{const s=(await loader.loadAsync('./Ladrao.glb')).scene;s.traverse(o=>{if(o.isMesh){o.castShadow=true;o.receiveShadow=true;o.frustumCulled=false}});return s}
 const [a,c]=await Promise.all([load(),body(loader,0xb07a55)])
 if(!jogo)fit(a,c)
 const patient=new Rig(a)
 patient.skin=new Skin(c,patient,jogo)
 patient.surf=new Anatomy(patient)
 scene.add(patient.group)
 patient.mao=jogo
 return {renderer,scene,camera,patient,grid,sun,jogo}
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
 constructor(scene,rig,joints=false){
  this.joints=joints;this.model=scene;rig.group.add(scene);rig.model.visible=false;rig.group.updateMatrixWorld(true)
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
   if(this.joints)b.o.position.copy(b.o.parent.worldToLocal(r.group.localToWorld(r.pos(n))))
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
   if(this.joints)b.o.position.copy(b.o.parent.worldToLocal(r.group.localToWorld(r.pos(n))))
   const parent=gq.clone().multiply(b.o.parent.getWorldQuaternion(new T.Quaternion()))
   b.o.quaternion.copy(parent.invert().multiply(r.delta(n).multiply(b.q)));b.o.updateMatrixWorld(true)}
 }
 hideHead(on){const n=this.b.neck_01?.o;if(n)n.scale.setScalar(on?.001:1)}
}

export function fit(driver,body){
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

