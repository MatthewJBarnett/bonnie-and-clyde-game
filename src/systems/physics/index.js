import { Physics } from './physics.js';
import { Debris } from './debris.js';
import { Debug } from './debug.js';
let P;
export default { id: 'physics', order: 8, loading: 'Greasing the axles',
  init(ctx) {
    P = new Physics(ctx); P.debris = new Debris(P, ctx.scene, ctx.makeRng('debris'), ctx.quality);
    ctx.bus.on('entity:add', e => P.dynamics.added(e)); ctx.bus.on('entity:remove', e => { P.bodyOf.get(e)?.dispose(); if (e.kind === 'prop') P.dynamics.dirty = true; });
    const api = P.api(); api.debug = on => { if (on && !P.debugger) P.debugger = new Debug(P, ctx.scene); else if (!on && P.debugger) { P.debugger.dispose(); P.debugger = null; } }; return api;
  },
  update(dt) { P.update(dt); } };
