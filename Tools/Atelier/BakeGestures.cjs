#!/usr/bin/env node
// Grava os gestos aprovados da preview shadyport-placa-kit-01 para o jogo, sem abrir o Unreal:
//   node Tools/Atelier/BakeGestures.cjs [--check]
// Kit 2 "Ombro" -> Motion/KitOmbro.bin (5 s). Placa 4 "Palma" -> Motion/PlacaPalma.bin (2 s).
// PSTB v1 LE, o formato de BakeMedkit.cjs: magic, u32 versão/ossos/fotogramas/modos, f32 Hz/segundos, nomes
// (u16 + ASCII), depois os blocos parado, corrida e sprint. Fotograma: segundos, 3 valores, 3 x (XYZ cm + XYZW),
// XYZW por osso. Coluna, pescoço e cabeça são deltas à direita da locomoção; o resto são rotações locais absolutas.
//   Kit:   visível, compressa visível, livre | kit em hand_l, tampa no kit, compressa em hand_r
//   Placa: visível, peso da calha do colete, livre | placa em hand_r, placa em spine_05, livre
// A pose resolve-se com as articulações de SK_Ladrao, que a pele de rua copia no jogo (stage com jogo:true).
// Three -> Unreal: (X, Z, Y) em cm. As malhas importadas de GLB pelo Blender seguem a mesma troca.
'use strict';
const fs=require('node:fs'),path=require('node:path'),os=require('node:os'),http=require('node:http');
const {createHash}=require('node:crypto');
const assert=require('node:assert/strict');
const {chromium}=require(require.resolve('playwright',{paths:[
  __dirname,path.join(os.homedir(),'.cache/codex-runtimes/codex-primary-runtime/dependencies/node')]}));
const root=path.resolve(__dirname,'../..');
const study=path.join(root,'.runtime/previews/shadyport-placa-kit-01');
const motion=path.join(root,'Content/Shadyport/Motion');
const HZ=60,MODES=3;
const CLIPS=[{action:'kit',index:1,file:'KitOmbro.bin',seconds:5},{action:'placa',index:3,file:'PlacaPalma.bin',seconds:2}];

