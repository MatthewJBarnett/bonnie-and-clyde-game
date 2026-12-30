import * as THREE from 'three';
import { CYL, MESH } from './statics.js';
// Wireframes around the camera: statics cyan, vehicles orange, wheel contacts green (red when sliding).
export class Debug {
  constructor(P, scene) { this.P = P; this.max = 60000; const g = new THREE.BufferGeometry(); this.p = new Float32Array(this.max * 3); this.c = new Float32Array(this.max * 3); g.setAttribute('position', new THREE.BufferAttribute(this.p, 3)); g.setAttribute('color', new THREE.BufferAttribute(this.c, 3)); this.mesh = new THREE.LineSegments(g, new THREE.LineBasicMaterial({ vertexColors: true, depthTest: false, transparent: true, opacity: .85 })); this.mesh.frustumCulled = false; this.mesh.renderOrder = 999; scene.add(this.mesh); this.list = []; }
  line(a, b, c, d, e, f, R, G, B) { if (this.n + 2 > this.max) return; const i = this.n * 3; this.p.set([a, b, c, d, e, f], i); this.c.set([R, G, B, R, G, B], i); this.n += 2; }
  box(f, x, y, z, R, G, B) { const V = []; for (let i = 0; i < 8; i++) V.push(f(i & 1 ? x : -x, i & 2 ? y : -y, i & 4 ? z : -z)); for (const [i, j] of [[0, 1], [2, 3], [4, 5], [6, 7], [0, 2], [1, 3], [4, 6], [5, 7], [0, 4], [1, 5], [2, 6], [3, 7]]) this.line(...V[i], ...V[j], R, G, B); }
  update() {
    this.n = 0; const P = this.P, c = P.camera, n = P.statics.gather(c.x - 60, -1e4, c.z - 60, c.x + 60, 1e4, c.z + 60, this.list);
    for (let i = 0; i < n; i++) { const s = this.list[i]; if (s.type === MESH) { const T = s.tris; for (let k = 0; k < Math.min(T.length, 27000); k += 9) for (let e = 0; e < 3; e++) { const a = k + e * 3, b = k + ((e + 1) % 3) * 3; this.line(T[a], T[a + 1], T[a + 2], T[b], T[b + 1], T[b + 2], .1, .5, .9); } } else if (s.type === CYL) { for (let k = 0; k < 10; k++) { const a = k * .6283, b = a + .6283, X = Math.cos(a) * s.r + s.cx, Z = Math.sin(a) * s.r + s.cz, x = Math.cos(b) * s.r + s.cx, z = Math.sin(b) * s.r + s.cz; this.line(X, s.y0, Z, x, s.y0, z, 0, .9, .9); this.line(X, s.y1, Z, x, s.y1, z, 0, .9, .9); this.line(X, s.y0, Z, X, s.y1, Z, 0, .9, .9); } } else this.box((x, y, z) => [s.cx + x * s.c + z * s.s, s.cy + y, s.cz - x * s.s + z * s.c], s.hx, s.hy, s.hz, 0, .9, .9); }
    const v = new THREE.Vector3(); for (const b of P.bodies) { for (const h of b.hull) this.box((x, y, z) => b.worldPoint(v.set(h.pos.x + x, h.pos.y + y, h.pos.z + z), v).toArray(), h.half.x, h.half.y, h.half.z, 1, .55, .1); for (const w of b.wheels) if (w.contact) this.line(w.pos.x, w.pos.y, w.pos.z, w.pos.x + w.nx * w.load / 6000, w.pos.y + w.load / 6000, w.pos.z, w.slip > .2 ? 1 : 0, w.slip > .2 ? 0 : 1, 0); }
    const g = this.mesh.geometry; g.setDrawRange(0, this.n); g.attributes.position.needsUpdate = g.attributes.color.needsUpdate = true;
  }
  dispose() { this.mesh.removeFromParent(); this.mesh.geometry.dispose(); }
}
