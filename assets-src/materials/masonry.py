"""Brick, stone, concrete, stucco, plaster."""
import numpy as np
import mtl
from mtl import *

def _brick_col(G, pal, mortar, soot=.35, efflo=.12, sat=1., target=.16):
    b = (G.part == 1); grit = fb('grit', .55, .02, None); mid = fb('mid', 1.5, .25, .01); g1 = G.tex(fb('fire', 1.7, .3, .004)); g2 = G.tex(fb('pits', 1., .02, None), 3)
    t = np.clip(G.r(1) * .8 + .1 + .09 * g1, 0, 1); col = ramp(t, *[(i / (len(pal) - 1), p) for i, p in enumerate(pal)])
    dark = sm(.86, .93, G.r(2)); col = mix(col, tone(col, .45), dark * (.55 + .3 * u(g1)))                       # overburnt bricks
    flash = sm(.55, 1, G.r(4)) * sm(.02, .09, np.abs(G.lx)); col = tone(col, 1 - .28 * flash * u(g1 * 1.5))      # kiln flashing at the ends
    col = tone(col, 1 + .10 * grit + .13 * g2 * .7); col = tone(col, .9 + .24 * (G.r(3) - .3)); col = mix(col, 'c98d6c', sm(1.5, 2.6, g2) * .5)   # sand and grog specks
    sp, d = dots('iron', .007, .0004, .0016, .35); col = tone(col, 1 - sp * .65)
    m = tone(mix(mortar, tone(lin(mortar)[None, None], .62), u(mid)), 1 + .16 * grit); sd, d = dots('sand', .0022, .0003, .0009, .8); m = mix(m, ramp(d, (0, '4c4238'), (.5, 'b09a78'), (1, 'e2d6c0')), sd * .55)
    lime = sm(.6, 2.4, fb('lime', 2.1, 1.2, .01) + .4 * mid) * efflo; col = mix(m, col, b); smear = b * sm(.0052, .001, _edge(G)) * u(mid * 2) ; col = mix(col, m, smear * .22); col = mix(col, 'd9d0c2', lime * (.5 + .5 * u(grit)))
    return col, b, grit, g1, g2, mid
def _edge(G):
    z = blur((G.part == 1).astype('f4'), .003); return np.clip((z - .5) * .012, 0, .006)
def _soot(col, G, amt, key='soot'):
    """Black coal soot: heavy in broad patches, in hollows and under ledges, washed off where rain runs."""
    a = fb(key, 2., 1.6, .02); wash = run((np.maximum(0, fb(key + 'w', 1.2, .5, .02, ay=.4) - .4)), .5); cav = cavity(G.z if G else np.zeros((mtl.N, mtl.N)), .012); k = np.clip(amt * (.75 + .30 * a - .55 * wash + cav * 110), 0, 1); return mix(col, '211d1a', k * .86), k

def brick_red():
    G = begin('brick_red', 0, 'brick'); col, b, g, g1, g2, mid = _brick_col(G, ['6b3526', '7c4130', '8d4c36', '9a5a41', 'a86c4e'], 'a39a88'); col, k = _soot(col, G, .16)
    col = tone(mix(col, '6b5a48', .10 + .10 * u(mid)), 1); save(level(col, .135, .88), .90 - .07 * b * u(g1) + .03 * g - .02 * k, detail=(.00010 * g + .00014 * g2 * b), reach=.02, tags=['wall', 'exterior', 'brick'], phys='brick', notes='Common bond, hand-made face brick, 218 x 67 mm module')
def brick_sooty():
    G = begin('brick_sooty', 0, 'brick_rough'); col, b, g, g1, g2, mid = _brick_col(G, ['5b2f24', '6d3a2c', '7d4836', '8a563f'], '857b6c', efflo=.22); col, k = _soot(col, G, .80)
    save(level(col, .050, .62), .93 - .05 * b * u(g1) + .03 * g - .06 * k, detail=(.00013 * g + .00018 * g2 * b), reach=.02, tags=['wall', 'exterior', 'brick', 'industrial'], phys='brick', notes='Spalled wall beside the railway, coal soot with rain-washed streaks')
