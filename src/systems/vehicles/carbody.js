import { Builder, Glass, S, style, clamp, lerp, smooth, curve } from './builder.js';
import { uvOf } from './atlas.js';
// Parametric four-wheeled automobile. +z forward, +x driver's side. Body is one surface P(s,y): s is z along the side, then zs-1 at the
// end of the rear corner and zs-2 at the centre of the tail. q: 2 = full detail, 1 = mid LOD, 0 = far LOD.
const HP = Math.PI / 2;
export const DEFAULTS = {
  wb: 2.70, zf: 1.33, track: .72, wr: .37, tw: .14, sill: .46, belt: 1.15, top: 1.56, zw: .30, zc: .42, zb: -.35, rake: .03,
  plan: [[.42, .56], [.1, .63], [-.4, .665], [-1.1, .64], [-1.6, .60]], prof: [[.40, .92], [.62, .975], [.95, 1], [1.15, .99], [1.4, .94], [1.6, .885]],
  zs: -1.18, rx: .26, zr: [[.4, -1.46], [.8, -1.60], [1.15, -1.62], [1.6, -1.50]], roof: [[.3, 1.665], [-.2, 1.73], [-.8, 1.735], [-1.5, 1.70]],
  hood: { z: 1.36, w: .275, t: 1.08, n: 2.6, y0: .60, wc: .53, tc: 1.145, nc: 3.4, louvres: 22, ly: [.70, .93] },
  fender: { xi: .40, xo: .875, r: .475, skirt: .10, front: 8, rearEnd: 188 }, board: { y: .33, x0: .60, x1: .865 }, seatY: .74, closed: true, wheel: 'wire', bumper: 'split', spare: 'rear', doors: []
};
const styl = (p, k, d) => p[k] ? (typeof p[k] === 'string' ? S[p[k]] : p[k]) : d;

