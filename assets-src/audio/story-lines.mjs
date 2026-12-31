// The spoken lines of the main story in the order of the story, for recording: node assets-src/audio/story-lines.mjs
// Writes recordings/story_lines.json: one entry a mission, its lines with file name, speaker, text and what happens. Lines that are recorded already are marked.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
import { lineId, personOf, wordings } from './line-id.mjs';
const here = path.dirname(fileURLToPath(import.meta.url)), REC = path.join(here, 'recordings');
const read = n => { const d = JSON.parse(fs.readFileSync(path.join(here, '../../unreal/BonnieClyde/Content/Data', n + '.json'))); return Array.isArray(d) ? d : Object.values(d); };
// What everybody plays first is recorded too, with the lines of all ten characters.
const ALSO = ['gv_opening', 'bk_grapevine'];
// Lines that are in the game already count as recorded, also on a computer without the takes.
const have = new Set(read('voices').map(l => l.id));
const seen = new Map(), out = []; let all = 0, chars = 0;
for (const m of read('missions').filter(m => m.id.startsWith('st_') || ALSO.includes(m.id)).sort((a, b) => a.id < b.id ? -1 : 1)) {
  const lines = [];
  const walk = (o, scene) => {
    if (Array.isArray(o)) return o.forEach(x => walk(x, scene));
    if (!o || typeof o !== 'object') return;
    const now = o.objective || o.prompt || o.label || scene;
    for (const [k, v] of Object.entries(o)) {
      if ((k === 'say' || k === 'lines') && Array.isArray(v)) for (const l of v) {
        if (!Array.isArray(l) || typeof l[1] !== 'string') continue;
        for (const { who, text: words } of wordings(l)) {
          let file = lineId(words) + '.wav'; const text = words.trim(), first = seen.get(file);
          if (first && personOf(first.who) === personOf(who)) continue;
          if (first) {
            // The same words from somebody else: a recording of their own, vo_<hash>_<cast id>.
            const own = lineId(words, who) + '.wav'; if (seen.has(own)) continue;
            (first.others ||= []).push(personOf(who)); file = own;
          }
          // "Bonnie Parker" is her voice over the pictures of the opening: the same person, close to the microphone, talking to nobody in particular.
          const over = who === 'Bonnie Parker', e = { file, who: over ? 'bonnie' : who, text, scene: now || '' }; if (over) e.over = true; if (first) e.like = first.file; if (/[{}<>%]/.test(text)) e.placeholder = true;
          if (have.has(file.slice(0, -4)) || fs.existsSync(path.join(REC, file))) e.done = true; seen.set(file, e); lines.push(e); all++; chars += text.length;
        }
      } else walk(v, now);
    }
  };
  walk(m.stages, m.title); walk(Object.fromEntries(Object.entries(m).filter(([k]) => k !== 'stages')), m.title);
  if (lines.length) out.push({ mission: m.id, title: m.title, characters: lines.reduce((n, l) => n + l.text.length, 0), lines });
}
fs.writeFileSync(path.join(REC, 'story_lines.json'), JSON.stringify({ lines: all, characters: chars, missions: out }, null, 1) + '\n');
let sum = 0; for (const m of out) { sum += m.characters; console.log(m.mission.padEnd(26), String(m.lines.length).padStart(3), 'lines', String(m.characters).padStart(6), 'characters, together', sum); }
console.log(all, 'lines', chars, 'characters', [...seen.values()].filter(l => l.placeholder).length, 'with placeholders', [...seen.values()].filter(l => l.others).length, 'said by more than one person, which makes', [...seen.values()].filter(l => l.like).length, 'more recordings;', [...seen.values()].filter(l => !l.done).length, 'not recorded,', [...seen.values()].filter(l => !l.done).reduce((n, l) => n + l.text.length, 0), 'characters');
