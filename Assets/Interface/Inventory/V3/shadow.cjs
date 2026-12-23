const sharp=require('sharp'),assert=require('assert')
const samples=[]
async function shadow(data,info,n,light=false){
 const {width:w,height:h}=info,D=Math.max(w,h),p=Math.ceil(D*.16),W=w+2*p,H=h+2*p
 const alpha=await sharp(data).ensureAlpha().extractChannel(3).raw().toBuffer()
 const dist=new Float32Array(W*H).fill(1e5)
 for(let y=0;y<h;y++)for(let x=0;x<w;x++)if(alpha[y*w+x]>=96)dist[(y+p)*W+x+p]=0
 for(const sign of [1,-1]){
  const v=sign*W
  for(let y=1;y<H-1;y++)for(let x=1;x<W-1;x++){
   const j=y*W+x,i=sign===1?j:W*H-1-j
   dist[i]=Math.min(dist[i],dist[i-v]+1,dist[i-sign]+1,dist[i-v-sign]+1.414,dist[i-v+sign]+1.414)
  }
 }
 const rgba=Buffer.alloc(W*H*4)
 // Long silhouettes need a narrower shadow so it does not fill the negative space.
 const recipe=light ? {strength:.32,contact:.52,cast:.36} : {strength:1,contact:.92,cast:.90}
 const span=D*recipe.strength
 const offset=Math.round(.038*span)*W+Math.round(.005*span)
 for(let i=0;i<dist.length;i++){
  const d=dist[i],q=dist[i-offset]??1e5
  const rim=Math.max(0,Math.min(1,span*.021+.5-d))
  const contact=recipe.contact*Math.exp(-1*Math.max(0,d-span*.016)**2/(2*(span*.016)**2))
  const cast=recipe.cast*Math.exp(-1*Math.max(0,q-span*.012)**2/(2*(span*.032)**2))
  const a=Math.round(255*(1-(1-rim)*(1-contact)*(1-cast)))
  if(a>2)rgba[i*4+3]=a
 }
 const result=await sharp(rgba,{raw:{width:W,height:H,channels:4}}).composite([{input:data,left:p,top:p}]).png().toBuffer()
 for(const size of [32,64]){
  const tile=await sharp(result).resize(size,size,{fit:'contain',background:'#00000000'}).png().toBuffer()
  const a=await sharp(tile).extractChannel(3).raw().toBuffer()
  assert(a.some(v=>v>200),n)
  samples.push({input:tile,left:(samples.length>>1)%9*126+(size===32?6:48),top:Math.floor(samples.length/18)*82+(82-size)/2})
 }
 return {input:result,p,recipe}
}
module.exports={shadow,samples}


