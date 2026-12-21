import assert from 'node:assert'
import {leve,TIJOLOS as T,maços,LIMITE,PILHA,UNIDADE,ALTO,LARGO,FUNDO,COMPLETAS,AVULSO} from './pyramid.mjs'
assert.equal(T.length,42);const L=15,F=7
const cruza=(a,b,m=0)=>Math.min(a.x,b.x)+L-Math.max(a.x,b.x)>m&&Math.min(a.y,b.y)+F-Math.max(a.y,b.y)>m
T.forEach((t,i)=>{ // each brick rests on 4 already placed, crosses no other and fits on the tabletop
 for(let j=0;j<i;j++)if(T[j].andar===t.andar)assert(!cruza(t,T[j]),`${i} cruza ${j}`)
 if(t.andar)assert.equal(T.slice(0,i).filter(b=>b.andar===t.andar-1&&cruza(t,b,.5)).length,4,`apoio ${i}`)
 assert(!T.slice(0,i).some(b=>b.andar>t.andar&&cruza(t,b)),`enters from below ${i}`)
 assert(Math.abs(t.x)+8<=77&&Math.abs(t.y)+4.5<29);assert(!cruza(t,AVULSO))
})
for(const n of COMPLETAS)for(const g of [0,1,2]){const c=[0,1,2].map(a=>T.slice(0,n).filter(t=>t.grupo===g&&t.andar===a).length).filter(Boolean),k=c.length;assert.deepEqual(c,c.map((_,a)=>(k-a)**2))}
const larg=n=>{const b=T.slice(0,n).filter(t=>!t.andar);return [Math.min(...b.map(t=>t.x))-7.5,Math.max(...b.map(t=>t.x))+7.5,Math.min(...b.map(t=>t.y))-3.5,Math.max(...b.map(t=>t.y))+3.5].map(v=>+v.toFixed(1))}
console.log('final extent',larg(42),'height',3*5*ALTO)
let ant=[]
for(let v=0;v<=LIMITE;v+=2500){const l=leve(v);assert(Math.abs(l.pilhas.length*PILHA+l.soltos.reduce((s,q)=>s+q.escala*UNIDADE,0)-v)<1)}
for(let v=0;v<=LIMITE;v+=2500){const m=maços(v),valor=m.reduce((s,q)=>s+q.escala*UNIDADE,0);assert(Math.abs(valor-v)<1,`value ${v}`)
 const fixos=m.filter(q=>q.tijolo<99);assert(ant.every((q,i)=>fixos[i]&&fixos[i].x===q.x&&fixos[i].y===q.y&&fixos[i].z===q.z),'moveu');ant=fixos}
assert.equal(maços(LIMITE*3).length,210);assert.equal(maços(0).length,0);assert.equal(maços(5000)[0].escala,.5)
console.log('PASS',T.length,'tijolos, limite',LIMITE)
