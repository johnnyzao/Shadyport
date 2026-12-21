#!/usr/bin/env node
// Bake the approved GASPALS v6 syringe. No Unreal session or HTTP server needed.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const {createHash} = require('node:crypto');
const assert = require('node:assert/strict');
const root = path.resolve(__dirname, '../..');
const source = path.join(root,'Assets/Equipment/Syringe/GASPALS');
const shared = path.join(root,'.runtime/previews/gesto-11');
const clips = path.join(root,'Assets/Characters/Motion/Downed');
const {chromium} = require(require.resolve('playwright', {paths:[
  __dirname, path.join(os.homedir(), '.cache/codex-runtimes/codex-primary-runtime/dependencies/node')
]}));
async function run(){
 const browser=await chromium.launch({channel:'chrome',headless:true});
 try {
  const page=await browser.newPage();
  const files=new Map();
  for(const name of ['three.module.min.js','three.core.min.js','loaders/GLTFLoader.js','utils/BufferGeometryUtils.js','Ladrao.glb'])files.set('/'+name,path.join(shared,name));
  for(const name of ['pose.js','hinge.json','base.bin','Street_M.glb'])files.set('/'+name,path.join(source,name));
  files.set('/thief.json',path.join(__dirname,'StudyRig.json'));
  files.set('/syringe.bin',path.join(clips,'syringe.bin'));
  await page.route('**/*',route=>{
   const u=new URL(route.request().url());
   if(u.origin!=='http://seringa.test')return route.abort();
   if(u.pathname==='/')return route.fulfill({contentType:'text/html',body:'<script type="importmap">{"imports":{"three":"./three.module.min.js"}}</script><script type="module" src="pose.js"></script>'});
   return files.has(u.pathname)?route.fulfill({path:files.get(u.pathname)}):route.abort();
  });
  page.on('pageerror',err=>console.error(err.message));
  await page.goto('http://seringa.test/');
  await page.waitForFunction(()=>window.exportPose!==undefined,null,{timeout:15000});
  const {names,rows,grip,metrics}=await page.evaluate(()=>window.exportPose());
  console.log('Rua_M / right elbow, degrees',metrics);
  assert(metrics.flexion<=145 && metrics.hingeError<.01 && metrics.forearmStep<12,'Elbow regression');
  const base=fs.readFileSync(path.join(source,'base.bin'));
  const still=fs.readFileSync(path.join(clips,'downed.bin'));
  const stride=4*(4+88*4+6);
  assert.equal(names.length,88);assert.equal(rows.length,241);assert.equal(grip.length,241);
  let header=24;
  for(const n of names){
   const size=base.readUInt16LE(header);header+=2;
   assert.equal(base.toString('ascii',header,header+size),n);header+=size;
  }
  assert.equal(base.length,header+241*stride);
  assert.deepEqual(still.subarray(24,header),base.subarray(24,header));
  function floats(values){
   const b=Buffer.alloc(values.length*4);
   values.forEach((v,i)=>{assert(Number.isFinite(v));b.writeFloatLE(v,4*i)});
   return b;
  }
  for(const i of [0,240]){
   // Match the looping downed pose exactly, including its floor contacts.
   for(let j=1;j<stride/4;j++)rows[i][j]=still.readFloatLE(header+4*j);
  }
  for(const i of [0,240]){
   const neighbor=rows[i===0?1:239];
   for(let k=4;k<356;k+=4){
    const dot=neighbor.slice(k,k+4).reduce((a,v,j)=>a+v*rows[i][k+j],0);
    if(dot<0)for(let j=0;j<4;j++)rows[i][k+j]*=-1;
   }
  }
  const motion=Buffer.concat([base.subarray(0,header),floats(rows.flat())]);
  const prop=floats(grip.flat());
  assert.equal(motion.length,base.length);assert.equal(prop.length,241*7*4);
  const verify=process.argv.includes('--check');
  for(const [name,bytes] of [['syringe_gasp.bin',motion],['syringe_gasp_grip.bin',prop]]){
   const file=path.join(clips,name);
   if(verify)assert(fs.readFileSync(file).equals(bytes),name+' differs from Chrome');
   else fs.writeFileSync(file,bytes);
   console.log(name,bytes.length,createHash('sha256').update(bytes).digest('hex'));
  }
 }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1});
