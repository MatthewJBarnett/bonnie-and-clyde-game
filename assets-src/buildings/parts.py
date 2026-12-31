"""Roofs, cornices, awnings, fire escapes, porches, stairs, chimneys, roof clutter, wires."""
from masonry import *; from masonry import _bg; from bk import *; from walls import G, F_, H_, P_, WIN, coping
UPY = A([0, -1., 0]); PITCH = 2 / 3
# ------------------------------------------------------------------ flat roofs
def flat_roof(p, w=2.5, d=2.5, kind='a'):
    """Tar and gravel deck. Top at z=0, slab hangs 0.2 m below. Origin at the middle."""
    x, y = w / 2, d / 2; n = 26; X, Y = np.meshgrid(np.linspace(-x, x, n), np.linspace(-y, y, n), indexing='ij'); e = np.clip((1 - np.abs(X / x)) * 4, 0, 1) * np.clip((1 - np.abs(Y / y)) * 4, 0, 1); r = p.r.random(4) * 6; Z = -.012 * e * (.5 + .5 * np.sin(X * 2 + r[0]) * np.sin(Y * 2.3 + r[1])) + .003 * e * np.sin(X * 9 + r[2]) * np.sin(Y * 11); T = M['tar']['tile']; col = np.stack([0 * X + .5, 0 * X + 1, np.clip(.25 + .5 * np.sin(X * 1.7 + r[3]) * e, 0, 1), 0 * X], -1); p.grid(np.stack([X, Y, Z], -1), 'tar', uv=np.stack([X, Y], -1) / T, col=col)
    if kind == 'b':                                                       # mopped patches of new felt
        for _ in range(2): a, b = p.r.uniform(-.6, .6, 2); sx, sy = p.r.uniform(.35, .6, 2); g = np.linspace(-1, 1, 9); U, V = np.meshgrid(g, g, indexing='ij'); p.grid(np.stack([a + U * sx * (1 + .04 * np.sin(V * 5)), b + V * sy * (1 + .05 * np.sin(U * 6)), .006 - .02 * (np.maximum(np.abs(U), np.abs(V)) > .99) + .002 * np.sin(U * 7) * np.sin(V * 5)], -1), 'rubber')
    for yy in (-y + .62, .1): p.box(-x, x, yy - .012, yy + .012, -.004, .0045, 'tar', .002) if kind == 'a' else None
    p.poly([(-x, -y, -.2), (-x, y, -.2), (x, y, -.2), (x, -y, -.2)], 'plaster'); [p.poly(q, 'rawwood') for q in ([(-x, -y, -.2), (x, -y, -.2), (x, -y, 0), (-x, -y, 0)], [(x, y, -.2), (-x, y, -.2), (-x, y, 0), (x, y, 0)], [(x, -y, -.2), (x, y, -.2), (x, y, 0), (x, -y, 0)], [(-x, y, -.2), (-x, -y, -.2), (-x, -y, 0), (-x, y, 0)])]; p.ucx(-x, x, -y, y, -.2, 0)
piece('roof_flat_a', 'roof', 'flat')(flat_roof); piece('roof_flat_b', 'roof', 'flat', kind='b')(flat_roof); piece('roof_flat_h', 'roof', 'flat', 'half', w=1.25)(flat_roof); piece('roof_flat_q', 'roof', 'flat', 'quarter', w=1.25, d=1.25)(flat_roof)
piece('roof_flashing', 'roof', 'flat', notes='Tar cant along the inside of a parapet; wall plane y=0 of the INSIDE face, roof towards -Y')(lambda p: (p.mould(-1.25, 1.25, [(0, 0), (.16, 0), (.15, .012), (.05, .10), (.012, .2), (.012, .30), (0, .31)], 'tar', ang=60), p.box(-1.25, 1.25, -.02, 0, .295, .33, 'galv', .003, grime=.4)))
# ------------------------------------------------------------------ pitched roofs. Origin on the eave line (y=0, z=0); the plane climbs towards +Y.
def pitched(p, kind, run=2.5, w=2.5, pitch=PITCH, clip=None, rake=None):
    """clip 'l'/'r': hip panel, cut along the line that climbs from the lower left/right corner. rake: strip width for gable overhangs."""
    an = math.degrees(math.atan(pitch)); L = run / math.cos(math.radians(an)); x0, x1 = -w / 2, w / 2; q = rng(kind + ('r' if clip is None else 'h')); c = math.cos(math.radians(an))
    def lim(s):                                                          # allowed x range at slope distance s
        y = s * c; return (x0 + max(0, y) * (w / run) if clip == 'l' else x0, x1 - max(0, y) * (w / run) if clip == 'r' else x1)
    p.at(R=rotx(an)); mats = dict(comp='asphalt', green='asphalt_green', cedar='cedar', tin='galv', rust='rusttin', clay='claytile', seam='metal_trim', roll='tar'); m = mats[kind]
    if kind in ('comp', 'green', 'cedar'):
        e = L / round(L / .13); B = []; R = []; t = .005 if kind != 'cedar' else .010; ln = e * 2.2
        for j in range(round(L / e)):
            s = j * e; a, b = lim(s + e * .5); x = x0 - (.0 if kind == 'cedar' else (j % 2) * .125) - (q.random() * .1 if kind == 'cedar' else 0); xs = [x]
            while xs[-1] < x1: xs.append(xs[-1] + (q.uniform(.08, .19) if kind == 'cedar' else .25))
            if kind == 'cedar': xs = [x0 + (v - xs[0]) * w / (xs[-1] - xs[0]) for v in xs]
            for u, v in zip(xs, xs[1:]):
                u2, v2 = max(u, a), min(v, b)
                if v2 - u2 > .015: B.append(((u2 + v2) / 2, s + ln / 2 + q.normal(0, .0025 if kind != 'cedar' else .006), t * .5 + .006, v2 - u2 - (.004 if kind != 'cedar' else .006), ln, t)); R.append(rotx(-math.degrees(math.atan(1.6 * t / e)) * .55 + q.normal(0, .15)) @ rotz(q.normal(0, .15 if kind != 'cedar' else .5)))
        B = A(B); keep = B[:, 1] + ln / 2 > L; B[keep, 4] -= (B[keep, 1] + ln / 2 - L); B[keep, 1] = L - B[keep, 4] / 2; p.boxes(B[:, :3], B[:, 3:], m, .0012 if kind != 'cedar' else .002, grain=1 if kind == 'cedar' else None, R=np.stack(R), grime=np.clip(q.random(len(B)) * .5 - .1, 0, 1))
    if kind in ('tin', 'rust'):
        pt = 2.5 / 33; n = int(w / pt * 8) + 1; X = np.linspace(x0, x1, n); rows = [(0, L * .55), (L * .48, L)] if L > 1.6 else [(0, L)]
        for k, (sa, sb) in enumerate(rows):
            V = np.linspace(0, 1, 9); lo = np.full(n, sa); hi = np.full(n, sb)
            if clip: hi = np.minimum(hi, ((X - x0) if clip == 'l' else (x1 - X)) * run / w / c); lo = np.minimum(lo, hi)
            S = lo[:, None] + (hi - lo)[:, None] * V[None]; Z = .016 + .009 * np.sin(X[:, None] / pt * 6.283) + k * .004 + .003 * np.sin(S * 2.2 + X[:, None]) ; p.grid(np.stack([np.repeat(X[:, None], 9, 1), S, Z], -1), m, back=True, grain=1, col=np.stack([0 * S + q.random(), 0 * S + 1, np.clip(.5 * (S - sa < .1) + 0 * S, 0, 1), 0 * S], -1))
        P = [(x, s, .026) for s in np.arange(.12, L, .6) for x in np.arange(x0 + pt * 1.25, x1, pt * 4)]; P = [q_ for q_ in P if lim(q_[1])[0] + .05 < q_[0] < lim(q_[1])[1] - .05]; p.bolts(P, m, .011, .007, out=(0, 0, 1))
    if kind == 'seam':
        a = [x0 + i * .5 for i in range(int(w / .5) + 1)]
        for i, (u, v) in enumerate(zip(a, a[1:])): sa, sb = 0, L; cu = (lambda x: min(L, ((x - x0) if clip == 'l' else (x1 - x)) * run / w / c)) if clip else (lambda x: L); G_ = A([[(u, 0, .012), (u, cu(u), .012)], [((u + v) / 2, 0, .010), ((u + v) / 2, cu((u + v) / 2), .010)], [(v, 0, .012), (v, cu(v), .012)]]); p.grid(G_, m, col=[q.random(), 1, .15, 0], grain=1); (cu(u) > .1) and p.box(u - .005, u + .005, 0, cu(u), .008, .040, m, .002, grain=1)
    if kind == 'clay':
        e = L / round(L / .36); nx = round(w / .25)
        for j in range(round(L / e)):
            s = j * e
            for i in range(nx):
                xc = x0 + (i + .5) * .25; a, b = lim(s + e / 2)
                if not a <= xc <= b: continue
                for cov in (0, 1):
                    xx = xc + (.125 if cov else 0); r0, r1 = (.082, .068) if cov else (.075, .088); th = np.linspace(0, np.pi, 8); id = q.random(); d = q.normal(0, .004, 2); l = min(e * 1.18, L - s + .02); rows = []
                    for t_ in (0, 1): r = r0 + (r1 - r0) * t_; rows.append(np.stack([xx + d[0] * (1 - t_) + r * np.cos(th) * (1 if cov else 1), np.full(8, s + l * t_ + d[1]), (.052 + r * np.sin(th) if cov else .092 - r * np.sin(th)) + .012 * (1 - t_)], 1))
                    P = np.stack(rows, 1); p.grid(P, m, id=id, flip=bool(cov) is False, grain=1, col=[id, 1 if cov else .55, .2 * q.random(), 0]); Pi = P.copy(); Pi[..., 2] -= .012 * (1 if cov else 1); p.grid(np.stack([P[:, 0], Pi[:, 0]], 1), m, id=id, flip=not cov, col=[id, .8, .3, 0])
        T_ = [(x0, 0, .01), (lim(0)[1], 0, .01)]
    if kind == 'roll':
        for k in range(math.ceil(L / .85)):
            s0, s1 = k * .85, min(L, k * .85 + .92); a, b = lim(s0); a2, b2 = lim(s1); X = np.linspace(0, 1, 12); V = np.linspace(0, 1, 5); P = np.stack([np.stack([(a + (b - a) * X) * (1 - v) + (a2 + (b2 - a2) * X) * v, np.full(12, s0 + (s1 - s0) * v), .006 + .004 * (1 - v) + .002 * np.sin(X * 23 + k) * np.sin(v * 5)], 1) for v in V], 1); p.grid(P, m, id=q.random()); p.box(a, b, s0 - .003, s0 + .004, -.002, .011, m, .001, grime=.4); p.bolts([(x, s0 + .025, .010) for x in np.arange(a + .06, b, .12)], 'galv', .006, .002, out=(0, 0, 1))
    a, b = lim(0); y_ = L; top = [(x0, L), (x1, L)] if not clip else [(x1 if clip == 'l' else x0, L)]; O = [(x0, 0), (x1, 0)] + top[::-1]; p.poly([(u, v, .004) for u, v in O], 'rawwood' if kind != 'clay' else 'tar', grain=0); p.poly([(u, v, -.02) for u, v in O][::-1], 'rawwood', grain=0)
    p.stack.pop()
    if not rake: p.socket('up', 0, run, run * pitch)
    p.ucx(x0, x1, 0, run, -.05, .06) if pitch < .1 else [p.ucx(x0, x1, run * i / 4, run * (i + 1) / 4, run * i / 4 * pitch - .1, run * (i + 1) / 4 * pitch) for i in range(4) if not clip]
