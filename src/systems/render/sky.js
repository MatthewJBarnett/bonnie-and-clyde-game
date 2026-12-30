// Sky: scattering LUT, time-sliced volumetric cloud dome, stars, moon, and the environment map. Also derives haze colours on the CPU.
import * as THREE from 'three';
import {ATMOS,NOISE} from './glsl.js';
import {pass,run,rt} from './fsq.js';
import {bindRT,texNoise} from './chunks.js';
const SKY=5.6; // solar irradiance used for the sky, relative to a noon sun of intensity ~3.2
const V=THREE.Vector3;
// ---- CPU copy of the atmosphere, used for haze, ambient and automatic sun colour
const bR=[5.802e-3,13.558e-3,33.1e-3],bO=[.65e-3,1.881e-3,.085e-3],RG=6360,RA=6420;
const far=(ox,oy,oz,dx,dy,dz,r)=>{const b=ox*dx+oy*dy+oz*dz,c=ox*ox+oy*oy+oz*oz-r*r,h=b*b-c;return h<0?null:[-b-Math.sqrt(h),-b+Math.sqrt(h)]};
const od=[0,0,0];
function sunOD(x,y,z,s){const t=far(x,y,z,s.x,s.y,s.z,RA)[1]/6;od[0]=od[1]=od[2]=0;for(let i=0;i<6;i++){const k=t*(i+.5),h=Math.max(0,Math.hypot(x+s.x*k,y+s.y*k,z+s.z*k)-RG);od[0]+=Math.exp(-h/8)*t;od[1]+=Math.exp(-h/1.2)*t;od[2]+=Math.max(0,1-Math.abs(h-25)/15)*t}return od}
export function transmittance(s,turb,out){const o=sunOD(0,RG+.25,0,s),m=1.6e-3*turb*1.11;const y=THREE.MathUtils.smoothstep(s.y,-.03,.02);return out.setRGB(...[0,1,2].map(i=>y*Math.exp(-(bR[i]*o[0]+m*o[1]+bO[i]*o[2]))))}
export function radiance(d,s,turb,out){const bM=1.6e-3*turb,oy=RG+.25;let tm=far(0,oy,0,d.x,d.y,d.z,RA)[1];const g=far(0,oy,0,d.x,d.y,d.z,RG);if(g&&g[0]>0)tm=Math.min(tm,g[0]);
 const mu=d.dot(s),k=.78,pR=.0596831*(1+mu*mu),pM=.1193662*(1-k*k)*(1+mu*mu)/((2+k*k)*Math.pow(1+k*k-2*k*mu,1.5));let a=0,b=0,c=0,pt=0;const L=[0,0,0];
 for(let i=0;i<16;i++){const f=(i+1)/16,t=tm*f*f,dt=t-pt,m=pt+dt*.5;pt=t;const x=d.x*m,y=oy+d.y*m,z=d.z*m,r=Math.hypot(x,y,z),h=Math.max(0,r-RG);const e0=Math.exp(-h/8)*dt,e1=Math.exp(-h/1.2)*dt,e2=Math.max(0,1-Math.abs(h-25)/15)*dt;a+=e0;b+=e1;c+=e2;
  const sh=THREE.MathUtils.smoothstep((x*s.x+y*s.y+z*s.z)/r+Math.sqrt(2*h/RG),-.02,.02);if(!sh)continue;const o=sunOD(x,y,z,s);
  for(let j=0;j<3;j++){const v=bR[j]*a+1.11*bM*b+bO[j]*c,so=bR[j]*o[0]+1.11*bM*o[1]+bO[j]*o[2];L[j]+=Math.exp(-v-so)*sh*(bR[j]*e0*pR+bM*e1*pM)+Math.exp(-so*.35-v)*.055*sh*(bR[j]*e0+bM*e1)}}
 return out.setRGB(L[0]*SKY,L[1]*SKY,L[2]*SKY)}
