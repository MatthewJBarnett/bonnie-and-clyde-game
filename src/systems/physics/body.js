// Rigid body with raycast-suspension wheels. Local frame = model space: +z forward, +x left, +y up, origin on the ground at rest.
import * as THREE from 'three';
import { noise2 } from '../../core/rng.js';
import { Manifold, makeObb, boxBox, boxCylinder, boxTriangle } from './contacts.js';
import { MESH, CYL } from './statics.js';
import { surf } from './surfaces.js';
const G = 9.81, clamp = (v, a, b) => v < a ? a : v > b ? b : v, REDLINE = 385, EFF = .88;
const M = new Manifold(), OB = makeObb(), CAND = [], NEAR = [], F = { shape: null, nx: 0, ny: 1, nz: 0 }, TRI = new Int32Array(4096), T3 = new Float64Array(3);
const v3 = (o, d = 0) => ({ x: o?.x ?? d, y: o?.y ?? d, z: o?.z ?? d });

export class Body {
  constructor(P, o) {
    this.P = P; const e = this.entity = o.entity; this.mass = Math.max(1, o.mass || 1200); this.im = 1 / this.mass;
    const h = this.half = v3(o.halfExtents, .5); this.vehicle = !!(o.wheels && o.wheels.length); this.autoStep = o.autoStep ?? !this.vehicle;
    this.clearance = o.clearance ?? (this.vehicle ? .28 : 0); this.comY = o.comHeight ?? (this.vehicle ? Math.min(.62, this.clearance + h.y * .55) : h.y); this.comZ = o.comZ || 0; this.boxY = this.clearance + h.y - this.comY; this.boxZ = -this.comZ;
    const f = this.mass / 3, hx = Math.max(h.x, .3), hz = h.z, hy = h.y; this.ii = [1 / (f * (hy * hy + hz * hz)), 1 / (f * (hx * hx + hz * hz) * (this.vehicle ? .95 : 1)), 1 / (f * (hx * hx + hy * hy) * (this.vehicle ? 1.15 : 1))];
    this.radius = Math.hypot(h.x, h.y, h.z) + .3;
    const top = this.clearance + h.y * 2;
    this.hull = (o.hull || o.shapes || (this.vehicle && h.x > .5 ? [
      { pos: { x: 0, y: this.clearance + h.y * .55, z: 0 }, half: { x: h.x, y: h.y * .55, z: h.z }, part: 'body' },
      { pos: { x: 0, y: this.clearance + h.y * 1.54, z: -h.z * .22 }, half: { x: h.x * .86, y: h.y * .46, z: h.z * .56 }, part: 'cabin' }] : [{ pos: { x: 0, y: this.clearance + h.y, z: 0 }, half: h, part: 'body' }])).map(b => ({ pos: v3(b.pos), half: v3(b.half), part: b.part || 'body' }));
    this.top = top;
    this.pos = new THREE.Vector3(); this.quat = new THREE.Quaternion(); this.vel = new THREE.Vector3(); this.angVel = new THREE.Vector3(); this.up = new THREE.Vector3(0, 1, 0); this.forward = new THREE.Vector3(0, 0, 1); this.origin = new THREE.Vector3();
    this.A = makeObb(); this.A.h.set([h.x, h.y, h.z]); this.R = this.A.a; // rows: left, up, forward
    this.controls = { throttle: 0, steer: 0, brake: 0, handbrake: 0 };
    this.speed = 0; this.forwardSpeed = 0; this.onGround = false; this.contacts = 0; this.steer = 0; this.wake = () => { this.asleep = false; this.still = 0; }; this.asleep = false; this.still = 0; this.airTime = 0; this.submerged = 0; this.scrape = 0; this.underground = false;
    this.grip = o.grip ?? 1; const br = o.brake ?? 7; this.brakeForce = (br > 30 ? br : br * this.mass); this.maxSteer = o.maxSteer ?? .62; this.powerScale = 1; this.engineOn = true; this.gear = 1; this.rpm01 = 0; this.load01 = 0; this.shiftT = 0; this.toppled = 0; this.seen = [null, null, null, null]; this.seenT = [0, 0, 0, 0]; this.seenI = 0; this.time = 0; this.events = [];
    const eng = o.engine || {}; this.topSpeed = eng.topSpeed || 28; this.gears = o.gears || [2.9, 1.65, 1];
    this.setupWheels(o); const r = this.driveR; this.ratio = REDLINE * r / (this.topSpeed * 1.1); let tq = eng.torque ?? 150; if (tq > 900) tq /= this.ratio * this.gears[0] * EFF; this.torque = tq * 1.5;
    const Ft = this.torque * this.curve(1 / 1.1) * this.ratio * EFF / r; this.drag = o.drag ?? Math.max(.12, (Ft - .013 * this.mass * G) / (this.topSpeed * this.topSpeed));
    const obj = e.object3D, q = obj?.quaternion; this.setPose(e.pos, e.heading || 0); if (q && o.keepRotation) this.quat.copy(q);
    P.bodies.add(this); P.bodyOf.set(e, this);
  }
  curve(r) { return r > 1.04 ? 0 : 1 - 1.15 * (r - .5) * (r - .5); }
  setupWheels(o) {
    const src = o.wheels || [], hz = Math.PI * 2 * (o.frequency ?? 1.45); this.k = hz * hz; this.defl = G / this.k; this.bump = o.bump ?? .15; let zf = 0, zr = 0, nf = 0, nr = 0, rr = 0, rn = 0;
    this.wheels = src.map((w, i) => { const front = w.front ?? w.z > this.comZ; if (front) { zf += w.z - this.comZ; nf++; } else { zr += this.comZ - w.z; nr++; }
      return { x: w.x, z: w.z, radius: w.radius || .38, front, drive: w.drive ?? !front, steers: w.steer ?? front, index: i, spin: 0, spinVel: 0, steer: 0, compression: 0, hubY: w.radius || .38, contact: false, slip: 0, load: 0, surface: 'dirt', grip: 1, flat: false, mi: 0, pos: new THREE.Vector3(), gx: 0, gy: 0, gz: 0, nx: 0, ny: 1, nz: 0, d: 0, floor: null, S: surf('dirt'), sx: 1e9, sz: 0, h: 0, slideX: 0, slideZ: 0, slideV: 0 }; });
    if (nf) zf /= nf; if (nr) zr /= nr; const W = nf && nr ? zf + zr : 1; this.wheelbase = nf && nr ? W : 2;
    for (const w of this.wheels) { w.mi = this.mass * (nf && nr ? (w.front ? zr / W / nf : zf / W / nr) : 1 / src.length); if (w.drive) { rr += w.radius; rn++; } }
    if (!rn) for (const w of this.wheels) { w.drive = true; rr += w.radius; rn++; } this.driveN = rn || 1; this.driveR = rn ? rr / rn : .38;
    this.bike = this.vehicle && this.wheels.every(w => Math.abs(w.x) < .2);
  }
  setPose(pos, heading) {
    const W = this.P.world, h = heading ?? this.entity.heading ?? 0; this.quat.setFromAxisAngle(this.up.set(0, 1, 0), h); this.axes();
    if (this.vehicle && W && Math.abs(pos.y - W.heightAt(pos.x, pos.z)) < .6) { const n = W.normalAt(pos.x, pos.z); if (n && n.y > .6) { const q = Q.setFromUnitVectors(this.up.set(0, 1, 0), V.copy(n).normalize()); this.quat.premultiply(q); this.axes(); } }
    this.origin.copy(pos); const R = this.R; this.pos.set(pos.x + R[3] * this.comY + R[6] * this.comZ, pos.y + R[4] * this.comY + R[7] * this.comZ, pos.z + R[5] * this.comY + R[8] * this.comZ);
    this.vel.set(0, 0, 0); this.angVel.set(0, 0, 0); this.steer = 0; this.toppled = 0; this.airTime = 0; this.gear = 1; this.still = 0; this.asleep = false; for (const w of this.wheels) { w.sx = 1e9; w.slip = 0; w.spinVel = 0; } this.write(0);
  }
  setUpright() { this.setPose(V2.set(this.origin.x, this.P.floorAt(this.pos.x, this.pos.z, this.pos.y + 1), this.origin.z), Math.atan2(this.R[6], this.R[8])); }
  get flipped() { return this.R[4] < .35; }
  axes() { const q = this.quat, x = q.x, y = q.y, z = q.z, w = q.w, R = this.R; R[0] = 1 - 2 * (y * y + z * z); R[1] = 2 * (x * y + w * z); R[2] = 2 * (x * z - w * y); R[3] = 2 * (x * y - w * z); R[4] = 1 - 2 * (x * x + z * z); R[5] = 2 * (y * z + w * x); R[6] = 2 * (x * z + w * y); R[7] = 2 * (y * z - w * x); R[8] = 1 - 2 * (x * x + y * y); }
  boxPose() { const R = this.R, p = this.A.p; p[0] = this.pos.x + R[3] * this.boxY + R[6] * this.boxZ; p[1] = this.pos.y + R[4] * this.boxY + R[7] * this.boxZ; p[2] = this.pos.z + R[5] * this.boxY + R[8] * this.boxZ; }
  localPoint(w, out = new THREE.Vector3()) { const R = this.R, x = w.x - this.origin.x, y = w.y - this.origin.y, z = w.z - this.origin.z; return out.set(R[0] * x + R[1] * y + R[2] * z, R[3] * x + R[4] * y + R[5] * z, R[6] * x + R[7] * y + R[8] * z); }
  worldPoint(l, out = new THREE.Vector3()) { const R = this.R, o = this.origin, x = l.x, y = l.y, z = l.z; return out.set(o.x + R[0] * x + R[3] * y + R[6] * z, o.y + R[1] * x + R[4] * y + R[7] * z, o.z + R[2] * x + R[5] * y + R[8] * z); }
  invI(x, y, z) { const R = this.R, I = this.ii, a = (R[0] * x + R[1] * y + R[2] * z) * I[0], b = (R[3] * x + R[4] * y + R[5] * z) * I[1], c = (R[6] * x + R[7] * y + R[8] * z) * I[2]; T3[0] = R[0] * a + R[3] * b + R[6] * c; T3[1] = R[1] * a + R[4] * b + R[7] * c; T3[2] = R[2] * a + R[5] * b + R[8] * c; }
  kick(ix, iy, iz, px, py, pz) { // impulse at a world point
    const v = this.vel, w = this.angVel, m = this.im, rx = px - this.pos.x, ry = py - this.pos.y, rz = pz - this.pos.z; v.x += ix * m; v.y += iy * m; v.z += iz * m;
    this.invI(ry * iz - rz * iy, rz * ix - rx * iz, rx * iy - ry * ix); w.x += T3[0]; w.y += T3[1]; w.z += T3[2];
  }
  applyImpulse(vec, point) { this.wake(); const p = point || this.pos; this.kick(vec.x, vec.y, vec.z, p.x, p.y, p.z); }
  effMass(rx, ry, rz, nx, ny, nz) { const x = ry * nz - rz * ny, y = rz * nx - rx * nz, z = rx * ny - ry * nx; this.invI(x, y, z); return this.im + T3[0] * x + T3[1] * y + T3[2] * z; }

