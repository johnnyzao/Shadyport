#!/usr/bin/env node
// Bake the approved Costelas study without running the editor or changing its locomotion.
// PSTB v1 LE. Header: magic, u32 version/bones/frames/modes, f32 Hz/seconds,
// u16 byte count + ASCII per bone. Idle, run, sprint blocks in this order.
// Frame: f32 seconds and 3 visibility floats (kit, gauze, wrapper), then
// 3 x (XYZ cm + XYZW) for kit/hand_l, lid/kit, gauze/hand_r, then XYZW
// per bone. Spine, neck and head postmultiply the local locomotion pose.
// Other bones use absolute local UE rotations. Wrapper shares the gauze pivot.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const {createHash} = require('node:crypto');
const assert = require('node:assert/strict');
const {chromium} = require(require.resolve('playwright', {paths:[
  __dirname, path.join(os.homedir(), '.cache/codex-runtimes/codex-primary-runtime/dependencies/node')
]}));
const root = path.resolve(__dirname, '../..');
const source = path.join(root, 'Assets/Equipment/MedicKit/Motion');
const shared = path.join(root, '.runtime/previews/gesto-11');
const target = path.join(root, 'Assets/Characters/Motion/MedicKit.bin');
const hz = 60, seconds = 5, count = hz * seconds + 1, modes = 3;

// Evaluated in the study module, with its exact pose and skin contact solvers.
function record(ref, names, hz, count, modes) {
  const basis = q => new T.Quaternion(-q.x,-q.z,-q.y,q.w).normalize();
  const cm = p => V(p.x,p.z,p.y).multiplyScalar(100);
  const bind = Object.fromEntries(Object.entries(ref).map(([n,b])=>[n,Q().fromArray(b.world).normalize()]));
  const world = n => basis(quat(bone(n)).multiply(bones[n].q.clone().invert())).multiply(bind[n]).normalize();
  const local = n => world(ref[n].parent).invert().multiply(world(n)).normalize();
  const additive = names.filter(n=>/^(spine_|neck_|head$)/.test(n));
  const result = new Float32Array(modes*count*(25+4*names.length));
  let cursor=0, maxErrorCm=0, maxAngle=0;
  const put = (...values) => { result.set(values,cursor); cursor+=values.length; };
  const measure = (a,b) => {maxErrorCm=Math.max(maxErrorCm,a.distanceTo(b));};
  if(kit.scale.x!==-1 || lid.position.distanceTo(V(0,.025,-.095))>1e-5)
    throw Error('Unexpected mesh reflection or hinge');
  for(let mode=0;mode<modes;mode++){
    const prev=new Map();
    function rotation(key,q){
      if(prev.has(key)&&prev.get(key).dot(q)<0)q.set(-q.x,-q.y,-q.z,-q.w);
      put(...q.toArray());
      prev.set(key,q);
      return Q().fromArray(result,cursor-4).normalize();
    }
    for(let i=0;i<count;i++){
      const t=i/hz;
      base(mode,t);
      const delta=new Map(additive.map(n=>[n,local(n)]));
      sample(0,mode,t);
      const visible=pad.visible&&kit.visible;
      put(t,+kit.visible,+visible,+(visible&&wrapper.visible));
      const propOffset=cursor;
      // The mesh importer bakes the X reflection into kit and lid geometry.
      // Both pivots are at x=0 and the hinge rotates about local X.
      function prop(key,obj,parent){
        const inverse=world(parent).invert();
        put(...cm(pos(obj).sub(at(parent))).applyQuaternion(inverse).toArray());
        rotation(key,inverse.clone().multiply(basis(obj.quaternion)).normalize());
      }
      prop('kit',kit,'hand_l');
      put(...cm(lid.position).toArray());
      rotation('lid',basis(lid.quaternion));
      prop('pad',pad,'hand_r');
      // Forward-kinematics round trip using UE bind offsets and the actual
      // quantised float32 values, not the original JavaScript quaternions.
      const transforms={pelvis:{p:cm(at('pelvis')),q:world('pelvis')}};
      for(const n of names){
        let q=local(n);
        if(delta.has(n))q=delta.get(n).clone().invert().multiply(q).normalize();
        q=rotation(n,q);
        if(delta.has(n))q=delta.get(n).clone().multiply(q);
        const parent=transforms[ref[n].parent];
        const p=V().fromArray(ref[n].offset).applyQuaternion(parent.q).add(parent.p);
        q.premultiply(parent.q).normalize();
        transforms[n]={p,q};
        measure(p,cm(at(n)));
        maxAngle=Math.max(maxAngle,q.angleTo(world(n)));
      }
      for(const [j,key,parent,obj] of [[0,'kit','hand_l',kit],[1,'lid','kit',lid],[2,'pad','hand_r',pad]]){
        const off=propOffset+7*j, b=transforms[parent];
        const p=V().fromArray(result,off).applyQuaternion(b.q).add(b.p);
        const q=Q().fromArray(result,off+3).normalize().premultiply(b.q);
        transforms[key]={p,q};
        measure(p,cm(pos(obj)));
        const expected=obj===lid?kit.quaternion.clone().multiply(lid.quaternion):obj.quaternion;
        maxAngle=Math.max(maxAngle,q.angleTo(basis(expected)));
      }
    }
  }
  if(cursor!==result.length||!result.every(Number.isFinite)||!(maxErrorCm<.01&&maxAngle<.00001))
    throw Error(JSON.stringify({cursor,length:result.length,maxErrorCm,maxAngle}));
  const bytes=new Uint8Array(result.buffer);
  let text='';
  for(let i=0;i<bytes.length;i+=16384)text+=String.fromCharCode(...bytes.subarray(i,i+16384));
  return {payload:btoa(text),maxErrorCm,maxAngle};
}

