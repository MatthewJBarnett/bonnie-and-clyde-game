// The most heard short lines of people in the street, for recording: node assets-src/audio/street-lines.mjs
// Writes recordings/street_lines.json: file name, kind of voice (voice-kinds.mjs), text, mood. What is on the list stays on it as long as the game still says it,
// so that nothing is recorded in vain; new lines fill the gaps. Most lines are said by men and women, and need a recording of each.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
import { lineId } from './line-id.mjs'; import { KINDS, kindOf } from './voice-kinds.mjs';
const here = path.dirname(fileURLToPath(import.meta.url)), REC = path.join(here, 'recordings'), OUT = path.join(REC, 'street_lines.json');
const read = n => JSON.parse(fs.readFileSync(path.join(here, '../../unreal/BonnieClyde/Content/Data', n + '.json')));
/** role, event, how many lines, mood */
const PLAN = [['civilian', 'greet', 30, 'calm, friendly'], ['civilian', 'greet_night', 9, 'quiet'], ['clerk', 'greet', 15, 'friendly, at work'], ['clerk', 'greet_night', 3, 'tired, friendly'], ['clerk', 'sale', 7, 'friendly, at work'], ['police', 'greet', 10, 'official, not unfriendly'], ['police', 'greet_night', 3, 'official'],
  ['civilian', 'beg', 9, 'ashamed, low'], ['civilian', 'preach', 9, 'loud, across the street'], ['civilian', 'rain', 6, 'plain'], ['civilian', 'heat', 5, 'worn out'], ['civilian', 'cold', 5, 'shivering'], ['civilian', 'dust', 5, 'coughing, hurried'], ['civilian', 'bye', 4, 'friendly'],
  ['civilian', 'bump', 6, 'surprised'], ['civilian', 'horn', 5, 'annoyed'], ['civilian', 'nearmiss', 8, 'shocked, shouted'], ['civilian', 'gawk', 7, 'alarmed'], ['civilian', 'flee', 9, 'screamed, running'], ['civilian', 'scared_gun', 7, 'afraid'], ['civilian', 'cower', 5, 'whispered, crying'], ['civilian', 'plead', 5, 'afraid'], ['civilian', 'calm', 4, 'shaken'],
  ['police', 'challenge', 6, 'firm'], ['police', 'spotted', 6, 'shouted'], ['police', 'lost', 6, 'out of breath'], ['police', 'search', 6, 'low, careful']];
const MEN = ['man', 'worker', 'old_man', 'man', 'young_man', 'farmer'], WOMEN = ['woman', 'young_woman', 'woman', 'country_woman', 'old_woman'];
/** Who says it, where only some people do. */
const WHO = { man: ['man'], woman: ['woman'], old: ['old_man', 'old_woman'], young: ['young_man', 'young_woman'], farmer: ['farmer'], worker: ['worker'], banker: ['man'], waitress: ['young_woman'], woman_country: ['country_woman'] };
const barks = read('dialogue_barks'), have = new Set(read('voices').map(l => l.id));
const old = new Map((fs.existsSync(OUT) ? JSON.parse(fs.readFileSync(OUT)).lines : []).map(l => [l.file, l])), was = new Set([...old.values()].map(l => l.text));
const lines = []; let turn = 0;
for (const [role, event, most, mood] of PLAN) {
  const groups = new Map();
  // Not what is said in one town, at one time or with a name in it.
  for (const r of barks) if (r.role === role && (r.base || r.event) === event && !(r.when && (r.when.from || r.when.before || r.when.town)))
    for (const text of r.lines) if (!text.includes('{')) { const k = JSON.stringify(r.when || {}); (groups.get(k) || groups.set(k, []).get(k)).push([text, r.when || {}]); }
  // Half of them what everybody says, then every condition in turn.
  const plain = groups.get('{}') || [], some = [...groups].filter(([k]) => k !== '{}').map(([, g]) => g), pool = plain.slice(0, Math.ceil(most / 2));
  for (let i = 0; i < 20; i++) for (const g of some) if (g[i]) pool.push(g[i]);
  pool.push(...plain.slice(Math.ceil(most / 2)));
  const chosen = [...pool.filter(([t]) => was.has(t)), ...pool.filter(([t]) => !was.has(t))].slice(0, most);
  for (const [text, when] of chosen) {
    const kept = [...old.values()].filter(l => l.text === text).map(l => l.kind);
    const kinds = kept.length ? kept : role === 'police' ? [['policeman', 'deputy'][turn % 2]] : event === 'beg' ? ['hobo'] : event === 'preach' ? ['preacher'] : when.who ? WHO[when.who] : [MEN[turn % MEN.length], WOMEN[turn % WOMEN.length]];
    if (!kinds) throw Error('who: ' + when.who); turn++;
    for (const kind of kinds) { const file = lineId(text, kind) + '.wav', l = { file, kind, text, mood, moment: role + ' ' + event }; if (have.has(file.slice(0, -4)) || fs.existsSync(path.join(REC, file))) l.done = true; lines.push(l); }
  }
}
// Which residents belong to which voice. Their own lines are not on the list yet.
const residents = Object.fromEntries(Object.keys(KINDS).map(k => [k, []]));
for (const r of read('residents')) { const k = kindOf({ age: r.age, female: r.gender === 'f', trade: r.preset }); (residents[k] ||= []).push(r.id); }
fs.writeFileSync(OUT, JSON.stringify({ texts: new Set(lines.map(l => l.text)).size, recordings: lines.length, characters: lines.reduce((n, l) => n + l.text.length, 0), kinds: KINDS, residents, lines }, null, 1) + '\n');
const count = {}; for (const l of lines) count[l.kind] = (count[l.kind] || 0) + 1;
console.log(new Set(lines.map(l => l.text)).size, 'lines,', lines.length, 'recordings,', lines.reduce((n, l) => n + l.text.length, 0), 'characters,', lines.filter(l => l.done).length, 'done', JSON.stringify(count));
if (new Set(lines.map(l => l.file)).size !== lines.length) throw Error('a file twice');
