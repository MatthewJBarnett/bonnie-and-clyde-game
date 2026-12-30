"""Windows, doors, storefronts, blinds and curtains, shallow rooms behind windows."""
from masonry import *; from bk import *; from walls import WIN, G, F_, H_
from trims import letters
UPY = A([0, -1., 0])
def pane(p, pts, y, node=None, slot='glass', n=14, wave=.0006):
    """Old drawn glass: a sheet with slight waves. pts = x0,x1,z0,z1."""
    x0, x1, z0, z1 = pts; o = p.cur
    if node: p.node(node, (x0 + x1) / 2, y, (z0 + z1) / 2)
    a = p.r.random(4) * 6; X, Z = np.meshgrid(np.linspace(x0, x1, n), np.linspace(z0, z1, n), indexing='ij'); Y = y + wave * (np.sin(X * 9 + a[0] + 1.5 * np.sin(Z * 3 + a[1])) + .7 * np.sin(Z * 13 + a[2] + X * 4)); p.grid(np.stack([X, Y, Z], -1), slot); p.cur = o
def frame(p, x0, x1, z0, z1, y0, y1, st, slot='trim', rail=None, bot=None, top=None, moul=.012):
    """Four mortised members with a moulded inner edge: stiles run through."""
    rail = rail or st; bot = bot or rail; top = top or rail; p.box(x0, x0 + st, y0, y1, z0, z1, slot, .002, grain=2); p.box(x1 - st, x1, y0, y1, z0, z1, slot, .002, grain=2); p.box(x0 + st - .001, x1 - st + .001, y0 + .0006, y1 - .0006, z0, z0 + bot, slot, .002, grain=0); p.box(x0 + st - .001, x1 - st + .001, y0 + .0006, y1 - .0006, z1 - top, z1, slot, .002, grain=0)
    if moul: a, b, c, d = x0 + st, x1 - st, z0 + bot, z1 - top; p.sweep([(a, (y0 + y1) / 2, c), (a, (y0 + y1) / 2, d), (b, (y0 + y1) / 2, d), (b, (y0 + y1) / 2, c)], [(0, .010), (-moul, .002), (-moul, -.004), (0, -.010)], slot, closed=True, up=UPY)
    return x0 + st, x1 - st, z0 + bot, z1 - top
def lights(p, r, y, cols, rows, slot='trim', w=.020, node=None, d=.028, glass='glass'):
    """Glazing bars and glass."""
    a, b, c, e = r
    for i in range(1, cols): x = a + (b - a) * i / cols; p.sweep([(x, y, c), (x, y, e)], [(-w / 2, -.004), (-w / 2, .004), (-.004, d / 2), (.004, d / 2), (w / 2, .004), (w / 2, -.004), (.006, -d / 2), (-.006, -d / 2)], slot, up=UPY, caps=False)
    for i in range(1, rows): z = c + (e - c) * i / rows; p.sweep([(a, y, z), (b, y, z)], [(-w / 2, -.004), (-w / 2, .004), (-.004, d / 2), (.004, d / 2), (w / 2, .004), (w / 2, -.004), (.006, -d / 2), (-.006, -d / 2)], slot, up=UPY, caps=False)
    pane(p, (a - .004, b + .004, c - .004, e + .004), y, node, glass)
def arc_path(w, z, rise, n=24, y=0., inset=0.):
    R = (w * w / 4 + rise * rise) / (2 * rise); cz = z + rise - R; a0 = math.asin(min(1., w / 2 / R)); a = np.linspace(-a0, a0, n); r = R - inset; return np.stack([r * np.sin(a), 0 * a + y, cz + r * np.cos(a)], 1), r, cz
def sash_window(p, code='w1', up=(1, 1), lo=(1, 1), arch=None, state='shut', slot='trim', deep=.085):
    """Double-hung sash window. Origin: middle of the sill of the opening; y=0 is the outside of the frame."""
    w, h = WIN[code]; f = .045; H0 = h
    if arch == 'round': H0 = h - w / 2; rise = w / 2
    if arch == 'seg': rise = .16
    x = w / 2; prof = [(0, 0), (0, .012), (-.018, .016), (-.03, .010), (-f, .008), (-f, -deep), (0, -deep)]
    if not arch: path = [(-x, 0, 0), (-x, 0, h), (x, 0, h), (x, 0, 0)]
    else: q, _, _ = arc_path(w, H0, rise); path = [(-x, 0, 0), *q, (x, 0, 0)]
    p.sweep(path, prof, slot, up=UPY, grime=.1)
    p.mould(-x + .002, x - .002, [(-deep, 0), (.012, 0), (.018, .006), (.018, .022), (-.01, .034), (-deep, .042)], slot, grime=.25)
    a, b = -x + f, x - f; zb = .036; mid = zb + (H0 - (0 if arch else f) - zb) * .5; top = H0 - (0 if arch == 'round' else f if not arch else .0); lift = dict(shut=0., open=.32, ajar=.09)[state] * min(1., h / 2)
    if arch: p.box(a, b, .004, .07, H0 - .03, H0 + .03, slot, .003, grain=0); top = H0 - .03
    r = frame(p, a, b, mid - .018, top, .016, .046, .046, slot, bot=.034); lights(p, r, .031, *up, slot, node='window_top')
    r = frame(p, a, b, zb + lift, mid + .018 + lift, .049, .079, .046, slot, bot=.075, top=.034); lights(p, r, .064, *lo, slot, node='window_low')
    for s in (-1, 1): p.box(s * (x - f) - .006, s * (x - f) + .006, .008, .016, zb, top, slot, .001, grain=2)
    p.lathe([(.001, 0), (.014, 0), (.014, .005), (.006, .012), (.016, .02), (.001, .024)], 'brass', 0, .064, mid + .018 + lift, 12)
    if arch == 'seg':
        q, r, cz = arc_path(w - 2 * f + .002, H0 + .0, rise * .80, y=.02); pts = [tuple(t) for t in q][::-1]; p.poly([(a, .02, H0 + .02), (b, .02, H0 + .02), *pts], slot, grain=0)
    if arch == 'round':
        q, r, cz = arc_path(w, H0, rise, y=.0, inset=f); R = r; ths = np.linspace(-1, 1, 25) * math.pi / 2; o = p.cur; p.node('window_fan', 0, .031, H0 + .3); k = np.linspace(.0, R + .003, 8); P = np.stack([np.stack([rr * np.sin(ths), .031 + .0004 * np.sin(ths * 7 + rr * 9), H0 + .03 + np.maximum(rr * np.cos(ths) - .03, 0)], 1) for rr in k], 1); p.grid(P, 'glass', flip=True); p.cur = o
        for t in np.linspace(-1, 1, 5)[1:-1] * math.pi / 2: p.bar((.12 * math.sin(t), .031, H0 + .03 + .12 * math.cos(t)), (R * math.sin(t), .031, H0 + R * math.cos(t)), .02, .028, slot, up=UPY)
        p.sweep(np.stack([.12 * np.sin(ths), 0 * ths + .031, H0 + .03 + .12 * np.cos(ths)], 1), [(-.01, -.014), (.01, -.014), (.01, .014), (-.01, .014)], slot, up=UPY)
    p.socket('dress', 0, deep + .02, 0); p.ucx(-x, x, 0, deep, 0, h)
