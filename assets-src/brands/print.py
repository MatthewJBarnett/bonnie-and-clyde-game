"""Everything printed, chalked, carved or framed that is not a billboard or a poster:   python assets-src/brands/print.py [group ...]
Groups: labels tins matchbooks calendars fans cards money handbills windowcards church marks stones ads comics pictures. Writes SourceArt/brands/print/ and print.json (id -> sheet, rect, metres, when)."""
import sys
from print_goods import *
from PIL import ImageFilter, ImageChops
R = lambda rec: [r for r in DATA.values() if r['record'] == rec]
def ex(r, m, **k): return dict(m=m, **{q: r[q] for q in ('when', 'town', 'region', 'at', 'road', 'uses', 'brand', 'how', 'by') if r.get(q)}, **k)
# ---------------------------------------------------------------- handbills and cards
CUT = dict(egress='colonel_piffle', storm_tent='storm_crusade', dub_slides='sin_and_repent', rain_cannon='rain_maker', possum_break='possums', heron_break='herons', tooth_pull='tooth_fairway', tooth_reply='gentle_gus', seance_off='madame_fortuna_co', marathon_doc='marathon_joy', lift_course='strongman_course', hole_meeting='hole_committee', drought_lemon='dry_league', dime_chain='chain_letter', well_shoot='soup_to_nuts', piano_van='bed_bug', ball_challenge='second_ball', bank_calm='last_national', beer_now='almost', wed_moon='lonely_hearts', evict_error='regretfully', spelling_bee='', gun_course='gun_oil', choir_split='piano_movers')
def cat(c):
    c.shape('-22,50! -26,10 -12,-8 12,-8 26,10 22,50!', 'slate', 'soot', 'tin', b=3); c.shape('-20,-16 -22,-44! -10,-34 10,-34 22,-44! 20,-16 0,-2', 'slate', 'soot', 'tin', b=3); [(c.fill(sp(f'{g * 9 - 5},-21! {g * 9},-24 {g * 9 + 5},-21! {g * 9},-18.4'), 'lemon'), c.fill(ell(g * 9, -21, 1.3, 2.4), 'soot'), [c.line(f'{g * 6},{-12 + i} {g * 28},{-14 + i * 4}', 'bone', .6) for i in range(3)]) for g in (-1, 1)]; c.fill('-2.4,-14! 2.4,-14! 0,-11!', 'salmon'); c.line('-5,-8 0,-9 5,-8', 'soot', 1); c.shape(limb('20,46 40,44 38,22', [8, 7, 5]), 'slate', 'soot')
def cut_in(c, f, x, y, w, px=360): d = C(120, 120, px); d.fill(ell(60, 60, 58), '#cfc6b2'); d.c.translate(60, 60); f(d); c.put(engrave(d.im(), 4.6, wob=.2, cross=False), x, y, w)
def handbill(r):
    k = r['id'].split(':')[1]; c = C(74, 100, 560, 'cream'); st = r['style']; f = dict(LET, hand='hand', script='brush', spencerian='spencerian')[st]; I = ('soot', 'navy', 'oxblood', 'soot')[seed(k) % 4]; hd, bd, ft = r['headline'], r['body'], '' if r['foot'].startswith('See the running') else r['foot']
    if hd == '(blank)': return print_wear(c.im(), k, folds=1, stain=.3)
    y = 6; own = {'lost_cat': cat, 'mule_missing': lambda d: (d.c.scale(.62, .62), mule_rear(d)), 'wed_reply': lambda d: d.put(pic('easy_tractor', ('#cfc6b2', '#2a2622', '#8a8276')), -40, -40, 80)}
    if st in ('hand', 'typewriter', 'spencerian'): # one-off: written or typed on a sheet
        q = {'hand': 'hand', 'typewriter': 'typewriter', 'spencerian': 'ink'}[st]; I = {'hand': '#26304a', 'typewriter': 'soot', 'spencerian': '#3a2a4a'}[st]; y = H(c, hd.title() if st == 'spencerian' else hd, 37, 8, 60, 20, q if st != 'spencerian' else 'spencerian', I, maxh=6 if st != 'hand' else 8) + 6
        if k in own: cut_in(c, own[k], 22, y - 2, 30); y += 32
        y = c.fitpara(bd, 8, y, 58, 90 - y - 6, q, I, 4 if q != 'ink' else 3.8, lead=1.0); ft and c.fitpara(ft, 8, max(y + 2, 84), 58, 10, q, I, 2.8, align='r', lead=.8); return print_wear(c.im(), k, folds=1 + seed(k) % 2, fade=.05, stain=.3)
    c.frame(3, I, .7, kind=('double', 'line', 'beads')[seed(k) % 3]); y = H(c, hd, 37, 9, 58, 26, f, I if seed(k) % 2 else 'soot', maxh=13) + 4; c.rule(14, y, 60, I, .5, 'swell'); y += 4; pc = CUT.get(k) if len(bd) < 118 else None
    if pc: c.put(engrave_pic(pc, I), 27, y, 20); y += 22
    y2 = c.fitpara(bd, 8, y, 58, 84 - y, 'old2' if st != 'gothic' else 'mill', 'soot', 4.4, align='c', lead=.8)
    if ft: c.rule(24, min(86, y2 + 3), 50, I, .4); H(c, ft, 37, min(87.5, y2 + 5), 56, 6.5, 'gothic', I, maxh=3.4)
    im = c.im()
    if k in ('double_reward', 'double_reply'): d = C(74, 100, 560); d.line('30,22 48,26', '#2a3a8a', .8); im.alpha_composite(d.im()) if 0 else None
    return print_wear(im, k, paper=('#efe4c8', '#e9d9a8', '#e8c9b4', '#d8dcc6')[seed(k) % 4], fade=.12, folds=seed(k) % 3, stain=.4)
