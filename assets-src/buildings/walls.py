"""Wall bays: brick, limestone ashlar, fieldstone, stucco, clapboard, board shack. Bay 2.5 m, holes only; sockets say where windows go."""
from masonry import *; from bk import *
G, F_, H_, P_ = 4.4, 3.6, 3.0, 1.2
WIN = dict(church=(2.5 / 3, 2.0), w1=(1.25, 2.0), w2=(2.5 / 3, 2.0), w3=(2.5 * 10 / 12, 2.0), w4=(2.5 / 3, 1.6), d1=(1.25 / 1.2, 2.2), d2=(5 / 3, 2.6), g1=(2.75 / 1.2, 2.4))
def wall_name(fam, op, h, var=''):
    """The published naming rule. Height suffix: none = the family's usual storey, _g = 4.4 shop storey, _house = 3.0 stucco, else _30 _36 _44."""
    F = dict(corr='tin', brickside='brick_side', rustic='ashlar_rust').get(fam, fam); low = fam in ('clap', 'shack', 'barn', 'corr', 'field'); usual = 3.0 if low else 3.6; hs = '' if h == usual else '_g' if h == 4.4 and not low else f'_{round(h * 10)}'
    if fam == 'stucco' and h == 3.0: hs = '_house'
    if fam == 'brickside' and op == 'blank': return 'brick_side' + (hs if h == 4.4 and var == 'a' else f'{hs}_{var}')
    word = dict(blank='wall', half='wall', w1='win', w2='win_pair', w3='win_wide', w4='win_small', church='win_church', d1='door', d2='door_d2', g1='garage')[op]
    if low: word = dict(w1='win_big', w4='win').get(op, word)
    if fam == 'brick': word = dict(d1='door_d1', g1='door_garage').get(op, word)
    if fam == 'brickside': word = dict(w4='win', w1='win_big', half='wall').get(op, word); var = '' if var == 'seg' else var
    if fam == 'brick' and op in ('w2', 'w3', 'w4') and var in ('lintel', 'steel'): var = ''
    return F + '_' + word + hs + (f'_{var}' if var else '') + ('_h' if op == 'half' else '')
def wall(fam, op, h, var='', w=2.5, **kw):
    """Registers <style>_<hole>_<44|36|30>[_variant] with the facts the assembler filters on."""
    f = BUILD[fam]; meta = dict(style=fam, hole=op, height=h, width=w, variant=var)
    if op not in ('blank', 'half'): kw['hole'] = op
    piece(wall_name(fam, op, h, var), 'wall', fam, op, meta=meta, h=h, **({'w': w} if op == 'half' else {}), **kw)(lambda p, h, **k: _storey(f, p, h, k))
def _storey(f, p, h, k):
    BASE[0] = abs(h - 3.6) > .01
    try: f(p, h=h, **k)
    finally: BASE[0] = True
BUILD = {}
def socks(p, h, w=2.5): p.socket('top', 0, 0, h); p.socket('l', -w / 2); p.socket('r', w / 2); p.ucx(-w / 2, w / 2, 0, .29, 0, h) if not getattr(p, 'holes', None) else [p.ucx(*b) for b in _uc(p.holes, w, h)]
def _uc(hs, w, h, t=.29):
    r = []; x = -w / 2
    for q in sorted(hs, key=lambda q: q.x): r += [(x, q.x0, 0, t, 0, h)]; r += [(q.x0, q.x1, 0, t, q.top, h)]; r += [(q.x0, q.x1, 0, t, 0, q.z0)] if q.z0 > .05 else []; x = q.x1
    return r + [(x, w / 2, 0, t, 0, h)]
def stone_sill(p, h, out=0., slot='stone', t=2 * C_, over=.104, proj=.055):
    z = h.z0; w = h.w + 2 * over; x = h.x; p.mould(x - w / 2, x + w / 2, [(-.10, -t), (proj - .012, -t), (proj - .012, -t + .012), (proj, -t + .016), (proj, -.028), (proj - .006, -.022), (0, -.006), (-.10, .004)], slot, z=z, y=-out, grime=.12, ang=25)
def stone_lintel(p, h, out=0., slot='stone', t=3 * C_, over=.104, proj=.012, key=False):
    p.box(h.x0 - over, h.x1 + over, -out - proj, -out + .11, h.z1 + .001, h.z1 + t - .004, slot, .006, grime=.1)
    if key: keystone(p, h.x, h.z1 - .03, t + .1, out + proj + .03, slot)
def keystone(p, x, z, t, out, slot, w0=.13, w1=.21):
    P = [(x - w0 / 2, -out, z), (x + w0 / 2, -out, z), (x + w1 / 2, -out - .02, z + t), (x - w1 / 2, -out - .02, z + t)]; B = [(a, .05, c) for a, b, c in P]; id = p.r.random()
    p.poly(P, slot, id=id); p.poly([P[3], P[2], B[2], B[3]], slot, id=id); p.poly([P[0], P[3], B[3], B[0]], slot, id=id); p.poly([P[2], P[1], B[1], B[2]], slot, id=id); p.poly([P[1], P[0], B[0], B[1]], slot, id=id)
def hood(p, h, out, slot='stone', r0=.0, proj=.07, w=.17):
    """Raised label moulding around an arched head."""
    a0 = math.asin(min(1, h.w / 2 / h.R)); a = np.linspace(-a0, a0, 26 if h.arch == 'round' else 16); R = h.R + r0; path = np.stack([h.x + R * np.sin(a), 0 * a - out, h.cz + R * np.cos(a)], 1); up = A([0, -1., 0])
    p.sweep(path, [(0, 0), (0, proj * .75), (.02, proj * .8), (.05, proj * .8), (.06, proj), (w - .02, proj), (w, proj * .7), (w, 0)], slot, up=up, caps=True, ang=40, grime=.08)
def W(p, code, x, h, kind='win', suf='', y=.105, sill=None): p.socket(kind + suf, x, y, h.z0)

# ------------------------------------------------------------------ brick
def brick_blank(p, h=F_, w=2.5, fine=True, bond='common', **k): p.holes = []; brick_field(p, -w / 2, w / 2, 0, h, bond=bond, fine=fine, **k); socks(p, h, w)
def brick_win(p, codes=(('w1', 0),), z0=.8, h=F_, arch=None, head='lintel', sill='stone', fine=True, hoodm=None, rise=None, soldier=(), key=False, extra=None):
    hs = []
    for c, x in codes:
        w, hh = WIN[c]; rs = (w / 2 if arch == 'round' else .16 if arch else 0); hs.append(Hole(x, w, z0, hh - (rs if arch == 'round' else 0), arch, rise or rs or None))
    p.holes = hs; brick_field(p, -1.25, 1.25, 0, h, hs, fine=fine, soldier=soldier)
    for i, (q, (c, x)) in enumerate(zip(hs, codes)):
        if sill == 'stone': stone_sill(p, q)
        elif sill == 'row':                                             # bricks on edge
            n = round((q.w + .2) / .0667); r = [(q.x0 - .1 + k * .0667 + .004, q.x0 - .1 + (k + 1) * .0667 - .004, q.z0 - .115, q.z0 - .006) for k in range(n)]; stones(p, r, 'brick_red', out=.035, depth=.12, nu=2, nv=3); p.box(q.x0, q.x1, -.03, .11, q.z0 - .012, q.z0 + .003, 'mortar', .002)
        if head == 'lintel' and not arch: stone_lintel(p, q, key=key)
        if head == 'jack' and not arch: jack_arch(p, q)
        if head == 'steel' and not arch: soldier_head(p, q)
        if hoodm: hood(p, q, 0., hoodm, r0=.0 if hoodm == 'metal_trim' else .0)
        if key and arch: keystone(p, q.x, q.top - .02, .3, .09 if hoodm else .03, 'stone' if hoodm != 'metal_trim' else 'metal_trim')
        W(p, c, q.x, q, suf='' if len(hs) == 1 else ('_l' if q.x < -.01 else '_r' if q.x > .01 else '_c'))
    p.socket('awning', 0, 0, z0 + 2.1); socks(p, h)