def w3_window(p, slot='trim'):
    """Wide fixed light between two narrow sashes, transom bar above."""
    w, h = WIN['w3']; x = w / 2; f = .05; p.sweep([(-x, 0, 0), (-x, 0, h), (x, 0, h), (x, 0, 0)], [(0, 0), (0, .012), (-.02, .016), (-f, .008), (-f, -.085), (0, -.085)], slot, up=UPY, grime=.1); p.mould(-x + .002, x - .002, [(-.085, 0), (.012, 0), (.018, .006), (.018, .022), (-.01, .034), (-.085, .042)], slot, grime=.25); zt = 1.52
    p.box(-x + f, x - f, .0, .085, zt, zt + .06, slot, .004, grain=0); m = .56
    for s in (-1, 1): p.box(s * m - .035, s * m + .035, -.004, .085, .036, h - f, slot, .004, grain=2)
    for i, (a, b) in enumerate(((-x + f, -m - .035), (-m + .035, m - .035), (m + .035, x - f))):
        r = frame(p, a, b, zt + .06, h - f, .02, .05, .036, slot); lights(p, r, .035, 4 if i == 1 else 2, 1, slot, node=f'window_t{i}')
        if i == 1: r = frame(p, a, b, .036, zt, .02, .05, .045, slot, bot=.07); lights(p, r, .035, 1, 1, slot, node='window_mid')
        else: r = frame(p, a, b, .77, zt, .018, .046, .04, slot, bot=.034); lights(p, r, .032, 1, 1, slot, node=f'window_u{i}'); r = frame(p, a, b, .036, .805, .049, .077, .04, slot, bot=.07, top=.034); lights(p, r, .063, 1, 1, slot, node=f'window_l{i}')
    p.socket('dress', 0, .105, 0); p.ucx(-x, x, 0, .085, 0, h)
def steel_window(p, code='w3', cols=5, rows=5, slot='iron'):
    """Factory steel sash, putty glazed, with a pivoting vent and some replaced panes."""
    w, h = WIN[code]; x = w / 2; t = .032; p.sweep([(-x, .02, 0), (-x, .02, h), (x, .02, h), (x, .02, 0)], [(0, -.02), (0, .02), (-t, .02), (-t, .012), (-.008, .008), (-.008, -.02)], slot, closed=True, up=UPY); a, b, c, d = -x + t, x - t, t, h - t; q = p.r
    for i in range(1, cols): xx = a + (b - a) * i / cols; p.box(xx - .011, xx + .011, .004, .034, c, d, slot, .002)
    for j in range(1, rows): zz = c + (d - c) * j / rows; p.box(a, b, .005, .033, zz - .011, zz + .011, slot, .002)
    for i in range(cols):
        for j in range(rows): pane(p, (a + (b - a) * i / cols, a + (b - a) * (i + 1) / cols, c + (d - c) * j / rows, c + (d - c) * (j + 1) / rows), .022, f'window_{i}{j}', 'glass' if q.random() < .8 else 'glass_prism', 4)
    v = 1; aa, bb = a + (b - a) * v / cols, a + (b - a) * (cols - v) / cols; cc, dd = c + (d - c) * 2 / rows, c + (d - c) * 4 / rows; p.sweep([(aa, 0, cc), (aa, 0, dd), (bb, 0, dd), (bb, 0, cc)], [(-.016, -.012), (.016, -.012), (.016, .012), (-.016, .012)], slot, closed=True, up=UPY); p.socket('dress', 0, .06, 0); p.ucx(-x, x, 0, .05, 0, h)
def church_window(p, code='w2'):
    """Round-headed leaded window (fits the w2 round opening)."""
    w, h = WIN[code]; H0 = h - w / 2; x = w / 2; q, R, cz = arc_path(w, H0, w / 2); p.sweep([(-x, 0, .0), *q, (x, 0, .0)], [(0, 0), (0, .02), (-.03, .02), (-.05, 0), (-.05, -.08), (0, -.08)], 'trim', up=UPY); p.box(-x, x, -.02, .08, 0, .05, 'trim', .004, grain=0); ri = w / 2 - .05; t = np.linspace(-1, 1, 25)
    X = t * ri; Zt = H0 + np.sqrt(np.maximum(ri ** 2 - X ** 2, 0)); V = np.linspace(0, 1, 30); P = np.stack([np.repeat(X[:, None], 30, 1), 0 * X[:, None] + .04 + .001 * np.sin(np.arange(30) * 1.9 + X[:, None] * 40), .05 + (Zt[:, None] - .05) * V[None]], -1); o = p.cur; p.node('window_glass', 0, .04, 1); p.grid(P, 'stained', uv=np.stack([.5 + P[..., 0] / (2 * ri), (P[..., 2] - .05) / (h - .1)], -1)); p.cur = o
    for z in np.arange(.35, H0, .33): p.box(-ri, ri, .032, .046, z - .006, z + .006, 'iron', .002)
    p.socket('dress', 0, .1, 0); p.ucx(-x, x, 0, .08, 0, h)
def bars(p, code='w4'):
    w, h = WIN[code]; x = w / 2
    for t in np.arange(-x + .07, x, .115): p.tube([(t, 0, .0), (t, 0, h)], .011, 'iron', 8)
    for z in (.18, h / 2, h - .18): p.box(-x - .03, x + .03, -.006, .006, z - .02, z + .02, 'iron', .002)
for c in ('w1', 'w2', 'w4'):
    for nm, u, l in (('11', (1, 1), (1, 1)), ('21', (2, 1), (1, 1)), ('22', (2, 1), (2, 1)), ('66', (3, 2), (3, 2)), ('31', (3, 1), (1, 1))): piece(f'win_{c}_{nm}', 'window', c, meta=dict(fits=c, lights=nm), code=c, up=u, lo=l)(sash_window)
    piece(f'win_{c}_11_open', 'window', c, 'open', meta=dict(fits=c, lights='11'), code=c, state='open')(sash_window); piece(f'win_{c}_seg', 'window', c, 'seg', meta=dict(fits=c, arch='seg'), code=c, arch='seg')(sash_window); piece(f'win_{c}_seg_22', 'window', c, 'seg', meta=dict(fits=c, arch='seg'), code=c, arch='seg', up=(2, 1), lo=(2, 1))(sash_window)
    piece(f'factory_{c}', 'window', c, 'factory', meta=dict(fits=c), code=c, cols=3 if c != 'w1' else 4, rows=5)(steel_window); piece(f'bars_{c}', 'window', 'bars', meta=dict(fits=c), code=c)(bars)
