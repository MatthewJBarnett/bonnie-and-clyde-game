// Fists, knife, bat and gun butts. Three-blow combinations, a guard that can be timed into a parry, takedowns from behind, knockouts.
import * as THREE from 'three';
import { weapons } from './table.js';
const R = Math.random, V = () => new THREE.Vector3(), clamp = (v, a, b) => v < a ? a : v > b ? b : v, f = V(), d = V(), wrap = x => Math.atan2(Math.sin(x), Math.cos(x));
export function createMelee(C) {
  const { ctx } = C;
  const facing = (e, t) => Math.abs(wrap(Math.atan2(t.pos.x - e.pos.x, t.pos.z - e.pos.z) - e.heading));
  // the best person, animal, car or prop in front of the attacker
  function pick(ped, w, only) { let best = null, bs = 1e9; if (only) { const D = ped.pos.distanceTo(only.pos); return D < w.reach + (only.radius || .4) + .35 ? only : null; } for (const e of ctx.entities.near(ped.pos.x, ped.pos.z, w.reach + 3.2, e => e !== ped && e.alive && e.kind !== 'pickup' && !C.vehicleOf(e) && !(C.isParty(e) && C.isParty(ped)))) { const he = e.data?.body?.halfExtents, r = he ? Math.min(he.x, he.z) + .35 : Math.min(e.radius || .4, 1.4); const D = Math.hypot(e.pos.x - ped.pos.x, e.pos.z - ped.pos.z) - r; if (D > w.reach || Math.abs(e.pos.y - ped.pos.y) > 1.3) continue; const an = facing(ped, e); if (!he && an > w.arc + .25) continue; if (he && an > 1.4) continue; const s = D + an * .9 + (e.kind === 'ped' ? 0 : 1.5) + (e.data?.ko ? 1 : 0); if (s < bs) { bs = s; best = e; } } return best; }
  C.meleeTarget = ped => pick(ped, weapons.bat);

  C.melee = (ped, o = {}) => {
    if (!ped || ped.alive === false || ped.data?.ko || C.vehicleOf(ped)) return false; const now = ctx.elapsed, h = C.holder(ped); if (now < h.next || h.reload && !C.isActive(ped)) return false; if (h.reload) C.cancelReload(h); const id = C.weaponOf(ped), own = weapons[id], butt = own.kind === 'gun', w = butt ? { ...weapons.fists, damage: own.hands === 2 ? 27 : 20, reach: own.hands === 2 ? 1.45 : 1.25, push: 2.4, stagger: .8, rate: .72, wind: .2 } : own.kind === 'thrown' ? weapons.fists : own;
    const st = ctx.state.player.stats?.[ped.id]; h.combo = now - h.comboT < 1.05 ? (h.combo + 1) % 3 : 0; h.comboT = now; const last = h.combo === 2, tired = C.isActive(ped) && (ctx.sys.player.stamina ?? 1) < .12; h.next = now + w.rate * (last ? 1.35 : 1) * (tired ? 1.4 : 1); h.block = 0; ped.data.blocking = false; C.draw(ped, 5); C.rigOf(ped)?.play?.('melee', { upper: !!(ped.vel && Math.hypot(ped.vel.x, ped.vel.z) > 1.5), speed: last ? .85 : 1.15, variant: h.combo }); C.snd('whoosh', ped.pos, { volume: own.hands === 2 ? .9 : .6, pitch: last ? .85 : 1.05 }); C.net?.swing(ped);
    const soft = o.target || pick(ped, { ...w, reach: w.reach + 1.1, arc: 1.2 }, null); if (soft?.kind === 'ped' && C.isActive(ped)) { const want = Math.atan2(soft.pos.x - ped.pos.x, soft.pos.z - ped.pos.z); C.lunge = { ped, h: want, t: w.wind, go: Math.max(0, ped.pos.distanceTo(soft.pos) - 1.0) }; }
    C.after(w.wind * (last ? 1.25 : 1), () => { if (ped.alive === false || ped.data?.ko) return; const e = pick(ped, w, o.target); if (!e) return; strike(ped, e, w, { butt, last, id: butt ? 'butt' : w.id, power: (1 + (st?.stamina || 2) * .03) * (last ? 1.5 : 1) * (tired ? .6 : 1) }); }); return true;
  };
  function strike(ped, e, w, k) {
    f.set(e.pos.x - ped.pos.x, 0, e.pos.z - ped.pos.z).normalize(); const pt = V().set(e.pos.x - f.x * Math.min(.3, e.radius || .3), ped.pos.y + 1.35, e.pos.z - f.z * Math.min(.3, e.radius || .3)); if (e.kind === 'vehicle' || e.kind === 'prop') { const h = ctx.sys.physics.raycast(d.set(ped.pos.x, ped.pos.y + 1.2, ped.pos.z), f, w.reach + 1.5, { ignore: ped }); if (h && h.entity === e) pt.copy(h.point); }
    const person = e.kind === 'ped'; let n = w.damage * k.power * (.9 + R() * .2), part = k.last ? 'head' : R() < .3 ? 'head' : 'torso'; const behind = person && facing(e, ped) > 2.1, unaware = behind && e.data.behavior !== 'hostile' && !C.isPlayer(e);
    if (person) {
      const g = C.holders.get(e), guard = g && ctx.elapsed < g.block && facing(e, ped) < 1.1; if (guard) { const parry = ctx.elapsed - g.blockAt < .22; C.snd(w.hands === 2 ? 'impact_wood' : 'punch', pt, { volume: .7, pitch: 1.3 }); if (parry) { const a = C.holder(ped); a.next = Math.max(a.next, ctx.elapsed + 1.1); ped.data.stagger = ctx.elapsed + 1; C.rigOf(ped)?.play?.('hit', {}); ctx.bus.emit('melee:parry', { id: e.id, ped: e, against: ped }); if (C.isActive(e)) C.reticle?.hit(false, false); return; } n *= w.id === 'knife' ? .4 : .22; }
      if (unaware && C.isActive(ped) && (ctx.sys.player.crouching || k.id === 'bat' || k.id === 'butt')) { n = 999; ctx.bus.emit('melee:takedown', { id: e.id, ped: e, by: ped.id, weapon: w.id }); }
      if (w.id !== 'fists') C.snd(w.id === 'knife' ? 'stab' : 'bat_hit', pt); else C.snd('punch', pt, { volume: k.last ? 1 : .8 }); if (w.id === 'knife') C.fx.blood(pt, f, .8); else if (k.last && R() < .5) C.fx.blood(pt, f, .35);
      const push = w.push * (k.last ? 1.6 : 1) * (guard ? .4 : 1) * .11; ctx.sys.physics?.moveCapsule?.(e.pos, d.set(f.x * push, -.02, f.z * push), { radius: .32, height: 1.7, stepHeight: .3, ignore: e }); if (!guard) { e.data.stagger = ctx.elapsed + w.stagger * (k.last ? 1.5 : 1); const a = C.holder(e); a.next = Math.max(a.next, e.data.stagger - .15); if (k.last && w.push > 2 && R() < .35 && !C.isPlayer(e)) C.disarm(e); }
      if (C.isActive(ped)) { ctx.sys.player.cameraRig?.shake?.(.1 + (k.last ? .14 : 0)); if (k.last && !ctx.sys.multiplayer?.connected) C.hitStop = .06; }
    } else if (e.kind === 'prop') C.snd('impact_wood', pt);
    C.wound(e, n, { source: ped, weapon: w.id, point: pt, dir: f.clone(), part, nonLethal: !!w.nonLethal && person, melee: true, heavy: k.last });
  }
  // guard(ped,true) every frame while it is held
  C.guard = (ped, on) => { const h = C.holder(ped), now = ctx.elapsed; if (on) { if (now >= h.block) h.blockAt = now; h.block = now + .12; } ped.data.blocking = !!on; };

  const out = new Map(); C.knockedOut = out;
  C.knockOut = (e, sec = 18, src = null, info = {}) => { if (!e?.alive || e.data.ko) return; e.data.ko = true; const prev = e.data.behavior; out.set(e, { t: ctx.elapsed + sec, prev, src }); const back = info.dir && info.dir.x * Math.sin(e.heading) + info.dir.z * Math.cos(e.heading) < 0; const clip = back ? 'die_back' : 'die_front'; out.get(e).clip = clip; ctx.sys.npc?.setBehavior?.(e, 'scripted', { reason: 'ko' }); C.rigOf(e)?.play?.(clip, {}); C.snd('body_fall', e.pos); C.dropWeapon(e); ctx.bus.emit('ped:knockout', { id: e.id, ped: e, source: src, seconds: sec }); };
  C.wake = e => { const k = out.get(e); if (!k) return; out.delete(e); e.data.ko = false; if (!e.alive || e.removed) return; e.health = Math.max(e.health, (e.maxHealth || 100) * .3); C.rigOf(e)?.stop?.(k.clip); ctx.sys.npc?.setBehavior?.(e, 'flee', { from: k.src }); ctx.bus.emit('ped:wake', { id: e.id, ped: e }); };
  C.updateMelee = dt => { for (const [e, k] of out) if (e.removed || !e.alive) { out.delete(e); e.data.ko = false; } else if (ctx.elapsed > k.t) C.wake(e);
    const L = C.lunge; if (L) { L.t -= dt; const e = L.ped, S = ctx.sys.player?._S?.active; if (S && S.e === e) { S.heading += wrap(L.h - S.heading) * Math.min(1, dt * 16); } if (L.go > .05) { const s = Math.min(L.go, dt * 5); L.go -= s; ctx.sys.physics?.moveCapsule?.(e.pos, d.set(Math.sin(L.h) * s, -.01, Math.cos(L.h) * s), { radius: .32, height: 1.7, stepHeight: .4, ignore: e }); } if (L.t <= 0) C.lunge = null; } };
}
