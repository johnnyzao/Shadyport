const fs=require('fs'), path=require('path')
const {chromium}=require(require.resolve('playwright',{paths:[path.join(require('os').homedir(),'.cache/codex-runtimes/codex-primary-runtime/dependencies/node')]}))
// Run from the project root after building DebugGame. The gallery stays read-only.
const root=path.resolve('.runtime/previews/gesto-11')
fs.mkdirSync(path.resolve('output'),{recursive:true})
const output=fs.mkdtempSync(path.resolve('output/arm-reference-'))
;(async()=>{
 let b
 try{
 b=await chromium.launch({channel:'chrome',headless:true})
 const page=await b.newPage()
 page.on('pageerror',console.error)
 await page.route('http://localhost/**',route=>{
 const file=path.join(root,new URL(route.request().url()).pathname)
 if(!fs.existsSync(file))return route.abort()
 if(file.endsWith('itens.js'))return route.fulfill({contentType:'text/javascript',body:fs.readFileSync(file,'utf8').replace('last=performance.now();requestAnimationFrame(update)',`
 window.collect=()=>{
 const rows=[]
 for(const item of catalog.slice(0,2))for(const [n,hz] of [[7,60],[9,60],[8,60],[6,60],[10,60],[3,60],[3,30]]){
 // Scenario 3 starts inside the car, which blocks sprint. Start on foot.
 selected=item;start(n===3?8:n)
 if(n===3){test=-1;manual=3}
 for(let i=0;i< (n===6?324:n===10?461:1.6*hz);i++){
 tick(1/hz);body();applyItem(s,1/hz)
 if(n===3 && s.move!==3)throw Error('Gesto 11 sprint was not sampled')
 rows.push([item.id,s.move,i,s.focus,+s.wantAim,...window.probe,hz].join(' '))
 }
 }
 return rows.join('\\n')
 }`)})
 if(file.endsWith('poses.js'))return route.fulfill({contentType:'text/javascript',body:fs.readFileSync(file,'utf8').replace('if(isGun(item))freeArm(s,clip,dt)',`
 const names=['clavicle_l','upperarm_l','lowerarm_l','hand_l','index_01_l']
 const rot=()=>names.flatMap(n=>{const q=quat(bones[n].o).multiply(bones[n].q.clone().invert());return [-q.x,-q.z,-q.y,q.w]})
 window.probe=['pelvis','spine_02','clavicle_l'].flatMap(n=>{const p=pos(bones[n].o);return [p.x*100,p.z*100,p.y*100]})
 window.probe.push(...rot());freeArm(s,clip,dt);window.probe.push(...rot())`)})
 return route.fulfill({path:file})
 })
 await page.goto('http://localhost/itens/index.html')
 await page.waitForFunction(()=>window.collect!==undefined)
 const rows=await page.evaluate(()=>window.collect())
 const data=path.join(output,'reference.txt'),log=path.join(output,'arm.log')
 fs.writeFileSync(data,rows)
 await b.close()
 const exe=process.env.SHADYPORT_UE_EDITOR || 'E:/EpicGames/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Win64-DebugGame-Cmd.exe'
 // Compare both sprint rates and vary the actual game step independently.
 const dx12=process.argv.includes('--dx12')
 const fps=process.argv.includes('--30fps')?30:60
 const render=dx12?['-d3d12','-RenderOffscreen','-windowed','-ResX=640','-ResY=360']:['-nullrhi']
 const result=require('child_process').spawnSync(exe,[
  path.resolve('Shadyport.uproject'),'/Game/Shadyport/Maps/Baia','-game','-unattended','-nosound',
  '-NoLiveCoding','-NoP4','-Multiprocess','-NoSteam','-NoSaveConfig',...render,
  '-benchmark','-fps='+fps,'-ShadyportAimPoseTest','-abslog='+log,'-Gesture11ArmReference='+data
 ],{windowsHide:true,stdio:'ignore',timeout:dx12?600000:120000})
 if(result.error)throw result.error
 const lines=fs.readFileSync(log,'utf8').split(/\r?\n/)
 for(const row of lines.filter(x=>/SHADYPORT_CARRY|SHADYPORT_TEST|SHADYPORT_STRIDE/.test(x)))console.log(row)
 const line=lines.find(x=>x.includes('G11_ARM samples='))
 console.log(line)
 if(dx12 && !lines.some(x=>/LogRHI:.*RHI: D3D12/i.test(x)))throw Error('D3D12 not confirmed')
 if(!lines.some(x=>x.includes('SHADYPORT_TEST PASS aim_pose')))throw Error('In-game pose test failed')
 if(result.status!==0 || !line || !line.includes('samples=2434 timing=0.00000000') ||
    !line.split('degrees=')[1].split(' ').every(x=>Number(x)<.01))throw Error('Arm parity failed')
 }finally{await b?.close();fs.rmSync(output,{recursive:true,force:true})}
})()
