// Character capsule (treated as a vertical cylinder above step height, which is exact against walls and never snags on kerbs).
import * as THREE from 'three';
import { MESH, CYL } from './statics.js';
const LIST = [], F = { shape: null, nx: 0, ny: 1, nz: 0 }, N = { nx: 0, ny: 0, nz: 0 }, TRI = new Int32Array(2048), PA = new Float64Array(36), PB = new Float64Array(36), DV = [];
const vbox = () => ({ e: null, b: null, cx: 0, cz: 0, hx: 0, hz: 0, y0: 0, y1: 0, s: 0, c: 1 });
export class Mover {
  constructor(P) { this.P = P; this.state = new WeakMap(); this.nv = 0; this.tmp = new THREE.Vector3(); }
  get(pos) { let s = this.state.get(pos); if (!s) this.state.set(pos, s = { grounded: true, plat: null, body: null, lx: 0, ly: 0, lz: 0, h: 0, lastY: 0, frame: 0, seen: false, r: { grounded: false, hitWall: false, wallNormal: new THREE.Vector3(), groundY: 0, surface: 'grass', hitEntity: null, ceiling: false, normal: new THREE.Vector3(0, 1, 0), platform: null, slope: 1, stepped: 0 } }); return s; }
  // Vehicles as yaw-only boxes for people: hull and cabin, or one box when tipped over.
  vehicles(x, y, z, r, skip) {
    this.nv = 0; const P = this.P; for (const b of P.bodies) {
      const e = b.entity, R = r + b.radius, dx = b.pos.x - x, dz = b.pos.z - z; if (dx * dx + dz * dz > R * R || Math.abs(b.pos.y - y) > b.radius + 3 || (skip && skip(e))) continue; const T = b.R, hl = Math.hypot(T[6], T[8]) || 1, s = T[6] / hl, c = T[8] / hl;
      if (T[4] > .85) for (const q of b.hull) { const v = DV[this.nv++] ||= vbox(); b.worldPoint(q.pos, this.tmp); v.e = e; v.b = b; v.cx = this.tmp.x; v.cz = this.tmp.z; v.hx = q.half.x; v.hz = q.half.z; v.y0 = this.tmp.y - q.half.y - Math.abs(T[7]) * q.half.z; v.y1 = this.tmp.y + q.half.y; if (q.part === 'body') v.y0 = Math.min(v.y0, b.origin.y + .2); v.s = s; v.c = c; }
      else { const v = DV[this.nv++] ||= vbox(), h = b.half, ax = (i) => { const o = i * 3; return Math.abs(T[o] * c - T[o + 2] * s); }, az = i => { const o = i * 3; return Math.abs(T[o] * s + T[o + 2] * c); }; b.boxPose(); v.e = e; v.b = b; v.cx = b.A.p[0]; v.cz = b.A.p[2]; v.hx = ax(0) * h.x + ax(1) * h.y + ax(2) * h.z; v.hz = az(0) * h.x + az(1) * h.y + az(2) * h.z; const hy = Math.abs(T[1]) * h.x + Math.abs(T[4]) * h.y + Math.abs(T[7]) * h.z; v.y0 = b.A.p[1] - hy; v.y1 = b.A.p[1] + hy; v.s = s; v.c = c; }
    }
  }
  terrain(x, z, feet) { return this.P.world ? this.P.world.heightAt(x, z) : 0; }
  // Best floor under the feet, no higher than maxY.
  floor(pos, r, maxY, n) {
    const P = this.P, st = P.statics; let y = st.floorIn(LIST, n, pos.x, pos.z, r * .55, maxY, pos.y - 60, F), kind = F.shape ? 1 : 0; this.fb = null;
    for (let i = 0; i < this.nv; i++) { const v = DV[i]; if (v.y1 > maxY || v.y1 <= y) continue; const dx = pos.x - v.cx, dz = pos.z - v.cz; if (Math.abs(dx * v.c - dz * v.s) > v.hx + r * .4 || Math.abs(dx * v.s + dz * v.c) > v.hz + r * .4) continue; y = v.y1; kind = 2; this.fb = v.b; F.nx = 0; F.ny = 1; F.nz = 0; }
    const t = this.terrain(pos.x, pos.z); if (t > y && !(kind && t > maxY + 1.1)) { y = t; kind = 0; } this.kind = kind; return y;
  }
  move(pos, delta, o = {}) {
    const P = this.P, S = this.get(pos), R = S.r, r = o.radius ?? .35, h = Math.max(o.height ?? 1.8, r * 2), step = o.stepHeight ?? .42, skip = P.skipper(o.ignore), W = P.world, st = P.statics;
    R.hitWall = R.ceiling = false; R.hitEntity = null; R.stepped = 0; R.wallNormal.set(0, 0, 0); if (S.seen && Math.abs(pos.y - S.lastY) > 2) { S.plat = S.body = null; } if (!S.seen) { S.seen = true; S.grounded = true; }
    if (!Number.isFinite(delta.x + delta.y + delta.z)) delta = ZERO;
    // ride what we stand on
    if (S.body) { const b = S.body; if (b.dead || (skip && skip(b.entity))) S.body = null; else { const w = b.worldPoint(this.tmp.set(S.lx, S.ly, S.lz), this.tmp); if (Math.hypot(w.x - pos.x, w.z - pos.z) < 3) { pos.x = w.x; pos.z = w.z; pos.y = Math.max(w.y, pos.y - .3); } else S.body = null; } }
    else if (S.plat) { const s = S.plat; if (s.removed || !s.enabled) S.plat = null; else if (st.moving(s)) { const x = S.lx * s.c + S.lz * s.s + s.cx, z = -S.lx * s.s + S.lz * s.c + s.cz; if (Math.hypot(x - pos.x, z - pos.z) < 5) { pos.x = x; pos.z = z; pos.y += s.y1 - S.ly; } } }
    let dx = delta.x, dz = delta.z; const L = Math.hypot(dx, dz), feet0 = pos.y, ty0 = this.terrain(pos.x, pos.z);
    // steep ground: no walking up it, and gravity slides you down
    if (W && S.grounded && pos.y - ty0 < .12) { const n = W.normalAt(pos.x, pos.z); if (n.y < .64 && !S.plat && !S.body) { const l = Math.hypot(n.x, n.z) || 1, ux = n.x / l, uz = n.z / l, into = dx * ux + dz * uz; if (into < 0) { dx -= ux * into; dz -= uz * into; } const q = (.64 - n.y) * 14 * P.dt; dx += ux * q; dz += uz * q; } }
    const reach = r + L + .1; let n = st.gather(pos.x - reach, pos.y - 3 + Math.min(0, delta.y), pos.z - reach, pos.x + reach, pos.y + h + step + Math.max(0, delta.y), pos.z + reach, LIST); this.vehicles(pos.x, pos.y, pos.z, reach, skip);
    if (skip) { let k = 0; for (let i = 0; i < n; i++) if (!LIST[i].entity || !skip(LIST[i].entity)) LIST[k++] = LIST[i]; n = k; }
    const subs = Math.min(240, Math.max(1, Math.ceil(L / (r * .55)))); let feet = pos.y;
    for (let i = 0; i < subs; i++) {
      pos.x += dx / subs; pos.z += dz / subs;
      if (n || this.nv) for (let k = 0; k < 4; k++) if (!this.unstick(pos, feet + (S.grounded || delta.y <= 0 ? step : .12), feet + h, r, n, R)) break;
      if (S.grounded && delta.y <= 0) { const y = this.floor(pos, r, feet + step, n); if (y > feet || feet - y < step) feet = y; } // follow stairs inside one long move
    }
    // people push each other softly; vehicles were handled as boxes
    if (o.entities !== false) { const c = P.dynamics.collect(pos.x, pos.z, r + 1.2), near = P.dynamics.near; for (let i = 0; i < c; i++) { const e = near[i]; if (e.pos === pos || (skip && skip(e)) || !e.alive || P.bodyOf.has(e)) continue; if (e.pos.y > pos.y + h || e.pos.y + (e.height || 1.8) < pos.y + step) continue; const er = e.kind === 'ped' ? .3 : (e.radius || .4), q = r + er, x = pos.x - e.pos.x, z = pos.z - e.pos.z, d2 = x * x + z * z; if (d2 >= q * q) continue; const d = Math.sqrt(d2) || 1e-4, soft = e.kind === 'ped' ? .5 : 1, m = (q - d) * soft; pos.x += (d > 1e-3 ? x / d : 1) * m; pos.z += z / d * m; R.hitEntity = e; } if (R.hitEntity && n) this.unstick(pos, feet + step, feet + h, r, n, R); }
    // vertical
    let y = feet + delta.y; if (delta.y > 0) { let lid = Infinity; for (let i = 0; i < n; i++) { const s = LIST[i]; if (s.x0 > pos.x + r || s.x1 < pos.x - r || s.z0 > pos.z + r || s.z1 < pos.z - r) continue; if (s.type === MESH) { const t = st.tree(s).raycast(pos.x, feet + h * .6, pos.z, 0, 1, 0, h * .4 + delta.y, N, .3); if (t >= 0) lid = Math.min(lid, feet + h * .6 + t); } else if (s.y0 >= feet + h - .15 && s.y0 < y + h) { const X = pos.x - s.cx, Z = pos.z - s.cz; if (s.type === CYL ? X * X + Z * Z < (s.r + r) ** 2 : Math.abs(X * s.c - Z * s.s) < s.hx + r * .7 && Math.abs(X * s.s + Z * s.c) < s.hz + r * .7) lid = Math.min(lid, s.y0); } } if (y + h > lid) { y = Math.max(feet, lid - h); R.ceiling = true; } }
    const g = this.floor(pos, r, Math.max(feet, y) + (S.grounded || delta.y <= 0 ? step : .15), n); let grounded = false;
    if (y <= g + .02) { y = g; grounded = true; } else if (S.grounded && delta.y <= 0 && y - g < Math.min(step, .06 + L * 1.3 + .18)) { y = g; grounded = true; } // stick to stairs and slopes going down
    pos.y = y; R.stepped = grounded ? y - feet0 : 0; R.grounded = grounded; R.groundY = g; const kind = this.kind; S.grounded = grounded; S.lastY = pos.y; S.plat = S.body = null; R.platform = null;
    if (kind) { R.normal.set(F.nx, F.ny, F.nz); R.surface = kind === 2 ? 'metal' : F.shape.surface || 'wood'; if (grounded) { if (kind === 2) { S.body = this.fb; R.platform = this.fb.entity; this.fb.localPoint(pos, this.tmp); S.lx = this.tmp.x; S.ly = this.tmp.y; S.lz = this.tmp.z; } else { const s = F.shape; if (s.type !== MESH) { S.plat = s; const X = pos.x - s.cx, Z = pos.z - s.cz; S.lx = X * s.c - Z * s.s; S.lz = X * s.s + Z * s.c; S.ly = s.y1; R.platform = s.entity; } } } }
    else if (W) { R.normal.copy(W.normalAt(pos.x, pos.z)); const w = W.waterAt?.(pos.x, pos.z); R.surface = w != null && w > g + .15 ? 'water' : W.surfaceAt(pos.x, pos.z); }
    R.slope = R.normal.y; return R;
  }
  // One horizontal relaxation pass. y0..y1 is the part of the body that walls can block. Returns true if anything moved.
  unstick(pos, y0, y1, r, n, R) {
    let moved = false; if (y0 > y1 - .2) y0 = y1 - .2; const st = this.P.statics;
    const out = (nx, nz, d, e) => { pos.x += nx * d; pos.z += nz * d; moved = true; if (R) { R.hitWall = true; R.wallNormal.set(nx, 0, nz); if (e) R.hitEntity = e; } };
    for (let i = 0; i < n; i++) {
      const s = LIST[i]; if (s.y0 >= y1 || s.y1 <= y0 || s.x0 > pos.x + r || s.x1 < pos.x - r || s.z0 > pos.z + r || s.z1 < pos.z - r) continue; const px = pos.x - s.cx, pz = pos.z - s.cz;
      if (s.type === CYL) { const q = s.r + r, d2 = px * px + pz * pz; if (d2 < q * q - 1e-7) { const d = Math.sqrt(d2); d > 1e-4 ? out(px / d, pz / d, q - d, s.entity) : out(1, 0, q, s.entity); } }
      else if (s.type === MESH) {
        const k = Math.min(TRI.length, st.tree(s).query(pos.x - r, y0, pos.z - r, pos.x + r, y1, pos.z + r, TRI)); for (let q = 0; q < k; q++) this.triangle(pos, s, TRI[q], y0, y1, r, out);
      } else this.rect(pos, px * s.c - pz * s.s, px * s.s + pz * s.c, s.hx, s.hz, s.s, s.c, r, out, s.entity);
    }
    for (let i = 0; i < this.nv; i++) { const v = DV[i]; if (v.y0 >= y1 || v.y1 <= y0) continue; const px = pos.x - v.cx, pz = pos.z - v.cz; this.rect(pos, px * v.c - pz * v.s, px * v.s + pz * v.c, v.hx, v.hz, v.s, v.c, r, out, v.e); }
    return moved;
  }
  rect(pos, lx, lz, hx, hz, s, c, r, out, e) {
    const qx = lx < -hx ? -hx : lx > hx ? hx : lx, qz = lz < -hz ? -hz : lz > hz ? hz : lz; let nx = lx - qx, nz = lz - qz; const d2 = nx * nx + nz * nz; if (d2 >= r * r - 1e-7) return; let d;
    if (d2 > 1e-10) { d = Math.sqrt(d2); nx /= d; nz /= d; d = r - d; } else { const X = hx - Math.abs(lx), Z = hz - Math.abs(lz); if (X < Z) { nx = lx < 0 ? -1 : 1; nz = 0; d = X + r; } else { nx = 0; nz = lz < 0 ? -1 : 1; d = Z + r; } }
    out(nx * c + nz * s, -nx * s + nz * c, d, e);
  }
  triangle(pos, s, t, y0, y1, r, out) { // clip to the body's height band, then 2D circle against the footprint
    const B = s.bvh; B.normal(t, N); if (Math.abs(N.ny) > .62) return; const T = B.tris, o = t * 9; let n = 3, a = PA, b = PB; for (let i = 0; i < 9; i++) a[i] = T[o + i];
    for (let e = 0; e < 2 && n; e++) { const sg = e ? 1 : -1, H = e ? y1 : -y0; let m = 0; for (let k = 0; k < n; k++) { const i = k * 3, j = ((k + 1) % n) * 3, d0 = a[i + 1] * sg - H, d1 = a[j + 1] * sg - H; if (d0 <= 0) { b[m * 3] = a[i]; b[m * 3 + 1] = a[i + 1]; b[m * 3 + 2] = a[i + 2]; m++; } if (d0 * d1 < 0) { const q = d0 / (d0 - d1); for (let c = 0; c < 3; c++) b[m * 3 + c] = a[i + c] + (a[j + c] - a[i + c]) * q; m++; } } n = m; const q = a; a = b; b = q; }
    if (n < 2) return; let best = Infinity, bx = 0, bz = 0; for (let k = 0; k < n; k++) { const i = k * 3, j = ((k + 1) % n) * 3, ex = a[j] - a[i], ez = a[j + 2] - a[i + 2], l = ex * ex + ez * ez, q = l > 1e-12 ? Math.max(0, Math.min(1, ((pos.x - a[i]) * ex + (pos.z - a[i + 2]) * ez) / l)) : 0, x = pos.x - a[i] - ex * q, z = pos.z - a[i + 2] - ez * q, d = x * x + z * z; if (d < best) { best = d; bx = x; bz = z; } }
    if (best >= r * r - 1e-7) return; const d = Math.sqrt(best), l = Math.hypot(N.nx, N.nz) || 1; if (d < 1e-3) { out(N.nx / l, N.nz / l, r, s.entity); return; } out(bx / d, bz / d, r - d, s.entity);
  }
  // Shove an entity sideways without putting it through a wall.
  push(e, x, z) { const r = e.radius ? Math.min(e.radius, .5) : .35, n = this.P.statics.gather(e.pos.x - r - Math.abs(x), e.pos.y, e.pos.z - r - Math.abs(z), e.pos.x + r + Math.abs(x), e.pos.y + 1.8, e.pos.z + r + Math.abs(z), LIST); e.pos.x += x; e.pos.z += z; this.nv = 0; for (let k = 0; k < 3; k++) if (!this.unstick(e.pos, e.pos.y + .42, e.pos.y + (e.height || 1.8), r, n, null)) break; }
}
const ZERO = { x: 0, y: 0, z: 0 };
