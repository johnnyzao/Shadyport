// Original vector swatches for the Bruma wardrobe. Render once, never during play.
// npm install --prefix .artifacts/bruma-provador @resvg/resvg-js@2.6.2
const {Resvg}=require('../.artifacts/bruma-provador/node_modules/@resvg/resvg-js')
const fs=require('node:fs'),path=require('node:path')
const out=path.join(__dirname,'../Assets/Interface/Bruma')
fs.mkdirSync(out,{recursive:true})
const ink='#152835',cream='#ffefcb',brass='#efb261',fog='#9ebbc2',rust='#c96542',sea='#2e7985',blue='#3f78a2'
const list=[],fills=new Map()
function shade(col,d){
 return '#'+col.slice(1).match(/../g).map(a=>Math.min(255,Math.max(0,Number.parseInt(a,16)+d)).toString(16).padStart(2,'0')).join('')
}
function grad(col){
 if(!fills.has(col))fills.set(col,'<linearGradient id="t'+col.slice(1)+'" x1="0" x2=".82" y1="0" y2="1"><stop stop-color="'+shade(col,38)+'"/><stop offset=".48" stop-color="'+col+'"/><stop offset="1" stop-color="'+shade(col,-30)+'"/></linearGradient>')
 return 'url(#t'+col.slice(1)+')'
}
const p=(d,f,a=1)=>'<path d="'+d+'" fill="'+f+'" opacity="'+a+'"/>'
const line=(d,f,w=2,a=1)=>'<path d="'+d+'" fill="none" stroke="'+f+'" stroke-width="'+w+'" opacity="'+a+'" stroke-linecap="round" stroke-linejoin="round"/>'
const r=(x,y,w,h,rr,f,a=1)=>'<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" rx="'+rr+'" fill="'+f+'" opacity="'+a+'"/>'
const dot=(x,y,rad,f)=>'<circle cx="'+x+'" cy="'+y+'" r="'+rad+'" fill="'+f+'"/>'
const mirror=s=>s+'<g transform="translate(120 0) scale(-1 1)">'+s+'</g>'
const group=(s,tf)=>'<g transform="'+tf+'">'+s+'</g>'
function coat(c,blouse=false){
 const d=shade(c,-39),l=shade(c,26)
 let art=p('M42 17 Q58 11 78 17 L81 34 H37Z',d)+p('M42 20L61 24L79 20L70 53H50Z',ink)
 art+=mirror(p('M41 19L18 29Q15 31 12 51L7 92L20 95L30 59L28 101Q42 105 59.9 104L61 44Z',grad(c))+line('M28 34Q30 46 30 63M15 87L21 88M33 95L54 96',d,1.3,.65)+p('M8 87L23 90L21 98L7 95Z',d))
 art+=p('M41 19L59.5 46L60 104L28 101L30 31Z',c,.28)+line('M60 45V102',d,2)
 art+=mirror(p('M42 14L60 44L45 37L34 44L36 24Z',grad(l))+line('M42 15L55 37',cream,1,.6))
 if(!blouse)art+=mirror(r(33,50,21,19,3,d,.75)+r(33,49,21,6,1,l)+dot(44,52,1.3,brass)+line('M34 88L48 79',d,3))
 else art+=line('M37 53H52V67Q44 72 37 67Z',d,1.4)
 for(let y=52;y<100;y+=11)art+=dot(60,y,1.5,cream)
 return art
}
function cap(c,style){
 if(style===4)return p('M26 73Q20 21 59 20Q97 20 94 73Z',grad(c))+['M35 66Q30 38 49 25','M48 65Q44 37 55 24','M64 65Q64 37 60 24','M79 65Q81 39 69 26'].map(d=>line(d,ink,2,.22)).join('')+r(22,62,76,24,7,grad(shade(c,-25)))+r(61,67,22,13,2,cream)+line('M65 75L68 71L71 75L74 71L77 75',c,1.5)
 if(style===3)return p('M15 94Q29 88 23 58Q18 19 56 10Q91 11 98 49L96 78L108 96L65 107Z',grad(c))+p('M55 23Q82 8 91 55Q94 91 65 93Q39 83 36 58Q36 39 55 23',grad(ink))+line('M47 28Q79 2 91 49M43 69L48 95M87 72L84 97',fog,3)
 if(style===6)return p('M19 78Q5 21 51 15Q98 8 99 59L95 94L41 102Z',grad(cream))+p('M33 57L104 57L99 97L53 104L31 86Z',grad(sea))+r(34,39,71,35,13,grad(ink))+line('M44 47H93','#91dcd9',3)+line('M68 85H91M69 90H91',ink,3)+dot(25,63,12,sea)+dot(25,63,7,ink)
 let art=style===5?p('M17 56Q41 35 95 48L90 68L19 72Z',grad(c)):p('M15 66Q13 24 48 21Q88 16 94 58Z',grad(c))+line('M59 22Q43 30 45 60',ink,1.6,.38)+dot(52,21,4,shade(c,18))
 art+=p('M15 63Q45 57 93 55L108 65Q115 69 107 75L71 84L15 71Z',grad(style===2?fog:shade(c,-22)))+line('M17 65L64 69L104 65',cream,1.4,.42)
 if(style===2)art+=r(62,34,32,25,5,ink)+dot(79,45,9,brass)+dot(79,45,6,cream)+line('M36 67Q46 106 75 92L87 82',ink,4)
 if(style===1)art+=r(64,36,19,10,2,cream)+line('M68 42H78',sea,2)
 return art
}
function bag(c,i){
 if(i===4)return line('M24 60Q19 4 70 26Q112 39 93 71',ink,7)+group(r(19,54,82,42,19,grad(c))+line('M29 70H92',ink,3)+r(69,70,5,9,2,brass),'rotate(12 60 74)')
 return line('M45 32V15Q59 7 76 16V35',ink,6)+mirror(r(20,54,18,42,8,grad(ink))+r(20,60,14,7,2,brass))+r(27,20,66,85,i===2?12:25,grad(c))+r(31,59,58,39,11,grad(shade(c,-22)))+r(34,62,52,5,2,ink)+r(69,65,4,8,2,brass)+mirror(r(38,28,5,66,2,ink,.88)+r(36,51,9,11,2,fog)+r(38,53,5,6,1,ink))+(i===1||i===5?r(22,17,76,13,6,grad(shade(c,-29))):'')+r(49,37,22,13,3,ink)+line('M54 46L56 42M59 46L61 42M64 46L66 42',cream,2)
}
function glove(c){
 const one=r(37,13,13,50,7,grad(c))+r(51,7,13,49,7,grad(c))+r(65,13,13,44,7,grad(c))+r(79,23,11,41,6,grad(c))+p('M36 61L26 47Q19 39 15 47Q11 55 28 75L42 97L83 97L90 63L90 49L36 49Z',grad(c))+r(39,87,46,19,5,grad(shade(c,-25)))+r(48,92,28,7,2,ink)+r(67,92,6,7,1,brass)+line('M43 55L43 66M56 52L56 64M70 52L70 64',ink,2,.28)
 return group(one,'rotate(-15 60 60)')
}
function boot(c){
 return p('M18 29L55 26L66 53L96 68Q113 73 107 86L12 87L10 67Z',grad(c))+p('M12 80L109 78L108 89L56 93L13 90Z',grad(cream))+line('M14 91L54 94L107 90',ink,4)+p('M18 29L53 27L54 36L16 39Z',ink)+line('M48 45L61 42M52 51L64 48M57 57L69 54M62 63L76 60',cream,3)+line('M24 69L44 62L60 76M19 48L32 51',ink,2,.55)+dot(32,54,4,brass)
}
function accessory(i){
 if(i===1)return group(r(35,32,49,76,8,grad(ink))+r(43,5,7,32,4,ink)+dot(46,8,4,rust)+r(42,41,35,20,3,'#83cbb3')+line('M47 54L50 49L54 56L67 47L73 50',ink,2)+[70,77,84,91].map(y=>r(44,y,30,3,1,fog)).join(''),'rotate(12 60 60)')
 if(i===2)return line('M20 74Q12 15 58 15Q106 15 100 74',ink,12)+line('M20 55Q17 16 58 16Q101 16 100 55',fog,4)+mirror(r(9,53,27,42,12,grad(fog))+r(24,49,18,50,8,grad(ink))+r(7,62,10,24,5,sea))
 if(i===3)return group(line('M44 21V56M71 15V54',fog,10)+r(34,12,19,29,6,ink)+r(61,14,19,22,6,rust)+r(24,42,74,63,15,grad('#a2643b'))+r(32,54,58,27,5,grad(brass))+r(54,63,15,22,3,ink)+r(57,66,9,10,2,fog),'rotate(-12 60 60)')
 if(i===4)return group(line('M19 54L35 25M106 54L88 26',ink,6)+r(7,39,106,38,16,grad(ink))+mirror(r(13,44,43,27,13,grad('#5594a3'))+line('M24 64L38 49M34 64L44 53',cream,2,.6)),'rotate(-9 60 60)')
 if(i===5)return group(r(21,27,78,66,8,grad('#a55535'))+r(24,31,72,57,8,grad('#c57a4c'))+r(65,49,35,21,5,grad('#884726'))+dot(75,59,5,brass)+line('M32 37H89M32 82H89',cream,1,.6),'rotate(9 60 60)')
 return line('M20 14Q23 42 60 63Q99 45 100 14',brass,3)+dot(60,63,5,brass)+r(55,63,10,44,2,grad(cream))+r(42,73,36,10,2,grad(cream))
}
// Street jacket and sling used by the character editor. Retain the legacy sheet.
function street(c,woman){
 const cloth=woman?'#444353':'#373c45',z='#d6d1bc'
 return p('M38 14 Q55 8 82 14 L80 35 H37Z',ink)+
 mirror(p('M41 19L18 29Q15 31 12 51L7 92L20 95L30 59L28 101Q42 105 59.9 104L61 44Z',grad(cloth))+
 p('M30 50L60 48V79L29 78ZM29 50L12 53L9 77L23 80L30 60Z',grad(c))+
 line('M28 34Q30 46 30 63M15 87L21 88M33 95L54 96','#171d29',1.5,.75)+
 p('M8 87L23 90L21 98L7 95Z',ink))+
 p('M43 19L60 30L77 19L60 52Z','#f4f2e7')+
 mirror(p('M39 12L60 51L40 34L34 20Z',grad(shade(cloth,10)))+line('M42 17L56 44',fog,1.3,.73))+
 line('M60 50V103',z,1.6)+line('M82 21L32 100',ink,10)+line('M85 22L36 100','#546170',2.2)+
 line('M78 68L84 71L86 67',ink,2.1)
}
const coats=['#737559','#477f9a','#b55539','#426066','#939055','#9086a3']
const shoes=['#945f46','#245764','#b97748','#b45542','#eee0bc','#4f596c']
const no=line('M32 89L89 32',fog,6)+line('M103 60A43 43 0 1 1 17 60A43 43 0 1 1 103 60',fog,5)
for(let i=0;i<6;i++) {
 list[i]=coat(coats[i])
 list[8+i]=cap([blue,brass,sea,rust,brass,cream][i],i+1)
 list[16+i]=accessory(i+1)
 list[24+i]=i===5?no:bag([rust,'#59707f',blue,brass,'#877d54'][i],i+1)
 list[32+i]=glove(['#365566','#55998b','#a16548','#cb6959','#eaddc6','#596479'][i])
 list[40+i]=boot(shoes[i])
 list[48+i]=coat(i?coats[i]:'#bf6449',true)
}
list[56]=no
const portrait=process.argv.includes('--retrato')
if(portrait){
 const tones=['#268eaa','#286981','#bc7454','#367674','#8d9151','#82769a']
 for(let k=0;k<6;k++){
  list[k]=street(tones[k],false)
  list[48+k]=street(k?tones[k]:'#367891',true)
 }
}
const v=list.map((d,i)=>group(d,'translate('+(i%8*128+4)+' '+(Math.floor(i/8)*128+4)+')')).join('')
const svg='<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024"><defs>'+[...fills.values()].join('')+'</defs>'+v+'</svg>'
fs.writeFileSync(path.join(out,portrait?'Estilos.svg':'Vestuario.svg'),svg)
fs.writeFileSync(path.join(out,portrait?'Estilos.png':'Vestuario.png'),new Resvg(svg).render().asPng())