piece('win_w1_round', 'window', 'w1', 'round', meta=dict(fits='w1', arch='round'), code='w1', arch='round')(sash_window); piece('win_w2_round', 'window', 'w2', 'round', meta=dict(fits='w2', arch='round'), code='w2', arch='round')(sash_window); piece('win_w3_three', 'window', 'w3', meta=dict(fits='w3'))(w3_window); piece('factory_w3', 'window', 'w3', 'factory', meta=dict(fits='w3'))(steel_window); piece('win_church_w2', 'window', 'w2', 'round', 'church', meta=dict(fits='w2', arch='round'))(church_window)
def broken(p, code='w4'):
    """Sash with the glass knocked out: shards left in the frame, one half boarded."""
    sash_window(p, code); 
    for n in ('window_top', 'window_low'): p.nodes.pop(n, None)
    w, h = WIN[code]; q = p.r
    for z0, z1, y in ((.11, h * .5, .064), (h * .52, h - .09, .031)):
        for sx in (-1, 1):
            for sz in (0, 1): cx, cz = sx * (w / 2 - .092), (z1 if sz else z0); a, b = q.uniform(.06, .22, 2); p.poly([(cx, y, cz), (cx - sx * a, y, cz), (cx - sx * a * .4, y, cz + (-1 if sz else 1) * b * .5), (cx, y, cz + (-1 if sz else 1) * b)], 'glass'); p.poly([(cx, y, cz), (cx - sx * a, y, cz), (cx - sx * a * .4, y, cz + (-1 if sz else 1) * b * .5), (cx, y, cz + (-1 if sz else 1) * b)][::-1], 'glass')
def boarded(p, code='w4'):
    w, h = WIN[code]; q = p.r; z = .05
    while z < h - .1: b = q.uniform(.12, .22); p.boxes([[q.normal(0, .02), -.012, z + b / 2]], [[w + q.uniform(-.02, .1), .022, b]], 'rawwood', .002, grain=0, R=roty(q.normal(0, 1.8))[None]); p.bolts([(s * (w / 2 - .05), -.024, z + b * f) for s in (-1, 1) for f in (.3, .7)], 'iron', .005, .002); z += b + q.uniform(.008, .07)
for c in ('w1', 'w4'): piece(f'win_{c}_broken', 'window', 'ruin', meta=dict(fits=c), code=c)(broken)
for c in ('w1', 'w2', 'w4', 'd1'): piece('boarded_door' if c == 'd1' else f'boards_{c}', 'window', 'ruin', meta=dict(fits=c), notes='Nailed over the opening', code=c)(boarded)
def shutters(p, code='w4'):
    w, h = WIN[code]
    for s in (-1, 1):
        cx = s * (w / 2 + .11 + w / 4 + .005); a, b = cx - w / 4, cx + w / 4; r = frame(p, a, b, 0, h, -.036, -.006, .05, 'door_paint', bot=.09, moul=0); n = int((h - .2) / .038); z = np.linspace(r[2] + .015, r[3] - .015, n); p.boxes(np.c_[np.full(n, cx), np.full(n, -.021), z], [[r[1] - r[0] + .01, .034, .007]], 'door_paint', .001, grain=0, R=np.tile(rotx(38), (n, 1, 1))); p.box(r[0], r[1], -.035, -.007, h / 2 - .03, h / 2 + .03, 'door_paint', .002, grain=0)
        for zz in (.25, h - .25): p.box(cx - s * w / 4 - .02 * 1, cx - s * w / 4 + .02, -.044, -.036, zz - .025, zz + .025, 'iron', .001)
piece('shutters_w4', 'window', 'house', meta=dict(fits='w4'), notes='Louvred shutters, same socket as the window')(shutters); piece('shutters_w1', 'window', meta=dict(fits='w1'), code='w1')(shutters)
# ------------------------------------------------------------------ blinds, curtains
def dress(p, code, kind):
    """Hangs behind a window. y=0 is just inside the sashes."""
    w, h = WIN[code]; x = w / 2 - .03; q = p.r; T = M['curtain']['tile']
    def cloth(x0, x1, z0, z1, folds, amp, slot, gather=0., y=.0):
        u = np.linspace(0, 1, max(12, folds * 10)); v = np.linspace(0, 1, 26); U, Vv = np.meshgrid(u, v, indexing='ij'); ph = q.random() * 6; wd = 1 - gather * np.exp(-((Vv - .42) / .16) ** 2); side = 1 if x1 < 0 or x0 + x1 < 0 else -1; X = (x0 + (x1 - x0) * U * wd) if side > 0 else (x1 - (x1 - x0) * (1 - U) * wd); Y = y + amp * (.6 + .4 * (1 - Vv)) * np.sin(U * folds * 6.283 + ph + .7 * np.sin(Vv * 3)); Z = z0 + (z1 - z0) * Vv; p.grid(np.stack([X, Y, Z], -1), slot, uv=np.stack([U * (x1 - x0) * 1.6 / T, Z / T], -1), back=False)
    if kind[:5] == 'shade': drop = dict(shade_half=.45, shade_low=.82, shade_high=.18)[kind]; z = h - drop * h; cloth(-x, x, z, h - .02, 1, .0015, 'shade'); p.box(-x, x, -.004, .004, z - .012, z + .012, 'darkwood', .003); p.tube([(-x, .012, h - .03), (x, .012, h - .03)], .016, 'shade', 10); p.tube([(0, 0, z), (0, 0, z - .13)], .0015, 'rope', 5); p.dome(0, 0, z - .14, .009, 'porcelain', 10, full=True)
    if kind == 'lace': cloth(-x, 0, .03, h * .98, 5, .018, 'curtain', y=.02); cloth(0, x, .03, h * .98, 5, .018, 'curtain', y=.02); p.tube([(-x, .02, h - .03), (x, .02, h - .03)], .007, 'brass', 8)
    if kind == 'drapes': cloth(-x, -x * .35, .02, h - .03, 4, .03, 'curtain', .55, .03); cloth(x * .35, x, .02, h - .03, 4, .03, 'curtain', .55, .03); p.tube([(-x, .03, h - .03), (x, .03, h - .03)], .011, 'darkwood', 10)
    if kind == 'cafe': cloth(-x, x, .05, h * .52, 9, .014, 'curtain'); p.tube([(-x, 0, h * .52), (x, 0, h * .52)], .006, 'brass', 8)
    if kind == 'venetian':
        n = int((h * .8) / .042); z = h - .05 - np.arange(n) * .042; p.boxes(np.c_[np.zeros(n), np.full(n, .02), z], [[2 * x, .05, .003]], 'trim', .001, grain=0, R=np.tile(rotx(32), (n, 1, 1))); p.box(-x, x, -.005, .045, h - .04, h, 'trim', .003); [p.box(s * x * .6 - .012, s * x * .6 + .012, -.007, -.005, z[-1], h - .04, 'canvas_b', .0005) for s in (-1, 1)]
