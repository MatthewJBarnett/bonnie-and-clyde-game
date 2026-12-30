import fs from 'node:fs';
import path from 'node:path';

/** Writes 16-bit PCM with triangular dither. channels: one or two Float32Arrays. */
export function writeWav(file, channels, rate = 48000) {
  const n = channels[0].length, c = channels.length, out = Buffer.alloc(44 + n * c * 2);
  out.write('RIFF', 0); out.writeUInt32LE(36 + n * c * 2, 4); out.write('WAVEfmt ', 8); out.writeUInt32LE(16, 16);
  out.writeUInt16LE(1, 20); out.writeUInt16LE(c, 22); out.writeUInt32LE(rate, 24); out.writeUInt32LE(rate * c * 2, 28);
  out.writeUInt16LE(c * 2, 32); out.writeUInt16LE(16, 34); out.write('data', 36); out.writeUInt32LE(n * c * 2, 40);
  let s = 12345;
  const rnd = () => { s = (Math.imul(s, 1103515245) + 12345) | 0; return (s >>> 8) / 16777216; };
  for (let i = 0, o = 44; i < n; i++) for (let k = 0; k < c; k++, o += 2) {
    const v = Math.round(channels[k][i] * 32767 + rnd() - rnd());
    out.writeInt16LE(v > 32767 ? 32767 : v < -32768 ? -32768 : v, o);
  }
  fs.mkdirSync(path.dirname(file), { recursive: true });
  fs.writeFileSync(file, out);
}

export function readWav(file) {
  const b = fs.readFileSync(file), c = b.readUInt16LE(22), n = b.readUInt32LE(40) / 2 / c, ch = [];
  for (let k = 0; k < c; k++) { const a = new Float32Array(n); for (let i = 0; i < n; i++) a[i] = b.readInt16LE(44 + (i * c + k) * 2) / 32768; ch.push(a); }
  return { channels: ch, rate: b.readUInt32LE(24), frames: n };
}

export const rms = a => { let s = 0; for (let i = 0; i < a.length; i++) s += a[i] * a[i]; return Math.sqrt(s / Math.max(1, a.length)); };
export const peak = a => { let m = 0; for (let i = 0; i < a.length; i++) { const v = Math.abs(a[i]); if (v > m) m = v; } return m; };
/** Loudest 50 ms, which is what a short sound is judged by. */
export function loudest(a, rate = 48000) {
  const w = Math.min(a.length, Math.round(rate * .05)); let s = 0, m = 0;
  for (let i = 0; i < a.length; i++) { s += a[i] * a[i]; if (i >= w) s -= a[i - w] * a[i - w]; if (s > m) m = s; }
  return Math.sqrt(m / w);
}
