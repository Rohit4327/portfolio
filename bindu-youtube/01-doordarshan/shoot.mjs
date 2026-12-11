// node shoot.mjs stills <outDir> t1,t2,...      grab stills
// node shoot.mjs scene <out.mp4> <from> <to>    render a time range (video only)
import {createRequire} from 'module';import path from 'path';import fs from 'fs';import {spawn} from 'child_process';import {fileURLToPath} from 'url';
const require=createRequire(import.meta.url);let pw;try{pw=require('playwright')}catch{pw=require('/opt/node22/lib/node_modules/playwright')}
const root=path.dirname(fileURLToPath(import.meta.url));const [mode,out,...rest]=process.argv.slice(2);
const b=await pw.chromium.launch();const p=await b.newPage({viewport:{width:1920,height:1080}});const errs=[];p.on('pageerror',e=>errs.push(String(e)));p.on('console',m=>{if(m.type()==='error')errs.push(m.text())});
await p.goto('file://'+path.join(root,'film/index.html')+'?capture');
try{await p.waitForFunction(()=>window.__filmReady,null,{timeout:20000})}catch(e){console.log('NOT READY',errs);process.exit(1)}
const shot=async(t,q)=>{await p.evaluate(t=>window.__film.render(t),t);return p.screenshot({type:'jpeg',quality:q,clip:{x:0,y:0,width:1920,height:1080}})};
if(mode==='stills'){fs.mkdirSync(out,{recursive:true});for(const t of rest[0].split(',').map(Number))fs.writeFileSync(path.join(out,`t${t.toFixed(2).padStart(7,'0')}.jpg`),await shot(t,80));console.log('errors',errs.slice(0,5))}
else if(mode==='cues'){fs.writeFileSync(out,JSON.stringify(await p.evaluate(()=>({cues:window.__film.cues(),dur:window.__film.DUR,scenes:window.__film.scenes()}))))}
else{const [from,to]=rest.map(Number),FPS=30,f0=Math.round(from*FPS),f1=Math.round(to*FPS);
 const ff=spawn('ffmpeg',['-y','-loglevel','error','-f','image2pipe','-framerate',String(FPS),'-c:v','mjpeg','-i','-','-c:v','libx264','-preset','medium','-crf','17','-pix_fmt','yuv420p','-g','30','-bf','0',out],{stdio:['pipe','inherit','inherit']});
 for(let i=f0;i<f1;i++){const j=await shot(i/FPS,95);if(!ff.stdin.write(j))await new Promise(r=>ff.stdin.once('drain',r))}
 ff.stdin.end();await new Promise(r=>ff.on('close',r));console.log('wrote',out,f1-f0,'frames',errs.slice(0,3))}
await b.close();
