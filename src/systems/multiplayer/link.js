// Connection to server.mjs. Survives short drops by taking the same seat again.
const RETRY=[500,1000,2000,3000,5000,5000,5000,5000,5000,5000,5000];
export function relayUrl(){const q=new URLSearchParams(location.search).get('relay');if(q)return q;
 return location.protocol.replace('http','ws')+'//'+location.host+'/mp'}

// handlers: onRoom({code,id,resumed}) onRoster({host,players}) onDenied(reason) onMessage(kind,from,data) onDrop() onEnd(reason)
export function createLink(url,handlers){
 let ws=null,seat=null,ended=false,attempt=0,timer=null,pending=null;
 const end=reason=>{if(ended)return;ended=true;clearTimeout(timer);const s=ws;ws=null;s?.close();if(pending){pending.fail(new Error(reason));pending=null}else handlers.onEnd(reason)};
 const connect=first=>{let s;try{s=new WebSocket(url)}catch{return end('That server address is not valid.')}ws=s;
  s.onopen=()=>s.send(JSON.stringify(seat?{t:'resume',...seat}:first));
  s.onmessage=e=>{if(s!==ws||typeof e.data!=='string')return;const k=e.data[0];let m;
   if(k==='P'||k==='S'){try{m=JSON.parse(e.data.slice(2))}catch{return}if(m&&typeof m==='object')handlers.onMessage(k,+e.data[1],m);return}
   m=JSON.parse(e.data);
   if(m.t==='room'){attempt=0;seat={code:m.code,token:m.token};handlers.onRoom(m);pending?.ok(m.code);pending=null}
   else if(m.t==='roster')handlers.onRoster(m);
   else if(m.t==='denied')handlers.onDenied(m.reason);
   else if(m.t==='refused')end(m.reason)};
  s.onclose=()=>{if(s!==ws||ended)return;ws=null;if(!seat)return end('Could not reach the multiplayer server.');
   if(attempt>=RETRY.length)return end('The connection was lost.');handlers.onDrop();timer=setTimeout(connect,RETRY[attempt++])}};
 const raw=text=>{if(ws?.readyState!==1)return false;ws.send(text);return true};
 return{
  open:first=>new Promise((ok,fail)=>{pending={ok,fail};connect(first)}),
  control:m=>raw(JSON.stringify(m)),
  all:data=>raw('P'+JSON.stringify(data)),
  to:(id,data)=>raw('T'+id+JSON.stringify(data)),
  snapshot:data=>ws?.bufferedAmount<65536&&raw('S'+JSON.stringify(data)),
  leave(){if(ended)return;ended=true;clearTimeout(timer);pending=null;raw('{"t":"leave"}');ws?.close();ws=null}}}