for c in ('w1', 'w2', 'w4'):
    for k in ('shade_half', 'shade_low', 'shade_high', 'lace', 'drapes', 'cafe', 'venetian'): piece(f'dress_{c}_{k}', 'dress', c, meta=dict(fits=c), code=c, kind=k)(dress)
# ------------------------------------------------------------------ doors
def leaf(p, x0, x1, z0, z1, kind, slot='door_paint', t=.045, y=0.):
    """Door leaf with its outer face at y."""
    w = x1 - x0; a, b, y1 = x0, x1, y + t; st = .11 if w > .6 else .085
    def panel(xa, xb, za, zb, raised=True):
        p.box(xa - .003, xb + .003, y + .014, y1 - .014, za - .003, zb + .003, slot, .001, grain=2 if zb - za > xb - xa else 0)
        p.sweep([(xa, y + .014, za), (xa, y + .014, zb), (xb, y + .014, zb), (xb, y + .014, za)], [(0, 0), (0, .013), (-.004, .013), (-.012, .004), (-.016, 0)], slot, closed=True, up=UPY)
        if raised and min(xb - xa, zb - za) > .12: p.boxes([[(xa + xb) / 2, y + .014, (za + zb) / 2]], [[xb - xa - .07, .016, zb - za - .07]], slot, .007, grain=2 if zb - za > xb - xa else 0)
    def stiles(rails, muls=()):
        p.box(a, a + st, y, y1, z0, z1, slot, .003, grain=2); p.box(b - st, b, y, y1, z0, z1, slot, .003, grain=2)
        for u, v in rails: p.box(a + st - .001, b - st + .001, y + .0005, y1 - .0005, u, v, slot, .003, grain=0)
        for x, u, v in muls: p.box(x - .05, x + .05, y + .0005, y1 - .0005, u, v, slot, .003, grain=2)
    m = (a + b) / 2; H = z1 - z0; L, R = a + st, b - st
    if kind == 'four': r = [(z0, z0 + .22), (z0 + .82, z0 + .98), (z1 - .12, z1)]; stiles(r, [(m, z0 + .22, z0 + .82), (m, z0 + .98, z1 - .12)]); [panel(xa, xb, u, v) for xa, xb in ((L, m - .05), (m + .05, R)) for u, v in ((z0 + .22, z0 + .82), (z0 + .98, z1 - .12))]
    elif kind == 'five':
        z = np.linspace(z0 + .20, z1 - .10, 6); r = [(z0, z0 + .20)] + [(q - .045, q + .045) for q in z[1:-1]] + [(z1 - .10, z1)]; stiles(r); [panel(L, R, z[i] + (.045 if i else 0), z[i + 1] - (.045 if i < 4 else 0)) for i in range(5)]
    elif kind in ('half', 'office'): g = z0 + .95; stiles([(z0, z0 + .24), (g - .1, g + .02), (z1 - .12, z1)], [(m, z0 + .24, g - .1)] if kind == 'half' else []); ([panel(xa, xb, z0 + .24, g - .1) for xa, xb in ((L, m - .05), (m + .05, R))] if kind == 'half' else panel(L, R, z0 + .24, g - .1)); lights(p, (L, R, g + .02, z1 - .12), y + t / 2, 1, 1, slot, node=None, glass='glass' if kind == 'half' else 'glass_prism')
    elif kind == 'shop': stiles([(z0, z0 + .30), (z1 - .13, z1)]); lights(p, (L, R, z0 + .30, z1 - .13), y + t / 2, 1, 1, slot); p.box(a + .02, b - .02, y - .002, y, z0 + .02, z0 + .24, 'brass', .0005); p.tube([(L - .03, y - .05, z0 + .95), (L + .5 * (R - L), y - .06, z0 + 1.0), (R + .03, y - .05, z0 + .95)], .012, 'brass', 10)
    elif kind == 'bronze':
        z = np.linspace(z0 + .24, z1 - .1, 4); stiles([(z0, z0 + .24)] + [(q - .04, q + .04) for q in z[1:-1]] + [(z1 - .1, z1)]); [panel(L, R, z[i] + (.04 if i else 0), z[i + 1] - (.04 if i < 2 else 0)) for i in range(3)]
        for i in range(3): (p.at(m, y + .008, (z[i] + z[i + 1]) / 2, R=rotx(90)).lathe([(.075, 0), (.075, .012), (.06, .02), (.05, .012), (.03, .012), (.022, .026), (.001, .03)], slot) or p.stack.pop())
        [p.bolts([(xx, y - .001, zz) for xx in (a + st / 2, b - st / 2) for zz in np.arange(z0 + .08, z1, .16)], slot, .012, .008)]
    elif kind == 'plank':
        n = max(3, round(w / .15)); q = p.r; u = w / n; p.boxes([(a + (i + .5) * u, y + .012, (z0 + z1) / 2) for i in range(n)], [[u - .004, .024, H]], slot, .002, grain=2)
        for zz in (z0 + .25, z1 - .3): p.box(a + .03, b - .03, y + .024, y + .048, zz - .07, zz + .07, slot, .003, grain=0)
        p.bar((a + .08, y + .036, z0 + .34), (b - .08, y + .036, z1 - .38), .023, .12, slot, up=(0, 0, 1)); p.bolts([(a + (i + .5) * u + s * .04, y, zz + r) for i in range(n) for s in (-1, 1) for zz in (z0 + .25, z1 - .3) for r in (-.035, .035)], 'iron', .005, .002)
    elif kind == 'steel': p.box(a, b, y, y1, z0, z1, 'iron', .002); p.bolts([(xx, y, zz) for xx in np.arange(a + .04, b, .14) for zz in (z0 + .04, (z0 + z1) / 2, z1 - .04)] + [(xx, y, zz) for xx in (a + .04, b - .04) for zz in np.arange(z0 + .18, z1 - .1, .16)], 'iron', .010, .006)
    elif kind == 'screen':
        None; s2 = .07; [p.box(q0, q1, y, y + .026, z0, z1, slot, .002, grain=2) for q0, q1 in ((a, a + s2), (b - s2, b))]; [p.box(a + s2, b - s2, y + .0005, y + .0255, u, v, slot, .002, grain=0) for u, v in ((z0, z0 + .16), (z0 + .88, z0 + .95), (z1 - .08, z1))]; zz = np.arange(z0 + .16, z1 - .08, .012); xx = np.arange(a + s2, b - s2, .012); p.boxes(np.c_[np.full(len(zz), m), np.full(len(zz), y + .013), zz], [[w - 2 * s2, .0008, .0008]], 'iron', .0002); p.boxes(np.c_[xx, np.full(len(xx), y + .013), np.full(len(xx), (z0 + z1) / 2)], [[.0008, .0008, H - .24]], 'iron', .0002); p.bar((a + .08, y + .013, z0 + .2), (b - .08, y + .013, z0 + .86), .008, .008, 'iron')
