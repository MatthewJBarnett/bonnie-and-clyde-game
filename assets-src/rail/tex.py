"""Tileable PBR textures made with numpy. Grain, board joints and corrugation ridges always run along U.
Each maker returns (srgb colour HxWx3, roughness, metallic, height in metres, tile size in metres, boards per tile)."""
import numpy as np
def noise(n, seed, beta=2., au=1., av=1., lo=0):
    """Periodic power-law noise, flat histogram 0..1. au < 1 (or av > 1): streaks along u; av < 1: streaks along v."""
    r = np.random.default_rng(seed); f = np.fft.fft2(r.standard_normal((n, n)))
    ky = np.fft.fftfreq(n) * n; kx = np.fft.fftfreq(n) * n
    k = np.sqrt((kx[None, :] * av) ** 2 + (ky[:, None] * au) ** 2); k[0, 0] = 1
    a = k ** (-beta / 2.); a[k < lo] = 0; a[0, 0] = 0
    x = np.real(np.fft.ifft2(f * a)); o = np.empty(n * n); o[np.argsort(x.ravel(), kind='stable')] = np.linspace(0, 1, n * n); return o.reshape(n, n)
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def mix(a, b, t): t = t[..., None] if np.ndim(t) == 2 and (np.ndim(a) == 3 or np.ndim(b) == 3 or np.ndim(b) == 1) else t; return a * (1 - t) + b * t
def C(*c): return np.array(c, float)
def flat(n, c): return np.ones((n, n, 3)) * np.array(c, float)
def worley(n, cells, seed):
    r = np.random.default_rng(seed); p = r.random((cells, cells, 2)); idv = r.random((cells, cells))
    y, x = np.mgrid[0:n, 0:n] / n * cells; iy, ix = y.astype(int), x.astype(int); d1 = np.full((n, n), 9.); d2 = d1.copy(); ident = np.zeros((n, n))
    for dy in range(-2, 3):
        for dx in range(-2, 3):
            cy, cx = iy + dy, ix + dx; q = p[cy % cells, cx % cells]; d = np.hypot(cx + q[..., 0] - x, cy + q[..., 1] - y); m = d < d1
            d2 = np.where(m, d1, np.minimum(d2, d)); ident = np.where(m, idv[cy % cells, cx % cells], ident); d1 = np.where(m, d, d1)
    return d1, d2, ident
RUST = C(.36, .2, .12); RUST2 = C(.5, .29, .16); DUST = C(.5, .44, .36)

def steel(n=512, color=(.16, .16, .165), rust=.12, dust=.35, rough=.5, metal=0., seed=1, S=1.6):
    """Painted plate: orange-peel, chips that rust, dust film."""
    a, b, f, g = noise(n, seed, 2.6), noise(n, seed + 1, 2.), noise(n, seed + 2, .6), noise(n, seed + 3, 2.2, 1.6, 1)
    c = flat(n, color) * (1 + (a - .5)[..., None] * .13 + (f - .5)[..., None] * .07)
    d = ss(.35, 1, g) * dust; c = mix(c, DUST, d * .55)
    rust = rust * .55; m = ss(1 - rust, 1 - rust * .72, b * .62 + noise(n, seed + 4, 1.1) * .38 + .06) if rust > 0 else a * 0
    c = mix(c, mix(flat(n, RUST), RUST2, noise(n, seed + 5, 1.2)), m); halo = ss(1 - rust * 1.8, 1 - rust, b * .75 + .2) * .35 * (rust > 0); c = mix(c, RUST * .8, halo * (1 - m))
    r = rough + (a - .5) * .16 + d * .4 + (f - .5) * .08; r = r * (1 - m) + .9 * m
    return c, r, metal * (1 - m), (a - .5) * .0016 + (f - .5) * .0003 - m * .0007 + m * f * .0008, S, 1
def rusty(n=512, seed=11, S=1.4, bright=1., metal=.25):
    a, b, f = noise(n, seed, 2.2), noise(n, seed + 1, 1.7), noise(n, seed + 2, .7)
    c = mix(flat(n, (.23, .14, .1)), C(.45, .27, .16), a * .6 + f * .4); c = mix(c, C(.14, .115, .1), ss(.62, .85, b)) * bright
    return c, .82 + (f - .5) * .2, np.full((n, n), metal), (b - .5) * .002 + (f - .5) * .0009, S, 1
