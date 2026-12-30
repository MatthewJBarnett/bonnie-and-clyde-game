"""Wallpapers, tiles, marble, linoleum, terrazzo."""
import numpy as np
import mtl
from mtl import *
from masonry import _craze, _crack_lines
from metal import _rust

def _wp(name, W_, paint, bgc, target, notes, tags=(), wear=1.):
    """Block-printed paper pasted in 0.6 m drops: faded, stained, lifting at the seams, torn to the plaster here and there."""
    begin(name, W_); x, y = xy(); s = fb('s', .6, .004); m = fb('m', 1.7, .7, .01); wob = .0004 * fb('wob', 1., .01, .0012); c = tone(np.broadcast_to(lin(bgc), (mtl.N, mtl.N, 3)), 1 + .02 * s); X, Y = np.broadcast_arrays(x, y); ink = np.zeros((mtl.N, mtl.N), 'f4'); fade = .10 + .14 * u(fb('fa', 1.8, W_, .05))
    for mask, col in paint(X + wob, Y + wob * .8): k = sm(0, .0009, mask) * (.90 + .05 * s - .22 * sm(.8, 2.2, fb('dry', .8, .01, .001) + .4 * m)); c = mix(c, col, np.clip(k * (1 - fade), 0, 1)); ink = np.maximum(ink, k)
    c = mix(c, 'b59a6b', .10 + .10 * u(m)); sd = np.minimum(x % .6, .6 - x % .6) + .0004 * s; seam = np.exp(-(sd / .0005) ** 2); lift = np.exp(-sd / .010) * sm(.1, 1.2, fb('li', 1.6, .5, .02)); q = fb('dm', 2., .9, .006); ring = np.exp(-((q - 1.25) / .06) ** 2) * .6 + sm(1.25, 2.4, q) * .30 + np.exp(-((q - 1.75) / .04) ** 2) * .35; c = mix(c, '7a5830', np.clip(ring * .7 * wear, 0, .7)); bub = np.clip(fb('bu', 1.8, .15, .02) - 1.1, 0, 1)
    t = .5 * fb('to', 1.35, .15, .0015) + .85 * fb('to2', 1.8, 1.1, .2) + .9 * lift; tear = sm(2.02, 2.05, t) * wear; paper = sm(1.90, 1.93, t) * (1 - tear) * wear; c = mix(c, 'cbb992', paper * .9); pl = tone(lin('a89a80')[None, None], 1 + .10 * s + .06 * m); c = mix(c, pl, tear); g = sm(.4, 2., fb('gr', 1.6, .4, .008)); c = mix(c, '5a4a34', np.clip(.13 * g + .5 * seam + .15 * lift, 0, .7)); ln = np.abs(fb('cr', 2.0, .8, .01)); cr = np.exp(-ln / .010) * sm(.6, 1.4, fb('crm', 1.8, .7, .08)); c = mix(c, '6d5a40', cr * .4)
    h = .00005 * ink - .00035 * tear - .00018 * paper + .0010 * lift * (1 - tear) - .0004 * seam + .0010 * bub + .0007 * m + .00012 * cr + .000012 * s; save(level(c, target), .80 + .06 * tear - .05 * g + .02 * s, h=h, reach=.006, tags=['wall', 'interior', 'wallpaper', *tags], phys='paper', notes=notes)
