// A small talking machine for the radio: phonemes to speech through five resonators in a row, the way Klatt described it in 1980.
// Heard through a narrow-band AM set. It is not an actor: a real recording saved as recordings/<name>.wav replaces a line.
import { h, kit, SR } from './book.mjs';

// kind: v vowel, d glide or liquid, n nasal, f fricative, z voiced fricative, p stop, b voiced stop, h breath
// [kind, F1, F2, F3, milliseconds, noise centre, noise width, noise level]; diphthongs name their two ends
const P = {
  AA: ['v', 720, 1100, 2500, 125], AE: ['v', 660, 1700, 2450, 125], AH: ['v', 600, 1200, 2450, 75], AO: ['v', 580, 880, 2500, 125], EH: ['v', 540, 1800, 2500, 95],
  ER: ['v', 470, 1300, 1650, 110], IH: ['v', 400, 1950, 2600, 70], IY: ['v', 290, 2250, 2950, 105], UH: ['v', 440, 1050, 2300, 75], UW: ['v', 310, 950, 2250, 105], AX: ['v', 500, 1450, 2450, 50],
  AY: ['AA', 'IH', 155], EY: ['EH', 'IY', 140], OW: ['AO', 'UW', 135], AW: ['AA', 'UH', 155], OY: ['AO', 'IY', 160],
  W: ['d', 300, 700, 2200, 65], Y: ['d', 280, 2200, 2950, 55], R: ['d', 380, 1150, 1550, 65], L: ['d', 370, 1000, 2650, 65],
  M: ['n', 250, 1050, 2200, 70], N: ['n', 250, 1500, 2500, 65], NG: ['n', 250, 2100, 2700, 75],
  S: ['f', 320, 1500, 2550, 100, 5600, 2600, .32], SH: ['f', 320, 1800, 2500, 105, 3000, 1500, .42], F: ['f', 320, 1100, 2100, 85, 4200, 6000, .1], TH: ['f', 320, 1400, 2500, 80, 5200, 6000, .08],
  Z: ['z', 280, 1500, 2550, 75, 5400, 2600, .16], ZH: ['z', 280, 1800, 2500, 75, 3000, 1500, .2], V: ['z', 280, 1100, 2100, 55, 4000, 6000, .05], DH: ['z', 300, 1400, 2500, 42, 5000, 6000, .04],
  P: ['p', 300, 900, 2100, 85, 900, 1200, .5], T: ['p', 300, 1700, 2600, 80, 4300, 2600, .6], K: ['p', 300, 1900, 2400, 90, 2000, 1000, .6],
  B: ['b', 260, 900, 2100, 65, 800, 900, .3], D: ['b', 260, 1700, 2600, 55, 3800, 2400, .3], G: ['b', 260, 1900, 2400, 65, 1900, 900, .35],
  CH: ['p', 300, 1800, 2500, 125, 3100, 1500, .8], JH: ['b', 270, 1800, 2500, 95, 3000, 1500, .4], HH: ['h', 0, 0, 0, 60],
};

