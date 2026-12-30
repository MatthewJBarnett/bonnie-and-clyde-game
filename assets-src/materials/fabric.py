"""Cloth, worked out yarn by yarn (every thread has its own round section, path over and under, twist and fuzz), and leather, felt, paper."""
import numpy as np
import mtl
from mtl import *

def _weave(key, nx, ny, pat, fill=.98, crimp=.55, slub=.10, twist=2.6, wob=.12, ply=1.):
    """pat[j, i] = 1 where the upright thread i lies over the cross thread j. Returns height 0..~1 in yarn widths, warp mask, position across and along the yarn, thread random numbers, ply shading."""
    x, y = xy(); pat = np.asarray(pat, 'f4'); ph, pw = pat.shape; X = x / mtl.W * nx + wob * fb(key + 'wx', 1.3, mtl.W / 3, mtl.W / nx * 2, ay=3); Y = y / mtl.W * ny + wob * fb(key + 'wy', 1.3, mtl.W / 3, mtl.W / ny * 2, ax=3)
    i = np.floor(X).astype('i4'); j = np.floor(Y).astype('i4'); ux = X - i - .5; uy = Y - j - .5; r = rng(key); tw = r.random(nx).astype('f4'); tf = r.random(ny).astype('f4'); P = lambda jj, ii: pat[jj % ph, ii % pw]
    def path(a, b, t): return a + (b - a) * sm(.15, .85, np.abs(t))
    s = np.sign(uy).astype('i4'); s2 = np.sign(ux).astype('i4'); zw = path(P(j, i), P(j + s, i), uy) - .5; zf = .5 - path(P(j, i), P(j, i + s2), ux)
    lw = fb(key + 'sw', .7, mtl.W / 5, mtl.W / ny * 3, ay=12); lf = fb(key + 'sf', .7, mtl.W / 5, mtl.W / nx * 3, ax=12); rw = fill * .5 * (1 + slub * (tw[i % nx] - .5) * 2 + slub * .35 * lw); rf = fill * .5 * (1 + slub * (tf[j % ny] - .5) * 2 + slub * .35 * lf)
    cw = np.sqrt(np.clip(1 - (ux / rw) ** 2, 0, 1)); cf = np.sqrt(np.clip(1 - (uy / rf) ** 2, 0, 1)); hw = np.where(np.abs(ux) < rw, cw * .5 + zw * crimp, -1); hf = np.where(np.abs(uy) < rf, cf * .5 + zf * crimp, -1); w = hw >= hf; h = np.maximum(np.maximum(hw, hf), -.6)
    ac = np.where(w, ux / rw, uy / rf); al = np.where(w, Y * (round(ny / twist) / ny), X * (round(nx / twist) / nx)); T = np.where(w, tw[i % nx], tf[j % ny]); pl = np.sin((al + ac * .55 + T * 7) * 2 * np.pi) * ply; return h, w, ac, al, T, pl
def _cloth(name, W_, nx, ny, pat, yarn, colw, colf, target, rough, notes, tags=(), fuzz=0, fuzzlen=.004, wear=0., wearc='c9bfa8', grime=.12, stripe=None, sat=1., **kw):
    begin(name, W_); h, w, ac, al, T, pl = _weave('w', nx, ny, pat, **kw); m = fb('m', 1.7, W_ / 2, W_ / 60); fib = fb('fib', .5, W_ / nx * 1.2, None); T2 = np.mod(T * 13.7, 1); cw = tone(np.broadcast_to(lin(colw), (mtl.N, mtl.N, 3)), 1 + .30 * (T - .5)); cf = tone(np.broadcast_to(lin(colf), (mtl.N, mtl.N, 3)), 1 + .30 * (T2 - .5))
    if stripe is not None: cw, cf = stripe(cw, cf, w)
    c = np.where(w[..., None], cw, cf); c = tone(c, 1 + .10 * pl + .13 * fib); hole = sm(-.05, -.5, h); c = tone(c, 1 - .5 * hole - .22 * sm(.5, 1, np.abs(ac))); H = h * yarn + pl * yarn * .06 + fib * yarn * .05
    if wear: we = np.clip(u((h - .35) * 5 + .6 * m + .8 * fib) * wear, 0, 1); c = mix(c, wearc, we * .6)
    if fuzz: f = np.clip(strokes('fz', fuzz, fuzzlen, W_ / 4096 * .5, spread=9, bend=1.6), 0, 1.2); c = mix(c, tone(c, 1.35), np.clip(f, 0, 1) * .55); H = H + f * yarn * .35
    st = sm(1.0, 2.4, fb('st', 1.7, W_ / 2, .002)); c = mix(c, '6a5b45', grime * (.4 + .5 * u(m) + .8 * st) * .55); save(level(c, target, sat), rough + .02 * fib + .03 * hole, h=H + .4 * yarn * m, reach=yarn * 2, tags=['cloth', *tags], phys='cloth', notes=notes)
