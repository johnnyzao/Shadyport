// Rule for the money on the table. cm, table frame: x sideways, y backwards, z above the tabletop.
// Three pyramids along the tabletop. Brick = stack of 5 bundles (50 000), the same one the hand carries in the game.
// Each pyramid grows in shells of 1, 5 and 14 bricks. No brick already placed changes position.
export const UNIDADE=10000,PILHA=50000,NIVEIS=3,ALTO=1.8,LARGO=15.5,FUNDO=7.4,ATRAS=-1.1
export const CENTROS=[0,-49,49],COMPLETAS=[3,15,42]
const tijolos=[]
for(let n=1;n<=NIVEIS;n++)CENTROS.forEach((cx,grupo)=>{ // completes the same shell on all three before moving on to the next
 const casca=[],base=(m,a)=>-Math.floor(m/2)+a/2
 for(let a=0;a<n;a++){const lado=n-a,antes=lado-1,b=base(n-1,a)
  for(let f=0;f<lado;f++)for(let i=0;i<lado;i++){const c=base(n,a)+i
   if(!(antes>0&&f<antes&&c>=b&&c<b+antes))casca.push({grupo,andar:a,c,f:f+a/2,x:cx+c*LARGO,y:ATRAS-(f+a/2)*FUNDO,z:a*5*ALTO})}}
 // Rises as soon as there are four supports; new rows enter at the front, on the player's side.
 const apoiado=t=>!t.andar||tijolos.filter(b=>b.grupo===grupo&&b.andar===t.andar-1&&Math.abs(b.c-t.c)<.6&&Math.abs(b.f-t.f)<.6).length===4
 while(casca.length){const k=casca.filter(apoiado).sort((p,q)=>q.andar-p.andar||p.f-q.f||Math.abs(p.c)-Math.abs(q.c)||p.c-q.c)[0];casca.splice(casca.indexOf(k),1);tijolos.push(k)}
})
export const TIJOLOS=tijolos,LIMITE=PILHA*tijolos.length
export const AVULSO={x:0,y:-23.9,z:0}
const fracao=v=>v<=0?0:v<1500?.15:v>=UNIDADE?1:v/UNIDADE // igual a ShadyportCashRules::Fraction
const acaso=n=>{const x=Math.sin(n*91.7+3.1)*43758.5453;return (x-Math.floor(x))*2-1}
// Returns one bundle per entry: base position, rotation in degrees and thickness scale.
export function maços(total){
 const v=Math.max(0,Math.min(LIMITE,total|0)),cheias=Math.floor(v/PILHA),resto=v-cheias*PILHA,r=[]
 const pilha=(t,q,s)=>{for(let k=0;q>0;k++,q-=UNIDADE)r.push({x:t.x+acaso(s*31+k)*.16,y:t.y+acaso(s*17+k+400)*.14,z:t.z+k*ALTO,giro:acaso(s*13+k+900)*1.1,escala:fracao(q),tijolo:s})}
 for(let i=0;i<cheias;i++)pilha(tijolos[i],PILHA,i)
 if(resto)pilha(AVULSO,resto,99)
 return r
}
// Light version: one piece per full stack and loose bundles only for the remainder.
export function leve(total){
 const v=Math.max(0,Math.min(LIMITE,total|0)),n=Math.floor(v/PILHA)
 return {pilhas:tijolos.slice(0,n).map((t,i)=>({x:t.x+acaso(i*17+3)*.12,y:t.y+acaso(i*23+5)*.1,z:t.z,giro:(i%2)*180+acaso(i*13+9)*.8,tijolo:i})),soltos:maços(v).filter(q=>q.tijolo===99)}
}
