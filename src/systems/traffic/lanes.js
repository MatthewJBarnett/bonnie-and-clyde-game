// Lane network over the world's road graph: right-hand lanes, turn connectors, junction conflicts, spawn spots, crossings.
import * as THREE from 'three';
const RANK = { highway: 3, street: 2, road: 2, dirt: 1 }, SPEED = { highway: 21, road: 14.5, dirt: 8.5, street: 9.5 };
export const wrap = a => { a = (a + Math.PI) % (Math.PI * 2); return a < 0 ? a + Math.PI : a - Math.PI; };
export const clamp = (x, a, b) => x < a ? a : x > b ? b : x;

// A track is anything a car can follow: arrays of x,y,z, distance s and a safe speed per point.
class Track {
  constructor(x, y, z) {
    const n = x.length; this.x = x; this.y = y; this.z = z; this.n = n; const s = this.s = new Float32Array(n), v = this.v = new Float32Array(n).fill(40);
    for (let i = 1; i < n; i++) s[i] = s[i - 1] + Math.hypot(x[i] - x[i - 1], z[i] - z[i - 1]); this.len = s[n - 1] || .01;
    for (let i = 1; i < n - 1; i++) { const a = Math.atan2(x[i] - x[i - 1], z[i] - z[i - 1]), b = Math.atan2(x[i + 1] - x[i], z[i + 1] - z[i]), k = Math.abs(wrap(b - a)) / Math.max(.5, (s[i + 1] - s[i - 1]) / 2); if (k > .004) v[i] = Math.max(2.6, Math.sqrt(2.6 / k)); }
    this.cars = []; this.hint = 0;
  }
  seg(s) { let i = this.hint; const S = this.s, m = this.n - 2; if (i > m) i = m; while (i < m && S[i + 1] < s) i++; while (i > 0 && S[i] > s) i--; return this.hint = i; }
  at(s, out) { const i = this.seg(s), S = this.s, t = (s - S[i]) / (S[i + 1] - S[i] || 1), a = this.x[i], b = this.z[i], dx = this.x[i + 1] - a, dz = this.z[i + 1] - b, l = Math.hypot(dx, dz) || 1; out.x = a + dx * t; out.z = b + dz * t; out.y = this.y[i] + (this.y[i + 1] - this.y[i]) * t; out.dx = dx / l; out.dz = dz / l; return out; }
  nearest(x, z) { let b = 1e9, bs = 0, bl = 0; for (let i = 0; i < this.n - 1; i++) { const ax = this.x[i], az = this.z[i], dx = this.x[i + 1] - ax, dz = this.z[i + 1] - az, l2 = dx * dx + dz * dz || 1, t = clamp(((x - ax) * dx + (z - az) * dz) / l2, 0, 1), ex = x - ax - dx * t, ez = z - az - dz * t, d = ex * ex + ez * ez; if (d < b) { b = d; bs = this.s[i] + t * Math.sqrt(l2); bl = (ex * -dz + ez * dx) / Math.sqrt(l2); } } return { d: Math.sqrt(b), s: bs, lat: bl }; }
}

