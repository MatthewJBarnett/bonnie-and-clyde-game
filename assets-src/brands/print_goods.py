"""Labels, boxes, tins, matchbooks, calendars, church fans, playing cards and bank notes. Shapes follow the furniture kit (assets-src/furniture/prints.json), so a label drops into the uv of its model."""
from billboards import *
import logos_draw as LD
def _pics():
    import logos; return LD.PICS
@functools.lru_cache(400)
def pic(id_, cols, px=300):
    """The brand's own picture from logos_marks_*.py in the given inks (ground, line, accent)."""
    b = LD.Board(px, px); b.pic(_pics()[id_], np.array([[px / 100, 0, 0], [0, px / 100, 0.]])); a = np.asarray(b.color(LD.inks(list(cols)))).copy(); a[..., 3] = np.where(a[..., 3] > 0, a[..., 3], 0); return Image.fromarray(a)
def cols(b, v=0):
    c = b['look']['colors']; c = c + [mix(c[0], c[1], .5)] if len(c) < 3 else c
    if v == 1: c = [c[2], c[0] if lm(c[0]) != lm(c[2]) else c[1], c[1]]
    if v == 2: c = [c[1], c[0], c[2]]
    if abs(lm(c[0]) - lm(c[1])) < 70: c = [c[0], '#f7f2e6' if lm(c[0]) < 128 else '#1d1a18', c[2]]
    return tuple(c)
def lm(c): return sum(int(c[i:i + 2], 16) * w for i, w in ((1, .3), (3, .59), (5, .11)))
LET = dict(gothic='gothic', condensed='condensed', egyptian='egyptian', tuscan='tuscan', roman='roman', script='script', spencerian='oleo', deco='deco', blackletter='blackletter', stencil='stencil', showcard='card', typewriter='typewriter', rope='rye' if 0 else 'tuscan', chalk='chalk', hand='hand')
def let(b): return LET[b['look']['lettering']]
def nm(c, b, x, y, w, h, col, **k):
    n = b['name']; f = let(b); n = n if f in ('script', 'oleo', 'blackletter', 'hand') else n.upper(); return c.block(n, x, y, w, h, f, col, **k)
def goods(b): return [p[:1].upper() + p[1:] for p in b['products']] or ['']
def can(b, v=0):
    G, L, A = cols(b, v); c = C(241, 100, 964, G); p = goods(b)[v % len(goods(b))]; era = b['look']['era']; s = b['slogans']; band = A if abs(lm(A) - lm(G)) > 30 else L
    if era in ('1890s', '1900s'): c.fill(box(0, 0, 241, 9), band); c.fill(box(0, 91, 241, 9), band); [c.line(f'0,{y}! 241,{y}!', L, .8) for y in (11.5, 88.5)]
    else: c.fill(poly('0,0! 241,0! 241,24! 0,40!'), band) if v % 2 == 0 else [c.fill(box(0, y, 241, 5), band) for y in (4, 12, 84, 92)]
    for q in range(2):
        X = 62 + q * 120.5; c.fill(ell(X, 38, 30, 29), L); c.fill(ell(X, 38, 28, 27), lt(G, .1) if lm(G) < 128 else G); c.put(pic(b['id'], (G, L, A)), X - 21, 17, 42); c.shape(poly(f'{X - 49},62! {X + 49},62! {X + 45},72! {X + 49},84! {X - 49},84! {X - 45},72!'), L, dk(L, .2), d=(0, -1.5)); nm(c, b, X, 63.5, 86, 19, G if abs(lm(G) - lm(L)) > 60 else 'soot', maxh=12); c.txt(p.upper(), X, 89, 80, 4.6, 'gothic', L if abs(lm(band) - lm(L)) > 60 or era not in ('1890s', '1900s') else G)
        x = X + 60.2; c.fill(box(x - 9.6 if q == 0 else x - 9.6, 14, 19, 72), L, 1); c.fitpara(s[(q + v) % len(s)] + '.', x - 8.6, 18, 17, 40, 'mill', 'soot' if lm(L) > 128 else 'cream', 3.1, align='c'); c.fitpara('NET CONTENTS: ENOUGH' if q else b['motto'], x - 8.6, 66, 17, 18, 'gothic', 'soot' if lm(L) > 128 else 'cream', 2.8, align='c')
    c.fill(box(231, 14, 10, 72), L); return c
