import fs from 'node:fs';
import path from 'node:path';
// Rebuild the Poente and its engine assembly from the approved sources.
const output=process.argv[2] || 'Content/Shadyport/Frota';
fs.mkdirSync(output,{recursive:true});
const b=fs.readFileSync('Assets/Veiculos/Modelos/Mare/mare.glb'),len=b.readUInt32LE(12);
const g=JSON.parse(b.toString('utf8',20,20+len));
function accessor(k){
 const a=g.accessors[k],v=g.bufferViews[a.bufferView];
 if(v.byteStride||a.sparse)throw Error('stride');
 return new ({5123:Uint16Array,5125:Uint32Array,5126:Float32Array})[a.componentType](b.buffer,b.byteOffset+28+len+(v.byteOffset||0)+(a.byteOffset||0),a.count*(a.type==='VEC3'?3:1));
}
const add=(a,b)=>a.map((v,i)=>v+b[i]),sub=(a,b)=>a.map((v,i)=>v-b[i]),mul=(a,s)=>a.map(v=>v*s);
const cross=([x,y,z],[a,b,c])=>[y*c-z*b,z*a-x*c,x*b-y*a],unit=a=>mul(a,1/(Math.hypot(...a)||1));
function rotate(v,q){
 if(!q)return v;
 let t=mul(cross(q,v),2);
 return add(v,add(mul(t,q[3]),cross(q,t)));
}
function triangles(id,emit){
 const n=g.nodes[id],s=n.scale||[1,1,1];
 for(const p of g.meshes[n.mesh].primitives){
 const P=accessor(p.attributes.POSITION),N=accessor(p.attributes.NORMAL),I=accessor(p.indices);
 const V=Array.from({length:P.length/3},(_,k)=>{
 let v=add(rotate(s.map((x,i)=>x*P[3*k+i]),n.rotation),n.translation||[0,0,0]);
 let normal=unit(rotate(s.map((x,i)=>N[3*k+i]/x),n.rotation));
 return [v[0],-v[2],v[1],normal[0],-normal[2],normal[1]];
 });
 for(let i=0;i<I.length;i+=3)emit([V[I[i]],V[I[i+1]],V[I[i+2]]],p.material);
 }
}
const skin=[];
triangles(2,(t,m)=>skin.push([t,m]));
function top(x,y){
 let h=-1,m;
 for(const [[a,b,c],mat] of skin){
 const u=b[0]-a[0],v=b[1]-a[1],w=c[0]-a[0],s=c[1]-a[1],det=u*s-v*w;
 if(!det)continue;
 const l=((x-a[0])*s-(y-a[1])*w)/det,r=((y-a[1])*u-(x-a[0])*v)/det;
 if(l>=-1e-6&&r>=-1e-6&&l+r<=1.000001){
 let z=a[2]+l*(b[2]-a[2])+r*(c[2]-a[2]);if(z>h){h=z;m=mat}
 }
 }
 return [h,m];
}

// In FVC local coordinates the nose points along +X. Keep the hub offset
// separate from the actual mesh so wheel rotation and tyre removal share axes.
const shell=[],bay=[];
function part(list,name,o=[0,0,0]){
 const p={name,o,slots:new Map()};list.push(p);return p;
}
const body=part(shell,'Body'),wheels=[];
for(const x of [1.51,-1.41])for(const side of [-1,1])
 wheels.push(part(shell,'Roda_'+(x>0?'D':'T')+(side<0?'E':'D'),[x,side*(x>0?.87:.93),.26]));
const hood=part(shell,'Hood',[1.17,0,.78]),boot=part(shell,'Boot',[-1.49,0,.84]),trim=part(shell,'Trim');
const fixed=part(bay,'Body');
function put(p,key,t,double=false){
 if(!p.slots.has(key))p.slots.set(key,[]);
 const arr=p.slots.get(key);
 for(const sign of double?[1,-1]:[1])for(const v of sign===1?t:[t[0],t[2],t[1]]){
 let [x,y,z]=mul(sub(v.slice(0,3),p.o),100);
 arr.push(x,y,z,...mul(unit(v.slice(3)),sign));
 }
}
const slots={'Carbono':'carbon','Cristal fumado':'glass','West · Laguna':'Bay12d7bd','Vidro solar':'window',
 'Fundo':'void','Alumínio':'aluminium','DRL':'lamp','Titânio':'alloy','Stop':'rear','Pele':'leather',
 'Microfibra':'fabric','Costura':'brake','Pinça':'caliper','LCD':'worklight','Borracha':'rubber'};
