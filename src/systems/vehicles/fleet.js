import * as THREE from 'three';
import { template, lodGeometry, wheelGeometry } from './template.js';
import { bodyMaterial, bodyDepth, lodMaterial, wheelMaterial, glassMaterial, shared } from './material.js';
import { WHEELS } from './wheels.js';
import { plateSlot } from './atlas.js';
import { normals } from './builder.js';
// Draws every vehicle. Near ones get their own detailed body (1 draw + glass); the rest are instanced per model. Wheels, bullet holes,
// lamp glow and light pools are instanced across the fleet.
const m0 = new THREE.Matrix4(), m1 = new THREE.Matrix4(), m2 = new THREE.Matrix4(), v0 = new THREE.Vector3(), q0 = new THREE.Quaternion(), Y = new THREE.Vector3(0, 1, 0), ONE = new THREE.Vector3(1, 1, 1), RPI = new THREE.Matrix4().makeRotationY(Math.PI);
const DIST = { low: [30, 140], medium: [38, 180], high: [50, 230], ultra: [80, 340] };

class Pool { // growing InstancedMesh with the vehicle attributes
  constructor(scene, geo, mat, cap, o = {}) { this.scene = scene; this.src = geo; this.mat = mat; this.o = o; this.n = 0; this.make(cap); }
  make(cap) {
    const old = this.mesh, g = this.src.clone(), f = (n, s) => { const a = new THREE.InstancedBufferAttribute(new Float32Array(cap * s), s); a.setUsage(THREE.DynamicDrawUsage); g.setAttribute(n, a); return a; }; this.cap = cap; this.st = f('iState', 4); this.p1 = f('iPaint', 3); this.p2 = f('iPaint2', 3); this.p3 = f('iPaint3', 3);
    const m = this.mesh = new THREE.InstancedMesh(g, this.mat, cap); m.instanceMatrix.setUsage(THREE.DynamicDrawUsage); m.frustumCulled = false; m.castShadow = !!this.o.shadow; m.receiveShadow = true; m.count = 0; m.name = 'vehicles'; this.scene.add(m);
    if (old) { m.instanceMatrix.array.set(old.instanceMatrix.array); for (const n of ['iState', 'iPaint', 'iPaint2', 'iPaint3']) g.attributes[n].array.set(old.geometry.attributes[n].array); this.scene.remove(old); old.geometry.dispose(); old.dispose(); }
  }
  begin() { this.n = 0; }
  push(m, s, a, b, c) { if (this.n >= this.cap) { this.make(this.cap * 2); } const i = this.n++; m.toArray(this.mesh.instanceMatrix.array, i * 16); s.toArray(this.st.array, i * 4); a.toArray(this.p1.array, i * 3); b.toArray(this.p2.array, i * 3); c.toArray(this.p3.array, i * 3); }
  end() { const m = this.mesh, n = this.n; if (!n && !m.count) return; m.count = n; m.visible = n > 0; if (!n) return; for (const a of [m.instanceMatrix, this.st, this.p1, this.p2, this.p3]) { a.clearUpdateRanges(); a.addUpdateRange(0, n * a.itemSize); a.needsUpdate = true; } }
}

