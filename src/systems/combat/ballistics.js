// Shots: spread, travel through glass, wood, doors and people, damage by body part, and what the shooter and the victim feel.
import * as THREE from 'three';
import { SOLID, idOf, weapons } from './table.js';
const V = () => new THREE.Vector3(), R = Math.random, clamp = (v, a, b) => v < a ? a : v > b ? b : v;
const o = V(), dir = V(), bd = V(), x = V(), y = V(), mz = V(), end = V(), pr = V(), nd = V(), tmp = V(), tmp2 = V(), UP = new THREE.Vector3(0, 1, 0), STEPS = [.05, .12, .22, .36, .6, .95], SEG = [];
export function createBallistics(C) {
  const { ctx } = C, hits = []; let tracerN = 0;
  C.falloff = (w, d) => { const [a, b] = w.falloff; return d <= a ? 1 : clamp(1 - .5 * (d - a) / (b - a), .22, 1); };
  C.scatter = (d, deg, out) => { const a = Math.tan(deg * Math.PI / 180), r = Math.sqrt(R()) * a, t = R() * 6.2832; x.set(d.z, 0, -d.x); if (x.lengthSq() < 1e-4) x.set(1, 0, 0); x.normalize(); y.crossVectors(d, x); return out.copy(d).addScaledVector(x, Math.cos(t) * r).addScaledVector(y, Math.sin(t) * r).normalize(); };
  // Metres of solid behind an entry point, or null if the round cannot get through.
  function through(p, d, surface, pen, opt) { const S = SOLID[surface]; if (!S) return null; const max = Math.min(.95, pen / S[0] / 100); if (max <= 0) return null; const ph = ctx.sys.physics; nd.copy(d).negate(); for (const s of STEPS) { if (s > max + .05) break; tmp.copy(p).addScaledVector(d, s); const h = ph.raycast(tmp, nd, s - .004, opt); if (h && h.distance > .0015) { const t = s - h.distance; return t <= max ? { t, hit: h } : null; } } const thin = S[1] / 100; return S[1] * S[0] <= pen ? { t: thin, hit: null } : null; }
  const collect = (e, n, hit, d) => { for (const h of hits) if (h.e === e) { h.n += n; h.c++; if (hit.part === 'head' || (hit.part === 'torso' && h.part !== 'head')) { h.part = hit.part; h.p.copy(hit.point); } return; } hits.push({ e, n, c: 1, part: hit.part, p: hit.point.clone(), wheel: hit.wheel, occupant: hit.occupant, dist: d }); };
  const partMul = (w, e, part) => part === 'head' ? (C.isPlayer(e) ? 1.7 : e.kind === 'animal' ? 2 : w.head) : part === 'arm' || part === 'leg' ? w.limb : 1;

  // One bullet. Returns the end point (in `end`); fills `hits` and draws impacts.
  function trace(from, d, w, ped, ign, visual) {
    const ph = ctx.sys.physics; let left = w.range, k = 1, pen = w.pen, gone = 0; o.copy(from); const opt = { ignore: ign };
    for (let i = 0; i < 6; i++) {
      const hit = ph.raycast(o, d, left, opt); const L = hit ? hit.distance : left; if (C.blasts.shotAt(o, d, L, ped)) { end.copy(o).addScaledVector(d, L); return; }
      if (!hit) { end.copy(o).addScaledVector(d, left); return; } gone += L; end.copy(hit.point); const e = hit.entity, s = hit.surface || 'dirt', dmg = w.damage * k * C.falloff(w, gone);
      if (e && (e.kind === 'ped' || e.kind === 'player' || e.kind === 'animal')) {
        if (!(C.isParty(e) && C.isParty(ped))) { C.fx.blood(hit.point, d, w.pellets > 1 ? .45 : 1); if (!visual) collect(e, dmg * partMul(w, e, hit.part), hit, gone); } else if (C.isPlayer(e)) { ign.push(e); o.copy(hit.point); left -= L; continue; }
        if (pen < 30) return; pen -= 22; k *= .62; ign.push(e);
      } else if (e?.kind === 'vehicle') {
        if (visual) { C.fx.impact(hit.point, hit.normal, s, 1, e); return; } collect(e, dmg, hit, gone); if (!e.onDamage) { C.fx.impact(hit.point, hit.normal, s, 1, e); C.snd('impact_metal', hit.point); if (hit.occupant) collect(hit.occupant, dmg * (hit.part === 'glass' ? .85 : pen > 30 ? .7 : .45), { part: 'torso', point: hit.point }, gone); }
        if (hit.part === 'tyre' || hit.part === 'engine' || (pen < 30 && hit.part !== 'glass')) return; pen -= 14; k *= .55; ign.push(e);
      } else {
        if (e && !visual) collect(e, dmg, hit, gone); const glass = /^glass/.test(s) || /window|glass/.test(hit.tag || '');
        if (glass) { const n = visual ? 0 : ctx.sys.towns?.breakWindow?.(hit) || 0; C.fx.impact(hit.point, hit.normal, 'glass', 1, e); C.snd(n ? 'glass_break' : 'impact_glass', hit.point); o.copy(hit.point).addScaledVector(d, .06); left -= L + .06; k *= .94; pen -= 1; if (left < 1 || pen <= 0) return; continue; }
        C.fx.impact(hit.point, hit.normal, s, w.pellets > 1 ? .7 : 1, e); if (!e || !e.onDamage) C.snd('impact_' + s, hit.point, { volume: w.pellets > 1 ? .3 : .8 });
        const cosA = -d.dot(hit.normal); if (cosA < .3 && /metal|stone|brick|rock|concrete|asphalt/.test(s) && R() < .45) { C.snd('ricochet', hit.point); pr.copy(d).addScaledVector(hit.normal, 2 * cosA); C.fx.put(C.fx.T.STREAK, hit.point.x, hit.point.y, hit.point.z, pr.x * 90, pr.y * 90, pr.z * 90, .22, .008, .004, 0xffcf8a, .8, 1, 0, 0, 3); }
        const go = through(hit.point, d, s, pen, opt); if (!go) return; if (go.hit) { C.fx.impact(go.hit.point, go.hit.normal, s, .8, e); o.copy(go.hit.point).addScaledVector(d, .01); } else o.copy(hit.point).addScaledVector(d, go.t + .02); const cost = go.t * 100 * SOLID[s][0]; k *= clamp(1 - cost / w.pen * .75, .2, 1); pen -= cost; left -= L + go.t + .02; if (left < 1 || pen < 1) return; continue;
      }
      o.copy(hit.point).addScaledVector(d, .02); left -= L + .02; if (left < 1 || pen <= 0) return;
    }
  }

  // Apply everything one trigger pull did to one target, once.
  C.wound = (e, amount, info) => {
    const src = info.source, w = weapons[info.weapon], body = e.kind === 'ped' || e.kind === 'player'; if (body && C.isPlayer(e) && !C.isParty(src)) amount *= info.pellets > 1 ? .42 : .36; if (body && info.part === 'torso' && e.data?.armor) amount *= 1 - clamp(e.data.armor, 0, .85);
    if (info.nonLethal && body && !C.isPlayer(e) && e.alive && amount >= e.health) { C.knockOut(e, 16 + R() * 14, src, info); amount = Math.max(0, e.health - 1); }
    const before = e.health, was = e.alive; const done = C.net?.claim(e, amount, info) ? 0 : ctx.entities.damage(e, amount, info); const killed = was && !e.alive;
    if (body && was) { const rig = C.rigOf(e); if (!C.isPlayer(e)) { if (done > 0 && !e.data.ko) { if (!killed) rig?.play?.('hit', { upper: true }); if (w?.kind === 'gun') rig?.blood?.(clamp(1 - e.health / (e.maxHealth || 100), 0, 1)); }
        if (!killed && done > 6 && w?.kind === 'gun') { if (info.part === 'leg') { e.data.legWound = ctx.elapsed + 14; ctx.bus.emit('ped:wound', { id: e.id, ped: e, part: 'leg', source: src }); } else if (info.part === 'arm') { ctx.bus.emit('ped:wound', { id: e.id, ped: e, part: 'arm', source: src }); e.data.armWound = ctx.elapsed + 14; if (R() < .4 && C.weaponOf(e) !== 'fists' && !e.data.essential) C.disarm(e); } }
        if (killed && !ctx.sys.npc) rig?.play?.(info.dir && info.dir.x * Math.sin(e.heading) + info.dir.z * Math.cos(e.heading) > 0 ? 'die_front' : 'die_back', {}); if (killed && w?.push > 2.4 && info.dist < 8 && info.dir) ctx.sys.physics?.launch?.(e, tmp.copy(info.dir).setY(0).multiplyScalar(w.push * .9).setY(1.2).clone(), { spin: .4 }); } }
    if (C.isActive(src) && (e.kind !== 'prop') && (done > 0 || info.nonLethal) && e !== src) C.reticle?.hit(killed || !!e.data?.ko, info.part === 'head', e.kind === 'vehicle'); if (C.isActive(e) && src?.pos && src !== e) C.reticle?.hurt(src.pos, done || amount); return killed;
  };
  function settle(ped, w, d) { const list = hits.splice(0); for (const h of list) C.wound(h.e, h.n, { source: ped, weapon: w.id, point: h.p, dir: d.clone(), part: h.part, wheel: h.wheel, occupant: h.occupant, pellets: h.c, dist: h.dist }); return list.length; }

  // Whistling past someone's ear: sound for the player, a scare for everybody else.
  function nearMiss(from, to, ped) {
    const me = ctx.sys.player?.entity; tmp.copy(to).sub(from); const L = tmp.length() || 1; tmp.divideScalar(L); if (me && me !== ped && !C.isParty(ped)) { tmp2.set(me.pos.x, me.pos.y + 1.55, me.pos.z).sub(from); const t = tmp2.dot(tmp); if (t > 1 && t < L + .5) { const m = tmp2.addScaledVector(tmp, -t).length(); if (m < 1.7) { C.snd('bullet_whiz', me.pos, { volume: 1.2 - m * .4 }); ctx.sys.player.cameraRig?.shake?.(.05); } } }
    for (const e of ctx.entities.near(to.x, to.z, 3.2, 'ped')) if (e !== ped && e.alive && !C.isPlayer(e)) { e.data.suppressed = ctx.elapsed + 2.2; ctx.bus.emit('bullet:near', { id: e.id, ped: e, source: ped }); }
  }

  /* fire(ped,{origin,dir,weapon,spread,blind,free}) -> true when a shot left the barrel. Handles rate of fire, magazine, dry clicks and automatic reload. */
  C.fire = (ped, q = {}) => {
    if (!ped || ped.alive === false || ped.data?.ko || ped.data?.down && !C.isActive(ped)) return false; const id = idOf(q.weapon) || C.weaponOf(ped), w = C.stat(id, ped); if (!w) return false; if (q.dir) dir.copy(q.dir).normalize(); else dir.set(Math.sin(ped.heading), 0, Math.cos(ped.heading));
    if (w.kind === 'melee') return C.melee(ped); if (w.kind === 'thrown') return C.throwItem(ped, id, dir.clone().multiplyScalar(w.throwSpeed).setY(dir.y * w.throwSpeed + 3.4));
    if (!C.isActive(ped) && ped.data.weapon !== id) ped.data.weapon = id; const h = C.holder(ped), now = ctx.elapsed; if (now < h.next) return false; const mag = C.mag(ped, id);
    if (h.reload) { if (h.reload.one && mag > 0) C.cancelReload(h); else return false; }
    if (mag <= 0 && !q.free) { h.next = now + .32; C.snd('gun_dry', ped.pos); if (!C.reload(ped) && C.isActive(ped)) C.outOfAmmo?.(id); return false; }
    if (!q.free && !(C.infinite && C.isActive(ped))) C.setMag(ped, id, mag - 1); h.next = now + w.rate * (C.isActive(ped) ? 1 : 1.05); h.cycle = 0; h.kick = 1; h.spinTo++; C.setAim(ped, dir, .6); C.draw(ped, 8);
    const active = C.isActive(ped), aim = active ? ctx.sys.player.aim : null; let spread = w.spread * (q.spread ?? (aim ? aim.spread ?? 1 : .6)) + h.bloom * (aim ? .55 + .45 * Math.min(2, aim.spread ?? 1) : .5); if (q.blind) spread = spread * 2.4 + 2; if (ped.data.armWound > now) spread *= 1.7; if (ped.data.gassed > now) spread = spread * 2 + 2.5; if (C.vehicleOf(ped) && w.hands === 2 && !w.carHands) spread *= 1.5; h.bloom = Math.min(w.bloomMax, h.bloom + w.bloom);
    const from = q.origin ? pr.copy(q.origin).clone() : C.shoulder(ped, V()); C.muzzle(ped, dir, mz); C.fx.muzzle(mz, dir, w); const v = C.vehicleOf(ped), ends = SEG; ends.length = 0;
    for (let i = 0; i < w.pellets; i++) { C.scatter(dir, spread, bd); const ign = v ? [ped, v] : [ped]; trace(from, bd, w, ped, ign, false); if (w.pellets === 1 || i % 3 === 0) { C.fx.tracer(mz, end, w, !w.auto || tracerN++ % 3 === 0); } ends.push(+end.x.toFixed(2), +end.y.toFixed(2), +end.z.toFixed(2)); }
    if (w.pellets > 1) end.copy(from).addScaledVector(dir, 12); nearMiss(from, end, ped); const n = settle(ped, w, dir);
    if (w.shell && !w.cycle) C.after(.02, () => eject(ped, w)); if (w.cycle) C.after(w.rate * .32, () => { if (ped.alive !== false && C.weaponOf(ped) === id) { C.snd(w.cycle, ped.pos); eject(ped, w); } });
    C.rigOf(ped)?.play?.('fire', { upper: true, speed: w.auto ? 1.6 : 1 });
    if (active) { const cr = ctx.sys.player.cameraRig, st = .62 + .38 * Math.min(1.6, aim?.spread ?? 1); cr?.kick?.(w.kick[0] * st * (1 + h.bloom * .06), (R() - .5) * 2 * w.kick[1] * st); cr?.shake?.(w.kick[0] * (w.auto ? 1.4 : 2.6)); C.count(n); }
    const pos = mz.clone(); ctx.bus.emit('weapon:fired', { ped, id: ped.id, weapon: id, pos, loud: 1 }); ctx.bus.emit('noise', { pos, radius: w.noise, source: ped, kind: 'gunshot' }); if (!C.sys.audio()) C.snd('gun_' + id, pos); C.net?.shot(ped, id, mz, ends);
    if (C.mag(ped, id) === 0 && C.reserve(ped, id) > 0) C.after(Math.max(.35, w.rate), () => { if (C.weaponOf(ped) === id && C.mag(ped, id) === 0) C.reload(ped); }); return true;
  };
  function eject(ped, w) { const h = C.holders.get(ped); if (!h?.obj || h.where !== 'hand' || ped.pos.distanceToSquared(ctx.camera.position) > 900) return; const ob = h.obj; ob.updateWorldMatrix(true, false); tmp.copy(ob.userData.eject.position).applyMatrix4(ob.matrixWorld); tmp2.set(-1.7 - R() * .8, 1.3 + R(), -.5 + R() * .4).transformDirection(ob.matrixWorld).multiplyScalar(2 + R() * .7); const v = C.vehicleOf(ped); if (v) tmp2.add(v.vel); C.fx.S.eject(w.shell, tmp, tmp2); }
  // Another player's shot, reported by their machine: looks and sounds only.
  C.showShot = (ped, id, m, ends) => { const w = weapons[id]; if (!w) return; const h = C.holder(ped); h.cycle = 0; h.kick = 1; h.spinTo++; C.draw(ped, 8); for (let i = 0; i + 2 < ends.length; i += 3) { end.set(ends[i], ends[i + 1], ends[i + 2]); bd.copy(end).sub(m); const L = bd.length(); if (L < .5) continue; bd.divideScalar(L); if (!i) { C.setAim(ped, bd, .6); C.fx.muzzle(m, bd, w); eject(ped, w); } if (w.pellets === 1 || i % 9 === 0) C.fx.tracer(m, end, w, true); const hit = ctx.sys.physics.raycast(tmp.copy(m), bd, L + .4, { ignore: ped }); if (hit && !(hit.entity?.kind === 'ped')) C.fx.impact(hit.point, hit.normal, hit.surface, 1, hit.entity); else if (hit) C.fx.blood(hit.point, bd, .8); } C.rigOf(ped)?.play?.('fire', { upper: true }); ctx.bus.emit('weapon:fired', { ped, id: ped.id, weapon: id, pos: m.clone(), loud: 1, remote: true }); };
  C.bulletHole = hit => { if (!hit?.point) return; C.fx.impact(hit.point, hit.normal || UP, hit.surface, 1, hit.entity || null); };
  C.count = n => { const s = ctx.state.stats; if (ctx.sys.profile?.stat) { ctx.sys.profile.stat('shotsFired', 1); if (n) ctx.sys.profile.stat('shotsHit', 1); } else { s.shotsFired = (s.shotsFired || 0) + 1; if (n) s.shotsHit = (s.shotsHit || 0) + 1; } };
}
