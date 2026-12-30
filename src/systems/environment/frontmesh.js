// The body of a weather front seen from outside: a towering dust wall, or a rain shaft under a shelf of cloud.
// One closed ring per front, shaped on the CPU once and rolled on the GPU.
import * as THREE from 'three';
import {clamp,smooth} from './climate.js';
import {puffTexture} from './puff.js';
const N=352,M=30;
const VERT=/*glsl*/`attribute vec3 aN;attribute vec2 aArc;varying vec3 vN,vT;varying vec2 vP;varying float vTop;varying vec3 vV;uniform float uT,uAmp,uH;uniform sampler2D uNoise,uPuff;
#include <fog_pars_vertex>
float bil(vec2 p){return textureLod(uPuff,p/1300.,3.).b;}
void main(){vec3 p=position;float h=p.y;vP=vec2(aArc.x,h);vN=aN;vT=vec3(aN.z,0.,-aN.x);
 float hump=texture2D(uNoise,vec2(aArc.x/5200.,.21)).r;vTop=uH*(.62+.5*hump)*aArc.y;p.y=min(h,vTop*1.08);h=p.y;vP.y=h;
 float v=clamp(h/max(vTop,1.),0.,1.);float b=bil(vec2(aArc.x,h-uT*9.));
 p+=aN*uAmp*((b-.5)*85.*(.35+.65*v)+sin(v*2.6)*46.-v*v*v*70.);
 vec4 w=modelMatrix*vec4(p,1.);vec4 mvPosition=viewMatrix*w;gl_Position=projectionMatrix*mvPosition;
 vV=(cameraPosition-w.xyz)*mat3(modelMatrix);
 #include <fog_vertex>
}`;
const HEAD=/*glsl*/`varying vec3 vN,vT;varying vec2 vP;varying float vTop;uniform float uT,uFade,uH;uniform vec3 uSunDir,uSunCol,uAmb;uniform sampler2D uPuff;varying vec3 vV;
#include <common>
#include <fog_pars_fragment>
`,TAIL='\n#include <tonemapping_fragment>\n#include <colorspace_fragment>\n';
const DUST=HEAD+/*glsl*/`
void main(){float v=clamp(vP.y/max(vTop,1.),0.,1.);vec2 w=(texture2D(uNoise,vP/700.+uT*.0015).rg-.5);vec2 p=vP-vec2(uT*2.,uT*9.)+w*70.;vec2 q=p-vec2(uT*1.5,uT*5.)+w.yx*40.;
 vec4 a0=texture2D(uPuff,p/1300.,1.6),a1=texture2D(uPuff,q/470.+.37,1.8);float wide=texture2D(uNoise,p/2600.).r;float near=1.-smoothstep(120.,700.,vFogDepth);
 float wisp=texture2D(uNoise,q/330.).r*.6+texture2D(uNoise,q/110.+.2).r*.4;
 vec2 g=(a0.xy-.5)*1.1+(a1.xy-.5)*.5;float ao=mix(a0.a,1.,.25)*mix(1.,a1.a,.45);
 float puff=a0.b*.65+a1.b*.35;float nv=max(0.,dot(normalize(vN),normalize(vV)));
 float edge=v+(.62-puff)*.36+(.5-wide)*.16+(.5-wisp)*.34;edge=max(edge,1.02-nv*1.7+(.5-wisp)*.5);float a=1.-smoothstep(.62,1.,edge);a*=a*(3.-2.*a);a=min(a,1.);if(a*uFade<.01)discard;
 vec3 n=normalize(normalize(vN)-normalize(vT)*g.x*2.5+vec3(0.,1.,0.)*(-g.y*2.5+.15+.35*v));
 float wrap=max(0.,dot(n,uSunDir)*.62+.38);
 float low=smoothstep(.0,.75,v+(wide-.5)*.5+(wisp-.5)*.25);vec3 alb=mix(vec3(.105,.058,.030),vec3(.34,.208,.112),low*(.6+.5*wide));alb*=.82+.36*wisp;
 float shade=mix(.2,1.,low);                          // the wall stands in its own shadow near the ground
 float back=max(0.,-dot(normalize(vN),uSunDir))*smoothstep(.55,.95,edge);
 vec3 c=alb*(uSunCol*(wrap*ao*shade*.52+.05*shade+back*.4)+uAmb*(1.25*(.6+.4*n.y)*mix(ao,1.,.4)*mix(.38,1.,low)));
 gl_FragColor=vec4(c,a*uFade);
 gl_FragColor.rgb=hzApply(gl_FragColor.rgb,vHazeRel*.26,cameraPosition);${TAIL}}`;
