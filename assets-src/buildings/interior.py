"""Inside skins, ceilings, floors, mouldings. Wall skins are 2.5 m bays: x -1.25..1.25, plaster face y=0 looking to -Y (into the room), stud side +Y."""
from bk import *; from masonry import _bg; from walls import WIN; UPY = A([0, -1., 0])
IH = (3.35, 2.75, 4.15)                                              # clear heights under a 0.25 m floor
def skin(p, h=3.35, wall='plaster', base='wood', hole=None, z0=.8, w=2.5, t=.02):
    """Plaster or panelled skin with baseboard, picture rail and trimmed opening. t .02 on an outside wall, .12 = a partition with two faces."""
    x0, x1 = -w / 2, w / 2; o = None
    if hole: ww, hh = WIN[hole]; o = (-ww / 2, ww / 2, 0 if hole[0] in 'dg' else z0, (0 if hole[0] in 'dg' else z0) + hh)
    dado = {'wood': .20, 'wainscot': 1.05, 'bead': 1.35, 'tile': 1.35, 'none': 0}[base]
    def sheet(a, b, c, d, slot, y=0., back=False):
        if b - a < .003 or d - c < .003: return
        T = M[slot]['tile']; n = max(1, int((d - c) / .35)); zz = np.linspace(c, d, n + 1); X, Z = np.meshgrid([a, b], zz, indexing='ij'); g = np.clip(.5 * np.exp(-Z / .4) + .35 * np.clip((Z - h + .5) / .5, 0, 1), 0, 1); col = np.stack([0 * X + .5, 0 * X + 1, g, 0 * X], -1); P = np.stack([X, 0 * X + y, Z], -1); uv = np.stack([X, Z], -1) / T; p.grid(P if not back else P[::-1], slot, uv=uv, col=col)
    R = [(x0, x1, 0, h)] if not o else [(x0, o[0], 0, h), (o[1], x1, 0, h), (o[0], o[1], o[3], h), (o[0], o[1], 0, o[2])]
    for f in ((0., False),) + (((t, True),) if t > .05 else ()):
        for a, b, c, d in R: sheet(a, b, c, d, wall, f[0], f[1])
    fr = 1 if t < .05 else 2
    def strips(prof, z, slot, y=0., cut=True):
        for s in range(fr):
            with p.at(0, t if s else 0, 0, 180 if s else 0):
                for a, b in ([(x0, x1)] if not o or not cut or z > o[3] + .1 or z + max(q[1] for q in prof) < o[2] - .1 else [(x0, o[0] - .11), (o[1] + .11, x1)]): p.mould(a, b, prof, slot, z=z)
    if base == 'wood': strips([(0, 0), (.022, 0), (.022, .15), (.014, .175), (.010, .19), (0, .20)], 0, 'trim')
    if base == 'wainscot':
        strips([(0, 0), (.028, 0), (.028, .17), (.018, .20), (0, .20)], 0, 'darkwood'); strips([(0, 0), (.02, 0), (.045, .03), (.045, .05), (0, .06)], .98, 'darkwood')
        for s in range(fr):
            with p.at(0, t if s else 0, 0, 180 if s else 0):
                for a, b in ([(x0, x1)] if not o or o[2] > 1.05 else [(x0, o[0] - .11), (o[1] + .11, x1)]):
                    n = max(1, round((b - a) / .5)); u = (b - a) / n; p.box(a, b, -.012, 0, .2, .98, 'darkwood', .001, grain=2)
                    for i in range(n): c = a + i * u; p.boxes([[c + u / 2, -.016, .59]], [[u - .16, .02, .56]], 'darkwood', .009, grain=2); p.sweep([(c + .055, -.012, .285), (c + .055, -.012, .895), (c + u - .055, -.012, .895), (c + u - .055, -.012, .285)], [(0, 0), (0, .010), (-.012, .013), (-.022, .003), (-.022, 0)], 'darkwood', closed=True, up=UPY)
        if o and .3 < o[2] <= 1.05:                                       # panelled apron under the window
            a, b, z1 = o[0] - .11, o[1] + .11, o[2] - .13; p.box(a, b, -.012, 0, .2, z1, 'darkwood', .001, grain=0); p.boxes([[(a + b) / 2, -.016, (.2 + z1) / 2]], [[b - a - .2, .02, z1 - .36]], 'darkwood', .009, grain=0); p.mould(a, b, [(0, 0), (.028, 0), (.028, .17), (.018, .20), (0, .20)], 'darkwood')
    if base in ('bead', 'tile'):
        for s in range(fr):
            with p.at(0, t if s else 0, 0, 180 if s else 0):
                for a, b in ([(x0, x1)] if not o or o[2] > dado else [(x0, o[0] - .11), (o[1] + .11, x1)]):
                    if base == 'bead': n = max(1, round((b - a) / .083)); u = (b - a) / n; p.boxes([(a + (i + .5) * u, -.006, .74) for i in range(n)], [[u - .003, .016, 1.14]], 'trim', .003, grain=2)
                    else:
                        n = round((b - a) / .153); u = (b - a) / n; C = [(a + (i + .5 + .5 * (j % 2)) * u, -.004, .24 + j * .0765) for j in range(14) for i in range(n) if a + (i + 1 + .5 * (j % 2)) * u < b + .01]; p.boxes(C, [[u - .002, .010, .0745]], 'porcelain', .0015); p.boxes([(q, -.004, .24 + j * .0765) for j in range(1, 14, 2) for q in (a + u / 4, b - u / 4)], [[u / 2 - .002, .010, .0745]], 'porcelain', .0015); p.box(a, b, -.002, 0, .2, 1.30, 'mortar', .0005)
        strips([(0, 0), (.022, 0), (.022, .17), (0, .20)], 0, 'trim' if base == 'bead' else 'marble'); strips([(0, 0), (.02, .0), (.034, .02), (.034, .04), (0, .05)], 1.31, 'trim')
    strips([(0, 0), (.012, 0), (.022, .012), (.022, .03), (.008, .042), (0, .042)], h - .48, 'trim' if base != 'wainscot' else 'darkwood'); strips([(0, 0), (.015, 0), (.02, .02), (.05, .05), (.075, .07), (.08, .10), (0, .10)], h - .10, 'trim' if base != 'wainscot' else 'plaster', cut=False)
    if o:                                                                # casing with corner blocks
        sl = 'trim' if base != 'wainscot' else 'darkwood'; bot = 0 if o[2] < .01 else o[2] - .02
        for s in range(fr):
            with p.at(0, t if s else 0, 0, 180 if s else 0):
                for a in (o[0], o[1]): xx = a - .055 if a < 0 else a + .055; p.box(xx - .055, xx + .055, -.022, 0, bot, o[3], sl, .004, grain=2); [p.tube([(xx + q, -.022, bot + .12), (xx + q, -.022, o[3])], .006, sl, 6) for q in (-.022, 0, .022)]; p.box(xx - .062, xx + .062, -.032, 0, o[3], o[3] + .125, sl, .006); p.at(xx, -.032, o[3] + .0625, R=rotx(90)).lathe([(.045, 0), (.045, .006), (.034, .010), (.024, .004), (.012, .010), (.001, .011)], sl, seg=20); p.stack.pop()
                p.box(o[0], o[1], -.022, 0, o[3], o[3] + .11, sl, .004, grain=0); [p.tube([(o[0], -.022, o[3] + .055 + q), (o[1], -.022, o[3] + .055 + q)], .006, sl, 6) for q in (-.022, 0, .022)]
                if o[2] > .01: p.mould(o[0] - .14, o[1] + .14, [(-.02, 0), (.05, 0), (.058, .012), (.05, .025), (-.02, .025)], sl, z=o[2] - .025); p.box(o[0] - .11, o[1] + .11, -.018, 0, o[2] - .13, o[2] - .026, sl, .004, grain=0)
        if t > .05: [p.box(a, b, -.0, t, c, d, sl, .002, grain=2) for a, b, c, d in ((o[0], o[0] + .02, o[2], o[3]), (o[1] - .02, o[1], o[2], o[3]), (o[0], o[1], o[3] - .02, o[3]))]
        elif o[2] > .01: pass
    if t > .05: [_bg(p, q, [[0, 1, 2, 3]], 'rawwood', None) for q in ([(x0, 0, 0), (x0, 0, h), (x0, t, h), (x0, t, 0)], [(x1, 0, 0), (x1, t, 0), (x1, t, h), (x1, 0, h)])]
    p.socket('door' if hole and hole[0] in 'dg' else 'win', 0, .02, o[2]) if o else None
    from walls import _uc, Hole
    p.holes = [Hole((o[0] + o[1]) / 2, o[1] - o[0], o[2], o[3] - o[2])] if o else []; [p.ucx(a, b, 0, max(t, .05), e, f) for a, b, c, d, e, f in _uc(p.holes, w, h)]