def brick_buff():
    G = begin('brick_buff', 0, 'brick_pressed'); col, b, g, g1, g2, mid = _brick_col(G, ['a98a63', 'b79a72', 'c2a67e', 'b08f6b', 'cbb28c'], '9a9080', efflo=.05); col, k = _soot(col, G, .20)
    sp, _ = dots('mang', .005, .0004, .0013, .5); col = tone(col, 1 - .6 * sp * b); save(level(col, .27), .84 - .08 * b + .03 * g, detail=(.00006 * g + .00007 * g2 * b), reach=.015, tags=['wall', 'exterior', 'brick', 'downtown'], phys='brick', notes='Pressed buff face brick with thin joints')
def brick_painted():
    G = begin('brick_painted', 0, 'brick'); col, b, g, g1, g2, mid = _brick_col(G, ['6b3526', '7c4130', '8d4c36', '9a5a41'], 'a39a88'); br, _ = _soot(col, G, .15); br = level(br, .13)
    a = fb('peel', 1.25, .5, .003); per = G.r(6) - .5; e = cavity(G.z, .02) * 120; keep = a * .8 + per * 1.1 + e * .9 + .75 + .25 * g1; p = sm(-.06, .06, keep); film = p * .00035
    worn = sm(.8, .0, keep); w = mix('d8d0bd', 'b9ae98', u(fb('age', 1.9, 1.5, .02))); w = tone(w, 1 + .035 * g + .05 * per); cr = ridge(fb('craze', 1.3, .03, .0015), .05) * sm(.2, 1.2, a + .5); w = mix(w, '7a7060', cr * .35 * p); w = mix(w, br, worn * .28 * u(g * 1.6))
    col = mix(br, w, p); d = run(np.maximum(0, fb('drip', 1.2, .4, .015, ay=.3) - .8), .45); col = mix(col, '6a5d4c', np.clip(d * .7 + .10 + .16 * u(mid) + np.maximum(0, e) * .22, 0, .75))
    save(level(col, .40), np.where(p > .5, .74 - .06 * u(a), .91) + .03 * g, detail=film + .00008 * g + .0001 * g2 * b * (1 - .5 * p), reach=.02, tags=['wall', 'exterior', 'brick', 'paint'], phys='brick', notes='Whitewashed brick, paint lost brick by brick')

def brick_paving():
    G = begin('brick_paving', 0, 'brick_paving'); col, b, g, g1, g2, mid = _brick_col(G, ['5a3a30', '6a4236', '7a4d3d', '875a48', '6b4a42'], '6e6252', efflo=0); hi = G.z - blur(G.z, .06); worn = b * sm(-.001, .004, hi) * u(fb('w', 1.4, .5, .004) + .4)
    dirt = np.clip(sm(.0, .008, -hi) * 1.1 + .25 * u(fb('d', 1.6, .6, .003) * 1.4), 0, 1); col = mix(col, '6b5c48', dirt * .8); col = mix(col, tone(col, 1.25), worn * .3); oil = sm(1.3, 2.2, fb('oil', 1.7, .7, .01)); col = tone(col, 1 - .5 * oil)
    save(level(col, .105, .85), .86 - .26 * worn - .2 * oil + .04 * g, detail=.00010 * g + .00012 * g2 * b, reach=.03, tags=['ground', 'street', 'brick'], phys='brick', notes='Street brick, worn round by wheels, grit in the joints')

def _pores(key, size, rmin, rmax, keep, depth):
    p, d = dots(key, size, rmin, rmax, keep, .35); return -p * depth, p