def _petals(X, Y, cx, cy, r, n, a0=0., depth=.35): dx, dy = X - cx, Y - cy; rr = np.hypot(dx, dy); th = np.arctan2(dy, dx) - a0; return r * (1 - depth + depth * np.abs(np.cos(th * n / 2))) - rr
def _leaf(X, Y, cx, cy, a, L, w): dx, dy = X - cx, Y - cy; p = dx * np.cos(a) + dy * np.sin(a); q = -dx * np.sin(a) + dy * np.cos(a); t = np.clip(p / L, 0, 1); return np.where((p > 0) & (p < L), w * np.sin(np.pi * t ** .8) * 1.0 - np.abs(q - .12 * w * np.sin(p * 90)), -1.)
def _wrap(v, P): return (v + P / 2) % P - P / 2
def wallpaper_floral():
    def paint(X, Y):
        P = .30; out = []; stem = -np.ones_like(X); lf = stem.copy(); lf2 = stem.copy(); ro = stem.copy(); ro2 = stem.copy(); ro3 = stem.copy(); bud = stem.copy()
        for ox, oy in ((0, 0), (P / 2, P / 2)):
            x = _wrap(X - ox, P); y = _wrap(Y - oy, P); sx = .032 * np.sin(y / P * 2 * np.pi); stem = np.maximum(stem, .0016 - np.abs(x - sx) * .8)
            for k, (yy, sg) in enumerate(((-.11, 1), (-.075, -1), (-.035, 1), (.045, -1), (.08, 1), (.115, -1))): bx = .032 * np.sin(yy / P * 2 * np.pi); a = np.pi / 2 - sg * 1.0; q = _leaf(x, y, bx, yy, a, .046, .0105); lf = np.maximum(lf, q); lf2 = np.maximum(lf2, np.minimum(q, .0009 - np.abs(-(x - bx) * np.sin(a) + (y - yy) * np.cos(a))))
            for cx, cy, r in ((0, 0, .036), (.044, .034, .021), (-.040, -.030, .019)):
                ro = np.maximum(ro, _petals(x, y, cx, cy, r, 7, .3, .16)); th = np.arctan2(y - cy, x - cx); rr = np.hypot(x - cx, y - cy)
                for f in (.80, .58, .36): ro2 = np.maximum(ro2, r * .045 - np.abs(rr - r * f * (1 + .07 * np.sin(th * 5 + f * 20))) - r * .05 * (np.sin(th * 2.5 + f * 31) > .55))
                ro3 = np.maximum(ro3, r * .17 - rr); 
            for cx, cy in ((.075, .02), (-.075, .0), (.06, -.07), (-.066, .072)): bud = np.maximum(bud, _petals(x, y, cx, cy, .0075, 5, 1., .5))
        return [(stem, '6f7a52'), (lf, '7c8a5e'), (lf2, '51613f'), (bud, '8a94a8'), (ro, 'c08a80'), (ro2, '8f4a48'), (ro3, '7a3636')]
    _wp('wallpaper_floral', 1.2, paint, 'd9cba9', .42, 'Faded cabbage-rose paper, 0.3 m repeat, 0.6 m drops', ['house', 'hotel'])
def wallpaper_stripe():
    def paint(X, Y):
        P = .10; x = _wrap(X, P); x2 = _wrap(X - .05, P); y = _wrap(Y, .06); y2 = _wrap(Y - .03, .06); g = np.maximum(np.maximum(_leaf(x2, y, 0, -.012, 1.2, .020, .0036), _leaf(x2, y, 0, -.012, 1.94, .020, .0036)), _petals(x2, y, 0, .012, .0062, 5, .3, .45)); return [(.024 - np.abs(x), '8b9a86'), (.0010 - np.abs(np.abs(x) - .021), 'c4b88f'), (.0008 - np.abs(np.abs(x) - .0275), '6f7f6c'), (.0022 - np.hypot(x, y2), 'c4b88f'), (g, '93744e')]
    _wp('wallpaper_stripe', 1.2, paint, 'd3c7a5', .36, 'Sage regency stripe with a small sprig', ['house', 'office'])
def wallpaper_damask():
    def paint(X, Y):
        P, Q = .30, .40; m = -np.ones_like(X); v = m.copy()
        for ox, oy in ((0, 0), (P / 2, Q / 2)):
            x = np.abs(_wrap(X - ox, P)); y = _wrap(Y - oy, Q); og = .0042 - np.abs(x - (.074 + .066 * np.cos(y / Q * 2 * np.pi))) * .75; m = np.maximum(m, og)
            for (cx, cy, a, L, w) in ((0, -.09, 1.57, .165, .021), (.006, -.075, .85, .080, .014), (.006, -.040, 1.05, .078, .0125), (.004, -.005, 1.2, .070, .011), (.004, -.09, .25, .058, .011), (.004, -.095, -.6, .046, .009), (0, -.135, 1.57, .035, .010)): q = _leaf(x, y, cx, cy, a, L, w); m = np.maximum(m, q); dx, dy = x - cx, y - cy; v = np.maximum(v, np.minimum(q - .002, .0008 - np.abs(-dx * np.sin(a) + dy * np.cos(a))))
            m = np.maximum(m, _petals(x, y, 0, .100, .019, 8, 0, .4)); v = np.maximum(v, _petals(x, y, 0, .100, .007, 6, 0, .4))
        return [(m, '7a2f2c'), (v, 'a98a55')]
    _wp('wallpaper_damask', 1.2, paint, '55201f', .055, 'Deep red damask for hotels, saloons, mansions; 0.3 x 0.4 m repeat', ['rich', 'saloon', 'hotel'], wear=.35)