  step(dt) {
    if (this.dead || !(dt > 0)) return; const c = this.controls, P = this.P; this.time += dt;
    if (!(Number.isFinite(this.pos.x + this.pos.y + this.pos.z + this.vel.x + this.vel.y + this.vel.z + this.angVel.x + this.angVel.y + this.angVel.z))) { this.setPose(this.good || this.entity.pos, this.goodH || 0); }
    const active = Math.abs(c.throttle) > .02 && this.engineOn || (Math.abs(c.steer) > .02 && this.vehicle && Math.abs(this.steer + c.steer * this.maxSteer) > .3);
    if (this.asleep) { if (!active) { this.scrape = 0; this.speed = this.forwardSpeed = 0; for (const w of this.wheels) w.slip = 0; this.engine(0, dt); return; } this.wake(); }
    dt = Math.min(dt, .1); const cam = P.camera, D2 = cam ? (cam.x - this.pos.x) ** 2 + (cam.z - this.pos.z) ** 2 : 0, hmax = D2 > 62500 ? 1 / 40 : D2 > 14400 ? 1 / 70 : 1 / 118, n = Math.max(1, Math.ceil(dt / hmax)), h = dt / n;
    // buried (spawned before the terrain was right, or shoved under it): surface again unless this is a tunnel or cellar
    const th = P.world ? P.world.heightAt(this.pos.x, this.pos.z) : -1e9; if (this.origin.y < th - 1.3 && P.floorAt(this.pos.x, this.pos.z, this.origin.y + .6) >= th) { const vx = this.vel.x, vz = this.vel.z; this.setPose(V2.set(this.origin.x, th, this.origin.z), this.entity.heading); this.vel.set(vx, 0, vz); }
    // candidates once per step, in the swept bounds
    const r = this.radius + .4, p = this.pos, v = this.vel, ex = v.x * dt * 1.2, ey = v.y * dt * 1.2, ez = v.z * dt * 1.2;
    this.nc = P.statics.gather(p.x - r + Math.min(0, ex), p.y - r + Math.min(0, ey) - .3, p.z - r + Math.min(0, ez), p.x + r + Math.max(0, ex), p.y + r + Math.max(0, ey), p.z + r + Math.max(0, ez), CAND);
    this.nn = 0; if (P.bodies.size > 1) for (const b of P.bodies) { if (b === this || b.dead) continue; const q = r + b.radius + Math.abs(ex) + Math.abs(ez), x = b.pos.x - p.x, z = b.pos.z - p.z; if (x * x + z * z < q * q && Math.abs(b.pos.y - p.y) < q) NEAR[this.nn++] = b; }
    const wy = P.world?.waterAt?.(p.x, p.z); this.waterY = wy ?? -Infinity;
    this.sub = clamp((this.waterY - this.origin.y - .1) / (this.half.y * 1.5 + this.clearance), 0, 1); this.submerged = this.sub;
    this.gripEnv = (P.gripMultiplier() ?? 1) * this.grip; this.scrape *= Math.exp(-6 * dt); const wasAir = this.airTime, vy0 = v.y;
    this.inputs(dt);
    for (let i = 0; i < n && !this.dead; i++) this.sub1(h);
    if (this.dead) return;
    if (this.vehicle) { if (!this.onGround && this.sub < .3) this.airTime += dt; else { if (wasAir > .35) this.events.push({ t: 'vehicle:land', vehicle: this.entity, speed: Math.abs(vy0), airTime: wasAir }); this.airTime = 0; } }
    // sleep
    const lin = v.lengthSq(), ang = this.angVel.lengthSq(); if (lin < .004 && ang < .004 && !active && (this.onGround || this.contacts)) { this.still += dt; if (this.still > .6) { this.asleep = true; v.set(0, 0, 0); this.angVel.set(0, 0, 0); } } else this.still = 0;
    this.write(dt); if (this.vehicle || lin > 1) P.dynamics.runOver(this, dt);
    if (this.origin.y > -200) { (this.good ||= new THREE.Vector3()).copy(this.origin); this.goodH = this.entity.heading; } else { this.good.y = P.floorAt(p.x, p.z, 1e4); this.setPose(this.good, this.goodH); }
    if (this.events.length) { const ev = this.events; this.events = []; for (const q of ev) { const t = q.t; delete q.t; P.bus?.emit(t, q); } }
  }
  engine(throttle, dt) { // smooth rpm/load for audio even while asleep
    const w = Math.abs(this.driveSpeed || 0), gr = this.gears[Math.max(0, Math.abs(this.gear) - 1)] ?? 1; let t = this.engineOn ? clamp(w * this.ratio * gr / REDLINE, 0, 1.08) : 0; const a = Math.abs(throttle);
    if (this.engineOn) t = Math.max(t, .13 + .3 * a * (w < 12 ? 1 : 0)); if (this.shiftT > 0) t *= .75; this.rpm01 += (t - this.rpm01) * Math.min(1, dt * 9); this.load01 += ((this.engineOn ? a : 0) - this.load01) * Math.min(1, dt * 10); return t;
  }
  inputs(dt) {
    if (!this.vehicle) return; const c = this.controls, R = this.R, v = this.vel, vf = v.x * R[6] + v.y * R[7] + v.z * R[8], vl = v.x * R[0] + v.y * R[1] + v.z * R[2]; let th = clamp(+c.throttle || 0, -1, 1), br = clamp(+c.brake || 0, 0, 1); this.hb = clamp(+c.handbrake || 0, 0, 1);
    if (th < 0 && vf > .8) { br = Math.max(br, -th); th = 0; } else if (th > 0 && vf < -.8) { br = Math.max(br, th); th = 0; }
    if (!this.engineOn || this.sub > .55) th = 0; this.hold = !th && Math.abs(vf) < .5 && Math.abs(vl) < .6 && !this.toppled; if (this.hold) br = Math.max(br, .6);
    this.br = br; const sp = Math.abs(vf);
    // automatic box with a real shift pause
    this.shiftT = Math.max(0, this.shiftT - dt); if (th < 0) this.gear = -1; else if (this.gear < 1) this.gear = 1;
    if (this.gear > 0 && this.shiftT === 0) { const rpm = g => sp / this.driveR * this.ratio * this.gears[g - 1] / REDLINE; if (this.gear < this.gears.length && rpm(this.gear) > (th > .8 ? .93 : .7) && this.onGround) { this.gear++; this.shiftT = .24; } else if (this.gear > 1 && rpm(this.gear - 1) < (th > .8 ? .72 : .48)) { this.gear--; this.shiftT = .12; } }
    this.driveSpeed = vf / this.driveR; this.engine(th, dt); const g = this.gears[Math.max(0, Math.abs(this.gear) - 1)] ?? 1, r = clamp(sp / this.driveR * this.ratio * g / REDLINE, 0, 1.2);
    this.fd = this.shiftT > 0 ? 0 : th * this.torque * this.powerScale * this.curve(Math.max(r, .3)) * this.ratio * g * EFF / this.driveR; if (sp > this.topSpeed * 1.04 || (this.gear < 0 && sp > 8)) this.fd = 0;
    this.fe = th ? 0 : Math.min(.55 * this.mass * Math.min(g, 1.6), sp * this.mass * .5); // engine braking
    // steering: heavy at speed, never past the useful slip angle, with a little natural counter-steer
    let gs = .8; for (const w of this.wheels) if (w.front) { gs = w.S.grip; break; } const lim = Math.min(this.maxSteer, Math.atan(this.wheelbase * gs * this.gripEnv * 8.6 / Math.max(1, vf * vf)) + (this.bike ? .05 : .13)), beta = sp > 4 && vf > 0 ? clamp(Math.atan2(vl, vf), -1, 1) : 0;
    const tgt = clamp(-clamp(+c.steer || 0, -1, 1) * lim + (Math.abs(beta) > .06 ? beta * .62 : 0), -this.maxSteer, this.maxSteer), rate = (Math.abs(tgt) < Math.abs(this.steer) || tgt * this.steer < 0 ? 4.4 : 2.7) / (1 + sp * .03) * (.45 + Math.abs(tgt - this.steer)) * 1.6; this.steer += clamp(tgt - this.steer, -rate * dt, rate * dt);
  }
  sub1(h) {
    const v = this.vel, w = this.angVel, R = this.R, p = this.pos; v.y -= G * h;
    if (this.sub > 0) { v.y += G * h * this.sub * .82; const k = Math.exp(-h * this.sub * 2.2); v.multiplyScalar(k); w.multiplyScalar(k); }
    const s = Math.sqrt(v.x * v.x + v.y * v.y + v.z * v.z); if (this.vehicle && s > .1) { const k = Math.max(0, 1 - this.drag * s * this.im * h); v.multiplyScalar(k); }
    let ground = 0; if (this.vehicle) { const ws = this.wheels, m = ws.length; this.flip = !this.flip; for (let i = 0; i < m; i++) ground += this.wheel(ws[this.flip ? i : m - 1 - i], h); /* alternate the order: sequential impulses must not favour a side */ if (this.bike) this.balance(h, ground); } this.onGround = ground > 0;
    w.multiplyScalar(Math.exp(-h * (ground ? .25 : .5))); if (ground && !this.hb) { const k = 1 - Math.min(1, h * .9), u = this.up, d = w.x * u.x + w.y * u.y + w.z * u.z; w.addScaledVector(u, d * (k - 1)); }
    this.collide(); if (this.dead) return;
    const sm = v.length(); if (sm > 75) v.multiplyScalar(75 / sm); const am = w.length(); if (am > 9) w.multiplyScalar(9 / am);
    p.addScaledVector(v, h); for (let i = 0; i < M.n; i++) { const c = M.list[i], d = Math.max(0, c.depth - .012); if (d > 0) { const k = Math.min(.25, d * .45) * c.share; p.x += c.nx * k; p.y += c.ny * k; p.z += c.nz * k; } }
    const q = this.quat, hx = w.x * h * .5, hy = w.y * h * .5, hz = w.z * h * .5, x = q.x, y = q.y, z = q.z, W = q.w; q.x += hx * W + hy * z - hz * y; q.y += hy * W + hz * x - hx * z; q.z += hz * W + hx * y - hy * x; q.w += -hx * x - hy * y - hz * z; q.normalize();
    this.axes(); this.up.set(R[3], R[4], R[5]); this.forward.set(R[6], R[7], R[8]);
  }
  wheel(w, h) {
    const P = this.P, R = this.R, W = P.world, p = this.pos, ux = R[3], uy = R[4], uz = R[5], lz = w.z - this.comZ, qx = p.x + R[0] * w.x - ux * this.comY + R[6] * lz, qy = p.y + R[1] * w.x - uy * this.comY + R[7] * lz, qz = p.z + R[2] * w.x - uz * this.comY + R[8] * lz;
    w.contact = false; w.load = 0; if (uy < .2) { this.airWheel(w, h); return 0; }
    const mx = qx - w.sx, mz = qz - w.sz; if (mx * mx + mz * mz > .16) { w.sx = qx; w.sz = qz; w.h = W.heightAt(qx, qz); const n = W.normalAt(qx, qz); w.tnx = n.x; w.tny = n.y; w.tnz = n.z; w.tsurf = W.surfaceAt(qx, qz); }
    let gy = w.h - ((qx - w.sx) * w.tnx + (qz - w.sz) * w.tnz) / w.tny, nx = w.tnx, ny = w.tny, nz = w.tnz, sf = w.tsurf, fl = null;
    if (this.nc) { const y = P.statics.floorIn(CAND, this.nc, qx, qz, .08, qy + Math.min(.45, w.radius), qy - this.defl - .3, F); if (F.shape && (y > gy || gy - qy > 1.2)) { gy = y; nx = F.nx; ny = F.ny; nz = F.nz; fl = F.shape; sf = fl.surface || 'concrete'; } }
    if (gy - qy > 1.2) { this.airWheel(w, h); return 0; }
    if (this.waterY > gy + .06) sf = 'water'; const S = w.S = surf(sf); w.surface = sf;
    if (S.rough && this.speed > 2) gy += (noise2(qx * 1.7, qz * 1.7, 7) - .5) * S.rough * 2 * Math.min(1, this.speed / 9);
    const flat = w.flat ? .07 : 0, un = ux * nx + uy * ny + uz * nz; if (un < .3) { this.airWheel(w, h); return 0; }
    const d = (qy - gy) * ny / un + flat, x = this.defl - d; w.d = d; if (x <= 0) { this.airWheel(w, h); return 0; }
    const cx = qx - ux * d, cy = gy, cz = qz - uz * d, rx = cx - p.x, ry = cy - p.y, rz = cz - p.z, v = this.vel, a = this.angVel; let vx = v.x + a.y * rz - a.z * ry, vy = v.y + a.z * rx - a.x * rz, vz = v.z + a.x * ry - a.y * rx;
    if (fl && P.statics.moving(fl)) { vx -= fl.vx + fl.w * (cz - fl.cz); vy -= fl.vy; vz -= fl.vz - fl.w * (cx - fl.cx); }
    const vn = vx * nx + vy * ny + vz * nz, wk = Math.sqrt(this.k), over = Math.max(0, x - this.defl - this.bump); let N = w.mi * (this.k * x + this.k * 7 * over - vn * wk * (vn < 0 ? .62 : .8)); N = clamp(N, 0, w.mi * G * 7);
    w.contact = true; w.compression = clamp(x / (this.defl + this.bump), 0, 1); w.hubY = w.radius - Math.max(d, -this.bump - .04); w.load = N; w.pos.set(cx, cy, cz);
    // wheel frame on the contact plane
    const st = w.steers ? this.steer * (w.z < this.comZ ? -1 : 1) : 0; w.steer = st; const cs = Math.cos(st), sn = Math.sin(st); let fx = R[6] * cs + R[0] * sn, fy = R[7] * cs + R[1] * sn, fz = R[8] * cs + R[2] * sn; const fn = fx * nx + fy * ny + fz * nz; fx -= nx * fn; fy -= ny * fn; fz -= nz * fn; const l = 1 / (Math.sqrt(fx * fx + fy * fy + fz * fz) || 1); fx *= l; fy *= l; fz *= l;
    const sx = ny * fz - nz * fy, sy = nz * fx - nx * fz, sz = nx * fy - ny * fx, vf = vx * fx + vy * fy + vz * fz, vs = vx * sx + vy * sy + vz * sz, av = Math.abs(vf), as = Math.abs(vs);
    const lock = this.hb > .1 && !w.front && this.hb, Fm = Math.max(0, N * S.grip * this.gripEnv * w.grip * (w.flat ? .55 : 1) * (w.front ? .97 : 1.05) * 1.02), lim = w.mi * .92 / h;
    let fd = 0, brk = this.br * this.brakeForce * w.mi * this.im * (w.front ? 1.12 : .88) + (w.drive ? this.fe / this.driveN : 0) + S.roll * N * Math.min(1, av * 2) * (w.flat ? 3 : 1), slipF = 0;
    if (w.drive && this.fd) { fd = this.fd / this.driveN; const cap = Fm * (this.hb ? 1.4 : .93); if (Math.abs(fd) > cap) { slipF = Math.min(1, Math.abs(fd) / cap - 1); fd = Math.sign(fd) * cap; } }
    if (lock) { brk = Fm * 1.5 * lock; fd *= 1 - lock * .8; } else if (this.hold) brk = Math.max(brk, Fm * .8);
    let Fl = fd - Math.sign(vf) * Math.min(brk, av * lim), locked = brk > Fm * .98 && av > 1;
    const al = Math.atan2(as, av + .3) / S.peak, cv = al < 1 ? al * (1.5 - .5 * al * al) : Math.max(.8, 1 - .09 * (al - 1)); let Fs = -Math.sign(vs) * Math.min(as * lim, Fm * cv * (lock ? 1 - .42 * lock : 1)); if (av < 2 && as < 2) Fs = -clamp(vs * lim, -Fm, Fm);
    const mag = Math.sqrt(Fl * Fl + Fs * Fs); if (mag > Fm && mag > 0) { const k = Fm / mag; if (locked && !lock) Fs *= .75; Fl *= k; Fs *= k; }
    const tot = Math.sqrt(vf * vf + vs * vs); w.slip = clamp(Math.max((al - 1) * .45 * Math.min(1, as / 2.5), locked ? Math.min(1, av / 6) : 0, slipF * (this.speed < 14 ? .9 : .5)), 0, 1); w.slideV = tot; w.slideX = vx; w.slideZ = vz;
    this.kick(nx * N * h, ny * N * h, nz * N * h, cx, cy, cz); // suspension
    const kl = this.comY * .3, ks = this.comY * (this.bike ? .9 : .4); this.kick(fx * Fl * h, fy * Fl * h, fz * Fl * h, cx + ux * kl, cy + uy * kl, cz + uz * kl); /* raised pitch and roll centres */ this.kick(sx * Fs * h, sy * Fs * h, sz * Fs * h, cx + ux * ks, cy + uy * ks, cz + uz * ks);
    if (w.flat && av > 3) this.angVel.y += (w.x > 0 ? 1 : -1) * .5 * h * (w.front ? 1 : .4);
    w.spinVel = locked || (lock && lock > .5) ? w.spinVel * Math.exp(-25 * h) : vf / w.radius + Math.sign(this.fd || 1) * slipF * 22; w.spin = (w.spin + w.spinVel * h) % (Math.PI * 200); return 1;
  }
  airWheel(w, h) { w.slip = 0; w.compression = Math.max(0, w.compression - h * 6); w.hubY += (w.radius - this.defl - w.hubY) * Math.min(1, h * 14); const t = w.drive && this.fd ? Math.sign(this.fd) * 70 : 0; w.spinVel += (t - w.spinVel) * Math.min(1, h * (t ? 2 : .4)); if (this.hb && !w.front) w.spinVel *= .9; w.spin = (w.spin + w.spinVel * h) % (Math.PI * 200); w.steer = w.steers ? this.steer * (w.z < this.comZ ? -1 : 1) : 0; }
  balance(h, ground) { // motorcycles: servo the lean unless knocked over
    if (this.toppled > 0) { this.toppled -= h; if (this.toppled <= 0) { if (this.speed > 1.5 || !this.rider) this.toppled = .3; else this.toppled = 0; } if (this.toppled > 0) return; }
    const R = this.R, w = this.angVel, yaw = w.y, vf = this.vel.x * R[6] + this.vel.z * R[8];
    const roll = Math.atan2(R[1], R[4]), tgt = Math.abs(vf) < 1.2 && this.hold ? .14 : -clamp(Math.atan(vf * yaw / G), -.75, .75);
    const wf = w.x * R[6] + w.y * R[7] + w.z * R[8], want = clamp((tgt - roll) * 9, -5, 5), k = Math.min(1, h * (ground ? 22 : 5)) * (want - wf); w.x += R[6] * k; w.y += R[7] * k; w.z += R[8] * k;
  }
  get rider() { return this.entity.data?.driver || Math.abs(this.controls.throttle) > .05; }

