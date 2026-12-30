import {KINDS} from './kinds.js';
import {clamp,V,pick} from './util.js';
import {turret} from './props.js';
// Creates police cars through the vehicles system and wraps the few calls the law needs.
export function createCars(S){
 const {ctx}=S,sys=()=>ctx.sys.vehicles;
 S.canDrive=()=>typeof sys()?.enter==='function'&&!!ctx.sys.vehicles.spawn;
 function spawn(kind,pos,heading,o={}){const K=KINDS[kind],model=o.model||(kind==='state'?pick(K.car):K.car[0]);let v=null;try{v=sys()?.spawn?.(model,pos,heading,{keys:true,owner:'police',faction:'police',tags:['law'],fuel:1,color:K.armour?0x4a5136:kind==='ranger'?pick([0x15171a,0x23262b,0x2a1f1c]):undefined,fenderColor:K.armour?0x3a4029:undefined,dirt:kind==='posse'?.7:.25+Math.random()*.3})}catch(e){ctx.reportError('law:car',e)}
  if(!v)return null;v.data.law=true;v.data.lawUnit=true;v.data.owner='police';v.data.siren=false;if(K.armour)armour(v);return v}
 function armour(v){const top=v.height||2.2,t=turret();t.position.set(0,top-.07,-.35);v.object3D.add(t);v.data.turret={obj:t,gun:t.getObjectByName('gun'),yaw:0,pitch:0};const was=v.onDamage;v.maxHealth=v.health=100;v.data.armour=true;
  // Rifle rounds barely mark it. Dynamite, fire and ramming a wall do.
  v.onDamage=(n,i)=>{const w=i?.weapon,big=w==='dynamite'||w==='explosion'||w==='crash'||w==='fire'||w==='molotov'||i?.source==null;return was?was(n*(big?.45:.06),i):n*(big?.45:.06)}}
 const d=V();
 S.aimTurret=(v,at,dt)=>{const t=v.data.turret;if(!t)return false;let want=0,p=0;if(at){v.object3D.updateMatrixWorld();d.copy(at);v.object3D.worldToLocal(d);d.sub(t.obj.position);want=Math.atan2(d.x,d.z);p=-Math.atan2(d.y-.31,Math.hypot(d.x,d.z))}let e=want-t.yaw;e=Math.atan2(Math.sin(e),Math.cos(e));t.yaw+=clamp(e,-1.5*dt,1.5*dt);t.pitch+=clamp(clamp(p,-.5,.25)-t.pitch,-dt,dt);t.obj.rotation.y=t.yaw;t.gun.rotation.x=t.pitch;return!!at&&Math.abs(e)<.08};
 S.turretMuzzle=(v,out)=>{const t=v.data.turret;v.object3D.updateMatrixWorld(true);return t.gun.localToWorld(out.set(0,0,.86))};
 return{spawn,enter:(p,v,seat)=>{p.data.vehicle=null;return sys()?.enter?.(p,v,seat,{instant:true})},exit:p=>{if(p.data.vehicle)sys()?.exit?.(p)},drive:(v,o)=>sys()?.aiDrive?.(v,o),stop:(v,q)=>{if(v?.data?.ai)sys()?.aiStop?.(v,q)},siren:(v,on)=>{if(sys()?.setSiren)sys().setSiren(v,on);else v.data.siren=on},pop:(v,i)=>sys()?.popTyre?.(v,i)}}