def carton(b, v=0):
    G, L, A = cols(b, v); c = C(72, 100, 460, G); g = goods(b); p = g[v % len(g)]; s = b['slogans']; e = b['look']['era']; k = seed(b['id']) % 3
    if e in ('1890s', '1900s'): c.frame(2, L, .7, kind='double'); nm(c, b, 36, 8, 60, 24, L, maxh=13, shade=A if abs(lm(A) - lm(G)) > 25 else None, sd=(.05, .06)); c.fill(ell(36, 55, 21, 20), L); c.fill(ell(36, 55, 19.6, 18.6), lt(G, .12)); c.put(pic(b['id'], (G, L, A)), 21, 40, 30); c.rule(12, 79, 60, L, .5, 'swell'); c.txt(p.upper(), 36, 84, 56, 5, 'gothic', L); c.fitpara(b['motto'], 8, 90, 56, 6, 'mill', L, 3, align='c')
    elif k == 0: c.fill(box(0, 56, 72, 44), L); c.rays(36, 34, 20, 60, lt(G, .14), within=box(0, 0, 72, 56)); c.put(pic(b['id'], (G, L, A)), 14, 8, 44); nm(c, b, 36, 60, 64, 20, G if abs(lm(G) - lm(L)) > 60 else 'soot', maxh=12); c.txt(p.upper(), 36, 86, 56, 4.4, 'gothic', A if abs(lm(A) - lm(L)) > 60 else 'soot' if lm(L) > 128 else 'cream'); c.fitpara(s[v % len(s)], 6, 91, 60, 7, 'mill', 'soot' if lm(L) > 128 else 'cream', 2.8, align='c')
    elif k == 1: c.fill(poly('0,0! 72,0! 72,30! 0,48!'), A if abs(lm(A) - lm(L)) > 50 else dk(G, .3)); nm(c, b, 36, 6, 62, 24, L, maxh=12); c.put(pic(b['id'], (G, L, A)), 14, 36, 44); c.txt(p.upper(), 36, 85, 60, 5.4, 'gothic', L); c.fitpara(s[v % len(s)], 6, 91, 60, 7, 'mill', L, 2.8, align='c')
    else: [c.fill(box(x, 0, 6, 100), lt(G, .10)) for x in range(3, 72, 12)]; c.fill(ell(36, 42, 30), L); c.put(pic(b['id'], (L, G if abs(lm(G) - lm(L)) > 60 else 'soot', A) if 0 else (G, L, A)), 14, 20, 44) if 0 else (c.fill(ell(36, 42, 28), G), c.put(pic(b['id'], (G, L, A)), 15, 21, 42)); c.fill(box(0, 70, 72, 18), L); nm(c, b, 36, 71.5, 66, 15, G if abs(lm(G) - lm(L)) > 60 else 'soot', maxh=11); c.txt(p.upper(), 36, 92.6, 60, 4.4, 'gothic', L); c.fitpara(b['motto'], 6, 3, 60, 7, 'mill', L, 3, align='c')
    return c
