// render: owns the renderer, sky, light, post-processing, weather visuals, pooled lights and materials. Contract in docs/ARCHITECTURE.md.
import * as THREE from 'three';
import {patchChunks,atmo,shared} from './chunks.js';
import {CascadedSun} from './sun.js';
import {createSky} from './sky.js';
import {createMaterials} from './materials.js';
import {createLights} from './lights.js';
import {createParticles} from './particles.js';
import {createPost} from './post.js';
import {createTop} from './top.js';
const Q={low:{post:false,shadow:1024,splits:[18,60,150],every:2,pts:4,spots:1,tex:512,top:512,pr:1,radius:1.4},
 medium:{post:true,msaa:0,ao:1,ssr:0,rays:false,shadow:1536,splits:[14,50,170],every:2,pts:5,spots:2,tex:512,top:512,pr:1,radius:1.8},
 high:{post:true,msaa:2,ao:2,ssr:18,rays:true,shadow:2048,splits:[13,50,220],every:1,pts:7,spots:3,tex:768,top:1024,pr:1.25,radius:2},
 ultra:{post:true,msaa:4,ao:3,ssr:30,rays:true,shadow:3072,splits:[14,60,320],every:1,pts:10,spots:4,tex:1024,top:1024,pr:1.75,radius:2.4}};