export function buildCar(spec, q) {
  const p = { ...DEFAULTS, ...spec, hood: { ...DEFAULTS.hood, ...spec.hood }, fender: { ...DEFAULTS.fender, ...spec.fender }, board: spec.board === null ? null : { ...DEFAULTS.board, ...spec.board } };
  const b = new Builder(q), g = new Glass(), hi = q > 1, mid = q > 0, zr0 = p.zf - p.wb;
  const plan = curve(p.plan), prof = curve(p.prof), rearZ = curve(p.zr), roofY = curve(p.roof), H = p.hood;
  const Sb = S.paint, Sl = styl(p, 'sideStyle', S.paint), Sf = styl(p, 'fenderStyle', S.paint2), Sr = styl(p, 'roofStyle', S.paint), Su = styl(p, 'upperStyle', S.paint), Tr = styl(p, 'trim', S.chrome), Se = styl(p, 'seat', S.leather);
  const shift = (z, y) => y > p.belt ? p.rake * (y - p.belt) / (p.top - p.belt) * clamp((z - p.zb) / (p.zw - p.zb), 0, 1.3) : 0;
  const P = (s, y) => {
    if (s >= p.zs) return [plan(s) * prof(y), y, s - shift(s, y)];
    const w = plan(p.zs) * prof(y), t = p.zs - s, zz = rearZ(y);
    if (t <= 1) { const a = t * HP; return [w - p.rx * (1 - Math.cos(a)), y, p.zs - (p.zs - zz) * Math.sin(a)]; }
    const x = (w - p.rx) * (2 - t); return [x, y, zz - (p.tailBulge ?? .025) * (1 - (2 - t) ** 2)];
  };
  const N = (s, y) => { const e = .01, a = P(s + e, y), c = P(s - e, y), d = P(s, y + e), f = P(s, y - e), ux = a[0] - c[0], uy = a[1] - c[1], uz = a[2] - c[2], vx = d[0] - f[0], vy = d[1] - f[1], vz = d[2] - f[2]; let x = uy * vz - uz * vy, y2 = uz * vx - ux * vz, z = ux * vy - uy * vx; const l = Math.hypot(x, y2, z) || 1; const c0 = P(s, y), sg = x * c0[0] + z * (c0[2] - (p.zs + .3)) >= 0 || s >= p.zs && x > 0 ? 1 : -1; return s >= p.zs && x < 0 ? [-x / l, -y2 / l, -z / l] : [x / l * sg, y2 / l * sg, z / l * sg]; };
  const Q = (s, y, d) => { if (!d) return P(s, y); const a = P(s, y), n = N(s, y); return [a[0] + n[0] * d, a[1] + n[1] * d, a[2] + n[2] * d]; };
  const sArr = (s0, s1) => { const out = [s0], st = hi ? .1 : mid ? .35 : .8, ct = hi ? .125 : mid ? .34 : .5, rt = hi ? .2 : .5; let s = s0; while (s > s1 + 1e-4) { let nx, lim; if (s > p.zs + 1e-4) { lim = Math.max(s1, p.zs); nx = s - st; } else if (s > p.zs - 1 + 1e-4) { lim = Math.max(s1, p.zs - 1); nx = s - ct; } else { lim = s1; nx = s - rt; } if (nx < lim + st * .3 && nx > lim) nx = lim; s = Math.max(nx, lim); out.push(s); } return out; };
  const yArr = (y0, y1, n) => Array.from({ length: n + 1 }, (_, i) => lerp(y0, y1, i / n));
  const net = (ss, ys, fn, s, o) => b.grid((u, v) => fn(ss[Math.round(u * (ss.length - 1))], ys[Math.round(v * (ys.length - 1))], Math.round(v * (ys.length - 1))), ss.length - 1, ys.length - 1, s, { ref: [0, p.belt * .8, p.zs + .4], ...o });
  const ny = hi ? 7 : mid ? 3 : 1;

  // ---- side panels -------------------------------------------------------
  const topAt = s => p.deck ? p.deck(s) : p.belt;
  const lower = (s0, s1, y0, part) => { const ss = sArr(s0, s1); b.part = part;
    b.grid((u, v) => { const s = ss[Math.round(u * (ss.length - 1))]; return P(s, lerp(y0, topAt(s), v)); }, ss.length - 1, ny, Sl, { ref: [0, .6, p.zs + .4] });
    if (hi && part) { // door edge returns
      for (const e of [s0, s1]) b.grid((u, v) => Q(e, lerp(y0, topAt(e), u), -.03 * v), 4, 1, Sb, { face: 'none' });
      b.grid((u, v) => Q(lerp(s0, s1, u), y0, -.03 * v), 3, 1, Sb, { face: 'none' });
    }
    if (mid) { const bead = [[-.022, 0], [-.014, .012], [.006, .014], [.016, 0]]; net(ss, [0, 1, 2, 3], (s, _, k) => Q(s, topAt(s) + bead[k][0], bead[k][1]), Sb, {}); if (hi && !p.noStripe) net(ss, [0, 1], (s, y) => Q(s, topAt(s) - .046 + y * .007, .0025), S.accent, {}); }
    b.part = 0; };
  const window_ = (s0, s1, w, part) => { const h0 = s0 - w.f * uS(s0), h1 = s1 + w.b * uS(s1), y0 = p.belt + (w.y0 ?? .03), y1 = p.top - (w.y1 ?? .055), rr = w.r ?? .045; b.part = part;
    const kS = 1 / uS((h0 + h1) / 2), ns = hi ? (Math.abs(h0 - h1) * kS > .8 ? 6 : 4) : 2, nc = hi ? 4 : 1, inn = [], out = [], ds = (h0 - h1), dy = y1 - y0, rs = rr / kS;
    const cx = [[h0 - rs, y0 + rr, 1, -1], [h1 + rs, y0 + rr, -1, -1], [h1 + rs, y1 - rr, -1, 1], [h0 - rs, y1 - rr, 1, 1]], Oc = [[s0, p.belt], [s1, p.belt], [s1, p.top], [s0, p.top]];
    for (let c = 0; c < 4; c++) { const C = cx[c], D = cx[(c + 1) % 4], hor = c % 2 === 0; // corner arc then straight
      for (let k = 0; k <= nc; k++) { const a = k / nc * HP; let ax, ay; if (hor) { ax = Math.cos(a); ay = Math.sin(a); } else { ax = Math.sin(a); ay = Math.cos(a); } inn.push([C[0] + C[2] * ax * rs, C[1] + C[3] * ay * rr]); const t = k / nc, O = Oc[c]; if (hor) out.push(t < .5 ? [O[0], lerp(C[1], O[1], t * 2)] : [lerp(O[0], C[0], t * 2 - 1), O[1]]); else out.push(t < .5 ? [lerp(C[0], O[0], t * 2), O[1]] : [O[0], lerp(O[1], C[1], t * 2 - 1)]); }
      for (let k = 1; k < ns; k++) { const t = k / ns; if (hor) { const x = lerp(C[0], D[0], t); inn.push([x, C[1] + C[3] * rr]); out.push([x, Oc[c][1]]); } else { const y = lerp(C[1], D[1], t); inn.push([C[0] + C[2] * rs, y]); out.push([Oc[c][0], y]); } } }
    inn.push(inn[0]); out.push(out[0]); const n = inn.length - 1, R = hi ? 5 : 1;
    b.grid((u, v) => { const i = Math.round(u * n), k = Math.round(v * R); if (!hi) return Q(lerp(out[i][0], inn[i][0], v), lerp(out[i][1], inn[i][1], v), 0); const t = [0, .55, .86, .9, 1, 1][k], d = [0, 0, 0, .007, .006, -.03][k]; return Q(lerp(out[i][0], inn[i][0], t), lerp(out[i][1], inn[i][1], t), d); }, n, R, Su, { ref: [0, 1.3, p.zs + .5], close: true });
    if (!w.open) { const id = g.add((u, v) => Q(lerp(h0, h1, u), lerp(y0, y1, v), hi ? -.017 : -.004), hi ? 4 : 1, 1, part, [0, 1.3, p.zs + .5]); panes.push({ id, s0: h0, s1: h1, y0, y1, part }); }
    b.part = 0; };
  const uS = s => s >= p.zs ? 1 : s > p.zs - 1 ? 1 / (p.rx * HP) : 1 / Math.max(.1, plan(p.zs) * .9 - p.rx);
  const panes = [], doorInfo = [], gap = hi ? .005 : 0;
  b.sym(side => { g.b.mx = side; let s = p.zw; const ds = p.doors, sil = p.sill;
    ds.forEach((d, i) => { const part = 1 + i * 2 + (side < 0 ? 1 : 0); if (d.z0 < s) lower(s, d.z0, sil, 0); lower(d.z0 - gap, d.z1 + gap, sil + .025, part); s = d.z1;
      if (mid) b.grid((u, v) => P(lerp(d.z0, d.z1, u), sil + .02 * v), 4, 1, Sb, { ref: [0, .6, 0] });
      if (hi) { for (const e of [d.z0, d.z1]) b.grid((u, v) => Q(e + (v - .5) * .05, lerp(sil, p.closed ? p.top : topAt(e), u), -.034), 6, 1, S.dark, { ref: [0, .8, 0] });
        b.part = part; const hz = d.suicide ? d.z0 - .07 : d.z1 + .07, hy = topAt(hz) - .10, a = Q(hz, hy, 0), c = Q(hz, hy, .04), dz = d.suicide ? -.10 : .10; b.rod([a, c], .008, Tr); b.rod([[c[0], hy, hz - dz * .25], [c[0] + .004, hy, hz + dz]], .009, Tr);
        const zh = d.suicide ? d.z1 + .004 : d.z0 - .004; for (const y of [sil + .13, topAt(zh) - .13]) { const h = Q(zh, y, .008); b.cyl(h[0], h[1], h[2], .011, .011, .055, Sb, null, 8); }
        // inner trim panel, window crank and handle
        b.grid((u, v) => Q(lerp(d.z0 - .03, d.z1 + .03, u), lerp(sil + .06, topAt(d.z0) - .03, v), -.032), 4, 3, Se, { ref: [2, .8, (d.z0 + d.z1) / 2] }); const ic = Q((d.z0 + d.z1) / 2, topAt(0) - .2, -.05); b.rod([ic, [ic[0], ic[1] + .07, ic[2] + .03]], .006, S.nickel); b.part = 0; }
      const hz = d.suicide ? d.z1 : d.z0, h = P(hz, sil + .3); doorInfo[part - 1] = { part, x: h[0] * side, z: hz, sign: (d.suicide ? 1 : -1) * side, max: 1.12, cz: (d.z0 + d.z1) / 2, sx: side, cx: P((d.z0 + d.z1) / 2, .9)[0] * side }; });
    lower(s, p.zs - 2, sil, 0);
    if (p.closed) (p.cells || []).forEach(c => { if (c.rear) return; const part = c.door != null && !p.sideCurtain ? 1 + c.door * 2 + (side < 0 ? 1 : 0) : 0; if (c.win) window_(c.s0, c.s1, c.win, part); else if (!c.open) { b.part = part; net(sArr(c.s0, c.s1), yArr(p.belt, p.top, hi ? 4 : 1), P, c.style ? S[c.style] : Su); b.part = 0; } });
    if (hi && p.closed && !p.noDrip) net(sArr(p.zw, p.zs - 2), [0, 1, 2], (s, _, k) => Q(s, p.top + [-.012, 0, .012][k], [0, .016, 0][k]), Su, {});
  });
  g.b.mx = 1;
  if (p.closed) for (const c of p.cells || []) if (c.rear) { const w0 = c.s0, w1 = 2 * (p.zs - 2) - c.s0; if (c.win) window_(w0, w1, c.win, 0); }

  // ---- roof ---------------------------------------------------------------
  const RN = p.roofN || 2.5, zF = p.zw;
  const R = (s, v, d = 0) => { const E = P(s, p.top), a = v * HP, ch = Math.cos(a) ** (2 / RN), sh = Math.sin(a) ** (2 / RN), z = s >= p.zs ? E[2] : p.zs + (E[2] - p.zs) * ch, front = smooth((zF - .0 - s) / .22); return [E[0] * ch, p.top + (roofY(z) - p.top) * sh * (s > zF - .22 ? .78 + .22 * front : 1) + d, z + (s >= p.zs ? 0 : 0)]; };
  if (p.closed) { const nv = hi ? 10 : mid ? 5 : 3, ss = sArr(zF, p.zs - 2), vis = p.overhang ?? .05, pl = p.zs + .2;
    b.sym(() => { b.grid((u, v) => R(ss[Math.round(u * (ss.length - 1))], v), ss.length - 1, nv, Sr, { ref: [0, 1, p.zs + .5] });
      if (mid) { b.grid((u, v) => { const r = R(zF, v); return [r[0], r[1] - .03 * Math.sin(u * Math.PI / 2) * 1, r[2] + vis * Math.sin(u * Math.PI / 2)]; }, 3, nv, Sr, { ref: [0, 1, 0] }); }
      b.grid((u, v) => { const r = R(zF, v); return [r[0], lerp(r[1] - .03, p.top - .05, u), r[2] + (mid ? vis * .75 : 0) * (1 - u)]; }, 1, nv, Su, { ref: [0, 1.5, -2] });
      if (hi && p.roofInsert) { const a = zF - .3; const si = sArr(a, p.zs + .02); b.grid((u, v) => R(si[Math.round(u * (si.length - 1))], lerp(.4, 1, v), .004), si.length - 1, 6, S.canvasBlk, { ref: [0, 1, 0] }); }
      if (hi && p.bows) for (let i = 0; i <= p.bows; i++) { const z = lerp(zF - .06, p.zs, i / p.bows); b.grid((u, v) => { const r = R(z + (u - .5) * .05, v, .008 * Math.sin(u * Math.PI)); return r; }, 2, nv, Sr, { ref: [0, 1, 0] }); }
    });
    if (hi) b.grid((u, v) => { const x = lerp(-1, 1, u), a = Math.abs(x), E = P(zF, p.top); return [x * E[0] * .98, p.top - .055, lerp(E[2], E[2] + .02, v)]; }, 2, 1, Su, { face: 'none' });
  }
  // Rear deck for roadsters and coupes: closes the body between the two beltlines behind the seats.
  if (p.deckFrom != null) { const ss = sArr(p.deckFrom, p.zs - 2), nv = hi ? 8 : 3; b.sym(() => { b.grid((u, v) => { const s = ss[Math.round(u * (ss.length - 1))], y = topAt(s), E = P(s, y), a = v * HP, ch = Math.cos(a) ** .8, sh = Math.sin(a) ** .8; return [E[0] * ch, y + .055 * sh, s >= p.zs ? E[2] : p.zs + (E[2] - p.zs) * ch]; }, ss.length - 1, nv, Sb, { ref: [0, .4, p.zs] }); });
    if (hi && p.rumble) { const zA = p.deckFrom - .16, zB = p.zs - .12; for (const z of [zA, zB]) b.bar([[-.40, topAt(z) + .053, z], [0, topAt(z) + .062, z], [.40, topAt(z) + .053, z]], .008, .004, S.dark); b.sym(() => b.rod([[.40, topAt(zA) + .054, zA], [.40, topAt(zB) + .054, zB]], .004, S.dark)); b.rod([[0, topAt(zB) + .06, zB + .04], [0, topAt(zB) + .1, zB + .02], [0, topAt(zB) + .09, zB - .05]], .008, Tr); } }

  // ---- cowl and hood ------------------------------------------------------
  const wAt = prof(.9), sec = (z) => { const base = { w: plan(p.zw) * wAt, y1: p.belt + .005, n: 9, y0: p.sill }, cw = { w: H.wc, y1: H.tc, n: H.nc, y0: p.sill + .01 }, rd = { w: H.w, y1: H.t, n: H.n, y0: H.y0 }; const mix = (A, B, t) => ({ w: lerp(A.w, B.w, t), y1: lerp(A.y1, B.y1, t), n: lerp(A.n, B.n, t), y0: lerp(A.y0, B.y0, t) }); if (z > p.zc) { const t = (z - p.zc) / (H.z - p.zc); const m = mix(cw, rd, t); m.w += (H.belly ?? .03) * Math.sin(t * Math.PI) ; return m; } return mix(base, cw, smooth((z - p.zw) / (p.zc - p.zw)) ** .8); };
  const HB = (z, a) => { const s = sec(z), A = a * HP; const e = 2 / s.n; return [s.w * Math.cos(A) ** e, s.y0 + (s.y1 - s.y0) * Math.sin(A) ** e, z]; };
  const hoodAtY = (z, y) => { const s = sec(z), t = clamp((y - s.y0) / (s.y1 - s.y0), 0, 1); return s.w * Math.cos(Math.asin(t ** (s.n / 2))) ** (2 / s.n); };
  const na = hi ? 14 : mid ? 7 : 4, aMap = v => v < .35 ? v * v / .35 * .5 + v * .5 : v;
  b.sym(side => {
    if (!p.noHood) {
      b.grid((u, v) => HB(lerp(p.zw + (hi ? .0 : 0), p.zc, u), aMap(v)), hi ? 4 : 1, na, Sb, { ref: [0, .6, p.zc] }); b.part = 6;
      b.grid((u, v) => HB(lerp(p.zc + gap, H.z - .005, u), aMap(v)), hi ? 8 : 2, na, p.hoodStyle ? S[p.hoodStyle] : Sb, { ref: [0, .6, (p.zc + H.z) / 2] });
      if (hi) { const L = H.louvres, z0 = p.zc + .10, z1 = H.z - .10; for (let i = 0; i < L; i++) { const z = lerp(z0, z1, L > 1 ? i / (L - 1) : .5), w = (z1 - z0) / Math.max(1, L - 1) * .62, tilt = H.lslant || 0; b.grid((u, v) => { const y = lerp(H.ly[0], H.ly[1], u), zz = z + (v - .5) * w + (u - .5) * tilt; return [hoodAtY(zz, y) + .011 * Math.sin(Math.PI * clamp(v * 1.05, 0, 1)) * (u > .02 && u < .98 ? 1 : .15) + .001, y, zz]; }, 4, 3, p.hoodStyle ? S[p.hoodStyle] : Sb, { ref: [0, .8, z] }); }
        b.rod([HB(p.zc + .02, 1).map((x, i) => i === 1 ? x + .002 : x), HB(H.z - .02, 1).map((x, i) => i === 1 ? x + .002 : x)], .006, Tr); for (const z of [p.zc + .16, H.z - .16]) { const y = H.ly[0] - .06; b.rod([[hoodAtY(z, y) + .005, y - .02, z], [hoodAtY(z, y) + .02, y, z], [hoodAtY(z, y) + .005, y + .035, z]], .006, Tr); } }
      b.part = 0;
      b.grid((u, v) => { const z = lerp(p.zw, H.z, u), h = HB(z, 0); return [lerp(h[0] - .004, Math.min(h[0] + .02, .40), v), lerp(h[1] + .015, p.sill - .13, v), z]; }, hi ? 6 : 2, 2, Sf, { ref: [0, .5, 1] });
      if (hi) { b.grid((u, v) => { const r = HB(p.zc + (u - .5) * .03, aMap(v)), k = 1 + .012 * Math.sin(u * Math.PI); return [r[0] * k, r[1] + .006 * Math.sin(u * Math.PI), r[2]]; }, 2, na, Sb, { ref: [0, .7, p.zc] });
        if (p.cowlLamps !== false) { const z = p.zc - .06, y = p.belt - .10, x = HB(z, .3)[0]; b.rod([[x - .02, y - .02, z], [x + .05, y, z]], .009, Tr); b.lathe([[0, -.05], [.02, -.045], [.032, -.01], [.034, .02], [.03, .024]], x + .06, y + .01, z, Tr, [HP, 0, 0], 12); b.lathe([[.03, .022], [.018, .032], [0, .036]], x + .06, y + .01, z, S.lens, [HP, 0, 0], 12); } }
    }
  });

  b.sym(() => b.grid((u, v) => { const y = lerp(p.sill, p.belt, v), x1 = P(p.zw, y)[0]; return [lerp(Math.min(hoodAtY(p.zw, y), x1) - .01, x1, u), y, p.zw]; }, 1, hi ? 8 : 3, Sb, { ref: [0, .8, p.zw - 1] }));

  // ---- windshield -----------------------------------------------------------
  const wsW = plan(p.zw) * prof(p.belt) - .035, wsT = p.closed ? plan(p.zw) * prof(p.top) - .045 : wsW - .015, wy0 = p.belt + .025, wy1 = p.closed ? p.top - .05 : p.wsTop ?? 1.47, wz = y => p.zw - .012 - p.rake * (y - p.belt) / (p.top - p.belt);
  const wsPt = (x, y, d = 0) => [x * lerp(wsW, wsT, (y - wy0) / (wy1 - wy0)), y, wz(y) + d + (p.veeScreen || 0) * (1 - Math.abs(x))];
  { const parts = p.splitScreen ? [[-1, -.02], [.02, 1]] : [[-1, 1]]; for (const [a, c] of parts) { const id = g.add((u, v) => wsPt(lerp(a, c, u), lerp(wy0, wy1, v)), hi ? 5 : 1, hi ? 2 : 1, 0, [0, 1.3, -2]); panes.push({ id, ws: true }); }
    if (mid) { const F = p.closed ? Su : Tr, r = p.closed ? .02 : .014; b.sym(() => b.rod([wsPt(1, wy0 - .02), wsPt(1, wy1 + (p.closed ? .02 : 0))], r, F)); b.rod([wsPt(-1, wy0 - .012), wsPt(1, wy0 - .012)], r, F); b.rod([wsPt(-1, wy1 + .006), wsPt(1, wy1 + .006)], r, F); if (p.splitScreen) b.rod([wsPt(0, wy0), wsPt(0, wy1)], .012, F); if (p.barScreen) b.rod([wsPt(-1, p.barScreen), wsPt(1, p.barScreen)], .009, F); }
    if (hi) { const x = .42, tp = wsPt(x, wy1 - .012, .018); b.rod([tp, wsPt(x - .30, wy0 + .09, .016)], .005, S.nickel); b.rod([wsPt(x - .42, wy0 + .20, .014), wsPt(x - .2, wy0 + .03, .014)], .005, S.rubber);
      b.rod([[P(p.zw - .02, p.belt)[0] - .005, p.belt + .06, p.zw - .02], [P(p.zw, p.belt)[0] + .12, p.belt + .13, p.zw + .03]], .006, Tr); b.lathe([[0, -.012], [.045, -.008], [.055, .004]], P(p.zw, p.belt)[0] + .13, p.belt + .16, p.zw + .03, Tr, [-HP, 0, 0], 14); b.lathe([[0, .002], [.052, .003]], P(p.zw, p.belt)[0] + .13, p.belt + .16, p.zw + .024, S.mirror, [-HP, 0, 0], 14); }
    if (p.visor) b.grid((u, v) => { const E = P(p.zw, p.top); return [lerp(-1, 1, u) * E[0] * .98, p.top + .035 - .055 * v, E[2] + .02 + .17 * v]; }, 4, 2, S.black, { ref: [0, 0, 0] }); }

  // ---- radiator grille --------------------------------------------------------
  const G = { half: [[0, .56], [.16, .585], [.235, .66], [.262, .80], [.268, .95], [.22, 1.055], [.10, 1.10], [0, 1.108]], z: H.z, depth: .075, rim: .032, bars: 20, barStyle: S.nickel, shell: S.paint, vee: .015, rake: 0, ...p.grille };
  if (!p.noHood) { const gs = v => typeof v === 'string' ? S[v] : v, half = G.half, yA = half[0][1], yB = half[half.length - 1][1], ym = (yA + yB) / 2, hw = Math.max(...half.map(h => h[0])), out = [], sh = gs(G.shell), nn = hi ? 28 : mid ? 14 : 8;
    const CR = (t) => { const n = half.length - 1, f = clamp(t, 0, 1) * n, i = Math.min(n - 1, Math.floor(f)), k = f - i, a = half[Math.max(0, i - 1)], c = half[i], d = half[i + 1], e = half[Math.min(n, i + 2)]; const cr = j => .5 * (2 * c[j] + (d[j] - a[j]) * k + (2 * a[j] - 5 * c[j] + 4 * d[j] - e[j]) * k * k + (3 * c[j] - a[j] - 3 * d[j] + e[j]) * k * k * k); return [Math.max(0, cr(0)), cr(1)]; };
    for (let i = 0; i <= nn; i++) out.push(CR(i / nn));
    const zf = (x, y) => G.z + G.depth + G.vee * (1 - Math.abs(x) / hw) - G.rake * (y - yA) / (yB - yA), fx = 1 - G.rim / hw, fy = 1 - G.rim / ((yB - yA) / 2), I = ([x, y], k = 1) => [x * lerp(1, fx, k), ym + (y - ym) * lerp(1, fy, k)];
    b.sym(() => b.grid((u, v) => { const o = out[Math.round(u * nn)], k = Math.round(v * 5); if (k === 0) return [Math.min(o[0], 9), o[1], G.z - .02 - (G.rake ? G.rake * (o[1] - yA) / (yB - yA) : 0)]; if (k === 1) { return [o[0], o[1], zf(o[0], o[1]) - .02]; } if (k === 2) { const i = I(o, .25); return [i[0], i[1], zf(i[0], i[1])]; } const i = I(o, k === 3 ? .8 : 1); return [i[0], i[1], zf(i[0], i[1]) - (k === 5 ? .035 : 0)]; }, nn, 5, sh, { ref: [0, ym, G.z - .3] }));
    b.sym(() => b.grid((u, v) => { const o = I(out[Math.round(u * nn)]); return [o[0] * v, o[1], zf(0, o[1]) - .036 - G.vee]; }, nn, 1, S.dark, { ref: [0, ym, 0] }));
    const yr = x => { let lo = 9, hi2 = -9; for (let i = 0; i < nn; i++) { const a = I(out[i]), c = I(out[i + 1]); if ((a[0] - x) * (c[0] - x) <= 0 && a[0] !== c[0]) { const y = lerp(a[1], c[1], (x - a[0]) / (c[0] - a[0])); lo = Math.min(lo, y); hi2 = Math.max(hi2, y); } } return [lo, hi2]; };
    if (mid && G.bars) { const nb = hi ? G.bars : G.bars >> 1, wI = hw * fx; for (let i = 0; i < nb; i++) { const x = lerp(-wI, wI, (i + .5) / nb), [lo, h2] = yr(Math.abs(x)); if (h2 <= lo) continue; const a = [x, lo, zf(x, lo) - .012], c = [x, h2, zf(x, h2) - .012], w = hi ? .0035 : .006; b.grid((u, v) => { const k = Math.round(u * 2), y = lerp(lo, h2, v); return [x + (k - 1) * w, y, zf(x, y) - .012 - (k === 1 ? 0 : .012)]; }, 2, 1, gs(G.barStyle), { ref: [0, ym, G.z - .5] }); } }
    if (hi && G.hbars) for (let i = 1; i <= G.hbars; i++) { const y = lerp(yA, yB, i / (G.hbars + 1)); let w = 0; for (let k = 0; k < nn; k++) { const a = I(out[k]), c = I(out[k + 1]); if ((a[1] - y) * (c[1] - y) <= 0 && a[1] !== c[1]) w = lerp(a[0], c[0], (y - a[1]) / (c[1] - a[1])); } b.bar([[-w, y, zf(w, y) - .012], [0, y, zf(0, y) - .012], [w, y, zf(w, y) - .012]], .004, .004, gs(G.barStyle)); }
    if (hi) { const yt = yB + .004, zt = zf(0, yB) - .045; if (G.cap !== false) { b.lathe([[0, .05], [.012, .048], [.03, .03], [.036, .012], [.03, 0], [.02, -.02]], 0, yt, zt, Tr, null, 14); if (G.mascot) { b.rod([[0, yt + .04, zt + .03], [0, yt + .075, zt - .01], [0, yt + .09, zt - .07]], .008, Tr); b.sym(() => b.quad([.004, yt + .05, zt + .02], [.004, yt + .085, zt - .02], [.05, yt + .13, zt - .11], [.035, yt + .08, zt - .07], Tr, null, { face: 'none' })); } }
      if (G.badge != null) { const y = G.badgeY ?? yB - .045, z = zf(0, y) + .004; b.quad([-.035, y - .022, z], [.035, y - .022, z], [.035, y + .022, z], [-.035, y + .022, z], S.decal, uvOf(G.badge), { ref: [0, y, 0] }); } } }

  // ---- fenders, boards, aprons ----------------------------------------------
  const F = p.fender, rad = Math.PI / 180;
  const fpath = (zc, front) => { const r = p.fR && !front ? p.fR : F.r, yc = p.wr + (F.lift || 0), A = (deg, k = 1, dz = 0) => [zc + Math.cos(deg * rad) * r * k + dz, yc + Math.sin(deg * rad) * r * k], bY = p.board ? p.board.y + .01 : p.wr; const o = [];
    if (front) { for (let a = F.front; a <= 100; a += (100 - F.front) / 5) o.push(A(a, 1 + (F.flare || 0) * smooth((30 - a) / 30))); if (F.cycle) { o.push(A(130), A(158)); } else { const e = A(100), zE = p.boardF ?? zc - r - .22, d = bY - e[1]; for (const [t, k] of [[.22, .09], [.42, .30], [.62, .58], [.80, .82], [.92, .955], [1, 1]]) o.push([lerp(e[0], zE, t), e[1] + d * k]); } }
    else { const s = A(70), zS = p.boardR ?? zc + r + .02; if (F.cycle) o.push(A(20), A(45)); else for (const [t, k] of [[0, 0], [.2, .10], [.42, .34], [.66, .70]]) o.push([lerp(zS, s[0], t), lerp(bY, s[1], k)]); const end = F.rearEnd; for (let a = 78; a <= end; a += (end - 78) / 5) o.push(A(a, 1 + (F.flareR || 0) * smooth((a - 140) / 40))); }
    return o; };
  const fender = (zc, front) => { const pts = fpath(zc, front), cz = curveP(pts), n = hi ? 26 : mid ? 12 : 6, sk = F.skirt, xi = front ? F.xi : (F.xiR ?? .56), xo = F.xo, x0 = front ? (F.x0 ?? .30) : xi - .02, cr = F.crown ?? 1; const secP = [[x0, front ? -.19 : -.10], [lerp(x0, xi, .8), -.055 * cr], [lerp(xi, xo, .25), -.008 * cr], [lerp(xi, xo, .5), .006 * cr], [lerp(xi, xo, .72), -.006 * cr], [lerp(xi, xo, .90), -.04 * cr], [xo, -.095 * cr], [xo + .004, -.095 * cr - sk * .5], [xo - .002, -.095 * cr - sk], [xo - .018, -.095 * cr - sk - .004]]; const sp = hi ? secP : mid ? [0, 1, 3, 5, 6, 8].map(i => secP[i]) : [0, 3, 6, 8].map(i => secP[i]);
    b.sym(() => b.grid((u, v) => { const [z, y, nz, ny2] = cz(u), k = Math.round(v * (sp.length - 1)); const tip = front ? smooth(u / .16) : smooth((1 - u) / .14), end = F.cycle ? 1 : front ? smooth((1 - u) / .28) : smooth(u / .24); const e = lerp(.12, 1, end) * lerp(.35, 1, tip); let [x, d] = sp[k]; const cxx = (xi + xo) / 2; x = x > cxx ? lerp(cxx, x, lerp(.72, 1, tip)) : x; if (!front && k === 0) d *= 1; d *= e; return [x, y + ny2 * d, z + nz * d]; }, n, sp.length - 1, Sf, { ref: [cxm(xi, xo), zc && p.wr, zc] }));
    if (hi) b.sym(() => { const bead = []; for (let i = 0; i <= 12; i++) { const [z, y, nz, ny2] = cz(.06 + .88 * i / 12); const u = .06 + .88 * i / 12, end = F.cycle ? 1 : front ? smooth((1 - u) / .28) : smooth(u / .24), tip = front ? smooth(u / .16) : smooth((1 - u) / .14), e = lerp(.12, 1, end) * lerp(.35, 1, tip), d = (-.095 * cr - sk) * e; bead.push([lerp((xi + xo) / 2, xo, lerp(.72, 1, tip)) - .004, y + ny2 * d, z + nz * d]); } b.rod(bead, .008, Sf, 5); }); };
  if (!p.noFenders) { if (!p.noFrontFender) fender(p.zf, true); fender(zr0, false);
    if (p.board) { const zA = (p.boardF ?? p.zf - F.r - .22) + .02, zB = (p.boardR ?? zr0 + F.r + .02) - .02, B = p.board, L = zA - zB, w = B.x1 - B.x0; b.sym(() => { b.box((B.x0 + B.x1) / 2, B.y, (zA + zB) / 2, w, .032, L, Sf); if (mid) { b.box((B.x0 + B.x1) / 2, B.y + .018, (zA + zB) / 2, w - .03, .006, L - .02, S.rubber); if (hi) { for (let i = 0; i < 7; i++) b.box(lerp(B.x0 + .04, B.x1 - .035, i / 6), B.y + .023, (zA + zB) / 2, .010, .006, L - .03, S.rubber); b.box(B.x1 + .002, B.y + .006, (zA + zB) / 2, .008, .026, L, Tr); } }
        b.grid((u, v) => [lerp(B.x0 + .01, plan(lerp(zA, zB, u)) * prof(p.sill) - .005, v), lerp(B.y, p.sill + .01, v), lerp(zA, zB, u)], hi ? 5 : 1, 2, Sf, { ref: [0, .4, 0] }); }); } }

  // ---- chassis --------------------------------------------------------------
  { const zA = H.z + .16, zB = p.frameEnd ?? rearZ(p.sill) - .12, fy = p.sill - .06; b.sym(() => b.box(.36, fy, (zA + zB) / 2, .055, .11, zA - zB, S.iron)); b.box(0, p.sill - .012, (p.zc + zB) / 2 + .05, plan(-.4) * 1.75, .015, p.zc - zB - .25, S.floor);
    if (mid) { for (const z of [p.zf, zr0]) { b.rod([[-p.track + .05, p.wr - .01, z], [-.3, p.wr - (z === p.zf ? .07 : 0), z], [.3, p.wr - (z === p.zf ? .07 : 0), z], [p.track - .05, p.wr - .01, z]], z === p.zf ? .025 : .035, S.iron); b.bar([[-.60, p.wr + .04, z + .06], [0, fy + .04, z + .06], [.60, p.wr + .04, z + .06]], .05, .035, S.iron); } b.sphere(0, p.wr, zr0, .13, S.iron, [1, 1, .8]); b.box(0, .40, H.z - .55, .42, .34, .75, S.iron);
      b.rod([[-.30, .30, .9], [-.42, .28, .4], [-.42, .28, zr0 + .5], [-.30, .33, zr0 + .1], [-.44, .27, zB - .02]], .024, S.rust); if (hi) { b.lathe([[0, -.28], [.07, -.26], [.075, .26], [0, .28]], -.42, .28, -.15, S.rust, [HP, 0, 0], 10); b.sym(() => b.rod([[.52, p.wr + .30, p.zf - .04], [.52, p.wr + .02, p.zf - .02]], .02, S.iron)); } if (!p.noTank) b.soft(0, fy + .02, zB + .12, .78, .20, .26, .07, Sf); } }
  const exhaust = p.exhaust || [-.44, .27, (p.frameEnd ?? rearZ(p.sill) - .12) - .05];

  // ---- lamps ---------------------------------------------------------------
  const HL = { x: .36, y: .845, z: H.z + .10, r: .105, bar: true, style: Tr, ...p.lamp }, lampS = typeof HL.style === 'string' ? S[HL.style] : HL.style;
  b.sym(() => { const R0 = HL.r, dp = HL.depth ?? 1.35; if (mid) { b.lathe([[0, -R0 * dp], [R0 * .35, -R0 * dp * .95], [R0 * .72, -R0 * dp * .68], [R0 * .95, -R0 * dp * .28], [R0, 0]], HL.x, HL.y, HL.z, lampS, [HP, 0, 0]); b.lathe([[R0, -.012], [R0 * 1.09, -.004], [R0 * 1.09, .014], [R0 * .94, .02]], HL.x, HL.y, HL.z, Tr, [HP, 0, 0]); } b.lathe([[R0 * 1.0, .006], [R0 * .75, .02], [R0 * .4, .03], [0, .034]], HL.x, HL.y, HL.z, S.lens, [HP, 0, 0]);
    if (mid) { if (HL.bar) b.rod([[HL.x, HL.y - R0, HL.z - .05], [HL.x - .02, HL.y - R0 - .10, HL.z - .07], [.40, HL.y - R0 - .22, HL.z - .10]], .013, HL.bar === 'paint' ? Sf : Tr); } });
  if (mid && HL.bar && !HL.noTie) b.bar([[-HL.x, HL.y - HL.r - .02, HL.z - .06], [0, HL.y - HL.r - .055, HL.z - .045], [HL.x, HL.y - HL.r - .02, HL.z - .06]], .016, .026, Tr);
  if (hi && p.horn !== false) { const x = p.hornX ?? .20, y = HL.y - HL.r - .09, z = HL.z + .02; b.lathe([[.012, -.20], [.014, -.08], [.026, -.02], [.058, .03], [.064, .034]], x, y, z, Tr, [HP, 0, 0], 14); b.sphere(x, y, z - .20, .042, S.black); if (p.twinHorn) { b.lathe([[.012, -.20], [.014, -.08], [.026, -.02], [.058, .03], [.064, .034]], -x, y, z, Tr, [HP, 0, 0], 14); b.sphere(-x, y, z - .20, .042, S.black); } }
  const TL = { x: .62, y: .72, z: rearZ(.72) - .04, r: .045, both: true, ...p.tail };
  b.sym(side => { if (!TL.both && side < 0) return; if (mid) { b.rod([[TL.x - .14, TL.y - .12, TL.z + .10], [TL.x - .02, TL.y - .04, TL.z + .05], [TL.x, TL.y, TL.z + .01]], .010, Tr); b.lathe([[0, -.07], [TL.r * .7, -.055], [TL.r * 1.1, -.01], [TL.r * 1.15, .006]], TL.x, TL.y, TL.z, Tr, [-HP, 0, 0], 14); } b.lathe([[TL.r * 1.05, .002], [TL.r * .6, .014], [0, .018]], TL.x, TL.y, TL.z, S.tail, [-HP, 0, 0], hi ? 14 : 6); });

  // ---- bumpers, plates, spare -----------------------------------------------
  const BZ = p.bumperZ ?? Math.max(H.z + G.depth + .22, p.zf + F.r * (1 + (F.flare || 0)) + .07), RZ = p.bumperRZ ?? rearZ(p.sill) - (p.spare === 'rear' ? .40 : .24), by = p.bumperY ?? .46, bump = (z, dir) => { const w = p.bumperW ?? .80, c = p.bumper, E = -dir; const pts = (dy, dip) => [[-w, by + dy, z + E * .13], [-w * .82, by + dy, z + E * .04], [-w * .45, by + dy, z + E * .008], [0, by + dy + dip, z], [w * .45, by + dy, z + E * .008], [w * .82, by + dy, z + E * .04], [w, by + dy, z + E * .13]];
    if (c === 'split') { b.bar(pts(0, -.045), .014, .062, Tr); if (hi) b.bar(pts(0, -.045).map(q2 => [q2[0] * .995, q2[1], q2[2] + dir * .006]), .006, .012, S.black); } else if (c === 'double') { b.bar(pts(.045, 0), .014, .045, Tr); b.bar(pts(-.045, 0), .014, .045, Tr); if (hi) for (const x of [-.32, .32]) b.box(x, by, z, .03, .15, .03, Tr); } else if (c === 'single') b.bar(pts(0, 0), .014, .07, Tr); else if (c === 'heavy') b.bar(pts(0, 0), .05, .13, S.iron);
    if (mid) b.sym(() => b.rod([[.36, by, z + E * .02], [.36, by - .02, z + E * .16], [.36, p.sill - .06, z + E * .34]], .016, S.iron)); };
  if (p.bumper) { bump(BZ, 1); if (p.rearBumper !== false) bump(RZ, -1); }
  if (mid) { const pl = (x, y, z, dir) => { const w = .165, h = .078, k = dir; b.quad([x - w * k, y - h, z], [x + w * k, y - h, z], [x + w * k, y + h, z], [x - w * k, y + h, z], S.plate, [0, 0, 1, 1], { ref: [x, y, z - dir] }); if (hi) b.box(x, y, z - dir * .006, w * 2 + .012, h * 2 + .012, .006, S.black); };
    const pf = p.plateF || [p.bumper ? .0 : .0, by + .085, BZ - .012]; pl(pf[0], pf[1], pf[2], 1); const pr = p.plateR || [TL.x - .06, TL.y - .125, TL.z - .012]; pl(pr[0], pr[1], pr[2], -1); }
  const wheels = [{ x: p.track, y: p.wr, z: p.zf, front: true, side: 1 }, { x: -p.track, y: p.wr, z: p.zf, front: true, side: -1 }, { x: p.track, y: p.wr, z: zr0, side: 1 }, { x: -p.track, y: p.wr, z: zr0, side: -1 }], spares = [];
  if (p.spare === 'rear') { const zz = p.spareZ ?? Math.min(rearZ(.8), rearZ(.6)) - .14, yy = p.spareY ?? .74; spares.push({ x: 0, y: yy, z: zz, rx: p.spareTilt ?? .06, rear: true }); if (mid) { b.cyl(0, yy, zz + .05, .06, .06, .16, S.iron, [HP, 0, 0]); if (p.spareCover) { const R0 = p.wr + .012; b.lathe([[0, .075], [R0 * .55, .08], [R0 * .92, .07], [R0, .03], [R0, -.06]], 0, yy, zz - .01, Sf, [-HP, 0, 0]); } } }
  if (p.spare === 'side' || p.spare === 'side1') { for (const sd of p.spare === 'side' ? [1, -1] : [1]) { spares.push({ x: sd * (F.xo - .15), y: p.sideY ?? .66, z: p.zf - F.r - .13, side: sd }); if (hi) b.torus(sd * (F.xo - .15), p.sideY ?? .66, p.zf - F.r - .13, .11, .012, Tr, [0, HP, 0], 16, 5); } }
  if (hi && p.trunkRack) { const z = rearZ(.7) - .30, y = .56; b.soft(0, y + .24, z, 1.02, .42, .42, .05, S.black); b.sym(() => { b.rod([[.5, y, z + .25], [.5, y, z - .25]], .014, Tr); b.bar([[.30, y + .46, z], [.30, y + .46, z]].map((q2, i) => [q2[0] - .012 + i * .024, q2[1], q2[2]]), .44, .008, S.leatherTan); }); b.rod([[-.5, y, z - .25], [.5, y, z - .25]], .014, Tr); }

  // ---- interior ------------------------------------------------------------
  const seats = [], sy = p.seatY, xd = p.driverX ?? .30, sf = p.seatF ?? p.zw - .78; let steer = null;
  const bench = (x0, x1, z, y, pl = 6, backH = .52) => { if (!mid) return; const path = [[z + .46, y - .30], [z + .50, y - .06], [z + .45, y + .005], [z + .25, y + .02], [z + .05, y - .02], [z - .01, y + .06], [z - .06, y + backH * .55], [z - .11, y + backH - .04], [z - .15, y + backH], [z - .20, y + backH - .05], [z - .19, y - .3]]; const n = hi ? pl * 4 : 2, m = path.length - 1; b.grid((u, v) => { const k = Math.round(v * m), e = path[k], f = hi && k > 1 && k < m - 1 ? .010 * Math.abs(Math.sin(u * pl * Math.PI)) - .010 + (.012 * Math.min(1, u * 12, (1 - u) * 12)) : 0; return [lerp(x0, x1, u), e[1] + f * .8, e[0] + f * .5]; }, n, m, Se, { ref: [(x0 + x1) / 2, y - .1, z - .08] }); for (const x of [x0, x1]) { b.box(x, y - .16, z + .16, .012, .30, .60, Se); b.box(x, y + backH * .45, z - .12, .012, backH * .95, .13, Se); } };
  if (!p.noInterior) { const wi = plan(sf) * prof(sy) - .07; bench(-wi, wi, sf, sy, 7, p.backH ?? .52); seats.push([xd, sy, sf + .20], [-xd, sy, sf + .20]);
    for (const z of p.rearSeats || []) { const wr = Math.min(plan(z), plan(z - .1)) * prof(sy) - .09; bench(-wr, wr, z, sy + .01, 7, p.backH ?? .5); seats.push([xd, sy + .01, z + .20], [-xd, sy + .01, z + .20]); }
    if (hi) { // dash and controls
      const zd = p.zw - .09, w = plan(p.zw) * prof(1) - .03; b.grid((u, v) => [lerp(-w, w, u), lerp(p.belt - .19, p.belt + .012, v), zd - .04 * Math.cos(v * Math.PI * .5) - .02 + .10 * v * v * v], 4, 5, S.dash, { ref: [0, 1, 2] }); b.quad([.17, p.belt - .135, zd - .064], [-.17, p.belt - .135, zd - .064], [-.17, p.belt - .035, zd - .058], [.17, p.belt - .035, zd - .058], S.decal, uvOf('gauges'), { ref: [0, 1, 2] });
      const wy = p.wheelY ?? sy + .29, wzz = sf + .555, tilt = p.wheelTilt ?? .62, ax = [0, Math.sin(tilt + .25), -Math.cos(tilt + .25)]; const rot = [HP - 0 - (HP - (tilt + .25)), 0, 0]; b.rod([[xd, wy - ax[1] * .02, wzz - ax[2] * .02], [xd, .52, wzz + .02 + (wy - .52) * Math.cos(tilt + .25) / Math.sin(tilt + .25)]], .017, S.bake);
      b.part = 5; const nrm = [0, ax[1], ax[2]], up = [0, ax[2] * -1, ax[1]]; b.torus(xd, wy, wzz, p.wheelR ?? .205, .012, S.bake, [-(tilt + .25), 0, 0], 28, 6); const spoke = a => { const c = Math.cos(a) * .2, d = Math.sin(a) * .2; return [xd + c, wy + up[1] * d - nrm[1] * 0, wzz + up[2] * d]; }; for (const a of [.35, Math.PI - .35, -HP + .5, -HP - .5]) b.rod([[xd, wy - nrm[1] * .02, wzz - nrm[2] * .02], spoke(a)], .007, S.bake); b.cyl(xd, wy - nrm[1] * .012, wzz - nrm[2] * .012, .034, .028, .03, S.bake, [HP - (tilt + .25) , 0, 0].map((x, i) => i === 0 ? -(HP - (tilt + .25)) + 0 : x), 12); b.part = 0; steer = { x: xd, y: wy, z: wzz, ax: nrm };
      b.rod([[0, .5, sf + .62], [.02, .82, sf + .58], [.02, .93, sf + .52]], .009, S.nickel); b.sphere(.02, .94, sf + .515, .022, S.bake); b.rod([[-.10, .5, sf + .60], [-.10, .80, sf + .56]], .009, S.nickel); for (const x of [.38, .28, .18]) b.box(x, .56, p.zc - .10, .055, .075, .015, S.rubber, [-.5, 0, 0]); } }
  if (!hi) steer = null;
  // folded top behind the seats of open cars
  if (p.foldedTop) { const z = p.foldedTop, w = plan(z) - .02; if (mid) { b.grid((u, v) => { const a = v * Math.PI * 2, x = lerp(-w, w, u), e = Math.sin(Math.min(1, (1 - Math.abs(2 * u - 1)) * 8) * HP), r = .085 * (.75 + .25 * e) + .006 * Math.sin(v * 25); return [x, topAt(z) + .085 + Math.sin(a) * r * .95, z - .02 + Math.cos(a) * r * 1.5]; }, hi ? 14 : 4, hi ? 14 : 6, styl(p, 'topStyle', S.canvas), { ref: [0, topAt(z) + .085, z - .02] }); b.sym(() => b.rod([[w + .005, topAt(z) - .02, z + .25], [w + .008, topAt(z) + .10, z - .05]], .012, S.nickel)); } }
  if (!p.closed && mid) { const ss = sArr(p.zw - .02, p.deckFrom ?? p.zs - 2); b.sym(() => b.rod(ss.filter((_, i) => i % 2 === 0 || i === ss.length - 1).map(s => { const a = Q(s, topAt(s), -.012); a[1] += .006; return a; }), .018, Se, 7)); }

  const lv = p.hood; const H0 = { P, Q, plan, prof, rearZ, p, R, panes, hi, mid, steer, seats, exhaust, topAt, hoodAtY };
  p.extra?.(b, g, H0);
  for (const w of p.extraWheels || []) wheels.push(w);
  const zMax = Math.max(p.bumper ? BZ + .02 : G.z + .15, p.zf + p.wr), zMin = Math.min(p.bumper && p.rearBumper !== false ? RZ - .02 : rearZ(.8) - .1, p.minZ ?? 9);
  return { b, g, wheels, spares, doors: doorInfo, seats, steer, exhaust, headlights: [[HL.x, HL.y, HL.z], [-HL.x, HL.y, HL.z]], tails: TL.both ? [[TL.x, TL.y, TL.z], [-TL.x, TL.y, TL.z]] : [[TL.x, TL.y, TL.z]], hood: { x: -.0, y: H.tc, z: (p.zc + H.z) / 2, z1: H.z, z0: p.zc }, dims: { zMax, zMin, half: F.xo + .01, top: p.height ?? (p.closed ? roofY(-.5) : 1.5), belt: p.belt, sill: p.sill }, wheelType: p.wheel, wr: p.wr, tw: p.tw, panes };
}
const cxm = (a, b) => (a + b) / 2;
// Arc-parameterised path in (z,y) returning [z,y,normalZ,normalY] with normal pointing away from the wheel.
function curveP(pts) { const n = pts.length - 1, L = [0]; for (let i = 1; i <= n; i++) L.push(L[i - 1] + Math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1])); const fz = curve(pts.map((q, i) => [L[i], q[0]])), fy = curve(pts.map((q, i) => [L[i], q[1]])), T = L[n]; return u => { const s = u * T, e = .01, z = fz(s), y = fy(s), dz = fz(s + e) - fz(s - e), dy = fy(s + e) - fy(s - e), l = Math.hypot(dz, dy) || 1; return [z, y, dy / l, -dz / l]; }; }
