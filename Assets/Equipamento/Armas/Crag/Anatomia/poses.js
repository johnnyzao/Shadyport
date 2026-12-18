// Poses-chave do estudo Caído, sem dependências: a preview e a gravação usam o mesmo ficheiro.
// Espaço do corpo: +Z à frente, +X à esquerda, Y para cima, metros. Ângulos em graus.
export const clone=x=>JSON.parse(JSON.stringify(x))
export function merge(base,over){
 const out=clone(base)
 for(const [k,v] of Object.entries(over||{})){
  if(v&&typeof v==='object'&&!Array.isArray(v)&&!('s' in v)&&out[k]&&typeof out[k]==='object'&&!Array.isArray(out[k])&&!('s' in out[k]))out[k]=merge(out[k],v)
  else out[k]=clone(v)
 }
 return out
}
const mx=v=>Array.isArray(v)?[-v[0],...v.slice(1)]:v
// Espelha um membro esquerdo para o direito (posições, polos e direções).
export function mirror(limb){
 const o={}
 for(const [k,v] of Object.entries(limb)){
  if(Array.isArray(v))o[k]=mx(v)
  else if(v&&typeof v==='object'&&'s' in v)o[k]={...v,s:v.s.endsWith('_l')?v.s.slice(0,-2)+'_r':v.s.endsWith('_r')?v.s.slice(0,-2)+'_l':v.s,...(v.p?{p:mx(v.p)}:{}),...(v.d?{d:mx(v.d)}:{})}
  else o[k]=v
 }
 return o
}
export const both=(L,R)=>({L,R:R||mirror(L)})
export function limbs(P,arms,legs){
 const o=clone(P)
 if(arms){o.armL=merge(o.armL,arms.L);o.armR=merge(o.armR,arms.R??mirror(arms.L))}
 if(legs){o.legL=merge(o.legL,legs.L);o.legR=merge(o.legR,legs.R??mirror(legs.L))}
 return o
}

const armStand={h:[.42,.98,.05],e:[.3,1.2,-.4],f:[.05,-1,.08],n:[-1,0,.05],g:.3,tc:.35}
const legStand={a:[.13,.085,0],k:[.12,.5,.6],t:[.02,-.44,1],u:[0,1,.1]}
export const STAND={rt:[0,0,0],hip:[0,.955,.02],pel:[0,0,0,0],sp:[0,0,0],nk:[0,0,0],clL:[0,0],clR:[0,0],
 armL:armStand,armR:mirror(armStand),legL:legStand,legR:mirror(legStand)}
