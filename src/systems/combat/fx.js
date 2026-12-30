// Everything that flies, flashes or marks a surface. Particles live entirely on the GPU: one instanced draw, written once at birth.
import * as THREE from 'three';
const R = Math.random, clamp = (v, a, b) => v < a ? a : v > b ? b : v;
export const T = { SMOKE: 0, STREAK: 1, FIRE: 2, DOT: 3, FLASH: 4, RING: 5 };
const c = new THREE.Color(), m4 = new THREE.Matrix4(), q = new THREE.Quaternion(), q2 = new THREE.Quaternion(), v = new THREE.Vector3(), v2 = new THREE.Vector3(), s3 = new THREE.Vector3(), Z = new THREE.Vector3(0, 0, 1), UP = new THREE.Vector3(0, 1, 0), t1 = new THREE.Vector3(), t2 = new THREE.Vector3();

class Particles {
  constructor(ctx, n) {
    this.ctx = ctx; this.n = n; this.head = 0; this.lo = 1e9; this.hi = -1; this.time = 0; this.until = 0; const g = this.g = new THREE.InstancedBufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(new Float32Array([-1, -1, 0, 1, -1, 0, 1, 1, 0, -1, 1, 0]), 3)); g.setIndex([0, 1, 2, 0, 2, 3]);
    this.at = {}; for (const k of ['aP', 'aV', 'aS', 'aC', 'aT']) { const a = this.at[k] = new THREE.InstancedBufferAttribute(new Float32Array(n * 4), 4); a.setUsage(THREE.DynamicDrawUsage); g.setAttribute(k, a); } for (let i = 0; i < n; i++) this.at.aP.array[i * 4 + 3] = -1e6; g.instanceCount = n;
    this.u = { uT: { value: 0 }, uWind: { value: new THREE.Vector3() }, uLit: { value: new THREE.Color(1, 1, 1) }, uGlow: { value: 1 } };
    const mat = this.mat = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, fog: true, blending: THREE.CustomBlending, blendSrc: THREE.OneFactor, blendDst: THREE.OneMinusSrcAlphaFactor, uniforms: { ...THREE.UniformsUtils.clone({ fogColor: { value: new THREE.Color() }, fogDensity: { value: 0 }, fogNear: { value: 0 }, fogFar: { value: 0 } }), ...pick(THREE.UniformsLib.fog), ...this.u },
      vertexShader: `attribute vec4 aP,aV,aS,aC,aT;uniform float uT;uniform vec3 uWind;varying vec2 vQ;varying vec4 vC;varying vec3 vK;varying float vZ;
#include <common>
#include <fog_pars_vertex>
void main(){float t=uT-aP.w,life=aV.w,k=t/life;vQ=position.xy;vC=aC;vK=vec3(aT.x,k,aT.y);vZ=aT.z;
 if(t<0.||k>=1.){gl_Position=vec4(2.,2.,2.,1.);return;}
 float d=aS.z;float e=d>.001?(1.-exp(-d*t))/d:t;vec3 p=aP.xyz+aV.xyz*e;p.y+=.5*aS.w*t*t;if(aT.x<.5||(aT.x>1.5&&aT.x<2.5))p+=uWind*t*min(1.,t*.35)*.45;
 float s=mix(aS.x,aS.y,aT.x<.5?1.-(1.-k)*(1.-k):k);vec4 mvPosition=viewMatrix*vec4(p,1.);vec2 o=position.xy;
 if(aT.x>.5&&aT.x<1.5){vec3 vel=aV.xyz*exp(-d*t);vel.y+=aS.w*t;float sp=length(vel);vec3 tail=p-vel/max(sp,.001)*min(aT.w,sp*t+.05);vec4 b=viewMatrix*vec4(tail,1.);vec4 a=mvPosition;mvPosition=o.y>0.?a:b;vec2 dir=normalize(a.xy/max(.1,-a.z)-b.xy/max(.1,-b.z)+1e-5);float w=max(s,-mvPosition.z*.0011);mvPosition.xy+=vec2(-dir.y,dir.x)*o.x*w;}
 else if(aT.x>4.5){vec4 w=viewMatrix*vec4(p+vec3(o.x*s,0.,o.y*s),1.);mvPosition=w;}
 else{float r=aT.z*6.283+(aT.x<2.5?(aT.z-.5)*t*.9:0.);float cs=cos(r),sn=sin(r);mvPosition.xy+=mat2(cs,sn,-sn,cs)*o*s;mvPosition.z+=min(s*.35,.3);}
 gl_Position=projectionMatrix*mvPosition;
#include <fog_vertex>
}`,
      fragmentShader: `varying vec2 vQ;varying vec4 vC;varying vec3 vK;varying float vZ;uniform vec3 uLit;uniform float uGlow;
#include <common>
#include <fog_pars_fragment>
float h2(vec2 p){return fract(sin(dot(p,vec2(41.3,289.1)))*43758.5);}
float n2(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h2(i),h2(i+vec2(1,0)),f.x),mix(h2(i+vec2(0,1)),h2(i+vec2(1,1)),f.x),f.y);}
void main(){float r=length(vQ),a=0.;vec3 col=vC.rgb;float k=vK.y,add=vK.z,ty=vK.x;
 if(ty<.5){vec2 p=vQ*1.7+vZ*37.;float n=n2(p)*.55+n2(p*2.3+k)*.3+n2(p*5.1-k)*.15;a=smoothstep(1.,.25,r+(n-.5)*.75)*smoothstep(0.,.08,k)*pow(1.-k,1.25);float li=.72+.38*clamp(vQ.y*.5+.5+(n-.5)*.9,0.,1.);col*=uLit*li;}
 else if(ty<1.5){a=(1.-vQ.x*vQ.x)*smoothstep(-1.,.8,vQ.y)*(1.-k*k);col*=uGlow;}
 else if(ty<2.5){vec2 p=vQ*1.5+vec2(vZ*19.,vZ*7.-k*1.6);float n=n2(p)*.6+n2(p*2.7)*.4;float e=smoothstep(1.,.1,r+(n-.42)*1.1+k*.45);a=e*smoothstep(1.,.55,k);col=mix(vec3(.75,.09,.01),vC.rgb,smoothstep(.1,.6,e));col=mix(col,vec3(1.,.86,.5),smoothstep(.55,1.,e)*(1.-k))*uGlow;}
 else if(ty<3.5){a=smoothstep(1.,.7,r)*smoothstep(1.,.75,k);col*=uLit*mix(.65,1.15,vQ.y*.5+.5);}
 else if(ty<4.5){float an=atan(vQ.y,vQ.x);float sp=.45+.55*pow(abs(cos(an*2.5+vZ*9.)),3.)*(.6+.4*h2(vec2(floor(an*3.),vZ)));a=smoothstep(sp,0.,r);a=a*a+smoothstep(.32,0.,r);col=mix(vC.rgb,vec3(1.,.93,.75),smoothstep(.4,.05,r))*uGlow;a*=1.-k*.6;}
 else{a=smoothstep(1.,.86,r)*smoothstep(.55,.9,r)*pow(1.-k,1.6);col*=uLit;}
 a=clamp(a*vC.a,0.,1.);if(a<.004)discard;
#ifdef USE_FOG
 #ifdef FOG_EXP2
 float fg=1.-exp(-fogDensity*fogDensity*vFogDepth*vFogDepth);
 #else
 float fg=smoothstep(fogNear,fogFar,vFogDepth);
 #endif
 col=mix(col,add>.5?vec3(0.):fogColor,fg);
#endif
 gl_FragColor=vec4(col,a);
#include <tonemapping_fragment>
#include <colorspace_fragment>
 gl_FragColor.rgb*=a;gl_FragColor.a=a*(1.-add);}` });
    this.mesh = new THREE.Mesh(g, mat); this.mesh.frustumCulled = false; this.mesh.renderOrder = 25; this.mesh.raycast = () => {}; this.mesh.name = 'combat.fx'; this.mesh.userData.noTop = true; ctx.scene.add(this.mesh);
  }
  // type, position, velocity, life, size from/to, colour, alpha, additive, drag, gravity, streak length
  put(ty, x, y, z, vx, vy, vz, life, s0, s1, hex, alpha, add = 0, drag = 0, grav = 0, len = 0, delay = 0) {
    const i = this.head; this.head = (i + 1) % this.n; const A = this.at, j = i * 4; let a = A.aP.array; a[j] = x; a[j + 1] = y; a[j + 2] = z; a[j + 3] = this.time + delay; a = A.aV.array; a[j] = vx; a[j + 1] = vy; a[j + 2] = vz; a[j + 3] = life; a = A.aS.array; a[j] = s0; a[j + 1] = s1; a[j + 2] = drag; a[j + 3] = grav; c.set(hex); a = A.aC.array; a[j] = c.r; a[j + 1] = c.g; a[j + 2] = c.b; a[j + 3] = alpha; a = A.aT.array; a[j] = ty; a[j + 1] = add; a[j + 2] = R(); a[j + 3] = len;
    if (i < this.lo) this.lo = i; if (i > this.hi) this.hi = i; this.until = Math.max(this.until, this.time + delay + life);
  }
  update(dt) {
    this.time += dt; if (this.time > 4000 && this.time > this.until) { this.time = 0; this.until = 0; this.at.aP.array.fill(-1e6); this.lo = 0; this.hi = this.n - 1; } this.u.uT.value = this.time; this.mesh.visible = this.time <= this.until; const X = this.ctx.sys, rd = X.render, w = X.environment?.wind;
    this.u.uWind.value.set(w?.x ?? .8, .1, w?.z ?? .4); const L = this.u.uLit.value; if (rd?.ambient?.isColor) { const S = rd.sun, k = (S?.intensity || 0) * .24; L.copy(rd.ambient).multiplyScalar(1.15); if (S) { L.r += S.color.r * k; L.g += S.color.g * k; L.b += S.color.b * k; } this.u.uGlow.value = 5 / Math.max(1, rd.exposure || 1); } else { L.setRGB(1, 1, 1); this.u.uGlow.value = 1.6; }
    if (this.hi >= 0) { for (const k in this.at) { const a = this.at[k]; a.clearUpdateRanges(); a.addUpdateRange(this.lo * 4, (this.hi - this.lo + 1) * 4); a.needsUpdate = true; } this.lo = 1e9; this.hi = -1; }
  }
}
const pick = o => { const r = {}; for (const k in o) if (!/^fog/.test(k)) r[k] = o[k]; return r; }; // the render system adds shared haze uniforms to the fog library