def soldier_head(p, q): p.box(q.x0 - .2, q.x1 + .2, -.004, .10, q.z1 + .0005, q.z1 + .011, 'iron', .001, grime=.3)
def jack_arch(p, q, out=.004):
    """Flat arch of tapered bricks."""
    n = round(q.w / .0667) + 2 | 1; R = []; Mm = []; h = .2; 
    for i in range(n): t = (i + .5) / n * 2 - 1; a = t * .30; xb = q.x + t * (q.w / 2 + .02); w = (q.w + .04) / n; c, s = math.cos(a), math.sin(a); R.append((-w / 2 + .003, w / 2 + .004, .002, h / c - .004)); Mm.append([[c, 0, s, xb], [0, 1, 0, 0], [-s * 0, 0, c, q.z1]])
    p.box(q.x0 - .12, q.x1 + .12, -.0005, .05, q.z1 + .001, q.z1 + h, 'mortar', .001); stones(p, R, 'brick_red', out=.006, depth=.02, nu=2, nv=4, M_=A(Mm))
def brick_door(p, code='d1', h=G, arch='seg', fine=False):
    w, hh = WIN[code]; q = Hole(0, w, 0, hh, arch, .16 if arch else None); p.holes = [q]; brick_field(p, -1.25, 1.25, 0, h, [q], fine=fine); p.socket('door', 0, .105, 0); p.socket('lamp', 0, 0, hh + .55); p.box(q.x0 - .1, q.x1 + .1, -.06, .29, -.02, .035, 'stone', .01, grime=.4); socks(p, h)
    if not arch: soldier_head(p, q)
    else:                                                               # boarded tympanum over a square-headed door
        x = np.linspace(q.x0, q.x1, 17); z = q.soffit(x); z[0] = z[-1] = q.z1; p.grid(np.stack([np.stack([x, 0 * x + .115, 0 * x + q.z1 - .01], 1), np.stack([x, 0 * x + .115, z + .004], 1)], 1), 'trim', grain=0); p.box(q.x0, q.x1, .095, .16, q.z1 - .012, q.z1 + .035, 'trim', .004, grain=0)
def brick(p, h, hole=None, w=2.5, fine=True, **k):
    if hole is None: return brick_blank(p, h, w, fine)
    if hole in ('d1', 'd2', 'g1'): return brick_door(p, hole, h, 'seg' if hole == 'd1' else None, fine)
    brick_win(p, (('w2', -.625), ('w2', .625)) if hole == 'w2' else ((hole, 0),), h=h, fine=fine, **k)
BUILD['brick'] = BUILD['brickside'] = brick
for h in (G, F_, H_):
    for v in 'abc': wall('brick', 'blank', h, v)
    wall('brick', 'half', h, w=1.25)
    for v in 'ab': wall('brick', 'w1', h, 'lintel_' + v)
    for v in 'ab': wall('brick', 'w1', h, 'seg_' + v, arch='seg')
    wall('brick', 'w1', h, 'key', key=True); wall('brick', 'w1', h, 'jack', head='jack'); wall('brick', 'w1', h, 'hood', arch='seg', hoodm='metal_trim', key=True); wall('brick', 'w1', h, 'round', arch='round', hoodm='stone', key=True)
    wall('brick', 'church', h, arch='round', hoodm='stone', key=True); wall('brick', 'w2', h, 'lintel'); wall('brick', 'w2', h, 'seg', arch='seg'); wall('brick', 'w3', h, 'steel', head='steel', soldier=(2.8,)); wall('brick', 'w4', h, 'lintel'); wall('brick', 'd1', h); wall('brick', 'd2', h); wall('brick', 'g1', h)
    for v in 'ab': wall('brickside', 'blank', h, v, fine=False)
    wall('brickside', 'half', h, w=1.25, fine=False); wall('brickside', 'w4', h, 'seg', fine=False, z0=1.0, arch='seg', sill='row'); wall('brickside', 'w1', h, 'seg', fine=False, arch='seg', sill='row'); wall('brickside', 'd1', h, fine=False); wall('brickside', 'g1', h, fine=False)
for h, n in ((G, '_g'), (F_, ''), (H_, '_30'), (P_, '_p')):
    for k in ('seam', 'end', 'end_r', 'corner'): piece(f'brick_{k}{n}', 'filler', 'brick', kind=k, h=h)(lambda p, kind, h: (filler(p, kind, 0, h), p.socket('top', 0, 0, h)))
def pier(p, h, cap=True, w=.625, base=True):
    """Projecting pilaster laid over a joint or front corner."""
    p.sides = 1; x = w / 2; brick_strip(p, -x, x, 0, h, .104)
    if base: p.mould(-x - .03, x + .03, [(0, 0), (.15, 0), (.15, .30), (.125, .33), (.0, .33)], 'stone', grime=.3)
    if cap: p.mould(-x, x, [(0, -.24), (.118, -.24), (.118, -.2), (.14, -.18), (.14, -.13), (.17, -.10), (.17, -.02), (.15, 0), (0, 0)], 'stone', z=h, grime=.12)
    p.socket('top', 0, 0, h)
def brick_strip(p, x0, x1, z0, z1, out, slot='brick_red'):
    """Narrow projecting strip with finished sides."""
    R = []; S = []; g = grime_fn((), z0 == 0); n = (x1 - x0) / U_
    for c in range(round(z0 / C_), round(z1 / C_)):
        o = c % 2; e = [x0]; t = x0 + (U_ / 2 if o else U_)
        while t < x1 - .02: e.append(t); t += U_
        e.append(x1); z = (c * C_ + JT / 2, (c + 1) * C_ - JT / 2); R += [(a + (JT / 2 if a > x0 else .001), b - (JT / 2 if b < x1 else .001), *z) for a, b in zip(e, e[1:])]; S.append((.004, out, *z))
    stones(p, R, slot, out=out, nu=4, nv=3, rough=.0007, tilt=.004, grime=g); n = len(S)
    for x, s in ((x0, -1), (x1, 1)):
        Rm = A([[0, -s, 0], [s, 0, 0], [0, 0, 1.]]); q = [((-b, -a, c, d) if s > 0 else (a, b, c, d)) for a, b, c, d in S]; stones(p, q, slot, depth=.02, nu=2, nv=2, M_=np.tile(np.c_[Rm, [x, 0, 0]], (n, 1, 1)))
        xx = x - s * .009; k = [(xx, -out + .009, z0), (xx, .02, z0), (xx, .02, z1), (xx, -out + .009, z1)]; _bgm(p, k if s > 0 else k[::-1])
    _bgm(p, [(x0 + .009, -out + .0095, z0), (x1 - .009, -out + .0095, z0), (x1 - .009, -out + .0095, z1), (x0 + .009, -out + .0095, z1)]); _bgm(p, [(x0, -out, z1 - .002), (x1, -out, z1 - .002), (x1, .02, z1 - .002), (x0, .02, z1 - .002)])
from masonry import _bg
def _bgm(p, k): _bg(p, k, [[0, 1, 2, 3]], 'mortar', None)
piece('pier_brick_g', 'pier', 'brick', 'ground', h=G)(pier); piece('pier_brick', 'pier', 'brick', h=F_, base=False)(pier); piece('pier_brick_p', 'pier', 'brick', h=P_, base=False)(pier); piece('pier_brick_mid', 'pier', 'brick', h=F_, base=False, cap=False)(pier)
def corner_pier(p, h, base=True, cap=True):
    pier(p.at(.3125 - .104, 0, 0), h, cap, base=base); p.stack.pop(); pier(p.at(0, .3125 - .104, 0, 270), h, cap, base=base); p.stack.pop(); p.sockets.clear(); p.socket('top', 0, 0, h)
