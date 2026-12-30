// Shaders for ground, roads and water. All are MeshStandardMaterial with injected chunks so sky, haze, shadows, rain and snow from the render system apply.
import * as THREE from 'three';
import {noise2,fbm} from '../../core/rng.js';
import {N,CELL,HALF} from './params.js';
export const LAYERS=['grass','dirt','sand','rock','mud','gravel','asphalt','concrete','brick_red','wood_plank'];
const FALL={grass:[.2,1.6],dirt:[.2,2.6],sand:[.35,2.4],rock:[.25,5],mud:[.12,2.4],gravel:[.25,1.8],asphalt:[.1,2.4],concrete:[.35,3],brick_red:[.15,1.6],wood_plank:[.2,2]};

function layerArrays(ctx){const R=ctx.renderer,S=512,D=LAYERS.length,opt={depthBuffer:false,generateMipmaps:true,minFilter:THREE.LinearMipmapLinearFilter,magFilter:THREE.LinearFilter,wrapS:THREE.RepeatWrapping,wrapT:THREE.RepeatWrapping,anisotropy:Math.min(8,R.capabilities.getMaxAnisotropy())};
 const lib=ctx.sys.render?.materials?.textures;const tile=new Float32Array(D),lum=new Float32Array(D);
 if(lib)try{const A=new THREE.WebGLArrayRenderTarget(S,S,D,opt),B=new THREE.WebGLArrayRenderTarget(S,S,D,opt);for(const t of[A.texture,B.texture])Object.assign(t,opt);
  const m=new THREE.ShaderMaterial({uniforms:{t:{value:null},e:{value:0}},vertexShader:'varying vec2 v;void main(){v=uv;gl_Position=vec4(position.xy,0.,1.);}',fragmentShader:'uniform sampler2D t;uniform float e;varying vec2 v;void main(){vec4 c=texture2D(t,v);gl_FragColor=e>.5?vec4(sqrt(max(c.rgb,0.)),c.a):c;}',depthTest:false,depthWrite:false,blending:THREE.NoBlending,toneMapped:false});
  const q=new THREE.Mesh(new THREE.PlaneGeometry(2,2),m);q.frustumCulled=false;const sc=new THREE.Scene();sc.add(q);const cam=new THREE.OrthographicCamera(-1,1,1,-1,0,1),old=R.getRenderTarget(),ac=R.autoClear;R.autoClear=true;
  LAYERS.forEach((n,i)=>{const t=lib(n);tile[i]=t.tile||2;lum[i]=t.lum||.2;m.uniforms.t.value=t.map;m.uniforms.e.value=1;R.setRenderTarget(A,i);R.render(sc,cam);m.uniforms.t.value=t.nr;m.uniforms.e.value=0;R.setRenderTarget(B,i);R.render(sc,cam)});
  R.setRenderTarget(old);R.autoClear=ac;m.dispose();q.geometry.dispose();return{a:A.texture,b:B.texture,tile,lum}}catch(e){ctx.reportError('world.layers',e)}
 // stand-alone fallback: simple tiling noise
 const s=128,A=new Uint8Array(s*s*D*4),B=new Uint8Array(s*s*D*4);LAYERS.forEach((n,l)=>{const[L,T]=FALL[n];tile[l]=T;lum[l]=L;const h=(i,j)=>{i=(i+s)%s;j=(j+s)%s;let v=0,a=.5,p=8;for(let o=0;o<4;o++){const f=(x,y)=>noise2(((x%p)+p)%p*7.13+o*31,((y%p)+p)%p*5.71+l*17,l);const x=i/s*p,y=j/s*p,X=x|0,Y=y|0,u=x-X,w=y-Y;v+=a*((f(X,Y)*(1-u)+f(X+1,Y)*u)*(1-w)+(f(X,Y+1)*(1-u)+f(X+1,Y+1)*u)*w);a*=.5;p*=2}return v};
  for(let j=0;j<s;j++)for(let i=0;i<s;i++){const v=h(i,j),k=(l*s*s+j*s+i)*4,c=Math.sqrt(Math.max(0,L*(.55+v)))*255;A[k]=A[k+1]=A[k+2]=c;A[k+3]=255;B[k]=127-(h(i+1,j)-v)*500;B[k+1]=127-(h(i,j+1)-v)*500;B[k+2]=225;B[k+3]=0}});
 const mk=d=>{const t=new THREE.DataArrayTexture(d,s,s,D);Object.assign(t,opt);t.format=THREE.RGBAFormat;t.needsUpdate=true;return t};return{a:mk(A),b:mk(B),tile,lum}}

