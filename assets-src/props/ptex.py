"""Surface makers for small props, one 1024 tile per material recipe. Same return values as rail/tex.py."""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'rail'))
import numpy as np, tex
from tex import noise, ss, mix, C, flat, worley, RUST, RUST2, DUST
srgb = lambda c: tuple(max(0, min(1, x)) ** (1 / 2.2) for x in c)
def wood(p, n):
    c = np.array(p.get('color', (.3, .19, .1))); g = p.get('grey', .6); base = np.array(srgb(c * 1.15)); grey = np.array((.50, .47, .425)); base = base * .82 + base.mean() * .18; w = base * (1 - g * .85) + grey * g * .85; sd = p['seed']; S = .6; soot = p.get('soot', 0); pn = p.get('paint'); y, x = np.mgrid[0:n, 0:n] / n
    lat = noise(n, sd, 1.6, .12, 1.); g1 = noise(n, sd + 1, 1.35, .035, 1.); g2 = noise(n, sd + 2, .9, .012, 1.); lowf = noise(n, sd + 3, 2.5); f = noise(n, sd + 4, .6); ring = .5 + .5 * np.sin((y * 34 + lat * 5 + noise(n, sd + 5, 2.6, .2, 1.) * 7) * 2 * np.pi)
    G = np.clip(.42 * g1 + .30 * g2 + .28 * ring, 0, 1); col = flat(n, w) * (.60 + .62 * G)[..., None] * (.88 + .24 * lowf)[..., None]; col = mix(col, col * C(1.10, .95, .80), noise(n, sd + 6, 2.2, .3, 1.) * .5); r = np.random.default_rng(sd)
    ck = np.zeros((n, n)); h = (G - .5) * .0011
    for _ in range(r.integers(1, 4)):
        kx, ky = r.random(2); d = np.hypot(((x - kx + .5) % 1 - .5) * S / .010, ((y - ky + .5) % 1 - .5) * S / .007); col = mix(col, C(.15, .10, .07), ss(1.5, .4, d) * .85); col = col * (1 - .30 * ss(3.4, 1.2, d) * (.5 + .5 * np.sin(d * 9)))[..., None]; h = h + ss(1.6, .5, d) * .0005
    ca = p.get('crack', 1.) * (.4 + .6 * g); ck = ss(1 - .055 * ca, 1 - .02 * ca, noise(n, sd + 7, 1.7, .03, 1.)) if ca > .3 else ck; col = mix(col, C(.055, .042, .03), ck * .9); h = h - ck * .0022; col = mix(col, C(.17, .13, .095), ss(.55, .95, noise(n, sd + 8, 2.2)) * .5 * p.get('soil', 1.)); R = .84 + (f - .5) * .12; tex.LAST = np.ones((n, n))
    if pn:
        wr = p.get('wear', .4); q = .45 * lowf + .30 * noise(n, sd + 9, 1.5, .10, 1.) + .25 * G; t = np.quantile(q, np.clip(wr * .62, .02, .7)); pm = ss(t - .012, t + .008, q) * (1 - ck); pc = np.array(srgb(pn)); pc = pc * .86 + .14 * (pc.mean() * .7 + .14); al = ss(.62, .72, np.abs(noise(n, sd + 10, 1.2, .3, 1.) - .5) * 2) * .0; pcol = flat(n, pc) * (.86 + .16 * lowf + .10 * f + .10 * (G - .5))[..., None]; pcol = mix(pcol, pcol * .55, (1 - ss(t, t + .05, q)) * .5); col = mix(col, pcol, pm); h = h * (1 - .4 * pm) + pm * .0006; R = R * (1 - pm) + (.62 + (f - .5) * .1) * pm; tex.LAST = pm
    if soot: col = mix(col, C(.055, .05, .047), np.clip(soot * (.55 + .8 * lowf), 0, 1))
    return col, R, np.zeros((n, n)), h, S, 1
def paint(p, n):
    w = p.get('wear', .35); sd = p['seed']; S = .8; c = np.array(srgb(p.get('color', (.3, .03, .02)))); c = c * .84 + .16 * (c.mean() * .7 + .12); a, b, f = noise(n, sd, 2.5), noise(n, sd + 1, 1.5), noise(n, sd + 2, .55); st = noise(n, sd + 3, 1.6, 1., .06); col = flat(n, c) * (.90 + .16 * a + .06 * f)[..., None]; fade = ss(.5, 1, noise(n, sd + 4, 2.4)) * .22; col = mix(col, col * .7 + .26, fade); q = .66 * b + .29 * a + .05 * f; t = np.quantile(q, 1 - np.clip(w * w * .36, .003, .5)); m = ss(t, t + .010, q); halo = ss(t - .05, t, q) * (1 - m); prim = halo * .5; col = mix(col, C(.42, .25, .16) * .9, prim * .8); rc = mix(mix(flat(n, (.27, .155, .10)), C(.46, .27, .15), noise(n, sd + 5, 1.2)), C(.13, .10, .085), ss(.6, 1, noise(n, sd + 6, 1.6)) * .7); col = mix(col, rc, m); col = mix(col, C(.38, .24, .16), ss(.70, .98, st) * .30 * min(1, w * 1.8) * (1 - m)); sc = ss(.988, .997, noise(n, sd + 7, .9, .02, 1.)) + ss(.988, .997, noise(n, sd + 8, .9, 1., .02)); col = mix(col, col * .6 + .2, np.clip(sc, 0, 1) * .35)
    R = p.get('rough', .42) + .12 * (a - .5) + fade * .5 + .1 * (f - .5); R = R * (1 - m) + .92 * m; tex.LAST = 1 - m; return col, np.clip(R, .05, 1), m * .1, (a - .5) * .0004 + (f - .5) * .00012 - m * .0004 + m * f * .0006 - np.clip(sc, 0, 1) * .0001, S, 1
