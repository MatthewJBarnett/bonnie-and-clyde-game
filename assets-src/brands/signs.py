"""Every sign of the brands and shops: python3 assets-src/brands/signs.py [family ...] [--sheet out.jpg family]   (after logos.py is not needed; it draws its own)
Families: boards painted window enamel barn ghost neon globe door mailbox privy cutout roof. Output SourceArt/brands/signs/: atlases and signs.json.
boards and painted use the page and cell grid of the building kit (84 cells of 1024 x 192 on 4096), so the kit's meshes sign_text_* and wallsign_* carry them:
take mesh `kit_mesh` and put our page in its slot `kit_slot`. That is the hook in KIT.md, used without changing the kit."""
import sys, os, math, json, re, zlib, importlib.util
import numpy as np
from PIL import Image, ImageFilter
import logos_draw as D, logos_type as T, logos as L
from logos_draw import Board, A, hexc, noise, sm, mix
OUT = (os.path.join(os.environ['BC_SOURCEART'], 'brands') if os.environ.get('BC_SOURCEART') else D.OUT) + '/signs'; P = 4096; B = L.brands()
_s = importlib.util.spec_from_file_location('signtext', D.ROOT + '/assets-src/buildings/signtext.py'); KIT = importlib.util.module_from_spec(_s); _s.loader.exec_module(KIT)
SEC = L.SECOND
def key(t): return zlib.crc32(t.encode())
def town(i): return next((t for t in ('west_dallas', 'boise_city', 'deep_ellum', 'dallas', 'joplin', 'gibsland', 'kilgore', 'grapevine', 'stringtown') if i.startswith(t)), 'country')
ELLUM = re.compile(r'dallas_(elm|crowdus|deep|central|indiana|main)_')
# the sign painter of each place: letters he likes, paints on his shelf (ground, letter, accent), how long ago he came by
SHOP = dict(dallas=(('gothic', 'roman', 'deco', 'condensed', 'egyptian', 'latin', 'script', 'block'), .32), west_dallas=(('hand', 'gothic', 'showcard', 'stencil', 'hand'), .62), joplin=(('egyptian', 'tuscan', 'latin', 'condensed', 'gothic', 'roman', 'spencerian'), .5), gibsland=(('hand', 'latin', 'showcard', 'roman', 'script', 'hand'), .55), boise_city=(('gothic', 'latin', 'hand', 'condensed', 'tuscan'), .85), kilgore=(('condensed', 'block', 'showcard', 'stencil', 'gothic'), .3), grapevine=(('latin', 'roman', 'egyptian', 'script'), .45), stringtown=(('hand', 'gothic', 'rope', 'showcard'), .7), country=(('hand', 'latin', 'hand', 'gothic', 'showcard'), .75))
PAINT = [('#23382e', '#e8cf8e', '#b8432a'), ('#7a1f1a', '#f0e0b8', '#d9a944'), ('#1f2d44', '#efe3c4', '#c8502f'), ('#e9dfc6', '#8a2a1e', '#26343c'), ('#1b1a19', '#e0b95e', '#a83a26'), ('#ece2c8', '#1f3a5a', '#a8502a'), ('#39505c', '#f0e6cc', '#e0b95e'), ('#5a3a22', '#f0ddb0', '#8fa890'), ('#d8b25a', '#2a1c10', '#7a1f1a'), ('#e4dcc4', '#1e1c1a', '#1f4a38'), ('#a4442c', '#f3e6c6', '#2a211c'), ('#2c5a58', '#f0e4c3', '#d9913a'), ('#ded3b4', '#1f4a36', '#a4442c'), ('#4f2f3f', '#ecd9b4', '#b8923f'), ('#c8bb96', '#2b2622', '#8a2f22'), ('#6d7f63', '#f4ecd2', '#3a2a1c')]
def entry(x):
    """Text, small line, inks, lettering and wear of one building's sign."""
    b = B.get(x.get('brand')); tn = town(x['id']); k = key(x['text']); st, wear = SHOP['kilgore' if tn == 'dallas' and False else tn]
    if b: pal, s = D.inks(b['look']['colors']), b['look']['lettering']
    else: pal, s = D.inks(PAINT[k % len(PAINT)]), st[(k >> 5) % len(st)]
    if s == 'spencerian' and len(x['text']) > 15: s = 'roman'
    if s in ('script', 'blackletter') and len(x['text']) > 20: s = 'latin'
    if s in ('chalk', 'typewriter') and not b: s = 'gothic'
    return dict(text=x['text'], sub=x.get('sub', ''), pal=pal, st=s, wear=wear, brand=x.get('brand'), k=k)
