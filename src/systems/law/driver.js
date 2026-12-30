import {clamp,wrap,V,d2,rand} from './util.js';
// Pursuit driving. Long approaches use the vehicles system's road follower; within reach this takes the wheel: intercept, pull alongside,
// spin them out from the rear quarter, box them in, back out when stuck.
const O=V(),D=V(),G=V();
export function createDriver(S){
 const {ctx}=S,top={marshal:.8,deputy:.92,state:1.02,ranger:1.04,posse:.95,guard:1.1};
 const body=v=>v.data.body;
 const start=v=>{v.data.engineOn=true;const b=body(v);if(b){b.engineOn=true;b.wake?.()}};
 function road(u,to,speed,o={}){const v=u.car,W=u.drv;W.mode='road';const k=to.id||Math.round(to.x/12)+','+Math.round(to.z/12);if(W.goal===k&&v.data.ai&&Math.abs(W.speed-speed)<4)return;if(ctx.elapsed-(W.reT||-9)<.8&&v.data.ai)return;W.goal=k;W.speed=speed;W.reT=ctx.elapsed;S.cars.drive(v,{target:to,speed,aggressive:o.aggressive!==false,avoid:true,stop:!!o.stop,arrive:o.arrive??6})}
 const release=u=>{if(u.car.data.ai)S.cars.stop(u.car,true);u.drv.goal=null};
 function halt(u){const v=u.car,c=body(v)?.controls;if(v.data.ai)S.cars.stop(v,true);u.drv.goal=null;u.drv.mode='halt';if(c){c.throttle=0;c.steer=clamp(c.steer||0,-.5,.5);c.brake=1;c.handbrake=Math.abs(body(v).forwardSpeed||0)<4?1:0}}
 // Feelers for walls, trees and other cars. Returns a lateral push (+ = left) and a speed cap.
 function feel(u,h,sp,tcar){const W=u.drv,v=u.car,ph=ctx.sys.physics;if((W.f=(W.f||0)+1)%3)return;const L=7+sp*.95,half=v.data.halfExtents?.z||2;O.copy(v.pos);O.y+=.95;
  const ig=q=>q===v||q===tcar||q.kind==='pickup'||q.kind==='ped'&&(q.data?.lawKind||q.data?.vehicle||S.isOurs(q)),ray=(a,l)=>{D.set(Math.sin(h+a),0,Math.cos(h+a));const q=ph.raycast(O,D,l,{ignore:ig,terrain:false});return q?q.distance:l};
  const m=ray(0,L);W.cap=99;W.push=0;const l=ray(.30,L*.8),r=ray(-.30,L*.8);if(m<L*.98||l<L*.5||r<L*.5){const wl=ray(.75,9),wr=ray(-.75,9);W.push=clamp((l+wl*.8-r-wr*.8)/L*1.6,-1,1);if(Math.abs(W.push)<.25&&m<L*.9)W.push=(W.bias||=Math.random()<.5?1:-1)*.6;W.cap=Math.max(4,Math.sqrt(2*6.5*Math.max(0,m-half-1.2)))}else W.bias=0;
  // slope ahead we cannot climb, or deep water
  const w=ctx.sys.world,x=v.pos.x+Math.sin(h)*L*.8,z=v.pos.z+Math.cos(h)*L*.8,wy=w.waterAt?.(x,z);if(wy!=null&&w.heightAt(x,z)<wy-.55&&!(w.deckAt?.(x,z)!=null)){W.wet=(W.wet||0)+1;W.cap=Math.min(W.cap,7)}else W.wet=0}
 function steerTo(u,gx,gz,want,dt,o={}){const v=u.car,b=body(v),c=b.controls,W=u.drv,sp=b.forwardSpeed||0,as=Math.abs(sp),h=v.heading;let e=wrap(Math.atan2(gx-v.pos.x,gz-v.pos.z)-h);if(W.push)e=clamp(e+W.push*(.45+.5*(1-Math.min(1,as/25))),-2.6,2.6);
  if(W.rev>0){W.rev-=dt;c.throttle=-.85;c.brake=0;c.handbrake=0;c.steer=clamp(W.rs,-1,1);return}
  const L=clamp(5+as*.6,5,22),wb=2.75,lim=Math.min(.62,Math.atan(wb*.75*8.6/Math.max(1,sp*sp))+.13),delta=Math.atan(2*wb*Math.sin(clamp(e,-1.5,1.5))/L);c.steer=clamp(-delta/lim*(o.sharp||1.15),-1,1);
  want=Math.min(want,W.cap??99);if(Math.abs(e)>.5)want=Math.min(want,24-14*Math.min(1,Math.abs(e)-.5));if(Math.abs(e)>1.7)want=Math.min(want,8);c.handbrake=Math.abs(e)>1.15&&as>8&&as<21&&b.onGround!==false?1:0;
  const er=want-sp;c.throttle=er>0?clamp(.25+er*.28,0,1):0;c.brake=er<-1.5?clamp(-er*.14,0,1):0;if(c.handbrake)c.throttle=Math.min(c.throttle,.5);
  if(want>3&&as<1.1){if((W.stuck=(W.stuck||0)+dt)>1.3){W.stuck=0;W.rev=rand(.9,1.6);W.rs=Math.abs(e)>.15?Math.sign(e):Math.random()<.5?1:-1;W.jams=(W.jams||0)+1}}else W.stuck=0;if(as>7)W.jams=Math.max(0,(W.jams||0)-dt*.2)}
 // tactic slots are dealt out so they work together: 0 presses, 1 pulls alongside, 2 tries to get in front, the rest hang back.
 function pursue(u,s,dt){const v=u.car,b=body(v),W=u.drv,T=s.e.pos,tc=S.carOf(s.e),d=d2(v.pos,T),sp=b?.forwardSpeed||0;if(!b)return;start(v);const K=u.K;b.powerScale=(b.powerScale??1);
  const ts=tc?tc.vel.length():s.e.vel.length(),fast=ts>3.2;W.clear=(W.clear??0)-dt;
  if(W.direct?d>125||(W.jams||0)>2:!(d<78&&(W.jams||0)<1)){if(W.direct){W.direct=false;W.jams=Math.min(W.jams||0,1)}return road(u,tc||s.e,Math.min(34*top[u.kind],Math.max(18,ts+9)))}
  if(!W.direct&&d>26&&W.clear<=0){W.clear=.5;O.copy(v.pos);O.y+=1.2;G.set(T.x,T.y+1.1,T.z);if(ctx.sys.physics.lineOfSight(O,G,q=>true)===false)return road(u,tc||s.e,Math.min(34*top[u.kind],Math.max(18,ts+9)))}
  if(!W.direct){W.direct=true;release(u)}W.mode='direct';feel(u,v.heading,Math.abs(sp),tc);
  if(W.wet>2)return road(u,tc||s.e,22);
  const max=36*top[u.kind]*(S.heat<2?.85:1);
  if(!tc||!fast){// they stopped or are on foot: pull up short, slewed across the road
   const stop=K.armour?20:tc?11:15;if(d<stop+Math.abs(sp)*.55){halt(u);if(Math.abs(sp)>4)b.controls.steer=(u.id%2?1:-1)*.8;return}
   const a=headingFrom(T,v.pos)+(u.slot-1)*.35;return steerTo(u,T.x+Math.sin(a)*stop*.8,T.z+Math.cos(a)*stop*.8,Math.min(max,6+d*.55),dt)}
  const th=Math.atan2(tc.vel.x,tc.vel.z),fx=Math.sin(th),fz=Math.cos(th),rx=fz,rz=-fx,dx=v.pos.x-tc.pos.x,dz=v.pos.z-tc.pos.z,al=dx*fx+dz*fz,la=dx*rx+dz*rz,side=la>=0?1:-1;const bold=S.lethal||S.heat>=2.5;let gx,gz,want;W.cool=(W.cool||0)-dt;
  if(d>34){const lead=clamp(d/Math.max(12,Math.abs(sp)),0,1.7);gx=T.x+tc.vel.x*lead;gz=T.z+tc.vel.z*lead;want=Math.min(max,ts+4+d*.12)}
  else if(u.slot===1&&S.heat>=2){const f=S.heat>=3&&al>-3?5.5:.5;gx=T.x+rx*side*3.4+fx*(7+f);gz=T.z+rz*side*3.4+fz*(7+f);want=ts+(f-al)*.55+1.5}
  else if(u.slot===2&&S.heat>=3&&W.cool<=0){// get ahead, then shut the door
   if(al>7&&Math.abs(la)<3.2){gx=v.pos.x+fx*12;gz=v.pos.z+fz*12;want=ts*.45;W.block=(W.block||0)+dt;if(W.block>2.5){W.block=0;W.cool=7}}else{gx=T.x+rx*side*4+fx*18;gz=T.z+rz*side*4+fz*18;want=ts+8}}
  else if(u.slot===0&&bold&&W.cool<=0){// rear quarter: line up, then lean in
   const hit=K.armour||u.kind==='posse';if(hit){gx=T.x+tc.vel.x*.25;gz=T.z+tc.vel.z*.25;want=ts+9;if(d<4.6){W.cool=rand(3,5)}}
   else if(al>-5.2&&al<.5&&Math.abs(la)<4){gx=T.x-fx*1.2+fx*4;gz=T.z-fz*1.2+fz*4;want=ts+3.5;W.pit=(W.pit||0)+dt;if(W.pit>1.5){W.pit=0;W.cool=S.heat>=4?rand(3,5):rand(5,8)}}
   else{gx=T.x+rx*side*2.4+fx*3;gz=T.z+rz*side*2.4+fz*3;want=ts+6}}
  else{const back=9+u.slot*4.5;gx=T.x-fx*back*.35+rx*(u.slot%2?1.6:-1.6);gz=T.z-fz*back*.35+rz*(u.slot%2?1.6:-1.6);want=ts+(-al-back)*.55}
  steerTo(u,gx,gz,clamp(want,0,max),dt)}
 const headingFrom=(a,b)=>Math.atan2(b.x-a.x,b.z-a.z);
 // keep out of each other's boot
 function spacing(list){for(const u of list){if(!u.car||u.drv.mode!=='direct')continue;const b=body(u.car),c=b?.controls;if(!c||u.drv.rev>0)continue;const h=u.car.heading,s=Math.sin(h),k=Math.cos(h);for(const w of list){if(w===u||!w.car)continue;const dx=w.car.pos.x-u.car.pos.x,dz=w.car.pos.z-u.car.pos.z,z=dx*s+dz*k,x=dx*k-dz*s;if(z>0&&z<5+Math.abs(b.forwardSpeed)*.45&&Math.abs(x)<2.1){const rel=b.forwardSpeed-(w.car.vel.x*s+w.car.vel.z*k);if(rel>1){c.throttle=0;c.brake=clamp(rel*.12,0,1)}c.steer=clamp(c.steer+(x>=0?.35:-.35),-1,1)}}}}
 return{pursue,road,halt,release,steerTo,spacing}}
