const fs=require('fs')
let out='#pragma once\n// Generated from the Shipyard GLBs by Tools/kill_icons.cjs. Coordinates on a 55 x 22 HUD grid.\nnamespace ShadyportKillIcons\n{\n    struct FSpan { uint8 X,Y,W,H; };\n'
const names=['MK4A','PX9S','R880','AWX','KA47','MX7','GR12','VX9','DesertHawk']
// Every weapon reads the GLB of the model in the game, in its own folder; flip is -1 when the barrel points along +X.
// fine samples each pixel N x N and lights it from a third of coverage, so thin parts such as the trigger guard stay whole.
const own={MK4A:{file:'Assets/Equipment/Weapons/MK4A/SM_MK4A.glb',flip:1,fine:4},PX9S:{file:'Assets/Equipment/Weapons/PX9S/SM_PX9S.glb',flip:1,fine:4},AWX:{file:'Assets/Equipment/Weapons/AWX/AWX.glb',flip:-1,fine:4},KA47:{file:'Assets/Equipment/Weapons/KA47/KA47.glb',flip:-1,fine:4},GR12:{file:'Assets/Equipment/Weapons/GR12/SM_GR12_Silhouette.glb',flip:-1},MX7:{file:'Assets/Equipment/Weapons/MX7/SM_MX7_Silhouette.glb',flip:-1},R880:{file:'Assets/Equipment/Weapons/R880/R880.glb',flip:-1},VX9:{file:'Assets/Equipment/Weapons/VX9/SM_VX9.glb',flip:-1},DesertHawk:{file:'Assets/Equipment/Weapons/DesertHawk/DesertHawk.glb',flip:-1}}
for(const name of names){
 const b=fs.readFileSync(own[name]?.file||'Assets/Weapons/Shipyard/Models/'+name+'.glb'), end=20+b.readUInt32LE(12), j=JSON.parse(b.toString('utf8',20,end))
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
 const f=own[name]?.fine||1,s=f*Math.min(55/(r-l),22/(t-d));let grid=Array.from({length:22*f},()=>Array(55*f).fill(0))
 for(const [v,idx] of meshes){
 const X=i=>27.5*f-s*(v[3*i]-(l+r)/2),Y=i=>11*f-s*(v[3*i+1]-(t+d)/2)
 for(let i=0;i<idx.length;i+=3){
 const a=idx[i],b=idx[i+1],c=idx[i+2],x=X(a),y=Y(a),u=X(b)-x,w=Y(b)-y,h=X(c)-x,k=Y(c)-y,det=u*k-w*h
 if(Math.abs(det)<1e-8)continue
 for(let py=Math.max(0,Math.floor(Math.min(y,y+w,y+k)));py<Math.min(22*f,Math.max(y,y+w,y+k));py++)
 for(let px=Math.max(0,Math.floor(Math.min(x,x+u,x+h)));px<Math.min(55*f,Math.max(x,x+u,x+h));px++){
 const m=((px+.5-x)*k-(py+.5-y)*h)/det,n=((py+.5-y)*u-(px+.5-x)*w)/det
 if(m>=0&&n>=0&&m+n<=1)grid[py][px]=1
 }
 }}
 if(f>1)grid=Array.from({length:22},(_,y)=>Array.from({length:55},(_,x)=>{let n=0;for(let j=0;j<f;j++)for(let i=0;i<f;i++)n+=grid[y*f+j][x*f+i];return n*3>=f*f?1:0}))
 const spans=[]
 grid.forEach((row,y)=>{for(let x=0;x<55;){if(!row[x]){x++;continue}let start=x;while(row[x])x++;let old=spans.find(p=>p[0]==start&&p[2]==x-start&&p[1]+p[3]==y);if(old)old[3]++;else spans.push([start,y,x-start,1])}})
 if(!spans.length)throw Error(name)
 console.log(name,spans.length);if(process.argv.includes(name))console.log(grid.map(row=>row.map(v=>v?'#':' ').join('')).join('\n'))
 out+='    inline constexpr FSpan '+name+'[]={\n        '+spans.map(s=>'{'+s+'}').join(',').replace(/((?:\{[^}]+\},){6})/g,'$1\n        ')+'\n    };\n'
}
out+='    inline TConstArrayView<FSpan> Weapon(uint8 Id)\n    {\n        switch (Id)\n        {\n'+names.map((n,i)=>'        case '+i+': return MakeArrayView('+n+');').join('\n')+'\n        default: return {};\n        }\n    }\n}\n'
fs.writeFileSync(process.argv[2]||'Source/Shadyport/UI/ShadyportKillIcons.h',out)