TW22 = [[1, 1, 0, 0], [0, 1, 1, 0], [0, 0, 1, 1], [1, 0, 0, 1]]; TW31 = [[1, 1, 1, 0], [0, 1, 1, 1], [1, 0, 1, 1], [1, 1, 0, 1]]; PLAIN = [[1, 0], [0, 1]]
def _herring(n=16):
    a = np.array(TW22); k = np.r_[np.arange(n) % 4, (-np.arange(n) - 1) % 4]; return a[:, k]
def denim(): _cloth('denim', .20, 520, 340, TW31, .00042, '2a3a55', 'b9b6aa', .062, .88, 'Indigo denim, 3/1 twill, white weft, rubbed high spots; warp runs up the picture', ('overalls', 'work'), fuzz=5000, fuzzlen=.0022, wear=.55, wearc='8996a8', slub=.22, fill=1.04, grime=.10)
def denim_worn(): _cloth('denim_worn', .20, 520, 340, TW31, .00042, '4a5f7e', 'c3bfb0', .15, .90, 'Overalls washed and sun-faded', ('overalls', 'work'), fuzz=9000, fuzzlen=.0022, wear=1., wearc='a9b4bf', slub=.22, fill=1.04, grime=.35)
def wool_flannel_grey(): _cloth('wool_flannel_grey', .24, 384, 336, TW22, .00055, '3f3f42', '6a6a6b', .072, .93, 'Mid-grey suiting flannel, milled so that the weave is half hidden', ('suit', 'wool'), fuzz=60000, fuzzlen=.0050, slub=.25, wob=.25, fill=1.06)
def wool_herringbone(): _cloth('wool_herringbone', .24, 384, 336, _herring(), .00055, '2f2823', '8b7c66', .085, .92, 'Brown herringbone tweed, 20 mm repeat', ('suit', 'coat', 'wool'), fuzz=26000, fuzzlen=.0045, slub=.22, wob=.18, fill=1.04)
def wool_pinstripe():
    def st(cw, cf, w): x, _ = xy(); k = np.floor(x / .24 * 480).astype(int) % 48; return np.where(np.broadcast_to((k == 0) | (k == 1), w.shape)[..., None], lin('b9b4a8'), cw), cf
    _cloth('wool_pinstripe', .24, 480, 420, TW22, .00042, '1f232c', '262a33', .022, .86, 'Navy worsted with a chalk line every 24 mm; stripes run up the picture', ('suit', 'wool'), fuzz=9000, fuzzlen=.003, slub=.12, stripe=st, grime=.05)
