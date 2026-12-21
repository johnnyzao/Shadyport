#!/usr/bin/env node
/**
 * node Tools/Atelier/BakeGesture11.cjs [preview_directory]
 * Requires Chrome, playwright and Unreal 5.9 (set SHADYPORT_UE_EDITOR to override).
 * No installation or writes inside the source preview. The UE commandlet reads
 * the player's actual mesh reference pose without touching the shared skeleton.
 *
 * G11B little-endian v1: magic, u32 version/bones/clips, f32 Hz, then bone
 * names (u16 byte length + ASCII). Each clip: u32 id, f32 seconds, u32 count,
 * then frames: f32 seconds, component pelvis XYZ cm including the visual arc,
 * f32 ballistic Z cm to subtract if gameplay supplies it, local XYZW per bone.
 * Interpolate using frame timestamps: the final interval may be shorter.
 * Start in bind pose. Keep root fixed, set pelvis to the decoded position
 * and add its displacement from bind to the other direct root children.
 * The source gallery must be the approved Gesto 11 delivery including its GLB.
 */
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const {spawnSync} = require('node:child_process');
const {createHash} = require('node:crypto');
const root = path.resolve(__dirname, '../..');
const source = path.resolve(process.argv[2] || path.join(root, 'output/gesto-11'));
const target = path.join(root, 'Content/Shadyport/Motion/Gesto11.bin');
const editor = process.env.SHADYPORT_UE_EDITOR ||
  'E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe';
const playwright = require(require.resolve('playwright', {paths:[
  __dirname, path.join(os.homedir(), '.cache/codex-runtimes/codex-primary-runtime/dependencies/node')
]}));
const read = file => fs.readFileSync(path.join(source, file), 'utf8');

function getReference(dir) {
  const file = path.join(dir,'reference.json');
  const result = spawnSync(editor, [path.join(root,'Shadyport.uproject'), '-run=pythonscript',
    '-script='+path.join(__dirname,'Gesture11Ref.py'), '-NullRHI', '-NoSound', '-unattended',
    '-nop4', '-NoLiveCoding', '-multiprocess', '-NoSaveConfig', '-abslog='+path.join(dir,'ref.log')],
    {cwd:dir, windowsHide:true, stdio:'ignore', env:{...process.env,SHADYPORT_GESTURE11_REF:file}});
  if (result.error) throw result.error;
  if (result.status !== 0 || !fs.existsSync(file)) {
    const log = path.join(dir,'ref.log');
    throw Error('UE reference read failed: '+(fs.existsSync(log)
      ? fs.readFileSync(log,'utf8').split('\n').filter(x=>x.includes('Error:')).slice(-10).join('\n')
      : result.status));
  }
  return JSON.parse(fs.readFileSync(file, 'utf8'));
}

