#!/usr/bin/env node
// Records «Cotovelo» of the glass_01 study for the game, without a browser or Unreal:
//   node Tools/Atelier/BakeSmash.mjs [--check]      target: Motion/Smash.bin
// The torso, the head and the free arm. The weapon stays in the other hand, which keeps the pose of the game (ShadyportSmash.cpp).
// SMSH v1 LE: magic, u32 version/bones/takes, f32 Hz, names (u16 + ASCII), then per take u32 body/model/crouched/frames and
// f32 hold and the point of the blow XYZ, and per frame the way the hips go and the bones as int16 XYZ in 0.1 mm and XYZW in
// SNORM16. Positions in component space, rotations relative to the bind pose. Mirrored in the game for the left shoulder.
import fs from'node:fs';import path from'node:path';import assert from'node:assert/strict';import{fileURLToPath,pathToFileURL}from'node:url';
const here=path.dirname(fileURLToPath(import.meta.url)),root=path.resolve(here,'../..'),study=path.join(root,'output/preview_base/studies/glass_01');
const{load}=await import(pathToFileURL(path.join(study,'tools/load.mjs'))),{PIECES,PROPOSALS,LAST,AGAIN}=await import(pathToFileURL(path.join(study,'study.js'))),{mul,inv,sub}=await import(pathToFileURL(path.join(study,'base/math.js')));
const HZ=60,MODEL={glasscase:11,jewelry:12,pharmacy:17},ELBOW=PROPOSALS.findIndex(p=>p.id=='cotovelo');
assert.equal(LAST,.42);assert.equal(AGAIN,.5);
const names=JSON.parse(fs.readFileSync(path.join(root,'Tools/Atelier/BakeCash.bones.json'),'utf8')).filter(n=>!/^(thigh|calf|foot|ball)/.test(n)&&!/_r$/.test(n));
const chunks=[];let worst=0,frames=0,takes=0;
const u32=(...v)=>chunks.push(Buffer.from(Uint32Array.from(v).buffer)),f32=(...v)=>chunks.push(Buffer.from(Float32Array.from(v).buffer));
const key=(o,at,p,q)=>{const n=Math.hypot(...q),v=[...p.map(x=>x*100),...q.map(x=>x/n*32767)];v.forEach((x,i)=>{assert(Number.isFinite(x)&&Math.abs(x)<=32767.5);o[at+i]=Math.round(x);if(i<3)worst=Math.max(worst,Math.abs(o[at+i]-x)/100)})};
for(const[b,who]of['raven','hush'].entries()){const{rig:r,u}=load(who);for(const piece of PIECES)for(const T of new Set([1,piece.hold]))for(const st of[0,1]){
 const count=Math.round(T*HZ)+1,out=new Int16Array(count*(1+names.length)*7);let at=0,L,low=0;
 for(let f=0;f<count;f++){const t=f/HZ,g={st,clock:t,piece},o=u.at(ELBOW,T,Math.min(t,T-1e-6),g),still=u.rest({state:o.p.st==1?3:0,from:0,mix:1,clock:t,clock0:0,armed:true}),hip=sub(o.S.P[r.at.pelvis],still.S.P[r.at.pelvis]);
  L=o.p.L;low=Math.max(low,Math.hypot(...hip));key(out,at,hip,[0,0,0,1]);at+=7;
  for(const n of names){const i=r.at[n];key(out,at,o.S.P[i],mul(o.S.Q[i],inv(r.ref[i].q)));at+=7}}
 u32(b,MODEL[piece.id],st,count);f32(T,L.x,L.y,L.z);chunks.push(Buffer.from(out.buffer));frames+=count;takes++;console.log(who,piece.id,T,st,'blow',L.x,L.y,+L.z.toFixed(1),'hips',low.toFixed(1))}}
const head=[Buffer.from('SMSH'),Buffer.from(Uint32Array.from([1,names.length,takes]).buffer),Buffer.from(Float32Array.from([HZ]).buffer)];
for(const n of names){const x=Buffer.alloc(2+n.length);x.writeUInt16LE(n.length);x.write(n,2,'ascii');head.push(x)}
const bytes=Buffer.concat([...head,...chunks]);assert(worst<.0051);console.log({bones:names.length,frames,bytes:bytes.length,worst});
for(const f of['Assets/Characters/Motion/Smash.bin','Content/Shadyport/Motion/Smash.bin'])if(process.argv.includes('--check'))assert(fs.readFileSync(path.join(root,f)).equals(bytes),f+' is out of date');else if(!process.argv.includes('--dry'))fs.writeFileSync(path.join(root,f),bytes);
