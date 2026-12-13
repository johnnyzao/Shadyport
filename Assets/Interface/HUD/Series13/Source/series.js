// Maré 13 • As peças são desenhadas em coordenadas da caveira (67 unidades de altura).
const titles=['Elimination','Double Kill','Multi Kill','Ultra Kill','Fantastic','Unbelievable']
const slug=n=>titles[Math.min(titles.length,n)-1].toLowerCase().replaceAll(' ','-')
const colours=['#ff4549','#ff6b5b','#ff9164','#ffc572','#ffba62','#ffce83']
const half=Math.PI,tau=2*half
function shape(d,fill,edge,width=.65){
 const p=typeof d==='string'?new Path2D(d):d
 if(fill){pen.fillStyle=fill;pen.fill(p)}
 if(edge)stroked(p,edge,width)
}
function twins(draw){
 for(const side of [1,-1]){pen.save();pen.scale(side,1);draw(side);pen.restore()}
}
function crystal(x,y,w,h,hot=true){
 pen.save();pen.translate(x,y);pen.scale(w,h)
 const tip='M0-1L.76 0 0 1-.76 0Z'
 shape(tip,hot?'#ff3b18':'#f29a3d')
 shape('M0-1L0 0-.76 0Z','#fff2c6')
 shape('M0-1L0 0 .76 0Z',hot?'#ff9b67':'#ffce61')
 shape('M.76 0L0 1 0 0Z',hot?'#920c17':'#b7430a')
 shape(tip,null,'#fff2dc',.055);pen.restore()
}
const goldTone=[[0,'#fffce7'],[.11,'#ffecb6'],[.32,'#f3a342'],[.5,'#793217'],[.56,'#ffca6c'],[.81,'#7f240f'],[1,'#481621']]
const steelTone=[[0,'#ffffff'],[.11,'#fff1ec'],[.32,'#d9b7b1'],[.5,'#683337'],[.56,'#ff9887'],[.81,'#861924'],[1,'#311524']]
function wing(r,t,s){
 const spread=ease((t-.012)/.177)
 const retract=smooth((t-.495)/.19)
 const angle=(1-spread)*.72-retract*.28+.032*Math.sin(13*t)
 const metal=r>=4?goldTone:steelTone
 const sweep=r===2?1:r===3?2:r===4?3:4
 for(let j=sweep-1;j>=0;j--){
  const start=j*.021
  const unfold=ease((t-start)/.135)
  if(unfold<=0)continue
  pen.save();pen.globalAlpha*=unfold
  pen.translate(18,1+j*2)
  pen.rotate(angle+j*(r<5?.45:.313)+(r===2?-.12:r===3?-.17:r===4?-.24:r===5?-.31:-.32)-.16*(1-unfold))
  const length=([0,0,33,45,56,66,74][r]-j*6)*(1-.16*retract)
  pen.scale(length/65*(.28+.72*unfold),.91+.08*(r>=5))
  const outline='M-6 7Q11-13 30-12Q51-11 65-22Q62-11 54-5L57-6Q47 5 31 8L34 9Q13 17-6 7Z'
  shape(outline,'#35111b','#240f18',3.3)
  shape(outline,gradient(0,-14,4,14,metal),r>=4?'#ffe0a7':'#ffc4b7',.79)
  shape('M-3 7Q14-8 32-8Q51-8 62-18Q48-4 30-1Q9 1-3 7Z',gradient(1,10,57,-13,[[0,'#711226'],[.34,'#bd1725'],[.75,'#fe4a2d'],[1,'#ffbb6d']]))
  shape('M-3 7Q15-1 35-2L55-8Q40 4 25 6L28 7Q11 12-3 7Z',gradient(4,5,50,-1,[[0,'#210f1c'],[.7,'#810b21'],[1,'#f04830']]))
  shape('M3 5Q17-2 34-2Q42-3 52-7Q40-1 29 0Q15 1 3 5Z',r>=4?'#ffce7e':'#ff9d8b')
  shape('M7-2Q17-11 35-11Q49-11 62-19',null,'#fff4d5',.86)
  if(r>=5){shape('M7 5L22-4L34-6L21 0Z','#ff8050');shape('M16 8L30 2 41 0 28 5Z','#b72926')}
  pen.restore()
 }
 if(r>=3){
  pen.save();pen.rotate(angle*.35)
  const tip=r===3?45:r===4?51:56
  pen.translate(24,7);pen.scale((tip-24)/31*spread,spread)
  shape('M-6-4Q8 4 31-4Q27 8 13 14Q20 14 22 13Q13 23-5 24L-10 13Z',gradient(18,-4,25,24,metal),'#35121e',1.3)
  shape('M-6 0Q8 8 27 0Q19 9 2 12L9 14L-5 20Z','#680d19')
  shape('M0 5Q10 9 24 3L12 9Z','#ff6742')
  pen.restore()
 }
}
function crown(r,t){
 const reveal=ease((t-.075)/.14)
 if(!reveal)return
 pen.save();pen.translate(0,-20+9*(1-reveal));pen.scale(reveal,reveal)
 const metal=gradient(-10,-35,7,9,goldTone)
 if(r>=6){
  const high=32
  twins(()=>{
   shape('M0 1L12-18 17-11 32-27 24-1 16 5Z','#351320','#351320',3)
   shape('M0 1L12-18 17-11 32-27 24-1 16 5Z',metal,'#ffdf95',.88)
   shape('M7 0L14-10 17-6 28-20 21-4Z','#9a171a')
   shape('M7 1L20-1 28-20 19-4Z','#ff6834')
   shape('M21-11L32-27 26-11 24-15Z','#fff6da')
  })
  const spear='M0 -'+high+'L13 -12L0 7L-13-12Z'
  shape(spear,metal,'#360d16',1.85);shape(spear,null,'#ffda84',.84)
  crystal(0,-14,10,(high-6)*.55)
  shape('M0-4L4-12 0-23-4-12Z','#ffe697')
 }else if(r>=4){
  twins(()=>{shape('M0-4L23-14 17 2 0 9Z',metal,'#54141e',1.5);shape('M4-2L20-10 13-1Z','#8a1315')})
 }
 twins(()=>{
  shape('M0 11L-3 2Q16-5 27-4L24 0Q14-1 0 11Z',metal,'#43121a',.91)
  shape('M2 5Q15-2 25-2',null,'#ffe29e',.8)
 })
 crystal(0,0,r>=6?7:5,r>=6?10:7,r!==4)
 pen.restore()
}
function orbit(r,t){
 const a=ease((t-.025)/.23)
 const rr=33+r*2.7+Math.sin(8*t)*1.5
 const col=colours[r-1]
 pen.save()
 pen.rotate(.28*(1-a)+t*.085)
 for(let q=0;q<2;q++){
  const radius=rr+q*4
  const p=new Path2D();p.arc(0,0,radius,-half/2,-half/2+tau*a)
  stroked(p,'#48182c',q?1.35:3.8);stroked(p,q?'#ffb35e':col,q?.54:1.55)
 }
 for(let i=0;i<36;i++){
  pen.save();pen.rotate(i*tau/36)
  const h=i%3===0?5.8:1.65
  shape('M0 -'+(rr+3)+'v-'+(h*a),null,i%3===0?'#ffe4af':'#e36639',i%3===0?1.25:.6)
  if(r>=6&&i%3===0)crystal(0,-rr-11,1.9,3*a,false)
  pen.restore()
 }
 pen.restore()
}
function particles(r,t){
 const total=3+r*5
 for(let i=0;i<total;i++){
  const u=unit((t-((i*73)%17)*.007)/(.37+.17*((i*17)%19)/19))
  if(u===0||u===1)continue
  const p=i*2.39996+r*.83
  const len=26+(21+r*6)*(.4+(i*29%37)/37)*ease(u)
  pen.save()
  pen.globalAlpha*=Math.sin(half*u)**.66
  pen.rotate(p);pen.translate(len,5*u*u)
  const l=(2+(i*31%13)*.75)*(1-u)
  pen.fillStyle=i%3===0?'#fff5ce':i%3===1?'#ff4924':colours[r-1]
  pen.beginPath();pen.moveTo(-l*2.7,0);pen.lineTo(0,-.8);pen.lineTo(1.7,0);pen.lineTo(0,.8);pen.fill();pen.restore()
 }
}
function drawMark(ctx,count,seconds,x,y,scale,light=true,dust=true,legacy=false){
 pen=ctx
 const r=legacy?1:Math.min(count,titles.length),t=elapsedWithHold(seconds,true)
 const local=t/(1+.092*(r-1))
 if(local>=.73||local<0)return
 pen.save();pen.translate(x,y);pen.scale(scale,scale)
 pen.lineJoin='round';pen.lineCap='round'
 pen.globalAlpha*=1-smooth((local-.495)/.235)
 if(r>1){
  if(light)bloom(0,0,54+r*6,'#ff482d',(.34+.095*Math.sin(17*local))*(1-smooth((local-.33)/.31)))
  if(dust)particles(r,local)
  if(r>=5)orbit(r,local)
  twins(s=>wing(r,local,s))
 }
 headTide(local,light,0,r)
 if(r>=3){
  pen.save();pen.translate(0,9*(1-ease(local/.082))-14*smooth((local-.51)/.22))
  const k=1.09-.09*ease(local/.082)+.035*Math.sin(local*14.5)
  pen.scale(k,k)
  if(r===3)crystal(0,-22,4,7)
  else crown(r,local)
  twins(()=>{
   if(r>=4)shape('M5-5Q15-17 25-11L19-10Q13-10 5-5Z',gradient(5,-13,14,-4,goldTone),'#420a16',.65)
   if(r>=3&&light){
    const glow=ease((local-.07)/.09)*(1-smooth((local-.36)/.14))
    bloom(12,-2,r>=6?10:6,'#ff351c',.85*glow)
    pen.globalAlpha*=glow
    shape('M8-1L18-5Q15 1 8-1Z',r>=6?'#fff7dd':'#ffcf94')
   }
  })
  pen.restore()
 }
 pen.restore()
}
function thumbnail(canvas,n){
 const c=canvas.getContext('2d')
 c.clearRect(0,0,canvas.width,canvas.height)
 const scale=canvas.width/Math.max(131,105+n*15)
 drawMark(c,n,.28+(n-1)*.018,canvas.width/2,canvas.height*(n>=6?.55:.5),Math.min(scale,canvas.height/(85+n*9)),true,false)
}