def bottle_label(b, v=0):
    G, L, A = cols(b, v); c = C(137, 100, 512, G); g = goods(b); p = g[v % len(g)]; s = b['slogans']; e = b['look']['era']
    if e in ('1890s', '1900s'):
        c.fill(None or box(0, 0, 137, 100), 'cream'); I = G if lm(G) < 150 else dk(A, .3) if lm(A) < 150 else 'soot'; c.frame(3, I, .9, kind='beads'); c.put(engrave_pic(b['id'], I), 11, 36, 34); c.txt(b['name'].upper() if let(b) not in ('script', 'oleo', 'blackletter') else b['name'], 68, 21, 110, 15, let(b), I, arch=4, shade=A if lm(A) > 110 else None, sd=(.05, .06)); c.txt(p.upper(), 88, 44, 74, 7.5, 'tuscan', A if lm(A) < 140 else I); c.rule(52, 53, 124, I, .6, 'swell'); c.fitpara(s[v % len(s)] + '. ' + b['motto'] + '.', 50, 57, 76, 24, 'old', 'soot', 4.2, align='c'); c.txt('SHAKE WELL. SO DID WE.' if b['kind'] == 'tonic' else 'NONE GENUINE WITHOUT THIS LABEL', 68, 88, 96, 3.4, 'gothic', I)
    else:
        c.frame(2.6, L, .9, r=4); [c.line(f'4,{y}! 133,{y}!', L, .5) for y in (74, 76)]; c.fill(ell(34, 40, 25), L); c.fill(ell(34, 40, 23.4), lt(G, .1) if lm(G) < 128 else G); c.put(pic(b['id'], (G, L, A)), 16, 22, 36); nm(c, b, 94, 14, 70, 40, L, maxh=16); c.txt(p.upper(), 94, 64, 68, 6.4, 'gothic', A if abs(lm(A) - lm(G)) > 60 else L); c.fitpara(s[v % len(s)] + '.', 8, 80, 121, 13, 'mill', L, 5, align='c')
    return c
@functools.lru_cache(200)
def engrave_pic(id_, c='soot', px=300): return engrave(pic(id_, ('#e9e2d0', '#201a16', '#8a8074'), px), 5.2, c, s=seed(id_) % 99, wob=.2)
def flat_tin(b, v=0, round_=False):
    G, L, A = cols(b, v); g = goods(b); p = g[v % len(g)]
    if round_:
        c = C(100, 100, 400, None); c.shape(ell(50, 50, 49), G, dk(G, .5), lt(G, .4), d=(-2, -2), b=2); c.line(ell(50, 50, 44), L, 1); c.line(ell(50, 50, 42), L, .4); c.put(pic(b['id'], (G, L, A)), 30, 16, 40); nm(c, b, 50, 57, 72, 17, L, maxh=10); c.txt(p.upper(), 50, 80, 48, 4.6, 'gothic', A if abs(lm(A) - lm(G)) > 60 else L); return c
    c = C(140, 100, 520, G); c.frame(3, L, .9, 5, kind='double'); c.fill(poly('0,60! 140,48! 140,78! 0,84!'), L); c.put(pic(b['id'], (G, L, A)), 8, 8, 46); nm(c, b, 94, 9, 78, 36, L, maxh=16, shade=A if abs(lm(A) - lm(G)) > 25 else None, sd=(.05, .06)); c.txt(p.upper(), 70, 67, 116, 8, 'gothic', G if abs(lm(G) - lm(L)) > 60 else 'soot', rise=5); c.fitpara(s_(b, v), 10, 86, 120, 8, 'mill', L, 4, align='c'); return c
def s_(b, v): return b['slogans'][v % len(b['slogans'])] + '.'
def packet(b, v=0): # seed packets: always a vegetable, always too large
    G, L, A = cols(b, v); c = C(72, 100, 460, 'cream'); c.fill(box(0, 0, 72, 22), G); nm(c, b, 36, 3, 64, 16, L, maxh=9); V = v % 3; c.fill(box(4, 25, 64, 56), 'sky'); c.fill(box(4, 68, 64, 13), 'tobacco'); c.clip(box(4, 25, 64, 56))
    if V == 0: c.shape('24,90 14,60 24,34 40,32 56,36 62,62 52,90', 'vermilion', 'oxblood', 'salmon', b=4, d=(-4, -4)); [c.shape(limb(f'40,34 {x},{y}', [3, 5, 1]), 'bottle') for x, y in ((26, 28), (54, 28), (44, 22))]
    elif V == 1: c.shape('18,46 28,36 54,38 64,52 56,72 30,86 16,70', 'white', 'rose', b=5, d=(-3, -5)) and c.shape('18,46 28,36 54,38 64,52 40,50', 'plum', 'soot', 'rose', b=3); [c.shape(limb(f'42,38 {x},24', [3, 7, 2]), 'sage', 'bottle') for x in (30, 44, 58)]
    else: c.shape('10,74 14,56 34,46 58,50 66,66 58,84 26,88', 'orange', 'brick', 'lemon', b=4); [c.line(q, 'brick', .8) for q in ('36,46 28,64 32,88', '44,47 44,66 44,88', '34,47 18,62 20,86')]; c.shape(limb('38,47 40,38 36,32', [4, 3, 3]), 'bottle')
    with c.at(12, 72, .035) as d: legs(d, 0, 50, 60, 'navy'); torso(d, 0, 0, 60, 'white'); head(d, 0, -26, .6, hat='straw')
    c.un(); c.txt(['TOMATO', 'TURNIP', 'SQUASH'][V] if b['id'] == 'seed_catalog' else ['WHEAT', 'BROOMCORN', 'TRY'][V], 36, 86, 50, 6, 'tuscan', 'oxblood'); c.fitpara(s_(b, v), 5, 91, 62, 7, 'mill', 'soot', 2.9, align='c'); return c
