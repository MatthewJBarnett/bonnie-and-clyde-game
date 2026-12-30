// Smooths the other player's movement. Snapshots arrive about 15 times a second with uneven delay, so they are played back
// slightly in the past, between the two that surround the playback time.
const TAU=Math.PI*2, SIZE=32;
export const wrapAngle=a=>{a=(a+Math.PI)%TAU;return(a<0?a+TAU:a)-Math.PI};
export function createInterpolator({delay=120,maxAhead=200,snapDistance=25}={}){
 const buf=Array.from({length:SIZE},()=>({t:0,x:0,y:0,z:0,h:0}));let count=0,head=0,offset=null;
 const at=i=>buf[(head-count+i+SIZE)%SIZE]; // 0 = oldest
 return{
  reset(){count=0;offset=null},
  get count(){return count},
  push(t,x,y,z,h,now){const last=count?at(count-1):null;if(last&&t<=last.t)return false;
   // The smallest (arrival - send) seen is the best guess of clock difference; let it creep up so a route change recovers.
   const d=now-t;offset=offset===null||d<offset?d:offset+Math.min(1,(d-offset)*.01);
   if(last&&Math.hypot(x-last.x,y-last.y,z-last.z)>snapDistance)count=0; // teleport: do not glide across the map
   const s=buf[head];s.t=t;s.x=x;s.y=y;s.z=z;s.h=h;head=(head+1)%SIZE;count=Math.min(SIZE,count+1);return true},
  // Writes {x,y,z,h,speed} into out. Returns false until something has arrived.
  sample(now,out){if(!count)return false;const t=now-offset-delay;let b=count-1;while(b>0&&at(b-1).t>=t)b--;
   if(count===1||t<=at(0).t){const s=t<=at(0).t?at(0):at(count-1);out.x=s.x;out.y=s.y;out.z=s.z;out.h=s.h;out.speed=0;return true}
   const p=at(b-1),q=at(b),span=q.t-p.t;const stale=t>q.t+maxAhead;const k=Math.min(t,q.t+maxAhead);const f=(k-p.t)/span;
   out.x=p.x+(q.x-p.x)*f;out.y=p.y+(q.y-p.y)*Math.min(1,f);out.z=p.z+(q.z-p.z)*f;out.h=wrapAngle(p.h+wrapAngle(q.h-p.h)*Math.min(1,f));
   out.speed=stale?0:Math.hypot(q.x-p.x,q.z-p.z)/span*1000;return true}}}