def blue_eagle():
    """The card of the National Recovery Administration, August 1933. An eagle of our own, from the side, about to fly up: not the flat bird of the government's print, whose
    gear and lightning are left out. It is the sign of a real program, so nothing on it is a joke. Two inks on white card."""
    B, W_, X = '#1f4f97', 'white', 'vermilion'; c = C(96, 64, 1500, W_); D_ = mix(B, W_, .30)
    def quill(x, y, a, n, w, col, tip=.16): # one feather from its root: narrow, widest at two thirds, a blunt slanting tip
        u, v = math.sin(math.radians(a)), -math.cos(math.radians(a)); q = lambda l, o: f'{x + u * l - v * o:.2f},{y + v * l + u * o:.2f}'
        p = sp(f'{q(0, -w * .3)} {q(n * .62, -w * .5)} {q(n * (1 - tip * .5), -w * .40)}! {q(n, w * .06)}! {q(n * (1 - tip), w * .46)}! {q(n * .55, w * .5)} {q(0, w * .3)}'); c.fill(p, col); c.line(p, W_, .42, closed=True); c.line(f'{q(n * .30, 0)}! {q(n * .90, w * .04)}!', W_, .26)
    for k in range(6): quill(37.4 - k * .5, 31 - k * .3, -34 + k * 9.5, 20 - abs(k - 2) * .9, 3.9, D_)                                            # the far wing
    for k in range(6): quill(55 + k * .3, 41.4 + k * .6, 103 + k * 6.5, 17.5 - k * .8, 3.6, B)                                                  # tail
    for k in range(10): quill(42 + k * 1.15, 33.4 + k * .32, -7 + k * 8.4, 27.5 - k * 1.25, 4.6, B)                                           # near wing, long feathers
    for k in range(8): quill(40.6 + k * 1.45, 34 + k * .42, -2 + k * 9.5, 13.6 - k * .45, 4.1, B, .3)
    for k in range(6): quill(40.2 + k * 1.9, 35 + k * .5, 4 + k * 11, 7.2, 3.8, B, .45)
    body = sp('29.2,24.6! 33.6,26.4 37.6,31.4 43,34.8 51,37.6 57.4,41.2 58.6,44.6 54.6,47 47,47.8 40.4,46.2 35.2,42 31.6,35.6 28.8,30.4!'); c.fill(body, B)
    for r_, n in enumerate((5, 6, 5, 3)):
        for k in range(n): x, y = 34.6 + k * 3.5 + r_ * 1.5, 33.8 + r_ * 3.1 + k * 1.15; meet(ell(x + 1, y + 1, .4), body).isEmpty() or c.line(f'{x},{y} {x + .9},{y + 1.5} {x + 2.3},{y + 1.1}', W_, .38)
    head = sp('28.8,30.4! 26.4,29.4 24.9,27.2 25.3,24.4 27.6,22.4 30.6,22.4 33,24.2 34.6,27.6! 33,27.7! 33.7,30! 32,29.7! 32.2,32.2! 30.6,31.2!'); c.fill(head, W_); c.line(head, B, .62, closed=True)
    beak = sp('25.5,24.3! 22.9,24.4 21.2,26 20.9,28.9! 22.6,27.4 25,27.5!'); c.fill(beak, B); c.line('22.6,26.4 24,26 25.4,26.1', W_, .25); c.line('25.9,24.2! 29.3,24.9!', B, .85, cap=False); c.fill(ell(27.7, 25.6, .62), B)
    for x in (44.6, 50): c.fill(poly(f'{x - 2.2},45.6 {x + 2.2},45.6 {x + .8},50.2 {x - .5},50.2'), B); [c.line(f'{x},50.4! {x + q},51.9 {x + q * 1.12},52.7!', B, .8) for q in (-2.6, -.2, 2.1)]
    c.txt('N.R.A.', 81.4, 12.6, 21, 11, 'gothic', X); c.txt('MEMBER', 81.4, 23.8, 20, 4.8, 'gothic', B); c.line('71.4,28.6! 91.4,28.6!', X, .6); c.txt('U.S.', 81.4, 33.6, 11, 4.8, 'gothic', B); c.txt('WE DO OUR PART', 48, 58.6, 86, 7.2, 'gothic', X)
    return print_wear(c.im(), 'blue_eagle', paper='#f3eee0', fade=.04, stain=.05, crease=.12, edge=.2, miss=0)
