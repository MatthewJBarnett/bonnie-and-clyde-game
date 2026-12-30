// Simple people and simple controls, used only while the build lacks a `characters` or `player` system (isolated development,
// like src/core/fallbacks.js). createFigure implements the part of the rig contract that co-op uses; createStandin the part of the player contract.
import {BY_ID} from '../cast/roster.js';
const SKIN=0xc99a78,LOOK={ // coat, trim, hat (or hair for 'bare'), height; dress: skirt instead of trousers
 clyde:{coat:0x4a4038,trim:0x231f1c,hat:'fedora',tall:.96},bonnie:{coat:0x7d2f2a,trim:0x8a5a33,hat:'beret',tall:.88,dress:1},
 buck:{coat:0x3b4654,trim:0x20242b,hat:'fedora',tall:.98,wide:1.12},blanche:{coat:0x55708a,trim:0x4a2c1c,hat:'bare',tall:.93,dress:1},
 dillinger:{coat:0x2c2f38,trim:0x15161a,hat:'boater',tall:.98},floyd:{coat:0x6b5a3a,trim:0x33291b,hat:'bare',tall:1.01,wide:1.05},
 nelson:{coat:0x6d6d66,trim:0x2b2b29,hat:'cap',tall:.92},kelly:{coat:0x2d4034,trim:0x161d19,hat:'fedora',tall:1.02,wide:1.08},
 ma_barker:{coat:0x4b3a52,trim:0x9a958c,hat:'bare',tall:.9,wide:1.18,dress:1},st_clair:{coat:0xb08a2e,trim:0x17130f,hat:'turban',tall:.99,dress:1,skin:0x5f3d2a}};
export function createFigure(ctx,id){
 const {THREE}=ctx,L=LOOK[id]||LOOK.clyde,made=[],mat=c=>{const m=new THREE.MeshStandardMaterial({color:c,roughness:.85});made.push(m);return m},geo=g=>{made.push(g);return g};
 const g=new THREE.Group(),body=new THREE.Group();g.add(body);body.scale.set(L.tall*(L.wide||1),L.tall,L.tall*(L.wide||1));
 const part=(geom,m,x,y,z=0)=>{const o=new THREE.Mesh(geom,m);o.position.set(x,y,z);o.castShadow=true;body.add(o);return o};
 const cloth=mat(L.coat),dark=mat(L.trim),skin=mat(L.skin||SKIN),leg=geo(new THREE.CapsuleGeometry(.08,.62,4,10).translate(0,-.38,0)),arm=geo(new THREE.CapsuleGeometry(.055,.5,4,10).translate(0,-.28,0));
 const legs=[part(leg,dark,-.1,.86),part(leg,dark,.1,.86)],arms=[part(arm,cloth,-.25,1.42),part(arm,cloth,.25,1.42)];
 part(geo(new THREE.CapsuleGeometry(.19,.38,6,14)),cloth,0,1.16).scale.z=.72;if(L.dress)part(geo(new THREE.CylinderGeometry(.17,.3,.55,16)),cloth,0,.78);
 part(geo(new THREE.SphereGeometry(.115,18,14)),skin,0,1.63);part(geo(new THREE.SphereGeometry(.03,8,6)),skin,0,1.62,.115);
 const brim=(r,y,t=.02)=>part(geo(new THREE.CylinderGeometry(r,r,t,20)),dark,0,y),crown=(r,h,y)=>part(geo(new THREE.CylinderGeometry(r*.9,r,h,18)),L.hat==='boater'?mat(0xd8c48e):dark,0,y);
 if(L.hat==='fedora'){brim(.2,1.7);crown(.125,.12,1.76)}else if(L.hat==='boater'){brim(.18,1.71);crown(.12,.08,1.75)}else if(L.hat==='cap'){part(geo(new THREE.SphereGeometry(.14,16,8,0,Math.PI*2,0,1.5)),dark,0,1.66).scale.y=.7;part(geo(new THREE.CylinderGeometry(.09,.09,.015,16)),dark,0,1.68,.09)}
 else part(geo(new THREE.SphereGeometry(L.hat==='turban'?.145:.13,16,8,0,Math.PI*2,0,1.5)),L.hat==='turban'?cloth:dark,0,1.67);
 let speed=0,crouch=false,down=false,phase=0,swing=0,low=0,fall=0;
 return{object3D:g,setMotion(m){speed=Math.hypot(m.speed||0,m.strafe||0);crouch=!!m.crouch},play(c){if(c==='die_back')down=true},stop(c){if(c==='die_back')down=false},
  update(dt){const k=Math.min(1,dt*8);swing+=((down?0:Math.min(.75,speed*.16))-swing)*k;phase+=speed*dt*2.6;low+=((crouch?1:0)-low)*k;fall+=((down?1:0)-fall)*k;
   const w=Math.sin(phase)*swing;legs[0].rotation.x=w-low*.5;legs[1].rotation.x=-w-low*.5;arms[0].rotation.x=-w*.8;arms[1].rotation.x=w*.8;body.position.y=-.16*low+.12*fall;body.rotation.x=low*.28-fall*Math.PI/2},
  dispose(){for(const m of made)m.dispose()}}}

