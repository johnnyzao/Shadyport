#!/usr/bin/env node
// Records «Duas mãos» of the unlock_01 study for the game, without a browser or Unreal:
//   node Tools/Atelier/BakeUnlock.mjs [--check]      target: Motion/Unlock.bin
// Only the hands: the game stows and draws the weapon itself (ShadyportUnlock.cpp).
// LOCK v1 LE: magic, u32 version/bones/takes, f32 Hz, names (u16 + ASCII), then per take u32 body/crouched/frames
// and f32 hold/work/last turn/swap (-1 without a second pick), and per frame the tools and the bones as int16 XYZ in 0.1 mm
// and XYZW in SNORM16. Tools: pick, wrench, broken pick. A hidden tool has a zero rotation.
// Positions in component space, rotations relative to the bind pose. Frame 0 is the moment the weapon is away.
import fs from'node:fs';import path from'node:path';import assert from'node:assert/strict';import{fileURLToPath,pathToFileURL}from'node:url';
const here=path.dirname(fileURLToPath(import.meta.url)),root=path.resolve(here,'../..'),study=path.join(root,'output/preview_base/studies/unlock_01');
const{load}=await import(pathToFileURL(path.join(study,'tools/load.mjs'))),{STOW}=await import(pathToFileURL(path.join(study,'study.js'))),{mul,inv}=await import(pathToFileURL(path.join(study,'base/math.js')));
const HZ=60,HOLDS=[1.5,2,3,5],TOOLS=['pick','wrench','stub'],FADE=.2;
const names=JSON.parse(fs.readFileSync(path.join(here,'BakeCash.bones.json'),'utf8')).filter(n=>!/^(thigh|calf|foot|ball)/.test(n));
const chunks=[];let worst=0,frames=0;
const u32=(...v)=>chunks.push(Buffer.from(Uint32Array.from(v).buffer)),f32=(...v)=>chunks.push(Buffer.from(Float32Array.from(v).buffer));
const key=(o,at,p,q)=>{const n=q?Math.hypot(...q):1,v=[...(p??[0,0,0]).map(x=>x*100),...(q??[0,0,0,0]).map(x=>x/n*32767)];
 v.forEach((x,i)=>{assert(Number.isFinite(x)&&Math.abs(x)<=32767.5);o[at+i]=Math.round(x);if(i<3)worst=Math.max(worst,Math.abs(o[at+i]-x)/100)})};
chunks.push(Buffer.from('LOCK'));u32(1,names.length,4*HOLDS.length);f32(HZ);
for(const n of names){const b=Buffer.alloc(2+n.length);b.writeUInt16LE(n.length);b.write(n,2,'ascii');chunks.push(b)}
for(const[body,who]of['raven','hush'].entries()){const{rig:r,u}=load(who);for(const low of[0,1])for(const T of HOLDS){
 const G={state:low?3:0,from:0,mix:1,clock:0,clock0:0,armed:true},count=Math.round((T-.2+FADE-STOW)*HZ)+1,out=new Int16Array(count*(TOOLS.length+names.length)*7);let at=0;
 u.low=low==1;const p=u.plan(0,T,low);
 for(let f=0;f<count;f++){const t=STOW+f/HZ;G.clock=t;u.low=low==1;const o=u.work(0,p,t,G,low);
  for(const id of TOOLS){const x=o.tools.find(x=>x.id==id);key(out,at,x?.p,x?.q);at+=7}
  for(const n of names){const i=r.at[n];key(out,at,o.S.P[i],mul(o.S.Q[i],inv(r.ref[i].q)));at+=7}}
 u32(body,low,count);f32(T,p.a,p.z,p.swap??-1);chunks.push(Buffer.from(out.buffer));frames+=count}}
const bytes=Buffer.concat(chunks);assert(worst<.0051);console.log({bones:names.length,frames,bytes:bytes.length,worst});
for(const f of['Assets/Characters/Motion/Unlock.bin','Content/Shadyport/Motion/Unlock.bin'])if(process.argv.includes('--check'))assert(fs.readFileSync(path.join(root,f)).equals(bytes),f+' is out of date');else fs.writeFileSync(path.join(root,f),bytes);
