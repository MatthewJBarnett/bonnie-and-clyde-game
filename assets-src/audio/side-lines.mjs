// The fourth list for recording: side jobs, banks and meetings, whole ones only. node assets-src/audio/side-lines.mjs
// Writes recordings/side_lines.json in the form of story_lines.json. `released` stays false until the coordinator says so in RELEASED below: nobody records before.
// `file` comes from the exact text of the game. `read` is there when the voice should be given other words than the screen shows: numbers and short forms spoken out.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
import { CAST, lineId, personOf, wordings } from './line-id.mjs'; import { sheetOf } from './side-voices.mjs';
const RELEASED = false;
/** The small Grapevine game: everybody plays these, as any of the ten. */
const ALL_TEN = ['sm_bounty_dead_only', 'sm_showbiz_hour', 'sm_showbiz_box'];
/** With the voices of Clyde and Bonnie; the scenes of the other eight murmur. In the order in which players meet them (docs/unreal/first-hour.md). */
const PAIR = ['sm_driving_01', 'sm_robbery_paste', 'sm_dustbowl_lion', 'sm_robbery_yoder', 'sm_moonshine_corn', 'sm_people_burial', 'sm_robbery_manna', 'sm_dustbowl_sins', 'sm_driving_02', 'sm_law_alibi', 'sm_driving_04',
  'sm_gang_ray_suit', 'sm_dustbowl_rain', 'sm_people_general_delivery', 'sm_moonshine_jake', 'sm_robbery_payday', 'sm_bounty_bayou_keeps'];
/** Waiting for their last words or for the order. */
export const WAITING = [];
/** Meetings have no lines of the players, so everybody hears them. First those of the Grapevine game, then those a player can meet in Texas in the first months. */
const EARLY = ['enc_cecil_door', 'enc_opal_followed', 'enc_silver_pram', 'enc_ice_wagon', 'enc_deacon_dawn', 'enc_jeb_radio', 'enc_eleventh_thing', 'enc_baby_blue', 'enc_whisky_sister', 'enc_walking_guard', 'enc_released_man', 'enc_dogs_in_corn', 'enc_gin_scale', 'enc_headlamps', 'enc_nobody_sells', 'enc_drift_fence', 'enc_dixie_walk', 'enc_six_sixteenths', 'enc_tent_storm'];
const TWO = fs.readFileSync(new URL('../../src/content/missions/_two.js', import.meta.url), 'utf8').replaceAll("\\'", "'");
const FOR_TWO = o => Array.isArray(o.lines) && o.lines.length > 0 && o.lines.every(l => typeof l?.[1] === 'string' && TWO.includes(l[1]));
const here = path.dirname(fileURLToPath(import.meta.url)), REC = path.join(here, 'recordings'), GAME = path.join(here, '../../unreal/BonnieClyde');
const read = n => Object.values(JSON.parse(fs.readFileSync(path.join(GAME, 'Content/Data', n + '.json'))));
const TOWN = [...fs.readFileSync(path.join(GAME, 'Config/DefaultGame.ini'), 'utf8').matchAll(/^\+Offers=(enc_\w+)/gm)].map(m => m[1]);

