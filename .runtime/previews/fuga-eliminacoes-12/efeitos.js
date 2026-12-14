// Maré 05. Animação determinística em coordenadas da Doca 07, 960 × 540.
const overlay=document.getElementById('effects')
const pen=overlay.getContext('2d')
const holdTime=.075, unit=x=>Math.max(0,Math.min(1,x))
const ease=x=>1-(1-unit(x))**3
const smooth=x=>{const a=unit(x);return a*a*(3-2*a)}
const elapsedWithHold=(sec,kill)=>sec-(kill?Math.min(holdTime,Math.max(0,sec-.074)):0)
const dark='#10212a', scarlet='#ff484f'
function bloom(x,y,r,colour,power){
 if(power<=0)return
 pen.save();pen.globalAlpha*=power
 const g=pen.createRadialGradient(x,y,0,x,y,r)
 g.addColorStop(0,colour);g.addColorStop(.4,colour+'8b');g.addColorStop(1,colour+'00')
 pen.fillStyle=g;pen.fillRect(x-r,y-r,2*r,2*r);pen.restore()
}
function stroked(d,col,w){
 pen.strokeStyle=col;pen.lineWidth=w;pen.stroke(d)
}
function gradient(x1,y1,x2,y2,stops){
 const g=pen.createLinearGradient(x1,y1,x2,y2)
 for(const [p,c] of stops)g.addColorStop(p,c)
 return g
}
// A silhueta é uma máscara para um campo de alturas estático. As normais
// dão volume à caveira e refletem duas fontes de estúdio na água em movimento.
const faceShape=new Path2D('M0-34C-17-34-28-25-28-10Q-28-4-25 1L-26 8Q-26 12-19 14L-16 15L-15 24Q-14 28-8 31L-5 33H5L8 31Q14 28 15 24L16 15L19 14Q26 12 26 8L25 1Q28-4 28-10C28-25 17-34 0-34Z')
const socket=new Path2D('M4-3C5-8 14-13 19-9Q24-6 21 0Q20 5 13 6C7 7 3 3 4-3Z')
const nose=new Path2D('M0 4Q2 4 5 12Q6 16 3 15L0 13L-3 15Q-6 16-5 12Q-2 4 0 4Z')
const teeth=new Path2D('M-13 18 Q0 23 13 18M0 18V26M-5 17L-5 25M5 17L5 25M-10 16L-10 23M10 16L10 23')
function cavities(){
 const deep=gradient(0,-11,0,14,[[0,'#080e16'],[.68,'#101722'],[1,'#302e36']])
 for(const sign of [-1,1]){
  pen.save();pen.scale(sign,1)
  stroked(socket,'#ffffff59',1.25)
  pen.fillStyle=deep;pen.fill(socket)
  stroked(new Path2D('M4-1Q4-8 17-10'), '#050b17d9',1.5)
  stroked(new Path2D('M8 5Q17 8 21 0'),'#f7f7ff5a',.67)
  stroked(new Path2D('M23 11L16 13L13 19L13 23'),'#211d22c4',1.6)
  pen.restore()
 }
 pen.fillStyle=deep;pen.fill(nose)
 stroked(teeth,'#110f13ed',1.7)
}
function makeRelief(){
 const side=152,s=2
 const plate=document.createElement('canvas');plate.width=plate.height=side
 const ctx=plate.getContext('2d',{willReadFrequently:true})
 ctx.setTransform(s,0,0,s,side/2,side/2);ctx.fill(faceShape)
 const mask=ctx.getImageData(0,0,side,side).data
 const frame=ctx.createImageData(side,side),z=new Float32Array(side*side)
 const data=[]
 for(let j=1;j<side-1;j++)for(let i=1;i<side-1;i++){
  const n=j*side+i
  if(!mask[4*n+3])continue
  const x=i/s-38,y=j/s-38
  const ell=(a,b,w,h)=>Math.exp(-((x-a)**2/(w*w)+(y-b)**2/(h*h)))
  const duo=(a,b,w,h)=>ell(a,b,w,h)+ell(-a,b,w,h)
  z[n]=3+19*ell(0,-15,25,20)+10*ell(0,7,18,19)
   +4.6*duo(13,-11,8.7,3.8)-8.6*duo(12,-2,7.8,6.1)
   +5.5*duo(19,8,6.3,4.6)+4.2*ell(0,2,3.6,6.8)-4.5*ell(0,11,3.4,4.2)
   +4.4*ell(0,19,12,5.5)-2.4*ell(0,21,12,1.3)+4.4*ell(0,28,12,4.8)
   -3.4*duo(15,17,3.2,6.8)
 }
 for(let j=1;j<side-1;j++)for(let i=1;i<side-1;i++){
  const n=j*side+i
  if(!mask[4*n+3])continue
  const dx=(z[n-1]-z[n+1])*.9,dy=(z[n-side]-z[n+side])*.9
  const nz=1/Math.hypot(dx,dy,1),nx=dx*nz,ny=dy*nz
  const front=unit(.25+nx*.3-ny*.44+nz*.5)
  const fresnel=(1-nz)**2
  const gloss=unit(-.48*nx-.59*ny+.65*nz)**13+.78*unit(.71*nx-.28*ny+.646*nz)**19
  data.push({i:4*n,x:i/s-38,y:j/s-38,front,fresnel,gloss,nx,ny,a:mask[4*n+3]})
 }
 return {plate,ctx,frame,data}
}
const relief=makeRelief()
function headTide(t,light,take){
 // O bordo livre acelera ao descer. A parte vazia revela o vidro.
 const fall=unit((t-.085)/.389)
 const redLevel=-41+82*Math.pow(fall,1.58)
 const exit=smooth((t-.51)/.22)
 const glow=light?1:0
 const {frame,ctx,plate,data}=relief,rgba=frame.data
 const phase=21*t+take*.91
 for(const p of data){
  const {x,y,ny,i}=p
  const surface=redLevel+2.6*Math.sin(.146*x-phase*.78)+1.2*Math.sin(.31*x+phase)+1.1*ny
  const dr=y-surface
  const red=smooth((dr+1.1)/2.2)
  const glass=1-red
  const redLip=1-smooth(Math.abs(dr)/2.1)
  const f=p.front,e=p.fresnel,h=p.gloss
  const spec=(.3+.7*glow)*(h*.74+e*.39)
  const glint=(.45+.55*glow)*redLip
  rgba[i]=glass*(19+f*35)+red*(126+157*f)+spec*195+glint*209
  rgba[i+1]=glass*(25+f*37)+red*(6+31*f)+spec*199+glint*92
  rgba[i+2]=glass*(33+f*44)+red*(15+35*f)+spec*206+glint*100
  rgba[i+3]=p.a*(.91+.09*e-.13*glass)
 }
 ctx.putImageData(frame,0,0)
 pen.save()
 const entry=ease(t/.082)
 pen.translate(0,102+6*(1-entry)-9*exit)
 const k=1.09-.09*entry+.035*Math.sin(t*14.5)
 const scale=.91*k*(2/3)
 pen.scale(scale,scale)
 if(light)bloom(1,Math.max(-5,redLevel),43,'#ff172a',.64*(1-smooth((t-.132)/.29)))
 pen.shadowColor='#081319b5';pen.shadowOffsetY=3;pen.shadowBlur=9
 pen.drawImage(plate,-38,-38,76,76)
 pen.shadowColor='transparent'
 const rim=gradient(-18,-31,17,28,[[0,'#fffaffbc'],[.31,'#ffffff19'],[.62,'#1017229a'],[1,'#f8f8ff81']])
 stroked(faceShape,rim,.8)
 pen.lineJoin='round';pen.lineCap='round'
 cavities()
 pen.restore()
}
function paintFeedback({enabled,head,seconds,take,kill,showNumber,showIcon,showLight}){
 pen.setTransform(2,0,0,2,0,0)
 pen.clearRect(0,0,960,540)
 if(!enabled||!head||seconds<0)return
 const t=elapsedWithHold(seconds,kill)
 pen.save();pen.translate(480,270)
 if(showNumber&&t<.62){
  pen.save();pen.globalAlpha=unit((.62-t)/.21)
  const s=1+.31*Math.exp(-12*t)*Math.sin(24*t)
  pen.translate(-69-14*unit(t/.39),-20-47*(1-Math.exp(-5*t)))
  pen.scale(s,s);pen.textAlign='right';pen.textBaseline='middle'
  pen.font='700 29px Ubuntu';pen.shadowColor='#071c30';pen.shadowBlur=5
  const value='48'
  pen.lineWidth=3.5;pen.strokeStyle=dark;pen.strokeText(value,0,0)
  pen.fillStyle=scarlet;pen.fillText(value,0,0);pen.restore()
 }
 if(kill&&showIcon&&t<.73){
  pen.save();pen.globalAlpha=1-smooth((t-.495)/.235)
  headTide(t,showLight,take)
  pen.restore()
 }
 pen.restore()
}