// ---- shaders
const LUT_FN=/*glsl*/`
uniform sampler2D uLut;uniform vec3 uSun,uMoon,uMoonCol;uniform float uNight,uCover,uGray;
vec3 lutSky(vec3 d){vec2 a=normalize(d.xz+1e-5),b=normalize(uSun.xz+1e-5);float u=acos(clamp(dot(a,b),-1.,1.))/3.14159265;float el=asin(clamp(d.y,0.,1.))/1.5707963;return texture2D(uLut,vec2(mix(.5/128.,1.-.5/128.,u),mix(.5/96.,1.-.5/96.,sqrt(el)))).rgb;}
vec3 nightSky(vec3 d){float h=1.-clamp(d.y,0.,1.);vec3 c=mix(vec3(.0035,.0058,.0125),vec3(.011,.0125,.017),h*h*h);float m=max(0.,dot(d,uMoon));return c+uMoonCol*(pow(m,6.)*.012+pow(m,90.)*.05);}
vec2 domeUV(vec3 d){return d.xz/(1.+max(d.y,0.))*.5+.5;}
`;
const cloudFrag=/*glsl*/`precision highp sampler3D;varying vec2 vUv;uniform sampler3D uVol;uniform sampler2D uNoiseT;uniform vec2 uOff;uniform float uStorm;uniform vec3 uSunCol;uniform float uSteps;
${LUT_FN}
float R=420000.;
float shell(vec3 d,float h){float b=R*d.y;return -b+sqrt(b*b+2.*R*h+h*h);}
float gFine=1.;float density(vec3 p,float hh,bool fine){vec2 q=p.xz+uOff;float c=texture2D(uNoiseT,q*uScale).r*.65+texture2D(uNoiseT,q*uScale*2.7+.31).r*.35;
 float cv=c-(.70-.42*uCover-.34*smoothstep(.65,1.,uCover));if(cv<=0.)return 0.;float cov=smoothstep(0.,.07,cv);
 float top=mix(.3,1.,smoothstep(0.,.22,cv));float prof=smoothstep(0.,.05,hh)*(1.-smoothstep(top*.55,top,hh));
 vec4 v=texture(uVol,vec3(q.x,p.y*1.5,q.y)/2900.);float base=cov*prof;float d=base-(1.-v.r)*1.05*(1.-uCover*.55);
 if(fine&&d>0.&&d<.4){float e=texture(uVol,vec3(q.x,p.y,q.y)/720.).g;d-=(1.-e)*.24*gFine*(1.-d*2.);}
 return clamp(d*2.6,0.,1.2);}
float hg(float m,float g){return .0795775*(1.-g*g)/pow(1.+g*g-2.*g*m,1.5);}
void main(){vec2 q=vUv*2.-1.;float r2=dot(q,q);if(r2>1.1){gl_FragColor=vec4(0);return;}r2=min(r2,.99995);vec3 d=vec3(2.*q.x,1.-r2,2.*q.y)/(1.+r2);
 float thick=mix(1050.,1300.,uCover),h0=1200.,t0=shell(d,h0),t1=shell(d,h0+thick);t1=min(t1,t0+6500.);
 vec3 L=uNight>.5?uMoon:uSun;L=normalize(vec3(L.x,max(L.y,.09),L.z));float mu=dot(d,L);
 float n=uSteps;float dt=(t1-t0)/n;gFine=clamp(1.7-dt/110.,0.,1.);float jit=.4+.2*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
 float T=1.;vec3 C=vec3(0);float sig=.011*(1.+uStorm*1.2);
 vec3 up=lutSky(vec3(0,1,0))*1.25+nightSky(vec3(0,1,0));vec3 hz=lutSky(normalize(vec3(d.x,.16,d.z)))+nightSky(d);
 up=mix(up,vec3(dot(up,vec3(.3,.5,.2)))*1.5,.55+uCover*.35);hz=mix(hz,vec3(dot(hz,vec3(.33))),.4*uCover);
 float ph=mix(hg(mu,.72)*.55+hg(mu,-.18)*.45,.0795775,.25)*12.566;float dist=0.,wsum=0.;
 if(t0<90000.){float st0=dt,t=t0+dt*jit,miss=0.;for(float i=0.;i<n*2.;i++){if(t>t1)break;vec3 p=d*t;float alt=length(p+vec3(0,R,0))-R;float hh=clamp((alt-h0)/thick,0.,1.);p.y=alt;
  float de=density(p,hh,true);if(de<=0.){if(st0<dt){miss++;if(miss>4.){st0=dt;miss=0.;}}t+=st0;continue;}
  if(st0==dt){st0=dt*.22;miss=0.;t-=dt*.78;continue;}
  float od=0.;float st=60.;vec3 sp=p;for(int j=0;j<5;j++){sp+=L*st;od+=density(sp,clamp((sp.y-h0)/thick,0.,1.),false)*st;st*=1.7;}
  float b=exp(-od*sig*.6)*.95+exp(-od*sig*.1)*.27;b*=mix(1.,1.-exp(-de*60.*sig*2.2-hh*1.2),.45);
  vec3 amb=mix(hz*.5,up,.25+.75*hh)*mix(1.,.42,uStorm)*(.55+.45*hh);
  vec3 S=uSunCol*b*min(ph,2.2)*.36+amb*1.45;float a=1.-exp(-de*sig*st0);C+=T*S*a;dist+=T*a*t;wsum+=T*a;T*=1.-a;if(T<.01)break;t+=st0;}}
 // cirrus
 float ci=0.;{float tc=shell(d,7000.);vec2 w=(d.xz*tc+uOff*1.6)*.0000105;float c=texture2D(uNoiseT,w*vec2(1.,2.6)+texture2D(uNoiseT,w*.7).gr*.12).r;c=smoothstep(.48,.86,c+uCover*.1)*texture2D(uNoiseT,w*7.).r;ci=c*.55*smoothstep(.02,.25,d.y)*(1.-uStorm);C+=T*ci*(uSunCol*(.10+.25*hg(mu,.7)*2.)+up*.7);T*=1.-ci;}
 float al=1.-T;if(wsum>0.){float D=dist/wsum;float f=exp(-D*.00002*(1.+uStorm));C=mix(lutSky(vec3(d.x,max(d.y,.01),d.z))*al+nightSky(d)*al,C,f);}
 float hor=smoothstep(.0,.05,d.y);gl_FragColor=vec4(min(C,vec3(60.))*hor,al*hor);}`.replace('uniform float uSteps;','uniform float uSteps;uniform float uScale;');
