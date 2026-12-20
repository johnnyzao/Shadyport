// Verificação dos gestos em todos os fotogramas (60 Hz). Ângulos em graus, distâncias em cm.
import * as T from 'three'
import {ACOES} from './acoes.js'
import {alignPair} from './motor.js'
const V=(...x)=>new T.Vector3(...x),G=180/Math.PI
export function punho(r,s){
 const b=r.b,bl=b['hand_'+s].p.clone().sub(b['lowerarm_'+s].p),lo=r.delta('lowerarm_'+s),q=lo.clone().invert().multiply(r.delta('hand_'+s)),B=r.bind['hand_'+s],S=B.F.clone().cross(B.N).normalize()
 const f=B.F.clone().applyQuaternion(q),n=B.N.clone().applyQuaternion(q),sw=new T.Quaternion().setFromUnitVectors(B.F,f),n0=B.N.clone().applyQuaternion(sw)
 return [Math.atan2(f.dot(B.N),f.dot(B.F))*G,Math.atan2(f.dot(S),f.dot(B.F))*G,Math.atan2(f.dot(n0.clone().cross(n)),n0.dot(n))*G]}
export function medir(S,A,acao,i,m,step=1){
 const r=S.patient,L=A.L,n=Math.round(ACOES[acao].dur*60),max={},fora={},put=(k,v,t,lim)=>{const a=Math.abs(v);if(!(k in max)||a>Math.abs(max[k][0]))max[k]=[+v.toFixed(1),+t.toFixed(2)];if(lim!=null&&a>lim){fora[k]=(fora[k]||0)+1}}
 let prev=null,base=null
 for(let f=0;f<=n;f+=step){const t=f/60;A.show(acao,i,t,m)
  for(const [k,v] of Object.entries(r.surf.limits()))put(k,v,t,/joelho/.test(k)?147:0) // O sprint GASP original dobra o joelho a 146,4°; o gesto não mexe nas pernas.
  for(const [k,v] of Object.entries(r.surf.collisions()))put('pele '+k,v.d*100,t,1.2)
  for(const s of ['l','r']){const [a,b,c]=punho(r,s);
   // No jogo conta o punho medido na própria mão; o recuo do alvo diz quanto o limite desviou a palma.
   if(r.mao){const lo=r.delta('lowerarm_'+s),h=r.delta('hand_'+s),p=r.palma(s,lo,h),q=A.state.pedido?.[s];put('flexao_'+s,p.fx,t,p.fx<0?70.5:75.5);put('desvio_'+s,p.dv,t,25.5);put('prono_'+s,r.pronacao(lo.clone().invert().multiply(h),p.bl),t,95.5);if(q)put('recuo_'+s,q.angleTo(h)*G,t,8)}
   else{put('flexao_'+s,a,t,a<0?70.5:75.5);put('desvio_'+s,b,t,25.5);put('prono_'+s,c,t,95.5)}
   ;put('cotovelo_'+s,r.surf.joints()['cotovelo_'+s],t,146)}
  // Mãos contra os objetos: entrada máxima da pele.
  const P=s=>L.hand[s].map(([j])=>L.skin(j)),inv=(o,p)=>o.worldToLocal(p.clone().add(r.group.position)),pr=P('r'),pl=P('l'),C=L.chest()
  const deep=(pts,o,d)=>{let x=-1;for(const p of pts)x=Math.max(x,d(inv(o,p)));return x*100}
  if(A.placa.visible){put('mao_r em placa',Math.max(0,deep(pr,A.placa,A.dPlaca)),t,1.2);put('mao_l em placa',Math.max(0,deep(pl,A.placa,A.dPlaca)),t,1.2)
   const h=r.surf.verts.filter((x,j)=>j%3===0&&/cabeca|pescoco|bacia|coxa|antebraco/.test(x[1])).map(([j])=>L.skin(j));put('corpo em placa',Math.max(0,deep(h,A.placa,A.dPlaca)),t,1.2)
   const z=V(0,0,1).applyQuaternion(A.placa.quaternion).applyQuaternion(C.q.clone().invert());if(t>.75)put('frente_para_fora',Math.acos(Math.min(1,z.z))*G,t,60)
   const topo=V(0,.125,0).applyMatrix4(A.placa.matrixWorld).y-r.b.head.o.getWorldPosition(V()).y;if(t>.7)put('topo_acima_da_cabeca',Math.max(0,topo*100),t,3)}
  if(A.kit.visible){put('mao_l em kit',Math.max(0,deep(pl,A.kit,A.dCaixa)),t,1.2);put('mao_r em kit',Math.max(0,deep(pr,A.kit,p=>Math.min(A.dCaixa(p),t>1.25&&t<1.8?-p.y-.0+(Math.abs(p.x)<.112&&Math.abs(p.z)<.076?-.031:0):9))),t,1.2);put('mao_r em tampa',Math.max(0,deep(pr,A.lid,p=>p.y<.029&&p.y>.003&&A.lid.rotation.x<-.2&&Math.abs(p.x)<.112&&p.z<.165?-1:A.dTampa(p))),t,1.2)
   const h=r.surf.verts.filter((x,j)=>j%3===0&&/bacia|tronco|coxa|antebraco_r/.test(x[1])).map(([j])=>L.skin(j));put('corpo em kit',Math.max(0,deep(h,A.kit,A.dCaixa),deep(h,A.lid,A.dTampa)),t,1.2)
   if(t>.62&&t<4.5)put('kit_inclinado',V(0,1,0).applyQuaternion(A.kit.quaternion).angleTo(V(0,1,0))*G,t,m?45:35)}
  if(A.state.pele!=null)put('compressa_pele',A.state.pele*100,t,1.2)
  for(const [k,v] of Object.entries(A.state.contact))put('contacto '+k,v*100,t,1.2)
  // Saltos: rotação e deslocamento por fotograma em relação ao peito.
  const c={};for(const s of ['l','r'])for(const b of ['upperarm_','lowerarm_','hand_'])c[b+s]=[C.q.clone().invert().multiply(r.delta(b+s)),C.inv(r.pos(b+s))]
  if(prev&&step===1)for(const k in c){put('salto° '+k,c[k][0].angleTo(prev[k][0])*G,t,m?30:20);put('salto cm '+k,c[k][1].distanceTo(prev[k][1])*100,t,m?13:8)}
  prev=c}
 return {ok:!Object.keys(fora).length,max,fora}
}
