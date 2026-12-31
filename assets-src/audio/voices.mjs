// The recorded lines of the story, made ready for the game: even in loudness, the radio through a radio, 32 kHz.
//   node assets-src/audio/voices.mjs [folder with the vo_*.wav] [folder to write to]
// Reads recordings/vo_*.wav (branch `voices`; never in git on main), recordings/story_lines.json, street_lines.json, side_lines.json and fifth_lines.json. Writes
//   unreal/BonnieClyde/SourceArt/audio/voices/vo_*.wav and voices.json   for Content/Python/bc/audio.py (not in git, goes with the art)
//   unreal/BonnieClyde/Content/Data/voices.json                          length and loudness of each line, for every machine of a game, also one without sound
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { h, kit } from './book.mjs';
import { personOf } from './line-id.mjs';
import { onAir } from './speech.mjs';
import { peak, readWav, writeWav } from './wav.mjs';

const here = path.dirname(fileURLToPath(import.meta.url)), GAME = path.resolve(here, '../../unreal/BonnieClyde');
const IN = path.resolve(process.argv[2] || path.join(here, 'recordings')), OUT = path.resolve(process.argv[3] || path.join(GAME, 'SourceArt/audio/voices'));
// The takes hold nothing above 16 kHz, so a third of the samples can go.
const IN_RATE = 48000, RATE = 32000;
/** Values of loudness a second, for mouths. BCVoiceLines.h has the same number. */
const LEVELS = 25;
const TARGET = 10 ** (-19 / 20), TOP = .89;
/** Heard through a loudspeaker of the time. */
const RADIO = new Set(['Radio announcer', 'Newsreel']);

// Two up, three down, with a low-pass at 15.4 kHz in between
const HALF = 72, FIR = (() => {
  const f = new Float64Array(HALF * 2 + 1), c = 15400 / 96000; let sum = 0;
  for (let i = -HALF; i <= HALF; i++) { const x = i ? Math.sin(2 * Math.PI * c * i) / (Math.PI * i) : 2 * c; f[i + HALF] = x * (.42 + .5 * Math.cos(Math.PI * i / HALF) + .08 * Math.cos(2 * Math.PI * i / HALF)); sum += f[i + HALF]; }
  return f.map(x => x * 2 / sum);
})();
function resample(a) {
  const o = new Float32Array(Math.floor(a.length * 2 / 3));
  for (let i = 0; i < o.length; i++) {
    const at = i * 3; let s = 0;
    for (let k = Math.ceil((at - HALF) / 2), end = Math.floor((at + HALF) / 2); k <= end; k++) if (k >= 0 && k < a.length) s += a[k] * FIR[at - k * 2 + HALF];
    o[i] = s;
  }
  return o;
}

/** Loudness in steps of a hundredth of a second. */
function steps(a, rate, per) { const n = Math.round(rate / per), o = []; for (let i = 0; i < a.length; i += n) { let s = 0, e = Math.min(a.length, i + n); for (let k = i; k < e; k++) s += a[k] * a[k]; o.push(Math.sqrt(s / (e - i))); } return o; }