def knob(p, x, y, z, slot='brass', s=1, plate=True):
    if plate: p.box(x - .028, x + .028, y - .004, y, z - .10, z + .09, slot, .003); p.box(x - .004, x + .004, y - .0045, y - .003, z - .07, z - .045, 'dark', .0005)
    p.at(x, y, z, R=rotx(90)).lathe([(.010, 0), (.010, .03), (.016, .036), (.028, .046), (.031, .058), (.025, .07), (.001, .076)], slot, seg=20); p.stack.pop()
def hinges(p, x, y, z0, z1, slot='iron'):
    for z in (z0 + .2, (z0 + z1) / 2, z1 - .2): p.tube([(x, y - .006, z - .05), (x, y - .006, z + .05)], .008, slot, 8)
def door(p, code='d1', kind='four', slot='door_paint', transom=False, screen=False, trim='trim', knobs='brass', lights_=(1, 1)):
    """Frame plus leaves. y=0 outside of the frame. Leaves are nodes door_l / door_r, hinged at their outer edge, opening inwards (positive turn for door_l, negative for door_r)."""
    w, h = WIN[code]; x = w / 2; f = .045; dbl = code != 'd1'; top = h - f
    p.sweep([(-x, 0, 0), (-x, 0, h), (x, 0, h), (x, 0, 0)], [(0, 0), (0, .012), (-.02, .016), (-f, .008), (-f, -.16), (0, -.16)], trim, up=UPY, grime=.2); p.sweep([(-x + f, .078, 0), (-x + f, .078, top), (x - f, .078, top), (x - f, .078, 0)], [(0, 0), (0, 0), (-.014, 0), (-.014, -.03), (0, -.03)], trim, up=UPY)
    p.box(-x + .001, x - .001, -.02, .16, -.01, .02, 'darkwood' if slot != 'bronze' else 'bronze', .005, grain=0, grime=.5); z0 = .024
    if dbl or transom: tz = min(top - .3, 2.2); p.box(-x + f, x - f, .0, .12, tz, tz + .055, trim, .004, grain=0); r = frame(p, -x + f, x - f, tz + .055, top, .03, .065, .035, trim); lights(p, r, .047, 3 if dbl else 2, 1, trim, node='window_transom'); top = tz
    L = [('door_l', -x + f + .003, -.002 if dbl else x - f - .003)] + ([('door_r', .002, x - f - .003)] if dbl else [])
    for n, a, b in L:
        hx = a if n == 'door_l' else b; p.node(n, hx, .03, 0); leaf(p, a, b, z0, top - .003, kind, slot, y=.03); kx = (b if n == 'door_l' else a) + (-.05 if n == 'door_l' else .05)
        if kind not in ('shop', 'plank', 'steel'): knob(p, kx, .03, 1.0, knobs)
        elif kind != 'shop': p.tube([(kx, .03, .92), (kx, -.02, .95), (kx, -.02, 1.09), (kx, .03, 1.12)], .009, 'iron', 8); p.box(kx - .03, kx + .03, .026, .03, .9, 1.15, 'iron', .002)
        hinges(p, hx, .03, z0, top); p.node('body')
    p.socket('step', 0, 0, 0); p.ucx(-x, -x + f, 0, .16, 0, h); p.ucx(x - f, x, 0, .16, 0, h)
D = lambda n, *t, **k: piece(n, 'door', *t, meta=dict(fits=k.get('code', 'd1')), **k)(door)
D('door_d1_four', 'house'); D('door_d1_five', 'house', kind='five'); D('door_d1_half', kind='half'); D('door_d1_office', kind='office', slot='darkwood', trim='darkwood'); D('door_d1_shop', 'shop', kind='shop'); D('door_d1_plank', 'shack', kind='plank', slot='rawwood', trim='rawwood'); D('door_d1_steel', 'alley', kind='steel', trim='iron'); D('door_d1_transom', kind='half', transom=True)
D('door_d2_four', code='d2', kind='four'); D('door_d2_half', code='d2', kind='half'); D('door_d2_shop', 'shop', code='d2', kind='shop'); D('door_d2_oak', code='d2', kind='four', slot='darkwood', trim='darkwood'); D('door_d2_bronze', 'bank', 'courthouse', code='d2', kind='bronze', slot='bronze', trim='bronze'); D('door_d2_plank', 'church', 'barn', code='d2', kind='plank', slot='door_paint')
def screen_door(p): x = WIN['d1'][0] / 2; p.node('door_screen', -x + .01, -.03, 0); leaf(p, -x + .01, x - .01, .02, 2.16, 'screen', 'trim', y=-.03); p.tube([(x - .07, -.03, 1.0), (x - .07, -.065, 1.02), (x - .07, -.065, 1.1), (x - .07, -.03, 1.12)], .006, 'iron', 8)
piece('door_d1_screen', 'door', 'house', meta=dict(fits='d1'), notes='In front of another door, opens outwards')(screen_door)
def garage(p, kind='carriage'):
    w, h = WIN['g1']; x = w / 2; f = .06; p.sweep([(-x, 0, 0), (-x, 0, h), (x, 0, h), (x, 0, 0)], [(0, 0), (0, .02), (-f, .02), (-f, -.14), (0, -.14)], 'trim', up=UPY, grime=.2)
    if kind == 'carriage':
        for n, a, b, s in (('door_l', -x + f, -.004, 1), ('door_r', .004, x - f, -1)):
            hx = a if s > 0 else b; p.node(n, hx, .02, 0); y, z0, z1 = .02, .03, h - f - .01; r = frame(p, a, b, z0, z1, y, y + .045, .12, 'door_paint', bot=.18, moul=0); g = 1.5; p.box(r[0], r[1], y + .0005, y + .0445, g, g + .12, 'door_paint', .003, grain=0); n_ = 6; u = (r[1] - r[0]) / n_; p.boxes([(r[0] + (i + .5) * u, y + .028, (r[2] + g) / 2) for i in range(n_)], [[u - .004, .02, g - r[2]]], 'door_paint', .002, grain=2); L = math.hypot(r[1] - r[0], g - r[2]); p.bar((r[0] + .04 if s > 0 else r[1] - .04, y + .010, r[2] + .02), (r[1] - .04 if s > 0 else r[0] + .04, y + .010, g - .02), .017, .11, 'door_paint'); lights(p, (r[0], r[1], g + .12, r[3]), y + .022, 3, 2, 'door_paint', node=None)
            for z in (.35, h - .4): p.box(min(hx, hx + s * .55), max(hx, hx + s * .55), y - .008, y, z - .025, z + .025, 'iron', .002); p.bolts([(hx + s * d, y - .008, z) for d in (.1, .25, .4, .5)], 'iron', .009, .005)
            if s > 0: p.tube([(b - .06, y, 1.0), (b - .06, y - .05, 1.03), (b - .06, y - .05, 1.15), (b - .06, y, 1.18)], .008, 'iron', 8)
            p.node('body')
    else:                                                                  # one big sliding door on a track
        p.box(-x - .1, x + 1.2, -.10, -.02, h + .10, h + .15, 'iron', .003); p.node('door_slide', 0, -.06, 0); slot = 'rawwood' if kind == 'slide' else 'door_paint'; n_ = 12; u = (2 * x + .1) / n_; q = p.r; p.boxes([(-x - .05 + (i + .5) * u, -.055, (h + .02) / 2 + .02) for i in range(n_)], [[u - .005, .025, h + .02]], slot, .002, grain=2)
        for z in (.18, h / 2, h - .15): p.box(-x - .04, x + .04, -.09, -.067, z - .07, z + .07, slot, .003, grain=0); p.bolts([(-x - .05 + (i + .5) * u, -.09, z) for i in range(n_)], 'iron', .008, .004)
        for a, b in ((.25, h / 2 - .07), (h / 2 + .07, h - .22)): p.bar((-x, -.079, a), (x, -.079, b), .022, .13, slot)
        for xx in (-x * .7, x * .7): p.box(xx - .03, xx + .03, -.098, -.09, h - .3, h + .16, 'iron', .002); p.at(xx, -.045, h + .175, R=rotx(90)).lathe([(.001, -.012), (.05, -.012), (.05, -.006), (.04, 0), (.05, .006), (.05, .012), (.001, .012)], 'iron', seg=20); p.stack.pop()
        p.tube([(x - .2, -.09, 1.0), (x - .2, -.14, 1.03), (x - .2, -.14, 1.2), (x - .2, -.09, 1.23)], .010, 'iron', 8); p.node('body')