// loose rolls of dust thrown ahead of the wall and boiling on its face, so it never reads as a solid
const PV=/*glsl*/`attribute vec4 aS;varying vec2 vQ;varying vec2 vS;varying float vA,vH;uniform float uT,uFade,uLat,uHalf,uFront;uniform vec3 uSunDir;varying vec3 vSun;
#include <fog_pars_vertex>
void main(){vQ=position.xy;vS=aS.zw;float span=2600.;float x=uLat+mod(aS.x*span+uT*(aS.w-.5)*8.-uLat,span)-span*.5;float base=step(aS.y,.55);float h=mix(60.+330.*(aS.y-.55)/.45,12.,base);float rise=fract(aS.z*7.+uT*(.03+.03*aS.w));
 float size=mix(70.+60.*aS.w,42.+58.*aS.w,base);h+=base*rise*60.;float ed=smoothstep(uHalf-60.,uHalf-420.,abs(x));
 vec3 p=vec3(x,0.,uFront-(1.-ed)*200.+mix(10.+20.*aS.z,20.+rise*46.,base));vec4 w=modelMatrix*vec4(p,1.);w.y+=h;vec4 mvPosition=viewMatrix*w;float d=-mvPosition.z;mvPosition.xy+=position.xy*vec2(size*1.25,size)*(1.+.4*rise*base);
 vA=ed*uFade*smoothstep(30.,160.,d)*mix(.55,.8*smoothstep(0.,.15,rise)*smoothstep(1.,.6,rise),base);vH=h/300.;vSun=normalize((viewMatrix*modelMatrix*vec4(uSunDir,0.)).xyz);gl_Position=vA>.01?projectionMatrix*mvPosition:vec4(2.,2.,2.,1.);
 #include <fog_vertex>
}`,PF=/*glsl*/`varying vec2 vQ,vS;varying float vA,vH;varying vec3 vSun;uniform float uT;uniform vec3 uSunCol,uAmb;uniform sampler2D uPuff;
#include <common>
#include <fog_pars_fragment>
void main(){float r=dot(vQ,vQ);if(r>1.)discard;vec2 q=vQ*.16+vS*9.;float n=texture2D(uNoise,q+vec2(0.,uT*.006)).r;vec4 pf=texture2D(uPuff,vQ*.14+vS*5.-vec2(0.,uT*.004),1.5);
 float a=smoothstep(1.,.25,sqrt(r)+(.5-n)*.9)*vA;if(a<.005)discard;vec3 nn=normalize(vec3(vQ*.8-(pf.xy-.5)*1.4,.75));float l=max(0.,dot(nn,vSun)*.6+.4);float up=clamp(vH+.35+vQ.y*.3,0.,1.);
 vec3 alb=mix(vec3(.13,.075,.040),vec3(.33,.205,.112),up);vec3 c=alb*(uSunCol*l*.5*mix(.3,1.,up)+uAmb*1.2*mix(.5,1.,up));gl_FragColor=vec4(hzApply(c,vHazeRel*.26,cameraPosition),a);${TAIL}}`;
