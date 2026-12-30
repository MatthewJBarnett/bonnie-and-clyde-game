// Ambient drivers. While nothing disturbs them they glide along lanes (cheap, smooth); a crash, a theft or a scare hands the car to real physics.
import * as THREE from 'three';
import { clamp, wrap } from './lanes.js';
const X = new THREE.Vector3(1, 0, 0), Z = new THREE.Vector3(0, 0, 1), Y = new THREE.Vector3(0, 1, 0), V = new THREE.Vector3(), V2 = new THREE.Vector3(), Q = new THREE.Quaternion(), Q2 = new THREE.Quaternion();
const SURF = { highway: 'asphalt', street: 'asphalt', road: 'gravel', dirt: 'dirt' }, A = {}, B = {};
// speed factor and absolute cap by model
const PACE = { ford_model_t: [.72, 15], tractor: [.5, 5.5], truck_flatbed: [.82, 17], truck_oil: [.78, 16], truck_mail: [.85, 16], truck_moonshine: [1.12, 25], bus: [.86, 18], hearse: [.6, 11], packard: [1.05, 26], ford_v8_sedan: [1.08, 26], ford_v8_b400: [1.12, 27], buick_roadster: [1.1, 27], motorcycle: [1.12, 25], ambulance: [1.15, 26] };
export const ANGRY = ['Where\'d you learn to drive?', 'You hit my automobile!', 'That car cost me four hundred dollars!', 'Are you blind, mister?', 'Look what you done to my fender!'], SCARED = ['Lord have mercy!', 'Don\'t shoot!', 'Take the car, just let me go!', 'They got guns!'], HONKED = ['All right, all right!', 'Keep your shirt on!', 'Go around, then!'];

