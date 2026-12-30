import * as THREE from 'three';
// Collects geometry into one vertex-coloured mesh. Attributes:
//  color rgb, aMat (roughness, metalness, paint slot 0..3, type), aPart (0 fixed, 1-4 doors, 5 steering wheel, 6 hood), uv (atlas).
// type: 0 plain, 1 headlight lens, 2 tail lamp, 3 atlas decal, 4 number plate, 5 police beacon
const hex = h => { const c = new THREE.Color(h); return [c.r, c.g, c.b]; };
const st = (h, r, m = 0, p = 0, t = 0) => ({ c: hex(h), r, m, p, t });
export const S = {
  paint: st(0xffffff, .24, .12, 1), paint2: st(0xffffff, .22, .12, 2), accent: st(0xffffff, .3, .05, 3),
  chrome: st(0xe2dfd8, .13, .96), nickel: st(0xb8b2a4, .28, .9), steel: st(0x55524c, .5, .7), iron: st(0x24221f, .7, .4),
  black: st(0x0b0b0c, .5), dark: st(0x060606, .95), rubber: st(0x141312, .92), tread: st(0x1b1917, .98),
  leather: st(0x4a2a18, .55), leatherBlk: st(0x1d1714, .5), mohair: st(0x6d5b45, .95), canvas: st(0x9b8a66, .97), canvasBlk: st(0x1a1917, .93), canvasOlive: st(0x4f4c33, .97),
  wood: st(0x7a5531, .75), woodDark: st(0x3c2513, .6), woodOld: st(0x8a7a60, .95), dash: st(0x3a2414, .35), brass: st(0xb08b45, .3, .85),
  bake: st(0x100d0b, .3), lens: st(0xb9bcb8, .10, .75, 0, 1), tail: st(0x7a0a06, .2, 0, 0, 2), amber: st(0xb06a10, .2), beacon: st(0x9a0c08, .18, 0, 0, 5),
  decal: st(0xffffff, .5, 0, 0, 3), decalPaint: st(0xffffff, .3, 0, 0, 3), plate: st(0xffffff, .45, .2, 0, 4), white: st(0xe9e4d6, .8), hay: st(0xb99a4e, 1), rope: st(0x9a7f52, 1),
  red: st(0x8c1a12, .45), copper: st(0xa65c34, .35, .85), rust: st(0x33241c, .9, .2), glassJug: st(0x9aa88f, .08), grey: st(0x77736a, .7), floor: st(0x2a2622, .95), crate: st(0x9c7a4c, .9), barrel: st(0x6d4a2a, .8), leatherTan: st(0x7a4e2b, .6), mirror: st(0xcfd6da, .03, 1)
};
export const style = st;
const _v = new THREE.Vector3(), _n = new THREE.Vector3(), _nm = new THREE.Matrix3();
const uvZero = [0, 0];

