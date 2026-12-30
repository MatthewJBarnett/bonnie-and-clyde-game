"""Makes the textures of BCEnvironment with numpy. python assets-src/environment/textures.py (needs numpy, pillow)
T_CloudNoise: 128 x 128 x 64 tiling volume as an 8 x 8 sheet. R billows (Perlin-Worley), G B A Worley noise two, four and eight times finer.
T_Moon: the near side, north up. T_MilkyWay: equirectangular, right ascension 0 to 24 h left to right, north up."""
import numpy as np, os
from PIL import Image
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'unreal', 'BonnieClyde', 'SourceArt', 'environment'); os.makedirs(OUT, exist_ok=True)
rng = np.random.default_rng(1932); NX, NZ = 128, 64
z, y, x = np.meshgrid(np.arange(NZ) / NZ, np.arange(NX) / NX, np.arange(NX) / NX, indexing='ij')
def worley(n):
    """1 at the feature points, 0 far away. n cells along each side, tiling."""
    pts = rng.random((n, n, n, 3)); c = np.stack([z, y, x], -1) * n; i = np.floor(c).astype(int); f = c - i; best = np.full(x.shape, 9.)
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            for d in (-1, 0, 1): j = (i + (a, b, d)) % n; best = np.minimum(best, (((a, b, d) + pts[j[..., 0], j[..., 1], j[..., 2]] - f) ** 2).sum(-1))
    return np.clip(1 - np.sqrt(best), 0, 1)
def perlin(n):
    g = rng.normal(size=(n, n, n, 3)); g /= np.linalg.norm(g, axis=-1, keepdims=True); c = np.stack([z, y, x], -1) * n; i = np.floor(c).astype(int); f = c - i; u = f * f * f * (f * (f * 6 - 15) + 10); s = 0
    for a in (0, 1):
        for b in (0, 1):
            for d in (0, 1): j = (i + (a, b, d)) % n; w = np.abs(1 - a - u[..., 0]) * np.abs(1 - b - u[..., 1]) * np.abs(1 - d - u[..., 2]); s = s + w * (g[j[..., 0], j[..., 1], j[..., 2]] * (f - (a, b, d))).sum(-1)
    return s
norm = lambda v, lo=.5, hi=99.5: np.clip((v - np.percentile(v, lo)) / (np.percentile(v, hi) - np.percentile(v, lo)), 0, 1)
P = norm(sum(perlin(4 * 2 ** o) * .5 ** o for o in range(4))); W = [worley(n) for n in (4, 8, 16, 32)]
fbm = lambda k: norm(W[k] * .625 + W[min(k + 1, 3)] * .25 + W[min(k + 2, 3)] * .125)
R = norm(np.clip((P - (fbm(0) - 1) * .75) / 1.75, 0, 1)); V = np.stack([R, fbm(1), fbm(2), norm(W[3])], -1)
sheet = V.reshape(8, 8, NX, NX, 4).transpose(0, 2, 1, 3, 4).reshape(8 * NX, 8 * NX, 4); Image.fromarray((sheet * 255 + .5).astype('u1'), 'RGBA').save(os.path.join(OUT, 'T_CloudNoise.png'), optimize=True)

def smooth2(shape, cell):
    n = (max(2, int(shape[0] / cell)), max(2, int(shape[1] / cell))); return np.asarray(Image.fromarray(rng.random(n).astype('f4')).resize((shape[1], shape[0]), Image.BICUBIC))
def fractal(shape, cell, o=5): return norm(sum(smooth2(shape, max(1.5, cell / 2 ** k)) * .55 ** k for k in range(o)))
# ---- moon: seas in selenographic longitude (east positive), latitude, radius in degrees
S = 1024; v, u = np.mgrid[1:-1:S * 1j, -1:1:S * 1j] * 1.0; r2 = u * u + v * v; w = np.sqrt(np.clip(1 - r2, 0, 1)); lat = np.degrees(np.arcsin(np.clip(v, -1, 1))); lon = np.degrees(np.arctan2(u, w + 1e-9))
SEAS = [(-16, 33, 19, 1), (18, 28, 11.5, 1), (30, 8, 13, 1), (59, 17, 8.5, 1), (51, -8, 11, .85), (34, -15, 6.5, .9), (-17, -21, 11, .75), (-39, -24, 6.8, 1), (-23, -10, 6.5, .7), (-57, 18, 22, .85), (-45, 5, 16, .8), (-38, 42, 13, .7), (4, 13, 5, .75), (0, 2, 6, .4), (0, 56, 5, .55), (-22, 57, 6, .55), (22, 55, 6, .45), (87, -2, 6, .5), (-35, 57, 8, .4)]
def vec(lo, la): lo, la = np.radians(lo), np.radians(la); return np.array([np.cos(la) * np.sin(lo), np.sin(la), np.cos(la) * np.cos(lo)])
def away(lo, la): return np.degrees(np.arccos(np.clip(u * vec(lo, la)[0] + v * vec(lo, la)[1] + w * vec(lo, la)[2], -1, 1)))
warp = (fractal((S, S), 90) - .5) * 9; sea = np.zeros((S, S))
for lo, la, r, k in SEAS: sea = np.maximum(sea, k * np.clip((r - away(lo, la) + warp) / 3.5 + .5, 0, 1))
bright = .80 + .12 * (fractal((S, S), 60) - .5) + .10 * (fractal((S, S), 14) - .5); a = bright * (1 - .50 * sea) + .05 * sea * (fractal((S, S), 40) - .5)
for lo, la, r, reach, k in ((-11, -43, 2.2, 75, .30), (-20, 10, 2.2, 22, .30), (-38, 8, 1.3, 16, .26), (-47, 24, 1.1, 10, .4), (61, -9, 1.6, 14, .2), (39, -17, 1.2, 8, .15)):  # young craters with rays
    d = away(lo, la); c = vec(lo, la); e = np.cross([0, 1, 0], c); e /= np.linalg.norm(e); n = np.cross(c, e); ang = np.arctan2(u * n[0] + v * n[1] + w * n[2], u * e[0] + v * e[1] + w * e[2]); q = np.interp(ang, np.linspace(-np.pi, np.pi, 90), np.r_[(t := rng.random(89) ** 3), t[0]])
    a += k * np.exp(-(d / r) ** 2) + k * (.25 * np.exp(-d / (reach * .3)) + q * np.exp(-d / (reach * .45)) * (d < reach * 2))
