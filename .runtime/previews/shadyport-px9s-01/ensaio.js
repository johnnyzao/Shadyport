// Ensaio de pegas e colisões (?ensaio=pegas). Mede a pele real das mãos do Ladrão (malha visível, skinning
// aplicado) contra a malha visível da arma, em todos os fotogramas capturados da PX9-S: mira, baixa, sacar e recarga.
// Tolerância de 1,2 cm (contacto de pele), como no AGENTS.md. Compara a PX9-S atual com candidatos de pega da PX9S.
import * as T from 'three'
const V=(...x)=>new T.Vector3(...x)
const TOL=.012,CONTACT=.005

function handVerts(rig){
 const out=[]
 rig.traverse(o=>{if(!o.isSkinnedMesh)return
  const g=o.geometry,si=g.attributes.skinIndex,sw=g.attributes.skinWeight,names=o.skeleton.bones.map(b=>b.name)
  for(let i=0;i<g.attributes.position.count;i++){let best=0,bw=-1;for(let k=0;k<4;k++){const w=sw.getComponent(i,k);if(w>bw){bw=w;best=si.getComponent(i,k)}}
   const n=names[best],m=n&&n.match(/^(hand|index|middle|ring|pinky|thumb)\w*_(l|r)$/);if(m)out.push({mesh:o,i,side:m[2],bone:n})}})
 return out
}
// Triângulos da arma no referencial do item, com grelhas para paridade (YZ) e distância (3D).
function gunIndex(root,item,filter,keepTri=()=>true){
 item.updateMatrixWorld(true);const toItem=item.matrixWorld.clone().invert(),tris=[]
 root.traverse(o=>{if(!o.isMesh||!filter(o))return;o.updateMatrixWorld(true);const m=toItem.clone().multiply(o.matrixWorld),p=o.geometry.attributes.position,idx=o.geometry.index
  const n=idx?idx.count:p.count;for(let k=0;k<n;k+=3){const v=[0,1,2].map(j=>V().fromBufferAttribute(p,idx?idx.getX(k+j):k+j).applyMatrix4(m));if(keepTri(V().add(v[0]).add(v[1]).add(v[2]).divideScalar(3)))tris.push(new T.Triangle(...v))}})
 const C=.005,yz=new Map(),g3=new Map(),box=new T.Box3()
 const key=(...a)=>a.join(',')
 tris.forEach((t,ti)=>{const b=new T.Box3().setFromPoints([t.a,t.b,t.c]);box.union(b)
  for(let y=Math.floor(b.min.y/C);y<=Math.floor(b.max.y/C);y++)for(let z=Math.floor(b.min.z/C);z<=Math.floor(b.max.z/C);z++){const k=key(y,z);(yz.get(k)||yz.set(k,[]).get(k)).push(ti)}
  const D=.01;for(let x=Math.floor(b.min.x/D);x<=Math.floor(b.max.x/D);x++)for(let y=Math.floor(b.min.y/D);y<=Math.floor(b.max.y/D);y++)for(let z=Math.floor(b.min.z/D);z<=Math.floor(b.max.z/D);z++){const k=key(x,y,z);(g3.get(k)||g3.set(k,[]).get(k)).push(ti)}})
 const ray=new T.Ray(),hit=V()
 function parity(p,dir){const list=yz.get(key(Math.floor(p.y/C),Math.floor(p.z/C)))||[];let n=0;ray.set(p,V(dir,0,0))
  for(const ti of list){const t=tris[ti];if(ray.intersectTriangle(t.a,t.b,t.c,false,hit))n++}return n&1}
 function inside(p){return parity(p,1)&&parity(p,-1)}
 const cp=V()
 function dist(p,maxR=.04){let best=Infinity
  for(let r=1;r<=Math.ceil(maxR/.01);r++){const cx=Math.floor(p.x/.01),cy=Math.floor(p.y/.01),cz=Math.floor(p.z/.01),seen=new Set()
   for(let x=cx-r;x<=cx+r;x++)for(let y=cy-r;y<=cy+r;y++)for(let z=cz-r;z<=cz+r;z++)for(const ti of g3.get(key(x,y,z))||[]){if(seen.has(ti))continue;seen.add(ti);tris[ti].closestPointToPoint(p,cp);best=Math.min(best,cp.distanceTo(p))}
   if(best<=r*.01)return best}
  return best}
 box.expandByScalar(.02)
 return {tris,inside,dist,box}
}
export async function run(E){
 const sec=document.getElementById('checks'),out=document.getElementById('report');sec.hidden=false
 E.setVariant(2);const {rig,pist,itemGroup,held,heldPrevious,sampleClip,poseRig,placeItem}=E
 const verts=handVerts(rig),v=V()
 const C=pist.clips,frames=[]
 frames.push(['mira',sampleClip(C.aim,.25),false],['baixa',sampleClip(C.low,.25),false])
 for(const f of C.draw)if(f.visible===true||f.visible==='True')frames.push(['sacar '+f.time,sampleClip(C.draw,f.time),false])
 for(const f of C.reload)frames.push(['recarga '+f.time,sampleClip(C.reload,f.time),Object.keys(f.parts).length>0])
 const log=s=>{out.textContent+=s+'\n'}
 out.textContent='Vértices das mãos: '+verts.length+' · fotogramas: '+frames.length+'\n'
 const pause=()=>new Promise(r=>setTimeout(r,0))
 let leftShift=null   // [x,y,z] item cm aplicado à mão esquerda nos fotogramas da recarga com t >= 0,5 s
 function measure(index,indexNoMag,list){
  const res={maxR:0,maxL:0,worst:'',over:0,contactR:0,frames:0,bad:0,groups:{}}
  for(const [name,pose,reloading] of list){
   poseRig(pose);placeItem();const toItem=itemGroup.matrixWorld.clone().invert(),G=reloading?indexNoMag:index
   const grp=name.split(' ')[0],gr=res.groups[grp]||(res.groups[grp]={maxR:0,maxL:0,bad:0,frames:0})
   let contact=0,over=0
   const shift=leftShift&&name.startsWith('recarga')&&parseFloat(name.split(' ')[1])>=.5?V(leftShift[0],leftShift[2],leftShift[1]).multiplyScalar(.01):null
   for(const h of verts){h.mesh.getVertexPosition(h.i,v);v.applyMatrix4(h.mesh.matrixWorld).applyMatrix4(toItem);if(shift&&h.side==='l')v.add(shift)
    if(!G.box.containsPoint(v))continue
    const ins=G.inside(v),d=G.dist(v,ins?.05:.012)
    if(!ins){if(h.side==='r'&&d<CONTACT)contact++;continue}
    if(d>TOL)over++
    if(h.side==='r'){if(d>res.maxR){res.maxR=d;res.worst=name+' · '+h.bone}gr.maxR=Math.max(gr.maxR,d)}
    else{if(d>res.maxL){res.maxL=d;res.worstL=name+' · '+h.bone+' @ item cm ('+[v.x,v.z,v.y].map(x=>(x*100).toFixed(1)).join(', ')+')';if(d>res.maxR)res.worst=name+' · '+h.bone}gr.maxL=Math.max(gr.maxL,d)}}
   if(name==='mira')res.contactR=contact
   res.over+=over;if(over){res.bad++;gr.bad++;(res.list||(res.list=[])).push(name+' ('+over+')')}gr.frames++;res.frames++}
  return res}
 const cm=x=>(x*100).toFixed(2)
 const fmt=r=>'dir '+cm(r.maxR)+' · esq '+cm(r.maxL)+' cm · fotogramas >1,2 cm: '+r.bad+'/'+r.frames+' · contacto palma (mira): '+r.contactR+(r.worst?' · pior: '+r.worst:'')
 const groups=r=>Object.entries(r.groups).map(([k,g])=>'   '+k.padEnd(8)+' dir '+cm(g.maxR)+' · esq '+cm(g.maxL)+' cm · >1,2 em '+g.bad+'/'+g.frames).join('\n')
 // Linha de base: PX9-S atual
 held.root.visible=false;heldPrevious.visible=true
 const bAll=gunIndex(heldPrevious,itemGroup,()=>true)
 // Na recarga, a PX9-S mostra o corpo sem o talão (ilha móvel de ShadyportReloadBake: X -22…-16, Z -12…-9,5 cm).
 const bNoMag=gunIndex(heldPrevious,itemGroup,o=>true,c=>!(c.x>-.22&&c.x<-.16&&c.y>-.12&&c.y<-.095))
 const base=measure(bAll,bNoMag,frames)
 log('PX9S atual · '+fmt(base)+'\n'+groups(base))
 heldPrevious.visible=false;held.root.visible=true;await pause()
 // Candidatos da PX9-S: deslocamento do pivot (cm, no modelo) e rotação de alinhamento do punho.
 const hold=frames.filter(f=>f[0]==='mira'||f[0]==='baixa'),results=[]
 for(const pitch of [0,-5,-9.4])for(const dx of [0,.5,1,1.5,2,2.5])for(const dz of [-2.5,-2,-1.5,-1,-.5,0]){
  const cand=E.px9sInItem({dx,dz,pitch});itemGroup.add(cand.root);held.root.visible=false
  const idx=gunIndex(cand.root,itemGroup,o=>true)
  const r=measure(idx,idx,hold);results.push({dx,dz,pitch,r,cand});itemGroup.remove(cand.root)
 }
 held.root.visible=true
 // Ordem: sem violações, menor penetração, mais contacto na palma.
 // Ordem: menor penetração máxima; exige pelo menos 70 % do contacto da palma da PX9-S na mira (dedos não flutuam).
 const minContact=.7*base.contactR
 results.sort((a,b)=>((a.r.contactR<minContact)-(b.r.contactR<minContact))||(Math.max(a.r.maxR,a.r.maxL)-Math.max(b.r.maxR,b.r.maxL))||(b.r.contactR-a.r.contactR))
 log('\nEMBER · candidatos (mira e baixa), melhores 6:')
 for(const c of results.slice(0,6))log('dx '+c.dx+' dz '+c.dz+' pitch '+c.pitch+' → '+fmt(c.r))
 const zero=results.find(c=>!c.dx&&!c.dz&&!c.pitch);log('\nproposta inicial (0,0,0) → '+fmt(zero.r))
 // Verificação completa do melhor, em todos os fotogramas (na recarga sem o carregador, que se move).
 const best=results[0];const cand=E.px9sInItem(best);itemGroup.add(cand.root);held.root.visible=false
 const parts=o=>!/Mag/.test(o.name)
 const full=measure(gunIndex(cand.root,itemGroup,()=>true),gunIndex(cand.root,itemGroup,parts),frames)
 itemGroup.remove(cand.root);held.root.visible=true
 const zf=E.px9sInItem({dx:0,dz:0,pitch:0});itemGroup.add(zf.root);const zfull=measure(gunIndex(zf.root,itemGroup,()=>true),gunIndex(zf.root,itemGroup,parts),frames);itemGroup.remove(zf.root)
 log('\nEMBER proposta inicial (0,0,0) · '+fmt(zfull)+'\n'+groups(zfull))
 log('\nEMBER escolhida dx '+best.dx+' dz '+best.dz+' pitch '+best.pitch+' · '+fmt(full)+'\n'+groups(full)+'\n   mão esq. mais funda: '+full.worstL+(full.bad?'\n  ✗ passa 1,2 cm em '+full.bad+' fotogramas: '+full.list.join(', '):'\n  ✓ dentro de 1,2 cm'))
 // Correção da mão esquerda no fim da recarga (deslocamento rígido da mão, aproxima um ajuste de IK).
 const cand2=E.px9sInItem(best);itemGroup.add(cand2.root);const gA=gunIndex(cand2.root,itemGroup,()=>true),gN=gunIndex(cand2.root,itemGroup,parts)
 const late=frames.filter(f=>f[0].startsWith('recarga')&&parseFloat(f[0].split(' ')[1])>=.5),fixes=[]
 for(const sh of [[1,0,0],[2,0,0],[2.5,0,0],[3,0,0],[2,0,-1],[2.5,0,-1],[2,1,0],[2,-1,0],[0,0,-2],[1.5,0,-1.5]]){leftShift=sh;const r=measure(gA,gN,late);fixes.push({sh,maxL:r.maxL,bad:r.bad,n:r.frames})}
 leftShift=null;itemGroup.remove(cand2.root)
 fixes.sort((a,b)=>a.bad-b.bad||a.maxL-b.maxL)
 log('\nMÃO ESQUERDA · recarga t ≥ 0,5 s, deslocamento (x frente, y lado, z cima, cm):')
 for(const f of fixes)log('   '+JSON.stringify(f.sh)+' → esq '+cm(f.maxL)+' cm · >1,2 em '+f.bad+'/'+f.n)
 window.__pegas={fixes,base,zfull,best:{dx:best.dx,dz:best.dz,pitch:best.pitch,full},top:results.slice(0,6).map(c=>({dx:c.dx,dz:c.dz,pitch:c.pitch,...c.r})),zero:zero.r,verts:verts.length,frames:frames.length}
 // Anatomia (anatomia.js do estudo de knockdown): amplitudes articulares e pele contra o próprio corpo.
 try{
  const {Anatomy}=await import('./anatomia.js'),bones=E.bones,quat=o=>o.getWorldQuaternion(new T.Quaternion())
  const R={b:bones,skin:{b:bones,model:rig},pos:n=>bones[n].o.getWorldPosition(V()),delta:n=>quat(bones[n].o).multiply(bones[n].q.clone().invert())}
  for(const n in bones)bones[n].o.quaternion.copy(bones[n].local);rig.updateMatrixWorld(true)
  const A=new Anatomy(R),bad={},hits={};let n=0
  for(const [name,pose] of frames.filter((f,i)=>i<2||i%3===0)){poseRig(pose);const l=A.limits();for(const k in l)bad[k]=Math.max(bad[k]??-1e9,Math.abs(l[k]))
   const c=A.collisions(null,TOL);for(const k in c)if(!k.startsWith('chão'))hits[k]=Math.max(hits[k]??0,c[k].d);n++}
  log('\nANATOMIA (anatomia.js, '+n+' fotogramas da captura da PX9-S, sem alterações de pose):')
  log('   amplitudes fora do limite: '+(Object.keys(bad).length?JSON.stringify(bad):'nenhuma'))
  log('   pele no próprio corpo > 1,2 cm: '+(Object.keys(hits).length?Object.entries(hits).map(([k,d])=>k+' '+cm(d)).join(', '):'nenhuma'))
  window.__anatomia={bad,hits,n}
 }catch(e){log('anatomia.js falhou: '+e.message)}
 log('\nconcluído')
}