FORM = dict( # which brand is sold in what
    can='percolator_pete mighty_fine sort_of_corn gravy_train soup_kitchenette captain_muir uncle_ferd lard_have cover_up_paint lye_abed company_store golden_acre'.split(),
    carton='brekko pancake_pa wash_powder nice_and_clean snowdrift_no strike_nowhere mothers_ruin_tea throatsman old_plank gold_lung lady_wren nicotreat quietus vitality_crystals lumina_salts bunion_brothers false_teeth hard_times_choc big_shot_bar chewsday sharpish cutlass yeast_cake tri_state_powder dust_no_more kidney_club nuts_to_you butterish hen_ambition contented_hen liverena duke_the_dog crystal_wells burning_question hot_date'.split(),
    bottle='jolt_cola glee_cola gulp pop_hargis citra_squeeze grove_grape near_miss almost regret judge_overby mule_jump dew_process old_senator colonel_buttrick ray_o_health mrs_tansy crails_tonic pep_o_lene sit_down gusset_drench bovinol hair_today halitoxin sour_sister gun_oil purrfect_motor_oil sulphur_sal gloria_vandeleur slumbereze wall_street_barber'.split(),
    tin='havana_ish granny_leaf holy_smoke fishing_lure gun_oil ham_what'.split(), round='snuffles mans_best bunion_brothers grandma_embry rex_valiant false_teeth lumina_salts'.split(), packet='seed_catalog hope_seed'.split())
def labels():
    O = []; F = dict(can=can, carton=carton, bottle=bottle_label, tin=flat_tin, round=lambda b, v: flat_tin(b, v, True), packet=packet); M = dict(can=[.265, .11], carton=[.13, .18], bottle=[.09, .066], tin=[.12, .086], round=[.07, .07], packet=[.08, .115])
    for f, ids in FORM.items():
        for i in ids:
            if i not in DATA: continue
            b = DATA[i]
            for v in range(3 if f == 'packet' else min(3, max(1, len(goods(b))))):
                im = F[f](b, v).im(); a = im.getchannel('A'); q = litho(im, 11, .5, seed(i + f)); q = print_wear(q, i + f + str(v), fade=.03, stain=.12, crease=0, edge=.25, dirt=.15, miss=1); q.putalpha(a); O.append((f'label:{i}:{f}{v}', q, dict(brand=i, form=f, product=goods(b)[v % len(goods(b))], m=M[f])))
    return O
def matchbook(b):
    """The cover laid flat: back, spine with the striker, front. 100 x 118."""
    G, L, A = cols(b, 0); c = C(100, 118, 420, G); s = b['slogans']; c.fill(box(47, 0, 6, 118), dk(G, .25)); c.fill(box(53, 104, 47, 9), '#4a3a32'); [c.fill(ell(53 + i * 1.1, 104 + (i * 7 % 9), .35), '#7a6458') for i in range(43)]; c.shape(box(73, 107.4, 6, 1.4), 'tin', 'slate', 'white', b=.3); c.put(pic(b['id'], (G, L, A)), 60, 10, 33); nm(c, b, 76.5, 46, 41, 34, L, maxh=9); c.fitpara(b['motto'], 56, 84, 41, 14, 'mill', A if abs(lm(A) - lm(G)) > 70 else L, 4, align='c'); c.fill(box(4, 8, 39, 92, 1), L); D_ = 'soot' if lm(L) > 128 else 'cream'; c.fitpara('\n'.join(q + '.' if q[-1] not in '?!.' else q for q in s), 7, 14, 33, 60, 'mill', D_, 4.2, align='c', lead=.9); c.rule(10, 82, 37, D_, .4, 'swell'); c.txt('CLOSE COVER BEFORE ASKING' if b['id'] == 'burning_question' else 'CLOSE COVER. OPEN MIND', 23.5, 91, 32, 2.3, 'gothic', D_); return c
