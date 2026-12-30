// One MeshStandardMaterial patched to read the texture array, the sign atlas, night windows and distance facades.
import * as THREE from 'three';
import {WIN0,WIN1,SIGN,GRID,LID} from './textures.js';
export const U={uA:{value:null},uB:{value:null},uSign:{value:null},uNight:{value:0},uLit:{value:.6},uTime:{value:0},uWet:{value:0},uWind:{value:1},uTex:{value:512}};
const VS_H=`attribute vec4 aL;attribute vec4 aF;uniform float uTime,uWind;flat varying vec4 vL;flat varying vec4 vF;varying vec2 vT;varying vec3 vWP;varying vec3 vWN;varying vec3 vTint;\n`;
const VS_B=`#include <begin_vertex>
vL=aL;vF=aF;vT=uv;vTint=color.rgb;vWN=normal;
if(aF.w>200.5){float k=(255.-aF.w)/50.;float ph=dot(position.xz,vec2(.35,.27));transformed+=normal*(sin(uTime*2.3+ph*3.)+.5*sin(uTime*4.1+ph*7.))*.07*uWind*(1.-k);}
vWP=transformed;`;
const FS_H=`precision highp sampler2DArray;
uniform sampler2DArray uA,uB;uniform sampler2D uSign;uniform float uNight,uLit,uTime,uWet;flat varying vec4 vL;flat varying vec4 vF;varying vec2 vT;varying vec3 vWP;varying vec3 vWN;varying vec3 vTint;
float h1(float n){return fract(sin(n*127.1+3.7)*43758.5453);}
float h2(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float vn(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h2(i),h2(i+vec2(1,0)),f.x),mix(h2(i+vec2(0,1)),h2(i+vec2(1,1)),f.x),f.y);}
vec3 lin(vec3 c){return pow(c,vec3(2.2));}
float litOf(float r){return smoothstep(r-.03,r+.03,uLit)*step(.02,uLit);}
// Parallax room behind a window. uv across the pane, sz metres. Returns colour; e receives light.
vec3 room(vec2 p2,vec2 sz,float seed,float shop,out vec3 e){
 vec3 N=normalize(vWN);vec3 T=normalize(vec3(N.z,0.,-N.x));vec3 V=normalize(vWP-cameraPosition);vec3 d=vec3(dot(V,T),V.y,max(.04,-dot(V,N)));
 float a=.35+h1(seed)*.9,D=shop>.5?2.6:3.2+h1(seed+2.);vec3 p=vec3(p2*sz,0.);float fl=shop>.5?-.55:-.85,ce=sz.y+(shop>.5?.25:.5);
 float tx=((d.x>0.?sz.x+a:-a)-p.x)/(abs(d.x)<1e-3?1e-3:d.x),ty=((d.y>0.?ce:fl)-p.y)/(abs(d.y)<1e-3?1e-3:d.y),tz=D/d.z;float t=min(tz,min(abs(tx),abs(ty)));vec3 q=p+d*t;
 float k=h1(seed+5.);vec3 wall=k<.25?vec3(.42,.36,.26):k<.5?vec3(.30,.36,.30):k<.75?vec3(.45,.30,.24):vec3(.34,.36,.42);vec3 c;
 if(t==tz){c=wall*(.92+.08*sin(q.x*22.));if(shop<.5&&abs(q.x-sz.x*.5-(h1(seed+7.)-.5)*1.4)<.32&&abs(q.y-fl-1.75)<.24)c=vec3(.5,.4,.2);if(q.y<fl+.95)c*=.62;if(shop>.5&&fract(q.y*1.9)<.1)c*=.35;else if(shop>.5&&q.y>fl+.3){vec2 g=vec2(q.x*7.,q.y*1.9);float r=h2(floor(g)+seed);if(fract(g.y)<.35+.5*r&&fract(g.x)>.12)c=mix(vec3(.55,.16,.1),mix(vec3(.72,.62,.4),vec3(.14,.3,.24),h1(r*31.)),h1(r*17.));}}
 else if(abs(ty)<abs(tx)){c=d.y>0.?vec3(.62,.58,.5):vec3(.2,.12,.07)*(.7+.3*step(.08,fract(q.x*5.)));}else c=wall*.8;
 float shade=mix(1.,.35,clamp(q.z/D,0.,1.));
 if(shop>.5){float z=.55+.35*h1(seed+9.);vec3 g=p+d*(z/d.z);if(z/d.z<t){vec2 cg=vec2(g.x*2.6,0.);float id=floor(cg.x),r=h2(vec2(id,seed)),hh=fl+.25+.55*r+.25*h1(r*77.);float fx=abs(fract(cg.x)-.5);float w=.28+.16*h1(r*13.);if(r>.6&&r<.8){w*=1.-.6*smoothstep(fl+.2,hh,g.y);}
   if(fx<w&&g.y<hh){c=mix(mix(vec3(.5,.13,.09),vec3(.75,.66,.45),h1(r*5.)),vec3(.1,.22,.3),step(.66,h1(r*9.)));c*=.75+.4*(1.-fx/w);if(abs(g.y-hh+.16)<.05)c=vec3(.85,.8,.66);shade=.95;}}}
 vec3 lamp=vec3(sz.x*.5,ce-.25,D*.5);float ld=1./(1.+1.3*dot(q-lamp,q-lamp));
 float lit=litOf(shop>.5?h1(seed+11.)*.75:seed/255.);
 vec3 warm=mix(vec3(1.,.62,.28),vec3(1.,.78,.5),h1(seed+3.));e=c*warm*(ld*2.6+.32)*lit*uNight*1.5;
 return c*shade*mix(.34,.03,uNight);}
`;
const FS_MAP=`
int Li=int(vL.x+.5);float gRough=.9,gMetal=0.,gAO=1.;vec3 gE=vec3(0.);vec2 gN=vec2(0.);vec3 tint=lin(vTint);bool isGlass=false;
if(Li==${SIGN}){vec4 s=texture2D(uSign,vT);if(s.a<.45)discard;vec3 c=s.rgb;gRough=.62;
 if(vL.y>.5){vec2 buv=vec2(dot(vWP.xz,vec2(vWN.z,-vWN.x)),vWP.y)/1.6;vec4 bt=texture(uA,vec3(buv,vL.y-1.));vec4 bn=texture(uB,vec3(buv,vL.y-1.));float w=vn(vWP.xy*1.7+vWP.zz)*.6+vn(vWP.zy*6.+vWP.xx)*.4;c=mix(c*(bt.r*1.35+.12),tint*bt.rgb,smoothstep(.42,.75,w)*.8);gN=bn.xy*2.-1.;gRough=.9;}
 else c*=.82+.25*vn(vT*900.);
 diffuseColor.rgb=c*tint;gE=s.rgb*vF.x/255.*uNight*2.2;
 if(vF.y>.5){float ch=fract(uTime*1.6+floor(vT.x*4096./14.)*.25);gE*=.75+.25*step(.5,ch);}
}else if(Li==${GRID}){vec2 cell=floor(vT),f=fract(vT);vec2 w=vL.zw/255.;vec2 aa=max(fwidth(vT),vec2(.004));vec2 lo=vec2(.5-w.x*.5,.25),hi=vec2(.5+w.x*.5,.25+w.y);vec2 m=smoothstep(lo-aa,lo+aa,f)*(1.-smoothstep(hi-aa,hi+aa,f));float win=m.x*m.y;
 vec2 wuv=vec2(dot(vWP.xz,vec2(vWN.z,-vWN.x)),vWP.y)/1.6;vec4 t=texture(uA,vec3(wuv,vF.w));vec3 wc=mix(t.rgb,t.rgb*tint,t.a);
 float r=h2(cell+vL.y*.37);vec3 gl=mix(vec3(.035,.04,.045),vec3(.42,.38,.3),step(.55,h1(r*7.))*step(.25+w.y*(.35+.5*h1(r*3.)),f.y));
 float bar=smoothstep(.06,.03,abs((f.y-.25)/w.y-.5));gl=mix(gl,vec3(.4),bar*.7);
 diffuseColor.rgb=mix(wc,gl,win);gRough=mix(.9,.18,win);gE=win*mix(vec3(1.,.6,.27),vec3(1.,.76,.46),h1(r*5.))*litOf(r)*uNight*(.55+.5*h1(r*11.));
}else if(Li>=${WIN0}&&Li<=${WIN1}){vec4 t=texture(uA,vec3(vT,vL.x));vec4 b=texture(uB,vec3(vT,vL.x));gN=b.xy*2.-1.;gRough=b.z;vec2 sz=vL.zw/10.;float seed=vL.y;
 vec3 fr=mix(t.rgb,t.rgb*tint,t.a);
 if(b.a>.02){float shop=(Li==${LID.shop}||Li==${LID.door2})?1.:0.;vec3 e;vec3 c=room(vT,sz,seed,shop,e);
  if(shop<.5&&Li!=${LID.factory}){float bl=h1(seed+21.);float bh=bl<.35?0.:(bl-.3)*.85;float cu=h1(seed+27.);float edge=.13+.12*h1(seed+30.)+.02*sin(vT.y*9.);float side=step(.35,cu)*max(step(vT.x,edge),step(1.-edge,vT.x));
   vec3 cc=mix(vec3(.72,.66,.52),vec3(.45,.5,.42),step(.7,h1(seed+33.)));float fold=.78+.22*sin(vT.x*150.);
   if(vT.y>1.-bh){c=cc*vec3(1.,.95,.82)*.5*mix(1.,.08,uNight);e=cc*vec3(1.,.66,.33)*litOf(seed/255.)*uNight*.62;}
   else if(side>.5){c=cc*fold*.55*mix(1.,.08,uNight);e=cc*fold*vec3(1.,.7,.4)*litOf(seed/255.)*uNight*.42;}}
  if(Li==${LID.factory}){c=mix(c,vec3(.32,.34,.3),.55)*mix(1.,.1,uNight);e*=.6;}
  float dust=vn(vT*sz*3.+seed)*.5+vn(vT*sz*11.+seed)*.5;c+=vec3(.05,.046,.038)*dust*(1.-uNight);
  if(vF.z>.5){vec2 q=vT-vec2(.5+.2*(h1(seed+41.)-.5),.45+.2*(h1(seed+43.)-.5));q*=sz/min(sz.x,sz.y);float an=atan(q.y,q.x),r=length(q);float jag=.24+.17*abs(sin(an*3.5+seed))+.12*abs(sin(an*8.+seed*3.));if(r<jag){c*=.45;gRough=.95;}else{float ray=abs(fract(an*2.6+seed*.13)-.5);c+=vec3(.35)*(smoothstep(.03,.0,ray*r)+smoothstep(.02,.0,abs(r-jag)));gRough=.12;}}
  diffuseColor.rgb=mix(fr,c,b.a);gE=e*b.a;isGlass=b.a>.5;if(!isGlass)gRough=.5;}
 else diffuseColor.rgb=fr;
}else{vec4 t=texture(uA,vec3(vT,vL.x));vec4 b=texture(uB,vec3(vT,vL.x));gN=b.xy*2.-1.;gRough=b.z;gMetal=b.a;diffuseColor.rgb=mix(t.rgb,t.rgb*tint,t.a);
 vec2 wp=vec2(vWP.x+vWP.z*.7,vWP.y);float m1=vn(vWP.xz*.23+vWP.yy*.31),m2=vn(vec2(wp.x*2.3,wp.y*.35));
 diffuseColor.rgb*=.84+.24*m1;if(abs(vWN.y)<.5)diffuseColor.rgb*=.86+.2*m2; // rain streaking and patchy fading
 if(vF.x>.5){gE=lin(vTint)*vF.x/255.*uNight*5.;if(vF.y>.5&&vF.y<1.5)gE*=.8+.2*step(.12,h1(floor(uTime*14.)));}
}
if(vF.z>1.5)gAO=mix(.45,1.,smoothstep(0.,1.,vF.z/255.)); // painted occlusion
if(uWet>.01&&!isGlass){float up=clamp(vWN.y,0.,1.);float w=uWet*(.35+.65*up);diffuseColor.rgb*=1.-.42*w;gRough=mix(gRough,up>.5?.12+.3*vn(vWP.xz*1.3):.45,w*.85);}
diffuseColor.rgb*=gAO;
`;
export function patch(m,transparent=false){m.onBeforeCompile=s=>{Object.assign(s.uniforms,U);
  s.vertexShader=VS_H.replace(/^/,'')+s.vertexShader.replace('#include <begin_vertex>',VS_B).replace('#include <color_vertex>','');
  s.fragmentShader=FS_H+s.fragmentShader.replace('#include <map_fragment>',FS_MAP).replace('#include <color_fragment>','')
   .replace('#include <roughnessmap_fragment>','float roughnessFactor=gRough;').replace('#include <metalnessmap_fragment>','float metalnessFactor=gMetal;')
   .replace('#include <normal_fragment_maps>',`#include <normal_fragment_maps>
{vec3 q0=dFdx(vViewPosition),q1=dFdy(vViewPosition);vec2 s0=dFdx(vT),s1=dFdy(vT);vec3 nn=normalize(vNormal);vec3 q1p=cross(q1,nn),q0p=cross(nn,q0);vec3 TT=q1p*s0.x+q0p*s1.x,BB=q1p*s0.y+q0p*s1.y;float det=max(dot(TT,TT),dot(BB,BB));float sc=det==0.?0.:inversesqrt(det);
float fade=1.-smoothstep(40.,160.,length(vViewPosition));normal=normalize(-(TT*gN.x+BB*gN.y)*sc*1.15*fade+nn);}`)
   .replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=gE;');
  m.userData.shader=s};
 m.customProgramCacheKey=()=>'towns-v1'+(transparent?'t':'');return m}
