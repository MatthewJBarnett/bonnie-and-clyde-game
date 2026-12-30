import {clamp,damp,V,wrap,dist2D,headingTo} from './util.js';
const door=V(),tmp=V();
// Getting in and out, driving, being driven.
export function createVehicles(S){
  const {ctx}=S,sys=()=>ctx.sys.vehicles;let steer=0,ai=null,sink=0,holdT=0,held=false;
  const half=v=>v.data?.body?.halfExtents||v.data?.halfExtents||{x:.85,y:.8,z:2.2};
  const seats=v=>v.data?.seats||(v.data.seats=[null,null]);
  const label=v=>v.data?.name||sys()?.models?.[v.data?.model]?.name||(v.data?.model||'car').replace(/_/g,' ').replace(/\b\w/g,m=>m.toUpperCase());
  const doorPos=(v,seat,out)=>{if(v.vis&&sys()?.seatPoint)return sys().seatPoint(v,seat,out);const he=half(v),side=seat%2?-1:1,lx=side*(he.x+.5),lz=seat>1?-.9:.05,s=Math.sin(v.heading),k=Math.cos(v.heading);return out.set(v.pos.x+lx*k+lz*s,v.pos.y,v.pos.z-lx*s+lz*k)};
  const nearest=(pos,r)=>{const v=sys()?.nearestEnterable?.(pos,r);if(v&&!v.removed&&v.alive!==false)return v;let b=null,bd=r;for(const e of ctx.entities.near(pos.x,pos.z,r+2,'vehicle')){if(!e.alive)continue;const he=half(e),dx=pos.x-e.pos.x,dz=pos.z-e.pos.z,s=Math.sin(e.heading),k=Math.cos(e.heading),lx=Math.max(0,Math.abs(dx*k-dz*s)-he.x),lz=Math.max(0,Math.abs(dx*s+dz*k)-he.z),d=Math.hypot(lx,lz);if(d<bd){bd=d;b=e}}return b};
  const speedOf=v=>v.data?.body?.forwardSpeed??Math.hypot(v.vel.x,v.vel.z);
  // Called for every entry, whoever caused it (player, partner AI, missions).
  function seated(c,v,seat){if(c.vehicle===v&&c.seat===seat)return;S.motor.leaveCover(c);c.mode='car';c.vehicle=v;c.seat=seat;c.crouch=false;c.vel.set(0,0,0);c.vy=0;c.tw=null;c.approach=null;if(c===S.active){S.cam.idle=9;S.cam.chase=null;S.cam.ease(.55);S.inter.clear()}}
  function left(c,v){if(!c.vehicle)return;const v0=c.vehicle;c.vehicle=null;c.mode='ground';c.seat=0;c.grounded=false;c.air=0;c.vy=0;c.heading=sys()?.exit?c.e.heading:v0.heading;c.pos.copy(c.e.pos);
    if(dist2D(c.pos,v0.pos)<half(v0).x+.2)c.pos.copy(freeSpot(v0,0,c));c.e.object3D=c.obj;if(!c.obj.parent||c.obj.parent===v0.object3D)ctx.scene.add(c.obj);c.obj.visible=true;c._hid=false;c.rig.stop?.('drive');c.rig.stop?.('sit');
    if(c===S.active){ai=null;S.cam.idle=0;S.cam.pitch=-.12;S.cam.pivot.y=-1e4;S.cam.ease(.5)}}
  function freeSpot(v,seat,c){for(const s of [seat,seat^1,seat+2]){doorPos(v,s,door);door.y=S.motor.ground(door.x,door.z,v.pos.y+1.2);tmp.copy(v.pos);tmp.y+=1;const e=tmp.clone();const to=door.clone();to.y+=1;if(ctx.sys.physics.lineOfSight?.(e,to,[c.e,v])!==false)return door.clone()}const p=v.pos.clone();p.y+=half(v).y*2+.4;return p}
  function enter(c,v,seat,instant){if(c.vehicle)exit(c);const D=v.data||(v.data={}),occ=seats(v)[seat]||(seat===0?D.driver:null);
    if(occ&&occ!==c.e&&occ.alive){const mate=S.charOf(occ);if(mate){const alt=freeSeat(v);if(alt<0)return false;seat=alt}else if(!sys()?.enter)jack(c,v,occ,seat)}
    let ok=true;if(sys()?.enter){const r=sys().enter(c.e,v,seat,instant?{instant:true}:undefined);ok=r!==false}else{seats(v)[seat]=c.e;if(seat===0)D.driver=c.e;c.rig.play?.(seat===0?'drive':'sit',{loop:true});ctx.bus.emit('vehicle:enter',{ped:c.e,vehicle:v,seat})}
    return ok}
  function jack(c,v,occ,seat){if(sys()?.exit)sys().exit(occ);else{seats(v)[seat]=null;if(v.data.driver===occ)v.data.driver=null;occ.pos.copy(doorPos(v,seat^1,door))}
    ctx.sys.npc?.setBehavior?.(occ,occ.faction==='police'||occ.faction==='ranger'?'hostile':'flee',{from:c.e});ctx.sys.law?.crime?.('carjack',{pos:c.pos.clone(),severity:1,victim:occ});ctx.bus.emit('player:carjack',{ped:c.e,victim:occ,vehicle:v});v.data.stolen=true}
  const freeSeat=(v,from=1)=>{const s=seats(v);const n=Math.max(2,s.length);for(let i=from;i<n;i++)if(!s[i])return i;return -1};
  function exit(c){const v=c.vehicle;if(!v)return;const sp=Math.abs(speedOf(v)),sd=c.seat,vx=v.vel.x,vz=v.vel.z;c.seatWas=sd;
    if(sys()?.exit)sys().exit(c.e);else{const s=seats(v);s[c.seat]=null;if(v.data.driver===c.e)v.data.driver=null;c.e.pos.copy(freeSpot(v,sd,c));ctx.bus.emit('vehicle:exit',{ped:c.e,vehicle:v})}
    if(c.vehicle)left(c,v);
    if(sp>5){c.vel.set(vx*.7,0,vz*.7);S.hurt(c,(sp-4)*1.5,'bail');c.stun=.5}}
  // Only without a vehicles system: keep the rig on its seat.
  function pose(c){const v=c.vehicle,o=v.object3D;if(!o)return;tmp.set(c.seat%2?-.36:.36,-.1,c.seat>1?-1:-.15);o.updateWorldMatrix(true,false);c.obj.position.copy(o.localToWorld(tmp));c.obj.quaternion.copy(o.quaternion)}
  const body=v=>v?.data?.body;
  function release(v){const b=body(v);if(b?.controls){b.controls.throttle=0;b.controls.steer=0;b.controls.brake=0;b.controls.handbrake=0}}

  function begin(c,v,seat,quick){if(!v)return;c.approach={v,seat,t:0,quick};S.motor.leaveCover(c)}
  // Walk to the door before getting in. Returns true while in control of the character's intent.
  function approachStep(c,dt){const a=c.approach;if(!a)return false;const v=a.v;a.t+=dt;if(v.removed||!v.alive||Math.abs(speedOf(v))>7&&a.t>.6){c.approach=null;return false}
    doorPos(v,a.seat,door);const other=doorPos(v,a.seat^1,tmp);let dd=dist2D(c.pos,door);const s=Math.sin(v.heading),k=Math.cos(v.heading),lx=(c.pos.x-v.pos.x)*k-(c.pos.z-v.pos.z)*s,side=a.seat%2?-1:1,he=half(v);
    if(lx*side<he.x*.4&&dist2D(c.pos,other)<dd&&dd>1.1){// on the wrong side: round the nearer end, or slide across if the seat is free
      const lz=(c.pos.x-v.pos.x)*s+(c.pos.z-v.pos.z)*k,ez=(lz>=0?1:-1)*(he.z+.75),clearEnd=Math.abs(lz)>he.z+.35,tx=clearEnd?side*(he.x+.6):Math.sign(lx||1)*(he.x+.6);door.set(v.pos.x+tx*k+ez*s,0,v.pos.z-tx*s+ez*k)}
    const I=c.in;I.aim=I.fire=false;I.crouch=false;I.sprint=c===S.active?ctx.input.isDown('sprint'):dd>6;I.x=door.x-c.pos.x;I.z=door.z-c.pos.z;const L=Math.hypot(I.x,I.z)||1;I.x/=L;I.z/=L;I.mag=dd>.7?1:.6;I.x*=I.mag;I.z*=I.mag;
    if(dd<.62||(a.t>(a.quick?1.6:4.5)&&dd<4)){c.approach=null;I.mag=0;if(!enter(c,v,a.seat))if(c===S.active)S.toast('Can\'t get in');return true}
    if(a.t>7)c.approach=null;return true}

  function press(c){if(c.vehicle){exit(c);return}
    if(c.approach){c.approach=null;return}const v=nearest(c.pos,4.6);if(!v)return;begin(c,v,0)}
  // axis() is normalised for walking; a car wants full lock and full throttle together
  const DA={x:0,y:0};function driveAxis(){const I=ctx.input;if(!S.canAct()){DA.x=DA.y=0;return DA}DA.x=clamp((I.isDown('right')?1:0)-(I.isDown('left')?1:0)+(I.virtual?.moveX||0),-1,1);DA.y=clamp((I.isDown('forward')?1:0)-(I.isDown('back')?1:0)+(I.virtual?.moveY||0),-1,1);return DA}
  function drive(c,dt){const v=c.vehicle,I=ctx.input,b=body(v);
    if(v.removed||v.alive===false){exit(c);if(c.vehicle)left(c,v);return}
    if(b?.submerged>.75||(!b&&(S.motor.water(v.pos.x,v.pos.z)??-1e9)>v.pos.y+1.3)){sink+=dt;if(sink>1.6){sink=0;exit(c);return}}else sink=0;
    if(c.seat!==0){steer=0;return}
    if(!b?.controls)return;const K=b.controls,ax=driveAxis(),sp=speedOf(v),av=Math.abs(sp);
    // keys are on/off, so ramp them; quicker to straighten than to turn, slower at speed
    const an=Math.abs(I.virtual?.moveX||0)>.05,rate=an?14:(ax.x===0||Math.sign(ax.x)!==Math.sign(steer)?7.5:4.6-clamp(av/16,0,1)*2.4);steer=damp(steer,ax.x,rate,dt);if(Math.abs(steer)<.004)steer=0;
    K.steer=steer;K.throttle=ax.y;K.brake=0;K.handbrake=S.canAct()&&I.isDown('handbrake')?1:0;if(ax.y<0&&sp>1.2){K.brake=-ax.y;K.throttle=0}else if(ax.y>0&&sp<-1.2){K.brake=ax.y;K.throttle=0}
    if(!S.canAct()&&!S.softControl){K.throttle=0;K.brake=av>.5?.6:0;K.steer=0}
    if(av>14&&b.onGround)S.train(c,'driving',dt*(av>24?.0014:.0006))}
  // Partner at the wheel while the player rides: route to the waypoint, or keep to the road.
  function chauffeur(p,dt){const v=p.vehicle;if(!v||p.seat!==0)return;const b=body(v),V_=sys(),way=ctx.sys.hud?.waypoint,heat=ctx.sys.law?.heat||0;
    if(S.order==='hold'){if(ai){V_?.aiStop?.(v);ai=null}if(b?.controls){b.controls.throttle=0;b.controls.brake=1}return}
    const w=way&&Number.isFinite(way.x)?way:way?.pos||S.driveTarget;if(ai&&ai.v===v&&(ai.t-=dt)>0&&!(dist2D(v.pos,ai.target)<16)&&(!w||ai.goal===w))return;
    if(w&&dist2D(v.pos,w)<18){if(ai?.arrived!==w){V_?.aiStop?.(v);S.bark(p,'arrive');ai={v,t:1e9,target:V(1e9,0,1e9),goal:w,arrived:w}}if(b?.controls){b.controls.throttle=0;b.controls.brake=1}return}
    let target;if(w)target=V(w.x,w.y||0,w.z);else{const r=ctx.sys.world.randomRoadPoint?.(v.pos.x+Math.sin(v.heading)*260,v.pos.z+Math.cos(v.heading)*260,220);target=(r?.point||V(v.pos.x+Math.sin(v.heading)*300,0,v.pos.z+Math.cos(v.heading)*300)).clone()}
    ai={v,t:w?20:45,target,goal:w||null};const speed=heat>=1?30:w?20:16;if(V_?.aiDrive)V_.aiDrive(v,{target,speed,aggressive:heat>=1,avoid:true});else simple(v,target,speed)}
  function simple(v,target,speed){const b=body(v);if(!b?.controls)return;const d=wrap(headingTo(v.pos,target)-v.heading);b.controls.steer=clamp(-d*1.6,-1,1);b.controls.throttle=b.forwardSpeed<speed?.7:0;b.controls.brake=0}
  function stopAI(){if(ai){sys()?.aiStop?.(ai.v);release(ai.v);ai=null}}
  ctx.bus.on('vehicle:enter',({ped,vehicle,seat})=>{const c=S.charOf(ped);if(c)seated(c,vehicle,seat??Math.max(0,seats(vehicle).indexOf(ped)))});
  ctx.bus.on('vehicle:exit',({ped,vehicle})=>{const c=S.charOf(ped);if(c)left(c,vehicle)});
  ctx.bus.on('vehicle:carjack',({ped,victim})=>{if(!S.charOf(ped)||!victim?.alive)return;const law=victim.faction==='police'||victim.faction==='ranger';if(law)S.attackers.set(victim.id,ctx.elapsed);const n=ctx.sys.npc;if(n?.setBehavior&&victim.data.behavior==='drive')n.setBehavior(victim,law?'hostile':'flee',{from:ped})});
  // hold F: get in as a passenger and let the other one drive
  function input(c,dt){const I=ctx.input;if(!S.canAct()||c.down){held=false;return}
    if(I.wasPressed('enter')){held=true;holdT=0;if(c.vehicle){held=false;press(c);return}if(c.approach){held=false;c.approach=null;return}if(I._any&&!I.isDown('enter')){held=false;press(c)}}
    if(held){holdT+=ctx.realDt||dt;if(holdT>.42&&c.mode!=='swim'){held=false;const v=nearest(c.pos,4.6);if(v){const s=freeSeat(v);begin(c,v,s<0?0:s);if(s>0){const p=S.partner;if(!p.down&&!p.vehicle){p.wantSeat=0}}}}else if(!I.isDown('enter')){held=false;press(c)}}}
  return{pose,nearest,enter,exit,begin,approachStep,input,drive,chauffeur,stopAI,freeSeat,doorPos,label,speedOf,release,seated,left,half}}