export class Fleet {
  constructor(ctx) {
    this.ctx = ctx; this.list = new Set(); this.lods = new Map(); this.wheels = new Map(); this.mLod = lodMaterial(); this.mWheel = wheelMaterial(); this.root = new THREE.Group(); this.root.name = 'vehicle-fleet'; ctx.scene.add(this.root); this.near = 0; this.frustum = new THREE.Frustum();
    this.holes(); this.lights();
  }
  // ---- look state ------------------------------------------------------------------
  look(v) { const d = v.data, L = v.vis, m = L.t.m; L.p1.set(d.color); const f = m.fender; if (f === 'body') L.p2.copy(L.p1); else L.p2.set(f ?? 0x0b0b0c); if (d.fenderColor != null) L.p2.set(d.fenderColor); L.p3.set(m.accent ?? 0x111111); L.pw.set(m.wheelColor ?? 0x111111); if (L.body) this.uniforms(v); }
  uniforms(v) { const U = v.vis.body.material.userData.U, L = v.vis; U.uP1.value.copy(L.p1); U.uP2.value.copy(L.p2); U.uP3.value.copy(L.p3); const s = plateSlot(v.data.plate, v.data.plateYear || 1932); U.uPlate.value.set(...s); }
  add(v) { const t = template(v.data.model); v.vis = { t, level: -1, p1: new THREE.Color(), p2: new THREE.Color(), p3: new THREE.Color(), pw: new THREE.Color(), state: new THREE.Vector4(), door: new Float32Array(4), doorT: new Float32Array(4), hood: 0, steer: 0, pane: new Float32Array(24), paneHit: [], holes: [], dents: 0, hide: 0, body: null, glass: null }; this.look(v); this.list.add(v); }
  remove(v) { this.list.delete(v); const L = v.vis; if (!L) return; this.dropDetail(v, true); v.vis = null; }
  detail(v) {
    const L = v.vis, t = L.t; if (L.body) return; const mat = bodyMaterial(), U = mat.userData.U; if (L.geo) L.body = new THREE.Mesh(L.geo, mat); else L.body = new THREE.Mesh(t.geo, mat); L.body.castShadow = L.body.receiveShadow = true; U.uState.value = L.state; L.U = U; L.partKey = -1;
    if (t.glass) { L.glass = new THREE.Mesh(t.glass, glassMaterial(U, t.info.length)); L.glass.renderOrder = 3; const G = L.G = L.glass.material.userData.G; G.uPane.value = L.pane; L.paneHit.forEach((h, i) => h && G.uHit.value[i].copy(h)); }
    v.object3D.add(L.body); if (L.glass) v.object3D.add(L.glass); this.uniforms(v); this.near++;
  }
  dropDetail(v, final) { const L = v.vis; if (L.body) { v.object3D.remove(L.body); if (L.glass) { v.object3D.remove(L.glass); L.glass.material.dispose(); } L.body.material.dispose(); L.body.customDepthMaterial?.dispose(); L.body = L.glass = L.U = L.G = null; this.near--; } if (final && L.geo) { L.geo.dispose(); L.geo = null; } }