export function createStandin(ctx,id){
 const {THREE,scene,camera,input,canvas,state}=ctx,move=new THREE.Vector3(),look=new THREE.Vector3(),eye=new THREE.Vector3(),pos=new THREE.Vector3(state.player.pos.x,0,state.player.pos.z);
 const motion={speed:0,strafe:0,crouch:false,aim:false,aimPitch:0,air:false,swim:false,limp:0};let e=null,rig=null,yaw=Math.PI,pitch=.16,stamina=1;
 const drop=()=>{if(!e)return;ctx.entities.remove(e);rig.dispose?.()};
 const become=c=>{const heading=e?.heading??Math.PI,health=e?.health??100;drop();id=c;try{rig=ctx.sys.characters?.create?.({preset:c})}catch(err){ctx.reportError('multiplayer:rig',err)}if(!rig?.object3D)rig=createFigure(ctx,c);
  pos.y=ctx.sys.world.heightAt(pos.x,pos.z);scene.add(rig.object3D);e=ctx.entities.add({id:c,kind:'ped',faction:'player',pos,heading,health,object3D:rig.object3D,tags:['player'],data:{preset:c,name:BY_ID[c].name}});e.alive=health>0};
 const lock=()=>{if(input.context==='game')input.lock()};canvas.addEventListener('click',lock);become(id);
 return{get active(){return id},get entity(){return e},partner:null,motion,
  switchTo(c){if(c!==id){become(c);ctx.bus.emit('player:switched',{active:c})}return true},
  teleport(x,z,h=0){pos.set(x,ctx.sys.world.heightAt(x,z),z);e.heading=yaw=h},
  revive(){e.health=Math.max(e.health,50);e.alive=true},isDown:()=>!e.alive,
  update(dt){const axis=input.axis(),T=BY_ID[id].move;motion.speed=0;
   if(input.context==='game'){yaw-=input.mouse.dx*.0025;pitch=Math.min(1.1,Math.max(-.2,pitch+input.mouse.dy*.002));if(input.wasPressed('crouch'))motion.crouch=!motion.crouch}
   const sprint=input.isDown('sprint')&&stamina>0&&!motion.crouch,going=dt>0&&e.alive&&(axis.x||axis.y);
   if(going){const v=motion.crouch?T.crouch:sprint?T.sprint:T.run,s=Math.sin(yaw),c=Math.cos(yaw);motion.speed=v*Math.hypot(axis.x,axis.y);
    move.set(s*axis.y-c*axis.x,0,c*axis.y+s*axis.x).multiplyScalar(v*dt);const want=Math.atan2(move.x,move.z);
    e.heading+=Math.atan2(Math.sin(want-e.heading),Math.cos(want-e.heading))*Math.min(1,dt*T.turn);ctx.sys.physics.moveCapsule(pos,move,{radius:.3,height:1.8,stepHeight:.4,ignore:e})}
   stamina=Math.min(1,Math.max(sprint&&going?-.25:0,stamina+dt*(sprint&&going?-1/T.stamina:.2)));
   e.alive?rig.stop('die_back'):rig.play('die_back',{});rig.setMotion(motion);rig.object3D.position.copy(pos);rig.object3D.rotation.y=e.heading;
   look.copy(pos);look.y+=1.45;const r=4.2*Math.cos(pitch);eye.set(look.x-Math.sin(yaw)*r,look.y+4.2*Math.sin(pitch),look.z-Math.cos(yaw)*r);
   eye.y=Math.max(eye.y,ctx.sys.world.heightAt(eye.x,eye.z)+.3);camera.position.copy(eye);camera.lookAt(look);rig.update(dt,4)},
  dispose(){canvas.removeEventListener('click',lock);drop()}}}
