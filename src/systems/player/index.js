import {clamp,damp,dampAngle,V,wrap,dist2D} from './util.js';
import {createMotor,newIntent,TUNE} from './motor.js';
import {createCamera,CAM} from './camera.js';
import {createAim} from './aim.js';
import {createVehicles} from './vehicle.js';
import {createPartner} from './partner.js';
import {createInteractions} from './interact.js';
import {createLife} from './life.js';
import {createSpecial} from './special.js';
import {BARKS} from './barks.js';
import {fallbackRig} from './fallbackRig.js';
const NAME={clyde:'Clyde Barrow',bonnie:'Bonnie Parker'},FIST=new Set(['fists','knife','bat',null,undefined]);
const FOOT_CAMS=[['third',1],['third',1.45],['first',1]],CAR_CAMS=[['third',1],['third',1.4],['hood',1],['first',1],['cinematic',1]];
const EXTRA_BINDINGS={special:['CapsLock','KeyY','Mouse1']};
function setup(ctx){
  for(const k in EXTRA_BINDINGS)ctx.input.bindings[k]??=[...EXTRA_BINDINGS[k]];
  const S={ctx,chars:{},active:null,partner:null,control:true,order:'follow',attackers:new Map(),indoors:false,masked:false,far:false,dt:0,gamepad:false,godMode:false,driveTarget:null};
  S.flags=()=>ctx.state.flags.player||(ctx.state.flags.player={});
  S.setting=(k,d)=>{const v=ctx.sys.profile?.settings?.[k]??ctx.state.settings?.[k];return v==null?d:typeof v==='boolean'?+v:Number.isFinite(+v)?+v:d};
  S.keyName=a=>{const b=ctx.input.bindings[a]?.[0]||'';return b.replace(/^Key|^Digit/,'').replace('Mouse0','LMB').replace('Mouse2','RMB').replace('ShiftLeft','Shift').replace('Escape','Esc')};
  S.charOf=e=>e&&(S.chars[e.id]?.e===e?S.chars[e.id]:null);
  S.canAct=()=>S.control&&ctx.input.context==='game'&&!S.far&&!S.life.active&&!(S.cam.lock&&S.cam.lock.freeze!==false);
  S.toast=t=>{if(ctx.sys.hud?.toast)ctx.sys.hud.toast(t,{time:3})};
  S.say=(who,text)=>{const d=ctx.sys.audio?.say?.(who,text);ctx.sys.hud?.subtitle?.(who,text,Number.isFinite(d)?d+.6:2.6)};
  let barkAt=-1e9;const last={};
  S.bark=(c,ev)=>{if(!c||c.down)return;const quiet=ev==='idle'||ev==='drive_idle';if(ctx.elapsed-barkAt<(quiet?20:3.5)||ctx.input.context==='cutscene'||S.life?.active)return;const own=BARKS[c.id]?.[ev]||[],ext=[];for(const b of ctx.content.dialogue_barks||[])if(b&&b.role===c.id&&b.event===ev&&b.lines)ext.push(...b.lines);const L=own.concat(ext);if(!L.length)return;let i=Math.floor(Math.random()*L.length);if(L[i]===last[c.id])i=(i+1)%L.length;last[c.id]=L[i];barkAt=ctx.elapsed;S.say(c.id,L[i])};
  S.train=(c,k,n)=>{const st=ctx.state.player.stats[c.id];if(!st)return;const a=st[k]||0,b=Math.min(10,a+n/(1+a*.35));st[k]=b;if(Math.floor(b)>Math.floor(a)){S.toast(`${NAME[c.id].split(' ')[0]}: ${k} ${Math.floor(b)}`);ctx.bus.emit('player:skill',{id:c.id,skill:k,level:Math.floor(b)})}};
  const weaponOf=c=>c===S.active?(ctx.state.equipped??c.e.data.weapon):(c.e.data.weapon||'revolver');
  S.hasGun=c=>!FIST.has(weaponOf(c));
  S.onLand=(c,v)=>{if(c===S.active){S.cam.pivot.y-=clamp(v*.02,0,.35);if(v>8)S.cam.shake(clamp((v-6)*.05,0,.6))}};
  S.onExhausted=c=>{if(c===S.active)ctx.sys.audio?.play?.('breath',{pos:c.pos,volume:.5});S.train(c,'stamina',.03)};
  S.motor=createMotor(S);S.cam=createCamera(S);S.special={on:false};S.life=createLife(S);S.aim=createAim(S);S.veh=createVehicles(S);S.ai=createPartner(S);S.inter=createInteractions(S);S.special=createSpecial(S);
  function make(id){let rig=null;const outfit=ctx.state.player.outfit?.[id];try{rig=ctx.sys.characters?.create?.({preset:id,outfit:outfit==='default'?undefined:outfit})}catch(e){ctx.reportError('player:rig',e)}if(!rig?.object3D)rig=fallbackRig(id);
    const e=ctx.entities.add({id,kind:'ped',tags:['player'],faction:'player',radius:TUNE.radius,height:1.8,health:ctx.state.player.health?.[id]??100,maxHealth:100,object3D:rig.object3D,data:{rig,preset:id,role:id,name:NAME[id],gender:id==='bonnie'?'f':'m',weapon:'revolver',behavior:'scripted'}});e.rig=rig;
    const c={id,e,rig,obj:rig.object3D,pos:e.pos,vel:V(),vy:0,heading:0,mode:'ground',grounded:true,air:0,coyote:0,crouch:false,speed:0,lean:0,stamina:100,staminaMax:100,staminaSkill:2,stWait:0,limp:0,breath:1,dive:0,splash:0,stun:0,down:false,bleed:1,hurtT:99,in:newIntent(),motion:{speed:0,strafe:0,crouch:false,aim:false,aimPitch:0,air:false,swim:false,limp:0},vehicle:null,seat:0,approach:null,surface:'dirt',face:null,_side:-1};
    e.onDamage=(n,info)=>S.life.onDamage(c,n,info||{});if(!c.obj.parent)ctx.scene.add(c.obj);S.chars[id]=c;return c}
  S.make=make;
  const retag=()=>{const a=S.active.e,p=S.partner.e;a.tags.add('player');a.tags.delete('partner');p.tags.add('partner');p.tags.delete('player')};
  S.setActive=id=>{S.active=S.chars[id];S.partner=S.chars[id==='clyde'?'bonnie':'clyde'];ctx.state.player.active=id;retag()};
  S.sync=()=>{const p=ctx.state.player,a=S.active;p.pos={x:+a.pos.x.toFixed(2),y:+a.pos.y.toFixed(2),z:+a.pos.z.toFixed(2)};p.heading=+a.heading.toFixed(3);for(const k in S.chars)p.health[k]=Math.max(1,Math.round(S.chars[k].e.health));const f=S.flags(),b=S.partner;f.partnerPos={x:+b.pos.x.toFixed(1),z:+b.pos.z.toFixed(1)};f.order=S.order;f.partnerWeapon=b.e.data.weapon};
  const stream=p=>{const w=ctx.sys.world;if(w?.streamCenter?.isVector3)w.streamCenter.copy(p);else if(typeof w?.setStreamCenter==='function')w.setStreamCenter(p)};
  S.teleport=(x,z,heading,opts={})=>{if(typeof x==='string'){const p=ctx.sys.world.spawnPoint(x);opts=typeof z==='object'&&z||opts;x=p.x;z=p.z}if(!Number.isFinite(x)||!Number.isFinite(z))return;const a=S.active,b=S.partner;if(S.life.active&&!opts.internal)S.life.cancel();
    const h=heading??a.heading;let v=a.vehicle;const probe=V(x,0,z);stream(probe);const gy=(X,Z)=>S.motor.ground(X,Z,opts.y!=null?opts.y+1:ctx.sys.world.heightAt(X,Z)+1.6);
    if(v&&opts.keepVehicle){const y=gy(x,z);if(v.data?.body?.setPose)v.data.body.setPose(V(x,y+.1,z),h);else{v.pos.set(x,y,z);v.heading=h}}
    else{for(const c of S.remote?[a]:[a,b])if(c.vehicle)S.veh.exit(c);if(a.vehicle)S.veh.left(a,a.vehicle);
      const put=(c,X,Z)=>{c.approach=null;c.tw=null;c.cover=null;c.mode='ground';c.vel.set(0,0,0);c.vy=0;c.air=0;c.grounded=true;c.stun=0;c.heading=h;c.pos.set(X,gy(X,Z),Z);c.obj.position.copy(c.pos);c.obj.rotation.set(0,h,0)};put(a,x,z);
      if(!S.remote&&opts.partner!==false&&!(b.scripted&&opts.partner!==true)){let s=1;const px=x+Math.cos(h)*1.7-Math.sin(h)*.3,pz=z-Math.sin(h)*1.7-Math.cos(h)*.3;const y=S.motor.ground(px,pz,a.pos.y+1.2);if(Math.abs(y-a.pos.y)>1.1)s=-1;put(b,x+Math.cos(h)*1.7*s-Math.sin(h)*.3,z-Math.sin(h)*1.7*s-Math.cos(h)*.3)}}
    S.ai.reset();S.cam.sweep=null;S.far=false;S.cam.snap(h);S.cam.chase=null;S.cam.pitch=-.12;S.aim.zoom=false;ctx.bus.emit('player:teleport',{x,z});S.sync()};
  let cool=0;
  S.switchTo=(id,o={})=>{id=id||(S.active.id==='clyde'?'bonnie':'clyde');if(!S.chars[id])return false;if(id===S.active.id)return true;const to=S.chars[id];if(to.down&&!o.force)return false;if(S.life.active)return false;
    S.special.stop();const was=S.active;was.in=newIntent();was.approach=null;to.in=newIntent();to.approach=null;to.scripted=false;S.setActive(id);S.aim.zoom=false;S.aim.hip=0;S.aim.target=null;S.inter.clear();const D=dist2D(was.pos,to.pos);S.order=D>70?'hold':'follow';S.ai.reset();S.ai.setOrder(S.order);if(to.vehicle&&to.seat===0)S.veh.stopAI();
    ctx.state.equipped=ctx.state.equipped??'revolver';ctx.bus.emit('player:switched',{active:id,previous:was.id});stream(to.pos);
    if(o.instant||ctx.input.context==='cutscene'){S.cam.snap(to.vehicle?to.vehicle.heading:to.heading)}
    else{const yaw=S.cam.yaw;S.far=S.cam.startSweep(to,()=>{S.far=false;ctx.bus.emit('player:switchEnd',{active:id})});S.cam.pivot.y=-1e4;S.cam.chase=null;if(S.far){S.cam.yaw=to.vehicle?to.vehicle.heading:to.heading;S.cam.pitch=-.12}else S.cam.yaw=yaw;ctx.sys.audio?.play?.('whoosh',{volume:.6});if(!S.far)S.bark(to,'switch')}
    cool=.35;S.masked=!!to.masked;return true};
  S.setOrder=k=>{if(!['follow','hold','drive','cover'].includes(k))return false;S.order=k==='drive'?'follow':k;S.ai.setOrder(k);S.bark(S.partner,k);ctx.bus.emit('player:order',{order:k});return true};

  // ---- per-frame
  const cyc={foot:0,car:0};let orderHeld=-1,stepAcc=0,syncT=0,regT=0;
  const setCam=(m,zoom)=>{const R=S.cam;if(!['third','first','hood','cinematic'].includes(m))m='third';const ci=CAR_CAMS.findIndex(q=>q[0]===m);cyc.car=Math.max(0,ci);if(m!=='hood')cyc.foot=m==='first'?2:0;R.footMode=m==='hood'?'third':m;R.carMode=m;R.zoom=zoom||1;R.cineT=0;R.ease(.35);R.mode=S.active.vehicle?R.carMode:R.footMode};
  S.cam.footMode=S.cam.carMode='third';S.cam.footZoom=S.cam.carZoom=1;S.setCamera=setCam;
  function cycleCam(){const R=S.cam,car=!!S.active.vehicle,L=car?CAR_CAMS:FOOT_CAMS,k=car?'car':'foot';cyc[k]=(cyc[k]+1)%L.length;const[m,z]=L[cyc[k]];if(car){R.carMode=m;R.carZoom=z}else{R.footMode=m;R.footZoom=z}R.zoom=z;R.cineT=0;R.ease(.3)}
  function intent(c){const I=ctx.input,N=c.in,R=S.cam;N.jump=false;if(!S.canAct()||c.down){N.x=N.z=N.mag=0;N.sprint=N.aim=N.fire=false;N.up=0;if(!c.face)N.yaw=c.heading;return}
    const a=I.axis(),s=Math.sin(R.yaw),k=Math.cos(R.yaw),m=Math.min(1,Math.hypot(a.x,a.y));N.x=s*a.y-k*a.x;N.z=k*a.y+s*a.x;N.mag=m;N.up=a.y;N.sprint=I.isDown('sprint');N.yaw=R.yaw;N.pitch=R.pitch;
    if(m>.05){c.face=null;if(c.approach&&c.approach.t>.25)c.approach=null}
    if(I.wasPressed('crouch')){if(c.mode==='swim'){}else c.wantCrouch=!c.crouch}N.crouch=c.mode==='swim'?I.isDown('crouch'):!!c.wantCrouch;
    N.aim=S.aim.zoom;N.fire=S.aim.hip>0;
    if(I.wasPressed('jump')){if(c.wantCrouch&&c.mode==='ground'){c.wantCrouch=false}S.motor.jump(c)}
    if(I.wasPressed('cover')){if(c.mode==='cover')S.motor.leaveCover(c);else if(S.motor.canCover(c)){const f=m>.2?S.motor.findCover(c,N.x,N.z,2.1):S.motor.findCover(c,s,k,2.1);if(f){S.motor.enterCover(c,f);c.wantCrouch=false}else if(c.grounded&&m>.2)c.wantCrouch=true}}}
  function hotkeys(rdt){const I=ctx.input;cool-=rdt;S.cam.lookBack=false;if(ctx.input.context!=='game')return;
    if(I.wasPressed('switchChar')&&cool<=0&&S.control&&!S.far&&!S.remote){if(!S.switchTo())S.toast(`${NAME[S.partner.id].split(' ')[0]} is in no state for that`)}
    if(!S.canAct())return;if(I.wasPressed('camera'))cycleCam();if(S.aim.zoom){if(I.wasPressed('lookBack'))S.cam.side*=-1}else S.cam.lookBack=I.isDown('lookBack');
    if(I.wasPressed('mask'))S.setMask(!S.masked);
    if(I.wasPressed('order')){orderHeld=0;if(!I.isDown('order')){orderHeld=-1;nextOrder()}}if(orderHeld>=0){if(I.isDown('order')){orderHeld+=rdt;if(orderHeld>.45){orderHeld=-1;S.setOrder('drive')}}else{orderHeld=-1;nextOrder()}}}
  const nextOrder=()=>{const L=['follow','hold','cover'],n=L[(L.indexOf(S.order)+1)%3];S.setOrder(n);S.toast(`${NAME[S.partner.id].split(' ')[0]}: ${({follow:'follow me',hold:'hold here',cover:'take cover'})[n]}`)};
  S.setMask=on=>{S.masked=!!on;S.active.masked=S.masked;S.active.rig.setMask?.(S.masked);const p=S.partner;if(dist2D(p.pos,S.active.pos)<20){p.masked=S.masked;p.rig.setMask?.(S.masked)}ctx.bus.emit('player:mask',{on:S.masked})};
  // Co-op: the other machine owns the partner. We only show what it reports.
  function remoteStep(q,dt){const n=q.e.data.net,I=q.in;q.vehicle||(q.mode='ground');q.heading=q.e.heading;const v=n?.speed||0;q.vel.set(Math.sin(q.heading)*v,0,Math.cos(q.heading)*v);q.speed=v;q.crouch=!!n?.crouch;I.aim=!!n?.aim;I.fire=false;I.pitch=n?.aimPitch||0;q.grounded=!n?.air;q.air=n?.air?1:0;if(n?.swim)q.mode='swim';q.lean=0;q.limp=n?.limp||0;q.sprint=v>5;q.surface=ctx.sys.world.surfaceAt?.(q.pos.x,q.pos.z)||'dirt'}
  let mpOff=[];S.setRemote=on=>{on=!!on;if(S.remote===on)return;S.remote=on;for(const f of mpOff)f();mpOff=[];const q=S.partner,mp=ctx.sys.multiplayer;q.approach=null;q.scripted=false;q.goal=null;S.motor.leaveCover(q);S.veh.stopAI();if(on){if(q.vehicle)S.veh.exit(q);if(mp?.on)mpOff=[mp.on('player.down',d=>{const w=S.partner;w.down=!!d;w.bleed=1;w.e.data.down=!!d;if(d)w.rig.play?.('die_back',{});else{w.rig.stop?.('die_back')}}),mp.on('player.revive',()=>{if(S.active.down)S.life.revive(S.active,null)})]}else{if(q.down)S.life.revive(q,null);q.e.alive=true;q.mode='ground';S.order='follow';S.ai.reset()}};
  ctx.bus.on('player:bleeding',({id})=>{if(S.remote&&id===S.active.id)ctx.sys.multiplayer?.send?.('player.down',true)});ctx.bus.on('player:revived',({id})=>{if(S.remote)ctx.sys.multiplayer?.send?.(id===S.active.id?'player.down':'player.revive',false)});ctx.bus.on('player:respawn',()=>{if(S.remote)ctx.sys.multiplayer?.send?.('player.down',false)});
  function footsteps(c,dt){if(c.mode!=='ground'||!c.grounded||c.speed<.5)return;c._st=(c._st||0)+c.speed*dt;const L=c.sprint?1.45:c.speed>2.4?1.12:.74;if(c._st>L){c._st=0;c.feet=(c.feet||0)+1;const v=c.crouch?.12:c.sprint?.55:.3;ctx.sys.audio?.play?.('step_'+(c.wade>.15?'water':c.surface||'dirt'),{pos:c.pos,volume:v*(c===S.active?1:.6),pitch:c.id==='bonnie'?1.12:1})}}
  let noise=0,vis=0,shot=0;S.noiseOf=()=>noise;S.visOf=()=>vis;S.shotNoise=()=>{shot=1};
  function senses(dt){const c=S.active,st=ctx.state.player.stats[c.id]?.stealth||1;shot=Math.max(0,shot-dt*.7);let n=c.vehicle?clamp(.35+Math.abs(S.veh.speedOf(c.vehicle))*.02,0,.9):c.mode==='swim'?.2:clamp(c.speed/6.5,0,1)*(c.crouch?.35:.75)*(1-.05*st);noise=Math.max(n,shot);
    const E=ctx.sys.environment;let v=E?.isNight?.5:1;if(Number.isFinite(E?.visibility))v*=clamp(E.visibility,.3,1);if(c.vehicle)v*=.9;else{if(c.crouch)v*=.6;if(c.surface==='crop')v*=c.crouch?.3:.65;if(c.mode==='cover')v*=.5;v*=.85+.25*clamp(c.speed/6,0,1);v*=1-.025*st}if(S.aim.active)v=Math.min(1,v*1.2);vis=damp(vis,clamp(v,0,1),4,dt);if(!c.vehicle&&c.crouch&&c.speed>.5&&(ctx.sys.law?.heat||0)>0)S.train(c,'stealth',dt*.004)}
  S.update=dt=>{const rdt=Math.min(ctx.realDt||dt,.05);S.dt=dt;const a=S.active,p=S.partner,I=ctx.input,R=S.cam;
    R.mode=a.vehicle?R.carMode:R.footMode;R.zoom=a.vehicle?R.carZoom:R.footZoom;
    if((regT-=dt)<=0){regT=.25;S.indoors=!!(ctx.sys.interiors?.isInside?.(a.pos));a.indoors=S.indoors;S.gamepad=!!ctx.sys.profile?.gamepad?.active;for(const k in S.chars){const c=S.chars[k];c.staminaSkill=ctx.state.player.stats[k]?.stamina||1;c.staminaMax=85+c.staminaSkill*8;if(!c.vehicle&&!c.obj.parent)ctx.scene.add(c.obj)}for(const[k,t]of S.attackers)if(ctx.elapsed-t>25)S.attackers.delete(k)}
    if(I.context==='game'&&S.control&&!S.far&&!R.lock){const s=S.aim.lookScale(),iy=S.setting('invertY',0)?-1:1;R.input(I.mouse.dx,I.mouse.dy*iy,s);const V_=I.virtual;if(V_.lookX||V_.lookY){const g=2.9*rdt*(S.aim.zoom?.45:1)*S.setting('sensitivity',1);R.input(V_.lookX*g,V_.lookY*g*iy,1)}}
    hotkeys(rdt);const c=S.active,q=S.partner;S.veh.input(c,dt);S.aim.update(c,dt,rdt);intent(c);if(c.approach&&!c.down)S.veh.approachStep(c,dt);
    if(c.vehicle)S.veh.drive(c,dt);S.motor.update(c,dt);
    if(c.face!=null&&!S.aim.active){c.heading=dampAngle(c.heading,c.face,10,dt);if(Math.abs(wrap(c.face-c.heading))<.05)c.face=null}
    if(dt>0&&!S.remote){S.ai.update(q,dt);S.motor.update(q,dt)}else if(S.remote)remoteStep(q,dt);
    for(const k in S.chars){const h=S.chars[k];if(h.vehicle&&(!ctx.sys.vehicles||h.pos.distanceToSquared(h.vehicle.pos)>16))h.pos.copy(h.vehicle.pos);if(h.vehicle&&!ctx.sys.vehicles)S.veh.pose(h)}
    if(q.face!=null){q.heading=dampAngle(q.heading,q.face,6,dt);if(Math.abs(wrap(q.face-q.heading))<.08)q.face=null}
    S.life.update(dt,rdt);S.special.update(dt,rdt);S.inter.update(S.active,rdt);senses(dt);R.update(rdt);S.aim.finish(S.active);
    if(c.sprint&&c.speed>5)S.train(c,'stamina',dt*.0009);
    for(const k in S.chars){const h=S.chars[k];footsteps(h,dt);if(h.mode!=='held')S.motor.animate(h,dt,ctx.camera.position.distanceTo(h.pos))}
    if((syncT-=rdt)<=0){syncT=.5;S.sync()}};

  // ---- wiring
  ctx.bus.on('weapon:fired',({ped,loud})=>{const c=S.charOf(ped);if(c===S.active&&loud!==false)S.shotNoise()});
  ctx.bus.on('damage',({entity,source,amount})=>{const c=S.charOf(source);if(c&&entity?.kind==='ped'&&c===S.active)S.train(c,'shooting',.004*Math.min(3,amount/15))});
  ctx.bus.on('death',({entity,source,part})=>{if(S.attackers.has(entity?.id))S.attackers.delete(entity.id);if(S.charOf(source)===S.active&&part==='head')S.special.add(S.active.id,.1)});
  ctx.bus.on('entity:remove',e=>{for(const k in S.chars){const c=S.chars[k];if(c.vehicle===e)S.veh.left(c,e)}});
  ctx.bus.on('explosion',({pos,radius})=>{if(pos){const d=pos.distanceTo?.(ctx.camera.position)??99;S.cam.shake(clamp(1.2-d/((radius||6)*6),0,.9))}});
  ctx.bus.on('vehicle:impact',({vehicle,speed})=>{for(const k in S.chars){const c=S.chars[k];if(c.vehicle!==vehicle)continue;if(c===S.active)S.cam.shake(clamp(speed*.035,0,.8));if(speed>13)S.hurt(c,Math.pow(speed-13,1.25)*1.5,'crash')}});
  ctx.bus.on('vehicle:destroyed',p=>{const v=p?.vehicle||p;for(const k in S.chars){const c=S.chars[k];if(c.vehicle===v){S.veh.exit(c);if(c.vehicle)S.veh.left(c,v)}}});
  ctx.bus.on('ped:launched',({entity})=>{const c=S.charOf(entity);if(c&&!c.vehicle){S.motor.leaveCover(c);c.mode='held';c.heldT=4;c.tw=null;c.approach=null}});
  ctx.bus.on('ped:landed',({entity})=>{const c=S.charOf(entity);if(c&&c.mode==='held'){c.mode='ground';c.grounded=true;c.air=0;c.vy=0;c.vel.set(0,0,0);c.stun=.7;c.heading=c.e.heading;if(!c.down)c.rig.play?.('hit',{})}});
  ctx.bus.on('state:loaded',()=>S.load());
  return S}

