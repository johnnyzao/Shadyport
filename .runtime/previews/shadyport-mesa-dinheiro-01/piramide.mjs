// Regra do dinheiro na mesa. cm, referencial da mesa: x para o lado, y para trás, z acima do tampo.
// Três pirâmides ao longo do tampo. Tijolo = pilha de 5 maços (50 000), a mesma que a mão transporta no jogo.
// Cada pirâmide cresce em cascas de 1, 5 e 14 tijolos. Nenhum tijolo já pousado muda de sítio.
export const UNIDADE=10000,PILHA=50000,NIVEIS=3,ALTO=1.8,LARGO=15.5,FUNDO=7.4,ATRAS=1.9
export const CENTROS=[0,-49,49],COMPLETAS=[3,15,42]
const tijolos=[]
for(let n=1;n<=NIVEIS;n++)CENTROS.forEach((cx,grupo)=>{ // completa a mesma casca nas três antes de passar à seguinte
 const casca=[],base=(m,a)=>-Math.floor(m/2)+a/2
 for(let a=0;a<n;a++){const lado=n-a,antes=lado-1,b=base(n-1,a)
  for(let f=0;f<lado;f++)for(let i=0;i<lado;i++){const c=base(n,a)+i
   if(!(antes>0&&f<antes&&c>=b&&c<b+antes))casca.push({grupo,andar:a,c,f:f+a/2,x:cx+c*LARGO,y:ATRAS-(f+a/2)*FUNDO,z:a*5*ALTO})}}
 // Sobe assim que houver quatro apoios; filas novas entram à frente, do lado do jogador.
 const apoiado=t=>!t.andar||tijolos.filter(b=>b.grupo===grupo&&b.andar===t.andar-1&&Math.abs(b.c-t.c)<.6&&Math.abs(b.f-t.f)<.6).length===4
 while(casca.length){const k=casca.filter(apoiado).sort((p,q)=>q.andar-p.andar||p.f-q.f||Math.abs(p.c)-Math.abs(q.c)||p.c-q.c)[0];casca.splice(casca.indexOf(k),1);tijolos.push(k)}
})
export const TIJOLOS=tijolos,LIMITE=PILHA*tijolos.length
export const AVULSO={x:0,y:-23.2,z:0}
const fracao=v=>v<=0?0:v<1500?.15:v>=UNIDADE?1:v/UNIDADE // igual a ShadyportCashRules::Fraction
const acaso=n=>{const x=Math.sin(n*91.7+3.1)*43758.5453;return (x-Math.floor(x))*2-1}
// Devolve um maço por entrada: posição da base, rotação em graus e escala da espessura.
export function maços(total){
 const v=Math.max(0,Math.min(LIMITE,total|0)),cheias=Math.floor(v/PILHA),resto=v-cheias*PILHA,r=[]
 const pilha=(t,q,s)=>{for(let k=0;q>0;k++,q-=UNIDADE)r.push({x:t.x+acaso(s*31+k)*.16,y:t.y+acaso(s*17+k+400)*.14,z:t.z+k*ALTO,giro:acaso(s*13+k+900)*1.1,escala:fracao(q),tijolo:s})}
 for(let i=0;i<cheias;i++)pilha(tijolos[i],PILHA,i)
 if(resto)pilha(AVULSO,resto,99)
 return r
}
// Versão leve: uma peça por pilha cheia e maços soltos só no resto.
export function leve(total){
 const v=Math.max(0,Math.min(LIMITE,total|0)),n=Math.floor(v/PILHA)
 return {pilhas:tijolos.slice(0,n).map((t,i)=>({x:t.x+acaso(i*17+3)*.12,y:t.y+acaso(i*23+5)*.1,z:t.z,giro:(i%2)*180+acaso(i*13+9)*.8,tijolo:i})),soltos:maços(v).filter(q=>q.tijolo===99)}
}