def bare(n=256, seed=21, S=.8, color=(.56, .55, .53), rough=.32):
    a, f, l = noise(n, seed, 2.2), noise(n, seed + 1, .8), noise(n, seed + 2, 1., .04, 1.)
    c = flat(n, color) * (.86 + .22 * a[..., None]); o = ss(.55, 1., noise(n, seed + 3, 1.7)) * .3; c = mix(c, C(.2, .16, .12), o)
    return c, rough + (a - .5) * .2 + o * .35 + (l - .5) * .1, 1 - o * .6, (l - .5) * .0002 + (a - .5) * .0006, S, 1
def boards(n=512, k=8, S=1.2, paint=None, peel=.15, wood=(.42, .37, .31), seed=31, gap=.006, rough=.85, dust=.25, gloss=None, bevel=.0, joint=False, wear=1.):
    """k boards per tile, grain along U. paint: sRGB or None for bare wood."""
    r = np.random.default_rng(seed); y, x = np.mgrid[0:n, 0:n] / n; bi = (y * k).astype(int) % k; by = (y * k) % 1; w = S / k
    g1 = noise(n, seed, 1.5, .05, 1.); g2 = noise(n, seed + 1, 1., .02, 1.); lowf = noise(n, seed + 2, 2.6); f = noise(n, seed + 3, .7)
    sh = r.integers(0, n, k); G = np.empty((n, n)); G2 = np.empty((n, n))
    for i in range(k): m = bi == i; G[m] = np.roll(g1, sh[i], 1)[m]; G2[m] = np.roll(g2, sh[i] // 2, 1)[m]
    tone = (.8 + .4 * r.random(k))[bi]; c = flat(n, wood) * tone[..., None] * (.62 + .5 * G[..., None] + .22 * G2[..., None]); warm = r.random(k)[bi]
    c = mix(c, c * C(1.12, .96, .8), warm * .6)
    for i in range(k):                                            # knots
        for q in range(r.integers(0, 3)):
            kx, ky = r.random(), (i + .25 + .5 * r.random()) / k; dx = (x - kx + .5) % 1 - .5; d = np.hypot(dx * S / .02, (y - ky) * S / .013); c = mix(c, C(.16, .11, .075), ss(1.5, .5, d) * .8)
    h = (G - .5) * .0016 + (G2 - .5) * .0011; R = np.full((n, n), rough) + (G - .5) * .1; edge = np.minimum(by, 1 - by) * w
    if paint is not None:
        pm = ss(peel, peel + .05, (G * .45 + lowf * .4 + f * .15) - .10 * ss(.018, 0, edge) * wear + (peel <= 0) * 9)
        pc = flat(n, paint) * (.93 + .1 * tone[..., None] * .8) * (.92 + .16 * lowf[..., None]) * (.96 + .08 * G2[..., None])
        c = mix(c, pc, pm); h = h * (1 - pm * .55) + pm * .0007; R = R * (1 - pm) + (gloss if gloss is not None else .62) * pm + (lowf - .5) * .1 * pm
    c = mix(c, DUST * .9, ss(.45, 1, noise(n, seed + 6, 2.2)) * dust * .5)
    if gap > 0:
        gm = ss(gap, gap * .35, edge); c = mix(c, C(.05, .042, .035), gm * .92); c = c * (1 - .28 * ss(.02, 0, edge))[..., None]; h = h - gm * .006; R = R * (1 - gm) + .95 * gm
    if joint:
        jx = r.random(k)[bi]; jd = np.abs((x - jx + .5) % 1 - .5) * S; jm = ss(.005, .002, jd); c = mix(c, C(.05, .042, .035), jm * .85); h = h - jm * .004
        for s in (.022, -.022):
            for v in (.25, .75): d = np.hypot(((x - jx - s / S + .5) % 1 - .5) * S, (by - v) * w); c = mix(c, C(.12, .07, .045), ss(.007, .0035, d)); h = h - ss(.006, .003, d) * .001
    return c, R, np.zeros((n, n)), h, S, k
def timber(n=512, seed=41, S=1.6, wood=(.26, .2, .155), dust=.4):
    """Creosoted or grey heavy timber, checks along the grain."""
    g, g2, l, f = noise(n, seed, 1.5, .04, 1), noise(n, seed + 1, 1.1, .015, 1), noise(n, seed + 2, 2.4), noise(n, seed + 3, .8)
    c = flat(n, wood) * (.55 + .6 * g + .3 * g2)[..., None]; ck = ss(.93, .985, noise(n, seed + 4, 1.7, .05, 1)); c = mix(c, C(.05, .04, .03), ck * .9)
    c = mix(c, DUST, ss(.4, 1, l) * dust * .6); return c, .86 + (g - .5) * .12, np.zeros((n, n)), (g - .5) * .003 + (g2 - .5) * .0015 - ck * .006, S, 1
def corrugated(n=512, k=16, S=1.216, color=(.6, .61, .6), rust=.3, seed=51, metal=.6):
    """Galvanised sheet, ridges along U, one lap per tile across V and one across U."""
    y, x = np.mgrid[0:n, 0:n] / n; a, s, f = noise(n, seed, 2.), noise(n, seed + 1, 1.8, .12, 1), noise(n, seed + 2, .9); d1, d2, idn = worley(n, 34, seed)
    c = flat(n, color) * (.82 + .14 * idn + .2 * (a - .5))[..., None]; lap = np.exp(-x * S / .12) + .4 * np.exp(-(1 - x) * S / .1)
    m = ss(1 - rust, 1 - rust * .45, s * .5 + a * .38 + f * .12 + lap * .25); c = mix(c, mix(flat(n, RUST), RUST2, f), m); c = mix(c, DUST, ss(.4, 1, a) * .18)
    h = np.cos(y * k * 2 * np.pi) * .009 + (x < .012) * -.004 + ((y * k) % k < .5) * .003
    for q in range(0, k, 4): d = np.hypot((x - .03) * S, (((y - (q) / k + .5) % 1) - .5) * S); c = mix(c, C(.2, .17, .15), ss(.014, .009, d)); h = h + ss(.013, .006, d) * .004
    return c, .42 + .2 * a * .5 + m * .45, metal * (1 - m), h, S, 1
def gravel(n=1024, cells=30, S=1.5, seed=61, tone=(.47, .44, .4)):
    d1, d2, i = worley(n, cells, seed); e, e2, i2 = worley(n, cells * 2, seed + 1); f, l = noise(n, seed + 2, 1.), noise(n, seed + 3, 2.4)
    h1 = ss(0, .55, d2 - d1); h2 = ss(0, .5, e2 - e) * .45; top = h1 * (.55 + .45 * i) > h2; h = np.maximum(h1 * (.55 + .45 * i), h2); idn = np.where(top, i, i2)
    c = flat(n, tone) * (.55 + .75 * idn)[..., None]; c = mix(c, c * C(1.15, .95, .78), (idn * 7 % 1) * .8); c = c * (.25 + .8 * ss(0, .5, h) * (.8 + .3 * f))[..., None]; c = mix(c, C(.2, .15, .11), ss(.55, 1, l) * .3)
    return c, .9 + (f - .5) * .1, np.zeros((n, n)), h * .028 + (f - .5) * .002, S, 1
def concrete(n=512, S=2., seed=71, tone=(.58, .56, .52), lines=5):
    y, x = np.mgrid[0:n, 0:n] / n; a, b, f = noise(n, seed, 2.5), noise(n, seed + 1, 1.8), noise(n, seed + 2, .6); st = noise(n, seed + 3, 1.6, 1, .1)
    c = flat(n, tone) * (.78 + .3 * a + .1 * f)[..., None]; c = mix(c, C(.3, .27, .23), ss(.62, 1, st) * .4); p = ss(.965, .985, b); c = mix(c, C(.25, .23, .2), p * .6)
    e = np.abs(((y * lines) % 1) - .5) * 2; ln = ss(.965, .995, e); c = c * (1 - .22 * ln)[..., None]; return c, .86 + (f - .5) * .15, np.zeros((n, n)), (a - .5) * .003 + (f - .5) * .0008 - p * .003 + ln * .0025, S, lines
def cloth(n=256, S=.6, color=(.2, .25, .19), seed=81, rough=.95, weave=48, blot=.4):
    y, x = np.mgrid[0:n, 0:n] / n; a, f = noise(n, seed, 2.4), noise(n, seed + 1, .5); w = np.sin(x * weave * 2 * np.pi) * np.sin(y * weave * 2 * np.pi)
    c = flat(n, color) * (.95 - blot / 2 + blot * a + .1 * w + .12 * (f - .5))[..., None]; return c, np.full((n, n), rough) - a * .08, np.zeros((n, n)), w * .0004 + (a - .5) * .002, S, 1
def shingle(n=512, rows=8, S=1.6, seed=91, wood=(.4, .35, .3)):
    """Cedar shingles, courses along U (butts toward -V)."""
    r = np.random.default_rng(seed); y, x = np.mgrid[0:n, 0:n] / n; row = (y * rows).astype(int) % rows; fy = (y * rows) % 1; g, l = noise(n, seed, 1.4, 1, .06), noise(n, seed + 1, 2.4); c = flat(n, wood); h = np.zeros((n, n)); tn = np.zeros((n, n)); gp = np.zeros((n, n))
    for i in range(rows):
        q = np.cumsum(.6 + .8 * r.random(13)); q = q / q[-1]; q = np.concatenate([[0], q]); X = (x + r.random()) % 1; j = np.searchsorted(q, X, side='right') - 1; j = np.clip(j, 0, 12); m = row == i
        tn[m] = r.random(13)[j][m]; e = np.minimum(X - q[j], q[j + 1] - X) * S; gp[m] = ss(.005, .002, e)[m]
    c = c * (.55 + .5 * tn + .35 * g)[..., None]; c = mix(c, C(.07, .06, .05), gp * .85); sh = ss(.0, .1, fy); c = c * (.45 + .55 * ss(1., .86, fy))[..., None] if False else c * (.4 + .6 * sh)[..., None]
    c = mix(c, C(.3, .33, .2), ss(.75, 1, l) * .25); return c, .9 + (g - .5) * .1, np.zeros((n, n)), (1 - fy) * .012 + tn * .004 - gp * .008 + (g - .5) * .002, S, 1

def brick(n=2048, S=1.6, seed=95, tone=(.41, .26, .205), mortar=(.55, .52, .46), rows=20, cols=7):
    """Running bond laid along U, 80 mm courses."""
    r = np.random.default_rng(seed); y, x = np.mgrid[0:n, 0:n] / n; a, f, l = noise(n, seed, 2.), noise(n, seed + 1, .8), noise(n, seed + 2, 2.6); wob = (a - .5) * .02
    row = (y * rows).astype(int) % rows; fx = (x * cols + (row % 2) * .5 + wob) % cols; bi = fx.astype(int) % cols; ex = np.minimum(fx % 1, 1 - fx % 1) * S / cols; fy = (y * rows + wob * 2) % 1; ey = np.minimum(fy, 1 - fy) * S / rows; e = np.minimum(ex, ey) + (f - .5) * .004
    m = ss(.004, .007, e); T = r.random((rows, cols))[row, bi]; U = r.random((rows, cols))[(row + 3) % rows, bi]; c = flat(n, tone) * (.62 + .62 * T)[..., None]; c = mix(c, c * C(1.05, .9, .85), U); c = c * (.8 + .35 * f)[..., None]; c = mix(c, C(.16, .11, .1), ss(.86, 1, U) * .6); c = mix(flat(n, mortar) * (.75 + .4 * f)[..., None], c, m); c = mix(c, C(.75, .72, .66), ss(.72, 1, l) * .22)
    return c, .88 + (f - .5) * .12, np.zeros((n, n)), m * .008 + (f - .5) * .0015 + T * .002, S, rows
