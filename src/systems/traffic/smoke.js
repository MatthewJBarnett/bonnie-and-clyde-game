// Coal smoke and steam. Particles live in the vertex shader; the CPU only writes a birth record.
import * as THREE from 'three';
export class Smoke {
  constructor(ctx) {
    const N = this.n = { low: 260, medium: 480, high: 800, ultra: 1300 }[ctx.quality] || 600; this.i = 0; this.time = 0; this.lo = 1e9; this.hi = -1; const g = new THREE.InstancedBufferGeometry(), q = new THREE.PlaneGeometry(2, 2); g.index = q.index; g.setAttribute('position', q.attributes.position); g.instanceCount = N; const f = (k, s) => { const a = new THREE.InstancedBufferAttribute(new Float32Array(N * s), s).setUsage(THREE.DynamicDrawUsage); g.setAttribute(k, a); return a; }; this.A = f('aP', 4); this.B = f('aV', 4); this.C = f('aC', 4); this.D = f('aS', 4); this.A.array.fill(-1e5);
    this.u = { uT: { value: 0 }, uSun: { value: new THREE.Vector3(.4, .8, .3) }, uL: { value: new THREE.Color(1, 1, 1) }, uAmb: { value: new THREE.Color(.5, .55, .6) }, uWind: { value: new THREE.Vector3(.9, 0, .5) } };
    const M = new THREE.ShaderMaterial({ uniforms: THREE.UniformsUtils.clone(THREE.UniformsLib.fog), fog: true, transparent: true, depthWrite: false, blending: THREE.CustomBlending, blendSrc: THREE.OneFactor, blendDst: THREE.OneMinusSrcAlphaFactor,
      vertexShader: `attribute vec4 aP,aV,aC,aS; uniform float uT; uniform vec3 uWind; varying vec2 vU; varying vec4 vC; varying float vS,vG;
#include <common>
#include <fog_pars_vertex>
void main(){ float t=uT-aP.w,k=t/aV.w; vC=aC; vG=aS.z; vS=fract(aP.w*7.31+aP.x*1.7+aP.z*.37); if(k<0.||k>=1.){gl_Position=vec4(2.,2.,2.,1.);return;}
 float dr=1.15; vec3 p=aP.xyz+aV.xyz*(1.-exp(-dr*t))/dr; p+=uWind*(t-(1.-exp(-t*.8))/.8); p.y+=aS.w*t; p.x+=sin(t*.7+vS*40.)*.12*t; p.z+=cos(t*.8+vS*61.)*.12*t;
 float s=mix(aS.x,aS.y,1.-exp(-2.2*k))*(.8+.45*vS); vC.a*=smoothstep(0.,.05,k)*pow(1.-k,1.35); vec4 mvPosition=viewMatrix*vec4(p,1.); vU=position.xy; float r=vS*6.28+t*(vS-.5)*.5; mvPosition.xy+=mat2(cos(r),-sin(r),sin(r),cos(r))*position.xy*s; vU=mat2(cos(r),-sin(r),sin(r),cos(r))*position.xy; vC.a*=smoothstep(.6,2.6,-mvPosition.z); gl_Position=projectionMatrix*mvPosition;
#include <fog_vertex>
}`,
      fragmentShader: `varying vec2 vU; varying vec4 vC; varying float vS,vG; uniform vec3 uSun,uL,uAmb;
#include <common>
#include <fog_pars_fragment>
float h(vec2 p){return fract(sin(dot(p,vec2(41.3,289.1)))*43758.5);} float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y);}
float fb(vec2 p){return n(p)*.52+n(p*2.1+3.)*.27+n(p*4.3+9.)*.14+n(p*8.7)*.07;}
void main(){ float r=length(vU); vec2 q=vU*1.7+vS*37.; float d=fb(q); float dens=smoothstep(1.,.05,r+(d-.5)*1.15); float a=dens*vC.a; if(a<.004) discard;
 vec2 e=vec2(.22,0.); vec3 nn=normalize(vec3(vU.x*.9+(fb(q-e.xy)-fb(q+e.xy))*2.2,vU.y*.9+(fb(q-e.yx)-fb(q+e.yx))*2.2,sqrt(max(.05,1.-r*r)))); float sun=max(0.,dot(nn,uSun)*.65+.35);
 vec3 c=vC.rgb*(uAmb*(.65+.35*nn.y)+uL*sun*(.55+.45*d)); c=mix(c,vC.rgb*vec3(6.,2.6,.9),vG); gl_FragColor=vec4(c,1.);
#include <fog_fragment>
#include <tonemapping_fragment>
#include <colorspace_fragment>
 gl_FragColor=vec4(gl_FragColor.rgb*a,a); }` });
    Object.assign(M.uniforms, this.u); this.mesh = new THREE.Mesh(g, M); this.mesh.frustumCulled = false; this.mesh.renderOrder = 8; this.mesh.name = 'steam'; this.mesh.raycast = () => {}; this.mesh.userData.noTop = true; ctx.scene.add(this.mesh); this.ctx = ctx; this.s = new THREE.Vector3();
  }
  // grey: 0 black .. 1 white; s0 -> s1 metres; glow 0..1 for firelight and sparks
  emit(x, y, z, vx, vy, vz, life, grey, alpha, s0, s1, rise = .5, glow = 0) { const i = this.i; this.i = (i + 1) % this.n; this.A.setXYZW(i, x, y, z, this.time); this.B.setXYZW(i, vx, vy, vz, life); this.C.setXYZW(i, grey * 1.0, grey * .985, grey * .96, alpha); this.D.setXYZW(i, s0, s1, glow, rise); this.lo = Math.min(this.lo, i); this.hi = Math.max(this.hi, i); this.last = this.time + life; }
  update(dt) { this.time += dt; this.u.uT.value = this.time; this.mesh.visible = this.time < (this.last || 0); const c = this.ctx, R = c.sys.render, sun = R?.sun; if (sun) { this.s.copy(sun.position); if (sun.target) this.s.sub(sun.target.position); this.s.normalize().transformDirection(c.camera.matrixWorldInverse); this.u.uSun.value.copy(this.s); const k = Math.min(1.25, sun.intensity * .3); this.u.uL.value.copy(sun.color).multiplyScalar(k); this.u.uAmb.value.setRGB(.30, .33, .38).multiplyScalar(.12 + k * .9); } const w = c.sys.environment?.wind; if (w?.isVector3) this.u.uWind.value.copy(w); if (this.hi >= 0) { for (const a of [this.A, this.B, this.C, this.D]) { a.clearUpdateRanges(); a.addUpdateRange(this.lo * 4, (this.hi - this.lo + 1) * 4); a.needsUpdate = true; } this.lo = 1e9; this.hi = -1; } }
}
