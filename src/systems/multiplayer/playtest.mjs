// Plays co-op in two real browser windows against the built game: node src/systems/multiplayer/playtest.mjs
// Prints each check and saves screenshots to shots/multiplayer/. Exits 1 on any failure.
import path from 'node:path';import fs from 'node:fs';import {createRequire} from 'node:module';import {execSync} from 'node:child_process';
import {startServer} from './server.mjs';import {build} from '../../../tools/build.mjs';
const root=path.resolve(import.meta.dirname,'../../..'),shots=path.join(root,'shots/multiplayer');fs.mkdirSync(shots,{recursive:true});fs.mkdirSync(path.join(root,'src/content'),{recursive:true});
const only=process.argv.find(a=>a.startsWith('--only='))?.slice(7).split(',');const {out}=await build({only,out:'.tmp/multiplayer-playtest'});
let pw;try{pw=createRequire(import.meta.url)('playwright')}catch{pw=createRequire(execSync('npm root -g').toString().trim()+'/')('playwright')}
let server=await startServer({port:0,root:out});const port=server.port,browser=await pw.chromium.launch();let failed=0;
const check=(name,ok,detail='')=>{if(!ok)failed++;console.log(ok?'ok  ':'FAIL',name,detail)};
const open=async(q='')=>{const p=await browser.newPage({viewport:{width:960,height:540}});p.on('pageerror',e=>check('no page errors',false,e.message));await p.goto(`http://127.0.0.1:${port}/?test${q}`);await p.waitForFunction(()=>window.__game?.ready);return p};
const mp=(p,f)=>p.evaluate(`(()=>{const c=__game.ctx,m=c.sys.multiplayer;return ${f}})()`),until=(p,f)=>p.waitForFunction(`(()=>{const c=__game.ctx,m=c.sys.multiplayer;return ${f}})()`,null,{timeout:15000}).then(()=>true,()=>false);
const pos=(p,id)=>mp(p,`(()=>{const e=c.entities.get('${id}');return e&&[e.pos.x,e.pos.z]})()`),near=(a,b,r)=>a&&b&&Math.hypot(a[0]-b[0],a[1]-b[1])<r;
try{
 const a=await open();check('solo play is untouched',await mp(a,`m.isAuthority&&!m.connected&&!m.usingStandins&&!c.entities.get('clyde')===!c.sys.player`));
 await a.keyboard.press('o');await a.screenshot({path:path.join(shots,'1-panel.png')});await a.getByRole('button',{name:'Host a game'}).click();await until(a,`m.status==='waiting'`);await a.screenshot({path:path.join(shots,'2-waiting.png')});
 await mp(a,`(c.state.money=500,c.state.time.hour=17.5,c.state.weather='rain')`);
 const link=await mp(a,'m.inviteLink'),b=await open('&'+new URL(link).search.slice(1));
 check('opening the invite link joins the game',await until(b,`m.connected`)&&await until(a,`m.connected`));
 check('each player has a different character',await mp(a,'m.character')==='clyde'&&await mp(b,'m.character')==='bonnie');
 check('the guest takes on the host\'s time, weather and money',await until(b,`c.state.money===500&&Math.abs(c.state.time.hour-17.5)<.2&&c.state.weather==='rain'`));
 await a.keyboard.press('Escape');
 const c0=await pos(a,'clyde');await a.keyboard.down('w');await b.keyboard.down('d');await a.waitForTimeout(2500);await a.keyboard.up('w');await b.keyboard.up('d');await a.waitForTimeout(900);
 const ca=await pos(a,'clyde'),cb=await pos(b,'clyde'),ba=await pos(a,'bonnie'),bb=await pos(b,'bonnie');
 check('the host moves',!near(c0,ca,1),JSON.stringify([c0,ca]));check('both screens agree on where Clyde is',near(ca,cb,.1),JSON.stringify([ca,cb]));check('both screens agree on where Bonnie is',near(ba,bb,.1),JSON.stringify([ba,bb]));
 await a.screenshot({path:path.join(shots,'3-host.png')});await b.screenshot({path:path.join(shots,'4-guest.png')});
 await mp(b,`(c.state.money+=40,c.bus.emit('money',{delta:40,total:c.state.money,reason:'test'}))`);check('money the guest earns reaches the host',await until(a,'c.state.money===540'));await a.waitForTimeout(1300);check('and is not counted twice',await mp(a,'c.state.money')===540&&await mp(b,'c.state.money')===540);
 await mp(b,`c.entities.damage(c.entities.get('clyde'),30,{weapon:'rifle'})`);check('harm to a partner is decided by the partner\'s game',await until(a,`c.entities.get('clyde').health===70`)&&await until(b,`c.entities.get('clyde').health===70`));
 await mp(b,`c.entities.damage(c.entities.get('clyde'),30,{source:'bonnie'})`);await a.waitForTimeout(400);check('no friendly fire',await mp(a,`c.entities.get('clyde').health`)===70);
 await a.evaluate(()=>{window.__got=null;__game.ctx.sys.multiplayer.on('wave',d=>window.__got=d)});await mp(b,`m.send('wave',{n:7})`);check('other systems can send their own messages',await a.waitForFunction(()=>window.__got?.n===7,null,{timeout:4000}).then(()=>true,()=>false));
 await server.close();check('a lost connection is noticed',await until(b,`m.status==='reconnecting'`));
 server=await startServer({port,root:out});check('a restarted server ends the game cleanly',await until(a,`m.status==='off'`)&&await until(b,`m.status==='off'&&!c.entities.get('clyde')===!c.sys.player`));
 for(const [n,p] of [['host',a],['guest',b]]){const e=await p.evaluate(()=>__game.errors);check(n+' has no game errors',!e.length,e.length?JSON.stringify(e):'')}
}catch(e){check('playtest ran to the end',false,e.stack)}
await browser.close();await server.close();console.log(failed?failed+' failed':'all passed');process.exit(failed?1:0);
