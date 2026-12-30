"""Surface compositor: takes a recorded tile (geo.py) or a sculpted height field and works out colour, roughness, metal, normal, occlusion and height.
Everything repeats exactly at the tile edge. Lengths are metres, colours are linear light inside and sRGB in the file. Row 0 is the top of the picture."""
import numpy as np, os, json, zlib, time
from PIL import Image, ImageFile
ImageFile.MAXBLOCK = 1 << 27
Image.MAX_IMAGE_PIXELS = None
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); GEO = os.path.join(ROOT, '.tmp', 'matgeo')
OUT = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'materials')
PATTERN = __import__('re').compile('wallpaper|rug|tile|ceiling|linoleum|terrazzo|marble_floor|sidewalk|limestone_a|limestone_r|concrete_board|shingles|pinstripe|herringbone|ticking|print|tar_roof|bark')
FULL = 4096; N = 4096; W = 1.; NAME = ''; G = None

def begin(name, size, geo=None, res=None):
    global N, W, NAME, G; N = res or N; W = size; NAME = name; G = None
    if geo: G = Geo(geo)
    return G
def rng(s): return np.random.default_rng(zlib.crc32((NAME + '/' + str(s)).encode()))
def xy():
    t = (np.arange(N, dtype='f4') + .5) / N * W; return t[None, :], (W - t)[:, None]    # x right, y up, metres

