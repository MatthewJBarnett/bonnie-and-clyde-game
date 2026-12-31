// The file name for a recording of a line of dialogue: node assets-src/audio/line-id.mjs "Get in the car." [cast id]
// vo_<hash of the text>.wav is the voice of the one it was written for. When somebody else may say the same words, their recording is vo_<hash>_<cast id>.wav, for example
// vo_1a2b3c4d_buck.wav. The game takes the second kind first, and the first kind only for its own speaker (BCVoiceLines.cpp has the same rules).
// Put the take, 48 kHz 16-bit mono, in assets-src/audio/recordings under that name and run voices.mjs: it replaces the murmur wherever the story says the line.
import { pathToFileURL } from 'node:url';

/** The ten of data/cast.js. */
export const CAST = ['clyde', 'bonnie', 'buck', 'blanche', 'dillinger', 'floyd', 'nelson', 'kelly', 'ma_barker', 'st_clair'];
/** The same person, telling over the pictures. */
const TELLING = { 'Bonnie Parker': 'bonnie', 'Clyde Barrow': 'clyde', Henry: 'henry_methvin', Cumie: 'cumie' };
export const personOf = who => TELLING[who] || who;
const slug = who => personOf(who).toLowerCase().replace(/[^a-z0-9]+/g, '_');

export function lineId(text, who) {
  let h = 2166136261;
  for (const b of new TextEncoder().encode(text.trim())) h = Math.imul(h ^ b, 16777619);
  return 'vo_' + (h >>> 0).toString(16).padStart(8, '0') + (who ? '_' + slug(who) : '');
}

/** The words without the name of a player, which nobody can record ten times over. DropNames in BCMissionCrew.cpp. */
export function nameless(text) {
  let t = text.replaceAll(' "{full}."', '');
  for (let at = t.indexOf('{other}'); at >= 0; at = t.indexOf('{other}')) {
    let from = at, to = at + 7; const starts = at === 0 || (at >= 2 && t[at - 1] === ' ' && '.!?'.includes(t[at - 2]));
    if (starts) { while (to < t.length && ',.!?:'.includes(t[to])) to++; while (t[to] === ' ') to++; }
    else if (to < t.length && ',.!?'.includes(t[to])) { if (t[from - 1] === ' ') from--; if (t[from - 1] === ',') from--; }
    else if (t[to] === ' ') to++;
    t = t.slice(0, from) + t.slice(to);
    if (starts && from < t.length) t = t.slice(0, from) + t[from].toUpperCase() + t.slice(from + 1);
  }
  return t.trim();
}

/** Everything that may be heard for one line [speaker, text, { any, <cast id>: text, as, if, unless }], who says it with it. First the one it was written for. */
export function wordings(l) {
  const [who, text, o] = l, more = o && typeof o === 'object' ? o : {}, out = [{ who, text }], cast = CAST.includes(who);
  const own = Object.entries(more).filter(([k, t]) => typeof t === 'string' && !['any', 'as', 'if', 'unless'].includes(k));
  // One of the ten says it in words of their own. Somebody else says to one of the ten something of its own.
  for (const [id, t] of own) out.push({ who: cast ? id : who, text: t });
  if (more.any) {
    const t = typeof more.any === 'string' ? more.any : text;
    if (!cast) out.push({ who, text: t }); else for (const id of CAST) if (id !== who && !own.some(([k]) => k === id)) out.push({ who: id, text: t });
  }
  return out.filter(w => typeof w.text === 'string').map(w => ({ who: w.who, text: nameless(w.text) }));
}
if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href && process.argv[2]) console.log(lineId(process.argv[2], process.argv[3]) + '.wav');