def window_card(r):
    if r['id'] == 'window_card:blue_eagle': return blue_eagle()
    k = r['id'].split(':')[1]; t = r['text'].replace(' (chalk).', ' ').replace(' (that was', ': (that was'); s = seed(k); G, I, A = [('white', 'soot', 'vermilion'), ('cream', 'navy', 'vermilion'), ('soot', 'white', 'lemon'), ('white', 'bottle', 'oxblood'), ('mustard', 'soot', 'oxblood'), ('navy', 'white', 'orange')][s % 6]; c = C(96, 64, 640, G); m = re.search(r'(?<!Mr)(?<!Dr)[.:?!] ', t[:46]); q = m.start() + 1 if m else 0; a, b = (t[:q].strip(), t[q:].strip()) if q else (t, ''); a = a[:-1] if b.startswith('(that') else a; up = a.upper() == a; f = ('showcard', 'brush', 'hand', 'card', 'erica')[s // 6 % 5]; f = 'card' if up and f in ('showcard', 'brush', 'erica') else f
    c.frame(2.2, A, .7, kind='line'); y = 6
    if b: y = c.block(a, 48, 6, 82, 30 if len(b) > 24 else 36, f, I, maxh=15, stretch=1.05) + 3; c.line(f'{20},{y} 40,{y - 1.6} 58,{y + .6} 76,{y - 1}', A, 1.1); c.fitpara(b, 8, y + 4, 80, 56 - y - 4, ('hand', 'mill', 'hand2')[s // 30 % 3], A if G == 'white' and len(b) < 40 else I, 6, align='c', lead=.75)
    else: c.block(a, 48, 7, 80, 48, f, I, maxh=14, stretch=1.05); c.line('30,58.6 48,57.4 66,58.6', A, 1)
    im = c.im(); return print_wear(im, k, paper=INK[G] if G in ('white', 'cream') else '#efe4c8', fade=.08, stain=.25, crease=.2, edge=.4, miss=0)
CH = dict(west_dallas_church='EAGLE FORD CHAPEL', gibsland_church='MOUNT ZION CHURCH', boise_church='PRAIRIE TABERNACLE', joplin='MINERS’ CHURCH', grapevine='GRAPEVINE CHURCH', kilgore='KILGORE CHURCH')
def church(r):
    k = r['id'].split(':')[1]; s = seed(k); rng = np.random.default_rng(s); c = C(120, 80, 800, 'chocolate'); [c.line(f'0,{y} 60,{y + 1} 120,{y - .5}', '#3a2115', .5) for y in range(3, 80, 6)]; blank = r['lines'][0].startswith('('); quiet = False
    if quiet: c = C(120, 80, 800, 'bone' if 'varnished' not in r['lines'][0] else 'ochre'); [c.line(f'0,{y} 40,{y + 1.4} 80,{y - 1} 120,{y + .5}', 'tobacco', .3, a=.5) for y in range(2, 80, 4)]; im = c.im().convert('RGB'); return board_wear(im, k, seams=(1, 1), planks=3, peel=0, sun=.1, rust=.2, dust=.1, wet=.3)
    c.fill(box(5, 5, 110, 70), '#14130f'); c.line(box(5, 5, 110, 70), 'bone', .8); n = CH.get(r['church']) or DATA[r['church']]['name'].upper(); c.txt(n, 60, 14, 98, 6.4, 'roman', 'bone'); c.rule(12, 20.5, 108, 'bone', .3)
    if not blank:
        L = []; W = 21
        for l in r['lines']:
            cur = ''
            for w in l.split():
                if len(cur + ' ' + w) > W and cur: L.append(cur); cur = w
                else: cur = (cur + ' ' + w).strip()
            L.append(cur); L.append(None)
        L = L[:-1]; h = min(8.4, 48 / (len([x for x in L if x]) * 1.42 + L.count(None) * .4)); y = 24 + (49 - h * (len([x for x in L if x]) * 1.42 + L.count(None) * .4)) / 2 + h / 2
        for l in L:
            if l is None: y += h * .4; continue
            st = min(h * .78, 100 / max(1, len(l))); x = 60 - st * (len(l) - 1) / 2
            for ch in l: # movable letters, hung one by one; now and then the box had run out of them
                if ch != ' ': c.c.save(); c.c.translate(x + rng.normal(0, .12), y + rng.normal(0, .14)); c.c.rotate(rng.normal(0, 1.3) + (11 if rng.random() < .01 else 0)); c.txt(ch, 0, 0, st * .92, h, 'gothic', 'white' if rng.random() > .02 else '#cfc3a4', squash=.5, stretch=1.1); c.c.restore()
                x += st
            y += h * 1.42
    [c.line(f'7,{q}! 113,{q}!', '#2c2a24', .25) for q in np.arange(26, 74, 6)]; c.fill(poly('5,5! 40,5! 14,75! 5,75!'), 'white', .05); return board_wear(c.im(), k, seams=(1, 1), peel=0, sun=.08, rust=.12, dust=.14, wet=.2)
# ---------------------------------------------------------------- what people wrote on the walls
BY = {'Kildare': 'scrawl', 'O.F.': 'note', 'M': 'hand2', 'J': 'note', 'two strangers': 'pencil', 'the counter': 'hand2', 'B.P.': 'ink', 'Granny F.': 'hand', 'W.D.': 'hand2', 'M & J': 'hand2'}
def tally(c, x, y, n, h=6, w=100):
    X, Y = x, y
    for g in range(n // 5): [c.line(f'{X + i * 1.2},{Y}! {X + i * 1.2 + .2},{Y + h}!', 'soot', .5) for i in range(4)]; c.line(f'{X - .8},{Y + h * .8}! {X + 4.8},{Y + h * .2}!', 'soot', .5); X += 7; X, Y = (x, Y + h * 1.5) if X > x + w - 6 else (X, Y)
    return Y + h
def noughts(c, x, y, k, m):
    with c.at(x, y, k) as c: [c.line(q, 'soot', 2) for q in ('-8,-26 -9,26', '9,-26 8,27', '-26,-9 26,-8', '-26,9 27,8')]; [(c.line(ell(a * 18, b * 17, 5.6), 'soot', 2) if s == 'O' else [c.line(f'{a * 18 - 5},{b * 17 - 5 * g}! {a * 18 + 5},{b * 17 + 5 * g}!', 'soot', 2) for g in (-1, 1)]) for a, b, s in m]
def D_(id_): # small drawings; each returns the height used
    def arrow(c, x0, y0, x1, y1, w=1.4): a = math.atan2(y1 - y0, x1 - x0); c.line(poly([(x0, y0), (x1, y1)]), 'soot', w); [c.line(poly([(x1, y1), (x1 - 6 * math.cos(a + g), y1 - 6 * math.sin(a + g))]), 'soot', w) for g in (-.5, .5)]
    return dict(kild_one=lambda c, y: (arrow(c, 34, y + 6, 74, y + 5), y + 14)[1], hobo_kind=lambda c, y: (c.line(ell(50, y + 24, 11, 13), 'soot', 1.6), c.line(ell(50, y + 7, 7.5), 'soot', 1.6), c.line(poly([(44, y + 2), (43, y - 5), (48, y)]), 'soot', 1.6), c.line(poly([(56, y + 2), (57, y - 5), (52, y)]), 'soot', 1.6), c.line(f'60,{y + 34} 72,{y + 32} 70,{y + 20}', 'soot', 1.6), [c.line(f'{50 + g * 3},{y + 9} {50 + g * 14},{y + 7}', 'soot', .8) for g in (-1, 1)], y + 40)[-1], hobo_dog=lambda c, y: (c.line(poly([(26, y + 4)] + [(30 + i * 5, y + (14 if i % 2 == 0 else 4)) for i in range(9)] + [(74, y + 4)]), 'soot', 1.6), y + 20)[-1], hobo_judge=lambda c, y: (c.line(ell(40, y + 12, 11), 'soot', 1.8), arrow(c, 40, y + 8, 78, y + 8, 1.8), arrow(c, 40, y + 16, 78, y + 16, 1.8), y + 28)[-1],
        bench_one=lambda c, y: (noughts(c, 50, y + 22, .8, [(0, 0, 'X')]), y + 48)[-1], bench_two=lambda c, y: (noughts(c, 50, y + 22, .8, [(0, 0, 'X'), (-1, -1, 'O'), (1, -1, 'X'), (-1, 1, 'O'), (-1, 0, 'X')]), y + 48)[-1], bench_three=lambda c, y: (noughts(c, 50, y + 22, .8, [(0, 0, 'X'), (-1, -1, 'O'), (1, -1, 'X'), (-1, 1, 'O'), (-1, 0, 'X'), (1, 0, 'O'), (0, 1, 'X'), (0, -1, 'O'), (1, 1, 'X')]), y + 48)[-1], count_one=lambda c, y: (tally(c, 4, y, 280, 4.2, 94), y + 34)[1], gang_door=lambda c, y: (c.line(f'46,{y + 2} 52,{y + 1} 55,{y + 5} 54,{y + 26} 60,{y + 32} 66,{y + 27} 65,{y + 18} 70,{y + 13}', 'soot', 1.5), c.line(f'42,{y + 5} 46,{y + 2}', 'soot', 2), y + 38)[-1], river_fish=lambda c, y: (c.line(f'70,{y + 4}! 60,{y + 11} 44,{y + 17} 28,{y + 11} 44,{y + 5} 60,{y + 11} 70,{y + 18}!', 'soot', 1.5), c.fill(ell(35, y + 10, 1.2), 'soot'), [c.line(f'30,{y + 12} {20},{y + 14 + g * 3}', 'soot', .8) for g in (-1, 1)], y + 24)[-1], stage_obscuro=None, grape_flowers=lambda c, y: (c.line(f'36,{y + 26} 48,{y + 14} 60,{y + 8}', 'soot', 1), [c.line(ell(60 + 3.4 * math.cos(a), y + 7 + 3.4 * math.sin(a), 2.4), 'soot', .9) for a in range(0, 6)], y + 32)[-1]).get(id_)
TXT = dict(kild_one='KILDARE. GOING WEST', hobo_kind='KIND LADY. GOOD PIE', hobo_dog='THE DOG BITES. SO DOES HE', hobo_judge='MEAN JUDGE. RUN', bench_one='YOUR TURN, STRANGER', bench_two='TAKE YOUR TIME. MY TRAIN IS LATE', bench_three="IT'S A DRAW. COFFEE?", count_one='I LOST COUNT. START AGAIN', oblig_marriage='LESTER LOVES', kild_six='KILDARE. I FOUND THE OCEAN!', stage_obscuro='The Great Obsc', grape_flowers='', jail_three='FOR A GOOD LAWYER CALL.', barn_done='PLOW THE PRAIRIE!', privy_view='LOOK LEFT.', hoover_one='POPULATION', of_school='SEPARATE. LEARN TO SPELL. O.F.', of_bank='"Closed because of robery." / ROBBERY HAS TWO B\'S. O.F.', of_threat='"TRESPASERS WILL BE SHOT" / TRESPASSERS. PLEASE DON\'T SHOOT ME. O.F.', of_self='"No parkng." / OH NO. I WROTE THIS ONE. O.F.', bridge_swing='WELCOME TO TEXAS', bridge_swing_two='WELCOME TO OKLAHOMA')
EXTRA = dict(oblig_marriage=[('NELL', 1), ('DOT', 1), ('PEARL', 1), ('LESTER', 0)], hoover_one=[('212', 1), ('230', 1), ('COME IN', 0)], jail_three=[("THERE ISN'T ONE", 2)], kild_six=[("THAT'S A RIVER", 2)], of_school=[('SEPERATE', 1)], privy_view=[('LOOK RIGHT.', 0), ('STOP LOOKING AROUND', 0)], gang_initials=[('Here, honey', 3)], barn_done=[('WE DID. SORRY', 2)], jail_two=[('of nearly everything', 3)], bridge_swing=[("NO IT ISN'T", 2)], bridge_swing_two=[('ARE YOU SURE?', 2)])
def scrawl(r):
    k = r['id'].split(':')[1]; how = r['how']; s = seed(r['by'] if r['by'] not in ('unknown', 'many hands') else k); rng = np.random.default_rng(seed(k)); f = BY.get(r['by']) or {'chalk': ('chalk', 'hand', 'scrawl'), 'paint': ('hand', 'hand2'), 'carved': ('hand2', 'hand'), 'pencil': ('pencil', 'note', 'ink'), 'scratched': ('pencil', 'hand2'), 'soap': ('hand', 'scrawl'), 'charcoal': ('hand', 'hand2'), 'dust': ('hand2',), 'nails': ('hand2',), 'tar': ('hand',)}[how]; f = f if isinstance(f, str) else f[s % len(f)]
    if f == 'chalk': f = 'hand2'
    t = TXT.get(k, r['text']); t = 'W D J WAS HEAR.' if k == 'gang_initials' else t; t = '|' if k == 'count_two' else t; c = C(100, 130, 900); y = 5; dr = D_(k); low_ = f in ('pencil', 'ink', 'note') and r['by'] != 'O.F.'; ink_ = 'soot'
    if dr: y = dr(c, y + 2)
    if low_ and t.upper() == t and k not in ('gang_poem',): t = ' / '.join(low(q) for q in t.split(' / '))
    if t == '|': c.line(f'50,{y} 50.6,{y + 34}', ink_, 1.4); y += 38
    elif t: L = t.split(' / '); [None for _ in L]; hh = min(17, 60 / len(t) ** .5 * 1.25)
    if t and t != '|':
        for l in t.split(' / '):
            y = c.block(l, 50, y, 94, hh * 4 if len(l) > 30 else hh * 1.6, f, ink_, maxh=hh, lead=.35, stretch=1.05, rise=rng.uniform(-1, 3)) + hh * .4
    for w, m in EXTRA.get(k, []):
        ff = {2: 'scrawl', 3: 'ink'}.get(m, f); h = 8 if len(w) < 24 else 3.6
        if len(w) >= 24: y = c.fitpara(w, 8, y, 84, 30, ff, ink_, h) + 3; c.line(ell(66, y - 8, 12, 4), ink_, .6)
        else: p = c.txt(w, 50, y + h / 2 + 1, 80, h, ff, ink_); B = p.getBounds(); m == 1 and [c.line(f'{B.left() - 2},{y + h * q + 1} 50,{y + h * (1 - q) + 1.4} {B.right() + 2},{y + h * q + .4}', ink_, .9) for q in (.4, .62)]; y += h * 1.5
    if k == 'river_line': [c.line(f'4,{q} 50,{q + .6} 96,{q - .4}', ink_, .7) for q in (4, y)]
    a = np.asarray(c.im())[..., 3].astype(np.float32) / 255; a = a[:min(a.shape[0], int((y + 6) * 9))]; H_, W_ = a.shape; g = noise(H_, W_, 3, seed(k)); g2 = noise(H_, W_, 40, seed(k) + 1); col = np.zeros((H_, W_, 3), np.float32)
    blur = lambda m, q: np.asarray(Image.fromarray((np.clip(m, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(q))).astype(np.float32) / 255
    if how in ('chalk', 'charcoal'): m = blur(a, 1.2) * ss(-.7, .5, g + .35 * g2 + .3) + .10 * blur(a, 9); col[:] = (240, 236, 224) if how == 'chalk' else (28, 26, 25)
    elif how in ('paint', 'tar'): m = a.copy(); dr_ = np.zeros_like(a); [dr_.__setitem__((slice(None), slice(x, x + int(rng.integers(3, 7)))), np.maximum(dr_[:, x:x + 1], 1)) for x in rng.integers(0, W_, 26)]; run = np.zeros_like(a); acc = np.zeros(W_); ln = rng.uniform(.93, .985, W_); 
    if how in ('paint', 'tar'):
        for j in range(H_): acc = np.maximum(acc * ln, a[j]); run[j] = acc
        m = np.maximum(m, (run > .3) * dr_) * ss(-2.6, -1.8, g2 + .4 * g); col[:] = {'hoover_camp': (232, 226, 208), 'love_field': (236, 232, 220)}.get((r.get('at') or [''])[0], (138, 32, 24) if seed(k) % 2 else (230, 224, 206))
    elif how == 'pencil': m = a * ss(-1.6, .6, g + .5) * .85; col[:] = (58, 58, 66)
    elif how == 'scratched': m = a * (.75 + .1 * g); col[:] = (205, 200, 186); sh = np.roll(a, (2, 2), (0, 1)) * (1 - a); col = col * (1 - sh[..., None]) + 30 * sh[..., None]; m = np.maximum(m, sh * .7)
    elif how == 'soap': m = blur(a, 1.5) * (.55 + .16 * g2 + .08 * g); col[:] = (244, 244, 238)
    elif how == 'dust': m = blur(a, 1.) * .7; col[:] = (52, 44, 36); e = np.clip(blur(a, 3) * 1.6 - a, 0, 1); col = col * (1 - e[..., None]) + np.array((226, 204, 160)) * e[..., None]; m = np.maximum(m, e * .5)
    elif how == 'carved': m = a * .92; up = np.clip(a - np.roll(a, (4, 3), (0, 1)), 0, 1); dn = np.clip(np.roll(a, (4, 3), (0, 1)) - a, 0, 1); col[:] = (58, 38, 24); col = col * (1 - .7 * up[..., None]); col = col * (1 - dn[..., None]) + np.array((224, 190, 140)) * dn[..., None]; m = np.maximum(m, dn * .7)
    elif how == 'nails':
        d = C(100, H_ / 9, 900); e = blur(a, 2) > .5; pts = []; ys, xs = np.nonzero(e & (rng.random(e.shape) < .08))
        for X, Y in zip(xs, ys):
            if all((X - u) ** 2 + (Y - v) ** 2 > 62 for u, v in pts): pts.append((X, Y))
        [d.shape(ell(X / 9, Y / 9, .5), 'steel', 'soot', 'white', d=(-.2, -.2), b=.15) for X, Y in pts]; return d.im()
    return Image.fromarray(np.dstack([np.clip(col, 0, 255), np.clip(m, 0, 1) * 255]).astype(np.uint8))
def stone(r):
    k = r['id'].split(':')[1]; c = C(100, 90, 720); L = r['lines']; q = L[0].startswith('('); wood = 'ghost_town' in r['at'] or 'ozark_dog' == k; f = 'hand' if wood or 'west_dallas_church' in r['at'] else ('cinzel', 'crimsonb', 'oldsc')[seed(k) % 3]; y = c.block(r['name'], 50, 6, 84, 20, f, 'soot', maxh=10) + 4; c.txt(r['years'].replace('-', ' – '), 50, y + 3, 70, 5 if len(r['years']) < 14 else 3.6, f, 'soot'); y += 12
    if not q: c.rule(32, y, 68, 'soot', .4, 'swell'); y += 5; hh = min(6.4, (84 - y) / (len(L) * 1.5)); [c.txt(l, 50, y + hh * (.5 + i * 1.5), 90, hh, f, 'soot', squash=.7) for i, l in enumerate(L)]
    a = np.asarray(c.im())[..., 3].astype(np.float32) / 255; h, w = a.shape; g = noise(h, w, 30, seed(k)); up = np.clip(a - np.roll(a, (3, 2), (0, 1)), 0, 1); dn = np.clip(np.roll(a, (3, 2), (0, 1)) - a, 0, 1); col = np.zeros((h, w, 3), np.float32); col[:] = (70, 66, 60) if not wood else (52, 34, 22); col = col * (1 - .6 * up[..., None]); col = col * (1 - dn[..., None]) + 235 * dn[..., None]; m = np.maximum(a * .8, dn * .45) * (1 - .4 * ss(.6, 2, g)); return Image.fromarray(np.dstack([col, m * 255]).astype(np.uint8))
# ---------------------------------------------------------------- the newspaper
def ad(b):
    k = b['id']; s = seed(k); tall = s % 3 == 0; c = C(60, 120 if tall else 62, 420, '#e4dcc6'); hh = c.h; I = '#1e1b18'; S_ = b['slogans']; q = lambda t: t if t[-1] in '.?!' else t + '.'; c.frame(1.4, I, .4, kind=('double', 'line', 'beads')[s // 3 % 3]); mail = b['group'] in ('post', 'watch', 'remedy', 'screen') and tall
    short = min(S_[1:], key=len)  # one headline, one line, one name: nobody reads the rest
    if tall:
        z = 27 if mail else 40; y = c.block(S_[0].upper() if len(S_[0]) < 60 else S_[0], 30, 5, 51, 30, ('gothic', 'slab', 'egyptian')[s // 9 % 3], I, maxh=9) + 3; c.put(engrave_pic(k, I, 260), 30 - z / 2, y, z); y += z + 3; e = 93 if mail else 116
        y = nm(c, b, 30, y, 51, max(9, e - y - (13 if mail else 16)), I, maxh=9) + 2.4; c.fitpara(q(short), 5, y, 50, e - y - .5, 'old', I, 5, align='c', lead=.5)
    if mail: c.line(box(4.5, 95, 51, 20.6), I, .4, dash=[1.4, 1]); c.txt('MAIL ONE DOLLAR TODAY', 30, 99.4, 46, 3.6, 'gothic', I); [c.txt(t, 7, yy, 0, 2.8, 'old', I, align='l') or c.fill(box(20, yy + 1.4, 33, .25), I) for t, yy in (('Name', 105.4), ('Address', 111.4))]
    if not tall: c.put(engrave_pic(k, I, 220), 3.4, 7, 22); h_ = min(S_, key=len); c.block(h_.upper(), 42, 5, 29, 26, ('gothic', 'slab', 'mill')[s // 9 % 3], I, maxh=7, track=0); c.rule(5, 34, 55, I, .3, 'swell'); y = nm(c, b, 30, 36.6, 51, 13, I, maxh=8); c.fitpara(q(b['motto']), 4.6, y + 2, 50.8, 59.4 - y - 2, 'old', I, 4.6, align='c', lead=.5)
    return print_wear(c.im(), k, paper='#e4dcc6', fade=.10, grain=.07, stain=.1, crease=.1, edge=.1, miss=0)
WIL = dict(hat='station', hatc='slate', hatb='tin', style='bald', hair='bone', mou='walrus', nose=1.6, jowl=.4); BURG = dict(hat='flat', hatc='soot', style='slick', brow=-.6, nose=1.3); BOSS = dict(style='bald', jowl=1.4, mou='handle', hair='soot', brow=-1); WIFE = dict(style='bun', hair='tin', specs=True, nose=1.1); DOC = dict(style='thin', specs=True, hair='tin', mou='brush')
# strip: panels of (left head, says, right head, says, moods)
COM = [('THE JOB', BURG, [('DON’T MOVE!', 'I wasn’t going to.'), ('WHERE’S THE SAFE?', 'They sold it in March.'), ('THEN WHAT ARE YOU GUARDING?', 'The chair.'), ('CAN I SIT DOWN?', 'No.')]), ('ECONOMY', BOSS, [('WILBUR, I’M CUTTING YOUR WAGES IN HALF.', 'Yes, sir.'), ('AND YOU’LL WORK TWICE AS HARD.', 'Yes, sir. Twice nothing.'), ('ANY QUESTIONS?', 'Who watches you?'), ('GOOD NIGHT, WILBUR.', '')]), ('DOCTOR’S ORDERS', DOC, [('YOU NEED REST.', 'I’m a night watchman.'), ('AND?', 'I rest all night.'), ('THEN REST MORE.', 'Any more and they’ll notice.'), ('WHO WILL?', 'Nobody so far.')]), ('HOME AT SEVEN', WIFE, [('ANYTHING HAPPEN AT THE BANK?', 'A man came to rob it.'), ('GOODNESS! WHAT DID YOU SAY?', 'Come back Monday.'), ('WHY MONDAY?', 'It’s my day off.'), ('WAS HE NICE?', 'Nicer than the manager.')]), ('THE CENSUS', dict(style='slick', specs=True), [('OCCUPATION?', 'Watchman.'), ('WHAT DO YOU WATCH?', 'The clock.'), ('ANYTHING STOLEN LATELY?', 'The clock.'), ('SO WHAT DO YOU WATCH NOW?', 'The wall.')]), ('TALL TALE', dict(hat='fedora', hatc='slate', mouth='smirk'), [('KNOW ME, OLD TIMER?', 'No, sir.'), ('MY PICTURE’S IN EVERY POST OFFICE!', 'Congratulations.'), ('THERE’S FIFTY DOLLARS ON MY HEAD!', 'It’s a nice hat.'), ('…THANKS.', '')])]
def comic(i):
    T, o, P_ = COM[i]; c = C(200, 62, 1400, '#e4dcc6'); I = '#1e1b18'; c.txt('WILBUR WATCHES', 30, 5, 52, 5.4, 'card', I); c.txt(T, 124, 5, 60, 3.4, 'gothic', I); c.txt('by Fenwick Pugh', 182, 5, 28, 2.6, 'ink', I)
    for j, (a, b) in enumerate(P_):
        x = 4 + j * 48.6; w = 46.4; c.fill(box(x, 10, w, 48), '#efe8d6'); q = box(x, 10, w, 48); d = C(w, 48, 650, '#ffffff'); (d.fill(box(0, 32, w, 16), '#c9c1b0') if j % 2 else d.fill(box(0, 0, w, 48), '#d9d2c2') if j == 2 else None); d.fill(box(17, 24, 11, 9), '#a59c8c') if j == 0 and i in (0, 1) else None
        mo = dict(eyes='wide', mouth='o', brow=1) if (j == 3 and i in (1,)) else {}; bust(d, 11, 37, .17, ('#3a3632', '#57524a')[i % 2], '#ffffff', '#1e1b18', 'dress' if o is WIFE else 'suit', skin='#f3ead8'); head(d, 11, 36, .22, turn=.7 if not (j == 3 and i == 1) else -1, skin='#f3ead8', cheek=0, **{'mouth': ('open', 'flat', 'open', 'smile')[j], **o, **mo}); bust(d, 36, 38, .16, '#8a8276', '#ffffff', '#1e1b18', skin='#f3ead8'); head(d, 36, 37, .21, turn=-.6, skin='#f3ead8', cheek=0, eyes=('half', 'half', 'open', 'half')[j], mouth='flat', **WIL); c.clip(q); c.put(engrave(d.im(), 5.4, I, ang=45, wob=.08, cross=False), x, 10, w); c.un(); c.line(q, I, .7)
        low_y = 0
        for t, X, W_, Y, tail in ((a, x + 13.6, 25, 12, (x + 12, 28)), (b, x + 34, 23, 16 if a else 13, (x + 35, 30))):
            if not t: continue
            Y = max(Y, low_y); h = 1.9

            while c.para(t, 0, 0, W_, h, 'hand', draw=False, lead=.5) > 9.5: h *= .93
            hh = c.para(t, 0, 0, W_, h, 'hand', draw=False, lead=.5); p = uni(box(X - W_ / 2 - 1.2, Y - 1, W_ + 2.4, hh + 1.6, 2.4), poly([(X - 2, Y + hh), (X + 1.4, Y + hh), tail])); c.fill(p, '#f6f0e0'); c.line(p, I, .35); c.para(t, X - W_ / 2, Y, W_, h, 'hand', I, align='c', lead=.5); low_y = Y + hh + 1.2 if hh > 3.4 else 0
    return print_wear(c.im(), T, paper='#e4dcc6', fade=.08, grain=.06, stain=.08, crease=0, edge=.1, miss=0)
# ---------------------------------------------------------------- pictures in frames
PIC = {}
def pc(id_, title, w=145, h=100):
    def f(fn): PIC[id_] = (fn, title, w, h); return fn
    return f
@pc('five_legs', 'Prize Heifer. The artist was paid by the leg')
def _(c):
    c.grad(None, ['sky', 'cream'], 0, 60); c.fill('0,56 60,50 145,58! 145,100! 0,100!', 'sage'); 
    with c.at(76, 50, .8) as c: steer(c, 'oxblood'); c.shape(limb('10,14 9,34 11,56', [15, 11, 8]), 'oxblood', dk('oxblood')); c.fill(box(6, 54, 11, 7, 2), 'soot')
@pc('ship_in_kansas', 'Storm at Sea, by a man who has never seen the sea')
def _(c):
    c.grad(None, ['slate', '#8fa3a8', 'sage']); [c.shape(sp(f'-5,{y} 20,{y - 6} 40,{y + 3} 66,{y - 7} 92,{y + 2} 120,{y - 6} 150,{y} 150,110! -5,110!'), k, dk(k), 'white', d=(0, -2), b=2) for y, k in ((66, 'teal'), (76, 'bottle'), (88, 'teal'))]
    with c.at(70, 58, .9, 9) as c: c.shape('-34,4! 34,4! 26,20! -24,20!', 'tobacco', 'soot'); c.shape(poly('-26,-8! 0,-22! 26,-8! 26,4! -26,4!'), 'brick', 'soot'); c.fill(box(-7, -7, 13, 11), 'soot'); c.line('0,-22! 0,-44!', 'soot', 1.2); c.shape(poly('1,-43! 22,-28! 1,-25!'), 'white', 'tin'); c.shape('-15,-20! -15,-27! -10,-27! -10,-18!', 'slate')
    wheat(c, 0, 145, 104, 12, 40)
@pc('ancestor', 'Great-Uncle Thaddeus. He is watching you', 100, 128)
def _(c): c.grad(None, ['#2a1c12', '#4a3320']); bust(c, 50, 58, .72, 'soot', 'bone', 'soot'); head(c, 50, 54, .74, style='thin', hair='tin', beard=.6, brow=-1.2, eyes='stern', mouth='frown', old=1, nose=1.4); [c.fill(ell(50 + g * 10.4 + g * 2.4, 50.3, 2.5), 'soot') for g in (-1, 1)]; [c.fill(ell(50 + g * 10.4 - g * 1.8, 50.3, 2.4), 'white') for g in (-1, 1)]
@pc('founder', 'The Founder. Hands cost extra, so he hid them', 100, 128)
def _(c): c.grad(None, ['#3a2a14', 'oxblood']); c.shape(limb('10,112 26,92 48,96', [26, 24, 20]), 'soot', None, 'slate'); bust(c, 50, 50, .8, 'soot', 'bone', 'oxblood'); head(c, 50, 46, .78, style='bald', hair='bone', jowl=1.4, mou='walrus', brow=-.7, mouth='flat', old=1); c.shape(limb('90,120 74,98 52,100', [28, 24, 20]), 'soot', None, 'slate', ln='slate', lw=.6); c.line('40,88 50,96 62,90', 'gilt', 1.4)
@pc('long_horse', 'Old Dependable. He would not fit, so we bought a wider canvas', 200, 80)
def _(c):
    c.grad(None, ['lemon', 'cream'], 0, 48); c.fill('0,46 100,42 200,48! 200,80! 0,80!', 'sage'); q = 'chocolate'; c.shape('24,32 40,26 100,28 164,25 178,34 176,48 100,50 34,50', q, 'soot', 'tobacco', b=4); [c.shape(limb(f'{x},44 {x + a},58 {x + a * .5},70', [8, 5, 4]), q, 'soot') for x, a in ((36, -3), (46, 3), (164, -3), (173, 3))]; c.shape(limb('30,36 20,22 12,14', [18, 13, 10]), q, 'soot', 'tobacco'); c.shape('16,8 8,12 -1,26 4,30 14,24 20,16', q, 'soot', 'tobacco'); c.fill(ell(9, 16, 1), 'soot'); c.shape(limb('178,30 190,40 186,58', [4, 6, 2]), 'soot')
@pc('one_potato', 'Three Potatoes. The artist got hungry')
def _(c): c.fill(box(0, 0, 145, 100), '#3a3020'); c.fill(box(0, 60, 145, 40), 'tobacco'); c.shape(ell(72, 70, 40, 11), 'white', 'slate', b=3); c.fill(ell(72, 68, 30, 7), 'bone'); c.shape('56,64 58,52 72,47 88,52 92,62 82,69 64,69', 'ochre', 'chocolate', '#e8c890', d=(-4, -4), b=4); [c.fill(ell(x, y, 1.2, .7), 'chocolate') for x, y in ((66, 56), (78, 60), (74, 52), (84, 56))]; c.shape(limb('118,72 128,60 136,50', [3, 2, 5]), 'tin', 'slate')
@pc('hens_dominoes', 'A Friendly Game')
def _(c):
    c.fill(box(0, 0, 145, 100), '#2c3a2a'); c.soft(ell(72, 20, 40, 14), 'lemon', 10, .7); c.shape(poly('64,0! 80,0! 90,14! 54,14!'), 'bottle', 'soot'); c.shape(ell(72, 82, 52, 16), 'bottle', 'soot', 'sage', b=4)
    for x, g, k, h_ in ((26, 1, 'cream', 'derby'), (54, 1, 'brick', None), (92, -1, 'mustard', 'cap'), (120, -1, 'cream', None)):
        with c.at(x, 56, .5, 0, g < 0) as c:
            hen(c, k, 'ahead')
            if h_: c.c.save(); c.c.translate(38, -40); c.c.scale(.42, .42); hats(c, h_, 'soot', 'brick', y=14); c.c.restore()
    r = np.random.default_rng(2); [c.shape(box(x, y, 7, 3.6, .6), 'cream', 'tin', b=.4) and [c.fill(ell(x + 1.6 + j * 3.6, y + 1.8, .5), 'soot') for j in (0, 1)] for x, y in zip(np.arange(40, 104, 9), 80 + r.uniform(-3, 5, 8))]
@pc('mountain_guess', 'The Rockies, by a man who has not seen them')
def _(c): c.grad(None, ['rose', 'cream'], 0, 70); [c.shape(ell(x, 74, w, h), 'slate', 'navy', 'white', d=(-3, -6), b=4) and c.fill(meet(ell(x, 74, w, h), ell(x, 74 - h, w * .5, h * .3)), 'white') for x, w, h in ((30, 24, 44), (112, 26, 50), (72, 30, 62))]; c.fill('0,74 70,70 145,76! 145,100! 0,100!', 'bottle'); [c.fill(poly(f'{x},{84}! {x + 4},{66}! {x + 8},{84}!'), 'soot') for x in range(4, 140, 17)]
@pc('two_left_hands', 'Mrs. Prentiss. Both hands are hers', 100, 128)
def _(c): c.grad(None, ['teal', '#17302e']); bust(c, 50, 50, .74, 'rose', kind='dress'); head(c, 50, 46, .72, style='wave', hair='tobacco', lips='brick', mouth='smile', eyes='open', turn=.3); [(c.shape(limb(q, [20, 17, 14]), 'rose', dk('rose')), hand(c, x, 110, .3, -20, 'flat')) for q, x in (('8,110 18,124 34,112', 34), ('30,126 44,130 56,116', 58))]
@pc('neighbour_cat', 'Senator the Cat. He did not sit still', 100, 128)
def _(c):
    c.fill(box(0, 0, 100, 128), 'plum'); c.fill(ell(50, 60, 38), '#6a3558')
    with c.at(50, 66, 1.25) as c: cat(c)
@pc('bluebonnets', 'Bluebonnets, April')
def _(c):
    c.grad(None, ['sky', '#f3e3bb'], 0, 52); c.fill('0,50 50,46 145,52! 145,100! 0,100!', 'sage'); r = np.random.default_rng(4); [c.fill(ell(x, y, .6 + (y - 50) * .035, .8 + (y - 50) * .05), ('cobalt', '#5a78c0', '#3a4f9a', 'white')[int(i % 13 == 0) * 3 or i % 3], .9) for i, (x, y) in enumerate(sorted(zip(r.uniform(0, 145, 900), 52 + 48 * r.uniform(0, 1, 900) ** .8), key=lambda t: t[1]))]; c.shape(limb('112,54 113,40 116,28', [5, 4, 2]), 'chocolate', 'soot'); [c.soft(ell(x, y, 13, 8), 'bottle', 2, .9) for x, y in ((106, 28), (122, 26), (114, 18))]
@pc('train_resting', 'The 9.40 at Rest')
def _(c):
    c.grad(None, ['orange', 'cream'], 0, 60); c.fill(box(0, 60, 145, 40), 'sage'); c.fill(box(0, 74, 145, 3), 'soot'); [c.fill(box(x, 76, 6, 2.4), 'chocolate') for x in range(0, 145, 10)]; c.shape(limb('118,74 117,40 112,14', [11, 9, 5]), 'chocolate', 'soot'); [c.soft(ell(x, y, 26, 14), 'bottle', 4) for x, y in ((104, 18), (126, 24), (112, 8))]; c.shape(box(34, 42, 54, 20, 9), 'soot', None, 'slate', b=3); c.shape(box(76, 32, 24, 32, 1), 'oxblood', 'soot'); c.fill(box(81, 37, 13, 11), 'lemon'); c.shape(poly('42,43! 40,28! 52,28! 50,43!'), 'soot', None, 'slate'); c.fill(ell(62, 41, 5), 'gilt'); c.shape(poly('28,72! 36,58! 36,72!'), 'oxblood'); [wheel(c, x, 67, 8, 'oxblood', 8) for x in (46, 64, 84)]; c.line('46,67! 84,67!', 'tin', 1.6); [c.soft(ell(46 + i * 7, 22 - i * 5, 5 + i * 2), 'white', 2, .5 - i * .1) for i in range(3)]
@pc('black_sunday', 'Looking North, April')  # no joke
def _(c): c.grad(None, ['#c9a56a', '#e0c890'], 0, 80); c.shape('-5,72! -5,20 20,8 44,16 70,4 100,14 124,6 150,18 150,72!', '#2a1c12', '#120b07', '#7a5a38', d=(-3, -8), b=6); c.fill('0,70 145,71! 145,100! 0,100!', '#a9824c'); c.fill(poly('100,72! 100,64! 105,60! 110,64! 110,72!'), '#3a2818'); c.line('118,72! 118,56!', '#3a2818', .5); [c.line(f'{x},{74 + (x % 3)}! {x},{70 + (x % 3)}!', '#5a4028', .5) for x in range(4, 90, 8)]
@pc('heron_grand', 'Heron Club President, 1911', 100, 128)
def _(c): c.grad(None, ['slate', '#1e2528']); c.shape('34,128! 32,84 40,68 60,68 68,84 66,128!', 'soot', None, 'slate', b=3); c.fill('44,70! 56,70! 50,104!', 'white'); c.shape(limb('50,74 44,58 54,44 50,32', [13, 10, 8, 9]), 'tin', 'slate', 'white', b=2); c.shape(ell(51, 28, 9, 7), 'tin', 'slate', 'white'); c.shape('57,25! 88,33! 57,32!', 'mustard', dk('mustard')); c.fill(ell(54, 26, 1.7), 'lemon'); c.fill(ell(54.3, 26, .8), 'soot'); c.line('44,24 34,24 28,30', 'soot', 2); [c.shape(f'50,73! {50 + g * 8},69 {50 + g * 8},77!', 'white', 'tin') for g in (-1, 1)]; c.c.save(); c.c.translate(50, 34); c.c.scale(.3, .3); hats(c, 'topper', 'soot', 'oxblood'); c.c.restore()
def sampler(t, bd):
    def f(c):
        c.fill(box(0, 0, 145, 100), 'bone'); n = 145; d = C(145, 100, 145); d.block(t, 72, 18, 118, 64, 'slab', 'oxblood', maxh=15, lead=.4); a = np.asarray(d.im())[..., 3] > 110; r = np.random.default_rng(3)
        for y, x in zip(*np.nonzero(a)): c.line(f'{x + .1},{y + .1}! {x + .9},{y + .9}!', 'oxblood', .32); c.line(f'{x + .9},{y + .1}! {x + .1},{y + .9}!', 'brick', .32)
        for x in range(8, 140, 8):
            for y in (8, 92): c.fill(star(x, y, 2.6, 1.2, 4), 'bottle' if x % 16 else 'cobalt')
        [c.fill(star(x, y, 2.6, 1.2, 4), 'bottle') for y in range(16, 90, 8) for x in (8, 136)]; c.fill(poly('66,86! 66,79! 72,74! 78,79! 78,86!'), 'brick') if bd else None; [c.line(f'{q}! {q2}!', 'white', .06) for q, q2 in [(f'0,{y}', f'145,{y}') for y in range(100)]]
    return f
PIC['sampler_house'] = (sampler('GOD BLESS THIS HOUSE AND THE BANK THAT OWNS IT', 0), 'Sampler, cross stitch', 145, 100); PIC['sampler_home'] = (sampler('HOME SWEET HOME. MIND THE DRIP', 0), 'Sampler, cross stitch', 145, 100); PIC['sampler_sorry'] = (sampler('IF YOU CAN READ THIS WIPE YOUR FEET', 0), 'Sampler, cross stitch', 145, 100)
def diploma(c): c.fill(box(0, 0, 145, 100), 'cream'); c.frame(4, 'bottle', .9, kind='beads'); c.txt('Blackwell Night School of Law', 72, 18, 112, 9, 'blackletter', 'soot'); c.para('This is to certify that', 24, 32, 98, 4, 'old', align='c'); c.txt('Bearer', 72, 46, 40, 9, 'spencerian', 'navy'); c.rule(36, 52, 108, 'soot', .2); c.para('came to nearly every lesson and is now a lawyer. More or less.', 24, 56, 98, 4, 'old', align='c'); c.shape(star(28, 80, 9, 7.4, 18), 'vermilion', 'oxblood', 'salmon'); c.put(pic('law_night', ('#c8371f', '#f7f2e6', '#f0e4c3')), 22, 74, 12); c.txt('E. Blackwell, Prop.', 102, 80, 46, 5, 'spencerian', 'navy'); c.rule(80, 85, 126, 'soot', .2); c.txt('Frame costs extra', 72, 88, 50, 2.2, 'old', 'soot')
PIC['diploma_blackwell'] = (diploma, 'Diploma, Blackwell Night School of Law', 145, 100)
def picture(k):
    fn, t, w, h = PIC[k]; c = C(w, h, 1000 if w >= h else 700, 'cream'); fn(c); im = c.im()
    if k.startswith(('sampler', 'diploma')): return print_wear(im, k, fade=.04, stain=.2, crease=0, edge=.3, miss=0)
    x = np.asarray(im.convert('RGB')).astype(np.float32); H_, W_ = x.shape[:2]; r = noise(H_, W_, 9, seed(k)); v, u = np.mgrid[0:H_, 0:W_]; dx = (np.asarray(Image.fromarray(noise(H_ // 3, W_, 7, seed(k) + 1)).resize((W_, H_), Image.BICUBIC)) * 2.4).astype(int); x = x[np.clip(v + (r * 1.4).astype(int), 0, H_ - 1), np.clip(u + dx, 0, W_ - 1)]; x *= (1 + .05 * noise(H_, W_, 5, seed(k) + 2) + .025 * np.sin(u * 1.05) * np.sin(v * 1.05))[..., None]; x = x * np.array([.96, .9, .74]) + np.array([12, 8, 0]); q = np.minimum(np.minimum(u, W_ - u), np.minimum(v, H_ - v)) / min(W_, H_); x *= (1 - .35 * ss(.14, 0, q))[..., None]; cr = np.abs(noise(H_, W_, 26, seed(k) + 4)); x *= (1 - .14 * ss(.05, 0, cr))[..., None]; return Image.fromarray(np.clip(x, 0, 255).astype(np.uint8))
# ----------------------------------------------------------------
B_ = lambda a: [r for r in R('brand') if a in r['appears']]
def lit(c, s, n=11): im = c.im(); a = im.getchannel('A'); q = litho(im, n, .5, seed(s)).convert('RGBA'); q.putalpha(a); return q
GROUP = dict(labels=lambda: labels(False), tins=lambda: labels(True), matchbooks=lambda: [(f'matchbook:{b["id"]}', print_wear(matchbook(b).im(), b['id'], fade=.04, stain=.1, crease=.5, edge=.4), dict(brand=b['id'], m=[.1, .118], front=[.53, 0, 1, 1])) for b in B_('matchbook')], calendars=lambda: [(f'calendar:{b["id"]}', print_wear(calendar(b).im(), b['id'], fade=.04, stain=.12, crease=0, edge=.3), dict(brand=b['id'], m=[.31, .5], pad=[4 / 62, .62, 58 / 62, .96])) for b in B_('calendar')] + [(f'month:{y}-{m:02d}', month(y, m).im(), dict(m=[.27, .17])) for y in (1932, 1933, 1934) for m in range(1, 13)],
 fans=lambda: [(f'fan:{b["id"]}', lit(fan(b), b['id']), dict(brand=b['id'], m=[.26, .286])) for b in B_('fan')], cards=lambda: [(f'card:{r}{s}', print_wear(card(r, s).im(), r + s, paper='#f6efdd', fade=.02, grain=.02, stain=.06, crease=.15, edge=.2, dirt=.15, miss=0), dict(m=[.0635, .0889])) for s in 'hdsc' for r in 'A 2 3 4 5 6 7 8 9 10 J Q K'.split()] + [(f'cardback:{i}', cardback(i).im(), dict(m=[.0635, .0889])) for i in range(3)], money=lambda: [(f'note:{NOTES[i][0]}:{v}', note(i, v), dict(brand=NOTES[i][0], m=[.18, .077])) for i in range(3) for v in (1, 5, 10, 20)],
 handbills=lambda: [(r['id'], handbill(r), ex(r, [.2, .27])) for r in R('handbill')], windowcards=lambda: [(r['id'], window_card(r), ex(r, [.42, .28])) for r in R('window_card')], church=lambda: [(r['id'], church(r), ex(r, [1.5, 1.0])) for r in R('church_board')], marks=lambda: [(r['id'], i, ex(r, [round(w_, 2), round(w_ * i.height / i.width, 2)], note=r['note'])) for r in R('mark') for i in (scrawl(r),) for w_ in ({'chalk': .7, 'paint': 1.8, 'pencil': .22, 'carved': .35, 'scratched': .4, 'soap': .7, 'charcoal': .7, 'dust': .5, 'nails': .6, 'tar': 1.6}[r['how']],)],
 stones=lambda: [(r['id'], stone(r), ex(r, [.42, .38])) for r in R('epitaph')], ads=lambda: [(f'ad:{b["id"]}', i, dict(brand=b['id'], m=[.055, round(.055 * i.height / i.width, 3)])) for b in B_('paper') for i in (ad(b),)], comics=lambda: [(f'comic:{i}', comic(i), dict(title=COM[i][0], m=[.36, .112])) for i in range(len(COM))], pictures=lambda: [(f'picture:{k}', picture(k), dict(title=PIC[k][1], m=[round(PIC[k][2] * .0042, 2), round(PIC[k][3] * .0042, 2)])) for k in PIC])
ALPHA = ('tins', 'fans', 'marks', 'stones')
def main(a):
    f = OUT + '/print/print.json'; os.makedirs(OUT + '/print', exist_ok=True); D = json.load(open(f)) if a and os.path.exists(f) else {}
    for g in a or GROUP: I = GROUP[g](); D = {k: v for k, v in D.items() if v.get('group') != g}; al = g in ALPHA; P_ = pack([(i, im, dict(e, group=g)) for i, im, e in I], 'print/' + g, alpha=al); D.update(P_); print(g, len(P_), flush=True)
    json.dump(D, open(f, 'w'), indent=0)
if __name__ == '__main__': main(sys.argv[1:])
