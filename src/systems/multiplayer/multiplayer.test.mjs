// node --test src/systems/multiplayer/multiplayer.test.mjs
import test from 'node:test';import assert from 'node:assert/strict';import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import net from 'node:net';
import {startServer} from './server.mjs';import {createInterpolator,wrapAngle} from './interp.js';

const client=port=>new Promise((ok,fail)=>{const ws=new WebSocket(`ws://127.0.0.1:${port}/mp`),got=[],waiting=[];
 const c={ws,send:m=>ws.send(typeof m==='string'?m:JSON.stringify(m)),close:()=>ws.close(),closed:new Promise(r=>ws.onclose=r),
  next:()=>got.length?Promise.resolve(got.shift()):new Promise((r,no)=>{const t=setTimeout(()=>no(new Error('no message')),2000);waiting.push(m=>{clearTimeout(t);r(m)})}),
  quiet:async(ms=80)=>{await new Promise(r=>setTimeout(r,ms));return got.length===0}};
 ws.onmessage=e=>{const m=e.data[0]==='{'?JSON.parse(e.data):e.data;waiting.length?waiting.shift()(m):got.push(m)};ws.onopen=()=>ok(c);ws.onerror=fail});
const withServer=(opts,f)=>async()=>{const s=await startServer({port:0,...opts});try{await f(s)}finally{await s.close()}};
const pair=async s=>{const a=await client(s.port),b=await client(s.port);a.send({t:'host'});const room=await a.next();b.send({t:'join',code:room.code.toLowerCase()});const seat=await b.next();assert.equal(seat.role,'guest');
 assert.deepEqual([await a.next(),await b.next()],[{t:'peer',on:true},{t:'peer',on:true}]);return{a,b,room,seat}};

test('two players are paired and game messages pass both ways unchanged',withServer({},async s=>{const {a,b,room}=await pair(s);assert.match(room.code,/^[A-Z]{5}$/);
 a.send('P{"k":"x"}');assert.equal(await b.next(),'P{"k":"x"}');b.send('S{"t":1}');assert.equal(await a.next(),'S{"t":1}');
 const big='P'+'é'.repeat(20000);a.send(big);assert.equal(await b.next(),big)}));
test('a wrong code and a third player are refused',withServer({},async s=>{const {room}=await pair(s),c=await client(s.port);
 c.send({t:'join',code:'ZZZZZ'});assert.equal((await c.next()).t,'refused');c.send({t:'join',code:room.code});assert.match((await c.next()).reason,/two players/)}));
test('guessing codes gets the connection closed',withServer({},async s=>{const c=await client(s.port);for(let i=0;i<8;i++)c.send({t:'join',code:'AAAA'+i});assert.equal((await c.closed).code,1008)}));
test('a player cannot forge a server message to the other',withServer({},async s=>{const {a,b}=await pair(s);a.send({t:'closed',reason:'fake'});assert.ok(await b.quiet())}));
test('a dropped player gets the same seat back; a wrong token does not',withServer({},async s=>{const {a,b,seat}=await pair(s);b.close();assert.deepEqual(await a.next(),{t:'peer',on:false});
 const thief=await client(s.port);thief.send({t:'resume',code:seat.code,token:'nope'});assert.equal((await thief.next()).t,'refused');
 const back=await client(s.port);back.send({t:'resume',code:seat.code,token:seat.token});assert.equal((await back.next()).resumed,true);assert.deepEqual(await a.next(),{t:'peer',on:true})}));
test('the room closes for the guest when the host leaves, and reopens a seat when the guest leaves',withServer({},async s=>{const {a,b,room}=await pair(s);
 b.send({t:'leave'});assert.deepEqual(await a.next(),{t:'peer',on:false,left:true});const c=await client(s.port);c.send({t:'join',code:room.code});assert.equal((await c.next()).role,'guest');await c.next();
 a.send({t:'leave'});assert.equal((await c.next()).t,'closed');assert.equal(s.rooms.size,0)}));
test('a seat is given up after the grace period',withServer({graceMs:60},async s=>{const a=await client(s.port);a.send({t:'host'});await a.next();a.close();await new Promise(r=>setTimeout(r,200));assert.equal(s.rooms.size,0)}));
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