export function createLanes(ctx) {
  const W = ctx.sys.world, R = W.roads, lanes = [], byKey = new Map(), conns = new Map(), confl = new Map(), nodes = new Map(), nodeOf = id => R.nodes[id]?.id === id ? R.nodes[id] : R.nodes.find(n => n.id === id);
  const edges = R.edges.filter(e => !e.blocked && !e.ford && e.length > 6);
  const usable = new Set(edges.map(e => e.id)), deg = id => nodeOf(id).edges.filter(e => usable.has(e)).length;
  for (const e of edges) for (const dir of [1, -1]) {
    const from = dir > 0 ? e.a : e.b, to = dir > 0 ? e.b : e.a, half = e.width / 2, off = e.kind === 'dirt' ? half * .46 : half * .5 - (e.kind === 'street' ? .35 : 0), P = dir > 0 ? e.points : [...e.points].reverse();
    const trimAt = id => { const N = nodeOf(id), d = deg(id); if (d <= 1) return 4.5; if (d === 2) return 1.2; let h = 0; for (const q of N.edges) if (q !== e.id && usable.has(q)) h = Math.max(h, (R.edges[q]?.id === q ? R.edges[q] : R.edges.find(z => z.id === q)).width / 2); return h + 2.2; };
    let t0 = trimAt(from), t1 = trimAt(to); const k = Math.min(1, e.length * .8 / (t0 + t1)); t0 *= k; t1 *= k;
    const X = [], Y = [], Z = []; let acc = 0; const put = (x, y, z) => { const n = X.length; if (n && Math.hypot(x - X[n - 1], z - Z[n - 1]) < .35) return; X.push(x); Y.push(y); Z.push(z); };
    for (let i = 0; i < P.length - 1; i++) { // walk the centre line, offset along averaged normals
      const a = P[i], b = P[i + 1], l = Math.hypot(b.x - a.x, b.z - a.z) || 1e-3, s0 = acc, s1 = acc + l; acc = s1; if (s1 < t0 || s0 > e.length - t1) continue;
      const nrm = j => { const p = P[Math.max(0, j - 1)], q = P[Math.min(P.length - 1, j + 1)], dx = q.x - p.x, dz = q.z - p.z, m = Math.hypot(dx, dz) || 1; return [-dz / m * off, dx / m * off]; }, na = nrm(i), nb = nrm(i + 1);
      const u0 = clamp((t0 - s0) / l, 0, 1), u1 = clamp((e.length - t1 - s0) / l, 0, 1), c = Math.max(1, Math.ceil(l * (u1 - u0) / 12)); for (let j = 0; j <= c; j++) { const u = u0 + (u1 - u0) * j / c; put(a.x + (b.x - a.x) * u + na[0] + (nb[0] - na[0]) * u, a.y + (b.y - a.y) * u, a.z + (b.z - a.z) * u + na[1] + (nb[1] - na[1]) * u); } }
    if (X.length < 2) continue; const L = new Track(X, Y, Z); Object.assign(L, { id: lanes.length, lane: true, edge: e, dir, from, to, kind: e.kind, town: e.town || null, off, half, t0, rank: RANK[e.kind] + (e.main ? .5 : 0), limit: SPEED[e.kind], crossings: [], back: null }); lanes.push(L); byKey.set(e.id * 2 + (dir > 0 ? 0 : 1), L);
  }
  for (const L of lanes) { L.back = byKey.get(L.edge.id * 2 + (L.dir > 0 ? 1 : 0)) || null; (nodes.get(L.from) || nodes.set(L.from, { id: L.from, out: [], in: [], res: [] }).get(L.from)).out.push(L); (nodes.get(L.to) || nodes.set(L.to, { id: L.to, out: [], in: [], res: [] }).get(L.to)).in.push(L); }
  for (const n of nodes.values()) { n.rank = Math.max(...n.in.map(l => l.rank)); n.ctl = n.in.length > 2; const p = nodeOf(n.id).pos; n.x = p.x; n.z = p.z; }
  for (const c of W.crossings || []) if (c.edge) for (const d of [0, 1]) { const L = byKey.get(c.edge.id * 2 + d); if (!L) continue; const q = L.nearest(c.pos.x, c.pos.z); L.crossings.push({ s: q.s, c, gap: 5.2 + 2 / Math.max(.4, Math.abs(Math.sin(c.roadDir - c.railDir))) }); }

  const A = {}, B = {}; let cid = 0;
  function connector(a, b) {
    const k = a.id * 65536 + b.id; let c = conns.get(k); if (c) return c; a.at(a.len, A); b.at(0, B); const d = Math.hypot(B.x - A.x, B.z - A.z), uturn = b === a.back, turn = wrap(Math.atan2(B.dx, B.dz) - Math.atan2(A.dx, A.dz)), h = uturn ? 5.5 : d * (Math.abs(turn) > .5 ? .56 : .36);
    const x = [], y = [], z = [], n = d < 3 && !uturn ? 4 : 14; for (let i = 0; i <= n; i++) { const t = i / n, m = 1 - t, q0 = m * m * m, q1 = 3 * m * m * t, q2 = 3 * m * t * t, q3 = t * t * t; x.push(q0 * A.x + q1 * (A.x + A.dx * h) + q2 * (B.x - B.dx * h) + q3 * B.x); z.push(q0 * A.z + q1 * (A.z + A.dz * h) + q2 * (B.z - B.dz * h) + q3 * B.z); y.push(A.y + (B.y - A.y) * t); }
    c = new Track(x, y, z); Object.assign(c, { id: cid++, conn: true, a, b, node: nodes.get(a.to), turn, kind: a.kind, limit: Math.min(a.limit, b.limit), town: a.town, off: a.off, half: a.half, crossings: [], back: null }); conns.set(k, c); return c;
  }
  function conflict(p, q) { if (p === q || p.a === q.a) return false; if (p.b === q.b) return true; const k = Math.min(p.id, q.id) * 65536 + Math.max(p.id, q.id); let r = confl.get(k); if (r === undefined) { r = false; for (let i = 0; i < p.n && !r; i++) for (let j = 0; j < q.n; j++) if ((p.x[i] - q.x[j]) ** 2 + (p.z[i] - q.z[j]) ** 2 < 6.2) { r = true; break; } confl.set(k, r); } return r; }
  // where to go next. pref(lane) -> weight multiplier
  function choose(L, rnd, pref) { const n = nodes.get(L.to), o = n.out; let t = 0; const w = choose.w; w.length = 0; for (const c of o) { let q = 0; if (c !== L.back) { q = { highway: 3, street: 1.6, road: 1.8, dirt: .22 }[c.kind]; if (nodes.get(c.to).out.length < 2) q *= .06; if (c.kind === L.kind) q *= 1.5; if (pref) q *= pref(c); } w.push(q); t += q; } if (t <= 0) return L.back && o.includes(L.back) ? L.back : null; let r = rnd() * t; for (let i = 0; i < o.length; i++) if ((r -= w[i]) <= 0 && w[i] > 0) return o[i]; return o.find((c, i) => w[i] > 0); } choose.w = [];

  // spots where a car may appear, in a coarse grid
  const G = 128, spots = new Map(); for (const L of lanes) { if (L.len < 14) continue; const step = 34; for (let s = 6; s < L.len - 5; s += step) { L.at(s, A); const k = Math.floor(A.x / G) * 4096 + Math.floor(A.z / G); (spots.get(k) || spots.set(k, []).get(k)).push({ L, s, x: A.x, z: A.z }); } }
  function spotsNear(x, z, r0, r1, out) { out.length = 0; for (let i = Math.floor((x - r1) / G); i <= Math.floor((x + r1) / G); i++) for (let j = Math.floor((z - r1) / G); j <= Math.floor((z + r1) / G); j++) { const l = spots.get(i * 4096 + j); if (l) for (const p of l) { const d = (p.x - x) ** 2 + (p.z - z) ** 2; if (d >= r0 * r0 && d <= r1 * r1) out.push(p); } } return out; }
  // lane under a car, matching its heading
  function match(x, z, h, maxD = 7, maxA = 1.1) { const near = R.edges.length && W.nearestRoad(x, z), out = { L: null, s: 0, lat: 0 }; if (!near?.edge) return null; const cand = [near.edge]; for (const id of [near.edge.a, near.edge.b]) { const n = nodes.get(id); if (n && Math.hypot(n.x - x, n.z - z) < 25) for (const L of n.out) if (!cand.includes(L.edge)) cand.push(L.edge); } let best = 1e9; for (const e of cand) for (const d of [0, 1]) { const L = byKey.get(e.id * 2 + d); if (!L) continue; const q = L.nearest(x, z); if (q.d > maxD || q.s > L.len - 1) continue; L.at(q.s, A); const da = Math.abs(wrap(Math.atan2(A.dx, A.dz) - h)); if (da > maxA) continue; const c = q.d + da * 3; if (c < best) { best = c; out.L = L; out.s = q.s; out.lat = q.lat; } } return out.L ? out : null; }
  return { lanes, nodes, connector, conflict, choose, spotsNear, match, byKey, laneOf: (edge, dir) => byKey.get(edge.id * 2 + (dir > 0 ? 0 : 1)), Track, V: THREE };
}