def _tiles(name, W_, edge, idn, colr, target, joint, crown, rough, notes, tags, grout='8d8472', gl=.10, dirt=1., n=9999, bev=.0012, crz=.4, chipp=.25):
    """edge: distance from the tile edge in metres, idn: whole number per tile."""
    s = fb('s', .6, .004); m = fb('m', 1.7, .5, .008); wo = .00018 * fb('wo', 1.3, .03, .0015); e = edge + wo; r = rng('t'); ID = r.random(n)[idn % n]; tx = (r.random(n)[(idn * 7 + 3) % n] - .5); ty = (r.random(n)[(idn * 5 + 1) % n] - .5); x, y = xy(); t = sm(joint / 2 - .0001, joint / 2 + .0004, e); ch = sm(.0, .25, .6 * fb('ch', 1.3, .03, .001) - 1.65 + 1.3 * np.exp(-np.maximum(e, 0) / .003)) * (r.random(n)[(idn * 3 + 2) % n] < chipp) * t
    cz, _ = _craze('cz', .016, .00016); cz = cz * (r.random(n)[(idn * 11 + 5) % n] < crz); lp = np.exp(-_crack_lines('ck', -.9, .9, .0004) * 0) * _crack_lines('ck', -.9, .9, .0004); h = t * (.0014 + (ID - .5) * .0005 + crown * (1 - np.exp(-np.maximum(e - joint / 2, 0) / (bev * 3)))) + (1 - t) * (.0004 * fb('g', 1., .01) + .0002) - ch * .0010 + .00004 * m - lp * .0006 + tx * .0016 * np.sin(2 * np.pi * x / W_ * 1) * 0
    c = colr(ID, m, s); c = tone(c, .95 + .10 * r.random(n)[(idn * 13 + 7) % n]); c = mix(c, '6b5a42', cz * .42 * (.5 + .5 * u(m))); c = mix(c, 'b9a98a', ch * .8); g = tone(lin(grout)[None, None], 1 + .12 * s + .1 * m); g = mix(g, '352c22', np.clip(.35 + .30 * m, 0, .85) * dirt); c = mix(g, c, t); film = np.clip((.10 + .13 * u(m * 1.4) + .5 * np.exp(-np.maximum(e - joint / 2, 0) / .0022)) * dirt, 0, .8); c = mix(c, '6a5a44', film * t * .5); c = mix(c, '2d251c', lp * .8)
    save(level(c, target), np.where(t > .5, rough + gl * u(m * 1.3) + .22 * film + .4 * ch, .88) + .01 * s, h=h, reach=.005, tags=tags, phys='ceramic', notes=notes)
def _grid(px, py, brick=0.):
    x, y = xy(); r = np.floor(y / py).astype('i4'); X = x + (r % 2) * brick * px; c = np.floor(X / px).astype('i4') % max(1, round(mtl.W / px)); fx, fy = X % px, y % py; return np.minimum(np.minimum(fx, px - fx), np.minimum(fy, py - fy) + 0 * X), r * 97 + c
def tile_subway():
    begin('tile_subway', 1.216); e, i = _grid(.152, .076, .5); _tiles('tile_subway', 1.216, e, i, lambda d, m, s: tone(ramp(d, (0, 'd6d2c2'), (.5, 'e2dfd2'), (1, 'e9e6dc')), 1 + .01 * m), .62, .0018, .0007, .10, 'White glazed 152 x 76 mm wall tile, crazed glaze', ['wall', 'interior', 'kitchen', 'washroom', 'station', 'hospital'])
def tile_green():
    begin('tile_green', 1.216); e, i = _grid(.152, .152); _tiles('tile_green', 1.216, e, i, lambda d, m, s: tone(ramp(d, (0, '5a7a65'), (.5, '648570'), (1, '6f907a')), 1 + .03 * m), .19, .0022, .0008, .12, 'Sea-green 152 mm wall tile', ['wall', 'interior', 'washroom', 'cafe'])
def _hexes(size):
    x, y = xy(); a = size; ny = round(mtl.W / (a * np.sqrt(3))); nx = round(mtl.W / a); X = x / mtl.W * nx; Y = y / mtl.W * ny; best = None
    for k, (ox, oy) in enumerate(((0, 0), (.5, .5))):
        i = np.floor(X - ox + .5); j = np.floor(Y - oy + .5); dx = (X - ox - i) * a; dy = (Y - oy - j) * a * np.sqrt(3); dx, dy = np.broadcast_arrays(dx, dy); q = np.maximum(np.abs(dx), np.abs(dx) * .5 + np.abs(dy) * np.sqrt(3) / 2); I = np.broadcast_to((i % nx).astype('i4'), q.shape); J = np.broadcast_to((j % ny).astype('i4'), q.shape)
        if best is None: best = [q, I, J, np.zeros_like(I)]
        else: w = q < best[0]; best = [np.where(w, q, best[0]), np.where(w, I, best[1]), np.where(w, J, best[2]), np.where(w, 1, best[3])]
    return a / 2 - best[0], best[1], best[2], best[3], nx, ny