for _ in range(1500):  # small craters: a bright rim
    lo, la, r = rng.uniform(-88, 88), np.degrees(np.arcsin(rng.uniform(-1, 1))), .35 + rng.pareto(2.6) * .5; c = vec(lo, la); px, py = int((c[0] + 1) / 2 * S), int((1 - c[1]) / 2 * S); m = int(r * 13) + 4; sl = np.s_[max(0, py - m):py + m, max(0, px - m):px + m]
    d = np.sqrt(np.maximum(0, (u[sl] - c[0]) ** 2 + (v[sl] - c[1]) ** 2 + (w[sl] - c[2]) ** 2)) * 57.3; a[sl] += .045 * np.exp(-((d - r) / (r * .3)) ** 2) - .03 * np.exp(-(d / (r * .7)) ** 2)
a = np.clip(a, .08, 1.15) / 1.15; Image.fromarray((np.where(r2 < 1.02, a, .5) ** (1 / 2.2) * 255).astype('u1'), 'L').convert('RGB').save(os.path.join(OUT, 'T_Moon.png'), optimize=True)
# ---- Milky Way from a model: disc, bulge, dust lane, a few known clouds
H, Wd = 1024, 2048; dec = np.radians(90 - (np.arange(H) + .5) / H * 180)[:, None]; ra = ((np.arange(Wd) + .5) / Wd * 2 * np.pi)[None]; X = np.stack([np.cos(dec) * np.cos(ra), np.cos(dec) * np.sin(ra), np.broadcast_to(np.sin(dec), (H, Wd))], -1)
G = np.array([[-.0548756, -.8734371, -.4838350], [.4941094, -.4448296, .7469822], [-.8676661, -.1980764, .4559838]]); g = X @ G.T; b = np.degrees(np.arcsin(np.clip(g[..., 2], -1, 1))); l = np.degrees(np.arctan2(g[..., 1], g[..., 0]))
f3 = lambda s, seed: np.asarray(Image.fromarray(np.random.default_rng(seed).random((int(180 / s), int(360 / s))).astype('f4')).resize((3600, 1800), Image.BICUBIC))
def onsky(s, seed): t = f3(s, seed).copy(); k = np.linspace(0, 1, 400)[None]; t[:, -400:] = t[:, -400:] * (1 - k) + t[:, :1] * k; return t[np.clip(((90 - b) * 10).astype(int), 0, 1799), np.clip(((l + 180) * 10).astype(int), 0, 3599)]
n = norm(sum(onsky(s, i + 3) * k for i, (s, k) in enumerate(((12, 1), (6, .6), (3, .4), (1.5, .3), (.8, .2))))); bw = b + (n - .5) * 9; wide = 6 + 3.5 * np.exp(-(l / 40) ** 2)
glow = (.30 + .45 * np.exp(-(np.abs(l) / 65) ** 2)) * np.exp(-np.abs(b) / wide) + .55 * np.exp(-((l / 9) ** 2 + ((b + 1) / 6) ** 2)) + .12 * np.exp(-np.abs(b) / 16)
for lo, la, r, k in ((79, 1, 9, .22), (27, -2, 5, .28), (6, -2, 4, .3), (-73, -1, 7, .3), (133, -2, 6, .06)): glow += k * np.exp(-(((l - lo + 180) % 360 - 180) ** 2 + (b - la) ** 2) / r ** 2)
lane = np.exp(-((b - 1.2 * np.sin(np.radians(l * 2)) - (n - .5) * 8) / 2.3) ** 2) * (.45 + .4 * np.exp(-(l / 60) ** 2)) + .5 * np.exp(-(((l - 28) / 24) ** 2 + ((b - 4) / 3.2) ** 2)) ; glow *= np.clip(1 - lane * (.4 + 1.1 * n), .12, 1) * (.75 + .5 * n)
img = np.clip(glow / np.percentile(glow, 99.9), 0, 1)[..., None] * np.array([1., .93, .84]); Image.fromarray((img ** (1 / 2.2) * 255).astype('u1')).save(os.path.join(OUT, 'T_MilkyWay.png'), optimize=True)
print({f: os.path.getsize(os.path.join(OUT, f)) for f in os.listdir(OUT)})
