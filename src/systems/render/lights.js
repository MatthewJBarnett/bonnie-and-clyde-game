// Fixed pool of real lights shared by any number of registered lamps, plus additive halos for all of them.
import * as THREE from 'three';
export function createLights(ctx,shared){const S=ctx.scene,all=[],pts=[],spots=[];const MAXH=384;let timer=0;
 const geo=new THREE.InstancedBufferGeometry();geo.setAttribute('position',new THREE.BufferAttribute(new Float32Array([-1,-1,0,1,-1,0,1,1,0,-1,1,0]),3));geo.setIndex([0,1,2,0,2,3]);
 const aPos=new THREE.InstancedBufferAttribute(new Float32Array(MAXH*4),4),aCol=new THREE.InstancedBufferAttribute(new Float32Array(MAXH*3),3);aPos.setUsage(THREE.DynamicDrawUsage);aCol.setUsage(THREE.DynamicDrawUsage);geo.setAttribute('aPos',aPos);geo.setAttribute('aCol',aCol);geo.instanceCount=0;
 const mat=new THREE.ShaderMaterial({transparent:true,depthWrite:false,blending:THREE.AdditiveBlending,fog:true,uniforms:{fogColor:{value:new THREE.Color()},fogDensity:{value:0},fogNear:{value:0},fogFar:{value:0},...shared},
  vertexShader:`attribute vec4 aPos;attribute vec3 aCol;varying vec3 vC;varying vec2 vQ;\n#include <fog_pars_vertex>\nvoid main(){vC=aCol;vQ=position.xy;vec4 mvPosition=viewMatrix*vec4(aPos.xyz,1.);float d=-mvPosition.z;float s=aPos.w*(1.+d*.004);mvPosition.xy+=position.xy*s;mvPosition.z+=min(.35,d*.2);gl_Position=projectionMatrix*mvPosition;\n#include <fog_vertex>\n}`,
  fragmentShader:`varying vec3 vC;varying vec2 vQ;\n#include <common>\n#include <fog_pars_fragment>\nvoid main(){float r=length(vQ);if(r>1.)discard;float haze=clamp(uAtmo[1].w*30.+uAtmo[4].y*.4+uAtmo[10].x*12.+uAtmo[9].w*.5,0.,1.);float g=exp(-r*r*26.)*1.1+pow(1.-r,3.)*(.05+.22*haze);float od=hzDepth(cameraPosition.y,vHazeRel,length(vHazeRel));gl_FragColor=vec4(vC*g*exp(-od*.6),0.);\n#include <tonemapping_fragment>\n#include <colorspace_fragment>\n}`});
 const halo=new THREE.Mesh(geo,mat);halo.frustumCulled=false;halo.renderOrder=20;halo.name='halos';halo.raycast=()=>{};S.add(halo);
 function setCounts(p,s){while(pts.length<p){const l=new THREE.PointLight(0xffffff,0,20,2);l.position.set(0,-999,0);S.add(l);pts.push({l,src:null,k:0})}while(pts.length>p){const q=pts.pop();S.remove(q.l);if(q.src)q.src.slot=null}
  while(spots.length<s){const l=new THREE.SpotLight(0xffffff,0,60,.5,.55,2);l.position.set(0,-999,0);S.add(l,l.target);spots.push({l,src:null,k:0})}while(spots.length>s){const q=spots.pop();S.remove(q.l,q.l.target);if(q.src)q.src.slot=null}}
 // {pos,color,intensity(cd),range,life,flicker 0..1,glow(size m, 0 = none)} and for beams {dir,angle,penumbra}
 function add(o={}){const h={pos:new THREE.Vector3(o.pos?.x||0,o.pos?.y||0,o.pos?.z||0),dir:o.dir?new THREE.Vector3(o.dir.x,o.dir.y,o.dir.z).normalize():null,color:new THREE.Color(o.color??0xffc27a),intensity:o.intensity??12,range:o.range??14,flicker:+o.flicker||0,angle:o.angle??.45,penumbra:o.penumbra??.55,glow:o.glow,life:o.life||0,age:0,slot:null,visible:true,phase:Math.random()*99,now:0,score:0,dead:false,remove(){if(this.dead)return;this.dead=true;const i=all.indexOf(this);if(i>=0){all[i]=all[all.length-1];all.pop()}if(this.slot){this.slot.src=null;this.slot=null}}};all.push(h);timer=0;return h}
 const cam=new THREE.Vector3(),fwd=new THREE.Vector3();
 function assign(pool,beam){for(const h of all){if(!!h.dir!==beam)continue;const d=h.pos.distanceTo(cam);const ahead=h.pos.clone===undefined?0:(h.pos.x-cam.x)*fwd.x+(h.pos.y-cam.y)*fwd.y+(h.pos.z-cam.z)*fwd.z;h.score=!h.visible||h.intensity<=0||d>h.range+150?0:h.intensity*(beam?.25:1)/(30+d*d)*(ahead<-h.range?.12:1)*(h.slot?1.35:1)}
  // simple selection: take the best n
  for(const s of pool)if(s.src&&(s.src.dead||s.src.score<=0)){s.src.slot=null;s.src=null}
  for(let n=0;n<pool.length;n++){let b=null;for(const h of all)if(!!h.dir===beam&&!h.slot&&h.score>0&&(!b||h.score>b.score))b=h;if(!b)break;
   let w=pool.find(s=>!s.src);if(!w){for(const s of pool)if(!w||s.src.score<w.src.score)w=s;if(w.src.score>=b.score)break;w.src.slot=null}
   w.src=b;b.slot=w;w.k=b.life?1:0}}
 function update(dt,t,camera){camera.getWorldPosition(cam);camera.getWorldDirection(fwd);
  for(let i=all.length-1;i>=0;i--){const h=all[i];h.age+=dt;let k=1;if(h.life){if(h.age>=h.life){h.remove();continue}k=1-h.age/h.life;k*=k}if(h.flicker)k*=1-h.flicker*(.5+.5*Math.sin(t*13+h.phase)*Math.sin(t*7.3+h.phase*2)+.35*Math.sin(t*31+h.phase))*.6;h.now=h.visible?h.intensity*k:0}
  timer-=dt;if(timer<=0||dt===0){timer=.12;assign(pts,false);assign(spots,true)}
  const step=dt>0?Math.min(1,dt*6):1;
  for(const s of pts){const h=s.src;if(!h){s.l.intensity=0;continue}s.k=Math.min(1,s.k+step);s.l.position.copy(h.pos);s.l.color.copy(h.color);s.l.intensity=h.now*s.k;s.l.distance=h.range}
  for(const s of spots){const h=s.src;if(!h){s.l.intensity=0;continue}s.k=Math.min(1,s.k+step);s.l.position.copy(h.pos);s.l.target.position.copy(h.pos).add(h.dir);s.l.target.updateMatrixWorld();s.l.color.copy(h.color);s.l.intensity=h.now*s.k;s.l.distance=h.range;s.l.angle=h.angle;s.l.penumbra=h.penumbra}
  let n=0;const P=aPos.array,C=aCol.array;for(const h of all){if(n>=MAXH)break;if(h.now<=0||h.glow===0)continue;const dx=h.pos.x-cam.x,dy=h.pos.y-cam.y,dz=h.pos.z-cam.z;if(dx*dx+dy*dy+dz*dz>640000)continue;let f=1;if(h.dir){const d=Math.hypot(dx,dy,dz)||1;f=Math.max(0,-(dx*h.dir.x+dy*h.dir.y+dz*h.dir.z)/d);f=.1+f*f*f*f*2.2}
   const q=Math.sqrt(h.now);P[n*4]=h.pos.x;P[n*4+1]=h.pos.y;P[n*4+2]=h.pos.z;P[n*4+3]=h.glow||Math.min(3.2,.28+q*.16);const b=Math.min(3.5,.18*q)*f;C[n*3]=h.color.r*b;C[n*3+1]=h.color.g*b;C[n*3+2]=h.color.b*b;n++}
  geo.instanceCount=n;halo.visible=n>0;if(n){aPos.clearUpdateRanges();aPos.addUpdateRange(0,n*4);aPos.needsUpdate=true;aCol.clearUpdateRanges();aCol.addUpdateRange(0,n*3);aCol.needsUpdate=true}}
 return{add,update,setCounts,all}}
