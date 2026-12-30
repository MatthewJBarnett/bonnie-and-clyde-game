// Moving entities: per-frame hash, body-part ray tests, vehicles against peds.
import * as THREE from 'three';
import { slab, rayCyl } from './statics.js';
const C = 8, key = (i, j) => (i + 32768) * 65536 + (j + 32768), H = { nx: 0, ny: 0, nz: 0 }, L = new THREE.Vector3(), clamp = (v, a, b) => v < a ? a : v > b ? b : v;
class Grid {
  constructor() { this.m = new Map(); this.pool = []; }
  clear() { for (const a of this.m.values()) { a.length = 0; this.pool.push(a); } this.m.clear(); }
  add(e, r) { const x = e.pos.x, z = e.pos.z; for (let i = Math.floor((x - r) / C); i <= Math.floor((x + r) / C); i++) for (let j = Math.floor((z - r) / C); j <= Math.floor((z + r) / C); j++) { const k = key(i, j); let l = this.m.get(k); if (!l) this.m.set(k, l = this.pool.pop() || []); l.push(e); } }
}
export class Dynamics {
  constructor(P) { this.P = P; this.live = new Grid(); this.props = new Grid(); this.vehicles = []; this.seated = new Map(); this.frame = -1; this.dirty = true; this.near = []; this.peds = 0; }
  refresh(force) {
    const c = this.P.ctx; if (!force && this.frame === c.frame) return; this.frame = c.frame; const props = this.dirty || c.frame % 45 === 0; this.live.clear(); this.vehicles.length = 0; this.seated.clear(); this.peds = 0; if (props) { this.props.clear(); this.dirty = false; }
    for (const e of c.entities.all.values()) {
      if (e.kind === 'prop') { if (props && this.propSolid(e)) this.props.add(e, (e.radius || .4) + .1); }
      else if (e.kind === 'ped' || e.kind === 'player' || e.kind === 'animal') { this.live.add(e, Math.max(e.radius || .4, e.alive ? 0 : .9) + .9); this.peds++; }
      else if (e.kind === 'vehicle') { this.vehicles.push(e); const d = e.data; if (d) { if (d.seats) for (let i = 0; i < d.seats.length; i++) if (d.seats[i]) this.seated.set(d.seats[i], e); if (Array.isArray(d.occupants)) for (const o of d.occupants) if (o?.pos) this.seated.set(o, e); if (d.driver?.pos) this.seated.set(d.driver, e); } }
    }
  }
  propSolid(e) { return !e.data?.noCollide && !this.P.statics.byEntity.has(e) && !this.P.bodyOf.has(e); }
  added(e) { if (e.kind === 'prop') this.dirty = true; else if (e.kind === 'vehicle') this.vehicles.push(e); else if (e.kind === 'ped' || e.kind === 'animal' || e.kind === 'player') this.live.add(e, (e.radius || .4) + .9); }
  hidden(e) { return e.removed || e.data?.noCollide || this.seated.has(e); }
  // --- rays
  part(e, ox, oy, oz, dx, dy, dz, max, res) { // returns distance; res.part, normal in H
    const px = ox - e.pos.x, py = oy - e.pos.y, pz = oz - e.pos.z, h = e.height || 1.8, r = e.radius || .4; let best = -1, q;
    const take = (t, part) => { if (t >= 0 && (best < 0 || t < best)) { best = t; res.part = part; res.nx = H.nx; res.ny = H.ny; res.nz = H.nz; } };
    if (!e.alive && e.kind !== 'prop') { const s = Math.sin(e.heading), c = Math.cos(e.heading), lx = px * c - pz * s, lz = px * s + pz * c, L2 = Math.max(.9, r); q = slab(-.35 - lx, .35 - lx, -py, .4 - py, -L2 - lz, L2 - lz, dx * c - dz * s, dy, dx * s + dz * c, max, H); if (q >= 0) { const nx = H.nx, nz = H.nz; H.nx = nx * c + nz * s; H.nz = -nx * s + nz * c; take(q, 'torso'); } return best; }
    if (e.kind === 'ped' || e.kind === 'player') {
      const hs = h * .078, hy = h - hs * 1.15, by = py - hy, b = px * dx + by * dy + pz * dz, k = px * px + by * by + pz * pz - hs * hs * 1.5, D = b * b - k; if (D >= 0 && k > 0) { q = -b - Math.sqrt(D); if (q >= 0 && q <= max) { const i = 1 / Math.sqrt(hs * hs * 1.5); H.nx = (px + dx * q) * i; H.ny = (by + dy * q) * i; H.nz = (pz + dz * q) * i; take(q, 'head'); } }
      q = rayCyl(px, py, pz, dx, dy, dz, .27, h * .47, h * .845, max, H); if (q >= 0) { const X = px + dx * q, Z = pz + dz * q, s = Math.sin(e.heading), c = Math.cos(e.heading), lat = Math.abs(X * c - Z * s); take(q, lat > .19 && Math.abs(H.ny) < .5 ? 'arm' : 'torso'); }
      take(rayCyl(px, py, pz, dx, dy, dz, .2, 0, h * .47, max, H), 'leg');
    } else if (e.kind === 'animal') { take(rayCyl(px, py, pz, dx, dy, dz, r, h * .4, h * .85, max, H), 'torso'); take(rayCyl(px, py, pz, dx, dy, dz, r * .7, 0, h * .4, max, H), 'leg'); take(rayCyl(px - Math.sin(e.heading) * r, py, pz - Math.cos(e.heading) * r, dx, dy, dz, r * .4, h * .6, h, max, H), 'head'); }
    else take(rayCyl(px, py, pz, dx, dy, dz, r, 0, h, max, H), null);
    return best;
  }
  vehicleRay(e, ox, oy, oz, dx, dy, dz, max, res) {
    const b = this.P.bodyOf.get(e); if (!b) { if (this.P.statics.byEntity.has(e)) return -1; const q = rayCyl(ox - e.pos.x, oy - e.pos.y, oz - e.pos.z, dx, dy, dz, e.radius || 1.2, 0, e.height || 1.6, max, H); if (q >= 0) { res.part = 'body'; res.nx = H.nx; res.ny = H.ny; res.nz = H.nz; res.wheel = -1; res.occupant = null; } return q; }
    const px = ox - b.pos.x, py = oy - b.pos.y, pz = oz - b.pos.z, t0 = -(px * dx + py * dy + pz * dz), d2 = px * px + py * py + pz * pz - t0 * t0, rr = b.radius + 1; if (d2 > rr * rr || t0 + rr < 0 || t0 - rr > max) return -1;
    const R = b.R; b.localPoint(L.set(ox, oy, oz), L); const ex = R[0] * dx + R[1] * dy + R[2] * dz, ey = R[3] * dx + R[4] * dy + R[5] * dz, ez = R[6] * dx + R[7] * dy + R[8] * dz; let best = -1, nx = 0, ny = 0, nz = 0, part = null, wheel = -1;
    const set = (q, p, w) => { if (q >= 0 && (best < 0 || q < best)) { best = q; nx = H.nx; ny = H.ny; nz = H.nz; part = p; wheel = w; } };
    for (const s of b.hull) set(slab(s.pos.x - s.half.x - L.x, s.pos.x + s.half.x - L.x, s.pos.y - s.half.y - L.y, s.pos.y + s.half.y - L.y, s.pos.z - s.half.z - L.z, s.pos.z + s.half.z - L.z, ex, ey, ez, max, H), s.part, -1);
    for (const w of b.wheels) { const x = Math.abs(ex) < 1e-6 ? ex + 1e-6 : ex; // wheel: thin cylinder about local x -> reuse the vertical test with axes swapped
      const q = rayCyl(L.y - w.hubY, L.x - w.x, L.z - w.z, ey, x, ez, w.radius, -.11, .11, max, H); if (q >= 0) { const a = H.nx; H.nx = H.ny; H.ny = a; set(q, 'tyre', w.index); } }
    if (best < 0) return -1; res.occupant = null; const hz = L.z + ez * best, hy = L.y + ey * best;
    if (part === 'cabin') { const cab = b.hull.find(s => s.part === 'cabin'); if (hy < cab.pos.y + cab.half.y * .72 && hy > cab.pos.y - cab.half.y * .9 && Math.abs(ny) < .5) { part = 'glass'; let bd = 1.1; const S = e.data?.seats; if (S) { const hx = L.x + ex * best; for (let i = 0; i < S.length; i++) { const p = S[i]; if (!p) continue; const sx = cab.half.x * (i & 1 ? -.45 : .45), sz = cab.pos.z + cab.half.z * (i < 2 ? .3 : -.5), sy = cab.pos.y - .05, u = Math.max(0, (sx - hx) * ex + (sy - hy) * ey + (sz - hz) * ez), d = Math.hypot(hx + ex * u - sx, hy + ey * u - sy, hz + ez * u - sz); if (d < .42 && u < bd * 3) { bd = u / 3; res.occupant = p; } } } } }
    else if (part === 'body' && hz > b.half.z * .42 && b.hull.length > 1) part = 'engine';
    res.part = part; res.wheel = wheel; res.nx = R[0] * nx + R[3] * ny + R[6] * nz; res.ny = R[1] * nx + R[4] * ny + R[7] * nz; res.nz = R[2] * nx + R[5] * ny + R[8] * nz; return best;
  }
  raycast(ox, oy, oz, dx, dy, dz, max, skip, res) {
    this.refresh(); let best = max, hit = null; const R = RES;
    const test = e => { if (e.removed || (skip && skip(e))) return; R.wheel = -1; R.occupant = null; const q = e.kind === 'vehicle' ? this.vehicleRay(e, ox, oy, oz, dx, dy, dz, best, R) : this.hidden(e) ? -1 : this.part(e, ox, oy, oz, dx, dy, dz, best, R); if (q >= 0 && q < best) { best = q; hit = e; res.part = R.part; res.wheel = R.wheel; res.occupant = R.occupant; res.nx = R.nx; res.ny = R.ny; res.nz = R.nz; } };
    for (let i = 0; i < this.vehicles.length; i++) test(this.vehicles[i]);
    for (let g = 0; g < 2; g++) { const m = (g ? this.props : this.live).m; if (!m.size) continue; let i = Math.floor(ox / C), j = Math.floor(oz / C); const si = dx > 0 ? 1 : -1, sj = dz > 0 ? 1 : -1, tdx = Math.abs(dx) > 1e-9 ? C / Math.abs(dx) : Infinity, tdz = Math.abs(dz) > 1e-9 ? C / Math.abs(dz) : Infinity; let tx = tdx === Infinity ? Infinity : ((dx > 0 ? (i + 1) * C : i * C) - ox) / dx, tz = tdz === Infinity ? Infinity : ((dz > 0 ? (j + 1) * C : j * C) - oz) / dz, t = 0;
      while (t <= best) { const l = m.get(key(i, j)); if (l) for (let k = 0; k < l.length; k++) test(l[k]); if (tx < tz) { t = tx; tx += tdx; i += si; } else { t = tz; tz += tdz; j += sj; } } }
    res.entity = hit; return hit ? best : -1;
  }
  // Collect entities near a point into this.near (no allocation)
  collect(x, z, r) { this.refresh(); const out = this.near; let n = 0; const a = Math.floor((x - r) / C), b = Math.floor((x + r) / C), c = Math.floor((z - r) / C), d = Math.floor((z + r) / C); for (let g = 0; g < 2; g++) { const m = (g ? this.props : this.live).m; for (let i = a; i <= b; i++) for (let j = c; j <= d; j++) { const l = m.get(key(i, j)); if (l) for (let k = 0; k < l.length; k++) { const e = l[k]; let dup = this.hidden(e); for (let q = 0; q < n && !dup; q++) dup = out[q] === e; if (!dup) out[n++] = e; } } } return n; }
  // A vehicle ploughs into peds, animals and loose props.
  runOver(b, dt) {
    const v = b.vel, sp = Math.hypot(v.x, v.z); if (sp < .15) return; const r = b.radius + .6, n = this.collect(b.pos.x, b.pos.z, r); if (!n) return; const list = this.near.slice(0, n), R = b.R, P = this.P, drv = b.entity.data?.driver;
    for (const e of list) {
      if (e === b.entity || e.removed || P.bodyOf.has(e) || !P.ctx.entities.all.has(e.id)) continue; const er = e.kind === 'ped' ? .32 : (e.radius || .4), h = e.height || 1.8; if (e.pos.y > b.origin.y + b.top - .25 || e.pos.y + h < b.origin.y + .1) continue;
      if (!e.alive) continue;
      const x = e.pos.x - b.pos.x, z = e.pos.z - b.pos.z, hl = Math.hypot(R[6], R[8]) || 1, fx = R[6] / hl, fz = R[8] / hl, lz = x * fx + z * fz + b.comZ, lx = x * fz - z * fx, X = b.half.x + er - Math.abs(lx), Z = b.half.z + er - Math.abs(lz); if (X <= 0 || Z <= 0) continue;
      let nx, nz, d; const front = Z < X + sp * dt * 1.5 + .1; if (front) { const s = Math.sign(lz) || 1; nx = fx * s; nz = fz * s; d = Z; } else { const s = Math.sign(lx) || 1; nx = fz * s; nz = -fx * s; d = X; }
      const rvx = v.x - (e.vel?.x || 0) * .5, rvz = v.z - (e.vel?.z || 0) * .5, vn = rvx * nx + rvz * nz;
      if (P.launcher.has(e)) continue;
      const point = new THREE.Vector3(e.pos.x - nx * er, e.pos.y + .7, e.pos.z - nz * er), prop = e.kind === 'prop';
      if (vn > 3.2 && !b.knows(e)) {
        const damage = Math.round(prop ? (vn - 2) * 12 : Math.pow(vn - 2.6, 1.35) * 4.2 * clamp(b.mass / 1200, .35, 1.4)); P.ctx.entities.damage(e, damage, { source: drv || b.entity, weapon: 'vehicle', point, dir: v.clone().normalize() });
        const m = e.data?.mass || (e.kind === 'animal' ? 350 * Math.max(.1, e.radius || .5) : prop ? 40 : 78), k = Math.min(m * vn * .9, b.mass * vn * .5); b.kick(-nx * k, 0, -nz * k, point.x, b.pos.y, point.z); if (b.bike) b.toppled = vn > 6 ? 2.5 : b.toppled;
        P.bus?.emit('vehicle:impact', { vehicle: b.entity, speed: vn, other: e, point, normal: new THREE.Vector3(-nx, 0, -nz), tag: null, damage, broke: false });
        if (!e.removed && !prop) P.launcher.launch(e, VEL.set(v.x * .55 + nx * vn * .45 + (lx > 0 ? fz : -fz) * vn * .12, 1.4 + Math.min(4.5, vn * .22), v.z * .55 + nz * vn * .45 - (lx > 0 ? fx : -fx) * vn * .12), { spin: vn > 9 ? 1 : 0 });
      } else if (prop) { if (vn > 0) { b.kick(-nx * b.mass * vn * .9, 0, -nz * b.mass * vn * .9, b.pos.x, b.pos.y, b.pos.z); b.pos.x -= nx * d * .5; b.pos.z -= nz * d * .5; } }
      else { P.mover.push(e, nx * (d + .01), nz * (d + .01)); }
    }
  }
}
const RES = { part: null, nx: 0, ny: 0, nz: 0, wheel: -1, occupant: null }, VEL = new THREE.Vector3();