export class Builder {
  constructor(q = 2) { this.q = q; this.p = []; this.n = []; this.c = []; this.m = []; this.t = []; this.pt = []; this.i = []; this.mx = 1; this.part = 0; this.holdCull = false; }
  get tris() { return this.i.length / 3; }
  // Runs fn for both sides of the car. side=1 is the driver's (left, +x) side.
  sym(fn) { for (const s of [1, -1]) { this.mx = s; fn(s); } this.mx = 1; }
  _push(pos, nor, idx, s, uv, flip) {
    const base = this.p.length / 3, k = this.mx, n = pos.length / 3;
    for (let a = 0; a < n; a++) {
      this.p.push(pos[a * 3] * k, pos[a * 3 + 1], pos[a * 3 + 2]); this.n.push(nor[a * 3] * k * (flip ? -1 : 1), nor[a * 3 + 1] * (flip ? -1 : 1), nor[a * 3 + 2] * (flip ? -1 : 1));
      this.c.push(s.c[0], s.c[1], s.c[2]); this.m.push(s.r, s.m, s.p, s.t); this.t.push(uv ? uv[a * 2] : uvZero[0], uv ? uv[a * 2 + 1] : uvZero[1]); this.pt.push(this.part);
    }
    const rev = (k < 0) !== !!flip;
    for (let a = 0; a < idx.length; a += 3) rev ? this.i.push(base + idx[a], base + idx[a + 2], base + idx[a + 1]) : this.i.push(base + idx[a], base + idx[a + 1], base + idx[a + 2]);
  }
  geo(g, s, mtx, uvFn) {
    const P = g.attributes.position, N = g.attributes.normal, pos = [], nor = [], uv = uvFn ? [] : null; if (mtx) _nm.getNormalMatrix(mtx);
    for (let a = 0; a < P.count; a++) { _v.fromBufferAttribute(P, a); _n.fromBufferAttribute(N, a); if (mtx) { _v.applyMatrix4(mtx); _n.applyMatrix3(_nm).normalize(); } pos.push(_v.x, _v.y, _v.z); nor.push(_n.x, _n.y, _n.z); if (uv) uv.push(...uvFn(g.attributes.uv.getX(a), g.attributes.uv.getY(a))); }
    const idx = g.index ? Array.from(g.index.array) : Array.from({ length: P.count }, (_, a) => a); this._push(pos, nor, idx, s, uv); g.dispose(); return this;
  }
  // Parametric surface; fn(u,v)->[x,y,z], u,v in 0..1. Turned to face away from ref (default car centreline) unless face:'in'|'none'.
  grid(fn, nu, nv, s, { ref, face = 'out', uv, close } = {}) {
    nu = Math.max(1, Math.round(nu)); nv = Math.max(1, Math.round(nv)); const pos = [], idx = [], uvs = uv ? [] : null, w = nv + 1;
    for (let a = 0; a <= nu; a++) for (let b = 0; b <= nv; b++) { const q = fn(a / nu, b / nv); pos.push(q[0], q[1], q[2]); if (uv) uvs.push(uv[0] + (uv[2] - uv[0]) * a / nu, uv[1] + (uv[3] - uv[1]) * b / nv); }
    for (let a = 0; a < nu; a++) for (let b = 0; b < nv; b++) { const o = a * w + b; idx.push(o, o + 1, o + w, o + 1, o + w + 1, o + w); }
    this.raw(pos, idx, s, { ref, face, uvs, seam: close ? [nu, w] : null }); return this;
  }
  raw(pos, idx, s, { ref, face = 'out', uvs, seam } = {}) {
    const nor = normals(pos, idx);
    if (seam) { const [nu, w] = seam; for (let b = 0; b < w; b++) { const i0 = b * 3, i1 = (nu * w + b) * 3; for (let k = 0; k < 3; k++) { const m = nor[i0 + k] + nor[i1 + k]; nor[i0 + k] = nor[i1 + k] = m; } for (const i of [i0, i1]) { const l = Math.hypot(nor[i], nor[i + 1], nor[i + 2]) || 1; nor[i] /= l; nor[i + 1] /= l; nor[i + 2] /= l; } } }
    let flip = false;
    if (face !== 'none') {
      let cx = 0, cy = 0, cz = 0, d = 0; const n = pos.length / 3; if (!ref) { for (let a = 0; a < n; a++) cz += pos[a * 3 + 2]; cz /= n; cx = 0; cy = .85; } else [cx, cy, cz] = ref;
      for (let a = 0; a < n; a++) d += (pos[a * 3] - cx) * nor[a * 3] + (pos[a * 3 + 1] - cy) * nor[a * 3 + 1] + (pos[a * 3 + 2] - cz) * nor[a * 3 + 2]; flip = face === 'out' ? d < 0 : d > 0;
    }
    this._push(pos, nor, idx, s, uvs, flip);
  }
  box(x, y, z, w, h, d, s, rot) { return this.geo(new THREE.BoxGeometry(w, h, d), s, M(x, y, z, rot)); }
  // Soft box: rounded by pulling the corners in. Used for cushions, tanks and trunks.
  soft(x, y, z, w, h, d, r, s, rot, seg) { seg = seg || (this.q > 1 ? 3 : 1); const g = new THREE.BoxGeometry(w, h, d, seg * 2, seg * 2, seg * 2), P = g.attributes.position, N = g.attributes.normal, ix = w / 2 - r, iy = h / 2 - r, iz = d / 2 - r; for (let a = 0; a < P.count; a++) { _v.fromBufferAttribute(P, a); snap(_v, w, h, d, r, seg); const cx = clamp(_v.x, -ix, ix), cy = clamp(_v.y, -iy, iy), cz = clamp(_v.z, -iz, iz); _n.set(_v.x - cx, _v.y - cy, _v.z - cz); if (_n.lengthSq() < 1e-10) _n.fromBufferAttribute(N, a); _n.normalize(); P.setXYZ(a, cx + _n.x * r, cy + _n.y * r, cz + _n.z * r); N.setXYZ(a, _n.x, _n.y, _n.z); } return this.geo(g, s, M(x, y, z, rot)); }
  cyl(x, y, z, r0, r1, h, s, rot, seg, open) { return this.geo(new THREE.CylinderGeometry(r0, r1, h, seg || (this.q > 1 ? 14 : 7), 1, !!open), s, M(x, y, z, rot)); }
  sphere(x, y, z, r, s, sc) { const g = new THREE.SphereGeometry(r, this.q > 1 ? 14 : 7, this.q > 1 ? 10 : 5); if (sc) { g.scale(...sc); g.computeVertexNormals(); } return this.geo(g, s, M(x, y, z)); }
  lathe(pts, x, y, z, s, rot, seg) { return this.geo(new THREE.LatheGeometry(pts.map(p => new THREE.Vector2(p[0], p[1])), seg || (this.q > 1 ? 24 : 9)), s, M(x, y, z, rot)); }
  torus(x, y, z, R, r, s, rot, seg = 24, tube = 6) { return this.geo(new THREE.TorusGeometry(R, r, this.q > 1 ? tube : 4, this.q > 1 ? seg : 10), s, M(x, y, z, rot)); }
  // Round bar through points
  rod(pts, r, s, seg = 6) {
    const v = pts.map(p => new THREE.Vector3(...p));
    if (v.length === 2) { const d = v[1].clone().sub(v[0]), m = new THREE.Matrix4().compose(v[0].clone().add(v[1]).multiplyScalar(.5), new THREE.Quaternion().setFromUnitVectors(new THREE.Vector3(0, 1, 0), d.clone().normalize()), new THREE.Vector3(1, 1, 1)); return this.geo(new THREE.CylinderGeometry(r, r, d.length(), this.q > 1 ? seg : 4), s, m); }
    const c = new THREE.CatmullRomCurve3(v, false, 'centripetal'); return this.geo(new THREE.TubeGeometry(c, (v.length - 1) * (this.q > 1 ? 5 : 2), r, this.q > 1 ? seg : 4), s);
  }
  // Rectangular bar (w = depth along z, h = height) swept along points given left to right in x.
  bar(pts, w, h, s) { const c = new THREE.CatmullRomCurve3(pts.map(p => new THREE.Vector3(...p)), false, 'centripetal'), n = this.q > 1 ? pts.length * 4 : pts.length * 2, sec = [[-1, -1], [-.6, 0], [-1, 1], [1, 1], [1, -1], [-1, -1]]; const cp = new THREE.Vector3(), t = new THREE.Vector3();
    const mid = pts[pts.length >> 1]; return this.grid((u, v) => { c.getPoint(u, cp); c.getTangent(u, t); const k = Math.min(5, Math.round(v * 5)), l = Math.hypot(t.x, t.z) || 1, nx = -t.z / l, nz = t.x / l; const a = -sec[k][0] * w / 2; return [cp.x + nx * a, cp.y + sec[k][1] * h / 2, cp.z + nz * a]; }, n, 5, s, { ref: [mid[0], mid[1], mid[2] - .4 * Math.sign(mid[2] || 1)] }); }
  quad(a, b, c, d, s, uv, opts = {}) { return this.grid((u, v) => [0, 1, 2].map(k => (a[k] * (1 - u) + b[k] * u) * (1 - v) + (d[k] * (1 - u) + c[k] * u) * v), opts.nu || 1, opts.nv || 1, s, { uv, ...opts }); }
  build() {
    const g = new THREE.BufferGeometry(), f = (n, a, s) => g.setAttribute(n, new THREE.BufferAttribute(new Float32Array(a), s)); f('position', this.p, 3); f('normal', this.n, 3); f('color', this.c, 3); f('aMat', this.m, 4); f('uv', this.t, 2); f('aPart', this.pt, 1);
    g.setIndex(this.p.length / 3 > 65535 ? new THREE.BufferAttribute(new Uint32Array(this.i), 1) : new THREE.BufferAttribute(new Uint16Array(this.i), 1)); g.computeBoundingSphere(); g.computeBoundingBox(); return g;
  }
}
function snap(v, w, h, d, r, seg) { const f = (x, L) => { const k = Math.round((x / L + .5) * seg * 2); return k === 0 ? -L / 2 : k === seg * 2 ? L / 2 : (x / L * 2) * (L / 2 - r) * (seg / Math.max(1, seg - 1)) * (seg > 1 ? 1 : 0); }; v.set(f(v.x, w), f(v.y, h), f(v.z, d)); }
export const clamp = (x, a, b) => x < a ? a : x > b ? b : x;
export const lerp = (a, b, t) => a + (b - a) * t;
export const smooth = t => { t = clamp(t, 0, 1); return t * t * (3 - 2 * t); };
const _q = new THREE.Quaternion(), _e = new THREE.Euler();
export function M(x = 0, y = 0, z = 0, rot, sc) { const m = new THREE.Matrix4(); if (rot) _q.setFromEuler(_e.set(rot[0] || 0, rot[1] || 0, rot[2] || 0)); else _q.identity(); return m.compose(new THREE.Vector3(x, y, z), _q, sc ? new THREE.Vector3(...sc) : new THREE.Vector3(1, 1, 1)); }
export function normals(pos, idx, out) {
  const n = out || new Float32Array(pos.length); n.fill(0);
  for (let a = 0; a < idx.length; a += 3) { const i = idx[a] * 3, j = idx[a + 1] * 3, k = idx[a + 2] * 3, ax = pos[j] - pos[i], ay = pos[j + 1] - pos[i + 1], az = pos[j + 2] - pos[i + 2], bx = pos[k] - pos[i], by = pos[k + 1] - pos[i + 1], bz = pos[k + 2] - pos[i + 2], x = ay * bz - az * by, y = az * bx - ax * bz, z = ax * by - ay * bx; n[i] += x; n[i + 1] += y; n[i + 2] += z; n[j] += x; n[j + 1] += y; n[j + 2] += z; n[k] += x; n[k + 1] += y; n[k + 2] += z; }
  for (let i = 0; i < n.length; i += 3) { const l = Math.hypot(n[i], n[i + 1], n[i + 2]) || 1; n[i] /= l; n[i + 1] /= l; n[i + 2] /= l; } return n;
}
// Smooth interpolation through [[x,y],...] sorted by ascending x.
export function curve(pts) { const P = [...pts].sort((a, b) => a[0] - b[0]); return x => { if (x <= P[0][0]) return P[0][1]; for (let i = 1; i < P.length; i++) if (x <= P[i][0]) { const a = P[i - 1], b = P[i], h = b[0] - a[0], t = (x - a[0]) / h; const sl = k => k <= 0 || k >= P.length - 1 ? (k <= 0 ? (P[1][1] - P[0][1]) / (P[1][0] - P[0][0]) : (P[k][1] - P[k - 1][1]) / (P[k][0] - P[k - 1][0])) : (P[k + 1][1] - P[k - 1][1]) / (P[k + 1][0] - P[k - 1][0]); const m0 = sl(i - 1) * h, m1 = sl(i) * h, t2 = t * t, t3 = t2 * t; return (2 * t3 - 3 * t2 + 1) * a[1] + (t3 - 2 * t2 + t) * m0 + (-2 * t3 + 3 * t2) * b[1] + (t3 - t2) * m1; } return P[P.length - 1][1]; }; }

// Glass: position, normal, aPane, aPart
export class Glass {
  constructor() { this.b = new Builder(); this.pane = []; this.info = []; }
  add(fn, nu, nv, part = 0, ref) { const id = this.info.length, side = this.b.mx; this.b.part = part; const n0 = this.b.p.length / 3; this.b.grid(fn, nu, nv, S.lens, { ref, uv: [0, 0, 1, 1] }); const n1 = this.b.p.length / 3; let x = 0, y = 0, z = 0; for (let a = n0; a < n1; a++) { this.pane.push(id); x += this.b.p[a * 3]; y += this.b.p[a * 3 + 1]; z += this.b.p[a * 3 + 2]; } const n = n1 - n0; this.info.push({ x: x / n, y: y / n, z: z / n, part, side }); return id; }
  build() { if (!this.info.length) return null; const g = this.b.build(); g.deleteAttribute('color'); g.deleteAttribute('aMat'); g.setAttribute('aPane', new THREE.BufferAttribute(new Float32Array(this.pane), 1)); return g; }
}