const SHARED=/*glsl*/`
precision highp sampler2DArray;
uniform sampler2DArray tLayA,tLayB;uniform float uTile[${LAYERS.length}];uniform float uLum[${LAYERS.length}];
varying vec3 vW;
struct Lay{vec3 c;vec2 n;float r;float h;};
// uv follows (x,-z) so tangent-space normals map straight onto world axes
Lay lay(int i,vec2 p,vec2 dx,vec2 dy,float far){float k=1./uTile[i];vec2 u=vec2(p.x,-p.y)*k,a=vec2(dx.x,-dx.y)*k,b=vec2(dy.x,-dy.y)*k;float l=float(i);vec4 c=textureGrad(tLayA,vec3(u,l),a,b),n=textureGrad(tLayB,vec3(u,l),a,b);
 mat2 R=mat2(.8,.6,-.6,.8);vec2 v=R*u*.31+.37;vec4 c2=textureGrad(tLayA,vec3(v,l),R*a*.31,R*b*.31);c.rgb=mix(c.rgb,c2.rgb,.35+.35*far);c.a=mix(c.a,c2.a,.4);
#ifdef HQ
 vec4 n2=textureGrad(tLayB,vec3(v,l),R*a*.31,R*b*.31);n.xyz=mix(n.xyz,vec3(transpose(R)*(n2.xy-.5)+.5,n2.z),.4);
#endif
 Lay o;o.c=c.rgb*c.rgb/uLum[i];
#ifdef ROAD
 o.c=mix(vec3(dot(o.c,vec3(.3,.59,.11))),o.c,.12);
#endif
 o.n=(n.xy*2.-1.);o.n.y=-o.n.y;o.r=n.z;o.h=dot(c.rgb,vec3(.33))/sqrt(uLum[i])*.6+(c.a-.8)*.5;return o;}
`;
const VW='#include <worldpos_vertex>\n vW=(modelMatrix*vec4(transformed,1.)).xyz;\n';