def eave(p, kind='open', pitch=PITCH, w=2.5):
    """Overhang below the wall line: y -0.4..0. open = rafter tails, box = closed soffit with gutter."""
    d = .4; z = -d * pitch; an = math.degrees(math.atan(pitch)); L = d / math.cos(math.radians(an))
    if kind == 'open':
        for i in range(4): x = -w / 2 + (i + .5) * w / 4; p.bar((x, .35, .35 * pitch - .09), (x, -d + .03, z + .03 * pitch - .09), .045, .13, 'trim')
        p.at(R=rotx(an)); [p.box(-w / 2, w / 2, -L + i * .16, -L + (i + 1) * .16 - .004, -.022, -.004, 'trim', .002, grain=0) for i in range(3)]; p.stack.pop()
    else: p.box(-w / 2, w / 2, -d, 0, z - .16, z - .135, 'trim', .002, grain=0); p.box(-w / 2, w / 2, -d - .022, -d, z - .17, z + .0, 'trim', .002, grain=0); p.at(R=rotx(an)); p.box(-w / 2, w / 2, -L, 0, -.022, -.004, 'rawwood', .001, grain=0); p.stack.pop(); gutter(p, w, y=-d - .024, z=z - .02)
def gutter(p, w=2.5, y=0., z=0.):
    """Half-round galvanised gutter with straps."""
    t = np.linspace(np.pi, 2 * np.pi, 14); r = .062; X = np.linspace(-w / 2, w / 2, 9); sag = -.006 * np.sin((X / w + .5) * np.pi); P = np.stack([np.stack([X, np.full(9, y - r - .004 + r * math.cos(a)), z - .01 + sag + r * math.sin(a)], 1) for a in t], 1); p.grid(P, 'galv', back=True, col=[.4, 1, .3, 0]); p.tube(np.stack([X, np.full(9, y - 2 * r - .004), z - .008 + sag], 1), .007, 'galv', 8)
    for x in np.arange(-w / 2 + .3, w / 2, .8): p.box(x - .012, x + .012, y - 2 * r - .01, y, z - .008, z - .004, 'galv', .001)
    p.socket('drain', w / 2 - .15, y - r, z - .07)
K = dict(comp='red asphalt shingles', green='green asphalt shingles', cedar='split cedar', tin='corrugated galvanised', rust='corrugated, rusted', clay='mission tile', seam='painted standing seam', roll='tarred roll roofing')
for k, nt in K.items():
    piece(f'roof_{k}', 'roof', 'pitched', k, notes=nt, meta=dict(roof=k, run=2.5, width=2.5, pitch=.6667), kind=k)(pitched); piece(f'roof_{k}_run125', 'roof', 'pitched', k, notes=nt, meta=dict(roof=k, run=1.25, width=2.5, pitch=.6667), kind=k, run=1.25)(pitched); piece(f'roof_{k}_h', 'roof', 'pitched', k, 'half', meta=dict(roof=k, run=2.5, width=1.25, pitch=.6667), kind=k, w=1.25)(pitched); piece(f'roof_{k}_h_run125', 'roof', 'pitched', k, 'half', meta=dict(roof=k, run=1.25, width=1.25, pitch=.6667), kind=k, w=1.25, run=1.25)(pitched)
    for c in 'lr': piece(f'roof_{k}_hip_{c}', 'roof', 'hip', k, meta=dict(roof=k, run=2.5, width=2.5, pitch=.6667, hip=c), notes='Triangle beside a hip. l: hip climbs from the lower left corner', kind=k, clip=c)(pitched); piece(f'roof_{k}_hip_{c}_125', 'roof', 'hip', k, meta=dict(roof=k, run=1.25, width=1.25, pitch=.6667, hip=c), kind=k, clip=c, run=1.25, w=1.25)(pitched)
    for r, q in ((2.5, ''), (1.25, '_run125')): piece(f'roof_{k}_verge{q}', 'roof', 'verge', k, meta=dict(roof=k, run=r, width=.3, pitch=.6667), notes='0.3 m overhang at a gable end; centre it 0.15 m outside the wall', kind=k, w=.3, run=r)(lambda p, kind, w, run: (pitched(p, kind, run, w, rake=1), p.bar((0, -.0, -.09), (0, run, run * PITCH - .09), .3, .02, 'trim')))
for k in ('tin', 'rust', 'roll'): piece(f'roof_{k}_low', 'roof', 'shed', k, meta=dict(roof=k, run=2.5, width=2.5, pitch=.1667), notes='Shed and porch roofs, 2 in 12: rises 0.417 m over 2.5 m', kind=k, pitch=1 / 6)(pitched); piece(f'roof_{k}_low_h', 'roof', 'shed', k, 'half', meta=dict(roof=k, run=2.5, width=1.25, pitch=.1667), kind=k, pitch=1 / 6, w=1.25)(pitched)
for w, h in ((2.5, ''), (1.25, '_h')): piece('eave_open' + h, 'roof', 'eave', w=w, notes='Under the roof edge; origin like the roof panel')(eave); piece('eave_box' + h, 'roof', 'eave', w=w, kind='box')(eave); piece('gutter' + h, 'roof', w=w)(gutter)
def eave_roof(p, kind, w=2.5): d = .4; p.at(0, -d, -d * PITCH); pitched(p, kind, d, w); p.stack.pop(); p.sockets.clear(); p.cols.clear()
for k in K: piece(f'roof_{k}_eave', 'roof', 'eave', k, kind=k, notes='0.4 m strip that carries the covering over the eave')(eave_roof); piece(f'roof_{k}_eave_h', 'roof', 'eave', k, 'half', kind=k, w=1.25)(eave_roof)
def eave_corner(p, kind):
    """Hipped roofs: covering, soffit and fascia over the outer corner. Origin on the corner, rot 0 = front-left."""
    d = .4; z = -d * PITCH; p.at(-d / 2, -d, z); pitched(p, kind, d, d, clip='l'); p.stack.pop(); p.at(0, 0, 0, 270); p.at(d / 2, -d, z); pitched(p, kind, d, d, clip='r'); p.stack.pop(); p.stack.pop(); p.sockets.clear(); p.cols.clear(); p.box(-d, 0, -d, 0, z - .16, z - .135, 'trim', .002, grain=0); p.box(-d - .022, 0, -d - .022, -d, z - .17, z, 'trim', .002, grain=0); p.box(-d - .022, -d, -d - .022, 0, z - .17, z, 'trim', .002, grain=1)