  collide() {
    M.clear(); this.contacts = 0; const P = this.P, W = P.world, A = this.A, R = this.R, S = P.statics, hx = this.half.x, hy = this.half.y, hz = this.half.z; this.boxPose(); const px = A.p[0], py = A.p[1], pz = A.p[2];
    // terrain against corners (roof corners pulled in: cars are not bricks)
    const ex = Math.abs(R[0]) * hx + Math.abs(R[3]) * hy + Math.abs(R[6]) * hz, ey = Math.abs(R[1]) * hx + Math.abs(R[4]) * hy + Math.abs(R[7]) * hz, ez = Math.abs(R[2]) * hx + Math.abs(R[5]) * hy + Math.abs(R[8]) * hz, x0 = px - ex, x1 = px + ex, y0 = py - ey, y1 = py + ey, z0 = pz - ez, z1 = pz + ez;
    if (W) { const g = W.heightAt(px, pz); if (y0 < g + ex * .9 + ez * .9) for (let i = 0; i < 8; i++) {
      const t = i & 4 ? 1 : -1, X = (i & 1 ? hx : -hx) * (t > 0 && this.vehicle ? .8 : 1), Z = (i & 2 ? hz : -hz) * (t > 0 && this.vehicle ? .62 : 1), Y = hy * t, x = px + R[0] * X + R[3] * Y + R[6] * Z, y = py + R[1] * X + R[4] * Y + R[7] * Z, z = pz + R[2] * X + R[5] * Y + R[8] * Z, d = W.heightAt(x, z) - y;
      if (d <= 0 || (d > 1.5 && this.nc && S.floorIn(CAND, this.nc, x, z, .1, y + 1, y - 2, F) > -Infinity)) continue; const n = W.normalAt(x, z); const c = M.push(x, y, z, n.x, n.y, n.z, d * n.y); c.mu = this.vehicle ? .5 : .6; c.ground = true; } }
    for (let i = 0; i < this.nc; i++) {
      const s = CAND[i]; if (!s.enabled || s.x0 > x1 || s.x1 < x0 || s.z0 > z1 || s.z1 < z0 || s.y0 > y1 || s.y1 < y0 || (s.entity && s.entity === this.entity)) continue; const a = M.n;
      if (s.type === MESH) { const n = Math.min(S.tree(s).query(x0, y0, z0, x1, y1, z1, TRI), 400); for (let k = 0; k < n; k++) boxTriangle(A, s.bvh.tris, TRI[k] * 9, M); }
      else if (s.type === CYL) boxCylinder(A, s.cx, s.cz, s.r, s.y0, s.y1, M);
      else { OB.p[0] = s.cx; OB.p[1] = s.cy; OB.p[2] = s.cz; OB.h[0] = s.hx; OB.h[1] = s.hy; OB.h[2] = s.hz; OB.a[0] = s.c; OB.a[1] = 0; OB.a[2] = -s.s; OB.a[3] = 0; OB.a[4] = 1; OB.a[5] = 0; OB.a[6] = s.s; OB.a[7] = 0; OB.a[8] = s.c; boxBox(A, OB, M); }
      const mv = S.moving(s); for (let k = a; k < M.n; k++) { const c = M.list[k]; c.shape = s; c.entity = s.entity; c.ground = c.ny > .7; c.mu = c.ground ? .55 : s.type === CYL ? .06 : .3; if (mv) { c.svx = s.vx + s.w * (c.pz - s.cz); c.svy = s.vy; c.svz = s.vz - s.w * (c.px - s.cx); } }
    }
    // drop contacts buried inside a neighbouring wall segment (internal edges would snag the car)
    if (this.nc > 1) for (let k = 0; k < M.n; k++) { const c = M.list[k]; if (!c.shape || c.shape.type === MESH) continue; const x = c.px + c.nx * (c.depth + .05), y = c.py + c.ny * (c.depth + .05), z = c.pz + c.nz * (c.depth + .05); for (let i = 0; i < this.nc; i++) { const s = CAND[i]; if (s === c.shape || s.type !== 0 || !s.enabled || y < s.y0 || y > s.y1) continue; const dx = x - s.cx, dz = z - s.cz; if (Math.abs(dx * s.c - dz * s.s) < s.hx + .035 && Math.abs(dx * s.s + dz * s.c) < s.hz + .035) { c.depth = -1; break; } } }
    for (let i = 0; i < this.nn; i++) { const b = NEAR[i]; if (b.dead) continue; const q = this.radius + b.radius, dx = b.pos.x - this.pos.x, dz = b.pos.z - this.pos.z; if (dx * dx + dz * dz > q * q) continue; b.boxPose(); const a = M.n; boxBox(A, b.A, M); for (let k = a; k < M.n; k++) { const c = M.list[k]; c.body = b; c.entity = b.entity; c.mu = .3; c.ground = c.ny > .7; } }
    if (!M.n) return; this.solve();
  }
  solve() {
    const p = this.pos; let hit = null, hv = 0;
    for (let i = 0; i < M.n; i++) {
      const c = M.list[i]; if (c.depth <= 0) { c.jmax = 0; c.vn = 0; c.share = 0; continue; } c.jmax = Infinity; const b = c.body, rx = c.px - p.x, ry = c.py - p.y, rz = c.pz - p.z; this.contacts++;
      let same = 0; for (let k = 0; k < M.n; k++) { const o = M.list[k]; if (o.depth > 0 && o.nx * c.nx + o.ny * c.ny + o.nz * c.nz > .9) same++; } c.share = 1 / same;
      // tangent basis
      if (Math.abs(c.ny) < .7) { const l = 1 / Math.hypot(c.nx, c.nz); c.t1x = -c.nz * l; c.t1y = 0; c.t1z = c.nx * l; } else { const l = 1 / Math.hypot(c.ny, c.nz); c.t1x = 0; c.t1y = c.nz * l; c.t1z = -c.ny * l; } c.t2x = c.ny * c.t1z - c.nz * c.t1y; c.t2y = c.nz * c.t1x - c.nx * c.t1z; c.t2z = c.nx * c.t1y - c.ny * c.t1x;
      c.mn = this.effMass(rx, ry, rz, c.nx, c.ny, c.nz); c.mt1 = this.effMass(rx, ry, rz, c.t1x, c.t1y, c.t1z); c.mt2 = this.effMass(rx, ry, rz, c.t2x, c.t2y, c.t2z);
      if (b) { const x = c.px - b.pos.x, y = c.py - b.pos.y, z = c.pz - b.pos.z; c.mn += b.effMass(x, y, z, c.nx, c.ny, c.nz); c.mt1 += b.effMass(x, y, z, c.t1x, c.t1y, c.t1z); c.mt2 += b.effMass(x, y, z, c.t2x, c.t2y, c.t2z); }
      c.mn = 1 / c.mn; c.mt1 = 1 / c.mt1; c.mt2 = 1 / c.mt2;
      this.rel(c); const vn = c.vn = V.x * c.nx + V.y * c.ny + V.z * c.nz; c.bounce = vn < -2 ? -vn * (c.ground && !this.vehicle ? .3 : .16) : 0;
      if (!c.ground) this.scrape = Math.max(this.scrape, Math.min(1, V.length() / 14)); else if (this.vehicle) this.scrape = Math.max(this.scrape, Math.min(.8, V.length() / 18));
      if (-vn > hv && !(c.ground && !c.entity && -vn < 4)) { hv = -vn; hit = c; }
    }
    if (hit && hv > 1.1) this.impact(hit, hv); if (this.dead) return;
    for (let it = 0; it < 6; it++) for (let i = 0; i < M.n; i++) {
      const c = M.list[i]; if (!c.jmax) continue; const b = c.body; this.rel(c); let j = (c.bounce - (V.x * c.nx + V.y * c.ny + V.z * c.nz)) * c.mn; const o = c.jn; c.jn = Math.max(0, o + j); j = c.jn - o; if (j) this.pair(c, b, c.nx * j, c.ny * j, c.nz * j);
      this.rel(c); const m = c.mu * c.jn; j = -(V.x * c.t1x + V.y * c.t1y + V.z * c.t1z) * c.mt1; const o1 = c.jt1; c.jt1 = clamp(o1 + j, -m, m); j = c.jt1 - o1; this.pair(c, b, c.t1x * j, c.t1y * j, c.t1z * j);
      j = -(V.x * c.t2x + V.y * c.t2y + V.z * c.t2z) * c.mt2; const o2 = c.jt2; c.jt2 = clamp(o2 + j, -m, m); j = c.jt2 - o2; this.pair(c, b, c.t2x * j, c.t2y * j, c.t2z * j);
    }
    for (let i = 0; i < M.n; i++) { const c = M.list[i], b = c.body; if (!b || c.depth <= 0) continue; if (c.jn > b.mass * .02) b.wake(); const f = this.mass / (this.mass + b.mass), d = Math.max(0, c.depth - .012) * .45 * c.share * f; if (d > .002) { b.pos.x -= c.nx * d; b.pos.z -= c.nz * d; b.wake(); } c.share *= 1 - f; }
  }
  rel(c) { const v = this.vel, w = this.angVel, p = this.pos, x = c.px - p.x, y = c.py - p.y, z = c.pz - p.z; V.x = v.x + w.y * z - w.z * y - c.svx; V.y = v.y + w.z * x - w.x * z - c.svy; V.z = v.z + w.x * y - w.y * x - c.svz; const b = c.body; if (b) { const u = b.vel, q = b.angVel, X = c.px - b.pos.x, Y = c.py - b.pos.y, Z = c.pz - b.pos.z; V.x -= u.x + q.y * Z - q.z * Y; V.y -= u.y + q.z * X - q.x * Z; V.z -= u.z + q.x * Y - q.y * X; } }
  pair(c, b, x, y, z) { this.kick(x, y, z, c.px, c.py, c.pz); if (b) b.kick(-x, -y, -z, c.px, c.py, c.pz); }
  impact(c, speed) {
    const key = c.entity || c.shape || 'terrain', P = this.P; for (let i = 0; i < 4; i++) if (this.seen[i] === key && this.time - this.seenT[i] < .3) return; this.seen[this.seenI] = key; this.seenT[this.seenI] = this.time; this.seenI = (this.seenI + 1) % 4;
    const s = c.shape, point = new THREE.Vector3(c.px, c.py, c.pz), normal = new THREE.Vector3(c.nx, c.ny, c.nz); let damage = 0, through = false; if (this.bike && speed > 5.5) this.toppled = 2.5;
    const e = c.entity; if (s && e && e.kind !== 'vehicle' && speed > 2) { damage = Math.round((speed - 2) * 7.5 * clamp(this.mass / 1200, .4, 2.5)); P.damage(e, damage, this, point); if (s.removed || !e.alive || e.removed) through = true; }
    if (s && !s.removed && s.breakSpeed && speed * clamp(Math.sqrt(this.mass / 1200), .4, 1.8) >= s.breakSpeed) { through = true; try { s.onBreak?.({ vehicle: this.entity, speed, point, dir: this.vel.clone().normalize() }); } catch (err) { P.report('physics:onBreak', err); } P.statics.remove(s); }
    if (!this.dead) this.events.push({ t: this.vehicle ? 'vehicle:impact' : 'body:impact', vehicle: this.entity, speed, other: e || null, point, normal, tag: s?.tag ?? null, damage, broke: through });
    if (c.body?.vehicle) c.body.impactFrom(this, speed, point, normal);
    if (through) { for (let i = 0; i < M.n; i++) { const o = M.list[i]; if (o.shape && (o.shape === s || o.shape.removed || (e && o.entity === e))) { o.jmax = 0; o.depth = 0; o.share = 0; } } this.vel.multiplyScalar(1 - clamp(110 / this.mass, .02, .3)); }
  }
  knows(e) { for (let i = 0; i < 4; i++) if (this.seen[i] === e && this.time - this.seenT[i] < .6) return true; this.seen[this.seenI] = e; this.seenT[this.seenI] = this.time; this.seenI = (this.seenI + 1) % 4; return false; }
  impactFrom(a, speed, point, normal) { for (let i = 0; i < 4; i++) if (this.seen[i] === a.entity && this.time - this.seenT[i] < .3) return; this.seen[this.seenI] = a.entity; this.seenT[this.seenI] = this.time; this.seenI = (this.seenI + 1) % 4; if (this.bike && speed > 4) this.toppled = 2.5; a.events.push({ t: 'vehicle:impact', vehicle: this.entity, speed, other: a.entity, point, normal: normal.clone().negate(), tag: null, damage: 0, broke: false }); }
  write() {
    const R = this.R, p = this.pos, o = this.origin, e = this.entity; o.set(p.x - R[3] * this.comY - R[6] * this.comZ, p.y - R[4] * this.comY - R[7] * this.comZ, p.z - R[5] * this.comY - R[8] * this.comZ); this.up.set(R[3], R[4], R[5]); this.forward.set(R[6], R[7], R[8]);
    this.speed = this.vel.length(); this.forwardSpeed = this.vel.x * R[6] + this.vel.y * R[7] + this.vel.z * R[8]; e.pos.copy(o); e.vel?.copy?.(this.vel); if (R[6] * R[6] + R[8] * R[8] > .02) e.heading = Math.atan2(R[6], R[8]); const g = e.object3D; if (g) { g.position.copy(o); g.quaternion.copy(this.quat); }
  }
  dispose() { this.dead = true; this.P.bodies.delete(this); this.P.bodyOf.delete(this.entity); }
}
const V = new THREE.Vector3(), V2 = new THREE.Vector3(), Q = new THREE.Quaternion();