def cotton_shirting(): _cloth('cotton_shirting', .12, 480, 400, PLAIN, .00020, 'dcd7ca', 'dcd7ca', .60, .80, 'White cotton shirting, slightly yellowed', ('shirt', 'cotton', 'sheet'), fuzz=1500, fuzzlen=.0015, slub=.25, fill=.95, grime=.12)
def cotton_print():
    """Feed-sack dress cotton with small printed flowers."""
    begin('cotton_print', .24); h, w, ac, al, T, pl = _weave('w', 720, 640, PLAIN, fill=.96, slub=.25); fib = fb('fib', .5, .0006); m = fb('m', 1.7, .1, .003); x, y = xy(); c = tone(np.broadcast_to(lin('ddd3bb'), (mtl.N, mtl.N, 3)), 1 + .1 * (T - .5)); P = .04; r = rng('fl'); r0 = .0002 * fb('ed', 1., .004, .0005); pk = np.zeros((mtl.N, mtl.N), 'f4'); kinds = np.zeros((mtl.N, mtl.N), 'f4')
    for j in range(6):
        for i in range(6):
            for q in range(2):
                cx, cy = (i + .25 + .5 * q + r.uniform(-.06, .06)) * P, (j + .25 + .5 * q + r.uniform(-.06, .06)) * P; dx = (x - cx + .12) % .24 - .12; dy = (y - cy + .12) % .24 - .12; m0 = (np.abs(dx) < .016) & (np.abs(dy) < .016)
                if not m0.any(): continue
                jj = np.nonzero(m0.any(1))[0]; ii = np.nonzero(m0.any(0))[0]; ix = np.ix_(jj, ii); X = dx[0, ii][None]; Y = dy[jj, 0][:, None]; a0 = r.uniform(0, 6.28); rr = np.hypot(X, Y) + r0[ix]; th = np.arctan2(Y, X) - a0; s = .0075 if q == 0 else .0050; fl = rr < s * (.62 + .38 * np.abs(np.cos(th * 2.5))); ce = rr < s * .24; ky = kinds[ix]
                for sg in (-1, 1): X2 = X * np.cos(a0) + Y * np.sin(a0); Y2 = -X * np.sin(a0) + Y * np.cos(a0); lx = X2 * sg - .0112 * s / .0075; ky = np.where(((lx / (.0046 * s / .0075)) ** 2 + ((Y2 + .0010 * np.sin(X2 * 500)) / (.0017 * s / .0075)) ** 2 + r0[ix] * 400) < 1, 3., ky)
                ky = np.where(fl, 1. + (q == 1) * .5, ky); ky = np.where(ce, 2., ky); kinds[ix] = ky
    for v, k in ((1., '9a3f3a'), (1.5, '4f6a86'), (2., 'c9a03f'), (3., '5b7150')): c = np.where((np.abs(kinds - v) < .1)[..., None], tone(lin(k)[None, None], 1 + .18 * fib + .15 * (h - .5)), c)
    c = tone(c, 1 + .08 * pl + .08 * fib - .35 * sm(-.05, -.5, h)); c = mix(c, 'cbbf9f', .18 + .08 * m); save(level(c, .46), .84 + .02 * fib, h=h * .0002 + .00012 * m, reach=.0005, tags=['cloth', 'dress', 'cotton', 'curtain'], phys='cloth', notes='Feed-sack cotton with a small faded flower print')
def canvas(): _cloth('canvas', .24, 240, 216, PLAIN, .00060, 'b3a384', 'b3a384', .30, .92, 'Cotton duck: tents, truck tilts, bank bags, awnings', ('canvas', 'tent'), fuzz=5000, fuzzlen=.003, slub=.35, fill=1.0, grime=.5)
def burlap(): _cloth('burlap', .30, 150, 141, PLAIN, .0011, '9b7d52', 'a58658', .21, .95, 'Jute sacking: feed, potatoes, sand bags', ('sack',), fuzz=9000, fuzzlen=.007, slub=.75, fill=.84, wob=.28, crimp=.6, grime=.3)
def quilt_ticking():
    def st(cw, cf, w): x, _ = xy(); k = np.floor(x / .24 * 600).astype(int) % 50; on = (k < 14) | ((k > 22) & (k < 27)); return np.where(np.broadcast_to(on, w.shape)[..., None], cw * .0 + lin('2f405c'), cw), cf
    _cloth('quilt_ticking', .24, 600, 480, TW31, .00030, 'd6cdb6', 'd6cdb6', .36, .88, 'Blue striped mattress ticking; stripes run up the picture', ('mattress', 'pillow'), fuzz=2500, fuzzlen=.002, stripe=st, grime=.4)
