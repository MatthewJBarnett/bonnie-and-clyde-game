// Who holds what: ammunition, reloads, drawing and stowing, and keeping the barrel pointed where the shot will go.
import * as THREE from 'three';
import { weapons, idOf, MODS } from './table.js';
const clamp = (v, a, b) => v < a ? a : v > b ? b : v, V = () => new THREE.Vector3(), a = V(), b = V(), d = V(), up = V(), rt = V(), q = new THREE.Quaternion(), pq = new THREE.Quaternion(), m = new THREE.Matrix4();
const LONG = new Set(['shotgun', 'rifle', 'bar', 'thompson', 'bat']), CLIP = 1.4; // the reload clip of the rigs lasts about this long
export function createHold(C) {
  const { ctx } = C, all = C.holders = new Map(), stats = {};
  // Table entry with fitted upgrades (upgrades belong to the player's own guns)
  C.stat = (id, ped) => { const w = weapons[id]; const mods = ctx.state.flags.combat?.mods; if (!mods || !w || (ped && !C.isParty(ped))) return w; let key = ''; for (const k in mods) if (mods[k] && MODS[k]?.weapon === id) key += k + ','; if (!key) return w; const c = stats[id]; if (c?.key === key) return c.w; const n = { ...w }; for (const k of key.split(',')) if (k) Object.assign(n, MODS[k].set); stats[id] = { key, w: n }; return n; };
  C.isPlayer = e => !!e && (e === ctx.sys.player?.entity || e.tags?.has('player') || e.tags?.has('partner')); C.isParty = e => !!e && (C.isPlayer(e) || e.faction === 'player' || e.faction === 'gang');
  C.isActive = e => !!e && e === ctx.sys.player?.entity; C.isRemote = e => !!e?.data?.net && !C.isActive(e);
  C.rigOf = e => e?.rig || e?.data?.rig || null; C.vehicleOf = e => e?.data?.vehicle || (C.isActive(e) ? ctx.sys.player?.inVehicle : null) || null;
  C.weaponOf = e => idOf(C.isActive(e) ? ctx.state.equipped : e?.data?.weapon) || 'fists';
  const inv = () => ctx.state.inventory.weapons; C.slot = id => { const s = inv()[id]; if (s == null) return null; if (typeof s === 'number') return inv()[id] = { ammo: s, mag: 0 }; s.ammo = Math.max(0, Math.floor(s.ammo || 0)); s.mag = Math.max(0, Math.floor(s.mag || 0)); return s; };

  C.holder = e => { let h = all.get(e); if (!h) { h = { ped: e, id: null, obj: null, where: null, next: 0, reload: null, bloom: 0, cycle: 1, spin: 0, spinTo: 0, drawn: 0, aimK: 0, dir: V().set(Math.sin(e.heading), 0, Math.cos(e.heading)), hasDir: 0, combo: 0, comboT: -9, block: 0, trigger: false, kick: 0 }; all.set(e, h); } return h; };
  C.mag = (e, id = C.weaponOf(e)) => { const w = C.stat(id, e); if (!w || w.kind !== 'gun') return 0; if (C.isActive(e)) return C.slot(id)?.mag ?? 0; const D = e.data; if (D._magFor !== id || D.mag == null) { D._magFor = id; D.mag = w.mag; } return D.mag; };
  C.setMag = (e, id, n) => { if (C.isActive(e)) { const s = C.slot(id); if (s) s.mag = n; } else { e.data._magFor = id; e.data.mag = n; } };
  C.reserve = (e, id = C.weaponOf(e)) => C.isActive(e) ? C.slot(id)?.ammo ?? 0 : e.data.ammo ?? Infinity;
  C.useReserve = (e, id, n) => { if (C.isActive(e)) { const s = C.slot(id); if (s && !C.infinite) s.ammo = Math.max(0, s.ammo - n); } else if (Number.isFinite(e.data.ammo)) e.data.ammo = Math.max(0, e.data.ammo - n); };

  const REST = new THREE.Quaternion().setFromAxisAngle(a.set(1, 0, 0), Math.PI / 2), BACK = new THREE.Quaternion().setFromEuler(new THREE.Euler(-Math.PI / 2, 0, .55));
  function detach(h) { if (h.obj) { h.obj.removeFromParent(); h.obj = null; } h.where = null; }
  function attach(h, where) {
    const e = h.ped, rig = C.rigOf(e); if (!rig?.attach) return; if (h.obj && h.obj.userData.weapon !== h.id) detach(h); if (h.where === where) return; detach(h); if (!where) return; const o = C.models.make(h.id); if (!o) return; const w = weapons[h.id];
    try { rig.attach(where === 'hand' ? 'hand_r' : 'back', o); } catch (err) { ctx.reportError('combat:attach', err); return; } h.obj = o; h.where = where; o.position.set(0, 0, 0); o.quaternion.identity(); if (rig.fallback) { if (where === 'hand') { o.quaternion.copy(REST); o.position.set(0, -.04, .01); } else { o.quaternion.copy(BACK); o.position.set(.06, .16, -.16); } } else if (where === 'back') { o.quaternion.copy(BACK); }
    h.restQ = (h.restQ || new THREE.Quaternion()).copy(o.quaternion); if (w.kind === 'thrown') h.restQ.identity();
  }
  C.setAim = (e, dir, t = .5) => { const h = C.holder(e); h.dir.copy(dir).normalize(); h.hasDir = ctx.elapsed + t; return h; };
  C.draw = (e, t = 6) => { const h = C.holder(e); h.drawn = Math.max(h.drawn, ctx.elapsed + t); return h; };
  C.holster = e => { const h = C.holder(e); h.drawn = 0; };
  C.isDrawn = e => { const h = all.get(e); return !!h && h.where === 'hand' && h.id !== 'fists'; };
  // World position of the muzzle; falls back to a point in front of the chest for people without a visible gun.
  C.muzzle = (e, dir, out) => { const h = all.get(e); if (h?.obj && h.where === 'hand' && h.obj.parent) { h.obj.updateWorldMatrix(true, false); out.copy(h.obj.userData.muzzle.position).applyMatrix4(h.obj.matrixWorld); if (out.distanceToSquared(e.pos) < 12) return out; } return C.shoulder(e, out).addScaledVector(dir, .55); };
  C.shoulder = (e, out) => { const v = C.vehicleOf(e); if (v) return out.set(e.pos.x, Math.max(e.pos.y + 1.05, v.pos.y + 1.2), e.pos.z); const cr = C.rigCrouch(e); return out.set(e.pos.x, e.pos.y + (cr ? 1.0 : 1.42) * ((e.data?.height || 1.8) / 1.8), e.pos.z); };
  C.rigCrouch = e => C.isActive(e) ? !!ctx.sys.player.motion?.crouch : !!(e.data?.crouch || e.data?.net?.crouch || e.height < 1.5);

  // ---- reload
  C.reload = (e, o = {}) => {
    if (!e || e.alive === false) return false; const id = C.weaponOf(e), w = C.stat(id, e), h = C.holder(e); if (w?.kind !== 'gun' || h.reload) return false; const have = C.mag(e, id), need = Math.min(w.mag - have, C.reserve(e, id)); if (need <= 0) return false;
    const one = w.reloadStyle === 'rounds' || w.reloadStyle === 'shells', sk = o.speed || C.reloadSpeed(e), dur = (one ? .55 + need * w.each : w.reloadStyle === 'clip' ? w.reload * (.45 + .55 * need / w.mag) : w.reload) / sk; h.reload = { t: 0, dur, id, one, need, put: 0, sk, empty: have === 0 }; h.next = Math.max(h.next, ctx.elapsed + .1); C.draw(e, dur + 4); C.rigOf(e)?.play?.('reload', { upper: true, speed: CLIP / dur, loop: false, duration: dur });
    C.snd({ rounds: 'reload_revolver', shells: 'reload_shell', clip: 'bolt' }[w.reloadStyle] || 'reload_mag', e.pos, { volume: .8 }); if (id === 'revolver' && have < w.mag) { C.muzzle(e, h.dir, a); for (let i = 0; i < Math.min(6, need); i++) C.fx.S.eject('pistol', b.copy(a).addScaledVector(h.dir, -.2), d.set((Math.random() - .5) * .5, -.4, (Math.random() - .5) * .5)); } if (id === 'sawed_off') for (let i = 0; i < 2 - have; i++) C.fx.S.eject('shot', C.shoulder(e, b), d.set((Math.random() - .5), 1.4, (Math.random() - .5)));
    ctx.bus.emit('weapon:reload', { id: e.id, ped: e, weapon: id, dur }); C.net?.reload(e, id, dur); return true;
  };
  C.reloadSpeed = e => { if (!C.isActive(e)) return e.data?.skill >= .8 ? 1.15 : .85; const s = ctx.sys.cast?.skills?.(e.id)?.shooting ?? ctx.state.player.stats?.[e.id]?.shooting ?? 2; return 1 + clamp(s, 0, 10) * .035; };
  C.cancelReload = h => { if (!h.reload) return; h.reload = null; C.rigOf(h.ped)?.stop?.('reload'); };
  function stepReload(h, dt) {
    const r = h.reload, e = h.ped; if (e.alive === false || C.weaponOf(e) !== r.id) { C.cancelReload(h); return; } r.t += dt; const w = C.stat(r.id, e);
    if (r.one) { const each = w.each / r.sk, n = Math.min(r.need, Math.floor((r.t - .3 / r.sk) / each)); while (r.put < n) { r.put++; C.useReserve(e, r.id, 1); C.setMag(e, r.id, C.mag(e, r.id) + 1); if (r.put > 1 || w.reloadStyle === 'shells') C.snd(w.reloadStyle === 'shells' ? 'reload_shell' : 'gun_cock', e.pos, { volume: .45, pitch: .95 + Math.random() * .1 }); } }
    if (r.t >= r.dur) { if (!r.one) { const n = Math.min(w.mag - C.mag(e, r.id), C.reserve(e, r.id)); C.useReserve(e, r.id, n); C.setMag(e, r.id, C.mag(e, r.id) + n); } h.reload = null; if (w.cycle && r.empty) { h.cycle = 0; C.snd(w.cycle, e.pos); } ctx.bus.emit('weapon:reloaded', { id: e.id, ped: e, weapon: r.id }); }
  }
  C.models.onUpgrade = id => { for (const h of all.values()) if (h.id === id && h.obj) detach(h); };

  C.updateHold = dt => {
    const now = ctx.elapsed, cam = ctx.camera.position;
    for (const e of ctx.entities.near(cam.x, cam.z, 120, 'ped')) if (!all.has(e) && e.alive && (C.isActive(e) || e.data?.weapon && e.data.weapon !== 'fists')) C.holder(e);
    for (const [e, h] of all) {
      if (e.removed) { detach(h); all.delete(e); continue; } const id = C.weaponOf(e), w = C.stat(id, e); if (!w) continue; if (h.id !== id) { if (h.reload) C.cancelReload(h); h.id = id; h.bloom = 0; h.cycle = 1; if (C.isActive(e) && now > .5) h.drawn = now + 5; detach(h); }
      h.bloom = Math.max(0, h.bloom - dt * (w.kind === 'gun' ? (w.auto ? 5.5 : 3.6) * Math.max(.4, w.bloom) : 5)); h.cycle = Math.min(1, h.cycle + dt / Math.max(w.rate || .3, .1)); if (h.reload) stepReload(h, dt); if (h.kick > 0) h.kick = Math.max(0, h.kick - dt * 7);
      if (e.alive === false) { if (h.obj && !h.deadT) h.deadT = now; else if (h.deadT && now - h.deadT > .3) detach(h); continue; } h.deadT = 0;
      const dist2 = e.pos.distanceToSquared(cam); if (dist2 > 14400) { detach(h); if (dist2 > 40000 && !C.isPlayer(e)) all.delete(e); continue; }
      const active = C.isActive(e), P = ctx.sys.player, D = e.data || {}, down = D.down || D.ko; const aiming = active ? !!P.aim?.active && now > h.block : now < h.hasDir || !!D.net?.aim, hostile = !active && (D.behavior === 'hostile' || D.drawn); if (aiming) h.drawn = Math.max(h.drawn, now + (active ? 7 : 3));
      const v = C.vehicleOf(e), show = !down && id !== 'fists' && (now < h.drawn || hostile || h.reload); const long = LONG.has(id); attach(h, show ? 'hand' : long && !v ? 'back' : null); if (!h.obj) continue;
      if (h.where !== 'hand') continue; h.aimK += ((aiming && !h.reload && w.kind === 'gun' ? 1 : 0) - h.aimK) * Math.min(1, dt * 14);
      if (h.aimK > .02) { // turn the gun, wherever the hand is, onto the line of fire
        if (active && P.aim) { h.obj.getWorldPosition(a); d.copy(P.aim.point).sub(a); if (d.lengthSq() < 1.2) d.copy(P.aim.dir); d.normalize(); if (d.dot(P.aim.dir) < .5) d.copy(P.aim.dir); h.dir.copy(d); } else if (now >= h.hasDir) { const p = D.net?.aimPitch || 0; h.dir.set(Math.sin(e.heading) * Math.cos(p), Math.sin(p), Math.cos(e.heading) * Math.cos(p)); }
        d.copy(h.dir); if (h.kick > 0) { d.y += h.kick * .16 * (w.hands === 1 ? 1.6 : 1); d.normalize(); } up.set(0, 1, 0); rt.crossVectors(up, d).normalize(); up.crossVectors(d, rt); m.makeBasis(rt, up, d); q.setFromRotationMatrix(m); h.obj.parent.getWorldQuaternion(pq).invert(); q.premultiply(pq); h.obj.quaternion.copy(h.restQ).slerp(q, h.aimK);
      } else h.obj.quaternion.copy(h.restQ);
      if (dist2 < 900) { const r = h.reload, k = r ? r.t / r.dur : 0; AN.cycle = h.cycle; AN.reload = r && !r.one ? k : 0; AN.style = w.reloadStyle; AN.empty = C.mag(e, id) === 0; AN.open = r && (w.reloadStyle === 'rounds' || w.reloadStyle === 'clip') ? Math.min(1, k * 6, (1 - k) * 6) : 0; AN.spin = h.spin += (h.spinTo - h.spin) * Math.min(1, dt * 18); AN.cocked = h.cycle < .5; C.models.animate(h.obj, AN); }
    }
  };
  const AN = {};
  ctx.bus.on('entity:remove', e => { const h = all.get(e); if (h) { detach(h); all.delete(e); } });
}