export function createMaterials(ctx,cover){
 const L=layerArrays(ctx),hq=ctx.quality!=='low',wx=!!ctx.sys.render?.materials;const aniso=Math.min(8,ctx.renderer.capabilities.getMaxAnisotropy());
 const tex=(d,mip=true)=>{const t=new THREE.DataTexture(d,cover.n,cover.n,THREE.RGBAFormat);t.magFilter=THREE.LinearFilter;t.minFilter=mip?THREE.LinearMipmapLinearFilter:THREE.LinearFilter;t.generateMipmaps=mip;t.anisotropy=Math.min(4,aniso);t.needsUpdate=true;return t};
 const U={tLayA:{value:L.a},tLayB:{value:L.b},uTile:{value:L.tile},uLum:{value:L.lum},tSplat:{value:tex(cover.splat)},tTint:{value:tex(cover.tint)},tNorm:{value:tex(cover.norm)},uTime:{value:0},tDepth:{value:null}};
 const defs=()=>({STANDARD:'',...(hq?{HQ:1}:{}),...(wx?{WX:1}:{})});
 // ---------------- terrain
 const terrain=(r0,r1)=>{const m=new THREE.MeshStandardMaterial({color:0xffffff,roughness:1,metalness:0});m.name='world:terrain';m.defines=defs();const own={uMorph:{value:new THREE.Vector2(r0,r1)}};m.userData.own=own;
  m.onBeforeCompile=s=>{Object.assign(s.uniforms,U,own);
   s.vertexShader=s.vertexShader.replace('#include <common>','#include <common>\nattribute float aDelta;uniform vec2 uMorph;varying vec3 vW;').replace('#include <begin_vertex>','vec3 transformed=position;{vec3 q=(modelMatrix*vec4(position,1.)).xyz;transformed.y+=aDelta*clamp((distance(q,cameraPosition)-uMorph.x)/(uMorph.y-uMorph.x),0.,1.);}').replace('#include <worldpos_vertex>',VW);
   s.fragmentShader=s.fragmentShader.replace('#include <common>','#include <common>\n'+SHARED+'uniform sampler2D tSplat,tTint,tNorm;\nvec3 gN;vec2 gD;float gR,gCav;')
    .replace('#include <map_fragment>',/*glsl*/`{
 vec2 q=(vW.xz+${HALF.toFixed(1)})/${(N*CELL).toFixed(1)}+${(.5/N).toFixed(8)};vec4 sp=texture2D(tSplat,q),tn=texture2D(tTint,q),nm=texture2D(tNorm,q);
 vec2 nx=(nm.xy*255.-127.5)/127.;gN=normalize(vec3(nx.x,sqrt(max(.02,1.-dot(nx,nx))),nx.y));
 vec2 P=vW.xz,dx=dFdx(P),dy=dFdy(P);float dist=length(vW-cameraPosition),far=smoothstep(15.,140.,dist);
 vec3 T=tn.rgb*tn.rgb;T=mix(vec3(dot(T,vec3(.3,.59,.11))),T,.74);float field=tn.a;
 // regional blotches so nothing reads as a flat fill
 float mac=textureLod(tLayA,vec3(P*.0047,1.),0.).g+textureLod(tLayA,vec3(P.yx*.0011,4.),1.).g;
 Lay g=lay(0,P,dx,dy,far);float wg=max(0.,1.-sp.r*.95)*(1.-sp.a*.7);
 vec3 c=vec3(0);vec2 n=vec2(0);float r=0.,W=0.,H=0.;
 // height-aware weights: clods and stones poke through first
#define ADD(l,w,t,sat) if(w>.012){float k=w*w*(.25+max(l.h,0.)*1.5)+w*.02;c+=mix(vec3(dot(l.c,vec3(.3,.59,.11))),l.c,sat)*(t)*k;n+=l.n*k;r+=l.r*k;W+=k;H+=l.h*k;}
 ADD(g,wg,T,.14)
 if(sp.r>.012){Lay d=lay(1,P,dx,dy,far);ADD(d,sp.r,T,.08)}
 if(sp.g>.012){Lay d=lay(2,P,dx,dy,far);ADD(d,sp.g,mix(vec3(.52,.40,.255),T*1.35,.4),.1)}
 if(sp.a>.012){Lay d=lay(4,P,dx,dy,far);ADD(d,sp.a,mix(vec3(.105,.075,.045),T,.3),.12)}
 if(sp.b>.012){vec2 rp=P,rx=dx,ry=dy;if(gN.y<.75){bool ax=abs(gN.x)>abs(gN.z);rp=ax?vW.zy:vW.xy;rx=dFdx(rp);ry=dFdy(rp);}Lay d=lay(3,rp,rx,ry,far);float st=.9+.3*sin(vW.y*2.1+mac*5.)*(1.-far*.6)*(1.-smoothstep(.72,.86,gN.y));ADD(d,sp.b,mix(vec3(.30,.235,.165),T,.35)*st,.15)}
 c/=max(W,1e-4);n/=max(W,1e-4);r/=max(W,1e-4);H/=max(W,1e-4);
 // furrows and drilled rows
 if(field>.02){float amp=nm.b+nm.a;if(amp>.03){float u=(nm.b>nm.a?P.y:P.x)+.12*sin(dot(P,vec2(.11,.13)));float fw=length(vec2(length(dx),length(dy)));float fade=1.-smoothstep(.18,.55,fw);float ph=u*6.2832/1.05,s=cos(ph);c*=1.+amp*field*fade*(s*.36-.05);float sl=-sin(ph)*amp*field*fade*.55;if(nm.b>nm.a)n.y+=sl;else n.x+=sl;
  float wide=(nm.b>nm.a?P.y:P.x)*.105;c*=1.+.07*field*amp*(1.-fade)*sin(wide*6.2832)*(1.-smoothstep(1.5,4.,fw));}}
 c*=.72+.42*mac;
 diffuseColor.rgb*=c;gD=n*(1.-smoothstep(60.,260.,dist)*.8);gR=clamp(mix(r,.95,.45),.3,1.);gCav=clamp(.75+H*.4,.55,1.);
#ifdef WX
 hzPuddle=mix(.35,1.,sp.r)*(1.-wg*.7);
#endif
}`)
    .replace('#include <roughnessmap_fragment>','float roughnessFactor=gR;').replace('#include <normal_fragment_begin>','#include <normal_fragment_begin>\n nonPerturbedNormal=normalize((viewMatrix*vec4(gN,0.)).xyz);normal=nonPerturbedNormal;')
    .replace('#include <normal_fragment_maps>','{vec3 t=normalize(vec3(gN.x+gD.x*.9,gN.y,gN.z+gD.y*.9));normal=normalize((viewMatrix*vec4(t,0.)).xyz);}')
    .replace('#include <aomap_fragment>','reflectedLight.indirectDiffuse*=gCav;reflectedLight.indirectSpecular*=gCav*.6;')};
  m.customProgramCacheKey=()=>'world:terrain'+hq+wx;return m};
 // ---------------- roads
 const road=new THREE.MeshStandardMaterial({color:0xffffff,roughness:1,metalness:0,transparent:true,depthWrite:false});road.name='world:road';road.defines={...defs(),ROAD:1};
 road.onBeforeCompile=s=>{Object.assign(s.uniforms,U);
  s.vertexShader=s.vertexShader.replace('#include <common>','#include <common>\nattribute vec4 aR;attribute vec3 aD;varying vec4 vR;varying vec3 vD;varying vec3 vW;')
   .replace('#include <project_vertex>','#include <project_vertex>\n vR=aR;vD=aD;{float d=length(mvPosition.xyz);mvPosition.xyz*=1.-(.0015+min(.011,d*1.3e-5));gl_Position=projectionMatrix*mvPosition;}').replace('#include <worldpos_vertex>',VW);
  s.fragmentShader=s.fragmentShader.replace('#include <common>','#include <common>\n'+SHARED+'uniform sampler2D tTint;varying vec4 vR;varying vec3 vD;\nvec2 gD;float gR,gCav,gP;')
   .replace('#include <map_fragment>',/*glsl*/`{
 float u=vR.x,v=vR.y,hw=vR.z;int kind=int(vR.w+.5);vec2 P=vW.xz,dx=dFdx(P),dy=dFdy(P);float dist=length(vW-cameraPosition),far=smoothstep(15.,140.,dist),fw=max(length(dx),length(dy));
 vec2 q=(P+${HALF.toFixed(1)})/${(N*CELL).toFixed(1)}+${(.5/N).toFixed(8)};vec3 soil=texture2D(tTint,q).rgb;soil*=soil;soil=mix(vec3(dot(soil,vec3(.3,.59,.11))),soil,.74);
 float n1=textureLod(tLayA,vec3(P*.021,1.),0.).g,n2=textureLod(tLayA,vec3(P*.11,5.),0.).g,n3=textureLod(tLayA,vec3(P*.006,4.),0.).g;
 float a=abs(u),e=a+(n2-.5)*1.3+(n1-.5)*.9;vec3 c;vec2 n=vec2(0);float r=.9,al=1.,cav=1.,cut=0.;gP=1.;vec2 T=normalize(vD.xy+1e-5),X=vec2(-T.y,T.x);
 // wheel paths: two lanes on wide roads, one pair of ruts on back roads
 float lane=hw*.5,wp=min(abs(abs(a-lane)-.72),2.);
 if(kind==0||kind==3||kind==4){ // oiled macadam / city paving / brick
  Lay m=lay(kind==4?8:6,kind==4?vec2(dot(P,X),dot(P,T)):P,kind==4?vec2(dot(dx,X),dot(dx,T)):dx,kind==4?vec2(dot(dy,X),dot(dy,T)):dy,kind==4?0.:far);
  vec3 base=kind==4?vec3(.17,.082,.058):kind==0?vec3(.135,.128,.118):vec3(.125,.12,.112);c=mix(vec3(dot(m.c,vec3(.33))),m.c,.3)*base;n=m.n*.8;r=m.r;
  float wear=1.-smoothstep(.1,.55,wp);c*=1.+.16*wear*(kind==4?.4:1.);r-=.12*wear;float oil=(1.-smoothstep(.1,.7,abs(a-lane)))*(.5+n1);c*=1.-.24*oil;
  if(kind!=4){ // tar-sealed cracks and expansion joints every 9 m, patches
   float j=abs(fract(v/9.)-.5)*9.;float jd=j;float seal=(1.-smoothstep(.035,.05+fw,jd+(n2-.5)*.12))*step(a,hw-.1);c*=1.-.5*seal*(1.-smoothstep(.1,.5,fw));
   float cr=abs(n1-.5+(n2-.5)*.25);float ck=(1.-smoothstep(.0,.012+fw*.1,cr))*smoothstep(.45,.6,n3);c*=1.-.45*ck*(1.-far);
   float pt=smoothstep(.66,.68,textureLod(tLayA,vec3(P*.013+.3,4.),0.).r);c*=1.-.16*pt;}
  c=mix(c,soil*.75,smoothstep(hw-1.3,hw+.1,e)*.55*(kind==0?1.:.5));
  if(vD.z>.01){float wdt=.065;float ln=1.-smoothstep(wdt,wdt+fw,a);float cov=min(1.,wdt*2./max(fw,.001));float dash=kind==0?1.:step(fract(v/9.),.55);float worn=smoothstep(.2,.55,n2+n1*.4+.1);vec3 pc=vec3(.62,.6,.53);c=mix(c,pc,ln*dash*vD.z*worn*.85*(fw>.13?cov*1.4:1.));}
  if(kind==0){float sh=smoothstep(hw-.15,hw+.1,e);if(sh>0.){Lay g=lay(5,P,dx,dy,far);c=mix(c,g.c*mix(vec3(.22,.19,.15),soil,.5),sh);n=mix(n,g.n,sh);r=mix(r,.95,sh);}al=1.-smoothstep(hw+.5,hw+1.5,e);}
  else al=1.-smoothstep(hw-.02,hw+.12,a);
 }else if(kind==1||kind==6||kind==9){ // gravel, ballast
  Lay g=lay(5,P,dx,dy,far),d=lay(1,P,dx,dy,far);
  if(kind==6){c=g.c*vec3(.2,.185,.17);n=g.n*1.4;float t=abs(fract(v/.62)-.5)*.62;float tie=(1.-smoothstep(.1,.1+fw+.01,t))*step(a,1.28);c=mix(c,vec3(.085,.065,.05)*(.7+.6*n2),tie*(1.-smoothstep(.15,.6,fw)));c*=mix(1.,.8,(1.-smoothstep(.7,1.4,a))*smoothstep(.15,.6,fw));float rail=1.-smoothstep(.05,.09+fw,abs(a-.7175));c=mix(c,vec3(.3,.2,.14),rail*.35*far);al=1.-smoothstep(hw-.5,hw+.7,e);}
  else{float wear=1.-smoothstep(.15,.75,wp);vec3 gc=g.c*mix(vec3(.30,.255,.195),soil,.35),dc=d.c*mix(soil,vec3(.27,.21,.15),.45);c=mix(gc,dc,wear*.75);n=mix(g.n,d.n*.6,wear*.7);
   float ridge=1.-smoothstep(.1,.5,abs(a-hw*.12));c*=1.+.1*ridge;c=mix(c,soil*(.6+.6*n2),smoothstep(hw-.8,hw+.5,e)*.7);cut=-(.05*wear);n+=X*sign(u)*(smoothstep(.0,.5,wp)-smoothstep(.5,1.,wp))*.12;r=.95;cav=1.-.12*wear;al=1.-smoothstep(hw-.2,hw+1.2,e);}
 }else if(kind==7){Lay g=lay(9,vec2(dot(P,T),dot(P,X)),vec2(dot(dx,T),dot(dx,X)),vec2(dot(dy,T),dot(dy,X)),0.);c=g.c*vec3(.2,.165,.125);n=vec2(0);r=g.r;float track=1.-smoothstep(.25,.5,abs(a-.75));c*=1.+.2*track;float gp=abs(fract(v/.24)-.5)*.24;c*=1.-.6*(1.-smoothstep(.0,.012+fw,gp))*(1.-smoothstep(.05,.2,fw));}
 else{ // dirt and farm track: ruts, grass crown, washboard
  Lay d=lay(1,P,dx,dy,far);float wob=(n3-.5)*.8;float ru=abs(a-.78-wob*.12*sign(u));float rut=1.-smoothstep(.12,.5,ru+(n2-.5)*.18);vec3 sc=mix(soil,vec3(.25,.19,.135),.3);
  c=d.c*sc*1.12;n=d.n;float crown=(1.-smoothstep(.15,.5,a+(n2-.5)*.7))*smoothstep(.42,.6,n1+.12)*(kind==2?1.:.35);Lay g=lay(0,P,dx,dy,far);c=mix(c,g.c*vec3(.17,.155,.075),crown*.8);
  c*=1.-.2*rut;c=mix(c,c*vec3(1.12,1.08,1.02),1.-rut);float s=(smoothstep(.1,.3,ru)-smoothstep(.3,.55,ru));n+=X*sign(u)*sign(a-.78)*s*.34;n+=T*sin(v*9.)*.05*rut*(1.-smoothstep(.05,.15,fw));r=.97-.1*rut;cav=1.-.25*rut;gP=1.+rut*.4;
  al=1.-smoothstep(hw-.7,hw+.9,e+(n2-.5)*.8);}
 c*=.82+.36*n1+.1*(n3-.5);
 diffuseColor=vec4(diffuseColor.rgb*c,al);if(al<.004)discard;gD=n*(1.-smoothstep(50.,200.,dist));gR=clamp(r,.25,1.);gCav=cav;
#ifdef WX
 hzPuddle=gP;
#endif
}`)
   .replace('#include <roughnessmap_fragment>','float roughnessFactor=gR;')
   .replace('#include <normal_fragment_maps>','{vec3 g=normalize((vec4(normal,0.)*viewMatrix).xyz);g=normalize(vec3(g.x+gD.x*.8,g.y,g.z+gD.y*.8));normal=normalize((viewMatrix*vec4(g,0.)).xyz);}')
   .replace('#include <aomap_fragment>','reflectedLight.indirectDiffuse*=gCav;')};
 road.customProgramCacheKey=()=>'world:road'+hq+wx;
 // ---------------- water
 const WS=256,wd=new Uint8Array(WS*WS*4),wh=new Float32Array(WS*WS);{const p=[];for(let i=0;i<34;i++){const f=1+(i*7%11)+(i>16?6:0),g=1+(i*5%9)+(i>16?5:0),s=i%2?1:-1;p.push([f,g*s,noise2(i*3.7,1,5)*6.283,1/Math.hypot(f,g)**1.05])}for(let j=0;j<WS;j++)for(let i=0;i<WS;i++){let h=0;for(const[a,b,o,m]of p)h+=Math.sin((a*i+b*j)/WS*6.2832+o)*m;wh[j*WS+i]=h}for(let j=0;j<WS;j++)for(let i=0;i<WS;i++){const k=j*WS+i,gx=wh[j*WS+(i+1)%WS]-wh[k],gz=wh[((j+1)%WS)*WS+i]-wh[k];wd[k*4]=127.5+THREE.MathUtils.clamp(gx*300,-127,127);wd[k*4+1]=127.5+THREE.MathUtils.clamp(gz*300,-127,127);wd[k*4+2]=127.5+THREE.MathUtils.clamp(wh[k]*40,-127,127);wd[k*4+3]=255}}
 const tW=new THREE.DataTexture(wd,WS,WS);tW.wrapS=tW.wrapT=THREE.RepeatWrapping;tW.magFilter=THREE.LinearFilter;tW.minFilter=THREE.LinearMipmapLinearFilter;tW.generateMipmaps=true;tW.anisotropy=aniso;tW.needsUpdate=true;
 const water=new THREE.MeshStandardMaterial({color:0xffffff,roughness:.07,metalness:0,vertexColors:true,side:THREE.DoubleSide,envMapIntensity:1});water.name='world:water';water.defines={...defs(),NO_WEATHER:'1'};
 water.onBeforeCompile=s=>{Object.assign(s.uniforms,U,{tWave:{value:tW}},{tDepth:U.tDepth});s.vertexShader=s.vertexShader.replace('#include <common>','#include <common>\nattribute vec4 aF;varying vec4 vF;varying vec3 vW;').replace('#include <worldpos_vertex>',VW+' vF=aF;');
  s.fragmentShader=s.fragmentShader.replace('#include <common>','#include <common>\n'+'uniform sampler2D tWave,tDepth;uniform float uTime;varying vec4 vF;varying vec3 vW;vec2 gW;float gFoam;')
   .replace('#include <map_fragment>',/*glsl*/`{
 vec2 P=vW.xz,F=vF.xy;float sp=length(F),dist=length(vW-cameraPosition);
 // two-phase flow so ripples travel downstream without stretching
 float t=uTime*.35,p0=fract(t),p1=fract(t+.5),w=abs(p0*2.-1.);vec2 o=F*2.6;
 vec3 a=texture2D(tWave,(P-o*p0)*.071).rgb,b=texture2D(tWave,(P-o*p1)*.071+.43).rgb,m=mix(a,b,w);
 vec3 a2=texture2D(tWave,(P-o*p0)*.27+.2).rgb,b2=texture2D(tWave,(P-o*p1)*.27+.7).rgb,m2=mix(a2,b2,w);
 vec3 L=texture2D(tWave,P*.013+vec2(uTime*.006,-uTime*.004)).rgb;
 float cal=mix(.35,1.,smoothstep(0.,.4,sp));gW=((m.xy-.5)*.5+(m2.xy-.5)*.35*(1.-smoothstep(20.,120.,dist))+(L.xy-.5)*.5)*cal*(1.-smoothstep(80.,700.,dist)*.8);
 float dep=max(texture2D(tDepth,(P+${HALF.toFixed(1)})/${(N*CELL).toFixed(1)}+${(.5/N).toFixed(8)}).r*5.-1.,0.);float shallow=1.-smoothstep(0.,1.1,dep);
 vec3 c=diffuseColor.rgb;c=mix(c,c*1.7+vec3(.03,.022,.012),shallow*.8);c*=.8+.45*L.z;
 float line=smoothstep(.0,.05,dep)*(1.-smoothstep(.05,.3,dep+(m.z-.5)*.35));gFoam=line*smoothstep(.45,.72,m2.z*.6+m.z*.4)*(.25+sp);
 float streak=smoothstep(.72,.86,texture2D(tWave,vec2(dot(P,F)/max(sp,.01)*.012-uTime*.01,dot(P,vec2(-F.y,F.x))/max(sp,.01)*.12)).b)*step(.05,sp);
 c=mix(c,vec3(.42,.38,.3),clamp(gFoam*.75+streak*.12,0.,1.));
 if(vF.w>.5){ // duckweed mats on still bayou water
  float dw=smoothstep(.55,.63,texture2D(tWave,P*.021+.11).b*.7+texture2D(tWave,P*.16).b*.3);c=mix(c,vec3(.085,.115,.03)*(.7+.6*m2.z),dw*.9);gW*=1.-dw*.7;gFoam=max(gFoam,dw*.55);}
 diffuseColor.rgb=c;
#ifdef WX
 hzPuddle=0.;
#endif
}`).replace('#include <color_fragment>','').replace('#include <common>','#include <common>')
   .replace('vec4 diffuseColor = vec4( diffuse, opacity );','vec4 diffuseColor = vec4( diffuse*vColor.rgb, opacity );')
   .replace('#include <roughnessmap_fragment>','float roughnessFactor=mix(roughness,.8,clamp(gFoam,0.,1.));roughnessFactor=mix(roughnessFactor,max(roughnessFactor,.24),smoothstep(80.,900.,length(vW-cameraPosition)));')
   .replace('#include <normal_fragment_begin>','#include <normal_fragment_begin>\n nonPerturbedNormal=normalize((viewMatrix*vec4(0.,1.,0.,0.)).xyz);')
   .replace('#include <normal_fragment_maps>','{vec3 wn=normalize(vec3(-gW.x*1.05,1.,-gW.y*1.05));normal=normalize((viewMatrix*vec4(wn,0.)).xyz);\n#ifdef WX\n hzMirror=.85*(1.-clamp(gFoam*1.6,0.,1.));\n#endif\n}')};
 water.customProgramCacheKey=()=>'world:water'+hq+wx;
 return{U,terrain,road,water}}