def _pile(name, W_, tuft, fn, target, notes, tags, h0=.006, row=.9):
    """Knotted pile: each tuft leans, spreads and shows its cut ends."""
    begin(name, W_); a, b, d = cells('t', tuft, .55, ax=1., ay=row); lx = tuft * .5 * fb('ln', 1.6, W_ / 4, W_ / 60); x, y = xy(); q = np.clip(a / (tuft * .62), 0, 1.3); dome = np.sqrt(np.clip(1 - q * q * .8, 0, 1)); fib = fb('fb', .35, tuft * .6, None); m = fb('m', 1.7, W_ / 2, W_ / 60); c = fn(np.floor((x + .15 * tuft * fib) / tuft) * tuft, np.floor(y / tuft) * tuft); c = tone(c, .86 + .28 * d); c = tone(c, 1 + .22 * fib); c = tone(c, .55 + .5 * dome)
    wear = .8 * sm(.1, 2.6, .6 * fb('w', 1.5, W_ / 4, .004) + .8 * fb('w2', 1.9, W_, W_ / 5)); c = mix(c, '8d7a5c', wear * .45); c = mix(c, '5f503c', .12 + .14 * u(m)); save(level(c, target), .94 + .02 * fib, h=h0 * (dome * .45 * (1 - .6 * wear) + .05 * fib + .16 * m * .3 - .3 * wear), reach=tuft * 1.5, tags=['floor', 'interior', 'rug', *tags], phys='carpet', notes=notes)
def rug_oriental():
    """One repeat of a Heriz-like field: medallion lattice with guard stripes; the edges join."""
    S = 1.5
    def fn(x, y):
        x, y = np.broadcast_arrays(x, y); q = .0125; X = np.abs((x + S / 4) % (S / 2) - S / 4); Y = np.abs((y + S / 4) % (S / 2) - S / 4); X2 = S / 4 - X; Y2 = S / 4 - Y; r = X + Y; r2 = X2 + Y2; c = np.broadcast_to(lin('6b2420'), (*x.shape, 3)).copy()
        def put(m, h): c[m] = lin(h)
        st = np.maximum(X, Y) + np.abs(np.floor(np.minimum(X, Y) / q) % 3 - 1) * q; put(r < .185, '1f2a40'); put(r < .172, 'b99c69'); put(r < .160, '6b2420'); put((r < .135) & ((np.floor(X / q) + np.floor(Y / q)) % 5 < 2), '94714a'); put(r < .098, '1f2a40'); put((r < .080), 'a8895c'); put(r < .062, '7a2b25'); put((np.minimum(X, Y) < .008) & (r < .150), 'c2a878'); put(r < .024, 'cdb888'); put(st < .0, 'ffffff')
        put(r2 < .135, 'b99c69'); put(r2 < .122, '33473f'); put((r2 < .105) & (np.floor(X2 / q) % 3 == np.floor(Y2 / q) % 3), 'c2a878'); put(r2 < .055, '7a2b25'); put(r2 < .030, 'c2a878')
        for dx, dy in ((.13, .245), (.245, .13), (.075, .315), (.315, .075), (.187, .187)): a = np.abs(X - dx) + np.abs(Y - dy); put((a < .034), 'a98757'); put(a < .022, ('1f2a40', '33473f')[int(dx * 1000) % 2]); put(a < .009, 'cdb888')
        put(((np.abs(X - Y) < .006) & (r > .2) & (r2 > .15)), '1f2a40'); return c
    _pile('rug_oriental', S, .0048, fn, .062, 'Hand-knotted red rug field, worn; repeats every 1.5 m', ['rich'])
