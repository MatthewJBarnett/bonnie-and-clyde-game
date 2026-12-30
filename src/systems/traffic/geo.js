// A small modelling kit for rolling stock, wagons and signals: everything merges into one vertex-coloured mesh per object.
// Vertex data: color = base colour, aM = (roughness, metalness, dirt).
import * as THREE from 'three';
const m = new THREE.Matrix4(), e = new THREE.Euler(), q = new THREE.Quaternion(), p = new THREE.Vector3(), one = new THREE.Vector3(1, 1, 1), C = new THREE.Color();
export const MAT = { black: [0x121213, .52, .25, .5], jacket: [0x17181a, .38, .45, .35], graphite: [0x3a3b3d, .72, .35, .5], steel: [0x9a9894, .32, .95, .15], iron: [0x2a2623, .82, .3, .8], rust: [0x55331f, .95, .1, .6], brass: [0xb08a3a, .3, .95, .15], copper: [0x8a4e30, .4, .9, .3], wood: [0x6a4a2e, .85, 0, .5], floor: [0x5a4632, .9, 0, .5], dark: [0x0b0a09, .95, 0, 0], red: [0x7a1d14, .6, .05, .5], green: [0x24382a, .48, .08, .4], cream: [0xcfc09a, .6, 0, .2], plush: [0x3f5a45, .95, 0, 0], coal: [0x0d0d0e, .55, .1, 0], white: [0xd8d2c0, .6, 0, .3], canvas: [0x35322d, .95, 0, .4], glow: [0xffc878, .4, 0, 0], leather: [0x4a2c18, .6, 0, .2], mahogany: [0x5a2c18, .4, 0, 0] };
export class Kit {
  constructor() { this.P = []; this.N = []; this.K = []; this.M = []; this.I = []; this.n = 0; this.stack = []; this.jit = 0; }
  // add any three geometry. mat: name | [hex,rough,metal,dirt]; o: {rx,ry,rz,c (hex override), k (brightness)}
  geo(g, x, y, z, mat = 'black', o = {}) {
    const M = typeof mat === 'string' ? MAT[mat] : mat; e.set(o.rx || 0, o.ry || 0, o.rz || 0); m.compose(p.set(x, y, z), q.setFromEuler(e), one); if (this.xf) m.premultiply(this.xf); const pos = g.attributes.position, nor = g.attributes.normal; C.set(o.c ?? M[0]).multiplyScalar((o.k ?? 1) * (1 + (Math.sin(this.n * 12.9898) * .5) * (o.j ?? .04)));
    for (let i = 0; i < pos.count; i++) { p.fromBufferAttribute(pos, i).applyMatrix4(m); this.P.push(p.x, p.y, p.z); p.fromBufferAttribute(nor, i).transformDirection(m); this.N.push(p.x, p.y, p.z); this.K.push(C.r, C.g, C.b); this.M.push(o.r ?? M[1], M[2], o.d ?? M[3]); }
    if (g.index) for (let i = 0; i < g.index.count; i++) this.I.push(g.index.getX(i) + this.n); else for (let i = 0; i < pos.count; i++) this.I.push(this.n + i); this.n += pos.count; if (!o.keep) g.dispose(); return this;
  }
  box(x, y, z, w, h, d, mat, o) { return this.geo(new THREE.BoxGeometry(w, h, d), x, y, z, mat, o); }
  // bevelled box, for parts seen close up
  bev(x, y, z, w, h, d, mat, o = {}) { const b = Math.min(o.b ?? .03, w * .45, h * .45, d * .45), s = new THREE.Shape(), a = w / 2 - b, c = h / 2 - b; s.moveTo(-a, -c); s.lineTo(a, -c); s.lineTo(a, c); s.lineTo(-a, c); const g = new THREE.ExtrudeGeometry(s, { depth: d - 2 * b, bevelEnabled: true, bevelThickness: b, bevelSize: b, bevelSegments: 1, curveSegments: 1 }); g.translate(0, 0, -(d / 2 - b)); return this.geo(g, x, y, z, mat, o); }
  // cylinder along 'x' | 'y' | 'z'; r2 = far end radius
  cyl(ax, x, y, z, r, len, mat, o = {}) { const g = new THREE.CylinderGeometry(o.r2 ?? r, r, len, o.seg ?? 16, 1, !!o.open, o.a0 ?? 0, o.a1 ?? Math.PI * 2); if (ax === 'x') g.rotateZ(-Math.PI / 2); else if (ax === 'z') g.rotateX(Math.PI / 2); return this.geo(g, x, y, z, mat, o); }
  // turned shape, profile [[radius, along]...]
  lathe(ax, x, y, z, prof, mat, o = {}) { const g = new THREE.LatheGeometry(prof.map(([r, t]) => new THREE.Vector2(Math.max(r, 1e-4), t)), o.seg ?? 20); if (ax === 'x') g.rotateZ(-Math.PI / 2); else if (ax === 'z') g.rotateX(Math.PI / 2); return this.geo(g, x, y, z, mat, o); }
  tube(pts, r, mat, o = {}) { const c = new THREE.CatmullRomCurve3(pts.map(a => new THREE.Vector3(...a)), false, 'catmullrom', o.t ?? .12); return this.geo(new THREE.TubeGeometry(c, o.n ?? pts.length * 3, r, o.seg ?? 6), 0, 0, 0, mat, o); }
  // straight bar between two points
  bar(a, b, r, mat, o = {}) { const dx = b[0] - a[0], dy = b[1] - a[1], dz = b[2] - a[2], L = Math.hypot(dx, dy, dz), g = o.flat ? new THREE.BoxGeometry(r * 2, o.flat, L) : new THREE.CylinderGeometry(r, r, L, o.seg ?? 6).rotateX(Math.PI / 2); g.lookAt?.(new THREE.Vector3(dx, dy, dz)); return this.geo(g, (a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2, mat, o); }
  // profile in x,y extruded along z from z0 to z1
  ext(pts, z0, z1, mat, o = {}) { const s = new THREE.Shape(pts.map(a => new THREE.Vector2(...a))); const g = new THREE.ExtrudeGeometry(s, { depth: z1 - z0, bevelEnabled: false, curveSegments: 1 }); return this.geo(g, 0, 0, z0, mat, o); }
  // profile in z,y extruded across x (centred)
  side(pts, x, w, mat, o = {}) { const s = new THREE.Shape(pts.map(a => new THREE.Vector2(...a))); const g = new THREE.ExtrudeGeometry(s, { depth: w, bevelEnabled: false, curveSegments: 1 }); g.translate(0, 0, -w / 2); g.rotateY(-Math.PI / 2); return this.geo(g, x, 0, 0, mat, o); }
  rivets(a, b, n, r = .014, mat = 'black') { for (let i = 0; i < n; i++) { const t = n > 1 ? i / (n - 1) : .5; this.geo(new THREE.OctahedronGeometry(r, 0), a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t, mat); } return this; }
  build() { const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(this.P, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(this.N, 3)); g.setAttribute('color', new THREE.Float32BufferAttribute(this.K, 3)); g.setAttribute('aM', new THREE.Float32BufferAttribute(this.M, 3)); g.setIndex(this.n > 65535 ? new THREE.Uint32BufferAttribute(this.I, 1) : new THREE.Uint16BufferAttribute(this.I, 1)); g.computeBoundingSphere(); g.computeBoundingBox(); return g; }
}
let shared;
export function kitMaterial() {
  if (shared) return shared; const M = shared = new THREE.MeshStandardMaterial({ vertexColors: true, roughness: 1, metalness: 1 }); M.name = 'traffic-kit';
  M.onBeforeCompile = s => {
    s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nattribute vec3 aM; varying vec3 vKM; varying vec3 vKP; varying float vKU;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvKM=aM; vKP=position; vKU=normal.y;');
    s.fragmentShader = s.fragmentShader.replace('#include <common>', `#include <common>
varying vec3 vKM; varying vec3 vKP; varying float vKU;
float kH(vec3 p){return fract(sin(dot(p,vec3(41.3,289.1,97.7)))*43758.5453);}
float kN(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(mix(kH(i),kH(i+vec3(1,0,0)),f.x),mix(kH(i+vec3(0,1,0)),kH(i+vec3(1,1,0)),f.x),f.y),mix(mix(kH(i+vec3(0,0,1)),kH(i+vec3(1,0,1)),f.x),mix(kH(i+vec3(0,1,1)),kH(i+vec3(1,1,1)),f.x),f.y),f.z);}`)
      .replace('#include <color_fragment>', `#include <color_fragment>
 float kA=kN(vKP*vec3(5.,1.1,5.))*.6+kN(vKP*vec3(17.,4.,17.))*.4, kB=kN(vKP*2.3+7.);
 float kLow=smoothstep(1.9,.2,vKP.y), kD=vKM.z*clamp(smoothstep(.42,.85,kA)*.55+kLow*smoothstep(.2,.7,kB)*.75+max(0.,vKU)*.22*kB,0.,1.);
 diffuseColor.rgb*=.86+.28*kA; diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.155,.118,.082)*(.7+.6*kB),kD*.8);`)
      .replace('#include <roughnessmap_fragment>', 'float roughnessFactor=clamp(vKM.x+(kA-.5)*.18+kD*.4,.12,1.);').replace('#include <metalnessmap_fragment>', 'float metalnessFactor=vKM.y*(1.-kD*.85);');
  }; M.customProgramCacheKey = () => 'traffic-kit'; return M;
}
let glass; export const nightGlass = { value: 0 };
export function glassMaterial() { if (glass) return glass; glass = new THREE.MeshStandardMaterial({ color: 0x1b2321, roughness: .08, metalness: .1, transparent: true, opacity: .42, depthWrite: false, side: THREE.DoubleSide, emissive: 0xffb45a, emissiveIntensity: 0 }); glass.name = 'traffic-glass'; return glass; }

// Painted lettering: one shared atlas, quads merged per object.
let atlas; const cells = new Map();
export function letters() {
  if (atlas) return atlas; const c = document.createElement('canvas'); c.width = c.height = 1024; const x = c.getContext('2d'), t = new THREE.CanvasTexture(c); t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8; const mat = new THREE.MeshStandardMaterial({ map: t, transparent: true, roughness: .55, metalness: .1, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -2, polygonOffsetUnits: -2 }); mat.name = 'traffic-letters'; let cx = 0, cy = 0, row = 0;
  atlas = { mat, cell(key, w, h, draw) { let r = cells.get(key); if (r) return r; if (cx + w > 1024) { cx = 0; cy += row + 2; row = 0; } if (cy + h > 1024) return cells.values().next().value; x.save(); x.translate(cx, cy); x.beginPath(); x.rect(0, 0, w, h); x.clip(); draw(x, w, h); x.restore(); r = { u0: cx / 1024, u1: (cx + w) / 1024, v0: 1 - (cy + h) / 1024, v1: 1 - cy / 1024, a: w / h }; cells.set(key, r); cx += w + 2; row = Math.max(row, h); t.needsUpdate = true; return r; },
    text(str, o = {}) { const h = o.h || 48, f = `${o.weight || 'bold'} ${Math.round(h * .8)}px ${o.font || 'Georgia, "Times New Roman", serif'}`; x.font = f; const sp = o.space ?? h * .12, w = Math.ceil([...str].reduce((a, ch) => a + x.measureText(ch).width + sp, 0) + 6); return this.cell(str + '|' + (o.color || '') + h + (o.font || ''), Math.min(1000, w), h, (g, W, H) => { g.font = f; g.fillStyle = o.color || '#c9a24a'; g.textBaseline = 'middle'; let px = 3; for (const ch of str) { g.fillText(ch, px, H * .54); px += g.measureText(ch).width + sp; } if (o.wear !== false) { g.globalCompositeOperation = 'destination-out'; for (let i = 0; i < W * H / 60; i++) { g.globalAlpha = .5; g.fillRect(Math.abs(Math.sin(i * 12.98) * 43758.5) % W, Math.abs(Math.sin(i * 78.23) * 12543.1) % H, 1.5, 1.5); } } }); } };
  return atlas;
}
export class Decals { // quads facing a heading
  constructor() { this.P = []; this.U = []; this.N = []; this.I = []; this.n = 0; }
  // centre, width metres (height follows the cell), face heading
  add(cell, x, y, z, w, h, o = {}) { const H = o.height || w / cell.a, rx = Math.cos(h), rz = -Math.sin(h), nx = Math.sin(h), nz = Math.cos(h); for (const [a, b] of [[-.5, -.5], [.5, -.5], [.5, .5], [-.5, .5]]) { this.P.push(x + rx * w * a, y + H * b, z + rz * w * a); this.N.push(nx, 0, nz); this.U.push(a < 0 ? cell.u0 : cell.u1, b < 0 ? cell.v0 : cell.v1); } this.I.push(this.n, this.n + 1, this.n + 2, this.n, this.n + 2, this.n + 3); this.n += 4; return this; }
  build() { const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(this.P, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(this.N, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(this.U, 2)); g.setIndex(this.I); return g; }
}
export class Panes { constructor() { this.P = []; this.N = []; this.I = []; this.n = 0; } side(x, y, z, w, h) { const s = Math.sign(x) || 1; for (const [a, b] of [[-.5, -.5], [.5, -.5], [.5, .5], [-.5, .5]]) { this.P.push(x, y + h * b, z + w * a); this.N.push(s, 0, 0); } this.q(); } end(x, y, z, w, h, s = 1) { for (const [a, b] of [[-.5, -.5], [.5, -.5], [.5, .5], [-.5, .5]]) { this.P.push(x + w * a, y + h * b, z); this.N.push(0, 0, s); } this.q(); } q() { this.I.push(this.n, this.n + 1, this.n + 2, this.n, this.n + 2, this.n + 3); this.n += 4; } build() { const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(this.P, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(this.N, 3)); g.setIndex(this.I); return g; } }
