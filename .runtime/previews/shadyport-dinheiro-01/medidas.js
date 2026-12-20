// Verificação em todos os fotogramas (60 Hz). Ângulos em graus, distâncias em cm. Limite de contacto: 1,2 cm.
import * as T from 'three'
import {ACOES,MESA,LONGE} from './acoes.js'
const V=(...x)=>new T.Vector3(...x),G=180/Math.PI
export function punho(r,s){
 const b=r.b,bl=b['hand_'+s].p.clone().sub(b['lowerarm_'+s].p),lo=r.delta('lowerarm_'+s),q=lo.clone().invert().multiply(r.delta('hand_'+s)),B=r.bind['hand_'+s],S=B.F.clone().cross(B.N).normalize()
 const f=B.F.clone().applyQuaternion(q),n=B.N.clone().applyQuaternion(q),sw=new T.Quaternion().setFromUnitVectors(B.F,f),n0=B.N.clone().applyQuaternion(sw)
 return [Math.atan2(f.dot(B.N),f.dot(B.F))*G,Math.atan2(f.dot(S),f.dot(B.F))*G,Math.atan2(f.dot(n0.clone().cross(n)),n0.dot(n))*G]}
export function medir(S,A,i,step=1){
 const r=S.patient,L=A.L,P=ACOES.pegar.props[i],n=Math.round(P.dur*60),max={},fora={},box=A.box
 const put=(k,v,t,lim)=>{const a=Math.abs(v);if(!(k in max)||a>Math.abs(max[k][0]))max[k]=[+v.toFixed(1),+t.toFixed(2)];if(lim!=null&&a>lim)(fora[k]??=[]).push(+t.toFixed(2))}
 let prev=null,m0=null
 for(let f=0;f<=n;f+=step){const t=f/60;A.show('pegar',i,t)
  for(const [k,v] of Object.entries(r.surf.limits()))put(k,v,t,0)
  for(const [k,v] of Object.entries(r.surf.collisions()))put('pele '+k,v.d*100,t,1.2)
  for(const s of ['l','r']){const [a,b,c]=punho(r,s);put('flexao_'+s,a,t,a<0?70.5:75.5);put('desvio_'+s,b,t,25.5);put('prono_'+s,c,t,95.5);put('cotovelo_'+s,r.surf.joints()['cotovelo_'+s],t,146)}
  const y=r.group.position.y,C=L.chest(),pts=re=>r.surf.verts.filter((x,j)=>j%2===0&&re.test(x[1])).map(([j])=>L.skin(j)),inv=(o,p)=>o.worldToLocal(p.clone().setY(p.y+y)),deep=(q,o,d)=>Math.max(0,q.reduce((x,p)=>Math.max(x,d(inv(o,p))),-1)*100)
  const mr=L.hand.r.map(([j])=>L.skin(j)),ml=L.hand.l.map(([j])=>L.skin(j)),corpo=pts(/bacia|tronco|coxa|perna|braco|antebraco/)
  if(A.maco.visible){put('mao_r em maco',deep(mr,A.maco,A.dMaco),t,1.2);put('mao_l em maco',deep(ml,A.maco,A.dMaco),t,1.2);put('corpo em maco',deep(corpo,A.maco,A.dMaco),t,1.2)}
  put('mao_l em mala',deep(ml,A.mala,A.dMala),t,1.2);put('mao_r em mala',deep(mr,A.mala,A.dMala),t,1.2);put('corpo em mala',deep(corpo,A.mala,A.dCheia),t,1.2)
  const dT=p=>box(p,[0,MESA-.02,A.alvo?.mesa?(A.alvo.tampo??.71):LONGE+.11],[.77,.02,A.alvo?.mesa?.29:.17]);put('corpo em mesa',Math.max(0,[...corpo,...mr,...ml].reduce((x,p)=>Math.max(x,dT(V(p.x,p.y+y,p.z))),-1)*100),t,1.2)
  // Maços que ficam na mesa.
  let k=0;for(const g of A.cena.children)if(g.isGroup){for(const p of [...mr,...ml,...pts(/antebraco/)])k=Math.max(k,A.dMaco(g.worldToLocal(p.clone().setY(p.y+y))))}put('corpo nos outros macos',k*100,t,1.2)
  // Mala contra a mesa: cantos da mala dentro do tampo.
  let e=0;for(const x of [-.2,-.1,0,.1,.2])for(const h of [.02,.1,.19])for(const z of [-.1,.08]){const p=A.mala.localToWorld(V(x,h,z));e=Math.max(e,dT(p))}put('mala em mesa',e*100,t,1.2)
  for(const [c,v] of Object.entries(A.state.contact))put('contacto '+c,v*100,t,1.2)
  const c={};for(const s of ['l','r'])for(const b of ['upperarm_','lowerarm_','hand_'])c[b+s]=[C.q.clone().invert().multiply(r.delta(b+s)),C.inv(r.pos(b+s))]
  if(prev&&step===1)for(const q in c){put('salto° '+q,c[q][0].angleTo(prev[q][0])*G,t,20);put('salto cm '+q,c[q][1].distanceTo(prev[q][1])*100,t,9)}
  const M=A.maco.position.clone();if(m0&&step===1&&A.maco.visible)put('salto cm maco',M.distanceTo(m0)*100,t,9);m0=M;prev=c}
 return {ok:!Object.keys(fora).length,max,fora}}
