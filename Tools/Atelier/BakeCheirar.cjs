#!/usr/bin/env node
/**
 * node Tools/Atelier/BakeCheirar.cjs [preview_directory]
 * Records the approved "Costas da mão" proposal of the Cheirar a correr study (Cocaine use) into
 * Content/Shadyport/Motion/Cheirar.bin for ShadyportSnortClip. Same path as BakeErguer.cjs: Chrome
 * + playwright evaluate the study's own code, and a UE 5.9 commandlet (Gesto11Ref.py) reads
 * SK_Ladrao's reference pose. Nothing in the preview is written.
 *
 * The clip is an upper-body layer over the game's own run or sprint. The arms are baked on their
 * full snort targets (the study mixes those targets with the swing by its windows wR and wL; the
 * game mixes the recorded rotations with its own swing by the same windows). The contact with the
 * right nostril is solved by the study's contacto.js. The spine is stored as a delta over the plain
 * run at the same phase, so the game keeps its own lean and twist; neck, head, clavicles, arms and
 * fingers are local rotations relative to the chest, which keeps the hand-to-face contact.
 * The corrida ritmo is recorded for both run and sprint: the upper-body targets are chest and head
 * relative and identical in both, only the run lean differs and the game supplies its own.
 *
 * After baking, run Tools/Atelier/PulsosCheirar.py on the clip: the study bends both wrists past their
 * limits, and the shipped Cheirar.bin is the corrected one.
 *
 * SNRB little-endian v1: magic, u32 version/bones/frames, f32 Hz, f32 seconds, f32 nose XYZ (cm, in
 * the head bone's frame: the entry of the right nostril the study aims at), then bone names
 * (u16 byte length + ASCII). Each frame: f32 seconds, wR, wL, wHead, contact weight (left hand),
 * bag shown, powder shown, bag XYZ + XYZW in hand_r's frame, powder XYZ in hand_l's frame, then the
 * UE local rotation XYZW of every named bone (spine_* bones: delta over the plain run).
 */
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const {spawnSync} = require('node:child_process');
const {createHash} = require('node:crypto');
const root = path.resolve(__dirname, '../..');
const source = path.resolve(process.argv[2] || path.join(root, 'output/coca-corrida-1217/preview'));
const target = path.join(root, 'Content/Shadyport/Motion/Cheirar.bin');
const editor = process.env.SHADYPORT_UE_EDITOR ||
  'E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe';
const playwright = require(require.resolve('playwright', {paths:[
  __dirname, path.join(os.homedir(), '.cache/codex-runtimes/codex-primary-runtime/dependencies/node')
]}));
const HZ = 30;

function getReference(dir) {
  const cached = process.env.SHADYPORT_LADRAO_REF;
  if (cached && fs.existsSync(cached)) return JSON.parse(fs.readFileSync(cached, 'utf8'));
  const file = path.join(dir,'reference.json');
  const result = spawnSync(editor, [path.join(root,'Shadyport.uproject'), '-run=pythonscript',
    '-script='+path.join(__dirname,'Gesto11Ref.py'), '-NullRHI', '-NoSound', '-unattended',
    '-nop4', '-NoLiveCoding', '-multiprocess', '-NoSaveConfig', '-abslog='+path.join(dir,'ref.log')],
    {cwd:dir, windowsHide:true, stdio:'ignore', env:{...process.env,SHADYPORT_GESTO11_REF:file}});
  if (result.error) throw result.error;
  if (result.status !== 0 || !fs.existsSync(file)) throw Error('UE reference read failed: '+result.status);
  return JSON.parse(fs.readFileSync(file, 'utf8'));
}

