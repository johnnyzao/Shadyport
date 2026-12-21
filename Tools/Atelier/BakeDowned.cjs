#!/usr/bin/env node
/**
 * node Tools/Atelier/BakeDowned.cjs [preview_directory]
 * Records every action of the approved Caído study (Cotovelos proposal) into
 * Content/Shadyport/Motion/Caido/<clip>.bin for ShadyportDownClip: the fall, lying still, the four
 * crawls, the syringe, standing up alone, and the revive and helped stand-up for both bodies.
 * Same path as BakeLift.cjs: Chrome + playwright evaluate the study's own code, and a UE 5.9
 * commandlet (Gesture11Ref.py) reads SK_Ladrao's reference pose. Nothing in the preview is written.
 *
 * Each file is ERGB v2 (see BakeLift.cjs) at 60 Hz, played at the study's own speed. The two-body
 * actions are evaluated in frame order from 0, as the study's hand grip needs (LEIA-ME.md). The helper
 * is recorded in its own frame; the study places it at REVIVE.rt from the patient, checked here.
 */
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const {spawnSync} = require('node:child_process');
const {createHash} = require('node:crypto');
const root = path.resolve(__dirname, '../..');
const source = path.resolve(process.argv[2] || path.join(root, 'output/knock-anim-1217/preview'));
const target = path.join(root, 'Content/Shadyport/Motion/Caido');
const editor = process.env.SHADYPORT_UE_EDITOR ||
  'E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe';
const playwright = require(require.resolve('playwright', {paths:[
  __dirname, path.join(os.homedir(), '.cache/codex-runtimes/codex-primary-runtime/dependencies/node')
]}));
const HZ = 60;
// Clip file stem, study action, recorded bodies (P patient, R helper).
const CLIPS = [
  ['queda','queda','P'], ['caido','caido','P'], ['frente','frente','P'], ['tras','tras','P'],
  ['esquerda','esquerda','P'], ['direita','direita','P'], ['seringa','seringa','P'], ['erguer','erguer','P'],
  ['reviver','reviver','PR'], ['levantar','levantar','PR'],
];

function getReference(dir) {
  const file = path.join(dir,'reference.json');
  const result = spawnSync(editor, [path.join(root,'Shadyport.uproject'), '-run=pythonscript',
    '-script='+path.join(__dirname,'Gesture11Ref.py'), '-NullRHI', '-NoSound', '-unattended',
    '-nop4', '-NoLiveCoding', '-multiprocess', '-NoSaveConfig', '-abslog='+path.join(dir,'ref.log')],
    {cwd:dir, windowsHide:true, stdio:'ignore', env:{...process.env,SHADYPORT_GESTURE11_REF:file}});
  if (result.error) throw result.error;
  if (result.status !== 0 || !fs.existsSync(file)) throw Error('UE reference read failed: '+result.status);
  return JSON.parse(fs.readFileSync(file, 'utf8'));
}