const LEXICON = Object.fromEntries(`
a AX|about AX B AW1 T|after AE1 F T ER|again AX G EH1 N|air EH1 R|all AO1 L|along AX L AO1 NG|always AO1 L W EY Z|am AE1 M|and AE N D|any EH1 N IY|are AA R|armed AA1 R M D|as AE Z|at AE T|automobile AO1 T AX M AX B IY1 L|avoid AX V OY1 D
back B AE1 K|bandits B AE1 N D IH T S|bank B AE1 NG K|be B IY|beans B IY1 N Z|been B IH N|beef B IY1 F|before B IH F AO1 R|better B EH1 T ER|big B IH1 G|bird B ER1 D|black B L AE1 K|blow B L OW1|blowing B L OW1 IH NG|boise B OY1 S|border B AO1 R D ER|bottle B AA1 T AX L|bread B R EH1 D|bridge B R IH1 JH|bring B R IH1 NG|broadcasting B R AO1 D K AE S T IH NG|brother B R AH1 DH ER|brought B R AO1 T|bushel B UH1 SH AX L|by B AY
call K AO1 L|came K EY1 M|car K AA1 R|cars K AA1 R Z|cattle K AE1 T AX L|cents S EH1 N T S|city S IH1 T IY|close K L OW1 Z|coffee K AO1 F IY|come K AH1 M|coming K AH1 M IH NG|corn K AO1 R N|cotton K AA1 T AX N|county K AW1 N T IY
dallas D AE1 L AX S|dark D AA1 R K|day D EY1|dealer D IY1 L ER|deputies D EH1 P Y AX T IY Z|do D UW|doctor D AA1 K T ER|dollar D AA1 L ER|dollars D AA1 L ER Z|door D AO1 R|down D AW1 N|drive D R AY1 V|driver D R AY1 V ER|driving D R AY1 V IH NG|dust D AH1 S T
early ER1 L IY|east IY1 S T|eight EY1 T|evening IY1 V N IH NG|every EH1 V R IY
farm F AA1 R M|farmers F AA1 R M ER Z|fast F AE1 S T|feed F IY1 D|feel F IY1 L|feet F IY1 T|fifty F IH1 F T IY|five F AY1 V|folks F OW1 K S|for F AO R|ford F AO1 R D|four F AO1 R|friend F R EH1 N D|friends F R EH1 N D Z|from F R AH M
gibsland G IH1 B Z L AE N D|give G IH1 V|go G OW1|going G OW1 IH NG|good G UH1 D|governor G AH1 V ER N ER|ground G R AW1 N D
had HH AE D|hands HH AE1 N D Z|hard HH AA1 R D|has HH AE Z|have HH AE V|he HH IY|head HH EH1 D|hear HH IY1 R|heard HH ER1 D|heavy HH EH1 V IY|help HH EH1 L P|here HH IY1 R|highway HH AY1 W EY|his HH IH Z|hogs HH AO1 G Z|home HH OW1 M|hot HH AA1 T|hour AW1 ER|house HH AW1 S|hundred HH AH1 N D R AX D
if IH F|in IH N|inside IH N S AY1 D|is IH Z|it IH T
joplin JH AA1 P L IH N|just JH AH1 S T
keep K IY1 P|kitchen K IH1 CH AX N|knew N UW1|know N OW1
last L AE1 S T|law L AO1|light L AY1 T|lightning L AY1 T N IH NG|listening L IH1 S AX N IH NG|little L IH1 T AX L|long L AO1 NG|louisiana L UW IY Z IY AE1 N AX
man M AE1 N|market M AA1 R K IH T|may M EY|me M IY|men M EH1 N|milk M IH1 L K|miners M AY1 N ER Z|miss M IH1 S|missouri M IH Z UH1 R IY|money M AH1 N IY|more M AO1 R|morning M AO1 R N IH NG|mother M AH1 DH ER|mud M AH1 D|music M Y UW1 Z IH K|my M AY
name N EY1 M|need N IY1 D|neighbor N EY1 B ER|never N EH1 V ER|new N UW1|news N UW1 Z|next N EH1 K S T|night N AY1 T|nine N AY1 N|no N OW1|north N AO1 R TH|not N AA1 T|now N AW1
o'clock AX K L AA1 K|of AX V|off AO1 F|officers AO1 F IH S ER Z|oil OY1 L|oklahoma OW K L AX HH OW1 M AX|old OW1 L D|on AA N|one W AH1 N|or AO R|out AW1 T|over OW1 V ER
panhandle P AE1 N HH AE N D AX L|people P IY1 P AX L|police P AX L IY1 S|poor P UH1 R|pound P AW1 N D|pray P R EY1|price P R AY1 S
rain R EY1 N|ranger R EY1 N JH ER|red R EH1 D|relief R IH L IY1 F|remember R IH M EH1 M B ER|report R IH P AO1 R T|reported R IH P AO1 R T AX D|rich R IH1 CH|river R IH1 V ER|road R OW1 D|roads R OW1 D Z|robbed R AA1 B D|run R AH1 N
said S EH1 D|saw S AO1|say S EY1|says S EH1 Z|sedan S AX D AE1 N|seen S IY1 N|seven S EH1 V AX N|she SH IY|sheets SH IY1 T S|sheriff SH EH1 R IH F|shoes SH UW1 Z|shots SH AA1 T S|six S IH1 K S|sleep S L IY1 P|small S M AO1 L|so S OW|some S AH M|south S AW1 TH|state S T EY1 T|station S T EY1 SH AX N|stay S T EY1|steps S T EH1 P S|stole S T OW1 L|stop S T AA1 P|stopped S T AA1 P T|stopping S T AA1 P IH NG|storm S T AO1 R M|sun S AH1 N
take T EY1 K|teach T IY1 CH|tell T EH1 L|ten T EH1 N|texas T EH1 K S AX S|than DH AE N|that DH AE T|the DH AX|their DH EH R|them DH EH M|there DH EH R|they DH EY|think TH IH1 NG K|this DH IH S|three TH R IY1|time T AY1 M|to T UW|today T UW D EY1|told T OW1 L D|tomorrow T UW M AA1 R OW|tonic T AA1 N IH K|tonight T UW N AY1 T|took T UH1 K|town T AW1 N|traffic T R AE1 F IH K|trouble T R AH1 B AX L|twelve T W EH1 L V|twenty T W EH1 N T IY|two T UW1
under AH1 N D ER|up AH1 P
wait W EY1 T|was W AA Z|watch W AA1 CH|water W AO1 T ER|we W IY|weather W EH1 DH ER|well W EH1 L|went W EH1 N T|were W ER|west W EH1 S T|wet W EH1 T|what W AA1 T|wheat W IY1 T|when W EH N|where W EH1 R|while W AY1 L|who HH UW1|will W IH L|wind W IH1 N D|with W IH TH|woman W UH1 M AX N|women W IH1 M AX N|work W ER1 K|worth W ER1 TH|thirty TH ER1 T IY|too T UW1|warm W AO1 R M|hurt HH ER1 T|holes HH OW1 L Z|put P UH1 T|i AY|own OW1 N|mothers M AH1 DH ER Z|wash W AA1 SH|enough IH N AH1 F|then DH EH1 N|her HH ER|us AH S|power P AW1 ER|left L EH1 F T|such S AH1 CH|gone G AO1 N|quiet K W AY1 AX T|word W ER1 D|get G EH1 T|see S IY1|calling K AO1 L IH NG
yellow Y EH1 L OW|you Y UW|your Y AO R`
  .split(/[|\n]/).filter(Boolean).map(e => { const [w, ...p] = e.trim().split(/\s+/); return [w, p]; }));

