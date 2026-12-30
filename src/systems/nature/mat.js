// Vegetation shading: one wind field, dithered distance fades, light through leaves, trampling and scorching.
import * as THREE from 'three';
import {atmo} from '../render/chunks.js';
export const U={uNW:{value:new THREE.Vector4(2,1,0,2.2)},uCam:{value:new THREE.Vector3()},uSeason:{value:new THREE.Color(1,1,1)},uTrample:{value:null},uPush:{value:Array.from({length:10},()=>new THREE.Vector4(0,-999,0,0))}};
let T=0;
export function tickWind(dt,ctx,cam){const k=ctx.sys.render?atmo:null,w=ctx.sys.environment?.wind;let x=k?k[20]:0,z=k?k[21]:0;if(!x&&!z){x=w?.x??2.2;z=w?.z??1.1}const n=U.uNW.value;n.x+=(x-n.x)*Math.min(1,dt);n.y+=(z-n.y)*Math.min(1,dt);T=(T+dt*1)%6283;n.z=T;n.w=Math.hypot(n.x,n.y);U.uCam.value.copy(cam)}
export const WIND=/*glsl*/`
uniform vec4 uNW;uniform vec3 uCam;
// horizontal push in m/s-like units at a world point: rolling gusts plus a quick shiver
vec2 natGust(vec2 p){vec2 d=uNW.xy/max(uNW.w,.05);float t=uNW.z,s=uNW.w;float a=dot(p,d),b=dot(p,vec2(-d.y,d.x));
 float g=.5+.5*sin(a*.055-t*(.8+s*.1)+2.*sin(b*.023+t*.13));g=g*.68+.32*(.5+.5*sin(a*.23-t*2.1+b*.11));return d*s*(.22+.9*g*g)+vec2(-d.y,d.x)*s*.18*sin(t*1.7+a*.31+b*.2);}
`;
const FRAGP=/*glsl*/`
varying vec2 vFd;
float natIGN(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
`;
const FADE='{float ig=natIGN(gl_FragCoord.xy);if((1.-ig)>vFd.x||ig>vFd.y)discard;}';
// thin leaves glow when the sun is behind them
const TRANS=k=>`
#if NUM_SUN_LIGHTS > 0
 {float bk=pow(max(0.,dot(-geometryViewDir,sunLights[0].direction)),3.);float op=1.;
#ifdef USE_FOG
 op=hzOpen;
#endif
 reflectedLight.directDiffuse+=diffuseColor.rgb*vec3(1.05,1.,.42)*sunLights[0].color*(bk*.26+.035)*op*${k};}
#endif
`;
const noFlip=f=>f.replace('#include <normal_fragment_begin>',THREE.ShaderChunk.normal_fragment_begin.replace('gl_FrontFacing ? 1.0 : - 1.0','1.0'));
const alphaFix='#include <map_fragment>\n{vec2 ts=vec2(textureSize(map,0));vec2 dx=dFdx(vMapUv*ts),dy=dFdy(vMapUv*ts);float ml=max(0.,.5*log2(max(dot(dx,dx),dot(dy,dy))));diffuseColor.a*=1.+min(ml,5.)*.28;}\n';
// ---- trees: aW = (leaf flutter, bend in metres, deciduous)
const TREEV=/*glsl*/`
vec3 transformed=position;
{mat4 lm=modelMatrix;
#ifdef USE_INSTANCING
 lm=lm*instanceMatrix;
#endif
 vec3 o=lm[3].xyz,wp=(lm*vec4(position,1.)).xyz;vec2 g=natGust(o.xz+position.y*.4);float t=uNW.z;
 vec3 f=vec3(g.x,-.12*length(g),g.y)*aW.y*.013;f+=vec3(sin(t*5.3+wp.x*2.7+wp.y*3.1),sin(t*4.1+wp.z*3.3),cos(t*6.1+wp.z*2.3+wp.y*2.))*aW.x*.016*(1.+length(g)*.35);
 vec3 ls=vec3(dot(lm[0].xyz,lm[0].xyz),dot(lm[1].xyz,lm[1].xyz),dot(lm[2].xyz,lm[2].xyz));transformed+=(transpose(mat3(lm))*f)/ls;
#ifdef NAT_FADE
 float d=distance(o,uCam);vFd=vec2(smoothstep(uFade.x,uFade.y,d),1.-smoothstep(uFade.z,uFade.w,d));vDec=aW.z;
 if(vFd.x<=0.||vFd.y<=0.)transformed=vec3(0.,-1e4,0.);
#endif
}`;
export function treeMaterial(map,fade,opt={}){const own={uFade:{value:new THREE.Vector4(...fade)}};
 const m=new THREE.MeshStandardMaterial({map,alphaTest:.42,side:THREE.DoubleSide,roughness:.86,metalness:0,vertexColors:true,envMapIntensity:.75});m.name='nature:tree';m.userData.fade=own.uFade.value;
 m.onBeforeCompile=s=>{Object.assign(s.uniforms,own,{uNW:U.uNW,uCam:U.uCam,uSeason:U.uSeason});
  s.vertexShader=s.vertexShader.replace('#include <common>','#define NAT_FADE\n#include <common>\nattribute vec3 aW;varying vec2 vFd;varying float vDec;uniform vec4 uFade;'+WIND).replace('#include <begin_vertex>',TREEV);
  s.fragmentShader=noFlip(s.fragmentShader).replace('#include <common>','#include <common>\nvarying float vDec;uniform vec3 uSeason;'+FRAGP).replace('#include <clipping_planes_fragment>','#include <clipping_planes_fragment>\n'+FADE).replace('#include <map_fragment>',alphaFix+'diffuseColor.rgb*=mix(vec3(1.),uSeason,vDec);').replace('#include <aomap_fragment>',TRANS('step(.05,vDec+'+(opt.ever||'.0')+')'))};
 m.customProgramCacheKey=()=>'nat:tree';return m}