// Executed in the gallery module's scope. Only the frame clock and GPU draw
// are suppressed. All motion, including IK and contact correction, is evaluated
// by the approved code and the unmodified model at the requested time.
function samplePreview(ref) {
  const check=(ok,msg)=>{if(!ok)throw Error(msg)};
  const entries=Object.entries(ref);
  check(moves.length===28 && moves[23]==="Nadar" && ref.pelvis.parent==='root','Unexpected move or bone layout');
  const xyz=p=>V(p.x,p.z,p.y).multiplyScalar(100);
  const fromArray=a=>Q().fromArray(a).normalize();
  const toUE=q=>Q().set(-q.x,-q.z,-q.y,q.w).normalize();
  const names=Object.keys(clips.eco[0]).filter(n=>n!=='hip');
  check(names.length===25 && names.every(n=>bones[n]&&ref[n]),'Unexpected animation channel list');
  const hierarchy=[];
  const byName=new Map();
  let bindError=0;
  for(const [name,r] of entries){
    const object=model.getObjectByName(name);
    check(object,'Missing GLB node '+name);
    const parent=byName.get(r.parent);
    if(name!=='root')check(parent && object.parent===parent.object,'Parent mismatch '+name);
    const info={name,object,parent,local:fromArray(r.local),world:fromArray(r.world),
      offset:V(...r.offset),scale:V(...r.scale),invBind:quat(object).normalize().invert(),
      position:V(),rotation:Q(),computed:Q(),absoluteScale:V(...r.scale)};
    if(parent)info.absoluteScale.multiply(parent.absoluteScale);
    bindError=Math.max(bindError,xyz(pos(object)).distanceTo(V(...r.position)));
    hierarchy.push(info);byName.set(name,info);
  }
  check(bindError<.01,'Bind mismatch, cm: '+bindError);
  const plan=moves.map((_,id)=>{
    walk.value=id;
    const seconds=duration();
    return {id,seconds,count:Math.ceil(seconds*60-1e-8)+1};
  }).filter(({id})=>![11,12,13,23].includes(id)); // Preserve source IDs of the remaining actions.
  const frameCount=plan.reduce((sum,c)=>sum+c.count,0);
  const size=20+names.reduce((a,n)=>a+2+n.length,0)+12*plan.length+frameCount*(20+16*names.length);
  const buffer=new ArrayBuffer(size), data=new DataView(buffer);
  let cursor=0;
  const ascii=s=>{for(const c of s){check(c.charCodeAt(0)<128,'Non-ASCII name');data.setUint8(cursor++,c.charCodeAt(0))}};
  const u32=x=>{data.setUint32(cursor,x,true);cursor+=4};
  const f32=x=>{check(Number.isFinite(x),'Nonfinite scalar');data.setFloat32(cursor,x,true);cursor+=4};
  const vec=v=>{f32(v.x);f32(v.y);f32(v.z)};
  ascii('G11B');u32(1);u32(names.length);u32(plan.length);f32(60);
  for(const n of names){data.setUint16(cursor,n.length,true);cursor+=2;ascii(n)}
  const ballistic=(m,time)=>{
    let a;
    if([14,15,25,26].includes(m)){
      a=clamp((time+(m===15?.65:m===25?1.03:0)-.355)/.675);
      return 40.2*4*a*(1-a);
    }
    if(m===27){
      a=clamp((time-.71)/(.85+6/13-.71));
      return 44*4*a*(1-a);
    }
    return 0;
  };
  let maxError=0,angleError=0,worst='',sampleCount=0;
  const channels=names.map(n=>byName.get(n));
  const readFloat=at=>data.getFloat32(at,true);
  const pelvisBind=V(...ref.pelvis.position);
  playing=false;transition=null;series=false;
  for(const {id,seconds,count} of plan){
    walk.value=id;
    u32(id);f32(seconds);u32(count);
    const prev=new Map();
    for(let i=0;i<count;i++){
      t=i===count-1?seconds:i/60;
      draw(performance.now());
      model.updateMatrixWorld(true);
      for(const b of hierarchy){
        // Axial vectors pick up a minus sign under the Y/Z reflection.
        const delta=quat(b.object).normalize().multiply(b.invBind);
        b.rotation.copy(toUE(delta)).multiply(b.world).normalize();
      }
      const start=cursor;
      f32(t);vec(xyz(pos(bones.pelvis.o)));f32(ballistic(id,t));
      for(const b of channels){
        const q=b.parent.rotation.clone().invert().multiply(b.rotation).normalize();
        if(prev.has(b)&&prev.get(b).dot(q)<0)q.set(-q.x,-q.y,-q.z,-q.w);
        vec(q);f32(q.w);prev.set(b,q);
      }
      // Decode the actual float32 values, propagate UE parent transforms and
      // verify every bone, including unanimated fingers, twists and IK helpers.
      let at=start+20;
      for(const b of channels){
        b.local.set(readFloat(at),readFloat(at+4),readFloat(at+8),readFloat(at+12)).normalize();
        at+=16;
      }
      const displacement=V(readFloat(start+4),readFloat(start+8),readFloat(start+12)).sub(pelvisBind);
      for(const b of hierarchy){
        const parent=b.parent;
        if(!parent){b.computed.copy(b.local);b.position.copy(b.offset)}
        else{
          b.computed.multiplyQuaternions(parent.computed,b.local).normalize();
          if(b.name==='pelvis')b.position.set(readFloat(start+4),readFloat(start+8),readFloat(start+12));
          else b.position.copy(b.offset).multiply(parent.absoluteScale).applyQuaternion(parent.computed).add(parent.position);
        }
        // The GLB moves the whole model. The UE capsule owns root motion.
        // Translate root-level helper branches by the same pelvis delta.
        if(parent && parent.name==='root' && b.name!=='pelvis')b.position.add(displacement);
        const expected=xyz(pos(b.object));
        if(!parent)expected.sub(displacement);
        const err=b.position.distanceTo(expected);
        if(err>maxError){maxError=err;worst=id+'/'+i+'/'+b.name}
        angleError=Math.max(angleError,b.computed.angleTo(b.rotation)*180/Math.PI);
        sampleCount++;
      }
    }
  }
  check(cursor===size,'Length mismatch');
  const report={bones:entries.length,channels:names.length,frameCount,sampleCount,bindError,maxError,angleError,worst};
  check(maxError<.01 && angleError<.01,JSON.stringify(report));
  let binary='';
  for(let i=0;i<size;i+=16384)binary+=String.fromCharCode(...new Uint8Array(buffer,i,Math.min(16384,size-i)));
  return {report,payload:btoa(binary)};
}

async function main(){
  const output=path.join(root,'output');
  fs.mkdirSync(output,{recursive:true});
  const dir=fs.mkdtempSync(path.join(output,'gesto11-export-'));
  let browser;
  try{
    const ref=getReference(dir);
    const code=read('galeria.js').replaceAll('requestAnimationFrame(draw)','void 0')
      .replace('renderer.render(scene,camera)','void 0')+'\nwindow.gestoBake = '+samplePreview.toString()+';\n';
    browser=await playwright.chromium.launch({channel:'chrome',headless:true});
    const page=await browser.newPage();
    page.on('pageerror',err=>console.error(err.message));
    await page.route('**/*',route=>{
      const url=new URL(route.request().url());
      if(url.origin!=='http://gesto.test')return route.abort();
      const file=path.resolve(source,'.'+decodeURIComponent(url.pathname));
      if(!file.startsWith(source+path.sep))return route.abort();
      if(url.pathname==='/galeria.js')return route.fulfill({contentType:'text/javascript',body:code});
      return route.fulfill({path:file});
    });
    await page.goto('http://gesto.test/index.html#andar');
    await page.waitForFunction(()=>typeof window.gestoBake==='function');
    const {report,payload}=await page.evaluate(ref=>window.gestoBake(ref),ref);
    const bytes=Buffer.from(payload,'base64');
    const staged=path.join(dir,'Gesto11.bin');
    fs.writeFileSync(staged,bytes);
    fs.mkdirSync(path.dirname(target),{recursive:true});
    if(!fs.existsSync(target)||!fs.readFileSync(target).equals(bytes))fs.renameSync(staged,target);
    console.log(JSON.stringify({...report,bytes:bytes.length,sha256:createHash('sha256').update(bytes).digest('hex')}));
  }finally{
    try{if(browser)await browser.close()}finally{fs.rmSync(dir,{recursive:true,force:true})}
  }
}
main().catch(e=>{console.error(e);process.exitCode=1});