def tile_hex():
    """25 mm white hexagon mosaic with black flowers."""
    begin('tile_hex', 1.2); e, I, J, k, nx, ny = _hexes(.025); row = J * 2 + k; col = I * 2 + k; R2, C2 = 14, 16   # lattice in half steps: a flower is one black centre and its six neighbours
    def near(cr, cc): dr = (row - cr + R2 / 2) % R2 - R2 / 2; dc = (col - cc + C2 / 2) % C2 - C2 / 2; return ((np.abs(dr) == 1) & (np.abs(dc) == 1)) | ((dr == 0) & (np.abs(dc) == 2))
    # ny*2 rows and nx*2 half columns must hold whole repeats
    flower = near(3, 3) | near(10, 11); idn = row * 211 + col; _tiles('tile_hex', 1.2, e, idn, lambda d, m, s: np.where(flower[..., None], ramp(d, (0, '1b1b1d'), (1, '2c2b2c')), ramp(d, (0, 'cbc4b1'), (.5, 'd6d0bf'), (1, 'e0dccd'))), .44, .0020, .0004, .26, 'Unglazed 25 mm hexagon floor mosaic, white with black flowers', ['floor', 'interior', 'washroom', 'bank', 'barber', 'cafe'], gl=.18, dirt=1.15, n=99991, crz=0, chipp=.03)
def tile_checker():
    begin('tile_checker', 1.2); e, i = _grid(.15, .15); x, y = xy(); b = ((np.floor(x / .15) + np.floor(y / .15)) % 2 == 0); q = fb('ve', 1.5, .12, .001)
    _tiles('tile_checker', 1.2, e, i, lambda d, m, s: np.where(b[..., None], tone(ramp(np.clip(d * .5 + .25 + .1 * q, 0, 1), (0, '1d1c1c'), (1, '3a3735')), 1), tone(ramp(np.clip(d * .5 + .25 + .1 * q, 0, 1), (0, 'b9ad95'), (1, 'd8cfba')), 1)), .27, .0012, .0002, .30, 'Black and cream 150 mm checker floor', ['floor', 'interior', 'cafe', 'kitchen', 'hotel'], gl=.25, dirt=1., crz=.1, chipp=.12)
def _marble(name, cols, veinc, target, notes, vs=1., slab=.6, tags=()):
    begin(name, 1.2 if slab else 1.5); s = fb('s', .6, .004); m = fb('m', 1.8, .8, .01); x, y = xy(); wx = .07 * fb('wx', 1.9, .8, .004); wy = .07 * fb('wy', 1.9, .8, .004); v = np.zeros((mtl.N, mtl.N), 'f4')
    for k, (b, w, a) in enumerate(((.9, .012, 1.), (.4, .008, .6), (.16, .010, .35))): n = np.abs(warp(fb(f'v{k}', 2.2, b, b / 6, ax=1.9), wx * b, wy * b)); v = np.maximum(v, a * np.exp(-n / (w * vs * 3)) * sm(-.6, 1., fb(f'vb{k}', 1.8, b, b / 8))); v = np.maximum(v, a * .45 * np.exp(-n / (w * vs * 16)))
    cl = warp(fb('cl', 1.7, .5, .004), wx, wy); c = ramp(np.clip(.5 + .17 * cl + .03 * s, 0, 1), *cols); c = mix(c, veinc, np.clip(v, 0, 1) * .85); e = np.full((mtl.N, mtl.N), 1., 'f4'); j = 0 * e
    if slab: e, i = _grid(slab, slab); r = rng('t').random(500)[i % 500]; c = tone(c, .93 + .12 * r); j = sm(.0011, .0005, e); c = mix(c, '4a4033', j * .8)
    wear = u(1.2 * fb('w', 1.7, .7, .02)); sc = np.clip(strokes('sc', 900, .06, .0001, spread=9, bend=.2), 0, 1); c = mix(c, '8a7a60', .05 + .07 * wear + .08 * sc); save(level(c, target), .12 + .20 * wear + .12 * sc + .6 * j + .01 * s, h=.00005 * m - j * .0010 - .000012 * sc - .00002 * v + (0 if not slab else .0002 * (np.exp(-e / .001) * -1)), reach=.003, tags=['marble', 'interior', *tags], phys='stone', notes=notes)