export const SKY_COMMON=/*glsl*/`${LUT_FN}
uniform sampler2D uCA,uCB;uniform float uMix,uWarp;uniform vec2 uDrift;
vec4 clouds(vec3 d){vec2 q=domeUV(d);if(d.y<0.)return vec4(0);vec2 k=uDrift*max(d.y,.02);vec2 e=.6/vec2(textureSize(uCB,0));vec4 s=vec4(0);for(int i=0;i<4;i++){vec2 o=vec2(i==0||i==3?-e.x:e.x,i<2?-e.y:e.y);s+=mix(texture2D(uCA,q-k*uMix+o),texture2D(uCB,q+k*(1.-uMix)+o),uMix);}return s*.25;}
vec3 skyBase(vec3 d){vec3 c=lutSky(d)+nightSky(d);float gl=dot(c,vec3(.34,.42,.24));c=mix(c,gl*vec3(1.03,1.,.99),.62*exp(-max(d.y,0.)*5.)*smoothstep(.0,.3,uSun.y));return mix(c,vec3(dot(c,vec3(.3,.5,.2))),uGray);}
`;
export function createSky(ctx,S){const R=ctx.renderer;const U={uLut:{value:null},uSun:{value:new V(0,1,0)},uMoon:{value:new V(0,1,0)},uMoonCol:{value:new THREE.Color(.55,.68,1)},uNight:{value:0},uCover:{value:.3},uGray:{value:0},uCA:{value:null},uCB:{value:null},uMix:{value:1},uDrift:{value:new THREE.Vector2()},uWarp:{value:0},uTime:{value:0},uSky:{value:SKY},uTurb:{value:2.5}};
 // --- bakes
 const nrt=rt(256,256,{type:THREE.UnsignedByteType,wrapS:THREE.RepeatWrapping,wrapT:THREE.RepeatWrapping,minFilter:THREE.LinearMipmapLinearFilter,generateMipmaps:true,anisotropy:4});
 const nmat=pass(NOISE+`varying vec2 vUv;void main(){vec2 p=vUv;float a=fbm(p*6.,6.);float w=1.-wor(p*8.,8.,1.).x*.6-wor(p*19.,19.,1.).x*.3;gl_FragColor=vec4(clamp((a-.5)*1.9+.5,0.,1.),clamp(w,0.,1.),fbm(p*24.,24.),h21(floor(p*256.)));}`);
 const vol=new THREE.WebGL3DRenderTarget(64,64,64,{type:THREE.UnsignedByteType,depthBuffer:false});Object.assign(vol.texture,{wrapS:THREE.RepeatWrapping,wrapT:THREE.RepeatWrapping,wrapR:THREE.RepeatWrapping,minFilter:THREE.LinearFilter,magFilter:THREE.LinearFilter});
 const vmat=pass(NOISE+`varying vec2 vUv;uniform float z;void main(){vec3 p=vec3(vUv,z);float pe=gn3(p*4.,4.)*.6+gn3(p*8.,8.)*.3+gn3(p*16.,16.)*.1;float w=wor3(p*4.,4.)*.6+wor3(p*8.,8.)*.28+wor3(p*16.,16.)*.12;float pw=clamp((pe-.5)*1.5+.5,0.,1.);pw=clamp(mix(w,1.,pw*.62),0.,1.);float d=wor3(p*8.,8.)*.55+wor3(p*16.,16.)*.3+gn3(p*32.,32.)*.15;gl_FragColor=vec4(clamp((pw-.3)*1.55,0.,1.),clamp(d*1.3,0.,1.),0,1);}`,{z:{value:0}});
 function bake(){run(R,nmat,nrt);bindRT(texNoise,R,nrt);for(let i=0;i<64;i++){vmat.uniforms.z.value=(i+.5)/64;run(R,vmat,vol,i)}lastSun.set(9,9,9);tile=-1}
 const lut=rt(128,96);U.uLut.value=lut.texture;
 const lmat=pass(ATMOS+`varying vec2 vUv;uniform vec3 uSun;uniform float uTurb,uSky;void main(){vec2 u=clamp((vUv-vec2(.5/128.,.5/96.))/vec2(1.-1./128.,1.-1./96.),0.,1.);float az=u.x*3.14159265,el=u.y*u.y*1.5707963;vec2 b=vec2(length(uSun.xz),0.);vec3 s=vec3(b.x,uSun.y,0.);vec3 d=vec3(cos(az)*cos(el),max(.001,sin(el)),sin(az)*cos(el));gl_FragColor=vec4(atmos(normalize(d),normalize(s),uTurb)*uSky,1.);}`,{uSun:U.uSun,uTurb:U.uTurb,uSky:U.uSky});
 // --- clouds
 let cr=[],size=0,tile=-1,build=2,a=0,b=1,blend=1,first=true;const TN=4;
 const cu={...U,uVol:{value:vol.texture},uNoiseT:{value:texNoise},uOff:{value:new THREE.Vector2()},uStorm:{value:0},uSunCol:{value:new THREE.Color()},uSteps:{value:20},uScale:{value:1/15000}};delete cu.uCA;delete cu.uCB;
 const cmat=pass(cloudFrag,cu,{glslVersion:null});
 function setQuality(q){const s={low:384,medium:640,high:896,ultra:1280}[q];cu.uSteps.value={low:26,medium:28,high:34,ultra:48}[q];if(s!==size){cr.forEach(r=>r.dispose());size=s;cr=[0,1,2].map(()=>rt(s,s));first=true;tile=-1}}
 const T2=n=>{const s=size/TN;return[(n%TN)*s,Math.floor(n/TN)*s,s,s]};
 let bx=0,bz=0,ax=0,az=0,ox=0,oz=0; // cloud offsets each map was built with
 function clouds(force){
  if(first||force){cu.uOff.value.set(S.cloudX,S.cloudZ);run(R,cmat,cr[0]);a=b=0;build=1;blend=1;tile=-1;first=false;ax=bx=S.cloudX;az=bz=S.cloudZ;U.uCA.value=U.uCB.value=cr[0].texture;U.uDrift.value.set(0,0);U.uMix.value=1;return}
  if(S.frozen)return;
  if(tile<0){build=[0,1,2].find(i=>i!==a&&i!==b);ox=S.cloudX;oz=S.cloudZ;cu.uOff.value.set(ox,oz);tile=0}
  run(R,cmat,cr[build],0,T2(tile));tile++;U.uMix.value=Math.min(1,tile/(TN*TN));
  if(tile===TN*TN){a=b;b=build;U.uCA.value=cr[a].texture;U.uCB.value=cr[b].texture;ax=bx;az=bz;bx=ox;bz=oz;U.uDrift.value.set((ax-bx)/4800,(az-bz)/4800);U.uMix.value=0;tile=-1}}
 // --- dome
 const dome=new THREE.Mesh(new THREE.SphereGeometry(1,32,20),new THREE.ShaderMaterial({side:THREE.BackSide,depthWrite:false,fog:true,uniforms:{...THREE.UniformsUtils.clone({fogColor:{value:new THREE.Color()},fogDensity:{value:0},fogNear:{value:0},fogFar:{value:0}}),...S.shared,...U,uStarRot:{value:0},uSunDisc:{value:1},uBolt:{value:new THREE.Vector4()}},
  vertexShader:`varying vec3 vD;void main(){vD=position;vec4 p=projectionMatrix*vec4(mat3(viewMatrix)*position*50.,1.);gl_Position=p;
#ifdef USE_REVERSED_DEPTH_BUFFER
 gl_Position.z=0.;
#else
 gl_Position.z=p.w*.9999999;
#endif
}`,
  fragmentShader:`varying vec3 vD;\n#include <common>\n#include <fog_pars_fragment>\n${SKY_COMMON}
uniform float uStarRot,uSunDisc,uTime;uniform vec4 uBolt;
float hh(vec3 p){p=fract(p*.1031);p+=dot(p,p.zyx+31.32);return fract((p.x+p.y)*p.z);}
vec3 stars(vec3 d){float c=cos(uStarRot),s=sin(uStarRot);vec3 ax=normalize(vec3(0.,.55,-.83));d=d*c+cross(ax,d)*s+ax*dot(ax,d)*(1.-c);vec3 o=vec3(0);
 for(int k=0;k<2;k++){float f=k==0?90.:190.;vec3 p=d*f,i=floor(p);float r=hh(i+float(k)*17.);if(r>.986){vec3 q=vec3(hh(i+1.3),hh(i+2.7),hh(i+5.1))*.6+.2;vec3 e=normalize(i+q);float a=length(cross(d,e))*f;float m=(r-.986)/.014;m=m*m*m;float tw=.75+.25*sin(uTime*(2.+m*5.)+r*900.);
  o+=mix(vec3(1.,.78,.58),vec3(.72,.84,1.),hh(i+9.))*(.03+m*.75)*smoothstep(.22,.02,a)*tw;}}
 float b=dot(d,normalize(vec3(.4,.35,.85)));float mw=exp(-b*b*16.);vec2 q=vec2(atan(d.x,d.y)*1.3,b*2.);float n=texture2D(uNoise,q*.45).r*texture2D(uNoise,q*1.3+.2).r;o+=vec3(.55,.62,.85)*mw*n*.034;return o;}
vec3 moon(vec3 d){float m=dot(d,uMoon);if(m<.9985)return vec3(0);vec3 x=normalize(cross(vec3(0,1,0),uMoon)),y=cross(uMoon,x);vec2 p=vec2(dot(d,x),dot(d,y))/.0235;float r=dot(p,p);if(r>1.)return vec3(0);vec3 n=vec3(p,sqrt(1.-r));float l=smoothstep(-.05,.35,dot(n,normalize(vec3(.5,.25,.85))));float c=texture2D(uNoise,p*.13+.3).r*.6+texture2D(uNoise,p*.5).g*.4;return vec3(1.,.95,.86)*(.45+.75*smoothstep(.25,.75,c))*l*smoothstep(1.,.93,r)*1.15;}
void main(){vec3 d=normalize(vD);vec3 c=skyBase(vec3(d.x,max(d.y,0.),d.z));float up=smoothstep(-.01,.12,d.y);vec4 cl=clouds(d);
 if(uNight>.02)c+=(stars(d)*(1.-smoothstep(.0,.6,uCover*.7))*up+moon(d)*smoothstep(-.02,.05,d.y))*uNight;
 float mu=dot(d,uSun);float disc=smoothstep(.99985,.99993,mu);c+=uSunCol()*(disc*uSunDisc*38.+pow(max(mu,0.),1800.)*.7*uSunDisc);
 c=c*(1.-cl.a)+cl.rgb;
 float cov=smoothstep(.75,1.,uCover);c=mix(c,vec3(dot(c,vec3(.33)))*.95,cov*.35);
 if(uBolt.w>0.){float az=atan(d.x,d.z)-uBolt.x;az=mod(az+3.14159,6.28318)-3.14159;float y=d.y;float w=(texture2D(uNoise,vec2(y*1.7+uBolt.y,uBolt.y)).r-.5)*.16+(texture2D(uNoise,vec2(y*9.+uBolt.y,.3)).r-.5)*.035;float l=abs(az-w*(1.-y));float br=abs(az-w*(1.-y)-(.34-y)*.35-(texture2D(uNoise,vec2(y*11.,.7+uBolt.y)).r-.5)*.05);
  float m=smoothstep(.0035,.0,l)+.35*smoothstep(.002,0.,br)*step(y,.34)*step(.12,y);float g=.02/(l*l*60.+.06);c+=vec3(.75,.82,1.)*uBolt.w*(m*24.*step(y,.55)*step(0.,y)+g*smoothstep(.7,.2,y)*.6);c+=cl.a*vec3(.5,.55,.7)*uBolt.w*exp(-az*az*3.)*.5;}
 vec3 rel=vec3(d.x,max(d.y,.0),d.z)*5200.;
 gl_FragColor=vec4(hzApply(c,rel,cameraPosition),1.);
 #include <tonemapping_fragment>
 #include <colorspace_fragment>
}`.replace('uSunCol()','sunC').replace('void main(){vec3 d=normalize(vD);','uniform vec3 uDisc;\nvoid main(){vec3 d=normalize(vD);vec3 sunC=uDisc;')}));
 dome.material.uniforms.uDisc={value:new THREE.Color()};dome.frustumCulled=false;dome.renderOrder=1000;dome.name='sky';dome.userData.noTop=true;dome.raycast=()=>{};ctx.scene.add(dome);
 // --- environment cube
 const cube=new THREE.WebGLCubeRenderTarget(256,{type:THREE.HalfFloatType,generateMipmaps:false});const es=new THREE.Scene(),ec=new THREE.CubeCamera(.1,10,cube);
 const eu={...U,uGround:{value:new THREE.Color()},uHaze:{value:new THREE.Color()},uHazeAmt:{value:0},uRough:{value:0}};
 es.add(new THREE.Mesh(new THREE.BoxGeometry(2,2,2),new THREE.ShaderMaterial({side:THREE.BackSide,depthTest:false,depthWrite:false,uniforms:eu,vertexShader:'varying vec3 vD;void main(){vD=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
  fragmentShader:`varying vec3 vD;${SKY_COMMON}uniform vec3 uGround,uHaze;uniform float uHazeAmt;void main(){vec3 d=normalize(vD);vec3 u=vec3(d.x,abs(d.y),d.z);vec3 c=skyBase(u);vec4 cl=clouds(u);c=c*(1.-cl.a)+cl.rgb;c=mix(c,uHaze,clamp(uHazeAmt+exp(-u.y*9.)*.35,0.,1.));c=min(c,vec3(6.));gl_FragColor=vec4(mix(c,uGround,smoothstep(.04,-.12,d.y)),1.);}`})));
 const pm=new THREE.PMREMGenerator(R);let env=null,envSun=new V(9,9,9),envKey=-1,envT=-1e9,envLum=1;
 // --- state
 const lastSun=new V(9,9,9);let lastTurb=0;const tmp=new V(),out={horizon:new THREE.Color(),side:new THREE.Color(),zenith:new THREE.Color(),sunT:new THREE.Color(),lum:1};const c1=new THREE.Color(),c2=new THREE.Color();
 function analyse(s,turb){const f=tmp.set(s.x,0,s.z);if(f.lengthSq()<1e-6)f.set(1,0,0);f.normalize();const fx=f.x,fz=f.z;
  radiance(tmp.set(-fx*.6-fz*.8,.045,-fz*.6+fx*.8).normalize(),s,turb,c1);radiance(tmp.set(-fz,.045,fx).normalize(),s,turb,c2);out.horizon.copy(c1).lerp(c2,.5);
  radiance(tmp.set(fx,.05,fz).normalize(),s,turb,c1);out.side.setRGB(Math.max(0,c1.r-out.horizon.r),Math.max(0,c1.g-out.horizon.g),Math.max(0,c1.b-out.horizon.b));
  radiance(tmp.set(-fx*.2,1,-fz*.2).normalize(),s,turb,out.zenith);transmittance(s,turb,out.sunT);out.lum=out.horizon.g*.5+out.zenith.g*.5}
 return{dbg:()=>({cr,size}),dome,U,out,setQuality,bake,cloudUniforms:cu,
  prepare(now,force){const s=U.uSun.value,turb=U.uTurb.value;let moved=false;
   if(force||lastSun.distanceToSquared(s)>2e-6||Math.abs(lastTurb-turb)>.02){moved=lastSun.distanceTo(s)>.12;lastSun.copy(s);lastTurb=turb;run(R,lmat,lut);analyse(s,turb)}
   return moved},
  clouds,
  env(now,key,ground,haze,hazeAmt,lumNow,force){const s=U.uSun.value;const moved=envSun.distanceTo(s),dk=Math.abs(envKey-key);
   if(!(force||!env||(now-envT>1.2&&(moved>.12||dk>.2))||(now-envT>5&&(moved>.02||dk>.03)))){ctx.scene.environmentIntensity=S.envGain*THREE.MathUtils.clamp(lumNow/envLum,.3,3);return false}
   envSun.copy(s);envKey=key;envT=now;envLum=Math.max(1e-4,lumNow);eu.uGround.value.copy(ground);eu.uHaze.value.copy(haze);eu.uHazeAmt.value=hazeAmt;
   const pt=R.getRenderTarget(),tm=R.toneMapping;R.toneMapping=THREE.NoToneMapping;ec.update(R,es);env=pm.fromCubemap(cube.texture,env);R.setRenderTarget(pt);R.toneMapping=tm;ctx.scene.environment=env.texture;ctx.scene.environmentIntensity=S.envGain;return true},
  reset(){first=true;envT=-1e9;env?.dispose();env=null;lastSun.set(9,9,9)}}}