for k in K: piece(f'roof_{k}_eave_corner', 'roof', 'eave', 'hip', k, kind=k)(eave_corner)
def verge_board(p, run=2.5, s=1): p.bar((0, -.4, -.4 * PITCH - .06), (0, run + .05, (run + .05) * PITCH - .06), .024, .17, 'trim')
piece('verge_board', 'roof', 'verge', notes='Barge board, runs from the eave tip over 2.5 m')(verge_board); piece('verge_board_run125', 'roof', 'verge', run=1.25)(verge_board)
def ridge(p, kind, w=2.5, hip=False):
    """Origin on the ridge line."""
    sl = {'comp': 'asphalt', 'green': 'asphalt_green', 'cedar': 'cedar', 'roll': 'tar', 'tin': 'galv', 'rust': 'rusttin', 'seam': 'metal_trim', 'clay': 'claytile'}[kind]; an = 33.69 if not hip else 24.; L = w if not hip else math.sqrt(2.5 ** 2 * 2 + (2.5 * PITCH) ** 2); q = p.r
    if hip: tilt = math.degrees(math.atan2(2.5 * PITCH, 2.5 * math.sqrt(2))); R = rotz(45) @ roty(-tilt); p.at(-1.25, 0, 0, R=R); x0 = 0
    else: p.at(0, 0, 0); x0 = -w / 2
    if kind == 'clay':
        n = round(L / .33); e = L / n
        for i in range(n): th = np.linspace(0, np.pi, 11); id = q.random(); P = np.stack([np.stack([np.full(11, x0 + i * e + t * e * 1.15), r * np.cos(th), r * np.sin(th) * .8 + z], 1) for t, r, z in ((0, .125, .055), (1, .105, .035))], 1); p.grid(P, sl, id=id, back=True, grain=1); p.grid(np.stack([P[:, 0], P[:, 0] - A([0, 0, .015])], 1), sl, id=id, back=True)
        p.box(x0, x0 + L, -.10, .10, .0, .05, 'mortar', .01)
    elif kind in ('comp', 'green', 'cedar'):
        n = round(L / .13); e = L / n
        for s in (-1, 1): p.boxes([(x0 + (i + .5) * e, s * .062, .013 - .062 * math.tan(math.radians(an)) + (.002 * i % .004)) for i in range(n)], [[e * 1.7, .125, .005 if kind != 'cedar' else .012]], sl, .001, R=np.stack([rotx(-s * an) @ roty(1.1) for i in range(n)]), grain=None if kind != 'cedar' else 0)
    else:
        X = np.linspace(x0, x0 + L, 9); pr = [(-.16, -.16 * math.tan(math.radians(an)) + .035), (-.02, .035), (-.012, .05), (.012, .05), (.02, .035), (.16, -.16 * math.tan(math.radians(an)) + .035)]; p.grid(np.stack([np.stack([X, np.full(9, a), np.full(9, b)], 1) for a, b in pr[::1]], 1), sl, col=[.5, 1, .2, 0], back=True)
    p.stack.pop()
for k in K: piece(f'ridge_{k}', 'roof', 'ridge', k, kind=k)(ridge); piece(f'ridge_{k}_h', 'roof', 'ridge', k, 'half', kind=k, w=1.25)(ridge); piece(f'hipcap_{k}', 'roof', 'hip', k, kind=k, hip=True, notes='Cap for roof_*_hip_l; origin like that panel. For hip_r rotate -90 about its lower right corner')(ridge)
def ceiling_joists(p, w=2.5): [p.box(x - .025, x + .025, -1.25, 1.25, -.2, 0, 'rawwood', .003, grain=1) for x in np.arange(-w / 2 + .3125, w / 2, .625)]; p.boxes([(0, -1.25 + (i + .5) * .156, .0125) for i in range(16)], [[w, .152, .025]], 'rawwood', .002, grain=0)
piece('joists_open', 'ceiling', 'shed', notes='Open joists with boards on top; hangs below z=0')(ceiling_joists)
# ------------------------------------------------------------------ cornices of pressed metal
def bracket(p, x, h, out, slot='metal_trim', w=.11, y=0.):
    """Scrolled console: outline in the y-z plane, z from -h to 0."""
    t = np.linspace(0, 1, 26); pts = [(0, 0), (-out, 0), (-out, -.045)] + [(-out * (1 - s) ** .8 * (.86 + .14 * math.cos(s * 9)) - .025, -.045 - (h - .045) * s) for s in t[1:]] + [(0, -h)]; O = A(pts)
    for s in (-1, 1):
        P = np.c_[np.full(len(O), x + s * w / 2), y + O[:, 0], O[:, 1]]; p._cap(P, A([s, 0, 0]), slot, A([.5, 1, .1, 0])); p.at(x + s * (w / 2 + .001), y - out * .62, -.13, R=roty(90 * s)).lathe([(.055, 0), (.055, .006), (.045, .012), (.03, .004), (.02, .012), (.001, .014)], slot, seg=18); p.stack.pop()
    p.grid(np.stack([np.c_[np.full(len(O), x + s * w / 2), y + O[:, 0], O[:, 1]] for s in (-1, 1)], 1), slot, flip=False, col=[.5, 1, .15, 0]); p.box(x - w / 2 - .015, x + w / 2 + .015, y - out - .02, y, -.03, .012, slot, .004)
CORN = dict(grand=(1.2, [(0, 0), (.05, 0), (.05, .04), (.09, .07), (.09, .11), (.05, .13), (.05, .42), (.08, .45), (.08, .50), (.14, .55), (.14, .64), (.17, .66), (.62, .70), (.62, .73), (.65, .76), (.65, .90), (.67, .92), (.70, 1.0), (.76, 1.08), (.79, 1.12), (.79, 1.17), (.0, 1.2)]), bracket=(1.0, [(0, 0), (.04, 0), (.06, .03), (.06, .07), (.03, .09), (.03, .55), (.06, .58), (.06, .62), (.40, .66), (.40, .78), (.43, .80), (.46, .87), (.50, .92), (.50, .96), (0, 1.0)]), small=(.6, [(0, 0), (.03, 0), (.05, .03), (.05, .06), (.02, .08), (.02, .24), (.05, .28), (.05, .34), (.09, .36), (.24, .39), (.24, .47), (.28, .52), (.30, .55), (.30, .58), (0, .6)]))
def cornice(p, style, w=2.5, end=None):
    h, prof = CORN[style]; x = w / 2; sl = 'metal_trim'
    if end == 'corner': pr = A(prof); p.sweep([(0, .004, 0), (0, 0, 0), (.004, 0, 0)], np.c_[-pr[:, 0], pr[:, 1]], sl, caps=True, ang=25, grime=.15); (style == 'bracket') and None; return
    p.mould(-x, x, prof, sl, caps=True, ang=25, grime=.15)
    if style == 'grand':
        n = round(w / .4167); p.boxes([(-x + (i + .5) * w / n, -.38, .665) for i in range(n)], [[.17, .44, .11]], sl, .015); p.boxes([(-x + (i + .5) * w / n, -.60, .625) for i in range(n)], [[.17, .05, .05]], sl, .01); m = round(w / .104); p.boxes([(-x + (i + .5) * w / m, -.105, .59) for i in range(m)], [[.055, .08, .075]], sl, .003); k = max(1, round(w / 1.25))
        for i in range(k): c = -x + (i + .5) * w / k; swag(p, c, -.055, .28, .8, sl)
    if style == 'bracket':
        n = round(w / .625)
        for i in range(n): c = -x + (i + .5) * w / n; p.at(0, 0, .66); bracket(p, c, .56, .34, sl); p.stack.pop()
        for i in range(n): c = -x + i * w / n; a, b = c + .14, c + w / n - .14; a, b = -x + (i + .5) * w / n + .085, -x + (i + 1.5) * w / n - .085; (i < n - 1) and [p.box(a, b, -.045, -.02, .17, .47, sl, .012), p.box(a + .05, b - .05, -.058, -.04, .22, .42, sl, .012)]
        for s in (-1, 1): a, b = sorted((s * x, s * (x - .3125 + .085))); p.box(a, b, -.045, -.02, .17, .47, sl, .004)
    if style == 'small': m = round(w / .1042); p.boxes([(-x + (i + .5) * w / m, -.085, .31) for i in range(m)], [[.052, .08, .065]], sl, .003); n = round(w / .3125); [p.at(-x + (i + .5) * w / n, -.02, .16, R=rotx(90)).lathe([(.05, 0), (.05, .01), (.035, .018), (.02, .010), (.012, .024), (.001, .026)], sl, seg=16) or p.stack.pop() for i in range(n)]
    p.socket('top', 0, 0, h)
