// One world for everyone: the host's game runs townspeople, vehicles and animals, and the others see copies of them.
// The host sends what is near any other player ten times a second. A guest asks once for the description of anything it has not met.
import {createInterpolator} from './interp.js';
import {EDGE,num,round} from './util.js';
const KINDS=new Set(['ped','vehicle','animal']),RANGE=260,LIMIT=200,GONE=1500,EVERY=100;
const WORDS=['kind','preset','model','name','faction','gender','outfit','role','plate','weapon','species'],text=v=>typeof v==='string'&&v.length<=48?v:undefined;
export function createMirror(ctx,{link,isPlayer,entityOf}){
 const makers=new Map(),copies=new Map(),unknown=new Set(),pose={x:0,y:0,z:0,h:0,speed:0};let last=0,asked=0;
 const shared=e=>KINDS.has(e.kind)&&!isPlayer(e)&&!e.tags.has('copy')&&!e.tags.has('local');
 const describe=e=>{const d=e.data||{},o={id:e.id,mhp:e.maxHealth,r:e.radius,hgt:e.height};for(const w of WORDS){const v=text(w==='kind'||w==='faction'?e[w]:d[w]);if(v)o[w]=v}
  for(const w of ['seed','age','color'])if(Number.isFinite(d[w])||text(d[w]))o[w]=d[w];return o};
 const drop=id=>{const c=copies.get(id);if(!c)return;copies.delete(id);c.maker.remove?.(c.made);if(!c.entity.removed)ctx.entities.remove(c.entity)};
 // How to build a copy. A system can take over a kind with register(kind,{create(info,pos)->{entity,...},update?(made,pose,dt),remove?(made)}).
 makers.set('ped',{create(info,pos){const rig=ctx.sys.characters?.create?.({preset:info.preset,seed:info.seed??info.id,gender:info.gender,age:info.age,outfit:info.outfit,role:info.role});if(!rig?.object3D)return null;ctx.scene.add(rig.object3D);
   return{rig,motion:{speed:0,strafe:0,crouch:false,aim:false,aimPitch:0},entity:ctx.entities.add({id:ctx.entities.get(info.id)?undefined:info.id,kind:'ped',pos,faction:info.faction,object3D:rig.object3D,data:{rig,preset:info.preset,name:info.name,role:info.role}})}},
  update(m,p,dt){const e=m.entity;m.motion.speed=p.speed;if(e.alive!==m.was){m.was=e.alive;e.alive?m.rig.stop?.('die_back'):m.rig.play?.('die_back',{})}m.rig.setMotion?.(m.motion);m.rig.update?.(dt,ctx.camera.position.distanceTo(e.pos))},remove(m){m.rig.dispose?.()}});
 makers.set('vehicle',{create(info,pos){const e=ctx.sys.vehicles?.spawn?.(info.model,pos,0,{id:info.id,copy:true,color:info.color,plate:info.plate});return e?{entity:e}:null},update(m){const e=m.entity;e.data.body?.setPose?.(e.pos,e.heading)}});
 return{copies,register(kind,maker){if(KINDS.has(kind))makers.set(kind,maker)},
  // --- host
  publish(now,players){if(now-last<EVERY)return;last=now;const near=new Map();
   for(const p of players)for(const e of ctx.entities.near(p.pos.x,p.pos.z,RANGE,shared)){const d=(e.pos.x-p.pos.x)**2+(e.pos.z-p.pos.z)**2;if(!(near.get(e)<=d))near.set(e,d)}
   let list=[...near.keys()];if(list.length>LIMIT)list=list.sort((a,b)=>near.get(a)-near.get(b)).slice(0,LIMIT);
   if(players.length)link().snapshot({k:'e',t:Math.round(now),l:list.map(e=>[e.id,round(e.pos.x),round(e.pos.y),round(e.pos.z),round(e.heading),round(e.health)])})},
  answer(from,ids){if(!Array.isArray(ids))return;const l=ids.slice(0,60).map(id=>ctx.entities.get(id)).filter(e=>e&&shared(e)).map(describe);if(l.length)link().to(from,{k:'who',l})},
  harm(from,m){const e=typeof m.id==='string'&&ctx.entities.get(m.id);if(e&&shared(e))ctx.entities.damage(e,num(m.amount,0,1e4),{source:entityOf(from),weapon:text(m.weapon),part:text(m.part),nonLethal:!!m.nonLethal})},
  // --- guest
  begin(){for(const e of [...ctx.entities.all.values()])if(shared(e))ctx.entities.remove(e)}, // this computer's own crowd gives way to the host's
  receive(m,now){if(!Array.isArray(m.l)||!Number.isFinite(m.t))return;
   for(const r of m.l.slice(0,LIMIT)){if(!Array.isArray(r)||typeof r[0]!=='string'||!r.slice(1,6).every(Number.isFinite))continue;const c=copies.get(r[0]);if(!c){unknown.add(r[0]);continue}
    c.seen=now;c.interp.push(m.t,num(r[1],-EDGE,EDGE),num(r[2],-500,2000),num(r[3],-EDGE,EDGE),r[4],now);const e=c.entity,was=e.alive;e.health=num(r[5],0,1e6);e.alive=e.health>0;if(was&&!e.alive)ctx.bus.emit('death',{entity:e,source:null})}
   if(unknown.size&&now-asked>250){asked=now;link().to(this.hostId,{k:'who?',l:[...unknown].slice(0,60)});unknown.clear()}},
  meet(m,now){if(!Array.isArray(m.l))return;for(const i of m.l.slice(0,60)){if(!i||typeof i.id!=='string'||copies.has(i.id)||!KINDS.has(i.kind))continue;const maker=makers.get(i.kind);if(!maker)continue;
    let made=null;try{made=maker.create(i,new ctx.THREE.Vector3(0,-1000,0))}catch(err){ctx.reportError('multiplayer:copy',err)}if(!made?.entity)continue;const e=made.entity;e.tags.add('copy');e.maxHealth=num(i.mhp,1,1e6,100);e.radius=num(i.r,.05,10,.4);e.height=num(i.hgt,.05,10,1.8);
    if(e.object3D)e.object3D.visible=false;e.onDamage=(amount,info={})=>{link()?.to(this.hostId,{k:'harm',id:i.id,amount:num(amount,0,1e4),weapon:text(info.weapon),part:text(info.part),nonLethal:!!info.nonLethal});return false};
    copies.set(i.id,{entity:e,made,maker,interp:createInterpolator({delay:200,maxAhead:250}),seen:now})}},
  update(dt,now){for(const [id,c] of copies){if(now-c.seen>GONE||c.entity.removed){drop(id);continue}if(!c.interp.sample(now,pose))continue;const e=c.entity;e.pos.set(pose.x,pose.y,pose.z);e.heading=pose.h;
    if(e.object3D){e.object3D.visible=true;e.object3D.position.copy(e.pos);e.object3D.rotation.y=pose.h}c.maker.update?.(c.made,pose,dt)}},
  clear(){for(const id of [...copies.keys()])drop(id);unknown.clear()},hostId:0}}