  // ---- damage to geometry --------------------------------------------------------------
  ownGeo(v) { const L = v.vis; if (L.geo) return L.geo; const s = L.t.geo, g = new THREE.BufferGeometry(); for (const n in s.attributes) g.setAttribute(n, n === 'position' || n === 'normal' ? s.attributes[n].clone() : s.attributes[n]); g.setIndex(s.index); g.boundingSphere = s.boundingSphere.clone(); g.boundingBox = s.boundingBox.clone(); L.geo = g; if (L.body) L.body.geometry = g; return g; }
  // Push metal in around a local point. n: local direction of the push.
  dent(v, p, n, radius, depth) {
    const L = v.vis; if (L.dents > 26) return; L.dents++; const g = this.ownGeo(v), P = g.attributes.position, a = P.array, r2 = radius * radius; let any = false; const O = L.t.geo.attributes.position.array, part = g.attributes.aPart.array;
    for (let i = 0; i < a.length; i += 3) { if (part[i / 3] > 4.5 && part[i / 3] < 5.5) continue; const dx = a[i] - p.x, dy = (a[i + 1] - p.y) * 1.15, dz = a[i + 2] - p.z, d2 = dx * dx + dy * dy + dz * dz; if (d2 > r2) continue; const f = 1 - Math.sqrt(d2) / radius, s = Math.sin(a[i] * 23 + a[i + 1] * 31) * Math.cos(a[i + 2] * 27 + a[i] * 11), k = depth * f * f * (1.35 + .55 * s); a[i] += n.x * k; a[i + 1] += n.y * k - depth * f * f * .12; a[i + 2] += n.z * k;
      const ox = a[i] - O[i], oy = a[i + 1] - O[i + 1], oz = a[i + 2] - O[i + 2], l = Math.hypot(ox, oy, oz); if (l > .34) { const q = .34 / l; a[i] = O[i] + ox * q; a[i + 1] = O[i + 1] + oy * q; a[i + 2] = O[i + 2] + oz * q; } any = true; }
    if (any) { P.needsUpdate = true; normals(a, g.index.array, g.attributes.normal.array); g.attributes.normal.needsUpdate = true; }
  }
  restore(v) { const L = v.vis; if (L.geo) { if (L.body) L.body.geometry = L.t.geo; L.geo.dispose(); L.geo = null; } L.dents = 0; L.holes.length = 0; L.pane.fill(0); L.hood = 0; L.hide = 0; }
  // Nearest triangle hit in model space. Returns {t,part} or null; writes the normal to N.
  pick(v, o, d, N, geo) { const L = v.vis, g = geo || L.geo || L.t.geo, P = g.attributes.position.array, I = g.index.array, B = g.attributes.aPart?.array; let best = 1e9, hit = -1; for (let i = 0; i < I.length; i += 3) { const a = I[i] * 3, b = I[i + 1] * 3, c = I[i + 2] * 3, ax = P[a], ay = P[a + 1], az = P[a + 2], ex = P[b] - ax, ey = P[b + 1] - ay, ez = P[b + 2] - az, fx = P[c] - ax, fy = P[c + 1] - ay, fz = P[c + 2] - az, hx = d.y * fz - d.z * fy, hy = d.z * fx - d.x * fz, hz = d.x * fy - d.y * fx, det = ex * hx + ey * hy + ez * hz; if (det > -1e-9 && det < 1e-9) continue; const q = 1 / det, sx = o.x - ax, sy = o.y - ay, sz = o.z - az, u = q * (sx * hx + sy * hy + sz * hz); if (u < 0 || u > 1) continue; const kx = sy * ez - sz * ey, ky = sz * ex - sx * ez, kz = sx * ey - sy * ex, w = q * (d.x * kx + d.y * ky + d.z * kz); if (w < 0 || u + w > 1) continue; const t = q * (fx * kx + fy * ky + fz * kz); if (t > 0 && t < best) { best = t; hit = i; if (N) { N.set(ey * fz - ez * fy, ez * fx - ex * fz, ex * fy - ey * fx).normalize(); if (N.dot(d) > 0) N.negate(); } } } return hit < 0 ? null : { t: best, part: B ? B[I[hit] * 3 / 3] : 0, i: I[hit] }; }
  pane(v, i, val, u = .5, w = .5) { const L = v.vis; if (i >= 24 || L.pane[i] >= val) return false; L.pane[i] = val; const h = L.paneHit[i] || (L.paneHit[i] = new THREE.Vector2()); h.set(u, w); L.G?.uHit.value[i].copy(h); return true; }

