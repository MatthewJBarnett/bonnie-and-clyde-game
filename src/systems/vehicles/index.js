import * as THREE from 'three';
import { MODELS } from './specs.js';
import { Fleet } from './fleet.js';
let F;
export default { id: 'vehicles', order: 20, init(ctx) { F = new Fleet(ctx); return { fleet: F, models: Object.keys(MODELS), spawn(model, pos, heading, o = {}) { const g = new THREE.Group(); g.position.copy(pos); g.rotation.y = heading; ctx.scene.add(g); const v = ctx.entities.add({ kind: 'vehicle', pos: pos.clone(), heading, object3D: g, data: { model, plate: 'TX 587-956', color: MODELS[model].colors[o.c || 0], lights: false } }); F.add(v); return v; } }; }, update(dt, ctx) { F.update(dt, 0); } };
