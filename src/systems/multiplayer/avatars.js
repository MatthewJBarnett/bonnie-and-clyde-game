// The other players' characters as seen on this computer. Each is owned by its player's game: here it only shows what that game reports.
import {createInterpolator} from './interp.js';
import {createFigure} from './standin.js';
import {BY_ID} from '../cast/roster.js';
import {EDGE,num} from './util.js';
export function createAvatars(ctx,{sendTo,isHuman}){
 const all=new Map(),pose={x:0,y:0,z:0,h:0,speed:0};let parked=null;
 // The player system keeps an AI partner. In co-op people take that role, so the partner steps out of the world, unless a person plays that character.
 const park=()=>{const p=ctx.sys.player,e=p?.partner;if(!e||parked?.e===e)return;unpark();parked={e,tags:[...e.tags],seen:e.object3D?.visible??true,safe:e.invulnerable};p.setPartnerControl?.('remote');
  if(e.object3D)e.object3D.visible=false;e.invulnerable=true;e.tags.delete('partner');e.tags.delete('player')};
 const unpark=()=>{if(!parked)return;const {e,tags,seen,safe}=parked;parked=null;if(e.object3D)e.object3D.visible=seen;e.invulnerable=safe;for(const t of tags)e.tags.add(t)};
 const drop=id=>{const a=all.get(id);if(!a)return;all.delete(id);const e=a.entity;if(a.adopted){if(a.before)e.onDamage=a.before;else delete e.onDamage;delete e.data.net;e.tags.delete('remote');e.alive=true}else{ctx.entities.remove(e);a.rig.dispose?.()}};
 const add=p=>{const net={speed:0,strafe:0,crouch:false,aim:false,aimPitch:0,air:false,swim:false,limp:0,down:false},a={id:p.id,character:p.character,net,interp:createInterpolator(),seen:false};
  const partner=ctx.sys.player?.partner;
  if(partner?.id===p.character){if(parked?.e===partner)unpark();ctx.sys.player.setPartnerControl?.('remote');a.adopted=true;a.entity=partner;a.before=Object.hasOwn(partner,'onDamage')?partner.onDamage:null}
  else{try{a.rig=ctx.sys.characters?.create?.({preset:p.character})}catch(err){ctx.reportError('multiplayer:rig',err)}if(!a.rig?.object3D)a.rig=createFigure(ctx,p.character);
   a.rig.object3D.visible=false;ctx.scene.add(a.rig.object3D);
   a.entity=ctx.entities.add({id:ctx.entities.get(p.character)?'mp:'+p.character:p.character,kind:'ped',faction:'player',object3D:a.rig.object3D,data:{rig:a.rig,preset:p.character,name:BY_ID[p.character].name}})}
  const e=a.entity;e.data.net=net;e.tags.add('player');e.tags.add('remote');
  // Harm done to them here is sent to them, and their game decides the result. Players cannot hurt each other.
  e.onDamage=(amount,info={})=>{if(!isHuman(info.source))sendTo(a.id,{k:'hurt',amount:num(amount,0,1e4),weapon:typeof info.weapon==='string'?info.weapon:null,part:typeof info.part==='string'?info.part:null,nonLethal:!!info.nonLethal});return false};
  all.set(p.id,a)};
 return{all,
  // players: the connected or briefly dropped others who have a character
  sync(players){for(const [id,a] of [...all])if(!players.some(p=>p.id===id&&p.character===a.character))drop(id);for(const p of players)if(!all.has(p.id))add(p);
   const q=ctx.sys.player?.partner;if(q&&![...all.values()].some(a=>a.entity===q))park()},
  clear(){for(const id of [...all.keys()])drop(id);unpark();ctx.sys.player?.setPartnerControl?.('ai')},
  receive(id,m,now){const a=all.get(id);if(!a||!Array.isArray(m.p))return;const [x,y,z]=m.p;if(![x,y,z,m.h,m.t].every(Number.isFinite))return;
   a.interp.push(m.t,num(x,-EDGE,EDGE),num(y,-500,2000),num(z,-EDGE,EDGE),m.h,now);const e=a.entity,n=a.net,s=m.m||{};
   e.maxHealth=num(m.mhp,1,1e4,e.maxHealth);const was=e.alive;e.health=num(m.hp,0,e.maxHealth,e.health);e.alive=e.health>0;if(was&&!e.alive)ctx.bus.emit('death',{entity:e,source:null});
   n.crouch=!!s.crouch;n.aim=!!s.aim;n.aimPitch=num(s.aimPitch,-1.6,1.6);n.air=!!s.air;n.swim=!!s.swim;n.limp=num(s.limp,0,1);
   const down=!!m.down||!e.alive;if(down!==n.down){n.down=down;e.data.down=down;down?e.tags.add('down'):e.tags.delete('down');if(!a.adopted)down?a.rig.play?.('die_back',{}):a.rig.stop?.('die_back')}},
  update(dt,now){for(const a of all.values()){if(!a.interp.sample(now,pose))continue;const e=a.entity,o=e.object3D;e.pos.set(pose.x,pose.y,pose.z);e.heading=pose.h;a.net.speed=pose.speed;
    if(!a.seen){a.seen=true;if(o)o.visible=true}if(o){o.position.copy(e.pos);o.rotation.y=pose.h}
    if(!a.adopted){a.rig.setMotion?.(a.net);a.rig.update?.(dt,ctx.camera.position.distanceTo(e.pos))}}}}}
