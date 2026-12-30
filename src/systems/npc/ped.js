import * as THREE from 'three';
import {V,clamp,damp,wrap,dist,rnd,headingTo} from './util.js';
import {PRESETS,presetOf,makeName,FULL,GUNS,isGun} from './presets.js';
import {standin} from './standin.js';
const mv=V(),head=V(),q=V();
export const BEHAVIORS=new Set(['idle','wander','guard','sit','work','follow','flee','hostile','cower','surrender','drive','scripted']);
// Creating, moving, animating, hurting and removing people. No decisions here.
export function createPeds(S){const {ctx}=S,list=[],pool=new Map();let seq=1,pooled=0;
 const poolKey=o=>o.preset+'|'+(o.outfit||'')+'|'+(o.gender||'');
 function rigFor(o){const k=poolKey(o),free=pool.get(k);if(free?.length&&!o.unique){pooled--;const r=free.pop();r.object3D.visible=true;return r}
  let r=null;try{r=ctx.sys.characters?.create?.({preset:o.preset,seed:o.seed,gender:o.gender,outfit:o.outfit,role:o.role})}catch(e){ctx.reportError('npc:rig',e)}
  if(!r?.object3D)r=standin({gender:o.gender,seed:o.seed});r._npcKey=k;return r}
 function giveBack(b){const r=b.rig;b.rig=null;if(!r)return;r.object3D.parent?.remove(r.object3D);try{r.stop?.();for(const c of['die_front','die_back','hands_up','cower','sit','sleep',b.clip])if(c)r.stop?.(c);r.attach?.('hand_r',null);r.attach?.('hand_l',null);r.blood?.(0);r.setMask?.(false);r.face?.('neutral');r.lookAt?.(null);r.setMotion?.({speed:0,strafe:0,crouch:0,aim:0,aimPitch:0,air:0,swim:0,limp:0})}catch(e){ctx.reportError('npc:pool',e)}
  if(pooled<36&&!b.unique){(pool.get(r._npcKey)||pool.set(r._npcKey,[]).get(r._npcKey)).push(r);pooled++}else r.dispose?.()}
 const defGun=new THREE.BoxGeometry(.035,.05,.42).translate(0,0,.16),gunMat=new THREE.MeshStandardMaterial({color:0x24211e,roughness:.45,metalness:.7});
 // Show or hide the weapon in the hand; people carry it holstered until they mean it.
 function draw(b,on){on=!!(on&&b.weapon);if(b.drawn===on)return;b.drawn=on;const C=ctx.sys.combat;if(C?.equip){try{C.equip(b.e,on?b.weapon:'fists')}catch(e){ctx.reportError('npc:equip',e)}}else b.rig.attach?.('hand_r',on&&b.weapon!=='fists'?new THREE.Mesh(defGun,gunMat):null);b.e.data.drawn=on}
 function arm(b,w){b.weapon=w||null;b.e.data.weapon=w||null;b.mag=GUNS[w]?.mag||0;b.drawn=null;draw(b,false)}

 function spawn(o={}){const preset=o.preset||(o.role&&PRESETS[o.role]?o.role:'man_town'),D=presetOf(preset),seed=o.seed??(Math.random()*1e9>>>0),r=ctx.makeRng(seed),gender=o.gender||(D.f||/woman|waitress|nurse|widow/.test(preset)?'f':'m');
  const faction=o.faction||D.faction,p=o.pos||{x:0,z:0},pos=V(p.x,0,p.z);pos.y=ctx.sys.physics.groundAt(p.x,p.z,(Number.isFinite(p.y)?p.y:ctx.sys.world.heightAt(p.x,p.z))+1);
  const rig=rigFor({preset,seed,gender,outfit:o.outfit,role:o.role,unique:!!FULL[preset]||o.essential}),hp=o.health||D.health;let id=o.id;if(!id){do id='npc_'+(seq++).toString(36);while(ctx.entities.get(id))}
  const weapon=o.weapon===undefined?(faction==='civilian'?null:D.weapon||null):o.weapon,name=o.name||FULL[preset]||makeName(r,gender==='f');
  const b={id,preset,rig,seed,pos,unique:!!FULL[preset],heading:o.heading??rnd(-3,3),vx:0,vz:0,vy:0,sx:0,sz:0,speed:0,want:0,crouch:false,aim:false,pitch:0,face:null,path:null,pi:0,goal:null,beh:'idle',opts:{},bt:0,think:Math.random()*.3,lod:0,acc:0,clip:null,clipLoop:false,upper:null,weapon:null,drawn:null,mag:0,limp:0,armHurt:0,grounded:true,stuck:0,lx:pos.x,lz:pos.z,sep:Math.random()*.2,settle:0,
   walk:D.walk*rnd(.9,1.12),brave:clamp((o.brave??D.brave)+r.range(-.15,.15),0,1),skill:clamp(o.skill??o.accuracy??D.aim,0,1),nosy:r(),sym:o.sympathy??r.range(-.3,.3),ambient:!!o.ambient,persona:o.persona||null,look:null,lookT:0,talkT:rnd(4,25),seen:new Map(),aware:0};
  const e=b.e=ctx.entities.add({id,kind:'ped',pos,heading:b.heading,radius:.32,height:1.8,health:o.hp??hp,maxHealth:hp,faction,tags:[...(o.tags||[]),...(o.ambient?['ambient']:[])],object3D:rig.object3D,data:{rig,preset,role:o.role||preset,name,gender,seed,behavior:'idle',weapon,essential:!!(o.essential??D.essential),outfit:o.outfit||null}});
  e.rig=rig;b.pos=e.pos;Object.defineProperty(e,'ai',{value:b,configurable:true});e.onDamage=(n,i)=>hurt(b,n,i||{});e.onRemove=()=>removed(b);arm(b,weapon);rig.object3D.position.copy(e.pos);rig.object3D.rotation.set(0,b.heading,0);ctx.scene.add(rig.object3D);rig.update?.(.01,20);
  S.byId.set(id,b);list.push(b);ctx.bus.emit('npc:spawn',{id,preset,faction});return b}
 function removed(b){b.gone=true;S.byId.delete(b.id);const i=list.indexOf(b);if(i>=0){list[i]=list[list.length-1];list.pop()}b.goal?.done?.(false);b.goal=null;S.onRemoved?.(b);if(b.e.data.vehicle)try{ctx.sys.vehicles?.exit?.(b.e)}catch{}giveBack(b)}
 const remove=b=>{if(!b.gone)ctx.entities.remove(b.e)};

 // ---- harm
 function hurt(b,n,info){const e=b.e;if(b.puppet){S.net.hurt(b,n,info);return false}if(b.ko)return false;const src=info.source?.kind==='vehicle'?info.source.data?.driver||info.source:info.source;
  const by=S.byId.get(src?.id);if(by&&by.e.faction===e.faction&&!by.opts.betray&&info.weapon!=='explosion')return false;
  b.hurtT=ctx.elapsed;b.lastHurt=src||null;if(info.part==='leg')b.limp=Math.min(1,b.limp+n/40);if(info.part==='arm')b.armHurt=Math.min(1,b.armHurt+n/40);
  if(info.nonLethal&&e.health-n<=0){knock(b,src);return Math.max(0,e.health-1)}
  if(e.data.essential&&e.health-n<=0){if(S.gang.isMember(b.id))S.gang.fall(b);else S.brain.set(b,'surrender',{wounded:true});return Math.max(0,e.health-1)}
  if(S.gang.isMember(b.id)&&e.health-n<=0){S.gang.fall(b);return Math.max(0,e.health-1)}
  b.rig?.blood?.(clamp(1-(e.health-n)/e.maxHealth,.1,1));if(n>5&&!b.clipLoop&&!e.data.vehicle)b.rig?.play?.('hit',{upper:b.speed>1});b.rig?.face?.('pain');S.brain.onHurt(b,src,n,info);return n}
 function knock(b,src){b.ko=rnd(35,60);b.e.data.ko=true;S.brain.set(b,'scripted',{ko:true});halt(b);loop(b,null);b.rig?.play?.('die_back',{});b.e.data.low=true;S.senses.stimulus({type:'body',pos:b.pos,radius:16,source:src,victim:b.e});ctx.bus.emit('npc:knockout',{id:b.id,by:src?.id||null})}
 function die(b,info){if(b.dead)return;b.dead=true;b.deadAt=ctx.elapsed;b.goal?.done?.(false);b.goal=null;b.path=null;b.aim=false;b.e.data.low=true;b.e.data.behavior='dead';S.robbery.release(b,true);if(!b.e.data.vehicle){loop(b,null);const f=info?.dir&&info.dir.x*Math.sin(b.heading)+info.dir.z*Math.cos(b.heading)>0;b.rig?.setMotion?.({speed:0,strafe:0,crouch:0,aim:0,limp:0});b.rig?.play?.(f?'die_front':'die_back',{})}b.rig?.blood?.(1);b.rig?.face?.('dead');S.brain.onDeath(b,info)}

 // ---- animation helpers
 // A held pose or repeating action; null returns to standing and walking.
 function loop(b,clip,o){if(b.clip===clip)return;if(b.clip)b.rig?.stop?.(b.clip);b.clip=clip;b.clipLoop=!!clip;b.e.data.low=clip==='sit'||clip==='cower'||clip==='sleep';if(clip)b.rig?.play?.(clip,{loop:true,...o})}
 const act=(b,clip,o)=>b.rig?.play?.(clip,o||{});
 const halt=b=>{b.want=0;b.path=null;b.pi=0};
 const lookAt=(b,p,t=2.5)=>{b.look=p;b.lookT=t};

 // ---- travel. Returns true if a path was set.
 function go(b,to,{run=false,speed,avoid,stop=.6,direct=false}={}){b.want=speed??(run?rnd(3.9,4.6):b.walk);b.stopAt=stop;b.path=direct?[{x:to.x,z:to.z}]:S.nav.route(b.pos,to,{lane:clamp((b.seed%100)/100-.5,-.5,.5)*1.3,avoid});b.pi=0;b.dest=to;b.stuck=0;b.arrived=false;b.waitT=0;b.detours=0;return true}
 const arrived=b=>{b.path=null;b.want=0;b.arrived=true};
 const groundOpts={radius:.3,height:1.75,stepHeight:.45,ignore:e=>e.kind==='ped'||e.kind==='animal'};
 // Steering for one step: path following, giving way, keeping apart.
 function steer(b,dt){let tx=0,tz=0,sp=0;const e=b.e;
  if(b.path&&b.want>0){let w=b.path[b.pi],dx=w.x-b.pos.x,dz=w.z-b.pos.z,L=Math.hypot(dx,dz);const lastP=b.pi===b.path.length-1,r=lastP?b.stopAt:b.want>3?1.1:.75;
   if(L<r){if(lastP){arrived(b);return steer(b,dt)}b.pi++;b.stuck=0;w=b.path[b.pi];dx=w.x-b.pos.x;dz=w.z-b.pos.z;L=Math.hypot(dx,dz);if(w.cross)b.kerb=true}
   if(b.kerb){if(b.want<3&&b.waitT<9&&S.cars.length&&S.senses.carComing(b.pos,w)){b.waitT+=dt;b.vx*=.8;b.vz*=.8;b.face=headingTo(b.pos,w);b.sx=b.sz=0;return}b.kerb=false;b.waitT=0;b.face=null}
   tx=dx/(L||1);tz=dz/(L||1);sp=b.want*(1-b.limp*.45);if(lastP&&L<1.6&&b.want<3)sp*=.6;
   if((b.sep-=dt)<=0){b.sep=b.lod?.45:.16;b.sx=b.sz=0;const ax=b.pos.x+tx*1.5,az=b.pos.z+tz*1.5;for(const o of ctx.entities.near(b.pos.x,b.pos.z,3.6)){if(o===e||!o.alive||o.data?.vehicle||o.id===b.opts.pair)continue;if(o.kind==='vehicle'){const he=o.data?.body?.halfExtents;if(!he)continue;const s=Math.sin(o.heading),k=Math.cos(o.heading),px=ax-o.pos.x,pz=az-o.pos.z;if(Math.abs(px*k-pz*s)<he.x+.4&&Math.abs(px*s+pz*k)<he.z+.4){const g=(o.pos.x-b.pos.x)*-tz+(o.pos.z-b.pos.z)*tx>=0?-1:1;b.sx+=-tz*g*1.3;b.sz+=tx*g*1.3}continue}
      if(o.kind!=='ped')continue;const ox=o.pos.x-b.pos.x,oz=o.pos.z-b.pos.z,l=Math.hypot(ox,oz)||.1;if(ox*tx+oz*tz<-.1)continue;if(l>1.7)continue;const side=ox*-tz+oz*tx,k=(1.7-l)*.7;b.sx+=-tz*(side>=0?-1:1)*k-ox/l*k*.35;b.sz+=tx*(side>=0?-1:1)*k-oz/l*k*.35}}
   if(b.sx||b.sz){tx+=b.sx;tz+=b.sz;const l=Math.hypot(tx,tz)||1;tx/=l;tz/=l}
   // not getting anywhere: search a way round, then give up
   const got=Math.hypot(b.pos.x-b.lx,b.pos.z-b.lz);b.lx=b.pos.x;b.lz=b.pos.z;if(got<sp*dt*.35)b.stuck+=dt;else b.stuck=Math.max(0,b.stuck-dt);
   if(b.stuck>.7&&S.budget.grid>0){S.budget.grid--;b.stuck=0;b.detours++;let k=b.pi;while(k<b.path.length-1&&Math.hypot(b.path[k].x-b.pos.x,b.path[k].z-b.pos.z)<9)k++;const g=S.nav.grid(b.pos,b.path[k]);if(g&&!(g.partial&&b.detours>4)){b.path=[...g,...b.path.slice(k+(g.partial?0:1))];b.pi=0}else if(b.detours>5){b.failed=true;arrived(b)}}}
  const k=1-Math.exp(-dt*(b.want>3?7:9));b.vx+=(tx*sp-b.vx)*k;b.vz+=(tz*sp-b.vz)*k}
 function move(b,dt){const e=b.e;if(e.data.vehicle||e.data.launched){b.vx=b.vz=0;return}
  if(b.held){return}steer(b,dt);if(b.push){b.vx+=b.push.x;b.vz+=b.push.z;b.push=null}
  let v=Math.hypot(b.vx,b.vz);if(v<.02&&!b.path){b.vx=b.vz=0;v=0}
  if(v>0||!b.grounded||(b.settle-=dt)<=0){b.settle=.6+Math.random()*.3;
   if(b.lod<2){b.vy=b.grounded?-1.5:Math.max(-20,b.vy-9.8*dt);mv.set(b.vx*dt,b.vy*dt,b.vz*dt);const r=ctx.sys.physics.moveCapsule(b.pos,mv,groundOpts);b.grounded=r.grounded;if(r.grounded)b.vy=0;b.surface=r.surface}
   else{b.pos.x+=b.vx*dt;b.pos.z+=b.vz*dt;b.pos.y=ctx.sys.physics.groundAt(b.pos.x,b.pos.z,b.pos.y+.9);b.grounded=true}
   if(b.pos.y<-200||!Number.isFinite(b.pos.x+b.pos.y+b.pos.z)){if(!Number.isFinite(b.pos.x))b.pos.set(b.lx||0,0,b.lz||0);b.pos.y=ctx.sys.world.heightAt(b.pos.x,b.pos.z)}
   const w=ctx.sys.world.waterAt?.(b.pos.x,b.pos.z);b.swim=w!=null&&w-b.pos.y>1.25;if(b.swim){b.pos.y=w-1.3;b.grounded=true}}
  let to=b.face;if(to==null&&v>.25)to=Math.atan2(b.vx,b.vz);if(to!=null)b.heading+=wrap(to-b.heading)*(1-Math.exp(-dt*(b.aim?14:v>3?9:6)));e.heading=b.heading;e.vel.set(b.vx,b.vy,b.vz);b.speed=v}
 const M={speed:0,strafe:0,crouch:false,aim:false,aimPitch:0,air:false,swim:false,limp:0};
 function animate(b,dt,camD){const o=b.e.object3D,r=b.rig;if(!r)return;const seated=b.e.data.vehicle;
  if(!seated&&!b.e.data.launched&&o){o.position.copy(b.pos);o.rotation.set(0,b.heading,0)}
  if(!b.dead&&!seated&&!b.ko){if(b.clipLoop&&b.speed>.3&&b.clip!=='hands_up'&&b.clip!=='carry'&&b.clip!=='talk'&&b.clip!=='smoke')loop(b,null);const s=Math.sin(b.heading),k=Math.cos(b.heading);M.speed=b.vx*s+b.vz*k;M.strafe=-b.vx*k+b.vz*s;M.crouch=b.crouch;M.aim=b.aim;M.aimPitch=b.pitch;M.air=!b.grounded&&b.vy<-3;M.swim=!!b.swim;M.limp=b.limp;r.setMotion(M)}
  if(b.lookT>0){b.lookT-=dt;if(b.look&&b.lookT>0){const p=b.look.pos||b.look;head.set(p.x,(p.y||0)+1.55,p.z);r.lookAt?.(head)}else{b.look=null;r.lookAt?.(null)}}
  r.update?.(dt,camD)}
 return{list,spawn,remove,go,halt,loop,act,lookAt,move,animate,draw,arm,die,knock,get pooled(){return pooled}}}