async function record(ref,names,action,index,seconds,hz,modes){
  const T=await import('three'),{stage}=await import('./cena.js'),{acoes}=await import('./acoes.js');
  const S=await stage(document.getElementById('c'),{jogo:true}),A=await acoes(S),rig=S.patient;
  if(!A.giro)throw Error('cotovelos-jogo.json em falta');
  const V=(...x)=>new T.Vector3(...x),Q=()=>new T.Quaternion();
  const basis=q=>new T.Quaternion(-q.x,-q.z,-q.y,q.w).normalize(),cm=p=>V(p.x,p.z,p.y).multiplyScalar(100);
  const bind=Object.fromEntries(Object.entries(ref).map(([n,b])=>[n,Q().fromArray(b.world).normalize()]));
  const world=n=>basis(rig.delta(n)).multiply(bind[n]).normalize();
  const local=n=>world(ref[n].parent).invert().multiply(world(n)).normalize();
  const additive=names.filter(n=>/^(spine_|neck_|head$)/.test(n));
  const count=seconds*hz+1,out=new Float32Array(modes*count*(25+4*names.length));
  let cursor=0,maxErrorCm=0,maxAngle=0;
  const put=(...v)=>{out.set(v,cursor);cursor+=v.length};
  for(let mode=0;mode<modes;mode++){
    const prev=new Map();
    const rotation=(key,q)=>{
      if(prev.has(key)&&prev.get(key).dot(q)<0)q.set(-q.x,-q.y,-q.z,-q.w);
      put(...q.toArray());prev.set(key,q);
      return Q().fromArray(out,cursor-4).normalize();
    };
    for(let i=0;i<count;i++){
      const t=i/hz;
      A.L.base(mode,t);
      const under=new Map(additive.map(n=>[n,local(n)]));
      A.show(action,index,t,mode);
      const props=[];
      const prop=(key,parent,obj)=>{
        const inverse=world(parent).invert();props.push([cursor,parent,obj]);
        put(...cm(obj.position.clone().sub(rig.pos(parent))).applyQuaternion(inverse).toArray());
        rotation(key,inverse.multiply(basis(obj.quaternion)).normalize());
      };
      if(action==='kit'){
        put(t,+A.kit.visible,+(A.kit.visible&&A.pad.visible),0);
        prop('kit','hand_l',A.kit);
        put(...cm(A.lid.position).toArray());rotation('lid',basis(A.lid.quaternion));
        prop('pad','hand_r',A.pad);
      }else{
        const x=Math.min(1,Math.max(0,(t-.97)/.09));
        put(t,+A.placa.visible,x*x*(3-2*x),0);
        prop('hand','hand_r',A.placa);
        prop('chest','spine_05',A.placa);
        put(0,0,0,0,0,0,1);
      }
      // Volta completa com os float32 gravados e os comprimentos do esqueleto do jogo.
      const fk={pelvis:{p:cm(rig.pos('pelvis')),q:world('pelvis')}};
      for(const n of names){
        let q=local(n);
        if(under.has(n))q=under.get(n).clone().invert().multiply(q).normalize();
        q=rotation(n,q);
        if(under.has(n))q=under.get(n).clone().multiply(q);
        const parent=fk[ref[n].parent],p=V().fromArray(ref[n].offset).applyQuaternion(parent.q).add(parent.p);
        q.premultiply(parent.q).normalize();fk[n]={p,q};
        maxErrorCm=Math.max(maxErrorCm,p.distanceTo(cm(rig.pos(n))));maxAngle=Math.max(maxAngle,q.angleTo(world(n)));
      }
      for(const [at,parent,obj] of props){
        const b=fk[parent],p=V().fromArray(out,at).applyQuaternion(b.q).add(b.p),q=Q().fromArray(out,at+3).normalize().premultiply(b.q);
        maxErrorCm=Math.max(maxErrorCm,p.distanceTo(cm(obj.position)));maxAngle=Math.max(maxAngle,q.angleTo(basis(obj.quaternion)));
      }
    }
  }
  if(cursor!==out.length||!out.every(Number.isFinite))throw Error('Gravação incompleta');
  const bytes=new Uint8Array(out.buffer);let text='';
  for(let i=0;i<bytes.length;i+=16384)text+=String.fromCharCode(...bytes.subarray(i,i+16384));
  return {payload:btoa(text),count,maxErrorCm,maxAngle};
}

async function main(){
  const ref=JSON.parse(fs.readFileSync(path.join(root,'Assets/Equipment/Posto/Movimento/reference.json'),'utf8'));
  const names=Object.keys(ref).filter(n=>/^(spine_|neck_|head$|clavicle_|upperarm_|lowerarm_|hand_|thumb_|index_|middle_|ring_|pinky_)/.test(n));
  assert.equal(names.length,62);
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
    await Promise.all(CLIPS.map(async clip=>{
      const page=await browser.newPage();page.setDefaultTimeout(0);
      page.on('pageerror',error=>console.error(error.message));
      await page.goto(`http://127.0.0.1:${server.address().port}/`);
      const {payload,...report}=await page.evaluate(`(${record.toString()})(...${JSON.stringify([ref,names,clip.action,clip.index,clip.seconds,HZ,MODES])})`);
      const header=Buffer.alloc(28);header.write('PSTB');
      [1,names.length,report.count,MODES].forEach((v,i)=>header.writeUInt32LE(v,4+4*i));
      header.writeFloatLE(HZ,20);header.writeFloatLE(clip.seconds,24);
      const table=names.map(n=>{const b=Buffer.alloc(2+n.length);b.writeUInt16LE(n.length);b.write(n,2,'ascii');return b});
      const bytes=Buffer.concat([header,...table,Buffer.from(payload,'base64')]),target=path.join(motion,clip.file);
      console.log(JSON.stringify({file:clip.file,...report,bytes:bytes.length,sha256:createHash('sha256').update(bytes).digest('hex')}));
      assert(report.maxErrorCm<.01&&report.maxAngle<.0001,clip.file+': a gravação não reproduz a preview');
      if(process.argv.includes('--check'))assert(fs.readFileSync(target).equals(bytes),clip.file+' está desatualizado');
      else fs.writeFileSync(process.env.GESTURES_OUTPUT?path.join(process.env.GESTURES_OUTPUT,clip.file):target,bytes);
    }));
  }finally{await browser.close();server.close();}
}
main().catch(error=>{console.error(error);process.exitCode=1;});
