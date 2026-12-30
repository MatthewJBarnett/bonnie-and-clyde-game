// Material library: GPU-baked tiling textures plus a projection shader that needs no UVs and hides repetition.
import * as THREE from 'three';
import {NOISE} from './glsl.js';
import {SURF,SURF_PARS} from './surfaces.js';
import {run} from './fsq.js';
import {atmo} from './chunks.js';
const GROUND=new Set(['grass','dirt','mud','asphalt','gravel','sand','rock','water']),NATURAL=new Set([...GROUND,'concrete','plaster','bark','hay','leather','metal','metal_rust','roof_tar']),UVM=new Set(['foliage','glass_lit','paper']);
// per material: macro variation, puddles, normal strength, extra standard-material settings
const CFG={grass:{macro:.75,puddle:.0},dirt:{macro:.5},mud:{macro:.4},asphalt:{macro:.4},gravel:{macro:.35,puddle:.6},sand:{macro:.3,puddle:.3},rock:{macro:.4,puddle:.3},concrete:{macro:.32},brick_red:{macro:.36},brick_tan:{macro:.32},
 wood_plank:{macro:.36},wood_white:{macro:.2},wood_dark:{macro:.12},plaster:{macro:.28},metal:{macro:.2},metal_rust:{macro:.4},metal_corrugated:{macro:.3},roof_shingle:{macro:.4},roof_tar:{macro:.35},bark:{macro:.3},hay:{macro:.3,puddle:0},
 cloth:{macro:.05,puddle:0},leather:{macro:.1,puddle:0},paint_black:{macro:.0,puddle:0},chrome:{puddle:0},rubber:{puddle:0},marble:{macro:.08},tile:{macro:.1},gold:{puddle:0},foliage:{macro:.35,puddle:0},paper:{puddle:0},
 glass:{puddle:0},glass_lit:{puddle:0},water:{puddle:0}};
