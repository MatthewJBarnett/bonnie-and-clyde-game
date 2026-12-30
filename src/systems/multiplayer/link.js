// Connection to the relay in server.mjs. Survives short drops by resuming the same seat.
const RETRY=[500,1000,2000,3000,5000,5000,5000,5000,5000,5000];
export function relayUrl(){const q=new URLSearchParams(location.search).get('relay');if(q)return q;
 return location.protocol.replace('http','ws')+'//'+location.host+'/mp'}

// handlers: onRoom({code,role,resumed}) onPeer(on,left) onMessage(kind,data) onDrop() onEnd(reason)
export function createLink(url,handlers){
 let ws=null,seat=null,ended=false,attempt=0,timer=null,pending=null;
 const end=reason=>{if(ended)return;ended=true;clearTimeout(timer);const s=ws;ws=null;s?.close();if(pending){pending.fail(new Error(reason));pending=null}else handlers.onEnd(reason)};
 const connect=first=>{let s;try{s=new WebSocket(url)}catch{return end('That server address is not valid.')}ws=s;
  s.onopen=()=>s.send(JSON.stringify(seat?{t:'resume',...seat}:first));
  s.onmessage=e=>{if(s!==ws||typeof e.data!=='string')return;const k=e.data[0];
   if(k==='P'||k==='S'){let m;try{m=JSON.parse(e.data.slice(1))}catch{return}if(m&&typeof m==='object')handlers.onMessage(k,m);return}
   const m=JSON.parse(e.data);
   if(m.t==='room'){attempt=0;seat={code:m.code,token:m.token};handlers.onRoom(m);pending?.ok(m.code);pending=null}
   else if(m.t==='peer')handlers.onPeer(m.on,!!m.left);
   else if(m.t==='refused'||m.t==='closed')end(m.reason)};
  s.onclose=()=>{if(s!==ws||ended)return;ws=null;if(!seat)return end('Could not reach the multiplayer server.');
   if(attempt>=RETRY.length)return end('The connection was lost.');handlers.onDrop();timer=setTimeout(connect,RETRY[attempt++])}};
 return{
  open:first=>new Promise((ok,fail)=>{pending={ok,fail};connect(first)}),
  send(kind,data){if(ws?.readyState!==1||(kind==='S'&&ws.bufferedAmount>65536))return false;ws.send(kind+JSON.stringify(data));return true},
  leave(){if(ended)return;ended=true;clearTimeout(timer);pending=null;if(ws?.readyState===1)ws.send('{"t":"leave"}');ws?.close();ws=null}}}