for tn, T_ in (('int', .02), ('part', .12)):
    for wl, bs, nm in (('plaster', 'wood', 'plaster'), ('wallpaper', 'wood', 'paper'), ('plaster', 'wainscot', 'wainscot'), ('plaster', 'bead', 'bead'), ('plaster', 'tile', 'tile')):
        for hl in ((None, 'w1', 'w2', 'w4', 'd1', 'd2') if T_ < .05 else (None, 'd1', 'd2')):
            for h, hn in ((3.35, ''), (2.75, '_house'), (4.15, '_g')):
                if hl == 'd2' and h < 3: continue
                if hl == 'w2': continue
                piece(f'{tn}_{nm}_{hl or "wall"}{hn}', 'interior', 'wall' if T_ < .05 else 'partition', nm, meta=dict(finish=nm, hole=hl or 'blank', clear_height=h, thickness=T_), h=h, wall=wl, base=bs, hole=hl, t=T_)(skin)
def tin_ceiling(p, w=2.5, d=2.5, tile=.625):
    """Pressed tin: real relief. Face at z=0 looks down. Origin at the middle."""
    n, m = round(w / tile), round(d / tile); k = 34; t = np.linspace(-.5, .5, k + 1); U, V = np.meshgrid(t, t, indexing='ij'); e = np.maximum(np.abs(U), np.abs(V)) * 2; r = np.hypot(U, V) * 2; a = np.arctan2(V, U)
    Z = .012 * np.exp(-((e - .93) / .035) ** 2) + .008 * np.exp(-((e - .80) / .02) ** 2) - .012 * np.exp(-((r - .52) / .06) ** 2) * (1 + .35 * np.cos(a * 16)) - .016 * np.exp(-(r / .24) ** 2) * (1 + .6 * np.cos(a * 8) * np.clip(r * 5, 0, 1)) + .006 * np.exp(-((r - .30) / .03) ** 2) - .010 * np.exp(-((np.hypot(np.abs(U) - .37, np.abs(V) - .37)) / .055) ** 2)
    Z = np.where(e > .985, .010, Z)
    for i in range(n):
        for j in range(m): x, y = -w / 2 + (i + .5) * tile, -d / 2 + (j + .5) * tile; P = np.stack([x + U * tile, y + V * tile, Z - .012], -1); T = M['tin_ceiling']['tile']; p.grid(P, 'tin_ceiling', uv=np.stack([P[..., 0], P[..., 1]], -1) / T, flip=True, col=np.stack([0 * U + .5, np.clip(.55 + 40 * (.012 - Z), .4, 1), 0 * U + .1, 0 * U], -1))
