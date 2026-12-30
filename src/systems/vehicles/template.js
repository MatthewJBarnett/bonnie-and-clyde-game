import * as THREE from 'three';
import { MODELS, buildModel } from './specs.js';
import { WHEELS, buildWheel } from './wheels.js';
// Shared geometry per model, built on first use and shifted so the origin is under the middle of the vehicle.
const cache = new Map(), wheelGeo = new Map();
export const wheelGeometry = (type, q) => { const k = type + q; let g = wheelGeo.get(k); if (!g) wheelGeo.set(k, g = buildWheel(type, q)); return g; };
export function template(id) {
  let t = cache.get(id); if (t) return t; const m = MODELS[id]; if (!m) return null; const r = buildModel(id, 2), D = r.dims, cz = (D.zMax + D.zMin) / 2;
  const sh = a => { for (let i = 2; i < a.length; i += 3) a[i] -= cz; }; sh(r.b.p); sh(r.g.b.p); for (const w of r.wheels) { w.z -= cz; w.r = w.r || r.wr; } for (const w of r.spares) w.z -= cz; for (const d of r.doors) { d.z -= cz; d.cz -= cz; } for (const s of r.seats) s[2] -= cz; if (r.steer) r.steer.z -= cz; r.exhaust[2] -= cz; for (const h of [...r.headlights, ...r.tails]) h[2] -= cz; r.hood.z -= cz; r.hood.z0 -= cz; r.hood.z1 -= cz; for (const g of r.g.info) g.z -= cz;
  const L = (D.zMax - D.zMin) / 2, cl = Math.max(.24, D.sill - .14), W = D.narrow || D.half - .02, p = m.car || {}, zw = (p.zw ?? .2) - cz, zc = Math.max(-L, (p.zr ? Math.min(...p.zr.map(q => q[1])) : -.8) - cz);
  const half = { x: W, y: (D.top - cl) / 2, z: L };
  const hull = r.bike ? [{ pos: { x: 0, y: .58, z: 0 }, half: { x: .2, y: .36, z: L - .08 }, part: 'body' }] : r.tractor ? [{ pos: { x: 0, y: .95, z: .1 }, half: { x: .30, y: .42, z: L - .15 }, part: 'body' }, { pos: { x: 0, y: .7, z: -.95 }, half: { x: .95, y: .5, z: .6 }, part: 'body' }] : [{ pos: { x: 0, y: (cl + D.belt) / 2, z: 0 }, half: { x: W, y: (D.belt - cl) / 2, z: L }, part: 'body' }, { pos: { x: 0, y: (D.belt + D.top) / 2, z: (zw + zc) / 2 }, half: { x: W * .80, y: (D.top - D.belt) / 2, z: (zw - zc) / 2 }, part: 'cabin' }];
  t = { id, m, geo: r.b.build(), glass: r.g.build(), info: r.g.info, panes: r.panes, wheels: r.wheels, spares: r.spares, doors: r.doors.filter(Boolean), seats: r.seats, steer: r.steer, exhaust: r.exhaust, exhaustUp: r.exhaustUp, headlights: r.headlights, tails: r.tails, hood: r.hood, dims: { ...D, zMax: L, zMin: -L }, half, clearance: cl, hull, cz, wheelType: r.wheelType, wr: r.wr, tw: r.tw, open: r.open || p.closed === false, bike: r.bike, tractor: r.tractor, lod: [null, null] };
  cache.set(id, t); return t;
}
// Single-mesh versions with baked wheels and dark glass. level 1 mid, 2 far.
export function lodGeometry(t, level) {
  if (t.lod[level - 1]) return t.lod[level - 1]; const q = 2 - level, r = buildModel(t.id, q), g = r.b.build(), parts = [g]; g.translate(0, 0, -t.cz);
  const gg = r.g.build(); if (gg) { const n = gg.attributes.position.count, mat = new Float32Array(n * 4), col = new Float32Array(n * 3); for (let i = 0; i < n; i++) { mat[i * 4] = .08; mat[i * 4 + 1] = .25; col.set([.012, .017, .018], i * 3); } gg.setAttribute('color', new THREE.BufferAttribute(col, 3)); gg.setAttribute('aMat', new THREE.BufferAttribute(mat, 4)); gg.deleteAttribute('aPane'); gg.translate(0, 0, -t.cz); parts.push(gg); }
  const wt = w => w.type || t.wheelType, add = (w, rot) => { const type = wt(w), src = wheelGeometry(type, q).clone(), W = WHEELS[type], R = w.r || t.wr, m = new THREE.Matrix4().makeTranslation(w.x, w.y, w.z); if (rot) m.multiply(rot); else if (w.side < 0) m.multiply(new THREE.Matrix4().makeRotationY(Math.PI)); m.multiply(new THREE.Matrix4().makeScale(type === 'lug' ? 1 : t.tw / W.w, R / W.r, R / W.r)); src.applyMatrix4(m); const a = src.attributes.aMat; for (let i = 0; i < a.count; i++) if (a.getZ(i) > .5) a.setZ(i, 3); parts.push(src); };
  for (const w of t.wheels) if (!(w.dual && level === 2)) add(w); for (const s of t.spares) add(s, new THREE.Matrix4().makeRotationFromEuler(s.rear ? new THREE.Euler(s.rx || 0, Math.PI / 2, 0, 'XYZ') : new THREE.Euler(0, s.side < 0 ? Math.PI : 0, 0)));
  return t.lod[level - 1] = merge(parts);
}
function merge(list) { const o = new THREE.BufferGeometry(), idx = []; let base = 0; for (const n of ['position', 'normal', 'color', 'aMat', 'uv', 'aPart']) { const s = list[0].attributes[n].itemSize, tot = list.reduce((a, g) => a + g.attributes[n].count, 0), arr = new Float32Array(tot * s); let k = 0; for (const g of list) { arr.set(g.attributes[n].array, k); k += g.attributes[n].array.length; } o.setAttribute(n, new THREE.BufferAttribute(arr, s)); } for (const g of list) { for (const i of g.index.array) idx.push(i + base); base += g.attributes.position.count; g.dispose(); } o.setIndex(idx); o.computeBoundingSphere(); return o; }