def pics_ok(b): return b and D.PICS.get(b) and b not in ('gulp', 'quiet_friends')
def letters(b, text, st, box, ink=1, **kw): b.line(L.cased(text, st), st, *box, ink=ink, **kw)
def small(st): return {'thin': 'gothic', 'stencil': 'stencil'}.get(SEC[st], SEC[st])
def board(e, w=1024, h=192, ground=0):
    """A shop fascia. Nine layouts, by the painter's mood that day."""
    b = Board(w, h, 3, ground); k = e['k']; lay = (k >> 9) % 9; st, t, s = e['st'], e['text'], e['sub']; pale = D.lum(e['pal'][0]) > D.lum(e['pal'][1]); b.pale = pale; R = lambda x, y, ww, hh, i, r=0: b.poly(L.rr(x, y, ww, hh, r), i); fr = lambda i, wd, ink: b.stroke(L.rr(i, i, w - 2 * i, h - 2 * i), wd, ink, True)
    x0, x1 = 36, w - 36; pic = pics_ok(e['brand']) and len(t) < 32 and (k >> 3) % 4 != 0
    if st in L.CASED: y, H = 14, 158
    else: y, H = 34, 124
    if lay in (0, 5): fr(9, 5, 2)
    elif lay == 1: fr(7, 3, 2); fr(15, 2, 2); [b.poly(L.ell(x, yy, 9, 9, 5, 45, 405), 2) for x in (15, w - 15) for yy in (15, h - 15)]
    elif lay == 2 and not s: R(0, h - 20, w, 20, 2); H -= 12
    elif lay == 3: R(0, 0, 14, h, 2); R(w - 14, 0, 14, h, 2); R(20, 0, 4, h, 2); R(w - 24, 0, 4, h, 2)
    elif lay == 6: fr(10, 4, 1)
    elif lay == 7:  # corners cut by a scroll
        fr(9, 3, 2); [b.poly(L.ell(x, yy, 26, 26), 0) or b.stroke(L.ell(x, yy, 26, 26), 3, 2) for x in (9, w - 9) for yy in (9, h - 9)]; [b.stroke(L.rr(0, 0, w, h), 18, 0, True)]
    if pic:
        z = 150 / 100
        def put(cx, flip=1): b.pic(D.PICS[e['brand']], A([[z * flip, 0, cx - 75 * flip], [0, z, 21.]]))
        put(112); x0 = 206
        if len(t) < 13 and not re.search(r't\d', D.PICS[e['brand']]): put(w - 112, -1); x1 = w - 206
    bw = x1 - x0; dark = 3 if not pale else 2; kw = {}
    if lay in (1, 4, 7) and len(t) * 1024 < 17.5 * bw * 1.08 and st not in ('hand', 'chalk', 'deco', 'spencerian', 'rope'): kw = dict(shade=dark, off=8)
    if lay == 8 and len(t) < 18 and st in ('gothic', 'block', 'condensed', 'egyptian', 'latin'): kw = dict(outline=3 if not pale else 2)
    if lay == 5 and st not in L.CASED and len(t) < 22: kw['warp'] = lambda u: (0, .80 + .28 * (2 * u - 1) ** 2)
    if s:
        if lay == 2: R(0, 142, w, 50, 1 if pale else 2); H = 104 if st not in L.CASED else 122; y = 24 if st not in L.CASED else 10; sy, si = 153, (0 if pale else (1 if abs(D.lum(e['pal'][1]) - D.lum(e['pal'][2])) > 60 else 0))
        else: H = 92 if st not in L.CASED else 116; y = 28 if st not in L.CASED else 12; sy, si = 138, 1 if (k >> 14) % 2 else 2
        bar = lay == 2 and (1 if pale else 2); gap = lambda i: abs(D.lum(e['pal'][i]) - D.lum(e['pal'][bar or 0]))
        if gap(si) < 100: si = max((i for i in (0, 1, 2) if i != (bar or 0)), key=gap)  # often the trade stands here: it has to be read
        r = b.line(L.cased(s, small(st)), small(st), x0 + 30, sy, bw - 60, 27, ink=si, track=.07, squeeze=(.62, 1.35))
        if r and r[1] < bw * .55 and lay not in (2,): [R(r[0] - 74 if q < 0 else r[0] + r[1] + 14, sy + 11, 60, 4, 2) for q in (-1, 1)]
    letters(b, t, st, (x0, y, bw, H), **kw, squeeze=(.6, 1.45))
    if st == 'script' and not s: b.stroke(T.spline([[x0 + bw * .22, 168], [x0 + bw * .5, 160], [x0 + bw * .8, 164], [x0 + bw * .74, 172]]), A(np.linspace(9, 2, 28)), 2)
    return b
def rgb(b, pal): return np.asarray(b.color(pal))
def jit(k): return .75 + (k >> 7) % 50 / 100.
def draw_board(e): a = rgb(board(e), e['pal'])[..., :3]; r, ch = D.fade(a, e['k'] % 99991, min(1, e['wear'] * jit(e['k'])), '#8a7a66' if e['k'] % 2 else '#6d4530'); return Image.fromarray(r.astype('uint8'))
def quant(a): return (np.round(np.clip(a, 0, 255) / 8.5) * 8.5).astype('uint8')
def draw_painted(e):
    """The same name straight on the wall: white lead or a dark block, worn through to the brick."""
    k = e['k'] >> 3; block = k % 3 == 0; lt = e['pal'][1] if D.lum(e['pal'][1]) > 130 else e['pal'][0]; lt = lt if D.lum(lt) > 130 else hexc('#ece2ca'); dk = min(e['pal'][:2], key=D.lum); pal = [dk, lt, e['pal'][2] if D.lum(e['pal'][2]) > 105 else lt, dk * .5, (dk + lt) / 2]
    b = Board(1024, 192, 3, 0 if block else 9); st = 'gothic' if e['st'] in ('deco', 'spencerian', 'chalk', 'typewriter') else e['st']; s = e['sub']
    if block: b.stroke(L.rr(13, 13, 998, 166), 6, 1, True)
    letters(b, e['text'], st, (40, 24 if s else 30 if st not in L.CASED else 26, 944, (98 if s else 132) if st not in L.CASED else (116 if s else 136)), squeeze=(.6, 1.5), **({} if block or st in L.CASED else dict(shade=3, off=9)))
    if s: b.line(L.cased(s, small(st)), small(st), 90, 144, 844, 27, ink=1, track=.07, squeeze=(.62, 1.35))
    a = rgb(b, pal); al = D.ghost(a[..., 3], e['k'] % 99991, min(.95, e['wear'] * .8 * jit(e['k']) + .1)).astype('f4'); al[136:182] = np.maximum(al[136:182], a[136:182, :, 3] * (.8 if s else 0)); return Image.fromarray(np.dstack([a[..., :3], quant(al)]).astype('uint8'))
