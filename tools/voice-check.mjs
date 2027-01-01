// Which lines of the Grapevine game have no voice, by the names the game asks for (BCVoiceLines.cpp, line-id.mjs):
//   node tools/voice-check.mjs             sums, and what is not heard, most heard first
//   node tools/voice-check.mjs --all       every line without a voice, with its number of characters
//   node tools/voice-check.mjs --record    the shortest list to record: one policeman or deputy for each line of the police (they lend each other their voices), a man and a woman for the street
//   node tools/voice-check.mjs --files     recordings that this game needs, that voices.json knows and that are not in the art (art.json, "voices"): there the mouth moves and nothing is heard
//   node tools/voice-check.mjs --must      fails when a line of a scene, a talk or a job has no recording, or when people of one kind have nothing at all to say at a moment that needs a voice. Nobody murmurs any more
//   node tools/voice-check.mjs --art REV   as if the art were the branch at REV; several with commas, @file is a list of names
// Reads names only (git ls-tree); no person or machine has listened here.
import fs from 'node:fs'; import path from 'node:path'; import { execFileSync } from 'node:child_process';
import { CAST, lineId, personOf, wordings } from '../assets-src/audio/line-id.mjs';
import { kindOf } from '../assets-src/audio/voice-kinds.mjs';
const ROOT = path.resolve(import.meta.dirname, '..'), BC = path.join(ROOT, 'unreal/BonnieClyde'), read = n => JSON.parse(fs.readFileSync(path.join(BC, 'Content/Data', n + '.json')));
const arg = process.argv.slice(2), rev = arg.includes('--art') ? arg[arg.indexOf('--art') + 1] : JSON.parse(fs.readFileSync(path.join(ROOT, 'docs/unreal/art.json'))).branches.voices;
const known = new Map(read('voices').map(v => [v.id, v]));
const names = r => r.startsWith('@') ? fs.readFileSync(r.slice(1), 'utf8') : execFileSync('git', ['ls-tree', '-r', '--name-only', r], { cwd: ROOT, maxBuffer: 1 << 26 }).toString();
const fetched = String(rev).split(',').every(r => { try { names(r); return true } catch { return false } });
if (!fetched && !arg.includes('--must')) throw Error(`the art ${rev} is not here: git fetch origin art-voices`);
const art = !fetched ? new Set(known.keys()) : new Set(String(rev).split(',').map(names).join('\n').split('\n').filter(f => f.endsWith('.wav')).map(f => path.basename(f, '.wav')));

// ---- the rules of the game
const slug = who => personOf(who);
const story = (text, who) => { const own = known.get(lineId(text, who)); if (own) return own; const plain = known.get(lineId(text)); return plain && (!plain.by || plain.by === slug(who)) ? plain : null };
const ALIKE = {};
for (const m of fs.readFileSync(path.join(BC, 'Source/BCCore/Private/BCVoiceLines.cpp'), 'utf8').matchAll(/\{ TEXT\("(\w+)"\), \{ ((?:TEXT\("\w+"\),? ?)+)\} \}/g)) ALIKE[m[1]] = [...m[2].matchAll(/"(\w+)"/g)].map(x => x[1]);
if (Object.keys(ALIKE).length < 10) throw Error('the table of voices that are alike was not found in BCVoiceLines.cpp');
const street = (text, kind) => { for (const k of [kind, ...(ALIKE[kind] || [])]) { const v = known.get(lineId(text, k)); if (v) return v } return null };

