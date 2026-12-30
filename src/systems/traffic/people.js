// Drivers, passengers and train crews. Uses npc.spawn when that system exists, otherwise a plain ped with a character rig.
import * as THREE from 'three';
const D = new THREE.Vector3();
export function createPeople(ctx) {
  const own = new Set(); // peds this file must animate itself
  const DRIVERS = ['farmer', 'worker', 'man_town', 'woman_town', 'man_town', 'banker', 'drifter', 'worker'], RIDERS = ['woman_town', 'man_town', 'worker', 'farmer', 'banker', 'preacher', 'waitress', 'drifter'];
  function make(o) {
    const npc = ctx.sys.npc; let p = null;
    if (npc?.spawn) { try { p = npc.spawn({ faction: 'civilian', behavior: 'scripted', health: 100, ...o }); } catch (e) { ctx.reportError('traffic:npc', e); } }
    if (!p) { const C = ctx.sys.characters; let rig = null; if (C?.create) try { rig = C.create({ preset: o.preset, seed: o.seed }); } catch (e) { ctx.reportError('traffic:rig', e); } if (!rig) return null; const obj = rig.object3D; ctx.scene.add(obj); p = ctx.entities.add({ kind: 'ped', pos: o.pos.clone(), heading: o.heading || 0, faction: o.faction || 'civilian', object3D: obj, data: { rig, preset: o.preset, role: o.role }, onRemove: () => rig.dispose?.() }); p.rig = rig; p.own = { flee: null, die: false }; own.add(p); }
    p.data.ambient = true; p.data.traffic = true; return p;
  }
  const remove = p => { if (!p || p.removed) return; if (p.data.vehicle) try { ctx.sys.vehicles?.exit?.(p, { force: true, silent: true }); } catch { /* seat already gone */ } own.delete(p); ctx.entities.remove(p); };
  const behave = (p, b, o) => { if (!p || p.removed || !p.alive) return; if (own.has(p)) { p.own.flee = b === 'flee' ? (o?.from || p.pos).clone() : null; if (b === 'surrender' || b === 'cower') p.data.rig.play?.(b === 'cower' ? 'cower' : 'hands_up', { loop: true }); return; } ctx.sys.npc?.setBehavior?.(p, b, o || {}); };
  const say = (p, t) => { if (!p || p.removed || !p.alive) return; const n = ctx.sys.npc; if (n?.say) n.say(p, t); else ctx.sys.hud?.subtitle?.('', t, 2.5); };
  function update(dt) { for (const p of own) { if (p.removed) { own.delete(p); continue; } const r = p.data.rig, c = ctx.camera.position, d = Math.hypot(p.pos.x - c.x, p.pos.z - c.z); if (!p.alive && !p.own.die) { p.own.die = true; r.stop?.('drive'); r.play?.('die_back', {}); }
    if (p.own.flee && p.alive && !p.data.vehicle) { const a = Math.atan2(p.pos.x - p.own.flee.x, p.pos.z - p.own.flee.z); p.heading = a; D.set(Math.sin(a) * 4.6 * dt, -4 * dt, Math.cos(a) * 4.6 * dt); ctx.sys.physics.moveCapsule(p.pos, D, { radius: .3, height: 1.75, ignore: p }); r.setMotion?.({ speed: 4.6 }); p.object3D.position.copy(p.pos); p.object3D.rotation.set(0, a, 0); if (d > 160) remove(p); }
    if (d < 90) r.update?.(dt, d); } }
  const pick = (list, r) => list[Math.floor(r() * list.length)];
  return { make, remove, behave, say, update, driver: r => pick(DRIVERS, r), rider: r => pick(RIDERS, r), own };
}