def calendar(b):
    """Picture above, a pad below: `pad` in print.json says where the month goes."""
    G, L, A = cols(b, 0); c = C(62, 100, 620, 'cream'); c.fill(box(0, 0, 62, 60), G); c.rays(31, 26, 18, 60, lt(G, .09), within=box(0, 0, 62, 60)); c.fill(box(3, 3, 56, 40), lt(G, .1) if lm(G) < 128 else dk(G, .06)); c.line(box(3, 3, 56, 40), L, .5); c.put(pic(b['id'], (G, L, A), 420), 13, 4, 37); nm(c, b, 31, 45, 56, 10, L, maxh=6); c.txt(b['motto'], 31, 57.4, 52, 2.4, 'mill', L); c.fill(box(4, 62, 54, 34), 'white'); c.line(box(4, 62, 54, 34), 'tin', .3); [c.fill(ell(x, 61.6, .7), 'tin') for x in (16, 46)]; c.fill(ell(31, 1.6, .7), 'soot'); return c
def month(y, m):
    import calendar as K; c = C(54, 34, 432, 'white'); c.fill(box(0, 0, 54, 6), 'oxblood'); c.txt(f'{K.month_name[m].upper()} {y}', 27, 3, 44, 3, 'roman', 'cream'); W = K.Calendar(6).monthdayscalendar(y, m); [c.txt('SMTWTFS'[i], 3.9 + i * 7.7, 8.4, 0, 1.5, 'gothic', 'oxblood' if i == 0 else 'soot') for i in range(7)]; h = 23.4 / len(W)
    for j, w in enumerate(W): [c.txt(str(d), 3.9 + i * 7.7, 10.4 + h * (j + .5), 5.4, min(3, h * .66), 'slab', 'vermilion' if i == 0 else 'soot') for i, d in enumerate(w) if d]
    return c
def fan(b):
    G, L, A = cols(b, 0); c = C(100, 110, 440); q = sp('50,2 82,8 97,34 92,68 70,88 56,96! 44,96! 30,88 8,68 3,34 18,8'); c.shape(q, 'cream', dk('cream', .3), b=3); c.clip(q); c.fill(box(0, 60, 100, 60), G); c.put(pic(b['id'], (G if lm(G) < 170 else 'soot' and G, L, A)), 28, 14, 44) if lm(G) < 128 else c.put(pic(b['id'], (G, L, A)), 28, 14, 44); nm(c, b, 50, 63, 72, 13, L, maxh=7); c.txt(b['motto'], 50, 82, 56, 3, 'mill', L); c.un(); c.line(q, dk(G, .2), .8); c.shape(box(47, 88, 6, 22, 1), 'ochre', 'tobacco'); [c.fill(ell(50, y, .8), 'tin') for y in (91, 94)]; return c
# ---------------------------------------------------------------- a pack of cards
def suit(c, s, x, y, k, col=None, r=0):
    with c.at(x, y, k, r) as c:
        q = {'h': '0,48! -44,2 -40,-34 -14,-40 0,-20! 14,-40 40,-34 44,2', 'd': '0,-50! 36,0! 0,50! -36,0!', 's': '0,-50! 40,-4 40,24 16,28 3,14! 6,34 16,48! -16,48! -6,34 -3,14! -16,28 -40,24 -40,-4', 'c': None}[s]
        if s == 'c': [c.fill(ell(a, b, 20), col or 'soot') for a, b in ((0, -26), (-22, 6), (22, 6))]; c.fill('-4,-10! 4,-10! 5,30 16,48! -16,48! -5,30', col or 'soot')
        else: c.fill(q, col or ('#b3261e' if s in 'hd' else 'soot'))
