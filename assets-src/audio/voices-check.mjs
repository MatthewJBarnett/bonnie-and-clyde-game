// Which lines of the story have no recording, or one of an older wording: node assets-src/audio/voices-check.mjs
// A scene with one such line murmurs from beginning to end, so this should print nothing before an app is made. Reads Content/Data only.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
process.argv[2] = ''; const { lineId } = await import('./line-id.mjs');
const DATA = path.join(path.dirname(fileURLToPath(import.meta.url)), '../../unreal/BonnieClyde/Content/Data'), read = n => JSON.parse(fs.readFileSync(path.join(DATA, n + '.json')));
const have = new Set(read('voices').map(l => l.id)), used = new Set(), missing = [];
const walk = (o, at) => {
  if (Array.isArray(o)) return o.forEach((x, i) => walk(x, `${at}/${i}`));
  if (!o || typeof o !== 'object') return;
  for (const [k, v] of Object.entries(o)) if ((k === 'say' || k === 'lines') && Array.isArray(v)) for (const l of v) {
    // [speaker, text, { any: text, <cast id>: text, as, if, unless }]
    const own = l[2] && typeof l[2] === 'object' ? Object.entries(l[2]).filter(([k, t]) => typeof t === 'string' && !['as', 'if', 'unless'].includes(k)).map(([, t]) => t) : [];
    for (const text of [l[1], ...own]) if (typeof text === 'string' && !/[{}]/.test(text)) { const id = lineId(text); used.add(id); if (!have.has(id)) missing.push(`${id}.wav  ${at}  ${l[0]}: ${text}`); }
  } else walk(v, `${at}/${k}`);
};
for (const m of Object.values(read('missions'))) if (m.id.startsWith('st_') || m.id === 'gv_opening' || m.id === 'bk_grapevine') walk(m, m.id);
for (const m of missing) console.log(m);
console.log(`${used.size} lines of the story, ${missing.length} without a recording, ${[...have].filter(id => !used.has(id)).length} recordings no longer said`);
if (missing.length) process.exitCode = 1;