// Runs in galeria.js's module scope: S, G, T, PROPOSTAS, evaluate, sample, pose, posed, duration.
function sampleSnort(ref, HZ) {
  const check=(ok,msg)=>{if(!ok)throw Error(msg)};
  const V=(...x)=>new T.Vector3(...x), Q=()=>new T.Quaternion();
  const xyz=p=>V(p.x,p.z,p.y).multiplyScalar(100);
  const toUE=q=>Q().set(-q.x,-q.z,-q.y,q.w).normalize();
  const prop=PROPOSTAS.find(p=>p.id==='costas');
  check(prop,'Missing Costas proposal');
  const rig=S.patient, skin=rig.skin;
  check(skin&&rig.surf,'The study needs the street body (Rua_M.glb)');
  const seconds=duration(prop,'cheirar');
  const parentOf=n=>ref[n].parent;
  const under=(n,top)=>{for(let p=n;p&&p!=='None';p=ref[p]?.parent)if(p===top)return true;return false};
  const names=Object.keys(ref).filter(n=>n!=='root'&&rig.b[n]&&(n.startsWith('spine_')||(under(n,'spine_05')&&n!=='spine_05')));
  check(names.includes('head')&&names.includes('hand_l')&&names.includes('hand_r')&&names.includes('spine_01'),'Unexpected skeleton');
  const refWorld=n=>Q().fromArray(ref[n].world).normalize();
  const worldUE=n=>n==='root'?refWorld('root'):toUE(rig.delta(n)).multiply(refWorld(n)).normalize();
  const localUE=n=>worldUE(parentOf(n)).invert().multiply(worldUE(n)).normalize();
  // Points of the visible hand (aderecos.js hand()).
  const hand=s=>{
    const b=skin.b,w=n=>b[n+'_'+s].o.getWorldPosition(V())
    const H=w('hand'),M=w('middle_01'),I=w('index_01'),P=w('pinky_01'),T3=w('thumb_03'),I3=w('index_03'),T1=w('thumb_01')
    const fwd=M.clone().sub(H).normalize(),across=I.clone().sub(P).normalize()
    const palm=fwd.clone().cross(across).normalize().multiplyScalar(s==='l'?1:-1)
    return {H,fwd,across,palm,pinch:T3.clone().add(I3).multiplyScalar(.5),T1}
  };
  const NOSE=[-.012,0,.13],ENTRY=[0,-.004,.004];
  const nose=refWorld('head').invert().clone();
  const noseUE=xyz(V(NOSE[0]+ENTRY[0],NOSE[1]+ENTRY[1],NOSE[2]+ENTRY[2])).applyQuaternion(nose);
  const count=Math.ceil(seconds*HZ-1e-8)+1, EXTRA=17;
  const size=36+names.reduce((a,n)=>a+2+n.length,0)+count*4*(EXTRA+4*names.length);
  const buffer=new ArrayBuffer(size), data=new DataView(buffer);
  let cursor=0;
  const ascii=s=>{for(const c of s){check(c.charCodeAt(0)<128,'Non-ASCII name');data.setUint8(cursor++,c.charCodeAt(0))}};
  const u32=x=>{data.setUint32(cursor,x,true);cursor+=4};
  const f32=x=>{check(Number.isFinite(x),'Nonfinite');data.setFloat32(cursor,x,true);cursor+=4};
  ascii('SNRB');u32(1);u32(names.length);u32(count);f32(HZ);f32(seconds);f32(noseUE.x);f32(noseUE.y);f32(noseUE.z);
  for(const n of names){data.setUint16(cursor,n.length,true);cursor+=2;ascii(n)}
  const prev=new Map(), faults={}, touch=[];
  let bagGap=0, powderGap=0;
  for(let i=0;i<count;i++){
    const t=i===count-1?seconds:i/HZ;
    // The plain run at the same phase: the spine delta is measured over it.
    pose(rig,evaluate(prop,'correr',t,sample).P);rig.group.updateMatrixWorld(true);
    const runSpine=new Map(names.filter(n=>n.startsWith('spine_')).map(n=>[n,localUE(n)]));
    const r=evaluate(prop,'cheirar',t,sample),P=r.P;
    if(prop.R)P.armR=sample(prop.R,t);
    if(prop.L)P.armL=sample(prop.L,t);
    const c=posed(G,rig,prop,{...r,P},t);rig.group.updateMatrixWorld(true);
    const st=r.props||{};
    const R=hand('r'),L=hand('l');
    // The bag as aderecos.js places it, in hand_r's UE frame.
    const bagPos=R.pinch.clone().addScaledVector(R.fwd,.022);
    const y=R.fwd.clone(),x=R.across.clone().projectOnPlane(y).normalize(),z=x.clone().cross(y);
    const bagQ=Q().setFromRotationMatrix(new T.Matrix4().makeBasis(x,y,z));
    const hr=worldUE('hand_r').invert(),hl=worldUE('hand_l').invert();
    const bagLocal=xyz(bagPos).sub(xyz(R.H)).applyQuaternion(hr);
    const bagRot=hr.clone().multiply(toUE(bagQ)).normalize();
    const powder=L.H.clone().lerp(L.T1,.75).addScaledVector(L.palm,-.024);
    const powderLocal=xyz(powder).sub(xyz(L.H)).applyQuaternion(hl);
    if(st.bag==='R'&&G.bag.visible)bagGap=Math.max(bagGap,G.bag.position.distanceTo(bagPos)*100);
    if(st.powder==='back'&&G.powder.visible)powderGap=Math.max(powderGap,G.powder.position.distanceTo(powder)*100);
    const [k]=(()=>{const [a,b]=prop.touch;const sm=x=>{x=Math.min(1,Math.max(0,x));return x*x*(3-2*x)};return [sm((t-a)/.08)*(1-sm((t-(b-.08))/.08))]})();
    f32(t);f32(r.wR||0);f32(r.wL||0);f32(r.w||0);f32(k);f32(st.bag==='R'?1:0);f32(st.powder==='back'?1:0);
    f32(bagLocal.x);f32(bagLocal.y);f32(bagLocal.z);f32(bagRot.x);f32(bagRot.y);f32(bagRot.z);f32(bagRot.w);
    f32(powderLocal.x);f32(powderLocal.y);f32(powderLocal.z);
    for(const n of names){
      let q=localUE(n);
      if(runSpine.has(n))q=runSpine.get(n).invert().multiply(q).normalize();
      if(prev.has(n)&&prev.get(n).dot(q)<0)q.set(-q.x,-q.y,-q.z,-q.w);
      f32(q.x);f32(q.y);f32(q.z);f32(q.w);prev.set(n,q);
    }
    // AGENTS.md anatomy on the recorded pose, as verificar.js does on the study's.
    const lim=rig.surf.limits();for(const key in lim){const v=lim[key];if(!faults[key]||Math.abs(v)>Math.abs(faults[key].graus))faults[key]={graus:v,t:+t.toFixed(2)}}
    const col=rig.surf.collisions(null,.012);for(const key in col){const cm=+(col[key].d*100).toFixed(1);if(!faults[key]||faults[key].cm<cm)faults[key]={cm,t:+t.toFixed(2)}}
    if(k>.99&&c.dist!=null)touch.push(+(c.dist*100).toFixed(2));
  }
  check(cursor===size,'Length mismatch');
  let binary='';
  for(let i=0;i<size;i+=16384)binary+=String.fromCharCode(...new Uint8Array(buffer,i,Math.min(16384,size-i)));
  return {report:{bones:names.length,frames:count,seconds,nose:noseUE.toArray().map(v=>+v.toFixed(2)),
    faults,touchMaxCm:touch.length?Math.max(...touch):null,bagGapCm:+bagGap.toFixed(3),powderGapCm:+powderGap.toFixed(3)},payload:btoa(binary)};
}

