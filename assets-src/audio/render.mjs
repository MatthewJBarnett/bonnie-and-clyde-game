// Renders every sound of the game to unreal/BonnieClyde/SourceArt/audio and writes manifest.json, which Content/Python/bc/audio.py imports.
//   node assets-src/audio/render.mjs              everything
//   node assets-src/audio/render.mjs gun_ step_   only names that start with one of these (the manifest keeps the rest)
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { Worker, isMainThread, parentPort, workerData } from 'node:worker_threads';
import { engineTypes, h, isLoop, kit, raw, recipes, SR } from './book.mjs';
import { playback, SHAPES } from './catalog.mjs';
import { RECORDS, SPEECH, STATIONS, VOICES } from './radio.mjs';
import { loudest, peak, readWav, rms, writeWav } from './wav.mjs';

const here = path.dirname(fileURLToPath(import.meta.url)), OUT = path.resolve(here, '../../unreal/BonnieClyde/SourceArt/audio'), OWN = path.join(here, 'recordings');
// Engine names as the vehicles module reports them -> recipe
const ENGINES = { tee: 't4', four: 'a4', six: 'i6', v8: 'v8', eight: 'i8', twin: 'twin', tractor: 'johnny', truck: 'truck' };
// Adaptive pieces are rendered twice, bar for bar the same length: held back and all out. The game crossfades between them.
const TWICE = { chase: [.2, 1], shootout: [.2, 1], tension: [.2, .9] };

function jobs() {
  const list = [];
  for (const name in recipes) {
    if (/^(ins|drm|ir|eng)_/.test(name)) continue;
    list.push(/^amb_/.test(name) ? { id: name, kind: 'bed', cost: 6 } : { id: name, kind: 'sound', cost: recipes[name][0] * .3 });
  }
  for (const [id, type] of Object.entries(ENGINES)) for (let i = 0; i < 4; i++) for (const on of ['on', 'off']) list.push({ id: `eng_${id}_${i}_${on}`, kind: 'engine', from: `eng_${type}_${i}_${on}`, cost: 1 });
  for (const id in SPEECH) list.push({ id, kind: 'speech', cost: 2 });
  for (const id in RECORDS) list.push({ id, kind: 'record', loop: RECORDS[id], cost: 1 });
  for (const id of ['finale', 'sorrow', 'romance', 'explore', 'town', 'blues', 'church', 'newsreel']) list.push({ id: 'mus_' + id, kind: 'music', piece: id, power: .5, cost: 40 });
  for (const [id, [lo, hi]] of Object.entries(TWICE)) { list.push({ id: `mus_${id}_lo`, kind: 'music', piece: id, power: lo, cost: 40 }); list.push({ id: `mus_${id}_hi`, kind: 'music', piece: id, power: hi, cost: 40 }); }
  for (const id of ['passed', 'failed', 'discovery', 'chapter', 'busted', 'star', 'evaded']) list.push({ id: 'sting_' + id, kind: 'sting', piece: id, cost: 3 });
  // Recorded lines of dialogue are made ready by voices.mjs and are not part of the bank.
  return list;
}

/** Levels: loops by their average, single sounds by their loudest twentieth of a second, both sides together, never over -0.5 dB. */
function level(ch, target, loop) {
  const now = Math.max(...ch.map(c => loop ? rms(c) : loudest(c))), top = Math.max(...ch.map(peak)), k = Math.min(target / Math.max(now, 1e-6), .944 / Math.max(top, 1e-6));
  for (const c of ch) for (let i = 0; i < c.length; i++) c[i] *= k;
}

/** Different takes one after another, crossfaded, and closed into one long loop. */
function chain(name, takes) {
  const x = Math.round(.9 * SR), parts = takes.map(v => h.hp(raw(name, v), 24)), step = parts[0].length - x, o = new Float32Array(step * parts.length);
  parts.forEach((p, i) => { const g = 1 / (rms(p) * 12); for (let j = 0; j < p.length; j++) { const e = j < x ? Math.sqrt(j / x) : j >= step ? Math.sqrt((p.length - j) / x) : 1; o[(i * step + j) % o.length] += p[j] * e * g; } });
  return o;
}