def swag(p, x, y, z, w, slot):
    """Garland between two rosettes."""
    t = np.linspace(-1, 1, 15); P = np.stack([x + t * w * .36, np.full(15, y - .02), z + .06 - .11 * (1 - t ** 2)], 1); p.tube(P, .018 + .020 * (1 - np.abs(t)), slot, 10)
    for s in (-1, 1): p.at(x + s * w * .38, y, z + .07, R=rotx(90)).lathe([(.06, 0), (.06, .014), (.045, .03), (.03, .016), (.018, .036), (.001, .04)], slot, seg=18); p.stack.pop(); p.tube([(x + s * w * .38, y - .012, z + .02), (x + s * w * .385, y - .02, z - .07), (x + s * w * .38, y - .010, z - .12)], [.014, .02, .004], slot, 8)
for st in CORN:
    piece(f'cornice_{st}', 'cornice', meta=dict(style=st, height=CORN[st][0], projection=max(a for a, _ in CORN[st][1])), notes='Hangs on the face of the parapet; its top belongs at the top of the parapet', style=st)(cornice); piece(f'zcornice_{st}_h', 'cornice', 'half', style=st, w=1.25)(cornice); piece(f'zcornice_{st}_corner', 'cornice', 'corner', style=st, end='corner', notes='Outer mitre, origin on the building corner, rot 0 = front-left')(cornice)
def cornice_end(p, style):
    """Closes a cornice against a lower neighbour: a big console."""
    h, prof = CORN[style]; o = max(a for a, _ in prof); p.at(0, 0, h - .03); bracket(p, 0, h * .98, o + .02, w=.16); p.stack.pop(); p.box(-.10, .10, -o - .05, .02, h - .04, h + .05, 'metal_trim', .006); p.dome(0, -o * .5, h + .05, .07, 'metal_trim', 20); p.lathe([(.03, 0), (.03, .05), (.055, .08), (.05, .13), (.01, .17), (.001, .175)], 'metal_trim', 0, -o * .5, h + .11, 16)
for st in CORN: piece(f'zcornice_{st}_end', 'cornice', 'end', style=st, notes='Centre it on the free end of the run')(cornice_end)
def pediment(p):
    """Raised metal gable for the middle of a front, 2.5 m wide, stands on a cornice."""
    s = 'metal_trim'; p.box(-1.1, 1.1, -.1, .15, 0, .16, s, .006); p.poly([(-1.05, -.04, .16), (1.05, -.04, .16), (0, -.04, .9)], s); p.poly([(1.05, .1, .16), (-1.05, .1, .16), (0, .1, .9)], s); prof = [(0, 0), (0, .14), (.03, .18), (.03, .24), (.09, .28), (.12, .28), (.12, 0)]; p.sweep([(-1.2, -.0, .16), (0, 0, 1.0), (1.2, 0, .16)], prof, s, up=UPY); p.box(-1.2, 1.2, -.22, 0, .14, .19, s, .004); from trims import letters; letters(p, '1911', 0, -.042, .30, .22, s, .02); p.lathe([(.05, 0), (.05, .06), (.09, .12), (.08, .2), (.02, .28), (.012, .45), (.001, .5)], s, 0, -.03, 1.04, 18)
piece('pediment_metal', 'cornice', 'hero')(pediment)
# ------------------------------------------------------------------ awnings and canopies
def awning(p, w=2.5, out=1.35, drop=.95, stripes=True, torn=False, slot='canvas'):
    """Canvas on an iron frame. Origin at the hanging rail; hangs down and out (-Y)."""
    n = round(w / (2.5 / 12)); u = w / n; q = p.r; sag = lambda t: -.05 * np.sin(np.pi * t)
    for i in range(n):
        m = slot if (i % 2 == 0 or not stripes) else 'canvas_b'; xs = np.linspace(0, 1, 5); t = np.linspace(0, 1, 14); X = -w / 2 + (i + xs) * u; Xg, Tt = np.meshgrid(X, t, indexing='ij'); rip = .008 * np.sin((Xg + w / 2) / w * 6.283 * 3) * np.sin(np.pi * Tt); L = math.hypot(out, drop); uv = np.stack([Xg, Tt * L], -1) / M[m]['tile']
        if torn and i in (3, 4, 8): Tt = Tt * (.55 + .1 * np.sin(Xg * 40)); rip = rip - .10 * Tt ** 3
        p.grid(np.stack([Xg, -.03 - out * Tt, -drop * Tt + sag(Tt) + rip], -1), m, uv=uv, back=True, flip=True, col=[.5, 1, .1, 0])
        if torn and i in (3, 4, 8): continue
        v = np.linspace(0, 1, 6); Xg, V = np.meshgrid(X, v, indexing='ij'); d = .15 + .07 * np.sin(np.pi * (Xg + w / 2 - i * u) / u); p.grid(np.stack([Xg, -.03 - out - .012 * np.sin(V * 2 + Xg * 5), -drop - V * d], -1), m, back=True, flip=True, col=[.5, 1, .3, 0])
    p.tube([(-w / 2, -.03, 0), (w / 2, -.03, 0)], .014, 'iron', 8); p.tube([(-w / 2, -.03 - out, -drop - .012), (w / 2, -.03 - out, -drop - .012)], .014, 'iron', 8)
    for x in (-w / 2 + .03, w / 2 - .03): p.tube([(x, 0, -drop - .02), (x, -out, -drop - .02)], .012, 'iron', 8); p.tube([(x, -.02, -.01), (x, -.03 - out, -drop - .03)], .010, 'iron', 6); p.box(x - .03, x + .03, -.012, 0, -drop - .06, -drop + .03, 'iron', .002)
def awning_side(p, out=1.35, drop=.95): t = np.linspace(0, 1, 8); P = np.stack([np.stack([np.full(8, .0) + .01 * np.sin(t * 3), -.03 - out * t, -drop * t - .05 * np.sin(np.pi * t)], 1), np.stack([np.full(8, 0.), -.03 - out * t, np.full(8, -drop - .16)], 1)], 1); P = np.stack([P[:, 0] + (P[:, 1] - P[:, 0]) * k for k in np.linspace(0, 1, 6)], 1); p.grid(P, 'canvas', back=True)
def awning_rolled(p, w=2.5): p.tube([(-w / 2, -.11, -.05), (0, -.115, -.06), (w / 2, -.11, -.05)], .055, 'canvas', 14); p.box(-w / 2, w / 2, -.17, 0, .0, .02, 'trim', .004, grain=0); [p.tube([(x, -.02, -.01), (x, -.10, -.6), (x, -.03, -.95)], .010, 'iron', 6) for x in (-w / 2 + .03, w / 2 - .03)]; [p.box(x - .008, x + .008, -.17, -.05, -.112, -.10, 'canvas_b', .002) for x in (-.7, 0, .7)]
piece('awning_stripe', 'awning', notes='Slot canvas takes the tint, canvas_b stays cream')(awning); piece('awning_plain', 'awning', stripes=False)(awning); piece('awning_torn', 'awning', 'ruin', torn=True)(awning); piece('awning_stripe_h', 'awning', 'half', w=1.25)(awning); piece('awning_zrolled', 'awning')(awning_rolled); piece('awning_zside', 'awning', notes='Triangular end cheek')(awning_side)
def canopy(p, w=2.5, out=2.0):
    """Flat pressed-metal canopy hung on rods over the pavement."""
    x = w / 2; p.box(-x, x, -out, 0, -.04, .0, 'tar', .004); p.sweep([(-x, -out, -.26), (x, -out, -.26)], [(-0.0, 0), (.03, 0), (.03, .30), (-.03, .30), (-.05, .27), (-.05, .22), (-.02, .19), (-.02, .06), (-.05, .03), (-.05, 0)], 'metal_trim', ang=25); n = 6; p.box(-x, x, -out, -.01, -.24, -.225, 'tin_ceiling', .002)
    for i in range(6):
        for j in range(5): p.boxes([[-x + (i + .5) * w / 6, -out + (j + .5) * out / 5, -.244]], [[w / 6 - .05, out / 5 - .05, .02]], 'tin_ceiling', .008)
    for s in (-1, 1): p.tube([(s * (x - .2), -out + .15, 0), (s * (x - .2), -.02, 1.35)], .013, 'iron', 8); p.box(s * (x - .2) - .08, s * (x - .2) + .08, -.03, 0, 1.25, 1.45, 'iron', .006)
    [p.dome(xx, -out * .5, -.25, .05, 'bulb', 12, full=True) for xx in (-.6, .6)]; p.socket('lamp', 0, -out / 2, -.3); p.ucx(-x, x, -out, 0, -.26, 0)