async function main(){
  const output=path.join(root,'output');
  fs.mkdirSync(output,{recursive:true});
  const dir=fs.mkdtempSync(path.join(output,'coca-anim-int-bake-'));
  let browser;
  try{
    const ref=getReference(dir);
    const code=fs.readFileSync(path.join(source,'galeria.js'),'utf8')
      .replaceAll('requestAnimationFrame(draw)','void 0')
      .replace("import {pose,sample,blend} from './motor.js'","import {pose,sample,blend} from './motor.js'\nwindow.__pose=pose")
      +'\nwindow.cheirarBake = '+sampleSnort.toString()+';\n';
    browser=await playwright.chromium.launch({channel:'chrome',headless:true});
    const page=await browser.newPage();
    page.on('pageerror',err=>console.error(err.message));
    await page.route('**/*',route=>{
      const url=new URL(route.request().url());
      if(url.origin!=='http://cheirar.test')return route.abort();
      const file=path.resolve(source,'.'+decodeURIComponent(url.pathname));
      if(!file.startsWith(source+path.sep))return route.abort();
      if(url.pathname==='/galeria.js')return route.fulfill({contentType:'text/javascript',body:code});
      return route.fulfill({path:file});
    });
    await page.goto('http://cheirar.test/index.html#costas/cheirar');
    await page.waitForFunction(()=>typeof window.cheirarBake==='function'&&window.__ready,null,{timeout:120000});
    const {report,payload}=await page.evaluate(([r,h])=>window.cheirarBake(r,h),[ref,HZ]);
    const bytes=Buffer.from(payload,'base64');
    fs.mkdirSync(path.dirname(target),{recursive:true});
    fs.writeFileSync(target,bytes);
    console.log(JSON.stringify({...report,bytes:bytes.length,sha256:createHash('sha256').update(bytes).digest('hex')}));
  }finally{
    try{if(browser)await browser.close()}finally{fs.rmSync(dir,{recursive:true,force:true})}
  }
}
main().catch(e=>{console.error(e);process.exitCode=1});
