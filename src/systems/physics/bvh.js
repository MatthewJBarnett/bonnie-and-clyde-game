// Flat triangle BVH. Triangles are Float32Array of 9 numbers each (world space).
const LEAF = 4;
export class BVH {
  constructor(tris) {
    const n = tris.length / 9; this.n = n;
    const idx = new Uint32Array(n), cen = new Float32Array(n * 3);
    for (let i = 0; i < n; i++) { idx[i] = i; const o = i * 9; for (let a = 0; a < 3; a++) cen[i * 3 + a] = (Math.min(tris[o + a], tris[o + 3 + a], tris[o + 6 + a]) + Math.max(tris[o + a], tris[o + 3 + a], tris[o + 6 + a])) / 2; }
    const max = Math.max(1, n * 2), B = new Float32Array(max * 6), M = new Int32Array(max * 2); // M: [left|start, count(0 = inner)]
    let nodes = 1; const stack = [0, 0, n];
    while (stack.length) {
      const e = stack.pop(), s = stack.pop(), id = stack.pop();
      let x0 = Infinity, y0 = Infinity, z0 = Infinity, x1 = -Infinity, y1 = -Infinity, z1 = -Infinity;
      let a0 = Infinity, a1 = Infinity, a2 = Infinity, b0 = -Infinity, b1 = -Infinity, b2 = -Infinity;
      for (let i = s; i < e; i++) {
        const o = idx[i] * 9, c = idx[i] * 3;
        for (let k = 0; k < 9; k += 3) { const x = tris[o + k], y = tris[o + k + 1], z = tris[o + k + 2]; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; if (z < z0) z0 = z; if (z > z1) z1 = z; }
        a0 = Math.min(a0, cen[c]); b0 = Math.max(b0, cen[c]); a1 = Math.min(a1, cen[c + 1]); b1 = Math.max(b1, cen[c + 1]); a2 = Math.min(a2, cen[c + 2]); b2 = Math.max(b2, cen[c + 2]);
      }
      B.set([x0, y0, z0, x1, y1, z1], id * 6);
      const dx = b0 - a0, dy = b1 - a1, dz = b2 - a2, ax = dx > dy && dx > dz ? 0 : dy > dz ? 1 : 2, ext = Math.max(dx, dy, dz);
      if (e - s <= LEAF) { M[id * 2] = s; M[id * 2 + 1] = e - s; continue; }
      let m = s; const mid = (ax === 0 ? a0 + b0 : ax === 1 ? a1 + b1 : a2 + b2) / 2;
      if (ext > 1e-6) for (let i = s; i < e; i++) if (cen[idx[i] * 3 + ax] < mid) { const t = idx[i]; idx[i] = idx[m]; idx[m++] = t; }
      if (m === s || m === e) m = (s + e) >> 1;
      const l = nodes; nodes += 2; M[id * 2] = l; M[id * 2 + 1] = 0; stack.push(l, s, m, l + 1, m, e);
    }
    const T = new Float32Array(tris.length); for (let i = 0; i < n; i++) T.set(tris.subarray(idx[i] * 9, idx[i] * 9 + 9), i * 9);
    this.tris = T; this.B = B.slice(0, nodes * 6); this.M = M.slice(0, nodes * 2);
    this.stack = new Int32Array(128);
  }
  // Collect triangle indices overlapping an AABB into out, returns count.
  query(x0, y0, z0, x1, y1, z1, out) {
    if (!this.n) return 0;
    const { B, M, tris: T, stack: S } = this; let sp = 0, c = 0; S[sp++] = 0;
    while (sp) {
      const id = S[--sp], b = id * 6;
      if (B[b] > x1 || B[b + 3] < x0 || B[b + 1] > y1 || B[b + 4] < y0 || B[b + 2] > z1 || B[b + 5] < z0) continue;
      const k = M[id * 2 + 1];
      if (!k) { S[sp++] = M[id * 2]; S[sp++] = M[id * 2] + 1; continue; }
      for (let i = M[id * 2]; i < M[id * 2] + k; i++) {
        const o = i * 9;
        if (Math.min(T[o], T[o + 3], T[o + 6]) > x1 || Math.max(T[o], T[o + 3], T[o + 6]) < x0 || Math.min(T[o + 1], T[o + 4], T[o + 7]) > y1 || Math.max(T[o + 1], T[o + 4], T[o + 7]) < y0
          || Math.min(T[o + 2], T[o + 5], T[o + 8]) > z1 || Math.max(T[o + 2], T[o + 5], T[o + 8]) < z0) continue;
        out[c++] = i;
      }
    }
    return c;
  }
  // Two-sided. Returns distance or -1; normal of the hit (facing the ray origin) goes into hit.nx.. and hit.tri.
  // minNy > 0 restricts to faces whose |normal.y| is at least that (floors).
  raycast(ox, oy, oz, dx, dy, dz, max, hit, minNy = 0) {
    if (!this.n) return -1;
    const { B, M, tris: T, stack: S } = this; const ix = 1 / (dx || 1e-12), iy = 1 / (dy || 1e-12), iz = 1 / (dz || 1e-12);
    let sp = 0, best = max, found = -1; S[sp++] = 0;
    while (sp) {
      const id = S[--sp], b = id * 6;
      const tx0 = (B[b] - ox) * ix, tx1 = (B[b + 3] - ox) * ix, ty0 = (B[b + 1] - oy) * iy, ty1 = (B[b + 4] - oy) * iy, tz0 = (B[b + 2] - oz) * iz, tz1 = (B[b + 5] - oz) * iz;
      const n = Math.max(Math.min(tx0, tx1), Math.min(ty0, ty1), Math.min(tz0, tz1)), f = Math.min(Math.max(tx0, tx1), Math.max(ty0, ty1), Math.max(tz0, tz1));
      if (f < 0 || n > f + 1e-6 || n > best) continue;
      const k = M[id * 2 + 1];
      if (!k) { const l = M[id * 2]; const near = dx * (B[l * 6] - B[l * 6 + 6]) + dy * (B[l * 6 + 1] - B[l * 6 + 7]) + dz * (B[l * 6 + 2] - B[l * 6 + 8]) < 0 ? 0 : 1; S[sp++] = l + 1 - near; S[sp++] = l + near; continue; }
      for (let i = M[id * 2]; i < M[id * 2] + k; i++) {
        const o = i * 9, ax = T[o], ay = T[o + 1], az = T[o + 2], ux = T[o + 3] - ax, uy = T[o + 4] - ay, uz = T[o + 5] - az, vx = T[o + 6] - ax, vy = T[o + 7] - ay, vz = T[o + 8] - az;
        const px = dy * vz - dz * vy, py = dz * vx - dx * vz, pz = dx * vy - dy * vx, det = ux * px + uy * py + uz * pz;
        if (det > -1e-12 && det < 1e-12) continue;
        const q = 1 / det, sx = ox - ax, sy = oy - ay, sz = oz - az, u = (sx * px + sy * py + sz * pz) * q; if (u < -1e-5 || u > 1.00001) continue;
        const rx = sy * uz - sz * uy, ry = sz * ux - sx * uz, rz = sx * uy - sy * ux, v = (dx * rx + dy * ry + dz * rz) * q; if (v < -1e-5 || u + v > 1.00001) continue;
        const t = (vx * rx + vy * ry + vz * rz) * q; if (t < 0 || t >= best) continue;
        if (minNy) { const nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx; if (Math.abs(ny) < minNy * Math.sqrt(nx * nx + ny * ny + nz * nz)) continue; }
        best = t; found = i;
      }
    }
    if (found < 0) return -1;
    this.normal(found, hit); if (hit.nx * dx + hit.ny * dy + hit.nz * dz > 0) { hit.nx = -hit.nx; hit.ny = -hit.ny; hit.nz = -hit.nz; }
    hit.tri = found; return best;
  }
  normal(i, out) {
    const T = this.tris, o = i * 9, ux = T[o + 3] - T[o], uy = T[o + 4] - T[o + 1], uz = T[o + 5] - T[o + 2], vx = T[o + 6] - T[o], vy = T[o + 7] - T[o + 1], vz = T[o + 8] - T[o + 2];
    const x = uy * vz - uz * vy, y = uz * vx - ux * vz, z = ux * vy - uy * vx, l = 1 / (Math.sqrt(x * x + y * y + z * z) || 1); out.nx = x * l; out.ny = y * l; out.nz = z * l; return out;
  }
}
