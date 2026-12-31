// The fifth list for recording: what has been written since the last recording and has no voice yet. node assets-src/audio/fifth-lines.mjs [count: with every line]
// Clerks, the marshal, what happens while a bank or a shop is robbed, "Lines for two", remembered meetings, the small nights. Whole scenes only.
// Writes recordings/fifth_lines.json, in the form of side_lines.json. `released` stays false until the coordinator says so: nobody records before.
// Everything is looked up in the data and the source of the game. A sentence that is no longer there falls off the list by itself and is named at the end.
// `kind`: a voice of voice-kinds.mjs, for people in the street; without it `person` names somebody in `people`. `soon`: can be heard in the first two hours.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
import { CAST, lineId, personOf, wordings } from './line-id.mjs'; import { KINDS, kindOf } from './voice-kinds.mjs'; import { BARKS } from './sixth-lines.mjs';
const RELEASED = false;
/** Credits left on 31 December 2026, less the reserve, the fourth list and "To record again"; 0.77 a character with second takes (docs/VOICES.md). */
const CREDITS = 163000 - 30000 - 117400 - 1000, PER = .77, MOST = Math.floor(CREDITS / PER);
const here = path.dirname(fileURLToPath(import.meta.url)), REC = path.join(here, 'recordings'), GAME = path.join(here, '../../unreal/BonnieClyde');
const read = n => Object.values(JSON.parse(fs.readFileSync(path.join(GAME, 'Content/Data', n + '.json')))), list = n => JSON.parse(fs.readFileSync(path.join(REC, n + '_lines.json')));
const source = f => fs.readFileSync(path.join(GAME, f), 'utf8');
const have = new Set(read('voices').map(l => l.id)), barks = read('dialogue_barks'), shops = read('shops'), residents = read('residents'), missions = new Map(read('missions').map(m => [m.id, m])), encounters = read('encounters');
const side = list('side'), first = new Map(), taken = new Set(list('street').lines.map(l => l.file)), gone = [], groups = [];
for (const m of [...list('story').missions, ...side.missions]) for (const l of m.lines) { taken.add(l.file); if (!first.has(l.file)) first.set(l.file, personOf(l.who)); }

/** Known to be wrong in the game: they are corrected first. */
const WAITING = [];
const waiting = [];
const group = (id, title, soon, note) => { const g = { mission: id, title, soon, ...(note && { note }), characters: 0, lines: [] }; groups.push(g); return g; };
const put = (g, l) => {
  if (taken.has(l.file) || have.has(l.file.slice(0, -4))) return;
  if (WAITING.some(w => w.test(l.text))) { waiting.push({ ...l, group: g.mission }); taken.add(l.file); return; }
  if (/[{}<>%\d]/.test(l.text)) throw Error('a placeholder or a number: ' + l.text);
  taken.add(l.file); g.lines.push(l); g.characters += l.text.length;
};
/** One sentence of people in the street, by one or more kinds of voices. */
const street = (g, scene, how, kinds, text, who) => { for (const kind of kinds) { if (!KINDS[kind]) throw Error('kind ' + kind); put(g, { file: lineId(text, kind) + '.wav', kind, who: who || KINDS[kind][0], text, scene, how }); } };
/** Sentences that stand in C++ or the settings: [text, mood]. */
const written = (g, scene, file, kinds, rows, who) => { const code = source(file); for (const [text, how] of rows) code.includes(`"${text}"`) ? street(g, scene, how, kinds, text, who) : gone.push(`${file}: ${text}`); };
const bark = (g, role, event, how, kinds, scene, when = {}) => {
  for (const r of barks) if (r.role === role && (r.base || r.event) === event && !(r.when && ((r.when.place_type && r.when.place_type !== when.place) || r.when.town || r.when.from || r.when.before)) && !(when.place && !r.when?.place_type))
    for (const text of r.lines) if (!text.includes('{') && !SIXTH.has(text)) street(g, scene, how, kinds, text);
};
/** Written after this list was counted: they are on the sixth. */
const SIXTH = new Set(BARKS.trim().split('\n').flatMap(l => l.split(' | ')[2].split(' / ')));
const MAN = ['man'], BOTH = ['man', 'woman'], WOMAN = ['woman'];