const RAIN=HEAD+/*glsl*/`uniform float uDark,uSnow;
void main(){float v=clamp(vP.y/max(vTop,1.),0.,1.);float wide=texture2D(uNoise,vP/2300.+vec2(uT*.002,0.)).r;float cloud=smoothstep(.50,.64,v+(wide-.5)*.30);
 float sl=vP.x+vP.y*.18;float s=texture2D(uNoise,vec2(sl/1500.,vP.y/7000.+uT*.012)).r*.55+texture2D(uNoise,vec2(sl/420.,vP.y/4200.+uT*.02)).r*.3+texture2D(uNoise,vec2(sl/130.,vP.y/2600.+uT*.03)).r*.15;
 float sheet=smoothstep(.25,.75,s);float a=mix(mix(.62,.97,sheet)*mix(.7,1.,uDark),.98,cloud);a*=1.-smoothstep(.72,.98,v+(wide-.5)*.25);
 float nv=max(0.,dot(normalize(vN),normalize(vV)));a*=smoothstep(.02,.5,nv+(s-.5)*.3);
 vec4 pf=texture2D(uPuff,(vP-vec2(uT*3.,uT))/1500.);vec3 rain=uAmb*mix(.72,.40,sheet*uDark)*vec3(.95,1.,1.06);vec3 cl=uAmb*mix(.70,.30,uDark)*(.45+.65*pf.a*(.6+.6*pf.b)-.5*(pf.y-.5));
 rain=mix(rain,uAmb*1.05,uSnow);cl=mix(cl,uAmb*.9,uSnow);vec3 c=mix(rain,cl,cloud);
 gl_FragColor=vec4(c,a*uFade);gl_FragColor.rgb=hzApply(gl_FragColor.rgb,vHazeRel*.38,cameraPosition);${TAIL}}`;
