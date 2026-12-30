// Decides where lightning falls and when its thunder arrives. Purely local show; harm is never done to anybody.
export function createLightning(ctx,wild){let t=3;const q=[],pos=new ctx.THREE.Vector3();
 const thunder=(delay,name,vol,x,y,z)=>q.push({at:ctx.elapsed+delay,name,vol,x,y,z});
 function strikeAt(x,z,power=1){const c=ctx.camera.position,y=ctx.sys.world?.heightAt?.(x,z)??0,d=Math.hypot(x-c.x,z-c.z);const near=d<700;if(near)wild.strike(x,y,z);
  ctx.sys.render?.lightning?.(Math.atan2(x-c.x,z-c.z),near?power:power*Math.max(.25,1-d/5200));if(d<160)ctx.sys.render?.shake?.(.5*(1-d/160)+.1);thunder(d/343,d<1500?'thunder':'thunder_far',d<1500?1:.8,x,y+60,z);
  ctx.bus.emit('weather:lightning',{pos:{x,y,z},distance:d})}
 return{strikeAt,update(dt,s){for(let i=q.length-1;i>=0;i--)if(ctx.elapsed>=q[i].at){const e=q[i];q.splice(i,1);ctx.sys.audio?.play?.(e.name,{pos:pos.set(e.x,e.y,e.z).clone(),volume:e.vol})}
   if((t-=dt)>0)return;const c=ctx.camera.position,R=Math.random;
   if(s.p.storm>.7&&s.p.rain>.4){t=3.5+R()*8;const a=R()*6.283,d=R()<.16?110+R()*330:700+R()*R()*3200;strikeAt(c.x+Math.sin(a)*d,c.z+Math.cos(a)*d,.8+R()*.3);if(R()<.25)t=.35}
   else{const f=s.storm;if(f&&f.out>0&&f.out<3400){t=5+R()*9;const S=(s.T-f.f.t0)*f.f.v-R()*f.f.D*.7,l=(R()-.5)*1.7*f.f.W;strikeAt(f.f.x+f.f.dx*S+f.f.dz*l,f.f.z+f.f.dz*S-f.f.dx*l,.75)}else t=1}}}}
