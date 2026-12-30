"""Tileable bark, wood, rock and leaf textures for assets-src/nature. Run: tools/blender.sh assets-src/nature/surfaces.py [names] --tex"""
from uelib import *
S = 2048
HB = {}
def height(name):
    """Bark height 0..1 (1024 px) used for real displacement."""
    if name not in HB: HB[name] = np.asarray(Image.open(os.path.join(TEX, name + '_H.png'))).astype(float) / 255
    return HB[name]
def bark(name, seed, nx, ny, warp, gap, plate, cols, furrow, fib=(90, 5), fibre=.25, flake=0, lichen=.15, lcol='8f9a80', depth=26, moss=0., rnd=.5, strips=0., hue=.35, braid=0, bw=0.130, fur=.78):
    """Furrowed bark. nx, ny plates across and up a tile; gap furrow width; plate how flat ridges are; cols dark..light ridge colours; flake layers of scales."""
    if have(name): return
    rng = np.random.default_rng(seed); h = w = S; wx = (fbm(h, w, 3, 4, rng, 6, .58) - .5) * warp; wy = (fbm(h, w, 3, 3, rng, 5) - .5) * warp * .5; fine = fbm(h, w, 64, 64, rng, 5, .7); f = fbm(h, w, fib[1], fib[0], rng, 5, .62)
    e, f1, idd = cells(h, w, ny, nx, rng, wx + (f - .5) * .35, wy, .95); e2, _, id2 = cells(h, w, ny * 2 + 1, nx * 2, rng, wx * 2 + (f - .5) * .5, wy * 2, 1.)
    var = (.55 + .9 * fbm(h, w, 4, 6, rng, 4)); ridge = 1 - np.exp(-(e / (gap * var)) ** plate); H = ridge * (.72 + .28 * np.random.default_rng(1).random(nx * ny)[idd]); H = H * (.8 + .2 * sm(.0, .3, e2)); 
    if braid:     # interlacing ridges: furrows run along the level lines of noise stretched up the trunk
        q = 1e9
        for k, (a, b) in enumerate(((braid, max(2, braid // 4)), (braid + 3, max(2, braid // 3)))): n = fbm(h, w, b, a, rng, 6, .42); gx = np.hypot((np.roll(n, -4, 1) - np.roll(n, 4, 1)), np.roll(n, -4, 0) - np.roll(n, 4, 0)) / 8 * w / a + .10; q = np.minimum(q, np.abs(n - .5) / gx * (1. if k == 0 else 1.5))
        q = blur(q, 2.5); R = 1 - np.exp(-(q / (bw * (.45 + 1.1 * fbm(h, w, 5, 7, rng, 4)))) ** 1.15); cr = 1 - np.exp(-(e / (gap * .28 * var)) ** 1.2); H = R * (.35 + .65 * sm(0, 1.3, q)) * (.62 + .38 * cr) * (.85 + .15 * sm(0, .2, e2)); ridge = R
    for k in range(flake):     # overlapping plates with stepped edges
        a, _, i3 = cells(h, w, ny * (2 + k * 2), nx * (1 + k), rng, (fbm(h, w, 5, 6, rng, 5) - .5) * 3, (fbm(h, w, 5, 6, rng, 5) - .5) * 3, 1.); q = rng.random(ny * (2 + k * 2) * nx * (1 + k))[i3]; H = H * (1 - .0) + (q - .5) * .30 / (k + 1) * ridge * sm(0, .06, a)
    if strips: H += strips * (fbm(h, w, 2, nx * 5, rng, 5, .7) - .5)
    H = nrm01(H + (f - .5) * fibre + (fine - .5) * .13); big = fbm(h, w, 3, 3, rng, 4); mid = fbm(h, w, 14, 14, rng, 5, .6)
    t = np.clip(H * .75 + (f - .5) * .7 + (mid - .5) * hue * 1.4 + .15, 0, 1); C = ramp(t, *[(i / (len(cols) - 1), c) for i, c in enumerate(cols)]); C = mix(C, hx(furrow), (1 - sm(.02, .40, H)) * fur); C = C * (1 + (rng.random(nx * ny)[idd] - .5) * .22)[..., None] * (1 + (fine - .5) * .5)[..., None]
    if lichen: li = sm(.60, .68, fbm(h, w, 14, 14, rng, 7, .72)) * sm(.35, .6, H) * sm(.4, .6, big); C = mix(C, hx(lcol) * (.85 + .3 * mid[..., None]), li * np.clip(lichen * 2.2, 0, .6))
    if moss: mo = sm(.5, .62, big + (.5 - H) * .25 + (fine - .5) * .3); C = mix(C, ramp(fine, (0, '2f3a16'), (1, '6d7a34')), mo * moss)
    ao = np.clip(.35 + .65 * sm(.02, .55, H - (blur(H, 14) - .5) * .4), 0, 1); texset(name, C, blur(H, .7) * depth, 1., np.clip(.93 - .12 * H + (fine - .5) * .1, 0, 1), ao)
    Image.fromarray((np.clip(blur(H, 1.2), 0, 1) * 255).astype(np.uint8)).resize((1024, 1024), Image.LANCZOS).save(os.path.join(TEX, name + '_H.png')); print('BARK', name, flush=True)
def young(name, seed, cols, lent='b8ab93', horiz=.5, size=1024):
    if have(name): return
    rng = np.random.default_rng(seed); h = w = size; a = fbm(h, w, 6, 40, rng, 5, .6); b = fbm(h, w, 10, 10, rng, 6, .6); f = fbm(h, w, 3, 60, rng, 4, .6); H = a * .4 + b * .6; C = ramp(nrm01(H), *[(i / (len(cols) - 1), c) for i, c in enumerate(cols)]); d, f1, i = cells(h, w, 26, 12, rng, 0, 0, 1.); yy = f1; l = sm(.17, .1, f1 + (b - .5) * .15) * (rng.random(26 * 12)[i] < .6); C = mix(C, hx(lent), l * horiz); cr = sm(.62, .7, f) * .5; C = C * (1 - cr * .5)[..., None]
    texset(name, C, (nrm01(H) * 4 + l * 2.5 - cr * 6), 1., .8 + (b - .5) * .2, np.clip(1 - cr * .6, 0, 1)); print('YOUNG', name, flush=True)
def wood(name, seed, cols, crack=.5, dirt=.2, bugs=0.):
    """Weathered bare wood, grain along v."""
    if have(name): return
    rng = np.random.default_rng(seed); h = w = S; wx = (fbm(h, w, 2, 3, rng, 5) - .5); xx = np.arange(w)[None] / w; g = fbm(h, w, 2, 110, rng, 4, .7); g2 = fbm(h, w, 5, 40, rng, 5, .6); big = fbm(h, w, 3, 4, rng, 5); r = .5 + .5 * np.sin((xx + wx * .12) * 2 * np.pi * 26); r = r * .5 + g * .5
    ck = np.zeros((h, w)); e, _, _ = cells(h, w, 2, 13, rng, wx * 2.2 + (g2 - .5) * .35, wx, 1.); ck = np.exp(-(e / (.035 * (.2 + 1.6 * big))) ** 2) * sm(.42, .55, fbm(h, w, 4, 9, rng, 3)); H = nrm01(r * .35 + g * .5 + g2 * .4) - ck * crack * 2; C = ramp(np.clip(nrm01(r * .5 + g2 * .7 + big * .6), 0, 1), *[(i / (len(cols) - 1), c) for i, c in enumerate(cols)]); C = mix(C, hx('241d17'), np.clip(ck * 1.2, 0, 1) * .9); C = mix(C, hx('5b4a38'), sm(.55, .75, big) * dirt)
    if bugs: a = np.abs(fbm(h, w, 9, 9, rng, 4) - .5); b = np.exp(-(a / .008) ** 2) * sm(.5, .6, big); H -= b * bugs; C = mix(C, hx('6d5a45'), b * .6)
    texset(name, C, blur(H, .8) * 9, 1., .85 + (g - .5) * .2, np.clip(1 - ck * .8, 0, 1)); Image.fromarray((np.clip(nrm01(blur(H, 1.5)), 0, 1) * 255).astype(np.uint8)).resize((1024, 1024)).save(os.path.join(TEX, name + '_H.png')); print('WOOD', name, flush=True)

# ---- leaf outlines: half width at t ----
I = lambda ts, vs: (lambda t: np.interp(t, ts, vs))
SH = dict(
    live_oak=lambda t: np.sin(np.pi * np.clip(t, 0, 1) ** .9) ** .62, pecan=lambda t: np.sin(np.pi * np.clip(t, 0, 1) ** .72) ** .85, plain=lambda t: np.sin(np.pi * np.clip(t, 0, 1) ** .8) ** .8, needle=lambda t: np.clip(1.05 - .5 * np.asarray(t) ** 3, 0, 1), blade=I([0, .1, .7, 1], [.55, 1, .8, .04]),
    cottonwood=I([0, .05, .12, .22, .36, .55, .75, .9, 1], [.05, .62, .93, 1, .9, .58, .27, .1, 0]), post_oak=I([0, .1, .22, .32, .40, .48, .56, .66, .74, .80, .88, .95, 1], [.04, .10, .30, .42, .24, .5, .98, .95, .42, .55, .62, .4, .1]), mesquite=lambda t: np.sin(np.pi * np.clip(t, 0, 1)) ** .4,
    peach=lambda t: np.sin(np.pi * np.clip(t, 0, 1) ** .85) ** 1.1, cotton=I([0, .08, .25, .42, .55, .7, .85, 1], [.1, .75, .95, .8, .5, .42, .22, 0]))

def build(only=()):
    J = dict(
        bark_live_oak=lambda n: bark(n, 1, 15, 7, 2.2, .20, 1.6, ['2f2a25', '4a4239', '65594c', '857866'], '16120f', fibre=.30, lichen=.22, lcol='8c9484', flake=1, depth=30, moss=.11, braid=17, bw=0.143),
        bark_post_oak=lambda n: bark(n, 2, 9, 4, 2.0, .24, 1.8, ['3f3830', '62584c', '857a6b', 'a3988a'], '1d1813', fibre=.35, flake=2, lichen=.18, depth=34, braid=11, bw=0.156),
        bark_cottonwood=lambda n: bark(n, 3, 7, 2, 1.7, .34, 1.5, ['4b443b', '736a5d', '9a9182', 'bab2a4'], '2a231c', fib=(60, 4), braid=8, bw=.10, fibre=.45, lichen=.10, depth=44),
        bark_loblolly=lambda n: bark(n, 4, 10, 6, 2.6, .10, 1.7, ['4a3a31', '6a5447', '84705f', '9b8b7d'], '2c2019', fib=(40, 20), fibre=.18, flake=4, lichen=.10, depth=32, hue=.7, fur=.72),
        bark_cypress=lambda n: bark(n, 5, 13, 1, 1.6, .16, 1.1, ['4a3b30', '6f5b4c', '94806e', 'b0a294'], '241a14', fib=(120, 2), fibre=.9, strips=.7, lichen=.14, depth=26, moss=.2),
        bark_mesquite=lambda n: bark(n, 6, 12, 3, 2.6, .24, 1.3, ['2a211b', '463930', '665648', '7e6e5e'], '120d0a', fib=(80, 3), braid=16, bw=.07, fibre=.7, strips=.35, lichen=.12, depth=32),
        bark_pecan=lambda n: bark(n, 7, 12, 3, 1.6, .15, 1.8, ['4e463d', '766b5e', '988c7e', 'b1a697'], '28211b', fib=(70, 4), braid=14, bw=.045, fibre=.45, flake=2, strips=.2, lichen=.16, depth=26),
        bark_orchard=lambda n: bark(n, 8, 7, 9, 2.4, .09, 1.6, ['3d332d', '5c4d45', '7a685e', '94857a'], '1d1613', fib=(10, 50), fibre=.35, flake=2, lichen=.35, lcol='a7ac8f', depth=16),
        bark_dead=lambda n: bark(n, 9, 9, 3, 2.4, .26, 1.6, ['39342e', '5a534a', '7b7367', '99917f'], '1a1613', fibre=.6, flake=2, strips=.3, lichen=.35, lcol='9aa28b', depth=34, braid=10, bw=0.208),
        wood_grey=lambda n: wood(n, 11, ['6d665d', '8f887d', 'aea89d', 'c8c3b8'], .6, .3, .3), wood_rot=lambda n: wood(n, 12, ['33281f', '4e3f31', '6b5846', '85715b'], .8, .5, .2),
        young_grey=lambda n: young(n, 21, ['4d463c', '6b6255', '8a8071']), young_red=lambda n: young(n, 22, ['4a2f24', '6b4636', '8a6552'], 'a98f78'), young_green=lambda n: young(n, 23, ['565532', '74734a', '8d8a5e'], 'a8a37a', .25), young_dark=lambda n: young(n, 24, ['2b231d', '43372e', '5f5145'], '877865', .3),
        leaf_live_oak=lambda n: paint_leaf(n, ['3b4a22', '435426', '34421f', '4f5a2b'], '7f8764', SH['live_oak'], np.random.default_rng(31), vein=9, vang=.7, vcol='8c9560', vstr=.35, gloss=.34, trans=.32, spots=.35, edge=.35),
        leaf_post_oak=lambda n: paint_leaf(n, ['3f5027', '48592a', '374623', '586231'], '8c9168', SH['post_oak'], np.random.default_rng(32), vein=6, vang=.75, vcol='a3a66a', vstr=.5, gloss=.42, trans=.45, spots=.5, edge=.5),
        leaf_cottonwood=lambda n: paint_leaf(n, ['4c6230', '566c34', '43572a', '7f8238'], '7f8f62', SH['cottonwood'], np.random.default_rng(33), vein=7, vang=.8, vcol='c0c27a', vstr=.6, gloss=.36, trans=.5, yellow=.12, spots=.35, edge=.4),
        leaf_pecan=lambda n: paint_leaf(n, ['3f5528', '495f2c', '384c23', '5f6c34'], '75845a', SH['pecan'], np.random.default_rng(34), vein=14, vang=.6, vcol='a5ad68', vstr=.45, trans=.55, spots=.5, edge=.4),
        leaf_mesquite=lambda n: paint_leaf(n, ['5c7038', '67793f', '526532', '7a8547'], '8b9a63', SH['mesquite'], np.random.default_rng(35), size=1024, vein=5, vang=.4, vstr=.3, trans=.6, spots=.2, edge=.15),
        leaf_orchard=lambda n: paint_leaf(n, ['4f6a2c', '5a7531', '446026', '758039'], '86995c', SH['peach'], np.random.default_rng(36), vein=11, vang=.7, vcol='b3b772', trans=.55, yellow=.2, spots=.6, edge=.5),
        leaf_pine=lambda n: paint_leaf(n, ['4f6331', '5a6e36', '45592c', '7c7440'], '66794a', SH['needle'], np.random.default_rng(37), size=1024, vein=6, vstr=.35, gloss=.4, trans=.3, parallel=True, spots=.2, edge=0),
        leaf_cypress=lambda n: paint_leaf(n, ['58703a', '637c40', '4e6433', '8a7a42'], '7d9160', SH['needle'], np.random.default_rng(38), size=1024, vein=3, vstr=.3, trans=.6, parallel=True, spots=.2, edge=0),
        moss=lambda n: paint_leaf(n, ['8b9080', '979b89', '7b816f', 'a3a593'], '8d9281', SH['needle'], np.random.default_rng(39), size=1024, vein=2, vstr=.2, gloss=.85, trans=.45, parallel=True, spots=.3, edge=0),
        leaf_dry=lambda n: paint_leaf(n, ['8a6238', '9c7648', '74502e', 'a98a5c'], 'b09570', SH['live_oak'], np.random.default_rng(40), vein=9, vang=.75, vcol='5e4226', vstr=.5, gloss=.6, trans=.35, brown='3e2817', spots=.9, edge=.6))
    for k, f in J.items():
        if not only or k in only: f(k)
def deftrees():
    for b in 'live_oak post_oak cottonwood loblolly cypress mesquite pecan orchard dead'.split(): mat('bark_' + b, nscale=.8)
    for b in 'wood_grey wood_rot young_grey young_red young_green young_dark'.split(): mat(b)
    for b in 'leaf_live_oak leaf_post_oak leaf_cottonwood leaf_pecan leaf_mesquite leaf_orchard leaf_pine leaf_cypress moss leaf_dry'.split(): mat(b, True, True)
deftrees()
if __name__ == '__main__': build([a for a in sys.argv[1:] if a[0] != '-'])
