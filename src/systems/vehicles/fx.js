import * as THREE from 'three';
// Particles that run in the vertex shader from a birth record (no per-frame CPU cost), plus a ribbon of skid marks.
const N = 1400, C = new THREE.Color();
export class Fx {
  constructor(ctx) {
    this.ctx = ctx; this.n = ctx.quality === 'low' ? 700 : N; this.i = 0; this.lo = 1e9; this.hi = -1; const g = new THREE.InstancedBufferGeometry(), q = new THREE.PlaneGeometry(2, 2); g.index = q.index; g.setAttribute('position', q.attributes.position); g.setAttribute('uv', q.attributes.uv); g.instanceCount = this.n;
    const f = (k, s) => { const a = new THREE.InstancedBufferAttribute(new Float32Array(this.n * s), s); a.setUsage(THREE.DynamicDrawUsage); g.setAttribute(k, a); return a; }; this.A = f('aP', 4); this.B = f('aV', 4); this.C = f('aC', 4); this.D = f('aS', 4); this.A.array.fill(-1e5);
    this.u = { uT: { value: 0 }, uLight: { value: new THREE.Color(1, 1, 1) }, uWind: { value: new THREE.Vector3(.5, 0, .3) } };
    const m = new THREE.ShaderMaterial({ uniforms: THREE.UniformsUtils.merge([THREE.UniformsLib.fog, {}]), fog: true, transparent: true, depthWrite: false, blending: THREE.CustomBlending, blendSrc: THREE.OneFactor, blendDst: THREE.OneMinusSrcAlphaFactor, premultipliedAlpha: true,
      // aP xyz birth position, w birth time; aV velocity, w life; aC rgb, a alpha; aS size0,size1, add, rise(+) or gravity(-)
      vertexShader: `attribute vec4 aP,aV,aC,aS; uniform float uT; uniform vec3 uWind; varying vec2 vU; varying vec4 vC; varying float vA; varying float vS;
#include <common>
#include <fog_pars_vertex>
void main(){ float t=uT-aP.w,k=t/aV.w; vU=uv*2.-1.; vC=aC; vA=aS.z; vS=fract(aP.w*7.31+aP.x*1.7); if(k<0.||k>=1.){gl_Position=vec4(2.,2.,2.,1.);return;}
 float dr=aS.w<-2.?.25:1.7; vec3 p=aP.xyz+aV.xyz*(1.-exp(-dr*t))/dr+vec3(0.,aS.w*t*(aS.w<-2.?.5*t:1.),0.); if(aS.w>-2.) p+=uWind*t*min(1.,t*.6);
 float s=mix(aS.x,aS.y,pow(k,.55)); vC.a*=smoothstep(0.,.08,k)*(1.-k)*(1.-k*.4); vec4 mvPosition=viewMatrix*vec4(p,1.); float r=vS*6.28+t*(vS-.5)*1.2; vec2 c=position.xy; c=mat2(cos(r),-sin(r),sin(r),cos(r))*c; mvPosition.xy+=c*s; vU=position.xy; gl_Position=projectionMatrix*mvPosition;
#include <fog_vertex>
}`,
      fragmentShader: `varying vec2 vU; varying vec4 vC; varying float vA; varying float vS; uniform vec3 uLight;
#include <common>
#include <fog_pars_fragment>
float h(vec2 p){return fract(sin(dot(p,vec2(41.3,289.1)))*43758.5);} float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y);}
void main(){ float r=length(vU); vec2 q=vU*1.8+vS*37.; float d=n(q)*.6+n(q*2.3)*.3+n(q*5.)*.1; float a=smoothstep(1.,.15,r+(d-.5)*.75)*vC.a; if(a<.004) discard; vec3 c=vC.rgb*mix(uLight*(.75+.5*d+.18*vU.y),vec3(1.+d*.6),vA);
 gl_FragColor=vec4(c,1.);
#include <fog_fragment>
#include <tonemapping_fragment>
#include <colorspace_fragment>
 gl_FragColor=vec4(gl_FragColor.rgb*a,a*(1.-vA)); }` });
    Object.assign(m.uniforms, this.u); this.mesh = new THREE.Mesh(g, m); this.mesh.frustumCulled = false; this.mesh.renderOrder = 7; this.mesh.name = 'vehicle-fx'; ctx.scene.add(this.mesh); this.skids();
  }
  // size0->size1 metres, rise m/s (values under -2 are gravity in m/s2), add 0 smoke .. 1 glowing
  emit(x, y, z, vx, vy, vz, life, color, alpha, s0, s1, add = 0, rise = .3, delay = 0) { const i = this.i; this.i = (i + 1) % this.n; C.set(color); this.A.setXYZW(i, x, y, z, this.t + delay); this.B.setXYZW(i, vx, vy, vz, life); this.C.setXYZW(i, C.r * (1 + add * 1.1), C.g * (1 + add * .8), C.b * (1 + add * .4), alpha); this.D.setXYZW(i, s0, s1, add, rise); this.lo = Math.min(this.lo, i); this.hi = Math.max(this.hi, i); }
  get t() { return this.time || 0; }
  skids() {
    this.sn = this.ctx.quality === 'low' ? 500 : 1100; const n = this.sn, g = new THREE.BufferGeometry(); this.sp = new THREE.BufferAttribute(new Float32Array(n * 12), 3); this.sc = new THREE.BufferAttribute(new Float32Array(n * 16), 4); this.sp.setUsage(THREE.DynamicDrawUsage); this.sc.setUsage(THREE.DynamicDrawUsage); const nn = new Float32Array(n * 12); for (let i = 1; i < nn.length; i += 3) nn[i] = 1; g.setAttribute('position', this.sp); g.setAttribute('normal', new THREE.BufferAttribute(nn, 3)); g.setAttribute('color', this.sc);
    const ix = new Uint16Array(n * 6); for (let i = 0; i < n; i++) ix.set([i * 4, i * 4 + 2, i * 4 + 1, i * 4 + 1, i * 4 + 2, i * 4 + 3], i * 6); g.setIndex(new THREE.BufferAttribute(ix, 1)); this.si = 0; this.sd = false;
    this.skid = new THREE.Mesh(g, new THREE.MeshStandardMaterial({ vertexColors: true, transparent: true, depthWrite: false, roughness: .95, polygonOffset: true, polygonOffsetFactor: -3, polygonOffsetUnits: -6 })); this.skid.frustumCulled = false; this.skid.renderOrder = 1; this.skid.receiveShadow = true; this.ctx.scene.add(this.skid);
  }
  // Lay one strip piece from a to b (world), half width w.
  mark(a, b, w, col, alpha) { const dx = b.x - a.x, dz = b.z - a.z, l = Math.hypot(dx, dz) || 1, nx = -dz / l * w, nz = dx / l * w, i = this.si; this.si = (i + 1) % this.sn; const P = this.sp.array, Q = this.sc.array, o = i * 12; P[o] = a.x + nx; P[o + 1] = a.y + .025; P[o + 2] = a.z + nz; P[o + 3] = a.x - nx; P[o + 4] = a.y + .025; P[o + 5] = a.z - nz; P[o + 6] = b.x + nx; P[o + 7] = b.y + .025; P[o + 8] = b.z + nz; P[o + 9] = b.x - nx; P[o + 10] = b.y + .025; P[o + 11] = b.z - nz; for (let k = 0; k < 4; k++) { const j = i * 16 + k * 4; Q[j] = col[0]; Q[j + 1] = col[1]; Q[j + 2] = col[2]; Q[j + 3] = alpha; } if (this.sp.updateRanges.length > 60) { this.sp.clearUpdateRanges(); this.sc.clearUpdateRanges(); this.sp.addUpdateRange(0, this.sn * 12); this.sc.addUpdateRange(0, this.sn * 16); } this.sp.addUpdateRange(o, 12); this.sc.addUpdateRange(i * 16, 16); this.sd = true; }
  update(dt, night) {
    this.time = (this.time || 0) + dt; this.u.uT.value = this.time; const E = this.ctx.sys.environment, sun = this.ctx.sys.render?.sun, k = sun ? Math.min(1, sun.intensity / 3) * .75 + .06 : 1 - night * .85; this.u.uLight.value.setRGB(k, k * .97, k * .92); if (E?.wind) this.u.uWind.value.set(E.wind.x || 0, 0, E.wind.z || 0);
    if (this.hi >= 0) { const n = this.hi - this.lo + 1; const all = this.A.updateRanges.length > 24; for (const a of [this.A, this.B, this.C, this.D]) { if (all) { a.clearUpdateRanges(); a.addUpdateRange(0, this.n * 4); } else a.addUpdateRange(this.lo * 4, n * 4); a.needsUpdate = true; } this.lo = 1e9; this.hi = -1; }
    if (this.sd) { this.sp.needsUpdate = this.sc.needsUpdate = true; this.sd = false; }
  }
}
