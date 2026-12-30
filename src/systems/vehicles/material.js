import * as THREE from 'three';
import { atlas } from './atlas.js';
// One shader for every vehicle surface. Three variants share the same look: unique body (uniforms), instanced LOD and instanced wheels (attributes).
export const NPART = 7;
const NOISE = `
float vh(vec3 p){p=fract(p*.3183099+.1);p*=17.;return fract(p.x*p.y*p.z*(p.x+p.y+p.z));}
float vn(vec3 x){vec3 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(mix(mix(vh(i),vh(i+vec3(1,0,0)),f.x),mix(vh(i+vec3(0,1,0)),vh(i+vec3(1,1,0)),f.x),f.y),mix(mix(vh(i+vec3(0,0,1)),vh(i+vec3(1,0,1)),f.x),mix(vh(i+vec3(0,1,1)),vh(i+vec3(1,1,1)),f.x),f.y),f.z);}`;
export const shared = { uNight: { value: 0 }, uWet: { value: 0 }, uTime: { value: 0 }, uDust: { value: new THREE.Color(0x8a7355) } };
function patch(mat, kind, U) {
  mat.onBeforeCompile = sh => {
    Object.assign(sh.uniforms, shared, U || {}, { uAtlas: { value: atlas() } });
    const inst = kind !== 'body';
    sh.vertexShader = sh.vertexShader.replace('#include <common>', `#include <common>
attribute vec4 aMat; attribute float aPart; varying vec4 vMat; varying vec3 vObj; varying vec3 vObjN; varying vec2 vAt; varying vec4 vState; varying vec3 vP1; varying vec3 vP2; varying vec3 vP3;
${inst ? 'attribute vec4 iState; attribute vec3 iPaint; attribute vec3 iPaint2; attribute vec3 iPaint3;' : `uniform mat4 uPart[${NPART}]; uniform vec4 uState; uniform vec3 uP1; uniform vec3 uP2; uniform vec3 uP3;`}`)
      .replace('#include <beginnormal_vertex>', `#include <beginnormal_vertex>
${inst ? '' : 'mat4 pm=uPart[int(aPart+.5)]; objectNormal=mat3(pm)*objectNormal;'} vObjN=objectNormal;`)
      .replace('#include <begin_vertex>', `#include <begin_vertex>
vMat=aMat; vObj=position; vAt=uv; ${inst ? 'vState=iState; vP1=iPaint; vP2=iPaint2; vP3=iPaint3;' : 'transformed=(pm*vec4(transformed,1.)).xyz; vState=uState; vP1=uP1; vP2=uP2; vP3=uP3;'}`);
    // vState: x lights 0..1, y brake 0..1, z dirt 0..1, w burn 0..1
    sh.fragmentShader = sh.fragmentShader.replace('#include <common>', `#include <common>
varying vec4 vMat; varying vec3 vObj; varying vec3 vObjN; varying vec2 vAt; varying vec4 vState; varying vec3 vP1; varying vec3 vP2; varying vec3 vP3; uniform sampler2D uAtlas; uniform float uWet,uTime; uniform vec3 uDust; ${kind === 'body' ? 'uniform vec4 uPlate; uniform vec4 uLamps;' : ''} float vRough; float vMetal; vec3 vGlow; ${NOISE}`)
      .replace('#include <color_fragment>', `#include <color_fragment>
{ float ps=floor(vMat.z+.5), ty=floor(vMat.w+.5); vRough=vMat.x; vMetal=vMat.y; vGlow=vec3(0.);
 ${kind === 'wheel' ? 'if(ps>.5) diffuseColor.rgb*=vP1;' : `if(ps>.5){ vec3 pc=ps<1.5?vP1:ps<2.5?vP2:vP3; if(gl_FrontFacing) diffuseColor.rgb*=pc; else {diffuseColor.rgb=ps<1.5?vec3(.085,.066,.048):vec3(.012); vRough=.95; vMetal=0.;} }`}
 float n1=vn(vObj*7.), n2=vn(vObj*31.);
 if(ty>2.5&&ty<3.5){ vec4 t=texture2D(uAtlas,vAt); if(t.a<.35) discard; diffuseColor.rgb=t.rgb; }
 if(ty>3.5&&ty<4.5){ ${kind === 'body' ? 'diffuseColor.rgb=texture2D(uAtlas,uPlate.xy+vAt*uPlate.zw).rgb;' : 'diffuseColor.rgb=vec3(.6,.55,.42);'} }
 // road dust settles low and on upward faces, mud splashes up behind the wheels
 float low=1.-smoothstep(.25,1.35,vObj.y), up=smoothstep(.2,1.,vObjN.y); ${kind === 'wheel' ? 'low=.8; up=0.;' : ''}
 float d=vState.z*(low*1.15+up*.55+.18)*(.55+.9*n1); d=clamp(d+vState.z*vState.z*step(.62,n2)*low*.5,0.,.93); if(ty>.5&&ty<2.5) d*=.35; if(ps<.5&&vMat.y<.5&&abs(vObj.x)<.62&&vObj.y>.5) d*=.3;
 diffuseColor.rgb=mix(diffuseColor.rgb,uDust*(.75+.4*n2),d*(1.-.35*uWet)); vRough=mix(vRough,.95,d); vMetal*=1.-d;
 if(vMat.z>.5){ vRough=clamp(vRough+(n1-.5)*.08,.06,1.); }
 float b=vState.w; if(b>.001){ float k=clamp(b*1.5-.35*n1,0.,1.); vec3 ch=mix(vec3(.022,.018,.016),vec3(.080,.044,.028),smoothstep(.55,.8,vn(vObj*5.+3.))*.8); diffuseColor.rgb=mix(diffuseColor.rgb,ch,k); vRough=mix(vRough,.96,k); vMetal*=1.-k*.8; }
 float alive=1.-smoothstep(.3,.6,b);
 if(ty>.5&&ty<1.5){ float on=vState.x*alive; ${kind === 'body' ? 'on*=vObj.x>0.?uLamps.x:uLamps.y;' : ''} vGlow=vec3(1.,.80,.48)*on*2.6; float fl=sin(vObj.x*330.); vMetal=.35; vRough=.14+.10*fl; diffuseColor.rgb*=.62+.30*fl; }
 else if(ty>1.5&&ty<2.5) vGlow=vec3(1.,.07,.02)*alive*(vState.x*.45+vState.y*1.8);
 else if(ty>4.5) vGlow=vec3(1.,.05,.02)*alive*max(0.,vState.x-1.)*6.*(.35+.65*step(0.,sin(uTime*11.)));
}`)
      .replace('#include <roughnessmap_fragment>', 'float roughnessFactor=mix(vRough,min(vRough,.18),uWet*.6);').replace('#include <metalnessmap_fragment>', 'float metalnessFactor=vMetal;')
      .replace('#include <emissivemap_fragment>', '#include <emissivemap_fragment>\ntotalEmissiveRadiance+=min(vGlow,vec3(12.));');
  };
  mat.customProgramCacheKey = () => 'veh-' + kind; return mat;
}
const base = () => new THREE.MeshStandardMaterial({ vertexColors: true, side: THREE.DoubleSide, roughness: 1, metalness: 1, envMapIntensity: 1 });
export function bodyMaterial() {
  const U = { uPart: { value: Array.from({ length: NPART }, () => new THREE.Matrix4()) }, uState: { value: new THREE.Vector4() }, uP1: { value: new THREE.Color() }, uP2: { value: new THREE.Color(0x0b0b0c) }, uP3: { value: new THREE.Color() }, uPlate: { value: new THREE.Vector4(0, 0, .1, .05) }, uLamps: { value: new THREE.Vector4(1, 1, 1, 1) } };
  const m = patch(base(), 'body', U); m.userData.U = U; return m;
}
export const lodMaterial = () => patch(base(), 'lod');
export const wheelMaterial = () => patch(base(), 'wheel');
// Shadow pass with moving doors
export function bodyDepth(U) { const m = new THREE.MeshDepthMaterial({ depthPacking: THREE.RGBADepthPacking, side: THREE.DoubleSide }); m.onBeforeCompile = sh => { sh.uniforms.uPart = U.uPart; sh.vertexShader = sh.vertexShader.replace('#include <common>', `#include <common>\nattribute float aPart; uniform mat4 uPart[${NPART}];`).replace('#include <begin_vertex>', '#include <begin_vertex>\ntransformed=(uPart[int(aPart+.5)]*vec4(transformed,1.)).xyz;'); }; m.customProgramCacheKey = () => 'veh-depth'; return m; }
// Glass: uPane[i] 0 whole, .5 cracked, 1 gone (only jagged edges are left)
export function glassMaterial(U, n) {
  const g = { uPane: { value: new Float32Array(24) }, uHit: { value: Array.from({ length: 24 }, () => new THREE.Vector2(.5, .5)) }, uGD: { value: 0 } };
  const m = new THREE.MeshPhysicalMaterial({ color: 0x1a2322, roughness: .06, metalness: 0, transparent: true, opacity: .30, side: THREE.DoubleSide, depthWrite: false, envMapIntensity: 1.6, specularIntensity: 1 });
  m.onBeforeCompile = sh => {
    sh.uniforms.uPart = U.uPart; Object.assign(sh.uniforms, g, shared);
    sh.vertexShader = sh.vertexShader.replace('#include <common>', `#include <common>\nattribute float aPart,aPane; uniform mat4 uPart[${NPART}]; uniform float uPane[24]; uniform vec2 uHit[24]; varying vec3 vGo; varying float vPn; varying vec2 vHt; varying vec2 vAt;`).replace('#include <beginnormal_vertex>', '#include <beginnormal_vertex>\nmat4 pm=uPart[int(aPart+.5)]; objectNormal=mat3(pm)*objectNormal;').replace('#include <begin_vertex>', '#include <begin_vertex>\nint pi=int(aPane+.5); vPn=uPane[pi]; vHt=uHit[pi]; vGo=position; vAt=uv; transformed=(pm*vec4(transformed,1.)).xyz;');
    sh.fragmentShader = sh.fragmentShader.replace('#include <common>', `#include <common>\nvarying vec3 vGo; varying float vPn; varying vec2 vHt; varying vec2 vAt; uniform float uGD; uniform vec3 uDust; float crk; ${NOISE}`).replace('#include <color_fragment>', `#include <color_fragment>
crk=0.; vec2 dv=vAt-vHt; float an=atan(dv.y,dv.x), rd=length(dv);
if(vPn>.75){ float e=min(min(vAt.x,1.-vAt.x),min(vAt.y,1.-vAt.y)); float j=.03+.13*vn(vec3(vAt*9.,vHt.x*7.))+.10*abs(fract(an*2.1+vHt.y*3.)-.5); if(e>j) discard; crk=.35; }
else if(vPn>.25){ float w=an*3.2+vn(vec3(vAt*6.,vHt.x*9.))*1.2; float ray=smoothstep(.10,.0,abs(fract(w)-.5)*rd*2.)*smoothstep(.75,.1,rd); float ring=smoothstep(.035,0.,abs(fract(rd*6.+.5*vn(vec3(an*2.,rd*3.,vHt.y)))-.5)*.5)*smoothstep(.4,.05,rd); crk=clamp(ray+ring*.6+smoothstep(.05,.02,rd),0.,1.); if(rd<.022) discard; }
float dd=uGD*(.35+.6*vn(vGo*6.)); diffuseColor.rgb=mix(diffuseColor.rgb,uDust,dd*.8); diffuseColor.a=clamp(diffuseColor.a+dd*.55+crk*.6,0.,.92); diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.75,.80,.80),crk*.85);`)
      .replace('#include <roughnessmap_fragment>', 'float roughnessFactor=mix(roughness,.8,clamp(crk+uGD*.6,0.,1.));');
  }; m.customProgramCacheKey = () => 'veh-glass'; m.userData.G = g; return m;
}
export const lodGlass = () => new THREE.MeshStandardMaterial({ color: 0x141b1c, roughness: .08, metalness: .2, side: THREE.DoubleSide, envMapIntensity: 1.5 });
