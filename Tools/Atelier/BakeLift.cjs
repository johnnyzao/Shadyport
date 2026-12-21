#!/usr/bin/env node
/**
 * node Tools/Atelier/BakeLift.cjs [preview_directory] [seconds]
 * Records the "Levantar sozinho" (erguer) clip of the approved Caído study, Cotovelos proposal,
 * into Content/Shadyport/Motion/Erguer.bin for the run-over stand-up (ShadyportRiseClip).
 * Same path as BakeGesture11.cjs: Chrome + playwright evaluate the study's own code, and a UE 5.9
 * commandlet (Gesture11Ref.py) reads SK_Ladrao's reference pose. Nothing in the preview is written.
 *
 * ERGB little-endian v2: magic, u32 version/bones/frames, f32 Hz, f32 seconds, then bone names
 * (u16 byte length + ASCII). Each frame: f32 seconds, component pelvis XYZ cm, the UE local
 * rotation XYZW of every named bone, then the study's height above the floor (cm) of the contact
 * joints hand_l, hand_r, calf_l, calf_r, ball_l, ball_r: the game plants them on bodies of other
 * proportions. Frame 0 is the lying pose the stand-up starts from.
 * The study clip lasts 3.5 s (SOLO_RISE); it is played uniformly to fill [seconds] (default 1.6).
 */
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const {spawnSync} = require('node:child_process');
const {createHash} = require('node:crypto');
const root = path.resolve(__dirname, '../..');
const source = path.resolve(process.argv[2] || path.join(root, 'output/knock-anim-1217/preview'));
const seconds = Number(process.argv[3] || 1.6);
const target = path.join(root, 'Content/Shadyport/Motion/Erguer.bin');
const editor = process.env.SHADYPORT_UE_EDITOR ||
  'E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe';
const playwright = require(require.resolve('playwright', {paths:[
  __dirname, path.join(os.homedir(), '.cache/codex-runtimes/codex-primary-runtime/dependencies/node')
]}));
const HZ = 30;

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
function sampleRise(ref, seconds, HZ) {
  const check=(ok,msg)=>{if(!ok)throw Error(msg)};
  const V=(...x)=>new T.Vector3(...x), Q=()=>new T.Quaternion();
  const xyz=p=>V(p.x,p.z,p.y).multiplyScalar(100);
  const toUE=q=>Q().set(-q.x,-q.z,-q.y,q.w).normalize();
  const prop=PROPOSTAS.find(p=>p.id==='cotovelos');
  check(prop,'Missing Cotovelos proposal');
  const rig=S.patient;
  const study=duration(prop,'erguer');
  const names=Object.keys(ref).filter(n=>n!=='root' && rig.b[n]);
  check(names.includes('pelvis') && names.length>=60,'Unexpected skeleton: '+names.length);
  const parentOf=n=>ref[n].parent;
  const refWorld=n=>Q().fromArray(ref[n].world).normalize();
  let bindError=0;
  const pelvisBind=rig.b.pelvis.p.clone();
  for(const n of names)bindError=Math.max(bindError,xyz(rig.b[n].p).distanceTo(V(...ref[n].position)));
  const count=Math.ceil(seconds*HZ-1e-8)+1;
  const CONTACTS=['hand_l','hand_r','calf_l','calf_r','ball_l','ball_r'];
  const size=24+names.reduce((a,n)=>a+2+n.length,0)+count*(16+16*names.length+4*CONTACTS.length);
  const buffer=new ArrayBuffer(size), data=new DataView(buffer);
  let cursor=0;
  const ascii=s=>{for(const c of s){check(c.charCodeAt(0)<128,'Non-ASCII name');data.setUint8(cursor++,c.charCodeAt(0))}};
  const u32=x=>{data.setUint32(cursor,x,true);cursor+=4};
  const f32=x=>{check(Number.isFinite(x),'Nonfinite');data.setFloat32(cursor,x,true);cursor+=4};
  ascii('ERGB');u32(2);u32(names.length);u32(count);f32(HZ);f32(seconds);
  for(const n of names){data.setUint16(cursor,n.length,true);cursor+=2;ascii(n)}
  const prev=new Map();
  let lowest=1e9;
  for(let i=0;i<count;i++){
    const t=i===count-1?seconds:i/HZ;
    poseBoth(S.patient,evaluate(prop,'erguer',t/seconds*study,sample).P,S.helper,null,true);
    rig.group.updateMatrixWorld(true);
    const world=new Map([['root',refWorld('root')]]);
    for(const n of names)world.set(n,toUE(rig.delta(n)).multiply(refWorld(n)).normalize());
    const pelvis=V(...ref.pelvis.position).add(xyz(rig.pos('pelvis').sub(pelvisBind)));
    f32(t);f32(pelvis.x);f32(pelvis.y);f32(pelvis.z);
    for(const n of names){
      const q=world.get(parentOf(n)).clone().invert().multiply(world.get(n)).normalize();
      if(prev.has(n)&&prev.get(n).dot(q)<0)q.set(-q.x,-q.y,-q.z,-q.w);
      f32(q.x);f32(q.y);f32(q.z);f32(q.w);prev.set(n,q);
    }
    for(const n of CONTACTS)f32(rig.pos(n).y*100);
    for(const n of ['head','hand_l','hand_r','foot_l','foot_r'])lowest=Math.min(lowest,rig.pos(n).y*100);
  }
  check(cursor===size,'Length mismatch');
  let binary='';
  for(let i=0;i<size;i+=16384)binary+=String.fromCharCode(...new Uint8Array(buffer,i,Math.min(16384,size-i)));
  return {report:{bones:names.length,frames:count,study,seconds,bindErrorCm:bindError,lowestCm:lowest},payload:btoa(binary)};
}

async function main(){
  const output=path.join(root,'output');
  fs.mkdirSync(output,{recursive:true});
  const dir=fs.mkdtempSync(path.join(output,'erguer-bake-'));
  let browser;
  try{
    const ref=getReference(dir);
    const code=fs.readFileSync(path.join(source,'galeria.js'),'utf8')
      .replaceAll('requestAnimationFrame(draw)','void 0')
      .replace("import * as T from 'three'","import * as T from 'three'\nwindow.__T=T")
      +'\nwindow.erguerBake = '+sampleRise.toString()+';\n';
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
    await page.goto('http://caido.test/index.html#cotovelos/erguer');
    await page.waitForFunction(()=>typeof window.erguerBake==='function'&&window.__ready,null,{timeout:120000});
    const {report,payload}=await page.evaluate(([r,s,h])=>window.erguerBake(r,s,h),[ref,seconds,HZ]);
    const bytes=Buffer.from(payload,'base64');
    fs.mkdirSync(path.dirname(target),{recursive:true});
    fs.writeFileSync(target,bytes);
    console.log(JSON.stringify({...report,bytes:bytes.length,sha256:createHash('sha256').update(bytes).digest('hex')}));
  }finally{
    try{if(browser)await browser.close()}finally{fs.rmSync(dir,{recursive:true,force:true})}
  }
}
main().catch(e=>{console.error(e);process.exitCode=1});
