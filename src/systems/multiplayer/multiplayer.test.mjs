// node --test src/systems/multiplayer/multiplayer.test.mjs
import test from 'node:test';import assert from 'node:assert/strict';import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import net from 'node:net';
import {startServer} from './server.mjs';import {createInterpolator,wrapAngle} from './interp.js';

const client=port=>new Promise((ok,fail)=>{const ws=new WebSocket(`ws://127.0.0.1:${port}/mp`),got=[],waiting=[];
 const c={ws,send:m=>ws.send(typeof m==='string'?m:JSON.stringify(m)),close:()=>ws.close(),closed:new Promise(r=>ws.onclose=r),
  next:()=>got.length?Promise.resolve(got.shift()):new Promise((r,no)=>{const t=setTimeout(()=>no(new Error('no message')),2000);waiting.push(m=>{clearTimeout(t);r(m)})}),
  quiet:async(ms=80)=>{await new Promise(r=>setTimeout(r,ms));return got.length===0}};
 ws.onmessage=e=>{const m=e.data[0]==='{'?JSON.parse(e.data):e.data;waiting.length?waiting.shift()(m):got.push(m)};ws.onopen=()=>ok(c);ws.onerror=fail});
const withServer=(opts,f)=>async()=>{const s=await startServer({port:0,...opts});try{await f(s)}finally{await s.close()}};
const CAST=['clyde','bonnie','dillinger','floyd','nelson','kelly','ma_barker'];
const until=async(c,f)=>{for(;;){const m=await c.next();if(f(m))return m}}; // skips messages that do not match
const rosterOf=(c,f)=>until(c,m=>m.t==='roster'&&f(m));
// n players in one room, each with a character
const party=async(s,n)=>{const all=[];let code;for(let i=0;i<n;i++){const c=await client(s.port);c.send(i?{t:'join',code:code.toLowerCase(),v:1,name:'P'+i}:{t:'host',v:1,name:'P0'});const room=await until(c,m=>m.t==='room');code=room.code;assert.equal(room.id,i);c.seat={code,token:room.token};c.send({t:'pick',character:CAST[i]});all.push(c)}
 for(const c of all)await rosterOf(c,m=>m.players.length===n&&m.players.every(p=>p.character));return{all,code}};

test('six players share a room and everyone hears everyone, marked with who spoke',withServer({},async s=>{const {all,code}=await party(s,6);assert.match(code,/^[A-Z]{5}$/);
 for(const c of all)c.send('P{"k":"hi"}');for(const [i,c] of all.entries()){const from=new Set();for(let n=0;n<5;n++){const m=await c.next();assert.equal(m.slice(2),'{"k":"hi"}');from.add(+m[1])}assert.deepEqual([...from].sort(),[0,1,2,3,4,5].filter(x=>x!==i))}
 all[2].send('T4{"k":"psst"}');assert.equal(await all[4].next(),'P2{"k":"psst"}');for(const i of [0,1,3,5])assert.ok(await all[i].quiet(20));
 const big='P'+'"'+'é'.repeat(20000)+'"';all[0].send(big);assert.equal(await all[1].next(),'P0'+big.slice(1))}));
test('a seventh player, a wrong code and an old version are refused',withServer({},async s=>{const {all,code}=await party(s,6);const c=await client(s.port);
 c.send({t:'join',code,v:1});assert.match((await c.next()).reason,/6 players/);c.send({t:'join',code:'ZZZZZ',v:1});assert.equal((await c.next()).t,'refused');
 all[5].send({t:'leave'});c.send({t:'join',code,v:0});assert.match((await c.next()).reason,/version/);c.send({t:'join',code,v:1});assert.equal((await until(c,m=>m.t==='room')).id,5)}));
test('no two players get the same character, and only the ten can be picked',withServer({},async s=>{const {all}=await party(s,2),[a,b]=all;
 b.send({t:'pick',character:'clyde'});assert.match((await until(b,m=>m.t==='denied')).reason,/Clyde Barrow is already taken/);
 b.send({t:'pick',character:'constructor'});b.send({t:'pick',character:'hamer'});b.send({t:'pick',character:'kelly'});assert.equal((await rosterOf(a,()=>true)).players[1].character,'kelly');
 a.send({t:'pick',character:'bonnie'});await rosterOf(b,m=>m.players[0].character==='bonnie')}));