// Runs in galeria.js's module scope: S (stage), PROPOSTAS, evaluate, sample, poseBoth, duration.
function sampleAction(ref, act, roles, HZ) {
  const check=(ok,msg)=>{if(!ok)throw Error(msg)};
  const V=(...x)=>new T.Vector3(...x), Q=()=>new T.Quaternion();
  const xyz=p=>V(p.x,p.z,p.y).multiplyScalar(100);
  const toUE=q=>Q().set(-q.x,-q.z,-q.y,q.w).normalize();
  const prop=PROPOSTAS.find(p=>p.id==='cotovelos');
  check(prop,'Missing Cotovelos proposal');
  const seconds=duration(prop,act);
  const rigs={P:S.patient,R:S.helper};
  const names=Object.keys(ref).filter(n=>n!=='root' && S.patient.b[n]);
  check(names.includes('pelvis') && names.length>=60,'Unexpected skeleton: '+names.length);
  const refWorld=n=>Q().fromArray(ref[n].world).normalize();
  const count=Math.ceil(seconds*HZ-1e-8)+1;
  const CONTACTS=['hand_l','hand_r','calf_l','calf_r','ball_l','ball_r'];
  const size=24+names.reduce((a,n)=>a+2+n.length,0)+count*(16+16*names.length+4*CONTACTS.length);
  const out={}, prev={}, report={act,seconds,frames:count,bones:names.length,place:null};
  for(const k of roles){
    const buffer=new ArrayBuffer(size);
    out[k]={buffer,data:new DataView(buffer),cursor:0};prev[k]=new Map();
  }
  const ascii=(o,s)=>{for(const c of s){check(c.charCodeAt(0)<128,'Non-ASCII name');o.data.setUint8(o.cursor++,c.charCodeAt(0))}};
  const u32=(o,x)=>{o.data.setUint32(o.cursor,x,true);o.cursor+=4};
  const f32=(o,x)=>{check(Number.isFinite(x),'Nonfinite');o.data.setFloat32(o.cursor,x,true);o.cursor+=4};
  for(const k of roles){
    const o=out[k];ascii(o,'ERGB');u32(o,2);u32(o,names.length);u32(o,count);f32(o,HZ);f32(o,seconds);
    for(const n of names){o.data.setUint16(o.cursor,n.length,true);o.cursor+=2;ascii(o,n)}
  }
  for(let i=0;i<count;i++){
    const t=i===count-1?seconds:i/HZ;
    const r=evaluate(prop,act,t,sample);
    poseBoth(S.patient,r.P,S.helper,r.R||null,true,r.R?{id:'bake|'+act,t}:null);
    for(const k of roles){
      const rig=rigs[k],o=out[k];
      rig.group.updateMatrixWorld(true);
      if(k==='R'){
        const p=[rig.group.position.x,rig.group.position.z,rig.group.rotation.y*180/Math.PI].map(x=>+x.toFixed(4));
        if(!report.place)report.place=p;
        check(p.every((x,j)=>Math.abs(x-report.place[j])<1e-3),'Helper placement moves at '+t);
      }
      const pelvisBind=rig.b.pelvis.p.clone();
      const world=new Map([['root',refWorld('root')]]);
      for(const n of names)world.set(n,toUE(rig.delta(n)).multiply(refWorld(n)).normalize());
      const pelvis=V(...ref.pelvis.position).add(xyz(rig.pos('pelvis').sub(pelvisBind)));
      f32(o,t);f32(o,pelvis.x);f32(o,pelvis.y);f32(o,pelvis.z);
      for(const n of names){
        const q=world.get(ref[n].parent).clone().invert().multiply(world.get(n)).normalize();
        if(prev[k].has(n)&&prev[k].get(n).dot(q)<0)q.set(-q.x,-q.y,-q.z,-q.w);
        f32(o,q.x);f32(o,q.y);f32(o,q.z);f32(o,q.w);prev[k].set(n,q);
      }
      for(const n of CONTACTS)f32(o,rig.pos(n).y*100);
    }
  }
  const payload={};
  for(const k of roles){
    const o=out[k];check(o.cursor===size,'Length mismatch');
    let binary='';
    for(let i=0;i<size;i+=16384)binary+=String.fromCharCode(...new Uint8Array(o.buffer,i,Math.min(16384,size-i)));
    payload[k]=btoa(binary);
  }
  return {report,payload};
}

async function main(){
  const output=path.join(root,'output');
  fs.mkdirSync(output,{recursive:true});
  const dir=fs.mkdtempSync(path.join(output,'caido-bake-'));
  let browser;
  try{
    const ref=getReference(dir);
    const code=fs.readFileSync(path.join(source,'galeria.js'),'utf8')
      .replaceAll('requestAnimationFrame(draw)','void 0')
      .replace("import * as T from 'three'","import * as T from 'three'\nwindow.__T=T")
      +'\nwindow.caidoBake = '+sampleAction.toString()+';\n';
    browser=await playwright.chromium.launch({channel:'chrome',headless:true});
    const page=await browser.newPage();
    page.on('pageerror',err=>console.error(err.message));
    await page.route('**/*',route=>{
      const url=new URL(route.request().url());
      if(url.origin!=='http://caido.test')return route.abort();
      const file=path.resolve(source,'.'+decodeURIComponent(url.pathname));
      if(!file.startsWith(source+path.sep))return route.abort();
      if(url.pathname==='/galeria.js')return route.fulfill({contentType:'text/javascript',body:code});
      return route.fulfill({path:file});
    });
    await page.goto('http://caido.test/index.html#cotovelos/caido');
    await page.waitForFunction(()=>typeof window.caidoBake==='function'&&window.__ready,null,{timeout:120000});
    fs.mkdirSync(target,{recursive:true});
    for(const [stem,act,roles] of CLIPS){
      const {report,payload}=await page.evaluate(([r,a,k,h])=>window.caidoBake(r,a,k,h),[ref,act,roles.split(''),HZ]);
      for(const k of roles){
        const bytes=Buffer.from(payload[k],'base64');
        const name=stem+(roles.length>1?(k==='P'?'_caido':'_ajuda'):'')+'.bin';
        fs.writeFileSync(path.join(target,name),bytes);
        console.log(JSON.stringify({file:name,...report,bytes:bytes.length,sha256:createHash('sha256').update(bytes).digest('hex').slice(0,16)}));
      }
    }
  }finally{
    try{if(browser)await browser.close()}finally{fs.rmSync(dir,{recursive:true,force:true})}
  }
}
main().catch(e=>{console.error(e);process.exitCode=1});
