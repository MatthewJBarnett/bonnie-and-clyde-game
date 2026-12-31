"""Numbers of the recorded voices, for moods.py: python3 assets-src/people/voice_numbers.py <SourceArt/audio/voices>   writes voice_numbers.json beside this file.
For each vo_*.wav: s seconds without the pauses, l loudness (dB, median of the spoken parts), v how far loud and soft lie apart (dB), e effort: 1 to 4 kHz against below 1 kHz (dB; a raised voice has more),
f pitch (half tones over 55 Hz), r reach of the pitch (half tones between the 10th and 90th of a hundred), m movement of the pitch (half tones a second), g pitch of the last third against the first, u share with a tone (a whisper has little).
Needs numpy. About two minutes on four cores; only new files are measured again."""
import sys, os, json, wave, numpy as np
from concurrent.futures import ProcessPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, 'voice_numbers.json')
def measure(path):
    with wave.open(path) as w: rate = w.getframerate(); x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(np.float32).reshape(-1, w.getnchannels()).mean(1) / 32768
    hop, n = rate // 100, rate // 25; k = max(1, (len(x) - n) // hop); F = np.lib.stride_tricks.sliding_window_view(np.pad(x, (0, n + hop)), n)[::hop][:k] * np.hanning(n); F = F.astype(np.float32)
    db = 10 * np.log10((F ** 2).mean(1) + 1e-9); on = db > np.percentile(db, 95) - 28; P = np.abs(np.fft.rfft(F, 2 * n)) ** 2; hz = np.fft.rfftfreq(2 * n, 1 / rate); low = P[:, (hz > 80) & (hz < 1000)].sum(1); high = P[:, (hz >= 1000) & (hz < 4000)].sum(1)
    # pitch by the autocorrelation, below 900 Hz
    Q = np.where(hz < 900, P, 0); ac = np.fft.irfft(Q)[:, :n]; win = np.fft.irfft(np.abs(np.fft.rfft(np.hanning(n), 2 * n)) ** 2)[:n]; ac = ac / (ac[:, :1] + 1e-12) / (win / win[0] + 1e-3); a, b = int(rate / 450), int(rate / 65); seg = ac[:, a:b]
    top = seg.max(1); first = np.argmax(seg > .88 * top[:, None], 1); j = np.array([i + int(np.argmax(s[i:i + a // 2 + 1])) for i, s in zip(first, seg)]); tone = on & (top > .55); f = 12 * np.log2(rate / (a + j) / 55)
    if tone.sum() > 8:
        mid = np.median(f[tone]); keep = tone & (np.abs(f - mid) < 11); g = f[keep]; step = np.diff(f); near = keep[1:] & keep[:-1] & (np.abs(step) < 1.5); t = len(g) // 3 or 1
        pitch = (np.median(g), np.percentile(g, 90) - np.percentile(g, 10), np.abs(step[near]).mean() * 100 if near.any() else 0, np.median(g[-t:]) - np.median(g[:t]))
    else: pitch = (0, 0, 0, 0)
    return [round(float(v), 2) for v in (on.sum() / 100, np.median(db[on]), np.percentile(db[on], 90) - np.percentile(db[on], 25), 10 * np.log10(high[on].sum() / (low[on].sum() + 1e-9) + 1e-9), *pitch, tone.sum() / max(1, on.sum()))]
if __name__ == '__main__':
    src = sys.argv[1]; old = json.load(open(OUT))['files'] if os.path.exists(OUT) and '--all' not in sys.argv else {}
    names = sorted(f[:-4] for f in os.listdir(src) if f.startswith('vo_') and f.endswith('.wav')); todo = [n for n in names if n not in old]
    with ProcessPoolExecutor(3) as pool: old.update(zip(todo, pool.map(measure, [os.path.join(src, n + '.wav') for n in todo], chunksize=16)))
    with open(OUT, 'w') as f: f.write('{"order": "s l v e f r m g u", "files": {\n' + ',\n'.join(json.dumps(n) + ': ' + json.dumps(old[n]) for n in names) + '\n}}\n')
    print(len(names), 'voices,', len(todo), 'measured,', os.path.getsize(OUT) // 1024, 'KB')