const GRADES={color:0,newsreel:1,sepia:2,noir:3},CSS={color:'',newsreel:'grayscale(1) contrast(1.22) brightness(1.04)',sepia:'sepia(.72) contrast(1.05)',noir:'grayscale(1) contrast(1.6) brightness(.92)'};
const clamp=THREE.MathUtils.clamp,sst=THREE.MathUtils.smoothstep,lerp=THREE.MathUtils.lerp;
export default{id:'render',order:1,runWhenPaused:true,loading:'Setting up the lights',init(ctx){
 const R=ctx.renderer,S=ctx.scene;patchChunks();R.outputColorSpace=THREE.SRGBColorSpace;R.toneMapping=THREE.CustomToneMapping;R.shadowMap.enabled=true;R.shadowMap.type=THREE.PCFShadowMap;R.info.autoReset=false;R.setClearColor(0x000000,1);
 S.background=null;S.fog=new THREE.FogExp2(0xa9b8c0,.0002);
 const st={cloudX:0,cloudZ:0,envGain:1,shared};
 // targets set by callers
 const A={turbidity:2.6,fogColor:null,fogDensity:.00022,exposure:1,cloudCover:.32,rain:0,dust:0,wetness:0,night:0,snow:0,snowfall:0,mist:0,storm:null,heat:0,wind:{x:2.2,z:1.1}};
 const sunIn={dir:new THREE.Vector3(.45,.62,.38).normalize(),color:null,intensity:3.2};
 const sun=new CascadedSun();S.add(sun,sun.target);
 const sky=createSky(ctx,st),mats=createMaterials(ctx,R),lights=createLights(ctx,shared),parts=createParticles(ctx,shared),post=createPost(ctx,shared),top=createTop(ctx);sky.bake();
 // --- overlays for the no-post preset
 const ov=document.createElement('div');ov.style.cssText='position:fixed;inset:0;pointer-events:none;opacity:0';ctx.canvas.after(ov);
 const ov2=document.createElement('div');ov2.style.cssText='position:fixed;inset:0;pointer-events:none;background:radial-gradient(ellipse at center,transparent 55%,rgba(12,7,2,.42) 100%)';ctx.canvas.after(ov2);
 let q=null,cfg=null,grade='color',shakeA=0,flashT=0,flashD=1,bolt=0,scale=1,frame=0,rev=false,dof=null;const flashC=new THREE.Color(),fx={hurt:0,drunk:0};
 const sunDir=new THREE.Vector3(),moonDir=new THREE.Vector3(),lightDir=new THREE.Vector3(),c1=new THREE.Color(),c2=new THREE.Color(),haze=new THREE.Color(),ground=new THREE.Color(),amb=new THREE.Color(),sideC=new THREE.Color(),sunCol=new THREE.Color(),tint=new THREE.Color();
 let userFog=new THREE.Color(),useFog=false,lum=1,expBase=1,rayK=0,lastEl=-1,night=0;
 // exposes the uniforms before anything renders
 function setQuality(n){if(!Q[n])n='high';const ch=n!==q;q=n;cfg={...Q[n]};ctx.quality=n;if(!ch)return;
  const canRev=cfg.post&&R.extensions.has('EXT_clip_control')&&!!R.state.buffers.depth.setReversed;rev=canRev;R.state.buffers.depth.setReversed(canRev);R.state.buffers.depth.setClear?.(1);if(!canRev&&ctx.camera._reversedDepth){ctx.camera._reversedDepth=false}ctx.camera._reversedDepth=canRev;ctx.camera.updateProjectionMatrix();
  if(!ctx.test){R.setPixelRatio(Math.min(devicePixelRatio||1,cfg.pr));R.setSize(innerWidth,innerHeight)}
  const sh=sun.shadow;sh.mapSize.set(cfg.shadow,cfg.shadow);sh.splits=cfg.splits;sh.radius=cfg.radius;sh.bias=(canRev?1:-1)*0;sh.bias=-.00012;sh.normalBias=.035;sh.map?.dispose?.();sh.map=null;
  lights.setCounts(cfg.pts,cfg.spots);mats.setSize(cfg.tex);sky.setQuality(q);top.setSize(cfg.top);scale=1;if(cfg.post)post.setConfig(cfg,rev);else post.free();applyGrade();ctx.bus.emit('render:quality',{quality:q})}
 function applyGrade(){ctx.canvas.style.filter=cfg.post?'':CSS[grade];post.comp.uGrade.value=GRADES[grade];ov2.style.display=cfg.post?'none':''}
 const num=(k,v,lo,hi)=>{if(v!==undefined&&Number.isFinite(+v))A[k]=clamp(+v,lo,hi)};
 const api={materials:mats.api,sun,quality:()=>q,
  setSun({dir,color,intensity}={}){if(dir){sunIn.dir.set(dir.x,dir.y,dir.z);if(sunIn.dir.lengthSq()<1e-8)sunIn.dir.set(0,1,0);sunIn.dir.normalize()}if(color!==undefined)sunIn.color=color===null?null:(sunIn.color||new THREE.Color()).set(color);if(intensity!==undefined)sunIn.intensity=intensity},
  setAtmosphere(o={}){num('turbidity',o.turbidity,1,20);num('fogDensity',o.fogDensity,0,.5);num('exposure',o.exposure,.05,10);for(const k of['cloudCover','rain','dust','wetness','night','snow','mist','heat'])num(k,o[k],0,1);if(o.storm!==undefined)A.storm=o.storm===null?null:clamp(+o.storm,0,1);num('snowfall',o.snowfall,0,1);
   if(o.wind){A.wind.x=o.wind.x||0;A.wind.z=o.wind.z??o.wind.y??0}if(o.fogColor!==undefined){useFog=o.fogColor!==null;if(useFog)userFog.set(o.fogColor)}},
  addLight:o=>lights.add(o),
  setGrade(n){grade=n in GRADES?n:'color';applyGrade()},get grade(){return grade},
  shake(a=.3){shakeA=Math.min(1.5,Math.max(shakeA,a))},
  flash(hex=0xffffff,s=.3){flashC.set(hex);flashD=Math.max(.02,s);flashT=flashD;ov.style.background='#'+flashC.getHexString()},
  setQuality,
  // additions
  setEffect(o={}){for(const k in fx)if(o[k]!==undefined)fx[k]=clamp(+o[k]||0,0,1)},
  setDof(o){dof=o?{focus:Math.max(.2,o.focus||6),aperture:clamp(o.aperture??1,0,3)}:null},
  lightning(az=Math.random()*6.283,power=1){const d=300+Math.random()*2200;bolt=power;sky.dome.material.uniforms.uBolt.value.set(az,Math.random(),0,power);return d/343},
  capture(w=640){api.render(true);const c=document.createElement('canvas');c.width=w;c.height=Math.round(w*R.domElement.height/R.domElement.width);const g=c.getContext('2d');g.filter=ctx.canvas.style.filter||'none';g.drawImage(R.domElement,0,0,c.width,c.height);return c.toDataURL('image/jpeg',.85)},
  isRoofed:(x,z)=>null,invalidateRoofs:()=>top.invalidate(),lights,_top:top,_sky:sky,stats:()=>({calls:info.calls,triangles:info.triangles,textures:R.info.memory.textures,geometries:R.info.memory.geometries,programs:R.info.programs?.length||0,scale,quality:q,fps:1/ema,lights:lights.all.length}),
  get ambient(){return amb},get exposure(){return expBase},
  render};
 delete api.isRoofed;
 const info={calls:0,triangles:0};let ema=1/60,good=0,bad=0,ceil=1,ceilT=0;
 function dynRes(dt){if(ctx.test||!dt)return;ema=ema*.94+Math.min(.1,dt)*.06;ceilT-=dt;if(ceilT<=0)ceil=1;
  if(ema>1/50){bad+=dt;good=0}else if(ema<1/57){good+=dt;bad=0}else{bad=Math.max(0,bad-dt);good=0}
  let n=scale;if(bad>.8){n=Math.max(.55,scale-.1);if(n<scale){ceil=scale-.05;ceilT=25}bad=0;ema=1/55}else if(good>4){n=Math.min(1,ceil,scale+.05);good=0}
  if(Math.abs(n-scale)>.001){scale=n;if(!cfg.post)R.setPixelRatio(Math.min(devicePixelRatio||1,cfg.pr)*scale)}}
 let drawTmp=new THREE.Vector2();
 // everything derived from sun + weather, evaluated per rendered frame
 function resolveAtmosphere(){const d=sunIn.dir;const given=A.night;night=clamp(Math.max(given,sst(-d.y,.05,.2)),0,1);
  if(given>.6&&d.y>.02){moonDir.copy(d);sunDir.set(-d.x,-Math.max(.35,Math.abs(d.y)),-d.z).normalize()} // caller aims the light at the moon
  else{sunDir.copy(d);moonDir.set(-d.x+.25,Math.max(.32,-d.y),-d.z*.8+.3).normalize()}
  const U=sky.U;U.uSun.value.copy(sunDir);U.uMoon.value.copy(moonDir);U.uNight.value=night;U.uCover.value=A.cloudCover;U.uTurb.value=A.turbidity;const storm=A.storm??Math.max(A.rain*.8,sst(A.cloudCover,.85,1)*.35);
  sky.cloudUniforms.uStorm.value=storm;const moved=sky.prepare(ctx.elapsed);const o=sky.out;
  // directional light
  const day=sst(sunDir.y,-.015,.07);const over=1-.6*sst(A.cloudCover,.62,1)-.25*storm-.0;const dustDim=(1-.75*A.dust)/(1+A.fogDensity*55);let inten;
  if(day>.001&&night<.75){lightDir.copy(sunDir);if(lightDir.y<.035){lightDir.y=.035;lightDir.normalize()}if(sunIn.color)sunCol.copy(sunIn.color);else{sunCol.copy(o.sunT);const m=Math.max(sunCol.r,.001);sunCol.multiplyScalar(Math.min(1.08/m,1.25));const g=sunCol.r*.4+sunCol.g*.5+sunCol.b*.1;sunCol.r=lerp(sunCol.r,g*1.12,.28);sunCol.g=lerp(sunCol.g,g,.28);sunCol.b=lerp(sunCol.b,g*.86,.28)}inten=sunIn.intensity*day*over*dustDim*(1-sst(night,.5,.75))}
  else{lightDir.copy(moonDir);sunCol.setRGB(.5,.66,1);const own=given>.6&&d.y>.02;inten=(own?clamp(sunIn.intensity,.05,.45):.2)*sst(night,.35,.8)*over*dustDim}
  sun.color.copy(sunCol);sun.intensity=Math.max(0,inten);sun.position.copy(lightDir);sun.updateMatrixWorld();
  U.uGray.value=clamp(sst(A.cloudCover,.7,1)*.6+A.dust*.5,0,1);
  c1.setRGB(Math.pow(o.sunT.r,.55),Math.pow(o.sunT.g,.62),Math.pow(o.sunT.b,.75)).multiplyScalar(5.6*(1-sst(night,.4,.8))*(1-.7*A.dust));if(night>.5)c1.setRGB(.05,.068,.1).multiplyScalar(1);sky.cloudUniforms.uSunCol.value.copy(c1);sky.dome.material.uniforms.uDisc.value.copy(o.sunT).multiplyScalar((1-A.dust*.8)*(1-storm*.8));
  // haze
  const cov=sst(A.cloudCover,.5,1);haze.copy(o.horizon);haze.r+=.010;haze.g+=.0125;haze.b+=.018;const l=haze.r*.3+haze.g*.5+haze.b*.2;tint.setRGB(l,l*1.0,l*1.03);haze.lerp(tint,.25+.4*sst(sunDir.y,0,.3)+.45*cov);haze.multiplyScalar(1-.35*cov*(1-storm)-.62*storm);
  if(A.dust>0){tint.setRGB(.86,.56,.30).multiplyScalar(l*1.05*(1-.45*A.dust));haze.lerp(tint,sst(A.dust,0,.45))}
  if(useFog){const ul=Math.max(.004,userFog.r*.3+userFog.g*.5+userFog.b*.2);tint.copy(userFog).multiplyScalar(l*(1-.35*cov)/ul);haze.lerp(tint,clamp(.18+A.fogDensity*60,0,.75)*(1-A.dust*.6))}
  sideC.copy(o.side).multiplyScalar((1-cov*.9)*(1-A.dust*.8)*(1-sst(night,.4,.95)));
  const a=atmo,w=A.wind;a[0]=lightDir.x;a[1]=lightDir.y;a[2]=lightDir.z;a[3]=1;a[4]=haze.r;a[5]=haze.g;a[6]=haze.b;a[7]=Math.max(.00001,A.fogDensity+A.dust*A.dust*.028+A.rain*.0011+A.snowfall*.002);
  a[8]=sideC.r;a[9]=sideC.g;a[10]=sideC.b;a[11]=1;const thick=clamp((a[7]-.0006)/.004,0,1);a[12]=lerp(1/420,1/140,thick)*(1-.6*A.dust);a[13]=0;a[14]=1;a[15]=ctx.elapsed%4096;
  a[16]=A.wetness;a[17]=A.rain;a[18]=A.snow;a[19]=night;a[20]=w.x;a[21]=w.z;a[22]=(night>.6?0:.72)*sst(A.cloudCover,.08,.3)*(1-sst(A.cloudCover,.72,.92))*(1-A.dust);a[23]=A.cloudCover;
  a[24]=st.cloudX;a[25]=st.cloudZ;a[26]=1/15000;a[27]=1300;a[34]=.27;a[35]=bolt*.6;
  a[36]=lerp(haze.r,o.zenith.r,.6);a[37]=lerp(haze.g,o.zenith.g,.6);a[38]=lerp(haze.b,o.zenith.b,.6);a[39]=A.dust;if(thick>0||A.dust>0){a[36]=lerp(a[36],haze.r,Math.max(thick,A.dust));a[37]=lerp(a[37],haze.g,Math.max(thick,A.dust));a[38]=lerp(a[38],haze.b,Math.max(thick,A.dust))}
  a[40]=A.mist*.03;a[41]=1/9;S.fog.color.copy(haze);S.fog.density=a[7];
  // ambient estimate for particles, ground bounce and env gain
  amb.copy(o.zenith).multiplyScalar(.55).add(c2.copy(haze).multiplyScalar(.6));amb.r+=.004;amb.g+=.0055;amb.b+=.008;lum=amb.r*.3+amb.g*.55+amb.b*.15;const e=inten*Math.max(.05,lightDir.y)/Math.PI;
  ground.setRGB(.20*(amb.r*1.1+sunCol.r*e),.165*(amb.g*1.1+sunCol.g*e),.115*(amb.b*1.1+sunCol.b*e)).multiplyScalar(1.1);
  parts.light.copy(amb).multiplyScalar(.9).addScalar(bolt*.8+.012+night*.02);parts.light.r+=sunCol.r*inten*.03;parts.light.g+=sunCol.g*inten*.03;parts.light.b+=sunCol.b*inten*.03;
  st.envGain=1.0+bolt*2.5+night*.35;mats.setNight(Math.max(night,1-sst(sunDir.y,-.02,.22),storm*.6));
  // base exposure: bright noon ~1, dusk opens up, night stays dark but readable
  const dusk=1-sst(sunDir.y,-.06,.3);expBase=A.exposure*lerp(lerp(1.9,3.0,dusk),6.5,night)*(1+.35*cov*(1-night)+.3*storm*(1-night)+.35*A.dust*(1-night));
  rayK=(1-cov*.8)*(1-storm)*(night>.6?.0:1)*(.10+.5*clamp(a[7]*300,0,1)+.35*(1-sst(sunDir.y,.05,.45)));return moved}
 function render(cap){const cam=ctx.camera,now=ctx.elapsed;R.info.reset();frame++;const dt=Math.max(0,now-Math.max(0,lastEl));lastEl=now;
  st.cloudX+=(A.wind.x*2.2+3)*dt;st.cloudZ+=(A.wind.z*2.2+1)*dt;
  sky.U.uTime.value=now;sky.dome.material.uniforms.uStarRot.value=now*.0006+(ctx.sys.environment?.hour??0)*.2618;
  const jumped=resolveAtmosphere();const key=A.cloudCover+A.dust+A.rain*.5+night*.7;const kj=Math.abs(key-(st.key??-9))>.12;if(jumped||kj)st.key=key;
  if(cfg.post||frame%3===0||jumped||kj||frame<3)sky.clouds(jumped||kj);
  sky.env(now,key,ground,haze,clamp(A.dust*.9+A.fogDensity*18,0,.95),lum,jumped||kj);if(jumped||kj)post.resetExposure();
  sky.dome.material.uniforms.uBolt.value.w=bolt;S.environmentIntensity=Math.max(S.environmentIntensity,.0);
  // shake
  const px=cam.position.x,py=cam.position.y,pz=cam.position.z,qx=cam.quaternion.x,qy=cam.quaternion.y,qz=cam.quaternion.z,qw=cam.quaternion.w;
  if(shakeA>.002){const t=now*31,k=shakeA*shakeA*.09+shakeA*.012;cam.rotateX(k*(Math.sin(t)+Math.sin(t*2.13+1)*.6)*.5);cam.rotateY(k*(Math.sin(t*1.17+2)+Math.sin(t*1.93)*.6)*.5);cam.rotateZ(k*Math.sin(t*.83+4)*.35);cam.position.y+=k*Math.sin(t*1.4)*.25}
  // the farther near plane keeps road and rail decals stable on 24-bit depth
  const near=cam.near;const mode=ctx.sys.player?.cameraMode;if(!rev&&near<=.1&&mode!=='first'&&mode!=='hood'){cam.near=.22;cam.updateProjectionMatrix()}
  cam.updateMatrixWorld();lights.update(cap?0:dt,now,cam);parts.update(A,q);top.update(cam,now);
  const sh=sun.shadow;sh.autoUpdate=false;const fast=frame%cfg.every===0||jumped||frame<4||ctx.test||cap;if(fast)sh.needsUpdate=true;sun.visible=true;
  const c=post.comp;const fl=flashT>0?flashT/flashD:0;
  if(cfg.post){R.getDrawingBufferSize(drawTmp);c.uExp.value=expBase;c.uBloom.value=.09+.10*night+.12*clamp(a7()*120,0,1)+A.rain*.04;c.uGrain.value=grade==='color'?.026+.02*night:grade==='newsreel'?.13:.06;c.uVig.value=grade==='color'?.42:.85;c.uHurt.value=fx.hurt;c.uDrunk.value=fx.drunk;c.uHeat.value=A.heat;c.uNight.value=night;c.uFlash.value.copy(flashC);c.uFlashK.value=fl*fl*3;
   post.lum.uLo.value=lerp(.72,.6,night);post.lum.uHi.value=lerp(1.9,1.35,night);
   post.render(S,cam,drawTmp.x*scale,drawTmp.y*scale,{time:now%1000,rain:A.rain,sunDir:lightDir,rayK,rayCol:c1.copy(sunCol).multiplyScalar(.35),dt:Math.max(dt,ctx.test?.2:0),dof})}
  else{R.toneMappingExposure=expBase;R.setRenderTarget(null);R.clear();R.render(S,cam);ov.style.opacity=fl*fl}
  info.calls=R.info.render.calls;info.triangles=R.info.render.triangles;
  if(cam.near!==near){cam.near=near;cam.updateProjectionMatrix()}
  cam.position.set(px,py,pz);cam.quaternion.set(qx,qy,qz,qw);cam.updateMatrixWorld()}
 const a7=()=>atmo[7];
 R.domElement.addEventListener('webglcontextrestored',()=>{sky.bake();sky.reset();mats.rebake();top.setSize(cfg.top);if(cfg.post)post.setConfig(cfg,rev)});
 R.domElement.addEventListener('webglcontextlost',e=>e.preventDefault());
 setQuality(ctx.quality);ctx.render=render;
 this.update=(dt)=>{const r=ctx.realDt||0;if(shakeA>0)shakeA=Math.max(0,shakeA-r*(1.1+shakeA*1.6));if(flashT>0)flashT-=r;if(bolt>0){bolt-=r*2.6;if(bolt<0)bolt=0;else if(Math.random()<r*5)bolt=Math.min(1,bolt+.4)}dynRes(r)};
 ctx.bus.on('state:loaded',()=>{top.invalidate();post.resetExposure()});ctx.bus.on('player:respawn',()=>post.resetExposure());
 return api}};