def rug_rag():
    """Braided and woven rag strips."""
    begin('rug_rag', 1.2); x, y = xy(); n = 60; yy = y / 1.2 * n + .10 * fb('w', 1.6, .5, .03, ax=2); j = np.floor(yy).astype(int) % n; f = yy - np.floor(yy) - .5; r = rng('c'); pal = ['7d4038', '4a5b6b', 'b7a582', '6b6a5a', '8d7446', '3f4450', 'a07a6a', 'c4b79a', '5b4a3a']; seg = 5; ph = r.random(n)[j]; k = np.floor((x / 1.2 + ph) * seg).astype(int) % seg; idx = r.integers(0, 9, (n, seg))[j, k]; C = np.array([lin(p) for p in pal]); warp_ = np.cos(((x / 1.2 * 90) + (j % 2) * .5) * 2 * np.pi); fold = fb('fo', 1., .03, .0012, ax=5); m = fb('m', 1.7, .4, .01); fib = fb('fb', .5, .0012); prof = np.sqrt(np.clip(1 - (f / .52) ** 2, 0, 1)); h = .0050 * prof * (.72 + .28 * warp_) + .0007 * fold; th = sm(-.75, -.95, warp_) * sm(.5, .3, np.abs(f)); c = tone(C[idx], 1 + .10 * fold + .12 * fib); c = mix(c, 'c8bda2', th * .6); c = tone(c, .7 + .35 * prof); c = mix(c, '6d5e48', .16 + .12 * u(m)); save(level(c, .13), .94, h=h + .00006 * fib, reach=.008, tags=['floor', 'interior', 'rug', 'poor'], phys='carpet', notes='Loom-woven rag rug, strips run across the picture')
def felt_hat(): _felt('felt_hat', '6c5c4a', .10, 'Fur felt for hats; tint for other colours')
def felt_green(): _felt('felt_green', '2f5a3c', .065, 'Baize for card and pool tables')
def _felt(name, col, target, notes):
    begin(name, .15); a = np.clip(strokes('a', 120000, .007, .00002, spread=9, bend=2.) , 0, 3); b = np.clip(strokes('b', 40000, .010, .00003, spread=9, bend=2.5), 0, 2); m = fb('m', 1.6, .06, .001); s = fb('s', .4, .0006); c = tone(np.broadcast_to(lin(col), (mtl.N, mtl.N, 3)), .82 + .13 * a + .10 * b + .06 * s + .05 * m); c = mix(c, '8f8168', .06 * u(m * 2)); save(level(c, target), .95 - .02 * b, h=.00006 * a + .00007 * b + .00010 * m, reach=.0008, tags=['cloth', 'felt'], phys='cloth', notes=notes)
def velvet_red(): 
    begin('velvet_red', .3); s = fb('s', .3, .0008); m = fb('m', 1.9, .2, .008); cr = fb('cr', 1.7, .12, .004); lie = u(cr * 1.2); c = ramp(.38 + .25 * lie + .05 * s, (0, '2e0a0d'), (.5, '561318'), (1, '7d2a2a')); wr = sm(1.2, 2.2, m); c = mix(c, '7a4a3e', wr * .15); save(level(c, .030), .82 - .12 * lie, h=.00025 * cr + .00004 * s, reach=.001, tags=['cloth', 'curtain', 'theatre', 'rich'], phys='cloth', notes='Crushed cotton velvet; add sheen in the material')
def _leather(name, dark, mid, light, target, grain, rough, notes, crease=1., wear=.5, tags=()):
    begin(name, .30); w = .22 * grain * fb('w', 1.4, grain * 5, grain * .5); a, b, _ = cells('g', grain, 1.); e = warp(b - a, w, w[::-1, ::-1]); a2, b2, _ = cells('g2', grain * .45, 1.); peb = np.clip(e / (grain * .5), 0, 1) ** .6 * .75 + .25 * np.clip((b2 - a2) / (grain * .22), 0, 1) ** .7; m = fb('m', 1.6, .15, .002); s = fb('s', .5, .0015); cz = np.abs(fb('cz', 1.4, .06, .0018, ax=2.2)); cr = np.exp(-cz / .05) * sm(-.2, 1.2, fb('cm', 1.8, .2, .03)) * crease; sc = np.clip(strokes('sc', 260, .03, .00009, spread=9, bend=.25), 0, 1.3); k = .6 * fb('wr', 1.5, .08, .001) + .7 * fb('wr2', 1.9, .25, .05); wo = sm(.6, 1.7, k + .5 * (peb - .5)) * wear; po, _ = dots('po', grain * 1.6, .00006, .00013, .6)
    c = ramp(np.clip(.5 + .07 * m + .10 * (peb - .5), 0, 1), (0, dark), (.5, mid), (1, light)); c = mix(c, tone(lin(light)[None, None], 1.35), wo * .55 + np.clip(sc, 0, 1) * .3 * wear); c = mix(c, dark, np.clip(cr * .6 + (1 - peb) * .25 + po * .5, 0, .9)); save(level(c, target), rough + .16 * wo + .10 * cr + .06 * m * .5 + .12 * np.clip(sc, 0, 1) + .08 * (1 - peb), h=.00011 * peb * grain / .0012 - .00028 * cr + .00006 * m - .00003 * sc - .00004 * po, reach=.0015, tags=['leather', *tags], phys='leather', notes=notes)