// 1. The marshal. The police of his age lend him their voice: deputy.
let g = group('marshal', 'Marshal Tom Ledbetter', true, 'An old town marshal: slow, dry, friendly, a little breath in the voice');
const TOM = 'Marshal Tom Ledbetter', MARSHAL = 'Source/BCAI/Private/BCMarshalSubsystem.cpp', name = source('Config/DefaultGame.ini').match(/^MarshalName="(.+)"/m)[1];
if (source(MARSHAL).includes(`Good %s. I'm %s. Please don't carry a gun in your hand in my town.`)) for (const part of ['morning', 'afternoon', 'evening']) street(g, 'He meets you', 'friendly, but he means it', ['deputy'], `Good ${part}. I'm ${name}. Please don't carry a gun in your hand in my town.`, TOM);
written(g, 'He meets you again', MARSHAL, ['deputy'], [['Hello again. I hope you like Grapevine.', 'friendly'], ["If you need help, I'm here on Main Street until nine.", 'helpful'], ['Is everything all right?', 'friendly, looks twice'], ["Hello. Have you had anything to eat? The cafe's good.", 'fatherly'], ["Watch your wallet. We've had a pickpocket here.", 'low, a hint between friends'],
  ['Are you staying long in Grapevine?', 'polite, he would like to know'], ['Please drive slowly on Main Street. Children play here.', 'serious, kind'], ['I walk up and down this street all day, so I know everybody here.', 'content, a little warning in it'], ['Tell me if you see anything strange, please.', 'plain'], ["Hello. I'm only checking the doors.", 'busy'],
  ["It's been a quiet day. I hope it stays that way.", 'quiet, a small warning'], ["I've been marshal here for eleven years, and I like this town.", 'proud, plain']], TOM);
written(g, 'On his round', 'Config/DefaultGame.ini', ['deputy'], [['Good coffee as always. Thank you.', 'content'], ["Hello, Abner. How's your hen? Is she laying again?", 'friendly, teasing'], ['I need a shave, but not today.', 'to himself'], ["I'll sit here for a moment. My feet hurt.", 'sits down with a sigh'], ['Did anybody call for me? No? Good.', 'at the door, hopeful, then content']], TOM);
written(g, 'The alarm', MARSHAL, ['deputy'], [["That's the alarm! Everybody get off the street!", 'shouts down the street']], TOM);