piece('pier_corner_g', 'pier', 'corner', 'brick', h=G, notes='Wraps an outside corner. Origin on the corner, like the *_corner pieces')(corner_pier); piece('pier_corner', 'pier', 'corner', 'brick', h=F_, base=False)(corner_pier); piece('pier_corner_p', 'pier', 'corner', 'brick', h=P_, base=False)(corner_pier)
def quoin(p, h):
    n = round(h / .4)
    for i in range(n):
        a, b = (.42, .26) if i % 2 else (.26, .42); z = i * .4; id = p.r.random(); r = [(-.075, a, z + .006, z + .394)]; g = grime_fn((), True); stones(p, r, 'stone', out=.078, depth=.08, nu=6, nv=6, arris=.02, rough=.0015, grime=g, ids=A([id]))
        stones(p, [(-b, .075, z + .006, z + .394)], 'stone', out=.078, depth=.08, nu=6, nv=6, arris=.02, rough=.0015, ids=A([id]), M_=np.c_[A([[0, 1., 0], [-1., 0, 0], [0, 0, 1.]]), [0, 0, 0]][None])
    p.socket('top', 0, 0, h)
piece('quoin', 'pier', 'corner', 'stone', h=F_)(quoin); piece('quoin_g', 'pier', 'corner', 'stone', h=G)(quoin); piece('quoin_house', 'pier', 'corner', 'stone', h=H_)(quoin)

# ------------------------------------------------------------------ parapets, brick cornices, copings
def coping(p, w, z, slot='terracotta', d=.29):
    """Overlapping clay or stone coping, 0.62 m long units."""
    n = max(1, round(w / .625)); u = w / n
    for i in range(n):
        x = -w / 2 + i * u; dz = p.r.normal(0, .002)
        if slot == 'terracotta': p.sweep([(x + .003, 0, z + dz), (x + u - .003, 0, z + dz)], [(.035, -.05), (.035, .02), (.0, .035), (-d / 2, .085), (-d, .035), (-d - .035, .02), (-d - .035, -.05), (-d - .018, -.05), (-d - .018, 0), (.018, 0), (.018, -.05)][::-1], slot, id=p.r.random(), grime=.35, ang=40); p.sweep([(x + u - .05, 0, z + dz + .008), (x + u + .012, 0, z + dz + .008)], [(.04, -.05), (.04, .02), (.0, .042), (-d / 2, .094), (-d, .042), (-d - .04, .02), (-d - .04, -.05)][::-1], slot, id=p.r.random(), grime=.35, ang=40)
        else: p.box(x + .003, x + u - .003, -.05, d + .05, z, z + .11, slot, .012, grime=.45)
def parapet(p, style='plain', w=2.5):
    x0, x1 = -w / 2, w / 2; p.holes = []
    if style == 'plain': brick_field(p, x0, x1, 0, P_, top=P_)
    if style == 'corbel': brick_field(p, x0, x1, 0, P_, top=P_, sail=[(.6, .667, .022), (.6667, .7334, .044), (.7333, 1.2, .066)]); _corb(p, x0, x1, .2, .6)
    if style == 'dentil': brick_field(p, x0, x1, 0, P_, top=P_, soldier=(.2,), sail=[(.2, .4, .02), (.6, .6667, .03), (.8, 1.2, .062)]); stones(p, [(x0 + (i * 2 + .5) * U_ / 2 + .004, x0 + (i * 2 + 1.5) * U_ / 2 - .004, .671, .796) for i in range(round(w / U_))], 'brick_red', out=.058, depth=.06, nu=2, nv=3)
    if style == 'panel':
        brick_field(p, x0, x1, 0, P_, top=P_, sail=[(0, .2, .04), (1., 1.2, .04)])
        for a in (x0, x1 - .4167): stones(p, [(max(a, x0 + (0 if a > 0 else 0)) + i * U_ + JT / 2, a + (i + 1) * U_ - JT / 2, .2 + k * C_ + JT / 2, .2 + (k + 1) * C_ - JT / 2) for i in range(2) for k in range(12)], 'brick_red', out=.04, depth=.045)
        p.box(x0 + .55, x1 - .55, -.012, .02, .36, .84, 'terracotta', .01); p.mould(x0 + .5, x1 - .5, [(0, 0), (.02, 0), (.028, .012), (.02, .03), (0, .03)], 'terracotta', z=.33); p.mould(x0 + .5, x1 - .5, [(0, 0), (.02, 0), (.028, .012), (.02, .03), (0, .03)], 'terracotta', z=.84)
    p.socket('top', 0, 0, P_); p.socket('l', x0); p.socket('r', x1); p.socket('sign', 0, 0, .6); p.ucx(x0, x1, 0, .29, 0, P_)
def _corb(p, x0, x1, z, z1):
    """Row of stepped corbel tables."""
    n = round((x1 - x0) / .4167); r = []
    for i in range(n):
        x = x0 + (i + .5) * .4167
        for k, (w, o) in enumerate(((.10, .02), (.10, .04), (.2, .055), (.2, .066))): stones(p, [(x - w / 2, x + w / 2, z1 - (4 - k) * C_ + JT / 2, z1 - (3 - k) * C_ - JT / 2)], 'brick_red', out=o, depth=o + .01, nu=3, nv=2)
for st in ('plain', 'corbel', 'dentil', 'panel'): piece(f'brick_parapet_{st}', 'parapet', 'brick', style=st)(parapet)
piece('brick_parapet_plain_h', 'parapet', 'brick', 'half', style='plain', w=1.25)(parapet)
piece('coping_clay', 'coping', w=2.5)(lambda p, w: (coping(p, w, 0), p.socket('top', 0, 0, .09))); piece('coping_stone', 'coping', w=2.5)(lambda p, w: (coping(p, w, 0, 'stone'), p.socket('top', 0, 0, .11))); piece('coping_clay_h', 'coping', 'half', w=1.25)(lambda p, w: coping(p, w, 0)); piece('coping_stone_h', 'coping', 'half', w=1.25)(lambda p, w: coping(p, w, 0, 'stone'))
def parapet_step(p, plate=True):
    """Raised centre of a commercial front, one bay, 0.8 m above the parapet, with a date plate."""
    brick_field(p, -1.25, 1.25, 0, 2.0, top=2.0, sail=[(1.6, 1.6667, .022), (1.6667, 1.7334, .044), (1.7333, 2.0, .062)]); coping(p, 2.62, 2.0, 'stone'); p.box(-.55, .55, -.045, .02, .85, 1.35, 'stone', .015); p.mould(-.6, .6, [(0, 0), (.07, 0), (.085, .02), (.07, .05), (0, .05)], 'stone', z=1.35); from trims import letters; letters(p, '1908', 0, -.046, 1.0, .22, 'stone_dark', .012)
    for x, s in ((-1.25, -1), (1.25, 1)): p.box(x - .001 * s, x - .02 * s, .0, .29, 1.2, 2.0, 'mortar', .002)
    p.socket('sign', 0, 0, .6); p.ucx(-1.25, 1.25, 0, .29, 0, 2.)
piece('brick_parapet_date', 'parapet', 'brick', 'hero')(parapet_step)
def beltcourse(p, w=2.5, slot='stone'): p.mould(-w / 2, w / 2, [(0, 0), (.05, 0), (.05, .06), (.075, .085), (.075, .125), (.06, .14), (0, .165)], slot, caps=True, grime=.15)
piece('belt_stone', 'trim')(beltcourse); piece('belt_terracotta', 'trim', slot='terracotta')(beltcourse)

# ------------------------------------------------------------------ ashlar limestone
def ash_rects(w, h, bw=2.5 / 3, bh=.4):
    r = []; nr = round(h / bh)
    if w < 2: bw = w / 2
    for j in range(nr):
        z = (j * h / nr, (j + 1) * h / nr); n = round(w / bw); r += [(-w / 2 + i * bw, -w / 2 + (i + 1) * bw, *z) for i in range(n)] if j % 2 == 0 else [(-w / 2 + (i + .5) * bw, -w / 2 + (i + 1.5) * bw, *z) for i in range(n - 1)]
    return r
