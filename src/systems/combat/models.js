// Weapon meshes: the Blender model when the art team has delivered one, otherwise our own code-built gun. One shared material, geometry shared by every copy.
import * as THREE from 'three';
import { buildGun } from './guns.js';
import { weapons } from './table.js';

function gunMaterial() {
  const m = new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 1, metalness: 1 }); m.name = 'gun';
  m.onBeforeCompile = s => {
    s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nattribute vec3 aSurf;varying vec3 vSurf;varying vec3 vLp;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvSurf=aSurf;vLp=position;');
    s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>
varying vec3 vSurf;varying vec3 vLp;
float gh(vec3 p){p=fract(p*.3183099+.1);p*=17.;return fract(p.x*p.y*p.z*(p.x+p.y+p.z));}
float gn(vec3 x){vec3 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(mix(mix(gh(i),gh(i+vec3(1,0,0)),f.x),mix(gh(i+vec3(0,1,0)),gh(i+vec3(1,1,0)),f.x),f.y),mix(mix(gh(i+vec3(0,0,1)),gh(i+vec3(1,0,1)),f.x),mix(gh(i+vec3(0,1,1)),gh(i+vec3(1,1,1)),f.x),f.y),f.z);}`)
      .replace('#include <color_fragment>', `#include <color_fragment>
float gR=vSurf.y;float gM=vSurf.x;
if(vSurf.z>1.5){vec2 q=vec2(vLp.y+vLp.z,vLp.y-vLp.z)*420.;float d=max(abs(fract(q.x)-.5),abs(fract(q.y)-.5));diffuseColor.rgb*=mix(1.15,.42,smoothstep(.36,.48,d));gR=.6;}
else if(vSurf.z>.5){float w=gn(vLp*vec3(60.,60.,9.));float r=sin((vLp.y*210.+vLp.x*90.+w*5.5+gn(vLp*vec3(20.,20.,5.))*7.));float f=gn(vLp*vec3(900.,900.,40.));diffuseColor.rgb*=.72+.38*smoothstep(-.9,1.,r)+.22*(f-.5);gR+=(f-.5)*.16;}
else{float w=gn(vLp*140.);float s=gn(vLp*vec3(500.,500.,60.));float br=smoothstep(.2,.02,diffuseColor.r);diffuseColor.rgb*=1.-.12*w*(.3+br);gR=clamp(gR+(s-.5)*.12+(w-.5)*(.03+.1*br),.08,1.);}`)
      .replace('#include <roughnessmap_fragment>', 'float roughnessFactor=gR;').replace('#include <metalnessmap_fragment>', 'float metalnessFactor=gM;');
  }; return m;
}

export function createModels(ctx) {
  const mat = gunMaterial(), cache = new Map(), tplJobs = new Map();
  // template: {parts:{name:{geo,mat,pivot}}, muzzle, eject, left, len, slide, pump, bolt} or a loaded scene
  function template(id) { let t = cache.get(id); if (t) return t; const g = buildGun(id); if (!g) return null; t = { id, muzzle: g.muzzle, eject: g.eject || [0, .05, .05], left: g.left, len: g.len, slide: g.slide || 0, pump: g.pump || 0, bolt: g.bolt || 0, parts: g.parts, pivots: g.pivots, scene: null }; cache.set(id, t); return t; }
  // Look once for a Blender model. Everything made afterwards uses it; copies already in hands are refreshed through `onUpgrade`.
  function upgrade(id) {
    if (tplJobs.has(id)) return; tplJobs.set(id, (async () => {
      if (ctx.assets?.catalog === undefined && !(await catalogHas(id))) return; const a = await ctx.assets?.load?.('weapons/' + id); if (!a?.scene) return; const t = template(id) || {}; const s = a.scene; s.updateMatrixWorld(true); const box = new THREE.Box3().setFromObject(s); const size = box.getSize(new THREE.Vector3()); if (!(size.length() > .05 && size.length() < 3)) return;
      const at = (n, d) => { const o = a.nodes[n]; return o ? o.getWorldPosition(new THREE.Vector3()).toArray() : d; }; cache.set(id, { ...t, id, scene: s, muzzle: at('muzzle', t.muzzle), eject: at('eject', t.eject), left: at('hand_l', t.left) }); api.onUpgrade?.(id);
    })().catch(e => ctx.reportError('combat:model ' + id, e)));
  }
  // The folder's catalog.json tells which files exist, so a missing model costs no failed request each.
  let cat; const catalogHas = id => (cat ||= fetch('assets/weapons/catalog.json').then(r => r.ok ? r.text() : '').catch(() => '')).then(t => t.includes(id));
  function make(id, { lod = 0 } = {}) {
    const t = template(id); if (!t) return null; const root = new THREE.Group(); root.name = 'weapon_' + id; const parts = {};
    if (t.scene) { const c = t.scene.clone(true); c.traverse(o => { if (/_LOD[12]$/.test(o.name) || /^col_/.test(o.name)) o.visible = false; for (const k of ['slide', 'bolt', 'cylinder', 'magazine', 'pump', 'hammer']) if (o.name === k) parts[k] = o; if (o.isMesh) { o.castShadow = true; } }); root.add(c); }
    else for (const k in t.parts) { const m = new THREE.Mesh(t.parts[k], mat); m.castShadow = k === 'body'; m.name = k; if (t.pivots[k]) m.position.copy(t.pivots[k]); parts[k] = m; root.add(m); }
    for (const k in parts) if (k !== 'body') parts[k].userData.rest = parts[k].position.clone();
    const mk = (n, p) => { const o = new THREE.Object3D(); o.name = n; o.position.fromArray(p); root.add(o); return o; };
    root.userData = { weapon: id, t, parts, muzzle: mk('muzzle_point', t.muzzle), eject: mk('eject_point', t.eject), hand_l: mk('hand_l', t.left || [0, 0, 0]) }; upgrade(id); return root;
  }
  // Moving parts. k: 0..1 seconds-based curve values kept on the holder
  const api = { make, template, material: mat, onUpgrade: null,
    animate(root, s) { // s:{cycle 0..1 (recoil/pump progress), reload 0..1, style, spin}
      const { parts, t } = root.userData, c = s.cycle; if (parts.slide) parts.slide.position.copy(parts.slide.userData.rest).z += (t.slide || -.04) * (s.empty ? .9 : Math.max(0, 1 - c * 3.2)); if (parts.bolt) { const b = parts.bolt; b.position.copy(b.userData.rest); if (s.style === 'clip') { const k = c < .25 ? 0 : c < .5 ? (c - .25) * 4 : c < .75 ? 1 - (c - .5) * 4 : 0, turn = c > .15 && c < .9 ? 1 : 0; b.position.z += (t.bolt || -.08) * Math.max(k, s.open || 0); b.rotation.z = (turn || s.open ? -1 : 0) * 1.1; } else b.position.z += (t.bolt || -.05) * Math.max(0, 1 - c * 1.8); }
      if (parts.pump) { const k = c < .3 ? 0 : c < .55 ? (c - .3) * 4 : c < .85 ? 1 - (c - .55) / .3 : 0; parts.pump.position.copy(parts.pump.userData.rest).z += (t.pump || -.085) * k; } if (parts.hammer) parts.hammer.rotation.x = s.cocked ? -.55 : 0; if (parts.cylinder) parts.cylinder.rotation.z = s.spin * Math.PI / 3; if (parts.cylinder) parts.cylinder.position.x = parts.cylinder.userData.rest.x + (s.open || 0) * .022;
      if (parts.magazine) { const r = s.reload, out = r > .12 && r < .62 ? Math.min(1, (r - .12) * 7) * (r > .5 ? 1 - (r - .5) / .12 : 1) : 0, sidew = s.style === 'drum'; const p = parts.magazine.position.copy(parts.magazine.userData.rest); if (sidew) p.x += out * .16; else p.y -= out * .2; parts.magazine.visible = !(r > .3 && r < .46); }
    },
    get ids() { return Object.keys(weapons); } };
  return api;
}