COURT = {'K': dict(h=dict(hat='crown', beard=.35, hair='tobacco', brow=-.5, mouth='flat', eyes='side'), d=dict(hat='crown', mou='walrus', hair='bone', jowl=1.3, eyes='closed', mouth='smile'), s=dict(hat='crown', style='bald', brow=-1.2, mouth='frown', jowl=.8, chin=.8), c=dict(hat='crown', beard=.2, hair='soot', mouth='open', specs=True)),
 'Q': dict(h=dict(hat='crown', style='wave', hair='mustard', lips='vermilion', eyes='wink', mouth='smirk'), d=dict(hat='crown', style='bob', hair='soot', lips='vermilion', eyes='half', mouth='flat'), s=dict(hat='crown', style='bun', hair='tin', old=1, mouth='frown', specs=True), c=dict(hat='crown', style='curl', hair='rust', lips='vermilion', eyes='wide', mouth='o', brow=1)),
 'J': dict(h=dict(hat='flat', hatc='cobalt', mouth='grin', hair='rust'), d=dict(hat='derby', hatc='soot', eyes='side', mou='pencil', turn=.6), s=dict(hat='fedora', hatc='slate', brow=-1, eyes='side', mouth='smirk'), c=dict(hat='straw', hatc='mustard', eyes='closed', mouth='open', hair='tobacco'))}
HOLD = {'Kh': 'gun', 'Kd': 'bag', 'Ks': 'gavel', 'Kc': 'paper', 'Qh': 'rose', 'Qd': 'glass', 'Qs': 'fan', 'Qc': 'letter', 'Jh': 'bottle', 'Jd': 'ace', 'Js': 'gun', 'Jc': 'bottle'}
def held(c, w, x, y):
    if w == 'gun': c.fill(poly(f'{x - 3},{y}! {x - 3},{y - 12}! {x},{y - 13}! {x + 1},{y - 2}! {x + 6},{y + 3}! {x + 3},{y + 5}!'), 'soot')
    elif w == 'bag': c.shape(ell(x, y - 6, 6, 7), 'mustard', 'tobacco'); c.txt('$', x, y - 5, 0, 6, 'slab', 'soot')
    elif w == 'gavel': c.line(f'{x},{y}! {x},{y - 13}!', 'tobacco', 1.6); c.fill(box(x - 5, y - 17, 10, 5, 1), 'tobacco')
    elif w in ('paper', 'letter'): c.shape(poly(f'{x - 5},{y - 14}! {x + 6},{y - 13}! {x + 5},{y - 1}! {x - 6},{y - 2}!'), 'white', 'tin'); [c.line(f'{x - 3},{y - 11 + i * 2.4}! {x + 3},{y - 10.6 + i * 2.4}!', 'soot', .4) for i in range(4)]
    elif w == 'rose': c.line(f'{x},{y} {x + 1},{y - 9}', 'bottle', 1); c.shape(ell(x + 1, y - 12, 4), 'vermilion', 'oxblood', 'salmon', b=1)
    elif w == 'glass': c.shape(poly(f'{x - 4},{y - 14}! {x + 6},{y - 14}! {x + 1},{y - 7}!'), 'sky', 'cobalt', 'white'); c.line(f'{x + 1},{y - 7}! {x + 1},{y}!', 'tin', .8)
    elif w == 'fan': [c.line(f'{x},{y}! {x - 8 + i * 4},{y - 13 + abs(i - 2) * 1.6}!', ('plum', 'gilt')[i % 2], 2) for i in range(5)]
    elif w == 'bottle': c.shape(f'{x - 2.6},{y}! {x - 2.6},{y - 9} {x - 1},{y - 12} {x - 1},{y - 17}! {x + 1},{y - 17}! {x + 1},{y - 12} {x + 2.6},{y - 9} {x + 2.6},{y}!', 'bottle', 'soot', 'sage', b=.6)
    else: c.fill(poly(f'{x - 4},{y - 13}! {x + 4},{y - 14}! {x + 5},{y - 2}! {x - 3},{y - 1}!'), 'white'); suit(c, 's', x + .5, y - 7.5, .06)