/** Text to a list of phoneme events; throws on a word the lexicon does not have. */
function plan(text, o) {
  const events = [], words = text.toLowerCase().split(/\s+/).filter(Boolean);
  let phrase = 0;
  const pause = ms => events.push({ k: '_', ms });
  words.forEach((raw, i) => {
    const word = raw.replace(/[^a-z']/g, ''), stop = /[.!?,;:]$/.exec(raw)?.[0], ph = LEXICON[word];
    if (!ph) throw new Error('speech: no such word in the lexicon: ' + word);
    const final = !!stop || i === words.length - 1;
    ph.forEach((p, j) => {
      const id = p.replace(/\d/, ''), stress = /1/.test(p), d = P[id];
      const ends = typeof d[1] === 'string', ms = (ends ? d[2] : d[4]) * (stress ? 1.12 : .92) * (final && j >= ph.length - 2 ? 1.35 : 1) / o.rate;
      events.push({ k: id, ms, stress, word: i, phrase });
    });
    if (stop) { pause((/[,;:]/.test(stop) ? 190 : 420) / o.rate); events.push({ k: '|', q: stop === '?' }); phrase++; }
  });
  return events;
}

/** voice: { f0, scale, rate, breath, rasp }. Returns samples at 48 kHz, dry. */
export function speak(name, text, voice = {}) {
  const o = { f0: 118, scale: 1, rate: 1, breath: .03, swing: 1, ...voice }, r = kit.rng('say:' + name), ev = plan(text, o);
  const sounds = ev.filter(e => e.k !== '|'), total = sounds.reduce((s, e) => s + e.ms, 0) / 1000 + .3, n = Math.round(total * SR);
  const STEP = 48, frames = Math.ceil(n / STEP) + 2;
  // One frame a millisecond: pitch, voicing, breath, noise, formants
  const T = { f0: new Float32Array(frames), av: new Float32Array(frames), ah: new Float32Array(frames), af: new Float32Array(frames), fc: new Float32Array(frames).fill(3000), bw: new Float32Array(frames).fill(2000), F1: new Float32Array(frames), F2: new Float32Array(frames), F3: new Float32Array(frames), nz: new Float32Array(frames) };
  const count = {}; for (const e of sounds) if (e.k !== '_') count[e.phrase] = (count[e.phrase] || 0) + 1;
  let t = 40, seen = 0, phrase = -1, last = [500, 1500, 2500];
  const target = k => { const d = P[k]; return [d[1], d[2], d[3]]; };
  sounds.forEach((e, i) => {
    const len = Math.max(8, Math.round(e.ms)), d = P[e.k];
    if (e.k === '_') { for (let q = 0; q < len; q++) for (const [z, f] of ['F1', 'F2', 'F3'].entries()) T[f][t + q] = last[z]; t += len; return; }
    if (e.phrase !== phrase) { phrase = e.phrase; seen = 0; }
    const at = seen++ / count[phrase], accent = e.stress ? .13 * o.swing : 0, two = typeof d[1] === 'string', kind = two ? 'v' : d[0];
    let a = two ? target(d[0]) : kind === 'h' ? (() => { const nx = sounds[i + 1]; const q = nx && P[nx.k]; return q ? target(typeof q[1] === 'string' ? q[0] : nx.k) : last; })() : target(e.k), b = two ? target(d[1]) : a;
    for (let q = 0; q < len; q++) {
      const x = q / len, g = t + q; if (g >= frames) break;
      const m = two ? Math.min(1, Math.max(0, (x - .25) / .5)) : 0;
      for (const [z, f] of ['F1', 'F2', 'F3'].entries()) T[f][g] = a[z] + (b[z] - a[z]) * m;
      T.f0[g] = o.f0 * (1.14 - .26 * at * o.swing + accent * Math.sin(Math.PI * Math.min(1, x * 1.2)));
      if (kind === 'v') T.av[g] = e.stress ? 1 : .8; else if (kind === 'd') T.av[g] = .62; else if (kind === 'n') { T.av[g] = .5; T.nz[g] = 1; }
      else if (kind === 'h') T.ah[g] = .5;
      else if (kind === 'f' || kind === 'z') { T.af[g] = d[7] * Math.min(1, Math.sin(Math.PI * x) * 1.8); T.fc[g] = d[5]; T.bw[g] = d[6]; if (kind === 'z') T.av[g] = .3; }
      else {
        // Stops: silence (or a voiced hum), then the burst, then a breath into the vowel
        const open = e.k === 'CH' || e.k === 'JH' ? .42 : kind === 'p' ? .55 : .68;
        if (x < open) T.av[g] = kind === 'b' ? .16 : 0;
        else { T.fc[g] = d[5]; T.bw[g] = d[6]; T.af[g] = d[7] * (e.k === 'CH' || e.k === 'JH' ? Math.sin(Math.PI * Math.min(1, (x - open) / (1 - open))) : Math.exp(-(x - open) * len / 9)); if (kind === 'p') T.ah[g] = .28 * (x - open) / (1 - open); }
      }
    }
    last = b; t += len;
  });
  const smooth = (a, ms) => { const k = 1 - Math.exp(-1 / ms); let y = a[0]; for (let i = 0; i < a.length; i++) { y += (a[i] - y) * k; a[i] = y; } y = a[a.length - 1]; for (let i = a.length - 1; i >= 0; i--) { y += (a[i] - y) * k; a[i] = y; } };
  for (let i = 1; i < frames; i++) { if (!T.f0[i]) T.f0[i] = T.f0[i - 1]; if (!T.F1[i]) for (const f of ['F1', 'F2', 'F3']) T[f][i] = T[f][i - 1] || 1000; }
  T.f0[0] = T.f0[1] || o.f0; for (const f of ['F1', 'F2', 'F3']) T[f][0] = T[f][1];
  smooth(T.f0, 22); for (const f of ['F1', 'F2', 'F3']) smooth(T[f], 11); smooth(T.av, 5); smooth(T.ah, 5); smooth(T.af, 1.2); smooth(T.nz, 5);

  const out = new Float32Array(n), reso = () => ({ a: 0, b: 0, c: 0, y1: 0, y2: 0 });
  const set = (z, f, bw) => { const c = -Math.exp(-2 * Math.PI * bw / SR), b = 2 * Math.exp(-Math.PI * bw / SR) * Math.cos(2 * Math.PI * Math.min(f, SR * .45) / SR); z.b = b; z.c = c; z.a = 1 - b - c; };
  const run = (z, x) => { const y = z.a * x + z.b * z.y1 + z.c * z.y2; z.y2 = z.y1; z.y1 = y; return y; };
  const glot = reso(), chain = [reso(), reso(), reso(), reso(), reso()], zero = reso(); set(glot, 0, 380);
  const fr = { x1: 0, x2: 0, y1: 0, y2: 0, b0: 0, a1: 0, a2: 0 };
  let ph = 0, jitter = 1, prev = 0, f0 = o.f0, s = o.scale;
  for (let i = 0; i < n; i++) {
    const g = (i / STEP) | 0;
    if (i % STEP === 0) {
      f0 = T.f0[g];
      set(chain[0], T.F1[g] * s, 70 + 60 * T.nz[g]); set(chain[1], T.F2[g] * s, 95 + 90 * T.nz[g]); set(chain[2], T.F3[g] * s, 140 + 120 * T.nz[g]); set(chain[3], 3450 * s, 260); set(chain[4], 4300 * s, 320);
      const w = 2 * Math.PI * Math.min(T.fc[g] * s, 15000) / SR, al = Math.sin(w) / (2 * Math.max(.4, T.fc[g] / T.bw[g])), a0 = 1 + al; fr.b0 = al / a0; fr.a1 = -2 * Math.cos(w) / a0; fr.a2 = (1 - al) / a0;
    }
    ph += f0 * jitter / SR; let pulse = 0; if (ph >= 1) { ph -= 1; pulse = 1; jitter = 1 + (r() - .5) * (.012 + (o.rasp || 0)); }
    const flow = run(glot, pulse * 34), buzz = flow - prev; prev = flow;
    const noise = r() * 2 - 1;
    let x = buzz * 9 * T.av[g] + noise * (T.ah[g] * .11 + T.av[g] * o.breath * (ph < .5 ? 1 : .3));
    for (const z of chain) x = run(z, x);
    const nx = noise * T.af[g], fy = fr.b0 * nx - fr.b0 * fr.x2 - fr.a1 * fr.y1 - fr.a2 * fr.y2; fr.x2 = fr.x1; fr.x1 = nx; fr.y2 = fr.y1; fr.y1 = fy;
    out[i] = x + fy * .62;
  }
  h.hp(out, 70); h.pk(out, 2600, 1, 4);
  return h.norm(h.fade(out, .01, .05), .9);
}

/** What the set in the dashboard or on the shelf makes of it: narrow, squeezed, a little broken up. */
export function onAir(b, r) {
  h.hp(b, 260); h.lp(b, 3600, .8); h.pk(b, 1500, 1, 4);
  let e = 0; for (let i = 0; i < b.length; i++) { const v = Math.abs(b[i]); e += (v - e) * (v > e ? .02 : .0004); b[i] /= .22 + e * 1.6; }
  h.sat(h.norm(b, .9), 1.6); h.lp(b, 4200);
  h.mix(b, h.bp(h.wn(b.length / SR, r), 2300, .5), .012);
  return h.norm(b, .9);
}