const colors=g.materials.map(m=>{
 const key=slots[m.name];
 if(!key)throw Error('Missing material '+m.name);
 return key;
});
const panels=[
 [hood,.425,[[1.17,.54],[1.22,.56],[1.73,.553],[1.92,.49],[2.065,.404],[2.115,.28],[2.13,0]]],
 [boot,.64,[[-1.665,.601],[-1.695,.648],[-1.944,.645],[-2.012,.592],[-2.031,.453],[-2.043,0]]]
];
function edges(half){
 const polygon=half.concat(half.slice(0,-1).reverse().map(([x,y])=>[x,-y]));
 return polygon.map((a,i)=>[a,polygon[(i+1)%polygon.length]]);
}
function cut(t,p,min,half,slot){
 const dir=p===hood?1:-1;
 const planes=[v=>v[2]-min,...edges(half).map(([a,b])=>v=>dir*((v[0]-a[0])*(b[1]-a[1])-(v[1]-a[1])*(b[0]-a[0])))];
 function fan(poly,part){
  for(let i=2;i<poly.length;i++)put(part,slot,[poly[0],poly[i-1],poly[i]],part!==body);
 }
 if(planes.some(f=>t.every(v=>f(v)<0)))return fan(t,body);
 for(const f of planes){
 let inside=[],outside=[];
 for(let i=0;i<t.length;i++){
 const a=t[i],b=t[(i+1)%t.length],r=f(a),s=f(b);
 if(r>=0)inside.push(a);
 if(r<=0)outside.push(a);
 if(r*s<0){
 const point=add(a,mul(sub(b,a),r/(r-s)));
 inside.push(point);outside.push(point);
 }
 }
 fan(outside,body);t=inside;
 if(t.length<3)return;
 }
 fan(t,p);
}
for(let id=0;id<g.nodes.length;id++){
 const name=g.nodes[id].name;
 const wing=id===0||(id>=3&&id<=9)||(id>=62&&id<=66)||/Grelha do motor|Terceiro stop/.test(name);
 const target=id>=325?wheels[Math.floor((id-325)/44)]:wing?boot:id>=126&&id<=273?trim:body;
 triangles(id,(t,m)=>{
 // The source lettering must face the rear camera in Unreal's left-handed frame.
 if(name==='Identificação')t=t.map(([x,y,z,a,b,c])=>[x,-y,z,a,-b,c]);
 if(id===2&&m!==3)return cut(t,...panels[t[0][0]>0?0:1],colors[m]);
 put(target,name.startsWith('Flanco')?'gasket':colors[m],t,id===0);
 });
}
function face(p,slot,a,b,c){
 const n=unit(cross(sub(c,a),sub(b,a)));
 put(p,slot,[a,b,c].map(v=>[...v,...n]),true);
}
function bridge(p,slot,a,b){
 a.forEach((v,i)=>{
 const j=(i+1)%a.length;
 face(p,slot,v,b[i],a[j]);face(p,slot,b[i],b[j],a[j]);
 });
}
// Trace each lip onto the original body triangles. The two sides of the
// seal separate as the panel rotates, leaving the well fixed to the chassis.
for(const [p,min,half] of panels){
 const centre=p===hood?1.64:-1.85;
 const rim=edges(half).flatMap(([a,b])=>Array.from({length:Math.ceil(Math.hypot(...sub(b,a))/.028)},(_,i)=>{
 const [x,y]=add(a,mul(sub(b,a),i/Math.ceil(Math.hypot(...sub(b,a))/.028)));
 let z=top(x,y)[0];
 if(z<min&&p===hood&&x===1.17)z=.776; // vent at cowl
 if(z<min)throw Error('Missing lip '+[x,y,z]);
 return [x,y,z];
 }));
 const ring=(k,d,h)=>rim.map(([x,y,z])=>[centre+(x-centre)*k,k*y,h??z-d]);
 const well=p===hood?fixed:body,base=ring(.91,0,p===hood?.187:.378);
 bridge(well,'Bay101419',ring(1,.002),ring(.966,.045));
 bridge(well,'Bay242a31',ring(.966,.045),base);
 bridge(well,'Bay101419',base,ring(0,0,base[0][2]));
 bridge(p,'Bay171b20',ring(1,-.001),ring(.988,-.001));
 bridge(p,'Bay24282c',ring(.988,-.001),ring(.966,.027));
 bridge(p,'Bay24282c',ring(.966,.027),ring(0,0,p===hood?.582:.693));
}