piece('canopy_metal', 'awning', 'canopy')(canopy); piece('canopy_metal_h', 'awning', 'canopy', w=1.25)(canopy)
# ------------------------------------------------------------------ porches (2.5 m deep), posts, rails, steps
def deck(p, w=2.5, d=2.5, slot='rawwood'):
    n = round(w / .125); q = p.r; p.boxes(np.c_[-w / 2 + (np.arange(n) + .5) * w / n, -d / 2 + q.normal(0, .004, n), -.0125 + q.normal(0, .001, n)], [[w / n - .004, d + .02, .025]], slot, .003, grain=1, R=np.stack([roty(a) for a in q.normal(0, .5, n)]), grime=q.random(n) * .5, wear=.3)
    for y in (-d + .05, -d / 2, -.05): p.box(-w / 2, w / 2, y - .025, y + .025, -.19, -.026, slot, .003, grain=0)
    p.box(-w / 2, w / 2, -d - .012, -d + .012, -.2, -.026, 'trim' if slot != 'rawwood' else slot, .003, grain=0); p.ucx(-w / 2, w / 2, -d, 0, -.2, 0); p.socket('steps', 0, -d, 0)
piece('porch_deck', 'porch', notes='Origin at the wall, floor at z=0, extends 2.5 m to -Y')(deck); piece('porch_deck_h', 'porch', 'half', w=1.25)(deck); piece('porch_deck_painted', 'porch', slot='siding')(deck)
def post(p, h=2.6, kind='turned', slot='trim'):
    if kind == 'turned': s = .055; p.box(-s, s, -s, s, 0, .85, slot, .006, grain=2); p.lathe([(.05, .85), (.052, .88), (.036, .90), (.05, .93), (.053, 1.0), (.046, 1.35), (.040, 1.75), (.034, 1.95), (.05, 1.98), (.05, 2.01), (.036, 2.03), (.05, 2.06), (.055, 2.08)], slot, seg=22); p.box(-s, s, -s, s, 2.08, h, slot, .006, grain=2)
    elif kind == 'square': s = .07; p.box(-s, s, -s, s, 0, h, slot, .012, grain=2); p.box(-s - .02, s + .02, -s - .02, s + .02, 0, .14, slot, .004); p.box(-s - .02, s + .02, -s - .02, s + .02, h - .12, h, slot, .004)
    elif kind == 'rough': p.box(-.05, .05, -.05, .05, 0, h, 'rawwood', .006, grain=2)
    elif kind == 'column': p.lathe([(.15, 0), (.15, .05), (.13, .08), (.135, .10), (.115, .13)] + [(.115 - .022 * t ** 1.8, .13 + (h - .28) * t) for t in np.linspace(0, 1, 9)] + [(.10, h - .14), (.105, h - .12), (.13, h - .07)], slot, seg=28); p.box(-.14, .14, -.14, .14, h - .07, h, slot, .004); p.box(-.16, .16, -.16, .16, -.0, .03, slot, .004)
    elif kind == 'pier': p.box(-.13, .13, -.13, .13, 1.0, h, slot, .006, grain=2); stones(p, [(-.21, .21, i * .0667 + .004, (i + 1) * .0667 - .004) for i in range(15)], 'brick_red', out=.21, depth=.3); [stones(p, [(-.21, .21, i * .0667 + .004, (i + 1) * .0667 - .004) for i in range(15)], 'brick_red', out=.21, depth=.3, M_=np.tile(np.c_[rotz(a), [0, 0, 0]], (15, 1, 1))) for a in (90, 180, 270)]; p.box(-.2, .2, -.2, .2, 0, 1.0, 'mortar', .004); p.box(-.25, .25, -.25, .25, 1.0, 1.07, 'concrete', .012)
    if kind in ('turned', 'square'):                                      # sawn brackets
        for s_ in (-1, 1):
            t = np.linspace(0, np.pi / 2, 10); O = [(s_ * .06, h - .02), (s_ * .42, h - .02), (s_ * .42, h - .06)] + [(s_ * (.42 - .34 * math.sin(a)), h - .06 - .34 * (1 - math.cos(a))) for a in t[1:]] + [(s_ * .06, h - .46)]
            for yy in (-.018, .018): p._cap(np.c_[[o[0] for o in O], np.full(len(O), yy), [o[1] for o in O]], A([0, 1. if yy > 0 else -1., 0]), slot, A([.5, 1, .1, 0]))
            p.grid(np.stack([np.c_[[o[0] for o in O], np.full(len(O), yy), [o[1] for o in O]] for yy in (-.018, .018)], 1), slot, back=True)
    p.ucx(-.08, .08, -.08, .08, 0, h); p.socket('top', 0, 0, h)
for k in ('column', 'pier', 'rough', 'square', 'turned'): piece(f'porch_post_{k}', 'porch', 'post', kind=k, notes='2.6 m')(post)
def rail(p, w=2.5, kind='turned', slot='trim', d=0.):
    x = w / 2 - .06; p.box(-x, x, -.035, .035, .86, .92, slot, .012, grain=0); p.box(-x, x, -.025, .025, .10, .16, slot, .005, grain=0); n = round(2 * x / .12)
    for i in range(n):
        xx = -x + (i + .5) * 2 * x / n
        if kind == 'turned': p.lathe([(.018, .16), (.018, .24), (.026, .27), (.014, .30), (.022, .45), (.026, .52), (.014, .72), (.026, .75), (.018, .78), (.018, .86)], slot, xx, 0, 0, 12)
        else: p.box(xx - .016, xx + .016, -.016, .016, .16, .86, slot, .003, grain=2)
    p.ucx(-x, x, -.04, .04, 0, .92)
piece('porch_rail', 'porch')(rail); piece('porch_rail_square', 'porch', kind='square')(rail); piece('porch_rail_h', 'porch', 'half', w=1.25)(rail)
def beam(p, w=2.5): p.box(-w / 2, w / 2, -.06, .06, 0, .2, 'trim', .005, grain=0); p.mould(-w / 2, w / 2, [(0, .14), (.03, .16), (.03, .2), (0, .2)], 'trim', y=-.06)
piece('porch_beam', 'porch', notes='Lies on the posts')(beam); piece('porch_beam_h', 'porch', w=1.25)(beam)
def steps(p, n=3, w=1.6, slot='rawwood', rise=.17, run=.28):
    """Flight that goes DOWN from z=0 towards -Y; the top riser is at y=0."""
    q = p.r
    if slot == 'concrete' or slot == 'stone':
        for i in range(n): p.box(-w / 2, w / 2, -(i + 1) * run, 0, -n * rise - .3, -(i + 1) * rise, slot, .012, grime=.15, wear=.5, ids=.5)
    else:
        for i in range(n): z = -(i + 1) * rise; [p.boxes([[0, -i * run - .07 - k * .145, z - .02 + q.normal(0, .002)]], [[w, .14, .04]], slot, .006, grain=0, grime=.4, wear=.6) for k in (0, 1)]
        for x in (-w / 2 + .1, 0, w / 2 - .1): p.bar((x, .02, -.11), (x, -n * run, -n * rise - .11), .045, .2, slot)
    p.ucx(-w / 2, w / 2, -n * run, 0, -n * rise - .2, -n * rise * .5)
for n in (1, 2, 3, 4): piece(f'steps_wood_{n}', 'steps', n=n)(steps); piece(f'steps_stone_{n}', 'steps', n=n, slot='stone', w=2.5, run=.32, notes='Goes down n x 0.17 m from z=0')(steps)
piece('steps_wide', 'steps', 'civic', n=6, w=2.5, slot='stone', run=.34, rise=.165, notes='One bay of a wide civic flight, 0.99 m')(steps)
def lattice(p):
    for sgn, y in ((1, -.004), (-1, .006)):
        for c in np.arange(-1.85, 1.86, .11):
            a, b = c - .27 * sgn, c + .27 * sgn; lo, hi = max(-1.24, min(a, b)), min(1.24, max(a, b))
            if hi - lo < .02: continue
            z = lambda x: -.57 + (x - a) / (b - a) * .5; p.bar((lo, y, z(lo)), (hi, y, z(hi)), .008, .032, 'trim')
    p.box(-1.25, 1.25, -.016, .016, -.08, 0, 'trim', .003, grain=0); p.box(-1.25, 1.25, -.016, .016, -.62, -.54, 'trim', .003, grain=0); p.box(-1.25, 1.25, .1, .11, -.62, 0, 'dark', .001)