GOLD = [hexc(x) for x in ('#1c160c', '#d6ac54', '#ece6d6', '#4a3510', '#a9803a')]
def draw_window(e, w=1024, h=384):
    """Gold leaf on glass: black edge, shade, burnished middle."""
    b = Board(w, h, 3, 9); st, t, s = e['st'], e['text'], e['sub'] or e.get('motto', ''); k = e['k']; st = 'roman' if st in ('hand', 'chalk', 'typewriter', 'rope', 'stencil') else st; q = t.split(); two = len(t) > 15 and len(q) > 1 and st not in L.CASED
    if two: c = min(range(1, len(q)), key=lambda c: abs(len(' '.join(q[:c])) - len(' '.join(q[c:])))); rows = [' '.join(q[:c]), ' '.join(q[c:])]
    else: rows = [t]
    H = 96 if two else 150; warp = (lambda u: (46 * (1 - (2 * u - 1) ** 2), 1)) if k % 3 == 0 and not two and st not in L.CASED else None; y = 74 if warp else 40
    for i, r in enumerate(rows): letters(b, r, st, (60, y + i * (H + 22), w - 120, H if st not in L.CASED else H + 40), shade=0, off=9, outline=0, warp=warp, squeeze=(.7, 1.4))
    yy = y + len(rows) * (H + 22) + 14 + (26 if st in L.CASED else 0)
    if s: b.line(s.upper(), 'gothic', 90, yy, w - 180, 30, ink=2, track=.10, outline=0, squeeze=(.6, 1.2))
    if k % 2: [b.stroke(T.spline([[512 + z * 30, yy + 58], [512 + z * 110, yy + 48], [512 + z * 190, yy + 62], [512 + z * 260, yy + 54]]), A(np.linspace(8, 1.5, 28)), 1) for z in (-1, 1)]; b.poly(L.ell(512, yy + 56, 11, 11, 5, 0, 360), 1)
    a = rgb(b, GOLD).astype('f4'); hh, ww = a.shape[:2]; g = np.abs(a[..., :3] - GOLD[1]).sum(2) < 40; sh = 1 + .16 * np.sin(np.arange(ww) / 61.) + .08 * noise('grain', hh, ww, k % 999); a[..., :3] = np.where(g[..., None], a[..., :3] * sh[..., None], a[..., :3]); f = sm(2.3, 2.5, noise('flake', hh, ww, k % 9973)); return Image.fromarray(np.clip(np.dstack([a[..., :3], a[..., 3] * (1 - .9 * f)]), 0, 255).astype('uint8'))
def bent(b, k): return dict(text=b['name'].upper(), sub='', st=b['look']['lettering'], pal=D.inks(b['look']['colors']), brand=b['id'], k=k, wear=.4)
def short(b): return [n for n in L.MARKS[b['id']][1] if n != '.']
def fit(t, n): return t if len(t) <= n else ''
def pick(b, n, k): o = [s for s in [b['motto']] + b['slogans'] if len(s) <= n and s[0] != '(']; return o[k % len(o)] if o else ''
def split2(t):
    q = t.split(); 
    if len(q) < 2 or len(t) < 24: return [t]
    c = min(range(1, len(q)), key=lambda c: abs(len(' '.join(q[:c])) - len(' '.join(q[c:])))); return [' '.join(q[:c]), ' '.join(q[c:])]
def lockup(b, br, x, y, w, h, k, sl, shade=3):
    """Picture, name, line of business and slogan in a wide field: used by enamel, barns, ghosts, trucks."""
    n = [L.cased(z, br['look']['lettering'] if i == 0 else SEC[br['look']['lettering']]) for i, z in enumerate(short(br))]; st = br['look']['lettering']; pale = D.lum(D.inks(br['look']['colors'])[0]) > D.lum(D.inks(br['look']['colors'])[1]); b.pale = pale; shade = shade if not pale else None; pz = min(h * .86, w * .34); pic = pics_ok(br['id']); side = k % 2
    if pic: z = pz / 100; px = x if not side else x + w - pz; b.pic(D.PICS[br['id']], A([[z, 0, px], [0, z, y + (h - pz) / 2]])); x, w = (x + pz + w * .03, w - pz - w * .03) if not side else (x, w - pz - w * .03)
    tw = len(n) < 2 and len(n[0]) > 14 and ' ' in n[0]; n = [z.strip() for z in split2(n[0] + ' ' * 24)] if tw else n; big = h * (.34 if tw else .40 if len(n) > 1 else .46 if sl else .7); letters(b, n[0], st, (x, y + h * (.02 if st in L.CASED else .06), w, big * (1.2 if st in L.CASED else 1)), shade=shade, off=big * .07, squeeze=(.55, 1.5)); yy = y + h * .56
    if tw: letters(b, n[1], st, (x, y + h * .42, w, big), shade=shade, off=big * .07, squeeze=(.55, 1.5)); yy = y + h * .82
    elif len(n) > 1: b.line(n[1], SEC[st], x + w * .04, yy, w * .92, h * .15, ink=1, track=.05, squeeze=(.6, 1.4)); yy += h * .22
    if sl:
        R = split2(sl.upper()) if h > 330 else [sl.upper()]; hh = min(h * .11, (y + h - yy) / len(R) * .74); c = 2 if abs(D.lum(D.inks(br['look']['colors'])[2]) - D.lum(D.inks(br['look']['colors'])[0])) > 84 else 1
        [b.line(r, 'gothic' if st not in ('gothic', 'condensed') else 'latin', x + w * .02, yy + i * hh * 1.34, w * .96, hh, ink=c, track=.06, squeeze=(.5, 1.3)) for i, r in enumerate(R)]
def draw_enamel(e, w=1024, h=512):
    br = B[e['brand']]; k = e['k']; b = Board(w, h, 3, 9); shp = k % 4; pal = D.inks(br['look']['colors'])
    if shp == 0: O = L.rr(6, 6, w - 12, h - 12, 26)
    elif shp == 1: O = L.ell(w / 2, h / 2, w / 2 - 6, h / 2 - 6, 120)
    elif shp == 2: O = np.r_[L.rr(6, 46, w - 12, h - 92, 40)]
    else: O = A([[60, 6], [w - 60, 6], [w - 6, 60], [w - 6, h - 60], [w - 60, h - 6], [60, h - 6], [6, h - 60], [6, 60]], float)
    b.poly(O, 1); c = [w / 2, h / 2]; b.poly(c + (O - c) * [1 - 26 / w, 1 - 26 / h], 0); b.stroke(c + (O - c) * [1 - 46 / w, 1 - 46 / h], 3, 2, True); m = 150 if shp == 1 else 52; my = 92 if shp in (1, 2) else 48; lockup(b, br, m, my, w - 2 * m, h - 2 * my, k, pick(br, 34, k)); [b.poly(L.ell(x, y, 8, 8), 9) for x, y in (((w / 2, 30), (w / 2, h - 30)) if shp == 1 else ((34, 70), (w - 34, 70), (34, h - 70), (w - 34, h - 70)))]
    a = rgb(b, pal); r, iron, hole = D.chips(a[..., :3], a[..., 3], k % 9973, .2 + k % 9 / 11, 5 if k % 4 == 1 else 0); return Image.fromarray(np.dstack([r, np.where(hole, 0, a[..., 3])]).astype('uint8'))
