const archiveCache=new Map()
function archiveURL(ver){
 if(archiveCache.has(ver))return archiveCache.get(ver)
 const enc=new TextEncoder()
 const files=Object.entries(zipInfo).map(([name,value])=>[name,enc.encode(value)])
 for(const [k,[b64]] of Object.entries(BANK[ver]))files.push(['WAV/'+k+'.wav',Uint8Array.from(atob(b64),x=>x.charCodeAt(0))])
 const table=Uint32Array.from({length:256},(_,i)=>{let c=i;for(let j=0;j<8;j++)c=c&1?0xedb88320^(c>>>1):c>>>1;return c})
 function crc(data){let c=-1;for(let i=0;i<data.length;i++)c=table[(c^data[i])&255]^(c>>>8);return (c^-1)>>>0}
 function block(size){
  const u=new Uint8Array(size),v=new DataView(u.buffer);let off=0
  return {u,short(x){v.setUint16(off,x,true);off+=2},int(x){v.setUint32(off,x,true);off+=4}}
 }
 const head=[],dir=[];let pos=0,bytes=0
 for(const [key,data] of files){
  const name=enc.encode(key),sum=crc(data),l=block(30),c=block(46)
  l.int(0x04034b50);c.int(0x02014b50);c.short(20)
  for(const z of [l,c]){z.short(20);z.short(0x0800);z.short(0);z.short(0);z.short(23948);z.int(sum);z.int(data.length);z.int(data.length);z.short(name.length);z.short(0)}
  c.short(0);c.short(0);c.short(0);c.int(0);c.int(pos)
  head.push(l.u,name,data);dir.push(c.u,name)
  pos+=l.u.length+name.length+data.length;bytes+=c.u.length+name.length
 }
 const e=block(22)
 e.int(0x06054b50);e.short(0);e.short(0);e.short(files.length);e.short(files.length);e.int(bytes);e.int(pos);e.short(0)
 const url=URL.createObjectURL(new Blob([...head,...dir,e.u],{type:'application/zip'}))
 archiveCache.set(ver,url);return url
}
for(const a of document.querySelectorAll('a[data-pack]'))a.href=archiveURL(a.dataset.pack)
