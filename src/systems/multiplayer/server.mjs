// Two-player server: serves the built game and relays messages between the two players of a room. No dependencies.
//   node src/systems/multiplayer/server.mjs [--port=8080] [--host=127.0.0.1] [--no-build]
// --host=0.0.0.0 lets other computers connect. Behind an HTTPS proxy or tunnel the game uses wss automatically.
//
// Frames: text starting '{' is control JSON between client and server. 'P…' (reliable) and 'S…' (snapshot, may be
// dropped for a slow receiver) go to the other player untouched, so a player can never forge a server message.
import http from 'node:http';import fs from 'node:fs';import path from 'node:path';import {createHash,randomBytes,randomInt} from 'node:crypto';

const MAX_MESSAGE=64*1024, MAX_BACKLOG=256*1024, MAX_PER_SECOND=150, MAX_BAD_CODES=8, MAX_ROOMS=500;
const LETTERS='ABCDEFGHJKMNPQRSTUVWXYZ'; // no I, L or O: they are misread when a code is read aloud
const TYPES={'.html':'text/html; charset=utf-8','.js':'text/javascript; charset=utf-8','.json':'application/json','.png':'image/png','.jpg':'image/jpeg','.glb':'model/gltf-binary','.mp3':'audio/mpeg','.wasm':'application/wasm'};

function frame(op,data){const n=data.length;let h;
 if(n<126)h=Buffer.from([0x80|op,n]);
 else if(n<65536){h=Buffer.alloc(4);h[0]=0x80|op;h[1]=126;h.writeUInt16BE(n,2)}
 else{h=Buffer.alloc(10);h[0]=0x80|op;h[1]=127;h.writeBigUInt64BE(BigInt(n),2)}
 return Buffer.concat([h,data])}

// Minimal RFC 6455 server side of one connection.
function wrapSocket(socket,{onMessage,onClose}){
 let buf=Buffer.alloc(0),parts=[],size=0,open=true,alive=true;
 const finish=()=>{if(open){open=false;clearInterval(beat);onClose()}};
 const c={
  send(text,droppable){if(!open||(droppable&&socket.writableLength>MAX_BACKLOG))return;socket.write(frame(1,Buffer.from(text)));if(socket.writableLength>MAX_BACKLOG*8)socket.destroy()},
  close(code=1000,reason=''){if(!open)return;const b=Buffer.alloc(2);b.writeUInt16BE(code);socket.end(frame(8,Buffer.concat([b,Buffer.from(reason)])));finish()}};
 const beat=setInterval(()=>{if(!alive)return socket.destroy();alive=false;socket.write(frame(9,Buffer.alloc(0)))},15000);
 const read=()=>{while(open&&buf.length>=2){
   const fin=buf[0]&0x80,op=buf[0]&15,masked=buf[1]&0x80;let n=buf[1]&127,at=2;
   if(buf[0]&0x70||!masked)return c.close(1002,'protocol error');
   if(n===126){if(buf.length<4)return;n=buf.readUInt16BE(2);at=4}
   else if(n===127){if(buf.length<10)return;const big=buf.readBigUInt64BE(2);if(big>BigInt(MAX_MESSAGE))return c.close(1009,'too big');n=Number(big);at=10}
   if(op>=8&&(n>125||!fin))return c.close(1002,'protocol error');
   if(size+n>MAX_MESSAGE)return c.close(1009,'too big');
   if(buf.length<at+4+n)return;
   const mask=buf.subarray(at,at+4),data=Buffer.from(buf.subarray(at+4,at+4+n));for(let i=0;i<n;i++)data[i]^=mask[i&3];
   buf=buf.subarray(at+4+n);
   if(op===8)return c.close();
   if(op===9){socket.write(frame(10,data));continue}
   if(op===10)continue;
   if(op===1||op===0){if((op===0)!==(parts.length>0))return c.close(1002,'protocol error');
    parts.push(data);size+=n;if(fin){const text=Buffer.concat(parts).toString();parts=[];size=0;onMessage(text)}}
   else return c.close(1003,'text only')}};
 socket.setNoDelay(true);
 socket.on('data',d=>{alive=true;buf=buf.length?Buffer.concat([buf,d]):d;read()});
 socket.on('error',()=>{});socket.on('close',finish);
 return c}

