// Shared-border simplification for light.py: jobs.json lists {first,count,target,error,lock} ranges of i.bin over p.bin and a.bin (normal, uv).
import fs from "fs"; import {createRequire} from "module"; import {pathToFileURL} from "url";
const d=process.argv[2],{MeshoptSimplifier:M}=await import(pathToFileURL(createRequire(process.argv[3]+"/x.js").resolve("meshoptimizer"))); await M.ready;
const r=(n,T)=>{const b=fs.readFileSync(`${d}/${n}`);return new T(b.buffer.slice(b.byteOffset,b.byteOffset+b.byteLength))};
const I=r("i.bin",Uint32Array),P=r("p.bin",Float32Array),A=r("a.bin",Float32Array),{jobs,weights}=JSON.parse(fs.readFileSync(`${d}/jobs.json`)),out=[];
for(const j of jobs){
  const flags=["ErrorAbsolute","Sparse"]; if(j.lock) flags.push("LockBorder"); if(j.loose) flags.push("Permissive");
  const [o]=M.simplifyWithAttributes(I.slice(j.first,j.first+j.count),P,3,A,weights.length,j.soft?[0,0,0,...weights.slice(3)]:weights,null,Math.min(j.target*3,j.count),j.error,flags); out.push(o);
}
const all=new Uint32Array(out.reduce((a,b)=>a+b.length,0)); let at=0; for(const o of out){all.set(o,at);at+=o.length}
fs.writeFileSync(`${d}/sizes.json`,JSON.stringify(out.map(o=>o.length)));
fs.writeFileSync(`${d}/o.bin`,Buffer.from(all.buffer));