  // ---- shared decals and light sprites ------------------------------------------------------
  holes() {
    const c = document.createElement('canvas'); c.width = c.height = 64; const x = c.getContext('2d'), g = x.createRadialGradient(32, 32, 3, 32, 32, 31); g.addColorStop(0, 'rgba(4,4,4,1)'); g.addColorStop(.30, 'rgba(8,7,6,1)'); g.addColorStop(.36, 'rgba(190,184,172,1)'); g.addColorStop(.50, 'rgba(150,143,130,.95)'); g.addColorStop(.62, 'rgba(70,62,54,.75)'); g.addColorStop(1, 'rgba(50,40,32,0)'); x.fillStyle = g; x.fillRect(0, 0, 64, 64); const t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace;
    const m = new THREE.MeshStandardMaterial({ map: t, transparent: true, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -2, polygonOffsetUnits: -2, roughness: .55, metalness: .4 }); this.holeMesh = new THREE.InstancedMesh(new THREE.PlaneGeometry(1, 1), m, 512); this.holeMesh.frustumCulled = false; this.holeMesh.count = 0; this.holeMesh.renderOrder = 2; this.holeMesh.instanceMatrix.setUsage(THREE.DynamicDrawUsage); this.root.add(this.holeMesh);
  }
  lights() {
    const glow = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, uniforms: {}, vertexShader: 'attribute vec4 iCol; varying vec2 vU; varying vec4 vC; void main(){vU=uv*2.-1.;vC=iCol;vec4 c=modelViewMatrix*instanceMatrix*vec4(0.,0.,0.,1.);float s=length(instanceMatrix[0].xyz)*(1.+min(4.,-c.z*.012));c.xy+=position.xy*s;c.z+=.12;gl_Position=projectionMatrix*c;}', fragmentShader: 'varying vec2 vU; varying vec4 vC; void main(){float r=length(vU);float a=exp(-r*r*9.)*.9+exp(-r*3.5)*.18;a*=smoothstep(1.,.6,r);gl_FragColor=vec4(vC.rgb*vC.a*a,1.);\n#include <tonemapping_fragment>\n#include <colorspace_fragment>\n}' });
    const beam = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, polygonOffset: true, polygonOffsetFactor: -4, polygonOffsetUnits: -8, vertexShader: 'attribute vec4 iCol; varying vec2 vU; varying vec4 vC; void main(){vU=uv;vC=iCol;gl_Position=projectionMatrix*modelViewMatrix*instanceMatrix*vec4(position,1.);}', fragmentShader: 'varying vec2 vU; varying vec4 vC; void main(){float z=vU.y,x=(vU.x-.5)*2.;float w=.10+z*.62;float a=exp(-pow((x-.16)/w,2.)*2.4)+exp(-pow((x+.16)/w,2.)*2.4);a*=smoothstep(0.,.10,z)*pow(1.-z,1.6)*.55*smoothstep(1.,.75,abs(x));gl_FragColor=vec4(vC.rgb*vC.a*a,1.);\n#include <tonemapping_fragment>\n#include <colorspace_fragment>\n}' });
    const mk = (g, m, n, ro) => { const a = new THREE.InstancedBufferAttribute(new Float32Array(n * 4), 4); a.setUsage(THREE.DynamicDrawUsage); g.setAttribute('iCol', a); const q = new THREE.InstancedMesh(g, m, n); q.frustumCulled = false; q.count = 0; q.renderOrder = ro; q.userData.col = a; q.instanceMatrix.setUsage(THREE.DynamicDrawUsage); this.root.add(q); return q; };
    this.glow = mk(new THREE.PlaneGeometry(2, 2), glow, 256, 6); this.beam = mk(new THREE.PlaneGeometry(9, 20, 1, 6).rotateX(-Math.PI / 2).rotateY(Math.PI).translate(0, 0, 10.2), beam, 48, 1);
    this.spots = []; const n = this.ctx.quality === 'low' ? 1 : 2; for (let i = 0; i < n; i++) { const s = new THREE.SpotLight(0xffdca8, 0, 62, .52, .75, 1.3); s.castShadow = false; this.root.add(s, s.target); this.spots.push(s); }
  }
  _spr(mesh, m, r, g, b, a) { if (mesh.n >= mesh.instanceMatrix.count) return; const i = mesh.n++; m.toArray(mesh.instanceMatrix.array, i * 16); const c = mesh.userData.col.array; c[i * 4] = r; c[i * 4 + 1] = g; c[i * 4 + 2] = b; c[i * 4 + 3] = a; }
  _end(mesh) { mesh.count = mesh.n; mesh.visible = mesh.n > 0; if (!mesh.n) return; for (const a of [mesh.instanceMatrix, mesh.userData.col]) if (a) { a.clearUpdateRanges(); a.addUpdateRange(0, mesh.n * a.itemSize); a.needsUpdate = true; } }

  wheelPool(type, q) { const k = type + q; let p = this.wheels.get(k); if (!p) this.wheels.set(k, p = new Pool(this.root, wheelGeometry(type, q), this.mWheel, 32, { shadow: true })); return p; }
  lodPool(t, l) { const k = t.id + l; let p = this.lods.get(k); if (!p) { this.lods.set(k, p = new Pool(this.root, lodGeometry(t, l), this.mLod, 8, { shadow: l === 1 })); p.begin(); } return p; }

  // World matrix of a body-local point that may sit on a moving door.
  partMatrix(v, part, out) { const L = v.vis, t = L.t; out.identity(); if (part >= 1 && part <= 4) { const d = t.doors.find(q => q.part === part); if (d) { const a = L.door[part - 1] * d.max * d.sign; out.makeTranslation(d.x, 0, d.z).multiply(m2.makeRotationY(a)).multiply(m2.makeTranslation(-d.x, 0, -d.z)); } } else if (part === 6 && L.hood) { const h = t.hood; out.makeTranslation(0, h.y, h.z0).multiply(m2.makeRotationX(-L.hood * .75)).multiply(m2.makeTranslation(0, -h.y, -h.z0)); } else if (part === 5 && t.steer) { const s = t.steer; q0.setFromAxisAngle(v0.set(...s.ax), s.direct ? L.steer : L.steer * 7); out.makeTranslation(s.x, s.y, s.z).multiply(m2.makeRotationFromQuaternion(q0)).multiply(m2.makeTranslation(-s.x, -s.y, -s.z)); } return out; }

  update(dt, night) {
    const cam = this.ctx.camera, cp = cam.position, Q = DIST[this.ctx.quality] || DIST.high; shared.uTime.value = this.ctx.elapsed; shared.uNight.value = night;
    for (const p of this.wheels.values()) p.begin(); for (const p of this.lods.values()) p.begin(); this.glow.n = this.beam.n = this.holeMesh.n = 0; this.frustum.setFromProjectionMatrix(m0.multiplyMatrices(cam.projectionMatrix, cam.matrixWorldInverse));
    let spot = 0; const pl = this.ctx.sys.player?.inVehicle; for (const s of this.spots) s.intensity = 0; if (pl?.vis) this.spot(pl, 0) && spot++;
    for (const v of this.list) {
      const L = v.vis, t = L.t, d = v.data, o = v.object3D; if (o.visible === false) continue; const dx = v.pos.x - cp.x, dy = v.pos.y - cp.y, dz = v.pos.z - cp.z, dist = Math.sqrt(dx * dx + dy * dy + dz * dz), lim = Q[0] * (L.level === 0 ? 1.12 : 1) * (t.id === 'bus' ? 1.3 : 1);
      const lv = v === pl || dist < lim ? 0 : dist < Q[1] * (L.level === 1 ? 1.06 : 1) ? 1 : 2; if (lv !== L.level) { L.level = lv; if (lv === 0) this.detail(v); else if (dist > lim * 1.6 || L.body) this.dropDetail(v); }
      const on = d.lights ? 1 : 0; L.state.set(on + (d.siren ? 1.02 : 0), d.braking ? 1 : 0, d.dirt || 0, d.burn || 0); o.updateMatrixWorld(); const W = o.matrixWorld;
      const st = v.data.body; L.steer = st?.wheels ? (st.wheels[0]?.steer ?? 0) : L.steer;
      if (lv === 0) {
        const U = L.U, A = U.uPart.value; let mv = false; for (let i = 0; i < 4; i++) { const a = L.door[i], b = L.doorT[i]; if (a !== b) { const s = dt * (b > a ? 3.4 : 4.6); L.door[i] = b > a ? Math.min(b, a + s) : Math.max(b, a - s); if (L.door[i] === 0) this.onDoorShut?.(v, i); } if (L.door[i] > 0) mv = true; }
        const key = L.door[0] + L.door[1] * 3 + L.door[2] * 7 + L.door[3] * 13 + L.hood * 29; if (key !== L.partKey) { L.partKey = key; for (const p of t.doors) this.partMatrix(v, p.part, A[p.part]); this.partMatrix(v, 6, A[6]); if ((mv || L.hood) && !L.body.customDepthMaterial) L.body.customDepthMaterial = bodyDepth(U); }
        if (t.steer) this.partMatrix(v, 5, A[5]); U.uLamps.value.set(d.lampL === false ? 0 : 1, d.lampR === false ? 0 : 1, 1, 1); if (L.G) L.G.uGD.value = (d.dirt || 0) * .55 + (d.burn || 0);
        this.wheelsOf(v, W, dist > 17 ? 1 : 2);
        if (L.holes.length) for (const h of L.holes) { if (this.holeMesh.n >= 512) break; m0.copy(W); if (h.part) m0.multiply(this.partMatrix(v, h.part, m1)); m0.multiply(h.m); m0.toArray(this.holeMesh.instanceMatrix.array, this.holeMesh.n++ * 16); }
      } else if (dist < 1500) { if (lv === 2 || dist > 90) { v0.set(v.pos.x, v.pos.y + 1, v.pos.z); this._s = this._s || new THREE.Sphere(); this._s.center.copy(v0); this._s.radius = lv === 1 ? 14 : 5; if (!this.frustum.intersectsSphere(this._s)) continue; } this.lodPool(t, lv).push(W, L.state, L.p1, L.p2, L.pw); }
      if (on && (d.burn || 0) < .4 && dist < 900) this.lamps(v, W, dist, night, v === pl);
      if (on && v !== pl && spot < this.spots.length && dist < 45 && night > .3 && this.spot(v, spot)) spot++;
    }
    for (const p of this.wheels.values()) p.end(); for (const p of this.lods.values()) p.end(); this._end(this.glow); this._end(this.beam); this._end(this.holeMesh);
  }
  spot(v, i) { const d = v.data, s = this.spots[i], n = shared.uNight.value; if (!s || !d.lights || (d.burn || 0) > .4 || (d.lampL === false && d.lampR === false)) return false; const h = v.vis.t.headlights[0]; v.object3D.updateMatrixWorld(); s.position.set(0, h[1] + .1, h[2] - .1).applyMatrix4(v.object3D.matrixWorld); s.target.position.set(0, h[1] - .9, h[2] + 12).applyMatrix4(v.object3D.matrixWorld); s.intensity = 48 * (.12 + .88 * n) * (d.lampL === false || d.lampR === false ? .5 : 1); return true; }
  lamps(v, W, dist, night, mine) {
    const t = v.vis.t, d = v.data, k = .15 + .85 * night; t.headlights.forEach((h, i) => { if ((i ? d.lampR : d.lampL) === false) return; v0.set(h[0], h[1], h[2] + .04).applyMatrix4(W); const vx = this.ctx.camera.position.x - v0.x, vz = this.ctx.camera.position.z - v0.z, l = Math.hypot(vx, vz) || 1, f = Math.max(0, (vx * W.elements[8] + vz * W.elements[10]) / l); if (f < .02) return; m0.makeScale(.26 + .30 * f * f, .3, .3).setPosition(v0); this._spr(this.glow, m0, 1, .78, .46, (.10 + 1.0 * f ** 4) * k); });
    for (const tl of t.tails) { v0.set(tl[0], tl[1], tl[2] - .03).applyMatrix4(W); m0.makeScale(.16, .16, .16).setPosition(v0); this._spr(this.glow, m0, 1, .06, .02, (d.braking ? .8 : .16) * k); }
    if (night > .25 && dist < 260 && this.ctx.quality !== 'potato') { m0.copy(W); m0.multiply(m1.makeTranslation(0, .06, t.dims.zMax)); this._spr(this.beam, m0, 1, .80, .50, (mine ? .015 : .075) * night); }
  }
  wheelsOf(v, W, q) {
    const L = v.vis, t = L.t, B = v.data.body?.wheels, d = v.data;
    for (let i = 0; i < t.wheels.length; i++) { if (L.hide >> i & 1) continue; const w = t.wheels[i], bi = w.dual ? (w.side > 0 ? 2 : 3) : i, b = B && B[bi], type = w.type || t.wheelType, S = WHEELS[type], flat = d.tyres && d.tyres[bi] < 1; m0.makeTranslation(w.x, (b?.hubY ?? w.y) - (flat && !b?.flat ? .06 : 0), w.z); if (w.front) m0.multiply(m1.makeRotationY(b?.steer ?? L.steer)); m0.multiply(m1.makeRotationX(b?.spin ?? 0)); if (w.side < 0) m0.multiply(RPI); const f = flat ? 1.22 : 1; m0.multiply(m1.makeScale((type === 'lug' ? 1 : t.tw / S.w) * f, w.r / S.r * (flat ? .95 : 1), w.r / S.r * (flat ? .95 : 1))); m1.multiplyMatrices(W, m0); this.wheelPool(type, q).push(m1, L.state, L.pw, L.p2, L.p3); }
    for (const s of t.spares) { if (L.hide >> 8 & 1) break; const S = WHEELS[t.wheelType]; m0.makeTranslation(s.x, s.y, s.z); if (s.rear) m0.multiply(m1.makeRotationX(s.rx || 0)).multiply(m1.makeRotationY(Math.PI / 2)); else if (s.side < 0) m0.multiply(RPI); m0.multiply(m1.makeScale(t.tw / S.w, t.wr / S.r, t.wr / S.r)); m1.multiplyMatrices(W, m0); this.wheelPool(t.wheelType, q).push(m1, L.state, L.pw, L.p2, L.p3); }
  }
}
