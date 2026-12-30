// The physics world. index.js wires it into the game; tests build it with a stub ctx.
import * as THREE from 'three';
import { Statics } from './statics.js';
import { Dynamics } from './dynamics.js';
import { Mover } from './mover.js';
import { Launcher } from './launch.js';
import { Body } from './body.js';
import { boxBox, boxTriangle, makeObb, Manifold } from './contacts.js';
import { surfaces } from './surfaces.js';
const FL = [], OV = [], SR = { shape: null, nx: 0, ny: 0, nz: 0 }, ER = { entity: null, part: null, wheel: -1, occupant: null, nx: 0, ny: 0, nz: 0 }, NF = { shape: null, nx: 0, ny: 1, nz: 0 };
export class Physics {
  constructor(ctx) {
    this.ctx = ctx; this.bus = ctx.bus; this.statics = new Statics(); this.bodies = new Set(); this.bodyOf = new Map(); this.dynamics = new Dynamics(this); this.mover = new Mover(this); this.launcher = new Launcher(this); this.dt = 1 / 60; this.time = 0; this.sk = null; this.ovA = makeObb(); this.ovB = makeObb(); this.ovM = new Manifold(); this.info = { y: 0, normal: new THREE.Vector3(0, 1, 0), surface: 'dirt', entity: null };
    this.shapeSkip = s => s.noBullets || (this.sk && s.entity ? this.sk(s.entity) : false); this.shapeSkipAll = s => (this.sk && s.entity ? this.sk(s.entity) : false);
  }
  get world() { return this.ctx.sys.world; }
  get camera() { return this.ctx.camera?.position; }
  gripMultiplier() { return this.ctx.sys.environment?.gripMultiplier; }
  report(w, e) { this.ctx.reportError ? this.ctx.reportError(w, e) : console.error(w, e); }
  damage(e, n, body, point) { this.ctx.entities.damage(e, n, { source: body.entity.data?.driver || body.entity, weapon: 'vehicle', point, dir: body.vel.clone().normalize() }); }
  skipper(ig) { // entity | array | Set | predicate -> predicate or null, seated peds drag their vehicle along
    if (!ig) return null; if (typeof ig === 'function') return ig; const seat = this.dynamics.seated;
    if (ig instanceof Set || Array.isArray(ig)) { const set = ig instanceof Set ? ig : null, n = set ? set.size : ig.length; if (!n) return null; let veh = null; if (seat.size) for (const e of ig) { const v = seat.get(e); if (v) veh = v; } return e => e === veh || (set ? set.has(e) : ig.includes(e)); }
    const v = seat.get(ig); return e => e === ig || (v !== undefined && e === v);
  }
  // Heightfield march with a gap-proportional step, then bisection.
  terrainRay(ox, oy, oz, dx, dy, dz, max) {
    const W = this.world; if (!W) return -1; let gap = oy - W.heightAt(ox, oz), t = 0, prev = 0, under = gap < -.02; if (gap >= -.02 && gap <= 0) gap = .001;
    while (t < max) {
      prev = t; t = Math.min(max, t + Math.max(.35 + t * .006, Math.min(60, Math.abs(gap) * .75))); const g = oy + dy * t - W.heightAt(ox + dx * t, oz + dz * t);
      if (under) { if (g > .02) under = false; gap = g; continue; }
      if (g <= 0) { let a = prev, b = t; for (let i = 0; i < 14; i++) { const m = (a + b) / 2; if (oy + dy * m - W.heightAt(ox + dx * m, oz + dz * m) > 0) a = m; else b = m; } return b; } gap = g; if (dy > 0 && oy + dy * t > 600) return -1;
    }
    return -1;
  }
  raycast(o, d, max = 1000, opt = {}) {
    const l = Math.sqrt(d.x * d.x + d.y * d.y + d.z * d.z); if (!(l > 0) || !Number.isFinite(o.x + o.y + o.z)) return null; const dx = d.x / l, dy = d.y / l, dz = d.z / l; if (!Number.isFinite(max)) max = 5000; this.dynamics.refresh(); this.sk = this.skipper(opt.ignore); let best = max, kind = 0;
    if (opt.statics !== false) { const t = this.statics.raycast(o.x, o.y, o.z, dx, dy, dz, best, opt.noBullets ? this.shapeSkipAll : this.shapeSkip, SR, false); if (t >= 0) { best = t; kind = 1; } }
    if (opt.entities !== false) { const t = this.dynamics.raycast(o.x, o.y, o.z, dx, dy, dz, best, this.sk, ER); if (t >= 0) { best = t; kind = 2; } }
    if (opt.terrain !== false) { const t = this.terrainRay(o.x, o.y, o.z, dx, dy, dz, best); if (t >= 0 && t < best) { best = t; kind = 3; } }
    if (!kind) return null; const point = new THREE.Vector3(o.x + dx * best, o.y + dy * best, o.z + dz * best), hit = { point, normal: new THREE.Vector3(0, 1, 0), distance: best, entity: null, surface: null, tag: null, part: null };
    if (kind === 1) { const s = SR.shape; hit.normal.set(SR.nx, SR.ny, SR.nz); hit.entity = s.entity; hit.surface = s.surface || 'wood'; hit.tag = s.tag; }
    else if (kind === 2) { hit.normal.set(ER.nx, ER.ny, ER.nz); const e = hit.entity = ER.entity; hit.part = ER.part; hit.surface = e.kind === 'vehicle' ? (ER.part === 'glass' ? 'glass' : ER.part === 'tyre' ? 'rubber' : 'metal') : e.kind === 'prop' ? e.data?.surface || 'wood' : 'flesh'; hit.tag = e.data?.tag ?? null; if (e.kind === 'vehicle') { hit.wheel = ER.wheel; hit.occupant = ER.occupant; } }
    else { hit.normal.copy(this.world.normalAt(point.x, point.z)); hit.surface = this.world.surfaceAt(point.x, point.z); }
    return hit;
  }
  lineOfSight(a, b, ignore) {
    const x = b.x - a.x, y = b.y - a.y, z = b.z - a.z, l = Math.sqrt(x * x + y * y + z * z); if (l < .05) return true; const dx = x / l, dy = y / l, dz = z / l, m = l - .05; this.dynamics.refresh(); this.sk = this.skipper(ignore);
    if (this.statics.raycast(a.x, a.y, a.z, dx, dy, dz, m, this.shapeSkip, null, true) >= 0) return false;
    for (const v of this.dynamics.vehicles) { if (v.removed || (this.sk && this.sk(v))) continue; const q = this.dynamics.vehicleRay(v, a.x, a.y, a.z, dx, dy, dz, m, ER); if (q >= 0 && q < m && ER.part !== 'glass' && l - q > 1.6) return false; }
    return this.terrainRay(a.x, a.y, a.z, dx, dy, dz, m) < 0;
  }
  floorAt(x, z, fromY = Infinity) {
    const W = this.world, t = W ? W.heightAt(x, z) : 0, top = Number.isFinite(fromY) ? fromY + .35 : 1e5; const n = this.statics.count ? this.statics.gather(x - .06, -1e5, z - .06, x + .06, top, z + .06, FL) : 0, y = n ? this.statics.floorIn(FL, n, x, z, .05, top, -1e4, NF) : (NF.shape = null, -Infinity);
    if (NF.shape && (y >= t || t > top + 1.2)) return y; NF.shape = null; return t;
  }
  groundInfo(x, z, fromY) { const i = this.info; i.y = this.floorAt(x, z, fromY); const s = NF.shape; if (s) { i.normal.set(NF.nx, NF.ny, NF.nz); i.surface = s.surface || 'wood'; i.entity = s.entity; } else { i.normal.copy(this.world.normalAt(x, z)); i.surface = this.world.surfaceAt(x, z); i.entity = null; } return i; }
  boxOverlap({ pos, half, heading = 0 }, ignore) {
    const A = this.ovA, s = Math.sin(heading), c = Math.cos(heading), out = []; this.dynamics.refresh(); const sk = this.skipper(ignore); A.p.set([pos.x, pos.y, pos.z]); A.h.set([half.x, half.y, half.z]); A.a.set([c, 0, -s, 0, 1, 0, s, 0, c]); const r = Math.hypot(half.x, half.z), n = this.statics.gather(pos.x - r, pos.y - half.y, pos.z - r, pos.x + r, pos.y + half.y, pos.z + r, OV), M = this.ovM;
    for (let i = 0; i < n; i++) { const q = OV[i]; if (q.entity && sk && sk(q.entity)) continue; M.clear(); if (q.type === 1) { const lx = (q.cx - pos.x) * c - (q.cz - pos.z) * s, lz = (q.cx - pos.x) * s + (q.cz - pos.z) * c, x = Math.max(0, Math.abs(lx) - half.x), z = Math.max(0, Math.abs(lz) - half.z); if (x * x + z * z > q.r * q.r) continue; } else if (q.type === 2) { if (!triOverlap(this.statics.tree(q), A, r)) continue; } else { const B = this.ovB; B.p.set([q.cx, q.cy, q.cz]); B.h.set([q.hx, q.hy, q.hz]); B.a.set([q.c, 0, -q.s, 0, 1, 0, q.s, 0, q.c]); if (!boxBox(A, B, M)) continue; } out.push({ entity: q.entity, tag: q.tag, static: q }); }
    for (const b of this.bodies) { if (sk && sk(b.entity)) continue; const R = r + b.radius; if ((b.pos.x - pos.x) ** 2 + (b.pos.z - pos.z) ** 2 > R * R) continue; b.boxPose(); M.clear(); if (boxBox(A, b.A, M)) out.push({ entity: b.entity, tag: null, static: null }); }
    const k = this.dynamics.collect(pos.x, pos.z, r + .6); for (let i = 0; i < k; i++) { const e = this.dynamics.near[i]; if ((sk && sk(e)) || !e.alive || this.bodyOf.has(e)) continue; const er = e.radius || .4, lx = (e.pos.x - pos.x) * c - (e.pos.z - pos.z) * s, lz = (e.pos.x - pos.x) * s + (e.pos.z - pos.z) * c, x = Math.max(0, Math.abs(lx) - half.x), z = Math.max(0, Math.abs(lz) - half.z); if (x * x + z * z < er * er && e.pos.y < pos.y + half.y && e.pos.y + (e.height || 1.8) > pos.y - half.y) out.push({ entity: e, tag: null, static: null }); }
    return out;
  }
  sphereOverlap(pos, r, filter) { this.dynamics.refresh(); return this.ctx.entities.near(pos.x, pos.z, r + 3, e => { const b = this.bodyOf.get(e), h = b ? 0 : (e.height || 1) / 2, cx = b ? b.pos.x : e.pos.x, cy = b ? b.pos.y : e.pos.y + h, cz = b ? b.pos.z : e.pos.z, R = r + (b ? b.radius * .7 : e.radius || .4), dy = Math.max(0, Math.abs(pos.y - cy) - h); return (cx - pos.x) ** 2 + (cz - pos.z) ** 2 + dy * dy < R * R && (!filter || (typeof filter === 'string' ? e.kind === filter : filter(e))); }); }
  blast(pos, radius = 8, strength = 9) { // velocity change in m/s at the centre for a car-sized body
    const d = new THREE.Vector3(); for (const b of this.bodies) { d.copy(b.pos).sub(pos); const l = d.length(); if (l > radius + b.radius * .5) continue; const f = Math.max(.1, 1 - l / (radius + b.radius * .5)), dv = strength * f * Math.min(3, Math.sqrt(1300 / b.mass)); d.y = Math.max(d.y, 0) + l * .55 + .4; d.normalize().multiplyScalar(dv * b.mass); b.applyImpulse(d, V.set(pos.x + (b.pos.x - pos.x) * .75, Math.min(pos.y, b.pos.y), pos.z + (b.pos.z - pos.z) * .75)); }
    for (const e of this.ctx.entities.near(pos.x, pos.z, radius)) { if ((e.kind !== 'ped' && e.kind !== 'animal') || this.dynamics.hidden(e)) continue; d.copy(e.pos).sub(pos); const l = d.length() || .1; if (l > radius || !this.lineOfSight(V2.set(pos.x, pos.y + .6, pos.z), V.set(e.pos.x, e.pos.y + 1, e.pos.z), e)) continue; const f = 1 - l / radius; d.y = 0; d.normalize().multiplyScalar(strength * f * .9); d.y = strength * f * .7 + .8; this.launcher.launch(e, d, { spin: 1 }); }
    this.debris?.blast(pos, radius, strength);
  }
  update(dt) { this.dt = dt || this.dt; this.time += dt; this.statics.now = this.time; this.dynamics.refresh(true); if (!dt) return; for (const b of this.bodies) if (b.autoStep) b.step(dt); this.launcher.update(dt); this.debris?.update(dt); this.debugger?.update(); }
  api() {
    const P = this; return {
      addStatic: d => { let h; try { h = P.statics.add(d); } catch (err) { P.report('physics:addStatic', err); return { shape: null, enabled: false, remove() {}, setPose() {} }; } /* one bad shape must not abort a whole town */ if (d.entity?.kind === 'prop') P.dynamics.dirty = true; return h; }, removeStatic: h => h?.remove?.(), moveCapsule: (p, d, o) => P.mover.move(p, d, o), raycast: (o, d, m, q) => P.raycast(o, d, m, q), lineOfSight: (a, b, i) => P.lineOfSight(a, b, i), groundAt: (x, z, y) => P.floorAt(x, z, y), groundInfo: (x, z, y) => P.groundInfo(x, z, y),
      boxOverlap: (b, i) => P.boxOverlap(b, i), sphereOverlap: (p, r, f) => P.sphereOverlap(p, r, f), spawnDebris: d => P.debris?.spawn(d), createVehicleBody: d => new Body(P, d), createBody: d => new Body(P, { ...d, wheels: [], autoStep: true }), launch: (e, v, o) => P.launcher.launch(e, v, o), blast: (p, r, s) => P.blast(p, r, s), bodies: P.bodies, bodyOf: e => P.bodyOf.get(e) || null, surfaces,
      get stats() { let a = 0; for (const b of P.bodies) if (!b.asleep) a++; return { statics: P.statics.count, bodies: P.bodies.size, awake: a, peds: P.dynamics.peds, debris: P.debris ? P.debris.chunks.live + P.debris.shards.live : 0 }; }, core: P };
  }
}
const V = new THREE.Vector3(), V2 = new THREE.Vector3(), TR = new Int32Array(1024), TM = new Manifold();
function triOverlap(b, A, r) { const n = Math.min(1024, b.query(A.p[0] - r, A.p[1] - A.h[1], A.p[2] - r, A.p[0] + r, A.p[1] + A.h[1], A.p[2] + r, TR)); for (let i = 0; i < n; i++) { TM.clear(); if (boxTriangle(A, b.tris, TR[i] * 9, TM)) return true; } return false; }