test('names are cleaned',withServer({},async s=>{const c=await client(s.port);c.send({t:'host',v:1,name:'  A\u0000\u202Eb'+'x'.repeat(40)});assert.equal((await rosterOf(c,()=>true)).players[0].name,'Ab'+'x'.repeat(14))}));
test('guessing codes gets the connection closed',withServer({},async s=>{const c=await client(s.port);for(let i=0;i<8;i++)c.send({t:'join',code:'AAAA'+i,v:1});assert.equal((await c.closed).code,1008)}));
test('a player cannot forge server messages or another sender',withServer({},async s=>{const {all:[a,b]}=await party(s,2);a.send({t:'roster',host:1,players:[]});a.send({t:'closed'});a.send('P1{"k":"fake"}');assert.equal(await b.next(),'P01{"k":"fake"}');assert.ok(await b.quiet())}));
test('a dropped player keeps seat and character; a wrong token does not work',withServer({},async s=>{const {all:[a,b]}=await party(s,2);b.close();assert.equal((await rosterOf(a,m=>!m.players[1].on)).players[1].character,'bonnie');
 const thief=await client(s.port);thief.send({t:'resume',code:b.seat.code,token:'nope'});assert.equal((await thief.next()).t,'refused');
 const back=await client(s.port);back.send({t:'resume',...b.seat});assert.equal((await back.next()).resumed,true);assert.equal((await rosterOf(a,m=>m.players[1].on)).host,0)}));
test('when the host leaves someone else becomes host and the game goes on',withServer({},async s=>{const {all:[a,b,c]}=await party(s,3);a.send({t:'leave'});assert.equal((await rosterOf(c,m=>m.players.length===2)).host,1);
 b.send({t:'leave'});assert.equal((await rosterOf(c,m=>m.players.length===1)).host,2);c.send({t:'leave'});await c.quiet(40);assert.equal(s.rooms.size,0)}));
test('a host who only drops briefly stays host; a longer drop hands over, and they return as a guest',withServer({hostGraceMs:150},async s=>{const {all:[a,b]}=await party(s,2);
 a.close();await rosterOf(b,m=>!m.players[0].on);let back=await client(s.port);back.send({t:'resume',...a.seat});assert.equal((await rosterOf(b,m=>m.players[0].on)).host,0);await b.quiet(250);
 back.close();assert.equal((await rosterOf(b,m=>m.host===1)).players.length,2);back=await client(s.port);back.send({t:'resume',...a.seat});assert.equal((await rosterOf(b,m=>m.players[0].on)).host,1)}));
test('a seat is given up after the grace period',withServer({graceMs:60},async s=>{const a=await client(s.port);a.send({t:'host',v:1});await a.next();a.close();await new Promise(r=>setTimeout(r,200));assert.equal(s.rooms.size,0)}));
test('flooding and oversized messages close the connection',withServer({},async s=>{const a=await client(s.port);for(let i=0;i<200;i++)a.send('S{}');assert.equal((await a.closed).code,1008);
 const b=await client(s.port);b.send('P'+'x'.repeat(70000));assert.equal((await b.closed).code,1009)}));
test('files are served, and nothing outside the folder is',async()=>{const dir=fs.mkdtempSync(path.join(os.tmpdir(),'mp-')),root=path.join(dir,'site');fs.mkdirSync(root);fs.mkdirSync(root+'-private');fs.writeFileSync(path.join(root,'index.html'),'hello');fs.writeFileSync(path.join(root+'-private','s.txt'),'secret');
 const s=await startServer({port:0,root});try{assert.equal(await(await fetch(`http://127.0.0.1:${s.port}/`)).text(),'hello');
  for(const p of ['/../site-private/s.txt','/%2e%2e/site-private/s.txt','/..%2fsite-private/s.txt','/%']){ // raw socket: fetch would tidy the path
   const reply=await new Promise((ok,no)=>{let d='';const c=net.connect(s.port,'127.0.0.1',()=>c.write(`GET ${p} HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n`));c.on('data',x=>d+=x).on('end',()=>ok(d)).on('error',no)});assert.match(reply,/^HTTP\/1.1 40[04]/,p);assert.ok(!reply.includes('secret'))}
 }finally{await s.close();fs.rmSync(dir,{recursive:true})}});

test('movement is smooth despite uneven arrival',()=>{const i=createInterpolator({delay:120}),out={},jitter=[5,30,12,48,8,40,20,3,35,15];
 const arrive=[];for(let n=0;n<40;n++)arrive.push([n*66,n*66+1000+jitter[n%10]]);let k=0,last=null;
 for(let now=1000;now<3500;now+=16){while(k<40&&arrive[k][1]<=now){const t=arrive[k][0];i.push(t,t*.003,0,0,0,arrive[k][1]);k++}if(i.sample(now,out)&&now>1400){if(last!==null){const step=out.x-last;assert.ok(step>=.03&&step<=.07,`step ${step} at ${now}`)}last=out.x}else last=null}});
test('turning takes the short way round, teleports snap, and a silent partner stops',()=>{const i=createInterpolator({delay:0}),out={};i.push(0,0,0,0,3.1,0);i.push(100,1,0,0,-3.1,100);i.sample(50,out);assert.ok(Math.abs(Math.abs(out.h)-Math.PI)<.05);assert.ok(Math.abs(wrapAngle(7)-(7-2*Math.PI))<1e-9);
 i.push(200,500,0,0,0,200);i.sample(200,out);assert.equal(out.x,500);
 i.push(300,501,0,0,0,300);i.sample(5000,out);const x=out.x;i.sample(9000,out);assert.equal(out.x,x);assert.equal(out.speed,0);assert.equal(i.push(250,0,0,0,0,310),false)});
