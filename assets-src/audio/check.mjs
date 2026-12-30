// Listens to every rendered file with numbers: silence, clipping, offset, clicks at loop seams, level, missing files. node assets-src/audio/check.mjs
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { loudest, peak, readWav, rms } from './wav.mjs';

const dir = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../../unreal/BonnieClyde/SourceArt/audio'), m = JSON.parse(fs.readFileSync(path.join(dir, 'manifest.json')));
let bad = 0, bytes = 0, files = 0; const say = (f, t) => { bad++; console.log(f + ': ' + t); };
for (const s of m.sounds) for (const f of s.files) {
  const file = path.join(dir, f); if (!fs.existsSync(file)) { say(f, 'missing'); continue; }
  files++; bytes += fs.statSync(file).size; if (fs.statSync(file).size > 49e6) say(f, 'over 49 MB');
  const w = readWav(file); if (w.rate !== m.rate) say(f, 'rate ' + w.rate);
  for (const c of w.channels) {
    const p = peak(c), l = s.loop ? rms(c) : loudest(c); let dc = 0; for (const v of c) dc += v; dc /= c.length;
    if (p > .97) say(f, 'peak ' + p.toFixed(3)); if (l < .012) say(f, 'nearly silent ' + l.toFixed(4)); if (Math.abs(dc) > .01) say(f, 'offset ' + dc.toFixed(3));
    if (s.loop) {
      // The step over the seam against the ordinary steps near it
      const n = c.length, step = Math.abs(c[0] - c[n - 1]); let most = 0; for (let i = 1; i < 2400; i++) most = Math.max(most, Math.abs(c[i] - c[i - 1]), Math.abs(c[n - i] - c[n - i - 1]));
      if (step > most * 1.5 + .01) say(f, `seam ${step.toFixed(3)}, usual ${most.toFixed(3)}`);
    } else if (Math.abs(c[c.length - 1]) > .02) say(f, 'cut off at ' + c[c.length - 1].toFixed(3));
  }
}
console.log(`${files} files, ${(bytes / 1e6).toFixed(0)} MB, ${bad} complaints`);
process.exitCode = bad ? 1 : 0;
