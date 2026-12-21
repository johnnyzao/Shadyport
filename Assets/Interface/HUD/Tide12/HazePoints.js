// Acertos 03 · camada aprovada para o canvas de efeitos da Maré 12.
function seeded(seed) {
 return () => {seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
}
const brumaRadius=480*Math.tan(3*Math.PI/180)/Math.tan(42*Math.PI/180)
function brumaPoints(head,t,take,light){
 if(t<0||t>=.21)return
 // Trajetórias assimétricas. A segunda tomada muda só o azimute e o alcance.
 const angles=head?[-167,-109,-71,-25,38,141]:[-146,-46,24,119]
 const rng=seeded(9629+take*149+(head?73:0))
 const warmth=head?'255,168,45':'75,209,255'
 pen.save()
 pen.beginPath();pen.arc(0,0,brumaRadius-.8,0,Math.PI*2);pen.clip()
 for(let i=0;i<angles.length;i++){
  const a=angles[i]*Math.PI/180+(take?-.26:.04)+(rng()-.5)*.24
  const born=i===0?0:.002+i*.002+rng()*.007
  const life=(head?.154:.132)+rng()*.035
  const limit=17+rng()*6+(i===0?1:0)
  const size=1.35+rng()*.54
  const u=(t-born)/life
  if(u<0||u>=1)continue
  const reach=10+(limit-10)*(1-(1-u)**3)
  const angle=a+.09*u*(i%2?-1:1)
  const x=reach*Math.cos(angle),y=reach*Math.sin(angle)+1.4*u*u
  const power=(.84+.16*unit(u/.065))*(1-unit((u-.29)/.71)**1.35)
  const core=size*(1-.64*u*u)
  // A luz de cada ponto tem alcance finito. A cena conserva a exposição original.
  const extent=Math.min(brumaRadius-1-Math.hypot(x,y),core*(3.25-1.6*u))
  pen.save();pen.translate(x,y)
  if(light&&extent>core){
   const glow=pen.createRadialGradient(0,0,0,0,0,extent)
   glow.addColorStop(0,'rgba('+warmth+',.96)')
   glow.addColorStop(.33,'rgba('+warmth+',.62)')
   glow.addColorStop(.67,'rgba('+warmth+',.19)')
   glow.addColorStop(1,'rgba('+warmth+',0)')
   pen.globalAlpha=power*(1-u)**1.5
   pen.fillStyle=glow;pen.fillRect(-extent,-extent,extent*2,extent*2)
  }
  pen.globalAlpha=power
  pen.rotate(angle)
  pen.beginPath();pen.ellipse(0,0,core*(1.17-.15*u),core*.83,0,0,Math.PI*2)
  pen.fillStyle=head?'#FFEDAE':'#C9FAFF';pen.fill()
  pen.lineWidth=.48;pen.strokeStyle=head?'#DE8F32':'#449FAC';pen.stroke()
  pen.beginPath();pen.arc(0,0,core*.53,0,Math.PI*2);pen.fillStyle='#FFFDF8';pen.fill()
  pen.restore()
 }
 pen.restore()
}
