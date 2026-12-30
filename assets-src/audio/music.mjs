// Plays the score offline: composer, sampler, stereo mix, plate reverb. The tail of the last bar is folded onto the first, so a piece loops without a seam.
import { PIECES, STINGERS } from './lib/music/pieces.js';
import { chords, melody, midi } from './lib/music/theory.js';
import { h, kit, raw, recipes, SR, zones } from './book.mjs';

const NONE = [];
const bank = new Map();
const sample = (name, v) => { const k = name + '#' + v; let b = bank.get(k); if (!b) bank.set(k, b = h.norm(raw(name, v), .92)); return b; };

function compile(name) {
  const d = PIECES[name], secs = {};
  for (const [k, s] of Object.entries(d.sections)) {
    const beats = s.beats || d.beats, ch = chords(s.ch, beats), mel = s.mel ? melody(s.mel, beats) : null;
    if (mel && mel.length !== ch.length) throw new Error(`${name} ${k}: ${mel.length} bars of tune over ${ch.length} of chords`);
    secs[k] = { ch, mel, beats };
  }
  return { ...d, name, secs };
}

/** Bars of notes, as the browser player wrote them. The same seed gives the same notes at every intensity where the piece allows it. */
class Composer {
  constructor(name, seed) { this.p = compile(name); this.r = kit.rng(name + seed); this.idx = 0; this.barN = 0; this.mem = {}; this.passes = {}; this.total = 0; }
  next(I) {
    const p = this.p, sec = p.form[this.idx], S = p.secs[sec], n = S.ch.length, ev = [], bar = this.barN, sw = p.swing || 0, r = this.r;
    const follow = () => bar + 1 < n ? S.ch[bar + 1][0].c : p.secs[p.form[this.idx + 1 < p.form.length ? this.idx + 1 : p.loop || 0]].ch[0][0].c;
    const w = t => { const f = t - Math.floor(t); return Math.abs(f - .5) < .02 && sw ? t + (sw > .5 ? sw - .5 : sw * .5) : t; };
    const b = {
      sec, idx: this.idx, bar, nbars: n, beats: S.beats, chords: S.ch[bar], next: follow(), mel: S.mel ? S.mel[bar] : NONE, r, I, mem: this.mem, pass: this.passes[sec] || 0, total: this.total,
      on: (inst, t, m, d, v, o) => ev.push({ k: inst, t: Math.max(0, w(t) + (r() - .5) * .014), m: Math.round(m), d: Math.max(.05, d), v, o: o || NONE }),
      dr: (k, t, v, tr) => ev.push({ k: 'drm_' + k, t: Math.max(0, w(t) + (r() - .5) * .008), m: 0, d: 1, v, o: NONE, tr }),
    };
    p.bar(b); this.total++;
    if (++this.barN >= n) { this.barN = 0; this.passes[sec] = b.pass + 1; this.idx++; if (this.idx >= p.form.length) { this.idx = p.loop || 0; this.mem = {}; } }
    return { beats: S.beats, ev, idx: b.idx };
  }
}

function zoneFor(k, m, r) {
  if (k.startsWith('drm_')) { const n = recipes[k]?.[0]; return n ? { name: k, v: Math.floor(r() * n), midi: 0 } : null; }
  const z = zones[k]; if (!z) return null;
  const top = z[0] + 3 * Math.floor((z[1] - z[0]) / 3), mz = Math.max(z[0], Math.min(top, z[0] + 3 * Math.round((m - z[0]) / 3)));
  return { name: 'ins_' + k + '_' + mz, v: 0, midi: mz, rel: /piano|guitar|dobro|bass|banjo/.test(k) ? .16 : /organ|strings/.test(k) ? .2 : .09 };
}

/** One note into a stereo pair and the reverb send. Four-point interpolation keeps transposed samples clean. */
function note(L, R, S, e, z, t, d, gain, pan, send) {
  const src = sample(z.name, z.v), drum = z.name.startsWith('drm_'), base = Math.pow(2, ((drum ? e.tr || 0 : e.m - z.midi)) / 12), o = e.o, v = Math.min(1.2, e.v) * gain;
  const att = o.att ? Math.min(o.att, d * .7) : 0, rel = o.rel || z.rel || .1, life = src.length / SR / base, hold = drum ? life : Math.max(.03, Math.min(d, life - .13)), glide = o.sl ? Math.min(.09, d * .4) : 0;
  const start = Math.round(t * SR), n = Math.min(Math.ceil((hold + (drum ? 0 : rel * 1.6)) * SR), L.length - start), th = (pan + 1) * Math.PI / 4, gl = Math.cos(th) * 1.2, gr = Math.sin(th) * 1.2, kr = Math.exp(-3 / (rel * SR));
  let p = 0, env = 1;
  for (let i = 0; i < n; i++) {
    const q = i / SR, j = p | 0; if (j + 2 >= src.length) break;
    const f = p - j, a = src[j - 1] || 0, b = src[j], c = src[j + 1], g = src[j + 2];
    let x = b + .5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - g + f * (3 * (b - c) + g - a)));
    if (att && q < att) x *= q / att;
    if (!drum && q > hold) { env *= kr; x *= env; }
    x *= v; L[start + i] += x * gl; R[start + i] += x * gr; S[start + i] += x * send;
    p += glide && q < glide ? base * Math.pow(2, o.sl / 12 * (1 - q / glide)) : base;
  }
}

