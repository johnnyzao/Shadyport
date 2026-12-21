#!/usr/bin/env node
// Records «Por cima do ombro» of the shadyport-dinheiro-01 preview for the game, without opening Unreal:
//   node Tools/Atelier/BakeCash.cjs [--check]      destino: Motion/ShoulderCash.bin
// Six variants, in this order: near and far on the table, at 0, 9 and 18 cm from the top. The game blends near and far.
// CASH v1 LE: magic, u32 version/bones/frames/variants, f32 Hz/duration/grab/release/stow, names
// (u16 + ASCII) and, per variant and frame, the bundle followed by the bones: int16 XYZ in 0.1 mm and XYZW in SNORM16.
// Positions in component space, with rotations relative to the bind pose. Three -> Unreal: (X, Z, Y).
'use strict';
const fs=require('node:fs'),path=require('node:path'),os=require('node:os'),http=require('node:http');
const assert=require('node:assert/strict');
const {chromium}=require(require.resolve('playwright',{paths:[
  __dirname,path.join(os.homedir(),'.cache/codex-runtimes/codex-primary-runtime/dependencies/node')]}));
const root=path.resolve(__dirname,'../..');
const study=path.join(root,'.runtime/previews/shadyport-dinheiro-01');
const target=path.join(root,'Assets/Characters/Motion/ShoulderCash.bin');
const HZ=60,ACTION=3;
// The distance follows Reach in ShadyportCashCadence.cpp: the player moves away from the tall stacks to stretch the arm.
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
  const names=JSON.parse(fs.readFileSync(path.join(__dirname,'BakeCash.bones.json'),'utf8'));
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
    if(process.argv.includes('--check'))assert(fs.readFileSync(target).equals(bytes),'ShoulderCash.bin is out of date');
    else fs.writeFileSync(target,bytes);
  }finally{await browser.close();server.close();}
}
main().catch(error=>{console.error(error);process.exitCode=1;});