def ashlar(p, w=2.5, h=F_, holes=(), rust=False, slot='stone', z=0):
    hs = list(holes); R = ash_rects(w, h)
    for q in hs: R = _arch_cut(R, q, .30) if q.arch else _cut(R, q.x0, q.x1, q.z0, q.z1, .06)
    j = .012 if rust else .0045; R = A(R); Q = np.c_[R[:, 0] + j, R[:, 1] - j, R[:, 2] + j, R[:, 3] - j]; g = grime_fn(hs, True); stones(p, Q, slot, out=.0, depth=.05, nu=10, nv=6, arris=.022 if rust else .004, rough=.0009 if not rust else .0045, tilt=.0015, chip=.5 if not rust else .10, grime=g, pillow=.03 if rust == 'rock' else 0)
    for q in hs:
        if q.arch: voussoirs(p, q, .30, slot, rust)
    mortar(p, -w / 2, w / 2, 0, h, hs, -.022 if rust else -.006, g, slot=slot, rslot=slot); p.holes = hs; socks(p, h, w)
from masonry import _arch_cut, _cut
def voussoirs(p, q, ring, slot='stone', rust=False):
    a0 = math.asin(min(1, q.w / 2 / q.R)); n = 9 if q.arch == 'round' else 7; da = 2 * a0 / n; R = []; Mm = []
    for i in range(n):
        a = -a0 + (i + .5) * da; c, s = math.cos(a), math.sin(a); wi = da * q.R; k = i == n // 2; F, per, m = _front(4, 4); u = np.linspace(-1, 1, 4); V = []
        rr = np.linspace(q.R + .001, q.R + ring + (.07 if k else 0) - .004, 4); o = .045 if k else .008
        for ar_, y in ((.0, -o), (0, -o + .004), (0, .05)):
            g_ = [(q.x + rad * math.sin(a + t * (da / 2 - (.004 if y == -o else 0) / rad - .0015 / rad)), y, q.cz + rad * math.cos(a + t * (da / 2 - (.004 if y == -o else 0) / rad - .0015 / rad))) for rad in rr for t in u]; V.append(A(g_))
        P = np.concatenate([V[0], V[1][per], V[2][per]]); p.add(P, F, p.autouv(P, F, slot, off=p.r.random(2)), slot)
from masonry import _front
def ash_win(p, code='w1', z0=.8, h=F_, arch=None, frame=True, key=False, door=False, **k):
    w, hh = WIN[code]; rs = w / 2 if arch == 'round' else 0; q = Hole(0, w, z0, hh - rs, arch, rs or None); ashlar(p, 2.5, h, [q], **k)
    if not door: stone_sill(p, q, t=.13, over=.12)
    if frame and not arch:
        for x, s in ((q.x0, -1), (q.x1, 1)): p.box(x, x + s * .14, -.03, .03, q.z0 + .001, q.z1 + .14, 'stone', .008)
        p.mould(q.x0 - .2, q.x1 + .2, [(0, 0), (.03, 0), (.03, .10), (.06, .12), (.06, .15), (.12, .19), (.12, .23), (0, .25)], 'stone', z=q.z1 + .10, grime=.1); p.box(q.x0 - .001, q.x1 + .001, -.03, .03, q.z1 + .001, q.z1 + .11, 'stone', .005)
        if key: keystone(p, 0, q.z1 - .02, .3, .06, 'stone')
    W(p, code, 0, q, 'door' if door else 'win'); 
def ash(p, h, hole=None, w=2.5, rust=False, **k):
    if hole is None: return ashlar(p, w, h, rust=rust)
    ash_win(p, hole, h=h, rust=rust, door=hole[0] in 'dg', **{**dict(z0=0 if hole[0] in 'dg' else .8), **k})
BUILD['ashlar'] = BUILD['rustic'] = ash
for h in (G, F_, H_):
    for st_, r in (('ashlar', False), ('rustic', True)):
        if r and h != G: continue
        wall(st_, 'blank', h, rust=r); wall(st_, 'half', h, w=1.25, rust=r); wall(st_, 'w1', h, rust=r); wall(st_, 'w3', h, rust=r); wall(st_, 'w1', h, 'key', rust=r, key=True); wall(st_, 'w4', h, rust=r); wall(st_, 'd1', h, rust=r); wall(st_, 'd2', h, rust=r, key=True); wall(st_, 'g1', h, rust=r)
        if h > 3.5: wall(st_, 'w1', h, 'round', rust=r, arch='round', key=True, z0=.8 if h < 4 else 1.2)
        wall(st_, 'church', h, rust=r, arch='round', key=True); wall(st_, 'w2', h, 'round', rust=r, arch='round', key=True)
def plinth(p, w=2.5, h=1.2):
    """Base course with a water table; carry the ground storey 1.2 m up on it."""
    R = ash_rects(w, h - .2); j = .010; R = A(R); stones(p, np.c_[R[:, 0] + j, R[:, 1] - j, R[:, 2] + j, R[:, 3] - j], 'stone', out=.06, depth=.08, nu=14, nv=8, arris=.02, rough=.007, pillow=.02, grime=grime_fn(())); mortar(p, -w / 2, w / 2, 0, h, (), .03, grime_fn(()), slot='stone'); p.mould(-w / 2, w / 2, [(0, -.2), (.06, -.2), (.09, -.17), (.09, -.09), (.07, -.06), (.0, 0)], 'stone', z=h, grime=.2); p.holes = []; socks(p, h, w)
piece('ashlar_plinth', 'wall', 'ashlar', 'base')(plinth)
def ash_fill(p, kind, h, rust=False, out=0., bh=.4):
    bw = 2.5 / 3; j = .012 if rust else .0045; g = grime_fn((), h > 2 and abs(h - 3.6) > .01 or bh < 1 and h == 1.0); kw = dict(nu=6, nv=6, depth=.05, arris=.022 if rust else .004, rough=.004 if rust else .0009, tilt=.0015, out=out)
    bh = h / round(h / bh)
    for i in range(round(h / bh)):
        if i % 2 == 0: continue
        z = (i * bh + j, (i + 1) * bh - j); id = A([p.r.random()])
        if kind == 'seam': stones(p, [(-bw / 2 + j, bw / 2 - j, *z)], 'stone', ids=id, grime=g, **kw)
        else: stones(p, [(0, bw / 2 - j, *z)], 'stone', ids=id, grime=g, **kw)
        if kind == 'corner': stones(p, [(-bw / 2 + j, 0, *z)], 'stone', ids=id, M_=np.c_[A([[0, 1., 0], [-1., 0, 0], [0, 0, 1.]]), [0, 0, 0]][None], **kw)
    _bg(p, [(-.03 if kind == 'seam' else .009, .0065, 0), (.03, .0065, 0), (.03, .0065, h), (-.03 if kind == 'seam' else .009, .0065, h)], [[0, 1, 2, 3]], 'mortar', g); p.socket('top', 0, 0, h)
for h, n in ((G, '_g'), (F_, ''), (H_, '_30')):
    for k in ('seam', 'corner'): piece(f'ashlar_{k}{n}', 'filler', 'ashlar', kind=k, h=h)(ash_fill)
for k in ('seam', 'corner'): piece(f'ashlar_rust_{k}_g', 'filler', 'ashlar', kind=k, h=G, rust=True)(ash_fill)
def plinth_fill(p, kind): ash_fill(p, kind, 1.0, True, .06); p.sockets.clear(); p.box(-.04, .04, -.0, .05, 0, .99, 'stone', .002) if kind == 'seam' else p.box(-.055, .06, -.055, .06, 0, 1.0, 'stone', .01); kind == 'corner' and p.box(-.092, .02, -.092, .02, 1.0, 1.14, 'stone', .012)
for k in ('seam', 'corner'): piece(f'ashlar_plinth_{k}', 'filler', 'ashlar', kind=k)(plinth_fill)