// Refit the approved V8 assembly, preserving telescopic centre lines.
const source=JSON.parse(fs.readFileSync('Assets/Veiculos/Modelos/Mare/motor.json'));
const offset=([x,y,z])=>[1.17+(-z-1.145)*.735,x*.58,.747+(y-1.19)*.71-(-z-1.145)*.068];
const supports={};
for(const [i,s] of source.struts.entries()){
 supports['arm'+i]=part(bay,'arm'+i,offset(s.base));
 supports['shaft'+i]=part(bay,'shaft'+i,offset(s.tip));
}
for(const [k,m] of source.meshes.entries()){
 if(k<3||(k>=9&&k<=13)||k===5||k===8)continue; // custom liner and well
 const p=m.part==='fixed'?fixed:m.part==='hood'?hood:supports[m.part];
 const vertices=[];
 for(let i=0;i<m.positions.length;i+=3){
 let v=m.positions.slice(i,i+3);
 if(m.part.startsWith('shaft')){
 const {base,tip,shaftStart}=source.struts[Number(m.part.at(-1))];
 const axis=unit(sub(tip,base)),length=Math.hypot(...sub(tip,base));
 const along=sub(v,tip).reduce((s,x,j)=>s+x*axis[j],0);
 v=add(v,mul(axis,along*(.95*length/(length-shaftStart)-1)));
 }
 const [x,y,z]=m.normals.slice(i,i+3);
 vertices.push([...offset(v),(-z+.068*y/.71)/.735,x/.58,y/.71]);
 }
 for(let i=0;i<m.indices.length;i+=3)put(p,'Bay'+m.color,m.indices.slice(i,i+3).map(j=>vertices[j]),!supports[m.part]);
}
for(const w of wheels){
 let rim=0,radius=0;
 for(const [key,data] of w.slots)for(let i=0;i<data.length;i+=6){
 const r=Math.hypot(data[i],data[i+2]);
 if(key==='rubber')radius=Math.max(radius,r);else rim=Math.max(rim,r);
 }
 console.log(w.name,{rim,radius});
 if(!(rim>0&&radius>rim+1))throw Error('Tyre clearance');
}
function write(name,parts){
 const buffers=[Buffer.from('FVC1')];
 function count(x){let b=Buffer.alloc(4);b.writeUInt32LE(x);buffers.push(b)}
 function label(s){count(s.length);buffers.push(Buffer.from(s,'ascii'))}
 function floats(arr){
 const buf=Buffer.alloc(4*arr.length);
 arr.forEach((v,i)=>{if(!Number.isFinite(v))throw Error('Nonfinite');buf.writeFloatLE(v,i*4)});
 buffers.push(buf);
 }
 count(parts.length);
 for(const p of parts){
 const faces=[...p.slots.values()].reduce((s,a)=>s+a.length/18,0);
 console.log(p.name,faces,p.slots.size);
 if(!faces||faces>131071||p.slots.size>40)throw Error(p.name);
 label(p.name);floats(add(mul(p.o,100),[0,0,13.25]));count(p.slots.size);
 for(const [key,arr] of p.slots){
 if(!arr.length||arr.length%18||arr.length>6000000)throw Error(key);
 label(key);count(arr.length/6);floats(arr);
 }
 }
 fs.writeFileSync(path.join(output,name+'.fvc'),Buffer.concat(buffers));
}
write('mare',shell);write('mareBay',bay);

