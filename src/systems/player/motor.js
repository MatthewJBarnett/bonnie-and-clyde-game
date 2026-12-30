import * as THREE from 'three';
import {clamp,damp,dampAngle,approach,wrap,V,lerp,smooth,easeOut,finite} from './util.js';
// Moves one character. The active player and the partner AI both drive it through c.in, so both obey the same rules.
export const TUNE={walk:1.65,jog:3.7,sprint:6.5,crouch:1.75,crouchFast:2.9,aim:1.95,swim:1.55,swimFast:2.7,ladder:1.5,gravity:16,jump:5.5,radius:.34,stand:1.78,duck:1.12,step:.45,
  safeFall:8.6,swimDepth:1.32,float:1.38,coverReach:1.7,coverGap:.4};
const UP=V(0,1,0),DOWN=V(0,-1,0),d=V(),a=V(),b=V(),o=V(),prev=V(),q=V();
const capOpt={radius:TUNE.radius,height:TUNE.stand,stepHeight:TUNE.step,ignore:null},rayOpt={ignore:null,entities:false,statics:true,terrain:false},rayAll={ignore:null,entities:true,statics:true,terrain:false};
const SURF={mud:.78,water:.72,sand:.88,crop:.88,rock:.95};
export const newIntent=()=>({x:0,z:0,mag:0,sprint:false,crouch:false,aim:false,yaw:0,pitch:0,jump:false,fire:false,up:0});
export function createMotor(S){
  const {ctx}=S,phys=()=>ctx.sys.physics,world=()=>ctx.sys.world;
  const ray=(from,dir,max,c,ents)=>{const op=ents?rayAll:rayOpt;op.ignore=c?.e||null;return phys().raycast(from,dir,max,op)};
  const statics=h=>h&&(!h.entity||h.entity.kind==='vehicle'||h.entity.kind==='prop');
  const ground=(x,z,y)=>{const g=phys().groundAt(x,z,y);return Number.isFinite(g)?g:world().heightAt(x,z)};
  const water=(x,z)=>world().waterAt?.(x,z)??null;
  const sound=(n,c,v=.5)=>ctx.sys.audio?.play?.(n,{pos:c.pos,volume:v});

  function tween(c,{kind,to,peak,dur,heading,clip,then,style}){c.mode='tween';c.vel.set(0,0,0);c.vy=0;c.cover=null;c.tw={kind,from:c.pos.clone(),to:to.clone(),peak,t:0,dur,h0:c.heading,h1:heading??c.heading,then,style:style||'arc'};if(clip)c.rig.play?.(clip,{speed:.9/dur})}

  // Looks ahead of the character for something to go over or onto. Returns null or {kind,top,...}.
  function probeObstacle(c,dirX,dirZ,reach=.95){d.set(dirX,0,dirZ).normalize();let hit=null;
    for(const h of [.5,.95,1.5]){o.copy(c.pos);o.y+=h;const r=ray(o,d,reach+TUNE.radius,c,true);if(statics(r)&&r.normal&&Math.abs(r.normal.y)<.45&&(!hit||r.distance<hit.distance)){hit=r;hit._h=h}}
    if(!hit)return null;
    if(hit.tag==='ladder')return{kind:'ladder',hit};
    if(hit.entity?.kind==='vehicle')return vehicleSlide(c,hit);
    const nx=-d.x,nz=-d.z,p=hit.point,y0=c.pos.y;b.set(p.x-nx*.28,0,p.z-nz*.28);
    const top=ground(b.x,b.z,y0+2.75),h=top-y0;if(h<.42||h>2.62)return null;
    // headroom over the lip
    o.set(b.x,top+.12,b.z);if(ray(o,UP,1.05,c))return null;o.set(c.pos.x,y0+1.5,c.pos.z);if(h>1&&ray(o,UP,Math.max(.1,h-.1),c))return null;
    o.set(c.pos.x,top+.35,c.pos.z);if(ray(o,d,hit.distance+.55,c))return null;
    if(h<=1.3){for(const w of [.6,.95,1.4]){const x=p.x-nx*(w+.1),z=p.z-nz*(w+.1),g=ground(x,z,top+.3);if(g<top-.35){if(top-g>4.2)break;o.set(x,g+.9,z);if(ray(o,d,.4,c))break;return{kind:'vault',top,to:V(x,g,z),h}}}}
    return{kind:h<=1.3?'step':'climb',top,to:V(p.x-nx*.5,top,p.z-nz*.5),h}}
  function vehicleSlide(c,hit){const v=hit.entity,he=v.data?.body?.halfExtents||v.data?.halfExtents||{x:.9,y:.8,z:2.2};if(Math.abs(v.data?.body?.forwardSpeed||0)>2)return null;
    const s=Math.sin(v.heading),k=Math.cos(v.heading),lx=(c.pos.x-v.pos.x)*k-(c.pos.z-v.pos.z)*s,lz=(c.pos.x-v.pos.x)*s+(c.pos.z-v.pos.z)*k;
    if(Math.abs(lz)>he.z*.98||lz<he.z*.22&&lz>-he.z*.45)return null; // only bonnet and boot are low enough
    const tx=-Math.sign(lx||1)*(he.x+.62),to=V(v.pos.x+tx*k+lz*s,0,v.pos.z-tx*s+lz*k);to.y=ground(to.x,to.z,c.pos.y+1);if(Math.abs(to.y-c.pos.y)>.8)return null;
    o.copy(c.pos);o.y+=1.55;q.copy(to).sub(c.pos).setY(0);const L=q.length();if(ray(o,q.normalize(),L,c))return null;return{kind:'slide',top:v.pos.y+1.02,to,h:1}}
  function traverse(c,p){if(!p)return false;const h=Math.atan2(p.to?p.to.x-c.pos.x:0,p.to?p.to.z-c.pos.z:1);
    if(p.kind==='ladder'){c.mode='ladder';c.vel.set(0,0,0);c.vy=0;c.cover=null;const n=p.hit.normal;c.lad={nx:n.x,nz:n.z};c.pos.x=p.hit.point.x+n.x*.42;c.pos.z=p.hit.point.z+n.z*.42;c.heading=Math.atan2(-n.x,-n.z);c.rig.play?.('climb',{loop:true,speed:.8});return true}
    if(p.kind==='climb'){if(c.stamina<6)return false;spend(c,10);sound('grunt',c,.4);tween(c,{kind:'climb',to:p.to,peak:p.top,dur:.75+(p.h-1.3)*.38,heading:h,clip:'climb',style:'mantle'});return true}
    spend(c,4);const run=c.speed>4.5;tween(c,{kind:p.kind,to:p.to,peak:p.top+(p.kind==='step'?.05:.18),dur:(p.kind==='slide'?.68:p.kind==='step'?.42:.5)*(run?.85:1.08),heading:h,clip:'climb',then:()=>{if(run&&p.kind!=='step'){c.vel.set(Math.sin(h)*4.6,0,Math.cos(h)*4.6)}}});sound('cloth_move',c,.4);return true}
  function jump(c,free){if(c.mode==='cover'){const n=c.cover.n;const p=c.cover.low&&probeObstacle(c,-n.x,-n.z,1.1);if(p)return traverse(c,p);leaveCover(c);return false}
    if(c.mode==='ladder'){c.mode='ground';c.rig.stop?.('climb');c.vel.set(c.lad.nx*2.5,0,c.lad.nz*2.5);c.vy=1.5;c.grounded=false;c.coyote=0;return true}
    if(c.mode!=='ground')return false;const m=c.in.mag>.1,x=m?c.in.x:Math.sin(c.heading),z=m?c.in.z:Math.cos(c.heading);
    const p=probeObstacle(c,x,z,m?1.0+c.speed*.08:.8);if(p&&traverse(c,p))return true;if(free)return false;
    if(c.coyote<=0||c.stamina<5)return false;spend(c,7);c.vy=TUNE.jump;c.grounded=false;c.coyote=0;c.jumped=true;c.crouch=false;if(c.speed>1)c.vel.multiplyScalar(1.06);sound('jump',c,.3);return true}
  const spend=(c,n)=>{if(!c.freeStamina)c.stamina=Math.max(0,c.stamina-n);c.stWait=1};

  // ---- cover
  function findCover(c,prefX,prefZ,reach=TUNE.coverReach){let best=null,bs=-1e9;const base=Math.atan2(prefX,prefZ);
    for(let i=0;i<12;i++){const ang=base+i*Math.PI/6;d.set(Math.sin(ang),0,Math.cos(ang));o.copy(c.pos);o.y+=.5;const h=ray(o,d,reach+TUNE.radius,c,true);if(!statics(h)||!h.normal||Math.abs(h.normal.y)>.35||h.tag==='ladder')continue;
      if(h.entity&&(h.entity.kind==='prop'?(h.entity.height||1)<.8:Math.abs(h.entity.data?.body?.forwardSpeed||0)>1.5))continue;
      const s=Math.cos(wrap(ang-base))*.9-h.distance*.6;if(s>bs){bs=s;best={n:V(h.normal.x,0,h.normal.z).normalize(),p:h.point.clone(),entity:h.entity||null}}}
    return best}
  const wallAt=(c,x,y,z,n,len)=>{o.set(x,y,z);d.set(-n.x,0,-n.z);const h=ray(o,d,len,c,true);return statics(h)&&h.normal&&Math.abs(h.normal.y)<.45?h:null};
  function enterCover(c,f){if(!f)return false;const gap=TUNE.radius+.04;c.mode='cover';c.vel.set(0,0,0);c.vy=0;c.tw=null;
    c.cover={n:f.n,base:V(f.p.x+f.n.x*gap,c.pos.y,f.p.z+f.n.z*gap),low:false,side:1,edgeR:9,edgeL:9,pop:0,out:0,pull:0,entity:f.entity,move:0,check:0,age:0};scan(c);const cv=c.cover;cv.side=cv.edgeR<=cv.edgeL?1:-1;sound('cover',c,.4);return true}
  const tan=(c)=>{const n=c.cover.n;return a.set(n.z,0,-n.x)}; // screen-right for somebody facing the wall
  function scan(c){const cv=c.cover,n=cv.n,B=cv.base,t=tan(c),tx=t.x,tz=t.z;cv.low=!wallAt(c,B.x,c.pos.y+1.42,B.z,n,1.15);cv.edgeR=cv.edgeL=9;
    for(const w of [.3,.6,.95,1.3]){if(cv.edgeR>8&&!wallAt(c,B.x+tx*w,c.pos.y+.55,B.z+tz*w,n,1.15))cv.edgeR=w;if(cv.edgeL>8&&!wallAt(c,B.x-tx*w,c.pos.y+.55,B.z-tz*w,n,1.15))cv.edgeL=w}}
  function leaveCover(c){if(c.mode==='cover'){c.mode='ground';c.cover=null;c.grounded=true;c.coverT=.3}}
  function coverStep(c,dt){const cv=c.cover,I=c.in,n=cv.n;cv.age+=dt;if(cv.entity&&(cv.entity.removed||Math.abs(cv.entity.data?.body?.forwardSpeed||0)>1.5))return leaveCover(c);
    if((cv.check-=dt)<=0){cv.check=.15;if(!wallAt(c,cv.base.x,c.pos.y+.5,cv.base.z,n,1.3))return leaveCover(c);scan(c)}
    const shooting=I.aim||I.fire,t=tan(c),tx=t.x,tz=t.z,along=I.x*tx+I.z*tz,out=I.x*n.x+I.z*n.z;
    if(I.sprint&&I.mag>.3&&(out>.2||cv.age>.4)&&!shooting){leaveCover(c);return}
    cv.pull=!shooting&&out>.72?cv.pull+dt:0;if(cv.pull>.22){leaveCover(c);return}
    // slide along the wall, stopping at the corner
    let mv=0;if(!shooting&&Math.abs(along)>.25){const s=Math.sign(along);cv.side=s;const edge=s>0?cv.edgeR:cv.edgeL;if(edge>.3)mv=s*(cv.low?1.7:2.1)*Math.min(1,I.mag)}
    cv.move=damp(cv.move,mv,12,dt);if(Math.abs(cv.move)>.02){prev.copy(cv.base);d.set(tx*cv.move*dt,0,tz*cv.move*dt);setCap(c,cv.low);phys().moveCapsule(cv.base,d,capOpt);const h=wallAt(c,cv.base.x,c.pos.y+.5,cv.base.z,n,1.2);
      if(!h){cv.base.copy(prev);cv.move=0}else{q.set(h.normal.x,0,h.normal.z).normalize();if(q.dot(n)>.6)n.lerp(q,Math.min(1,dt*10)).normalize();const g=TUNE.radius+.04;cv.base.x=h.point.x+n.x*g;cv.base.z=h.point.z+n.z*g;cv.base.y=ground(cv.base.x,cv.base.z,c.pos.y+.6)}}
    // lean out while aiming: over the top, or round the nearer corner
    let step=0;const fx=Math.sin(I.yaw),fz=Math.cos(I.yaw),toWall=-(fx*n.x+fz*n.z);if(shooting&&toWall>-.2){if(!cv.low||(I.crouch&&Math.min(cv.edgeL,cv.edgeR)<1)){const look=fx*tx+fz*tz;let s=cv.edgeR<9&&cv.edgeL<9?(Math.abs(look)>.25?Math.sign(look):cv.edgeR<=cv.edgeL?1:-1):cv.edgeR<9?1:cv.edgeL<9?-1:0;if(s){cv.side=s;step=s*((s>0?cv.edgeR:cv.edgeL)+.34)}}cv.exposed=true}else cv.exposed=shooting;
    cv.pop=damp(cv.pop,shooting?1:0,13,dt);cv.out=damp(cv.out,step,12,dt);
    prev.copy(c.pos);q.set(cv.base.x+tx*cv.out,cv.base.y,cv.base.z+tz*cv.out);const k=1-Math.exp(-16*dt);c.pos.lerp(q,k);c.pos.y=damp(c.pos.y,ground(c.pos.x,c.pos.z,c.pos.y+.7),18,dt);
    c.speed=Math.hypot(c.pos.x-prev.x,c.pos.z-prev.z)/Math.max(dt,1e-3);c.crouch=cv.low&&!shooting||(cv.low&&I.crouch);
    const face=shooting?I.yaw:Math.abs(cv.move)>.25?Math.atan2(tx*cv.move,tz*cv.move):Math.atan2(cv.low?tx*cv.side*.8+n.x*.6:n.x,cv.low?tz*cv.side*.8+n.z*.6:n.z);c.heading=dampAngle(c.heading,face,shooting?18:10,dt);c.grounded=true}
  const setCap=(c,low)=>{capOpt.height=low?TUNE.duck:TUNE.stand;capOpt.ignore=c.e;capOpt.radius=TUNE.radius};

  function ladderStep(c,dt){const L=c.lad;const up=c.in.up;c.vy=up*TUNE.ladder;c.pos.y+=c.vy*dt;const g=ground(c.pos.x,c.pos.z,c.pos.y+.4);if(c.pos.y<=g&&up<0||c.pos.y<g-.1){c.pos.y=g;c.mode='ground';c.rig.stop?.('climb');c.grounded=true;return}
    o.copy(c.pos);o.y+=.25;d.set(-L.nx,0,-L.nz);if(!ray(o,d,1.1,c)){const x=c.pos.x-L.nx*.95,z=c.pos.z-L.nz*.95,t=ground(x,z,c.pos.y+1.4);c.rig.stop?.('climb');if(t>c.pos.y-.6)tween(c,{kind:'climb',to:V(x,t,z),peak:t+.05,dur:.6,clip:'climb',style:'mantle'});else c.mode='ground'}
    c.speed=Math.abs(c.vy)}

  function swimStep(c,dt,w){const I=c.in;c.crouch=false;const fast=I.sprint&&c.stamina>1,v=(fast?TUNE.swimFast:TUNE.swim)*I.mag;c.vel.x=damp(c.vel.x,I.x*v/(I.mag||1),3.5,dt);c.vel.z=damp(c.vel.z,I.z*v/(I.mag||1),3.5,dt);
    const g=world().heightAt(c.pos.x,c.pos.z),depth=w-g;if(I.crouch&&depth>2)c.dive=Math.min(c.dive+dt*1.6,Math.min(depth-1.5,6));else c.dive=Math.max(0,c.dive-dt*1.9);
    const under=c.dive>.45;c.breath=under?c.breath-dt/16:Math.min(1,c.breath+dt*.5);if(c.breath<=0){c.breath=0;S.hurt(c,9*dt,'drown')}
    if(fast&&I.mag>.2)spend(c,9*dt);else if(I.mag>.1)spend(c,.8*dt);if(c.stamina<=0&&!c.freeStamina){c.dive=Math.min(c.dive+dt,.5);S.hurt(c,2.5*dt,'drown')}
    const y=w-TUNE.float-c.dive+Math.sin(ctx.elapsed*1.7)*.035;d.set(c.vel.x*dt,(y-c.pos.y)*Math.min(1,dt*5),c.vel.z*dt);setCap(c,true);capOpt.stepHeight=.6;const r=phys().moveCapsule(c.pos,d,capOpt);capOpt.stepHeight=TUNE.step;
    c.speed=Math.hypot(c.vel.x,c.vel.z);if(c.speed>.3)c.heading=dampAngle(c.heading,Math.atan2(c.vel.x,c.vel.z),4,dt);
    if(r?.hitWall&&I.mag>.3&&c.dive<.2){c.climbT=(c.climbT||0)+dt;if(c.climbT>.3){c.climbT=0;const p=probeObstacle(c,I.x,I.z,1);if(p&&(p.kind==='climb'||p.kind==='step'))traverse(c,p)}}else c.climbT=0;
    c.splash-=dt*(1+c.speed);if(c.splash<=0&&I.mag>.1){c.splash=1.5;sound('swim',c,.35)}
    if(depth<TUNE.swimDepth-.12||c.pos.y>w-.6){c.mode='ground';c.dive=0;c.vy=0;c.grounded=true}}

  function groundStep(c,dt){const I=c.in,w=water(c.pos.x,c.pos.z);let k=1;c.coyote=c.grounded?.13:c.coyote-dt;
    const wade=w!=null?w-c.pos.y:0;if(w!=null&&wade>TUNE.swimDepth){c.mode='swim';c.dive=Math.max(0,-c.vy*.12);c.vy=0;c.breath=1;c.splash=0;c.crouch=false;ctx.bus.emit('player:splash',{ped:c.e});sound('splash',c,.8);return}
    c.wade=Math.max(0,wade);if(wade>.15)k*=lerp(1,.45,clamp(wade/1.2,0,1));k*=SURF[c.surface]||1;if(c.limp)k*=1-.35*c.limp;if(c.indoors)k*=.82;
    if(c.exhausted&&c.stamina>28)c.exhausted=false;
    if(I.crouch!==c.crouch){if(I.crouch)c.crouch=c.grounded;else{o.copy(c.pos);o.y+=.9;if(!ray(o,UP,.95,c))c.crouch=false}}
    const spr=I.sprint&&!I.aim&&I.mag>.5&&!c.exhausted&&c.limp<.7&&!(c.crouch&&I.crouch);c.sprint=spr;
    const top=I.aim?TUNE.aim:c.crouch?(I.sprint?TUNE.crouchFast:TUNE.crouch):spr?TUNE.sprint*(c.sprintMul||1):I.mag<.55?TUNE.walk*I.mag/.55:lerp(TUNE.walk,TUNE.jog,(I.mag-.55)/.45);
    if(spr&&c.speed>4.4){spend(c,(8.5-c.staminaSkill*.45)*dt);if(c.stamina<=0){c.exhausted=true;S.onExhausted?.(c)}}
    let tx=0,tz=0;if(I.mag>.04){tx=I.x/I.mag*top*k;tz=I.z/I.mag*top*k}
    // slopes: slower uphill, slide on cliffs
    const n=c.grounded&&c.onTerrain?world().normalAt?.(c.pos.x,c.pos.z):null;if(n&&n.y<.97){const up=-(tx*n.x+tz*n.z);if(up>0){const f=clamp(1-up*.09*(1-n.y)*4,.45,1);tx*=f;tz*=f}if(n.y<.62){const s=(.62-n.y)*22;tx=tx*.3+n.x*s;tz=tz*.3+n.z*s}}
    const acc=(c.grounded?(I.mag>.04?(spr?15:21):24):4.5)*dt,dx=tx-c.vel.x,dz=tz-c.vel.z,L=Math.hypot(dx,dz);if(L>0&&(c.grounded||I.mag>.04)){const s=Math.min(1,acc/L);c.vel.x+=dx*s;c.vel.z+=dz*s}
    if(I.aim||I.fire)c.heading=dampAngle(c.heading,I.yaw,I.aim?20:14,dt);else if(I.mag>.05&&c.grounded){const want=Math.atan2(I.x,I.z),dA=wrap(want-c.heading);c.lean=damp(c.lean,clamp(dA*.12*c.speed*.2,-.14,.14),6,dt);c.heading=dampAngle(c.heading,want,spr?8:12,dt)}
    c.lean=I.mag>.05?c.lean:damp(c.lean,0,8,dt);
    c.vy=c.grounded&&!c.jumped?-2.2:Math.max(-42,c.vy-TUNE.gravity*dt);
    prev.copy(c.pos);d.set(c.vel.x*dt,c.vy*dt,c.vel.z*dt);setCap(c,c.crouch);const r=phys().moveCapsule(c.pos,d,capOpt)||{grounded:true,groundY:c.pos.y};if(!finite(c.pos)){c.pos.copy(prev);c.vel.set(0,0,0);c.vy=0}
    let g=r.grounded;c.hitWall=!!r.hitWall;c.bumped=r.hitEntity||null;if(!g&&c.grounded&&c.vy<=0&&!c.jumped){const gy=r.groundY??ground(c.pos.x,c.pos.z,c.pos.y+.3);if(c.pos.y-gy<TUNE.step){c.pos.y=gy;g=true}}
    if(c.jumped&&c.vy<=0)c.jumped=false;if(c.jumped)g=false;c.surface=r.surface||world().surfaceAt?.(c.pos.x,c.pos.z)||'dirt';
    if(r.hitWall&&dt>0){const ax=(c.pos.x-prev.x)/dt,az=(c.pos.z-prev.z)/dt,s=Math.hypot(ax,az),v=Math.hypot(c.vel.x,c.vel.z);if(s<v*.85){c.vel.x=lerp(c.vel.x,ax,.7);c.vel.z=lerp(c.vel.z,az,.7)}
      if(r.hitEntity?.kind==='ped'&&v>5)ctx.bus.emit('player:shove',{ped:r.hitEntity,by:c.e,speed:v})}
    if(g){if(!c.grounded&&c.air>.12)land(c,-c.vy);c.air=0;c.vy=0}else c.air+=dt;c.grounded=g;c.speed=Math.hypot(c.vel.x,c.vel.z);
    if((c._ot=(c._ot||0)-dt)<0){c._ot=.2;c.onTerrain=Math.abs(c.pos.y-world().heightAt(c.pos.x,c.pos.z))<.12}
    // ran into something low: hop up on it without a key press while sprinting
    if(r.hitWall&&g&&spr&&c.auto!==false){c.push=(c.push||0)+dt;if(c.push>.1){c.push=0;const p=probeObstacle(c,I.x,I.z,.7);if(p&&(p.kind==='vault'||p.kind==='step')&&p.h<1.2)traverse(c,p)}}else c.push=0;
    const floor=world().heightAt(c.pos.x,c.pos.z);if(c.pos.y<floor-6){c.pos.y=ground(c.pos.x,c.pos.z,floor+2);c.vy=0}}
  function land(c,v){const roll=c.in.mag>.4&&c.speed>3;if(v>4)sound('land',c,clamp(v/14,.2,1));if(v>6)S.onLand?.(c,v);if(v>TUNE.safeFall){const n=Math.pow(v-TUNE.safeFall,1.55)*5.2*(roll?.65:1);S.hurt(c,n,'fall');c.vel.multiplyScalar(roll?.7:.15);if(n>25)c.stun=.6;else if(n>4)c.stun=.25}}
  function tweenStep(c,dt){const T=c.tw;T.t+=dt/T.dur;const t=Math.min(1,T.t);let kx,y;
    if(T.style==='mantle'){const u=clamp(t/.62,0,1),f=clamp((t-.5)/.5,0,1);kx=smooth(f);y=lerp(T.from.y,T.to.y,easeOut(u)*.93+.07*f)}
    else{kx=t;const top=T.peak;y=t<.45?lerp(T.from.y,top,easeOut(t/.45)):lerp(top,T.to.y,Math.pow((t-.45)/.55,1.8))}
    c.pos.set(lerp(T.from.x,T.to.x,kx),y,lerp(T.from.z,T.to.z,kx));c.heading=dampAngle(c.heading,T.h1,16,dt);c.speed=T.style==='mantle'?0:3.5;
    if(t>=1){c.mode='ground';c.tw=null;c.grounded=true;c.air=0;c.vy=0;c.coyote=.1;T.then?.()}}

  return{ground,water,ray,findCover,enterCover,leaveCover,jump,probeObstacle,traverse,
    canCover:c=>c.mode==='ground'&&c.grounded&&!c.down,
    update(c,dt){if(dt<=0)return;
      c.stWait-=dt;if(c.stWait<=0&&!c.sprint)c.stamina=Math.min(c.staminaMax,c.stamina+dt*(15+c.staminaSkill)*(c.speed<.3?1.4:1));c.coverT=Math.max(0,(c.coverT||0)-dt);
      if(c.mode==='car'||c.mode==='held'){c.speed=0;c.sprint=false;return}
      if(c.stun>0||c.down){c.stun-=dt;c.in.mag=0;c.in.x=c.in.z=0;c.in.aim=c.in.fire=false;if(c.down&&(c.mode==='cover'||c.mode==='ladder'))c.mode='ground'}
      if(dt>.05)dt=.05;
      if(c.mode==='tween')tweenStep(c,dt);else if(c.mode==='ladder')ladderStep(c,dt);else if(c.mode==='cover')coverStep(c,dt);
      else if(c.mode==='swim'){const w=water(c.pos.x,c.pos.z);if(w==null){c.mode='ground';c.grounded=false}else swimStep(c,dt,w)}else groundStep(c,dt)},
    animate(c,dt,camDist){const r=c.rig,M=c.motion,fwd=c.vel.x*Math.sin(c.heading)+c.vel.z*Math.cos(c.heading),right=-c.vel.x*Math.cos(c.heading)+c.vel.z*Math.sin(c.heading);
      if(c.mode==='cover'){M.speed=c.speed;M.strafe=0}else if(c.mode==='swim'){M.speed=c.speed;M.strafe=0}else if(c.mode==='ground'){M.speed=c.hitWall&&c.speed<.4?0:fwd;M.strafe=right}else{M.speed=c.mode==='tween'?c.speed:0;M.strafe=0}
      if(Math.abs(M.speed)<.05)M.speed=0;if(Math.abs(M.strafe)<.05)M.strafe=0;
      const aim=(c.in.aim||c.in.fire)&&!c.down&&c.mode!=='swim'&&c.mode!=='ladder'&&c.mode!=='tween';M.crouch=c.crouch;M.aim=aim;M.aimPitch=aim?c.in.pitch:0;M.air=c.mode==='ground'&&!c.grounded&&c.air>.14;M.swim=c.mode==='swim';M.limp=c.limp;
      r.setMotion?.(M);const ob=c.obj;if(ob&&c.mode!=='car'){ob.position.copy(c.pos);ob.rotation.set(0,c.heading,-c.lean*clamp(c.speed/6,0,1),'YXZ')}c.e.heading=c.heading;c.e.vel.set(c.vel.x,c.vy,c.vel.z);c.e.height=c.crouch?1.2:1.8;
      r.update?.(dt,camDist)}}}