def limestone_ashlar():
    """Sawn and tooled bank-front blocks, 600 x 300 mm, 4 mm joints."""
    begin('limestone_ashlar', 2.4); x, y = xy(); r = np.floor(y / .3).astype(int); X = x + (r % 2) * .3; c = np.floor(X / .6).astype(int) % 4; id = rng('b').random((8, 4)); ID = id[r % 8, c]; ID2 = rng('b2').random((8, 4))[r % 8, c]; wob = .0004 * fb('wob', 1.3, .15, .006); e = np.minimum(np.minimum(X % .6, .6 - X % .6), np.minimum(y % .3, .3 - y % .3)) + wob; chip = np.maximum(0, fb('chip', 1.3, .08, .003) - 1.5)
    j = sm(.0036, .0022, e); s = fb('f', .7, .02); m = fb('m', 1.6, .4, .01); shell = np.zeros((mtl.N, mtl.N), 'f4')
    for k, (z, a, b) in enumerate(((.006, .0004, .0016), (.013, .0006, .003))): shell += dots(f'sh{k}', z, a, b, .6, .45)[0] * (.5 + .5 * k)
    pit = np.clip(shell, 0, 1) * u(m * 1.5); tool = np.sin((x + .002 * fb('t', 1.4, .2, .01)) / .0062 * 2 * np.pi) * sm(.012, .016, e) * sm(.026, .022, e) * .00022
    h = -.0030 * j + .0014 * (1 - np.exp(-np.maximum(e - .002, 0) / .0014)) + (ID - .5) * .0008 + .00008 * s + .00022 * m - pit * .0007 + tool - chip * np.exp(-e / .006) * .003
    bed = fb('bed', 1.5, .5, .004, ax=5); col = ramp(np.clip(.5 + .22 * (ID - .5) * 2 + .10 * bed + .08 * s, 0, 1), (0, 'a89c86'), (.5, 'c2b69f'), (1, 'd3c9b4')); col = tone(col, 1 - .28 * pit); iron = sm(.9, 2.2, fb('ir', 1.8, .5, .004, ax=3)); col = mix(col, 'a8834f', iron * .28); col = mix(col, tone(lin('958b79')[None, None], 1 + .1 * s), j * .95)
    rain = run(np.maximum(0, fb('r', 1.1, .25, .01, ay=.25) - .5) + 1.4 * j * (np.minimum(y % .3, .3 - y % .3) < .004) * u(m * 2), .22); dirt = np.clip(rain * .42 + .14 * u(m) + cavity(h, .01) * 160, 0, .85); col = mix(col, '3a342c', dirt * .62)
    save(level(col, .40), .84 + .04 * s * .6 - .05 * ID2 + .06 * pit, h=h, reach=.02, tags=['wall', 'exterior', 'stone', 'bank'], phys='stone', notes='Oolitic limestone blocks 600 x 300 mm with shell fragments, margin tooling and rain dirt')
def limestone_rubble():
    """Quarry-faced blocks: split faces standing 20 mm proud."""
    begin('limestone_rubble', 2.4); x, y = xy(); R = rng('c'); hs = R.uniform(.8, 1.3, 12); hs = np.r_[0, np.cumsum(hs / hs.sum() * 2.4)]; r = np.clip(np.searchsorted(hs, y[:, 0], 'right') - 1, 0, 11); lo, hi = hs[r][:, None], hs[r + 1][:, None]; e = np.full((mtl.N, mtl.N), 9., 'f4'); ID = np.zeros_like(e); wx = x + .004 * fb('wx', 1.4, .2, .004)
    for q in range(12):
        n = 6; w = R.uniform(.6, 1.5, n); v = np.r_[0, np.cumsum(w / w.sum() * 2.4)]; off = R.random() * 2.4; m = r == q; X = (wx[m] + off) % 2.4; i = np.clip(np.searchsorted(v, X, 'right') - 1, 0, n - 1); e[m] = np.minimum(X - v[i], v[i + 1] - X); ID[m] = R.random(n)[i]
    e = np.minimum(e, np.minimum(y - lo, hi - y) + .003 * fb('wy', 1.4, .2, .004)); e = np.maximum(e, 0); j = sm(.009, .006, e); a, b, d = cells('fac', .075, 1.); a2, b2, d2 = cells('fac2', .028, 1.); warpn = fb('n', 1.6, .3, .003); f1 = np.abs(fb('split', 1.35, .16, .004)); s = fb('s', .7, .015); m = fb('m', 1.6, .5, .01)
    face = (1 - np.exp(-np.maximum(e - .006, 0) / .022)) * (.017 + .008 * ID) + sm(.006, .03, e) * ((d - .5) * .0045 + (d2 - .5) * .0016 + .0028 * warpn - .0022 * f1); h = face * (1 - j) + j * (.0025 + .0006 * fb('mo', 1, .02)) + .00012 * s
    col = ramp(np.clip(.5 + (ID - .5) * .9 + .1 * warpn, 0, 1), (0, '8d8371'), (.5, 'b1a58c'), (1, 'c9bea6')); col = tone(col, 1 + .07 * s + .06 * (d - .5)); col = mix(col, 'a27c4c', sm(.8, 2.2, fb('ir', 1.7, .4, .004)) * .4); col = mix(col, '9b917f', j); lich, _ = dots('li', .06, .004, .022, .30, .4); lich = lich * u(fb('l2', 1.2, .03) * 2); col = mix(col, '7c8068', lich * .45); col = mix(col, '39332b', np.clip(cavity(h, .02) * 45 + .22 * u(m * 1.5), 0, .8) * .75)
    save(level(col, .30), .90 + .03 * s, h=h, reach=.06, tags=['wall', 'exterior', 'stone', 'foundation'], phys='stone', notes='Quarry-faced coursed rubble')