piece('ceiling_tin', 'interior', 'ceiling')(tin_ceiling); piece('ceiling_tin_h', 'interior', 'ceiling', 'half', w=1.25)(tin_ceiling)
def plaster_ceiling(p, w=2.5, slot='plaster'): X, Y = np.meshgrid(np.linspace(-w / 2, w / 2, 14), np.linspace(-1.25, 1.25, 14), indexing='ij'); p.grid(np.stack([X, Y, .002 * np.sin(X * 2.5) * np.sin(Y * 2.5)], -1), slot, uv=np.stack([X, Y], -1) / 2.5, flip=True, col=np.stack([0 * X + .5, 0 * X + 1, np.clip(.2 + .3 * np.sin(X * 2) * np.sin(Y * 1.6), 0, 1), 0 * X], -1))
piece('ceiling_plaster', 'interior', 'ceiling')(plaster_ceiling); piece('ceiling_plaster_h', 'interior', 'ceiling', 'half', w=1.25)(plaster_ceiling)
piece('ceiling_boards', 'interior', 'ceiling')(lambda p: p.boxes([(-1.25 + (i + .5) * .0833, 0, .008) for i in range(30)], [[.080, 2.5, .016]], 'trim', .003, grain=1))
piece('ceiling_beams', 'interior', 'ceiling', notes='Heavy timber: two 0.2 x 0.3 beams under planks')(lambda p: (p.boxes([(-1.25 + (i + .5) * .1786, 0, .02) for i in range(14)], [[.174, 2.5, .04]], 'rawwood', .004, grain=1), [p.box(-1.25, 1.25, y - .1, y + .1, -.3, 0, 'rawwood', .015, grain=0) for y in (-.625, .625)]))
def coffer(p):
    """Coffered plaster for banks and courts, 2.5 m, 0.35 m deep; beams on the edges (half in each bay)."""
    plaster_ceiling(p)
    for a in (0, 90, 180, 270):
        with p.at(0, 0, 0, a): p.sweep([(-1.25, 1.25, 0), (1.25, 1.25, 0)], [(0, -.35), (-.16, -.35), (-.16, -.28), (-.19, -.25), (-.19, -.17), (-.24, -.12), (-.26, -.06), (-.31, -.03), (-.31, 0), (0, 0)], 'plaster', caps=False)
    p.at(0, 0, 0, R=rotx(180)).lathe([(.30, 0), (.30, .02), (.24, .035), (.20, .015), (.12, .02), (.08, .05), (.001, .07)], 'plaster', seg=28, fn=lambda a, z: 1 + .05 * np.cos(a * 12) * (z > .001)); p.stack.pop()
