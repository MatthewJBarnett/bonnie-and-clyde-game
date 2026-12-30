import * as THREE from 'three';
import {KINDS} from './kinds.js';
import {clamp,wrap,V,d2,damp,rand,pick,headingTo} from './util.js';
import {plainGun} from './props.js';
// One lawman on foot: moving, shouting, taking cover, shooting, making the arrest.
const GUN={revolver:{n:[1,3],gap:.42,rest:[1.3,2.4],r:32,best:16,dmg:12},colt45:{n:[2,3],gap:.3,rest:[1.2,2.2],r:34,best:17,dmg:12},shotgun:{n:[1,1],gap:.9,rest:[1.5,2.4],r:26,best:11,dmg:7,pellets:7},rifle:{n:[1,2],gap:1.15,rest:[1.4,2.6],r:85,best:32,dmg:26},
 bar:{n:[3,6],gap:.13,rest:[2.1,3.4],r:80,best:30,dmg:16},thompson:{n:[4,8],gap:.09,rest:[1.8,3],r:45,best:18,dmg:9}};
const D=V(),O=V(),T=V(),N=V(),R=V();
export function createOfficers(S){
 const {ctx}=S;let n=0;const list=S.officers=[];const cap={radius:.33,height:1.78,stepHeight:.45,ignore:null};
 function standIn(){const g=new THREE.Group(),m=new THREE.MeshStandardMaterial({color:0x5b5238,roughness:.9}),k=new THREE.MeshStandardMaterial({color:0xc99d7c,roughness:.8});const add=(q,mt,y)=>{const h=new THREE.Mesh(q,mt);h.position.y=y;h.castShadow=true;g.add(h);return h};add(new THREE.CapsuleGeometry(.2,.9,4,10),m,.85);add(new THREE.SphereGeometry(.12,12,10),k,1.62);add(new THREE.CylinderGeometry(.19,.19,.02,16),m,1.7);const hand=new THREE.Group();hand.position.set(-.24,1.25,.3);g.add(hand);
  return{object3D:g,setMotion(){},play(c,o={}){if(c.startsWith('die'))g.rotation.x=-1.5;o.onEnd&&setTimeout(o.onEnd,400)},stop(){},attach(s,o){for(const c of[...hand.children])hand.remove(c);if(o)hand.add(o)},setOutfit(){},setMask(){},blood(){},face(){},lookAt(){},partAt:()=>'torso',update(){},dispose(){}}}
 function make(kind,pos,heading,o={}){const K=KINDS[kind];let rig=null;const preset=o.preset||K.preset;try{rig=ctx.sys.characters?.create?.({preset,seed:o.seed??(Math.random()*1e9|0),role:kind,outfit:o.outfit})}catch(e){ctx.reportError('law:rig',e)}if(!rig?.object3D)rig=standIn();
  const w=o.weapon||pick(K.weapons),hp=o.health||K.health;const e=ctx.entities.add({id:o.id,kind:'ped',pos:pos.clone?pos.clone():pos,heading,radius:.36,height:1.8,health:hp,maxHealth:hp,faction:K.faction,tags:['law',kind],object3D:rig.object3D,data:{rig,preset,role:K.faction==='ranger'?'ranger':kind,lawKind:kind,name:o.name||K.name,weapon:w,behavior:'scripted',owner:'law',gender:'m',essential:!!o.essential}});e.rig=rig;
  const q={e,rig,kind,K,w,G:GUN[w]||GUN.revolver,unit:null,st:'idle',vel:V(),vy:0,speed:0,goal:null,run:false,crouch:0,aim:0,pitch:0,fireT:rand(.6,1.6),burst:0,seeT:-9,firstSee:0,cover:null,coverT:0,detT:0,det:0,stuck:0,stun:0,bark:0,flank:(n%3)-1,n:n++,wander:null,wT:0,dead:0,look:null};
  e.onDamage=(a,i)=>hurt(q,a,i);e.onRemove=()=>{const k=list.indexOf(q);if(k>=0)list.splice(k,1);q.gone=true;q.blip?.remove?.();rig.dispose?.()};rig.object3D.position.copy(e.pos);rig.object3D.rotation.y=heading;if(!rig.object3D.parent)ctx.scene.add(rig.object3D);arm(q);list.push(q);
  q.blip=ctx.sys.hud?.blip?.({id:'law_'+e.id,entity:e,type:'police',color:K.faction==='ranger'?'#c8442e':'#4d86c9'})||null;return q}
 function arm(q){const C=ctx.sys.combat;try{if(C?.equip){C.give?.(q.e.id,q.w,200);C.equip(q.e,q.w);return}}catch(e){ctx.reportError('law:arm',e)}q.rig.attach?.('hand_r',plainGun(q.w))}
 function hurt(q,a,i){if(!q.e.alive)return a;if(q.e.data.essential){const left=q.e.health-a;if(left<30){q.e.health=30;q.wounded=true;q.st='retreat';return false}}if(i?.source&&S.isOurs(i.source)){q.seeT=S.now;const s=S.suspect(i.source);if(S.heat>=1)s.last.copy(i.source.pos)}
  if(a>4&&!q.e.data.vehicle){q.stun=Math.max(q.stun,i?.nonLethal?.8:clamp(a/60,.15,.5));q.rig.play?.('hit',{upper:true})}const left=q.e.health-a;q.rig.blood?.(clamp(1-left/q.e.maxHealth,0,1));if(left>0&&left<q.e.maxHealth*q.K.nerve&&!q.broke){q.broke=true;if(S.heat<4&&Math.random()<.55)give(q);else q.st='retreat'}return a}
 function give(q){q.st='surrender';q.e.data.behavior='surrender';q.e.data.surrendered=true;q.rig.attach?.('hand_r',null);q.rig.play?.('hands_up',{loop:true});S.bark(q.e,pick(['Don\'t shoot! I got a family!','I\'m done! Take the car!','It ain\'t worth it. I quit.']))}
 ctx.bus.on('death',({entity,dir})=>{const q=list.find(o=>o.e===entity);if(!q||q.died)return;q.died=true;q.st='dead';q.dead=0;q.blip?.remove?.();q.blip=null;const f=dir?dir.x*Math.sin(q.e.heading)+dir.z*Math.cos(q.e.heading)>0:Math.random()<.5;if(!q.e.data.vehicle)q.rig.play?.(f?'die_front':'die_back',{});
  for(const m of q.unit?.men||[])if(m!==q&&m.e.alive&&Math.random()<.5&&d2(m.e.pos,q.e.pos)<25){S.bark(m.e,pick(['Man down!','They killed him!','Damn you, Barrow!']));break}});
 // ---- walking
 function go(q,x,z,run,stop=.6){q.goal||=V();q.goal.set(x,0,z);q.run=run;q.stop=stop}
 function move(q,dt,camD){const e=q.e,p=e.pos;let want=0,h=e.heading;const g=q.goal;if(g&&q.stun<=0){const d=Math.hypot(g.x-p.x,g.z-p.z);if(d<q.stop){q.goal=null}else{h=Math.atan2(g.x-p.x,g.z-p.z);want=q.run?q.K.speed:q.crouch>.5?1.6:1.7;if(q.st==='arrest'&&d<3)want=Math.min(want,2.6)}}
  if(q.detT>0){q.detT-=dt;h+=q.det}q.speed=damp(q.speed,want,want?7:11,dt);if(q.speed<.03)q.speed=0;const face=q.look!=null&&!(q.run&&want>3)?q.look:want?h:q.look??e.heading;e.heading+=clamp(wrap(face-e.heading),-9*dt,9*dt);
  const mx=Math.sin(h)*q.speed,mz=Math.cos(h)*q.speed;q.vel.x=mx;q.vel.z=mz;const far=camD>130;if(q.speed>0||!q.settled||(ctx.frame+q.n)%20===0){if(far){p.x+=mx*dt;p.z+=mz*dt;p.y=ctx.sys.physics.groundAt?.(p.x,p.z,p.y+1)??ctx.sys.world.heightAt(p.x,p.z);q.settled=true}
   else{const ox=p.x,oz=p.z;q.vy=q.settled?-3:Math.max(-20,q.vy-18*dt);D.set(mx*dt,q.vy*dt,mz*dt);cap.ignore=e;const r=ctx.sys.physics.moveCapsule(p,D,cap);q.settled=!!r?.grounded;if(!Number.isFinite(p.x+p.y+p.z)){p.set(ox,ctx.sys.world.heightAt(ox,oz),oz)}if(p.y<ctx.sys.world.heightAt(p.x,p.z)-1.5&&ctx.sys.world.deckAt?.(p.x,p.z)==null)p.y=ctx.sys.world.heightAt(p.x,p.z);
    if(want>1){const m=Math.hypot(p.x-ox,p.z-oz);if(m<want*dt*.35){if((q.stuck+=dt)>.22&&q.detT<=0){q.stuck=0;q.tries=(q.tries||0)+1;q.det=(q.tries%2?1:-1)*(q.tries%4>1?1.9:1.15);q.detT=rand(.5,1.1)}}else q.stuck=Math.max(0,q.stuck-dt)}}}
  e.vel.set(mx,0,mz)}
 // ---- shooting
 const muzzle=(q,out)=>{const e=q.e,h=e.heading,v=e.data.vehicle;if(v){const s=e.data.seat%2?-1:1,H=v.heading,w=(v.data.halfExtents?.x||.8)+.18;out.set(e.pos.x,v.pos.y+1.32,e.pos.z);out.x+=Math.cos(H)*s*w*.45;out.z-=Math.sin(H)*s*w*.45;return out}return out.set(e.pos.x+Math.sin(h)*.5-Math.cos(h)*.14,e.pos.y+(q.crouch>.5?1.0:1.42),e.pos.z+Math.cos(h)*.5+Math.sin(h)*.14)};
 const aimAt=(q,s,out)=>{const c=S.carOf(s.e),p=s.e.pos;if(c){const w=c.data.body?.wheels;if(q.tyre&&w?.[q.tyreI]?.pos){const k=w[q.tyreI].pos;return out.set(k.x,k.y+.3,k.z)}return out.set(p.x,c.pos.y+1.05,p.z)}return out.set(p.x,p.y+(s.e.data?.crouch||s.e.data?.net?.crouch||(s.e===ctx.sys.player?.entity&&ctx.sys.player.crouching)?.75:1.15),p.z)};
 function shoot(q,s,origin,target,K){const d=origin.distanceTo(target),tv=S.carOf(s.e)?.vel||s.e.vel,moving=Math.min(1.6,tv.length()*.07),learn=1+1.7*Math.exp(-Math.max(0,S.now-q.firstSee)/2.2);let c=(K||q.K).aim*(1+moving)*learn*(q.e.data.vehicle?1.9:1)*(q.speed>1?1.6:1)*S.difficulty()*(S.isHuman(s.e)?1:1.5);if(ctx.sys.environment?.visibility)c*=1+(1-clamp(ctx.sys.environment.visibility,.3,1));
  D.copy(target).sub(origin).normalize();N.set(-D.z,0,D.x);const a=(Math.random()+Math.random()-1)*c,b=(Math.random()+Math.random()-1)*c*.8;D.addScaledVector(N,a);D.y+=b;D.normalize();const C=ctx.sys.combat,ped=q.e;
  let done=false;if(C?.fire)try{done=C.fire(ped,{origin:origin.clone(),dir:D.clone(),weapon:q.w})!==false}catch(e){ctx.reportError('law:fire',e)}
  if(!done&&!C?.fire){const g=q.G,ph=ctx.sys.physics;for(let i=0;i<(g.pellets||1);i++){R.copy(D);if(g.pellets){R.x+=rand(-.04,.04);R.y+=rand(-.03,.03);R.z+=rand(-.04,.04);R.normalize()}const hit=ph.raycast(origin,R,g.r*1.6,{ignore:[ped,ped.data.vehicle].filter(Boolean)});if(hit?.entity)ctx.entities.damage(hit.entity,g.dmg,{source:ped,weapon:q.w,point:hit.point,dir:R.clone(),part:hit.part,wheel:hit.wheel})}ctx.bus.emit('weapon:fired',{ped,weapon:q.w,pos:origin.clone(),loud:true});ctx.sys.audio?.play?.(q.w,{pos:origin,volume:1});ctx.sys.render?.addLight?.({pos:origin.clone(),color:0xffc27a,intensity:30,range:9,life:.06})}
  q.rig.play?.('fire',{upper:true});S.shots.push(S.now);void d}
 S.shoot=shoot;
 const tokens=()=>{while(S.shots.length&&S.now-S.shots[0]>.7)S.shots.shift();return S.shots.length};
 function gunfight(q,s,dt,d){const sees=S.now-(q.e.data.lawSees?.[s.id]||-9)<.9;if(sees){if(S.now-q.seeT>4)q.firstSee=S.now;q.seeT=S.now}if(s.e.data?.down||s.e.data?.surrendered||S.surrendered.has(s.id)||!s.e.alive){q.burst=0;return sees}
  q.fireT-=dt;if(!sees||d>q.G.r||S.holdFire>S.now){q.burst=0;return sees}if(q.fireT>0||q.stun>0)return true;
  if(q.burst<=0){if(tokens()>=2+Math.ceil(S.heat)){q.fireT=.35;return true}q.burst=Math.round(rand(q.G.n[0],q.G.n[1]));const c=S.carOf(s.e);q.tyre=c&&c.vel.length()>5&&Math.random()<.45;q.tyreI=Math.random()*4|0;
   muzzle(q,O);aimAt(q,s,T);D.copy(T).sub(O);const L=D.length();D.normalize();const hit=ctx.sys.physics.raycast(O,D,L-.5,{ignore:q.e});if(hit&&hit.distance<L-2.4&&(!hit.entity||hit.entity.data?.lawKind||hit.entity.kind==='ped'&&!S.isOurs(hit.entity)||hit.entity.data?.law)){q.burst=0;q.fireT=.3;q.blocked=(q.blocked||0)+1;return true}q.blocked=0}
  muzzle(q,O);aimAt(q,s,T);shoot(q,s,O,T);q.burst--;q.fireT=q.burst>0?q.G.gap*rand(.85,1.25):rand(...q.G.rest)*(S.heat>=4?.8:1);return true}
 // ---- a place to shoot from: behind our own car, or out on a flank
 const bad=(x,z)=>{const w=ctx.sys.world;return w.waterAt?.(x,z)!=null&&w.deckAt?.(x,z)==null};
 function position(q,s,d){const t=s.e.pos,car=q.unit?.car,ex=q.e.pos;let best=null;if(car&&car.alive!==false&&d2(car.pos,t)>7&&d2(car.pos,t)<q.G.r&&q.flank===0||car&&!q.triedCar&&d2(car.pos,ex)<9&&d2(car.pos,t)>8){q.triedCar=true;const a=headingTo(t,car.pos),off=(q.unit.men.indexOf(q)-(q.unit.men.length-1)/2)*1.35,hw=(car.data.halfExtents?.z||2.2),al=Math.abs(Math.cos(a-car.heading)),r=(car.data.halfExtents?.x||.8)*(1-al)+hw*al+.75;best=V(car.pos.x+Math.sin(a)*r+Math.cos(a)*off,0,car.pos.z+Math.cos(a)*r-Math.sin(a)*off);q.behind=true}
  else{q.behind=false;const a=headingTo(t,ex)+q.flank*rand(.35,.8),r=clamp(d*.8,q.G.best*.65,q.G.best*1.25);for(const k of[0,.5,-.5,1,-1]){const x=t.x+Math.sin(a+k)*r,z=t.z+Math.cos(a+k)*r;if(!bad(x,z)){best=V(x,0,z);break}}best||=V(ex.x,0,ex.z)}
  return best}
 function shout(q,L,gap=6){if(S.now-(S.shoutT||-9)<2.2||S.now-q.bark<gap)return;S.shoutT=S.now;q.bark=S.now;S.bark(q.e,pick(L))}
 function think(q,dt){const e=q.e,u=q.unit,b=e.data.behavior;q.stun=Math.max(0,q.stun-dt);
  if(b!=='scripted'&&b!=='hostile'&&b!=='surrender'&&q.st!=='calm'&&q.st!=='surrender'){q.st='calm';q.calmT=25}// somebody talked him round
  if(q.st==='calm'){q.aim=0;q.crouch=0;q.look=null;q.calmT-=dt;if(!q.goal){q.wT-=dt;if(q.wT<0){q.wT=rand(2,5);go(q,e.pos.x+rand(-9,9),e.pos.z+rand(-9,9),false)}}if(q.calmT<=0){q.st='idle';e.data.behavior='scripted'}return}
  if(q.st==='surrender'){q.goal=null;q.aim=0;return}
  if(q.st==='retreat'){q.aim=0;const s=S.targetFor(e.pos);if(!q.goal&&s){const a=headingTo(s.e.pos,e.pos)+rand(-.5,.5);go(q,e.pos.x+Math.sin(a)*30,e.pos.z+Math.cos(a)*30,true)}q.look=null;return}
  if(q.st==='lurk'){q.goal=null;q.crouch=1;q.aim=0;return}
  if(q.st==='board')return;// the unit steers him back to the car
  const s=S.heat>=1&&!S.disabled||S.ambushHot?S.targetFor(e.pos,true):null;
  if(!s){// off duty or lost them
   q.aim=0;q.crouch=0;e.data.behavior='scripted';if(u?.post&&!q.goal){const k=u.men.indexOf(q);const px=u.post.x+Math.cos(u.post.h)*(k-.5)*1.6,pz=u.post.z-Math.sin(u.post.h)*(k-.5)*1.6;if(d2({x:px,z:pz},e.pos)>1.2)go(q,px,pz,false);else q.look=u.post.h}else if(u?.leaving&&!q.goal){const a=u.leaving+rand(-.3,.3);go(q,e.pos.x+Math.sin(a)*25,e.pos.z+Math.cos(a)*25,false);q.look=null}return}
  const sus=S.suspect(s.e),d=d2(e.pos,s.e.pos),hot=sus.seen,car=S.carOf(s.e);e.data.behavior=S.lethal?'hostile':'scripted';
  if(!hot){// sweep the search zone on foot
   q.aim=damp(q.aim,.0,4,dt);q.crouch=0;q.look=null;shout(q,q.K.lost,14);if(!q.goal){if((q.wT-=dt)<0){q.wT=rand(.6,2.2);if(!q.beenLast&&d2(sus.last,e.pos)<140){q.beenLast=true;go(q,sus.last.x+rand(-3,3),sus.last.z+rand(-3,3),true,2)}else{const z=S.search?.zones[0]||{pos:e.pos,r:25},a=rand(0,6.28),r=Math.min(z.r,45)*Math.sqrt(Math.random()),x=(d2(z.pos,e.pos)<70?z.pos.x:e.pos.x)+Math.sin(a)*r,zz=(d2(z.pos,e.pos)<70?z.pos.z:e.pos.z)+Math.cos(a)*r;if(!bad(x,zz))go(q,x,zz,Math.random()<.35,1.5)}}else q.look=e.heading+Math.sin(S.now*1.3+q.n)*.05}return}
  q.beenLast=false;const face=headingTo(e.pos,s.e.pos);const cuff=s.e.data?.down||S.surrendered.has(s.id)||!S.lethal;
  if(cuff){S.arrest.approach(q,s,dt,d,face);return}
  q.look=face;q.aim=1;const dy=s.e.pos.y+1.1-(e.pos.y+1.4);q.pitch=Math.atan2(dy,Math.max(1,d));shout(q,q.K.halt,9);const sees=gunfight(q,s,dt,d);
  q.coverT-=dt;if(q.coverT<=0||(!sees&&S.now-q.seeT>2.5&&q.coverT<3)||q.blocked>2||d>q.G.r*.95){q.blocked=0;q.coverT=rand(5,9);const p=!sees&&S.now-q.seeT>2.5?V(s.e.pos.x+rand(-6,6),0,s.e.pos.z+rand(-6,6)):position(q,s,d);q.cover=p;go(q,p.x,p.z,true,.5)}
  if(!q.goal){const peek=q.behind&&(q.fireT>.55||!sees);q.crouch=damp(q.crouch,peek?1:q.behind?.3:q.flank?.0:.6,6,dt);if(car&&car.vel.length()<2&&d>14&&S.now-q.seeT<1&&!q.behind&&Math.random()<dt*.2)q.coverT=0}else q.crouch=damp(q.crouch,0,8,dt)}
 function update(dt){const cam=ctx.camera.position;for(let i=list.length-1;i>=0;i--){const q=list[i],e=q.e,rig=q.rig;if(e.removed)continue;const camD=e.pos.distanceTo(cam);
   if(!e.alive){q.dead+=dt;e.data.lawMute=true;if(!e.data.vehicle)rig.object3D.position.copy(e.pos);rig.update?.(dt,camD);if(q.dead>45&&camD>60||q.dead>180){if(e.data.vehicle)S.cars.exit(e);ctx.entities.remove(e)}continue}
   const v=e.data.vehicle;if(v){q.goal=null;q.st=q.st==='board'?'idle':q.st;q.aim=0;const s=S.heat>=1&&S.lethal&&!v.data.turret?S.targetFor(e.pos,true):null;if(s&&S.suspect(s.e).seen&&e.data.seat!==0){gunfight(q,s,dt,d2(e.pos,s.e.pos))}rig.setMotion?.({speed:0,strafe:0,crouch:0,aim:s&&e.data.seat!==0?.6:0,aimPitch:0,air:0,swim:0,limp:0});if(camD<220)rig.update?.(dt,camD);continue}
   think(q,dt);if(e.data.launched)continue;move(q,dt,camD);const rel=wrap(Math.atan2(q.vel.x,q.vel.z)-e.heading),o=rig.object3D;o.position.copy(e.pos);o.rotation.set(0,e.heading,0);e.data.crouch=q.crouch>.5;q.m||={speed:0,strafe:0,crouch:0,aim:0,aimPitch:0,air:0,swim:0,limp:0};const m=q.m;m.speed=q.speed*Math.cos(rel);m.strafe=-q.speed*Math.sin(rel);m.crouch=q.crouch;m.aim=q.run&&q.speed>3.2?0:q.aim;m.aimPitch=q.pitch;m.limp=e.health<e.maxHealth*.35?.7:0;if(camD<260){rig.setMotion?.(m);rig.update?.(dt,camD)}}}
 return{make,go,update,list,shout,muzzle,give}}
