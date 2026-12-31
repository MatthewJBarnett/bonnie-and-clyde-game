// The sixth list for recording: short chance remarks, so that nobody hears the same one again and again. node assets-src/audio/sixth-lines.mjs [count: with every line]
// Writes recordings/sixth_lines.json in the form of the fifth. `released` stays false until the coordinator says so: nobody records before.
// A sentence that the game no longer says falls off the list by itself and is named at the end.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
import { CAST, lineId } from './line-id.mjs'; import { KINDS } from './voice-kinds.mjs';
const RELEASED = false, here = path.dirname(fileURLToPath(import.meta.url)), REC = path.join(here, 'recordings'), GAME = path.join(here, '../../unreal/BonnieClyde');
/** role and event of src/content/dialogue_barks | mood | sentences. */
export const BARKS = `
civilian greet | friendly, in passing | Hello there. / Good day. / Hello, stranger. / Hello, neighbor. / How do you do? / Nice day today. / Pardon me, please. / Good to see you. / Hello. Going far? / You're new here. / Busy day today.
civilian greet time:morning | friendly, in passing | Morning! / Good morning to you. / You're up early.
civilian greet_night | low, tired | Evening. / Nice evening. / Good night, now. / Get home safe. / It's late. / Still up?
civilian bump | annoyed | Hey! / Careful! / Watch it! / Sorry.
civilian nearmiss | frightened, shouts | Hey! Slow down! / Are you crazy? / Look out, there! / Stop! Stop!
civilian flee | screams | Run! / Get inside! Now! / They're shooting! / This way! Hurry!
civilian body | shaken, aloud | There's somebody lying there! Are they dead? / We need a doctor! Quickly! / Oh, no. There's so much blood.
civilian phone | shouts | Where's the nearest telephone? Quickly! / I'm going to call the police!
civilian cower | screams | Please stop shooting! Please stop! / Somebody help us! Please! / I can't move! I'm too scared!
civilian greet_cold | afraid | Please leave me alone. / I have nothing to say to you.
civilian followed | uneasy | Are you following me? / Why are you walking behind me? / What do you want from me?
clerk greet | friendly, at work | Come in. / Hello, folks. / What'll it be? / Be right there. / Anything else today?
clerk sale | friendly, at work | Here you go. / Thank you kindly. / Come back soon. / All set. / Much obliged.
clerk robbed | shaken | It's all gone. / Oh, Lord. The till's empty. / Somebody get the marshal.
clyde idle | low, watchful | Everything all right? / Stay close to the car. / Nobody's looking at us. / I could eat something. / Let's not stay long. / Who's got the map? / I need a shave. / That's a nice car. / I haven't slept more than four hours. / I want to write to Mama tonight.
clyde drive_idle | over the engine | Hold on. / The road's bad here. / Nobody's behind us. / We need gas soon. / This is a good road. / Roll your window up. / Are you warm enough? / I know a shorter way. / That bridge is narrow. I'll slow down. / Listen to that engine. It runs well today.
clyde robbery | firm, not loud | Everybody stay calm. / Open the drawer, please. / Hands where I can see them.
clyde escaped | out of breath | I think we lost them. / That was close. / Nobody's behind us now.
clyde paid | content | Here's your share. / Put some away for later.
clyde hold | short | I'm staying here. / Go on. I'm watching.
clyde follow | short | I'm behind you. / After you.
clyde hurt | through his teeth | That hurt! / It's only my arm!
clyde recognised | low | They know us. Let's go. / That man knows my face.
bonnie idle | light, a little tired | I'm tired. / My feet hurt. / What time is it? / Is my hat straight? / I'd like some coffee. / Where's my notebook? / Don't go far. / It's pretty here. / I miss Mama. / Somebody left a newspaper. Let me read it first. / I wrote four lines today, and I like two of them.
bonnie drive_idle | over the engine | Are we nearly there? / Not so fast, honey. / I'm cold. / Can we stop a minute? / I'll read you something. / Give me the map. / The wind's in my hair. / Sing something, honey. / I can't read the map when you drive like this. / There was a sign back there. Did you read it?
bonnie robbery | friendly, nervous | Hands up, please! / Just the money, please. / Don't be scared.
bonnie escaped | laughing with relief | They're gone, honey. / I can breathe again.
bonnie paid | pleased | Is all that ours? / Let me count it.
bonnie hold | short | Hurry back. / I'll watch the street.
bonnie follow | short | I'm coming! / Not so fast!
bonnie hurt | in pain | I'm hurt! / Honey, I'm hit!
bonnie recognised | low | Somebody knows us. / They're staring at us.
buck idle | easy, loud | I'm hungry. / Got a cigarette? / What's for supper? / My back hurts. / Let me sit down a minute.
buck drive_idle | easy, loud | Move over a little. / I'm falling asleep. / Let me drive next. / Are we lost? / There's a cafe. Let's stop.
blanche idle | quiet, worried | Please wipe your feet. / I'd like to go home. / Is that door locked? / I'm a little cold. / Don't leave that gun on the table.
blanche drive_idle | worried | Watch the road, please. / Please slow down. / I feel a little sick. / Did you lock the door? / Is anybody following us?
dillinger idle | easy, amused | Nice little town. / Smile. Look friendly. / What's the hurry? / Where are the exits?
dillinger drive_idle | easy | Nice and easy. / Keep to the limit. / Turn the radio up. / These are good tires.
floyd idle | slow, kind | This is good soil. / I'm a little hungry. / Folks are kind here. / Listen to that bird.
floyd drive_idle | slow | Let that wagon pass. / It needs rain here. / No need to race. / That's a fine barn.
nelson idle | sharp | Hurry up! / What are you waiting for? / Don't call me kid. / I'm bored.
nelson drive_idle | sharp | Go faster! / Pass him! / Let me drive. / Who taught you this?
kelly idle | boastful, uneasy | How do I look? / Careful with my gun. / Is this suit too much? / I'd like a drink.
kelly drive_idle | uneasy | Mind my suit. / Not so fast, please. / Any police behind us? / I know a good hotel.
ma_barker idle | motherly, strict | Eat something, dear. / Put on a coat. / Wash your hands. / Don't slouch.
ma_barker drive_idle | motherly, strict | Both hands on the wheel. / Close that window, dear. / Is it far? / I need to stretch my legs.
st_clair idle | cool, exact | Stand up straight. / Be polite, please. / I am not impressed. / What does that cost?
st_clair drive_idle | cool | Slowly, please. / This road is terrible. / Where are we now? / Please watch the road.
`;
/** Written in C++: file | scene | mood | kinds | sentences. */
const CODE = `
BCLaw/Private/BCLawMan.cpp | They want to arrest you | shouts | policeman | Hands up! / Don't move! / Stop! Police! / Turn around! / On your knees! / Nobody move! / Stand where you are! / Put it down! / Get your hands up! / Don't be stupid! Stop! / Halt! / Stop, or we'll shoot!
BCLaw/Private/BCLawMan.cpp | You have given up | firm | policeman | Don't move. / Turn around. / Look at me. / That's better. Don't move.
BCLaw/Private/BCLawMan.cpp | There is shooting | shouts | policeman | Watch the door! / Keep your heads down! / Careful! They'll shoot! / Stay back! / Give up now! / It's over! Come out! / Wait for the others! / Don't let them move!
BCLaw/Private/BCLawMan.cpp | They search | half aloud | policeman | Quiet! Listen! / Nothing here. / Not here. / Keep looking. / Watch your step. / Try the next street. / Look over there. / Go slowly. / Anything? / Check again.
BCLaw/Private/BCLawMan.cpp | They ask questions afterward | polite, busy | deputy | Step back, please. / When was this? / Which way? / Did you see a car? / Stay calm, please. / Who called us?
BCLaw/Private/BCLawSubsystem.cpp | They have found you again | shouts | policeman | There! / That's them! / Over here! / I see them! / After them! / They're here!
BCLaw/Private/BCLawSubsystem.cpp | A policeman sees a gun, or your face | firm | policeman | Put that gun away! / No guns in the street! / Drop the gun! / I know you! Stop! / Wait. I've seen you before. / You there! Wait!
BCEconomy/Private/BCRobberySubsystem.cpp | Hands up | afraid | man woman | All right. All right. / Don't shoot, please. / Take it. Take it all. / I won't move. / I'll do it. / Please don't. / I've got my hands up!
BCEconomy/Private/BCRobberySubsystem.cpp | The safe | afraid | man | It's opening. Wait. / Please, I'm trying. / I'm turning it now. / I can't open it. Only the manager can. / I don't have the key.
BCEconomy/Private/BCRobberySubsystem.cpp | Somebody runs | screams | man woman | Somebody help us! / It's a holdup! / Let me out! / There's a robbery in there! / Help! They have guns!
`;
const rows = t => t.trim().split('\n').map(l => l.split(' | ')), read = n => Object.values(JSON.parse(fs.readFileSync(path.join(GAME, 'Content/Data', n + '.json')))), KIND = { civilian: ['man', 'woman'], clerk: ['man'] };
if (process.argv[1] && fileURLToPath(import.meta.url) === path.resolve(process.argv[1])) {
  const taken = new Set(['story', 'street', 'side', 'fifth'].flatMap(n => { const d = JSON.parse(fs.readFileSync(path.join(REC, n + '_lines.json'))); return [...(Array.isArray(d.lines) ? d.lines : []), ...(d.missions || []).flatMap(m => m.lines)].map(l => l.file); })), have = new Set(read('voices').map(l => l.id));
  const said = read('dialogue_barks'), groups = new Map(), gone = [], owner = new Map();
  const put = (id, title, l) => { if (taken.has(l.file) || have.has(l.file.slice(0, -4))) return; taken.add(l.file); const g = groups.get(id) || groups.set(id, { mission: id, title, soon: true, characters: 0, lines: [] }).get(id); g.lines.push(l); g.characters += l.text.length; };
  const people = () => { for (const [key, how, all] of rows(BARKS)) { const [role, event] = key.split(' '); for (const text of all.split(' / ')) {
    if (!said.some(r => r.role === role && (r.base || r.event) === event && r.lines.includes(text))) { gone.push(key + ': ' + text); continue; }
    if (!CAST.includes(role)) { for (const kind of KIND[role]) put('street', 'People in the street and behind counters', { file: lineId(text, kind) + '.wav', kind, who: KINDS[kind][0], text, scene: event, how }); continue; }
    // The first of the ten who says it has the plain name, everybody else their own.
    let file = lineId(text) + '.wav'; if (owner.has(file) || taken.has(file)) file = lineId(text, role) + '.wav'; else owner.set(file, role);
    const couple = ['clyde', 'bonnie'].includes(role); put(couple ? 'couple' : 'guests', couple ? 'Clyde and Bonnie' : 'The other eight', { file, who: role, text, scene: event, how });
  } } };
  const code = only => { for (const [file, scene, how, kinds, all] of rows(CODE)) if (file.startsWith('BCLaw') === only) { const source = fs.readFileSync(path.join(GAME, 'Source', file), 'utf8'); for (const text of all.split(' / ')) if (!source.includes(`"${text}"`)) gone.push(file + ': ' + text); else for (const kind of kinds.split(' ')) put(only ? 'police' : 'robbed', only ? 'Police' : 'People who are robbed', { file: lineId(text, kind) + '.wav', kind, who: KINDS[kind][0], text, scene, how }); } };
  // The order of recording: what is heard most comes first.
  code(true); people(); code(false);
  const ORDER = ['police', 'couple', 'street', 'robbed', 'guests'], missions = ORDER.map(id => groups.get(id)).filter(Boolean), lines = missions.reduce((n, g) => n + g.lines.length, 0), characters = missions.reduce((n, g) => n + g.characters, 0);
  fs.writeFileSync(path.join(REC, 'sixth_lines.json'), JSON.stringify({ released: RELEASED, lines, characters, missions }, null, 1) + '\n');
  if (process.argv[2] === 'count') for (const g of missions) for (const l of g.lines) console.log(g.mission.padEnd(8), l.file.padEnd(28), (l.kind || l.who).padEnd(12), l.text);
  let sum = 0; for (const g of missions) console.log(`${g.title}: ${g.lines.length} recordings, ${g.characters} characters, added up ${sum += g.characters}`);
  console.log(`${lines} recordings, ${characters} characters. ${RELEASED ? 'Released.' : 'Not released yet.'}`); for (const t of gone) console.log('no longer said: ' + t); if (gone.length) process.exitCode = 1;
}