export function makeMaterials(){
 const main=patch(new THREE.MeshStandardMaterial({color:0xffffff,vertexColors:true}));main.name='towns_facade';
 // Real see-through glass for walk-in buildings: uses the same attributes; aF.z=1 marks broken panes.
 const glass=new THREE.MeshStandardMaterial({color:0x9fb0ae,transparent:true,opacity:.2,roughness:.05,metalness:0,side:THREE.DoubleSide,depthWrite:false});glass.name='towns_glass';
 glass.onBeforeCompile=s=>{Object.assign(s.uniforms,U);s.vertexShader='attribute vec4 aL;attribute vec4 aF;flat varying vec4 vL;flat varying vec4 vF;varying vec2 vT;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nvL=aL;vF=aF;vT=uv;');
  s.fragmentShader='flat varying vec4 vL;flat varying vec4 vF;varying vec2 vT;\n'+s.fragmentShader.replace('#include <map_fragment>',`if(vF.z>.5){vec2 sz=vL.zw/10.;vec2 q=(vT-.5)*sz/min(sz.x,sz.y);float an=atan(q.y,q.x),r=length(q),jag=.42+.12*abs(sin(an*3.5+vL.y))+.1*abs(sin(an*8.+vL.y*3.));if(r<jag)discard;diffuseColor.a=.42;diffuseColor.rgb=vec3(.75);}`)};
 // Additive pools of light on the ground under lamps and shop windows.
 const glow=new THREE.ShaderMaterial({transparent:true,depthWrite:false,blending:THREE.AdditiveBlending,polygonOffset:true,polygonOffsetFactor:-2,polygonOffsetUnits:-2,uniforms:{uNight:U.uNight,uLit:U.uLit},
  vertexShader:'attribute vec4 aL;attribute vec4 aF;attribute vec4 color;varying vec2 vT;varying vec3 vC;varying float vD;flat varying vec4 vX;void main(){vT=uv*2.-1.;vC=color.rgb*color.rgb;vX=aF;vec4 m=viewMatrix*vec4(position,1.);vD=-m.z;gl_Position=projectionMatrix*m;}',
  fragmentShader:'uniform float uNight,uLit;varying vec2 vT;varying vec3 vC;varying float vD;flat varying vec4 vX;void main(){if(vX.z>.5)discard;float r=vX.y>.5?length(vec2(max(0.,abs(vT.x)-.6)*2.5,(vT.y+1.)*.5)):length(vT);float a=pow(max(0.,1.-r),1.7);gl_FragColor=vec4(vC*a*uNight*.42*(vX.x/255.)*exp(-vD*.004),1.);\n#include <colorspace_fragment>\n}'});glow.name='towns_glow';
 const wire=new THREE.LineBasicMaterial({color:0x17140f,transparent:true,opacity:.75});wire.name='towns_wire';
 return{main,glass,glow,wire}}
