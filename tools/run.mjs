// Headless harness. node tools/run.mjs --name=myagent [--only=a,b] --script=path.mjs [--w=960 --h=540] [--quality=low|high]
// script: export default async ({page,shot,evalGame,step,teleport,errors}) => {...}. Shots go to shots/<name>/.
// The browser has no GPU: a full-scene frame takes seconds. Step without drawing, then draw for shots. A lock allows 2 browsers at a time.
import {build} from './build.mjs';import path from 'path';import fs from 'fs';import {createRequire} from 'module';import {execSync} from 'child_process';import http from 'http';
const a=Object.fromEntries(process.argv.slice(2).map(s=>{const[k,...v]=s.replace(/^--/,'').split('=');return[k,v.length?v.join('='):true]}));const name=a.name||'run',root=path.resolve(import.meta.dirname,'..');
const {out}=await build({only:a.only?.split?.(','),out:'.tmp/'+name});const dir=path.join(root,'shots',name);fs.mkdirSync(dir,{recursive:true});
const L=path.join(root,'.tmp');let lock;const alive=p=>{try{process.kill(p,0);return true}catch{return false}};
while(!lock){for(const i of [0,1]){const f=path.join(L,'lock'+i);try{if(fs.existsSync(f)&&!alive(+fs.readFileSync(f,'utf8')))fs.rmSync(f,{force:true});fs.writeFileSync(f,String(process.pid),{flag:'wx'});lock=f;break}catch{}}if(!lock)await new Promise(r=>setTimeout(r,1000+Math.random()*1000))}
process.on('exit',()=>{try{fs.rmSync(lock)}catch{}});for(const s of['SIGINT','SIGTERM'])process.on(s,()=>process.exit(1));
const srv=http.createServer((q,s)=>{const f=path.join(out,decodeURIComponent(q.url.split('?')[0]).replace(/\/$/,'/index.html'));if(!f.startsWith(out)||!fs.existsSync(f)){s.writeHead(404);return s.end()}s.writeHead(200,{'content-type':f.endsWith('.html')?'text/html':f.endsWith('.js')?'text/javascript':'application/octet-stream'});fs.createReadStream(f).pipe(s)});await new Promise(r=>srv.listen(0,'127.0.0.1',r));
let pw;try{pw=createRequire(import.meta.url)('playwright')}catch{pw=createRequire(execSync('npm root -g').toString().trim()+'/')('playwright')}
const b=await pw.chromium.launch();let code=0;
try{const page=await b.newPage({viewport:{width:+a.w||960,height:+a.h||540}});page.setDefaultTimeout(240000);page.on('console',m=>{if(m.type()==='error'||a.verbose)console.log('['+m.type()+']',m.text().slice(0,600))});page.on('pageerror',e=>console.log('[pageerror]',e.message));
 await page.goto(`http://127.0.0.1:${srv.address().port}/?test&manual&quality=${a.quality||'low'}`);await page.waitForFunction(()=>window.__game?.ready,null,{timeout:300000});
 const api={page,evalGame:(f,arg)=>page.evaluate(f,arg),step:(n=30,dt=1/30)=>page.evaluate(([n,dt])=>__game.step(n,dt,false),[n,dt]),
  teleport:(id)=>page.evaluate(id=>{const c=__game.ctx,p=typeof id==='string'?c.sys.world.spawnPoint(id):id;c.sys.player?.teleport?.(p.x,p.z);return{x:p.x,z:p.z}},id),
  // cam: {pos:[x,y,z],look:[x,y,z]} overrides the camera for this one frame
  shot:async(n,cam)=>{await page.evaluate(cam=>{const c=__game.ctx;if(cam){c.camera.position.set(...cam.pos);c.camera.lookAt(...cam.look);c.camera.updateMatrixWorld();c.render()}else __game.step(1,1/60,true)},cam);const f=path.join(dir,n+'.png');await page.screenshot({path:f});console.log('shot',f);return f},
  errors:()=>page.evaluate(()=>__game.errors)};
 if(a.script)await(await import(path.resolve(a.script))).default(api);else{await api.step(30);await api.shot('default')}
 const e=await api.errors();console.log('errors:',e.length,JSON.stringify(e.slice(0,12),null,1));if(e.length)code=1}catch(e){console.error('HARNESS',e);code=2}
await b.close();srv.close();process.exit(code);
