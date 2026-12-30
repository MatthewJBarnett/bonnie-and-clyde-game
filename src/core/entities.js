import * as THREE from 'three';
// Entity: {id,kind,pos,vel,heading,radius,height,health,maxHealth,alive,faction,tags:Set,object3D,data,onDamage?,onRemove?}
export function createEntities(bus){let next=1;const all=new Map(),grid=new Map(),C=32,key=(x,z)=>Math.floor(x/C)+','+Math.floor(z/C);
 const put=e=>{const k=key(e.pos.x,e.pos.z);if(k!==e._cell){grid.get(e._cell)?.delete(e);(grid.get(k)||grid.set(k,new Set()).get(k)).add(e);e._cell=k}};
 const api={all,
  add(o){const e={kind:'prop',vel:new THREE.Vector3(),heading:0,radius:.4,height:1.8,health:100,maxHealth:100,alive:true,faction:'civilian',data:{},object3D:null,...o};
   e.id??=e.kind+'_'+next++;e.pos=o.pos?.isVector3?o.pos:new THREE.Vector3(o.pos?.x||0,o.pos?.y||0,o.pos?.z||0);e.tags=o.tags instanceof Set?o.tags:new Set(o.tags||[]);all.set(e.id,e);put(e);bus.emit('entity:add',e);return e},
  remove(e){if(typeof e==='string')e=all.get(e);if(!e||!all.delete(e.id))return;grid.get(e._cell)?.delete(e);e._cell=null;e.removed=true;try{e.onRemove?.()}finally{e.object3D?.parent?.remove(e.object3D);bus.emit('entity:remove',e)}},
  get:id=>all.get(id),
  near(x,z,r,filter){const out=[],a=Math.floor((x-r)/C),b=Math.floor((x+r)/C),c=Math.floor((z-r)/C),d=Math.floor((z+r)/C);
   for(let i=a;i<=b;i++)for(let j=c;j<=d;j++){const s=grid.get(i+','+j);if(s)for(const e of s){const dx=e.pos.x-x,dz=e.pos.z-z;if(dx*dx+dz*dz<=r*r&&(!filter||(typeof filter==='string'?e.kind===filter:filter(e))))out.push(e)}}return out},
  // info:{source,weapon,point,dir,part,nonLethal}
  damage(e,amount,info={}){if(!e||e.removed||!e.alive||e.invulnerable)return 0;const res=e.onDamage?.(amount,info);if(res===false)return 0;if(typeof res==='number')amount=res;
   e.health=Math.max(0,e.health-amount);bus.emit('damage',{entity:e,amount,...info});if(e.health<=0){e.alive=false;bus.emit('death',{entity:e,...info})}return amount},
  _tick(){for(const e of all.values())put(e)}};return api}
