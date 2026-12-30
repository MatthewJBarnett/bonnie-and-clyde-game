// Static (and kinematic) shapes in a two-level spatial hash, plus ray and floor queries.
import * as THREE from 'three';
import { BVH } from './bvh.js';
export const BOX = 0, CYL = 1, MESH = 2;
const SMALL = 8, BIG = 64, OFF = 32768, key = (i, j) => (i + OFF) * 65536 + (j + OFF);
const H = { nx: 0, ny: 1, nz: 0, tri: 0 };

function bake(root) { // Object3D / InstancedMesh / Group -> Float32Array of world triangles
  root.updateWorldMatrix(true, true); const out = []; const v = new THREE.Vector3(), m = new THREE.Matrix4(); let surface = null;
  root.traverse(o => {
    if (!o.isMesh || o.userData.noCollide) return; surface ||= o.userData.surface; const g = o.geometry, p = g.attributes.position, ix = g.index, n = ix ? ix.count : p.count;
    for (let k = 0, c = o.isInstancedMesh ? o.count : 1; k < c; k++) {
      m.copy(o.matrixWorld); if (o.isInstancedMesh) { const im = new THREE.Matrix4(); o.getMatrixAt(k, im); m.multiply(im); }
      for (let i = 0; i + 2 < n; i += 3) for (let j = 0; j < 3; j++) { v.fromBufferAttribute(p, ix ? ix.getX(i + j) : i + j).applyMatrix4(m); out.push(v.x, v.y, v.z); }
    }
  });
  return { tris: new Float32Array(out), surface };
}

