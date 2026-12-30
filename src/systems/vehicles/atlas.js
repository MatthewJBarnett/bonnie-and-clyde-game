import * as THREE from 'three';
// One 1024 atlas: top half holds livery art, bottom half 64 licence plates (LRU slots).
const W = 1024, LC = 256, LR = 128, NAMES = ['star', 'police', 'mail', 'redcross', 'ambulance', 'bank', 'oil', 'farm', 'coach', 'drape', 'gauges', 'sheriff', 'produce', 'v8', 'dest', 'crate'];
export const uvOf = n => { const i = Math.max(0, NAMES.indexOf(n)), x = i % 4, y = i / 4 | 0, e = 1.5; return [(x * LC + e) / W, 1 - ((y + 1) * LR - e) / W, ((x + 1) * LC - e) / W, 1 - (y * LR + e) / W]; };
let cv, cx, tex; const slots = new Map(); let tick = 0;
const paint = (n, f) => { const i = NAMES.indexOf(n); cx.save(); cx.translate((i % 4) * LC, (i / 4 | 0) * LR); cx.beginPath(); cx.rect(0, 0, LC, LR); cx.clip(); f(cx); cx.restore(); };
const txt = (c, s, x, y, font, col, w) => { c.font = font; c.fillStyle = col; c.textAlign = 'center'; c.textBaseline = 'middle'; c.fillText(s, x, y, w); };
export function atlas() {
  if (tex) return tex; cv = document.createElement('canvas'); cv.width = cv.height = W; cx = cv.getContext('2d'); cx.clearRect(0, 0, W, W);
  const star = (c, x, y, r, col, r2 = .4) => { c.fillStyle = col; c.beginPath(); for (let i = 0; i < 10; i++) { const a = i * Math.PI / 5 - Math.PI / 2, k = i % 2 ? r * r2 : r; c.lineTo(x + Math.cos(a) * k, y + Math.sin(a) * k); } c.fill(); };
  paint('star', c => { c.fillStyle = '#d9b551'; c.beginPath(); c.ellipse(128, 64, 116, 58, 0, 0, 7); c.fill(); c.fillStyle = '#17150f'; c.beginPath(); c.ellipse(128, 64, 106, 52, 0, 0, 7); c.fill(); c.save(); c.translate(128, 64); c.scale(1.9, 1); star(c, 0, 0, 46, '#e3c469'); c.restore(); });
  paint('police', c => { txt(c, 'POLICE', 128, 66, '900 74px Georgia,serif', '#e6d7a0', 246); });
  paint('sheriff', c => { txt(c, 'SHERIFF', 128, 46, '900 58px Georgia,serif', '#e6d7a0', 240); txt(c, 'COUNTY PATROL', 128, 98, '700 24px Georgia,serif', '#e6d7a0', 220); });
  paint('mail', c => { txt(c, 'U.S. MAIL', 128, 48, '900 58px Georgia,serif', '#e9d79a', 246); txt(c, 'POST OFFICE DEPARTMENT', 128, 98, '700 20px Georgia,serif', '#e9d79a', 236); });
  paint('redcross', c => { c.fillStyle = '#f4efe2'; c.beginPath(); c.ellipse(128, 64, 116, 58, 0, 0, 7); c.fill(); c.fillStyle = '#a5150f'; c.fillRect(110, 18, 36, 92); c.fillRect(38, 46, 180, 36); });
  paint('ambulance', c => { txt(c, 'AMBULANCE', 128, 66, '900 50px Georgia,serif', '#7d120d', 248); });
  paint('bank', c => { txt(c, 'LONE STAR', 128, 38, '900 46px Georgia,serif', '#dfc56f', 246); txt(c, 'ARMORED EXPRESS', 128, 88, '700 28px Georgia,serif', '#dfc56f', 240); });
  paint('oil', c => { star(c, 40, 62, 38, '#e9e0c4'); txt(c, 'PECAN GAP', 158, 42, '900 36px Georgia,serif', '#e9e0c4', 180); txt(c, 'OIL & GASOLINE', 158, 88, '700 26px Georgia,serif', '#e9e0c4', 180); });
  paint('farm', c => { txt(c, 'C. T. ODELL', 128, 42, '700 36px Georgia,serif', '#e8dcb8', 240); txt(c, 'FEED - SEED - HAULING', 128, 90, '700 22px Georgia,serif', '#e8dcb8', 240); });
  paint('coach', c => { txt(c, 'BRAZOS MOTOR COACH', 128, 64, 'italic 900 44px Georgia,serif', '#ead9a2', 250); });
  paint('produce', c => { txt(c, 'RED RIVER', 128, 40, '900 44px Georgia,serif', '#efe5c8', 240); txt(c, 'ICE & PRODUCE CO.', 128, 90, '700 26px Georgia,serif', '#efe5c8', 240); });
  paint('dest', c => { c.fillStyle = '#0d0c0a'; c.fillRect(0, 0, LC, LR); txt(c, 'DALLAS', 128, 66, '900 74px Arial,sans-serif', '#f0e6c4', 230); });
  paint('crate', c => { c.fillStyle = '#a58352'; c.fillRect(0, 0, LC, LR); c.strokeStyle = '#6b4f2c'; for (let i = 0; i < 5; i++) { c.lineWidth = 3; c.strokeRect(0, i * 26, LC, 26); } txt(c, 'TEXAS PEACHES', 128, 64, '900 30px Courier New,monospace', '#3a2512', 230); });
  paint('drape', c => { const g = c.createLinearGradient(0, 0, LC, 0); for (let i = 0; i <= 24; i++) g.addColorStop(i / 24, i % 2 ? '#1a1420' : '#4a3c56'); c.fillStyle = g; c.fillRect(0, 0, LC, LR); c.fillStyle = '#b99a4a'; c.fillRect(0, 0, LC, 8); for (let i = 0; i < 32; i++) c.fillRect(i * 8, 8, 3, 9); });
  paint('v8', c => { c.fillStyle = '#1d2a55'; c.beginPath(); c.ellipse(128, 64, 110, 56, 0, 0, 7); c.fill(); txt(c, 'V8', 128, 68, 'italic 900 88px Georgia,serif', '#e8e4d8', 180); });
  paint('gauges', c => { c.fillStyle = '#8d8776'; c.fillRect(0, 0, LC, LR); c.fillStyle = '#26221b'; c.fillRect(6, 6, LC - 12, LR - 12); const dial = (x, r, n) => { c.fillStyle = '#e8dfc6'; c.beginPath(); c.arc(x, 64, r, 0, 7); c.fill(); c.strokeStyle = '#201a12'; c.lineWidth = 2; for (let i = 0; i <= n; i++) { const a = 2.4 + i / n * 4.6; c.beginPath(); c.moveTo(x + Math.cos(a) * r * .8, 64 + Math.sin(a) * r * .8); c.lineTo(x + Math.cos(a) * r * .95, 64 + Math.sin(a) * r * .95); c.stroke(); } c.strokeStyle = '#a02015'; c.lineWidth = 4; c.beginPath(); c.moveTo(x, 64); c.lineTo(x - r * .5, 64 + r * .5); c.stroke(); }; dial(128, 50, 16); dial(42, 30, 6); dial(214, 30, 6); });
  cx.fillStyle = '#c9b88e'; cx.fillRect(0, 512, W, 512);
  tex = new THREE.CanvasTexture(cv); tex.colorSpace = THREE.SRGBColorSpace; tex.anisotropy = 4; return tex;
}
const COL = { TX: ['#1b1b1b', '#d9cfae', 'TEXAS'], OK: ['#efe7cf', '#17402a', 'OKLAHOMA'], LA: ['#e9e2c6', '#6f1a16', 'LOUISIANA'], AR: ['#20305e', '#dcd6c2', 'ARKANSAS'], MO: ['#f0ead8', '#4a1713', 'MISSOURI'], KS: ['#e8d36a', '#1d2342', 'KANSAS'], IA: ['#eee8d6', '#2a2a2a', 'IOWA'] };
export const PLATE_STATES = Object.keys(COL);
// Returns [u0,v0,scaleU,scaleV] for a plate string such as "TX 587-956".
export function plateSlot(plate, year) {
  atlas(); const key = plate + '|' + year; let s = slots.get(key); if (s) { s.t = ++tick; return s.uv; }
  let i = slots.size; if (i >= 64) { let old, k0; for (const [k, v] of slots) if (!old || v.t < old.t) { old = v; k0 = k; } slots.delete(k0); i = old.i; }
  const x = (i % 8) * 128, y = 512 + (i / 8 | 0) * 64, [st, ...rest] = plate.split(' '), c = COL[st] || COL.TX; cx.save(); cx.fillStyle = c[1]; cx.fillRect(x, y, 128, 64); cx.strokeStyle = c[0]; cx.lineWidth = 2; cx.strokeRect(x + 3, y + 3, 122, 58); txt(cx, rest.join(' ') || plate, x + 64, y + 28, '900 32px Arial Narrow,Arial,sans-serif', c[0], 112); txt(cx, c[2] + ' ' + year, x + 64, y + 51, '700 12px Arial,sans-serif', c[0], 112); cx.restore(); tex.needsUpdate = true;
  const uv = [x / W + .001, 1 - (y + 64) / W + .001, 128 / W - .002, 64 / W - .002]; slots.set(key, { i, uv, t: ++tick }); return uv;
}
