// Simplify many small meshes in one go: far.json lists {first,count,target,error} ranges of i.bin over p.bin.
import fs from "fs"; import {createRequire} from "module"; import {pathToFileURL} from "url";
const d=process.argv[2],{MeshoptSimplifier:M}=await import(pathToFileURL(createRequire(process.argv[3]+"/x.js").resolve("meshoptimizer"))); await M.ready;
const r=(n,T)=>{const b=fs.readFileSync(`${d}/${n}`);return new T(b.buffer.slice(b.byteOffset,b.byteOffset+b.byteLength))};
const I=r("i.bin",Uint32Array),P=r("p.bin",Float32Array),out=[],sizes=[];
for(const j of JSON.parse(fs.readFileSync(`${d}/far.json`))){
  const part=I.slice(j.first,j.first+j.count),[o]=M.simplify(part,P,3,Math.min(j.target*3,j.count),j.error,["ErrorAbsolute"]);
  out.push(o); sizes.push(o.length);
}
const all=new Uint32Array(sizes.reduce((a,b)=>a+b,0)); let at=0; for(const o of out){all.set(o,at);at+=o.length}
fs.writeFileSync(`${d}/o.bin`,Buffer.from(all.buffer)); fs.writeFileSync(`${d}/sizes.json`,JSON.stringify(sizes));