export function treeDepth(map){const m=new THREE.MeshDepthMaterial({depthPacking:THREE.RGBADepthPacking,map,alphaTest:.42,side:THREE.DoubleSide});m.onBeforeCompile=s=>{Object.assign(s.uniforms,{uNW:U.uNW,uCam:U.uCam});s.vertexShader=s.vertexShader.replace('#include <common>','#include <common>\nattribute vec3 aW;'+WIND).replace('#include <begin_vertex>',TREEV)};m.customProgramCacheKey=()=>'nat:treeD';return m}
// ---- impostors. aP=(xyz,scale) aQ=(yaw,variant,tint,rank); uVar=(half width,height,base y,deciduous)
export function impostorMaterial(rt,nv,vars,opt){const own={uVar:{value:vars},uNrm:{value:rt.textures[1]},uFade:{value:new THREE.Vector4(...opt.fade)},uSeason:U.uSeason,uCam:U.uCam,uNW:U.uNW};
 const m=new THREE.MeshStandardMaterial({map:rt.textures[0],alphaTest:.4,roughness:.92,metalness:0,envMapIntensity:.7,side:THREE.DoubleSide});m.name='nature:impostor';m.userData.fade=own.uFade.value;m.defines={STANDARD:'',NV:nv};
 m.onBeforeCompile=s=>{Object.assign(s.uniforms,own);
  s.vertexShader=s.vertexShader.replace('#include <common>','#include <common>\nattribute vec4 aP;attribute vec4 aQ;uniform vec4 uVar[NV];uniform vec4 uFade;varying vec2 vFd;varying vec4 vIm;varying vec3 vYw;varying float vTi;'+WIND)
   .replace('#include <beginnormal_vertex>','vec3 objectNormal=vec3(0.,1.,0.);')
   .replace('#include <begin_vertex>',`vec4 vr=uVar[int(aQ.y+.5)];vec3 tc=uCam-aP.xyz;float az=atan(tc.x,tc.z),dH=length(tc.xz);vec3 rt=vec3(cos(az),0.,-sin(az));float ds=length(tc);
    float keep=1.-smoothstep(uFade.z*.32,uFade.z,ds)*.72;float gone=step(keep,aQ.w);float grow=aP.w*(1.+.22*(1.-keep));
    vec3 transformed=aP.xyz+rt*(position.x*vr.x*grow)+vec3(0.,(vr.z+position.y*vr.y)*grow,0.);vec2 gu=natGust(aP.xz);transformed.xz+=gu*position.y*position.y*vr.y*.0022;
    vFd=vec2(smoothstep(uFade.x,uFade.y,ds),1.-smoothstep(uFade.z,uFade.w,ds));if(gone>.5||aP.w<.01||vFd.x<=0.||vFd.y<=0.)transformed=vec3(0.,-1e5,0.);
    float a=(az-aQ.x)/6.2831853;vIm=vec4(position.x*.5+.5,position.y,fract(a)*8.,aQ.y);vYw=vec3(sin(aQ.x),cos(aQ.x),vr.w);vTi=aQ.z;`);
  s.fragmentShader=noFlip(s.fragmentShader).replace('#include <common>','#include <common>\nuniform sampler2D uNrm;uniform vec3 uSeason;varying vec4 vIm;varying vec3 vYw;varying float vTi;vec2 iuv;'+FRAGP).replace('#include <clipping_planes_fragment>','#include <clipping_planes_fragment>\n'+FADE)
   .replace('#include <map_fragment>',`{float fr=mod(floor(vIm.z+natIGN(gl_FragCoord.xy+7.3)),8.);iuv=vec2((fr+vIm.x)/8.,(vIm.w+vIm.y)/float(NV));vec2 k=vec2(1./8.,1./float(NV));vec2 dx=dFdx(vIm.xy)*k,dy=dFdy(vIm.xy)*k;vec4 c=textureGrad(map,iuv,dx,dy);vec2 ts=vec2(textureSize(map,0));float ml=max(0.,.5*log2(max(dot(dx*ts,dx*ts),dot(dy*ts,dy*ts))));c.rgb/=max(c.a,.25);c.a*=1.+min(ml,4.)*.35;diffuseColor*=c;diffuseColor.rgb*=vTi*mix(vec3(1.),uSeason,vYw.z);}`)
   .replace('#include <normal_fragment_maps>','{vec3 n=texture2D(uNrm,iuv).xyz*2.-1.;n=normalize(n+vec3(0.,.001,0.));n=vec3(n.x*vYw.y+n.z*vYw.x,n.y,-n.x*vYw.x+n.z*vYw.y);normal=normalize((viewMatrix*vec4(n,0.)).xyz);}')
   .replace('#include <aomap_fragment>',TRANS('.6'))};
 m.customProgramCacheKey=()=>'nat:imp'+nv;return m}