def _craze(key, size, w, soft=None):
    """Network of thin cracks: 1 on a crack."""
    q = fb(key + 'w', 1.6, size * 3, size / 25) * size * .16; q2 = fb(key + 'v', 1.6, size * 3, size / 25) * size * .16; a, b, d = cells(key, size, 1.); return warp(np.exp(-(b - a) / w), q, q2), d
def _crack_lines(key, n, big_=1.2, w=.0007):
    """A few long wandering cracks along the zero lines of a smooth field, broken up."""
    f = fb(key, 2.0, big_, .006); gx, gy = slope(f); d = np.abs(f) / np.maximum(np.hypot(gx, gy), .5); brk = sm(.2, .9, fb(key + 'b', 1.8, .8, .05) + n); wid = w * (.4 + 1.2 * u(fb(key + 'c', 1.4, .2, .004))); return np.exp(-(d / wid) ** 2) * brk
def stucco():
    begin('stucco', 2.4); s = fb('s', .6, .012); t = fb('t', 1.15, .09, .003); m = fb('m', 1.8, .6, .01); sw = np.maximum(t, -.3) ; tr = strokes('tr', 900, .28, .003, .5, 1.1, 1.2); ck = _crack_lines('ck', -.35, 1.1); a, _, d = cells('ag', .0045, 1.); ag = sm(.0016, .0004, a) * (d > .55)
    h = .0011 * sw + .0009 * m + .00022 * s + .0005 * np.tanh(tr * .8 - .4) + ag * .0006 - ck * .003; col = ramp(.5 + .16 * m + .06 * s, (0, 'b7a684'), (.5, 'd0c1a0'), (1, 'e0d5ba')); wash = run(np.maximum(0, fb('w', 1.1, .3, .01, ay=.3) - .6), .5); dirt = np.clip(.45 * wash + cavity(h, .012) * 200 + .12 * u(m * 2), 0, .85); col = mix(col, '6d5f4a', dirt * .5)
    pt = sm(.02, .06, (.55 * fb('pat', 1.5, .3, .006) + .85 * fb('pat2', 1.8, 1.2, .3)) - 1.85); col = mix(col, 'a89c86', pt * .8); h = h - pt * .0018; col = mix(col, '3e352a', ck * .7); save(level(col, .46), .90 + .02 * s - .02 * u(m), h=h, reach=.012, tags=['wall', 'exterior', 'stucco'], phys='plaster', notes='Lime-cement stucco, trowel marks, hairline cracks, patches where the top coat has gone')
