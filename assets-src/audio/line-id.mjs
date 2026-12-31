// The file name for a recording of a line of dialogue: node assets-src/audio/line-id.mjs "Get in the car."
// Put the take, 48 kHz 16-bit mono, in assets-src/audio/recordings under that name and run voices.mjs: it replaces the murmur wherever the story says the line.
export function lineId(text) {
  let h = 2166136261;
  for (const b of new TextEncoder().encode(text.trim())) h = Math.imul(h ^ b, 16777619);
  return 'vo_' + (h >>> 0).toString(16).padStart(8, '0');
}
if (process.argv[2]) console.log(lineId(process.argv[2]) + '.wav');