const lines = JSON.parse(fs.readFileSync(path.join(here, 'recordings/story_lines.json'))).missions.flatMap(m => m.lines), known = new Map(lines.map(l => [l.file.slice(0, -4), l]));
// People in the street: vo_<hash>_<kind>, from street-lines.mjs. They may be missing one by one: whoever has no recording murmurs.
const STREET = path.join(here, 'recordings/street_lines.json'), street = new Set();
if (fs.existsSync(STREET)) for (const l of JSON.parse(fs.readFileSync(STREET)).lines) { const id = l.file.slice(0, -4); known.set(id, l); street.add(id); }
// Side jobs and meetings, from side-lines.mjs. Not missed until they are released.
const SIDE = path.join(here, 'recordings/side_lines.json'), side = fs.existsSync(SIDE) ? JSON.parse(fs.readFileSync(SIDE)) : { missions: [] };
for (const l of side.missions.flatMap(m => m.lines)) if (!known.has(l.file.slice(0, -4))) { known.set(l.file.slice(0, -4), l); if (!side.released) street.add(l.file.slice(0, -4)); }
// What was written after the last recording, from fifth-lines.mjs. The same rule.
const FIFTH = path.join(here, 'recordings/fifth_lines.json'), fifth = fs.existsSync(FIFTH) ? JSON.parse(fs.readFileSync(FIFTH)) : { missions: [] };
for (const l of fifth.missions.flatMap(m => m.lines)) if (!known.has(l.file.slice(0, -4))) { known.set(l.file.slice(0, -4), l); if (!fifth.released || l.kind) street.add(l.file.slice(0, -4)); }
// Cries when a car is taken or somebody is robbed, docs/voices-40.md.
const CRIES = path.join(here, 'recordings/cries_lines.json');
if (fs.existsSync(CRIES)) for (const l of JSON.parse(fs.readFileSync(CRIES)).lines) if (!known.has(l.file.slice(0, -4))) { known.set(l.file.slice(0, -4), l); street.add(l.file.slice(0, -4)); }
// Without a single take only the table of the game is brought up to date.
const TAKES = fs.existsSync(IN) && fs.readdirSync(IN).some(f => /^vo_.*\.wav$/.test(f));
if (TAKES) fs.mkdirSync(OUT, { recursive: true });
const list = [], missing = [], strange = [];
let raw = 0;
for (const [id, line] of [...known].sort((a, b) => a[0] < b[0] ? -1 : 1)) {
  const file = path.join(IN, id + '.wav');
  if (!fs.existsSync(file)) { if (!street.has(id)) missing.push(id); continue; }
  const w = readWav(file); raw += fs.statSync(file).size;
  if (w.rate !== IN_RATE || w.channels.length !== 1) throw new Error(file + ' must be 48 kHz, 16 bit, mono');
  let a = w.channels[0];
  h.hp(a, 55);
  const radio = RADIO.has(line.who);
  if (radio) a = onAir(a, kit.rng('air:' + id));
  // A breath of silence at both ends; the pause between two people belongs to the game
  const fine = steps(a, IN_RATE, 100), loud = Math.max(...fine), first = fine.findIndex(v => v > loud * .02), last = fine.findLastIndex(v => v > loud * .012);
  if (first < 0 || loud < .01) { strange.push(id + ' is silent'); continue; }
  a = a.slice(Math.max(0, first * 480 - 1440), Math.min(a.length, (last + 1) * 480 + 3360));
  for (let i = 0; i < 240; i++) { a[i] *= i / 240; a[a.length - 1 - i] *= i / 240; }
  // Loudness of the spoken parts. A whisper stays a little softer than a shout.
  const spoken = steps(a, IN_RATE, 100).filter(v => v > .01), level = Math.sqrt(spoken.reduce((s, v) => s + v * v, 0) / Math.max(1, spoken.length));
  const gain = Math.min((TARGET / level) ** .8, TOP / peak(a));
  for (let i = 0; i < a.length; i++) a[i] *= gain;
  const b = resample(a), mouth = steps(b, RATE, LEVELS), full = [...mouth].sort((x, y) => x - y)[Math.floor(mouth.length * .93)] || 1;
  writeWav(path.join(OUT, id + '.wav'), [b], RATE);
  const seconds = Math.round(b.length / RATE * 1000) / 1000;
  if (seconds > 12 || seconds < .4) strange.push(`${id} takes ${seconds} s`);
  // One letter for each value, from '0' (shut) to 'o' (as loud as this line gets)
  list.push({ id, seconds, levels: mouth.map(v => String.fromCharCode(48 + Math.round(63 * Math.min(1, v / full) ** .8))).join('') });
}
if (TAKES) for (const f of fs.readdirSync(OUT)) if (f.endsWith('.wav') && !known.has(f.slice(0, -4))) fs.unlinkSync(path.join(OUT, f));
if (TAKES) {
  const listed = path.join(OUT, 'voices.json'), before = fs.existsSync(listed) ? JSON.parse(fs.readFileSync(listed)).lines : [], now = new Map(before.filter(l => known.has(l.id) && fs.existsSync(path.join(OUT, l.id + '.wav'))).map(l => [l.id, l]));
  for (const { id, seconds } of list) now.set(id, { id, seconds, over: !!known.get(id).over, ...(known.get(id).kind && { street: true }) });
  fs.writeFileSync(listed, JSON.stringify({ rate: RATE, lines: [...now.values()].sort((a, b) => a.id < b.id ? -1 : 1) }, null, 1) + '\n');
}
// What others have rendered stays: this computer may hold only some of the takes. `by`: whose voice a file without a name in it is. Other people say the same words, if not in the story then in a side job.
const TABLE = path.join(GAME, 'Content/Data/voices.json'), table = new Map(JSON.parse(fs.readFileSync(TABLE)).filter(l => known.has(l.id)).map(l => [l.id, l]));
for (const l of list) table.set(l.id, l);
for (const l of table.values()) { delete l.by; const line = known.get(l.id); if (/^vo_[0-9a-f]{8}$/.test(l.id)) l.by = personOf(line.who); }
fs.writeFileSync(TABLE, '[\n' + [...table.values()].sort((a, b) => a.id < b.id ? -1 : 1).map(l => JSON.stringify(l)).join(',\n') + '\n]\n');
const size = list.reduce((n, l) => n + fs.statSync(path.join(OUT, l.id + '.wav')).size, 0);
console.log(`${list.length} lines, ${(list.reduce((n, l) => n + l.seconds, 0) / 60).toFixed(1)} minutes, ${(raw / 1e6).toFixed(0)} MB -> ${(size / 1e6).toFixed(0)} MB, ${missing.length} not recorded`);
for (const s of [...missing.slice(0, 10).map(m => 'missing ' + m), ...strange]) console.log(s);
if (missing.length || strange.length) process.exitCode = 1;