def concrete_board():
    """Poured wall showing the grain, joints and nails of its board forms."""
    begin('concrete_board', 2.4); x, y = xy(); n = 16; yy = (y + .0006 * fb('wb', 1.5, 1., .02, ax=4)) / 2.4 * n; r = np.floor(yy).astype(int) % n; f = yy - np.floor(yy); T = lambda k: rng(k).random(n)[r]; e = np.minimum(f, 1 - f) * 2.4 / n; s = fb('s', .65, .012); m = fb('m', 1.7, .7, .01)
    gr = fb('g', 1., .06, .0012, ax=22); fin = np.exp(-(e / .0016) ** 2) * (T('fin') > .15) * u(fb('fb', 1.5, .5, .01, ax=3) * 2 + .6); hz, hp = _pores('bug', .028, .0008, .0055, .5, .0028); hz2, hp2 = _pores('bug2', .010, .0004, .0016, .5, .001); lift = np.abs(y - 1.2 - .02 * fb('l', 2, 2.4, .1, ay=99)) ; ck = _crack_lines('ck', -.6, 1.4)
    agg = sm(1.1, 1.5, (.65 * fb('hc', 1.6, .3, .01) + .75 * fb('hc2', 1.8, 1.2, .3)) - 1.05) ; a, _, d = cells('st', .016, 1.); st = sm(.008, .004, a) * agg; h = (T('z') - .5) * .0040 + (f - .5) * (T('t') - .5) * .0025 + gr * .00022 + fin * .0022 + hz + hz2 + .0005 * m + .00010 * s - agg * .003 + st * .003 - ck * .003
    col = ramp(.5 + (T('c') - .5) * .75 + .13 * m + .05 * gr + .05 * s, (0, '7d776c'), (.5, 'a19a8c'), (1, 'bfb8a8')); col = mix(col, ramp(d, (0, '6f5f4d'), (1, 'a8977c')), st * .7); wash = run(np.maximum(0, fb('w', 1., .2, .008, ay=.2) - .7), .6); col = mix(col, '3b362e', np.clip(wash * .5 + .8 * np.maximum(hp, hp2 * .6) + .15 * u(m) + ck, 0, .9) * .7); lime = run(sm(1.9, 2.6, fb('lm', 1.3, .3, .01)), .35); col = mix(col, 'cfc9bb', np.clip(lime * 1.4, 0, .6))
    rst = run(dots('rst', .5, .003, .006, .3)[0], .16); col = mix(col, '7a4a26', np.clip(rst * 9, 0, .6)); save(level(col, .25), .86 + .05 * s * .5 - .07 * u(m), h=h, reach=.015, tags=['wall', 'exterior', 'concrete', 'industrial'], phys='concrete', notes='Board-formed concrete: fins, air holes, honeycombing, lime and rust runs')
def concrete_sidewalk():
    """Broom-finished paving in 1.2 m squares, tooled edges, cracked."""
    begin('concrete_sidewalk', 2.4); x, y = xy(); fx, fy = x % 1.2, y % 1.2; e = np.minimum(np.minimum(fx, 1.2 - fx), np.minimum(fy, 1.2 - fy)); q = (np.floor(y / 1.2) * 2 + np.floor(x / 1.2)).astype(int); T = rng('q').random(4)[q]; s = fb('s', .6, .010); m = fb('m', 1.7, .7, .01); br = fb('b', .8, .02, .0012, ay=30); wear = u(fb('we', 1.7, .8, .02)); ck = _crack_lines('ck', -.45, 1.3, .0012); ex, d = dots('ex', .0065, .0009, .0028, .8, .35); edge = np.exp(-np.maximum(e - .006, 0) / .003)
    h = -.009 * sm(.006, .003, e) - edge * .003 + sm(.05, .055, e) * br * .00025 * (1 - .8 * wear) + .0006 * m + .00015 * s + ex * .0004 * wear - ck * .006 + (T - .5) * .002; col = ramp(.5 + (T - .5) * .3 + .12 * m + .07 * s, (0, '867f71'), (.5, 'a39b8b'), (1, 'bbb3a2')); col = mix(col, ramp(d, (0, '5d5348'), (.4, '8f8068'), (.8, 'b9ab90'), (1, '77604a')), ex * wear * .65)
    gum, _ = dots('gum', .16, .006, .013, .10, .15); st = sm(.9, 2., fb('st', 1.8, .7, .01)); dirt = np.clip(sm(.012, .002, e) + ck * 1.2 + .22 * u(m * 1.4 + .3) + .5 * st, 0, 1); col = mix(col, '403930', dirt * .6); col = mix(col, '2b2825', gum * .75); save(level(col, .24), .87 - .10 * wear + .04 * s - .15 * gum - .08 * st, h=h, reach=.02, tags=['ground', 'street', 'concrete'], phys='concrete', notes='Sidewalk in 1.2 m squares; edges line up with the tile')
