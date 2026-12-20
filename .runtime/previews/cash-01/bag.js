import * as T from 'three'
import {GLTFLoader} from './loaders/GLTFLoader.js'
const V=(...x)=>new T.Vector3(...x)
const smooth=(a,b,x)=>T.MathUtils.smoothstep(x,a,b)
export async function makeBag(scene){
 const bag=(await new GLTFLoader().loadAsync('Duffel.glb')).scene
 const pieces=[]
 bag.traverse(o=>{
  if(o.name.startsWith('SM_CashStack')||o.name==='Strap_Display')o.visible=false
  if(!o.isMesh||o.parent?.visible===false||!o.visible)return
  o.castShadow=o.receiveShadow=true
  o.material.side=T.DoubleSide
  const g=o.geometry,src=g.attributes.position
  const closed=src.clone()
  for(let i=0;i<src.count;i++){
   const x=src.getX(i),y=src.getY(i),z=src.getZ(i)
   const top=.192+.0065*Math.cos(33*x-25*z)-.0045*Math.sin(50*z)+.4*x*x
   const pinch=smooth(-.085,-.004,y-top)*(1-smooth(.16,.225,Math.abs(x)))
   closed.setXYZ(i,x,y+pinch*.022,z*(1-.956*pinch))
  }
  g.morphAttributes.position=[closed]
  o.updateMorphTargets()
  pieces.push(o)
 })
 scene.add(bag)
 const silver=new T.MeshStandardMaterial({color:0xb6b8ad,metalness:.65,roughness:.36})
 const slider=new T.Group();bag.add(slider)
 function add(g,x,y,z,m=silver){const a=new T.Mesh(g,m);a.position.set(x,y,z);a.castShadow=true;slider.add(a);return a}
 add(new T.BoxGeometry(.029,.012,.014),0,0,0)
 const pull=add(new T.TorusGeometry(.012,.0025,8,24),0,.017,0);pull.scale.y=1.35
 const grip=add(new T.BoxGeometry(.017,.041,.009),0,.046,0,new T.MeshStandardMaterial({color:0xca632b,roughness:.65}))
 let state=0
 function pose(x,side,opening,weight,reach,orbit){
  state=opening
  const angle=orbit.angle,z=orbit.forward
  const lateral=Math.sin(angle)
  bag.position.set(x+side*(.326*lateral+.021*(1-orbit.draw)),.944-.126*orbit.draw+.019*orbit.bob-.018*reach,-.59-.265*Math.cos(angle)+z)
  bag.rotation.set(-.04,-side*angle,-side*(.27*(1-orbit.draw)+.045*weight),'YXZ')
  bag.scale.set(1,1,1)
  for(const o of pieces)o.morphTargetInfluences[0]=1-opening
  const sx=side*(.004+.142*opening),sz=-.073*opening
  slider.position.set(sx,.192+.0065*Math.cos(33*sx-25*sz)-.0045*Math.sin(50*sz)+.4*sx*sx+.022*(1-opening)+.006,sz)
  slider.rotation.z=side*.51*opening
  bag.updateMatrixWorld(true)
  return grip.getWorldPosition(V())
 }
 return {bag,pose,grip,get opening(){return state}}
}
export function sling(scene){
 const geo=new T.BufferGeometry(),n=60
 const p=new T.BufferAttribute(new Float32Array((n+1)*6),3),idx=[]
 for(let i=0;i<n;i++){let a=2*i;idx.push(a,a+1,a+2,a+1,a+3,a+2)}
 geo.setAttribute('position',p);geo.setIndex(idx)
 const band=new T.Mesh(geo,new T.MeshStandardMaterial({color:0x1e2026,roughness:.8,side:T.DoubleSide}))
 scene.add(band);band.castShadow=band.receiveShadow=true;band.frustumCulled=false
 const buckle=new T.Mesh(new T.BoxGeometry(.046,.036,.009),new T.MeshStandardMaterial({color:0x525258,metalness:.65,roughness:.38}))
 scene.add(buckle)
 return (bag,shoulder,chest,waist,side)=>{
  band.visible=buckle.visible=bag.visible
  if(!bag.visible)return
  const toWorld=v=>bag.localToWorld(v)
  const a=toWorld(V(side*.198,.164,-.024)),b=toWorld(V(-side*.195,.164,-.013))
  const front=chest.clone().add(V(-side*.098,.105,.097))
  const rear=chest.clone().add(V(-side*.10,.007,-.167))
  const t=bag.userData.draw||0
  const sideHold=waist.clone().add(V(side*.224,.031,.011))
  const draw=mix(sideHold,mix(a,front,.33),t)
  const latch=chest.clone().add(V(-side*(.088-.018*t),.057-.002*t,.152+.024*t))
  const outer=waist.clone().add(V(side*.245,.045,-.116))
  const end=mix(mix(rear,b,.56),outer,Math.min(1,Math.abs(bag.rotation.y)*.65))
  const curve=new T.CatmullRomCurve3([
    a,draw,latch,front,
    shoulder.clone().add(V(side*.029,.017,.068)),shoulder.clone().add(V(side*.045,.043,0)),
    shoulder.clone().add(V(side*.033,.008,-.119)),rear,end,b
  ])
  let prev=V(1,0,0)
  for(let i=0;i<=n;i++){
   let t=i/n,c=curve.getPoint(t),d=curve.getTangent(t)
   let across=V(1,0,0).projectOnPlane(d)
   if(across.length()<.24)across=prev.clone().projectOnPlane(d)
   across.normalize()
   if(across.dot(prev)<0)across.negate()
   prev=across.clone();across.multiplyScalar(t>.28&&t<.62?.022:.016)
   for(let j=0;j<2;j++){let v=c.clone().addScaledVector(across,j?1:-1);p.setXYZ(i*2+j,v.x,v.y,v.z)}
   if(i===13){buckle.position.copy(c);buckle.quaternion.setFromRotationMatrix(new T.Matrix4().makeBasis(prev,d,prev.clone().cross(d)))}
  }
  p.needsUpdate=true;geo.computeVertexNormals();return buckle.position.clone()
 }
}
function mix(a,b,x){return a.clone().lerp(b,x)}