export function createCars(T) {
  const { ctx, lanes, people } = T, agents = new Set(), byV = new Map(), rnd = ctx.makeRng('traffic' + Math.floor(ctx.elapsed * 1000)), near = [], SX = new Float32Array(20), SZ = new Float32Array(20), SD = new Float32Array(20), snd = (n, p, o) => ctx.sys.audio?.play?.(n, { pos: p.clone(), ...o });
  const top = () => T.players();

  // ---- making and unmaking -------------------------------------------------------------------
  function add(v, L, s, o = {}) {
    const d = v.data, t = v.vis?.t, P = PACE[d.model] || [1, 23]; const g = { v, kin: true, seg: L, s, queue: [], spd: o.speed ?? L.limit * .8, acc: 0, lat: o.lat || 0, latT: 0, wb: Math.max(1.6, d.body?.wheelbase || 2.6), hx: t?.half.x || .85, hz: t?.half.z || 2.1, style: .82 + rnd() * .34, nerve: rnd(), gf: 0, gs2: 0, pace: P[0], cap: P[1], sense: rnd() * .12, gap: 1e9, gs: 0, who: null, wait: 0, honk: 2 + rnd() * 4, panic: 0, pull: 0, pass: null, rx: 0, rz: 0, set: false, pitch: 0, res: null, state: 'drive', t: 0, driver: null, stuck: 0, noDriverT: 0, spin: 0, lvx: 0, lvz: 0, trail: o.trail || null, stopAt: null, stopT: 0, born: ctx.elapsed, dist: 1e3, role: o.role || null };
    L.cars.push(g); agents.add(g); byV.set(v, g); d.traffic = true; d.keepLights = true; d.engineOn = true; d.keys = true; d.persistent = false; const b = d.body; if (b) { const real = b.step; b.step = dt => { if (g.kin) return; real.call(b, dt); }; g.unhook = () => { delete b.step; if (b.step !== real) b.step = real; }; b.gear = 2; }
    plan(g); return g;
  }
  function leaveSeg(g) { const i = g.seg ? g.seg.cars.indexOf(g) : -1; if (i >= 0) { const c = g.seg.cars; c[i] = c[c.length - 1]; c.pop(); } unreserve(g); }
  const unreserve = g => { if (!g.res) return; const l = g.res.node.res, i = l.indexOf(g.res); if (i >= 0) l.splice(i, 1); g.res = null; };
  // forget the car but leave it in the world
  function release(g) { if (!agents.delete(g)) return; toBody(g); leaveSeg(g); g.seg = null; byV.delete(g.v); g.unhook?.(); const d = g.v.data; d.keepLights = false; d.lightsBy = false; d.traffic = false; }
  function drop(g) { if (!agents.delete(g)) return; leaveSeg(g); byV.delete(g.v); g.unhook?.(); purge(g.v); if (g.driver && !g.driver.removed && !g.driver.data.vehicle) people.remove(g.driver); }
  function purge(v) { if (v.removed) return; for (const p of [...(v.data.seats || [])]) if (p?.data?.traffic) people.remove(p); ctx.entities.remove(v); }

  // ---- route ---------------------------------------------------------------------------------
  const PREF = { bus: c => c.kind === 'dirt' ? .02 : 1, tractor: c => c.kind === 'highway' ? .1 : c.kind === 'dirt' ? 5 : 1, truck_moonshine: c => c.kind === 'dirt' ? 4 : 1, truck_oil: c => c.kind === 'dirt' ? .1 : 1 };
  function plan(g) { let L = g.queue.length ? g.queue[g.queue.length - 1] : g.seg; if (L.conn) { g.queue.push(L.b); L = L.b; } while (g.queue.length < 3) { const n = lanes.choose(L, rnd, PREF[g.v.data.model]); if (!n) return; g.queue.push(lanes.connector(L, n), n); L = n; } }
  function advance(g) { let guard = 0; while (g.s > g.seg.len && guard++ < 6) { const over = g.s - g.seg.len, nx = g.queue[0]; if (!nx) { g.s = g.seg.len; g.spd = 0; g.end = true; return; } const c = g.seg.cars, i = c.indexOf(g); if (i >= 0) { c[i] = c[c.length - 1]; c.pop(); } g.prev = g.seg; if (g.seg.conn) unreserve(g); g.queue.shift(); g.seg = nx; g.s = over; nx.cars.push(g); g.stopAt = null; g.xDone = null; if (nx.lane) { plan(g); busStop(g); } } }
  // position `d` metres ahead of (or behind) the car on its route
  function ahead(g, d, out) { let s = g.s + d, L = g.seg, k = 0; if (s < 0 && g.prev && (g.prev.conn ? g.prev.b === L : L.a === g.prev)) { L = g.prev; s += L.len; } while (s > L.len) { const n = g.queue[k++]; if (!n) { s = L.len; break; } s -= L.len; L = n; } L.at(clamp(s, 0, L.len), out); out.L = L; out.s2 = s; return out; }

  // ---- what is in the way ----------------------------------------------------------------------
  function sense(g) {
    const v = g.v, R = 7 + g.spd * 2.3 + g.hz, n = Math.min(18, Math.ceil(R / 2.6)); g.gap = 1e9; g.gs = 0; g.who = null; g.whoLat = 0;
    for (let i = 0; i <= n; i++) { ahead(g, i * 2.6, A); const lat = g.latT !== g.lat ? g.lat + (g.latT - g.lat) * Math.min(1, i * 2.6 / 9) : g.lat; SX[i] = A.x - A.dz * lat; SZ[i] = A.z + A.dx * lat; SD[i] = i * 2.6; }
    ahead(g, R * .5, A); const list = ctx.entities.near(A.x, A.z, R * .5 + 7);
    for (const e of list) {
      if (e === v || e.data?.vehicle || e.data?.noBlock || e.data?.onTrain) continue; const k = e.kind; if (k !== 'vehicle' && k !== 'ped' && k !== 'animal' && !(k === 'prop' && (e.radius > .45 || e.tags.has('wagon')))) continue; if (!e.alive && k !== 'vehicle' && e.radius < .9 && g.nerve > .5) continue; if (Math.abs(e.pos.y - v.pos.y) > 3.2) continue;
      const o = byV.get(e); if (o?.kin && inChain(g, o)) continue; let px = e.pos.x, pz = e.pos.z; const vx = e.vel?.x || 0, vz = e.vel?.z || 0;
      for (let i = 0; i < n; i++) {
        const dx = SX[i + 1] - SX[i], dz = SZ[i + 1] - SZ[i], l = Math.hypot(dx, dz) || 1, ux = dx / l, uz = dz / l; let tx = px, tz = pz; if (k === 'ped' || k === 'animal') { const tt = Math.min(1.5, SD[i] / Math.max(4, g.spd)); tx += vx * tt; tz += vz * tt; }
        const f = (tx - SX[i]) * ux + (tz - SZ[i]) * uz; if (f < (i ? -.4 : -1) || f > l + .4) continue; const lat = (tx - SX[i]) * -uz + (tz - SZ[i]) * ux; let ew = e.radius || .4, el = ew; const h = e.vis?.t?.half || (k === 'prop' && e.data.half); if (h) { const c = Math.abs(Math.sin(e.heading) * ux + Math.cos(e.heading) * uz), s = Math.sqrt(Math.max(0, 1 - c * c)); ew = h.x * c + h.z * s; el = h.z * c + h.x * s; }
        const along = vx * ux + vz * uz, room = g.hx + ew + (k === 'vehicle' ? .22 : .45); if (Math.abs(lat) > room) continue; if (k === 'vehicle' && along < -1 && Math.abs(lat) > room - .55) continue; const gap = SD[i] + f - g.hz - el; if (gap < -g.hz * 1.2) continue; if (gap < g.gap) { g.gap = Math.max(0, gap); g.gs = Math.max(0, along); g.who = e; g.whoLat = lat; g.whoL = el; } break;
      }
    }
  }
  const inChain = (g, o) => { if (o.seg === g.seg) return true; for (let i = 0; i < g.queue.length; i++) if (g.queue[i] === o.seg) return true; return false; };
  // nearest lane-following car ahead on the same route
  function leader(g) { let best = null, bs = 1e9; for (const o of g.seg.cars) if (o !== g && o.s > g.s && o.s - g.s < bs && !(g.pass && o === g.pass.o)) { bs = o.s - g.s; best = o; } let off = g.seg.len - g.s; for (let i = 0; i < g.queue.length && !best && off < 75; i++) { const q = g.queue[i]; for (const o of q.cars) if (o !== g && o.s + off < bs) { bs = o.s + off; best = o; } off += q.len; } g.lead = best; g.leadGap = best ? bs - g.hz - best.hz - (best.trail ? best.trail : 0) : 1e9; return best; }

  // ---- junctions -------------------------------------------------------------------------------
  function mayGo(g, c) {
    const n = c.node; if (!n.ctl) return true; if (g.res) return true; const hurry = g.panic > 0, waited = g.wait > 6 + g.nerve * 4;
    for (let i = n.res.length - 1; i >= 0; i--) { const r = n.res[i], o = r.g; if (!agents.has(o) || !o.kin || (o.spd < .4 && o.seg !== r.c && ctx.elapsed - r.t > 5)) { if (o.res === r) o.res = null; n.res.splice(i, 1); continue; } if (!hurry && lanes.conflict(c, r.c)) return false; }
    if (!hurry && !waited) for (const L of n.in) { if (L === c.a) continue; const major = L.rank > c.a.rank + .2, equal = Math.abs(L.rank - c.a.rank) <= .2; for (const o of L.cars) { if (!o.kin || o.spd < 1.5) continue; const eta = (L.len - o.s) / o.spd; if (eta > (major ? 4.2 : 1.6)) continue; const oc = o.queue[0]; if (!oc?.conn || !lanes.conflict(c, oc)) continue; if (major || equal && c.turn > .5 === oc.turn > .5 && o.v.id < g.v.id || oc.turn < c.turn - .5) return false; } }
    // give way to people at the wheel
    for (const p of top()) { const q = p.data?.vehicle; if (!q || q === g.v) continue; const dx = n.x - q.pos.x, dz = n.z - q.pos.z, d = Math.hypot(dx, dz), sp = q.vel.length(); if (d < 45 && sp > 4 && (q.vel.x * dx + q.vel.z * dz) / (d * sp || 1) > .6 && d / sp < 2.6 && !hurry) { const h = Math.abs(wrap(Math.atan2(dx, dz) - g.v.heading)); if (h > .5) return false; } }
    const out = c.b; for (const o of out.cars) if (o.s < g.hz * 2 + 3 && o.spd < 1.5) return false; // keep the box clear
    n.res.push(g.res = { g, c, node: n, t: ctx.elapsed }); return true;
  }

  // ---- speed -------------------------------------------------------------------------------------
  const idm = (v, v0, gap, dv, a, b, T) => { const free = 1 - (v / Math.max(.1, v0)) ** 4; if (gap > 1e8) return a * free; const s = 2.6 + Math.max(0, v * T + v * dv / (2 * Math.sqrt(a * b))); return a * (free - (s / Math.max(.3, gap)) ** 2); };
  function think(g, dt) {
    const v = g.v, d = v.data, L = g.seg, wild = g.panic > 0, wet = ctx.sys.environment?.gripMultiplier ?? 1; g.panic = Math.max(0, g.panic - dt); g.pull = Math.max(0, g.pull - dt);
    let v0 = Math.min(L.limit * g.style * g.pace, g.cap) * (T.night > .6 ? .88 : 1) * (.55 + .45 * wet); if (wild) v0 = Math.max(v0 * 1.45, 13); if (g.pull > 0) v0 *= .35; if (g.role === 'hold') v0 = 0;
    const a = wild ? 3 : 1.5 * (g.pace > .8 ? 1 : .7), b = wild ? 5 : 2.6, Th = wild ? .5 : 1.15 + (1 - g.nerve) * .5;
    // bends and the end of the lane
    let s = g.s, T1 = L, k = 0, dist = 0; const look = g.spd * g.spd / (2 * b) + 10; for (let i = 0; i < 40 && dist < look; i++) { let j = T1.seg(clamp(s, 0, T1.len)) + 1; const vv = T1.v[j] * (wild ? 1.35 : 1) * Math.sqrt(wet); if (vv < v0) v0 = Math.min(v0, Math.max(i ? 0 : vv, Math.sqrt(vv * vv + 2 * b * .7 * Math.max(0, dist)))); if (T1.limit * g.style < v0 && k) v0 = Math.min(v0, Math.sqrt((T1.limit * g.style * (wild ? 1.5 : 1)) ** 2 + 2 * b * .5 * dist)); const nx = T1.s[j]; dist += Math.max(.5, nx - s); s = nx + .01; if (s >= T1.len) { T1 = g.queue[k++]; if (!T1) break; s = 0; } }
    let acc = idm(g.spd, v0, 1e9, 0, a, b, Th), stop = 1e9, why = null;
    if (leader(g)) { const o = g.lead; acc = Math.min(acc, idm(g.spd, v0, g.leadGap, g.spd - o.spd, a, b, Th)); if (g.leadGap < 8) why = 'queue'; }
    if ((g.sense -= dt) < 0) { g.sense = g.dist < 120 ? .1 : g.dist < 260 ? .22 : .5; if (g.dist < 330) sense(g); else g.gap = 1e9; } else if (g.gap < 1e8) g.gap = Math.max(0, g.gap - (g.spd - g.gs) * dt);
    if (g.gap < 1e8) { const still = g.gs < .5 && g.who?.kind !== 'ped'; acc = Math.min(acc, idm(g.spd, v0, g.gap - (still ? 2.6 : .3), g.spd - g.gs, a, b, Th * .8)); if (g.gap < 9) why = 'block'; }
    // junction ahead
    const c = L.conn ? null : g.queue[0], end = L.len - g.s - g.hz + .6; if (c?.node.ctl && end < look + 14) { const minor = L.rank < c.node.rank - .2; if (!g.res && !(end < 26 && mayGo(g, c))) { stop = Math.min(stop, end); if (end < 7) why ||= 'yield'; } if (minor && !wild) { const lim = Math.sqrt(9 + 2 * b * .6 * Math.max(0, end)); if (g.spd > lim) acc = Math.min(acc, -b * .9); } } else if (!c && !L.conn && !g.queue.length) stop = Math.min(stop, end - 1);
    // railway crossings
    for (const q of L.crossings) { const e = q.s - q.gap - g.s - g.hz; if (e < -1.5 || e > look + 25) continue; if (T.trains?.closing(q.c, wild || g.nerve > .93 ? 1.2 : 6.5 + e / Math.max(4, g.spd) * .5)) { if (e < 4 && !g.xSaid) { g.xSaid = true; } stop = Math.min(stop, Math.max(0, e)); if (e < 8) why = 'train'; } else if (!wild && e > 0 && e < 30 && g.spd > 7) acc = Math.min(acc, -1.2); }
    if (g.stopAt != null) { const e = g.stopAt - g.s; if (e < -3) { g.stopAt = null; } else { stop = Math.min(stop, Math.max(0, e)); g.latT = g.edgeLat; if (e < 1.2 && g.spd < .5) { g.stopT -= dt; why = 'stop'; if (!g.stopRung) { g.stopRung = true; T.busArrived?.(g); } if (g.stopT <= 0) { g.stopAt = null; g.latT = 0; } } } }
    if (stop < 1e8) { const need = g.spd * g.spd / (2 * Math.max(.4, stop)); if (need > b * .55 || stop < 3) acc = Math.min(acc, stop < .5 ? -6 : -need * 1.08); if (stop < 1.6) acc = Math.min(acc, -Math.max(1.5, g.spd * 2)); }
    if (g.state === 'hands') { acc = Math.min(acc, -6.5); why = 'gun'; }
    acc = clamp(acc, wild ? -8.5 : -7, a); g.acc += (acc - g.acc) * Math.min(1, dt * 7); const was = g.spd; g.spd = Math.max(0, g.spd + g.acc * dt); if (g.spd < .12 && acc < .05) { g.spd = 0; g.acc = Math.min(0, g.acc); } g.why = why;
    // tight behind a dead car: roll back for room to steer out
    if (g.back > 0) { g.back -= dt; g.spd = 0; if (!g.seg.cars.some(o => o !== g && o.s < g.s && g.s - o.s < 9)) g.s = Math.max(.2, g.s - dt * 1.3); }
    if (g.spd < .4 && was < .5) { g.wait += dt; g.stuck += why === 'train' || why === 'stop' ? 0 : dt; } else { g.wait = Math.max(0, g.wait - dt * 2); if (g.spd > 2) g.stuck = 0; }
    if (g.wait > 1.2 && why === 'block' && g.who) blocked(g, dt); if (why === 'queue' && g.wait > 5 && g.dist < 90 && (g.honk -= dt) < 0) { g.honk = 7 + rnd() * 16; if (g.nerve > .55) T.honk(v, .25 + rnd() * .3); }
    passing(g, dt); d.body && (d.body.controls.brake = g.acc < -.7 && g.spd > .3 || g.spd === 0 ? .3 : 0, d.body.controls.throttle = 0, d.body.controls.steer = 0, d.body.controls.handbrake = 0);
  }
  // something is standing in the lane
  function blocked(g, dt) {
    const e = g.who, person = e.kind === 'ped' || e.kind === 'animal'; if ((g.honk -= dt) < 0) { g.honk = 2.2 + rnd() * 4.5; T.honk(g.v, person ? .5 : .35); if (person && g.driver && rnd() < .4 && !g.panic) people.say(g.driver, e.kind === 'animal' ? 'Get along there!' : ['Hey! Get out of the road!', 'You want to get killed?', 'Move it, friend!'][rnd() * 3 | 0]); }
    if (g.pass || g.seg.conn) return; const wait = person ? 4.5 : e.kind === 'vehicle' && e.data.driver && !byV.get(e)?.dead ? 4 : 1.2; if (g.wait < wait) return; tryPass(g, e, g.gap, (g.whoL || 1) * 2);
  }
  function clearAhead(g, L, s, len) { // is the oncoming lane free for `len` metres?
    const K = L.back; if (!K) return true; const m = K.len - s; for (const o of K.cars) if (o.s < m + 3 && m - o.s < len + o.spd * 3.2) return false; for (const p of top()) { const q = p.data?.vehicle; if (!q || q === g.v) continue; const dx = q.pos.x - g.v.pos.x, dz = q.pos.z - g.v.pos.z, f = dx * Math.sin(g.v.heading) + dz * Math.cos(g.v.heading), l = Math.abs(dx * Math.cos(g.v.heading) - dz * Math.sin(g.v.heading)); if (f > 0 && f < len + 25 && l < 7 && q !== g.who) return false; } return true;
  }
  function tryPass(g, e, gap, len) { const L = g.seg, need = gap + len + g.hz * 2 + 6; if (L.len - g.s < need + 6 || L.crossings.some(q => q.s > g.s && q.s < g.s + need + 8)) { if (g.wait < 14) return; } if (!clearAhead(g, L, g.s, need + 12)) return; if (gap < 2.4 && !(g.back > 0) && !g.backed) { g.back = 2; g.backed = true; return; } g.backed = false; const off = Math.min(L.off * 2, 5.2), right = g.whoLat < -.9 && L.half - L.off - g.hx > 1.2; g.pass = { e, o: byV.get(e) || null, end: g.s + need, L }; g.latT = right ? Math.min(2.4, L.half - L.off) : -off * (L.kind === 'dirt' ? .95 : .92); g.sense = 0; }
  function passing(g, dt) {
    const L = g.seg, p = g.pass;
    if (p) { let done = L !== p.L; if (!done && p.e && !p.e.removed) { const f = (p.e.pos.x - g.v.pos.x) * Math.sin(g.v.heading) + (p.e.pos.z - g.v.pos.z) * Math.cos(g.v.heading); done = f < -(g.hz + 5); } else done = done || g.s > p.end; if (done || L.len - g.s < 9) { g.pass = null; g.latT = 0; } else if (g.lat - g.latT > 1.2 || g.latT - g.lat > 1.2) g.spd = Math.min(g.spd, 6 + (g.panic ? 8 : 0)); return; }
    // impatient drivers overtake tractors, wagons and Model Ts on the open road
    const o = g.lead; if (o && g.pull <= 0 && L.lane && !L.town && L.kind !== 'dirt' && g.nerve > .35 && g.leadGap < 16 && o.seg === L && o.kin && o.cap < g.cap * .75 && o.spd < L.limit * g.style * g.pace * .75 && o.spd > 1) { const len = (g.leadGap + g.hz * 2 + o.hz * 2 + 8) * Math.max(1.4, g.cap / Math.max(3, g.cap - o.spd)); if (L.len - g.s > len + 30 && !L.crossings.some(q => q.s > g.s && q.s < g.s + len + 20) && clearAhead(g, L, g.s, len + 40)) { g.pass = { e: o.v, o, end: g.s + len, L }; g.latT = -L.off * 1.9; if (rnd() < .5) T.honk(g.v, .2); } }
    else if (g.pull > 0) g.latT = edge(g, L); else if (g.stopAt == null) g.latT = g.panic > 0 && L.lane ? -.4 : 0;
  }
  const edge = (g, L) => L.half - L.off - g.hx + (L.town ? -.1 : .9);
  function busStop(g) { if (g.v.data.model !== 'bus' || !g.seg.town || g.seg.len < 70 || g.seg.kind !== 'street' || rnd() < .35) return; g.stopAt = g.seg.len * (.4 + rnd() * .25); g.stopT = 7 + rnd() * 5; g.edgeLat = g.seg.half - g.seg.off - g.hx - .25; g.stopRung = false; }

  // ---- pose ------------------------------------------------------------------------------------------
  function pose(g, dt) {
    const v = g.v, b = v.data.body, wb = g.wb, rate = .55 + g.spd * .22; const l0 = g.lat; g.lat += clamp(g.latT - g.lat, -rate * dt, rate * dt); if (g.spd < .05 && !g.back) g.lat = l0;
    ahead(g, wb * .5, A); let fx = A.x - A.dz * g.lat, fz = A.z + A.dx * g.lat; const ly = A.y; if (!g.set) { g.set = true; ahead(g, -wb * .5, B); if (g.fromPose) { g.rx = v.pos.x - Math.sin(v.heading) * wb * .5; g.rz = v.pos.z - Math.cos(v.heading) * wb * .5; g.fromPose = false; } else { g.rx = fx - A.dx * wb; g.rz = fz - A.dz * wb; } }
    let dx = fx - g.rx, dz = fz - g.rz; const l = Math.hypot(dx, dz) || 1; dx /= l; dz /= l; if (g.back > 0) { ahead(g, -wb * .5, B); g.rx = B.x - B.dz * g.lat; g.rz = B.z + B.dx * g.lat; } else { g.rx = fx - dx * wb; g.rz = fz - dz * wb; } const h0 = v.heading, h = Math.atan2(dx, dz), x = (fx + g.rx) / 2, z = (fz + g.rz) / 2; ground(g, x, z, h, ly, dt); v.pos.set(x, g.y, z); v.heading = h; v.vel.set(dx * g.spd, 0, dz * g.spd);
    g.pitch += (clamp(-g.acc * .007, -.035, .035) - g.pitch) * Math.min(1, dt * 5); const roll = clamp(wrap(h - h0) / Math.max(dt, .005) * g.spd * .0022, -.05, .05); g.roll = (g.roll || 0) + (roll - (g.roll || 0)) * Math.min(1, dt * 4);
    const up = Math.atan2(g.gf, 1), side = Math.atan2(g.gs2, 1); Q.setFromAxisAngle(Y, h).multiply(Q2.setFromAxisAngle(X, g.pitch - up)).multiply(Q2.setFromAxisAngle(Z, side + g.roll));
    const o = v.object3D; if (o) { o.position.copy(v.pos); o.quaternion.copy(Q); }
    const steer = clamp(wrap(Math.atan2(A.dx, A.dz) - h) * 1.5, -.55, .55); g.st = (g.st || 0) + (steer - (g.st || 0)) * Math.min(1, dt * 8); if (!b) return;
    if (b.axes && b.origin) { b.quat.copy(Q); b.axes(); const R = b.R; b.pos.set(v.pos.x + R[3] * b.comY + R[6] * b.comZ, v.pos.y + R[4] * b.comY + R[7] * b.comZ, v.pos.z + R[5] * b.comY + R[8] * b.comZ); b.vel.copy(v.vel); b.angVel.set(0, 0, 0); b.origin.copy(v.pos); b.up.set(R[3], R[4], R[5]); b.forward?.set(R[6], R[7], R[8]); b.asleep = true; b.still = 1; b.speed = b.forwardSpeed = g.spd; b.airTime = 0; b.onGround = true; b.steer = g.st; } else { b.quat?.copy?.(Q); b.vel?.copy?.(v.vel); if ('fs' in b) b.fs = g.spd; if (b.steer !== undefined) b.steer = g.st; }
    g.lvx = b.vel.x; g.lvz = b.vel.z; g.lvy = 0; const near = g.dist < 140, sf = g.seg.kind === 'dirt' && ctx.sys.world.wetness > .45 ? 'mud' : SURF[g.seg.kind]; for (const w of b.wheels || []) { w.spin = (w.spin + g.spd / w.radius * dt * (g.back > 0 ? -1 : 1)) % 628; w.steer = w.steers ?? w.front ? g.st : 0; w.contact = true; w.slip = 0; w.surface = sf; w.S && (w.compression = .5); w.hubY = w.radius; if (near) { const X0 = w.x, Z0 = w.z; w.pos.set(v.pos.x + Math.cos(h) * X0 + dx * Z0, v.pos.y, v.pos.z - Math.sin(h) * X0 + dz * Z0); } }
    const t = g.spd / Math.max(8, g.cap), gear = t < .28 ? t / .28 : t < .6 ? .45 + (t - .28) / .32 * .5 : .55 + (t - .6) * .9; b.rpm01 += (clamp(.14 + gear * .62, 0, 1) - b.rpm01) * Math.min(1, dt * 5); b.load01 = clamp(.2 + g.acc * .35, 0, 1);
  }
  function ground(g, x, z, h, ly, dt) { // height and slopes; distant cars sample less often
    const W = ctx.sys.world, sx = Math.sin(h), cz = Math.cos(h), far = g.dist > 160; g.gT = (g.gT || 0) - dt; const H = (a, b, y) => { const k = W.deckAt?.(a, b); if (k != null && Math.abs(k - y) < 1.4) return k; const t = W.heightAt(a, b); return Math.abs(t - y) > 2.6 ? y : t; };
    if (!far || g.gT < 0 || g.y === undefined) { g.gT = .4; const r = 1.3, f = H(x + sx * r, z + cz * r, ly), k = H(x - sx * r, z - cz * r, ly), a = g.dist < 60 ? H(x + cz * .7, z - sx * .7, ly) - H(x - cz * .7, z + sx * .7, ly) : 0, y = (f + k) / 2 + .02; g.gf += ((f - k) / (2 * r) - g.gf) * (g.y === undefined ? 1 : Math.min(1, dt * 9)); g.gs2 += (a / 1.4 - g.gs2) * (g.y === undefined ? 1 : Math.min(1, dt * 6)); if (g.y === undefined || Math.abs(y - g.y) > 1.5) { g.y = y; g.gf = (f - k) / (2 * r); g.gs2 = a / 1.4; } else g.y += (y - g.y) * Math.min(1, dt * 14 + g.spd * dt * .6); g.y0 = g.y - ly; } else g.y = ly + g.y0; }

  // ---- hand over to physics --------------------------------------------------------------------------
  function toBody(g) { if (!g.kin) return; g.kin = false; const b = g.v.data.body; if (!b) return; const vx = b.vel?.x ?? g.v.vel.x, vz = b.vel?.z ?? g.v.vel.z; if (b.wake) b.wake(); if (b.vel) b.vel.set(vx, 0, vz); if (b.write) b.write(0); b.controls.brake = 0; g.v.data.active = 4; }
  function crashOut(g, speed, other) { // stop following the lane and settle under real physics
    if (g.kin) { toBody(g); leaveSeg(g); g.seg = null; g.queue.length = 0; g.pass = null; } g.state = 'crashed'; g.t = 0; g.impact = Math.max(g.impact || 0, speed); g.hitBy = other; const c = g.v.data.body?.controls; if (c) { c.throttle = 0; c.brake = 1; c.handbrake = .6; } }
  function rejoin(g) { const v = g.v, m = lanes.match(v.pos.x, v.pos.z, v.heading, 4.5, .8); if (!m || m.L.len - m.s < 6) return false; ctx.sys.vehicles?.aiStop?.(v); const sp = Math.max(0, v.data.body?.forwardSpeed || 0); g.kin = true; g.seg = m.L; g.s = m.s; g.lat = m.lat; g.latT = 0; g.queue.length = 0; g.prev = null; g.spd = sp; g.acc = 0; g.set = false; g.fromPose = true; g.y = undefined; g.gf = g.gs2 = 0; g.state = 'drive'; g.wait = g.stuck = 0; g.impact = 0; m.L.cars.push(g); v.data.halting = false; plan(g); return true; }
  // the driver gets out and runs, or just gets out
  function bail(g, from, how = 'flee') { const v = g.v, p = g.driver; if (g.kin) { const sp = g.spd; toBody(g); leaveSeg(g); g.seg = null; void sp; } const c = v.data.body?.controls; if (c) { c.throttle = 0; c.brake = 1; c.handbrake = 1; } g.state = 'abandoned'; g.dead = true; g.t = 0; for (const q of [...(v.data.seats || [])]) if (q?.data?.traffic && q.alive) { ctx.sys.vehicles.exit(q); people.behave(q, how, { from: from || v.pos, target: from }); q.data.trafficOut = ctx.elapsed; T.loosePeds.add(q); } if (p && rnd() < .7) people.say(p, SCARED[rnd() * SCARED.length | 0]); v.data.keys = true; g.driver = null; }
  function scare(g, pos, hard) {
    if (g.state !== 'drive' || !g.kin) return; const v = g.v, dx = pos.x - v.pos.x, dz = pos.z - v.pos.z, d = Math.hypot(dx, dz), front = (dx * Math.sin(v.heading) + dz * Math.cos(v.heading)) / (d || 1); if (g.panic > 9) return;
    const jam = g.spd < 1.5 && (g.gap < 5 || g.leadGap < 5); if (g.driver && g.dist < 90 && (jam || front > .55 && d < 30 && g.nerve < .6 || hard && g.nerve < .2)) { if (g.spd > 3) { g.state = 'hands'; g.t = 0; g.fleeFrom = pos.clone(); g.flee = true; } else bail(g, pos); return; }
    g.panic = 10 + rnd() * 8; g.pull = 0; g.stopAt = null; if (rnd() < .35) T.honk(v, .8); }
  function handsUp(g, who) { if (!g.kin || g.state !== 'drive') return; if (g.spd > 9 && g.nerve > .7) { g.panic = 14; return; } g.state = 'hands'; g.t = 0; g.flee = false; g.fleeFrom = who.pos.clone(); }

  // ---- drivers appear only when somebody is close enough to see them ------------------------------------
  function crew(g) {
    const v = g.v, d = v.data; if (g.role === 'wagon') return; const want = g.dist < T.Q.crew && !g.dead; if (want && !g.driver && T.crewCount < T.Q.crewMax && v.vis) { const s = v.id, r = ctx.makeRng(s), role = d.model === 'bus' || d.model.startsWith('truck') ? 'worker' : d.model === 'tractor' ? 'farmer' : d.model === 'packard' ? 'banker' : people.driver(r), p = people.make({ pos: v.pos.clone(), preset: role, role: 'driver', seed: s }); if (!p) { T.crewCount = 1e9; return; } g.driver = p; p.data.trafficCar = v.id; ctx.sys.vehicles.enter(p, v, 0, { instant: true }); d.engineOn = true;
      const n = d.model === 'bus' ? 3 : r() < .32 && d.seats.length > 1 && !d.model.startsWith('truck') ? 1 : 0; g.riders = []; for (let i = 1; i <= n && i < d.seats.length; i++) { const q = people.make({ pos: v.pos.clone(), preset: people.rider(r), role: 'passenger', seed: s + i }); if (q) { g.riders.push(q); q.data.trafficCar = v.id; ctx.sys.vehicles.enter(q, v, i, { instant: true }); } } T.crewCount += 1 + g.riders.length; }
    else if (g.driver && g.dist > T.Q.crew * 1.35 && g.driver.alive && g.kin) { T.crewCount -= 1 + (g.riders?.length || 0); for (const p of [g.driver, ...(g.riders || [])]) people.remove(p); g.driver = null; g.riders = null; d.engineOn = true; if (d.body) { d.body.controls.brake = 0; d.body.controls.handbrake = 0; } d.halting = false; }
  }

  // ---- per frame ----------------------------------------------------------------------------------------
  function update(dt) {
    for (const g of [...agents]) {
      const v = g.v; if (v.removed) { agents.delete(g); leaveSeg(g); byV.delete(v); continue; } g.dist = T.playerDist(v.pos.x, v.pos.z); g.t += dt; if ((g.crewT = (g.crewT ?? rnd() * .4) - dt) < 0) { g.crewT = .4; crew(g); v.data.lights = !!(T.night > .45 || T.dim) && g.state !== 'abandoned'; }
      if (g.kin) { const b = v.data.body; if (b?.vel && g.set && Math.abs(b.vel.x - g.lvx) + Math.abs(b.vel.z - g.lvz) > .7) { crashOut(g, Math.hypot(b.vel.x - g.lvx, b.vel.z - g.lvz), null); continue; }
        if (g.driver && !g.driver.alive) { const sp = g.spd; toBody(g); leaveSeg(g); g.seg = null; g.state = 'dead'; g.dead = true; const c = b?.controls; if (c) { c.throttle = sp > 3 ? .25 : 0; c.steer = (rnd() - .5) * .8; c.brake = 0; } T.honk(v, 2.5); continue; }
        think(g, dt); g.s += g.spd * dt; advance(g); pose(g, dt); if (g.end) { drop(g); continue; }
        if (g.state === 'hands' && g.spd < .3 && g.t > .7) { if (g.driver) bail(g, g.fleeFrom, g.flee ? 'flee' : 'surrender'); else g.state = 'drive'; }
        if (g.stuck > 26 && (g.dist > 90 || !T.seen(v.pos, 6))) { drop(g); continue; } }
      else wild(g, dt);
    }
  }
  function wild(g, dt) {
    const v = g.v, d = v.data, b = d.body, c = b?.controls; if (!v.alive) { if (g.driver?.alive && d.driver === g.driver) { ctx.sys.vehicles.exit(g.driver); people.behave(g.driver, 'flee', { from: v.pos }); T.loosePeds.add(g.driver); g.driver = null; } release(g); T.loose.add(v); v.data.looseT = ctx.elapsed; return; }
    if (d.driver && T.isHero(d.driver)) { release(g); return; }
    if (g.state === 'crashed') { const sp = Math.abs(b?.forwardSpeed || 0); if (c) { c.brake = 1; c.throttle = 0; } if (!g.driver) { if (g.t > 4) { if (!rejoin(g)) { release(g); T.loose.add(v); d.looseT = ctx.elapsed; d.engineOn = false; } } return; } const hero = g.hitBy && T.isHero(g.hitBy.data?.driver || g.hitBy); if (sp < .5 && g.t > 1.4) { if (hero && g.impact > 11 || v.health < 45) { bail(g, g.hitBy?.pos); return; } if (hero && g.impact > 3 && g.nerve > .3 && !g.raged) { g.raged = true; g.state = 'angry'; g.t = 0; ctx.sys.vehicles.exit(g.driver); people.behave(g.driver, 'idle'); T.loosePeds.delete(g.driver); people.say(g.driver, ANGRY[rnd() * ANGRY.length | 0]); ctx.bus.emit('traffic:driver_angry', { ped: g.driver.id, vehicle: v.id }); return; } if (g.t > 2.2) goHome(g); } return; }
    if (g.state === 'angry') { const p = g.driver; if (!p || p.removed || !p.alive) { g.state = 'abandoned'; g.dead = true; g.t = 0; return; } if (g.t > 9 && !g.walk) { g.walk = true; const s = ctx.sys.vehicles.seatPoint?.(v, 0) || v.pos; Promise.resolve(ctx.sys.npc?.goTo?.(p, s)).catch(() => {}); } if (g.t > 12) { g.walk = false; if (p.pos.distanceTo(v.pos) < 7 && !d.driver) { people.behave(p, 'scripted'); ctx.sys.vehicles.enter(p, v, 0, { instant: g.dist > 40 }); g.state = 'home'; g.t = 0; } else { g.driver = null; T.loosePeds.add(p); g.state = 'abandoned'; g.dead = true; } } return; }
    if (g.state === 'home') { if (g.t > 1.6 && !g.sent) { g.sent = true; goHome(g); } if (g.t > 2.5 && (g.try = (g.try || 0) - dt) < 0) { g.try = .6; if (rejoin(g)) { g.sent = false; return; } } if (g.t > 45) { g.sent = false; if (g.dist > 80 || !T.seen(v.pos, 6)) drop(g); else g.t = 1; } return; }
    if (g.state === 'dead') { if (g.t > 3 && c) { c.throttle = 0; c.brake = .5; } if (g.t > 8) { release(g); T.loose.add(v); d.looseT = ctx.elapsed; } return; }
    if (g.state === 'abandoned' && g.t > 1.5) { release(g); T.loose.add(v); d.looseT = ctx.elapsed; } }
  function goHome(g) { const v = g.v; if (rejoin(g)) return; g.state = 'home'; g.t = Math.max(g.t, 2); g.sent = true; const n = ctx.sys.world.nearestRoad(v.pos.x, v.pos.z); if (!n) return; const f = n.dir.x * Math.sin(v.heading) + n.dir.z * Math.cos(v.heading) >= 0 ? 1 : -1, L = lanes.laneOf(n.edge, f), s = L && L.nearest(v.pos.x, v.pos.z).s; if (!L) return; L.at(Math.min(L.len - .5, s + 22), A); V.set(A.x, 0, A.z); L.at(Math.min(L.len - .3, s + 45), B); V2.set(B.x, 0, B.z); ctx.sys.vehicles.aiDrive?.(v, { path: [V.clone(), V2.clone()], speed: 6, lane: 0 }); }

  return { agents, byV, add, drop, release, purge, scare, handsUp, crashOut, bail, update, rnd, rejoin, near, pose };
}
