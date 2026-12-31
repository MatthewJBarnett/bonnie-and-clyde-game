"""Flames and smoke as sheets of 8 x 8 pictures, worked out here with a small fluid solver: three thin slices of hot gas behind each other. Needs numpy, scipy, pillow.
    python3 assets-src/environment/fire_sheet.py <folder> [flame] [smoke]
T_FX_flame: 64 pictures of a fire that burns for ever, 2 seconds; the last goes over into the first. Red: light, green: heat (colour), blue: soot in front of what is behind.
T_FX_smoke: 64 pictures of one ball of smoke from its birth to its end. Red: cover, green: light from above, blue: light from below."""
import os, sys
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates, zoom
F = np.float32

class Gas:
    """Speed in cells a step, y upwards from row 0. Round about in x; above, a band that calms everything."""
    def __init__(s, w, h, seed, draught=0.):
        s.draught = draught; s.w, s.h, s.r = w, h, np.random.default_rng(seed); s.u = np.zeros((h, w), F); s.v = np.zeros((h, w), F); s.Y, s.X = np.mgrid[0:h, 0:w].astype(F)
        kx = 2 * np.pi * np.fft.rfftfreq(w)[None]; ky = 2 * np.pi * np.fft.fftfreq(h)[:, None]; s.kx, s.ky = kx, ky; s.k2 = kx * kx + ky * ky; s.k2[0, 0] = 1
        s.calm = np.clip((h - s.Y) / 40, 0, 1) * np.clip(s.Y / 3 + .3, 0, 1)
    def carry(s, q, y, x): return map_coordinates(q, (y, x), order=1, mode='grid-wrap').astype(F)
    def step(s, fields, lift, swirl):
        # From where does it come? Half a step back first.
        my, mx = s.Y - .5 * (s.v + s.draught), s.X - .5 * s.u; y = s.Y - s.carry(s.v, my, mx) - s.draught; x = s.X - s.carry(s.u, my, mx)
        out = [s.carry(q, y, x) for q in fields]; u, v = s.carry(s.u, y, x), s.carry(s.v, y, x); v += lift
        curl = np.gradient(v, axis=1) - np.gradient(u, axis=0); a = np.abs(curl); gy, gx = np.gradient(a); n = np.sqrt(gx * gx + gy * gy) + 1e-4; u += swirl * gy / n * curl; v -= swirl * gx / n * curl
        u *= s.calm; v *= s.calm; U, V = np.fft.rfft2(u), np.fft.rfft2(v); d = (s.kx * U + s.ky * V) / s.k2; s.u = np.fft.irfft2(U - s.kx * d, (s.h, s.w)).astype(F); s.v = np.fft.irfft2(V - s.ky * d, (s.h, s.w)).astype(F)
        return out

