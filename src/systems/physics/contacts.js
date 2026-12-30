// Contact manifolds. An OBB is {p:[x,y,z], a:[9] (three unit axes in rows), h:[hx,hy,hz]}. Normals point from the other shape toward A.
export const makeObb = () => ({ p: new Float64Array(3), a: new Float64Array(9), h: new Float64Array(3) });
export class Manifold {
  constructor() { this.list = []; this.n = 0; }
  clear() { this.n = 0; }
  push(px, py, pz, nx, ny, nz, depth) {
    const c = this.list[this.n] ||= { px: 0, py: 0, pz: 0, nx: 0, ny: 0, nz: 0, depth: 0, share: 1, shape: null, entity: null, body: null, vn: 0, jn: 0, jt1: 0, jt2: 0, mu: .4, bounce: 0, svx: 0, svy: 0, svz: 0, mn: 0, mt1: 0, mt2: 0, t1x: 0, t1y: 0, t1z: 0, t2x: 0, t2y: 0, t2z: 0, soft: 1 }; this.n++;
    c.px = px; c.py = py; c.pz = pz; c.nx = nx; c.ny = ny; c.nz = nz; c.depth = depth; c.shape = c.entity = c.body = null; c.jn = c.jt1 = c.jt2 = 0; c.svx = c.svy = c.svz = 0; c.share = 1; c.mu = .4; c.soft = 1; return c;
  }
}
const D = new Float64Array(3), P1 = new Float64Array(48), P2 = new Float64Array(48);
export function boxBox(A, B, M) {
  const a = A.a, b = B.a, ha = A.h, hb = B.h; D[0] = A.p[0] - B.p[0]; D[1] = A.p[1] - B.p[1]; D[2] = A.p[2] - B.p[2];
  let best = Infinity, score = Infinity, kind = -1, bx = 0, by = 0, bz = 0;
  for (let k = 0; k < 15; k++) {
    let x, y, z;
    if (k < 3) { x = a[k * 3]; y = a[k * 3 + 1]; z = a[k * 3 + 2]; } else if (k < 6) { const o = (k - 3) * 3; x = b[o]; y = b[o + 1]; z = b[o + 2]; }
    else { const i = ((k - 6) / 3 | 0) * 3, j = ((k - 6) % 3) * 3; x = a[i + 1] * b[j + 2] - a[i + 2] * b[j + 1]; y = a[i + 2] * b[j] - a[i] * b[j + 2]; z = a[i] * b[j + 1] - a[i + 1] * b[j]; const l = Math.sqrt(x * x + y * y + z * z); if (l < .02) continue; x /= l; y /= l; z /= l; }
    const ra = ha[0] * Math.abs(a[0] * x + a[1] * y + a[2] * z) + ha[1] * Math.abs(a[3] * x + a[4] * y + a[5] * z) + ha[2] * Math.abs(a[6] * x + a[7] * y + a[8] * z);
    const rb = hb[0] * Math.abs(b[0] * x + b[1] * y + b[2] * z) + hb[1] * Math.abs(b[3] * x + b[4] * y + b[5] * z) + hb[2] * Math.abs(b[6] * x + b[7] * y + b[8] * z);
    const d = D[0] * x + D[1] * y + D[2] * z, o = ra + rb - Math.abs(d); if (o <= 0) return 0;
    const sc = k < 6 ? o + (k < 3 ? .004 : 0) : o * 1.08 + .03; // prefer static faces, then own faces, then edges
    if (sc < score) { score = sc; best = o; kind = k; const s = d < 0 ? -1 : 1; bx = x * s; by = y * s; bz = z * s; }
  }
  const n0 = M.n;
  if (kind >= 6) { // edge-edge: midpoint of the two support points
    let px = A.p[0], py = A.p[1], pz = A.p[2], qx = B.p[0], qy = B.p[1], qz = B.p[2]; const i = (kind - 6) / 3 | 0, j = (kind - 6) % 3;
    for (let k = 0; k < 3; k++) { if (k !== i) { const s = (a[k * 3] * bx + a[k * 3 + 1] * by + a[k * 3 + 2] * bz > 0 ? -1 : 1) * ha[k]; px += a[k * 3] * s; py += a[k * 3 + 1] * s; pz += a[k * 3 + 2] * s; } if (k !== j) { const s = (b[k * 3] * bx + b[k * 3 + 1] * by + b[k * 3 + 2] * bz > 0 ? 1 : -1) * hb[k]; qx += b[k * 3] * s; qy += b[k * 3 + 1] * s; qz += b[k * 3 + 2] * s; } }
    // closest points of the two lines
    const ux = a[i * 3], uy = a[i * 3 + 1], uz = a[i * 3 + 2], vx = b[j * 3], vy = b[j * 3 + 1], vz = b[j * 3 + 2], wx = px - qx, wy = py - qy, wz = pz - qz, uv = ux * vx + uy * vy + uz * vz, du = ux * wx + uy * wy + uz * wz, dv = vx * wx + vy * wy + vz * wz, den = 1 - uv * uv || 1;
    let s = (uv * dv - du) / den, t = (dv - uv * du) / den; s = Math.max(-ha[i], Math.min(ha[i], s)); t = Math.max(-hb[j], Math.min(hb[j], t));
    M.push((px + ux * s + qx + vx * t) / 2, (py + uy * s + qy + vy * t) / 2, (pz + uz * s + qz + vz * t) / 2, bx, by, bz, best); return 1;
  }
  // Face case: R = reference box, I = incident. n points out of the reference box.
  const refA = kind < 3, R = refA ? A : B, I = refA ? B : A, ra = R.a, ia = I.a, rk = refA ? kind : kind - 3, s = refA ? -1 : 1, nx = bx * s, ny = by * s, nz = bz * s;
  let ik = 0, id = 0; for (let k = 0; k < 3; k++) { const d = ia[k * 3] * nx + ia[k * 3 + 1] * ny + ia[k * 3 + 2] * nz; if (Math.abs(d) > Math.abs(id)) { id = d; ik = k; } }
  const is = id > 0 ? -1 : 1, u = (ik + 1) % 3, v = (ik + 2) % 3; let n = 4, src = P1, dst = P2;
  for (let k = 0; k < 4; k++) { const su = (k === 0 || k === 3 ? -1 : 1) * I.h[u], sv = (k < 2 ? -1 : 1) * I.h[v]; for (let c = 0; c < 3; c++) src[k * 3 + c] = I.p[c] + ia[ik * 3 + c] * is * I.h[ik] + ia[u * 3 + c] * su + ia[v * 3 + c] * sv; }
  for (let e = 0; e < 4 && n; e++) {
    const q = (rk + 1 + (e >> 1)) % 3, sg = e & 1 ? -1 : 1, ax = ra[q * 3] * sg, ay = ra[q * 3 + 1] * sg, az = ra[q * 3 + 2] * sg, off = ax * R.p[0] + ay * R.p[1] + az * R.p[2] + R.h[q]; let m = 0;
    for (let k = 0; k < n; k++) {
      const i = k * 3, j = ((k + 1) % n) * 3, d0 = ax * src[i] + ay * src[i + 1] + az * src[i + 2] - off, d1 = ax * src[j] + ay * src[j + 1] + az * src[j + 2] - off;
      if (d0 <= 0) { dst[m * 3] = src[i]; dst[m * 3 + 1] = src[i + 1]; dst[m * 3 + 2] = src[i + 2]; m++; }
      if (d0 * d1 < 0) { const t = d0 / (d0 - d1); dst[m * 3] = src[i] + (src[j] - src[i]) * t; dst[m * 3 + 1] = src[i + 1] + (src[j + 1] - src[i + 1]) * t; dst[m * 3 + 2] = src[i + 2] + (src[j + 2] - src[i + 2]) * t; m++; }
    }
    n = m; const t = src; src = dst; dst = t;
  }
  const off = nx * R.p[0] + ny * R.p[1] + nz * R.p[2] + R.h[rk];
  for (let k = 0; k < n; k++) { const x = src[k * 3], y = src[k * 3 + 1], z = src[k * 3 + 2], d = off - (nx * x + ny * y + nz * z); if (d > 0) M.push(x, y, z, bx, by, bz, Math.min(d, best + .02)); }
  if (M.n === n0) M.push((A.p[0] + B.p[0]) / 2, (A.p[1] + B.p[1]) / 2, (A.p[2] + B.p[2]) / 2, bx, by, bz, best);
  return M.n - n0;
}
// Vertical cylinder (axis from y0 to y1 at x,z, radius r) against OBB A.
export function boxCylinder(A, x, z, r, y0, y1, M) {
  const a = A.a, h = A.h, n0 = M.n; const e = r * .3; // round caps slightly so a low post still meets the bumper cleanly
  let ox = x - A.p[0], oy = y0 + Math.min(e, (y1 - y0) * .25) - A.p[1], oz = z - A.p[2]; const len = Math.max(.01, y1 - y0 - 2 * Math.min(e, (y1 - y0) * .25));
  const l0 = a[0] * ox + a[1] * oy + a[2] * oz, l1 = a[3] * ox + a[4] * oy + a[5] * oz, l2 = a[6] * ox + a[7] * oy + a[8] * oz, d0 = a[1] * len, d1 = a[4] * len, d2 = a[7] * len;
  // nearest t on the segment to the box: convex, so ternary search is exact enough
  const f = t => { const p = l0 + d0 * t, q = l1 + d1 * t, s = l2 + d2 * t, X = Math.max(0, Math.abs(p) - h[0]), Y = Math.max(0, Math.abs(q) - h[1]), Z = Math.max(0, Math.abs(s) - h[2]); return X * X + Y * Y + Z * Z; };
  let lo = 0, hi = 1; for (let k = 0; k < 18; k++) { const m = lo + (hi - lo) / 3, q = hi - (hi - lo) / 3; if (f(m) <= f(q)) hi = q; else lo = m; }
  let t = (lo + hi) / 2, D2 = f(t); if (D2 > r * r) return 0;
  if (D2 < 1e-9) { // axis passes through the box: use the middle of the overlapped span
    let a0 = 0, a1 = 1; const cl = (p, d, H) => { if (Math.abs(d) < 1e-6) return; const u = (-H - p) / d, w = (H - p) / d; a0 = Math.max(a0, Math.min(u, w)); a1 = Math.min(a1, Math.max(u, w)); }; cl(l0, d0, h[0]); cl(l1, d1, h[1]); cl(l2, d2, h[2]); if (a1 >= a0) t = (a0 + a1) / 2;
  }
  const p = l0 + d0 * t, q = l1 + d1 * t, s = l2 + d2 * t; let nx, ny, nz, depth, cx = Math.max(-h[0], Math.min(h[0], p)), cy = Math.max(-h[1], Math.min(h[1], q)), cz = Math.max(-h[2], Math.min(h[2], s));
  if (D2 >= 1e-9) { const d = Math.sqrt(D2); nx = (cx - p) / d; ny = (cy - q) / d; nz = (cz - s) / d; depth = r - d; }
  else { const X = h[0] - Math.abs(p), Z = h[2] - Math.abs(s), up = y1 - A.p[1] < 0 ? h[1] + (y1 - A.p[1]) : Infinity; ny = 0; if (up < X && up < Z) { nx = nz = 0; ny = 1; depth = up; } else if (X < Z) { nx = p > 0 ? -1 : 1; nz = 0; depth = X + r; } else { nz = s > 0 ? -1 : 1; nx = 0; depth = Z + r; } }
  M.push(A.p[0] + a[0] * cx + a[3] * cy + a[6] * cz, A.p[1] + a[1] * cx + a[4] * cy + a[7] * cz, A.p[2] + a[2] * cx + a[5] * cy + a[8] * cz, a[0] * nx + a[3] * ny + a[6] * nz, a[1] * nx + a[4] * ny + a[7] * nz, a[2] * nx + a[5] * ny + a[8] * nz, depth);
  return M.n - n0;
}
// One triangle against OBB A: clip to the box, then push out along the cheapest of (triangle normal, box faces).
const N = { nx: 0, ny: 0, nz: 0 };
export function boxTriangle(A, T, o, M) {
  const a = A.a, h = A.h; let n = 3, src = P1, dst = P2;
  for (let k = 0; k < 3; k++) { const x = T[o + k * 3] - A.p[0], y = T[o + k * 3 + 1] - A.p[1], z = T[o + k * 3 + 2] - A.p[2]; for (let c = 0; c < 3; c++) src[k * 3 + c] = a[c * 3] * x + a[c * 3 + 1] * y + a[c * 3 + 2] * z; }
  const ux = src[3] - src[0], uy = src[4] - src[1], uz = src[5] - src[2], vx = src[6] - src[0], vy = src[7] - src[1], vz = src[8] - src[2]; let x = uy * vz - uz * vy, y = uz * vx - ux * vz, z = ux * vy - uy * vx; const l = Math.sqrt(x * x + y * y + z * z); if (l < 1e-9) return 0; x /= l; y /= l; z /= l;
  let pd = x * src[0] + y * src[1] + z * src[2]; if (pd > 0) { x = -x; y = -y; z = -z; pd = -pd; } // normal faces the box centre
  const ext = h[0] * Math.abs(x) + h[1] * Math.abs(y) + h[2] * Math.abs(z); if (-pd > ext) return 0;
  for (let e = 0; e < 6 && n; e++) { const c = e >> 1, s = e & 1 ? -1 : 1, H = h[c]; let m = 0;
    for (let k = 0; k < n; k++) { const i = k * 3, j = ((k + 1) % n) * 3, d0 = src[i + c] * s - H, d1 = src[j + c] * s - H; if (d0 <= 0) { dst[m * 3] = src[i]; dst[m * 3 + 1] = src[i + 1]; dst[m * 3 + 2] = src[i + 2]; m++; } if (d0 * d1 < 0) { const t = d0 / (d0 - d1); for (let q = 0; q < 3; q++) dst[m * 3 + q] = src[i + q] + (src[j + q] - src[i + q]) * t; m++; } }
    n = m; const t = src; src = dst; dst = t; }
  if (!n) return 0;
  let depth = ext + pd, best = depth; N.nx = x; N.ny = y; N.nz = z; // depth along own normal
  for (let e = 0; e < 6; e++) { const c = e >> 1, s = e & 1 ? -1 : 1; let mn = Infinity; for (let k = 0; k < n; k++) mn = Math.min(mn, src[k * 3 + c] * s); const d = h[c] - mn; if (d + .05 < best) { best = d; N.nx = N.ny = N.nz = 0; if (c === 0) N.nx = -s; else if (c === 1) N.ny = -s; else N.nz = -s; } }
  let cx = 0, cy = 0, cz = 0; for (let k = 0; k < n; k++) { cx += src[k * 3]; cy += src[k * 3 + 1]; cz += src[k * 3 + 2]; } cx /= n; cy /= n; cz /= n;
  M.push(A.p[0] + a[0] * cx + a[3] * cy + a[6] * cz, A.p[1] + a[1] * cx + a[4] * cy + a[7] * cz, A.p[2] + a[2] * cx + a[5] * cy + a[8] * cz, a[0] * N.nx + a[3] * N.ny + a[6] * N.nz, a[1] * N.nx + a[4] * N.ny + a[7] * N.nz, a[2] * N.nx + a[5] * N.ny + a[8] * N.nz, best);
  return 1;
}
