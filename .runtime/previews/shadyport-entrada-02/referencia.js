/* Abertura da série 01, só para comparar. */
const REF=(()=>{const MARCA={"h": {"w": 2787, "h": 712, "p": [["ink", "M0 12L556 12L556 177L221 177L221 295L509 295L509 453L221 453L221 700L0 700ZM929 712Q765 712 675.5 638Q586 564 586 423L586 12L807 12L807 420Q807 478 838 512.5Q869 547 928 547Q987 547 1018.5 512Q1050 477 1050 420L1050 12L1271 12L1271 423Q1271 564 1182 638Q1093 712 929 712ZM2026 261L1815 261Q1815 218 1777 191.5Q1739 165 1685 165Q1607 165 1567 206.5Q1527 248 1527 324L1527 388Q1527 464 1567 505.5Q1607 547 1685 547Q1739 547 1777 521.5Q1815 496 1815 456L1659 456L1659 316L2026 316L2026 700L1912 700L1890 632Q1796 712 1644 712Q1473 712 1387 622.5Q1301 533 1301 356Q1301 181 1398.5 90.5Q1496 0 1676 0Q1775 0 1854 30Q1933 60 1979.5 118.5Q2026 177 2026 261ZM2553 700L2524 603L2283 603L2254 700L2028 700L2279 12L2536 12L2787 700ZM2329 449L2478 449L2406 204L2402 204Z"]]}, "s": {"w": 2787, "h": 712, "p": [["ink", "M0 12L556 12L556 177L221 177L221 295L509 295L509 453L221 453L221 700L0 700ZM929 712Q765 712 675.5 638Q586 564 586 423L586 12L807 12L807 420Q807 478 838 512.5Q869 547 928 547Q987 547 1018.5 512Q1050 477 1050 420L1050 12L1271 12L1271 423Q1271 564 1182 638Q1093 712 929 712ZM2026 261L1815 261Q1815 218 1777 191.5Q1739 165 1685 165Q1607 165 1567 206.5Q1527 248 1527 324L1527 388Q1527 464 1567 505.5Q1607 547 1685 547Q1739 547 1777 521.5Q1815 496 1815 456L1659 456L1659 316L2026 316L2026 700L1912 700L1890 632Q1796 712 1644 712Q1473 712 1387 622.5Q1301 533 1301 356Q1301 181 1398.5 90.5Q1496 0 1676 0Q1775 0 1854 30Q1933 60 1979.5 118.5Q2026 177 2026 261ZM2553 700L2524 603L2283 603L2254 700L2028 700L2279 12L2536 12L2787 700ZM2329 449L2478 449L2406 204L2402 204Z"]]}, "l": {"w": 1271, "h": 700, "p": [["ink", "M0 0L556 0L556 165L221 165L221 283L509 283L509 441L221 441L221 688L0 688ZM929 700Q765 700 675.5 626Q586 552 586 411L586 0L807 0L807 408Q807 466 838 500.5Q869 535 928 535Q987 535 1018.5 500Q1050 465 1050 408L1050 0L1271 0L1271 411Q1271 552 1182 626Q1093 700 929 700Z"]]}, "r": {"w": 1486, "h": 712, "p": [["ink", "M725 261L514 261Q514 218 476 191.5Q438 165 384 165Q306 165 266 206.5Q226 248 226 324L226 388Q226 464 266 505.5Q306 547 384 547Q438 547 476 521.5Q514 496 514 456L358 456L358 316L725 316L725 700L611 700L589 632Q495 712 343 712Q172 712 86 622.5Q0 533 0 356Q0 181 97.5 90.5Q195 0 375 0Q474 0 553 30Q632 60 678.5 118.5Q725 177 725 261ZM1252 700L1223 603L982 603L953 700L727 700L978 12L1235 12L1486 700ZM1028 449L1177 449L1105 204L1101 204Z"]]}},fuga=true,items=[["atual"]],index=0;let uid=0,t=0
const cores={
 noite:{f:'#0C1726',ink:'#fff',eye:'#FFC81A',tape:'#FFC81A',plate:'#FFC81A',stencil:'#0C1726',crack:'#FF6B3D'},
 sal:{f:'#fff',ink:'#0C1726',eye:'#0C1726',tape:'#E8A800',plate:'#0C1726',stencil:'#fff',crack:'#FF6B3D'},
 sol:{f:'#FFC81A',ink:'#0C1726',eye:'#0C1726',tape:'#fff',plate:'#0C1726',stencil:'#FFC81A',crack:'#D9431A'}}
/* desenha uma marca dentro de uma caixa; ax: 0 esquerda, .5 centro, 1 direita */
function marca(a,x,y,w,h,c,{ax=.5,ay=.5,mono,max=h}={}){
 const s=Math.min(w/a.w,max/a.h),X=x+(w-a.w*s)*ax,Y=y+(h-a.h*s)*ay
 const p=(r,d,f)=>'<path fill="'+f+'" fill-rule="'+(r==='stencil'?'nonzero':'evenodd')+'" d="'+d+'"/>'
 let b='',defs=''
 const st=mono&&a.p.find(q=>q[0]==='stencil')
 if(st){const id='k'+(++uid);defs='<mask id="'+id+'" maskUnits="userSpaceOnUse" x="0" y="0" width="'+a.w+'" height="'+a.h+'"><rect width="'+a.w+'" height="'+a.h+'" fill="#fff"/>'+p('stencil',st[1],'#000')+'</mask>'
  b=defs+'<g mask="url(#'+id+')">'+p('plate',a.p.find(q=>q[0]==='plate')[1],c.ink)+'</g>'
 }else b=a.p.map(q=>p(q[0],q[1],mono?c.ink:c[q[0]])).join('')
 return '<g transform="translate('+X+','+Y+') scale('+s+')">'+b+'</g>'
}
const cara=(x,y,d)=>'<image href="lookout.png" x="'+x+'" y="'+y+'" width="'+d+'" height="'+d+'"/>'
const texto=(x,y,s,v,f,o=1,fam='Barlow',extra='')=>'<text x="'+x+'" y="'+y+'" font-size="'+s+'" fill="'+f+'" opacity="'+o+'" font-family="'+fam+'" '+extra+'>'+v+'</text>'
const id=()=>fuga?'atual':items[index][0]
function conjunto(m,x,y,w,h,c,op={}){ /* Lookout + nome */
 const a=m.h,d=h,g=h*.2,s=Math.min((w-d-g)/a.w,h*.72/a.h),W=d+g+a.w*s,X=x+(w-W)/2
 return cara(X,y,d)+marca(a,X+d+g,y,a.w*s,h,c,op)
}
function menu(m,nome=1){
 const L=76,c=cores.noite,rows=[['MAPA',214,64,23,12],['VESTUÁRIO',289,40,18,7],['ZONA DE TESTES',335,40,18,7],['DEFINIÇÕES',381,40,18,7],['SAIR',431,40,15,7]]
 let o='<defs><linearGradient id="veu"><stop stop-color="#0C1726" stop-opacity=".86"/><stop offset=".62" stop-color="#0C1726" stop-opacity="0"/></linearGradient></defs><image href="baia.jpg" width="1280" height="720" preserveAspectRatio="xMidYMid slice"/><rect width="1280" height="720" fill="url(#veu)"/>'
 const chapa=id()==='cais'
 o+=marca(m.h,L,chapa?84:100,fuga||id()==='atual'?180:430,chapa?84:60,c,{ax:0,ay:.5})
 o+='<rect x="76" y="218" width="1.2" height="249" fill="#fff" opacity=".22"/><rect x="75" y="222" width="3" height="48" rx="1.5" fill="#4AD8E8"/><path d="M98 240l4.5 4.5-4.5 4.5-4.5-4.5z" fill="#4AD8E8"/>'
 rows.forEach((r,i)=>o+=texto(i?96:110,r[1]+r[4]+r[3],r[3],r[0],i?'#fff':'#4AD8E8',i?.7:1,'Bric','font-weight="700"'))
 return o+texto(76,680,11,'↑ ↓  NAVEGAR      ENTER  CONFIRMAR','#A8BDD0',.8,'Barlow','font-weight="600" xml:space="preserve"')
}
const sm=(a,b,v)=>{v=Math.max(0,Math.min(1,(v-a)/(b-a)));return v*v*(3-2*v)}
function abertura(m){
 const c=cores.noite,k=id(),racha=sm(.55,1.5,t),fora=1-sm(1.15,1.65,t),orb=sm(1.2,1.9,t),agua=sm(1.6,3.7,t),wipe=sm(4,4.75,t)
 const W=1280*(1-wipe)
 let o=wipe>0?menu(m):''
 if(W<1)return o
 o+='<defs><clipPath id="cort"><rect width="'+W+'" height="720"/></clipPath><clipPath id="bola"><circle cx="640" cy="350" r="101"/></clipPath></defs><g clip-path="url(#cort)">'+(agua>0?'<image href="baia.jpg" width="1280" height="720" preserveAspectRatio="xMidYMid slice"/>':'')+'<rect width="1280" height="720" fill="#060D18" opacity="'+(1-.5*agua)+'"/>'
 if(fora>0){
  const dx=racha*330,solto=k==='cais'||k==='lacre',ent=sm(0,.4,t)
  const lado=(esq)=>{
   const s=esq?-1:1,a=esq?m.l:m.r,n=k==='atual'
   const w=n?150:300,h=solto?(k==='cais'?176:190):n?150:150
   let g=''
   if(!solto){const X=q=>640+s*q,q=n?[0,96,146,96,0]:[0,330,382,330,0];g='<path d="M'+X(q[0])+' 268H'+X(q[1])+'L'+X(q[2])+' 350L'+X(q[3])+' 432H'+X(q[4])+'Z" fill="#0C1726" stroke="#4AD8E8" stroke-width="2.5"/>'+(racha>0||ent>.9?'<path d="M640 268V432" stroke="#FF6B3D" stroke-width="3"/>':'')}
   const tw=n?62:290,th=n?60:76
   if(solto){const r=k==='cais'?372:350,gap=k==='cais'?1.5:12;g+=marca(a,esq?640-gap-r:640+gap,255,r,190,c,{ax:esq?1:0})}
   else g+=marca(a,esq?640-(n?20:18)-tw:640+(n?20:18),350-th/2,tw,th,c,{ax:esq?1:0})
   return '<g opacity="'+ent*fora+'" transform="translate('+s*dx+',0)">'+g+'</g>'
  }
  o+=lado(true)+lado(false)
 if(racha<.5){const f=sm(.4,.6,t)*(1-sm(.8,1.1,t));o+='<rect x="638" y="235" width="4" height="230" rx="2" fill="#4AD8E8" opacity="'+f+'"/>'}
 }
 if(orb>0){
  const y=451-202*agua;let on='M539 '+y;for(let x=539;x<=741;x+=6)on+='L'+x+' '+(y+Math.sin(x*.05+t*5)*5)
  o+='<g opacity="'+orb+'"><circle cx="640" cy="350" r="101" fill="#0C1726" opacity=".6"/><path clip-path="url(#bola)" d="'+on+'V460H539Z" fill="#2aa9c4" opacity=".75"/><circle cx="640" cy="350" r="101" fill="none" stroke="#4AD8E8" stroke-width="2.5"/>'+cara(602,312,76)+texto(640,484,12,String(Math.round(agua*100)).padStart(2,'0')+'%','#fff',.9,'Barlow','text-anchor="middle" font-weight="600"')+'</g>'
 }
 if(wipe>0)o+='<rect x="'+(W-2.5)+'" width="2.5" height="720" fill="#4AD8E8"/>'
 return o+'</g>'
}
return v=>{t=v;return abertura(MARCA)}})()