def draw_barn(e, w=2048, h=1024, plank=True):
    br = B[e['brand']]; k = e['k']; pal = D.inks(br['look']['colors']); b = Board(w, h, 2, 0); b.stroke(L.rr(24, 24, w - 48, h - 48), 16, 1, True); k % 2 and b.stroke(L.rr(52, 52, w - 104, h - 104), 5, 2, True); lockup(b, br, 110, 110, w - 220, h - 220, k, e['sub'] or pick(br, 50, k)); a = rgb(b, pal)[..., :3]; r, ch = D.fade(a, k % 9973, .55 + k % 5 / 12, '#7d7468', '#a9967a'); al = 232 - 215 * ch
    if plank: x = np.arange(w); g = (x % 85.3 < 3); al = al * np.where(g, .35, 1)[None]; r = r * (1 + .05 * np.random.default_rng(k).normal(size=26)[(x // 85.4).astype(int)])[None, :, None]
    al = al * (1 - .5 * sm(.8, 2.2, noise('run', h, w, k % 991))); return Image.fromarray(np.dstack([np.clip(r, 0, 255), quant(al)]).astype('uint8'))
def draw_roof(e, w=2048, h=1024): return draw_barn(e, w, h, False)
def draw_ghost(e, w=1024, h=1024):
    """A wall painted twice. The older name, often a rival's, shows through the newer one."""
    br = B[e['brand']]; k = e['k']; old = B.get(next((r for r in br['rivals'] if r in L.MARKS and r in B), None)); outs = []
    for q, (z, amt, dy) in enumerate(((old, .92, .10), (br, .72, 0))):
        if not z: continue
        b = Board(w, h, 2, 0); b.stroke(L.rr(20, 20, w - 40, h - 40), 10, 1, True); pal = D.inks(z['look']['colors']); st = z['look']['lettering']; n = [L.cased(v, st if i == 0 else SEC[st]) for i, v in enumerate(short(z))]; b.pale = D.lum(pal[0]) > D.lum(pal[1])
        if q and pics_ok(z['id']): b.pic(D.PICS[z['id']], A([[4.3, 0, w / 2 - 215], [0, 4.3, 74.]]))
        yy = 90 if not q else 540; letters(b, n[0], st, (56, yy, w - 112, 200 if st in L.CASED else 176), squeeze=(.5, 1.6), shade=None if b.pale else 3); len(n) > 1 and b.line(n[1], SEC[st], 90, yy + 204, w - 180, 82, squeeze=(.55, 1.4)); sl = split2(pick(z, 34, k).upper()); [b.line(r, 'gothic', 90, yy + 318 + i * 62, w - 180, 48, ink=1, track=.06, squeeze=(.5, 1.3)) for i, r in enumerate(sl)]
        a = rgb(b, pal).astype('f4'); lt = max(pal[:2], key=D.lum); isl = np.clip((a[..., :3] @ [.3, .59, .11] - D.lum(pal[0])) / (D.lum(pal[1]) - D.lum(pal[0]) + 1e-6), 0, 1); isl = isl if D.lum(pal[1]) > D.lum(pal[0]) else 1 - isl; base = 255 * (.42 + .55 * isl)  # white lead outlives the colour round it
        c = a[..., :3] * .72 + hexc('#a08d76') * .28; al = D.ghost(base, k % 991 + q * 37, amt).astype('f4')
        if q:  # the name and the trade stay readable from across the street, whatever the weather did to the rest
            ink = np.clip(1 - np.abs(a[..., :3] - pal[1]).sum(2) / 120, 0, 1); r_ = np.arange(h); r_ = (sm(430, 545, r_) * (1 - sm(815, 930, r_)))[:, None]; lift = np.where(ink > .3, np.maximum(al, ink * (232 - 40 * np.clip(noise('mid', h, w, k % 89), 0, 1))), np.maximum(al, 118 if abs(D.lum(pal[1]) - D.lum(pal[0])) > 60 else 165)); al = al + (lift - al) * r_
            c = np.where((ink > .3)[..., None], c + (pal[1] * .94 - c) * r_[..., None], c * (1 + ((.82 if D.lum(pal[1]) > D.lum(pal[0]) else 1.08) - 1) * r_[..., None]))
        outs.append((c, al))
    c, al = outs[-1]; al = al / 255
    if len(outs) > 1: c0, a0 = outs[0]; a0 = a0 / 255 * .36; o = al + a0 * (1 - al); c = (c * al[..., None] + c0 * (a0 * (1 - al))[..., None]) / np.maximum(o, 1e-4)[..., None]; al = o
    Y, X = np.mgrid[0:h, 0:w]; row = (Y % 26.7) < 3.4; head = ((X + (np.floor(Y / 26.7) % 2) * 41) % 82) < 3.4; al = al * np.where(row | head, .45, 1); return Image.fromarray(np.dstack([np.clip(c, 0, 255), quant(al * 255)]).astype('uint8'))
# ---- neon
GAS = dict(red='#ff4a1c', blue='#4aa8ff', gold='#ffb02e', green='#4dff9a', rose='#ff6fa8', white='#dfe9ff'); GCOL = dict(neon='red')
FAIL = dict(gold_lung=['G', 'LEAF', 'OLD LUNGS'], radiant_subscription=['DIA', '', 'RANT TEMPLE'], tooth_fairway=['LESS', '', 'PAIN PURDY'], economy_arms=['E', 'OMY', 'CON ARMS'], derrick_arms=['EL', '', 'HOT GUSHER'], jolt_cola=['WHIZZ', '', 'BANG'], hats_off=['T', '', 'HATERS'], slumbereze=['S', 'EZE', 'LUMBER'], star_of_nowhere=['GAS', '', 'LAST CHANCE'], drowse_agency=['E', '', 'DROWS'], throatsman=['THR', 'SMAN', 'OAT'], ott_west=['THE ', '', 'OTHER OTT\'S'])
def tubes(text, st, x, y, w, h):
    """Centre lines of the glass for a line of letters, fitted to a box. [(letter index, polyline)]"""
    o = []; cx = 0.
    if st in L.CASED[:2]:
        t = L.cased(text, 'script')
        for i, c in enumerate(t):
            if c == ' ': cx += .34; continue
            if c in T.SCR:
                ww, S = T.SCR[c]
                for s in S: q = T.spline(s); o.append((i, np.c_[q[:, 0] + cx + .32 * q[:, 1], q[:, 1]]))
            elif c in T.SK: ww = T.SK[c][0] * .6; o += [(i, q * [.6, .8] + [cx, 0]) for q in skel(c)]
            cx += ww
    else:
        cond = st == 'condensed' or len(text) > 13
        for i, c in enumerate(text.upper()):
            if c == ' ': cx += .42; continue
            wd = T.SK.get(c, (0,))[0] * (.62 if cond else .84); o += [(i, q * [max(wd, .02), 1] + [cx, 0]) for q in skel(c)]; cx += wd + (.24 if cond else .28)
    if not o: return []
    al = np.concatenate([q for _, q in o]); lo, hi = al.min(0), al.max(0); k = min(h / max(1, hi[1] - lo[1]), w / (hi[0] - lo[0])); kx = min(w / (hi[0] - lo[0]), k * 1.25); W = (hi[0] - lo[0]) * kx; return [(i, np.c_[x + (w - W) / 2 + (q[:, 0] - lo[0]) * kx, y + h / 2 + ((hi[1] + lo[1]) / 2 - q[:, 1]) * k]) for i, q in o]
def skel(c):
    r = []
    for s in T.SK.get(c, T.SK['.'])[1]:
        s = s.lstrip('tT'); d = s[0] == 'd'; s = s.lstrip('d'); p = s.split(); Q = A([[float(v) for v in z.rstrip('*').split(',')] for z in p]); r.append(np.r_[Q, Q + [.03, .03]] if len(Q) < 2 else T.rounded(Q, [z.endswith('*') for z in p], 'e'))
    return r
def neon(e, w=1024, h=1024):
    """The sign in daylight (painted sheet metal, grey glass) and its light: colour of each tube, and a mask: red = steady, green = letters that fail, blue = parts that chase or blink."""
    br = B[e['brand']]; k = e['k']; n = short(br); pal = D.inks(br['look']['colors']); st = br['look']['lettering']; ss = 2; dk = min(pal[:2], key=D.lum); box = [dk * .55 + 10, hexc('#d9d2c0'), dk * .9 + 14, dk * .3 + 5, dk * .7 + 30]; b = Board(w, h, ss, 9); q = split2(n[0] + ' ' * 24)  if len(n) < 2 and len(n[0]) > 11 and ' ' in n[0] else n; two = len(q) > len(n); n = [z.strip() for z in q]; tl = len(n) > 1; has = pics_ok(br['id']); f = FAIL.get(br['id'])
    y0 = 24 if has else 250; O = L.rr(20, y0, w - 40, h - 2 * y0, (10, 60, 150)[k % 3]); b.poly(O, 3); c = O.mean(0); b.poly(c + (O - c) * .975, 0); tub = []; g = list(GAS); c1 = g[k % 4]; c2 = g[(k // 4 % 3 + k % 4 + 1) % 6]; c3 = g[(k // 13) % 6]
    ty = 560 if has else 330; hs = 160 if two else 170 if tl else 230; q = tubes(n[0], st, 90, ty, w - 180, hs); fl = set(); s0 = L.cased(n[0], 'script') if st in L.CASED[:2] else n[0].upper()
    if f:
        for part in f[:2]:
            u = s0.upper()
            if part and part in u: a = u.rindex(part) if br['id'] == 'drowse_agency' else u.index(part, 4 if br['id'] == 'economy_arms' else 0); fl |= set(range(a, a + len(part)))
    tub += [(P_, c1, 1 if i in fl else 0) for i, P_ in q]
    if tl:
        s1 = L.cased(n[1], 'script').upper() if two and st in L.CASED[:2] else n[1].upper(); fl2 = set()
        if f:
            for part in f[:2]:
                if part and part in s1 and part not in s0.upper(): a = s1.index(part); fl2 |= set(range(a, a + len(part)))
        tub += [(P_, c2, 1 if i in fl2 else 0) for i, P_ in (tubes(n[1], st, 130, ty + hs + 36, w - 260, 160) if two else tubes(n[1], 'gothic', 150, ty + hs + 50, w - 300, 88))]
    B1 = c + (O - c) * .93; tub.append((B1 if np.allclose(B1[0], B1[-1]) else np.r_[B1, B1[:1]], c3, 2)); ex = Image.new('L', (w * ss, h * ss)); 
    for P_, _, _ in tub[:-1]: b.stroke(P_, 26, 2)  # painted letters behind the glass
    pm = None
    if has:
        pb = Board(w, h, ss, 0); pb.pale = False; pb.pic(D.PICS[br['id']], A([[4.5, 0, w / 2 - 225], [0, 4.5, 76.]]), {2: 1}); m = pb.im.point(lambda v: 255 if v == 1 else 0); b.im.paste(2, (0, 0), m); s = m.filter(ImageFilter.GaussianBlur(5)).point(lambda v: 255 if v > 127 else 0); pm = np.asarray(s.filter(ImageFilter.MaxFilter(11)), 'f4') - np.asarray(s.filter(ImageFilter.MinFilter(5)), 'f4')
    day = rgb(b, box).astype('f4'); lay = {}
    for P_, col, grp in tub:
        im = lay.setdefault((col, grp), Image.new('L', (w * ss, h * ss))); bb = Board(1, 1, ss); bb.im = im; bb.d = D.ImageDraw.Draw(im); bb.stroke(P_, 9, 255)
    down = lambda im: np.asarray(im.resize((w, h), Image.BOX), 'f4') / 255; light = np.zeros((h, w, 3), 'f4'); mask = np.zeros((h, w, 3), 'f4'); glass = np.zeros((h, w), 'f4')
    if pm is not None: lay[(c2 if tl else c3, 0)] = Image.fromarray(np.maximum(np.asarray(lay.get((c2 if tl else c3, 0), Image.new('L', (w * ss, h * ss)))), pm.astype('uint8')))
    for (col, grp), im in lay.items(): m = down(im); light = np.maximum(light, m[..., None] * hexc(GAS[col])); mask[..., grp] = np.maximum(mask[..., grp], m); glass = np.maximum(glass, m)
    a = day[..., 3:]; r, iron, _ = D.chips(day[..., :3], a[..., 0], k % 997, .35); r = mix(r, hexc('#b9bdb4'), glass * .82); sh = np.roll(glass, (7, 5), (0, 1)); r = r * (1 - .35 * np.clip(sh - glass, 0, 1))[..., None]; return Image.fromarray(np.dstack([r, a[..., 0]]).astype('uint8')), Image.fromarray(light.astype('uint8')), Image.fromarray((mask * 255).astype('uint8')), dict(tubes=[dict(group=('steady', 'fails', 'chase')[g_], gas=c_, line=[[round(float(x) / w, 4), round(float(y) / h, 4)] for x, y in P_[::2 if len(P_) > 9 else 1]]) for P_, c_, g_ in tub], reads_when_failing=f[2] if f else None)
def draw_globe(e, s=1024):
    """Milk glass on top of a pump: lit from inside, so the ground stays white."""
    br = B[e['brand']]; k = e['k']; q = D.inks(br['look']['colors']); wh = hexc('#f4efe0'); dk = sorted(q[:3], key=D.lum); lt = dk[1] if D.lum(dk[1]) < 150 else dk[0]; pal = [wh, dk[0], lt if D.lum(lt) < 165 else dk[0] * .6 + wh * .4, dk[0] * .6, (dk[0] + wh) / 2]; b = Board(s, s, 2, 9); b.pale = True; b.poly(L.ell(512, 512, 506, 506, 160), 0); b.stroke(L.ell(512, 512, 478, 478, 160), 26, 2, True); b.stroke(L.ell(512, 512, 446, 446, 160), 6, 1, True); n = short(br)
    if e.get('back'): R = split2(pick(br, 40, 0).upper()); [b.line(r, 'gothic', 120 if len(R) > 1 else 100, 400 + i * 130 if len(R) > 1 else 450, 1024 - 240, 96, ink=1, squeeze=(.5, 1.3)) for i, r in enumerate(R)]; b.pic('*_star 50 50 100', A([[1.6, 0, 432], [0, 1.6, 190.]]), {1: 2}); b.pic('*_star 50 50 100', A([[1.6, 0, 432], [0, 1.6, 690.]]), {1: 2})
    else:
        st = br['look']['lettering']; st = 'egyptian' if st in L.CASED else st; b.arc(n[0].upper(), st, 512, 512, 318, 104, -90, min(190, 40 + 13 * len(n[0])), 1); b.pic(D.PICS[br['id']], A([[4.6, 0, 282], [0, 4.6, 290.]])); len(n) > 1 and b.arc(n[1].upper(), 'gothic', 512, 512, 338, 72, 90, min(130, 26 + 11 * len(n[1])), 1, inside=True)
    a = rgb(b, pal).astype('f4'); Y, X = np.mgrid[0:s, 0:s] / s - .5; a[..., :3] *= (1.03 - .5 * (X * X + Y * Y))[..., None]; a[..., :3] *= (1 + .012 * noise('lo', s, s, k % 97))[..., None]; a[..., :3] = mix(a[..., :3], hexc('#6d5a3c'), np.clip(sm(.33, .5, Y) * (.4 + .3 * noise('mid', s, s, k % 83)), 0, .6)); return Image.fromarray(np.clip(a, 0, 255).astype('uint8'))
def draw_door(e, w=1024, h=512):
    """Lettering for a truck or car door: transparent ground, one light and one accent paint, chalked at the edges by weather."""
    br = B[e['brand']]; k = e['k']; q = D.inks(br['look']['colors']); lt = max(q[:3], key=D.lum); lt = lt if D.lum(lt) > 140 else hexc('#efe4c6'); ac = sorted(q[:3], key=D.lum)[1]; ac = ac if D.lum(ac) > 132 or (ac[0] > 190 and ac[2] < 60) else lt * .84; pal = [hexc('#1a1816'), lt, ac, hexc('#1a1714'), lt * .6]; b = Board(w, h, 3, 9); n = short(br); st = br['look']['lettering']; t = L.cased(n[0], st)
    arch = len(t) > 6 and st not in L.CASED; letters(b, t, st, (50, 120 if arch else 44, w - 100, 120 if arch else 170), shade=3, off=7, warp=(lambda u: (74 * (1 - (2 * u - 1) ** 2), 1)) if arch else None, squeeze=(.6, 1.4))
    if pics_ok(br['id']): b.pic(D.PICS[br['id']], A([[1.7, 0, 427], [0, 1.7, 226 if not arch else 214.]]), {0: 9})
    len(n) > 1 and b.line(n[1].upper(), 'gothic', 150, 404 if pics_ok(br['id']) else 280, w - 300, 38, ink=2, track=.06, squeeze=(.6, 1.2)); tn = br.get('town') or ''; ph = 100 + k % 799; b.line(((tn.replace('_', ' ').upper() + '  ·  ') if tn else '') + f'PHONE {ph}', 'gothic', 250, 462, w - 500, 25, ink=1, track=.1, squeeze=(.6, 1.1)); a = rgb(b, pal); return Image.fromarray(np.dstack([a[..., :3], D.ghost(a[..., 3], k % 997, .3 + k % 4 / 12)]).astype('uint8'))
def draw_mailbox(e, w=512, h=128):
    b = Board(w, h, 3, 9); k = e['k']; st = ('hand', 'hand', 'stencil', 'latin', 'showcard', 'chalk')[k % 6]; col = ('#1d1a18', '#f0e6cc', '#7a1f1c', '#22344a', '#1d1a18')[k // 6 % 5]; letters(b, e['text'], st, (18, 34, w - 36, 58), squeeze=(.62, 1.15), align=0); a = rgb(b, [hexc(col)] * 5); return Image.fromarray(np.dstack([a[..., :3], D.ghost(a[..., 3], k % 997, .2 + k % 5 / 14)]).astype('uint8'))
def draw_privy(e, w=512, h=256):
    b = Board(w, h, 3, 9); k = e['k']; st = ('hand', 'chalk', 'hand', 'showcard')[k % 4]; col = ('#f0e8d4', '#efe9da', '#7a2a1c', '#e8d9a8')[k % 4]; q = split2(e['text']) if len(e['text']) > 13 and ' ' in e['text'] else [e['text']]
    if len(q) == 1 and len(e['text']) > 13 and ' ' in e['text']: z = e['text'].split(); c = (len(z) + 1) // 2; q = [' '.join(z[:c]), ' '.join(z[c:])]
    s = e['sub'].upper(); H = 74 if len(q) > 1 else 104; [letters(b, r, st, (20, 18 + i * 90, w - 40, H), squeeze=(.55, 1.2)) for i, r in enumerate(q)]; s and b.line(s, st, 60, 206, w - 120, 34, squeeze=(.55, 1.1)); a = rgb(b, [hexc(col)] * 5); return Image.fromarray(np.dstack([a[..., :3], D.ghost(a[..., 3], k % 997, .4)]).astype('uint8'))
def draw_gate(e, w=1024, h=192): b = Board(w, h, 3, 0); k = e['k']; pal = D.inks([('#8f7f68', '#241d17'), ('#d8cfb8', '#3a2018'), ('#5a4c3c', '#e8dcc0'), ('#9aa090', '#1d1a18')][k % 4]); letters(b, e['text'], ('hand', 'hand', 'chalk')[k % 3] if D.lum(pal[0]) < 110 else 'hand', (34, 40, w - 68, 104), squeeze=(.5, 1.1)); a, ch = D.fade(rgb(b, pal)[..., :3], k % 997, .8, '#77695a'); return Image.fromarray(a.astype('uint8'))
CUT = {'boot': ('shoe_enough', 'e2 0 0 0 0; b1 34,10 62,12 62,44 82,60 94,72 92,84 40,84 32,82 30,50; r1 28 84 66 7 2; r1 28 86 18 10; l0 2 44,20 60,22; l0 2 44,29 60,31; l0 2 44,38 60,40; l0 2 48,48 63,48'), 'tooth': ('tooth_fairway', '*_tooth 50 50 100'), 'key': ('stay_put_jails', '*_key 50 50 100'), 'hat': ('hats_off', '*_hat 50 50 100'), 'umbrella': ('noah_umbrellas', '*_umb 50 50 100'), 'burger_left': ('ott_east', '*_burger 50 50 100; e0 26 34 4.4 4.4; e1 24.6 34 2 2'), 'burger_right': ('ott_west', '*_burger 50 50 100 f; e0 74 34 4.4 4.4; e1 75.4 34 2 2'), 'teapot': ('blue_monday', '*_teapot 50 46 100'), 'ham': ('ham_what', '*_ham 50 50 100'), 'glasses': ('tru_view_eyes', 'a1 7 28 50 20 0 360; a1 7 72 50 20 0 360; s1 6 47,46 50,43 53,46'), 'hen': ('red_hen', '*_hen 52 50 98'), 'padlock': ('strongroom_safe', '*_padlock 50 48 98'), 'palm': ('madame_fortuna_co', '*_palm 50 50 98'), 'bed': ('goodnight_motel', '*_bed 50 50 100'), 'cup': ('percolator_pete', '*_cup 46 50 96'), 'coin': ('friendly_neighbor', '*_coin 50 50 100')}
def draw_cutout(e, s=512):
    """Sheet-iron shapes hung over a shop door by those whose customers cannot be bothered to read."""
    bid, src = CUT[e['text']]; pal = D.inks(B[bid]['look']['colors']); 
    if D.lum(pal[1]) < 90 and e['text'] != 'tooth': pal[0], pal[1] = pal[1], hexc('#d9b25e')
    if e['text'] == 'tooth': pal[0], pal[1] = hexc('#a8a08c'), hexc('#f2ead8')
    b = Board(s, s, 3, 9); b.pic(src, A([[4.7, 0, 21], [0, 4.7, 24.]])); [b.poly(L.ell(x, 14, 5, 5), 9) for x in ()]; a = rgb(b, pal); r, iron, hole = D.chips(a[..., :3], a[..., 3], e['k'] % 997, .5); return Image.fromarray(np.dstack([r, a[..., 3]]).astype('uint8'))
FAM = dict(boards=(1024, 192, draw_board, 'jpg'), painted=(1024, 192, draw_painted, 'png'), window=(1024, 384, draw_window, 'png'), enamel=(1024, 512, draw_enamel, 'png'), barn=(2048, 1024, draw_barn, 'png'), roof=(2048, 1024, draw_roof, 'png'), ghost=(1024, 1024, draw_ghost, 'png'), neon=(1024, 1024, neon, 'png'), globe=(1024, 1024, draw_globe, 'png'), door=(1024, 512, draw_door, 'png'), mailbox=(512, 128, draw_mailbox, 'png'), gate=(1024, 192, draw_gate, 'jpg'), privy=(512, 256, draw_privy, 'png'), cutout=(512, 512, draw_cutout, 'png'))
METRES = dict(boards=[3.84, .72], painted=[5., .94], window=[1.6, .6], enamel=[.9, .45], barn=[7., 3.5], roof=[8., 4.], ghost=[5., 5.], neon=[2.2, 2.2], globe=[.42, .42], door=[.8, .4], mailbox=[.44, .11], gate=[1.4, .26], privy=[.7, .35], cutout=[.8, .8])
def jobs():
    N = D.data('building_names'); N = N if isinstance(N, list) else list(N.values()); J = {f: {} for f in FAM}; use = {}
    def add(f, name, e, bid=None):
        J[f].setdefault(name, e)
        if bid: use.setdefault(bid, {})[f] = name
    for x in N:
        e = entry(x); s = x['surface']; nm = x['text'] + ('|' + x['sub'] if x.get('sub') else '')
        if s == 'sign': add('boards', nm, e, x['id']); add('painted', nm, e, x['id']); (e['k'] % 5 == 0 and len(e['text']) < 30) and add('window', nm, e, x['id'])
        elif s == 'mailbox': add('mailbox', x['text'], e, x['id']); x.get('gate') and add('gate', x['gate'], dict(text=x['gate'], sub='', k=key(x['gate'])), x['id'])
        elif s == 'barn': add('barn', x['brand'], e, x['id'])
        else: add('privy', nm, e, x['id'])
    for i, b in B.items():
        if i not in L.MARKS or L.MARKS[i][1] == ['.']: continue
        k = key(i); e = lambda t: dict(bent(b, k), text=t); full = ' '.join(short(b)).upper()
        for a in b['appears']:
            if a == 'board': add('boards', i, dict(e(short(b)[0].upper() if len(full) > 26 else full), sub=short(b)[1].upper() if len(full) > 26 and len(short(b)) == 2 else pick(b, 40, k).upper(), wear=.45)); add('painted', i, J['boards'][i])
            if a == 'gilt': add('window', i, dict(e(short(b)[0].upper()), sub=(short(b) + [''])[1].upper() or pick(b, 34, k).upper()))
            if a in ('enamel', 'ghost', 'neon'): add(a, i, e(''))
            if a == 'barn': add('barn', i, e('')); k % 6 == 0 and add('roof', i, dict(e(''), k=k + 1))
            if a in ('truck', 'door'): add('door', i, e(''))
        if b['kind'] == 'petrol': add('globe', i, e('')); add('globe', i + '.back', dict(e(''), back=1))
    for c in CUT: add('cutout', c, dict(text=c, k=key(c)))
    return J, use
MORE = 20      # number of the first page of signs_2.json
def more():
    """--more: only what signs.json does not have yet, on pages of their own (from T_<family>_20_BC on) with a list of their own, signs_2.json. Nothing that is there is drawn or written again.
    Whoever reads signs.json reads signs_2.json as well. The next whole run draws everything on the common pages; then delete signs_2.json and its pages."""
    J, use = jobs(); had = json.load(open(OUT + '/signs.json')); sets = {}; TX = KIT.TEXTS; news = {}
    for f in FAM:
        w, h, fn, ext = FAM[f]; K = [k for k in J[f] if k not in had['sets'].get(f, {}).get('items', {})]; c, r = P // w, P // h; items = {}
        if not K: continue
        if f == 'neon': print('neon needs a whole run:', K); continue
        for pg in range((len(K) + c * r - 1) // (c * r)):
            ks = K[pg * c * r:(pg + 1) * c * r]; H = P if f in ('boards', 'painted') else h * 2 ** math.ceil(math.log2((len(ks) + c - 1) // c)); im = Image.new('RGB' if ext == 'jpg' else 'RGBA', (P, H), '#7d7263' if ext == 'jpg' else (0, 0, 0, 0))
            for j, k in enumerate(ks):
                o = fn(J[f][k]); o, d = (o[0], o[3]) if isinstance(o, tuple) else (o, {}); x, y = j % c * w, j // c * h; im.paste(o, (x, y)); items[k] = dict(page=MORE + pg, uv=[x / P, y / H, w / P, h / H], brand=J[f][k].get('brand'), **d)
                if f in ('boards', 'painted') and j < len(TX): items[k].update(kit_mesh=('sign_text_' if f == 'boards' else 'wallsign_') + KIT.slug(TX[j]), kit_slot='signs' if f == 'boards' else 'wallpaint')
            name = f'T_{f}_{MORE + pg}_BC.{ext}'; im.save(f'{OUT}/{name}', **(dict(quality=92, subsampling=0) if ext == 'jpg' else dict(compress_level=5))); print(name, len(ks), flush=True)
        sets[f] = dict(texture=f'T_{f}_<page>_BC.{ext}', cell=[w, h], metres=METRES[f], items=items); news.update({b: 1 for b, v in use.items() if v.get(f) in items})
    json.dump(dict(sets=sets, buildings={b: use[b] for b in sorted(news)}), open(OUT + '/signs_2.json', 'w'), indent=0)
def main():
    if '--more' in sys.argv: return more()
    a = sys.argv[1:]; J, use = jobs(); sh = None
    if '--sheet' in a: i = a.index('--sheet'); sh = a[i + 1]; a = a[i + 2:]; f = a[0]; w, h, fn, _ = FAM[f]; K = [k for k in J[f] if len(a) < 2 or k in a[1:]]; K = K if len(K) <= 40 else [K[int(j)] for j in np.linspace(0, len(K) - 1, 40)]; O = []; [O.extend(r[:3] if isinstance(r, tuple) else [r]) for r in (fn(J[f][k]) for k in K)]; cw = {4096 // w: w for _ in (0,)} and max(200, min(620, w // 2 if w < 1100 else 600)); D.sheet(O, max(1, 1900 // cw), (cw, cw * h // w), '#7d5344' if f in ('painted', 'ghost') else '#5d5348').save(sh, quality=88); return
    os.makedirs(OUT, exist_ok=True); p = OUT + '/signs.json'; I = json.load(open(p)) if os.path.exists(p) else {}; I.setdefault('sets', {}); TX = KIT.TEXTS
    for f in [x for x in a if x in FAM] or list(FAM):
        w, h, fn, ext = FAM[f]; c, r = P // w, P // h; per = c * r; items = {}; K = list(J[f]); pages = (len(K) + per - 1) // per
        for old in os.listdir(OUT):
            if re.fullmatch(rf'T_{f}_\d+_\w+\.\w+', old): os.remove(f'{OUT}/{old}')
        for pg in range(pages):
            ks = K[pg * per:(pg + 1) * per]; H = P if f in ('boards', 'painted') else h * 2 ** math.ceil(math.log2((len(ks) + c - 1) // c)); M = 'RGB' if ext == 'jpg' else 'RGBA'; im = Image.new(M, (P, H), '#7d7263' if ext == 'jpg' else (0, 0, 0, 0)); ex = [Image.new('RGB', (P, H)) for _ in range(2)] if f == 'neon' else []
            for j, k in enumerate(ks):
                o = fn(J[f][k]); x, y = j % c * w, j // c * h; d = {}
                if isinstance(o, tuple): [q.paste(z, (x, y)) for q, z in zip(ex, o[1:3])]; d = o[3]; o = o[0]
                im.paste(o, (x, y)); items[k] = dict(page=pg, uv=[x / P, y / H, w / P, h / H], brand=J[f][k].get('brand'), **d)
                if f in ('boards', 'painted') and j < len(TX): items[k].update(kit_mesh=('sign_text_' if f == 'boards' else 'wallsign_') + KIT.slug(TX[j]), kit_slot='signs' if f == 'boards' else 'wallpaint')
            im.save(f'{OUT}/T_{f}_{pg}_BC.{ext}', **(dict(quality=92, subsampling=0) if ext == 'jpg' else dict(compress_level=5))); [q.save(f'{OUT}/T_{f}_{pg}_{n}.png') for q, n in zip(ex, ('light', 'mask'))]; print(f, pg + 1, '/', pages, flush=True)
        I['sets'][f] = dict(texture=f'T_{f}_<page>_BC.{ext}', cell=[w, h], metres=METRES[f], items=items); I['buildings'] = use; json.dump(I, open(p + '.tmp', 'w'), indent=0); os.replace(p + '.tmp', p)
if __name__ == '__main__': main()