def leather_brown(): _leather('leather_brown', '2c180d', '5e3820', '86572f', .055, .0012, .42, 'Vegetable-tanned calf: shoes, holsters, bags, belts', tags=('shoes', 'holster'))
def leather_black(): _leather('leather_black', '0e0c0b', '1f1b19', '3a332d', .016, .0011, .36, 'Black shoe and gun leather', tags=('shoes', 'police'))
def leather_seat(): _leather('leather_seat', '3a1f12', '6b4028', '8e5f3d', .075, .0024, .46, 'Cracked upholstery hide: car seats, bank chairs', crease=1.9, wear=1., tags=('furniture', 'vehicle'))
def paper_aged():
    begin('paper_aged', .3); a = np.clip(strokes('a', 60000, .0022, .00002, spread=9, bend=1.2), 0, 2); m = fb('m', 1.6, .15, .002); s = fb('s', .6, .0015); fx, d = dots('fx', .012, .0004, .0022, .35, .8); fo = np.exp(-np.abs(fb('fo', 1.9, .3, .02)) / .015) * sm(.2, 1.2, fb('fb', 1.8, .2, .03)); c = ramp(.5 + .13 * m + .04 * s, (0, 'bfa678'), (.5, 'd2bd92'), (1, 'e0cfa9')); c = tone(c, 1 - .035 * a); c = mix(c, '8f6a3a', fx * .35 + fo * .25); st = np.exp(-((fb('st', 2., .25, .004) - 1.25) / .07) ** 2) * .5 + sm(1.25, 1.6, fb('st', 2., .25, .004)) * .3; c = mix(c, '8a6535', st * .45); save(level(c, .50), .84 + .02 * s, h=.000014 * a + .00005 * m + .00012 * fo, reach=.001, tags=['paper'], phys='paper', notes='Yellowed wood-pulp paper for letters, ledgers, posters')
def cardboard():
    begin('cardboard', .6); s = fb('s', .6, .002); a = np.clip(strokes('a', 50000, .004, .00004, 0, .5, 1.), 0, 2); x, y = xy(); flu = np.sin(y / .6 * 90 * 2 * np.pi); m = fb('m', 1.6, .25, .004); c = ramp(.5 + .12 * m + .05 * s, (0, '876743'), (.5, 'a58258'), (1, 'bc9b6e')); c = tone(c, 1 - .06 * a + .015 * flu); wet = sm(1.1, 1.3, fb('w', 1.7, .4, .004)); c = tone(c, 1 - .25 * wet); sc = np.clip(strokes('sc', 200, .05, .0002, spread=9, bend=.3), 0, 1); c = mix(c, 'c9ad82', sc * .4); save(level(c, .25), .88 + .02 * s, h=.00005 * flu + .00012 * m + .00002 * a, reach=.002, tags=['paper', 'box', 'crate'], phys='paper', notes='Brown strawboard cartons; flutes run across the picture')
def rubber():
    begin('rubber', .4); s = fb('s', .5, .002); m = fb('m', 1.6, .2, .003); a, b, _ = cells('c', .012, 1.); ck = np.exp(-(b - a) / .0003) * sm(.4, 1.4, fb('cm', 1.8, .3, .03)); c = tone(ramp(.5 + .15 * m, (0, '1d1c1b'), (.5, '2a2826'), (1, '3b3733')), 1 + .06 * s); c = mix(c, '7a6a55', .14 + .14 * u(m * 1.5)); save(level(c, .038), .82 + .06 * u(m) + .02 * s, h=.00005 * s + .0001 * m - .0004 * ck, reach=.002, tags=['rubber', 'vehicle'], phys='rubber', notes='Perished tyre and hose rubber, dusty')