export default {id:'player',order:22,loading:'Waking the outlaws',
  init(ctx){const S=setup(ctx);this.S=S;const clyde=S.make('clyde'),bonnie=S.make('bonnie');S.setActive(ctx.state.player.active==='bonnie'?'bonnie':'clyde');
    const spot=()=>{const P=ctx.state.player,f=ctx.state.flags.player;let x=P.pos.x,z=P.pos.z;if(!f?.partnerPos){const s=ctx.sys.world.spawnPoint?.('barrow_station');if(s&&Math.hypot(s.x-x,s.z-z)<80){x=s.x;z=s.z}}return{x,z}};
    S.place=()=>{const s=spot(),P=ctx.state.player;S.teleport(s.x,s.z,P.heading||0,{y:P.pos.y>.5&&ctx.state.flags.player?.partnerPos?P.pos.y:undefined,internal:true})};
    S.load=()=>{const P=ctx.state.player,f=S.flags();S.life.cancel();S.special.stop();S.setActive(P.active);for(const k in S.chars){const c=S.chars[k];c.e.health=P.health?.[k]??100;const o=P.outfit?.[k];if(o)c.rig.setOutfit?.(o)}S.order=f.order||'follow';if(f.partnerWeapon)S.partner.e.data.weapon=f.partnerWeapon;S.place();ctx.bus.emit('player:switched',{active:P.active,loaded:true})};
    // Built-in prompts: getting your partner back on their feet, and Bonnie's persuasion.
    S.inter.add({id:'player:revive',pos:()=>S.partner.pos,radius:1.9,hold:3,priority:3,inVehicle:true,prompt:()=>`Patch up ${NAME[S.partner.id].split(' ')[0]}`,enabled:()=>S.partner.down&&!S.life.active,action:()=>S.life.revive(S.partner,S.active)});
    let mark=null,markT=0;const find=()=>{if(ctx.elapsed-markT>.4||ctx.elapsed<markT){markT=ctx.elapsed;mark=null;if(S.active.id==='bonnie'){let bd=3.2;for(const e of ctx.entities.near(S.active.pos.x,S.active.pos.z,3.2,S.special.canPersuade)){const d=dist2D(e.pos,S.active.pos);if(d<bd){bd=d;mark=e}}}}return mark};
    S.inter.add({id:'player:persuade',pos:()=>find()?.pos||null,radius:3.2,priority:-.6,hold:.35,prompt:()=>mark?.data?.behavior==='hostile'?'Talk him down':mark?.faction==='police'?'Sweet-talk the lawman':'Win them over',enabled:()=>!!mark&&S.special.canPersuade(mark),action:()=>S.special.persuade(mark)});
    ctx.bus.on('game:ready',()=>S.place());
    return{get active(){return S.active.id},get entity(){return S.active.e},get partner(){return S.partner.e},get inVehicle(){return S.active.vehicle},get noise(){return S.noiseOf()},get visibility(){return S.visOf()},get isMasked(){return S.masked},cameraRig:S.cam,aim:S.aim,special:S.special,
      switchTo:(id,o)=>S.switchTo(id,o),teleport:(x,z,h,o)=>S.teleport(x,z,h,o),setControl(b){S.control=!!b;if(!b){S.aim.zoom=false;S.aim.hip=0;S.active.approach=null}},get control(){return S.control},setCamera:m=>S.setCamera(m),
      lockCamera(d){const R=S.cam;if(d){if(!R.lock)R.savedYaw=R.yaw;const L=R.lock||(R.lock={pos:V(),look:V(),fov:0});L.pos.copy(d.pos);if(d.look)L.look.copy(d.look);L.fov=d.fov||50;L.freeze=d.freeze;L.quat=d.quat||null}else if(R.lock){R.lock=null;R.pivot.y=-1e4;R.ease(.6)}},
      addInteraction:d=>S.inter.add(d),get interaction(){return S.inter.current?.id||null},partnerOrder:k=>S.setOrder(k),get order(){return S.order},
      heal:(id,n)=>S.life.heal(id,n),revive:id=>S.life.revive(S.chars[id],null),respawn:r=>S.life.respawn(r),busted(){S.life.finish('jail')},isDown:id=>S.chars[id||S.active.id].down,
      setMask:b=>S.setMask(b),setOutfit(id,o){ctx.state.player.outfit[id]=o;S.chars[id].rig.setOutfit?.(o)},setPartnerWeapon(w){S.partner.e.data.weapon=w;S.sync()},
      enterVehicle:(v,seat=0,id)=>S.veh.enter(S.chars[id||S.active.id],v,seat),exitVehicle:id=>S.veh.exit(S.chars[id||S.active.id]),driveTo(p){S.driveTarget=p||null},
      moveTo(id,pos,o={}){const c=S.chars[id];return new Promise(r=>{if(c===S.active||!c)return r(false);c.scripted=true;c.goal={x:pos.x,z:pos.z,run:!!o.run,stop:o.stop,done:v=>{if(!o.stay)c.scripted=false;r(v)}}})},release(id){const c=S.chars[id];if(c){c.scripted=false;c.goal?.done?.(false);c.goal=null}},
      setPartnerControl(m){S.setRemote(m==='remote')},get motion(){return S.active.motion},get stamina(){return S.active.stamina/S.active.staminaMax},get breath(){return S.active.breath},get focus(){return S.special.level},get inCover(){return S.active.mode==='cover'},get crouching(){return S.active.crouch},get moveState(){return S.active.mode},get sprinting(){return S.active.sprint},set godMode(v){S.godMode=!!v},get godMode(){return S.godMode},_S:S}},
  ready(ctx){this.S.place()},
  update(dt,ctx){this.S.update(dt)}};
