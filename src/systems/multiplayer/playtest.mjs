// Plays co-op with six real browser windows against the built game: node src/systems/multiplayer/playtest.mjs [--only=multiplayer]
// Prints each check and saves screenshots to shots/multiplayer/. Exits 1 on any failure.
import path from 'node:path';import fs from 'node:fs';import {createRequire} from 'node:module';import {execSync} from 'node:child_process';
import {startServer} from './server.mjs';import {build} from '../../../tools/build.mjs';
const root=path.resolve(import.meta.dirname,'../../..'),shots=path.join(root,'shots/multiplayer');fs.mkdirSync(shots,{recursive:true});
const only=process.argv.find(a=>a.startsWith('--only='))?.slice(7).split(',');const {out}=await build({only,out:'.tmp/multiplayer-playtest'});
let pw;try{pw=createRequire(import.meta.url)('playwright')}catch{pw=createRequire(execSync('npm root -g').toString().trim()+'/')('playwright')}
const opts={root:out,hostGraceMs:1500},server=await startServer({port:0,...opts}),browser=await pw.chromium.launch();let failed=0;
const check=(name,ok,detail='')=>{if(!ok)failed++;console.log(ok?'ok  ':'FAIL',name,ok?'':detail)};
const CAST=['clyde','bonnie','dillinger','nelson','ma_barker','st_clair'],pages=[];
const open=async(q='',size={width:480,height:300})=>{const p=await(await browser.newContext({viewport:size})).newPage();p.on('pageerror',e=>check('no page errors',false,e.message));await p.goto(`http://127.0.0.1:${server.port}/?test${q}`);await p.waitForFunction(()=>window.__game?.ready);return p};
const mp=(p,f)=>p.evaluate(`(()=>{const c=__game.ctx,m=c.sys.multiplayer;return ${f}})()`),until=(p,f,ms=20000)=>p.waitForFunction(`(()=>{const c=__game.ctx,m=c.sys.multiplayer;return ${f}})()`,null,{timeout:ms}).then(()=>true,()=>false);
const all=async(f,list=pages)=>(await Promise.all(list.map(p=>until(p,f)))).every(Boolean),where=p=>mp(p,`Object.fromEntries(m.party().filter(q=>q.entity).map(q=>[q.character,[q.entity.pos.x,q.entity.pos.z]]))`);
const play=async(p,i)=>{await p.locator('.mp-card').nth(await mp(p,`m.roster.findIndex(c=>c.id==='${CAST[i]}')`)).click();if(i===2){await p.setViewportSize({width:960,height:600});await p.screenshot({path:path.join(shots,'2-choose.png')});await p.setViewportSize({width:480,height:300})}await p.getByRole('button',{name:/^Play as/}).click()};
try{
 const a=await open('',{width:960,height:600});pages.push(a);check('solo play is untouched',await mp(a,`m.isAuthority&&!m.connected&&!m.usingStandins&&!c.entities.get('clyde')===!c.sys.player`));
 await a.keyboard.press('o');await a.locator('#mp-name').fill('Ada');await a.screenshot({path:path.join(shots,'1-lobby.png')});await a.getByRole('button',{name:'Host a game'}).click();await until(a,`m.status==='choosing'`);await play(a,0);
 check('the host starts playing',await until(a,'m.connected'));
 await mp(a,`(c.state.money=500,c.state.time.hour=17.5,c.state.weather='rain')`);const link=new URL(await mp(a,'m.inviteLink')).search.slice(1);
 for(let i=1;i<6;i++){const p=await open('&'+link);pages.push(p);await until(p,`m.status==='choosing'`)} // one after another, so seats are in order
 check('a taken character cannot be chosen',await pages[1].locator('.mp-card:disabled').count()===1);
 await Promise.all(pages.slice(1).map((p,i)=>play(p,i+1)));for(const [i,p] of pages.entries())if(!await until(p,'m.connected'))check(`player ${i+1} joins`,false,await mp(p,'m.status'));
 check('six players are in, each with their own character',await all(`m.party().length===6&&m.party().every(q=>q.entity)&&m.players().length===6`)&&(await Promise.all(pages.map(p=>mp(p,'m.character')))).join()===CAST.join());
 const extra=await open('&'+link);check('a seventh is turned away',await until(extra,`m.status==='off'`)&&await extra.evaluate(()=>document.querySelector('.mp-error').textContent.includes('6 players')));await extra.context().close();
 check('everyone has the host\'s time, weather and money',await all(`c.state.money===500&&Math.abs(c.state.time.hour-17.5)<.3&&c.state.weather==='rain'`));

 for(const [i,k] of [[0,'w'],[1,'d'],[2,'a'],[3,'s'],[4,'w'],[5,'d']])await pages[i].keyboard.down(k);await a.waitForTimeout(2000);for(const [i,k] of [[0,'w'],[1,'d'],[2,'a'],[3,'s'],[4,'w'],[5,'d']])await pages[i].keyboard.up(k);await a.waitForTimeout(1500);
 const seen=await Promise.all(pages.map(where));let worst=0;for(const c of CAST){const own=seen[CAST.indexOf(c)][c];for(const s of seen)worst=Math.max(worst,Math.hypot(s[c][0]-own[0],s[c][1]-own[1]))}check('all six screens agree where all six players are',worst<.1,`worst ${worst} m`);
 await a.evaluate(()=>{const c=__game.ctx,m=c.sys.multiplayer,P=m.players().map(e=>e.pos),x=P.reduce((s,p)=>s+p.x,0)/6,z=P.reduce((s,p)=>s+p.z,0)/6;window.__cam=c.render;c.render=()=>{c.camera.position.set(x+9,5,z+12);c.camera.lookAt(x,.8,z);c.camera.updateMatrixWorld();window.__cam()}});await a.waitForTimeout(1500);await a.screenshot({path:path.join(shots,'3-six.png')});await a.evaluate(()=>{__game.ctx.render=window.__cam});

 // One world: the host's townspeople. Figures stand in for the characters system when it is not in the build.
 await Promise.all(pages.map(p=>p.evaluate(()=>{const c=__game.ctx;if(!c.sys.characters)c.sys.characters={create:({preset})=>preset&&preset.startsWith('t_')?{object3D:new c.THREE.Group(),setMotion(){},update(){},play(){},stop(){},dispose(){}}:null}})));
 await a.evaluate(()=>{const c=__game.ctx,e=c.sys.player?.entity||c.entities.get('clyde');window.__folk=[...Array(30)].map((_,i)=>c.entities.add({id:'folk_'+i,kind:'ped',pos:{x:e.pos.x+i-15,y:0,z:e.pos.z-20},data:{preset:'t_farmer',name:'Farmer '+i}}));window.__walk=setInterval(()=>{for(const f of __folk)if(f.alive)f.pos.z-=.05},50)});
 const guests=pages.slice(1);check('every guest sees the host\'s 30 townspeople',await all(`[...Array(30)].every((_,i)=>c.entities.get('folk_'+i)?.pos.y>-1)`,guests));
 await a.evaluate(()=>clearInterval(__walk));await a.waitForTimeout(1200);const z=await mp(a,`c.entities.get('folk_3').pos.z`),zs=await Promise.all(guests.map(p=>mp(p,`c.entities.get('folk_3').pos.z`)));check('in the same places',zs.every(v=>Math.abs(v-z)<.1),JSON.stringify([z,zs]));
 await mp(pages[4],`c.entities.damage(c.entities.get('folk_7'),500,{weapon:'rifle'})`);check('one player\'s shot counts for everyone',await all(`c.entities.get('folk_7').alive===false`));
 await mp(a,`c.entities.remove('folk_9')`);check('someone who leaves the world leaves it for everyone',await all(`!c.entities.get('folk_9')`,guests));

 await mp(pages[2],`(c.state.money+=40,c.bus.emit('money',{delta:40,total:c.state.money,reason:'test'}))`);await mp(pages[5],`(c.state.money+=7,c.bus.emit('money',{delta:7,total:c.state.money,reason:'test'}))`);
 check('money from two guests reaches everyone once',await all('c.state.money===547'));await a.waitForTimeout(1300);check('and stays right',await all('c.state.money===547'));
 await mp(pages[1],`c.entities.damage(m.party()[0].entity,30,{source:'bonnie'})`);await mp(pages[1],`c.entities.damage(m.party()[3].entity,30,{weapon:'rifle'})`);
 check('harm reaches only the right player, and friends cannot hurt each other',await all('m.party()[3].entity.health===70&&m.party()[0].entity.health===100'));
 if(!await mp(a,'!!c.sys.player')){await mp(pages[3],`c.entities.damage(m.party()[3].entity,500,{weapon:'rifle'})`);check('a player who goes down is down on every screen',await all('m.party()[3].entity.alive===false&&m.players().length===5'));
  await a.evaluate(()=>{const c=__game.ctx,m=c.sys.multiplayer,n=m.party()[3].entity,e=m.party()[0].entity;e.pos.set(n.pos.x+1,0,n.pos.z)});await a.waitForTimeout(500);await a.keyboard.down('e');check('a teammate can get them up',await all('m.party()[3].entity.alive===true'));await a.keyboard.up('e')}
 await pages[5].evaluate(()=>{window.__got=[];__game.ctx.sys.multiplayer.on('plan',(d,from)=>window.__got.push([d.n,from]))});await mp(pages[2],`m.send('plan',{n:1})`);await mp(pages[1],`m.send('plan',{n:2},'clyde')`);await mp(pages[1],`m.send('plan',{n:3},'st_clair')`);
 check('systems can message everyone or one player',await pages[5].waitForFunction(()=>JSON.stringify(window.__got)==='[[1,"dillinger"],[3,"bonnie"]]',null,{timeout:5000}).then(()=>true,()=>false));
 await pages[1].keyboard.press('o');await pages[1].locator('.mp-card').nth(await mp(pages[1],`m.roster.findIndex(c=>c.id==='kelly')`)).click();await pages[1].getByRole('button',{name:/^Play as/}).click();check('a player can change character mid-game',await all(`m.party()[1].character==='kelly'&&(m.party()[1].local&&c.sys.player||m.party()[1].entity?.data.preset==='kelly')&&!c.entities.get('bonnie')===!c.sys.player`));

 for(const c of [...server.rooms.values()][0].slots.filter(s=>s&&s.id===4))c.conn.close(1001,'test');check('a dropped player comes back by themselves',await until(pages[4],`m.status==='reconnecting'`,3000)&&await all('m.connected&&m.party()[4].connected'));
 await a.context().close();const rest=pages.slice(1);check('when the host disappears another player takes over',await until(rest[0],`m.role==='host'&&m.isAuthority`)&&await all(`m.connected&&m.party().filter(q=>q.host)[0].id===1`,rest));
 await mp(rest[0],`(c.state.money+=100,c.bus.emit('money',{delta:100,total:c.state.money,reason:'test'}))`);await mp(rest[2],`(c.state.money+=3,c.bus.emit('money',{delta:3,total:c.state.money,reason:'test'}))`);check('and the shared money carries on',await all('c.state.money===650',rest));
 for(const [i,p] of rest.entries()){const e=await p.evaluate(()=>__game.errors);if(e.length)check(`player ${i+2} has no game errors`,false,JSON.stringify(e))}
 await mp(rest[4],'m.leave()');check('leaving puts solo play back',await mp(rest[4],`m.status==='off'&&m.isAuthority&&!m.usingStandins&&!c.entities.get('st_clair')&&!c.entities.get('kelly')`));
}catch(e){check('playtest ran to the end',false,e.stack)}
await browser.close();await server.close();console.log(failed?failed+' failed':'all passed');process.exit(failed?1:0);
