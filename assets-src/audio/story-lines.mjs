// The spoken lines of the main story in the order of the story, for recording: node assets-src/audio/story-lines.mjs
// Writes recordings/story_lines.json: one entry a mission, its lines with file name, speaker, text and what happens. Lines that are recorded already are marked.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
process.argv[2] = ''; const { lineId } = await import('./line-id.mjs');
const here = path.dirname(fileURLToPath(import.meta.url)), REC = path.join(here, 'recordings');
const read = n => { const d = JSON.parse(fs.readFileSync(path.join(here, '../../unreal/BonnieClyde/Content/Data', n + '.json'))); return Array.isArray(d) ? d : Object.values(d); };
// What everybody plays first is recorded too, with the lines of all ten characters.
const ALSO = ['gv_opening', 'bk_grapevine'];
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
        // [speaker, text, { any: text, <cast id>: text, as, if, unless }]: a line may have another wording for each of the ten.
        const own = l[2] && typeof l[2] === 'object' ? Object.entries(l[2]).filter(([w, t]) => typeof t === 'string' && !['as', 'if', 'unless'].includes(w)) : [];
        for (const [says, words] of [[l[0], l[1]], ...own]) {
          const file = lineId(words) + '.wav', text = words.trim(), who = says === 'any' ? l[0] : says;
          if (seen.has(file)) { if (seen.get(file).who !== who) seen.get(file).also = who; continue; }
          // "Bonnie Parker" is her voice over the pictures of the opening: the same person, close to the microphone, talking to nobody in particular.
          const over = who === 'Bonnie Parker', e = { file, who: over ? 'bonnie' : who, text, scene: now || '' }; if (over) e.over = true; if (/[{}<>%]/.test(text)) e.placeholder = true;
          if (fs.existsSync(path.join(REC, file))) e.done = true; seen.set(file, e); lines.push(e); all++; chars += text.length;
        }
      } else walk(v, now);
    }
  };
  walk(m.stages, m.title); walk(Object.fromEntries(Object.entries(m).filter(([k]) => k !== 'stages')), m.title);
  if (lines.length) out.push({ mission: m.id, title: m.title, characters: lines.reduce((n, l) => n + l.text.length, 0), lines });
}
fs.writeFileSync(path.join(REC, 'story_lines.json'), JSON.stringify({ lines: all, characters: chars, missions: out }, null, 1) + '\n');
let sum = 0; for (const m of out) { sum += m.characters; console.log(m.mission.padEnd(26), String(m.lines.length).padStart(3), 'lines', String(m.characters).padStart(6), 'characters, together', sum); }
console.log(all, 'lines', chars, 'characters', [...seen.values()].filter(l => l.placeholder).length, 'with placeholders', [...seen.values()].filter(l => l.also).length, 'shared by two speakers');