// 2. A bank is robbed. What each post brings (posts.js), and what people in the room say.
g = group('bank', 'While a bank is robbed', true, 'Each happens once in a robbery; most of them only with two or more players');
const WHO = { farmer: ['farmer'], widow: WOMAN, officer: ['deputy'], clerk_late: MAN };
const MOOD = {
  farmer: { good: 'annoyed, then shrugs', bad: 'sees the guns, shouts' }, whisper: { say: 'whispers', good: 'caught', bad: 'shouts' }, officer: { say: 'calm, curious', good: 'friendly', bad: 'orders, loud' }, faint: { say: 'short of breath', good: 'relieved', bad: 'panicking' },
  widow: { good: 'a little disappointed', bad: 'screams' }, hero: { say: 'half aloud, angry', good: 'gives up', bad: 'shouts, running' }, clerk_late: { good: 'very pleased', bad: 'shouts' },
  hen: { say: 'afraid, but a little proud of the hen', good: 'talks to the hen, then relieved', bad: 'panicking' }, guns_ring: { say: 'nervous, quick', good: 'into the telephone, forced cheerfulness', bad: 'into the telephone, voice breaking' }, friend: { say: 'tired and bitter, almost friendly' }, visitor: { say: 'polite, then a sudden shout' },
  box: { say: 'frightened, resigned', good: 'gives up at once', bad: 'desperate, lies badly' }, gun: { say: 'slow, much too calm', good: 'gives up slowly', bad: 'stubborn' }, ring: { say: 'nervous, quick', good: 'into the telephone, forced cheerfulness', bad: 'into the telephone, voice breaking' },
  dog: { say: 'nervous, apologizes', good: 'firm to the dog, then relieved', bad: 'shouts, close to tears' }, known: { say: 'quiet, shocked' },
};
const scenes = (g, prefix, only, kindsOf, whoOf) => { for (const t of shops) if (t.id.startsWith(prefix) && only(t)) {
  const id = t.id.slice(prefix.length), parts = ['say', 'good', 'bad'].filter(k => /[a-z]/i.test(t[k] || '')); if (!parts.length) continue;
  for (const k of parts) { if (!MOOD[id]?.[k]) throw Error('no mood for ' + t.id + ' ' + k); street(g, id + ': ' + { say: 'it begins', good: 'you did the right thing', bad: 'nobody did anything' }[k], MOOD[id][k], kindsOf(id, t), t[k], whoOf?.(id)); }
} };
scenes(g, 'task:', () => true, id => WHO[id] || BOTH);
const ROB = 'Source/BCEconomy/Private/BCRobberySubsystem.cpp';
written(g, 'Hands up', ROB, BOTH, [['Please. I have a family.', 'low, begs'], ["Take the money. Just don't hurt anybody.", 'tries to stay calm'], ["Don't shoot! I'm doing what you say.", 'afraid, quick'], ["All right! I'm not moving.", 'afraid'], ["My hands are up. Please don't shoot.", 'afraid, slow']]);
written(g, 'The safe', ROB, MAN, [["I'll open it. Please point that gun somewhere else.", 'afraid, polite'], ['My hands are shaking. Give me a moment.', 'close to tears'], ["No. It isn't my money, so I can't give it to you.", 'afraid, but firm'], ["I don't know the combination. Only the manager knows it.", 'afraid, quick'], ["There's a clock in the lock. Nobody can open the safe before it lets us!", 'desperate'], ['Of course, sir. This way.', 'polite, suspects nothing'], ["You aren't from the state at all. Guard!", 'understands, then shouts']]);
written(g, 'Somebody runs', ROB, BOTH, [["Help! We're being robbed!", 'screams, running'], ["Help! Somebody's robbing the store!", 'screams at the door']]);
written(g, 'After dark', ROB, MAN, [["Who's there? Stop right there!", 'startled, then hard']], 'night watchman');
bark(g, 'clerk', 'plead', 'afraid', MAN, 'At the vault', { place: 'bank' });

// 3. A shop is robbed. Behind the counter stand men (UBCStaffSubsystem), in a cafe a waitress; Abner Hobbs is an old man.
g = group('shop', 'While a shop is robbed', true, 'One thing happens in each hold-up from the second on (twists.js)');
scenes(g, 'twist:', t => t.id !== 'twist:guns_ring', (id, t) => id === 'hen' ? ['old_man'] : !(t.uses || []).length || t.uses.includes('cafe') ? BOTH : MAN, id => id === 'hen' ? 'Abner Hobbs' : '');
bark(g, 'clerk', 'plead', 'afraid, quick', BOTH, 'A gun is pointed at the counter');
bark(g, 'clerk', 'robbed', 'shaken, bitter', MAN, 'The money is gone');
bark(g, 'clerk', 'mask', 'nervous, polite', MAN, 'You come in with a mask');