def plaster_wall():
    """Old lime plaster with distemper, trowel waves, hairlines, damp stain and a few losses to the brown coat."""
    begin('plaster_wall', 2.4); s = fb('s', .7, .008); m = fb('m', 1.9, .8, .02); tr = strokes('t', 500, .4, .006, .4, 1.2, .8); ck, d = _craze('c', .34, .0011); ck = ck * sm(.0, 1., fb('cb', 1.8, .8, .05)); hl = _crack_lines('hl', -.2, .9, .0005); los = sm(.02, .045, (.6 * fb('l', 1.5, .3, .003) + .8 * fb('l2', 1.8, 1.2, .3)) - 2.0); h = .0007 * m + .00025 * np.tanh(tr - .5) + .00003 * s - .0012 * np.maximum(ck, hl) - .0035 * los + los * .0005 * fb('lo', 1., .02)
    col = ramp(.5 + .14 * m + .03 * s, (0, 'c3b594'), (.5, 'd6cbae'), (1, 'e3dbc4')); damp = fb('dm', 1.9, .9, .01); ring = np.exp(-((damp - 1.2) / .10) ** 2) * .5 + sm(1.2, 1.8, damp) * .35; col = mix(col, '8a6a3e', ring * .5); col = mix(col, tone(lin('8f7f66')[None, None], 1 + .12 * s), los); hand = sm(.6, 2, fb('h', 1.6, .4, .01)); col = mix(col, '6b5b44', hand * .14 + .55 * np.maximum(ck, hl)); hair = strokes('hr', 1500, .012, .00006, spread=9, bend=1) * los; col = mix(col, '3a2a1c', np.clip(hair, 0, 1) * .7)
    save(level(col, .52), .82 - .10 * hand + .1 * los + .02 * s, h=h, reach=.012, tags=['wall', 'interior', 'plaster'], phys='plaster', notes='Aged cream distemper on lime plaster')
def plaster_painted():
    begin('plaster_painted', 2.4); s = fb('s', .8, .006); m = fb('m', 1.9, .8, .02); br = fb('b', 1., .01, .0008, ay=25); ck, _ = _craze('c', .5, .0009); ck *= sm(.4, 1.3, fb('cb', 1.8, .8, .05)); pe = .55 * fb('pe', 1.45, .25, .003) + .84 * fb('pe2', 1.8, 1.2, .25); fl = sm(1.9, 1.95, pe); lip = np.exp(-((pe - 1.86) / .06) ** 2); h = .0006 * m + .00005 * br + .00003 * s - .0010 * ck - .00045 * fl + .0004 * lip
    col = ramp(.5 + .10 * m + .03 * br, (0, '6f8470'), (.5, '7f947d'), (1, '92a48c')); col = mix(col, tone(lin('cbbd9f')[None, None], 1 + .05 * s), fl); wash = run(np.maximum(0, fb('w', 1.2, .4, .02, ay=.3) - 1), .5); col = mix(col, '4a4434', np.clip(.10 * u(m * 2) + .35 * wash + .7 * ck, 0, .8)); save(level(col, .24), .48 + .10 * u(m) + .02 * br + .38 * fl, h=h, reach=.01, tags=['wall', 'interior', 'plaster', 'paint', 'institution'], phys='plaster', notes='Institutional green oil paint, flaking: jails, hospital, station')