async function main(){
  const ref=JSON.parse(fs.readFileSync(path.join(source,'reference.json'),'utf8'));
  const names=Object.keys(ref).filter(n=>/^(spine_|neck_|head$|clavicle_|upperarm_|lowerarm_|hand_|thumb_|index_|middle_|ring_|pinky_)/.test(n));
  assert.equal(names.length,62);
  const js=fs.readFileSync(path.join(source,'medkit.js'),'utf8');
  const start=js.indexOf('const model='),end=js.indexOf('window.medkit=');
  assert(start>=0&&end>start);
  const moduleCode=[
    "import * as T from 'three'; import {GLTFLoader} from './loaders/GLTFLoader.js';",
    'const V=(...x)=>new T.Vector3(...x),Q=()=>new T.Quaternion(),scene=new T.Scene(),floor=new T.Object3D();',
    js.slice(start,end),'window.record='+record.toString()
  ].join('\n');
  const browser=await chromium.launch({channel:'chrome',headless:true});
  try {
    const page=await browser.newPage();
    page.on('pageerror',err=>console.error(err.message));
    await page.route('**/*',route=>{
      const name=new URL(route.request().url()).pathname.slice(1);
      if(!name)return route.fulfill({contentType:'text/html',body:
        '<script type="importmap">{"imports":{"three":"./three.module.min.js"}}</script><script type="module" src="./record.js"></script>'});
      if(name==='record.js')return route.fulfill({contentType:'application/javascript',body:moduleCode});
      const dir=['clay.json','gasp.json','props/medkit.glb'].includes(name)?source:shared;
      if(!['clay.json','gasp.json','props/medkit.glb','Ladrao.glb','three.module.min.js',
          'three.core.min.js','loaders/GLTFLoader.js','utils/BufferGeometryUtils.js'].includes(name))return route.abort();
      return route.fulfill({path:path.join(dir,name)});
    });
    await page.goto('http://posto.test/');
    await page.waitForFunction(()=>typeof window.record==='function',null,{timeout:120000});
    const {payload,...report}=await page.evaluate(args=>window.record(...args),[ref,names,hz,count,modes]);
    const header=Buffer.alloc(28);
    header.write('PSTB');[1,names.length,count,modes].forEach((v,i)=>header.writeUInt32LE(v,4+4*i));
    header.writeFloatLE(hz,20);header.writeFloatLE(seconds,24);
    const table=names.map(n=>{
      const entry=Buffer.alloc(2+n.length);entry.writeUInt16LE(n.length);entry.write(n,2,'ascii');return entry;
    });
    const data=Buffer.from(payload,'base64');
    const stride=(25+4*names.length)*4;
    assert.equal(data.length,modes*count*stride);
    for(let i=0;i<count*modes;i++){
      const frame=i*stride,t=(i%count)/hz;
      assert.equal(data.readFloatLE(frame),Math.fround(t));
      const vis=[t>.14&&t<4.9,t>.14&&t<3.96,t>.14&&t<2.23];
      vis.forEach((v,j)=>assert.equal(data.readFloatLE(frame+4+4*j),+v));
    }
    const bytes=Buffer.concat([header,...table,data]);
    if(process.argv.includes('--check'))assert(fs.readFileSync(target).equals(bytes),'Posto.bin is stale');
    else fs.writeFileSync(target,bytes);
    console.log(JSON.stringify({...report,names:names.length,count,modes,stride,bytes:bytes.length,
      sha256:createHash('sha256').update(bytes).digest('hex')}));
  } finally {await browser.close();}
}
main().catch(e=>{console.error(e);process.exitCode=1;});