// ---- ground cover. aP=(xyz,height) aQ=(yaw,rgb) aR=(cell,width,stiffness,terrain slope along the card)
export function coverMaterial(map,o){const own={uFade:{value:new THREE.Vector4(...o.fade)}};
 const m=new THREE.MeshStandardMaterial({map:map||null,alphaTest:map?.4:0,side:THREE.DoubleSide,roughness:.88,metalness:0,envMapIntensity:.7,vertexColors:!!o.blade});m.name='nature:'+(o.name||'cover');m.userData.fade=own.uFade.value;
 const d=m.defines={STANDARD:''};if(o.blade)d.BLADE='1';if(o.up!==undefined)d.UPN=o.up.toFixed(2);if(o.strip)d.STRIP='1';if(map)d.CARD='1';if(o.crop)d.CROP='1';
 m.onBeforeCompile=s=>{Object.assign(s.uniforms,own,{uNW:U.uNW,uCam:U.uCam,uTrample:U.uTrample,uPush:U.uPush});
  s.vertexShader=s.vertexShader.replace('#include <common>','#include <common>\nattribute vec4 aP;attribute vec4 aQ;attribute vec4 aR;uniform vec4 uFade;uniform sampler2D uTrample;uniform vec4 uPush[10];varying vec2 vFd;varying vec4 vG;'+WIND+`
#ifdef CARD
vec2 cardUv(){float c=floor(aR.x+.5);return vec2((mod(c,4.)+.004+uv.x*.992)/4.,(floor(c/4.)+.996-uv.y*.992)/7.);}
#endif
`)
   .replace('#include <uv_vertex>','#include <uv_vertex>\n#ifdef CARD\n vMapUv=cardUv();\n#endif')
   .replace('#include <beginnormal_vertex>',`float cy=cos(aQ.x),sy=sin(aQ.x);vec3 objectNormal=normal;objectNormal=vec3(objectNormal.x*cy+objectNormal.z*sy,objectNormal.y,-objectNormal.x*sy+objectNormal.z*cy);
#ifdef UPN
 objectNormal=normalize(mix(objectNormal,vec3(0.,1.,0.),UPN));
#endif
`)
   .replace('#include <begin_vertex>',`vec3 transformed;{vec3 q=position;float ds=distance(aP.xyz,uCam);vFd=vec2(smoothstep(uFade.x,uFade.y,ds),1.-smoothstep(uFade.z,uFade.w,ds));
#ifdef BLADE
 q.xz*=aR.y;q.x+=0.;float hh=q.y;
#ifndef CROP
 q.xz+=normal.xz*0.;
#endif
#else
 q.xz*=aR.y;float hh=q.y;
#endif
 float H=aP.w;vec4 tr=vec4(0.);vec2 rel=aP.xz-uCam.xz;float nr=1.-smoothstep(50.,60.,max(abs(rel.x),abs(rel.y)));if(nr>0.){tr=textureLod(uTrample,aP.xz/128.,0.)*nr;}
 float burn=tr.b,flat_=clamp(max(tr.r*(1.-aR.z*.5),tr.g),0.,1.);H*=1.-.82*burn;
 vec3 l=vec3(q.x*cy+q.z*sy,hh*H,-q.x*sy+q.z*cy);
 vec2 g=natGust(aP.xz);float b=hh*hh;vec2 w=g*(1.-aR.z)*.045*H*b;w+=vec2(sin(uNW.z*4.3+aP.x*3.+hh),cos(uNW.z*3.7+aP.z*3.))*.01*H*b*(1.-aR.z)*(1.+uNW.w*.3);
 // people and cars part the stems
 for(int i=0;i<10;i++){vec4 p=uPush[i];if(p.w<=0.)continue;vec2 e=aP.xz+l.xz*.5-p.xy;float dd=length(e);if(dd<p.w&&abs(aP.y-p.z)<2.5)w+=e/max(dd,.05)*(1.-dd/p.w)*min(H,.9)*hh*.75;}
 float ln=length(w);l.xz+=w;l.y-=min(ln*ln*.5/max(H,.05),l.y*.8);
 // flattened: lay over in a direction fixed per plant
 if(flat_>.01){float a=aP.x*7.13+aP.z*3.7;l.xz=mix(l.xz,l.xz*.6+vec2(sin(a),cos(a))*hh*H*.8,flat_);l.y=mix(l.y,l.y*.1+.03,flat_);}
#ifdef STRIP
 l.y+=position.x*aR.y*aR.w;
#endif
 transformed=aP.xyz+l;if(vFd.x<=0.||vFd.y<=0.||aP.w<.01)transformed=vec3(0.,-1e5,0.);vG=vec4(mix(aQ.yzw,vec3(.012,.011,.01),burn*.92),hh);}`)
   ;
  s.fragmentShader=noFlip(s.fragmentShader).replace('#include <common>','#include <common>\nvarying vec4 vG;'+FRAGP).replace('#include <clipping_planes_fragment>','#include <clipping_planes_fragment>\n'+FADE)
   .replace('#include <map_fragment>',(map?alphaFix:'')+`diffuseColor.rgb*=vG.rgb;${o.ao!==undefined?`diffuseColor.rgb*=mix(${o.ao.toFixed(2)},1.,smoothstep(0.,.7,vG.w));`:''}`).replace('#include <aomap_fragment>',TRANS(map&&!o.crop?'.45':'.8'))};
 m.customProgramCacheKey=()=>'nat:cover'+Object.keys(d).join()+(d.UPN||'')+(o.ao??'')+(map?1:0);return m}