// ---- everything that can be heard: [where, how often in an hour (a guess, only for the order), text, who, voice]
const out = [], add = (where, often, text, who, voice, moment) => out.push({ where, often, text, who, voice, moment }), needed = new Set();
const short = t => t.trim().split(/\s+/).length <= 10;
const missions = new Map([...read('missions'), ...read('encounters')].map(m => [m.id, m]));
const ini = fs.readFileSync(path.join(BC, 'Config/DefaultGame.ini'), 'utf8'), offers = [...ini.matchAll(/^\+Offers=(\w+)/gm)].map(m => m[1]), places = new Set([...ini.matchAll(/^\+Places=(\w+)/gm)].map(m => m[1]));
const lines = m => (m.town?.stages || m.stages).flatMap(s => [...(s.lines || []), ...(s.say || []), ...(s.shots || []).flatMap(c => c.lines || [])]);
const job = (where, often, id) => { const m = missions.get(id); if (m) for (const l of lines(m)) for (const w of wordings(l)) add(where, often, w.text, w.who, story(w.text, w.who)) };
job('first scene', 10, 'gv_opening'); job('bank job', 9, 'bk_grapevine'); for (const id of offers) job(id.startsWith('enc_') ? 'meetings' : 'jobs in Dallas', id.startsWith('enc_') ? 1 : 2, id);
const OFTEN = { greet: 8, greet_night: 3, scared_gun: 8, flee: 8, cower: 6, nearmiss: 6, plead: 6, robbed: 6, bump: 6, phone: 5, phone_talk: 4, gawk: 5, challenge: 8, spotted: 7, lost: 5, search: 5, sale: 5, hurt: 5, fight: 4, gossip: 4, bye: 4, horn: 4, recognise: 3 };
const season = w => (!w.from || w.from <= '1933-05') && (!w.before || w.before > '1933-05') && [undefined, 'grapevine', 'dallas', 'west_dallas'].includes(w.town) && !w.after;
const WHO = { woman: ['woman'], waitress: ['young_woman'], woman_country: ['country_woman'], man: ['man'], farmer: ['farmer'], worker: ['worker'], banker: ['man'], old: ['old_man', 'old_woman'], young: ['young_man', 'young_woman'] };
for (const e of read('dialogue_barks')) {
  const w = e.when || {}, event = e.base || e.event, cast = CAST.includes(e.role) ? e.role : null;
  if (!season(w) || (!cast && !['civilian', 'clerk', 'police', 'guard', 'driver'].includes(e.role))) continue;
  const kinds = cast ? [cast] : e.role === 'police' ? ['policeman', 'deputy'] : e.role === 'guard' ? ['man', 'old_man'] : event === 'beg' ? ['hobo'] : event === 'preach' ? ['preacher'] : WHO[w.who] || ['man', 'woman'];
  for (const text of e.lines) if (short(text)) for (const k of cast ? [cast] : [...kinds, ...Object.keys(ALIKE).filter(k => /police|guard/.test(e.role) === /policeman|deputy/.test(k))]) { const v = known.get(lineId(text, k)); if (v) needed.add(v.id) }
  for (const text of e.lines) if (short(text)) for (const k of kinds) add(cast ? 'remarks of the ten' : e.role === 'police' || e.role === 'guard' ? 'police' : 'street and stores', (OFTEN[event] || 2), text, k, street(text, k), e.role + ' ' + event);
}
for (const r of read('residents')) if ((places.has(r.work) || places.has(r.home)) && !r.from) {
  const k = kindOf({ age: r.age, female: r.gender === 'f', trade: r.preset });
  for (const [event, L] of Object.entries(r.barks)) if (['greet', 'cold', 'morning', 'night', 'rain', 'heat', 'robbed', 'killed'].includes(event)) for (const text of L) if (short(text)) add('people with a name', r.work.startsWith('grapevine') ? 5 : 1, text, k, street(text, k));
}
for (const text of ['Hello. How are you today?', 'I have to get back to work. Goodbye.']) for (const k of ['man', 'woman']) add('people with a name', 6, text, k, street(text, k));
const CODE = ['BCAI/Private/BCMarshalSubsystem.cpp', 'BCAI/Private/BCBrainComponent.cpp', 'BCAI/Private/BCBrainCombat.cpp', 'BCAI/Private/BCBarks.cpp', 'BCLaw/Private/BCLawMan.cpp', 'BCLaw/Private/BCLawCustody.cpp', 'BCLaw/Private/BCLawWitnesses.cpp', 'BCLaw/Private/BCLawSubsystem.cpp', 'BCEconomy/Private/BCRobberySubsystem.cpp', 'BCEconomy/Private/BCRobberyTasks.cpp'];
for (const file of CODE) for (const call of fs.readFileSync(path.join(BC, 'Source', file), 'utf8').matchAll(/(?:SayOneOf|LetSpeak|Shout|Fresh|->Say|TellClerk|ClerkSays)\(([^;]*);/g)) for (const t of call[1].matchAll(/TEXT\("((?:[^"\\]|\\.)*)"\)/g)) {
  const text = t[1].replaceAll('\\"', '"'); if (!/ .*[.!?]$|^\w+[.!?]$/.test(text) || text.includes('%')) continue;
  const law = /BCLaw|Marshal/.test(file) || /Police|arrest|right there/.test(text);
  for (const k of law ? ['policeman', 'deputy'] : ['man', 'woman']) add(law ? 'police' : 'street and stores', /Marshal|LawMan/.test(file) ? 6 : 4, text, k, street(text, k));
}
const LATER = fs.readFileSync(path.join(BC, 'Source/BCAI/Private/BCMarshalSubsystem.cpp'), 'utf8').match(/Later\[\] = \{([^;]*)\}/); for (const t of (LATER?.[1] || '').matchAll(/TEXT\("([^"]*)"\)/g)) add('police', 6, t[1], 'deputy', street(t[1], 'deputy'));
for (const m of ini.matchAll(/^\+MarshalStops=.*Line="([^"]+)"/gm)) add('police', 6, m[1], 'deputy', street(m[1], 'deputy'));

// ---- what is there
const seen = new Map(); for (const o of out) { const k = o.where + '|' + o.who + '|' + o.text; if (!seen.has(k) || seen.get(k).often < o.often) seen.set(k, o) }
const all = [...seen.values()]; for (const o of all) o.state = !o.voice ? 'none' : art.has(o.voice.id) ? 'heard' : 'file missing';
// BCBarks.cpp, PickRole: where one line of a moment has a recording, the others are not said; small talk of the street without one is left out. Of the ten only what a friend needs to hear (Needed in BCCrewVoice.cpp).
const voiced = new Set(all.filter(o => o.moment && o.voice).map(o => o.moment + '|' + o.who)), CHAT = /^\w+ (idle|drive_idle|greet|greet_night|greet_warm|greet_cold|gossip|browse|arrive|night|preach|vendor|beg|cheer|rain|storm|cold|heat|fog|dust)$/, NEEDED = /^\w+ (down|revived|hurt|recognised|combat|cover|follow|hold|heat)$/;
for (const o of all) if (o.moment && o.state === 'none' && (voiced.has(o.moment + '|' + o.who) || (o.where === 'remarks of the ten' ? !NEEDED.test(o.moment) : CHAT.test(o.moment)))) o.state = 'not said';
if (arg.includes('--files')) { for (const f of [...new Set([...all.filter(o => o.state === 'file missing').map(o => o.voice.id), ...[...needed].filter(i => !art.has(i))].map(i => i + '.wav'))].sort()) console.log(f); process.exit(0) }
if (arg.includes('--must')) {
  const jobs = ['first scene', 'bank job', 'jobs in Dallas', 'meetings'], todo = [], bad = all.filter(o => jobs.includes(o.where) && o.state !== 'heard').map(o => `${o.where}, ${o.who}, ${o.text.length}: ${o.text}`);
  // Everybody near must be able to say something at these moments, in the voice of their own kind or one that is alike.
  const MUST = { civilian: 'greet greet_night scared_gun flee cower gawk nearmiss plead robbed bump horn bye', clerk: 'greet sale plead robbed', police: 'challenge spotted lost search', clyde: 'down revived hurt combat cover follow hold recognised' };
  const KINDS = { civilian: ['man', 'woman', 'young_man', 'young_woman', 'old_man', 'old_woman', 'farmer', 'worker', 'country_woman'], clerk: ['man', 'woman'], police: ['policeman', 'deputy'] };
  for (const [role, events] of Object.entries(MUST)) for (const who of role === 'clyde' ? CAST : [role]) for (const event of events.split(' ')) {
    const L = read('dialogue_barks').filter(e => e.role === who && e.event === event).flatMap(e => e.lines).filter((t, i, every) => short(t) || !every.some(short));
    for (const kind of role === 'clyde' ? [who] : KINDS[role]) if (!L.some(t => { const v = role === 'clyde' ? known.get(lineId(t, who)) || story(t, who) : street(t, kind); return v && art.has(v.id) })) (role === 'clyde' ? todo : bad).push(`${who} ${event}, ${kind}: nothing that can be heard`);
  }
  // What the ten call when they lie wounded stands in the code. No failure yet: they are silent until it is recorded.
  for (const m of fs.readFileSync(path.join(BC, 'Source/BCCharacter/Private/BCCharacterDowned.cpp'), 'utf8').matchAll(/(?:HelpLines|PointLines)\[\] = \{([^;]*)\}/g)) for (const t of m[1].matchAll(/TEXT\("([^"]*)"\)/g)) for (const who of CAST) if (!story(t[1], who)) todo.push(`${lineId(t[1], who)}.wav  ${who}, ${t[1].length}: ${t[1]}`);
  for (const b of todo) console.log('to record  ' + b);
  for (const b of bad) console.log('NO  ' + b);
  console.log(`${all.filter(o => jobs.includes(o.where)).length} lines of scenes, talks and jobs; ${bad.length} times nothing is heard, ${todo.length} things to record for the ten${fetched ? '' : '. The files themselves were not looked at: the art of the voices is not fetched'}`); process.exit(bad.length ? 1 : 0) }
if (arg.includes('--record')) {
  const want = new Map(); for (const o of all) if (o.state === 'none') { const who = o.where === 'police' && /policeman|deputy|man/.test(o.who) ? 'deputy' : o.who, k = who + '|' + o.text; if (!want.has(k) || want.get(k).often < o.often) want.set(k, { ...o, who }) }
  const L = [...want.values()].sort((a, b) => b.often - a.often || a.where.localeCompare(b.where)), sum = {}; for (const o of L) { const q = sum[o.where] ||= [0, 0]; q[0]++; q[1] += o.text.length }
  for (const o of L) console.log(`${lineId(o.text, o.who)}.wav  ${o.where}, ${o.who}, ${o.text.length}: ${o.text}`);
  for (const [w, [n, c]] of Object.entries(sum)) console.log(`${w}: ${n} recordings, ${c} characters`); console.log(`together: ${L.length} recordings, ${L.reduce((n, o) => n + o.text.length, 0)} characters`); process.exit(0) }
console.log(`Art: voices ${String(rev).slice(0, 8)}, ${art.size} files; voices.json knows ${known.size}. In voices.json but not in the art: ${[...known.keys()].filter(i => !art.has(i)).length}. In the art but not in voices.json: ${[...art].filter(i => !known.has(i)).length}.\n`);
console.log('| Where | Lines and speakers | Heard | File missing in the art | No recording, therefore silent | Characters of these | No recording, therefore not said |\n|---|---|---|---|---|---|---|');
for (const where of [...new Set(all.map(o => o.where))]) { const L = all.filter(o => o.where === where), n = s => L.filter(o => o.state === s).length; console.log(`| ${where} | ${L.length} | ${n('heard')} | ${n('file missing')} | ${n('none')} | ${L.filter(o => o.state === 'none').reduce((t, o) => t + o.text.length, 0)} | ${n('not said')} |`) }
const gone = all.filter(o => o.state === 'none' || o.state === 'file missing').sort((a, b) => b.often - a.often || a.where.localeCompare(b.where) || a.text.localeCompare(b.text));
console.log(`\n${gone.length} are not heard. Most heard first:`);
for (const o of arg.includes('--all') ? gone : gone.slice(0, 40)) console.log(`  ${o.state === 'none' ? 'no recording' : 'file missing'}  ${o.where}, ${o.who}, ${o.text.length}: ${o.text}`);
