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
    save(level(col, .135), .90 - .07 * b * u(g1) + .03 * g - .02 * k, detail=(.00010 * g + .00014 * g2 * b), reach=.02, tags=['wall', 'exterior', 'brick'], phys='brick', notes='Common bond, hand-made face brick, 218 x 67 mm module')
def brick_sooty():
    G = begin('brick_sooty', 0, 'brick_rough'); col, b, g, g1, g2, mid = _brick_col(G, ['5b2f24', '6d3a2c', '7d4836', '8a563f'], '857b6c', efflo=.22); col, k = _soot(col, G, .62)
    save(level(col, .062, .85), .93 - .05 * b * u(g1) + .03 * g - .06 * k, detail=(.00013 * g + .00018 * g2 * b), reach=.02, tags=['wall', 'exterior', 'brick', 'industrial'], phys='brick', notes='Spalled wall beside the railway, coal soot with rain-washed streaks')
def brick_buff():
    G = begin('brick_buff', 0, 'brick_pressed'); col, b, g, g1, g2, mid = _brick_col(G, ['a98a63', 'b79a72', 'c2a67e', 'b08f6b', 'cbb28c'], '9a9080', efflo=.05); col, k = _soot(col, G, .20)
    sp, _ = dots('mang', .005, .0004, .0013, .5); col = tone(col, 1 - .6 * sp * b); save(level(col, .27), .84 - .08 * b + .03 * g, detail=(.00006 * g + .00007 * g2 * b), reach=.015, tags=['wall', 'exterior', 'brick', 'downtown'], phys='brick', notes='Pressed buff face brick with thin joints')
def brick_painted():
    G = begin('brick_painted', 0, 'brick'); col, b, g, g1, g2, mid = _brick_col(G, ['6b3526', '7c4130', '8d4c36', '9a5a41'], 'a39a88'); br, _ = _soot(col, G, .15); br = level(br, .13)
    a = fb('peel', 1.5, .8, .003); per = G.r(6) - .5; e = cavity(G.z, .02) * 120; keep = a * .8 + per * 1.1 + e * .9 + .75 + .25 * g1; p = sm(-.06, .06, keep); film = p * .00035
    worn = sm(.8, .0, keep); w = mix('d8d0bd', 'b9ae98', u(fb('age', 1.9, 1.5, .02))); w = tone(w, 1 + .035 * g + .05 * per); cr = ridge(fb('craze', 1.3, .03, .0015), .05) * sm(.2, 1.2, a + .5); w = mix(w, '7a7060', cr * .35 * p); w = mix(w, br, worn * .28 * u(g * 1.6))
    col = mix(br, w, p); d = run(np.maximum(0, fb('drip', 1.2, .4, .015, ay=.3) - .8), .45); col = mix(col, '6a5d4c', np.clip(d * .5 + .12 * u(mid) + np.maximum(0, e) * .16, 0, .7))
    save(level(col, .40), np.where(p > .5, .74 - .06 * u(a), .91) + .03 * g, detail=film + .00008 * g + .0001 * g2 * b * (1 - .5 * p), reach=.02, tags=['wall', 'exterior', 'brick', 'paint'], phys='brick', notes='Whitewashed brick, paint lost brick by brick')