export function createFrontMesh(ctx,kind){
 const dust=kind==='dust',count=(N+1)*(M+1),pos=new Float32Array(count*3),nor=new Float32Array(count*3),arc=new Float32Array(count*2),idx=new Uint32Array(N*M*6);let k=0;
 for(let i=0;i<N;i++)for(let j=0;j<M;j++){const a=i*(M+1)+j,b=a+M+1;idx[k++]=a;idx[k++]=a+1;idx[k++]=b;idx[k++]=b;idx[k++]=a+1;idx[k++]=b+1}
 const g=new THREE.BufferGeometry();g.setAttribute('position',new THREE.BufferAttribute(pos,3));g.setAttribute('aN',new THREE.BufferAttribute(nor,3));g.setAttribute('aArc',new THREE.BufferAttribute(arc,2));g.setIndex(new THREE.BufferAttribute(idx,1));
 const U={...THREE.UniformsUtils.clone(THREE.UniformsLib.fog),uNoise:THREE.UniformsLib.fog.uNoise||{value:null},uSkyTop:THREE.UniformsLib.fog.uSkyTop||{value:null},uAtmo:THREE.UniformsLib.fog.uAtmo||{value:new Float32Array(48)},
  uPuff:{value:puffTexture(ctx)},uT:{value:0},uFade:{value:0},uAmp:{value:dust?1:.12},uH:{value:dust?470:900},uSunDir:{value:new THREE.Vector3(0,1,0)},uSunCol:{value:new THREE.Color()},uAmb:{value:new THREE.Color()},uDark:{value:1},uSnow:{value:0}};
 const mat=new THREE.ShaderMaterial({uniforms:U,vertexShader:VERT,fragmentShader:dust?DUST:RAIN,transparent:true,depthWrite:dust,side:THREE.FrontSide,fog:true});
 const mesh=new THREE.Mesh(g,mat);mesh.name='front_'+kind;mesh.frustumCulled=false;mesh.visible=false;mesh.renderOrder=dust?8:7;mesh.raycast=()=>{};mesh.userData.noTop=true;mesh.castShadow=mesh.receiveShadow=false;ctx.scene.add(mesh);
 let puffs=null;if(dust){const pg=new THREE.InstancedBufferGeometry(),r=ctx.makeRng('front-puffs'),n=170,a=new Float32Array(n*4);for(let i=0;i<a.length;i++)a[i]=r();pg.setAttribute('position',new THREE.BufferAttribute(new Float32Array([-1,-1,0,1,-1,0,1,1,0,-1,1,0]),3));pg.setIndex([0,1,2,0,2,3]);pg.setAttribute('aS',new THREE.InstancedBufferAttribute(a,4));pg.instanceCount=n;
  U.uLat={value:0};U.uHalf={value:1000};U.uFront={value:0};puffs=new THREE.Mesh(pg,new THREE.ShaderMaterial({uniforms:U,vertexShader:PV,fragmentShader:PF,transparent:true,depthWrite:false,fog:true}));puffs.frustumCulled=false;puffs.raycast=()=>{};puffs.userData.noTop=true;puffs.renderOrder=9;mesh.add(puffs)}
 let cur=null;
 // superellipse footprint, denser along the leading face
 function shape(f){const a=f.W-120,b=f.D/2;let s=0,px=0,pz=0;for(let i=0;i<=N;i++){const t=i/N,u=(t-.5)*2,th=Math.PI/2+Math.sign(u)*Math.pow(Math.abs(u),1.35)*Math.PI,c=Math.cos(th),q=Math.sin(th),x=Math.sign(c)*Math.pow(Math.abs(c),.55)*a,z=Math.sign(q)*Math.pow(Math.abs(q),.55)*b;
   let nx=Math.sign(c)*Math.pow(Math.abs(c),1.45)/a,nz=Math.sign(q)*Math.pow(Math.abs(q),1.45)/b;const l=Math.hypot(nx,nz)||1;nx/=l;nz/=l;if(i)s+=Math.hypot(x-px,z-pz);px=x;pz=z;const lead=dust?.42+.58*smooth(-.5,.8,q):1;
   for(let j=0;j<=M;j++){const o=i*(M+1)+j,v=j/M;pos[o*3]=x;pos[o*3+1]=-60+v*(U.uH.value*1.15+60);pos[o*3+2]=z;nor[o*3]=nx;nor[o*3+1]=0;nor[o*3+2]=nz;arc[o*2]=s;arc[o*2+1]=lead}}
  for(const n in g.attributes)g.attributes[n].needsUpdate=true}
 return{mesh,update(f,d,lat,T,pw,elapsed,light){if(!f){mesh.visible=false;cur=null;return}
   const out=Math.max(-d,d-f.D,Math.abs(lat)-f.W); // metres outside the front, negative when in it
   const fade=pw*(dust?smooth(-8,70,out):smooth(-60,420,out));U.uFade.value=fade;mesh.visible=fade>.012;if(!mesh.visible)return;
   if(cur!==f.id){cur=f.id;shape(f)}
   const s=(T-f.t0)*f.v-f.D/2,x=f.x+f.dx*s,z=f.z+f.dz*s;mesh.position.set(x,0,z);mesh.rotation.y=Math.atan2(f.dx,f.dz);mesh.updateMatrixWorld();
   if(puffs){U.uLat.value=lat;U.uHalf.value=f.W;U.uFront.value=f.D/2;puffs.visible=d<200}
   U.uT.value=elapsed%4000;U.uDark.value=f.kind==='storm'?1:f.kind==='snow'?0:.45;U.uSnow.value=f.kind==='snow'?1:0;U.uAmb.value.copy(light.amb);U.uSunCol.value.copy(light.sun);
   const c=Math.cos(-mesh.rotation.y),q=Math.sin(-mesh.rotation.y),e=light.dir;U.uSunDir.value.copy(e);
   // normals stay in front space, so turn the sun into it
   U.uSunDir.value.set(c*e.x+q*e.z,e.y,-q*e.x+c*e.z)},
  dispose(){g.dispose();mat.dispose();mesh.removeFromParent()}}}
