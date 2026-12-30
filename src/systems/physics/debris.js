// Pooled chunks and shards: two instanced draw calls, simple bounce, sleep, sink away.
import * as THREE from 'three';
const COL = { wood: 0x8a6238, wood_white: 0xd8d2c0, glass: 0xc4dcd6, metal: 0x6d6f70, metal_rust: 0x7a4a2c, brick: 0x8d4632, brick_red: 0x8d4632, brick_tan: 0xa98a62, stone: 0x8b877c, rock: 0x7d786c, concrete: 0x9a968c, dirt: 0x5e452c, hay: 0xc7a24a, paper: 0xe4dcc2, cloth: 0x5c5648, plaster: 0xcfc6b2, bark: 0x4f3a26, foliage: 0x4d5f2c, rubber: 0x1d1c1b, crop: 0xb39a4a };
const SHAPE = { wood: [.35, .35, 2.6], wood_white: [.35, .35, 2.4], bark: [.5, .5, 2], metal: [1.2, .15, 1], metal_rust: [1.2, .15, 1], hay: [.12, .12, 2.6], paper: [1.4, .03, 1.1], cloth: [1.2, .06, 1], foliage: [1.1, .05, .7], crop: [.12, .1, 2.4], rubber: [.9, .3, 1.2] };
const LIGHT = new Set(['paper', 'hay', 'cloth', 'foliage', 'crop']);
const m = new THREE.Matrix4(), q = new THREE.Quaternion(), dq = new THREE.Quaternion(), s = new THREE.Vector3(), p = new THREE.Vector3(), ax = new THREE.Vector3(), c = new THREE.Color(), white = new THREE.Color(1, 1, 1);
class Pool {
  constructor(P, geo, mat, n) { this.P = P; this.n = n; this.mesh = new THREE.InstancedMesh(geo, mat, n); this.mesh.instanceMatrix.setUsage(THREE.DynamicDrawUsage); this.mesh.frustumCulled = false; this.mesh.visible = false; this.mesh.count = 0; this.mesh.receiveShadow = true; this.mesh.name = 'physics.debris'; this.mesh.setColorAt(0, white); this.items = Array.from({ length: n }, () => ({ on: false, x: 0, y: 0, z: 0, vx: 0, vy: 0, vz: 0, wx: 0, wy: 0, wz: 0, q: new THREE.Quaternion(), sx: 1, sy: 1, sz: 1, life: 0, sleep: false, g: 0, gx: 0, gz: 0, light: false, half: .02 })); this.head = 0; this.live = 0; }
  spawn() { const it = this.items[this.head]; it.i = this.head; this.head = (this.head + 1) % this.n; if (!it.on) this.live++; it.on = true; it.sleep = false; return it; }
  update(dt) {
    if (!this.live) { if (this.mesh.visible) this.mesh.visible = false; return; } let top = 0, dirty = false;
    for (let i = 0; i < this.n; i++) {
      const o = this.items[i]; if (!o.on) continue; top = i + 1; o.life -= dt; if (o.life <= 0) { o.on = false; this.live--; m.makeScale(0, 0, 0); this.mesh.setMatrixAt(i, m); dirty = true; continue; }
      if (o.sleep && o.life > .8) continue; dirty = true;
      if (!o.sleep) {
        o.vy -= 9.81 * dt; if (o.light) { const k = Math.exp(-dt * 2.6); o.vx *= k; o.vz *= k; o.vy = Math.max(o.vy, -1.6); o.vx += Math.sin(o.life * 5 + i) * dt * 2; }
        o.x += o.vx * dt; o.y += o.vy * dt; o.z += o.vz * dt; if (Math.abs(o.x - o.gx) + Math.abs(o.z - o.gz) > .5) { o.gx = o.x; o.gz = o.z; o.g = this.P.floorAt(o.x, o.z, o.y + .3); }
        const l = Math.sqrt(o.wx * o.wx + o.wy * o.wy + o.wz * o.wz); if (l > .01) { dq.setFromAxisAngle(ax.set(o.wx / l, o.wy / l, o.wz / l), l * dt); o.q.premultiply(dq); }
        if (o.y < o.g + o.half) { o.y = o.g + o.half; if (o.vy < -1.1) { o.vy *= -.32; o.vx *= .62; o.vz *= .62; o.wx *= -.6; o.wz *= .6; } else { o.vy = 0; const k = Math.exp(-dt * 8); o.vx *= k; o.vz *= k; const w = Math.exp(-dt * 14); o.wx *= w; o.wy *= w; o.wz *= w; if (o.vx * o.vx + o.vz * o.vz < .01) o.sleep = true; } }
      }
      const f = Math.min(1, o.life / .8); m.compose(p.set(o.x, o.y - (1 - f) * .04, o.z), o.q, s.set(o.sx * f, o.sy * f, o.sz * f)); this.mesh.setMatrixAt(i, m);
    }
    this.mesh.count = top; this.mesh.visible = top > 0; if (dirty) this.mesh.instanceMatrix.needsUpdate = true;
  }
}
export class Debris {
  constructor(P, scene, rng, quality) {
    this.rng = rng; this.P = P; const box = new THREE.BoxGeometry(1, 1, 1), a = box.attributes.position; const J = [.2, -.15, .1, -.22, .16, -.08, .12, -.18]; for (let i = 0; i < a.count; i++) { const k = (a.getX(i) > 0 ? 1 : 0) | (a.getY(i) > 0 ? 2 : 0) | (a.getZ(i) > 0 ? 4 : 0); a.setXYZ(i, a.getX(i) * (1 + J[k]), a.getY(i) * (1 + J[(k + 3) % 8]), a.getZ(i) * (1 + J[(k + 5) % 8])); } box.computeVertexNormals();
    const sh = new THREE.BufferGeometry(); const T = [[-.5, 0, -.3], [.45, 0, -.42], [.1, 0, .6]], pos = [], nor = []; for (const [i, j, k, y] of [[0, 2, 1, 1], [0, 1, 2, -1]]) for (const v of [i, j, k]) { pos.push(T[v][0], y * .02, T[v][2]); nor.push(0, y, 0); } sh.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3)); sh.setAttribute('normal', new THREE.Float32BufferAttribute(nor, 3));
    const big = quality !== 'low'; this.chunks = new Pool(P, box, new THREE.MeshStandardMaterial({ roughness: .88, metalness: .05 }), big ? 320 : 160); this.chunks.mesh.castShadow = big; this.shards = new Pool(P, sh, new THREE.MeshStandardMaterial({ roughness: .08, metalness: .2, transparent: true, opacity: .72, side: THREE.DoubleSide, envMapIntensity: 1.6 }), big ? 240 : 120); scene.add(this.chunks.mesh, this.shards.mesh);
  }
  spawn({ pos, count = 8, color, material = 'wood', size = .12, velocity, dir, spread = 2.4, life = 7, radius = .2 }) {
    const r = this.rng, glass = material === 'glass', pool = glass ? this.shards : this.chunks, sh = SHAPE[material] || [1, .8, 1.1]; const n = Math.min(count, pool.n >> 1); c.set(color ?? COL[material] ?? 0x887a66); if (!pos) return; const v = velocity || dir, sc = velocity ? 1 : 3, vx = (v?.x || 0) * sc, vy = v?.y != null ? v.y * sc : 1.5, vz = (v?.z || 0) * sc, isNum = typeof velocity === 'number', S = isNum ? velocity : spread;
    const g = this.P.floorAt(pos.x, pos.z, pos.y + .3);
    for (let i = 0; i < n; i++) {
      const o = pool.spawn(), k = size * (.4 + r() * r() * 1.3); o.x = pos.x + (r() - .5) * 2 * radius; o.y = pos.y + (r() - .5) * 2 * radius; o.z = pos.z + (r() - .5) * 2 * radius; const a = r() * 6.283, u = .35 + r() * .9; o.vx = vx * (.5 + r() * .7) + Math.cos(a) * S * u; o.vz = vz * (.5 + r() * .7) + Math.sin(a) * S * u; o.vy = vy * (.4 + r()) + r() * S * .9; o.wx = (r() - .5) * 26; o.wy = (r() - .5) * 18; o.wz = (r() - .5) * 26; o.q.set(r() - .5, r() - .5, r() - .5, r() - .5).normalize(); o.sx = k * sh[0]; o.sy = glass ? k : k * sh[1]; o.sz = k * sh[2]; o.half = Math.min(o.sx, glass ? .012 : o.sy, o.sz) * .5 + .004; o.life = life * (.7 + r() * .6); o.light = LIGHT.has(material); o.gx = o.x; o.gz = o.z; o.g = g;
      const w = .72 + r() * .5; dcol.copy(c).multiplyScalar(w); pool.mesh.setColorAt(o.i, dcol);
    }
    pool.mesh.instanceColor.needsUpdate = true; pool.mesh.visible = true; }
  blast(p, rad, st) { for (const pool of [this.chunks, this.shards]) if (pool.live) for (const o of pool.items) { if (!o.on) continue; const x = o.x - p.x, y = o.y - p.y, z = o.z - p.z, d = Math.sqrt(x * x + y * y + z * z); if (d > rad) continue; const f = st * (1 - d / rad) / (d + .3); o.vx += x * f; o.vz += z * f; o.vy += Math.abs(y) * f + st * .4 * (1 - d / rad); o.sleep = false; o.wx += 9; } }
  update(dt) { this.chunks.update(dt); this.shards.update(dt); }
}
const dcol = new THREE.Color();