piece('porch_lattice', 'porch', notes='Skirting under a porch, hangs 0.62 m from z=0')(lattice)
# ------------------------------------------------------------------ stairs
def stair(p, h, style='hall', w=1.1, run=.25, outside=False):
    """Straight flight climbing towards +Y from (0,0,0), centred on x."""
    n = round(h / .2); r = h / n; sl = 'rawwood' if outside else 'darkwood'; L = (n - 1) * run
    for i in range(n - 1): p.box(-w / 2, w / 2, i * run - .025, (i + 1) * run, (i + 1) * r - .032, (i + 1) * r, 'oakfloor' if not outside else sl, .008, grain=0, wear=.5, grime=.2); (not outside) and p.box(-w / 2, w / 2, i * run, i * run + .018, i * r, (i + 1) * r - .03, 'trim', .001, grain=0)
    (not outside) and p.box(-w / 2, w / 2, L, L + .018, (n - 1) * r, h - .03, 'trim', .001, grain=0)
    for x in (-w / 2, w / 2): p.bar((x, -.02, -.02 + .0), (x, L, h - r - .02), .04, .27, 'trim' if not outside else sl)
    sides = (-1, 1) if outside else (1,)
    for s in sides:
        x = s * (w / 2 - .03); a, b = A([x, .05, r + .82]), A([x, L + .05, h + .82]); p.bar(a, b, .06, .05, sl, .012)
        if outside: [p.box(x - .045, x + .045, y - .045, y + .045, 0 if y < .1 else y / run * r - .3, y / run * r + r + .85, sl, .004, grain=2) for y in np.linspace(.06, L, 4)]; p.bar(a - A([0, 0, .42]), b - A([0, 0, .42]), .03, .09, sl)
        else:
            for i in range(n - 1): [p.lathe([(.016, 0), (.016, .10), (.022, .13), (.012, .17), (.021, .34), (.013, .60), (.02, .64), (.014, .68), (.014, .84)], 'trim', x, i * run + yy, (i + 1) * r, 10) for yy in (.06, .185)]
            for y, z in ((0, 0), (L + .06, h - r)): p.box(x - .055, x + .055, y - .055, y + .055, z, z + 1.12 + (r if y else 0), sl, .006, grain=2); p.lathe([(.05, 0), (.07, .02), (.07, .04), (.04, .06), (.055, .10), (.04, .15), (.001, .165)], sl, x, y, z + 1.12 + (r if y else 0), 18)
    if outside:
        for y in np.linspace(L * .33, L * .95, 2): [p.box(s * (w / 2) - .05, s * (w / 2) + .05, y - .05, y + .05, 0, y / run * r - .1, sl, .004, grain=2) for s in (-1, 1)]; p.bar((-w / 2, y, .3), (w / 2, y, max(.6, y / run * r - .3)), .03, .09, sl)
    k = 6; [p.ucx(-w / 2, w / 2, L * i / k, L * (i + 1) / k, 0 if not outside else max(0, h * i / k - .2), h * (i + 1) / k) for i in range(k)]; p.socket('top', 0, L, h)
for h, n in ((G, '44'), (F_, '36'), (H_, '30')): piece(f'stair_{n}', 'stairs', 'interior', h=h, notes=f'Rises {h} m; treads 0.25 m, handrail on the +X side')(stair)
piece('stair_outside_30', 'stairs', 'exterior', h=H_, outside=True)(stair); piece('stair_outside_36', 'stairs', 'exterior', h=F_, outside=True)(stair)
piece('stair_landing', 'stairs', 'exterior', notes='1.25 m square platform on posts, top at z=0, posts reach 3.6 m down')(lambda p: (p.boxes([(-.56 + i * .14, 0, -.02) for i in range(9)], [[.136, 1.25, .04]], 'rawwood', .004, grain=1, wear=.4), [p.box(x - .05, x + .05, y - .05, y + .05, -3.6, .95, 'rawwood', .004, grain=2) for x in (-.57, .57) for y in (-.57, .57)], [p.box(-.62, .62, y - .02, y + .02, z, z + .1, 'rawwood', .003, grain=0) for y in (-.6, .6) for z in (-.2,)], [p.box(-.6, .6, -.6, -.565, z, z + .09, 'rawwood', .003, grain=0) for z in (.42, .88)], [p.box(-.62, -.585, -.6, .6, z, z + .09, 'rawwood', .003, grain=1) for z in (.42, .88)], p.ucx(-.6, .6, -.6, .6, -.2, 0)))
piece('ladder_roof', 'stairs', 'ladder', notes='Iron ladder on a wall, 3.6 m, stackable')(lambda p: ([p.box(x - .006, x + .006, -.20, -.15, 0, 3.6, 'iron', .002) for x in (-.21, .21)], [p.tube([(-.21, -.175, z), (.21, -.175, z)], .010, 'iron', 8) for z in np.arange(.15, 3.6, .3)], [p.tube([(x, -.17, z), (x, 0, z)], .010, 'iron', 6) for x in (-.21, .21) for z in (.4, 2.0, 3.3)]))
# ------------------------------------------------------------------ fire escapes: one storey, 5 m wide
def fe_platform(p, w, d=1.05, hole=None):
    s = 'iron'
    for y in np.arange(-d + .03, -.03, .05):
        for a, b in ([(-w / 2, w / 2)] if hole is None or not (hole[2] < y < hole[3]) else [(-w / 2, hole[0]), (hole[1], w / 2)]): p.box(a, b, y - .004, y + .004, -.035, 0, s, .001)
    for x in np.arange(-w / 2, w / 2 + .01, w / 6): (hole is None or not hole[0] + .05 < x < hole[1] - .05) and p.box(x - .006, x + .006, -d, 0, -.06, -.02, s, .001)
    p.box(-w / 2, w / 2, -d - .006, -d + .006, -.07, .01, s, .001)
    for x in (-w / 2 + .15, 0, w / 2 - .15): p.bar((x, -d + .05, -.06), (x, -.01, -.85), .012, .045, s); p.box(x - .04, x + .04, -.015, 0, -.95, -.75, s, .002); p.box(x - .02, x + .02, -d, 0, -.075, -.055, s, .001)
    for a, b in (((-w / 2, 0), (-w / 2, -d)), ((-w / 2, -d), (w / 2, -d)), ((w / 2, -d), (w / 2, 0))):
        L = math.hypot(b[0] - a[0], b[1] - a[1]); n = round(L / .14)
        for z in (.12, .55, .98): p.bar((*a, z), (*b, z), .010, .035, s)
        for i in range(n + 1): t = i / n; x, y = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t; p.tube([(x, y, 0), (x, y, .98)], .006 if i % 5 else .011, s, 6)
    p.ucx(-w / 2, w / 2, -d, 0, -.07, 0); p.ucx(-w / 2, w / 2, -d - .02, -d + .02, 0, 1.0); p.ucx(-w / 2 - .02, -w / 2 + .02, -d, 0, 0, 1.); p.ucx(w / 2 - .02, w / 2 + .02, -d, 0, 0, 1.)
def fire_escape(p, h=F_, flip=False, up=True, w=5., gate=True):
    s = -1 if flip else 1; hx = (s * -2.35, s * -.45); hole = (min(hx), max(hx), -.98, -.42) if gate else None; fe_platform(p, w, hole=hole)
    if up:                                                                # flight climbs to the platform above, coming out through its hole
        n = 16; x0, x1, y = s * 1.9, s * -1.55, -.70
        for yy in (y - .27, y + .27): p.bar((x0, yy, .02), (x1, yy, h - .02), .010, .17, 'iron'); p.bar((x0, yy, .85), (x1, yy, h + .8), .02, .03, 'iron'); [p.tube([(x0 + (x1 - x0) * t, yy, h * t), (x0 + (x1 - x0) * t, yy, h * t + .84)], .008, 'iron', 6) for t in np.linspace(.04, .98, 7)]
        for i in range(1, n): t = i / n; x = x0 + (x1 - x0) * t; [p.box(x - .09 + k * .045, x - .055 + k * .045, y - .265, y + .265, h * t - .012, h * t, 'iron', .001) for k in range(4)]
        [p.ucx(*sorted((x0 + (x1 - x0) * i / 6, x0 + (x1 - x0) * (i + 1) / 6)), y - .28, y + .28, h * i / 6, h * (i + 1) / 6) for i in range(6)]
    p.socket('top', 0, 0, h); p.socket('ladder', s * -1.4, -.7, 0)
