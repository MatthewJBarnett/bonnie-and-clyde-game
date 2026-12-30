// Small modelling kit for guns: bevelled profiles, turned parts, tubes, all merged into one vertex-coloured geometry.
import * as THREE from 'three';
import { mergeGeometries, mergeVertices } from 'three/examples/jsm/utils/BufferGeometryUtils.js';
// surface: colour, metalness, roughness, grain (1 = walnut figure, 2 = checkering)
export const M = {
  blue: [0x393e46, .92, .31, 0], steel: [0x6a6c6e, .95, .33, 0], bright: [0xa7a49c, .95, .24, 0], park: [0x33342f, .7, .55, 0], dark: [0x0d0d0f, .5, .6, 0], brass: [0xb98f42, .95, .3, 0], lead: [0x5f5d5a, .6, .5, 0],
  walnut: [0x4d2c17, 0, .42, 1], walnutDark: [0x35200f, 0, .45, 1], ash: [0xb98a50, 0, .48, 1], rubber: [0x15130f, 0, .7, 2], checker: [0x3f2413, 0, .55, 2], leather: [0x3b2415, 0, .7, 0],
  red: [0x8c2a1e, 0, .75, 0], twine: [0xb59a68, 0, .95, 0], cloth: [0xb9ae95, 0, .95, 0], glass: [0x5a3a14, .1, .08, 0], paper: [0xd9cba3, 0, .8, 0], olive: [0x4c5138, .3, .6, 0], silver: [0x9b9b94, .85, .4, 0], white: [0xcac3b0, 0, .7, 0],
};
const col = new THREE.Color();
export function paint(g, m) { if (g.index) g = g.toNonIndexed(); const n = g.attributes.position.count, C = new Float32Array(n * 3), S = new Float32Array(n * 3); col.set(m[0]); for (let i = 0; i < n; i++) { C.set([col.r, col.g, col.b], i * 3); S.set([m[1], m[2], m[3]], i * 3); } g.setAttribute('color', new THREE.BufferAttribute(C, 3)); g.setAttribute('aSurf', new THREE.BufferAttribute(S, 3)); g.deleteAttribute('uv'); return g; }
// Angle-weighted smoothing: faces that meet at less than `crease` share a normal.
export function smooth(g, crease = .7) {
  g = g.index ? g.toNonIndexed() : g; const p = g.attributes.position, n = p.count, N = new Float32Array(n * 3), F = []; const a = new THREE.Vector3(), b = new THREE.Vector3(), c = new THREE.Vector3();
  for (let i = 0; i < n; i += 3) { a.fromBufferAttribute(p, i); b.fromBufferAttribute(p, i + 1); c.fromBufferAttribute(p, i + 2); b.sub(a); c.sub(a); const f = new THREE.Vector3().crossVectors(b, c); const ar = f.length(); F.push(ar > 1e-12 ? f.divideScalar(ar) : f.set(0, 0, 0), ar); }
  const map = new Map(), key = i => Math.round(p.getX(i) * 2e4) + ',' + Math.round(p.getY(i) * 2e4) + ',' + Math.round(p.getZ(i) * 2e4); for (let i = 0; i < n; i++) { const k = key(i); (map.get(k) || map.set(k, []).get(k)).push(i / 3 | 0); }
  const cs = Math.cos(crease), v = new THREE.Vector3(); for (let i = 0; i < n; i++) { const f = F[(i / 3 | 0) * 2]; v.set(0, 0, 0); for (const j of map.get(key(i))) if (F[j * 2].dot(f) > cs) v.addScaledVector(F[j * 2], F[j * 2 + 1]); if (v.lengthSq() < 1e-20) v.copy(f); v.normalize(); N.set([v.x, v.y, v.z], i * 3); }
  g.setAttribute('normal', new THREE.BufferAttribute(N, 3)); return g;
}
// corner cutting: keeps long straights, turns corners into short arcs
const round = (L, it, k, max) => { for (let q = 0; q < it; q++) { const o = []; for (let i = 0; i < L.length; i++) { const a = L[i], b = L[(i + 1) % L.length], d = Math.hypot(b[0] - a[0], b[1] - a[1]), t = Math.min(k, max / (d || 1)); o.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t], [b[0] - (b[0] - a[0]) * t, b[1] - (b[1] - a[1]) * t]); } L = o; max *= .5; } return L; };
export class Kit {
  constructor() { this.parts = { body: [] }; this.cur = 'body'; this.pivots = {}; }
  part(name, x = 0, y = 0, z = 0) { this.cur = name; this.parts[name] ||= []; this.pivots[name] ||= new THREE.Vector3(x, y, z); return this; }
  add(g, m, crease) { this.parts[this.cur].push(paint(smooth(g, crease), M[m] || m)); return this; }
  // side profile [[z,y],...] pushed out along x, bevelled; holes: list of profiles
  prof(pts, w, m, { x = 0, bevel = .0016, holes, seg = 1, curve, soft } = {}) {
    const wood = /^walnut|checker/.test(m), big = Math.max(...pts.map(p => p[0])) - Math.min(...pts.map(p => p[0])); if (soft !== 0) pts = wood ? round(pts, big > .05 ? 3 : 2, .27, .022) : big > .02 ? round(pts, 2, .22, .0035) : pts;
    const mk = L => { const v = L.map(p => new THREE.Vector2(p[0], p[1])); return curve ? new THREE.SplineCurve([...v, v[0]]).getPoints(L.length * curve) : v; };
    const s = new THREE.Shape(mk(pts)); for (const h of holes || []) s.holes.push(new THREE.Path(mk(h))); const b = Math.min(bevel, w * .45);
    const g = new THREE.ExtrudeGeometry(s, { depth: w - 2 * b, bevelEnabled: b > 0, bevelThickness: b, bevelSize: b, bevelOffset: -b, bevelSegments: seg, curveSegments: 10 }); g.translate(0, 0, -(w - 2 * b) / 2); g.rotateY(-Math.PI / 2); g.translate(x, 0, 0); return this.add(g, m);
  }
  // turned part along +z: [[z,r],...]
  turn(pts, m, { x = 0, y = 0, n = 18, crease } = {}) { const g = new THREE.LatheGeometry(pts.map(p => new THREE.Vector2(Math.max(p[1], 1e-5), p[0])), n); g.rotateX(Math.PI / 2); g.translate(x, y, 0); const q = g.toNonIndexed(); fix(q); return this.add(q, m, crease); }
  // turned about another axis, then placed
  lathe(pts, m, { pos = [0, 0, 0], rot = [0, 0, 0], n = 18, scale } = {}) { const g = new THREE.LatheGeometry(pts.map(p => new THREE.Vector2(Math.max(p[0], 1e-5), p[1])), n); if (scale) g.scale(...scale); g.applyMatrix4(new THREE.Matrix4().compose(new THREE.Vector3(...pos), new THREE.Quaternion().setFromEuler(new THREE.Euler(...rot)), new THREE.Vector3(1, 1, 1))); const q = g.toNonIndexed(); fix(q); return this.add(q, m); }
  box(w, h, d, m, x = 0, y = 0, z = 0, rx = 0, bevel) { const b = bevel ?? Math.min(w, h, d) * .14; const s = new THREE.Shape(); const a = w / 2, c = h / 2; s.moveTo(-a, -c); s.lineTo(a, -c); s.lineTo(a, c); s.lineTo(-a, c); s.closePath(); const g = new THREE.ExtrudeGeometry(s, { depth: d - 2 * b, bevelEnabled: true, bevelThickness: b, bevelSize: b, bevelOffset: -b, bevelSegments: 1 }); g.translate(0, 0, -(d - 2 * b) / 2); if (rx) g.rotateX(rx); g.translate(x, y, z); return this.add(g, m); }
  tube(pts, r, m, { n = 7, seg = 18, closed = false } = {}) { return this.add(new THREE.TubeGeometry(new THREE.CatmullRomCurve3(pts.map(p => new THREE.Vector3(...p)), closed), seg, r, n, closed), m); }
  screw(x, y, z, r = .0032, m = 'steel') { const s = Math.sign(x) || 1; return this.lathe([[0, .0012], [r * .7, .0011], [r, .0004], [r, 0]], m, { pos: [x, y, z], rot: [0, 0, -s * Math.PI / 2], n: 10 }); }
  // -> {name: BufferGeometry}, each part relative to its pivot
  build() { const o = {}; for (const k in this.parts) if (this.parts[k].length) { const g = mergeGeometries(this.parts[k]); const p = this.pivots[k]; if (p) g.translate(-p.x, -p.y, -p.z); const q = mergeVertices(g, 1e-5); q.computeBoundingSphere(); o[k] = q; } return o; }
}
// lathe of open profiles can face inwards depending on point order: turn faces outwards using signed volume
function fix(g) { const p = g.attributes.position, a = new THREE.Vector3(), b = new THREE.Vector3(), c = new THREE.Vector3(), m = new THREE.Vector3(); g.computeBoundingBox(); g.boundingBox.getCenter(m); let v = 0; for (let i = 0; i < p.count; i += 3) { a.fromBufferAttribute(p, i).sub(m); b.fromBufferAttribute(p, i + 1).sub(m); c.fromBufferAttribute(p, i + 2).sub(m); v += a.dot(b.cross(c)); } if (v < 0) for (let i = 0; i < p.count; i += 3) for (let k = 0; k < 3; k++) { const t = p.getComponent(i + 1, k); p.setComponent(i + 1, k, p.getComponent(i + 2, k)); p.setComponent(i + 2, k, t); } }