export class Statics {
  constructor() { this.small = new Map(); this.big = new Map(); this.stamp = 1; this.count = 0; this.now = 0; this.pool = new Int32Array(8192); this.byEntity = new Map(); }
  add(o) {
    const s = { type: BOX, cx: 0, cy: 0, cz: 0, hx: 0, hy: 0, hz: 0, s: 0, c: 1, r: 0, x0: 0, y0: 0, z0: 0, x1: 0, y1: 0, z1: 0, stamp: 0, entity: o.entity || null, tag: o.tag ?? null, surface: o.surface || null,
      noBullets: !!o.noBullets, breakSpeed: o.breakSpeed || 0, onBreak: o.onBreak || null, tris: null, bvh: null, enabled: true, removed: false, vx: 0, vz: 0, vy: 0, w: 0, heading: 0, movedAt: -1, cells: null, big: false };
    if (o.type === 'mesh') {
      const b = o.triangles ? { tris: Float32Array.from(o.triangles) } : bake(o.mesh); s.type = MESH; s.tris = b.tris; s.surface ||= b.surface;
      let x0 = Infinity, y0 = Infinity, z0 = Infinity, x1 = -Infinity, y1 = -Infinity, z1 = -Infinity; const T = s.tris;
      for (let i = 0; i < T.length; i += 3) { x0 = Math.min(x0, T[i]); x1 = Math.max(x1, T[i]); y0 = Math.min(y0, T[i + 1]); y1 = Math.max(y1, T[i + 1]); z0 = Math.min(z0, T[i + 2]); z1 = Math.max(z1, T[i + 2]); }
      if (!T.length) { x0 = y0 = z0 = x1 = y1 = z1 = 0; }
      s.x0 = x0; s.y0 = y0; s.z0 = z0; s.x1 = x1; s.y1 = y1; s.z1 = z1; s.cx = (x0 + x1) / 2; s.cy = (y0 + y1) / 2; s.cz = (z0 + z1) / 2;
    } else if (o.type === 'cylinder') { // pos is the base centre
      s.type = CYL; s.r = o.radius; s.hy = o.height / 2; s.cx = o.pos.x; s.cy = o.pos.y + s.hy; s.cz = o.pos.z; this.bounds(s);
    } else { s.hx = Math.abs(o.half.x); s.hy = Math.abs(o.half.y); s.hz = Math.abs(o.half.z); s.cx = o.pos.x; s.cy = o.pos.y; s.cz = o.pos.z; s.heading = o.heading || 0; s.s = Math.sin(s.heading); s.c = Math.cos(s.heading); this.bounds(s); }
    if (!Number.isFinite(s.x0 + s.x1 + s.z0 + s.z1 + s.y0 + s.y1)) throw new Error('physics.addStatic: non-finite shape ' + o.type + ' ' + (o.tag || ''));
    this.insert(s); this.count++;
    if (s.entity) this.byEntity.set(s.entity, (this.byEntity.get(s.entity) || 0) + 1);
    const self = this;
    return { shape: s, get enabled() { return s.enabled; }, set enabled(v) { s.enabled = v; }, remove() { self.remove(s); }, setPose(p, h) { self.setPose(s, p, h); } };
  }
  bounds(s) { const ex = s.type === CYL ? s.r : Math.abs(s.c) * s.hx + Math.abs(s.s) * s.hz, ez = s.type === CYL ? s.r : Math.abs(s.s) * s.hx + Math.abs(s.c) * s.hz; s.x0 = s.cx - ex; s.x1 = s.cx + ex; s.z0 = s.cz - ez; s.z1 = s.cz + ez; s.y0 = s.cy - s.hy; s.y1 = s.cy + s.hy; }
  insert(s) {
    s.big = Math.max(s.x1 - s.x0, s.z1 - s.z0) > 40; const C = s.big ? BIG : SMALL, m = s.big ? this.big : this.small;
    const a = Math.floor(s.x0 / C), b = Math.floor(s.x1 / C), c = Math.floor(s.z0 / C), d = Math.floor(s.z1 / C); s.cells = [a, b, c, d];
    for (let i = a; i <= b; i++) for (let j = c; j <= d; j++) { const k = key(i, j); let l = m.get(k); if (!l) m.set(k, l = []); l.push(s); }
  }
  extract(s) {
    const [a, b, c, d] = s.cells, m = s.big ? this.big : this.small;
    for (let i = a; i <= b; i++) for (let j = c; j <= d; j++) { const k = key(i, j), l = m.get(k), n = l ? l.indexOf(s) : -1; if (n >= 0) { l[n] = l[l.length - 1]; l.pop(); if (!l.length) m.delete(k); } }
  }
  remove(s) { if (s.removed) return; s.removed = true; s.enabled = false; this.extract(s); this.count--; if (s.entity) { const n = this.byEntity.get(s.entity) - 1; n > 0 ? this.byEntity.set(s.entity, n) : this.byEntity.delete(s.entity); } }
  setPose(s, p, heading) {
    if (s.removed) return; if (s.type === MESH) throw new Error('physics: mesh statics cannot move; use boxes');
    const cy = s.type === CYL ? p.y + s.hy : p.y, h = heading ?? s.heading, dt = this.now - s.movedAt;
    if (s.movedAt >= 0 && dt > 1e-5 && dt < .5) { s.vx = (p.x - s.cx) / dt; s.vy = (cy - s.cy) / dt; s.vz = (p.z - s.cz) / dt; let a = h - s.heading; a = Math.atan2(Math.sin(a), Math.cos(a)); s.w = a / dt; if (Math.hypot(s.vx, s.vy, s.vz) > 90) s.vx = s.vy = s.vz = s.w = 0; } else if (dt > .5 || s.movedAt < 0) s.vx = s.vy = s.vz = s.w = 0;
    s.movedAt = this.now; s.cx = p.x; s.cy = cy; s.cz = p.z; s.heading = h; s.s = Math.sin(h); s.c = Math.cos(h); this.bounds(s);
    const C = s.big ? BIG : SMALL, k = s.cells;
    if (k[0] !== Math.floor(s.x0 / C) || k[1] !== Math.floor(s.x1 / C) || k[2] !== Math.floor(s.z0 / C) || k[3] !== Math.floor(s.z1 / C)) { this.extract(s); this.insert(s); }
  }
  moving(s) { return s.movedAt >= 0 && this.now - s.movedAt < .12; }
  tree(s) { return s.bvh ||= new BVH(s.tris); }
  // Fill `out` with enabled shapes whose AABB overlaps. Returns count.
  gather(x0, y0, z0, x1, y1, z1, out) {
    const st = ++this.stamp; let n = 0;
    for (let lv = 0; lv < 2; lv++) {
      const m = lv ? this.big : this.small, C = lv ? BIG : SMALL; if (!m.size) continue;
      const a = Math.floor(x0 / C), b = Math.floor(x1 / C), c = Math.floor(z0 / C), d = Math.floor(z1 / C);
      for (let i = a; i <= b; i++) for (let j = c; j <= d; j++) {
        const l = m.get(key(i, j)); if (!l) continue;
        for (let k = 0; k < l.length; k++) { const s = l[k]; if (s.stamp === st || !s.enabled) continue; s.stamp = st; if (s.x0 <= x1 && s.x1 >= x0 && s.z0 <= z1 && s.z1 >= z0 && s.y0 <= y1 && s.y1 >= y0) out[n++] = s; }
      }
    }
    return n;
  }
  rayShape(s, ox, oy, oz, dx, dy, dz, max, h) {
    if (s.type === MESH) { if (slab(s.x0 - ox, s.x1 - ox, s.y0 - oy, s.y1 - oy, s.z0 - oz, s.z1 - oz, dx, dy, dz, max, null) < 0) return -1; return this.tree(s).raycast(ox, oy, oz, dx, dy, dz, max, h); }
    const px = ox - s.cx, py = oy - s.cy, pz = oz - s.cz;
    if (s.type === CYL) return rayCyl(px, py, pz, dx, dy, dz, s.r, -s.hy, s.hy, max, h);
    const lx = px * s.c - pz * s.s, lz = px * s.s + pz * s.c, ex = dx * s.c - dz * s.s, ez = dx * s.s + dz * s.c;
    const t = slab(-s.hx - lx, s.hx - lx, -s.hy - py, s.hy - py, -s.hz - lz, s.hz - lz, ex, dy, ez, max, h);
    if (t >= 0) { const nx = h.nx, nz = h.nz; h.nx = nx * s.c + nz * s.s; h.nz = -nx * s.s + nz * s.c; }
    return t;
  }
  // DDA through both grid levels. opts: ignore predicate (shape)->skip. Returns distance or -1, fills res {shape,nx,ny,nz}
  raycast(ox, oy, oz, dx, dy, dz, max, skip, res, any) {
    const st = ++this.stamp; let best = max, hit = null;
    for (let lv = 0; lv < 2; lv++) {
      const m = lv ? this.big : this.small, C = lv ? BIG : SMALL; if (!m.size) continue;
      let i = Math.floor(ox / C), j = Math.floor(oz / C); const si = dx > 0 ? 1 : -1, sj = dz > 0 ? 1 : -1;
      const tdx = Math.abs(dx) > 1e-9 ? C / Math.abs(dx) : Infinity, tdz = Math.abs(dz) > 1e-9 ? C / Math.abs(dz) : Infinity;
      let tx = tdx === Infinity ? Infinity : ((dx > 0 ? (i + 1) * C : i * C) - ox) / dx, tz = tdz === Infinity ? Infinity : ((dz > 0 ? (j + 1) * C : j * C) - oz) / dz, t = 0;
      while (t <= best) {
        const l = m.get(key(i, j));
        if (l) for (let k = 0; k < l.length; k++) {
          const s = l[k]; if (s.stamp === st || !s.enabled) continue; s.stamp = st;
          if (skip && skip(s)) continue;
          const d = this.rayShape(s, ox, oy, oz, dx, dy, dz, best, H);
          if (d >= 0 && d < best) { best = d; hit = s; if (res) { res.nx = H.nx; res.ny = H.ny; res.nz = H.nz; } if (any) return d; }
        }
        if (tx < tz) { t = tx; tx += tdx; i += si; } else { t = tz; tz += tdz; j += sj; }
      }
    }
    if (res) res.shape = hit; return hit ? best : -1;
  }
  // Highest walkable top under (x,z) with y <= maxY, among shapes list[0..n). rad>0 lets a foot overhang edges.
  floorIn(list, n, x, z, rad, maxY, minY, res) {
    let best = -Infinity; res.shape = null;
    for (let i = 0; i < n; i++) {
      const s = list[i]; if (!s.enabled || s.y0 > maxY || s.y1 < minY || s.x0 > x + rad || s.x1 < x - rad || s.z0 > z + rad || s.z1 < z - rad) continue;
      if (s.type === MESH) {
        const top = Math.min(maxY, s.y1 + .01); const t = this.tree(s).raycast(x, top, z, 0, -1, 0, Math.max(.001, top - minY), H, .5);
        let y = t >= 0 ? top - t : -Infinity, nx = H.nx, ny = H.ny, nz = H.nz;
        if (y === -Infinity && rad > 0) for (let k = 0; k < 4; k++) { const u = this.tree(s).raycast(x + (k & 1 ? rad : -rad) * .7, top, z + (k & 2 ? rad : -rad) * .7, 0, -1, 0, Math.max(.001, top - minY), H, .5); if (u >= 0 && top - u > y) { y = top - u; nx = H.nx; ny = H.ny; nz = H.nz; } }
        if (y > best) { best = y; res.shape = s; res.nx = nx; res.ny = ny; res.nz = nz; } continue;
      }
      if (s.y1 > maxY || s.y1 <= best) continue; const px = x - s.cx, pz = z - s.cz;
      if (s.type === CYL) { const r = s.r + rad; if (px * px + pz * pz > r * r) continue; }
      else { const ax = Math.max(0, Math.abs(px * s.c - pz * s.s) - s.hx), az = Math.max(0, Math.abs(px * s.s + pz * s.c) - s.hz); if (ax * ax + az * az > rad * rad) continue; }
      best = s.y1; res.shape = s; res.nx = 0; res.ny = 1; res.nz = 0;
    }
    return best;
  }
}
// Ray (from origin) against box given relative to the origin. Inside -> miss, so things can shoot out of a volume.
export function slab(x0, x1, y0, y1, z0, z1, dx, dy, dz, max, h) {
  let n = -Infinity, f = Infinity, ax = 0;
  if (Math.abs(dx) < 1e-9) { if (x0 > 0 || x1 < 0) return -1; } else { const i = 1 / dx, a = Math.min(x0 * i, x1 * i), b = Math.max(x0 * i, x1 * i); if (a > n) { n = a; ax = 0; } if (b < f) f = b; }
  if (Math.abs(dy) < 1e-9) { if (y0 > 0 || y1 < 0) return -1; } else { const i = 1 / dy, a = Math.min(y0 * i, y1 * i), b = Math.max(y0 * i, y1 * i); if (a > n) { n = a; ax = 1; } if (b < f) f = b; }
  if (Math.abs(dz) < 1e-9) { if (z0 > 0 || z1 < 0) return -1; } else { const i = 1 / dz, a = Math.min(z0 * i, z1 * i), b = Math.max(z0 * i, z1 * i); if (a > n) { n = a; ax = 2; } if (b < f) f = b; }
  if (n > f || f < 0 || n > max) return -1; if (n < 0) return h ? -1 : 0;
  if (h) { h.nx = ax === 0 ? -Math.sign(dx) : 0; h.ny = ax === 1 ? -Math.sign(dy) : 0; h.nz = ax === 2 ? -Math.sign(dz) : 0; } return n;
}
export function rayCyl(px, py, pz, dx, dy, dz, r, y0, y1, max, h) { // vertical cylinder at origin
  const a = dx * dx + dz * dz, c = px * px + pz * pz - r * r; if (c <= 0 && py >= y0 && py <= y1) return -1;
  if (a > 1e-12 && c > 0) { const b = px * dx + pz * dz, q = b * b - a * c; if (q < 0) return -1; const t = (-b - Math.sqrt(q)) / a, y = py + dy * t; if (t >= 0 && t <= max && y >= y0 && y <= y1) { h.nx = (px + dx * t) / r; h.ny = 0; h.nz = (pz + dz * t) / r; return t; } }
  if (Math.abs(dy) > 1e-9) { const t = ((dy > 0 ? y0 : y1) - py) / dy; if (t >= 0 && t <= max) { const x = px + dx * t, z = pz + dz * t; if (x * x + z * z <= r * r) { h.nx = 0; h.ny = dy > 0 ? -1 : 1; h.nz = 0; return t; } } }
  return -1;
}