def card(r, s):
    c = C(71, 100, 284, '#f6efdd'); k = '#b3261e' if s in 'hd' else 'soot'; P_ = {1: [(.5, .5)], 2: [(.5, .16), (.5, .84)], 3: [(.5, .16), (.5, .5), (.5, .84)], 4: [(a, b) for a in (.3, .7) for b in (.18, .82)]}; P_[5] = P_[4] + [(.5, .5)]; P_[6] = [(a, b) for a in (.3, .7) for b in (.18, .5, .82)]; P_[7] = P_[6] + [(.5, .34)]; P_[8] = P_[7] + [(.5, .66)]; P_[9] = [(a, b) for a in (.3, .7) for b in (.17, .39, .61, .83)] + [(.5, .5)]; P_[10] = P_[9][:8] + [(.5, .28), (.5, .72)]
    if r in COURT:
        c.line(box(13, 9, 45, 82), 'cobalt', .5); c.fill(box(13.4, 9.4, 44.2, 81.2), '#f1e3bd'); K = {'h': 'vermilion', 'd': 'mustard', 's': 'cobalt', 'c': 'bottle'}[s]; H2 = {'h': 'cobalt', 'd': 'vermilion', 's': 'mustard', 'c': 'vermilion'}[s]
        for q in range(2):
            c.c.save(); c.c.translate(35.5, 50); c.c.rotate(180 * q); c.clip(poly('-22,-41! 22,-41! 22,-5! -22,5!')); h_ = COURT[r][s]; bust(c, -1, -18, .24, K, H2, 'gilt', 'dress' if r == 'Q' else 'suit', lapel=H2); [c.fill(star(-1 + a, 6 - abs(a) * .3, 1.4, .6, 4), 'gilt') for a in (-14, -10, 10, 14)]; head(c, -1, -19, .27, **h_); hand(c, 11, 4, .10, -90, 'hold'); held(c, HOLD[r + s], 13, -3); c.un(); suit(c, s, -17, -34, .09); c.c.restore()
        c.line('13.4,55! 57.6,45!', 'gilt', 1.2)
    elif r == 'A' : (c.fill(ell(35.5, 50, 23), k), c.put(pic('dew_process', ('#1d1a18', '#f6efdd', '#b8923f')), 20, 34, 31), c.txt('DUE PROCESS PLAYING CARDS', 35.5, 78, 46, 2.6, 'roman', k), c.txt('SHUFFLED BY A JUDGE', 35.5, 83, 34, 2.2, 'gothic', k)) if s == 's' else suit(c, s, 35.5, 50, .3)
    else: [suit(c, s, 35.5 + (a - .5) * 71 * .92, 50 + (b - .5) * 100 * .96, .145, r=180 if b > .55 else 0) for a, b in P_[int(r)]]
    for q in range(2): c.c.save(); c.c.translate(35.5, 50); c.c.rotate(180 * q); c.txt(r, -29.4, -41.5, 7, 9, 'slab', k); suit(c, s, -29.4, -30, .075); c.c.restore()
    c.line(box(.6, .6, 69.8, 98.8, 4), 'bone', .6); return c
def cardback(i):
    b = DATA[('drowse_agency', 'possums', 'red_hen')[i]]; k = ('cobalt', 'oxblood', 'bottle')[i]; c = C(71, 100, 460, '#f6efdd'); c.fill(box(4, 4, 63, 92, 3), k); c.clip(box(4, 4, 63, 92, 3)); [c.line(q, '#f6efdd', .35) for j in range(-24, 24) for q in (f'{j * 5},0! {j * 5 + 100},100!', f'{j * 5 + 100},0! {j * 5},100!')]; [c.fill(ell(4.75 + a * 5, 5 + q * 5, .8), '#f6efdd') for a in range(14) for q in range(20)]; c.un()
    for q in range(2): c.c.save(); c.c.translate(35.5, 50); c.c.rotate(180 * q); c.fill(ell(0, -21, 17), '#f6efdd'); c.fill(ell(0, -21, 15.6), k); c.put(pic(b['id'], (INK[k], '#f6efdd', '#b8923f')), -11.5, -32.5, 23); c.c.restore()
    c.line(box(6, 6, 59, 88, 2), '#f6efdd', .7); return c
