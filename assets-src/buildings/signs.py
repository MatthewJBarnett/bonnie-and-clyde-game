"""Signs: painted boards, lettering on brick, carved names, neon, decals, marquee, clock, roof letters. signs.json maps a text to its pieces."""
from bk import *; from trims import letters; from signtext import TEXTS, slug, sub
from walls import F_, G; HERE_ = os.path.dirname(os.path.abspath(__file__)); CELLS = json.load(open(HERE_ + '/decal_cells.json')); UPY = A([0, -1., 0])
PER = 84; CW, CH, PG = 1024, 192, 4096
def cell_uv(i): q = i % PER; return (q % 4 * CW / PG, 1 - (q // 4 * CH + CH) / PG, CW / PG, CH / PG)
def face(p, x0, x1, z0, z1, y, slot, uv, pad=.0015, back=False):
    u, v, w, h = uv; u += pad * .2; w -= pad * .4; v += pad * .2; h -= pad * .4; pts = [(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)]; c = [(u, v), (u + w, v), (u + w, v + h), (u, v + h)]
    if back: pts = [(x1, y, z0), (x0, y, z0), (x0, y, z1), (x1, y, z1)]
    p.add(pts, [[0, 1, 2, 3]], [c], slot)
def board(p, i, w=3.84, h=.72):
    """Framed sheet-metal sign. Origin at the middle of its back."""
    x, z = w / 2, h / 2; pg = 'signs' if i < PER else 'signs2'; face(p, -x + .02, x - .02, -z + .02, z - .02, -.052, pg, cell_uv(i)); p.box(-x, x, -.05, 0, -z, z, 'rawwood', .003, grain=0)
    p.sweep([(-x + .02, -.05, -z + .02), (-x + .02, -.05, z - .02), (x - .02, -.05, z - .02), (x - .02, -.05, -z + .02)], [(-.012, 0), (-.008, .012), (.005, .022), (.022, .026), (.03, .018), (.03, -.04), (0, -.04)], 'trim', closed=True, up=UPY); [p.box(s * x * .7 - .02, s * x * .7 + .02, -.03, .06, z - .01, z + .05, 'iron', .003) for s in (-1, 1)]; p.ucx(-x, x, -.08, 0, -z, z)
def painted(p, i, w=5., h=.94): x, z = w / 2, h / 2; face(p, -x, x, -z, z, -.012, 'wallpaint' if i < PER else 'wallpaint2', cell_uv(i))
FONT = {c: v for c, v in (r.split(':') for r in """A:0,0 2,6 4,0|.7,2 3.3,2;B:0,0 0,6 2.6,6 3.7,5.5 3.7,3.7 2.6,3.1 0,3.1|2.6,3.1 4,2.6 4,.6 2.7,0 0,0;C:4,4.9 3.3,5.9 .8,6 0,5 0,1 .8,0 3.3,.1 4,1.1;D:0,0 0,6 2.6,6 4,4.7 4,1.3 2.6,0 0,0;E:4,6 0,6 0,0 4,0|0,3.1 3.2,3.1;F:4,6 0,6 0,0|0,3.1 3.2,3.1;G:4,4.9 3.3,5.9 .8,6 0,5 0,1 .8,0 3.3,0 4,.9 4,2.8 2.5,2.8;H:0,0 0,6|4,0 4,6|0,3 4,3;I:2,0 2,6;J:3.4,6 3.4,1 2.6,0 .9,0 .2,1.2;K:0,0 0,6|3.9,6 0,2.6|1.4,3.8 4,0;L:0,6 0,0 3.8,0;M:0,0 .3,6 2,2.2 3.7,6 4,0;N:0,0 0,6 4,0 4,6;O:.8,0 0,1 0,5 .8,6 3.2,6 4,5 4,1 3.2,0 .8,0;P:0,0 0,6 3,6 4,5.3 4,3.6 3,2.8 0,2.8;Q:.8,0 0,1 0,5 .8,6 3.2,6 4,5 4,1 3.2,0 .8,0|2.4,1.6 4.2,-.5;R:0,0 0,6 3,6 4,5.3 4,3.7 3,3 0,3|2.4,3 4,0;S:3.9,5 3.1,6 .9,6 .1,5.2 .1,3.9 .9,3.2 3.1,2.9 3.9,2.2 3.9,.8 3.1,0 .8,0 0,1;T:0,6 4,6|2,6 2,0;U:0,6 0,1 .9,0 3.1,0 4,1 4,6;V:0,6 2,0 4,6;W:0,6 .8,0 2,4 3.2,0 4,6;X:0,0 4,6|0,6 4,0;Y:0,6 2,3 4,6|2,3 2,0;Z:0,6 4,6 0,0 4,0;&:4,0 .8,4.6 1.2,6 2.4,6 2.8,4.9 .3,2 .3,.8 1.2,0 2.6,.1 4,2.2;':2,6 1.7,4.4;-:.8,3 3.2,3;.:1.9,0 2.1,.25;0:.8,0 0,1 0,5 .8,6 3.2,6 4,5 4,1 3.2,0 .8,0;5:3.8,6 .4,6 .2,3.4 3,3.7 4,2.6 4,1 3,0 .3,.2;¢:3.6,4.2 1,4.4 .4,3.2 1,1.8 3.6,2|2.2,5.4 2.2,.8""".split(';'))}
FONT[':'] = '2,1 2,1.2'
def _round(P, r):
    """Bends the corners of a polyline like a glass tube."""
    if len(P) < 3: return P
    closed = np.allclose(P[0], P[-1]); o = []; n = len(P); 
    for i in range(n - 1 if closed else n):
        if not closed and i in (0, n - 1): o.append(P[i]); continue
        a, b, c = P[(i - 1) % (n - 1) if closed else i - 1], P[i], P[(i + 1) % (n - 1) if closed else i + 1]; u, v = a - b, c - b; k = min(r, np.linalg.norm(u) * .45, np.linalg.norm(v) * .45); p0, p1 = b + u / np.linalg.norm(u) * k, b + v / np.linalg.norm(v) * k; o += [(1 - t) ** 2 * p0 + 2 * t * (1 - t) * b + t * t * p1 for t in np.linspace(0, 1, 5)]
    if closed: o.append(o[0])
    return A(o)
def neon_text(p, s, x, y, z, h, slot, vertical=False, out=.045, painted_='trim', gap=.36, wd=.62):
    """Bent glass tubes on stand-offs over sheet-metal letters. x centre, y face plane, z bottom (or top when vertical)."""
    k = h / 6; adv = h * wd * (1 + gap); q = [c for c in s]; W = adv * len(q) - h * wd * gap; cx = x - W / 2
    for i, c in enumerate(q):
        if c == ' ' or c not in FONT: continue
        x0, z0 = (cx + i * adv, z) if not vertical else (x - h * wd / 2, z - (i + 1) * h * 1.32 + h * .2)
        for seg in FONT[c].split('|'):
            P = A([[float(v) for v in t.split(',')] for t in seg.split()]); P = P * A([h * wd / 4, k]) + (x0, z0); Q = _round(P, h * .13); T3 = np.c_[Q[:, 0], np.full(len(Q), y - out), Q[:, 1]]; e0, e1 = T3[0] + (0, out, 0), T3[-1] + (0, out, 0); p.tube(np.vstack([e0, T3[0] + (0, out * .35, 0), T3, T3[-1] + (0, out * .35, 0), e1]), max(.0055, h * .020), slot, 8)
            d = np.diff(P, axis=0); [p.bar((a[0], y - .004, a[1]), (b[0], y - .004, b[1]), h * .13, .006, painted_, .001, up=UPY) for a, b in zip(P, P[1:]) if np.linalg.norm(b - a) > .02]; [p.tube([(m[0], y, m[1]), (m[0], y - out, m[1])], .004, 'porcelain', 6) for m in ((P[j] + P[j + 1]) / 2 for j in range(0, len(P) - 1, 2))]
    return W
def blade(p, t, color='neon_red'):
    """Upright sign over the pavement, lettered on both faces. Origin: on the wall, middle of the sign's height. Sticks out to -Y."""
    s = t.replace(' ', '') if len(t) <= 8 else t; words = t.split(); n = len(t); h = .40 if n <= 7 else .32 if n <= 12 else .24; H = n * h * 1.32 + .35; w = h * .62 + .34; d = .13; y0, y1 = -.30 - w, -.30
    p.box(-d, d, y0, y1, -H / 2, H / 2, 'metal_trim', .012); p.box(-d - .02, d + .02, y0 - .02, y1 + .02, H / 2, H / 2 + .05, 'metal_trim', .01); p.box(-d - .02, d + .02, y0 - .02, y1 + .02, -H / 2 - .05, -H / 2, 'metal_trim', .01); p.box(-.09, .09, y0 + .08, y1 - .08, H / 2 + .05, H / 2 + .22, 'metal_trim', .03)
    for s_, rot in ((-1, 270), (1, 90)):
        with p.at(s_ * d, (y0 + y1) / 2, 0, rot):
            neon_text(p, t, 0, -.001, H / 2 - .10, h, color, vertical=True); a, b = w / 2 - .055, H / 2 - .055; B = _round(A([(-a, -b), (-a, b), (a, b), (a, -b), (-a, -b)]), .07); p.tube(np.c_[B[:, 0], np.full(len(B), -.035), B[:, 1]], .007, 'neon_gold' if color != 'neon_gold' else 'neon_red', 8, caps=False)
    for z in (-H / 2 + .25, H / 2 - .25): p.box(-.02, .02, y1, 0, z - .02, z + .02, 'iron', .003); p.box(-.07, .07, -.012, 0, z - .09, z + .09, 'iron', .003)
    [p.tube([(0, (y0 + y1) / 2, H / 2 + .2), (x, 0, H / 2 + .9)], .005, 'iron', 6) for x in (-.8, .8)]; p.ucx(-d, d, y0, y1, -H / 2, H / 2); p.socket('light', 0, (y0 + y1) / 2, 0)
def neon_board(p, t, color='neon_red'):
    """Lying neon sign: raceway box, letters, border. Origin at the middle of its back."""
    h = .42 if len(t) < 14 else .34; W = len(t) * h * .62 * 1.36 + .4; x, z = W / 2, h / 2 + .16; p.box(-x, x, -.16, 0, -z, z, 'metal_trim', .012); neon_text(p, t, 0, -.161, -h / 2, h, color); B = _round(A([(-x + .06, -z + .06), (-x + .06, z - .06), (x - .06, z - .06), (x - .06, -z + .06), (-x + .06, -z + .06)]), .09); p.tube(np.c_[B[:, 0], np.full(len(B), -.195), B[:, 1]], .008, 'neon_blue' if color == 'neon_red' else 'neon_red', 8, caps=False); p.ucx(-x, x, -.2, 0, -z, z); p.socket('light', 0, -.4, 0)
def carved(p, t, slot='stone_dark'):
    """Letters for stone and stucco walls. Origin at the middle of the line on the wall."""
    letters(p, t.replace('U', 'V') if 'COURT' in t else t, 0, 0, -.16, .32, slot, .025, 'serif', .16)
def roof_letters(p, t, h=1.3):
    """Sheet-metal letters with bulbs on a frame. Origin on the roof, front to -Y."""
    adv = h * .80; W = adv * len(t); k = h / 6
    for i, c in enumerate(t):
        if c == ' ': continue
        x0 = -W / 2 + i * adv + .1
        for seg in FONT[c].split('|'):
            P = A([[float(v) for v in q.split(',')] for q in seg.split()]) * A([h * .62 / 4, k]) + (x0, 1.0)
            for a, b in zip(P, P[1:]):
                L = np.linalg.norm(b - a)
                if L < .05: continue
                p.bar((a[0], 0, a[1]), (b[0], 0, b[1]), .16, .20, 'metal_trim', .008, up=UPY); m = max(1, round(L / .14)); [p.dome(*(np.r_[a + (b - a) * (j + .5) / m, 0][[0, 2, 1]] + A([0, -.115, 0])), .024, 'bulb', 8, full=True) for j in range(m)]
    for x in np.linspace(-W / 2, W / 2, max(3, round(W / 1.2))): p.box(x - .03, x + .03, .10, .16, 0, 1 + h, 'iron', .003); p.bar((x, .13, 1 + h * .8), (x, 1.3, .02), .04, .04, 'iron')
    for z in (.92, 1 + h * .5, 1 + h * .97): p.box(-W / 2, W / 2, .09, .12, z - .025, z + .025, 'iron', .003)
    p.ucx(-W / 2, W / 2, -.1, .2, 0, 1 + h)
INDEX = {}
CARVED = ['UNION TERMINAL', 'PARKLAND HOSPITAL', 'DALLAS COUNTY COURT HOUSE', 'EASTHAM STATE FARM', 'HOT SPRINGS BATHS', 'MINERS STATE BANK', 'CIMARRON STATE BANK', 'BIENVILLE PARISH BANK', 'HOME BANK OF GRAPEVINE', 'KILGORE DRILLERS BANK', 'POLICE HEADQUARTERS', 'JOPLIN POLICE', 'POLICE', 'JOPLIN', 'STATE GUARD ARMORY', 'NATIONAL GUARD ARMORY']
for i, t in enumerate(TEXTS):
    s = slug(t); m = dict(text=t); e = INDEX.setdefault(t, {}); e['board'] = f'sign_text_{s}'; e['painted'] = f'wallsign_{s}'; piece(e['board'], 'sign', 'board', meta=m, i=i, notes='3.84 x 0.72 m')(board); piece(e['painted'], 'sign', 'decal', meta=m, i=i, notes='5.0 x 0.94 m, letters painted on the wall; may be scaled')(painted)
    if t in CARVED: e['carved'] = f'carved_{s}'; piece(e['carved'], 'sign', 'carved', meta=m, t=t)(carved)
for t in ('MERCHANTS & OPTIMISTS BANK',): INDEX.setdefault(t, {})['carved'] = f'carved_{slug(t)}'; piece(f'carved_{slug(t)}', 'sign', 'carved', meta=dict(text=t), t=t)(carved)  # only carved, so not in signtext.py
NEON = ["MARCO'S CAFE", 'HOTEL', 'HOTEL ADOLPHUS ANNEX', 'DRUGS', 'LOANS', 'JAZZ HALL', 'PALACE', 'DANCE', 'JEWELERS', 'HOUSE OF LORDS', 'EATS', 'CAFE', 'SIXTY-SIX DINER', "SLIM'S CASTLE", 'BORDER RADIO', 'RED CROWN TOURIST COURT', 'BILLIARDS', 'HOTEL MILAM', 'COMMERCE HOTEL', 'RAILROAD HOTEL', 'BOYD HOTEL', 'CITY DRUG', 'SPENCER DRUGS', 'CORNER DRUG STORE', 'PEOPLES PHARMACY', 'PENN DRUG CO.', 'ELITE CAFE', 'COFFEE SHOP', 'GREEN PARROT CAFE', 'THE BLUEBIRD CLUB', 'THE HARLEM GRILL', 'RECREATION CLUB', 'EASY LOANS', "HONEST JOE'S LOANS", 'PALACE POOL HALL', 'CHILI PARLOR', 'BLUE PLATE LUNCH', "MAE'S KITCHEN", 'ON THE AIR', 'BARBER SHOP', 'SHOE SHINE', 'GARAGE', 'BUS DEPOT', 'RED CROWN CABINS', 'PARADISE TEA ROOM']
for i, t in enumerate(NEON):
    s = slug(t); c = ('neon_red', 'neon_blue', 'neon_gold', 'neon_red', 'neon_green')[zlib.crc32(t.encode()) % 5]; e = INDEX.setdefault(t, {}); e['blade_neon'] = f'blade_{s}'; e['neon'] = f'neon_{s}'; piece(e['blade_neon'], 'sign', 'neon', meta=dict(text=t), t=t, color=c)(blade); piece(e['neon'], 'sign', 'neon', meta=dict(text=t), t=t, color=c)(neon_board)
for t in ('DISPATCH', 'ON THE AIR', 'HOTEL', 'PALACE'): INDEX[t]['roof'] = f'roofletters_{slug(t)}'; piece(INDEX[t]['roof'], 'sign', 'rooftop', meta=dict(text=t), t=t)(roof_letters)
for n, c in CELLS.items():
    def dec(p, c=c): u, v, w, h = c['uv']; W = c['metres']; H = W * h / w; face(p, -W / 2, W / 2, -H / 2, H / 2, -.010, 'decals', (u, 1 - v - h, w, h))
    piece(f'decal_{n}', 'decal', 'gold' if n.startswith(('gold', 'num')) else 'poster' if n.startswith(('poster', 'bill')) else 'advert' if n.startswith('ad_') else 'dirt', notes='Middle of the picture; float it on the wall')(dec)
def blank_board(p, w=2.5, h=.6): x, z = w / 2, h / 2; p.box(-x, x, -.05, 0, -z, z, 'trim', .003, grain=0); p.sweep([(-x, -.05, -z), (-x, -.05, z), (x, -.05, z), (x, -.05, -z)], [(-.02, 0), (-.01, .014), (.01, .022), (.02, .014), (.02, -.05), (0, -.05)], 'door_paint', closed=True, up=UPY)
piece('sign_board', 'sign', notes='Empty 2.5 x 0.6 m board for names that have no sign yet')(blank_board)
def shingle(p, i, w=1.3, h=.5):
    """Small board hanging from a bracket over the pavement; lettered on both sides."""
    p.tube([(0, 0, .42), (0, -w - .15, .42)], .014, 'iron', 8); t = np.linspace(0, 1, 14); p.tube(np.c_[0 * t, -.05 - .62 * t, .02 + .38 * np.sqrt(t)], .009, 'iron', 6); p.box(-.03, .03, -.012, 0, -.05, .5, 'iron', .003); [p.tube([(0, y, .42), (0, y, h / 2 - .02 + .04)], .004, 'iron', 6) for y in (-.25, -w + .05)]; pg = 'signs' if i < PER else 'signs2'
    with p.at(0, -w / 2 - .1, 0, 270): p.box(-w / 2, w / 2, -.016, .016, -h / 2, h / 2, 'rawwood', .004, grain=0); face(p, -w / 2 + .01, w / 2 - .01, -h / 2 + .13, h / 2 - .13, -.018, pg, cell_uv(i)); face(p, -w / 2 + .01, w / 2 - .01, -h / 2 + .13, h / 2 - .13, .018, pg, cell_uv(i), back=True)
for t in ('ROOMS', 'CAFE', 'WATCH REPAIR', 'SHOE SHINE', 'NOTARY PUBLIC', 'BARBER SHOP'): piece(f'shingle_{slug(t)}', 'sign', 'hanging', meta=dict(text=t), i=TEXTS.index(t))(shingle)
def barber_pole(p):
    p.box(-.07, .07, -.02, 0, -.06, .06, 'iron', .003); p.box(-.02, .02, -.18, 0, -.02, .02, 'iron', .003); n = 25; th = np.linspace(0, 2 * np.pi, n); z = np.linspace(-.38, .38, 40); T, Z = np.meshgrid(th, z, indexing='ij')
    for k, sl in enumerate(('porcelain', 'sign_red', 'porcelain', 'sign_blue')): a0 = k * np.pi / 2; w = np.linspace(0, np.pi / 2, 7); W, Z = np.meshgrid(w, z, indexing='ij'); a = a0 + W + Z * 9; p.grid(np.stack([.075 * np.cos(a), -.24 + .075 * np.sin(a), Z], -1), sl)
    for s in (-1, 1): p.lathe([(.05, 0), (.09, .02), (.09, .06), (.07, .08)] if s > 0 else [(.07, -.08), (.09, -.06), (.09, -.02), (.05, 0)], 'metal_trim', 0, -.24, s * .38, 22); 
    p.dome(0, -.24, .53, .085, 'bulb', 18, full=True)
mat('sign_red', None, 1., color='a82a20', rough=.3); mat('sign_blue', None, 1., color='1f3f86', rough=.3)
piece('barber_pole', 'sign', notes='Wall-hung, stripes modelled')(barber_pole)
def pawn_balls(p): p.tube([(0, 0, .2), (0, -.75, .2)], .018, 'iron', 8); p.tube([(0, 0, -.25), (0, -.4, .18)], .012, 'iron', 8); [(p.tube([(x, y, .2), (x, y, z + .1)], .008, 'iron', 6), p.dome(x, y, z, .13, 'gilt', 24, full=True)) for x, y, z in ((-.17, -.6, -.08), (.17, -.6, -.08), (0, -.6, -.32))]; p.tube([(-.17, -.6, .2), (.17, -.6, .2)], .012, 'iron', 8)
piece('pawn_balls', 'sign')(pawn_balls)
def clock(p, d=1.0, dbl=False):
    """Clock with moulded bezel; hands are nodes hand_h and hand_m, origin at the centre."""
    r = d / 2; p.at(0, 0, 0, R=rotx(90)).lathe([(r + .02, 0), (r + .02, .05), (r + .05, .07), (r + .05, .10), (r + .01, .13), (r - .03, .11), (r - .03, .08)], 'bronze', seg=48); p.stack.pop(); u, v, w, h = CELLS['clock_face']['uv']; face(p, -r + .01, r - .01, -r + .01, r - .01, -.08, 'decals', (u, 1 - v - h, w, h))
    for n, a, l, wd in (('hand_h', 305, .55, .045), ('hand_m', 60, .82, .03)): p.node(n, 0, -.095, 0); t = math.radians(a); q = A([math.sin(t), 0, math.cos(t)]); y = -.095 if n == 'hand_h' else -.105; p.bar(q * -.12 * r + (0, y, 0), q * l * r + (0, y, 0), wd * d, .006, 'iron', .001, up=UPY); p.node('body')
    p.at(0, -.11, 0, R=rotx(90)).lathe([(.025, 0), (.02, .012), (.001, .015)], 'bronze', seg=14); p.stack.pop()
piece('clock_face', 'sign', 'clock', notes='1 m dial')(clock)
def poster_case(p): p.box(-.42, .42, -.09, 0, -.62, .62, 'bronze', .01); p.sweep([(-.38, -.09, -.58), (-.38, -.09, .58), (.38, -.09, .58), (.38, -.09, -.58)], [(0, -.01), (0, .03), (.02, .04), (.05, .02), (.05, -.01)], 'bronze', closed=True, up=UPY); u, v, w, h = CELLS['poster_road']['uv']; face(p, -.36, .36, -.54, .54, -.092, 'decals', (u, 1 - v - h, w, h)); X, Z = np.meshgrid([-.38, .38], [-.58, .58], indexing='ij'); p.grid(np.stack([X, 0 * X - .118, Z], -1), 'glass')
piece('poster_case', 'sign', 'theatre')(poster_case)
def write_index():
    INDEX['TATE  BARBER'] = INDEX['TATE BARBER']
    json.dump(INDEX, open(ART + '/signs.json', 'w'), indent=1)