# ------------------------------------------------------------------ fieldstone (Joplin): 3.0 m storeys and 0.6 m foundations
def field(p, h=H_, hole=None, w=2.5, z0=.8, seed='rubA'):
    code, x, door, hs = hole, 0, bool(hole) and hole[0] in 'dg', []
    if w < 2: return rubble(p, -w / 2, w / 2, 0, h, (), seed=seed + 'half' + str(h)) or setattr(p, 'holes', []) or socks(p, h, w)
    if code: ww, hh = WIN[code]; hs = [Hole(x, ww, 0 if door else z0, hh)]
    rubble(p, -1.25, 1.25, 0, h, hs, seed=seed + str(h))
    for q in hs:
        n = max(2, round((q.h + .0) / .32)); u = q.h / n
        for xx, s in ((q.x0, -1), (q.x1, 1)): stones(p, [tuple(sorted((xx, xx + s * (.16 if (i + (s > 0)) % 2 else .26)))) + (q.z0 + i * u + .006, q.z0 + (i + 1) * u - .006) for i in range(n)], 'stone', out=.03, depth=.05, nu=5, nv=5, arris=.012, rough=.004, pillow=.008)
        stones(p, [(q.x0 - .22, q.x1 + .22, q.z1 + .006, q.z1 + .23)], 'stone', out=.03, depth=.05, nu=16, nv=5, arris=.012, rough=.004)
        if not door: stone_sill(p, q, t=.12, over=.16, proj=.075)
        W(p, code, q.x, q, 'door' if door else 'win')
    p.holes = hs; socks(p, h)
BUILD['field'] = field
for h in (G, F_, H_):
    wall('field', 'blank', h); wall('field', 'half', h, w=1.25)
    for q in ('w1', 'w3', 'w4', 'd1', 'd2', 'g1'): wall('field', q, h)
piece('field_base', 'foundation', 'fieldstone', h=.6, notes='House foundation, 0.6 m high')(field)

# ------------------------------------------------------------------ stucco
def stucco(p, h=F_, hole=None, z0=.8, arch=None, w=2.5, out=0., slot='stucco'):
    """Hand-floated sheet with rounded, slightly wavy surface."""
    hs = []; code = hole; door = bool(hole) and hole[0] in 'dg'
    if code: ww, hh = WIN[code]; rs = ww / 2 if arch else 0; hs = [Hole(0, ww, 0 if door else z0, hh - rs, arch, rs or None)]
    x0, x1 = -w / 2, w / 2; g = grime_fn(hs, True); hh = hs[0] if hs else None; nx, nz = int(w / .05), int(h / .05); xs = np.linspace(x0, x1, nx + 1); zs = np.linspace(0, h, nz + 1)
    if hh: xs = np.unique(np.round(np.r_[xs[(xs < hh.x0 - .02) | (xs > hh.x1 + .02)], np.linspace(hh.x0, hh.x1, 25)], 6)); zs = np.unique(np.round(np.r_[zs[(np.abs(zs - hh.z0) > .02) & (np.abs(zs - hh.z1) > .02)], hh.z0, hh.z1], 6))
    wv = lambda x, z: .0022 * np.sin(x / 2.5 * 6.283 * 2 + 1.3 * np.sin(z * 2.1)) * np.sin(z * 3.3 + 1) + .0012 * np.sin(x / 2.5 * 6.283 * 5 + z * 7)
    V, F = [], []
    for a, b in zip(xs, xs[1:]):
        m = (a + b) / 2; cut = hh and hh.x0 < m < hh.x1; segs = [(zs, zs)] if not cut else [(zs[zs <= hh.z0 + 1e-6], zs[zs <= hh.z0 + 1e-6]), ]
        if cut: ta, tb = float(hh.soffit(a)) if hh.arch else hh.z1, float(hh.soffit(b)) if hh.arch else hh.z1; ta = hh.z1 if abs(a - hh.x0) < 1e-6 or abs(a - hh.x1) < 1e-6 else ta; tb = hh.z1 if abs(b - hh.x0) < 1e-6 or abs(b - hh.x1) < 1e-6 else tb; t = np.linspace(0, 1, 26); segs.append((ta + (h - ta) * t, tb + (h - tb) * t))
        for za, zb in segs:
            if len(za) < 2: continue
            k = len(V); V += [(a, 0, z) for z in za] + [(b, 0, z) for z in zb]; n = len(za); F += [[k + i, k + n + i, k + n + i + 1, k + i + 1] for i in range(n - 1)]
    V = A(V); V[:, 1] = -out - wv(V[:, 0], V[:, 2]); u, inv = np.unique(np.round(V, 5), axis=0, return_inverse=True); F = inv.reshape(-1)[A(F)]; _bg(p, u, F, slot, g, 1.); mortar(p, x0, x1, 0, h, hs, out, None, mslot=None, slot=slot, rslot=slot); p.holes = hs
    if code: W(p, code, 0, hs[0], 'door' if door else 'win'); 
    if code and not door: stone_sill(p, hs[0], t=.10, over=.06, proj=.05, slot='concrete')
    socks(p, h, w)
BUILD['stucco'] = stucco
for h in (G, F_, H_):
    wall('stucco', 'blank', h); wall('stucco', 'half', h, w=1.25); wall('stucco', 'w2', h, 'round', arch='round'); wall('stucco', 'church', h, arch='round'); wall('stucco', 'd2', h, 'round', arch='round')
    for q in ('w1', 'w3', 'w4', 'd1', 'd2', 'g1'): wall('stucco', q, h)
piece('stucco_parapet', 'parapet', 'stucco', h=P_)(stucco); piece('stucco_parapet_h', 'parapet', 'stucco', 'half', h=P_, w=1.25)(stucco)
for h, n in ((G, '_g'), (H_, '_house'), (P_, '_p')): piece(f'stucco_corner{n}', 'filler', 'stucco', h=h)(lambda p, h: (p.sweep([(0, 0, 0), (0, 0, h)], [(-.004, -.004), (.02, -.004), (.02, .02), (-.004, .02)], 'stucco', up=(0, 1, 0), grime=.1), p.socket('top', 0, 0, h)))
piece('stucco_corner', 'filler', 'stucco', h=F_)(lambda p, h: (p.sweep([(0, 0, 0), (0, 0, h)], [(-.004, -.004), (.02, -.004), (.02, .02), (-.004, .02)], 'stucco', up=(0, 1, 0), grime=.1), p.socket('top', 0, 0, h)))