# ---------- noise
def fb(key, beta=1.8, big=None, small=None, ax=1., ay=1.):
    """Repeating noise, mean 0, std 1. big/small: longest and shortest wavelength in metres. ax, ay > 1 stretch it along x or y. beta: 0 white, 1 rough, 2+ smooth."""
    lo = max(1., W / (big or W)); hi = int(min(FULL // 2, np.ceil(W / (small or 2.2 * W / FULL) * max(1, 1 / min(ax, ay))))); r = rng(key)
    ky, kx = np.r_[0:hi + 1, -hi:0].astype('f4')[:, None], np.arange(hi + 1, dtype='f4')[None]; q = np.hypot(kx * ax, ky * ay); a = np.where((q >= lo) & (q <= W / (small or 1e-9)), np.maximum(q, .5) ** -beta, 0).astype('f4'); a[0, 0] = 0
    if a.max() == 0: return np.zeros((N, N), 'f4')
    c = (r.standard_normal(a.shape, 'f4') + 1j * r.standard_normal(a.shape, 'f4')) * a; F = np.zeros((N, N // 2 + 1), 'c8'); h = min(hi, N // 2 - 1); F[:h + 1, :h + 1] = c[:h + 1, :h + 1]; F[-h:, :h + 1] = c[-h:, :h + 1]
    o = np.fft.irfft2(F, (N, N)); s = np.sqrt((np.abs(a) ** 2).sum() * 4); full = np.sqrt((a[:, 1:] ** 2).sum() * 4 + (a[:, 0] ** 2).sum() * 2); return (o * (N * N / full)).astype('f4')
def u(x, k=1.): return .5 + .5 * np.tanh(np.asarray(x) * .8 * k)
def sm(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def ridge(x, w=.5): return np.exp(-np.abs(x) / w)
def samp(img, px, py):
    """Bilinear repeating read; px, py in pixels of img (row direction = py)."""
    n = img.shape[0]; px, py = np.broadcast_arrays(px, py); out = np.empty(px.shape + img.shape[2:], 'f4'); flat_ = img.reshape((n * n,) + img.shape[2:])
    for a in range(0, len(px), 64):          # in strips that fit the processor's cache
        q = np.s_[a:a + 64]; x, y = px[q], py[q]; i = np.floor(x); j = np.floor(y); fx = (x - i).astype('f4'); fy = (y - j).astype('f4'); i = i.astype('i4') % n; j = (j.astype('i4') % n) * n; i1 = i + 1; i1[i1 == n] = 0; j1 = j + n; j1[j1 == n * n] = 0
        if img.ndim == 3: fx = fx[..., None]; fy = fy[..., None]
        p = flat_[j + i]; r = flat_[j1 + i]; p = p + (flat_[j + i1] - p) * fx; r = r + (flat_[j1 + i1] - r) * fx; out[q] = p + (r - p) * fy
    return out
def warp(img, dx, dy):
    """Shifts a picture by dx, dy metres."""
    p = np.arange(N, dtype='f4'); k = N / W; return samp(img, p[None] + dx * k, p[:, None] - dy * k)
def cells(key, size, jit=.9, ax=1., ay=1.):
    """Repeating cell pattern. Returns distance to the nearest and second nearest point (metres, measured
    across the cell when ax or ay stretches it) and a random number per cell."""
    nx = max(2, round(W / size / ax)); ny = max(2, round(W / size / ay)); r = rng(key); ox = r.random((ny, nx), 'f4') * jit + (1 - jit) / 2; oy = r.random((ny, nx), 'f4') * jit + (1 - jit) / 2; rid = r.random((ny, nx), 'f4')
    X = (np.arange(N, dtype='f4')[None] + .5) / N * nx; Yall = (np.arange(N, dtype='f4')[:, None] + .5) / N * ny; i = X.astype('i4'); A = np.empty((N, N), 'f4'); B = np.empty((N, N), 'f4'); DD = np.empty((N, N), 'f4'); kx = np.float32(W / nx / size / ax); ky = np.float32(W / ny / size / ay)
    for s0 in range(0, N, 64):
        Y = Yall[s0:s0 + 64]; j = Y.astype('i4'); a = np.full((len(Y), N), 9., 'f4'); b = a.copy(); d = np.zeros((len(Y), N), 'f4')
        for dj in (-1, 0, 1):
            for di in (-1, 0, 1):
                ii = (i + di) % nx; jj = (j + dj) % ny; qx = (i + di + ox[jj, ii] - X) * kx; qy = (j + dj + oy[jj, ii] - Y) * ky; q = qx * qx + qy * qy; m = q < a; b = np.where(m, a, np.minimum(b, q)); d = np.where(m, rid[jj, ii], d); a = np.where(m, q, a)
        q = np.s_[s0:s0 + 64]; A[q] = np.sqrt(a) * size; B[q] = np.sqrt(b) * size; DD[q] = d
    return A, B, DD
def dots(key, size, rmin, rmax, keep=1., soft=.25):
    """Scattered round marks, 0..1, sizes in metres."""
    a, _, d = cells(key, size, .8); q = np.mod(d * 57.31, 1); r = rmin + (rmax - rmin) * q ** 2.5; return np.where(np.mod(d * 13.7, 1) < keep, 1 - sm(1 - soft, 1 + soft, a / r), 0).astype('f4'), d
def blur(x, r, ry=None):
    """Gaussian blur, radius (std) in metres."""
    k = np.fft.rfftfreq(N).astype('f4') * N / W; q = np.fft.fftfreq(N).astype('f4') * N / W; ry = r if ry is None else ry
    return np.fft.irfft2(np.fft.rfft2(np.asarray(x, 'f4')) * np.exp(-2 * np.pi ** 2 * ((k * r)[None] ** 2 + (q * ry)[:, None] ** 2)), (N, N)).astype('f4')
def run(mask, length):
    """Drags a mask downwards, fading over length metres (rain streaks)."""
    p = np.arange(N) / N * W; k = np.exp(-p / length); k /= k.sum(); return np.fft.irfft(np.fft.rfft(mask, axis=0) * np.fft.rfft(k)[:, None], N, axis=0).astype('f4')
def strokes(key, n, length, width, angle=0., spread=3.2, bend=.3, val=None):
    """Thin fibres, hairs or scratches summed into a picture (about 1 on a single stroke). width is the std of its profile in metres."""
    r = rng(key); px = N / W; L = r.uniform(.4, 1.3, n) * length; m = max(8, int(length * 1.3 * px / 1.2)); m = min(m, 900); t = np.linspace(-.5, .5, m, dtype='f4')[None]; th = (angle + r.normal(0, 1, n) * spread if spread < 3 else r.uniform(0, np.pi, n))[:, None]; b = r.normal(0, bend, n)[:, None]
    a = th + b * t * 2; ds = L[:, None] / m; x = (r.random(n)[:, None] * W + np.cumsum(np.cos(a) * ds, 1)) * px; y = (r.random(n)[:, None] * W + np.cumsum(np.sin(a) * ds, 1)) * px
    v = (np.ones(n) if val is None else val(r, n))[:, None] * ds * px * np.minimum(1, 6 * (.5 - np.abs(t)) + .1); o = np.zeros(N * N, 'f4'); i = np.floor(x).astype('i8'); j = np.floor(y).astype('i8'); fx = x - i; fy = y - j; v = np.broadcast_to(v, x.shape)
    for di, dj, w in ((0, 0, (1 - fx) * (1 - fy)), (1, 0, fx * (1 - fy)), (0, 1, (1 - fx) * fy), (1, 1, fx * fy)): o += np.bincount((((j + dj) % N) * N + (i + di) % N).ravel(), (w * v).ravel(), N * N).astype('f4')
    s = max(width, .45 / px); return blur(o.reshape(N, N), s) / 1. * min(1, s * px * 2.5 / 1.2) if True else o

# ---------- colour
def lin(h):
    c = np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)]) / 255; return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4).astype('f4')
def flat(h): return np.broadcast_to(lin(h), (N, N, 3)).copy()
def mix(a, b, t):
    a = lin(a) if isinstance(a, str) else a; b = lin(b) if isinstance(b, str) else b; t = np.asarray(t, 'f4'); t = t[..., None] if t.ndim == 2 else t; return a + (b - a) * t
def ramp(t, *stops):
    """Colour along t (0..1): stops are (position, 'rrggbb')."""
    p = [s[0] for s in stops]; c = np.array([lin(s[1]) for s in stops]); v = np.linspace(0, 1, 4096); L = np.stack([np.interp(v, p, c[:, k]) for k in range(3)], -1).astype('f4'); return L[(np.clip(t, 0, 1) * 4095 + .5).astype('u2')]
def tone(c, k): k = np.asarray(k, 'f4'); return c * (k[..., None] if k.ndim == 2 else k)
def lum(c): return c @ np.array([.2126, .7152, .0722], 'f4')
def level(c, target, sat=1.):
    """Calibrates the mean reflectance to a measured value."""
    l = lum(c)[..., None]; c = l + (c - l) * sat; return c * (target / float(lum(c).mean()))

# ---------- recorded geometry
class Geo:
    def __init__(s, name):
        n0 = next((q for q in (N, 4096, 2048, 1024, 512) if q >= N and os.path.exists(os.path.join(GEO, f'{name}_{q}.npz'))), N); f = os.path.join(GEO, f'{name}_{n0}.npz')
        if not os.path.exists(f): import subprocess; subprocess.run([os.path.join(ROOT, 'tools', 'blender.sh'), os.path.join(ROOT, 'assets-src/materials/geo.py'), str(N), name], check=True, stdout=subprocess.DEVNULL)
        d = dict(np.load(f)); global W
        if n0 > N:
            k = n0 // N
            for q in ('z', 'nx', 'ny', 'nz'): d[q] = d[q].astype('f4').reshape(N, k, N, k).mean((1, 3))
            for q in ('lx', 'ly', 'rid', 'part', 'obj'): d[q] = d[q][k // 2::k, k // 2::k]
        W = float(d['W']); s.z = d['z']; s.n = np.stack([d['nx'], d['ny'], d['nz']], -1).astype('f4'); s.lx = d['lx']; s.ly = d['ly']; s.rid = d['rid'].astype('f4'); s.part = d['part'].astype('f4'); s.obj = d['obj'].astype('f4')
        for _ in range(2):        # edge pixels hold averages of two pieces: give them to the higher one
            key = s.rid + s.obj * 7 + s.part * 31; eq = sum((np.roll(key, k, a) == key).astype('i1') for k, a in ((1, 0), (-1, 0), (1, 1), (-1, 1))); bad = eq < 2; best = np.full((N, N), -9e9, 'f4'); src = [s.rid, s.obj, s.part, s.lx, s.ly]; new = [q.copy() for q in src]
            for k, a in ((1, 0), (-1, 0), (1, 1), (-1, 1)):
                zz = np.where(np.roll(bad, k, a), -9e9, np.roll(s.z, k, a)); m = bad & (zz > best); best = np.where(m, zz, best)
                for q, o in zip(new, src): q[m] = np.roll(o, k, a)[m]
            s.rid, s.obj, s.part, s.lx, s.ly = new
        s.part = np.rint(s.part)
    def r(s, k):
        """A further random number per piece."""
        return np.mod(np.floor((s.rid + s.obj * .37) * 2048 + .5) * (.61803399 + k * .4142135) + k * .317, 1).astype('f4')
    def tex(s, img, k=0, turn=False, slide=True):
        """Reads a picture in each piece's own coordinates, shifted per piece, so that grain and stains stop at its edges."""
        q = N / W; a, b = (s.ly, s.lx) if turn else (s.lx, s.ly); return samp(img, a * q + (s.r(k + 11) * N if slide else 0), -b * q + (s.r(k + 12) * N if slide else 0))

def slope(h):
    """d/dx, d/dy (y up) of a height in metres."""
    k = N / W / 2; return (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * k, (np.roll(h, 1, 0) - np.roll(h, -1, 0)) * k
def small(a, n): f = N // n; return a.reshape(n, f, n, f).mean((1, 3)) if f > 1 else a
def big(a): n = a.shape[0]; p = (np.arange(N, dtype='f4') + .5) * n / N - .5; return samp(a, p[None], p[:, None])
def occlusion(h, reach=.03, strength=1.):
    """Share of the sky each point sees, from the height (horizon search in 12 directions)."""
    n = min(N, 2048); z = small(h, n); px = n / W; o = np.zeros_like(z)
    for i in range(12):
        t = i / 12 * 2 * np.pi; m = np.zeros_like(z); last = None
        for q in np.geomspace(1.5, max(3, reach * px), 7):
            d = (int(round(np.cos(t) * q)), int(round(np.sin(t) * q)))
            if d == last or d == (0, 0): continue
            last = d; m = np.maximum(m, (np.roll(z, d, (1, 0)) - z) * px / np.hypot(*d))
        o += 1 / (1 + m * m)                     # cos^2 of the horizon angle
    return np.clip(big(o / 12), 0, 1) ** strength
def cavity(h, r): """Positive in hollows narrower than r metres, in metres."""; return blur(h, r) - h

# ---------- output
def _png16(a, f): Image.fromarray((np.clip(a, 0, 1) * 65535 + .5).astype('u2')).save(f, compress_level=6)
def save(col, rough, metal=0., detail=None, h=None, ao=None, reach=.03, alpha=None, tags=(), notes='', phys='', opaque=True, out=None):
    """detail: extra relief in metres on top of the recorded geometry. h: whole height when there is no recorded geometry."""
    d = out or (OUT if N == FULL else os.path.join(ROOT, '.tmp', 'matprev')); os.makedirs(os.path.join(d, NAME), exist_ok=True); f = os.path.join(d, NAME, NAME)
    if G is not None and h is None:
        nz = np.maximum(G.n[..., 2], .12); sx, sy = -G.n[..., 0] / nz, -G.n[..., 1] / nz; H = G.z
        if detail is not None: a, b = slope(detail); sx = sx + a; sy = sy + b; H = H + detail
    else: H = np.asarray(h, 'f4'); sx, sy = slope(H)
    l = np.sqrt(sx * sx + sy * sy); c = np.where(l > 2.5, (2.5 + np.minimum(l - 2.5, 40) * .05) / np.maximum(l, 1e-6), 1); sx = sx * c; sy = sy * c; q = 1 / np.sqrt(1 + sx * sx + sy * sy)
    n = np.stack([-sx * q, sy * q, q], -1)       # green points down the picture: DirectX
    ao = occlusion(H, reach) if ao is None else ao; rough = np.clip(np.broadcast_to(np.asarray(rough, 'f4'), (N, N)), .03, 1); metal = np.clip(np.broadcast_to(np.asarray(metal, 'f4'), (N, N)), 0, 1)
    col = np.clip(col, 0.004, .9); s = np.where(col <= .0031308, col * 12.92, 1.055 * col ** (1 / 2.4) - .055); dit = np.random.default_rng(1).random((N, N, 1), 'f4')
    to8 = lambda a: np.clip(a * 255 + dit, 0, 255).astype('u1'); size = 0
    def jpg(a, x, q, mb):
        cap = mb * 1e6 * (N / FULL) ** 2 * (1 if N == FULL else 2); im = Image.fromarray(a)
        for k in (q, q - 5, q - 10, q - 15, q - 20, q - 26):      # the finest quality that fits the size budget
            im.save(f + x, quality=k, subsampling=0)
            if os.path.getsize(f + x) <= cap: break
    if alpha is None: jpg(to8(s), '_basecolor.jpg', 92, 4.6)
    else: Image.fromarray(np.dstack([to8(s), (np.clip(alpha, 0, 1) * 255 + .5).astype('u1')])).save(f + '_basecolor.png', compress_level=7)
    jpg(to8(n * .5 + .5 - .5 / 255), '_normal.jpg', 92, 5.2); jpg(to8(np.stack([ao, rough, metal], -1) - .3 / 255), '_orm.jpg', 87, 2.2)
    lo, hi = float(np.quantile(H, .0005)), float(np.quantile(H, .9995)); 
    for k in (2048, 1024):                      # relief changes slowly; 2048 where that stays small
        hs = small(H, min(N, k)); _png16(np.rint((hs - lo) / max(hi - lo, 1e-9) * 511) / 511, f + '_height.png')
        if os.path.getsize(f + '_height.png') < 3.6e6: break
    files = sorted(x for x in os.listdir(os.path.join(d, NAME))); size = sum(os.path.getsize(os.path.join(d, NAME, x)) for x in files)
    L = lum(col); info = dict(name=NAME, size_m=[round(W, 4), round(W, 4)], res=N, height_m=round(hi - lo, 5), height_zero=round(float((np.median(H) - lo) / max(hi - lo, 1e-9)), 3), albedo_mean=[round(float(v), 4) for v in col.reshape(-1, 3).mean(0)], luminance=round(float(L.mean()), 4), roughness_mean=round(float(rough.mean()), 3), roughness_range=[round(float(v), 3) for v in np.quantile(rough, [.02, .98])], metallic_mean=round(float(metal.mean()), 3),
        phys=phys, normal_format='directx', tags=list(tags) + (['pattern'] if h is not None and PATTERN.search(NAME) else []), notes=notes, mb=round(size / 1e6, 1), maps={x[len(NAME) + 1:].split('.')[0]: f'{NAME}/{x}' for x in files}); json.dump(info, open(f + '.json', 'w'), indent=1)
    print('SURFACE', NAME, N, info['mb'], 'MB lum', info['luminance'], 'rough', info['roughness_mean'], 'relief mm', round(info['height_m'] * 1000, 2), flush=True)
