// Corre o banco no Chrome sem janela (CDP) e guarda o relatório e as capturas. Descartável.
import {spawn} from 'node:child_process'
import fs from 'node:fs'
import path from 'node:path'
const dir=path.dirname(new URL(import.meta.url).pathname).replace(/^\/([A-Z]:)/,'$1')
const page=process.argv[2]||'index.html',outName=process.argv[3]||'_report.json'
const PORT=8737,DBG=9337
const srv=spawn('python',['-m','http.server',String(PORT),'--bind','127.0.0.1'],{cwd:dir,stdio:'ignore'})
const prof=path.join(dir,'_prof')
const chrome=spawn('C:/Program Files/Google/Chrome/Application/chrome.exe',['--headless=new','--use-angle=swiftshader','--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check',`--remote-debugging-port=${DBG}`,`--user-data-dir=${prof}`,'about:blank'],{stdio:'ignore'})
const sleep=ms=>new Promise(r=>setTimeout(r,ms))
let ws,id=0;const pend=new Map()
const send=(method,params={})=>new Promise(r=>{const i=++id;pend.set(i,r);ws.send(JSON.stringify({id:i,method,params}))})
try{
 let tgt
 for(let k=0;k<60;k++){try{const l=await (await fetch(`http://127.0.0.1:${DBG}/json/list`)).json();tgt=l.find(t=>t.type==='page');if(tgt)break}catch{}await sleep(300)}
 ws=new WebSocket(tgt.webSocketDebuggerUrl);await new Promise(r=>ws.onopen=r)
 ws.onmessage=e=>{const m=JSON.parse(e.data);if(m.id&&pend.has(m.id)){pend.get(m.id)(m.result||m);pend.delete(m.id)}
  if(m.method==='Runtime.consoleAPICalled')console.log('[page]',m.params.args.map(a=>a.value??a.description).join(' ').slice(0,400))
  if(m.method==='Runtime.exceptionThrown')console.log('[exc]',JSON.stringify(m.params.exceptionDetails).slice(0,800))}
 await send('Runtime.enable');await send('Page.enable')
 await send('Page.navigate',{url:`http://127.0.0.1:${PORT}/${page}`})
 const t0=Date.now()
 for(;;){await sleep(2000);const r=await send('Runtime.evaluate',{expression:'window.ready===true?1:(window.progress||0)',returnByValue:true})
  const v=r.result?.value;if(v===1)break;if(Date.now()-t0>1500e3){console.log('timeout');break}
  if(typeof v==='string')process.stdout.write('\r'+v+'      ')}
 const rep=await send('Runtime.evaluate',{expression:'JSON.stringify(window.report)',returnByValue:true})
 fs.writeFileSync(path.join(dir,outName),rep.result.value||'null')
 const sh=await send('Runtime.evaluate',{expression:'JSON.stringify(window.shots||{})',returnByValue:true})
 const shots=JSON.parse(sh.result.value||'{}');fs.mkdirSync(path.join(dir,'capturas'),{recursive:true})
 for(const [k,v] of Object.entries(shots))fs.writeFileSync(path.join(dir,'capturas',k+'.jpg'),Buffer.from(v.split(',')[1],'base64'))
 console.log('\nok',((Date.now()-t0)/1000).toFixed(0)+'s',Object.keys(shots).length,'capturas')
}finally{try{ws?.close()}catch{};chrome.kill();srv.kill();await sleep(800);try{fs.rmSync(prof,{recursive:true,force:true})}catch{}}
