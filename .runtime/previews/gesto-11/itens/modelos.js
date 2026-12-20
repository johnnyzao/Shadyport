import * as T from 'three'
const json=async name=>{const response=await fetch('itens/modelos/'+name+'.json');if(!response.ok)throw Error(name);return response.json()}
const [meshes,colors]=await Promise.all([json('meshes'),json('cores')])
export const catalog=[]
const put=(id,name,group,mesh,clip,material)=>catalog.push({id,name,group,mesh,clip,material})
for(const [i,name] of ['MK4A','PX9S','R880','AWX','KA47','MX7','GR12'].entries())
 put(name.toLowerCase(),['MK4-A','PX9-S','R-880','AWX','KA-47','MX7','GR-12'][i],'Estaleiro','SM_'+name,['rifle','pistol'][i]||'design'+i)
for(const name of ['Nevoa','Sismo','Lume','Breu','Farol','Alga','Eco'])put(name.toLowerCase(),name==='Nevoa'?'Névoa':name,'Caldeira',name,'utility')
for(const [id,title,mesh,paint] of [['plate','Carvão','SM_Carvao'],['dobra','Dobra','Cylinder','M_foam'],['cafe','Café','Cylinder','M_amber'],['fonte','Fonte','Cylinder','M_sea'],['conserva','Conserva','Cylinder','M_steel'],['posto','Posto 9','Cube','M_red'],['estiva','Estiva','Cube','M_steel']])put(id,title,'Consumo',mesh,id,paint)
put('mala','Mala','Transporte','SM_MareBag','bag')
put('colete','Colete','Equipar',null,'vest')
put('livre','Mãos livres','Sem objeto',null,'free')
const cache=new Map()
function paint(name){
 const color=colors[name]||'#43494c'
 return new T.MeshStandardMaterial({color:Array.isArray(color)?new T.Color(...color):new T.Color(color),roughness:.65,metalness:.065,side:T.DoubleSide})
}
async function load(name,material){
 const response=await fetch('itens/modelos/'+name+'.bin')
 if(!response.ok||!meshes[name])throw Error('Malha em falta '+name)
 const bytes=await response.arrayBuffer(),object=new T.Group()
 let offset=0
 for(const [mat,n,k] of meshes[name]){
  const g=new T.BufferGeometry(),buf=new T.InterleavedBuffer(new Float32Array(bytes,offset,n*6),6)
  g.setAttribute('position',new T.InterleavedBufferAttribute(buf,3,0))
  g.setAttribute('normal',new T.InterleavedBufferAttribute(buf,3,3))
  offset+=n*24
  const indices=new Uint32Array(bytes,offset,k)
  offset+=k*4
  g.setIndex(new T.BufferAttribute(indices,1))
  const part=new T.Mesh(g,paint(material||mat))
  object.add(part)
 }
 if(offset!==bytes.byteLength)throw Error('Geometria incompleta '+name)
 return object
}
export function geometry(name,material){
 const key=name+':'+material
 if(!cache.has(key))cache.set(key,load(name,material))
 return cache.get(key)
}
export async function makeObjects(){
 const parts={},objects={}
 await Promise.all(catalog.map(async a=>{
  if(a.mesh)objects[a.id]=(await geometry(a.mesh,a.material)).clone()
 }))
 await Promise.all(Object.keys(meshes).filter(k=>/_Fixed|_Piece|SM_Bevel|Cylinder/.test(k)).map(async k=>{
  parts[k]=await geometry(k,k==='Cylinder'?'MI_brass':k==='SM_Bevel'?'MI_coal':undefined)
 }))
 return {objects,parts}
}