// 4. Shops on an ordinary day, those of Main Street only.
g = group('clerks', 'Clerks on an ordinary day', true, 'Only the kinds of shops that stand in Grapevine');
bark(g, 'clerk', 'greet', 'friendly, at work', MAN, 'You come in'); bark(g, 'clerk', 'greet', 'correct, a little bored', MAN, 'In a bank', { place: 'bank' }); bark(g, 'clerk', 'greet', 'friendly, at work', MAN, 'In a store', { place: 'store' }); bark(g, 'clerk', 'greet', 'friendly, on her feet since six', WOMAN, 'In a cafe', { place: 'cafe' });
bark(g, 'clerk', 'greet_night', 'tired, friendly', MAN, 'Late'); bark(g, 'clerk', 'greet_warm', 'glad, low', MAN, 'They like you'); bark(g, 'clerk', 'greet_cold', 'cold, careful', MAN, 'They have heard of you'); bark(g, 'clerk', 'sale', 'friendly, at work', MAN, 'You have bought something'); bark(g, 'clerk', 'bye', 'friendly', MAN, 'You go');
bark(g, 'clerk', 'rain', 'plain', MAN, 'Rain'); bark(g, 'clerk', 'heat', 'worn out', MAN, 'Heat'); bark(g, 'clerk', 'gossip', 'low, over the counter', MAN, 'You stay and talk');

// 5. The guard in the bank, and police who have caught somebody.
g = group('guard', 'Guards in banks', true, 'The bank in Grapevine has one from the start');
for (const [event, how, scene] of [['greet', 'polite, bored', 'You talk to him'], ['spotted', 'shouts', 'He sees the guns'], ['challenge', 'firm', 'You go where you may not'], ['gawk', 'uneasy, listens', 'He hears something'], ['surrender', 'afraid, throws the gun away', 'He gives up'], ['idle', 'to himself, tired', 'He stands about']]) bark(g, 'guard', event, how, MAN, scene);
g = group('arrest', 'Caught', true);
written(g, 'Under arrest', 'Source/BCLaw/Private/BCLawSubsystem.cpp', ['policeman'], [['Put your hands behind your back, and get in the car.', 'firm']]);
written(g, 'In handcuffs', 'Source/BCLaw/Private/BCLawCustody.cpp', ['policeman'], [["All right, I'll say that I didn't see you. Leave this county today.", 'low, looks around'], ["I don't take bribes. Now you're under arrest for that too.", 'cold'], ["Stop that! You're not getting away.", 'out of breath'], ["All right, I didn't see this car. Drive on.", 'low, looks around'], ["I don't take bribes.", 'cold']]);
written(g, 'The state line', 'Source/BCLaw/Private/BCLawDirector.cpp', ['policeman'], [["That's the state line! We have to stop here!", 'shouts over the engine'], ["They've left the state! We can't follow them!", 'shouts, angry']]);
g = group('deaf', 'After gunfire', true);
written(g, 'You talk to somebody whose ears ring', 'Source/BCAI/Private/BCBrainComponent.cpp', BOTH, [["I can't hear you! My ears are ringing!", 'much too loud'], ["Please speak louder! I can't hear anything!", 'much too loud'], ['The noise has hurt my ears! Wait a minute!', 'loud, holds the ears']]);