// ---- decals: one instanced quad, 8-cell atlas painted here
const CELL = { wood: 0, stone: 1, metal: 2, glass: 3, dirt: 4, scorch: 5, blood: 6, plaster: 7 };
function atlas(rng) {
  const S = 256, cv = document.createElement('canvas'); cv.width = S * 4; cv.height = S * 2; const g = cv.getContext('2d');
  const cell = (n, f) => { g.save(); g.translate((n % 4) * S + S / 2, (n >> 2) * S + S / 2); g.beginPath(); g.rect(-S / 2 + 2, -S / 2 + 2, S - 4, S - 4); g.clip(); f(); g.restore(); };
  const blob = (r, j, col, n = 26) => { g.fillStyle = col; g.beginPath(); for (let i = 0; i <= n; i++) { const a = i / n * 6.283, q = r * (1 + (rng() - .5) * j); g[i ? 'lineTo' : 'moveTo'](Math.cos(a) * q, Math.sin(a) * q); } g.closePath(); g.fill(); };
  const soft = (r, a, b) => { const q = g.createRadialGradient(0, 0, 0, 0, 0, r); q.addColorStop(0, a); q.addColorStop(1, b); g.fillStyle = q; g.fillRect(-S / 2, -S / 2, S, S); };
  const rays = (n, r0, r1, col, w) => { g.strokeStyle = col; for (let i = 0; i < n; i++) { const a = rng() * 6.283, l = r0 + (r1 - r0) * rng(); g.lineWidth = w * (.4 + rng()); g.beginPath(); g.moveTo(Math.cos(a) * r0 * .7, Math.sin(a) * r0 * .7); g.lineTo(Math.cos(a + (rng() - .5) * .3) * l, Math.sin(a + (rng() - .5) * .3) * l); g.stroke(); } };
  cell(0, () => { for (let i = 0; i < 12; i++) { g.fillStyle = `rgba(${190 + rng() * 40},${150 + rng() * 30},${95 + rng() * 20},.95)`; const y = (rng() - .5) * 46, l = 30 + rng() * 62, h = 4 + rng() * 9; g.beginPath(); g.moveTo(-l * rng() - 14, y); g.lineTo(0, y - h); g.lineTo(l, y + rng() * 4); g.lineTo(0, y + h); g.fill(); } blob(27, .35, '#4a3119'); blob(19, .3, '#0b0705'); });
  cell(1, () => { soft(90, 'rgba(205,198,184,.75)', 'rgba(205,198,184,0)'); blob(52, .6, 'rgba(214,206,190,.95)'); rays(9, 40, 92, 'rgba(40,36,32,.55)', 2.5); blob(32, .5, '#7c746a'); blob(17, .4, '#171411'); });
  cell(2, () => { soft(64, 'rgba(20,18,16,.6)', 'rgba(20,18,16,0)'); blob(36, .22, '#a9a59d'); blob(29, .15, '#55524e'); blob(21, .2, '#050505'); g.strokeStyle = 'rgba(235,230,220,.8)'; g.lineWidth = 3; g.beginPath(); g.arc(0, 0, 33, 3.4, 5.4); g.stroke(); });
  cell(3, () => { rays(22, 14, 120, 'rgba(235,245,245,.8)', 2.2); g.strokeStyle = 'rgba(230,240,240,.55)'; g.lineWidth = 1.6; for (const r of [30, 52, 80]) { g.beginPath(); for (let i = 0; i <= 14; i++) { const a = i / 14 * 6.283, q = r * (.85 + rng() * .3); g[i ? 'lineTo' : 'moveTo'](Math.cos(a) * q, Math.sin(a) * q); } g.stroke(); } blob(15, .5, '#0c1012'); });
  cell(4, () => { soft(100, 'rgba(62,44,28,.85)', 'rgba(62,44,28,0)'); rays(20, 26, 96, 'rgba(92,68,44,.7)', 7); blob(28, .5, 'rgba(24,16,10,.95)'); });
  cell(5, () => { soft(124, 'rgba(8,7,6,.96)', 'rgba(8,7,6,0)'); for (let i = 0; i < 46; i++) { const a = rng() * 6.283, l = 60 + rng() * 64; g.strokeStyle = `rgba(10,8,7,${.15 + rng() * .4})`; g.lineWidth = 3 + rng() * 11; g.beginPath(); g.moveTo(Math.cos(a) * 25, Math.sin(a) * 25); g.lineTo(Math.cos(a) * l, Math.sin(a) * l); g.stroke(); } soft(46, 'rgba(70,62,54,.5)', 'rgba(70,62,54,0)'); });
  cell(6, () => { blob(44, .5, 'rgba(64,7,5,.92)', 40); for (let i = 0; i < 24; i++) { const a = rng() * 6.283, d = 44 + rng() * rng() * 70; g.fillStyle = 'rgba(62,7,5,.9)'; g.beginPath(); g.ellipse(Math.cos(a) * d, Math.sin(a) * d, 3 + rng() * 8, 2 + rng() * 4, a, 0, 7); g.fill(); } });
  cell(7, () => { blob(58, .55, 'rgba(232,226,212,.95)'); blob(44, .5, '#b39c80'); rays(6, 40, 100, 'rgba(70,60,50,.5)', 2); blob(17, .4, '#120d09'); });
  const t = new THREE.CanvasTexture(cv); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 4; t.flipY = false; return t;
}
class Decals {
  constructor(ctx, n) {
    this.n = n; this.head = 0; this.live = 0; this.who = new Array(n).fill(null); const g = new THREE.PlaneGeometry(1, 1); this.cell = new THREE.InstancedBufferAttribute(new Float32Array(n * 2), 2); g.setAttribute('aCell', this.cell);
    const m = new THREE.MeshStandardMaterial({ map: atlas(ctx.makeRng('decals')), transparent: true, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -3, polygonOffsetUnits: -6, roughness: .85 }); m.onBeforeCompile = s => { s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nattribute vec2 aCell;').replace('#include <uv_vertex>', '#include <uv_vertex>\nvMapUv=vMapUv*vec2(.25,.5)+aCell;'); };
    this.mesh = new THREE.InstancedMesh(g, m, n); this.mesh.instanceMatrix.setUsage(THREE.DynamicDrawUsage); this.mesh.frustumCulled = false; this.mesh.receiveShadow = true; this.mesh.count = 0; this.mesh.renderOrder = 3; this.mesh.raycast = () => {}; this.mesh.name = 'combat.decals'; this.mesh.userData.noTop = true; ctx.scene.add(this.mesh);
  }
  add(kind, pos, normal, size, entity = null) {
    const i = this.head; this.head = (i + 1) % this.n; const k = CELL[kind] ?? 4; q.setFromUnitVectors(Z, v.copy(normal).normalize()); if (kind === 'wood') { /* splinters follow the grain: keep level */ } else q.multiply(q2.setFromAxisAngle(Z, R() * 6.283)); const s = size * (.85 + R() * .35); m4.compose(v2.copy(pos).addScaledVector(v, .006 + (i % 7) * .0006), q, s3.set(s, s, s)); this.mesh.setMatrixAt(i, m4); this.mesh.instanceMatrix.needsUpdate = true; this.cell.setXY(i, (k % 4) * .25, (k >> 2) * .5); this.cell.needsUpdate = true; this.who[i] = entity; this.live = Math.max(this.live, i + 1); this.mesh.count = this.live; return i;
  }
  drop(entity) { let d = false; for (let i = 0; i < this.live; i++) if (this.who[i] === entity) { this.who[i] = null; m4.makeScale(0, 0, 0); this.mesh.setMatrixAt(i, m4); d = true; } if (d) this.mesh.instanceMatrix.needsUpdate = true; }
  clear() { this.live = this.head = 0; this.mesh.count = 0; this.who.fill(null); }
}

// ---- spent brass
const CASE = { pistol: [.0058, .024, 0xc79a45], rifle: [.006, .062, 0xc79a45], shot: [.0102, .064, 0x8e2a20] };
class Shells {
  constructor(ctx, n) {
    this.ctx = ctx; this.n = n; this.it = Array.from({ length: n }, () => ({ on: false, p: new THREE.Vector3(), v: new THREE.Vector3(), q: new THREE.Quaternion(), w: new THREE.Vector3(), g: 0, life: 0, k: CASE.pistol, sleep: false })); this.head = 0; this.live = 0; const g = new THREE.CylinderGeometry(1, 1, 1, 8); g.rotateX(Math.PI / 2);
    this.mesh = new THREE.InstancedMesh(g, new THREE.MeshStandardMaterial({ metalness: .8, roughness: .32 }), n); this.mesh.frustumCulled = false; this.mesh.count = 0; this.mesh.setColorAt(0, c.set(0xffffff)); this.mesh.raycast = () => {}; this.mesh.name = 'combat.shells'; this.mesh.userData.noTop = true; ctx.scene.add(this.mesh);
  }
  eject(kind, pos, vel) { const o = this.it[this.head], i = this.head; this.head = (i + 1) % this.n; o.on = true; o.sleep = false; o.k = CASE[kind] || CASE.pistol; o.p.copy(pos); o.v.copy(vel); o.w.set((R() - .5) * 40, (R() - .5) * 30, (R() - .5) * 40); o.q.set(R() - .5, R() - .5, R() - .5, R()).normalize(); o.life = 14; o.g = this.ctx.sys.physics?.groundAt?.(pos.x, pos.z, pos.y) ?? 0; this.mesh.setColorAt(i, c.set(o.k[2])); this.mesh.instanceColor.needsUpdate = true; this.live = Math.max(this.live, i + 1); }
  update(dt) {
    if (!this.live) return; let any = false, dirty = false; for (let i = 0; i < this.live; i++) { const o = this.it[i]; if (!o.on) continue; any = true; o.life -= dt; if (o.life <= 0) { o.on = false; m4.makeScale(0, 0, 0); this.mesh.setMatrixAt(i, m4); dirty = true; continue; } if (o.sleep) continue; dirty = true; o.v.y -= 9.81 * dt; o.p.addScaledVector(o.v, dt); const l = o.w.length(); if (l > .1) { q2.setFromAxisAngle(v.copy(o.w).divideScalar(l), l * dt); o.q.premultiply(q2); }
      if (o.p.y < o.g + o.k[0]) { o.p.y = o.g + o.k[0]; if (o.v.y < -.8) { o.v.y *= -.36; o.v.x *= .6; o.v.z *= .6; o.w.multiplyScalar(.55); } else { o.sleep = true; v.set(0, 0, 1).applyQuaternion(o.q); o.q.setFromAxisAngle(UP, Math.atan2(v.x, v.z)); } }
      m4.compose(o.p, o.q, s3.set(o.k[0], o.k[0], o.k[1])); this.mesh.setMatrixAt(i, m4); }
    if (!any) this.live = 0; this.mesh.count = this.live; if (dirty) this.mesh.instanceMatrix.needsUpdate = true;
  }
}

const DUST = { grass: 0x6d5f43, crop: 0x8b7747, dirt: 0x7d6143, mud: 0x3f3021, sand: 0xb39c70, gravel: 0x8d8577, asphalt: 0x55524d, concrete: 0xa39d90, brick: 0x94583f, brick_red: 0x94583f, brick_tan: 0xab9068, plaster: 0xd6cfbe, rock: 0x8c867a, stone: 0x928c80, tile: 0xbdb6a6, marble: 0xd4cfc4, wood: 0x9a7448, hay: 0xc0a052 };
const WOOD = /wood|bark|crate|roof_shingle|leather|cloth|paper|hay/, METAL = /metal|chrome|gold/, HARD = /brick|stone|concrete|rock|tile|marble|asphalt|gravel|roof_tar/;
export const decalFor = s => !s ? 'dirt' : /glass/.test(s) ? 'glass' : WOOD.test(s) ? 'wood' : METAL.test(s) ? 'metal' : /plaster/.test(s) ? 'plaster' : HARD.test(s) ? 'stone' : 'dirt';

export function createFx(ctx) {
  const low = ctx.quality === 'low', P = new Particles(ctx, low ? 1400 : 3000), D = new Decals(ctx, low ? 110 : 220), S = new Shells(ctx, 40), put = P.put.bind(P);
  const far = p => p.distanceToSquared(ctx.camera.position); const bloodMode = () => { const b = ctx.sys.profile?.settings?.blood ?? ctx.state.settings?.blood; return b === false || b === 'off' || b === 0 ? 0 : b === 'low' ? .5 : 1; };
  const basis = n => { t1.set(n.z, n.x, -n.y).cross(n).normalize(); if (t1.lengthSq() < .1) t1.set(1, 0, 0); t2.crossVectors(n, t1); };
  const fx = { P, D, S, put, T,
    muzzle(pos, dir, w, big = 1) {
      const heavy = w.ammo === '3006' ? 1.25 : w.ammo === 'shell' ? 1.45 : w.id === 'thompson' ? .8 : .85, k = heavy * big; for (let i = 0; i < 3; i++) { const o = i * .085 * k; put(T.FLASH, pos.x + dir.x * o, pos.y + dir.y * o, pos.z + dir.z * o, 0, 0, 0, .042 + R() * .018, (.15 - i * .03) * k, (.2 - i * .035) * k, 0xffa03c, .95, 1); }
      const n = w.auto ? 1 : 3; for (let i = 0; i < n; i++) put(T.SMOKE, pos.x, pos.y, pos.z, dir.x * (1.6 + R() * 3) + (R() - .5) * .5, dir.y * 2 + .25 + R() * .3, dir.z * (1.6 + R() * 3) + (R() - .5) * .5, .7 + R() * .8, .05 * k, (.34 + R() * .25) * k, 0xd9d4c8, .2, 0, 3.4, .25); if (w.ammo === 'shell' || R() < .3) for (let i = 0; i < 5; i++) put(T.STREAK, pos.x, pos.y, pos.z, dir.x * 14 + (R() - .5) * 6, dir.y * 14 + (R() - .5) * 6, dir.z * 14 + (R() - .5) * 6, .06 + R() * .08, .005, .003, 0xffb050, .9, 1, 4, -4, .2);
      if (far(pos) < 3600) ctx.sys.render?.addLight?.({ pos: v.copy(pos).addScaledVector(dir, .25), color: 0xffb066, intensity: 26 * k, range: 13, life: .07, glow: 0 });
    },
    tracer(a, b, w, every) { v.copy(b).sub(a); const L = v.length(); if (L < 4) return; v.divideScalar(L); const sp = (w.speed || 320) * .55, hot = every !== false; put(T.STREAK, a.x + v.x * 1.2, a.y + v.y * 1.2, a.z + v.z * 1.2, v.x * sp, v.y * sp, v.z * sp, (L - 1.2) / sp, hot ? .011 : .006, hot ? .011 : .006, hot ? 0xffd79a : 0xe8e2d4, hot ? .75 : .22, hot ? 1 : 0, 0, 0, Math.min(L * .5, w.ammo === '3006' ? 9 : 5)); },
    impact(p, n, surface, power = 1, entity = null) {
      const kind = decalFor(surface), s = surface || 'dirt', d2 = far(p); if (d2 > 90000) return; const near = d2 < 2500; const dust = DUST[s] ?? DUST[s.replace(/_.*/, '')] ?? 0x857a68; basis(n); const cone = (sp, k) => { const a = R() * 6.283, u = R() * k; v2.copy(n).addScaledVector(t1, Math.cos(a) * u).addScaledVector(t2, Math.sin(a) * u).normalize().multiplyScalar(sp); return v2; };
      if (s === 'water') { for (let i = 0; i < 9; i++) { const u = cone(2 + R() * 2.6, .4); put(T.DOT, p.x, p.y, p.z, u.x * .5, Math.abs(u.y) + 1.4, u.z * .5, .5 + R() * .3, .03, .05, 0xcfdcdc, .6, 0, .5, -9); } put(T.SMOKE, p.x, p.y + .1, p.z, 0, 1.8, 0, .5, .08, .34, 0xdde6e6, .55, 0, 2, -5); put(T.RING, p.x, p.y + .02, p.z, 0, 0, 0, 1.1, .1, .9, 0xe0e8e8, .4); return; }
      if (kind === 'glass') { ctx.sys.physics?.spawnDebris?.({ pos: p, count: near ? 6 : 3, material: 'glass', size: .035, velocity: cone(1.2, .6), life: 5 }); D.add('glass', p, n, .22, entity); return; }
      if (kind === 'metal') { for (let i = 0; i < (near ? 9 : 4); i++) { const u = cone(4 + R() * 7, 1); put(T.STREAK, p.x, p.y, p.z, u.x, u.y, u.z, .12 + R() * .3, .006, .002, 0xffc060, 1, 1, 1.5, -9, .16); } put(T.FLASH, p.x + n.x * .02, p.y + n.y * .02, p.z + n.z * .02, 0, 0, 0, .05, .09, .05, 0xffd080, .9, 1); }
      else { const nS = near ? 3 : 1; for (let i = 0; i < nS; i++) { const u = cone(1 + R() * 2, .5); put(T.SMOKE, p.x, p.y, p.z, u.x, u.y + .25, u.z, .7 + R() * .9, .05, (kind === 'dirt' ? .5 : .36) * (.7 + R() * .6) * power, dust, .5, 0, 3.2, -.25); }
        if (near) for (let i = 0; i < 6; i++) { const u = cone(2 + R() * 4, .8); put(T.DOT, p.x, p.y, p.z, u.x, u.y, u.z, .4 + R() * .5, .014 * (.5 + R()), .012, kind === 'wood' ? 0xb58c55 : dust, 1, 0, .6, -9); } if (kind === 'wood' && near) ctx.sys.physics?.spawnDebris?.({ pos: p, count: 2, material: 'wood', size: .035, velocity: cone(2, .6), life: 5 }); if (kind === 'stone' && R() < .35) for (let i = 0; i < 3; i++) { const u = cone(6, 1); put(T.STREAK, p.x, p.y, p.z, u.x, u.y, u.z, .15, .005, .002, 0xffb860, .9, 1, 2, -9, .1); } }
      if (!entity || entity.kind !== 'vehicle') D.add(kind, p, n, kind === 'dirt' ? .16 * power : kind === 'stone' || kind === 'plaster' ? .15 : .1, entity);
    },
    // Restrained: a brief dark mist, a few drops and sometimes a small mark on the ground.
    blood(p, dir, k = 1) {
      const b = bloodMode(); if (!b || far(p) > 6400) return; k *= b; for (let i = 0; i < 2; i++) put(T.SMOKE, p.x, p.y, p.z, dir.x * (.8 + R()) + (R() - .5) * .4, .15, dir.z * (.8 + R()) + (R() - .5) * .4, .34 + R() * .2, .03, .15 * k, 0x5a0f0b, .5, 0, 4, -.6); for (let i = 0; i < 5 * k; i++) put(T.DOT, p.x, p.y, p.z, dir.x * 2.2 + (R() - .5) * 1.6, .5 + R() * 1.2, dir.z * 2.2 + (R() - .5) * 1.6, .4 + R() * .2, .010, .008, 0x4c0907, .95, 0, .5, -9);
      if (R() < .5 * k) { v.set(p.x + dir.x * (.4 + R() * .7), p.y, p.z + dir.z * (.4 + R() * .7)); const G = ctx.sys.physics?.groundInfo?.(v.x, v.z, p.y); const y = G ? G.y : ctx.sys.world.heightAt(v.x, v.z); if (p.y - y < 2.4) { v.y = y; const nn = G ? G.normal : UP; D.add('blood', v.clone(), nn, .16 + R() * .16); } }
    },
    sparks(p, n = 10, sp = 6, hex = 0xffb050) { for (let i = 0; i < n; i++) put(T.STREAK, p.x, p.y, p.z, (R() - .5) * 2 * sp, R() * sp, (R() - .5) * 2 * sp, .2 + R() * .4, .008, .003, hex, 1, 1, 1, -9, .2); },
    fire(x, y, z, k = 1) { put(T.FIRE, x + (R() - .5) * .3 * k, y, z + (R() - .5) * .3 * k, (R() - .5) * .4, 1 + R() * 1.2 * k, (R() - .5) * .4, .5 + R() * .5, .24 * k, .09 * k, 0xff8420, .62, .85, .4, .6); if (R() < .28) put(T.SMOKE, x, y + .7 * k, z, (R() - .5) * .3, 1.3, (R() - .5) * .3, 2.4 + R() * 1.8, .22 * k, 1.1 * k, 0x1c1a18, .3, 0, .4, .1); if (R() < .1) put(T.STREAK, x, y + .3, z, (R() - .5) * 1.4, 1.8 + R() * 2, (R() - .5) * 1.4, .8 + R() * .7, .006, .002, 0xffa040, 1, 1, .5, .4, .05); },
    gas(x, y, z, r) { const a = R() * 6.283, d = Math.sqrt(R()) * r * .55; put(T.SMOKE, x + Math.cos(a) * d, y + .2 + R() * .5, z + Math.sin(a) * d, Math.cos(a) * .6, .12 + R() * .25, Math.sin(a) * .6, 4 + R() * 2.5, .6, 2.1 + R() * 1.1, 0xd9d8c6, .24, 0, .7, .015); },
    explosion(p, r, ground) {
      const k = clamp(r / 8, .4, 1.7), n = low ? .55 : 1; put(T.FLASH, p.x, p.y + .4, p.z, 0, 0, 0, .12, 3.2 * k, 4.6 * k, 0xffc070, 1, 1);
      for (let i = 0; i < 44 * n; i++) { const a = R() * 6.283, e = R() * 1.45, s = (3 + R() * 9) * k; put(T.FIRE, p.x + (R() - .5) * k, p.y + R() * .6 * k, p.z + (R() - .5) * k, Math.cos(a) * Math.cos(e) * s, Math.sin(e) * s * .95, Math.sin(a) * Math.cos(e) * s, .42 + R() * .55, .7 * k, (1.3 + R()) * k, 0xff8a22, .85, .7, 3.6, 1.5); }
      for (let i = 0; i < 30 * n; i++) { const a = R() * 6.283, s = (1 + R() * 3.4) * k; put(T.SMOKE, p.x + (R() - .5) * 1.4 * k, p.y + .4 + R() * 1.4 * k, p.z + (R() - .5) * 1.4 * k, Math.cos(a) * s, (1.8 + R() * 4.2) * k, Math.sin(a) * s, 3 + R() * 4.5, .9 * k, (2.6 + R() * 2.4) * k, R() < .5 ? 0x26221f : 0x4b433a, .62, 0, 1.05, .28, 0, .05 + R() * .16); }
      if (ground) for (let i = 0; i < 26 * n; i++) { const a = i / (26 * n) * 6.283, s = (7 + R() * 5) * k; put(T.SMOKE, p.x + Math.cos(a) * .6, p.y + .15, p.z + Math.sin(a) * .6, Math.cos(a) * s, .5 + R(), Math.sin(a) * s, 1.4 + R() * 1.6, .5 * k, (1.8 + R()) * k, DUST[ground] ?? 0x8a7657, .4, 0, 2.6, .1); }
      for (let i = 0; i < 46 * n; i++) { const a = R() * 6.283, s = (6 + R() * 15) * k; put(T.STREAK, p.x, p.y + .3, p.z, Math.cos(a) * s, 3 + R() * 13 * k, Math.sin(a) * s, .5 + R() * 1.1, .02, .006, 0xffa84a, 1, 1, .8, -10, .5); } for (let i = 0; i < 24 * n; i++) { const a = R() * 6.283, s = (3 + R() * 8) * k; put(T.DOT, p.x, p.y + .2, p.z, Math.cos(a) * s, 5 + R() * 9 * k, Math.sin(a) * s, 1 + R(), .05 + R() * .05, .04, 0x3b2f22, 1, 0, .3, -10); }
      ctx.sys.render?.addLight?.({ pos: v.set(p.x, p.y + 1.6, p.z), color: 0xff9a45, intensity: 420 * k, range: 34 * k, life: .75, flicker: .25 });
    },
    decal: (kind, p, n, size, e) => D.add(kind, p, n, size, e),
    update(dt) { P.update(dt); S.update(dt); }, clear() { D.clear(); },
  }; return fx;
}