def marble_white(): _marble('marble_white', ((0, 'b9b5ab'), (.5, 'd6d2c8'), (1, 'e6e3db')), '6d6e70', .58, 'Veined white marble slab without joints: counters, wainscot, soda fountain', slab=0, tags=['bank', 'counter'])
def marble_floor(): _marble('marble_floor', ((0, 'aaa495'), (.5, 'c9c2b2'), (1, 'ddd7ca')), '75706a', .48, 'Bank floor, 0.6 m squares walked dull', slab=.6, tags=['floor', 'bank'])
def marble_green(): _marble('marble_green', ((0, '16241d'), (.5, '27402f'), (1, '45604a')), 'a9b8a4', .035, 'Verde antique: base courses, teller counters', vs=.8, slab=0, tags=['bank', 'hotel'])
def linoleum():
    begin('linoleum', 1.2); x, y = xy(); s = fb('s', .6, .004); m = fb('m', 1.7, .5, .008); P = .20; X = _wrap(x, P); Y = _wrap(y, P); X, Y = np.broadcast_arrays(X, Y); ed = .00015 * fb('ed', 1., .01, .001); X = X + ed; Y = Y + ed; r = np.abs(X) + np.abs(Y); q = np.maximum(np.abs(X), np.abs(Y)); mar = fb('ma', 1.2, .05, .002, ax=2); c = tone(ramp(.5 + .16 * mar, (0, '9a8a68'), (.5, 'b09f7a'), (1, 'c4b591')), 1)
    for mask, col in ((r < .088, '5b3a2a'), (r < .080, 'b09f7a'), (r < .062, '4a5b4a'), (r < .040, 'b8a67e'), (r < .022, '7a3a2c'), ((np.abs(X) > .082) & (np.abs(Y) > .082), '4a5b4a'), ((np.abs(X) > .091) & (np.abs(Y) > .091), '7a3a2c')): c = np.where(mask[..., None], tone(lin(col)[None, None], 1 + .10 * mar), c)
    w = sm(.6, 1.7, .6 * fb('w', 1.4, .3, .002) + .75 * fb('w2', 1.9, 1.1, .25)); jute = tone(ramp(.5 + .2 * np.sin(x * 2600) * np.sin(y * 2600), (0, '3d2c1e'), (1, '6e5338')), 1 + .1 * s); hole = sm(2.25, 2.28, .6 * fb('w', 1.4, .3, .002) + .75 * fb('w2', 1.9, 1.1, .25)); c = mix(c, '8d7b5c', w * .55); c = mix(c, jute, hole); ck = _crack_lines('ck', -.7, 1.1, .0006); sc = np.clip(strokes('sc', 900, .05, .00012, spread=9, bend=.2), 0, 1); c = mix(c, '3a2e22', np.clip(.13 * u(m * 1.5) + ck * .8 + sc * .12, 0, .9)); save(level(c, .20), .34 + .30 * w + .30 * hole + .06 * u(m) + .1 * sc, h=.00025 * m - .0009 * hole - ck * .0008 - .00003 * sc + .00001 * s, reach=.004, tags=['floor', 'interior', 'kitchen', 'poor'], phys='linoleum', notes='Printed linoleum, 0.2 m repeat, worn to the jute')
def terrazzo():
    begin('terrazzo', 1.2); x, y = xy(); s = fb('s', .6, .004); m = fb('m', 1.7, .6, .01); c = tone(lin('b5a88e')[None, None], 1 + .04 * s + .03 * m) * np.ones((mtl.N, mtl.N, 1), 'f4'); pal = ((0, '55504a'), (.12, '7a6f61'), (.35, 'a08c72'), (.55, 'c2b69e'), (.8, 'cfc7b4'), (.92, '8a4a38'), (1, '5a6a58'))
    for k, z in enumerate((.013, .007, .0035)): a, b, d = cells(f'c{k}', z, 1.); e = b - a; on = np.mod(d * 7.7, 1) < (.55, .5, .5)[k]; cc = tone(ramp(np.mod(d * 3.77, 1), *pal), 1 + .06 * fb(f'v{k}', 1.2, .008, .0006)); c = mix(c, cc, sm(.10, .16, e / z) * on)
    e, i = _grid(.6, .6); st = sm(.0017, .0013, e); w = u(1.2 * fb('w', 1.7, .7, .02)); c = mix(c, '7a6a50', .06 + .08 * w); c = mix(c, 'b08f55', st); save(level(c, .30), .14 + .20 * w - .02 * st, st * .9, h=.00005 * m - .00002 * s * .2 + .00006 * st, reach=.002, tags=['floor', 'interior', 'station', 'theatre', 'bank'], phys='stone', notes='Ground marble-chip floor, brass strips every 0.6 m')