def smooth(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def sheet(tiles, path, size=256):
    out = np.zeros((8 * size, 8 * size, 3), np.uint8)
    for i, t in enumerate(tiles): out[i // 8 * size:(i // 8 + 1) * size, i % 8 * size:(i % 8 + 1) * size] = np.asarray(Image.fromarray((np.clip(t, 0, 1) * 255 + .5).astype(np.uint8)).resize((size, size), Image.LANCZOS))
    Image.fromarray(out).save(path); print('wrote', path, flush=True)

def flame_slice(seed, frames=64, over=16, sub=4, w=192, h=360):
    g = Gas(w, h, seed, 4.2); fuel = np.zeros((h, w), F); got = []; r = g.r; ph = r.uniform(0, 6.28, 8); wide = r.uniform(.17, .23); mid = w / 2 + r.uniform(-14, 14)
    # Eddies and thin places that go up with the gas: they bend the tongues and tear them.
    noise = lambda k: (lambda q: (q / q.std()).astype(F))(gaussian_filter(r.normal(size=(2 * h, w)), k, mode='wrap')); eddy = noise((26, 8)) * 9 + noise((13, 4)) * 2.2; ex, ey = np.gradient(eddy, axis=0), -np.gradient(eddy, axis=1); thin = noise((22, 3.2)) * .65 + noise((9, 1.8)) * .35; cut = lambda q, at: np.roll(q, int(at), 0)[:h]
    for n in range(170 + (frames + over) * sub):
        t = n / sub
        # The bed of the fire: hot patches that wander, now one is strong and now another.
        x = (g.X[0] - mid) / (w * wide); bed = np.exp(-x ** 4) * (.55 + .45 * np.sin(x * 4.1 + ph[0] + .21 * t) * np.sin(x * 2.3 + ph[1] - .13 * t)) * (.8 + .2 * np.sin(ph[2] + .37 * t))
        src = bed[None] * np.exp(-((g.Y - 9) / 10) ** 2); fuel = np.maximum(fuel, src.astype(F)); g.u += (src * (np.sin(ph[3] + .5 * t + x * 3)) * .22).astype(F)
        up = n * 5.0; push = .13 * smooth(6, 60, g.Y); g.u += (push * cut(ex, up)).astype(F); g.v += (push * cut(ey, up)).astype(F); hole = 1 + 2.2 * np.clip(cut(thin, up), -.36, 1.8) * smooth(10, 50, g.Y)
        hot = smooth(.05, .6, fuel); fuel, = g.step([fuel], .066 * hot * (.6 + .8 * smooth(.2, .9, fuel)), .0); fuel = np.clip(fuel - (.0100 + .032 * (1 - hot)) * hole * (1 + .9 * smooth(110, 260, g.Y) + 1.2 * smooth(.22, .42, np.abs(g.X - mid) / w)), 0, 1)
        if n >= 170 and (n - 170) % sub == 0: got.append(fuel[8:296].copy())
    a = got[:frames]
    for i in range(over): k = (i + 1) / (over + 1); a[i] = a[i] * k + got[frames + i] * (1 - k)
    return a
def flame(folder):
    s = [flame_slice(q) for q in (3, 8, 21, 34, 55)]; tiles = []; w = 192; root = smooth(-4, 44, np.arange(288).astype(F))[:, None]; edge = smooth(0, 14, np.minimum(np.arange(w), w - 1 - np.arange(w)).astype(F))[None]; top = smooth(0, 40, (287 - np.arange(288)).astype(F))[:, None]
    for i in range(64):
        light = 0; heat = 0; soot = 1
        for q in s:
            f = q[i]; f = np.minimum(gaussian_filter(f, .7), 1.35 * gaussian_filter(f, (5, 2.6))) * edge * top * root; # A sheet of fire is brightest at its skin, and thin where it is nearly burnt.
            b = smooth(.10, .34, f); e = b * (.42 + .58 * smooth(.9, .25, f)); light = light + e; heat = heat + e * f; soot = soot * (1 - .55 * b)
        heat = heat / (light + 1e-3); t = np.stack([1 - np.exp(-.8 * light), smooth(.12, .80, heat), 1 - soot], 2)[::-1]; t[:, :, :] *= 1; tiles.append(t)
    sheet(tiles, os.path.join(folder, 'T_FX_flame.png')); return tiles

def smoke_slice(seed, w=256, frames=64, sub=3):
    h = 256 + 176; g = Gas(w, h, seed); r = g.r; noise = lambda k: gaussian_filter(r.normal(size=(h, w)), k, mode='wrap'); n1 = noise(9); n1 /= n1.std(); n2 = noise(3.5); n2 /= n2.std()
    d = np.hypot(g.X - w / 2, g.Y - 92) / 46 + .16 * n1 + .07 * n2; rho = smooth(1.15, .75, d).astype(F); hot = rho.copy(); g.u += (n1 * .35).astype(F); g.v += (np.roll(n1, 40, 1) * .35).astype(F); got = []
    for n in range(frames * sub):
        rho, hot = g.step([rho, hot], .020 * hot, .10); hot *= .985; rho *= .9985
        if n % sub == 0:
            # Seen from a card that goes up with the ball.
            m = rho.sum(); cy = (rho * g.Y).sum() / m; cx = (rho * g.X).sum() / m; y, x = np.mgrid[0:256, 0:256].astype(F); got.append(map_coordinates(rho, (y - 128 + cy, x - 128 + cx), order=1, mode='constant'))
    return got
def smoke(folder):
    s = [smoke_slice(q) for q in (5, 11, 17, 23)]; tiles = []; y, x = np.mgrid[-1:1:256j, -1:1:256j]; rim = smooth(1, .72, np.hypot(x, y))
    for i in range(64):
        rho = sum(q[i] for q in s) / 4 * rim; rho = gaussian_filter(rho, 1.1); up = np.cumsum(rho[::-1], 0)[::-1] - rho; down = np.cumsum(rho, 0) - rho; soft = lambda q: gaussian_filter(np.exp(-q * .055), 2.5)
        # Folds: where it swells towards the eye it catches light.
        gy, gx = np.gradient(gaussian_filter(rho, 2.2)); tiles.append(np.stack([1 - np.exp(-5 * rho), np.clip(.15 + .85 * soft(up) - 5.0 * gy, 0, 1), np.clip(.05 + .95 * soft(down) + 5.0 * gy, 0, 1)], 2)[::-1])
    sheet(tiles, os.path.join(folder, 'T_FX_smoke.png')); return tiles
if __name__ == '__main__':
    todo = sys.argv[2:] or ['flame', 'smoke']; os.makedirs(sys.argv[1], exist_ok=True)
    if 'flame' in todo: flame(sys.argv[1])
    if 'smoke' in todo: smoke(sys.argv[1])
