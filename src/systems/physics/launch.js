// Ragdoll-style throws: ballistic motion through the capsule mover until the body comes to rest.
export class Launcher {
  constructor(P) { this.P = P; this.map = new Map(); this.d = { x: 0, y: 0, z: 0 }; this.o = { radius: .35, height: 1, stepHeight: .25, entities: false }; }
  has(e) { return this.map.has(e); }
  launch(e, vel, { spin = 0, onLand } = {}) {
    if (!e || e.removed || e.kind === 'vehicle' || this.P.dynamics.seated.has(e)) return false; const q = this.map.get(e) || { vx: 0, vy: 0, vz: 0, spin: 0, t: 0, onLand: null, landed: false };
    q.vx = vel.x; q.vy = Math.max(vel.y, .5); q.vz = vel.z; const l = Math.hypot(q.vx, q.vy, q.vz); if (l > 22) { q.vx *= 22 / l; q.vy *= 22 / l; q.vz *= 22 / l; } q.spin = spin * (q.vx > 0 ? 7 : -7); q.t = 0; q.landed = false; q.onLand = onLand; this.map.set(e, q); e.data ||= {}; e.data.launched = true; this.P.mover.get(e.pos).grounded = false; e.pos.y += .06; this.P.bus?.emit('ped:launched', { entity: e, vel: { x: q.vx, y: q.vy, z: q.vz } }); return true;
  }
  update(dt) {
    for (const [e, q] of this.map) {
      q.t += dt; let done = e.removed || q.t > 6; if (!done) {
        q.vy -= 9.81 * dt; this.d.x = q.vx * dt; this.d.y = q.vy * dt; this.d.z = q.vz * dt; this.o.ignore = e; const r = this.P.mover.move(e.pos, this.d, this.o);
        if (r.hitWall) { const n = r.wallNormal, v = q.vx * n.x + q.vz * n.z; if (v < 0) { q.vx -= n.x * v * 1.25; q.vz -= n.z * v * 1.25; } }
        if (r.ceiling && q.vy > 0) q.vy = 0;
        if (r.grounded) { if (!q.landed) { q.landed = true; const s = -q.vy; this.P.bus?.emit('ped:landed', { entity: e, speed: s }); q.onLand?.(e, s); if (s > 8 && e.alive && !e.removed) this.P.ctx.entities.damage(e, (s - 7) * 9, { weapon: 'fall', source: null }); } q.vy = q.vy < -4.5 ? -q.vy * .18 : 0; const k = Math.exp(-dt * 5.5); q.vx *= k; q.vz *= k; q.spin *= k; if (Math.hypot(q.vx, q.vz) < .35 && q.vy === 0) done = true; }
        e.heading += q.spin * dt; e.vel?.set?.(q.vx, q.vy, q.vz); if (e.object3D) { e.object3D.position.copy(e.pos); e.object3D.rotation.y = e.heading; }
      }
      if (done) { this.map.delete(e); if (e.data) e.data.launched = false; e.vel?.set?.(0, 0, 0); }
    }
  }
}