# ------------------------------------------------------------------ clapboard houses, 3.0 m storey
E_ = .12
def clap(p, h=H_, w=2.5, hole=None, z0=.8, codes=None, slot='siding', gable=None, exposure=E_, out=0.):
    """Overlapping boards that run through at the bay edges. gable=(half width, rise) makes a triangle."""
    hs = []; code = hole; door = bool(hole) and hole[0] in 'dg'; codes = [('w4', -.62), ('w4', .62)] if hole == 'w2' else codes
    for c, x in (codes or ([(code, 0)] if code else [])): ww, hh = WIN[c]; rs = ww / 2 if c == 'church' else 0; hs.append(Hole(x, ww, 0 if door else z0, hh - rs, 'round' if rs else None, rs or None))
    n = round(h / exposure); B = []; ids = []; nails = []; q = p.r
    for j in range(n):
        z = j * exposure; x0, x1 = -w / 2, w / 2
        if gable: x1 = gable[0] * (1 - (z + exposure * .15) / gable[1]); x0 = -x1
        if x1 - x0 < .06: continue
        cuts = [x0]; row = rng(f'row{j}{slot}').random(); jo = q.uniform(x0 + .35, x1 - .35) if x1 - x0 > .9 and q.random() < .6 else None; seg = [(x0, x1)]
        for hl in hs:
            if z + exposure > hl.z0 - .02 and z < hl.top + .02:
                hw = hl.w / 2 if z < hl.z1 or not hl.arch else math.sqrt(max(0, hl.R ** 2 - (z - hl.cz) ** 2)); seg = [s for a, b in seg for s in ((a, min(b, hl.x - hw)), (max(a, hl.x + hw), b)) if s[1] - s[0] > .02]
        for a, b in seg:
            if jo and a + .2 < jo < b - .2: B += [(a, jo - .0012, z), (jo + .0012, b, z)]; ids += [row, q.random()] if a == x0 else [q.random(), row]
            else: B.append((a, b, z)); ids.append(row if (a == x0 or b == x1) else q.random())
    B = A(B); k = len(B); L = B[:, 1] - B[:, 0]; m = 14; t = np.linspace(0, 1, m)[None]; X = B[:, :1] + t * L[:, None]; prof = [(-.002, exposure + .012), (-.0135, .003), (-.0125, 0.), (-.001, 0)]   # tapered board: thin top, butt at the bottom
    warp = np.where((q.random(k) < .12)[:, None], q.uniform(.001, .005, (k, 1)) * np.sin(t * np.pi * q.integers(1, 3, (k, 1))), 0); V = []; 
    for i, (y, dz) in enumerate(prof): V.append(np.stack([X, np.full_like(X, -out) + y - (warp if i in (1, 2) else 0), np.broadcast_to(B[:, 2:3] + dz, X.shape)], -1))
    P = np.stack(V, 2)                                                 # k, m, 4, 3
    T = M[slot]['tile']; g = grime_fn(hs, not gable)
    for a, b in ((0, 1), (1, 2), (2, 3)):
        Q = P[:, :, [a, b]]; u = X[:, :, None].repeat(2, 2) / T; rv = A([rng(f'uv{r:.5f}').random() for r in ids]); v = (rv[:, None, None] * 7 + (A([.13, 0.]) if a == 0 else A([0, .013]))[None, None]) / T * 1.2; uv = np.stack([u + (rv * 0)[:, None, None], np.broadcast_to(v, u.shape)], -1); idx = np.arange(k * m * 2).reshape(k, m, 2); F = np.stack([idx[:, :-1, 1], idx[:, 1:, 1], idx[:, 1:, 0], idx[:, :-1, 0]], -1).reshape(-1, 4); Vv = Q.reshape(-1, 3)
        col = np.stack([np.repeat(ids, m * 2), np.where(Vv[:, 2] % exposure > .1, .35, 1) if a == 0 else np.full(len(Vv), .5), np.clip(g(Vv[:, 0], Vv[:, 2]) * .9 + (.25 if a == 1 else 0), 0, 1), np.full(len(Vv), .25 if a == 1 else 0)], 1); p.add(Vv, F, uv.reshape(-1, 2)[F], slot, col)
    for a, b, z in B:                                                    # nails
        for x in np.arange(math.ceil((a + .02) / .416) * .416, b - .02, .416): nails.append((x, -.0128 - out, z + .02))
    if nails: p.boxes(nails, [.006, .002, .006], 'iron', .001, grime=0)
    if gable:
        P3 = [(-gable[0], .1, 0), (gable[0], .1, 0), (0, .1, gable[1])]; _bg(p, [(x, .0, z) for x, y, z in P3], [[0, 1, 2, 2]], slot, None); _bg(p, [P3[1], P3[0], P3[2]], [[0, 1, 2, 2]], 'rawwood', None); p.ucx(-gable[0] * .6, gable[0] * .6, 0, .1, 0, gable[1] * .5); return
    mortar(p, -w / 2, w / 2, 0, h, hs, -.0005, None, mslot=slot, slot=slot, wall=.14, rslot='rawwood'); p.holes = hs; p.ucx(-w / 2, w / 2, 0, .14, 0, h) if not hs else [p.ucx(a, b, c, .14, e, f) for a, b, c, d, e, f in _uc(hs, w, h)]
    p.socket('top', 0, 0, h); p.socket('l', -w / 2); p.socket('r', w / 2)
    for q_, (c, x) in zip(hs, codes or [(code, 0)]): casing(p, q_, door=door); p.socket(('door' if door else 'win') + ('' if len(hs) == 1 else '_l' if x < 0 else '_r'), x, .01, q_.z0)
def casing(p, q, door=False, slot='trim', w=.11):
    """Flat boards around a house opening with a drip cap and a sill."""
    a, b, z0, z1 = q.x0, q.x1, q.z0, q.z1; y0, y1 = -.034, .01
    if q.arch:
        t = np.linspace(-np.pi / 2, np.pi / 2, 26); p.sweep([(a, 0, z0), *np.c_[q.x + q.R * np.sin(t), 0 * t, q.cz + q.R * np.cos(t)], (b, 0, z0)], [(-.012, -.02), (-.012, .034), (.095, .034), (.105, .05), (.125, .05), (.125, -.01)], slot, up=A([0, -1., 0]), grime=.1); p.mould(a - w - .03, b + w + .03, [(-.12, -.045), (.062, -.045), (.066, -.04), (.066, -.012), (.06, -.008), (-.12, .004)], slot, z=z0, grime=.15); return
    p.box(a - w, a, y0, y1, z0 - (.0 if door else .02), z1 + .002, slot, .003, grain=2, grime=.1); p.box(b, b + w, y0, y1, z0 - (.0 if door else .02), z1 + .002, slot, .003, grain=2, grime=.1); p.box(a - w - .01, b + w + .01, y0 - .004, y1, z1 + .003, z1 + .14, slot, .003, grain=0)
    p.mould(a - w - .035, b + w + .035, [(0, 0), (.045, 0), (.05, .006), (.066, .024), (.066, .034), (0, .05)], slot, z=z1 + .14, grime=.15)
    if not door: p.mould(a - w - .03, b + w + .03, [(-.12, -.045), (.062, -.045), (.066, -.04), (.066, -.012), (.06, -.008), (-.12, .004)], slot, z=z0, grime=.15); p.box(a - w, b + w, -.03, 0, z0 - .14, z0 - .046, slot, .003, grain=0)
BUILD['clap'] = clap
for h in (H_, F_):
    for v in 'ab': wall('clap', 'blank', h, v)
    wall('clap', 'half', h, w=1.25)
    for q in ('w1', 'w2', 'w3', 'd1', 'd2', 'g1'): wall('clap', q, h)
    for v in 'ab': wall('clap', 'w4', h, v)
    wall('clap', 'church', h)
for w in (5, 6.25, 7.5, 8.75, 10, 12.5): piece(f'clap_gable_{int(w * 10):03d}', 'gable', 'clapboard', h=w / 2 / 1.5, gable=(w / 2, w / 2 / 1.5), notes=f'Gable triangle for a {w} m wide house, 8 in 12')(clap)
def clap_corner(p, h=H_): p.box(-.036, .085, -.036, 0, -.0, h, 'trim', .003, grain=2, grime=.1); p.box(-.036, 0, 0., .085, 0, h, 'trim', .003, grain=2, grime=.1); p.box(-.01, .04, -.001, .04, 0, h, 'rawwood', .001); p.socket('top', 0, 0, h)
for h, n in ((H_, ''), (F_, '_36')): piece(f'clap_corner{n}', 'filler', 'clapboard', h=h)(clap_corner)
piece('clap_frieze', 'trim', 'clapboard', notes='Board under the eaves, hangs from z=0')(lambda p: (p.box(-1.25, 1.25, -.03, .01, -.22, 0, 'trim', .002, grain=0), p.mould(-1.25, 1.25, [(0, -.07), (.036, -.07), (.045, -.05), (.07, -.03), (.08, -.01), (.08, 0), (0, 0)], 'trim')))
def shingle_wall(p, gable):
    """Cedar shingled gable."""
    B = []; q = p.r; e = .14
    for j in range(int(gable[1] / e)):
        z = j * e; hw = gable[0] * (1 - (z + .02) / gable[1]); x = -hw
        while x < hw - .02: w = min(q.uniform(.08, .2), hw - x); B.append((x + w / 2, z, w)); x += w
    B = A(B); k = len(B); p.boxes(np.c_[B[:, 0], -.010 - q.random(k) * .003, B[:, 1] + .11], np.c_[B[:, 2] - .004, np.full(k, .010), np.full(k, .235)], 'cedar', .0015, grain=2, R=np.tile(rotx(-3.0), (k, 1, 1)), grime=q.random(k) * .25); P3 = [(-gable[0], .1, 0), (gable[0], .1, 0), (0, .1, gable[1])]; _bg(p, [(x, .004, z) for x, y, z in P3], [[0, 1, 2, 2]], 'cedar', None); _bg(p, [P3[1], P3[0], P3[2]], [[0, 1, 2, 2]], 'rawwood', None)
