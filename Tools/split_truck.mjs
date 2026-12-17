import fs from 'node:fs';
export function splitTruck(target,file){
const src=fs.readFileSync(target);
let pos=4;
const read=()=>{pos+=4;return src.readUInt32LE(pos-4)};
function label(){const len=read();pos+=len;return src.toString('ascii',pos-len,pos)}
function floats(n){const data=new Float32Array(n);Buffer.from(data.buffer).set(src.subarray(pos,pos+n*4));pos+=n*4;return data}
const parts=Array.from({length:read()},()=>{
 let name=label(),origin=floats(3),slots=new Map();
 for(let n=read();n--;){const key=label();slots.set(key,floats(read()*6))}
 return {name,origin,slots};
});
if(pos!==src.length||src.toString('ascii',0,4)!=='FVC1'||parts.length!==8)throw Error('Unexpected truck');
// FVC sections merge nodes. Recover only the stationary bed triangles by
// matching the source GLB corners in centimetres, independent of vertex order.
const length=file.readUInt32LE(12);
const g=JSON.parse(file.toString('utf8',20,20+length));
// The rear closing face of Caixa lies underneath the tailgate. It moves with the outer skin.
const stationary=new Set();
const key=t=>t.map(v=>v.slice(0,3).map(x=>Math.fround(x)).join(',')).sort().join(';');
const planes=[v=>81-v[1],v=>81+v[1],v=>v[2]-131,v=>-332-v[0]];
const outside=t=>planes.some(f=>t.every(v=>f(v)<0));
function walk(i,parent){
 const n=g.nodes[i],o=parent.map((v,j)=>v+(n.translation?.[j]||0));
 if(n.rotation||n.scale||n.matrix)throw Error('Unsupported transform');
 if(/^(Nervura|Fundo[ _]da[ _]caixa|Resguardo[ _]interior[ _]Caixa)/.test(n.name)&&n.mesh!==undefined)
 for(const p of g.meshes[n.mesh].primitives){
 const a=g.accessors[p.attributes.POSITION],view=g.bufferViews[a.bufferView];
 const off=28+length+view.byteOffset+(a.byteOffset||0);
 for(let k=0;k<a.count;k+=3){
 const t=[0,1,2].map(j=>{
 const [x,y,z]=o.map((v,h)=>v+file.readFloatLE(off+12*(k+j)+4*h));
 return [-100*z,100*x,100*y];
 });
 if(!outside(t))stationary.add(key(t));
 }
 }
 for(const child of n.children||[])walk(child,o);
}
g.scenes[g.scene].nodes.forEach(id=>walk(id,[0,0,0]));
const boot={name:'Boot',origin:[-332,0,133],slots:new Map()};
const body={name:'Body',origin:[0,0,0],slots:new Map()};
if(parts[0].origin.some(x=>x))throw Error('Non-zero body pivot');
let kept=0,originalArea=0,splitArea=0;
function area([a,b,c]){
 let [x,y,z]=b.map((v,i)=>v-a[i]),[u,v,w]=c.map((v,i)=>v-a[i]);
 return Math.hypot(y*w-z*v,z*u-x*w,x*v-y*u)*.5;
}
function emit(p,s,t,reverse=false){
 if(!p.slots.has(s))p.slots.set(s,[]);
 const data=p.slots.get(s);
 for(const v of reverse?[t[0],t[2],t[1]]:t){
 data.push(v[0]-p.origin[0],v[1]-p.origin[1],v[2]-p.origin[2]);
 for(let j=3;j<6;j++)data.push(reverse?-v[j]:v[j]);
 }
}
function fan(poly,p,s){
 for(let j=2;j<poly.length;j++){
 const t=[poly[0],poly[j-1],poly[j]];
 splitArea+=area(t);emit(p,s,t);
 if(p===boot)emit(p,s,t,true);
 }
}
for(const [s,data] of parts[0].slots){
 for(let i=0;i<data.length;i+=18){
 let t=[0,6,12].map(j=>Array.from(data.subarray(i+j,i+j+6)));
 originalArea+=area(t);
 if(outside(t)){fan(t,body,s);continue}
 if(stationary.has(key(t))){kept++;fan(t,body,s);continue}
 for(const f of planes){
 if(t.every(v=>f(v)>=0))continue;
 const left=[],right=[];
 for(let j=0;j<t.length;j++){
 const a=t[j],b=t[(j+1)%t.length],r=f(a),q=f(b);
 if(r>=0)left.push(a);
 if(r<=0)right.push(a);
 if(r*q<0){
 const v=a.map((x,h)=>x+(b[h]-x)*r/(r-q));
 left.push(v);right.push(v);
 }
 }
 fan(right,body,s);t=left;
 if(t.length<3)break;
 }
 fan(t,boot,s);
 }
}
console.log({kept,originalArea,splitArea});
if(kept!==stationary.size||Math.abs(splitArea-originalArea)>.001)throw Error('Unexpected truck geometry');
// Match the preview's axis-aligned bed closures, end caps, inner panel and ribs.
function box(p,x,y,z,w,h,d,color){
 const o=[-z,x,y].map((v,i)=>100*v+p.origin[i]),half=[d,w,h].map(v=>50*v);
 for(let i=0;i<3;i++)for(let sign of [-1,1]){
 const normal=[0,0,0];normal[i]=sign;
 const corner=(a,b)=>[...o.map((v,j)=>v+half[j]*[sign,a,b][(3+j-i)%3]),...normal];
 const ring=[corner(-1,-1),corner(-1,1),corner(1,1),corner(1,-1)];
 for(let j=1;j<=2;j++)emit(p,'Bay'+color,[ring[0],ring[j],ring[j+1]]);
 }
}
for(const side of [-1,1]){
 box(body,side*.974,1.605,1.996,.058,.593,2.739,'272b30');
 box(body,side*.867,1.448,2.016,.208,.26,2.706,'292d31');
 box(body,side*.875,1.605,3.349,.15,.567,.052,'20242a');
 box(boot,side*.792,.297,.107,.026,.573,.097,'25292e');
}
box(boot,0,.313,.033,1.567,.572,.034,'303638');
for(let n=-6;n<=6;n++)box(boot,n*.112,.303,.011,.028,.48,.012,'242a2e');
box(boot,0,.008,.031,1.586,.041,.046,'252b30');
parts[0]=body;
const buffers=[Buffer.from('FVC1')];
function count(x){const b=Buffer.alloc(4);b.writeUInt32LE(x);buffers.push(b)}
function name(s){count(s.length);buffers.push(Buffer.from(s,'ascii'))}
function append(array){buffers.push(Buffer.from(Float32Array.from(array).buffer))}
count(parts.length);
for(const p of parts){
 name(p.name);append(p.origin);count(p.slots.size);
 let faces=0;
 for(const [key,data] of p.slots){
 if(!data.length||data.length%18||!data.every(Number.isFinite))throw Error(key);
 name(key);count(data.length/6);append(data);faces+=data.length/18;
 }
 if(faces>131071||p.slots.size>40)throw Error(p.name);
 console.log(p.name,faces,p.slots.size);
}
fs.writeFileSync(target,Buffer.concat(buffers));
return boot;
}