// People with a name and a voice of their own.
const people = {}, sheet = (who, id) => {
  const named = residents.find(r => r.id === who), p = side.people[who]; if (!p && !SPEAKS[who]) throw Error('nobody has said how ' + who + ' speaks');
  const e = people[who] ||= p ? { ...p, lines: 0, in: [] } : { lines: 0, in: [], name: named?.name || who, ...SPEAKS[who] }; e.lines++; if (!e.in.includes(id)) e.in.push(id); return who;
};
/** Not on the fourth list. */
const SPEAKS = {
  emma_parker: { sex: 'f', age: 46, how: 'tired, hard to him because she is afraid for her', voice: 'as in the story' }, 'Man with a cash box': { sex: 'm', age: 61, how: 'frightened, indignant', voice: 'Dale Brinley' }, 'A guard inside': { sex: 'm', age: 45, how: 'shouts up a stairwell, then bored', voice: 'Shaun G.' },
  'A voice from the third floor': { sex: 'f', age: 21, how: 'Bonnie, far away behind a window', voice: 'bonnie' }, 'Guard in the alley': { sex: 'm', age: 38, how: 'shouts', voice: 'David - Texan' }, Fairgoer: { sex: 'm', age: 38, how: 'friendly, likes a bet', voice: 'Clayton of Verified It Happened' }, 'Market porter': { sex: 'm', age: 44, how: 'thoughtful, low', voice: 'Nick - Calm & Friendly' }, 'Man in the soup line': { sex: 'm', age: 50, how: 'puzzled, slowly uneasy', voice: 'Dale Brinley' },
};
/** Who hides behind the name a line has in the mission. */
const personIn = (m, who) => { let found = residents.some(r => r.id === who) ? who : '', name = ''; const look = o => { if (Array.isArray(o)) return o.forEach(look); if (!o || typeof o !== 'object') return; if (o.key === who || o.key === who.replace(/_\d+$/, '')) { found ||= o.resident || ''; name ||= o.name || ''; } Object.values(o).forEach(look); }; look(m); found ||= m.giver?.resident === who ? who : ''; return found || residents.find(r => r.name === name)?.id || name || who; };
const mission = (g, m, l, scene, how) => { for (const { who, text } of wordings(l)) {
  // As on the fourth list: of the ten only Clyde and Bonnie, but all ten in the Grapevine game.
  if (CAST.includes(who) && !['clyde', 'bonnie'].includes(who) && !side.missions.find(s => s.mission === m.id && s.voices === 'all ten')) continue;
  let file = lineId(text) + '.wav'; const other = first.get(file); if (other && other === personOf(who)) continue; if (other) file = lineId(text, who) + '.wav'; else first.set(file, personOf(who));
  if (taken.has(file)) continue; const person = CAST.includes(who) ? undefined : sheet(personIn(m, who), m.id);
  put(g, { file, who, text, scene, how: how || people[person]?.how || 'as in the scene', ...(person && { person }) });
} };

// 6. One line for each side job of the fourth list, when a friend has done something. Without that list they are worth nothing: the rest of the job would murmur.
const TWO = fs.readFileSync(path.join(here, '../../src/content/missions/_two.js'), 'utf8').replaceAll("\\'", "'"), SOON = ['sm_bounty_dead_only', 'sm_driving_01', 'sm_robbery_paste', 'sm_dustbowl_lion', 'sm_robbery_yoder', 'sm_moonshine_corn'];
const forTwo = o => o.type === 'dialogue' && o.lines?.length && o.lines.every(l => typeof l?.[1] === 'string' && TWO.includes(l[1]));
const SAID = { sm_robbery_paste: 'amused', sm_moonshine_corn: 'whispers', sm_robbery_manna: 'shouts across a field', sm_dustbowl_sins: 'reads aloud, amused', sm_robbery_payday: 'shouts, outraged' }, left = [];
for (const soon of [true, false]) {
  g = group(soon ? 'two_soon' : 'two_later', 'Lines for two, ' + (soon ? 'the first jobs' : 'later jobs'), soon, 'Release only together with the fourth list');
  for (const id of new Set([...SOON, ...side.missions.map(m => m.mission), ...missions.keys()])) { const m = missions.get(id); if (!m || SOON.includes(id) !== soon) continue;
    const walk = o => { if (Array.isArray(o)) return o.forEach(walk); if (!o || typeof o !== 'object') return; if (forTwo(o)) { if (!side.missions.some(s => s.mission === id)) left.push(id); else for (const l of o.lines) mission(g, m, l, m.title, SAID[id]); } else Object.values(o).forEach(walk); }; walk(m.stages); }
}