def metal(p, n):
    sd = p['seed']; S = .8; c = np.array(srgb(p.get('color', (.42, .41, .4)))); t0 = p.get('tarnish', .4); a, b, f = noise(n, sd, 2.3), noise(n, sd + 1, 1.6), noise(n, sd + 2, .6); l = noise(n, sd + 3, 1.1, .03, 1.); col = flat(n, c) * (.84 + .22 * a + .06 * f + .05 * l)[..., None]; h = (f - .5) * .00015 + (a - .5) * .0004 + (l - .5) * .00006; R = p.get('rough', .38) + .16 * (a - .5) + .10 * (f - .5)
    if p.get('spangle'): d1, d2, i = worley(n, 40, sd); col = col * (.88 + .20 * i)[..., None]; R = R + (i - .5) * .14
    q = .6 * b + .34 * a + .06 * f; t = np.quantile(q, 1 - np.clip(t0 ** 1.8 * .85, .003, .97)); m = ss(t - .07, t + .09, q); tc = p.get('tcolor'); rc = mix(mix(flat(n, (.25, .15, .10)), C(.43, .26, .155), noise(n, sd + 5, 1.1)), C(.15, .115, .095), ss(.55, 1, noise(n, sd + 6, 1.7)) * .75) if tc is None else flat(n, srgb(tc)) * (.8 + .4 * f)[..., None]; col = mix(col, rc, m * (.95 if tc is None else .8)); tex.LAST = 1 - m
    return col, np.clip(R * (1 - m) + (.9 if tc is None else .6) * m, .05, 1), p.get('metal', 1.) * (1 - m * (.95 if tc is None else .3)), h + m * (f - .5) * .0007, S, 1
def cloth(p, n):
    sd = p['seed']; S = .5; c = np.array(srgb(p.get('color', (.42, .36, .25)))); y, x = np.mgrid[0:n, 0:n] / n; k = max(40, min(230, round(p.get('weave', 420) * S / (2 * np.pi) * 1.6))); a, f, b = noise(n, sd, 2.3), noise(n, sd + 1, .5), noise(n, sd + 2, 1.8); slub = noise(n, sd + 3, 1., .03, 1.) * .5 + noise(n, sd + 4, 1., 1., .03) * .5; wx, wy = np.sin(x * k * 2 * np.pi), np.sin(y * k * 2 * np.pi); chk = np.where((np.floor(x * k) + np.floor(y * k)) % 2 > 0, np.abs(wx), np.abs(wy)); st = p.get('stain', .5)
    col = flat(n, c) * (.78 + .18 * a + .16 * chk + .14 * (slub - .5) + .08 * (f - .5))[..., None]; col = mix(col, col * C(.62, .55, .45), ss(.58, .86, b) * st * .7); ring = np.exp(-((noise(n, sd + 5, 2.6) - .62) / .018) ** 2); col = mix(col, col * C(.6, .5, .38), ring * st * .5); tex.LAST = np.clip(.72 + .4 * (chk - .4), 0, 1); return col, .93 + (f - .5) * .06, np.zeros((n, n)), chk * .00045 + (slub - .5) * .0003 + (a - .5) * .001, S, 1
def stone(p, n):
    sd = p['seed']; S = .7; c = np.array(srgb(p.get('color', (.36, .34, .31)))); a, b, f = noise(n, sd, 2.2), noise(n, sd + 1, 1.4), noise(n, sd + 2, .5); col = flat(n, c) * (.78 + .24 * a + .16 * b + .14 * (f - .5))[..., None]; pit = ss(.955, .985, noise(n, sd + 3, .9, 1, 1)); col = mix(col, col * .5, pit * .8); st = ss(.55, 1., noise(n, sd + 4, 1.7, 1., .08)); col = mix(col, col * C(.52, .50, .46), st * .55 * p.get('streak', 1.)); li = p.get('lichen', 0)
    if li:
        for s, cc, t in ((5, (.55, .57, .42), .84), (6, (.66, .54, .28), .92), (7, (.70, .70, .63), .90)): q = noise(n, sd + s, 1.7) * .8 + f * .2; m = ss(t - .04 * li, t, q) * li; col = mix(col, flat(n, cc) * (.7 + .5 * noise(n, sd + s + 9, .8))[..., None], m * .8)
    if p.get('soot'): col = mix(col, C(.07, .065, .06), np.clip(p['soot'] * (.4 + a), 0, 1))
    tex.LAST = 1 - .35 * b; return col, np.full((n, n), p.get('rough', .92)) + (f - .5) * .06, np.zeros((n, n)), (a - .5) * .004 + (b - .5) * .002 + (f - .5) * .0008 - pit * .0018, S, 1
def plain(p, n):
    sd = p['seed']; S = .5; a, b, f = noise(n, sd, 2.), noise(n, sd + 1, 1.6), noise(n, sd + 2, .6); c = np.array(srgb(p['color'])); col = flat(n, c) * (.80 + .24 * a + .12 * f)[..., None]
    if p.get('color2'): col = mix(col, flat(n, srgb(p['color2'])) * (.85 + .3 * f)[..., None], ss(.48, .66, b))
    tex.LAST = np.ones((n, n)) * .97; return col, np.clip(p.get('rough', .6) + (a - .5) * .12, .04, 1), np.full((n, n), float(p.get('metal', 0))), (a - .5) * .0008 + (f - .5) * p.get('depth', .0008) * .5, S, 1
KIND = dict(wood=wood, paint=paint, metal=metal, cloth=cloth, stone=stone, plain=plain)
