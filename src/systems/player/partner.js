import {clamp,V,wrap,dist2D,headingTo} from './util.js';
const o=V(),d=V(),t=V(),slot=V(),m=V(),e1=V();
const GUN={revolver:{rate:.42,burst:3,dmg:22,range:45},colt45:{rate:.3,burst:3,dmg:24,range:45},sawed_off:{rate:.9,burst:1,dmg:55,range:14},shotgun:{rate:.95,burst:2,dmg:60,range:26},rifle:{rate:1.1,burst:1,dmg:52,range:110},bar:{rate:.12,burst:6,dmg:26,range:90},thompson:{rate:.085,burst:8,dmg:15,range:45}};
// The one you are not playing. Uses the same motor, so vaults, takes cover and swims by the same rules.
export function createPartner(S){
  const {ctx}=S,trail=[];let think=0,threat=null,mode='follow',cov=null,phase=0,phaseT=0,shotT=0,burst=0,losT=0,seen=false,stuck=0,avoid=0,avoidT=0,lastX=0,lastZ=0,wp=0,idle=0,talk=30,reviveT=0,orderPos=null,lookT=0,lagT=0;
  const ray=(a,dir,len,c)=>S.motor.ray(a,dir,len,c,true);
  const free=(c,ang,len)=>{o.copy(c.pos);o.y+=.62;d.set(Math.sin(ang),0,Math.cos(ang));const h=ray(o,d,len,c);return h?h.distance:len};
  // Steer toward a point; whiskers get round corners, breadcrumbs get round houses.
  function go(c,x,z,{run=false,crouch=false,stop=.6,sprint=false}={}){const I=c.in,dx=x-c.pos.x,dz=z-c.pos.z,L=Math.hypot(dx,dz);if(L<stop){I.mag=0;I.x=I.z=0;return true}
    let ang=Math.atan2(dx,dz);if((avoidT-=S.dt)<=0){avoidT=.14;avoid=0;const need=Math.min(L,1.7);if(free(c,ang,need)<need-.05){const p=S.motor.probeObstacle(c,dx,dz,.9);if(p&&p.kind!=='ladder'&&p.kind!=='slide'&&c.mode==='ground'){S.motor.traverse(c,p)}else{let best=0,bs=-1;for(const a of [.5,-.5,1,-1,1.55,-1.55,2.2,-2.2]){const f=free(c,ang+a,2)-Math.abs(a)*.35+(Math.sign(a)===c._av?.35:0);if(f>bs){bs=f;best=a}}avoid=best;c._av=Math.sign(best);avoidT=.4}}
      for(const q of ctx.entities.near(c.pos.x+dx/L*.9,c.pos.z+dz/L*.9,.75,'ped'))if(q!==c.e&&q.alive&&q!==S.active.e){avoid+=.55;break}}
    ang+=avoid;I.x=Math.sin(ang);I.z=Math.cos(ang);I.mag=run||sprint?1:L<2.2?.55:.62;I.sprint=sprint;I.crouch=crouch;I.x*=I.mag;I.z*=I.mag;
    const mv=Math.hypot(c.pos.x-lastX,c.pos.z-lastZ);if(mv<.35*S.dt)stuck+=S.dt;else stuck=Math.max(0,stuck-S.dt*2);lastX=c.pos.x;lastZ=c.pos.z;if(stuck>1.1&&stuck<1.3&&c.mode==='ground')S.motor.jump(c);return false}
  function drop(a){const l=trail[trail.length-1];if(!l||dist2D(l,a.pos)>1.1){trail.push({x:a.pos.x,y:a.pos.y,z:a.pos.z});if(trail.length>140)trail.shift()}}
  const visible=p=>{const c=ctx.camera;m.copy(p);m.y+=1;m.sub(c.position);const L=m.length();return L<1||(m.dot(S.cam.fwd)/L>.45&&L<130)};
  function warp(p,near){const a=S.active,back=a.vehicle?a.vehicle.heading+Math.PI:S.cam.yaw+Math.PI;for(let i=0;i<8;i++){const an=back+(i%2?1:-1)*i*.35,r=near+i*.8,x=a.pos.x+Math.sin(an)*r,z=a.pos.z+Math.cos(an)*r;const y=S.motor.ground(x,z,a.pos.y+1.5);const w=S.motor.water(x,z);if(Math.abs(y-a.pos.y)<2.2&&(w==null||w-y<.8)){p.pos.set(x,y,z);p.vel.set(0,0,0);p.vy=0;p.mode='ground';p.grounded=true;p.cover=null;p.tw=null;stuck=0;return true}}return false}

  function findThreat(p){let b=null,bs=1e9;for(const e of ctx.entities.near(p.pos.x,p.pos.z,58,'ped')){if(!S.isHostile(e))continue;const D=dist2D(e.pos,p.pos),s=D-(S.attackers.has(e.id)?14:0)-(e===S.aim.target?6:0)-(e===threat?5:0)+(S.clear(p,e)?0:18);if(s<bs){bs=s;b=e}}return b}
  // Score wall faces around: the wall must stand between us and the shooter.
  function findCover(p,e){let best=null,bs=.2;for(let i=0;i<16;i++){const an=i*Math.PI/8;o.copy(p.pos);o.y+=.55;d.set(Math.sin(an),0,Math.cos(an));const h=ray(o,d,11,p);if(!h||!h.normal||Math.abs(h.normal.y)>.35||h.entity&&h.entity.kind!=='vehicle'||h.entity&&S.veh.speedOf(h.entity)>1)continue;
      const n=h.normal;t.copy(e.pos).sub(h.point).setY(0);const D=t.length();if(D<5)continue;t.multiplyScalar(1/D);const facing=-(t.x*n.x+t.z*n.z);if(facing<.35)continue;const s=facing-h.distance*.07-Math.max(0,dist2D(h.point,S.active.pos)-16)*.05;if(s>bs){bs=s;best={n:V(n.x,0,n.z).normalize(),p:h.point.clone(),entity:h.entity||null}}}
    return best}
  const weaponOf=p=>p.e.data.weapon||'revolver';
  function shoot(p,e){const w=weaponOf(p),G=GUN[w]||GUN.revolver,D=dist2D(p.pos,e.pos);if(D>G.range*1.4)return;S.chestOf(e,t);o.copy(p.pos);o.y+=p.crouch?1.05:1.45;if(p.vehicle)o.y=p.vehicle.pos.y+1.35;d.copy(t).sub(o).normalize();
    const skill=ctx.state.player.stats[p.id]?.shooting||1,er=(.036-.003*skill)*(p.id==='clyde'?1:.95);d.x+=(Math.random()-.5)*er*2;d.y+=(Math.random()-.5)*er*1.4;d.z+=(Math.random()-.5)*er*2;d.normalize();
    const C=ctx.sys.combat;if(C?.fire){if(p.e.data.mag===0&&C.reload){C.reload(p.e);return}C.fire(p.e,{origin:o.clone(),dir:d.clone(),weapon:w})}
    else{p.rig.play?.('fire',{upper:true});ctx.sys.audio?.play?.('gun_'+w,{pos:p.pos});ctx.bus.emit('weapon:fired',{ped:p.e,weapon:w,pos:p.pos.clone(),loud:1});const h=ctx.sys.physics.raycast(o,d,G.range,{ignore:p.vehicle?[p.e,p.vehicle]:p.e});if(h?.entity&&!S.charOf(h.entity))ctx.entities.damage(h.entity,G.dmg*.5,{source:p.e,weapon:w,point:h.point,dir:d,part:h.part})}}
  function fireControl(p,e,dt,canSee){const I=p.in;I.yaw=headingTo(p.pos,e.pos);const D=dist2D(p.pos,e.pos);I.pitch=Math.atan2(e.pos.y+1.2-p.pos.y-1.45,Math.max(D,1));I.aim=true;if(!canSee)return;shotT-=dt;if(shotT<=0){const G=GUN[weaponOf(p)]||GUN.revolver;if(burst<=0)burst=1+Math.floor(Math.random()*G.burst);shoot(p,e);burst--;shotT=burst>0?G.rate:.55+Math.random()*.9}}

  function combat(p,dt){const I=p.in,e=threat;const D=dist2D(p.pos,e.pos);if((losT-=dt)<=0){losT=.2;seen=S.clear(p,e)}
    if(p.mode==='cover'){phaseT-=dt;const toE=headingTo(p.pos,e.pos),ok=Math.cos(wrap(toE-Math.atan2(-p.cover.n.x,-p.cover.n.z)))>.1;if(!ok||dist2D(p.pos,S.active.pos)>28){S.motor.leaveCover(p);cov=null;return}
      if(phaseT<=0){phase^=1;phaseT=phase?1.3+Math.random()*1.4:.9+Math.random()*1.5;if(p.e.health<35&&phase)phaseT*=.5}
      I.mag=0;I.x=I.z=0;if(phase)fireControl(p,e,dt,seen||p.cover.pop>.7&&S.clear(p,e));else{I.aim=false}return}
    if(cov){cov.t-=dt;if(cov.t<0){cov=null}else{const gx=cov.p.x+cov.n.x*.4,gz=cov.p.z+cov.n.z*.4;const there=go(p,gx,gz,{run:true,sprint:dist2D(p.pos,cov.p)>3.5,stop:.75});if(there){const f=S.motor.findCover(p,-cov.n.x,-cov.n.z,1.4);if(f&&S.motor.enterCover(p,f)){phase=0;phaseT=.5;S.bark(p,'cover')}cov=null}return}}
    if((p._cs=(p._cs||0)-dt)<=0&&p.mode==='ground'&&(S.order!=='hold'||S.order==='cover')){p._cs=2.2;const f=findCover(p,e);if(f){cov={...f,t:5};return}}
    // no cover: keep moving across the line of fire, crouched at range
    const G=GUN[weaponOf(p)]||GUN.revolver,want=Math.min(16,G.range*.55),toE=headingTo(p.pos,e.pos);p._sd=(p._sd||0)-dt;if(p._sd<=0){p._sd=1+Math.random()*1.6;p._s=Math.random()<.4?0:Math.random()<.5?-1:1}
    let an=toE+Math.PI/2*(p._s||0),mg=p._s?.5:0;if(D>want+6||!seen){an=toE;mg=.62}else if(D<5){an=toE+Math.PI;mg=.7}if(dist2D(p.pos,S.active.pos)>20){an=headingTo(p.pos,S.active.pos);mg=1}
    I.x=Math.sin(an)*mg;I.z=Math.cos(an)*mg;I.mag=mg;I.crouch=!mg&&D>12;I.sprint=false;fireControl(p,e,dt,seen)}

  function follow(p,dt){const a=S.active,I=p.in,D=dist2D(p.pos,a.pos);I.aim=false;
    if(D>75&&!a.vehicle||(D>26||stuck>3.5)&&!visible(p.pos)&&!S.far){if(warp(p,D>75?5:3.2))return}
    const yaw=a.speed>.6?Math.atan2(a.vel.x,a.vel.z):a.heading;const side=p._side||1;slot.set(a.pos.x-Math.sin(yaw)*1.25-Math.cos(yaw)*1.6*side,0,a.pos.z-Math.cos(yaw)*1.25+Math.sin(yaw)*1.6*side);
    if((losT-=dt)<=0){losT=.3;o.copy(p.pos);o.y+=.8;t.copy(a.pos);t.y+=.8;const len=d.copy(t).sub(o).length();const h=ray(o,d.normalize(),len,p);seen=!h||h.entity===a.e||h.distance>len-.5;if(!seen){let bi=-1;for(let i=trail.length-1;i>=0;i--){if(dist2D(trail[i],p.pos)<2.2){bi=i;break}}wp=bi>=0?Math.min(trail.length-1,bi+2):Math.max(0,trail.length-Math.ceil(D)-2)}}
    const moving=a.speed>.6||I.mag>.1,near=moving?1.0:2.6,sneaky=a.crouch&&D<14;
    const run=D>4.5||a.speed>2.4,sprint=D>8.5||a.sprint&&D>2.6;
    if(D<.95&&a.speed>.3){// step out of the way
      const an=headingTo(a.pos,p.pos);I.x=Math.sin(an)*.6;I.z=Math.cos(an)*.6;I.mag=.6;I.crouch=sneaky;I.sprint=false;return}
    let done;if(seen||!trail.length)done=go(p,slot.x,slot.z,{run,sprint,crouch:sneaky,stop:near});else{const w=trail[Math.min(wp,trail.length-1)];if(go(p,w.x,w.z,{run:true,sprint:D>6,crouch:sneaky,stop:.8}))wp=Math.min(wp+1,trail.length-1);done=false}
    if(done){I.crouch=sneaky;idle+=dt;stuck=0;if(a.mode==='cover'&&p.mode==='ground'&&(p._cs=(p._cs||0)-dt)<=0){p._cs=1.5;const f=S.motor.findCover(p,-a.cover.n.x,-a.cover.n.z,2.2);if(f)S.motor.enterCover(p,f)}
      if((lookT-=dt)<=0){lookT=2.5+Math.random()*4;p.rig.lookAt?.(Math.random()<.5?S.chestOf(a.e,V()).setY(a.pos.y+1.6):null)}if(D>3&&idle<.2)p.face=headingTo(p.pos,a.pos)}else idle=0;
    if(p.mode==='cover'&&(a.mode!=='cover'||D>7))S.motor.leaveCover(p)}

  function revive(p,dt){const a=S.active,D=dist2D(p.pos,a.pos);p.in.aim=false;if(p.vehicle&&p.vehicle!==a.vehicle){S.veh.exit(p);return}if(p.vehicle||D<1.35&&Math.abs(p.pos.y-a.pos.y)<1.6){p.in.mag=0;p.in.x=p.in.z=0;p.in.crouch=!p.vehicle;p.heading+=wrap(headingTo(p.pos,a.pos)-p.heading)*Math.min(1,dt*8);if(!reviveT&&!p.vehicle)p.rig.play?.('pickup',{loop:true});reviveT+=dt;S.life.progress(reviveT/3.6);if(reviveT>=3.6){reviveT=0;p.rig.stop?.('pickup');S.life.revive(a,p)}}
    else{if(reviveT){reviveT=0;p.rig.stop?.('pickup')}if(p.mode==='cover')S.motor.leaveCover(p);if(D>40&&!visible(p.pos))warp(p,7);go(p,a.pos.x,a.pos.z,{run:true,sprint:D>3,stop:1.2})}}

  function board(p,dt){const a=S.active,v=a.vehicle;if(p.approach){S.veh.approachStep(p,dt);return}if(p.mode==='cover')S.motor.leaveCover(p);const D=dist2D(p.pos,v.pos),sp=Math.abs(S.veh.speedOf(v));let seat=p.wantSeat??(a.seat===0?S.veh.freeSeat(v):(v.data.seats?.[0]?S.veh.freeSeat(v):0));if(seat<0||v.data.seats?.[seat]&&v.data.seats[seat]!==p.e)seat=S.veh.freeSeat(v);
    if(seat<0){follow(p,dt);return}if(D<9&&sp<2){p.wantSeat=undefined;S.veh.begin(p,v,seat,true);lagT=0;return}
    lagT+=dt;if((D>38||lagT>9)&&!S.far&&(!visible(p.pos)||D>60)){lagT=0;if(p.down)return;p.wantSeat=undefined;S.veh.enter(p,v,seat,true);return}
    go(p,v.pos.x,v.pos.z,{run:true,sprint:true,stop:2})}

  function riding(p,dt){const a=S.active,v=p.vehicle,I=p.in;I.mag=0;if(a.vehicle!==v&&!a.approach){if(S.order==='hold'&&!threat)return;if(Math.abs(S.veh.speedOf(v))<4||dist2D(a.pos,v.pos)>12){S.veh.stopAI();if(S.veh.freeSeat&&(!a.vehicle||a.vehicle!==v)){S.veh.exit(p)}}else if(p.seat===0)S.veh.release(v);return}
    if(p.seat===0&&a.vehicle===v)S.veh.chauffeur(p,dt);
    if(threat&&p.seat!==0){I.yaw=headingTo(v.pos,threat.pos);if((losT-=dt)<=0){losT=.3;seen=ctx.sys.physics.lineOfSight?.(o.copy(v.pos).setY(v.pos.y+1.4),S.chestOf(threat,t),[p.e,v,threat])!==false}if(seen&&dist2D(v.pos,threat.pos)<45){shotT-=dt;p.rig.play?.('aim',{upper:true,loop:true});p._ra=1;if(shotT<=0){shoot(p,threat);shotT=.5+Math.random()*.7}}}else if(p._ra){p._ra=0;p.rig.stop?.('aim')}}

  return{get mode(){return mode},get threat(){return threat},trail,warp,reset(){trail.length=0;threat=null;cov=null;stuck=0;reviveT=0;lagT=0},
    setOrder(k){if(S.remote)return;orderPos=k==='hold'||k==='cover'?S.partner.pos.clone():null;const p=S.partner;p._cs=0;if(k!=='cover'&&p.mode==='cover')S.motor.leaveCover(p);if(k==='cover'){const f=S.motor.findCover(p,Math.sin(S.cam.yaw),Math.cos(S.cam.yaw),7);if(f)cov={...f,t:6}}
      if(k==='drive'){const a=S.active;if(a.vehicle){if(p.vehicle===a.vehicle&&a.seat===0){const v=a.vehicle,s=p.seat;S.veh.exit(a);S.veh.exit(p);S.veh.enter(p,v,0,true);S.veh.enter(a,v,s||1,true)}else p.wantSeat=0}else{const v=S.veh.nearest(a.pos,30);if(v){p.wantSeat=undefined;S.veh.begin(p,v,0,true)}}}},
    update(p,dt){const a=S.active,I=p.in;if(a.mode!=='car'&&a.grounded)drop(a);I.yaw=p.heading;if(p.down||p.scripted){I.mag=0;I.x=I.z=0;I.aim=I.fire=false;if(p.scripted&&p.goal){if(go(p,p.goal.x,p.goal.z,{run:p.goal.run,stop:p.goal.stop||.7})){const f=p.goal.done;p.goal=null;f?.(true)}}return}
      if((think-=dt)<=0){think=.35;const was=threat;threat=findThreat(p);if(threat&&!was)S.bark(p,'combat');if(!threat)cov=null}
      if((talk-=dt)<0){talk=70+Math.random()*80;if(!threat&&dist2D(p.pos,a.pos)<9&&ctx.input.context==='game'&&!ctx.state.missions.active)S.bark(p,a.vehicle?'drive_idle':'idle')}
      I.aim=I.fire=false;I.sprint=false;I.up=1;
      if(a.down&&!a.beingCarried){mode='revive';if(threat&&dist2D(p.pos,threat.pos)<9&&!p.vehicle){combat(p,dt);return}revive(p,dt);return}if(reviveT){reviveT=0;p.rig.stop?.('pickup')}
      if(p.vehicle){mode='ride';riding(p,dt);return}
      if(p.approach){mode='board';if(!S.veh.approachStep(p,dt)){I.mag=0}return}
      if(a.vehicle&&S.order!=='hold'){mode='board';board(p,dt);return}
      if(S.order==='hold'||S.order==='cover'){mode=S.order;if(threat){combat(p,dt);return}if(cov){combatless(p,dt);return}if(p.mode!=='cover'&&orderPos)go(p,orderPos.x,orderPos.z,{stop:1.2,crouch:a.crouch});else{I.mag=0;I.x=I.z=0}return}
      if(threat&&dist2D(p.pos,a.pos)<34&&!a.approach){mode='combat';combat(p,dt);return}
      if(p.mode==='cover'&&a.mode!=='cover')S.motor.leaveCover(p);mode='follow';follow(p,dt)}};
  function combatless(p,dt){if(go(p,cov.p.x+cov.n.x*.4,cov.p.z+cov.n.z*.4,{run:true,stop:.75})){const f=S.motor.findCover(p,-cov.n.x,-cov.n.z,1.4);if(f)S.motor.enterCover(p,f);cov=null}else if((cov.t-=dt)<0)cov=null}}