piece('door_g1_carriage', 'door', 'garage', meta=dict(fits='g1'))(garage); piece('door_g1_slide', 'door', 'dock', 'barn', meta=dict(fits='g1'), kind='slide')(garage); piece('door_g1_slide_paint', 'door', 'dock', 'barn', meta=dict(fits='g1'), kind='slide_paint')(garage)
# ------------------------------------------------------------------ shopfronts: a whole ground-floor bay
def sf_lines(h): return (.6, 2.75, 3.45, 4.12) if h > 4 else (.6, 2.45, 2.85, 3.36)
def bulkhead(p, x0, x1, z, style, y=0., slot='door_paint'):
    if style == 'tile':
        n = max(1, round((x1 - x0) / .153)); u = (x1 - x0) / n; k = max(1, round((z - .1) / .153)); v = (z - .1) / k; p.boxes([(x0 + (i + .5) * u, y + .006, .1 + (j + .5) * v) for i in range(n) for j in range(k)], [[u - .003, .014, v - .003]], 'porcelain' if style == 'tile' else slot, .002); p.box(x0, x1, y + .002, y + .1, .0, .1, 'marble', .004); p.box(x0, x1, y + .008, y + .1, .1, z, 'mortar', .001)
    else:
        n = max(1, round((x1 - x0) / .75)); u = (x1 - x0) / n; p.box(x0, x1, y - .008, y + .1, 0, .12, slot, .003, grain=0, grime=.5)
        for i in range(n): a = x0 + i * u; r = frame(p, a, a + u, .12, z, y, y + .04, .07, slot); p.box(r[0], r[1], y + .02, y + .05, r[2], r[3], slot, .001, grain=0); p.boxes([[(r[0] + r[1]) / 2, y + .016, (r[2] + r[3]) / 2]], [[r[1] - r[0] - .07, .018, r[3] - r[2] - .07]], slot, .008, grain=0)
    p.mould(x0, x1, [(-.10, 0), (.03, 0), (.035, .006), (.035, .025), (.0, .045), (-.10, .05)], slot if style != 'tile' else 'brass', y=y, z=z - .02, grime=.2)
def band(p, h, slot='metal_trim', w=2.5, sign=True):
    """Signband and storefront cornice above the glass."""
    a, b, c, d = sf_lines(h); x = w / 2; p.box(-x, x, -.02, .29, c, d, 'trim' if sign else slot, .002, grain=0); p.mould(-x, x, [(0, 0), (.03, 0), (.045, .02), (.045, .05), (.02, .07), (0, .07)], slot, z=c, y=-.02)
    k = h - d; p.mould(-x, x, [(0, 0), (.05, 0), (.05, .04), (.09, .06), (.10, .10), (.22, .13), (.26, .17), (.27, k - .05), (.29, k - .03), (.29, k - .015), (0, k)], slot, z=d, y=-.02, grime=.2, ang=25); p.boxes([(-x + (i + .5) * w / 12, -.09, d + .055) for i in range(12)], [[.07, .10, .06]], slot, .004)
    p.box(-x + .014, x - .014, .0, .29, h - .3, h - .002, 'mortar', .001); p.socket('sign', 0, -.02, (c + d) / 2 + .02); p.socket('awning', 0, -.01, c - .01); p.socket('blade', 0, -.02, h)