piece('ceiling_coffer', 'interior', 'ceiling', 'bank')(coffer)
def floor(p, slot='oakfloor', w=2.5, d=2.5):
    """Top at z=0, 0.02 thick."""
    if slot in ('oakfloor', 'rawwood'):
        bw = .0625 if slot == 'oakfloor' else .15625; n = round(w / bw); q = rng('fl' + slot); B = []
        for i in range(n):
            y = -d / 2; c = [-d / 2] + sorted((q.random(1 if q.random() < .7 else 2) - .5) * (d - .6)) + [d / 2]; B += [(-w / 2 + (i + .5) * bw, (u + v) / 2, -.010 + q.normal(0, .0004 if slot == 'oakfloor' else .0012), bw - (.0008 if slot == 'oakfloor' else .004), v - u - .001, .02) for u, v in zip(c, c[1:])]
        B = A(B); p.boxes(B[:, :3], B[:, 3:], slot, .0009 if slot == 'oakfloor' else .002, grain=1, wear=.2); p.poly([(-w / 2, -d / 2, -.008), (w / 2, -d / 2, -.008), (w / 2, d / 2, -.008), (-w / 2, d / 2, -.008)], 'dark')
    else: n = 6; X, Y = np.meshgrid(np.linspace(-w / 2, w / 2, n), np.linspace(-d / 2, d / 2, n), indexing='ij'); p.grid(np.stack([X, Y, 0 * X], -1), slot, uv=np.stack([X, Y], -1) / M[slot]['tile'], col=[.5, 1, .15, 0])
    p.ucx(-w / 2, w / 2, -d / 2, d / 2, -.1, 0)
for s_, n in (('oakfloor', 'oak'), ('rawwood', 'plank'), ('hextile', 'hex'), ('lino', 'lino'), ('marble', 'marble'), ('concrete', 'concrete')): piece(f'floor_{n}', 'interior', 'floor', slot=s_)(floor); piece(f'floor_{n}_h', 'interior', 'floor', 'half', slot=s_, w=1.25)(floor)
def marble_check(p): 
    q = p.r; [p.boxes([(-1.25 + (i + .5) * .4167, -1.25 + (j + .5) * .4167, -.01) for i in range(6) for j in range(6) if (i + j) % 2 == k], [[.415, .415, .02]], sl, .001) for k, sl in ((0, 'marble'), (1, 'marble_black'))]; p.ucx(-1.25, 1.25, -1.25, 1.25, -.1, 0)
mat('marble_black', 'marble', 2., tint_all='2b2c2e', var=.1, rough=.8); piece('floor_marble_check', 'interior', 'floor', 'bank')(marble_check)
def int_column(p, h=4.15): p.lathe([(.2, 0), (.2, .06), (.165, .09), (.17, .12), (.14, .16)] + [(.14 - .02 * t ** 1.6, .16 + (h - .56) * t) for t in np.linspace(0, 1, 9)] + [(.125, h - .38), (.135, h - .36), (.125, h - .34), (.15, h - .22), (.21, h - .10)], 'plaster', seg=30); p.box(-.22, .22, -.22, .22, h - .10, h, 'plaster', .008); p.ucx(-.16, .16, -.16, .16, 0, h)
piece('int_zcolumn', 'interior', 'column', notes='4.15 m')(int_column); piece('int_zcolumn_36', 'interior', 'column', h=3.35)(int_column)
def store_iron(p, h=4.15): p.box(-.15, .15, -.15, .15, 0, .03, 'iron', .005); p.lathe([(.09, .03), (.09, .2), (.07, .24)] + [(.065, .3 + (h - .7) * t) for t in (0, 1)] + [(.08, h - .36), (.07, h - .33), (.13, h - .12), (.15, h - .08)], 'iron', seg=20); p.box(-.16, .16, -.16, .16, h - .08, h, 'iron', .006); p.ucx(-.08, .08, -.08, .08, 0, h)
piece('int_ziron_column', 'interior', 'column')(store_iron)
