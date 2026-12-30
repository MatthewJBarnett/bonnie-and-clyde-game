import * as THREE from 'three';
import {clamp,damp,dampAngle,wrap,V,lerp,smooth,easeOut} from './util.js';
const pv=V(),want=V(),dir=V(),right=V(),tmp=V(),tmp2=V(),back=V(),from=V(),vq=new THREE.Quaternion(),q2=new THREE.Quaternion(),m4=new THREE.Matrix4(),eul=new THREE.Euler(0,0,0,'YXZ'),UP=V(0,1,0);
const rayOpt={ignore:null,entities:false,statics:true,terrain:true};
export const CAM={dist:3.35,aimDist:1.65,shoulder:.42,aimShoulder:.56,fov:60,aimFov:46,sprintFov:67,sens:.0023};
export function createCamera(S){
  const {ctx}=S,cam=ctx.camera;
  const R={yaw:0,pitch:-.12,mode:'third',side:1,dist:CAM.dist,fov:60,pos:V(),quat:new THREE.Quaternion(),pivot:V(),origin:V(),fwd:V(0,0,1),idle:0,recoil:{p:0,y:0,vp:0,vy:0},trauma:0,lock:null,sweep:null,blend:null,zoom:1,hidden:false,cineT:0,cinePos:V(),occl:0,lookBack:false,driveYaw:0,drivePitch:0,ph:1.5,sprintK:0,aimK:0,sh:.42,bob:0,rayPull:9,
    get aiming(){return R.aimK>.5},
    kick(p,y=0){R.recoil.vp+=p*14;R.recoil.vy+=y*14},
    shake(a){R.trauma=Math.min(1,R.trauma+a);ctx.sys.render?.shake?.(a)},
    snap(h){if(h!=null)R.yaw=h;R.pivot.set(0,-1e4,0);R.driveYaw=R.drivePitch=0;R.blend=null;R.dist=CAM.dist;R.idle=0},
    // ease from wherever the lens is now into whatever the mode wants
    ease(t=.5){R.blend={p:R.pos.clone(),q:R.quat.clone(),f:R.fov,t:0,dur:t}}};
  function look(pos,target){m4.lookAt(pos,target,UP);R.want.q.setFromRotationMatrix(m4)}
  R.want={p:V(),q:new THREE.Quaternion(),f:60};
  const blocked=(a,b,ignore,entities)=>{tmp2.copy(b).sub(a);const L=tmp2.length();if(L<1e-3)return null;tmp2.multiplyScalar(1/L);rayOpt.ignore=ignore;rayOpt.entities=!!entities;const h=ctx.sys.physics.raycast(a,tmp2,L,rayOpt);rayOpt.entities=false;return h};
  const fly=(yaw,pitch,o)=>o.set(Math.sin(yaw)*Math.cos(pitch),Math.sin(pitch),Math.cos(yaw)*Math.cos(pitch));
  // Longest unobstructed boom from pivot along -fwd: centre ray plus four lens corners.
  function boom(p,back,len,ignore){let best=len;for(let i=0;i<5;i++){const u=i===0?0:(i&1?.2:-.2),v=i===0?0:(i<3?.16:-.16);from.copy(p);tmp.copy(p).addScaledVector(back,len);tmp.addScaledVector(right,u);tmp.y+=v;const h=blocked(from,tmp,ignore);if(h)best=Math.min(best,Math.max(.12,h.distance-.16))}return best}
  function third(c,dt){const cover=c.mode==='cover'?c.cover:null,aim=S.aim.active&&S.aim.zoom&&!c.down,sw=c.mode==='swim';
    R.aimK=damp(R.aimK,aim?1:0,aim?14:10,dt);R.sprintK=damp(R.sprintK,c.sprint&&c.speed>4.5?1:0,4,dt);
    if(cover&&!aim){const t=Math.sin(R.yaw)*cover.n.z-Math.cos(R.yaw)*cover.n.x;if(Math.abs(cover.move)>.3||cover.age<.2)R.side=(cover.side*(t<-.2?-1:1))||R.side}
    if(cover&&aim&&cover.out&&Math.abs(cover.out)>.15)R.side=Math.sign(cover.out);
    const ph=c.down?.7:sw?1.55:c.crouch?1.12:1.52;R.ph=damp(R.ph,ph,9,dt);
    pv.copy(c.pos);pv.y+=R.ph;if(R.pivot.y<-9e3)R.pivot.copy(pv);const k=1-Math.exp(-(aim?26:17)*dt);R.pivot.x=lerp(R.pivot.x,pv.x,k);R.pivot.z=lerp(R.pivot.z,pv.z,k);R.pivot.y=lerp(R.pivot.y,pv.y,1-Math.exp(-11*dt));if(R.pivot.distanceToSquared(pv)>9)R.pivot.copy(pv);
    R.downK=damp(R.downK||0,c.down?1:0,3,dt);fly(R.yaw+(R.lookBack&&!aim?Math.PI:0),lerp(R.pitch,Math.min(R.pitch,-.62),R.downK),dir);right.set(-Math.cos(R.yaw),0,Math.sin(R.yaw));if(R.lookBack&&!aim)right.negate();
    const sho=lerp(CAM.shoulder,CAM.aimShoulder,R.aimK)*R.side*(S.indoors?.8:1);R.sh=damp(R.sh,sho,9,dt);
    want.copy(R.pivot).addScaledVector(right,R.sh);want.y+=.06+.06*R.aimK;const hs=blocked(R.pivot,tmp.copy(want).addScaledVector(right,Math.sign(R.sh)*.22),c.e);if(hs)want.copy(R.pivot).addScaledVector(right,Math.sign(R.sh)*Math.max(0,hs.distance-.24));
    let len=lerp(CAM.dist*R.zoom+R.sprintK*.7,CAM.aimDist,R.aimK);if(S.indoors)len=Math.min(len,2.5);if(R.pitch>.1&&!aim)len*=1-.35*clamp(R.pitch,0,1);if(cover&&!aim)len+=.35;len+=R.downK*1.1;
    back.copy(dir).negate();const free=boom(want,back,len,c.e);R.dist=free<R.dist?damp(R.dist,free,free<R.dist-.6?40:26,dt):damp(R.dist,Math.min(free,len),5,dt);if(R.dist>free)R.dist=free;
    R.want.p.copy(want).addScaledVector(back,R.dist);const g=ctx.sys.world.heightAt(R.want.p.x,R.want.p.z)+.22;if(R.want.p.y<g&&c.pos.y>g-2.5)R.want.p.y=g;
    const w=ctx.sys.world.waterAt?.(R.want.p.x,R.want.p.z);if(w!=null&&c.dive<.3&&R.want.p.y<w+.25&&c.pos.y>w-3)R.want.p.y=w+.25;
    tmp.copy(R.want.p).add(dir);look(R.want.p,tmp);R.want.f=lerp(CAM.fov+R.sprintK*(CAM.sprintFov-CAM.fov),CAM.aimFov-(S.special.on&&S.active.id==='bonnie'?12:0),R.aimK);
    R.occl=R.dist<.62?1:0}
  function first(c,dt){R.aimK=damp(R.aimK,S.aim.active&&S.aim.zoom?1:0,12,dt);R.bob+=dt*c.speed*1.75;fly(R.yaw+(R.lookBack?Math.PI:0),R.pitch,dir);const h=c.down?.35:c.mode==='swim'?1.5:c.crouch?1.12:1.64;R.ph=damp(R.ph,h,11,dt);const b=c.grounded&&c.mode==='ground'?Math.min(1,c.speed/4)*(1-R.aimK*.8):0;
    R.want.p.copy(c.pos);R.want.p.y+=R.ph+Math.abs(Math.sin(R.bob))*.045*b;right.set(-Math.cos(R.yaw),0,Math.sin(R.yaw));R.want.p.addScaledVector(right,Math.sin(R.bob)*.03*b);R.want.p.x+=Math.sin(R.yaw)*.17;R.want.p.z+=Math.cos(R.yaw)*.17;
    tmp.copy(R.want.p).add(dir);look(R.want.p,tmp);R.want.f=lerp(74,52,R.aimK);R.occl=c.mode==='ground'||c.mode==='cover'?0:1;R.first=true}
  const vehBasis=v=>{const o=v.object3D;if(o){o.updateWorldMatrix(true,false);o.getWorldQuaternion(vq)}else vq.setFromAxisAngle(UP,v.heading);return vq};
  const half=v=>v.data?.body?.halfExtents||v.data?.halfExtents||v.data?.dims||{x:.9,y:.8,z:2.2};
  function drive(c,v,dt){const he=half(v),sp=v.data?.body?.forwardSpeed??v.vel.dot(tmp.set(Math.sin(v.heading),0,Math.cos(v.heading)))??0,aim=S.aim.active&&S.aim.zoom,av=Math.abs(sp);R.aimK=damp(R.aimK,aim?1:0,9,dt);
    // heading the lens hangs behind: blends towards travel direction in a slide
    let base=v.heading;const vx=v.vel.x,vz=v.vel.z,vl=Math.hypot(vx,vz);if(vl>5&&sp>2)base=v.heading+clamp(wrap(Math.atan2(vx,vz)-v.heading),-.6,.6)*.45;
    if(R.chase==null||R.vehicle!==v){R.chase=base;R.vehicle=v;R.yaw=base;R.pitch=-.16;R.idle=9}
    const dy=wrap(base-R.chase);R.chase+=dy*(1-Math.exp(-(2.6+av*.12)*dt));
    if(aim||R.idle<1.6)R.driveFree=1;else R.driveFree=damp(R.driveFree??0,0,3,dt);
    if(R.driveFree<.02||(!aim&&R.idle>1.6)){R.yaw=dampAngle(R.yaw,R.chase,R.driveFree>.5?3:9,dt);R.pitch=damp(R.pitch,-.15,2.2,dt)}
    const yaw=R.lookBack&&!aim?v.heading+Math.PI:R.yaw,pit=R.lookBack&&!aim?-.13:R.pitch;fly(yaw,pit,dir);right.set(-Math.cos(yaw),0,Math.sin(yaw));
    pv.copy(v.pos);pv.y+=lerp(he.y+.95,he.y+1.0,R.aimK);if(aim){pv.addScaledVector(right,.75)}
    if(R.pivot.y<-9e3||R.pivot.distanceToSquared(pv)>64)R.pivot.copy(pv);else{R.pivot.x=pv.x;R.pivot.z=pv.z;R.pivot.y=damp(R.pivot.y,pv.y,10,dt)}
    const len=lerp(he.z*1.55+2.1+clamp(av/38,0,1)*1.5,he.z*.55+1.7,R.aimK)*R.zoom;back.copy(dir).negate();const free=boom(R.pivot,back,len,v);R.dist=free<R.dist?damp(R.dist,free,18,dt):damp(R.dist,Math.min(len,free),4,dt);
    R.want.p.copy(R.pivot).addScaledVector(back,R.dist);const g=ctx.sys.world.heightAt(R.want.p.x,R.want.p.z)+.45;if(R.want.p.y<g)R.want.p.y=g;
    tmp.copy(R.pivot).addScaledVector(dir,aim?40:6);if(!aim)tmp.y-=.1;look(R.want.p,tmp);R.want.f=lerp(62+clamp(av/40,0,1)*16,50,R.aimK);R.occl=0;
    if(av>22&&ctx.sys.world.surfaceAt)R.trauma=Math.max(R.trauma,Math.min(.2,(av-22)*.008))}
  function hood(c,v,dt,firstP){const he=half(v),H=.28+he.y*2;vehBasis(v);const seat=c.seat||0,eye=v.data?.eye;
    if(firstP){const st=v.vis?.t?.seats?.[seat];if(eye?.isVector3)tmp.copy(eye);else if(st)tmp.set(st[0],st[1]+.74,st[2]+.08);else tmp.set(seat%2?-.36:.36,H*.76,seat>1?-.8:-.1);if(seat%2&&eye?.isVector3)tmp.x=-tmp.x}else tmp.set(0,H*.74,he.z*.36);
    R.want.p.copy(tmp).applyQuaternion(vq).add(v.object3D?.getWorldPosition(tmp2)||v.pos);
    if(R.idle>1.4&&!(S.aim.active&&S.aim.zoom)){R.driveYaw=damp(R.driveYaw,0,5,dt);R.drivePitch=damp(R.drivePitch,0,5,dt)}
    eul.set(-(R.drivePitch-.04),R.driveYaw+(R.lookBack?Math.PI:0),0);q2.setFromEuler(eul);R.want.q.copy(vq).multiply(q2).multiply(q2.setFromAxisAngle(UP,Math.PI));
    dir.set(0,0,-1).applyQuaternion(R.want.q);R.yaw=Math.atan2(dir.x,dir.z);R.pitch=Math.asin(clamp(dir.y,-1,1));R.aimK=damp(R.aimK,S.aim.active&&S.aim.zoom?1:0,10,dt);R.want.f=lerp(74,54,R.aimK);R.occl=0;R.first=firstP;R.chase=null}
  function cinematic(c,v,dt){const t=v?v.pos:c.pos;R.cineT-=dt;const far=R.cinePos.distanceTo(t);if(R.cineT<=0||far>(v?75:22)){R.cineT=v?6.5:9;const s=(R.cineSide=-(R.cineSide||1)),h=v?v.heading:c.heading,sp=v?Math.hypot(v.vel.x,v.vel.z):c.speed;const ahead=v?14+sp*2.1:4+sp*1.6,off=v?6.5:3.2;
      R.cinePos.set(t.x+Math.sin(h)*ahead-Math.cos(h)*off*s,0,t.z+Math.cos(h)*ahead+Math.sin(h)*off*s);const g=ctx.sys.physics.groundAt(R.cinePos.x,R.cinePos.z,t.y+6);R.cinePos.y=Math.max(g,ctx.sys.world.waterAt?.(R.cinePos.x,R.cinePos.z)??-1e9)+(R.cineSide>0?.7:2.6);tmp.copy(t);tmp.y+=1.3;const hit=blocked(tmp,R.cinePos,v||c.e);if(hit)R.cinePos.copy(tmp).addScaledVector(tmp2,Math.max(1,hit.distance-.4))}
    R.want.p.copy(R.cinePos);tmp.copy(t);tmp.y+=v?.9:1.35;look(R.want.p,tmp);const L=R.want.p.distanceTo(tmp);R.want.f=clamp((v?7.5:3.2)/Math.max(L,1)*57,16,58);R.occl=0;R.yaw=v?v.heading:R.yaw}
  // ---- character switch: GTA V style pull-up, pan and drop, or a short swoop when both stand close by
  R.startSweep=(toChar,onDone)=>{const B=toChar.vehicle?.pos||toChar.pos,A=R.pos.clone(),D=Math.hypot(B.x-A.x,B.z-A.z),far=D>70;
    R.sweep={a:A,qa:R.quat.clone(),fa:R.fov,b:toChar,t:0,dur:far?3.5+Math.min(.9,D/3000):.62+D*.007,far,D,H:far?clamp(70+D*.05,80,170):0,yaw:R.yaw,step:0,onDone,swapped:false};if(!far){R.sweep.swapped=true}return far};
  const down=new THREE.Quaternion();
  function sweepStep(dt){const s=R.sweep;s.t+=dt/s.dur;const t=Math.min(1,s.t),T=s.b.vehicle?.pos||s.b.pos;
    if(!s.far){const k=smooth(t);tmp.copy(s.a).lerp(R.want.p,k);tmp.y+=Math.sin(Math.PI*k)*Math.min(5,.5+s.D*.09);R.want.p.copy(tmp);q2.copy(s.qa).slerp(R.want.q,k);R.want.q.copy(q2);R.want.f=lerp(s.fa,R.want.f,k)+Math.sin(Math.PI*k)*7}
    else{const H=s.H,LV=[H*.1,H*.36,H],stepY=(u)=>{const n=Math.min(2,Math.floor(u*3)),f=u*3-n;return{n,y:lerp(n?LV[n-1]:0,LV[n],easeOut(clamp(f*1.7,0,1)))+f*H*.012}};
      const yawB=s.b.vehicle?s.b.vehicle.heading:R.yaw;let n=0;
      const gA=s.a.y,gB=T.y;const nadir=yaw=>down.setFromEuler(eul.set(-Math.PI/2+.02,yaw+Math.PI,0));
      if(t<.34){const u=t/.34,r=stepY(u);n=r.n;R.want.p.set(s.a.x,gA+r.y,s.a.z);q2.copy(s.qa).slerp(nadir(s.yaw),easeOut(clamp(u*4,0,1)));R.want.q.copy(q2);R.want.f=lerp(s.fa,52,clamp(u*3,0,1))}
      else if(t<.64){const u=smooth((t-.34)/.3);n=3;R.want.p.set(lerp(s.a.x,T.x,u),lerp(gA,gB,u)+H*1.03+Math.sin(u*Math.PI)*H*.12,lerp(s.a.z,T.z,u));R.want.q.copy(nadir(s.yaw+wrap(yawB-s.yaw)*u));R.want.f=52}
      else if(t<.88){const u=(t-.64)/.24,r=stepY(1-u);n=4+Math.min(2,Math.floor(u*3));const lv=[H,H*.36,H*.1],i=Math.min(2,Math.floor(u*3)),f=u*3-i;R.want.p.set(T.x,gB+2+lerp(i?lv[i-1]:H*1.03,lv[i],easeOut(clamp(f*1.7,0,1))),T.z);R.want.q.copy(nadir(yawB));R.want.f=52;s.lp??=V();s.lp.copy(R.want.p)}
      else{const u=smooth((t-.88)/.12);n=7;tmp.copy(s.lp||R.want.p).lerp(R.want.p,u);R.want.p.copy(tmp);q2.copy(nadir(yawB)).slerp(R.want.q,u);R.want.q.copy(q2);R.want.f=lerp(52,R.want.f,u)}
      if(n!==s.step){s.step=n;if(n<7){ctx.sys.audio?.play?.('whoosh',{volume:.5});ctx.sys.render?.flash?.(0xfff1d0,.09)}}
      R.occl=0}
    if(t>=1){const f=s.onDone;R.sweep=null;f?.()}}
  const jitter=t=>Math.sin(t*37.1)*.6+Math.sin(t*61.7+1.3)*.4;
  R.input=(dx,dy,scale=1)=>{if(!dx&&!dy)return;R.idle=0;const v=S.active.vehicle;if(v&&(R.mode==='hood'||R.mode==='first')){R.driveYaw=clamp(R.driveYaw-dx*scale,-2.6,2.6);R.drivePitch=clamp(R.drivePitch-dy*scale,-.7,.6);return}R.yaw=wrap(R.yaw-dx*scale);R.pitch=clamp(R.pitch-dy*scale,-1.25,1.2)};
  R.update=dt=>{const c=S.active,v=c.vehicle;R.idle+=dt;R.first=false;
    const rc=R.recoil;rc.p+=rc.vp*dt;rc.y+=rc.vy*dt;rc.vp=damp(rc.vp,0,22,dt);rc.vy=damp(rc.vy,0,22,dt);const rp=rc.p,ry=rc.y;rc.p=damp(rc.p,0,7,dt);rc.y=damp(rc.y,0,7,dt);
    if(!v){R.vehicle=null;R.chase=null}
    if(R.mode==='cinematic'&&!S.aim.active)cinematic(c,v,dt);else if(v){if(R.mode==='hood'||R.mode==='first')hood(c,v,dt,R.mode==='first');else drive(c,v,dt)}else if(R.mode==='first'&&!c.down)first(c,dt);else third(c,dt);
    // gentle recentring when walking without touching the mouse
    if(!v&&R.idle>3.5&&c.speed>1.5&&!S.aim.active&&c.mode==='ground'&&R.mode==='third'){const d=wrap(c.heading-R.yaw);if(Math.abs(d)<2.4)R.yaw=wrap(R.yaw+clamp(d,-1,1)*.55*dt);R.pitch=damp(R.pitch,-.12,.4,dt)}
    if(R.sweep)sweepStep(dt);
    if(R.lock){const L=R.lock;R.want.p.copy(L.pos);if(L.quat)R.want.q.copy(L.quat);else look(L.pos,L.look||c.pos);R.want.f=L.fov||R.want.f;R.occl=0;R.first=false}
    if(R.blend){const b=R.blend;b.t+=dt/b.dur;if(b.t>=1)R.blend=null;else{const k=smooth(b.t);tmp.copy(b.p).lerp(R.want.p,k);R.want.p.copy(tmp);q2.copy(b.q).slerp(R.want.q,k);R.want.q.copy(q2);R.want.f=lerp(b.f,R.want.f,k)}}
    R.pos.copy(R.want.p);R.quat.copy(R.want.q);R.fov=R.blend||R.sweep||R.lock?R.want.f:damp(R.fov,R.want.f,10,dt);
    cam.position.copy(R.pos);cam.quaternion.copy(R.quat);if(rp||ry){eul.set(rp,ry,0);cam.quaternion.multiply(q2.setFromEuler(eul))}
    R.trauma=Math.max(0,R.trauma-dt*1.6);if(R.trauma>0&&!R.lock){const a=R.trauma*R.trauma*.055*(S.setting('cameraShake',1)),T=ctx.elapsed;eul.set(jitter(T)*a,jitter(T+9)*a,jitter(T+23)*a*1.4);cam.quaternion.multiply(q2.setFromEuler(eul))}
    const f=R.fov;if(Math.abs(cam.fov-f)>.01){cam.fov=f;cam.updateProjectionMatrix()}cam.updateMatrixWorld();
    // hide the body when the lens is inside it
    for(const k in S.chars){const h=S.chars[k],inside=h===c&&(R.occl>.5&&!R.lock&&!R.sweep||(R.first&&v))||(!R.first&&!v&&!h.vehicle&&!R.lock&&!R.sweep&&h!==c&&cam.position.distanceToSquared(tmp.copy(h.pos).setY(h.pos.y+1.3))<.36);if(h._hid!==inside){h._hid=inside;h.obj.visible=!inside}}
    R.fwd.set(0,0,-1).applyQuaternion(cam.quaternion)};
  return R}