def display(p, h=G, style='wood', w=2.5, slot='door_paint'):
    a, b, c, d = sf_lines(h); x = w / 2; st = 'wood' if style != 'tile' else 'tile'; bulkhead(p, -x, x, a, st, slot=slot); ms = slot if style != 'tile' else 'brass'; m = .035 if style != 'tile' else .018
    for s in (-1, 1): p.box(s * x - m, s * x + m, -.012, .07, a + .03, c, ms, .004, grain=2); 
    p.box(-x, x, -.012, .08, b, b + .08, ms, .004, grain=0); p.box(-x, x, .0, .08, c - .05, c + .001, ms, .003, grain=0); pane(p, (-x + m, x - m, a + .03, b), .03, 'window_shop', 'glass', 30, .0008); p.sweep([(-x + m, .03, a + .03), (-x + m, .03, b), (x - m, .03, b), (x - m, .03, a + .03)], [(0, .014), (-.012, .006), (-.012, -.006), (0, -.014)], ms, closed=True, up=UPY)
    n = 4 if w > 2 else 2; u = w / n
    for i in range(n):
        r = (-x + i * u + .012, -x + (i + 1) * u - .012, b + .09, c - .055); p.box(-x + i * u - .012, -x + i * u + .012, .015, .055, b + .08, c - .05, ms, .002)
        if style == 'prism':                                              # small prism glass tiles in lead
            k = 5; kz = max(2, round((r[3] - r[2]) / .1)); p.boxes([(r[0] + (q + .5) * (r[1] - r[0]) / k, .035, r[2] + (j + .5) * (r[3] - r[2]) / kz) for q in range(k) for j in range(kz)], [[(r[1] - r[0]) / k - .006, .010, (r[3] - r[2]) / kz - .006]], 'glass_prism', .002); [p.box(r[0], r[1], .031, .040, r[2] + j * (r[3] - r[2]) / kz - .003, r[2] + j * (r[3] - r[2]) / kz + .003, 'iron', .001) for j in range(1, kz)]; [p.box(r[0] + q * (r[1] - r[0]) / k - .003, r[0] + q * (r[1] - r[0]) / k + .003, .031, .040, r[2], r[3], 'iron', .001) for q in range(1, k)]
        else: pane(p, r, .035, f'window_t{i}', 'glass', 6)
    p.box(-x, x, .08, .75, a - .04, a + .01, 'oakfloor', .004, grain=0); p.box(-x, x, .73, .76, .0, a - .04, 'darkwood', .003, grain=0); band(p, h, w=w); p.socket('top', 0, 0, h); p.socket('gold', 0, .028, 1.55); p.socket('goods', 0, .42, a + .01); p.ucx(-x, x, 0, .1, 0, a); p.ucx(-x, x, 0, .29, c, h); p.ucx(-x, x, .0, .06, a, c)
def entry(p, h=G, style='wood', recess=1.1, slot='door_paint'):
    """Recessed shop entrance: splayed show windows, tiled floor, glass door with a transom."""
    a, b, c, d = sf_lines(h); x = 1.25; di = .56; y = recess; ms = slot if style != 'tile' else 'brass'; kind = 'tile' if style == 'tile' else 'wood'
    P = [(-x, 0, 0), (x, 0, 0), (di, y, 0), (-di, y, 0)]; p.poly([(q[0], q[1], .012) for q in P], 'hextile'); p.poly([(-x, 0, .012), (-x, 0, -.02), (x, 0, -.02), (x, 0, .012)], 'marble'); p.poly([(q[0], q[1], c - .02) for q in P][::-1], 'trim', grain=0); n = 16
    for i in range(1, n): t = i / n; hw = x + (di - x) * t; p.box(-hw, hw, y * t - .003, y * t + .003, c - .026, c - .018, 'trim', .002, grain=0)
    L = math.hypot(x - di, y); an = math.degrees(math.atan2(y, x - di))
    for s in (-1, 1):
        with (p.at(-x, 0, 0, an) if s < 0 else p.at(di, y, 0, -an)):
            bulkhead(p, 0, L, a, kind, slot=slot); p.box(0, L, -.0, .06, b, b + .06, ms, .003, grain=0); [p.box(q - .03 if q else 0, q + .03 if q == 0 else L, -.008, .06, a + .03, c - .02, ms, .003, grain=2) for q in (0, L)]; nm = 'window_side_' + 'lr'[s > 0]; pane(p, (.03, L - .03, a + .03, b), .03, nm, 'glass', 16); pane(p, (.03, L - .03, b + .06, c - .02), .03, nm + 't', 'glass', 8); p.box(0, L, .06, .5, a - .04, a + .01, 'oakfloor', .003, grain=0)
        None
    p.box(-di - .05, di + .05, y + .08, y + .16, 2.2 + .3 + .05, c, slot, .003, grain=0); f = .05
    p.sweep([(-di, y, 0), (-di, y, c - .02), (di, y, c - .02), (di, y, 0)], [(0, 0), (0, .01), (-f, .01), (-f, -.1), (0, -.1)], ms if style != 'tile' else 'brass', up=UPY); p.box(-di + f, di - f, y, y + .09, 2.2, 2.26, ms, .003, grain=0); pane(p, (-di + f, di - f, 2.26, c - .06), y + .04, 'window_transom', 'glass', 8); p.node('door_l', -di + f + .004, y + .02, 0); leaf(p, -di + f + .004, di - f - .004, .025, 2.195, 'shop', slot, y=y + .02); hinges(p, -di + f, y + .02, .03, 2.2, 'brass'); p.node('body')
    p.at(0, y * .5, c - .02).lathe([(.05, 0), (.05, -.02), (.02, -.03), (.02, -.05)][::-1], 'brass'); p.stack.pop(); p.dome(0, y * .5, c - .12, .06, 'bulb', 16, full=True); band(p, h); p.socket('top', 0, 0, h); p.socket('door', 0, y, 0); p.socket('lamp', 0, y * .5, c - .12); p.ucx(-x, x, 0, .29, c, h)
    for s in (-1, 1): p.ucx(min(s * x, s * di), max(s * x, s * di), .6, y, 0, c)
def flush_entry(p, h=G, style='wood', slot='door_paint', pair=False):
    """Shop door in the plane of the front with narrow side lights."""
    a, b, c, d = sf_lines(h); x = 1.25; di = .80 if pair else .56; ms = slot; y = .06
    for s in (-1, 1):
        x0, x1 = (-x, -di) if s < 0 else (di, x); bulkhead(p, x0, x1, a, 'wood', slot=slot); pane(p, (x0 + .03, x1 - .03, a + .03, b), .03, 'window_' + 'lr'[s > 0], 'glass', 10); p.box(x0, x1, -.01, .08, b, b + .08, ms, .003, grain=0); pane(p, (x0 + .03, x1 - .03, b + .08, c - .05), .035, 'window_t' + 'lr'[s > 0]); [p.box(q - .03, q + .03, -.012, .08, a + .03 if q in (-x, x) else 0, c, ms, .003, grain=2) for q in (x0, x1)]
    p.box(-x, x, 0, .08, c - .05, c + .001, ms, .003, grain=0); p.box(-di + .03, di - .03, -.005, .10, 2.2, 2.27, ms, .003, grain=0); pane(p, (-di + .03, di - .03, 2.27, c - .05), .035, 'window_transom'); p.box(-di, di, -.04, .29, -.02, .02, 'stone', .006, grime=.4)
    for n, u, v in ([('door_l', -di + .034, di - .034)] if not pair else [('door_l', -di + .034, -.002), ('door_r', .002, di - .034)]): hx = u if n == 'door_l' else v; p.node(n, hx, y, 0); leaf(p, u, v, .025, 2.195, 'shop', slot, y=y); hinges(p, hx, y, .03, 2.2, 'brass'); p.node('body')
    band(p, h); p.socket('top', 0, 0, h); p.socket('door', 0, y, 0); p.socket('lamp', 0, -.1, c - .1); p.ucx(-x, x, 0, .29, c, h); p.ucx(-x, -di, 0, .1, 0, c); p.ucx(di, x, 0, .1, 0, c)
