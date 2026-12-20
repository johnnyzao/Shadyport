#!/usr/bin/env node
// Grava «Por cima do ombro» da preview shadyport-dinheiro-01 para o jogo, sem abrir o Unreal:
//   node Tools/Atelier/BakeDinheiro.cjs [--check]      destino: Motion/DinheiroOmbro.bin
// Seis variantes, por esta ordem: perto e longe na mesa, a 0, 9 e 18 cm do tampo. O jogo mistura perto e longe.
// CASH v1 LE: magic, u32 versão/ossos/fotogramas/variantes, f32 Hz/duração/pega/largada/guardado, nomes
// (u16 + ASCII) e, por variante e fotograma, o maço seguido dos ossos: int16 XYZ em 0,1 mm e XYZW em SNORM16.
// Posições no espaço do componente, com rotações relativas à pose de ligação. Three -> Unreal: (X, Z, Y).
'use strict';
const fs=require('node:fs'),path=require('node:path'),os=require('node:os'),http=require('node:http');
const assert=require('node:assert/strict');
const {chromium}=require(require.resolve('playwright',{paths:[
  __dirname,path.join(os.homedir(),'.cache/codex-runtimes/codex-primary-runtime/dependencies/node')]}));
const root=path.resolve(__dirname,'../..');
const study=path.join(root,'.runtime/previews/shadyport-dinheiro-01');
const target=path.join(root,'Content/Shadyport/Motion/DinheiroOmbro.bin');
const HZ=60,ACTION=3;
// A distância acompanha Reach em ShadyportCashCadence.cpp: o jogador afasta-se das pilhas altas para esticar o braço.
const VARIANTS=[0,.09,.18].flatMap((y,h)=>[{id:'p'+h,z:[.12,.20,.30][h],y},{id:'l'+h,z:[.21,.24,.34][h],y}]);

async function record(names,variants,index,hz){
  const {stage}=await import('./cena.js'),{acoes,LISTA}=await import('./acoes.js');
  const S=await stage(document.getElementById('c'),{jogo:true}),A=await acoes(S),rig=S.patient;
  const solved=await (await fetch('desvios-mesa.json')).json(),clip=LISTA[index],count=Math.round(clip.dur*hz)+1;
  const out=new Int16Array(variants.length*count*(names.length+1)*7);
  let cursor=0,maxErrorCm=0,stowed=0;
  const put=(p,q)=>{
    const n=Math.hypot(q.x,q.y,q.z,q.w),raw=[p.x*1e4,p.z*1e4,p.y*1e4,-q.x/n*32767,-q.z/n*32767,-q.y/n*32767,q.w/n*32767];
    if(raw.some(v=>!Number.isFinite(v)||Math.abs(v)>32767.5))throw Error('Valor fora do formato');
    out.set(raw.map(Math.round),cursor);
    for(let i=0;i<3;i++)maxErrorCm=Math.max(maxErrorCm,Math.abs(out[cursor+i]-raw[i])/100);
    cursor+=7;
  };
  for(const v of variants){
    A.alvo={z:v.z,y:v.y,mesa:true};
    A.desvio[index]=solved[v.id].desvio;A.giro={['pegar'+index+'0']:solved[v.id].giro};A.limpa();
    for(let i=0;i<count;i++){
      A.show('pegar',index,Math.min(clip.dur,i/hz));
      if(A.maco.visible)stowed=Math.max(stowed,i/hz);
      put(A.maco.position,A.maco.quaternion);
      for(const n of names)put(rig.pos(n),rig.delta(n));
    }
  }
  const bytes=new Uint8Array(out.buffer);let text='';
  for(let i=0;i<bytes.length;i+=16384)text+=String.fromCharCode(...bytes.subarray(i,i+16384));
  return {payload:btoa(text),count,seconds:clip.dur,take:clip.toma,drop:clip.guarda,stowed,maxErrorCm};
}

async function main(){
  const names=JSON.parse(fs.readFileSync(path.join(__dirname,'BakeDinheiro.ossos.json'),'utf8'));
  const types={'.js':'text/javascript','.json':'application/json','.glb':'model/gltf-binary'};
  const server=http.createServer((request,response)=>{
    const name=decodeURIComponent(request.url.split('?')[0]).slice(1);
    if(!name){response.setHeader('content-type','text/html');
      return response.end('<canvas id="c"></canvas><script type="importmap">{"imports":{"three":"./three.module.min.js"}}</script>');}
    const file=path.join(study,name);
    if(!file.startsWith(study)||!fs.existsSync(file)){response.statusCode=404;return response.end();}
    response.setHeader('content-type',types[path.extname(file)]||'application/octet-stream');
    fs.createReadStream(file).pipe(response);
  }).listen(0,'127.0.0.1');
  await new Promise(done=>server.on('listening',done));
  const browser=await chromium.launch({channel:'chrome',headless:true});
  try{
    const page=await browser.newPage();page.setDefaultTimeout(0);
    page.on('pageerror',error=>console.error(error.message));
    await page.goto(`http://127.0.0.1:${server.address().port}/`);
    const {payload,...report}=await page.evaluate(`(${record.toString()})(...${JSON.stringify([names,VARIANTS,ACTION,HZ])})`);
    const header=Buffer.alloc(40);header.write('CASH');
    [1,names.length,report.count,VARIANTS.length].forEach((v,i)=>header.writeUInt32LE(v,4+4*i));
    [HZ,report.seconds,report.take,report.drop,report.stowed].forEach((v,i)=>header.writeFloatLE(v,20+4*i));
    const table=names.map(n=>{const b=Buffer.alloc(2+n.length);b.writeUInt16LE(n.length);b.write(n,2,'ascii');return b});
    const bytes=Buffer.concat([header,...table,Buffer.from(payload,'base64')]);
    assert(report.maxErrorCm<.0051);
    console.log(JSON.stringify({...report,bytes:bytes.length}));
    if(process.argv.includes('--check'))assert(fs.readFileSync(target).equals(bytes),'DinheiroOmbro.bin está desatualizado');
    else fs.writeFileSync(target,bytes);
  }finally{await browser.close();server.close();}
}
main().catch(error=>{console.error(error);process.exitCode=1;});