piece('shingle_gable_075', 'gable', 'shingle', gable=(3.75, 2.5))(shingle_wall); piece('shingle_gable_050', 'gable', 'shingle', gable=(2.5, 5 / 3))(shingle_wall)
# ------------------------------------------------------------------ shacks and sheds: vertical boards, tin and tar paper patches
WIN['pair'] = (2.5 * 10 / 12, 2.0)
def _socks2(p, pair, door, o, slot):
    if not pair: p.socket('door' if door else 'win', 0, .0, o.z0); return
    p.boxes([(x, -.012, (o.z0 + o.z1) / 2) for x in (-.1045, .1045)], [[.205, .024, o.h]], slot, .003, grain=2); p.box(-.2083, .2083, 0, .05, o.z0, o.z1, 'rawwood', .003, grain=2); p.socket('win_l', -.625, 0, o.z0); p.socket('win_r', .625, 0, o.z0)
def shack(p, h=H_, w=2.5, hole=None, z0=.8, style='bat', slot='rawwood'):
    pair = hole == 'w2'; hole = 'pair' if pair else hole; code = hole; door = bool(hole) and hole[0] in 'dg'; hs = [Hole(0, WIN[code][0], 0 if door else z0, WIN[code][1])] if code else []; q = p.r; x = -w / 2; B = []; Bt = []
    while x < w / 2 - .01:
        bw = min(q.uniform(.16, .27), w / 2 - x); bw = w / 2 - x if w / 2 - x - bw < .08 else bw; c = x + bw / 2; segs = [(q.uniform(-.03, .015) if not door else 0, h)]
        for o in hs:
            if x < o.x1 - .01 and x + bw > o.x0 + .01: segs = [(segs[0][0], o.z0), (o.z1, h)] if o.z0 > .1 else [(o.z1, h)]
        for a, b in segs: B.append((c, a, b, bw)); 
        if style == 'bat' and not any(o.x0 - .03 < x + bw < o.x1 + .03 for o in hs) and x + bw < w / 2 - .02: Bt.append((x + bw, q.uniform(-.02, .02), h - q.uniform(0, .02)))
        x += bw
    B = A(B); k = len(B); g = np.clip(.5 - B[:, 1] * .1, 0, .4); p.boxes(np.c_[B[:, 0], np.full(k, -.011) + q.normal(0, .0025, k), (B[:, 1] + B[:, 2]) / 2], np.c_[B[:, 3] - q.uniform(.002, .009, k), np.full(k, .021), B[:, 2] - B[:, 1]], slot, .002, grain=2, R=np.stack([roty(a) for a in q.normal(0, .12, k)]), grime=g)
    if Bt: Bt = A(Bt); k = len(Bt); p.boxes(np.c_[Bt[:, 0], np.full(k, -.029), (Bt[:, 1] + Bt[:, 2]) / 2], np.c_[q.uniform(.038, .055, k), np.full(k, .016), Bt[:, 2] - Bt[:, 1]], slot, .002, grain=2, R=np.stack([roty(a) for a in q.normal(0, .15, k)]))
    for z in (.35, 1.5, h - .25): p.boxes([(b[0] + s * b[3] * .3, -.0225, z + q.normal(0, .01)) for b in B if b[1] < z < b[2] for s in (-1, 1)], [.007, .003, .007], 'iron', .001)
    fr = [(z, z + .09) for z in (.05, 1.45, h - .1)]
    for a, b in fr:                                                   # nailers seen from inside
        for u, v in ([(-w / 2, w / 2)] if not hs or b < hs[0].z0 or a > hs[0].z1 else [(-w / 2, hs[0].x0), (hs[0].x1, w / 2)]): p.box(u, v, .0, .045, a, b, slot, .003, grain=0)
    for xx in ([-w / 2 + .03, w / 2 - .03] + ([hs[0].x0 - .045, hs[0].x1 + .045] if hs else [0])): p.box(xx - .04, xx + .04, .0, .06, 0, h, slot, .003, grain=2)
    if hs:
        o = hs[0]; t = .09
        for u, v, a, b in ((o.x0 - t, o.x0 + .004, o.z0 - .001, o.z1 - .003), (o.x1 - .004, o.x1 + t, o.z0 - .001, o.z1 - .003), (o.x0 - .14, o.x1 + .12, o.z1 - .002, o.z1 + t)): p.box(u, v, -.045, .06, max(a, 0), b, slot, .003, grain='long')
        if not door: p.box(o.x0 - .15, o.x1 + .13, -.07, .06, o.z0 - .035, o.z0, slot, .003, grain=0)
        _socks2(p, pair, door, o, slot)
    if style == 'patch':
        tin_sheet(p, .3, -.05, 1.1, .7, .95, 3); tin_sheet(p, -.72, -.045, .55, .55, .8, -5)
    p.socket('top', 0, 0, h); p.socket('l', -w / 2); p.socket('r', w / 2); p.ucx(-w / 2, w / 2, -.02, .06, 0, h) if not hs else [p.ucx(a, b, -.02, .06, e, f) for a, b, c, d, e, f in _uc(hs, w, h)]
def tin_sheet(p, x, y, z, w, h, rot=0, slot='rusttin', pitch=.076, amp=.009):
    """Loose corrugated sheet on a wall, ridges upright."""
    n = int(w / pitch * 8); u = np.linspace(-w / 2, w / 2, n); v = np.linspace(-h / 2, h / 2, 7); U, Vv = np.meshgrid(u, v, indexing='ij'); c, s = math.cos(math.radians(rot)), math.sin(math.radians(rot)); Y = amp * np.sin(U / pitch * 6.283) - .012 * (np.abs(Vv / h) * 2) ** 3 * p.r.random() ; p.grid(np.stack([x + U * c - Vv * s, y + Y, z + U * s + Vv * c], -1), slot, back=True, grain=0); 
    p.bolts([(x + (a * w * c - b * h * s), y - amp, z + a * w * s + b * h * c) for a in (-.42, 0, .42) for b in (-.45, .45)], 'iron', .009, .005)
BUILD['shack'] = shack; BUILD['barn'] = lambda p, **k: shack(p, slot='siding', **k)
for h in (H_, F_, G):
    for st_ in ('shack', 'barn'):
        for v in 'ab': wall(st_, 'blank', h, v)
        wall(st_, 'half', h, w=1.25)
        for q in ('w1', 'w2', 'w3', 'w4', 'd1', 'd2', 'g1'): wall(st_, q, h)
    wall('shack', 'blank', h, 'patch', style='patch'); wall('shack', 'blank', h, 'plain', style='plain')
