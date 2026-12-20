const fs=require('fs')
let out='#pragma once\n// Generated from the Estaleiro GLBs by Tools/kill_icons.cjs. Coordinates on a 55 x 22 HUD grid.\nnamespace ShadyportKillIcons\n{\n    struct FSpan { uint8 X,Y,W,H; };\n'
const names=['Vaga','Brasa','Salina','Falesia','Duna','Norte','Basalto','Corrente','Ancora']
// Later weapons keep their GLB in their own folder; flip when the barrel points along +X.
const own={Basalto:{file:'Assets/Equipamento/Armas/Basalt/SM_Basalt_Silhueta.glb',flip:-1},Norte:{file:'Assets/Equipamento/Armas/Northwind/SM_Northwind_Silhueta.glb',flip:-1},Salina:{file:'Assets/Equipamento/Armas/Brine/Brine.glb',flip:-1},Corrente:{file:'Assets/Equipamento/Armas/Riptide/SM_Riptide.glb',flip:-1},Ancora:{file:'Assets/Equipamento/Armas/Anchor/Anchor.glb',flip:-1}}
for(const name of names){
 const b=fs.readFileSync(own[name]?.file||'Assets/Armas/Estaleiro/Modelos/'+name+'.glb'), end=20+b.readUInt32LE(12), j=JSON.parse(b.toString('utf8',20,end))
 function data(id){const a=j.accessors[id],v=j.bufferViews[a.bufferView],T=({5126:Float32Array,5123:Uint16Array,5125:Uint32Array})[a.componentType];return new T(b.buffer,b.byteOffset+end+8+(v.byteOffset||0)+(a.byteOffset||0),a.count*(a.type=='VEC3'?3:1))}
 const meshes=j.meshes.flatMap(m=>m.primitives).map(p=>[data(p.attributes.POSITION),data(p.indices)])
 if(own[name]){
  meshes.length=0
  for(const n of j.nodes)if(n.mesh!=null)for(const p of j.meshes[n.mesh].primitives){
   const v=Float32Array.from(data(p.attributes.POSITION)),o=n.translation||[0,0,0]
   for(let i=0;i<v.length;i++)v[i]=(v[i]+o[i%3])*(i%3?1:own[name].flip)
   meshes.push([v,data(p.indices)])
  }
 }
 let l=Infinity,r=-Infinity,t=-Infinity,d=Infinity
 for(const [v] of meshes)for(let i=0;i<v.length;i+=3){l=Math.min(l,v[i]);r=Math.max(r,v[i]);t=Math.max(t,v[i+1]);d=Math.min(d,v[i+1])}
 const s=Math.min(55/(r-l),22/(t-d)),grid=Array.from({length:22},()=>Array(55).fill(0))
 for(const [v,idx] of meshes){
 const X=i=>27.5-s*(v[3*i]-(l+r)/2),Y=i=>11-s*(v[3*i+1]-(t+d)/2)
 for(let i=0;i<idx.length;i+=3){
 const a=idx[i],b=idx[i+1],c=idx[i+2],x=X(a),y=Y(a),u=X(b)-x,w=Y(b)-y,h=X(c)-x,k=Y(c)-y,det=u*k-w*h
 if(Math.abs(det)<1e-8)continue
 for(let py=Math.max(0,Math.floor(Math.min(y,y+w,y+k)));py<Math.min(22,Math.max(y,y+w,y+k));py++)
 for(let px=Math.max(0,Math.floor(Math.min(x,x+u,x+h)));px<Math.min(55,Math.max(x,x+u,x+h));px++){
 const m=((px+.5-x)*k-(py+.5-y)*h)/det,n=((py+.5-y)*u-(px+.5-x)*w)/det
 if(m>=0&&n>=0&&m+n<=1)grid[py][px]=1
 }
 }}
 const spans=[]
 grid.forEach((row,y)=>{for(let x=0;x<55;){if(!row[x]){x++;continue}let start=x;while(row[x])x++;let old=spans.find(p=>p[0]==start&&p[2]==x-start&&p[1]+p[3]==y);if(old)old[3]++;else spans.push([start,y,x-start,1])}})
 if(!spans.length)throw Error(name)
 console.log(name,spans.length);if(process.argv.includes(name))console.log(grid.map(row=>row.map(v=>v?'#':' ').join('')).join('\n'))
 out+='    inline constexpr FSpan '+name+'[]={\n        '+spans.map(s=>'{'+s+'}').join(',').replace(/((?:\{[^}]+\},){6})/g,'$1\n        ')+'\n    };\n'
}
out+='    inline TConstArrayView<FSpan> Weapon(uint8 Id)\n    {\n        switch (Id)\n        {\n'+names.map((n,i)=>'        case '+i+': return MakeArrayView('+n+');').join('\n')+'\n        default: return {};\n        }\n    }\n}\n'
fs.writeFileSync(process.argv[2]||'Source/Shadyport/UI/ShadyportKillIcons.h',out)