export function startServer({port=8080,host='127.0.0.1',root,graceMs=45000}={}){
 const rooms=new Map(),conns=new Set();
 const tell=(slot,msg)=>slot?.conn?.send(JSON.stringify(msg));
 const newCode=()=>{let c;do{c=Array.from({length:5},()=>LETTERS[randomInt(LETTERS.length)]).join('')}while(rooms.has(c));return c};
 const seat=(room,i,conn)=>{const slot=room.slots[i]={token:randomBytes(16).toString('hex'),conn,timer:null};conn.room=room;conn.seat=i;return slot};
 const pair=room=>{const [a,b]=room.slots;if(a?.conn&&b?.conn){tell(a,{t:'peer',on:true});tell(b,{t:'peer',on:true})}};
 const vacate=(room,i)=>{const slot=room.slots[i];if(!slot)return;clearTimeout(slot.timer);room.slots[i]=null;if(slot.conn)slot.conn.room=null;
  if(i===0){const g=room.slots[1];if(g){tell(g,{t:'closed',reason:'The host left the game.'});clearTimeout(g.timer);if(g.conn)g.conn.room=null}rooms.delete(room.code)}
  else tell(room.slots[0],{t:'peer',on:false,left:true})};
 const control=(conn,m)=>{
  if(m.t==='leave'){if(conn.room)vacate(conn.room,conn.seat);return}
  if(conn.room)return;
  const refuse=reason=>{conn.send(JSON.stringify({t:'refused',reason}));if(++conn.bad>=MAX_BAD_CODES)conn.close(1008,'too many attempts')};
  if(m.t==='host'){if(rooms.size>=MAX_ROOMS)return refuse('This server is full.');
   const room={code:newCode(),slots:[null,null]};rooms.set(room.code,room);const s=seat(room,0,conn);tell(s,{t:'room',code:room.code,token:s.token,role:'host'});return}
  const room=rooms.get(String(m.code||'').toUpperCase());
  if(m.t==='join'){if(!room)return refuse('No game has that code.');if(room.slots[1])return refuse('That game already has two players.');
   const s=seat(room,1,conn);tell(s,{t:'room',code:room.code,token:s.token,role:'guest'});pair(room);return}
  if(m.t==='resume'){const i=room?room.slots.findIndex(s=>s&&s.token===m.token):-1;if(i<0)return refuse('That game has ended.');
   const slot=room.slots[i],old=slot.conn;clearTimeout(slot.timer);if(old){old.room=null;old.close(4000,'replaced')}
   slot.conn=conn;conn.room=room;conn.seat=i;tell(slot,{t:'room',code:room.code,token:slot.token,role:i?'guest':'host',resumed:true});pair(room)}};
 const message=(conn,text)=>{const now=Date.now();if(now-conn.since>1000){conn.since=now;conn.count=0}if(++conn.count>MAX_PER_SECOND)return conn.close(1008,'too many messages');
  const k=text[0];if(k==='P'||k==='S'){conn.room?.slots[1-conn.seat]?.conn?.send(text,k==='S');return}
  let m;try{m=JSON.parse(text)}catch{return conn.close(1007,'bad message')}if(m&&typeof m==='object')control(conn,m)};
 const closed=conn=>{conns.delete(conn);const room=conn.room;if(!room)return;const slot=room.slots[conn.seat];if(slot?.conn!==conn)return;
  slot.conn=null;tell(room.slots[1-conn.seat],{t:'peer',on:false});slot.timer=setTimeout(()=>vacate(room,conn.seat),graceMs);slot.timer.unref()};

 const base=root&&path.resolve(root);
 const server=http.createServer((q,s)=>{const no=code=>{s.writeHead(code);s.end()};if(!base)return no(404);if(q.method!=='GET'&&q.method!=='HEAD')return no(405);
  let f;try{f=path.join(base,decodeURIComponent(q.url.split('?')[0]).replace(/\/$/,'/index.html'))}catch{return no(400)}
  if(!f.startsWith(base+path.sep)||f.includes('\0'))return no(404);
  fs.stat(f,(e,st)=>{if(e||!st.isFile())return no(404);s.writeHead(200,{'content-type':TYPES[path.extname(f)]||'application/octet-stream','content-length':st.size,'cache-control':'no-cache'});
   if(q.method==='HEAD')return s.end();fs.createReadStream(f).on('error',()=>s.destroy()).pipe(s)})});
 server.on('upgrade',(q,socket,head)=>{const key=q.headers['sec-websocket-key'];
  if(q.url.split('?')[0]!=='/mp'||!key||q.headers['sec-websocket-version']!=='13'||(q.headers.upgrade||'').toLowerCase()!=='websocket')return socket.end('HTTP/1.1 400 Bad Request\r\nConnection: close\r\n\r\n');
  const accept=createHash('sha1').update(key+'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64');
  socket.write('HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: '+accept+'\r\n\r\n');
  const conn=wrapSocket(socket,{onMessage:t=>message(conn,t),onClose:()=>closed(conn)});
  Object.assign(conn,{room:null,seat:0,bad:0,count:0,since:Date.now()});conns.add(conn);if(head.length)socket.unshift(head)});
 return new Promise((ok,fail)=>{server.once('error',fail);server.listen(port,host,()=>ok({port:server.address().port,rooms,
  close:()=>new Promise(r=>{for(const c of [...conns])c.close(1001,'server stopping');server.close(()=>r());server.closeAllConnections?.()})}))})}

if(process.argv[1]===import.meta.filename){
 const a=Object.fromEntries(process.argv.slice(2).map(s=>{const[k,v]=s.replace(/^--/,'').split('=');return[k,v??true]}));
 const repo=path.resolve(import.meta.dirname,'../../..');
 if(!a['no-build']){fs.mkdirSync(path.join(repo,'src/content'),{recursive:true}); // git does not keep the empty folder
  const {build}=await import('../../../tools/build.mjs');const r=await build({minify:true});console.log('built systems:',r.ids.join(', '))}
 const host=a.host||'127.0.0.1',s=await startServer({port:+a.port||8080,host,root:path.join(repo,'dist')});
 console.log(`Open http://${host==='0.0.0.0'?'<this computer\'s address>':host}:${s.port} and press O to play with a friend.`)}
