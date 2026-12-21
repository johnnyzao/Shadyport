import fs from "fs"; import {MeshoptSimplifier as M} from "meshoptimizer"; await M.ready;
const d=process.argv[2],r=(n,T)=>{const b=fs.readFileSync(`${d}/${n}`);return new T(b.buffer,b.byteOffset,b.byteLength/4)};
const I=r("i.bin",Uint32Array),P=r("p.bin",Float32Array); const [o]=M.simplify(I,P,3,+process.argv[3]*3,.03,["LockBorder"]); fs.writeFileSync(`${d}/o.bin`,Buffer.from(o.buffer,o.byteOffset,o.byteLength));