const ONES = 'zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen'.split(' '), TENS = ',,twenty,thirty,forty,fifty,sixty,seventy,eighty,ninety'.split(',');
const say = n => n < 20 ? ONES[n] : n < 100 ? TENS[Math.floor(n / 10)] + (n % 10 ? '-' + ONES[n % 10] : '') : n < 1000 ? ONES[Math.floor(n / 100)] + ' hundred' + (n % 100 ? ' and ' + say(n % 100) : '') : say(Math.floor(n / 1000)) + ' thousand' + (n % 1000 ? ' ' + say(n % 1000) : '');
/** As it is spoken. */
export const spoken = t => t.replace(/\broom (\d)(\d\d)\b/gi, (m, a, b) => m.slice(0, 5) + say(+a) + ' ' + (b === '12' ? 'twelve' : say(+b)))
  .replace(/\b(\d{1,2}):(\d\d)\b/g, (_, h, m) => say(+h) + (m === '00' ? ' o\'clock' : +m < 10 ? ' oh ' + say(+m) : ' ' + say(+m)))
  .replace(/\bJanuary (\d+)\b/g, (_, d) => 'January ' + ({ 1: 'first', 2: 'second', 3: 'third', 9: 'ninth' }[d] || say(+d)))
  .replace(/\b1([89])(\d\d)\b/g, (_, a, b) => (a === '9' ? 'nineteen ' : 'eighteen ') + (+b < 10 ? 'oh ' + say(+b) : say(+b))).replace(/\b\d+\b/g, d => say(+d))
  .replace(/\bSgt\./g, 'Sergeant').replace(/\bRev\./g, 'Reverend')
  .replace(/\b([A-Z])\.\s?([A-Z])\.(?=\W|$)/g, '$1. $2.').replace(/ \/ /g, ', ').replace(/\b[A-Z]{2,}(?:[ ,]+[A-Z']{1,})+\b/g, m => m[0] + m.slice(1).toLowerCase()).replace(/^\((?:[^)]*)\) ?/, '').replace(/ \([^)]*\)(?=\s|$)/g, '').trim();
/** What stands in brackets is how, not what. */
const HEARD = { 'there is a long crash': 'breaks off in the middle of a word: he falls down a flight of steps', 'two hundred pounds of flour come down': 'breaks off: a load of flour comes down on him' };
const manner = t => [...t.matchAll(/\(([^)]*)\)/g)].map(m => m[1].replace(/\.$/, '').toLowerCase()).map(h => HEARD[h] || h).join('; ');

// node assets-src/audio/side-lines.mjs count: characters of every side job, bank and meeting, by who says them. Changes nothing.
if (process.argv[2] === 'count') {
  const sum = [0, 0, 0, 0];
  for (const m of [...read('missions').filter(m => !/^(st_|gv_opening$|bk_grapevine$)/.test(m.id)), ...read('encounters')]) {
    const said = new Map(), n = [0, 0, 0, 0], walk = o => { if (Array.isArray(o)) return o.forEach(walk); if (!o || typeof o !== 'object') return; for (const [k, v] of Object.entries(o)) if ((k === 'say' || k === 'lines') && Array.isArray(v)) { for (const l of v) if (Array.isArray(l) && typeof l[1] === 'string') for (const w of wordings(l)) said.set(personOf(w.who) + lineId(w.text), w); } else walk(v); };
    walk(m); for (const w of said.values()) n[!CAST.includes(w.who) ? 0 : w.who === 'clyde' ? 1 : w.who === 'bonnie' ? 2 : 3] += w.text.length; n.forEach((x, i) => sum[i] += x);
    console.log(m.id.padEnd(32), 'others', n[0], 'clyde', n[1], 'bonnie', n[2], 'the other eight', n[3], ' ', [...new Set([...said.values()].map(w => w.who).filter(w => !CAST.includes(w)))].join(' '));
  }
  console.log('all: others', sum[0], 'clyde', sum[1], 'bonnie', sum[2], 'the other eight', sum[3], 'together', sum.reduce((a, b) => a + b)); process.exit();
}

const have = new Set(read('voices').map(l => l.id)), seen = new Map(), out = [], people = new Map(); let all = 0, chars = 0, kept = 0;
for (const m of JSON.parse(fs.readFileSync(path.join(REC, 'story_lines.json'))).missions) for (const l of m.lines) seen.set(l.file, l);
const data = new Map([...read('missions'), ...read('encounters')].map(m => [m.id, m]));
for (const id of [...ALL_TEN, ...TOWN, ...PAIR, ...EARLY]) {
  const m = data.get(id), lines = [], ten = ALL_TEN.includes(id), scenes = []; if (!m) throw Error('unknown ' + id);
  const walk = (o, scene) => {
    if (Array.isArray(o)) return o.forEach(x => walk(x, scene));
    if (!o || typeof o !== 'object') return;
    if (o.type === 'dialogue' && FOR_TWO(o)) return; // "Lines for two" (_two.js): a list of their own in docs/VOICES.md
    const now = o.objective || o.prompt || o.label || scene;
    for (const [k, v] of Object.entries(o)) {
      if ((k === 'say' || k === 'lines') && Array.isArray(v)) {
        for (const l of v) if (Array.isArray(l) && typeof l[1] === 'string') for (const { who, text } of wordings(l)) {
          if (CAST.includes(who) && !ten && who !== 'clyde' && who !== 'bonnie') continue;
          let file = lineId(text) + '.wav'; const first = seen.get(file);
          if (first && personOf(first.who) === personOf(who)) continue;
          if (first) { file = lineId(text, who) + '.wav'; if (seen.has(file)) continue; }
          const e = { file, who, text, scene: now || '' }, aloud = spoken(text), how = manner(text);
          if (aloud !== text) e.read = aloud; if (how) e.how = how; if (first) e.like = first.file; if (/[{}<>%]/.test(text)) e.placeholder = true;
          if (have.has(file.slice(0, -4)) || fs.existsSync(path.join(REC, file))) { e.done = true; kept++; }
          seen.set(file, e); lines.push(e); all++; chars += aloud.length; if (!CAST.includes(who)) (people.get(who + '|' + id) || people.set(who + '|' + id, { who, id, lines: 0 }).get(who + '|' + id)).lines++;
        }
      } else walk(v, now);
    }
  };
  walk(m.stages, m.title); walk(Object.fromEntries(Object.entries(m).filter(([k]) => k !== 'stages')), m.title);
  if (lines.length) out.push({ mission: id, title: m.title, voices: ten ? 'all ten' : 'encounter' in m || id.startsWith('enc_') ? 'no player speaks' : 'clyde and bonnie', characters: lines.reduce((n, l) => n + (l.read || l.text).length, 0), lines });
}
const voices = sheetOf([...people.values()], data, read('residents'));
for (const m of out) for (const l of m.lines) if (!CAST.includes(l.who)) l.person = voices.person(l.who, m.mission);
fs.writeFileSync(path.join(REC, 'side_lines.json'), JSON.stringify({ released: RELEASED, lines: all, characters: chars, waiting: WAITING, people: voices.people, missions: out }, null, 1) + '\n');
for (const m of out) console.log(m.mission.padEnd(28), String(m.lines.length).padStart(3), 'lines', String(m.characters).padStart(6), 'characters,', m.voices);
console.log(all, 'lines', chars, 'characters,', kept, 'done,', Object.keys(voices.people).length, 'people,', out.flatMap(m => m.lines).filter(l => l.read).length, 'with other words to read,', out.flatMap(m => m.lines).filter(l => l.placeholder).length, 'with placeholders');
