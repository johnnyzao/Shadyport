const fs=require('node:fs'),path=require('node:path')
const root=path.join(__dirname,'../..'),source=__dirname,out=path.resolve(process.argv[2]||path.join(root,'../.runtime/previews/fuga-personagem-bruma'))
const deps=path.join(root,'.artifacts/bruma-provador/node_modules')
fs.mkdirSync(out,{recursive:true})

// Group the bytes of each 32-bit component for lossless offline transport.
function pack(buf){
 if(buf.length%4)throw Error('GLB padding')
 const shuffled=Buffer.alloc(buf.length)
 let t=0
 for(let b=0;b<4;b++)for(let i=b;i<buf.length;i+=4)shuffled[t++]=buf[i]
 return require('node:zlib').gzipSync(shuffled,{level:9}).toString('base64')
}
const files=['Duarte','Leonor'].map(n=>pack(fs.readFileSync(path.join(root,'Assets/Personagens/Modelos/'+n+'.glb'))))
fs.writeFileSync(path.join(out,'pessoas.js'),'window.shadyportMeshes='+JSON.stringify(files))
for(const f of ['bricolage-grotesque.woff2','bricolage-grotesque-LICENSE.txt'])fs.copyFileSync(path.join(root,'Docs/Identidade/Bruma/Personagem',f),path.join(out,f))
for(const item of ['Estilos','Estudio','Rostos','Categorias'])fs.copyFileSync(path.join(root,'Assets/Interface/Bruma/'+item+'.png'),path.join(out,(item==='Estilos'?'Vestuario':item)+'.png'))
fs.copyFileSync(path.join(deps,'three/LICENSE'),path.join(out,'three-LICENSE.txt'))
const mask=fs.readFileSync(path.join(root,'Assets/Interface/Bruma/Categorias.png')).toString('base64')
fs.writeFileSync(path.join(out,'index.html'),fs.readFileSync(path.join(source,'index.html'),'utf8').replace('url(Categorias.png)','url(data:image/png;base64,'+mask+')'))
require(path.join(deps,'esbuild')).buildSync({nodePaths:[deps],entryPoints:[path.join(source,'retrato.mjs')],bundle:true,minify:true,outfile:path.join(out,'provador.js')})
console.log(out)