async function render(job) {
  const own = path.join(OWN, job.id + '.wav'), out = { id: job.id, files: [], loop: false, seconds: 0, stereo: false };
  const put = (ch, i, n) => { const f = n > 1 ? `${job.id}_${i}.wav` : `${job.id}.wav`; writeWav(path.join(OUT, f), ch); out.files.push(f); out.seconds = Math.max(out.seconds, ch[0].length / SR); out.stereo = ch.length > 1; };
  if (job.kind === 'record') {
    // Played by ElevenLabs for contributor 2, not by our sampler. recordings/<id>.wav when it has been changed here (tools of the branch `voices`, folder music), else what art-audio has brought.
    const have = path.join(OUT, job.id + '.wav'), w = readWav(fs.existsSync(own) ? own : have); if (w.rate !== SR) throw new Error(job.id + ' must be 48 kHz, 16 bit');
    out.loop = job.loop;
    if (fs.existsSync(own)) { level(w.channels, .105, true); put(w.channels, 0, 1); } else { out.files.push(job.id + '.wav'); out.seconds = w.channels[0].length / SR; out.stereo = w.channels.length > 1; }
    return out;
  }
  if (fs.existsSync(own)) { const w = readWav(own); if (w.rate !== SR) throw new Error(own + ' must be 48 kHz, 16 bit'); if (job.kind === 'speech') [out.voice, out.caption] = SPEECH[job.id]; out.loop = isLoop(job.id); put(w.channels, 0, 1); return out; }
  if (job.kind === 'sound') {
    const n = recipes[job.id][0]; out.loop = isLoop(job.id);
    for (let v = 0; v < n; v++) { const b = raw(job.id, v); if (!out.loop) h.hp(b, 22); level([b], out.loop ? .16 : .3, out.loop); put([b], v, n); }
  } else if (job.kind === 'bed') {
    const a = chain(job.id, [0, 1]), b = chain(job.id, [2, 3]), L = a.map((x, i) => x + b[i] * .22), R = b.map((x, i) => x + a[i] * .22);
    out.loop = true; level([L, R], .11, true); put([L, R], 0, 1);
  } else if (job.kind === 'engine') { const b = raw(job.from, 0); out.loop = true; level([b], .17, true); put([b], 0, 1); }
  else if (job.kind === 'speech') {
    const { speak, onAir } = await import('./speech.mjs'), [voice, text] = SPEECH[job.id]; const b = onAir(speak(job.id, text, VOICES[voice]), kit.rng('air:' + job.id));
    out.caption = text; out.voice = voice; level([b], .24, false); put([b], 0, 1);
  } else {
    const M = await import('./music.mjs'), m = job.kind === 'music' ? M.renderPiece(job.piece, job.power, 64) : M.renderStinger(job.piece);
    out.loop = job.kind === 'music'; if (m.bar) out.bar = m.bar; level([m.L, m.R], out.loop ? .105 : .22, out.loop); put([m.L, m.R], 0, 1);
  }
  return out;
}

if (!isMainThread) {
  for (const job of workerData) { try { parentPort.postMessage(await render(job)); } catch (e) { parentPort.postMessage({ id: job.id, error: e.stack }); } }
} else {
  const want = process.argv.slice(2), all = jobs(), list = all.filter(j => !want.length || want.some(w => j.id.startsWith(w))).sort((a, b) => b.cost - a.cost);
  const N = 3, lanes = Array.from({ length: N }, () => ({ cost: 0, jobs: [] }));
  for (const j of list) { const l = lanes.reduce((a, b) => b.cost < a.cost ? b : a); l.jobs.push(j); l.cost += j.cost; }
  const file = path.join(OUT, 'manifest.json'), done = new Map(); let failed = 0;
  if (want.length && fs.existsSync(file)) for (const s of JSON.parse(fs.readFileSync(file)).sounds) done.set(s.id, s);
  await Promise.all(lanes.filter(l => l.jobs.length).map(l => new Promise((ok, bad) => {
    const w = new Worker(fileURLToPath(import.meta.url), { workerData: l.jobs });
    w.on('message', m => { if (m.error) { failed++; console.error(m.id, m.error); } else done.set(m.id, m); }); w.on('error', bad); w.on('exit', ok);
  })));
  const known = new Set(all.map(j => j.id)), round = x => Math.round(x * 1e4) / 1e4;
  const sounds = [...done.values()].filter(s => known.has(s.id)).sort((a, b) => a.id < b.id ? -1 : 1).map(s => ({ ...s, seconds: round(s.seconds), ...(s.bar ? { bar: round(s.bar) } : {}), ...playback(s.id) }));
  const engines = Object.entries(ENGINES).map(([id, t]) => ({ id, rpm: engineTypes[t].rpm }));
  // Anything on disk that no recipe makes any more
  const files = new Set(sounds.flatMap(s => s.files)); for (const f of fs.readdirSync(OUT)) if (f.endsWith('.wav') && !files.has(f)) fs.unlinkSync(path.join(OUT, f));
  for (const st of STATIONS) for (const i of st.items) if (!sounds.some(s => s.id === i)) { failed++; console.error('station', st.id, 'plays', i, 'which does not exist'); }
  fs.writeFileSync(file, JSON.stringify({ rate: SR, shapes: SHAPES, engines, stations: STATIONS, sounds }, null, 1) + '\n');
  console.log(`${sounds.length} sounds, ${files.size} files, ${failed} failed`);
  if (failed) process.exitCode = 1;
}