piece('fire_escape_a', 'fire_escape', notes='Platform at z=0 (a window sill or floor), 5 m wide, flight up one 3.6 m storey. Alternate a and b')(fire_escape); piece('fire_escape_b', 'fire_escape', flip=True)(fire_escape); piece('fire_escape_top', 'fire_escape', up=False)(fire_escape); piece('fire_escape_ladder', 'fire_escape', notes='Drop ladder below the lowest platform, on its ladder socket, 2.6 m')(lambda p: ([p.box(x - .006, x + .006, -.02, .02, -2.6, .9, 'iron', .001) for x in (-.2, .2)], [p.tube([(-.2, 0, z), (.2, 0, z)], .009, 'iron', 8) for z in np.arange(-2.45, .9, .28)], p.box(-.05, .05, -.12, -.06, -.4, .1, 'iron', .01)))
# ------------------------------------------------------------------ chimneys and things on roofs
def chimney(p, h=2.2, w=.625, d=.4167, pots=1):
    """Brick stack; reaches 1 m below z=0 so it can sink into any roof."""
    for a, (ww, off) in {0: (w, d / 2), 90: (d, w / 2), 180: (w, d / 2), 270: (d, w / 2)}.items():
        n = round((h + 1) / C_)
        for i in range(n):
            z = -1 + i * C_; o = [0, .022, .045, .045, .022][max(0, i - (n - 5))] if i >= n - 5 else 0; e = [-ww / 2 - o]; t = -ww / 2 + (U_ / 2 if (i + a // 90) % 2 else U_)
            while t < ww / 2 - .03: e.append(t); t += U_
            e.append(ww / 2 + o); stones(p, [(u + .004, v - .004, z + JT / 2, z + C_ - JT / 2) for u, v in zip(e, e[1:])], 'brick_red', out=off + o, depth=off + o - .05, nu=3, nv=2, M_=np.tile(np.c_[rotz(a), [0, 0, 0]], (len(e) - 1, 1, 1)), grime=lambda x, zz: .4 + .5 * (zz > h - .6) + 0 * x)
    p.box(-w / 2 + .009, w / 2 - .009, -d / 2 + .009, d / 2 - .009, -1, h - .004, 'mortar', .002, grime=.6); p.box(-w / 2 - .03, w / 2 + .03, -d / 2 - .03, d / 2 + .03, h - .002, h + .045, 'concrete', .02, grime=.6)
    for i in range(pots): p.lathe([(.12, 0), (.12, .04), (.10, .07), (.085, .36), (.105, .40), (.105, .44), (.08, .44), (.07, .1)], 'claytile', (i - (pots - 1) / 2) * .28, 0, h + .04, 20, grime=.6)
    p.ucx(-w / 2, w / 2, -d / 2, d / 2, -1, h)
piece('chimney_brick', 'roof', 'chimney')(chimney); piece('chimney_brick_wide', 'roof', 'chimney', w=1.0417, pots=3)(chimney); piece('chimney_brick_short', 'roof', 'chimney', h=1.2, pots=0)(chimney)
piece('chimney_pipe', 'roof', 'chimney', 'shack', notes='Stove pipe')(lambda p: (p.lathe([(.18, 0), (.075, .10), (.075, .12)], 'galv', grime=.4), [p.lathe([(.075, z), (.075, z + .6), (.079, z + .605), (.079, z + .62)], 'rusttin' if z else 'galv', grime=.3) for z in (0, .62)], p.lathe([(.16, 1.42), (.02, 1.5), (.001, 1.5)], 'galv'), [p.box(math.cos(a) * .07 - .004, math.cos(a) * .07 + .004, math.sin(a) * .07 - .004, math.sin(a) * .07 + .004, 1.22, 1.44, 'galv', .001) for a in (0, 2.1, 4.2)]))
def water_tank(p):
    """Cedar tank on steel legs."""
    r = 1.45; n = 44; z0 = 3.2; h = 2.7; q = p.r
    for i in range(n): a = 2 * np.pi * i / n; p.boxes([[math.cos(a) * r, math.sin(a) * r, z0 + h / 2 + q.normal(0, .008)]], [[.05, 2 * np.pi * r / n - .003, h]], 'rawwood', .006, grain=2, R=rotz(math.degrees(a))[None], grime=.3 + .3 * q.random())
    for z in np.r_[np.linspace(.15, 1.3, 5), 1.75, 2.2, 2.55]: t = np.linspace(0, 2 * np.pi, 49); p.tube(np.stack([math.cos(1) * 0 + np.cos(t) * (r + .035), np.sin(t) * (r + .035), np.full(49, z0 + z)], 1), .010, 'rusttin', 6, caps=False)
    for i in range(24): a = 2 * np.pi * i / 24; b = 2 * np.pi * (i + 1) / 24; R = r + .18; p.poly([(R * math.cos(a), R * math.sin(a), z0 + h), (R * math.cos(b), R * math.sin(b), z0 + h), (0, 0, z0 + h + .95)], 'galv')
    p.disc(0, 0, z0, r + .02, 'rawwood', up=-1); p.disc(0, 0, z0 + .01, r + .02, 'rawwood'); p.dome(0, 0, z0 + h + .93, .08, 'galv', 14)
    for x in (-1.0, -.35, .35, 1.0): p.box(x - .07, x + .07, -1.6, 1.6, z0 - .2, z0, 'rawwood', .006, grain=1)
    C4 = [(-1.05, -1.05), (1.05, -1.05), (1.05, 1.05), (-1.05, 1.05)]
    for y in (-1.05, 1.05): p.box(-1.5, 1.5, y - .06, y + .06, z0 - .4, z0 - .2, 'iron', .004)
    for (a, b), (c, d) in zip(C4, C4[1:] + C4[:1]):
        p.box(a - .06, a + .06, b - .06, b + .06, 0, z0 - .4, 'iron', .004); p.box(a - .16, a + .16, b - .16, b + .16, 0, .02, 'iron', .004); p.bar((a, b, 1.35), (c, d, 1.35), .06, .06, 'iron'); [p.tube([(a, b, u), (c, d, v)], .012, 'iron', 6) for u, v in ((.1, 1.3), (1.3, .1), (1.4, 2.75), (2.75, 1.4))]
    p.tube([(0, 0, z0), (0, 0, 0)], .08, 'galv', 14); [p.box(1.52, 1.56, x - .006, x + .006, .2, z0 + h + .1, 'iron', .002) for x in (-.2, .2)]; [p.tube([(1.54, -.2, z), (1.54, .2, z)], .009, 'iron', 6) for z in np.arange(.4, z0 + h, .3)]; p.ucx(-1.5, 1.5, -1.5, 1.5, z0 - .2, z0 + h); [p.ucx(a - .1, a + .1, b - .1, b + .1, 0, z0) for a, b in C4]
piece('water_tank', 'rooftop', 'hero', notes='3.9 m under the rim, 6.9 m high')(water_tank)
def skylight(p):
    p.box(-.9, .9, -.6, .6, 0, .35, 'galv', .01, grime=.4); 
    for s in (-1, 1):
        with p.at(0, 0, .75, R=rotx(-s * 35) if s > 0 else rotx(35)): 
            for i in range(5): x = -.86 + i * .43; p.box(x - .015, x + .015, 0 if s > 0 else -.72, .72 if s > 0 else 0, -.02, .02, 'iron', .003)
            for i in range(4): X, Y = np.meshgrid(np.linspace(-.85 + i * .43, -.44 + i * .43, 3), np.linspace(*((0, .7) if s > 0 else (-.7, 0)), 3), indexing='ij'); p.grid(np.stack([X, Y, 0 * X], -1), 'glass_prism')
    for s in (-1, 1): p._cap(A([(s * .88, -.6, .35), (s * .88, .6, .35), (s * .88, 0, .76)]), A([s, 0, 0.]), 'galv', A([.5, 1, .2, 0]))
    p.tube([(-.9, 0, .77), (.9, 0, .77)], .03, 'galv', 8); p.ucx(-.9, .9, -.6, .6, 0, .7)
piece('roof_skylight', 'rooftop')(skylight)
def bulkhead_(p):
    """Stair head house, 2.5 x 2.5 x 2.4, door on -Y."""
    from walls import tin
    for a, b in ((0, 1.25), (90, 1.25), (180, 1.25), (270, 1.25)): p.at(*(rotz(a) @ A([0, -b, 0])), a); tin(p, 2.4, 2.5, 'd1' if a == 0 else None); p.stack.pop()
    p.sockets = {'door': [0, -1.25, 0, 0], 'win': None}; p.sockets.pop('win'); p.at(0, 0, 2.4); flat = np.meshgrid(np.linspace(-1.35, 1.35, 9), np.linspace(-1.35, 1.35, 9), indexing='ij'); p.grid(np.stack([*flat, .10 + .05 * flat[1]], -1), 'tar'); p.box(-1.35, 1.35, -1.35, 1.35, -.0, .03, 'rawwood', .004); p.stack.pop()
piece('roof_stairhead', 'rooftop')(bulkhead_)
def vents(p):
    p.lathe([(.16, 0), (.16, .5), (.17, .5), (.17, .52)], 'galv', -.5, 0, 0, 22, grime=.3); [p.lathe([(.24 - .0 * i, .55 + i * .08), (.20, .60 + i * .08)], 'galv', -.5, 0, 0, 22) for i in range(3)]; p.dome(-.5, 0, .80, .2, 'galv', 22, h=.12); p.tube([(.2, 0, 0), (.2, 0, 1.1)], .05, 'rusttin', 12); p.tube([(.55, .1, 0), (.55, .1, .6), (.55, .08, .72), (.55, -.02, .78), (.55, -.12, .7), (.55, -.13, .62)], .045, 'galv', 12)
    r, z = .22, .9; N = 24
    p.lathe([(.12, 0), (.12, .6)], 'galv', 1.1, 0, 0, 18)
    for i in range(N): a = 2 * np.pi * i / N; t = np.linspace(-1, 1, 7); P = np.stack([np.stack([1.1 + r * np.cos(t * 1.3) * np.cos(a + .25 * k + t * .3), r * np.cos(t * 1.3) * np.sin(a + .25 * k + t * .3), .78 + .2 * np.sin(t * 1.3)], 1) for k in (0, 1)], 1); p.grid(P, 'galv', back=True)
piece('roof_vents', 'rooftop')(vents)
piece('downspout', 'drain', notes='3.6 m of fluted downpipe with straps, top at z=3.6')(lambda p: (p.tube([(0, -.06, 0), (0, -.06, 3.6)], .045, 'galv', 14, grime=.3), [p.box(-.07, .07, -.12, 0, z - .015, z + .015, 'galv', .003) for z in (.4, 2.0, 3.3)]))
piece('downspout_shoe', 'drain')(lambda p: p.tube([(0, -.06, .5), (0, -.06, .18), (0, -.09, .08), (0, -.2, .04)], .046, 'rusttin', 14, grime=.5)); piece('downspout_head', 'drain', notes='Rain hopper under a scupper')(lambda p: (p.box(-.16, .16, -.24, 0, .0, .24, 'galv', .01, grime=.4), p.box(-.18, .18, -.26, 0, .22, .26, 'galv', .005), p.lathe([(.05, -.12), (.10, 0)], 'galv', 0, -.12, 0, 14)))
def billboard_frame(p, w=5., h=2.4):
    for x in np.linspace(-w / 2 + .1, w / 2 - .1, 5): p.box(x - .04, x + .04, -.04, .04, 0, h + 1.0, 'iron', .003); p.bar((x, .04, h + .6), (x, 1.5, .02), .05, .05, 'iron'); p.bar((x, .04, 1.2), (x, .85, 1.2), .04, .04, 'iron')
    [p.box(-w / 2, w / 2, -.07, -.03, z, z + .06, 'iron', .003) for z in (.95, 1.0 + h / 2, h + .9)]; p.box(-w / 2, w / 2, -.7, -.1, .84, .87, 'rawwood', .003, grain=0); p.socket('sign', 0, -.08, 1.0 + h / 2); p.ucx(-w / 2, w / 2, -.7, .1, 0, h + 1)
piece('roof_sign_frame', 'rooftop', 'sign', notes='5 m frame for a roof sign or letters')(billboard_frame)
# ------------------------------------------------------------------ wires
def cable(a, b, sag, n=24): t = np.linspace(0, 1, n)[:, None]; P = A(a) * (1 - t) + A(b) * t; P[:, 2] -= sag * 4 * t[:, 0] * (1 - t[:, 0]); return P
def insulator(p, x, y, z, slot='glass_prism'): p.lathe([(.022, 0), (.034, .01), (.030, .035), (.020, .045), (.028, .055), (.024, .08), (.001, .088)], slot, x, y, z, 14); p.tube([(x, y, z - .07), (x, y, z)], .008, 'iron', 6)
# Lines along streets and roads: six wires that meet the glass of the upper crossarm of props/telegraph_pole. Drawn tight, no two alike.
for L in (24, 36, 48):
    piece(f'wire_line_{L}', 'wire', 'line', notes=f'Six wires over {L} m along +Y, for telegraph_pole; scale Y to fit', L=L)(lambda p, L: [p.tube(cable((x, 0, 0), (x, L, 0), L * L * .00034 * k, 28), .006, 'rubber', 5) for x, k in ((-1.15, 1), (-.8, 1.16), (-.42, .94), (.42, 1.08), (.8, .9), (1.15, 1.2))])
for L in (10, 20, 30):
    piece(f'wire_{L}', 'wire', notes=f'Three wires over {L} m along +Y from the origin; scale Y to fit', L=L)(lambda p, L: [p.tube(cable((x, 0, 0), (x, L, 0), L * L * .0011 * k, 28), .006, 'rubber', 5) for x, k in ((-.3, 1), (0, 1.12), (.32, .93))]); piece(f'wire_single_{L}', 'wire', L=L)(lambda p, L: p.tube(cable((0, 0, 0), (0, L, 0), L * L * .0013, 28), .007, 'rubber', 5))
def service(p):
    """Electric service on a wall: insulator rack, conduit, meter box."""
    p.box(-.03, .03, -.05, 0, 2.9, 3.6, 'iron', .004)
    for z in (3.0, 3.25, 3.5): p.at(0, -.05, z, R=rotx(90)).lathe([(.02, 0), (.038, .02), (.03, .05), (.04, .07), (.001, .085)], 'porcelain', seg=14); p.stack.pop()
    p.tube([(.18, -.03, 0), (.18, -.03, 3.05), (.18, -.06, 3.15), (.18, -.14, 3.12)], .017, 'galv', 10); p.box(.05, .31, -.13, 0, .1, .5, 'iron', .012); p.at(.18, -.13, .34, R=rotx(90)).lathe([(.08, 0), (.08, .03), (.07, .06), (.001, .075)], 'glass', seg=20); p.stack.pop(); [p.tube(cable((0, -.09, z), (.18, -.14, 3.12), .08, 8), .005, 'rubber', 5) for z in (3.0, 3.25, 3.5)]; p.socket('wire', 0, -.1, 3.25)
piece('wire_service', 'wire', 'wall')(service)
piece('wire_crossarm', 'wire', notes='Roof or wall mast with a crossarm; wires leave at its socket')(lambda p: (p.box(-.05, .05, -.05, .05, 0, 2.2, 'rawwood', .008, grain=2), p.box(-.6, .6, -.06, .06, 1.85, 1.96, 'rawwood', .006, grain=0), [insulator(p, x, 0, 2.03) for x in (-.5, -.3, .3, .5)], p.bar((-.35, -.06, 1.86), (0, -.06, 1.4), .008, .03, 'iron'), p.bar((.35, -.06, 1.86), (0, -.06, 1.4), .008, .03, 'iron'), p.socket('wire', 0, 0, 2.07)))
piece('flag_pole_roof', 'rooftop', notes='6 m pole with truck and halyard')(lambda p: (p.lathe([(.12, 0), (.12, .04), (.055, .06), (.05, 3), (.035, 6), (.03, 6)], 'trim', seg=18), p.dome(0, 0, 6.08, .09, 'gilt', 18, full=True), p.tube(cable((.05, 0, 1.2), (.05, 0, 5.95), 0, 10), .004, 'rope', 5), p.socket('flag', .05, 0, 5.2)))
piece('lamp_wall_gooseneck', 'lamp', notes='Enamel shade on a bent pipe, for signs and doors')(lambda p: (p.tube([(0, 0, 0), (0, -.15, .12), (0, -.38, .20), (0, -.60, .14), (0, -.68, .02)], .012, 'iron', 10), p.at(0, 0, 0, R=rotx(90)).lathe([(.05, 0), (.05, .015), (.001, .02)], 'iron', seg=16), p.stack.pop(), p.lathe([(.19, -.20), (.185, -.17), (.12, -.08), (.045, -.03), (.035, .03), (.001, .035)], 'iron', 0, -.68, .0, 24), p.lathe([(.186, -.198), (.18, -.17), (.115, -.085), (.03, -.04)][::-1], 'porcelain', 0, -.68, 0, 24), p.dome(0, -.68, -.12, .045, 'bulb', 14, full=True), p.socket('lamp', 0, -.68, -.14)))
piece('lamp_globe_wall', 'lamp', notes='Opal globe on a bracket: police (tint later), hotels, stations')(lambda p: (p.box(-.06, .06, -.02, 0, -.14, .1, 'bronze', .006), p.tube([(0, -.01, -.05), (0, -.16, -.10), (0, -.24, -.02), (0, -.24, .04)], .014, 'bronze', 10), p.lathe([(.06, 0), (.08, .02), (.05, .05)], 'bronze', 0, -.24, .03, 18), p.dome(0, -.24, .20, .13, 'milk', 22, full=True), p.socket('lamp', 0, -.24, .2)))
piece('hatch_cellar', 'cellar', notes='Sloping cellar doors, 1.5 x 1.6 m, against a wall')(lambda p: ([p.poly(q, 'concrete') for q in ([(-.8, -1.6, 0), (-.8, -1.6, .12), (-.8, 0, .75), (-.8, 0, 0)][::-1], [(.8, -1.6, 0), (.8, 0, 0), (.8, 0, .75), (.8, -1.6, .12)][::-1], [(-.8, -1.6, 0), (.8, -1.6, 0), (.8, -1.6, .12), (-.8, -1.6, .12)])], [(p.node(n, s * -.75, 0, .4), p.at(s * .37, -.8, .465, R=rotx(21.5)), p.boxes([(-.29 + i * .145, 0, 0) for i in range(5)], [[.14, 1.72, .03]], 'door_paint', .003, grain=1), [p.box(-.34, .34, y - .05, y + .05, -.04, -.015, 'door_paint', .002, grain=0) for y in (-.6, .6)], p.box(-.3 * s - .15, -.3 * s + .15, -.6, -.55, .015, .021, 'iron', .001), p.stack.pop(), p.node('body')) for n, s in (('door_l', -1), ('door_r', 1))], p.ucx(-.8, .8, -1.6, 0, 0, .3)))