for h, n in ((G, 'shopfront'), (F_, 'shop36')):
    m = lambda op, w=2.5: dict(style='shopfront', hole=op, height=h, width=w)
    for st_ in ('wood', 'prism', 'tile'): piece(f'{n}_win_{st_}', 'shopfront', meta=m('shop'), h=h, style=st_)(display); piece(f'{n}_half_{st_}', 'shopfront', 'half', meta=m('shop', 1.25), h=h, style=st_, w=1.25)(display)
    for st_ in ('wood', 'tile'): piece(f'{n}_recess_{st_}', 'shopfront', 'door', meta=m('d1'), h=h, style=st_, notes='Door stands 1.1 m inside the building line')(entry)
    piece(f'{n}_entry', 'shopfront', 'door', meta=m('d1'), h=h)(flush_entry); piece(f'{n}_entry_pair', 'shopfront', 'door', meta=m('d2'), h=h, pair=True)(flush_entry)
def iron_column(p, h=G):
    """Fluted cast-iron storefront column, covers the joint at the end of a shopfront."""
    a, b, c, d = sf_lines(h); p.box(-.13, .13, -.06, .20, 0, .5, 'metal_trim', .008, grime=.4); p.box(-.10, .10, -.066, -.05, .08, .42, 'metal_trim', .006); p.box(-.11, .11, -.04, .18, .5, c + .1, 'metal_trim', .005)
    for q in np.linspace(-.075, .075, 5): p.tube([(q, -.040, .62), (q, -.040, c - .25)], .009, 'metal_trim', 8)
    p.mould(-.14, .14, [(0, 0), (.02, 0), (.05, .04), (.05, .08), (.03, .10), (0, .10)], 'metal_trim', y=-.04, z=c - .12); p.box(-.13, .13, -.05, .19, c + .1, h, 'metal_trim', .006); p.at(0, -.05, (c + h) / 2, R=rotx(90)).lathe([(.08, 0), (.08, .015), (.05, .025), (.03, .015), (.018, .035), (.001, .04)], 'metal_trim'); p.stack.pop(); p.socket('top', 0, 0, h); p.ucx(-.13, .13, -.06, .2, 0, h)
piece('shopfront_column', 'shopfront', 'filler', h=G)(iron_column); piece('shop36_column', 'shopfront', 'filler', h=F_)(iron_column)
def nook(p, h=F_):
    """For the side window of a corner bay, where a full room would stand in front of the other window: 0.6 m deep, drawn curtain in the dark."""
    p.poly([(-1.2, .6, 0), (1.2, .6, 0), (1.2, .6, h - .25), (-1.2, .6, h - .25)], 'dark'); u = np.linspace(-1.15, 1.15, 90); v = np.linspace(0, 1, 6); U, Vv = np.meshgrid(u, v, indexing='ij'); p.grid(np.stack([U, .52 + .025 * np.sin(U * 34 + .5 * np.sin(U * 5)), .3 + Vv * (h - .75)], -1), 'curtain')
for h, n in ((F_, 'nook'), (H_, 'nook30'), (G, 'nook44')): piece(n, 'room', 'corner', meta=dict(height=h), h=h, notes='Instead of room_* on ONE of the two sides of a corner')(nook)
# ------------------------------------------------------------------ rooms behind windows that nobody enters
def room(p, kind, h=F_, d=2.6):
    """Shallow lit room, one bay wide: the view through a window is real."""
    x = 1.20; y0 = .30; wl = dict(flat='wallpaper', office='plaster', store='plaster')[kind]; id = p.r.random(); q = p.r
    def wallp(P, slot, uvw): u, v = uvw; T = M[slot]['tile']; p.add(P, [[0, 1, 2, 3]], [[(0, 0), (u / T, 0), (u / T, v / T), (0, v / T)]], slot, id=id)
    zc = h - .25; wallp([(-x, d, 0), (x, d, 0), (x, d, zc), (-x, d, zc)], wl, (2.5, zc)); wallp([(-x, y0, 0), (-x, d, 0), (-x, d, zc), (-x, y0, zc)], wl, (d, zc)); wallp([(x, d, 0), (x, y0, 0), (x, y0, zc), (x, d, zc)], wl, (d, zc)); wallp([(-x, y0, 0), (x, y0, 0), (x, d, 0), (-x, d, 0)], 'oakfloor', (2.5, d)); wallp([(-x, d, zc), (x, d, zc), (x, y0, zc), (-x, y0, zc)], 'plaster', (2.5, d))
    p.mould(-x, x, [(0, 0), (.02, 0), (.02, .16), (.01, .18), (0, .18)], 'trim', y=d); p.mould(-x, x, [(0, 0), (.02, 0), (.02, .03), (0, .03)], 'darkwood', y=d, z=2.3)
    p.tube([(0, 1.4, zc), (0, 1.4, zc - .55)], .004, 'dark', 6); p.at(0, 1.4, zc - .62).lathe([(.02, .08), (.03, .06), (.13, .0), (.14, -.02)][::-1], 'porcelain'); p.stack.pop(); p.dome(0, 1.4, zc - .66, .035, 'bulb', 14, full=True)
    if kind == 'flat': p.box(-1.0, -.2, d - .55, d - .05, .0, 1.15, 'darkwood', .01, grain=0); [p.box(-.97, -.23, d - .565, d - .55, z, z + .24, 'darkwood', .008, grain=0) for z in (.12, .40, .68)]; p.box(.35, .95, d - .04, d - .01, 1.35, 1.8, 'darkwood', .008); p.box(.4, .9, d - .045, d - .04, 1.4, 1.75, 'curtain', .002)
    if kind == 'office': [p.box(-1.1 + i * .48, -.65 + i * .48, d - .65, d - .02, 0, 1.32, 'darkwood', .006, grain=2) for i in range(3)]; [p.box(-1.08 + i * .48, -.67 + i * .48, d - .665, d - .65, .06 + j * .32, .35 + j * .32, 'darkwood', .005, grain=0) for i in range(3) for j in range(4)]; p.box(.45, 1.05, d - .04, d - .01, 1.3, 1.9, 'curtain', .004)
    if kind == 'store': 
        for i in range(2):
            for j in range(3): p.box(-1.05 + i * .85 + q.uniform(-.05, .05), -.35 + i * .85, d - .8, d - .1, j * .55, j * .55 + .53, 'rawwood', .008, grain=0)
    p.socket('lamp', 0, 1.4, zc - .66)
for h, n in ((F_, 'room'), (H_, 'room30'), (G, 'room44')):
    for k in ('flat', 'office', 'store'): piece(f'{n}_{k}', 'room', meta=dict(height=h), kind=k, h=h, notes='Place like a wall bay, only where the player cannot enter')(room)