def tin(p, h=H_, w=2.5, hole=None, z0=.8, slot='galv'):
    """Corrugated sheets nailed to a timber frame."""
    pair = hole == 'w2'; hole = 'pair' if pair else hole; door = bool(hole) and hole[0] in 'dg'; hs = [Hole(0, WIN[hole][0], 0 if door else z0, WIN[hole][1])] if hole else []; pt = 2.5 / 33; o = hs[0] if hs else None
    for a, b in ([(-w / 2, w / 2)] if not o else [(-w / 2, o.x0), (o.x0, o.x1), (o.x1, w / 2)]):
        for lo, hi in ([(0, h)] if not o or b <= o.x0 + 1e-6 or a >= o.x1 - 1e-6 else ([(0, o.z0)] if o.z0 > .1 else []) + [(o.z1, h)]):
            cuts = [lo] + [z for z in (1.75,) if lo + .3 < z < hi - .3] + [hi]
            for k, (za, zb) in enumerate(zip(cuts, cuts[1:])): q = np.linspace(a, b, max(5, round((b - a) / pt * 8) + 1)); zz = np.linspace(za, zb + (.10 if zb < hi else 0), 7); X, Z = np.meshgrid(q, zz, indexing='ij'); Y = -.012 - .009 * np.sin(X / pt * 6.283) - (.004 if k else 0) - (.0 if za == lo else .0) - .004 * np.sin(Z * 1.7 + X * 2) ** 2; g = grime_fn(hs)(X, Z); p.grid(np.stack([X, Y, Z], -1), slot, back=True, grain=0, col=np.stack([0 * X + p.r.random(), 0 * X + 1, g, 0 * X], -1))
    for z in (.05, 1.45, h - .08):
        for a, b in ([(-w / 2, w / 2)] if not o or z + .05 < o.z0 or z > o.z1 else [(-w / 2, o.x0), (o.x1, w / 2)]): p.box(a, b, .0, .09, z, z + .05, 'rawwood', .003, grain=0); p.bolts([(x, -.024, z + .03) for x in np.arange(a + .057, b, 3 * pt)], 'galv', .010, .006)
    for x in ([-w / 2 + .05, w / 2 - .05] + ([o.x0 - .05, o.x1 + .05] if o else [])): p.box(x - .05, x + .05, 0, .1, 0, h, 'rawwood', .003, grain=2)
    if o:
        for a, b, c, d in ((o.x0 - .1, o.x0 + .003, o.z0 + .004, o.z1 - .004), (o.x1 - .003, o.x1 + .1, o.z0 + .004, o.z1 - .004), (o.x0 - .11, o.x1 + .11, o.z1 - .003, o.z1 + .1)) + (() if door else ((o.x0 - .12, o.x1 + .12, o.z0 - .04, o.z0 + .003),)): p.box(a, b, -.045, .1, max(c, 0), d, 'rawwood', .003, grain='long')
        _socks2(p, pair, door, o, 'rawwood')
    p.holes = hs; p.socket('top', 0, 0, h); [p.ucx(a, b, -.02, .1, e, f) for a, b, c, d, e, f in _uc(hs, w, h)]
BUILD['corr'] = tin
for h in (H_, F_, G):
    wall('corr', 'blank', h); wall('corr', 'blank', h, 'rust', slot='rusttin'); wall('corr', 'half', h, w=1.25)
    for q in ('w1', 'w2', 'w3', 'w4', 'd1', 'd2', 'g1'): wall('corr', q, h)
def shed_corner(p, h, slot): p.box(-.05, .02, -.05, .02, 0, h, slot, .003, grain=2) if slot != 'galv' else (p.box(-.03, .09, -.030, -.026, 0, h, slot, .001), p.box(-.030, -.026, -.03, .09, 0, h, slot, .001)); p.box(.0, .1, 0, .1, 0, h, 'rawwood', .003, grain=2)
for h, n in ((H_, ''), (F_, '_36'), (G, '_44')):
    for st_, sl in (('shack', 'rawwood'), ('barn', 'trim'), ('tin', 'galv')): piece(f'{st_}_corner{n}', 'filler', st_, h=h, slot=sl)(shed_corner)

def sod(p, h=H_, w=2.5, hole=None, z0=.9):
    """Prairie sod house: grass-side-down turf bricks 0.9 x 0.3 x 0.13 m, 0.5 m thick wall, shaved uneven face."""
    door = hole == 'd1'; hs = [Hole(0, WIN[hole][0], 0 if door else z0, WIN[hole][1])] if hole else []; R = []; q = rng('sod' + str(w)); n = round(h / .13); e = h / n
    for j in range(n): xs = np.arange(-w / 2, w / 2 + .01, .4167 if w > 2 else .4167) + 0; xs = xs[::2] if j % 2 == 0 else np.r_[xs[0], xs[1::2], xs[-1]]; xs = np.unique(np.round(np.r_[xs, w / 2], 4)); R += [(a, b, j * e, (j + 1) * e) for a, b in zip(xs, xs[1:])]
    for o in hs: R = _cut(R, o.x0, o.x1, o.z0, o.z1, .05)
    R = A(R); stones(p, np.c_[R[:, 0] + .006, R[:, 1] - .006, R[:, 2] + .003, R[:, 3] - .003], 'sod', out=.0, depth=.06, nu=16, nv=4, arris=.022, rough=.008, tilt=.02, chip=1., grime=grime_fn(hs), pillow=.012); k = len(R); m = int(420 * w * h / 7.5); gr = q.integers(0, k, m); u = q.random(m); x = R[gr, 0] + (R[gr, 1] - R[gr, 0]) * u; z = R[gr, 2] + .004
    p.boxes(np.c_[x, np.full(m, -.02), z - .012], np.c_[np.full(m, .004), np.full(m, .0015), q.uniform(.02, .07, m)], 'sodgrass', .0005, R=np.stack([rotx(a) @ roty(b) for a, b in zip(q.uniform(-35, 5, m), q.normal(0, 25, m))])); mortar(p, -w / 2, w / 2, 0, h, hs, -.03, None, mslot='sod', slot='sod', wall=.5, rslot='sod')
    for o in hs:
        for a, b, c, d in ((o.x0 - .04, o.x0 + .02, o.z0, o.z1), (o.x1 - .02, o.x1 + .04, o.z0, o.z1), (o.x0 - .3, o.x1 + .3, o.z1 - .02, o.z1 + .1)): p.box(a, b, -.03, .5, c, d, 'rawwood', .008, grain=1 if b - a < .1 else 0)
        p.socket('door' if door else 'win', 0, .12, o.z0)
    p.holes = hs; p.socket('top', 0, 0, h); [p.ucx(a, b, 0, .5, e_, f) for a, b, c, d, e_, f in _uc(hs, w, h)]
mat('sod', 'mortar', .8, palette=['7d6448', '6d563d', '87704f', '5f4c37'], nrm=1.6); mat('sodgrass', None, 1., color='9a8a55', rough=.9)
SM = lambda op, w=2.5: dict(style='sod', hole=op, height=3.0, width=w, variant='')
piece('sod_wall', 'wall', 'sod', meta=SM('blank'), notes='Wall 0.5 m thick')(sod); piece('sod_wall_h', 'wall', 'sod', 'half', meta=SM('half', 1.25), w=1.25)(sod); piece('sod_win', 'wall', 'sod', 'window', meta=SM('w4'), hole='w4')(sod); piece('sod_door', 'wall', 'sod', 'door', meta=SM('d1'), hole='d1')(sod); piece('sod_corner', 'filler', 'sod')(lambda p: (stones(p, [(-.01, .3, i * .13 + .004, i * .13 + .126) for i in range(23)], 'sod', out=.02, depth=.1, nu=6, nv=3, arris=.03, rough=.008, pillow=.01), stones(p, [(-.3, .01, i * .13 + .004, i * .13 + .126) for i in range(23)], 'sod', out=.02, depth=.1, nu=6, nv=3, arris=.03, rough=.008, pillow=.01, M_=np.tile(np.c_[A([[0, 1., 0], [-1., 0, 0], [0, 0, 1.]]), [0, 0, 0]], (23, 1, 1)))))
