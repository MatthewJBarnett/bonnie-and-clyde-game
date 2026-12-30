import {LOC,TOWNS} from '../../data/locations.js';
import {HOURS,KEEPER,ROB,BANK_TIER,PAYDAY,GREET} from './data.js';
import {dist} from './wallet.js';
// Where things are: counters, tills, safes and staff, taken from the interiors system or worked out from the building itself.
export function createPlaces(E){
 const {ctx}=E,V=(x,y,z)=>new ctx.THREE.Vector3(x,y,z),cache=new Map(),standins=new Set();
 // Homes on the residential lots and farms, for burglary.
 const lots=[];let lotsDone=false;
 function scanLots(){if(lotsDone)return;const W=ctx.sys.world;if(!W?.townPlan)return;lotsDone=true;for(const t of TOWNS)for(const [i,l] of (W.townPlan(t.id)?.lots||[]).entries())if(!l.locationId&&l.zone==='residential')lots.push({id:`home:${t.id}:${i}`,town:t.id,x:l.x,z:l.z,w:l.w,d:l.d,heading:l.heading||0});
  (W.farmLots||[]).forEach((l,i)=>lots.push({id:`home:farm:${i}`,town:null,farm:true,x:l.x,z:l.z,w:l.w||16,d:l.d||14,heading:l.heading||0}))}
 function trainPlace(id){const T=ctx.sys.traffic?.trains,i=+id.split(':')[1],t=T?.[i];if(!t)return null;const p=t.expressPos||t.safePos||t.cars?.[1]?.pos||t.cars?.[1]?.entity?.pos||t.pos||t.entity?.pos||t.object3D?.position;if(!p)return null;
  const h=t.heading??t.cars?.[1]?.heading??t.entity?.heading??0,sx=Math.cos(h)*2.4,sz=-Math.sin(h)*2.4,q=V(p.x+sx,p.y,p.z+sz);
  return{id,type:'train',name:'the express car',train:t,x:p.x,z:p.z,counter:q,register:q,safe:q.clone().add(V(sz*.7,0,-sx*.7)),door:q,exit:q,spots:[],inside:(x,z)=>Math.hypot(x-p.x,z-p.z)<16,hasInterior:false,heading:h,t:ctx.elapsed}}
 function resolve(id){if(id.startsWith?.('train:'))return trainPlace(id);const L=LOC[id];if(!L||L.type==='town')return null;let P=cache.get(id);const T=ctx.elapsed;if(P&&T-P.t<(P.hasInterior?1.5:.5)&&T>=P.t)return P;
  const it=ctx.sys.interiors?.get?.(id)||null,b=ctx.sys.towns?.building?.(id)||null,sp=ctx.sys.world.spawnPoint(id);let hd=b?.heading??0,door=b?.door?V(b.door.x,b.door.y,b.door.z):sp.clone();
  if(!b){const lot=ctx.sys.world.lotOf?.(id);if(lot)hd=lot.heading||0}
  const fx=Math.sin(hd),fz=Math.cos(hd),rx=Math.cos(hd),rz=-Math.sin(hd),at=(f,r)=>{const x=door.x+fx*f+rx*r,z=door.z+fz*f+rz*r;return V(x,ctx.sys.physics?.groundAt?.(x,z,door.y+1.5)??door.y,z)};
  P={id,type:L.type,name:L.name,x:L.x,z:L.z,heading:hd,door,hasInterior:!!it,t:T,building:b};
  if(it){const c=v=>v?.clone?v.clone():v?V(v.x,v.y,v.z):null;P.counter=c(it.counter)||at(-3,0);P.register=c(it.register)||P.counter.clone();P.safe=c(it.safe);P.exit=c(it.exit)||door.clone();P.spots=it.spots||[];P.inside=(x,z)=>!!it.inside?.(x,z)}
  else{P.counter=at(1.1,0);P.register=at(1.1,1.5);P.safe=at(1.1,-1.7);P.exit=door.clone();P.spots=[{pos:at(.2,0),heading:hd,role:'clerk'}];P.inside=(x,z)=>Math.hypot(x-door.x,z-door.z)<11}
  if(!P.safe)P.safe=P.register.clone().add(V(rx*1.6,0,rz*1.6));cache.set(id,P);return P}
 const api={resolve,lots,scanLots,
  robbable:id=>ROB[id?.startsWith?.('train:')?'train':LOC[id]?.type]||null,
  profile(id){return api.robbable(id)},
  tier:id=>BANK_TIER[id]||1,
  hours:id=>HOURS[LOC[id]?.type]||[0,24],
  isOpen(id,h=E.hour()){const[a,b]=api.hours(id);if(h<a||h>=b)return false;return!(LOC[id]?.type==='bank'&&api.bankHoliday())},
  bankHoliday:()=>{const d=E.day();return d>=370&&d<=377}, // Roosevelt closes every bank, 6 to 13 March 1933
  payday:id=>PAYDAY[id]===E.weekday(),
  keeper:id=>KEEPER[LOC[id]?.type]||['Storekeeper','man_town'],
  greet(id){const l=GREET[LOC[id]?.type];return l?l[(E.day()+id.length)%l.length]:''},
  // Peds who belong to the room, excluding our own people.
  people(P,r=14){return ctx.entities.near(P.counter.x,P.counter.z,r,e=>e.kind==='ped'&&e.alive&&!E.isCrew(e)&&(P.inside(e.pos.x,e.pos.z)||e.data?.staffOf===P.id))},
  staffNear(P){let b=null,bd=16;for(const e of ctx.entities.near(P.counter.x,P.counter.z,4.5,'ped'))if(e.alive&&!E.isCrew(e)&&e.faction!=='police'){const d=e.pos.distanceToSquared(P.counter);if(d<bd){bd=d;b=e}}return b},
  spawnPerson(P,o){const N=ctx.sys.npc;let e=null;if(N?.spawn)try{e=N.spawn({pos:o.pos,preset:o.preset,role:o.role,faction:o.faction||'civilian',behavior:o.behavior||'work',weapon:o.weapon,name:o.name,health:100});if(e&&o.heading!=null){e.heading=o.heading}}catch(x){ctx.reportError('economy:staff',x)}
   if(!e){let rig=null;try{rig=ctx.sys.characters?.create?.({preset:o.preset,seed:P.id+o.role+(o.i||0)})}catch(x){ctx.reportError('economy:rig',x)}const g=rig?.object3D||stub(ctx,o.role==='guard'?0x39424f:0x6a5a44);e=ctx.entities.add({kind:'ped',pos:o.pos.clone(),heading:o.heading||0,faction:o.faction||'civilian',object3D:g,data:{rig,preset:o.preset,role:o.role,name:o.name,weapon:o.weapon,behavior:'work'},onRemove:()=>{standins.delete(e);rig?.dispose?.()}});g.position.copy(e.pos);g.rotation.y=e.heading;if(!g.parent)ctx.scene.add(g);standins.add(e);e._st={sp:0}}
   e.data||={};e.data.staffOf=P.id;e.data.staffRole=o.role;return e},
  spawnTrooper(P,o){const s=(P.spots||[]).filter(q=>new RegExp(o.match||o.role).test(q.role||''))[o.i||0];const a=(o.i||0)*1.9+.6,base=P.hasInterior?P.exit:P.counter,k=P.hasInterior?1.6:3.2;const pos=s?.pos?V(s.pos.x,s.pos.y,s.pos.z):V(base.x+(P.counter.x-base.x)*(P.hasInterior?.45:0)+Math.sin(a)*k,base.y,base.z+(P.counter.z-base.z)*(P.hasInterior?.45:0)+Math.cos(a)*k);
   return api.spawnPerson(P,{...o,pos,heading:s?.heading??Math.atan2(P.counter.x-pos.x,P.counter.z-pos.z)})},
  ensureKeeper(P){if(!E.auth()||P.type==='train')return;const near=api.staffNear(P);if(near){near.data.staffOf??=P.id;return near}const[n,pre]=api.keeper(P.id),s=(P.spots||[]).find(q=>/clerk|teller|keeper|bar|manager|agent|smith|tailor|mechanic|doctor|cook|waitress/.test(q.role||''))||P.spots?.[0];
   const pos=s?.pos?V(s.pos.x,s.pos.y,s.pos.z):P.counter.clone();return api.spawnPerson(P,{role:'clerk',preset:pre,name:n,pos,heading:s?.heading??P.heading})},
  // Stand-in people used only while no npc system is running.
  move(e,to,run){if(!to)return;if(ctx.sys.npc?.goTo&&!standins.has(e)){ctx.sys.npc.goTo(e,to,{run})?.catch?.(()=>{});return}if(e._st){e._st.to=to.clone?to.clone():V(to.x,to.y,to.z);e._st.sp=run?4.6:1.4}},
  behave(e,b,o){if(e.removed)return;e.data.behavior=b;const N=ctx.sys.npc;if(!standins.has(e)&&N?.setBehavior){N.setBehavior(e,b,o);return}const r=e.data.rig;if(!r)return;if(b==='surrender'){r.stop?.('cower');r.play?.('hands_up',{loop:true})}else if(b==='cower'){r.stop?.('hands_up');r.play?.('cower',{loop:true})}else{r.stop?.('hands_up');r.stop?.('cower');if(b==='flee')api.move(e,V(e.pos.x+Math.sin(e.heading)*60,e.pos.y,e.pos.z+Math.cos(e.heading)*60),true)}},
  say(e,t){if(!e||!t)return;const N=ctx.sys.npc;if(N?.say&&!E.isCrew(e)){N.say(e,t);return}const d=ctx.sys.audio?.say?.(e.data?.name||e.id,t);if(ctx.sys.hud?.subtitle)ctx.sys.hud.subtitle(e.data?.name||e.id,t,Number.isFinite(d)?d+.8:2.8);else E.ui?.subtitle(e.data?.name||({clyde:'Clyde',bonnie:'Bonnie'})[e.id]||'Stranger',t)},
  updateStandins(dt){for(const e of standins){const s=e._st,r=e.data.rig;let v=0;if(!e.alive){if(!s.dead){s.dead=1;r?.stop?.('hands_up');r?.stop?.('cower');r?.play?.('die_back')}}else if(s.to){const dx=s.to.x-e.pos.x,dz=s.to.z-e.pos.z,d=Math.hypot(dx,dz);if(d<.35)s.to=null;else{v=s.sp;e.heading=Math.atan2(dx,dz);e.pos.x+=dx/d*Math.min(d,v*dt);e.pos.z+=dz/d*Math.min(d,v*dt);e.pos.y=ctx.sys.physics?.groundAt?.(e.pos.x,e.pos.z,e.pos.y+1)??e.pos.y}}
    e.object3D.position.copy(e.pos);e.object3D.rotation.y=e.heading;const cd=e.pos.distanceTo(ctx.camera.position);if(cd<60){r?.setMotion?.({speed:v,strafe:0,crouch:false,aim:false,aimPitch:0,air:false,swim:false,limp:0});r?.update?.(dt,cd)}}},
  cleanup(){for(const e of ctx.entities.all.values())if(e.data?.staffOf&&e.kind==='ped'&&!E.isCrew(e)&&!e.data.hostage){let near=false;for(const p of E.players())if(dist(p.pos,e.pos)<130)near=true;if(!near)gone.push(e)}for(const e of gone)ctx.entities.remove(e);gone.length=0},
 standins,V};
 const gone=[];
 ctx.bus.on('player:teleport',()=>cache.clear());ctx.bus.on('state:loaded',()=>cache.clear());return api}
// Plain figure, used only when the characters system is absent.
function stub(ctx,c){const T=ctx.THREE,g=new T.Group(),m=new T.MeshStandardMaterial({color:c,roughness:.9}),s=new T.MeshStandardMaterial({color:0xc69a78,roughness:.8});const b=new T.Mesh(new T.CapsuleGeometry(.24,.95,4,10),m),h=new T.Mesh(new T.SphereGeometry(.13,12,10),s);b.position.y=.74;h.position.y=1.62;b.castShadow=h.castShadow=true;g.add(b,h);return g}
