// GR-12 · recarga de tambor. Unidades: metros, referencial da arma com origem no punho (palma direita),
// X para o cano, Y para o lado esquerdo da arma, Z para cima. T é a fase 0..1 da ReloadView.
// As mesmas curvas servem a preview e o banco de anatomia.
export const smooth=(a,b,t)=>{const x=Math.min(1,Math.max(0,(t-a)/(b-a)));return x*x*(3-2*x)}

export const DRUM={seat:[.1803,0,.108],centre:[.1803,.0007,.0059],half:[.0659,.059,.1021]}
export const KNOB={root:[.3408,.0374,.1928],travel:.062}
export const HANDGUARD={palm:[.33,0,.092]}

// Duas variantes: normal (troca do tambor, tempos da MK4-A) e a vazio (troca mais curta + manivela).
export const TIMING={
 normal:{pull:[.10,.23],release:.23,reappear:.43,lift:[.46,.71],seat:.71,hold:[.01,.14,.76,.97]},
 vazio:{pull:[.08,.20],release:.20,reappear:.38,lift:[.40,.62],seat:.62,hold:[.01,.12,.62,.68],
  rack:{reach:[.60,.68],back:[.69,.75],slam:.86,leave:[.88,.98]}},
}
const V=(x,y,z)=>[x,y,z]
const add=(a,b,k=1)=>[a[0]+b[0]*k,a[1]+b[1]*k,a[2]+b[2]*k]

// Pose do tambor: {p: deslocamento do centro de assento, r: [pitch, yaw, roll] graus, hidden}.
export function drum(T,v='normal'){
 const t=TIMING[v]
 if(T<t.release){
  const k=smooth(t.pull[0],t.pull[1],T)
  // Desce 8 cm e abre 3 cm para a mão esquerda; inclina para fora do poço.
  return {p:V(.015*k,.03*k,-.08*k),r:[-4*k,0,6*k],hidden:false,k}
 }
 if(T<t.reappear)return {p:V(.015,.03,-.08),r:[-4,0,6],hidden:true}
 const lift=1-smooth(t.lift[0],t.lift[1],T)
 const settle=smooth(t.seat-.03,t.seat,T)-smooth(t.seat,t.seat+.08,T)
 return {p:V(0,.06*lift,-.22*lift+.011*settle),r:[-5*lift,0,6*lift],hidden:false}
}
export function knob(T,v){
 if(v!=='vazio')return 0
 const r=TIMING.vazio.rack
 if(T<r.back[0])return 0
 if(T<r.slam)return smooth(r.back[0],r.back[1],T)
 return Math.max(0,1-smooth(r.slam-.015,r.slam,T))
}
const rot=(v,[p,y,r])=>{ // pitch sobre Y, yaw sobre Z, roll sobre X (graus), à volta da origem
 const d=Math.PI/180;let [x,yy,z]=v
 let c=Math.cos(r*d),s=Math.sin(r*d);[yy,z]=[yy*c-z*s,yy*s+z*c]
 c=Math.cos(p*d);s=Math.sin(p*d);[x,z]=[x*c+z*s,-x*s+z*c]
 c=Math.cos(y*d);s=Math.sin(y*d);[x,yy]=[x*c-yy*s,x*s+yy*c]
 return [x,yy,z]}
export function drumPoint(T,v,local){ // ponto do tambor (relativo ao assento) na pose T
 const d=drum(T,v);return add(add(DRUM.seat,d.p),rot(local,d.r))}

// Mão esquerda: palma (superfície), dedos, normal da palma, fecho. Pega lateral-inferior no tambor.
const GRIP_DRUM={p:[.005,.078,-.125],f:[.15,-.25,-.95],n:[0,-1,.2],g:.42}  // relativo ao assento
const READY={p:HANDGUARD.palm,f:[.35,-.94,0],n:[0,0,1],g:.7}
const KNOB_PINCH={f:[.2,-.15,.97],n:[0,-1,0],g:.45}
const lerp=(a,b,k)=>a.map((x,i)=>x+(b[i]-x)*k)

export function leftHand(T,v='normal'){
 const t=TIMING[v],[h0,h1,h2,h3]=t.hold
 const w=smooth(h0,h1,T)*(1-smooth(h2,h3,T))
 const d=drum(T,v)
 let on
 if(!d.hidden)on={p:drumPoint(T,v,GRIP_DRUM.p.map((x,i)=>x-0)),f:GRIP_DRUM.f,n:GRIP_DRUM.n,g:GRIP_DRUM.g}
 else{
  // Segue o tambor largado e vai buscar o novo por baixo da arma.
  const k=smooth(t.release,t.reappear,T)
  on={p:add(drumPoint(t.release-1e-4,v,GRIP_DRUM.p),[.01*k,.06*k,-.12*Math.sin(Math.PI*k)]),f:GRIP_DRUM.f,n:GRIP_DRUM.n,g:GRIP_DRUM.g}
 }
 // Entre o guarda-mão e o tambor a mão contorna a caixa por fora (lado esquerdo e por baixo), sem a atravessar.
 // Afastamentos que o banco de anatomia pediu, embutidos como curvas suaves (sem saltos entre fotogramas):
 // fim da chegada ao tambor (~2,4 cm) e fim da subida do tambor novo (~4,8 cm), pela normal da palma.
 const arc=Math.sin(Math.PI*w),late=smooth(.5,.8,w)*(1-smooth(.92,1,w))
 const a=t.lift[0]+.5*(t.lift[1]-t.lift[0]),rise=smooth(a,a+.075,T)*(1-smooth(h2+.02,h2+.08,T))
 const out=[0,.98,-.196]
 let H={p:add(add(add(lerp(READY.p,on.p,w),[0,.075,-.03],arc),out,.026*late),out,.05*rise),f:lerp(READY.f,on.f,w),n:lerp(READY.n,on.n,w),g:READY.g+(on.g-READY.g)*w}
 if(v==='vazio'){
  const r=t.rack,reach=smooth(r.reach[0],r.reach[1],T)*(1-smooth(r.leave[0],r.leave[1],T))
  const kp=add(KNOB.root,[-KNOB.travel*knob(T,v),0,0])
  // Pinça no punho da manivela: palma ao lado da caixa, polegar e indicador à volta do botão.
  const pinch={p:add(kp,[-.012,.045,-.012]),...KNOB_PINCH}
  H={p:lerp(H.p,pinch.p,reach),f:lerp(H.f,pinch.f,reach),n:lerp(H.n,pinch.n,reach),g:H.g+(pinch.g-H.g)*reach}
 }
 return H
}
// Mão direita fixa no punho durante toda a recarga.
export const RIGHT={p:[-.004,-.046,0],f:[.93,.12,-.34],n:[0,1,0],g:.58}

// Marcas de contacto (s) para o som, a 24 fps sobre 1,15 s ativos + 0,14 s de folga (como a MK4-A).
export const ACTIVE=1.15
export const MARKS={
 normal:[{t:.23,id:'saida'},{t:.71,id:'encaixe'}],
 vazio:[{t:.03,id:'toque'},{t:.20,id:'saida'},{t:.62,id:'encaixe'},{t:.75,id:'manivela_tras'},{t:.86,id:'manivela_frente'}],
}