# ---------------------------------------------------------------- money that is no longer money
def guill(c, x, y, a, b, n, m, col, w=.16): # an engine-turned rosette
    for j in range(n): q = [(x + (a + b * math.sin(m * t + j * 6.283 / n)) * math.cos(t), y + (a + b * math.sin(m * t + j * 6.283 / n)) * math.sin(t)) for t in np.linspace(0, 6.2832, 220)]; c.line(poly(q), col, w)
NOTES = [('last_national', 'bottle', 'THE LAST NATIONAL BANK', 'will pay the bearer, if it is still a bearer', dict(style='white', hair='bone', old=1, mou='walrus', jowl=.8, brow=-.5, mouth='flat'), 'Barely Any Reserve'), ('optimists_bank', 'cobalt', 'MERCHANTS & OPTIMISTS TRUST', 'is confident of paying the bearer', dict(style='slick', mouth='grin', brow=1.4, mou='pencil'), 'Backed by a Very Good Feeling'), ('company_store', 'oxblood', 'THE COMPANY COMPANY', 'good for goods, at our store, at our price', dict(hat='topper', style='bald', jowl=1.3, mou='handle', mouth='smirk', eyes='side'), 'Not Good Anywhere Else. We Checked')]
def note(i, v):
    bid, k, T, words, h_, sm = NOTES[i]; c = C(234, 100, 936, '#efe8cf'); c.fill(box(6, 6, 222, 88), lt(k, .82)); [c.line(f'6,{6 + j * 1.1}! 228,{6 + j * 1.1}!', k, .10) for j in range(80)]; c.frame(3, k, .9, kind='double')
    for x in (26, 208): guill(c, x, 24, 10, 3.6, 7, 9, k); guill(c, x, 76, 10, 3.6, 7, 9, k); c.fill(ell(x, 24, 8), '#efe8cf'); c.txt(str(v), x, 24, 11, 9, 'fat', k); c.fill(ell(x, 76, 8), '#efe8cf'); c.txt(str(v), x, 76, 11, 9, 'fat', k)
    guill(c, 117, 54, 26, 6, 11, 16, k, .14); c.fill(ell(117, 52, 21, 26), '#efe8cf'); d = C(100, 124, 500); d.fill(box(0, 0, 100, 124), '#b9b2a2'); bust(d, 50, 54, .62, '#4a4640', '#eeeeee', '#222222', skin='#cfcabd'); head(d, 50, 52, .64, skin='#cfcabd', cheek=0, **{**h_, 'hair': h_.get('hair', 'soot')}); c.clip(ell(117, 52, 21, 26)); c.put(engrave(d.im(), 4.2, k, ang=28, wob=.15, cross=False), 96, 26, 42); c.un(); c.line(ell(117, 52, 21, 26), k, .9)
    c.txt(T, 117, 14, 150, 8, 'roman', k, arch=2.4); c.para(words, 40, 34, 48, 3.8, 'spencerian', 'soot', align='c'); c.txt({1: 'ONE', 5: 'FIVE', 10: 'TEN', 20: 'TWENTY'}[v] + ' DOLLARS', 172, 42, 62, 8, 'tuscan', k); c.fitpara(sm + '.', 146, 53, 52, 12, 'old', 'soot', 3.4, align='c'); c.txt('No. 000' + str(seed(T + str(v)) % 9000 + 1000), 64, 64, 34, 3.6, 'slab', 'vermilion'); c.txt('H. B. Whistler', 62, 80, 34, 5, 'spencerian', 'soot', stretch=1.7); c.txt('Cashier, Formerly', 62, 88, 26, 2.3, 'old', 'soot'); c.txt('illegible', 172, 78, 24, 5, 'ink', 'soot'); c.txt('President, Resting', 172, 88, 28, 2.3, 'old', 'soot'); im = c.im()
    if i == 0 and v in (5, 20): d = C(234, 100, 936); d.txt('VOID', 117, 52, 90, 26, 'stencil', 'vermilion', a=.6, rise=14); im.alpha_composite(d.im())
    return print_wear(im, T + str(v), paper='#efe8cf', fade=.06, folds=2, stain=.35, crease=.8, edge=.45, dirt=.4)
