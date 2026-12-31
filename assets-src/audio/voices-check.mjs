// Which lines of the story have no recording, or one of an older wording: node assets-src/audio/voices-check.mjs [all]
// A scene with one such line murmurs from beginning to end, so this should print nothing before an app is made. Reads Content/Data only.
// Words that several people say need a recording for each: vo_<hash>_<cast id>. Of those only the sums are shown, with `all` every one.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
import { lineId, personOf, wordings } from './line-id.mjs';
const DATA = path.join(path.dirname(fileURLToPath(import.meta.url)), '../../unreal/BonnieClyde/Content/Data'), read = n => JSON.parse(fs.readFileSync(path.join(DATA, n + '.json')));
const STREET = path.join(path.dirname(fileURLToPath(import.meta.url)), 'recordings/street_lines.json'), street = fs.existsSync(STREET) ? JSON.parse(fs.readFileSync(STREET)).lines.map(l => l.file.slice(0, -4)) : [];
const SIDE = path.join(path.dirname(fileURLToPath(import.meta.url)), 'recordings/side_lines.json'), side = fs.existsSync(SIDE) ? JSON.parse(fs.readFileSync(SIDE)) : { missions: [] }, jobs = side.missions.flatMap(m => m.lines.map(l => l.file.slice(0, -4)));
const FIFTH = path.join(path.dirname(fileURLToPath(import.meta.url)), 'recordings/fifth_lines.json'), last = fs.existsSync(FIFTH) ? JSON.parse(fs.readFileSync(FIFTH)) : { missions: [] }, later = last.missions.flatMap(m => m.lines.map(l => l.file.slice(0, -4)));
const SIXTH = path.join(path.dirname(fileURLToPath(import.meta.url)), 'recordings/sixth_lines.json'), short = fs.existsSync(SIXTH) ? JSON.parse(fs.readFileSync(SIXTH)) : { missions: [] }, remarks = short.missions.flatMap(m => m.lines.map(l => l.file.slice(0, -4)));
const have = new Map(read('voices').map(l => [l.id, l])), used = new Set(), missing = new Set(), others = new Map(), lines = [];
const walk = (o, at) => {
  if (Array.isArray(o)) return o.forEach((x, i) => walk(x, `${at}/${i}`));
  if (!o || typeof o !== 'object') return;
  for (const [k, v] of Object.entries(o)) if ((k === 'say' || k === 'lines') && Array.isArray(v)) for (const l of v) { if (Array.isArray(l) && typeof l[1] === 'string') for (const w of wordings(l)) lines.push({ ...w, at }); }
  else walk(v, `${at}/${k}`);
};
for (const m of Object.values(read('missions'))) if (m.id.startsWith('st_') || m.id === 'gv_opening' || m.id === 'bk_grapevine') walk(m, m.id);
const speakers = new Map(); for (const l of lines) { const id = lineId(l.text); (speakers.get(id) || speakers.set(id, new Set()).get(id)).add(personOf(l.who)); }
for (const l of lines) {
  const plain = lineId(l.text), own = lineId(l.text, l.who), who = personOf(l.who), entry = have.get(plain);
  if (have.has(own)) { used.add(own); used.add(plain); continue; }
  if (entry && (speakers.get(plain).size === 1 || entry.by === who)) { used.add(plain); continue; }
  if (entry && !entry.by) { missing.add(`${plain}.wav is said by several people, but voices.json does not say whose voice it is: run voices.mjs`); continue; }
  if (entry) { const list = others.get(who) || others.set(who, new Map()).get(who); list.set(`${own}.wav`, l.text); continue; }
  missing.add(`${plain}.wav  ${l.at}  ${l.who}: ${l.text}`);
}
for (const m of missing) console.log(m);
for (const [who, list] of others) { console.log(`${who}: ${list.size} lines of others not recorded in their voice, ${[...list.values()].reduce((n, t) => n + t.length, 0)} characters. Scenes with them murmur when ${who} speaks.`); if (process.argv[2] === 'all') for (const [f, t] of list) console.log(`  ${f}  ${t}`); }
console.log(`${speakers.size} lines of the story, ${missing.size} without a recording, ${[...have.keys()].filter(id => !used.has(id) && !street.includes(id) && !jobs.includes(id) && !later.includes(id) && !remarks.includes(id)).length} recordings no longer said`);
console.log(`${street.length} recordings wanted for the street, ${street.filter(id => have.has(id)).length} there. The others are murmured, that is no fault.`);
console.log(`${jobs.length} recordings wanted for side jobs and meetings, ${jobs.filter(id => have.has(id)).length} there. ${side.released ? 'Released.' : 'Not released yet.'}`);
console.log(`${later.length} recordings wanted from the fifth list, ${later.filter(id => have.has(id)).length} there. ${last.released ? 'Released.' : 'Not released yet.'}`);
console.log(`${remarks.length} recordings wanted from the sixth list, ${remarks.filter(id => have.has(id)).length} there. ${short.released ? 'Released.' : 'Not released yet.'}`);
if (missing.size || others.size) process.exitCode = 1;
