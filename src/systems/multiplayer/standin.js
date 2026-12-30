// Two simple walking figures, used in co-op only while the build has no player system (isolated development, like
// src/core/fallbacks.js). Implements the part of the player contract that co-op uses. Never created once `player` exists.
export function createStandin(ctx,active){
 const {THREE,scene,camera,input,canvas,state}=ctx,start=state.player.pos,made=[];
 const mat=c=>{const m=new THREE.MeshStandardMaterial({color:c,roughness:.85});made.push(m);return m},geo=g=>{made.push(g);return g};
 const figure=(id,coat,trim,dx)=>{const g=new THREE.Group(),part=(geom,m,x,y,z=0)=>{const o=new THREE.Mesh(geom,m);o.position.set(x,y,z);o.castShadow=true;g.add(o);return o};
  const cloth=mat(coat),dark=mat(trim),skin=mat(0xc99a78),leg=geo(new THREE.CapsuleGeometry(.08,.62,4,10).translate(0,-.38,0)),arm=geo(new THREE.CapsuleGeometry(.055,.5,4,10).translate(0,-.28,0));
  const legs=[part(leg,dark,-.1,.86),part(leg,dark,.1,.86)],arms=[part(arm,cloth,-.25,1.42),part(arm,cloth,.25,1.42)];
  part(geo(new THREE.CapsuleGeometry(.19,.38,6,14)),cloth,0,1.16).scale.z=.72;
  if(id==='bonnie')part(geo(new THREE.CylinderGeometry(.17,.3,.55,16)),cloth,0,.78);
  part(geo(new THREE.SphereGeometry(.115,18,14)),skin,0,1.63);part(geo(new THREE.SphereGeometry(.03,8,6)),skin,0,1.62,.115);
  if(id==='clyde')part(geo(new THREE.CylinderGeometry(.2,.2,.02,20)),dark,0,1.7);part(geo(id==='clyde'?new THREE.CylinderGeometry(.11,.125,.12,18):new THREE.SphereGeometry(.13,16,8,0,Math.PI*2,0,1.5)),dark,0,id==='clyde'?1.76:1.67);
  const pos=new THREE.Vector3(start.x+dx,start.y,start.z);pos.y=ctx.sys.world.heightAt(pos.x,pos.z);scene.add(g);g.position.copy(pos);
  const e=ctx.entities.add({id,kind:'ped',faction:'player',pos,heading:Math.PI,object3D:g,tags:['player']});g.rotation.y=e.heading;
  return{e,legs,arms,phase:0,last:pos.clone(),swing:0}};
 const all={clyde:figure('clyde',0x4a4038,0x231f1c,-.75),bonnie:figure('bonnie',0x7d2f2a,0x2b201c,.75)};
 const move=new THREE.Vector3(),look=new THREE.Vector3(),eye=new THREE.Vector3();let yaw=Math.PI,pitch=.16;
 const lock=()=>{if(input.context==='game')input.lock()};canvas.addEventListener('click',lock);
 const api={get active(){return active},get entity(){return all[active].e},get partner(){return all[active==='clyde'?'bonnie':'clyde'].e},
  switchTo(id){if(all[id]&&id!==active){active=id;ctx.bus.emit('player:switched',{active})}},
  teleport(x,z,h=0){for(const [f,dx] of [[all[active],0],[all[active==='clyde'?'bonnie':'clyde'],-1.5]]){f.e.pos.set(x+dx,ctx.sys.world.heightAt(x+dx,z),z);f.e.heading=h;f.last.copy(f.e.pos)}yaw=h},
  update(dt){const e=api.entity,axis=input.axis();
   if(input.context==='game'){yaw-=input.mouse.dx*.0025;pitch=Math.min(1.1,Math.max(-.2,pitch+input.mouse.dy*.002))}
   if(dt>0&&e.alive&&(axis.x||axis.y)){const speed=input.isDown('sprint')?5.6:2.2,s=Math.sin(yaw),c=Math.cos(yaw);
    move.set(s*axis.y-c*axis.x,0,c*axis.y+s*axis.x).multiplyScalar(speed*dt);const want=Math.atan2(move.x,move.z);
    e.heading+=Math.atan2(Math.sin(want-e.heading),Math.cos(want-e.heading))*Math.min(1,dt*10);ctx.sys.physics.moveCapsule(e.pos,move,{radius:.3,height:1.8,stepHeight:.4,ignore:e})}
   for(const f of Object.values(all)){const o=f.e.object3D;o.position.copy(f.e.pos);o.rotation.y=f.e.heading;o.rotation.x=f.e.alive?0:-Math.PI/2;
    if(dt>0){const v=Math.min(7,Math.hypot(f.e.pos.x-f.last.x,f.e.pos.z-f.last.z)/dt);f.last.copy(f.e.pos);f.swing+=(Math.min(.75,v*.16)-f.swing)*Math.min(1,dt*8);f.phase+=v*dt*2.6}
    const w=Math.sin(f.phase)*f.swing;f.legs[0].rotation.x=w;f.legs[1].rotation.x=-w;f.arms[0].rotation.x=-w*.8;f.arms[1].rotation.x=w*.8}
   look.copy(e.pos);look.y+=1.45;const r=4.2*Math.cos(pitch);eye.set(look.x-Math.sin(yaw)*r,look.y+4.2*Math.sin(pitch),look.z-Math.cos(yaw)*r);
   eye.y=Math.max(eye.y,ctx.sys.world.heightAt(eye.x,eye.z)+.3);camera.position.copy(eye);camera.lookAt(look)},
  dispose(){canvas.removeEventListener('click',lock);for(const f of Object.values(all))ctx.entities.remove(f.e);for(const m of made)m.dispose()}};
 return api}