const SHARE=/*glsl*/`
uniform vec4 uLib,uLib2,uLib3; // 1/tile, space, natural, macro | tint, puddle, normal, albedo lum | wind, -, -, -
varying vec3 vLibP;varying vec3 vLibN;
`;
const VERT_PARS=SHARE+/*glsl*/`
uniform sampler2D uNoiseV;
`;
const VERT_MAIN=/*glsl*/`
#include <begin_vertex>
{mat4 lm=modelMatrix;
#ifdef USE_INSTANCING
 lm=lm*instanceMatrix;
#endif
#ifdef USE_BATCHING
 lm=lm*batchingMatrix;
#endif
 vec3 ls=vec3(length(lm[0].xyz),length(lm[1].xyz),length(lm[2].xyz));vec3 on=vec3(0,1,0);
#ifdef HAS_NORMAL
 on=normal;
#endif
 if(uLib.y>.5&&uLib.y<1.5){vLibP=(lm*vec4(transformed,1.)).xyz;vLibN=normalize((lm*vec4(on/(ls*ls),0.)).xyz);}
 else if(uLib.y>1.5){vLibP=vec3(uv,0.);vLibN=vec3(0,0,1);}
 else{vLibP=position*ls;vLibN=normalize(on/ls);}
#ifdef LIB_WIND
 vec3 wp=(lm*vec4(transformed,1.)).xyz;float t=uAtmoV[3].w;vec2 wd=uAtmoV[5].xy;float ws=length(wd);vec2 dn=wd/max(ws,.01);float ph=dot(wp.xz,vec2(.13,.17));
 float sway=(sin(t*1.3+ph)+.5*sin(t*2.9+ph*2.3))*.035*(.4+ws*.12)*clamp(wp.y-lm[3].y,0.,6.)*.35;float flut=sin(t*(6.+ws*.4)+wp.x*3.1+wp.z*2.7+wp.y*4.)*.012*(1.+ws*.12)*uv.y;
 vec3 off=vec3(dn.x*(sway+ws*.004),0.,dn.y*(sway+ws*.004))+vec3(flut,flut*.6,-flut);transformed+=(transpose(mat3(lm))*off)/max(ls*ls,vec3(1e-4))*uLib3.x;
#endif
}`;
const FRAG_PARS=SHARE+/*glsl*/`
uniform sampler2D uNR;
vec2 libUv,libDx,libDy;vec4 libNR;
vec3 libTex(sampler2D m,vec2 u,vec2 dx,vec2 dy,out float ao){vec4 t=textureGrad(m,u,dx,dy);ao=t.a;return t.rgb;}
mat3 libTBN(vec3 eye,vec3 N,vec2 dx,vec2 dy){vec3 q0=dFdx(eye),q1=dFdy(eye);vec3 a=cross(q1,N),b=cross(N,q0);vec3 T=a*dx.x+b*dy.x,B=a*dx.y+b*dy.y;float d=max(dot(T,T),dot(B,B));float s=d==0.?0.:inversesqrt(d);return mat3(T*s,B*s,N);}
`;
const MAP=/*glsl*/`
float libAO=1.;vec3 libW=vec3(0);
#ifdef USE_FOG
 libW=vHazeRel+cameraPosition;
#endif
{
 vec3 P=vLibP,N=normalize(vLibN),px=dFdx(P),py=dFdy(P);vec3 T=vec3(1,0,0),B=vec3(0,0,-1);
 if(uLib.y>1.5){libUv=P.xy;libDx=px.xy;libDy=py.xy;}
 else{
  float cv=length(fwidth(N))/(length(px)+length(py)+1e-6);
  if(uLib.y<.5&&cv<.04){if(abs(N.y)<.985){T=normalize(vec3(N.z,0.,-N.x));B=cross(N,T);}else B.z=-sign(N.y);}
  else{vec3 an=abs(N);float j=(fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5)*.16;an+=vec3(j,-j,j*.5);
   if(uLib.y>.5)an.y*=1.35;
   if(an.x>an.y&&an.x>an.z){T=vec3(0,0,-sign(N.x));B=vec3(0,1,0);}else if(an.z>an.y){T=vec3(sign(N.z),0,0);B=vec3(0,1,0);}else B.z=-sign(N.y);}
  if(uLib3.w>.5){vec3 q=T;T=B;B=-q;}
  libUv=vec2(dot(P,T),dot(P,B))*uLib.x;libDx=vec2(dot(px,T),dot(px,B))*uLib.x;libDy=vec2(dot(py,T),dot(py,B))*uLib.x;}
 float ao;vec3 c=libTex(map,libUv,libDx,libDy,ao);
#ifdef LIB_ALPHA
 diffuseColor.a*=ao;ao=1.;
#endif
 libNR=textureGrad(uNR,libUv,libDx,libDy);
#ifndef LIB_ALPHA
 if(uLib.z>.5){ // second, rotated and enlarged layer, blended by noise and distance
  mat2 R=mat2(.8,.6,-.6,.8)*.57;vec2 u2=R*libUv+.417,d2=R*libDx,e2=R*libDy;float w=smoothstep(.36,.64,texture2D(uNoise,libUv*.113).r+(ao-.8)*.3);
#ifdef USE_FOG
  w=mix(w,.72,smoothstep(12.,70.,vFogDepth));
#endif
  float a2;vec3 c2=libTex(map,u2,d2,e2,a2);vec4 n2=textureGrad(uNR,u2,d2,e2);vec2 r2=transpose(mat2(.8,.6,-.6,.8))*(n2.xy-.5)+.5;
  c=mix(c,c2,w);ao=mix(ao,a2,w);libNR=mix(libNR,vec4(r2,n2.zw),w);}
#endif
 float lum=dot(c,vec3(.2126,.7152,.0722));
 if(uLib2.x>.5){float k=clamp(lum/uLib2.w,0.,2.2);c=mix(vec3(k),c/uLib2.w,.18);c=pow(max(c,0.),vec3(.85));}
 if(uLib.w>0.){vec2 q=uLib.y<.5?vec2(libW.x+libW.z,libW.y):libW.xz;float m=texture2D(uNoise,libW.xz*.0071).r*.55+texture2D(uNoise,q*.037).r*.45;c*=1.+(m-.5)*uLib.w*1.7;
#ifdef LIB_GRASS
  float dry=texture2D(uNoise,libW.xz*.0031+.3).r*.6+texture2D(uNoise,libW.xz*.021).r*.4;c=mix(c,vec3(lum)*vec3(1.42,1.12,.55),smoothstep(.42,.68,dry)*.62);
#endif
  if(uLib.y<.5&&abs(N.y)<.4){float sk=texture2D(uNoise,vec2(q.x*.21,q.y*.018)).r;c*=1.-smoothstep(.5,.8,sk)*uLib.w*.45;}}
 diffuseColor.rgb*=c;libAO=ao;hzPuddle=uLib2.y;
}`;
const WATER=/*glsl*/`
float libAO=1.;vec3 libW=vec3(0);
#ifdef USE_FOG
 libW=vHazeRel+cameraPosition;
#endif
hzPuddle=0.;
{float sl=texture2D(uNoise,libW.xz*.013).r;diffuseColor.rgb*=mix(.75,1.3,sl);}
`;
const WATER_N=/*glsl*/`
{float tm=uAtmo[3].w;vec2 wd=uAtmo[5].xy;vec2 q=libW.xz;float e=.12;vec2 g=vec2(0);float dist=length(vHazeRel);
 for(int i=0;i<3;i++){float s=i==0?.021:(i==1?.083:.29);vec2 o=(i==1?wd.yx*vec2(-1,1):wd)*tm*.02*s*(4.+float(i)*3.)+vec2(tm*.011*(1.+float(i)),float(i)*.37);float am=i==0?.9:(i==1?.42:.16);float dd=.004;float h0=texture2D(uNoise,q*s+o).r;g+=am*vec2(texture2D(uNoise,q*s+o+vec2(dd,0)).r-h0,texture2D(uNoise,q*s+o+vec2(0,dd)).r-h0)*(1.-smoothstep(60.,500.,dist)*(.35+.3*float(i)));}
 vec3 wn=normalize(vec3(-g.x*3.2*(1.+length(wd)*.05),1.,-g.y*3.2*(1.+length(wd)*.05)));
 if(uAtmo[4].y>.02){vec2 r=vec2(0);for(int i=0;i<2;i++){vec2 k=q*(i==0?2.1:3.3)+float(i)*5.1;vec2 c=floor(k),f=k-c-.5;vec2 h=fract(sin(vec2(dot(c,vec2(127.1,311.7)),dot(c,vec2(269.5,183.3))))*43758.5);float t=fract(tm*1.4+h.x);vec2 v=f-(h-.5)*.5;float l=length(v);r+=v/max(l,.01)*sin((l-t*.45)*40.)*smoothstep(.08,0.,abs(l-t*.45))*(1.-t);}wn=normalize(wn+vec3(r.x,0.,r.y)*.3*uAtmo[4].y*(1.-smoothstep(30.,120.,dist)));}
 normal=normalize((viewMatrix*vec4(wn,0.)).xyz);nonPerturbedNormal=normalize((viewMatrix*vec4(0,1,0,0)).xyz);hzMirror=.85;roughnessFactor=mix(roughness,.22,smoothstep(80.,900.,dist));}
`;
export const NAMES=Object.keys(SURF);
export function createMaterials(ctx,renderer){
 let size=512;const tex=new Map(),cache=new Map();const uNoiseHolder={};
 const bakeVS='out vec2 vP;void main(){vP=uv;gl_Position=vec4(position.xy,0.,1.);}';
 function draw(name,t){const[,body]=SURF[name];
  const m=new THREE.ShaderMaterial({glslVersion:THREE.GLSL3,depthTest:false,depthWrite:false,blending:THREE.NoBlending,toneMapped:false,uniforms:{uT:{value:SURF[name][0]},uN:{value:t.size}},vertexShader:bakeVS,fragmentShader:'precision highp float;precision highp int;layout(location=0) out vec4 o0;layout(location=1) out vec4 o1;in vec2 vP;uniform float uT,uN;'+NOISE+SURF_PARS+`
Srf surf(vec2 p){Srf o;o.a=vec3(.5);o.h=0.;o.r=.8;o.m=0.;o.ao=1.;${body} return o;}
void main(){vec2 p=fract(vP);float e=1./uN;Srf s=surf(p);float hx=surf(p+vec2(e,0)).h-s.h,hy=surf(p+vec2(0,e)).h-s.h;vec2 g=-vec2(hx,hy)/(e*uT);g*=1.15;vec3 n=normalize(vec3(clamp(g,-3.,3.),1.));
 vec3 a=pow(clamp(s.a,0.,1.),vec3(2.2));o0=vec4(a,clamp(s.ao,0.,1.));o1=vec4(n.xy*.5+.5,clamp(s.r,.02,1.),s.m);}`});
  run(renderer,m,t.rt);m.dispose()}
 function textures(name){if(!SURF[name]){ctx.reportError('render.materials',new Error('unknown material '+name));name='concrete'}let t=tex.get(name);if(t)return t;
  const s=name==='glass_lit'||name==='water'?256:size;const r=new THREE.WebGLRenderTarget(s,s,{count:2,depthBuffer:false,type:THREE.UnsignedByteType,wrapS:THREE.RepeatWrapping,wrapT:THREE.RepeatWrapping,minFilter:THREE.LinearMipmapLinearFilter,magFilter:THREE.LinearFilter,generateMipmaps:true,anisotropy:Math.min(8,renderer.capabilities.getMaxAnisotropy())});
  r.textures[0].colorSpace=THREE.SRGBColorSpace;r.textures[0].name='lib:'+name;t={rt:r,size:s,map:r.textures[0],nr:r.textures[1],tile:SURF[name][0],lum:.2};draw(name,t);
  // average albedo, read once, normalises tinting
  const px=new Uint8Array(4*16*16);const tiny=new THREE.WebGLRenderTarget(16,16,{depthBuffer:false});run(renderer,avg(t.map),tiny);renderer.readRenderTargetPixels(tiny,0,0,16,16,px);tiny.dispose();let l=0;for(let i=0;i<px.length;i+=4)l+=(px[i]*.2126+px[i+1]*.7152+px[i+2]*.0722)/255;t.lum=Math.max(.01,(l/256)**2);tex.set(name,t);return t}
 let avgM;const avg=m=>{avgM||=new THREE.ShaderMaterial({uniforms:{t:{value:null}},vertexShader:'varying vec2 vUv;void main(){vUv=uv;gl_Position=vec4(position.xy,0.,1.);}',fragmentShader:'uniform sampler2D t;varying vec2 vUv;void main(){gl_FragColor=vec4(sqrt(textureLod(t,vUv,5.).rgb),1.);}',depthTest:false,depthWrite:false,blending:THREE.NoBlending,toneMapped:false});avgM.uniforms.t.value=m;return avgM};
 const lit=[];
 function make(name,o={}){const c=CFG[name]||{},t=textures(name);const phys={};
  const m=new THREE.MeshStandardMaterial({name:'lib:'+name,color:0xffffff,roughness:1,metalness:1,envMapIntensity:1,...phys});
  m.map=t.map;let space=o.uv?2:o.space?(o.space==='world'?1:0):UVM.has(name)?2:GROUND.has(name)?1:0;const tint=o.color!==undefined||o.vertexColors;
  if(name==='water'){m.color.set(0x2b2a1c);m.roughness=.07;m.metalness=0;m.map=null}
  if(name==='glass'){m.transparent=true;m.opacity=.42;m.depthWrite=false;m.envMapIntensity=1.5}
  if(name==='glass_lit'){m.emissive.set(0xffffff);m.emissiveMap=t.map;m.color.set(0x222222);lit.push(m)}
  if(name==='foliage'){m.alphaTest=.5;m.side=THREE.DoubleSide}
  if(name==='paint_black'){m.envMapIntensity=1.25}
  m.vertexColors=!!o.vertexColors;if(o.color!==undefined)m.color.set(o.color);if(o.side!==undefined)m.side=o.side;if(o.transparent!==undefined)m.transparent=o.transparent;if(o.opacity!==undefined){m.opacity=o.opacity;m.transparent=o.transparent??true}
  if(o.flat)m.flatShading=true;if(o.depthWrite!==undefined)m.depthWrite=o.depthWrite;if(o.emissive!==undefined)m.emissive.set(o.emissive);if(o.emissiveIntensity!==undefined)m.emissiveIntensity=o.emissiveIntensity;if(o.polygonOffset){m.polygonOffset=true;m.polygonOffsetFactor=m.polygonOffsetUnits=o.polygonOffset===true?-2:o.polygonOffset}
  if(o.roughness!==undefined)m.roughness=o.roughness;if(o.metalness!==undefined)m.metalness=o.metalness;
  const u={uNR:{value:t.nr},uLib:{value:new THREE.Vector4(name==='water'?1:(o.scale||1)/(space===2?1:t.tile),space,NATURAL.has(name)&&space!==2?1:0,o.macro??c.macro??0)},uLib2:{value:new THREE.Vector4(tint&&name!=='water'&&name!=='glass'?1:0,c.puddle??1,o.normal??1,t.lum)},uLib3:{value:new THREE.Vector4(o.wind??(name==='foliage'?1:0),0,0,o.rot?1:0)}};
  // roughness given by the caller is an absolute average, not a multiplier
  if(o.roughness!==undefined&&name!=='water')u.uLib3.value.y=1;if(o.metalness!==undefined)u.uLib3.value.z=1;
  const water=name==='water',alpha=name==='foliage',grass=name==='grass',wind=(o.wind??(alpha?1:0))>0;m.defines={STANDARD:''};if(o.noWet)m.defines.NO_WEATHER='1';if(alpha)m.defines.LIB_ALPHA='1';if(grass&&!tint)m.defines.LIB_GRASS='1';if(wind)m.defines.LIB_WIND='1';
  m.userData={lib:name};m.onBeforeCompile=s=>{Object.assign(s.uniforms,u);if(wind)s.uniforms.uAtmoV={value:atmo};
   s.vertexShader=s.vertexShader.replace('#include <common>','#include <common>\n'+SHARE+(wind?'uniform vec4 uAtmoV[12];\n':'')).replace('#include <begin_vertex>',VERT_MAIN);let f=s.fragmentShader;
   f=f.replace('#include <lights_physical_pars_fragment>','#include <lights_physical_pars_fragment>\n'+FRAG_PARS);
   if(water){f=f.replace('#include <map_fragment>',WATER).replace('#include <normal_fragment_maps>','#include <normal_fragment_maps>\n#ifdef USE_FOG\n'+WATER_N+'#endif\n')}
   else{f=f.replace('#include <map_fragment>',MAP)
    .replace('#include <roughnessmap_fragment>','float roughnessFactor=uLib3.y>.5?clamp(roughness+(libNR.z-.6)*.35,.03,1.):libNR.z*roughness;')
    .replace('#include <metalnessmap_fragment>','float metalnessFactor=uLib3.z>.5?metalness:libNR.w*metalness;')
    .replace('#include <normal_fragment_maps>',`{vec2 xy=(libNR.xy*2.-1.)*uLib2.z*normalScale_();vec3 mn=vec3(xy,sqrt(max(0.,1.-dot(xy,xy))));normal=normalize(libTBN(-vViewPosition,normal,libDx,libDy)*mn);}`.replace('*normalScale_()',''))
    .replace('#include <aomap_fragment>','reflectedLight.indirectDiffuse*=libAO;reflectedLight.directDiffuse*=mix(1.,libAO,.45);reflectedLight.indirectSpecular*=libAO;'
      +(alpha?`\n#if NUM_SUN_LIGHTS > 0\n {float bk=pow(max(0.,dot(-geometryViewDir,sunLights[0].direction)),3.);reflectedLight.directDiffuse+=diffuseColor.rgb*vec3(1.1,1.15,.5)*sunLights[0].color*(bk*.22+.035)*hzOpen;}\n#endif\n`:''))
    if(name==='glass_lit')f=f.replace('#include <emissivemap_fragment>','#include <emissivemap_fragment>\n{vec2 c=floor(libW.xz*.41+libW.y*.13);totalEmissiveRadiance*=.55+.8*fract(sin(dot(c,vec2(127.1,311.7)))*43758.5);}\n');
    if(name==='glass')f=f.replace('#include <opaque_fragment>','{float fr=pow(1.-saturate(dot(normal,geometryViewDir)),4.);diffuseColor.a=mix(diffuseColor.a,.96,fr);}\n#include <opaque_fragment>')}
   s.fragmentShader=f};
  const key='lib'+(water?'W':alpha?'A':name==='glass'?'G':name==='glass_lit'?'L':'')+(wind?'w':'');m.customProgramCacheKey=()=>key;
  m.clone=()=>make(name,o);return m}
 const mk=(k,n,o)=>{let m=cache.get(k);if(!m){m=make(n,o);cache.set(k,m)}return m};
 const api={names:NAMES,textures(n){const t=textures(n);return{map:t.map,nr:t.nr,tile:t.tile,lum:t.lum}},
  get:n=>mk(n,n,{}),
  tinted:(n,h)=>{const c=new THREE.Color(h).getHex();return mk(n+'#'+c.toString(16),n,{color:c})},
  variant:(n,o={})=>mk(n+JSON.stringify(Object.keys(o).sort().map(k=>[k,o[k]?.isColor?o[k].getHex():o[k]])),n,o)};
 return{api,setNight(n){for(const m of lit)m.emissiveIntensity=.12+1.5*n},
  setSize(s){if(s===size)return;size=s;for(const[n,t]of tex)if(n!=='glass_lit'&&n!=='water'){t.size=s;t.rt.setSize(s,s);draw(n,t)}},
  rebake(){for(const[n,t]of tex)draw(n,t)},count:()=>tex.size}}
