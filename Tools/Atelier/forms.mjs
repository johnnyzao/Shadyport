// Clay studies, local axes in metres. Purely cosmetic meshes.
import * as T from 'three'
import {RoundedBoxGeometry} from 'three/addons/geometries/RoundedBoxGeometry.js'
import {GLTFExporter} from 'three/addons/exporters/GLTFExporter.js'
import fs from 'node:fs'
globalThis.FileReader=class {
 async readAsArrayBuffer(blob){this.result=await blob.arrayBuffer();this.onloadend()}
 async readAsDataURL(blob){this.result='data:application/octet-stream;base64,'+Buffer.from(await blob.arrayBuffer()).toString('base64');this.onloadend()}
}
const ink=0x172b37, slate=0x345061, salt=0xffefcd, coral=0xf15f40, mint=0x30b9a2, gold=0xffbf39, night=0x101f2a
const mats=new Map()
function mat(color){
 if(!mats.has(color))mats.set(color,new T.MeshStandardMaterial({color,roughness:.82,name:'C2_'+color.toString(16)}))
 return mats.get(color)
}
function group(name,parent,x=0,y=0,z=0){
 const o=new T.Group();o.name=name;o.position.set(x,y,z);parent?.add(o);return o
}
function form(parent,c,x,y,z,w,h,d,r=.012,a=0){
 const geo=r<0?new T.SphereGeometry(.5,16,10):new RoundedBoxGeometry(w,h,d,2,r)
 const o=new T.Mesh(geo,mat(c));if(r<0)o.scale.set(w,h,d)
 o.position.set(x,y,z);o.rotation.z=a;parent.add(o);return o
}
function prop(long){
 const root=group(long?'Marola':'Pisco')
 const add=(...p)=>form(root,...p)
 const coat=long?coral:mint
 // Bold split colours, scalloped clay edges and the port's gull emblem.
 if(long){
  add(ink,.224,.002,0,.19,.063,.058)
  add(slate,.306,-.009,0,.137,.098,.068,.024,.1)
  add(night,.37,-.014,0,.032,.128,.071,.012,.08)
  add(salt,.287,.026,0,.129,.033,.072)
  add(ink,-.294,.037,0,.162,.042,.044)
  add(slate,-.377,.037,0,.079,.062,.064,.016)
  add(gold,-.395,.037,0,.016,.063,.066)
  add(coat,-.171,.036,0,.201,.092,.084,.023)
  add(ink,-.148,.076,0,.198,.023,.064)
  add(slate,-.13,-.09,0,.091,.156,.061,.018,-.22)
  add(night,-.15,-.157,0,.101,.034,.067,.01,-.22)
  add(gold,-.135,-.117,0,.094,.021,.063,.006,-.22)
  add(ink,.04,.098,0,.095,.044,.058,.013)
  add(mint,.037,.113,0,.063,.026,.059)
 }else{
  add(ink,-.171,.037,0,.225,.055,.057,.024)
  add(slate,-.196,.037,0,.154,.059,.059,.023)
  add(gold,-.255,.037,0,.014,.061,.062)
  add(ink,-.007,.006,0,.194,.053,.064)
 }
 add(ink,.071,-.081,0,.069,.154,.06,.021,.29)
 add(slate,.076,-.086,0,.071,.106,.064,.018,.29)
 add(coat,.09,-.145,0,.081,.029,.067,.008,.29)
 add(slate,.024,.016,0,.208,.089,.076,.019)
 add(long?salt:coat,.023,.054,0,.222,.067,.079,.017)
 add(night,.018,.004,0,.168,.011,.078)
 for(let s of [-1,1]){
  for(let i=0;i<5;i++)add(long?ink:salt,long?-.231+i*.03:.035+i*.016,long?.035:.057,s*.041,.009,.038,.006,.003,-.23)
  for(let i of [-1,1]) add(long?coral:salt,-.037+i*.014,.051,s*.041,.036,.011,.006,.003,.43*i)
  add(gold,.103,.015,s*.04,.017,.017,.008,-1)
  for(let k=0;k<3;k++) add(ink,.064+k*.007,-.065-k*.024,s*.031,.049,.008,.006,.003,.29)
 }
 return root
}
function arms(){
 const o=group('Gesto')
 for(const s of [-1,1]){
  const right=s>0
  const w=group(right?'LuvaD':'LuvaE',o,right?.075:-.205,-.085,right?.012:-.037)
  const add=(...p)=>form(w,...p)
  let a=right?-.87:-2.18
  // Tapered sleeves and cuff. Fingers wrap into the palm in two rows.
  const span=new T.Vector3(right?.24:.225,-.27,right?.115:-.26)
  const sleeve=group(right?'PulsoD':'PulsoE',w)
  sleeve.quaternion.setFromUnitVectors(new T.Vector3(0,1,0),span.clone().normalize())
  form(sleeve,ink,0,.252,0,.143,.286,.149,.046)
  form(sleeve,slate,0,.119,0,.123,.114,.132,.032)
  form(sleeve,right?coral:mint,0,.092,0,.129,.041,.134,.014)
  form(sleeve,salt,0,.119,0,.126,.012,.133,.005)
  add(night,0,.008,0,.099,.103,.115,-1)
  add(slate,0,.019,right?.038:-.035,.088,.085,.051,.02,.15)
  for(let i=0;i<4;i++){
   const x=right?-.042-i*.002:-.036+i*.024
   const y=right?.05-i*.022:.046-.006*Math.abs(i-1)
   add(ink,x,y,0,right?.043:.025,right?.024:.057,.092,.011,right?.07:-.08)
   add(slate,x,y,right?.039:.04,right?.035:.022,right?.02:.041,.031,.009)
  }
  add(ink,.016,.058,right?-.038:.038,.088,.038,.038,-1,.43)
  add(gold,.008,.014,right?.065:-.061,.035,.012,.008,.003,.26)
 }
 return o
}
function takes(root){
 const clips=[]
 const left=root.getObjectByName('LuvaE')
 for(const [name,d] of [['Andar',.84],['Recolher',1.25],['Agachar',1.55],['Deslizar',1.15]]){
  const times=[],pos=[],rot=[],hand=[],wrist=[]
  for(let n=0;n<=36;n++){
   const f=n/36,a=f*Math.PI*2,b=Math.sin(f*Math.PI)**2
   const u=name==='Andar',v=name==='Recolher',c=name==='Agachar'
   times.push(f*d)
   pos.push(...(u?[.003*Math.sin(a),.011*Math.sin(2*a),.016*Math.sin(a)]:v?[.07*b,-.255*b,.06*b]:c?[.035*b,-.086*b,.012*b]:[.053*b,-.105*b,.041*b]))
   rot.push(...new T.Quaternion().setFromEuler(new T.Euler(...(u?[.025*Math.sin(a),.02*Math.sin(a),.025*Math.sin(2*a)]:v?[.55*b,.07*b,.82*b]:c?[.1*b,.05*b,.09*b]:[.38*b,-.19*b,.13*b]))).toArray())
   hand.push(...left.position.clone().add(new T.Vector3(v?.135*b:0,v?-.18*b:0,v?-.055*b:0)).toArray())
   wrist.push(...new T.Quaternion().setFromEuler(new T.Euler(v?.65*b:0,u?.035*Math.sin(a):0,v?-.46*b:0)).toArray())
  }
  clips.push(new T.AnimationClip(name,d,[new T.VectorKeyframeTrack('Gesto.position',times,pos),new T.QuaternionKeyframeTrack('Gesto.quaternion',times,rot),new T.VectorKeyframeTrack('LuvaE.position',times,hand),new T.QuaternionKeyframeTrack('LuvaE.quaternion',times,wrist)]))
 }
 return clips
}
const base=process.argv[2]
for(const root of [prop(true),prop(false),arms()]){
 const scene=new T.Scene();scene.add(root)
 const bytes=await new GLTFExporter().parseAsync(scene,{binary:true,animations:root.name==='Gesto'?takes(root):[]})
 fs.writeFileSync(base+'/'+root.name+'.glb',new Uint8Array(bytes))
}