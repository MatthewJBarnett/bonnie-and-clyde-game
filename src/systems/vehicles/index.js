import * as THREE from 'three';
import { MODELS, MODEL_IDS } from './specs.js';
import { template } from './template.js';
import { Fleet } from './fleet.js';
import { Fx } from './fx.js';
import { SimpleBody } from './simplebody.js';
import { createDamage } from './damage.js';
import { createOccupants } from './occupants.js';
import { createDrivers } from './driver.js';
import { PLATE_STATES } from './atlas.js';
import { regionAt } from '../../data/locations.js';

const V = new THREE.Vector3(), V2 = new THREE.Vector3(), clamp = (x, a, b) => x < a ? a : x > b ? b : x;
const HORN = { v8: 'horn_v8', four: 'horn_ahooga', tee: 'horn_ahooga', six: 'horn_v8', eight: 'horn_deep', twin: 'horn_beep', tractor: 'horn_beep' }, STATE = { texas: 'TX', louisiana: 'LA', arkansas: 'AR', oklahoma: 'OK', missouri: 'MO', kansas: 'KS', iowa: 'IA' };
const DUST = { dirt: [0x9c8260, .5], gravel: [0xa59a86, .42], sand: [0xc2a878, .55], mud: [0x54422e, .3], grass: [0x8a7d58, .22], crop: [0x8a7a4c, .4], rock: [0x9a9080, .25] };