// ---- trample map: 128 m around the camera, wrapping. r bends and recovers, g stays flat, b is burnt
export class Trample{constructor(){this.N=256;this.d=new Uint8Array(256*256*4);const t=this.t=new THREE.DataTexture(this.d,256,256);t.wrapS=t.wrapT=THREE.RepeatWrapping;t.magFilter=t.minFilter=THREE.LinearFilter;t.needsUpdate=true;U.uTrample.value=t;this.cx=1e9;this.cz=1e9;this.dirty=false;this.acc=0;this.onScroll=null}
 clearCol(i){for(let j=0;j<256;j++)this.d.fill(0,(j*256+i)*4,(j*256+i)*4+4)}clearRow(j){this.d.fill(0,j*1024,j*1024+1024)}
 center(x,z){const X=Math.floor(x*2),Z=Math.floor(z*2),dx=X-this.cx,dz=Z-this.cz;if(!dx&&!dz)return;if(Math.abs(dx)>200||Math.abs(dz)>200)this.d.fill(0);else{for(let k=0;k<Math.abs(dx);k++)this.clearCol(((dx>0?this.cx+128+k:this.cx-129-k)%256+256)%256);for(let k=0;k<Math.abs(dz);k++)this.clearRow(((dz>0?this.cz+128+k:this.cz-129-k)%256+256)%256)}
  this.cx=X;this.cz=Z;this.dirty=true;this.sc=(this.sc||0)+Math.abs(dx)+Math.abs(dz);if(this.sc>16){this.sc=0;this.onScroll?.()}}
 stamp(x,z,r,ch,v){if(Math.abs(x*2-this.cx)>124||Math.abs(z*2-this.cz)>124)return;const X=x*2,Z=z*2,q=r*2;for(let j=Math.floor(Z-q);j<=Z+q;j++)for(let i=Math.floor(X-q);i<=X+q;i++){const e=Math.hypot(i+.5-X,j+.5-Z);if(e>q+.4)continue;const k=(((j%256+256)%256)*256+(i%256+256)%256)*4+ch,a=v*Math.min(1,(q+.4-e)/.8);if(a>this.d[k]){this.d[k]=a;this.dirty=true}}}
 at(x,z,ch){return this.d[(((Math.floor(z*2)%256+256)%256)*256+(Math.floor(x*2)%256+256)%256)*4+ch]/255}
 update(dt){this.acc+=dt;if(this.acc>1.2){this.acc=0;const d=this.d;let any=false;for(let i=0;i<d.length;i+=4)if(d[i]){d[i]=d[i]>9?d[i]-9:0;any=true}if(any)this.dirty=true}if(this.dirty){this.t.needsUpdate=true;this.dirty=false}}}