// 7. Somebody remembers a meeting: only those that are on the fourth list. Residents speak with the voice of their kind.
g = group('remembered', 'Remembered meetings', false, 'Said once, when you meet again; the people live in Dallas and farther away');
const asked = new Map(); for (const f of fs.readdirSync(path.join(here, '../../src/content/residents'))) for (const [, flag, text] of fs.readFileSync(path.join(here, '../../src/content/residents', f), 'utf8').matchAll(/^\+ (enc_\w+) (.+)$/gm)) asked.set(text.trim(), flag);
const WARM = { enc_connie_robbed: 'bitter', enc_trunk_sold: 'uneasy, low', enc_frye_robbed: 'dry, embarrassed', enc_vesper_wink: 'very loud and genteel, with a wink', enc_mapes_water: 'low, moved', enc_connie_safe: 'low, grateful' };
const ACCENT = ['calvin_tate', 'cecil_monroe', 'deacon_shaw', 'lonnie_tate', 'tiny_mazur', 'isaiah_booker', 'sister_odessa'], own = [];
for (const [text, flag] of asked) {
  const from = encounters.filter(e => JSON.stringify(e).includes(`"${flag}":true`)).map(e => e.id), r = residents.find(r => JSON.stringify(r).includes(JSON.stringify(text).slice(1, -1)));
  if (!r) { gone.push('resident: ' + text); continue; }
  // Whoever has an accent of their own in the fourth list would sound like somebody else here.
  if (side.people[r.id]?.voice?.startsWith('new:') || ACCENT.includes(r.id)) { own.push({ who: r.name, text }); continue; }
  if (from.some(id => side.missions.some(m => m.mission === id))) street(g, 'After ' + from.find(id => side.missions.some(m => m.mission === id)), WARM[flag] || 'friendly, remembers you', [kindOf({ age: r.age, female: r.gender === 'f', trade: r.preset })], text, r.name);
}

// 8. The three small nights with Clyde alone. The fourth, sm_law_file, is left out: ten players and 8,000 characters, at about the eighth hour.
for (const id of ['sm_gang_letter', 'sm_gang_wheel', 'sm_gang_third_floor']) {
  const m = missions.get(id); g = group(id, m.title, false, 'A small night while Bonnie is in jail');
  const walk = (o, scene) => { if (Array.isArray(o)) return o.forEach(x => walk(x, scene)); if (!o || typeof o !== 'object') return; const now = o.objective || o.prompt || o.label || scene;
    for (const [k, v] of Object.entries(o)) if ((k === 'say' || k === 'lines') && Array.isArray(v)) { for (const l of v) if (Array.isArray(l) && typeof l[1] === 'string') mission(g, m, l, now, l[0] === 'clyde' ? 'quiet, alone without her' : ''); } else walk(v, now); };
  walk(m.stages, m.title);
}

const out = groups.filter(g => g.lines.length), lines = out.flatMap(g => g.lines), chars = lines.reduce((n, l) => n + l.text.length, 0), wait = waiting.reduce((n, l) => n + l.text.length, 0);
if (new Set(lines.map(l => l.file)).size !== lines.length) throw Error('a file twice');
fs.writeFileSync(path.join(REC, 'fifth_lines.json'), JSON.stringify({ released: RELEASED, lines: lines.length, characters: chars, soon: out.filter(g => g.soon).reduce((n, g) => n + g.characters, 0), most: MOST, waiting, left, own, kinds: KINDS, people, missions: out }, null, 1) + '\n');
for (const g of out) { console.log(g.mission.padEnd(22), String(g.lines.length).padStart(3), 'recordings', String(g.characters).padStart(6), 'characters', g.soon ? ' first two hours' : ''); if (process.argv[2] === 'count') for (const l of g.lines) console.log('   ', (l.kind || l.person || l.who).padEnd(14), l.how.padEnd(34), l.text); }
console.log(`${lines.length} recordings, ${new Set(lines.map(l => l.text)).size} texts, ${chars} characters, about ${Math.round(chars * PER)} credits of ${CREDITS}; ${waiting.length} waiting for a correction (${wait} characters)`);
for (const t of gone) console.log('no longer in the game, or changed: ' + t);
if (chars + wait > MOST) { console.log(`too long: ${chars + wait} of ${MOST}`); process.exitCode = 1; }
