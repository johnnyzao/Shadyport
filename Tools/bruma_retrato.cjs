// Bruma wardrobe atlas and studio backdrop.
const fs=require('node:fs'),path=require('node:path');
const {Resvg}=require('../.artifacts/bruma-provador/node_modules/@resvg/resvg-js')
const out=path.join(__dirname,'../Assets/Interface/Bruma')
function save(n,s){
 fs.writeFileSync(path.join(out,n+'.svg'),s);
 fs.writeFileSync(path.join(out,n+'.png'),new Resvg(s).render().asPng())
}
// Two rows match the map's Cobalto and Sal variants.
const dir=path.join(out,'../HUD/BrumaIcons')
const names=['rosto','cabelo','vestuario','acessorios','conjuntos','leonor','duarte','desfazer']
const cells=['Cobalto','Sal'].flatMap((variant,row)=>names.map((name,i)=>{
 const svg=fs.readFileSync(path.join(dir,variant,name+'.svg'),'utf8')
 return svg.replace('width="96" height="96"', 'x="'+i*128+'" y="'+row*128+'" width="128" height="128"')
}))
save('CategoriasBruma','<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="256">'+cells.join('')+'</svg>')
save('Estudio','<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="512"><defs><radialGradient id="l" cx="68%" cy="47%" r="74%"><stop stop-color="#739eb8"/><stop offset=".37" stop-color="#335675"/><stop offset=".73" stop-color="#142b46"/><stop offset="1" stop-color="#0c1726"/></radialGradient><linearGradient id="g" x2="0" y2="1"><stop stop-color="#060d18" stop-opacity=".46"/><stop offset=".19" stop-color="#0c1726" stop-opacity="0"/><stop offset=".77" stop-color="#0c1726" stop-opacity="0"/><stop offset="1" stop-color="#060d18" stop-opacity=".39"/></linearGradient></defs><rect width="100%" height="100%" fill="url(#l)"/><rect width="100%" height="100%" fill="url(#g)"/></svg>')