function create(ctx) {
  const S = { ctx, shut: [], sitHeight: .5, slump: new THREE.Quaternion().setFromEuler(new THREE.Euler(.55, 0, .25)) }, list = new Set(), engines = new Map(), rnd = ctx.makeRng('vehicles'), look = new Map();
  S.fleet = new Fleet(ctx); S.fx = new Fx(ctx); S.nearWheel = (v, p) => { let b = -1, bd = 1e9; const w = v.data.body?.wheels || []; w.forEach((q, i) => { const d = (q.x - p.x) ** 2 + (q.z - p.z) ** 2; if (d < bd) { bd = d; b = i; } }); return b; };
  S.dmg = createDamage(S); S.ai = createDrivers(S); const occ = createOccupants(S); S.exit = occ.exit; S.throwRiders = occ.throwRiders; S.fleet.onDoorShut = (v) => ctx.sys.audio?.play?.('door_close', { pos: v.pos.clone(), volume: .7 });
  const vehOf = v => typeof v === 'string' ? ctx.entities.get(v) : v, S_ = n => ctx.state.flags[n], store0 = () => (ctx.state.flags.vehicles ||= { plates: 0 });
  const newPlate = (st, r = Math.random) => `${st} ${100 + (r() * 899 | 0)}-${100 + (r() * 899 | 0)}`;

  function spawn(model, pos, heading = 0, o = {}) {
    if (!MODELS[model]) { ctx.reportError('vehicles:spawn', new Error('unknown model ' + model)); model = 'ford_model_a'; } const m = MODELS[model], t = template(model), r = o.seed != null ? ctx.makeRng(o.seed) : rnd, obj = new THREE.Group(); obj.name = 'veh:' + model; obj.rotation.order = 'YXZ';
    const p = new THREE.Vector3(pos.x, Number.isFinite(pos.y) ? pos.y : ctx.sys.world.heightAt(pos.x, pos.z), pos.z); if (!Number.isFinite(pos.y) || o.snap !== false && Math.abs(p.y - ctx.sys.world.heightAt(p.x, p.z)) < 1.2) p.y = ctx.sys.physics?.groundAt?.(p.x, p.z, p.y + 1.5) ?? ctx.sys.world.heightAt(p.x, p.z);
    const seats = t.seats.length, locked = !!o.locked, year = ctx.sys.environment ? 1932 + Math.floor(((ctx.state.time?.day || 0) + 59) / 365) : 1932, st = o.state || STATE[regionAt(p.x, p.z).id] || 'TX';
    const v = ctx.entities.add({ id: o.id, kind: 'vehicle', pos: p, heading, radius: Math.min(t.half.z, 2.4), height: t.dims.top, health: o.health ?? 100, maxHealth: 100, faction: o.faction || (m.police ? 'police' : 'civilian'), tags: [...(o.tags || []), m.cls], object3D: obj,
      data: { model, name: m.name, driver: null, seats: Array(seats).fill(null), occupants: [], fuel: o.fuel ?? (.35 + r() * .65), plate: o.plate || newPlate(st, r), plateYear: o.plateYear || clamp(year, 1932, 1936), color: o.color != null ? new THREE.Color(o.color).getHex() : m.colors[Math.floor(r() * m.colors.length)], fenderColor: o.fenderColor, damage: { engine: 1, glass: 0, leak: false }, tyres: t.wheels.filter(w => !w.dual).map(() => 1), stolen: !!o.stolen, locked, keys: o.keys ?? (locked ? false : r() < .7), owner: o.owner === undefined ? (m.police ? 'police' : 'civilian') : o.owner, dirt: o.dirt ?? r() * .35, burn: 0, fire: 0, lampL: true, lampR: true, lights: false, siren: false, horn: false, engineOn: false, active: 3, halfExtents: t.half, body: null, persistent: !!o.persistent } });
    const phys = ctx.sys.physics?.createVehicleBody, B = { entity: v, mass: m.perf.mass, halfExtents: t.half, clearance: t.clearance, hull: t.hull, wheels: t.wheels.filter(w => !w.dual).map(w => ({ x: w.x, z: w.z, radius: w.r, drive: !w.front, steer: !!w.front })), engine: { torque: m.perf.torque * 176, topSpeed: m.perf.top }, grip: m.perf.grip, brake: 7.5 * m.perf.brake };
    if (t.tractor) B.gears = [2.2, 1.2]; v.object3D.position.copy(p); v.object3D.rotation.y = heading; v.data.body = phys ? phys(B) : new SimpleBody(ctx, B); if (!v.data.body) v.data.body = new SimpleBody(ctx, B); v.data.body.halfExtents ||= t.half; v.data.body.engineOn = false;
    v.onDamage = (n, i) => S.dmg.onDamage(v, n, i); v.onRemove = () => dispose(v); ctx.scene.add(obj); S.fleet.add(v); list.add(v); const dr = o.driver && vehEnt(o.driver); if (dr) { v.data.keys = true; occ.enter(dr, v, 0, { instant: true }); } if (o.damage) wear(v, o.damage); return v;
  }
  const vehEnt = e => typeof e === 'string' ? ctx.entities.get(e) : e;
  function dispose(v) { for (const p of [...v.data.seats]) if (p && !p.removed) occ.exit(p, { silent: true }); S.ai.stop(v, true); stopEngine(v); v.data.fireSnd?.stop?.(); v.data.hornS?.stop?.(); S.fleet.remove(v); list.delete(v); v.data.body?.dispose?.(); }
  function wear(v, k) { const n = Math.round(k * 6), t = v.vis.t; for (let i = 0; i < n; i++) S.dmg.hit(v, V.set((i % 2 ? 1 : -1) * t.half.x, .5 + rnd() * .5, (rnd() - .5) * 2 * t.half.z), .04 + rnd() * .06, .35 + rnd() * .3); v.health = Math.min(v.health, 100 - k * 55); v.data.damage.engine = 1 - k * .5; v.data.dirt = Math.max(v.data.dirt, k); }
  const setPlate = (v, plate) => { v = vehOf(v); if (!v?.vis) return; const old = v.data.plate; plate = String(plate || newPlate(PLATE_STATES[Math.random() * PLATE_STATES.length | 0])); if (!/^[A-Z]{2} /.test(plate)) plate = old.slice(0, 2) + ' ' + plate; v.data.plate = plate; S.fleet.look(v); ctx.bus.emit('vehicle:plate', { vehicle: v, plate, old }); return plate; };
  const paint = (v, hex) => { v = vehOf(v); if (!v?.vis) return; v.data.color = new THREE.Color(hex).getHex(); S.fleet.look(v); ctx.bus.emit('vehicle:paint', { vehicle: v, color: v.data.color }); };
  // Swap plates with another parked vehicle (needs a screwdriver and a quiet minute; callers decide the time)
  const swapPlates = (a, b) => { a = vehOf(a); b = vehOf(b); if (!a || !b) return; const p = a.data.plate; setPlate(a, b.data.plate); setPlate(b, p); a.data.swapped = true; };

  function nearestEnterable(pos, r = 4) { let b = null, bd = r; for (const v of ctx.entities.near(pos.x, pos.z, r + 4, 'vehicle')) { if (!v.vis || !v.alive || Math.abs(v.pos.y - pos.y) > 2.5 || v.data.noEnter) continue; const s = Math.sin(v.heading), c = Math.cos(v.heading), dx = pos.x - v.pos.x, dz = pos.z - v.pos.z, h = v.vis.t.half, d = Math.hypot(Math.max(0, Math.abs(dx * c - dz * s) - h.x), Math.max(0, Math.abs(dx * s + dz * c) - h.z)); if (d < bd) { bd = d; b = v; } } return b; }

  // ---- garage --------------------------------------------------------------------------
  const pack = v => ({ model: v.data.model, plate: v.data.plate, plateYear: v.data.plateYear, color: v.data.color, fuel: +v.data.fuel.toFixed(3), health: Math.round(v.health), engine: +v.data.damage.engine.toFixed(2), dirt: +v.data.dirt.toFixed(2), tyres: [...v.data.tyres], stolen: v.data.stolen });
  function store(v) { v = vehOf(v); if (!v?.vis || !v.alive) return null; const G = ctx.state.garage ||= [], e = { id: 'car' + ((store0().next = (store0().next || 0) + 1)), ...pack(v) }; G.push(e); for (const p of [...v.data.seats]) if (p) occ.exit(p, { silent: true }); ctx.entities.remove(v); ctx.bus.emit('garage:store', { entry: e }); return e; }
  const garage = () => ctx.state.garage ||= [];
  function retrieve(i, pos, heading = 0) { const G = garage(), k = typeof i === 'number' ? i : G.findIndex(e => e.id === i || e === i), e = G[k]; if (!e) return null; G.splice(k, 1); const v = spawn(e.model, pos, heading, { ...e, id: undefined, keys: true, owner: 'player', persistent: true }); v.data.tyres = [...(e.tyres || v.data.tyres)]; v.data.damage.engine = e.engine ?? 1; S.dmg.applyTyres(v); if (e.health < 85) { const h = v.health; wear(v, (100 - e.health) / 100); v.health = h; } return v; }
  // The car the player last drove is kept with the save, parked where it was left.
  function remember() { const P = ctx.sys.player, v = P?.inVehicle; if (v?.vis && v.alive) S.last = v; const f = store0(), l = S.last; if (l?.vis && l.alive) f.last = { ...pack(l), x: +l.pos.x.toFixed(1), y: +l.pos.y.toFixed(1), z: +l.pos.z.toFixed(1), heading: +l.heading.toFixed(2), keys: l.data.keys !== false, owner: l.data.owner }; else if (l) { f.last = null; S.last = null; } }
  function restoreLast() { const l = ctx.state.flags.vehicles?.last; if (S.last && !S.last.removed) ctx.entities.remove(S.last); S.last = null; if (l) { S.last = spawn(l.model, l, l.heading, { ...l, persistent: true }); S.last.data.tyres = [...l.tyres]; S.last.data.damage.engine = l.engine; S.dmg.applyTyres(S.last); } }

  // ---- sound ---------------------------------------------------------------------------------
  const stopEngine = S.stopEngine = v => { const e = engines.get(v); if (e) { e.stop?.(); engines.delete(v); } };
  let sndT = 0; const scored = []; function sounds(dt) { const A = ctx.sys.audio; if (!A?.engine) return; if ((sndT -= dt) < 0) { sndT = .35; scored.length = 0; const c = ctx.camera.position; for (const v of list) if (v.data.engineOn && v.alive) { const d = v.pos.distanceToSquared(c); if (d < 8100) { v.data._d2 = d; scored.push(v); } } scored.sort((a, b) => a.data._d2 - b.data._d2); if (scored.length > 7) scored.length = 7; for (const v of [...engines.keys()]) if (!scored.includes(v)) stopEngine(v); for (const v of scored) if (!engines.has(v)) { const e = A.engine(v); if (e) engines.set(v, e); } } for (const [v, e] of engines) { const b = v.data.body; e.update?.(v.data.ai && S.ai.of(v)?.far ? .4 : b.rpm01 ?? .3, b.load01 ?? .3); } }

  // ---- surface effects -------------------------------------------------------------------------
  S.exhaust = (v, k = 1) => { const t = v.vis.t, e = t.exhaust; S.dmg.world(v, e[0], e[1], e[2], V); const up = t.exhaustUp ? 1.6 : 0, h = v.heading, bad = v.data.damage.engine < .5 || t.id === 'ford_model_t' || t.tractor; S.fx.emit(V.x, V.y, V.z, v.vel.x * .7 - Math.sin(h) * .8 * (up ? 0 : 1), .15 + up, v.vel.z * .7 - Math.cos(h) * .8 * (up ? 0 : 1), .8 + Math.random() * .6, bad ? 0x5a5752 : 0xb8b4ae, (bad ? .34 : .16) * k, .05, .42 * k, 0, .35); };
  function trails(v, dt, b, dist) {
    const d = v.data, sp = Math.abs(b.forwardSpeed || 0), wet = ctx.sys.environment?.weather === 'rain' || ctx.sys.environment?.weather === 'storm'; let slip = 0, sf = 'dirt'; const T = v.vis.t, W = b.wheels; if (!d.skidP) d.skidP = W.map(() => new THREE.Vector3()), d.skidOn = W.map(() => false);
    for (let i = 0; i < W.length; i++) { const w = W[i]; if (!w.contact && w.contact !== undefined) { d.skidOn[i] = false; continue; } const s = w.slip || 0; sf = w.surface || 'dirt'; slip = Math.max(slip, s); const hard = sf === 'asphalt' || sf === 'concrete' || sf === 'brick' || sf === 'wood', soft = sf === 'dirt' || sf === 'mud' || sf === 'sand' || sf === 'grass' || sf === 'crop' || sf === 'gravel', p = w.pos;
      if (dist < 60 && sp > 1.2 && (hard ? s > .45 : soft && sf !== 'gravel' && (s > .3 || sf === 'mud'))) { const q = d.skidP[i]; if (!d.skidOn[i]) { q.copy(p); d.skidOn[i] = true; } else if (q.distanceToSquared(p) > .12) { if (q.distanceToSquared(p) < 9) S.fx.mark(q, p, T.tw * .5, hard ? [.02, .02, .022] : sf === 'mud' ? [.10, .07, .045] : [.15, .11, .07], hard ? clamp((s - .3) * .9, .15, .7) : .28); q.copy(p); } } else d.skidOn[i] = false;
      if (dist > 130) continue; const D = DUST[sf]; if (D && !wet) { const rate = (sp > 5 ? sp * .55 : 0) * D[1] * (w.front ? .35 : 1) + (s > .3 ? 16 * s : 0); if (Math.random() < rate * dt * (dist > 60 ? .6 : 1)) S.fx.emit(p.x + (Math.random() - .5) * .3, p.y + .12, p.z + (Math.random() - .5) * .3, v.vel.x * .32 + (Math.random() - .5) * 1.1, .4 + Math.random() * .7, v.vel.z * .32 + (Math.random() - .5) * 1.1, 1.3 + Math.random() * 1.9, D[0], .30 * clamp(sp / 16 + s * .5, .25, 1), .22, 1.3 + sp * .075, 0, .32); }
      else if (hard && s > .55 && sp > 2.5 && !wet && Math.random() < dt * 22) S.fx.emit(p.x, p.y + .1, p.z, v.vel.x * .2, .3, v.vel.z * .2, 1.1, 0xcfccc6, .26 * s, .16, 1.0, 0, .4); if (((wet && hard) || sf === 'water') && sp > 5 && Math.random() < sp * dt * 1.6) S.fx.emit(p.x, p.y + .08, p.z, v.vel.x * .45 + (Math.random() - .5), .9 + sp * .05, v.vel.z * .45 + (Math.random() - .5), .5, 0xb4bfc6, .3, .06, .6, 0, -4); }
    // road dirt builds up on loose ground, rain rinses it
    const rate = sf === 'mud' ? 2.2 : sf === 'dirt' || sf === 'sand' || sf === 'crop' ? .55 : sf === 'grass' ? .35 : sf === 'gravel' ? .3 : .03; d.dirt = clamp(d.dirt + sp * dt * rate * .00085 - (wet ? dt * .006 : 0), 0, 1);
  }

  // ---- main loop --------------------------------------------------------------------------------
  let night = 0, saveT = 0; 
  function update(dt) {
    const E = ctx.sys.environment, cam = ctx.camera.position, I = ctx.input, P = ctx.sys.player, mine = P?.inVehicle || null, h = E?.hour ?? ctx.state.time.hour; const tn = E?.isNight ?? (h < 6.2 || h > 19.2) ? 1 : (h < 7 ? 7 - h : h > 18.2 ? h - 18.2 : 0); night += (clamp(tn, 0, 1) - night) * Math.min(1, dt * 1.5 + (dt === 0 ? 1 : 0));
    if (mine?.vis && mine.data.driver === P.entity) { const d = mine.data; if (I.wasPressed('headlights')) { d.lights = !d.lights; d.lightsBy = true; ctx.sys.audio?.play?.('ui_click', { pos: mine.pos.clone(), volume: .4 }); } d.horn = I.isDown('horn'); if (!d.lightsBy) d.lights = night > .5; const b = d.body; if (b && !d.engineOn && !occ.busy(P.entity) && Math.abs(b.controls.throttle) > .3 && d.fuel > 0) occ.ignition(mine, P.entity); if (d.fuel <= 0 && !d.dry) { d.dry = true; ctx.sys.hud?.toast?.('Out of gasoline'); ctx.sys.audio?.play?.('no_start', { pos: mine.pos.clone() }); } }
    occ.update(dt);
    for (const v of list) {
      const d = v.data, b = d.body, dist = v.pos.distanceTo(cam); d.active = Math.max(0, d.active - dt); const drv = d.driver, ai = S.ai.of(v); let isFar = false; if (ai && dt > 0) isFar = S.ai.step(v, dt, dist) && ai.far; const E1 = S.ai.of(v);
      if (!isFar && dt > 0) {
        if (d.halting) { if (E1 || drv && v === mine) { d.halting = false; } else if (Math.abs(b.forwardSpeed) < .3) { d.halting = false; b.controls.brake = 0; b.controls.handbrake = 1; } }
        b.engineOn = d.engineOn && d.fuel > 0 && v.alive; { const C = drv && ctx.sys.cast?.mod, g = d.grip0 ??= b.grip ?? 1; b.powerScale = (.42 + .58 * d.damage.engine) * (C ? ctx.sys.cast.mod(drv.id, 'vehicleSpeed') || 1 : 1); if (C || d.gripMod) { d.gripMod = true; b.grip = g * (C ? ctx.sys.cast.mod(drv.id, 'vehicleGrip') || 1 : 1); } } if (dist < 320 || d.active > 0 || drv || Math.abs(b.forwardSpeed || 0) > .3) b.step(dt); const sp = Math.abs(b.forwardSpeed || 0); d.odo = (d.odo || 0) + sp * dt;
        if (d.engineOn) { d.fuel = Math.max(0, d.fuel - (sp * 2.6e-5 * (.6 + Math.abs(b.controls.throttle)) * Math.sqrt(v.vis.t.m.perf.mass / 1100) + 6e-6) * dt); if (d.fuel <= 0) d.engineOn = false; else d.dry = false; if (dist < 45) { const r = (sp < 3 ? 6 : 3) + 10 * Math.abs(b.controls.throttle); if (Math.random() < r * dt) S.exhaust(v, .7 + Math.abs(b.controls.throttle)); } if (d.damage.engine < .35 && Math.random() < dt * .35 && Math.abs(b.controls.throttle) > .4) { ctx.sys.audio?.play?.('backfire', { pos: v.pos.clone(), volume: .7 }); S.exhaust(v, 2); } }
        if (sp > .5) trails(v, dt, b, dist); if (b.submerged > .5 && d.engineOn && (d.soak = (d.soak || 0) + dt) > 1.2) { d.engineOn = false; d.damage.engine = Math.min(d.damage.engine, .3); d.soak = 0; }
        d.braking = b.controls.brake > .15 || b.controls.throttle < -.1 && b.forwardSpeed > 1;
      }
      if (drv && v !== mine) { if (!d.lightsBy) d.lights = night > .45 || E?.weather === 'duststorm' || E?.weather === 'fog'; } else if (!drv && d.lights && !d.keepLights && v !== mine) { d.lightsBy = false; d.offT = (d.offT || 0) + dt; if (d.offT > 6) { d.lights = false; d.offT = 0; } }
      S.dmg.update(v, dt, dist < 160); if (!v.vis) continue;
      if (d.hornT > 0) d.hornT -= dt; const hk = d.horn || d.hornT > 0; if (hk && !d.hornS && dist < 180) { d.hornS = ctx.sys.audio?.play?.(ctx.sys.audio.hornFor?.(v) || (v.vis.t.m.cls === 'truck' || v.vis.t.m.cls === 'bus' ? 'horn_truck' : HORN[v.vis.t.m.engine] || 'horn_v8'), { pos: v.pos.clone(), volume: .8 }) || {}; if (d.horn) ctx.bus.emit('noise', { pos: v.pos.clone(), radius: 40, horn: true, source: drv }); } else if (!hk && d.hornS) { d.hornS.stop?.(); d.hornS = null; } if (d.siren && !drv && v !== mine) d.siren = false;
      if (d.occupants.length) occ.sync(v);
    }
    // clear away old wrecks nobody can see
    if ((saveT += dt) > 2) { saveT = 0; remember(); for (const v of [...list]) if (!v.alive && !v.data.persistent && !v.tags.has('mission') && v.data.wreckT > 90 && v.pos.distanceTo(cam) > 120) ctx.entities.remove(v); }
    sounds(dt); S.fx.update(dt, night); S.fleet.update(dt, night);
  }
  ctx.bus.on('vehicle:impact', S.dmg.impact); ctx.bus.on('state:loaded', restoreLast); ctx.bus.on('vehicle:land', ({ vehicle, speed }) => { if (vehicle?.vis && speed > 7) { ctx.entities.damage(vehicle, (speed - 7) * 2.2, { self: true, weapon: 'crash' }); ctx.sys.audio?.play?.('crash_light', { pos: vehicle.pos.clone(), volume: .7 }); } });
  ctx.bus.on('vehicle:exit', ({ ped, vehicle }) => { if (occ.isHero(ped) && vehicle?.vis) S.last = vehicle; });

  const ids = [...MODEL_IDS]; for (const id of MODEL_IDS) { const m = MODELS[id]; Object.defineProperty(ids, id, { value: { id, name: m.name, year: m.year, value: m.value, seats: null, topSpeed: m.perf.top, class: m.cls, police: !!m.police, colors: m.colors }, enumerable: false }); }
  const api = {
    models: ids, spawn, enter: (p, v, s, o) => occ.enter(p, vehOf(v), s, o), exit: (p, o) => occ.exit(p, o), nearestEnterable, repair: (v, o) => S.dmg.repair(vehOf(v), o), setPlate, paint, explode: (v, src) => S.dmg.explode(vehOf(v), src),
    aiDrive: (v, o) => S.ai.drive(vehOf(v), o), aiStop: (v, quiet) => S.ai.stop(vehOf(v), quiet), store, garage, popTyre: (v, i) => S.dmg.popTyre(vehOf(v), i ?? (Math.random() * 4 | 0)),
    fixTyre: (v, i) => { v = vehOf(v); if (!v?.vis || i >= v.data.tyres.length) return false; v.data.tyres[i] = 1; S.dmg.applyTyres(v); return true; }, retrieve, swapPlates, newPlate: st => newPlate(st || 'TX'), refuel: (v, n = 1) => { v = vehOf(v); if (!v) return 0; const a = Math.min(n, 1 - v.data.fuel); v.data.fuel += a; v.data.damage.leak = false; v.data.dry = false; return a; }, wash: v => { vehOf(v).data.dirt = 0; }, honk: (v, s) => S.ai.honk(vehOf(v), s), setLights: (v, on) => { const d = vehOf(v).data; d.lights = !!on; d.lightsBy = d.keepLights = true; }, setSiren: (v, on) => { vehOf(v).data.siren = !!on; }, setEngine: (v, on) => { vehOf(v).data.engineOn = !!on; },
    openDoor: (v, i, on = true) => { v = vehOf(v); if (v?.vis && v.vis.t.doors[i]) v.vis.doorT[v.vis.t.doors[i].part - 1] = on ? 1 : 0; }, seatPoint: (v, s, out) => occ.doorPoint(vehOf(v), s, out), freeSeat: (v, from) => occ.freeSeat(vehOf(v), from), wear, breakGlass: (v, i = 0) => S.dmg.breakPane(vehOf(v), i, .5, .5, true), describe: v => { v = vehOf(v); const n = '#' + v.data.color.toString(16).padStart(6, '0'); return { name: v.data.name, plate: v.data.plate, color: n }; }, isDriving: v => !!S.ai.of(vehOf(v)), list, fleet: S.fleet, fx: S.fx, _S: S,
  };
  return { api, update };
}
let sys;
export default { id: 'vehicles', order: 20, loading: 'Filling the tanks', init(ctx) { sys = create(ctx); return sys.api; }, update(dt) { sys.update(dt); } };
