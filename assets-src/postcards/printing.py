"""Prints the raw pictures of cards.py as photographs of the thirties. Needs numpy and Pillow: python3 assets-src/postcards/printing.py [id ..]
Orthochromatic film sees no red (brick and lips go dark, skies white), an uncoated lens lets light bleed, the paper has a white border, a warm black, dust and a bent corner."""
import glob, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.dirname(os.path.dirname(HERE)); RAW = os.path.join(REPO, '.tmp', 'postcards'); OUT = os.path.join(REPO, 'unreal', 'BonnieClyde', 'Content', 'Data', 'Postcards')
W, H, EDGE = 1536, 1024, 46


def blur(a, r):
    """Gauss in numpy: Pillow does not blur pictures of real numbers."""
    n = max(1, int(r * 3)); k = np.exp(-.5 * (np.arange(-n, n + 1) / r) ** 2); k = (k / k.sum()).astype('f4'); b = a.astype('f4')
    for ax in (0, 1): q = np.pad(b, [(n, n) if j == ax else (0, 0) for j in (0, 1)], mode='edge'); m = q.shape[ax]; f = np.fft.rfft(q, m + 2 * n, axis=ax) * np.fft.rfft(k, m + 2 * n)[(slice(None), None) if ax == 0 else (None, slice(None))]; q = np.fft.irfft(f, m + 2 * n, axis=ax); b = np.take(q, np.arange(2 * n, m), axis=ax)
    return b


def noise(r, shape, scale):
    h, w = shape; n = Image.fromarray(r.normal(size=(max(2, int(h / scale)), max(2, int(w / scale)))).astype('f4'), 'F'); return np.asarray(n.resize((w, h), Image.BICUBIC))


def develop(path, seed):
    r = np.random.default_rng(seed); w, h = W - 2 * EDGE, H - 2 * EDGE; im = Image.open(path).convert('RGB'); k = max(w / im.width, h / im.height); im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS); x, y = (im.width - w) // 2, (im.height - h) // 2
    a = (np.asarray(im.crop((x, y, x + w, y + h))) / 255.) ** 2.2; g = a @ np.array([.10, .42, .48])
    g = g / np.percentile(g, 98.5)                                                 # exposed for the highlights, like every snapshot
    glow = blur(np.clip(g - .72, 0, 2), 22); g = g + .34 * glow + .015            # halation and flare
    yy, xx = np.mgrid[:h, :w]; d = np.hypot((xx - w / 2) / (w / 2), (yy - h / 2) / (h / 2)); soft = blur(g, 2.6); t = np.clip((d - .55) / .75, 0, 1) ** 2; g = (blur(g, .7) * (1 - t) + soft * t) * (1 - .30 * np.clip(d - .25, 0, 2) ** 2)
    x_ = np.log2(np.maximum(g, .002) / .23); p = 1 / (1 + np.exp(-1.22 * x_)); p = .055 + .885 * p                # paper: soft toe and shoulder, no true black
    grain = noise(r, (h, w), 1.25) * .6 + noise(r, (h, w), 2.4) * .4; p = p + grain * .024 * np.sqrt(np.clip(p * (1.1 - p), 0, 1)) * 2
    p = p + noise(r, (h, w), 260) * .012                                       # uneven development
    return np.clip(p, 0, 1)


def paper(p, seed):
    r = np.random.default_rng(seed + 99); s = np.full((H, W), .945) + noise(r, (H, W), 1.6) * .006 + noise(r, (H, W), 420) * .008; s[EDGE:H - EDGE, EDGE:W - EDGE] = p
    m = Image.new('L', (W * 2, H * 2), 0); q = ImageDraw.Draw(m)
    for _ in range(26):                                                        # dust and hairs on the negative print white
        x, y, n = r.uniform(EDGE, W - EDGE) * 2, r.uniform(EDGE, H - EDGE) * 2, r.uniform(1, 3.2); q.ellipse((x, y, x + n, y + n), fill=170)
    for _ in range(4):
        x, y, a = r.uniform(EDGE, W - EDGE) * 2, r.uniform(EDGE, H - EDGE) * 2, r.uniform(0, 6.28); pts = [(x, y)]
        for _ in range(9): a += r.normal(0, .35); x += np.cos(a) * 11; y += np.sin(a) * 11; pts.append((x, y))
        q.line(pts, fill=95, width=2)
    x = r.uniform(.2, .8) * W * 2; q.line([(x + r.normal(0, 3), i * H * 2 / 8) for i in range(9)], fill=26, width=2)
    s = s + (1 - s) * np.asarray(m.resize((W, H), Image.LANCZOS)) / 255.
    c = Image.new('L', (W, H), 0); q = ImageDraw.Draw(c); cx, cy = (W, H) if seed % 2 else (0, H); n = r.uniform(60, 120); q.line([(cx - n if cx else n, cy), (cx, cy - n * r.uniform(.8, 1.3))], fill=150, width=2)       # a bent corner
    s = s + .22 * np.asarray(c.filter(ImageFilter.GaussianBlur(.8))) / 255. - .16 * np.asarray(c.filter(ImageFilter.GaussianBlur(4))) / 255.
    yy, xx = np.mgrid[:H, :W]; e = np.minimum(np.minimum(xx, W - xx), np.minimum(yy, H - yy)); s = s * (1 - .05 * np.exp(-e / 9.) - .05 * np.exp(-e / 120.))         # yellowed towards the edge
    s = np.clip(s, 0, 1); warm = np.stack([np.interp(s, [0, .5, 1], v) for v in ([.085, .545, .955], [.072, .505, .925], [.060, .445, .845])], -1); age = np.exp(-e / 60.)[..., None] * np.array([0, .012, .045]); return np.clip(warm - age, 0, 1)


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True); want = sys.argv[1:]
    for i, f in enumerate(sorted(glob.glob(os.path.join(RAW, 'postcard_*.jpg')))):
        n = os.path.basename(f)[9:-4]
        if want and n not in want: continue
        a = paper(develop(f, i + 5), i + 5); Image.fromarray((a * 255 + .5).astype('u1')).save(os.path.join(OUT, n + '.jpg'), quality=88, optimize=True); print(n, os.path.getsize(os.path.join(OUT, n + '.jpg')) // 1024, 'kB')