function fft(re, im, inv) {
  const n = re.length;
  for (let i = 1, j = 0; i < n; i++) { let b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { let t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
  for (let len = 2; len <= n; len <<= 1) {
    const half = len >> 1, ang = (inv ? 2 : -2) * Math.PI / len;
    for (let k = 0; k < half; k++) {
      const c = Math.cos(ang * k), s = Math.sin(ang * k);
      for (let i = k; i < n; i += len) { const j = i + half, x = re[j] * c - im[j] * s, y = re[j] * s + im[j] * c; re[j] = re[i] - x; im[j] = im[i] - y; re[i] += x; im[i] += y; }
    }
  }
  if (inv) for (let i = 0; i < n; i++) { re[i] /= n; im[i] /= n; }
}

/** Adds dry convolved with ir to out. */
export function convolve(out, dry, ir, gain) {
  let N = 1; while (N < ir.length * 2) N <<= 1; const B = N - ir.length, Hr = new Float64Array(N), Hi = new Float64Array(N); Hr.set(ir); fft(Hr, Hi, false);
  for (let o = 0; o < dry.length; o += B) {
    const re = new Float64Array(N), im = new Float64Array(N); re.set(dry.subarray(o, Math.min(dry.length, o + B))); fft(re, im, false);
    for (let i = 0; i < N; i++) { const a = re[i] * Hr[i] - im[i] * Hi[i]; im[i] = re[i] * Hi[i] + im[i] * Hr[i]; re[i] = a; }
    fft(re, im, true); const m = Math.min(N, out.length - o); for (let i = 0; i < m; i++) out[o + i] += re[i] * gain;
  }
}

function finish(L, R, S, room) {
  let e = 0; const irs = [0, 1].map(v => { const b = raw('ir_plate', v); let s = 0; for (const x of b) s += x * x; const k = 1 / Math.sqrt(s); return b.map(x => x * k); });
  if (room > 0) { convolve(L, S, irs[0], .5); convolve(R, S, irs[1], .5); }
  h.hp(L, 32); h.hp(R, 32);
  // Slow levelling and a soft ceiling, together on both sides
  for (let i = 0; i < L.length; i++) { const v = Math.max(Math.abs(L[i]), Math.abs(R[i])); e += (v - e) * (v > e ? .004 : .00003); const g = 1 / Math.max(1, Math.pow(e / .5, .45)); L[i] *= g; R[i] *= g; }
}

/** name, how fierce (0 to 1), roughly how long at most. Returns { L, R, seconds, bar } ready to loop. */
export function renderPiece(name, intensity = .5, maxSeconds = 80) {
  const p = PIECES[name], comp = new Composer(name, 1), spb = 60 / p.bpm, bars = [], first = p.loop || 0; let beats = 0, prev = -1;
  // Skip the introduction with the composer running, then take whole sections up to the limit
  for (let i = 0; i < 2000; i++) {
    const b = comp.next(intensity); if (b.idx < first) continue;
    if (bars.length && b.idx < prev) break;
    if (b.idx !== prev && prev >= 0 && beats * spb + .5 > maxSeconds) break;
    prev = b.idx; bars.push(b); beats += b.beats;
  }
  const len = Math.round(beats * spb * SR), tail = SR * 6, L = h.z(len / SR + 6), R = h.z(len / SR + 6), S = h.z(len / SR + 6), room = p.room ?? .4, r = kit.rng('play:' + name);
  let t = 0;
  for (const b of bars) { for (const e of b.ev) { const z = zoneFor(e.k, e.m, r); if (!z) continue; const m = p.mix[e.k.startsWith('drm_') ? 'drums' : e.k] || [.8, 0, .18]; note(L, R, S, e, z, t + e.t * spb, e.d * spb, m[0] * .5, m[1], m[2] * room * .9); } t += b.beats * spb; }
  finish(L, R, S, room);
  const fold = a => { const o = a.slice(0, len); for (let i = 0; i < tail && len + i < a.length; i++) o[i] += a[len + i]; return o; };
  return { L: fold(L), R: fold(R), seconds: len / SR, bar: p.beats * spb };
}

export function renderStinger(name) {
  const s = STINGERS[name], k = 60 / s.bpm, r = kit.rng('sting:' + name), mix = { fiddle: .6, banjo: .8, strings: .5, trombone: .6, mute: .4, whistle: .35, cello: .8, tuba: .9 };
  let end = 1; for (const [, b, , d] of s.n) end = Math.max(end, (b + d) * k); end += 2.4;
  const L = h.z(end), R = h.z(end), S = h.z(end); let i = 0;
  for (const [inst, b, nn, d, v, o] of s.n) { const m = midi(nn), z = zoneFor(inst, m, r); note(L, R, S, { m, v, o: o || NONE }, z, b * k, d * k, (mix[inst] ?? .8) * .7, ((i++ % 5) - 2) * .16, .25); }
  for (const [n, b, v] of s.d) { const z = zoneFor('drm_' + n, 0, r); note(L, R, S, { m: 0, v, o: NONE }, z, b * k, 1, .6, 0, .2); }
  finish(L, R, S, 1); h.fade(L, 0, .8); h.fade(R, 0, .8);
  return { L, R, seconds: end };
}
export { PIECES, STINGERS };
