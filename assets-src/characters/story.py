"""What people wear, by trade, and the named residents of src/content/residents read from their own words."""
from faces import *
import glob
# ---- cloth, in linear colour
WHITE = (.66, .64, .58); CREAM = (.58, .51, .38); HORN = ('horn', (.05, .028, .014)); PEARLB = ('horn', (.50, .46, .38)); BRASS = ('metal', (.50, .36, .14)); STEEL = ('metal', (.42, .42, .43))
SHIRTS = [('cotton', WHITE), ('cotton', (.44, .50, .58)), ('stripe', WHITE, (.13, .17, .30), 1.0), ('stripe', (.55, .53, .47), (.28, .08, .06), 1.3), ('cotton', (.40, .36, .26)), ('stripe', (.52, .54, .55), (.10, .10, .11), .8), ('cotton', (.30, .33, .30)), ('stripe', CREAM, (.22, .30, .22), 1.1)]
WORKSH = [('denim', (.13, .20, .30), (.33, .41, .50)), ('plaid', (.24, .055, .04), (.03, .025, .025), 5., (.45, .40, .30)), ('cotton', (.26, .25, .22)), ('cotton', (.31, .25, .16)), ('stripe', (.40, .42, .44), (.08, .12, .22), .9), ('plaid', (.10, .14, .20), (.30, .30, .28), 4., (.04, .04, .05)), ('linen', (.46, .40, .29)), ('cotton', (.17, .20, .15)), ('denim', (.17, .23, .30), (.40, .45, .50))]
SUITS = [('herring', (.10, .10, .105), (.20, .20, .205)), ('twill', (.045, .055, .085), (.075, .09, .13)), ('herring', (.13, .095, .06), (.23, .175, .115)), ('twill', (.16, .15, .13), (.25, .235, .205)), ('pin', (.032, .036, .05), (.22, .22, .24), 2.2), ('plaid', (.17, .145, .105), (.10, .075, .05), 5.5, (.28, .22, .14)), ('twill', (.022, .022, .024), (.04, .04, .042)), ('herring', (.075, .09, .075), (.15, .165, .13)), ('twill', (.27, .23, .165), (.36, .32, .24)), ('pin', (.075, .075, .08), (.26, .26, .26), 1.8)]
PANTS = [('twill', (.10, .085, .065), (.17, .145, .11)), ('twill', (.13, .13, .13), (.21, .21, .21)), ('cord', (.17, .11, .055)), ('twill', (.24, .19, .12), (.33, .27, .18)), ('twill', (.05, .055, .065), (.09, .10, .115)), ('stripe', (.12, .12, .13), (.05, .05, .055), .7)]
DENIM = [('denim', (.045, .075, .14), (.17, .22, .31)), ('denim', (.08, .12, .19), (.27, .33, .40)), ('denim', (.03, .045, .085), (.11, .14, .20)), ('denim', (.14, .18, .24), (.36, .41, .46)), ('stripe', (.45, .46, .46), (.08, .11, .19), .55)]
TIES = [('tie', (.13, .018, .02), (.30, .24, .13)), ('tie', (.03, .05, .11), (.28, .28, .30)), ('tie', (.05, .09, .06), (.32, .26, .10), (.4, .1, .05)), ('satin', (.02, .02, .022)), ('tie', (.14, .08, .03), (.05, .03, .02), (.4, .3, .12)), ('stripe', (.10, .02, .03), (.40, .36, .26), 1.6), ('tie', (.20, .20, .22), (.05, .05, .06))]
PRINTS = [('floral', (.50, .47, .38), None, 2.4, [(.30, .05, .05), (.08, .14, .28), (.09, .16, .06)]), ('floral', (.10, .16, .28), None, 2.2, [(.55, .50, .42), (.45, .12, .10), (.16, .26, .14)]), ('dots', (.05, .06, .13), (.60, .57, .50), 1.6), ('floral', (.42, .16, .13), None, 2.0, [(.60, .52, .38), (.12, .05, .05), (.12, .18, .08)]), ('check', (.52, .48, .40), (.14, .24, .34), 1.0), ('floral', (.24, .32, .22), None, 2.6, [(.60, .50, .30), (.55, .22, .18), (.08, .14, .06)]), ('stripe', (.52, .49, .42), (.20, .28, .38), 1.4), ('cotton', (.17, .24, .33)), ('cotton', (.36, .13, .10)), ('dots', (.33, .07, .06), (.60, .55, .46), 1.8), ('floral', (.46, .37, .20), None, 2.8, [(.14, .20, .38), (.42, .10, .06), (.13, .17, .06)]), ('plaid', (.46, .42, .32), (.10, .20, .16), 3.6, (.40, .12, .08)), ('cotton', (.25, .28, .19)), ('floral', (.30, .24, .34), None, 2.2, [(.56, .50, .50), (.14, .07, .20), (.12, .17, .10)])]
BROWNL = ('leather', (.060, .028, .013), (.13, .065, .032)); BLACKL = ('leather', (.012, .010, .009), (.030, .026, .023)); TANL = ('leather', (.13, .065, .028), (.23, .125, .06)); OXBL = ('leather', (.05, .012, .009), (.10, .028, .02)); WHITEL = ('leather', (.55, .52, .46), (.62, .59, .52)); SOLE = ('rubber', (.022, .015, .011))
FELTS = [((.10, .095, .09), (.16, .155, .145)), ((.13, .085, .05), (.21, .145, .09)), ((.030, .028, .028), (.055, .052, .05)), ((.20, .17, .125), (.29, .25, .19)), ((.075, .085, .075), (.13, .14, .12)), ((.25, .235, .21), (.34, .32, .29))]
pick = lambda r, l: l[int(r.integers(len(l)))]
def leather(c, lace=(.03, .02, .015)): return {0: c, 1: SOLE, 2: ('cotton', lace), 3: BRASS}
def shirt(s, b=PEARLB, t=None): return {0: s, 1: t or ('cotton', (.3, .03, .03)), 2: b, 3: BRASS}
def cloth(s, b=HORN, second=None): return {0: s, 1: second or s, 2: b, 3: BRASS, 4: BROWNL}
def trousers(s, belt=BROWNL): return {0: s, 1: s, 2: HORN, 3: STEEL, 4: belt}
def felt(c, band=None): return {0: ('felt', *c), 1: band or ('cotton', tuple(np.array(c[0]) * .35))}
STRAW = {0: ('straw', (.50, .38, .19)), 1: ('cotton', (.05, .03, .02))}
def men_hair(r, D, slick=.3):
    L = D['look']; age = D['age']; o = D['origin']
    if o in ('black', 'brown', ): return [('curls', dict(seed=int(r.integers(4)), h=float(r.choice([.22, .35, .5])), recede=round(min(D['recede'], 1.2), 1)))]
    if age > 44 and r.random() < .28: L['bald'] = 1.; return [('men', dict(style='bald', seed=int(r.integers(4))))]
    st = str(r.choice(['side', 'side_r', 'slick', 'crop'], p=[.38, .24, slick, .38 - slick])); return [('men', dict(style=st, seed=int(r.integers(5)), recede=round(min(D['recede'], 1.6), 1), lift=float(r.choice([.8, 1., 1.3])), long=float(r.choice([.85, 1., 1.15])), mess=float(r.choice([.02, .1, .25]))))]
def women_hair(r, D):
    if D['age'] > 55: return [('women', dict(style=str(r.choice(['bun', 'bun', 'crown', 'high'])), seed=int(r.integers(4)), wave=.22))]
    st = str(r.choice(['bob', 'roll', 'bun'], p=[.55, .27, .18])); return [('women', dict(style=st, seed=int(r.integers(5)), length=float(r.choice([.8, .95, 1.1])), wave=float(r.choice([.25, .4, .5])), part=float(r.choice([3.6, -3.6, 2.]))))]
def face_hair(r, D, p=.25):
    if D['age'] > 26 and r.random() < p: return [('beard', dict(kind=str(r.choice(['moustache', 'brush', 'handlebar', 'moustache'])), seed=int(r.integers(4))))]
    return []
PRESETS = {}
def preset(f): PRESETS[f.__name__] = f; return f
def _suit(r, D, s=None, tie=True, vest=.4, kind=None, hat=.75, sh=None, shoe=None):
    s = s or pick(r, SUITS); w = [('shirt', dict(tie='tie' if tie is True else tie, pockets=0, collar_=str(r.choice(['point', 'small', 'spread']))), shirt(sh or pick(r, SHIRTS), t=pick(r, TIES)), dict(tuck=1)), ('shoes', dict(), leather(shoe or pick(r, [BROWNL, BLACKL, OXBL, BLACKL]))), ('trousers', dict(wide=float(r.choice([.080, .088])), crease=True), trousers(s, BLACKL))]
    if r.random() < vest: w.append(('jacket', dict(kind='waistcoat'), cloth(s)))
    w.append(('jacket', dict(kind=kind or str(r.choice(['suit', 'suit', 'double']))), cloth(s))); D['wear'] = w; D['hair'] = men_hair(r, D) + face_hair(r, D, .3); D['grime'] = .06; D['wearing'] = .2
    if r.random() < hat: q = r.random(); D['hat'] = ('hat', dict(kind='fedora', crown=float(r.choice([10., 11.])), brim=float(r.choice([5.2, 6., 6.6])), curl=float(r.choice([.7, 1., 1.3])), dent=float(r.choice([.8, 1.1])), seed=int(r.integers(3))), felt(pick(r, FELTS))) if q < .72 else ('hat', dict(kind='boater', crown=7.5, brim=5.6), {0: STRAW[0], 1: ('cotton', pick(r, [(.02, .03, .08), (.02, .02, .02), (.12, .02, .02)]))}) if q < .84 else ('cap', dict(kind='flat', puff=float(r.choice([.8, 1.1]))), {0: s, 1: s})
@preset
def man_town(r, D):
    if r.random() < .55: return _suit(r, D)
    p = pick(r, PANTS); D['wear'] = [('shirt', dict(tie=r.choice(['tie', 'bow', 'none']).replace('none', '') or None, sleeve=str(r.choice(['long', 'rolled'])), pockets=1), shirt(pick(r, SHIRTS), t=pick(r, TIES)), dict(tuck=1)), ('shoes', {}, leather(pick(r, [BROWNL, BLACKL, TANL]))), ('trousers', dict(wide=.086, belt='none'), trousers(p))]; D['wear'].append(('jacket', dict(kind='waistcoat'), cloth(pick(r, SUITS))) if r.random() < .5 else ('suspenders', {}, {0: ('cotton', pick(r, [(.05, .05, .06), (.12, .03, .03), (.25, .2, .12)])), 3: BRASS})); D['hair'] = men_hair(r, D) + face_hair(r, D); D['hat'] = pick(r, [None, ('hat', dict(kind='fedora', brim=5.6), felt(pick(r, FELTS))), ('cap', dict(kind='flat'), {0: pick(r, SUITS)}), ('hat', dict(kind='boater', crown=7.5, brim=5.6), STRAW)]); D['grime'] = .12; D['wearing'] = .35
@preset
def clerk(r, D): D['wear'] = [('shirt', dict(tie='tie', pockets=1), shirt(pick(r, SHIRTS[:4]), t=pick(r, TIES)), dict(tuck=1)), ('shoes', {}, leather(BLACKL)), ('trousers', dict(wide=.084, belt='none'), trousers(pick(r, PANTS))), ('jacket', dict(kind='waistcoat'), cloth(pick(r, SUITS)))]; D['hair'] = men_hair(r, D, .1); D['extras'] = [pick(r, ['visor', ('specs', dict(kind='round')), 'pencil'])]; D['grime'] = .05; D['wearing'] = .3
@preset
def banker(r, D): _suit(r, D, pick(r, [SUITS[1], SUITS[4], SUITS[6], SUITS[9], SUITS[0]]), vest=1., kind=str(r.choice(['suit', 'double'])), sh=SHIRTS[0], shoe=BLACKL); D['extras'] = ['chain'] + ([('specs', dict(kind=str(r.choice(['round', 'oval', 'pince']))))] if r.random() < .55 else []); D['wearing'] = .05; D['grime'] = .02
@preset
def well_off_man(r, D): _suit(r, D, pick(r, [SUITS[8], SUITS[3], SUITS[1]]), vest=1., kind='double', sh=SHIRTS[0], shoe=pick(r, [OXBL, TANL])); D['extras'] = ['chain']; D['wearing'] = 0.; D['grime'] = .0
@preset
def gangster(r, D): _suit(r, D, pick(r, [SUITS[4], SUITS[6], SUITS[9], ('pin', (.03, .03, .032), (.32, .31, .28), 2.4)]), vest=.5, kind='double', sh=pick(r, [('cotton', (.035, .035, .04)), SHIRTS[0], ('cotton', (.20, .06, .06)), ('cotton', (.12, .16, .24))]), hat=1., shoe=BLACKL); D['hat'] = ('hat', dict(kind='fedora', brim=6.6, crown=11., curl=1.2), felt(pick(r, FELTS[:3] + FELTS[5:]))); D['wearing'] = .08; D['grime'] = .04
@preset
def preacher(r, D): _suit(r, D, ('twill', (.020, .020, .021), (.036, .036, .038)), tie=pick(r, [True, 'bow']), vest=1., kind='tails', sh=SHIRTS[0], hat=0, shoe=BLACKL); D['wear'][0][2][1] = ('satin', (.012, .012, .013)); D['hat'] = pick(r, [None, ('hat', dict(kind='felt', brim=6.5, crown=10.5), felt(FELTS[2]))]); D['wearing'] = .5
@preset
def musician(r, D): _suit(r, D, ('twill', (.018, .018, .020), (.030, .030, .034)), tie='bow', vest=.6, kind='tails', sh=SHIRTS[0], hat=.2, shoe=BLACKL); D['wear'][0][2][1] = ('satin', pick(r, [(.012, .012, .013), (.20, .02, .03)])); D['wearing'] = .15
@preset
def farmer(r, D):
    D['wear'] = [('shirt', dict(sleeve=str(r.choice(['rolled', 'long'])), collar_=str(r.choice(['small', 'point'])), open_=bool(r.random() < .4)), shirt(pick(r, WORKSH)), dict(tuck=1)), ('shoes', dict(kind='boot', toe=.7), leather(pick(r, [BROWNL, TANL])))]; D['look']['sun'] = float(r.uniform(.7, 1.1)); d = pick(r, DENIM); q = r.random()
    D['wear'] += [('overalls', dict(patched=bool(r.random() < .6)), {0: d, 1: pick(r, DENIM), 2: BRASS, 3: BRASS})] if q < .68 else [('trousers', dict(belt='belt', cuffed=False, wide=.088), trousers(pick(r, PANTS[2:4] + DENIM[:2]))), ('suspenders', {}, {0: ('cotton', (.15, .11, .07)), 3: BRASS})]
    if r.random() < .22: D['wear'].append(('jacket', dict(kind='work'), cloth(pick(r, DENIM[:2] + [('cord', (.13, .08, .04))]))))
    D['hat'] = pick(r, [('hat', dict(kind='straw', brim=float(r.choice([7.5, 9.])), crown=10., seed=int(r.integers(5)), soft=.4), {0: ('straw', pick(r, [(.50, .38, .19), (.40, .30, .16), (.55, .45, .27)])), 1: STRAW[1]}), ('hat', dict(kind='felt', brim=6.5, crown=10., soft=1., seed=int(r.integers(5))), felt(pick(r, FELTS)))]); D['hair'] = men_hair(r, D, .05) + face_hair(r, D); D['grime'] = float(r.uniform(.35, .6)); D['wearing'] = float(r.uniform(.5, .8)); D['dust'] = pick(r, [(.21, .145, .085), (.24, .12, .065), (.17, .14, .10)])
@preset
def worker(r, D):
    D['wear'] = [('shirt', dict(sleeve=str(r.choice(['rolled', 'rolled', 'long'])), pockets=2, open_=bool(r.random() < .5)), shirt(pick(r, WORKSH)), dict(tuck=1)), ('shoes', dict(kind='boot', toe=.8), leather(pick(r, [BROWNL, BLACKL])))]; D['wear'] += [('overalls', dict(patched=False), {0: pick(r, DENIM), 1: DENIM[0], 2: BRASS, 3: BRASS})] if r.random() < .42 else [('trousers', dict(belt=str(r.choice(['belt', 'none'])), cuffed=False, wide=.088), trousers(pick(r, PANTS + DENIM[:1])))] + ([('suspenders', {}, {0: ('cotton', (.06, .06, .07)), 3: STEEL})] if r.random() < .6 else [])
    if r.random() < .3: D['wear'].append(('jacket', dict(kind='waistcoat'), cloth(pick(r, SUITS), HORN)))
    D['hat'] = pick(r, [('cap', dict(kind='flat', puff=float(r.choice([.8, 1.1, 1.3]))), {0: pick(r, SUITS + [('denim', (.05, .08, .14), (.15, .2, .28))])}), ('hat', dict(kind='felt', brim=5.5, crown=10., soft=1.2, seed=int(r.integers(5))), felt(pick(r, FELTS))), None]); D['hair'] = men_hair(r, D, .08) + face_hair(r, D); D['grime'] = float(r.uniform(.3, .55)); D['wearing'] = float(r.uniform(.45, .7)); D['dust'] = (.09, .075, .06); D['look']['sun'] = .5
@preset
def miner(r, D): worker(r, D); D['hat'] = ('cap', dict(kind='miner'), {0: ('linen', (.16, .14, .11)), 1: STEEL, 3: ('metal', (.50, .38, .16)), 4: BLACKL}); D['grime'] = .8; D['dust'] = (.035, .034, .034); D['look']['dirt'] = .8; D['look']['sun'] = .05
@preset
def drifter(r, D):
    D['wear'] = [('shirt', dict(sleeve='long', open_=True), shirt(pick(r, WORKSH)), dict(tuck=1)), ('shoes', dict(kind='oxford'), leather(BROWNL)), ('trousers', dict(wide=.090, belt='belt'), trousers(pick(r, PANTS))), ('jacket', dict(kind='suit'), cloth(pick(r, SUITS)))]; D['hat'] = ('hat', dict(kind='felt', brim=5.8, crown=10., soft=1.6, seed=int(r.integers(9))), felt(pick(r, FELTS))); D['hair'] = men_hair(r, D, 0.05); D['hair'][0][1].update(mess=.3) if D['hair'][0][0] == 'men' else 0; D['look'].update(stubble=.95, beard=1., sun=.9, dirt=.35); D['grime'] = .6; D['wearing'] = .85
@preset
def hobo(r, D): drifter(r, D); D['wear'][3] = ('jacket', dict(kind='coat'), cloth(pick(r, [('herring', (.08, .07, .055), (.15, .13, .10)), ('twill', (.06, .065, .055), (.10, .105, .09))]))); D['hair'].append(('beard', dict(kind='full', seed=int(r.integers(4))))); D['look'].update(dirt=.6); D['grime'] = .8; D['wearing'] = 1.
@preset
def moonshiner(r, D): farmer(r, D); D['wear'] = [w for w in D['wear'] if w[0] != 'suspenders']; D['hair'] = men_hair(r, D, 0.05) + [('beard', dict(kind=str(r.choice(['full', 'goatee', 'prophet'])), seed=int(r.integers(4))))]; D['wear'].append(('jacket', dict(kind='waistcoat'), cloth(pick(r, [('cord', (.08, .05, .03)), ('herring', (.10, .09, .07), (.17, .15, .12))])))); D['hat'] = ('hat', dict(kind='felt', brim=7., crown=10., soft=1.8, seed=int(r.integers(9))), felt(pick(r, FELTS))); D['look']['dirt'] = .3
def _law(r, D, s, hat, tie=True, badge=True, jacket='uniform', sam=False, tr=None, boots=False, sh=None):
    w = [('shirt', dict(tie='tie' if tie else None, uniform=True, pockets=2), {**shirt(sh or s, BRASS if jacket is None else HORN, ('satin', (.014, .014, .016)))}, dict(tuck=1)), ('shoes', dict(kind='cavalry', shaft=.38, heel=.026) if boots else dict(kind='oxford', toe=.8), leather(BLACKL if not boots else pick(r, [BLACKL, OXBL]))), ('trousers', dict(cuffed=False, wide=.080 if not boots else .084, belt='belt', crease=not boots), trousers(tr or s, BLACKL))]
    if jacket: w.append(('jacket', dict(kind=jacket), {**cloth(s, BRASS), 3: BRASS}))
    w.append(('gunbelt', dict(cross=sam), {0: BLACKL if r.random() < .5 else BROWNL, 1: ('horn', (.05, .025, .012)), 3: BRASS})); D['wear'] = w; D['hat'] = hat; D['hair'] = men_hair(r, D, .12) + face_hair(r, D, .35); D['extras'] = ['badge'] if badge else []; D['grime'] = .12; D['wearing'] = .2
NAVY = ('twill', (.016, .020, .036), (.030, .036, .060)); KHAKI = ('twill', (.24, .185, .105), (.32, .255, .155)); OLIVE = ('twill', (.12, .115, .065), (.18, .17, .10)); GREYU = ('twill', (.15, .155, .16), (.22, .225, .235))
@preset
def police(r, D): _law(r, D, NAVY, ('cap', dict(kind='police'), {0: NAVY, 1: ('cotton', (.012, .013, .02)), 3: ('metal', (.48, .40, .22)), 4: BLACKL}), sh=pick(r, [('cotton', (.20, .27, .36)), ('cotton', (.42, .44, .46)), NAVY]), sam=bool(r.random() < .35))
@preset
def deputy(r, D): u = pick(r, [KHAKI, OLIVE, GREYU, KHAKI]); q = r.random(); _law(r, D, u, ('hat', dict(kind='western', crown=11., brim=7.6, curl=float(r.choice([.5, .8]))), felt(pick(r, FELTS))), jacket=None if q < .6 else 'leather', tr=pick(r, [u, PANTS[0], PANTS[1]]), boots=bool(r.random() < .4)); D['wear'][3:3] = [] ; D['grime'] = .3; D['wearing'] = .4; D['look']['sun'] = .7
@preset
def sheriff(r, D): _suit(r, D, pick(r, [SUITS[2], SUITS[8], SUITS[3], SUITS[0]]), vest=1., kind='suit', hat=0, shoe=TANL); D['wear'][1] = ('shoes', dict(kind='western', shaft=.32, heel=.036, toe=1.), leather(TANL)); D['wear'].append(('gunbelt', {}, {0: TANL, 1: ('horn', (.45, .40, .30)), 3: STEEL})); D['hat'] = ('hat', dict(kind='western', crown=12., brim=8.5, curl=.8), felt(pick(r, [FELTS[3], FELTS[5], FELTS[0]]))); D['extras'] = [('badge', {})]; D['wearing'] = .35; D['grime'] = .2; D['look']['sun'] = .8
@preset
def ranger(r, D): _law(r, D, KHAKI, ('hat', dict(kind='western', crown=11.5, brim=8., curl=.6), felt(FELTS[3])), jacket=None, tr=pick(r, [KHAKI, PANTS[0]]), boots=True); D['look']['sun'] = .9
@preset
def guard(r, D): _law(r, D, pick(r, [KHAKI, GREYU]), ('hat', dict(kind='campaign', crown=11., brim=7.8), felt(((.20, .165, .11), (.27, .23, .16)))), jacket='uniform', boots=bool(r.random() < .5), sam=True)
@preset
def doctor(r, D): _suit(r, D, pick(r, [SUITS[0], SUITS[3], SUITS[1]]), tie=pick(r, [True, 'bow']), vest=1., sh=SHIRTS[0], hat=0); D['wear'][-1] = ('jacket', dict(kind='lab'), cloth(('cotton', (.62, .61, .57)), PEARLB)); D['extras'] = [('specs', dict(kind=str(r.choice(['round', 'half', 'oval']))))] if r.random() < .7 else []
# ---- women
def _shoes_f(r, c=None, flat=False): return ('shoes', dict(sex='female', kind='lady', heel=float(r.choice([.034, .044])), strap=bool(r.random() < .6)) if not flat else dict(sex='female', kind='oxford', heel=.022), leather(c or pick(r, [BLACKL, BROWNL, OXBL, TANL])))
@preset
def woman_town(r, D):
    k = r.random(); pr = pick(r, PRINTS); col = pick(r, [('cotton', WHITE), ('cotton', CREAM), pr]); D['wear'] = [('dress', dict(sleeve=str(r.choice(['short', 'elbow', 'long', 'puff'])), long_=float(r.choice([.62, .66, .70])), collar_=str(r.choice(['flat', 'point', 'bow', 'flat'])), neck=str(r.choice(['round', 'vee', 'round'])), flare=float(r.choice([.22, .30, .38])), buttons=int(r.choice([0, 4, 6]))), {0: pr, 1: col, 2: pick(r, [HORN, PEARLB]), 3: BRASS}), _shoes_f(r)]
    if k < .22: D['wear'].append(('jacket', dict(sex='female', kind='cardigan'), {0: ('knit', pick(r, [(.20, .05, .05), (.10, .15, .22), (.34, .28, .18), (.14, .17, .10)])), 1: ('knit', pick(r, [(.20, .05, .05), (.10, .15, .22), (.34, .28, .18)])), 2: PEARLB}))
    elif k < .38: D['wear'].append(('jacket', dict(sex='female', kind='coat'), cloth(pick(r, SUITS[:4] + SUITS[7:9]))))
    D['hair'] = women_hair(r, D); q = r.random(); D['hat'] = ('scarf', dict(kind='cloche'), felt(pick(r, FELTS + [((.16, .03, .035), (.24, .06, .06)), ((.03, .05, .10), (.06, .09, .15))]))) if q < .30 else ('hat', dict(kind='fedora', brim=4., crown=8.5, curl=1.5, z=5.4, tilt=.05), felt(pick(r, FELTS))) if q < .45 else None; D['extras'] = pick(r, [[], [], ['pearls'], [('earrings', dict(r=.006))], [('specs', dict(kind='round'))]]); D['look']['stocking'] = (.36, .22, .14) if D['look']['tone'] < 1.3 else None; D['grime'] = .06; D['wearing'] = .3
@preset
def well_off_woman(r, D): D['wear'] = [('dress', dict(sleeve='long', long_=.74, collar_='bow', flare=.34, buttons=0), {0: ('satin', pick(r, [(.05, .08, .16), (.17, .02, .04), (.05, .12, .10), (.32, .24, .16)])), 1: ('satin', CREAM), 2: PEARLB, 3: BRASS}), _shoes_f(r, BLACKL)]; D['hair'] = women_hair(r, D); D['extras'] = ['pearls', ('earrings', dict(r=.005))]; D['hat'] = ('scarf', dict(kind='cloche'), felt(FELTS[2], ('satin', (.3, .25, .18)))); D['look'].update(lipstick=.8, powder=.5, stocking=(.36, .22, .14)); D['grime'] = 0.; D['wearing'] = 0.
@preset
def woman_country(r, D): D['wear'] = [('dress', dict(kind='house', sleeve=str(r.choice(['short', 'elbow', 'long'])), long_=float(r.choice([.66, .70])), collar_=str(r.choice(['flat', 'point'])), flare=.24), {0: pick(r, PRINTS), 1: pick(r, PRINTS[4:9]), 2: PEARLB, 3: BRASS}), _shoes_f(r, BROWNL, True)] + ([('apron', dict(bib=bool(r.random() < .6)), {0: pick(r, [('linen', (.52, .48, .38)), ('check', (.5, .48, .42), (.30, .06, .05), .8), ('linen', (.36, .38, .36))])})] if r.random() < .7 else []); D['hair'] = women_hair(r, D); q = r.random(); D['hat'] = ('scarf', dict(kind='bonnet'), {0: pick(r, PRINTS), 1: ('cotton', CREAM)}) if q < .3 else ('scarf', dict(kind='head'), {0: pick(r, PRINTS)}) if q < .5 else None; D['look']['sun'] = .7; D['look']['lipstick'] = 0; D['grime'] = .35; D['wearing'] = .65
@preset
def waitress(r, D): c = pick(r, [('cotton', (.17, .30, .27)), ('cotton', (.42, .20, .19)), ('cotton', (.20, .27, .40)), ('cotton', (.44, .36, .17))]); D['wear'] = [('dress', dict(sleeve='short', long_=.60, collar_='flat', flare=.28), {0: c, 1: ('cotton', WHITE), 2: PEARLB, 3: BRASS}), _shoes_f(r, WHITEL, True), ('apron', dict(bib=bool(r.random() < .5), long_=.40), {0: ('cotton', WHITE)})]; D['hair'] = women_hair(r, D); D['hat'] = ('cap', dict(kind='waitress'), {0: ('cotton', WHITE), 1: c}); D['look']['stocking'] = (.36, .22, .14) if D['look']['tone'] < 1.3 else None; D['grime'] = .08; D['wearing'] = .25
@preset
def nurse(r, D): D['wear'] = [('dress', dict(sleeve='long', long_=.70, collar_='high', flare=.26), {0: ('cotton', (.62, .62, .59)), 1: ('cotton', (.66, .66, .63)), 2: PEARLB, 3: STEEL}), _shoes_f(r, WHITEL, True), ('apron', dict(bib=True, long_=.58), {0: ('cotton', (.66, .66, .63))})]; D['hair'] = women_hair(r, D); D['hat'] = ('cap', dict(kind='nurse'), {0: ('cotton', (.66, .66, .63)), 1: ('cotton', (.02, .03, .09))}); D['look']['stocking'] = (.6, .58, .54); D['grime'] = .02; D['wearing'] = .1
@preset
def hamer(r, D): _suit(r, D, SUITS[3], vest=1., kind='suit', hat=0, shoe=BROWNL); D['hat'] = ('hat', dict(kind='western', crown=11., brim=6.8, curl=.5), felt(FELTS[0]))
@preset
def boy(r, D): D['wear'] = [('shirt', dict(sleeve='rolled', collar_='small', open_=True, pockets=1), shirt(pick(r, WORKSH + SHIRTS)), dict(tuck=1)), ('shoes', dict(kind='boot', toe=.7), leather(BROWNL)), pick(r, [('overalls', dict(patched=True), {0: pick(r, DENIM), 1: pick(r, DENIM), 2: BRASS, 3: BRASS}), ('trousers', dict(belt='belt', cuffed=True, wide=.088), trousers(pick(r, PANTS)))])]; D['hat'] = pick(r, [None, None, ('cap', dict(kind='flat', puff=1.2), {0: pick(r, SUITS)})]); D['hair'] = men_hair(r, D, 0.); D['grime'] = .4; D['wearing'] = .7; D['look']['bald'] = 0.
@preset
def girl(r, D): D['wear'] = [('dress', dict(sleeve=str(r.choice(['short', 'puff'])), long_=.52, collar_='flat', flare=.42, buttons=4), {0: pick(r, PRINTS), 1: ('cotton', WHITE), 2: PEARLB, 3: BRASS}), _shoes_f(r, BLACKL, True)]; D['hair'] = [('women', dict(style=str(r.choice(['bob', 'pony'])), seed=int(r.integers(5)), length=.9, wave=.15))] if D['origin'] not in ('black', 'brown') else [('women', dict(style='bun', wave=.4))]; D['hat'] = None; D['grime'] = .25; D['wearing'] = .5
AGES = dict(police=(23, 56), deputy=(24, 60), sheriff=(38, 64), ranger=(26, 58), guard=(24, 60), gangster=(23, 52), waitress=(18, 50), nurse=(21, 55), hobo=(34, 74), banker=(36, 70), preacher=(34, 72), miner=(20, 56), worker=(18, 62), man_town=(20, 74), woman_town=(19, 72), farmer=(22, 74), woman_country=(20, 76))
WOMEN = ('woman_town', 'woman_country', 'waitress', 'nurse', 'well_off_woman')
GANG = dict( # people of the story who are not in the residents' files. Faces are invented, only build, age and dress follow what is known
    wd_jones=dict(name='W.D. Jones', age=17, origin='british', weight=.36, muscle=.42, tall=1.68, hair='brown', iris='brown', hairs=[('men', dict(style='side', seed=2, mess=.3, long=1.15))], shape={'ears/{}-ear-wing': .5, 'cheek/{}-cheek-volume': .25, 'nose/nose-point-width': .3, 'chin/chin-height': -.3}, look=dict(stubble=.08, beard=.5, freckle=.35), wear=lambda: [('shirt', dict(sleeve='rolled', open_=True, pockets=1), shirt(SHIRTS[5]), dict(tuck=1)), ('shoes', {}, leather(BROWNL)), ('trousers', dict(belt='belt', cuffed=True, wide=.086), trousers(PANTS[0]))], hat=('cap', dict(kind='flat', puff=1.1), {0: SUITS[2]}), grime=.3, wearing=.5),
    raymond=dict(name='Raymond Hamilton', age=20, origin='british', weight=.34, muscle=.45, tall=1.62, hair='light', iris='blue', hairs=[('men', dict(style='slick', seed=1, lift=1.2))], shape={'head/head-triangular': .4, 'nose/nose-scale-horiz': -.4, 'chin/chin-width': -.35, 'mouth/mouth-angles': .3, 'eyebrows/eyebrows-angle': .3}, look=dict(stubble=.15, beard=.5), wear=lambda: [('shirt', dict(tie='tie', pockets=0, collar_='spread'), shirt(SHIRTS[1], t=TIES[6]), dict(tuck=1)), ('shoes', {}, leather(OXBL)), ('trousers', dict(wide=.084, crease=True), trousers(SUITS[8], BLACKL)), ('jacket', dict(kind='suit'), cloth(SUITS[8]))], hat=('hat', dict(kind='fedora', brim=5.4, crown=10., curl=1.3), felt(FELTS[5])), grime=.06, wearing=.15),
    henry_methvin=dict(name='Henry Methvin', age=22, origin='british', weight=.60, muscle=.62, tall=1.77, hair='straw', iris='blue', hairs=[('men', dict(style='crop', seed=3))], shape={'head/head-square': .4, 'chin/chin-width': .45, 'nose/nose-width2': .4, 'eyes/{}-eye-scale': -.55, 'mouth/mouth-scale-horiz': -.25}, look=dict(stubble=.3, beard=.7, sun=.8, freckle=.5), wear=lambda: [('shirt', dict(sleeve='long', open_=True, pockets=2), shirt(WORKSH[3]), dict(tuck=1)), ('shoes', dict(kind='boot', toe=.8), leather(BROWNL)), ('trousers', dict(belt='none', cuffed=False, wide=.088), trousers(PANTS[3])), ('jacket', dict(kind='leather'), cloth(('twill', (.10, .085, .06), (.15, .13, .10))))], hat=None, grime=.35, wearing=.55))
def gang(id):
    g = GANG[id]; D = stranger('gang:' + id, 'male', g['age'], g['origin'], g['weight'], g['muscle'], g['tall']); D.update(id=id, name=g['name'], preset='worker', wear=g['wear'](), hair=g['hairs'], hat=g['hat'], grime=g['grime'], wearing=g['wearing'], recede=0.); D['shape'].update(g['shape']); D['look'].update(g['look'], iris=g['iris'], hair=tuple(HAIRC[g['hair']]), grey=0.); return D
def describe(id, preset='man_town', sex=None, age=None, seed=None, **k):
    if preset in ('boy', 'girl'): D = child(seed or id, 'male' if preset == 'boy' else 'female', age); D['id'] = id; D['preset'] = preset; PRESETS[preset](rng_of(str(seed or id) + 'clothes'), D); return D
    sex = sex or ('female' if preset in WOMEN else 'male'); lo, hi = AGES.get(preset, (20, 78)); age = age or int(np.clip(rng_of(str(seed or id) + 'age').normal((lo + hi) / 2, (hi - lo) / 4), lo, hi)); D = stranger(seed or id, sex, age, **k); D['id'] = id; D['preset'] = preset; PRESETS[preset](rng_of(str(seed or id) + 'clothes'), D); return D
# ---- the named ones
import json
def british(t):
    """the residents' texts are spelled the American way since 31 December; the words looked for here are not. A person must not change with the spelling"""
    for a, b in (('gray', 'grey'), ('Gray', 'Grey'), ('mustache', 'moustache'), ('around', 'round'), ('color', 'colour'), ('plow', 'plough'), ('mold', 'mould')): t = re.sub(r'\b' + a, b, t)
    return t
def records():
    o = {}
    for f in sorted(glob.glob(os.path.join(ROOT, 'src', 'content', 'residents', '*.js'))):
        if os.path.basename(f)[0] == '_': continue
        for m in re.finditer(r'^([a-z0-9_]+)\|([^|\n]+)\|([a-z_]+)\|(\d+)\|([mf])\|[^\n]*\n(?:@ ([^\n]*))?', open(f, encoding='utf8').read(), re.M): o[m[1]] = dict(id=m[1], name=m[2], preset=m[3], age=int(m[4]), sex='male' if m[5] == 'm' else 'female', text=british(m[6] or ''))
    was = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'looks.json'), encoding='utf8')) # what everybody was made from. A new wording in the game's texts must not give anybody another beard: to change a person, change it here
    for i, r in was.items(): o[i] = dict(r, id=i, name=o.get(i, r)['name'], born=r['name'])
    return o
SURN = dict(italian='Bellini', mexican='Ortega Delgado', german='Brandt Feller Vogel Yoder', nordic='Lindqvist Larsen', slavic='Kowalski Nowak Mazur', jewish='Adler', cajun='Thibodeaux Broussard Lemoine', irish='Dolan Halloran Doyle Malone Finn Quinn Malloy')
FEET = dict(four=1.93, three=1.905, six=1.98)
def resident(id):
    """a named person, from the line that starts with @"""
    q = records()[id]; t = q['text'].lower(); has = lambda *w: any(re.search(r'\b' + x + (r'(s|d|ed)?\b' if x[-1].isalpha() else ''), t) for x in w); org = 'black' if re.match(r'black,', t) else next((k for k, v in SURN.items() if q.get('born', q['name']).split()[-1] in v.split()), None) or str(rng_of(id + 'o').choice(['british', 'british', 'irish', 'german']))
    W = M_ = None; T = None
    if has('heavy', 'broad', 'stout', 'round', 'vast', 'thick', 'pear', 'plump', 'cracker-barrel', 'barrel', 'square', 'enormous', 'gone soft', 'corseted', 'statuesque'): W = .84 if has('vast', 'pear', 'stout', 'enormous', 'cracker', 'round,', 'round and') else .72
    if has('thin', 'lean', 'gaunt', 'wiry', 'wire-thin', 'pin-thin', 'hollow', 'skinny', 'slight', 'spare', 'bird-boned', 'gangling', 'rangy', 'lanky', 'bent', 'tiny', 'rawboned', 'long,', 'thin as'): W = .20 if has('gaunt', 'pin-thin', 'wire-thin', 'hollow', 'skinny', 'lath', 'bird-boned') else .30
    if has('forearms', 'strong', 'big-shouldered', 'vast', 'enormous', 'barrel', 'powerful', 'square hands', 'broad'): M_ = .82
    fem = q['sex'] == 'female'
    if has('tall', 'long,', 'magnificent', 'statuesque'): T = 1.74 if fem else 1.87
    if has('small', 'tiny', 'bird-boned', 'little', 'bent', 'slight', 'square little', 'stooped'): T = 1.51 if fem else 1.65
    m = re.search(r'six foot (three|four|six)', t); T = FEET[m[1]] if m else T
    if 'five foot one' in t: T = 1.55
    D = stranger('resident:' + id, q['sex'], q['age'], org, W, M_, T); D['id'] = id; D['name'] = q['name']; pr = q['preset']
    if pr == 'woman_town' and has('housecoat', 'feed-sack', 'bonnet', 'apron', "man's boots", 'barefoot', 'shawl', 'sunburnt', 'binder', 'rope belt', 'headscarf', 'head wrap', 'flour-sack', 'rawboned', 'sun hat', 'wooden spoon'): pr = 'woman_country'
    if id in ('stan_kowalski', 'josef_nowak', 'tomas_ortega'): pr = 'miner'
    if id in ('amos_kern',): pr = 'sheriff'
    if id in ('constance_whitlock', 'adele_winslow', 'lucille_broussard'): pr = 'well_off_woman'
    if id in ('irene_voss', 'june_hadley'): pr = 'nurse'
    if id in ('granny_fitch',): pr = 'woman_country'
    if id in ('deacon_shaw',): pr = 'musician'
    if id in ('sol_adler', 'leland_frye', 'arlo_finney', 'clem_yoder'): pr = 'clerk'
    if id in ('walt_dunning', 'roy_teller', 'orrin_maddox'): pr = 'police'
    D['preset'] = pr; PRESETS[pr](rng_of(id + 'clothes'), D); L = D['look']; ex = D.setdefault('extras', []); say = lambda *w: has(*w)
    # hair
    c = None
    for w, k, g in (('white hair|white beard|snow-white|silver-haired|silver,|white eyebrows|white goatee', 'white', .95), ('iron|grey bob|grey hair|heavy, grey|, grey,', 'iron', .85), ('hennaed', 'henna', 0), ('chestnut', 'chestnut', .05), ('auburn', 'auburn', 0), ('yellow finger|straw-blond', 'straw', .2), ('honey', 'blond', .1), ('colour of a brass', 'brass', 0), ('black hair|cropped black', 'black', .02), ('dark hair|dark bun', 'dark', .05), ('fair,', 'blond', .1)):
        if re.search(w, t): c = k; L['hair'] = tuple(HAIRC[k]); L['grey'] = g; break
    hs = [h for h in D['hair'] if h[0] == 'beard']; body = [h for h in D['hair'] if h[0] != 'beard']; sd = int(rng_of(id).integers(5)); L['bald'] = 0.
    if has('bald') : L['bald'] = 1.; body = [('men', dict(style='bald', seed=sd))]
    if has('bob', 'cropped', 'finger-wave', 'curls'): body = [('women', dict(style='bob', length=.72 if has('cropped', 'sharp') else .95, wave=.55 if has('wave', 'curls') else .12, seed=sd))] if fem and org != 'black' else body
    if fem and has('bun', 'scraped back', 'knot'): body = [('women', dict(style='bun', wave=.05, seed=sd))]
    if fem and has('plaits pinned', 'plait'): body = [('women', dict(style='crown', wave=.06, seed=sd))]
    if fem and has('ponytail', 'tied in'): body = [('women', dict(style='pony', wave=.1, seed=sd))]
    if fem and has('beehive'): body = [('women', dict(style='high', wave=.15, seed=sd))]
    if not fem:
        hs = [] if not has('beard', 'moustache', 'goatee') else [('beard', dict(kind='prophet' if has("prophet's beard") else 'full' if has('beard') else 'goatee' if has('goatee') else 'handlebar' if has('waxes') else 'brush' if has('yard brush') else 'moustache', seed=sd))]
        if has('chin stubble', 'frost'): L.update(stubble=1., beard=1., grey=.9)
        if org == 'black' and not has('bald'): body = [('curls', dict(seed=sd, h=.3, recede=round(min(D['recede'], 1.), 1)))]
    elif org == 'black' and not has('bun', 'bob'): body = [('women', dict(style='bun', wave=.45, seed=sd, mess=.12))]
    D['hair'] = body + hs; L['bald'] = float(any(h[1].get('style') == 'bald' for h in body))
    if has('no eyebrows', 'singed eyebrows', 'burnt eyebrows'): L['brow'] = .12
    if has('freckled'): L['freckle'] = .9
    if has('sunburnt', 'sunburn', 'sun-cured', 'weathered', 'leathery', 'sun-peeled'): L.update(sun=1.1, hem=1.45)
    if has('tired'): L['bags'] = 1.; D['shape']['eyes/{}-eye-bag'] = .45
    if has('hollow'): D['shape']['cheek/{}-cheek-volume'] = -.9
    if has('jug-eared', 'cauliflower ear'): D['shape']['ears/{}-ear-wing'] = .95; D['shape']['ears/{}-ear-scale'] = .7
    if has('broken nose'): D['shape'].update({'nose/nose-hump': .7, 'nose/nose-width2': .8, 'asym/asym-nose-1-l': .9, 'nose/nose-width1': .6})
    if has('strong-jawed', "brother's jaw"): D['shape'].update({'chin/chin-width': .7, 'chin/chin-bones': .7, 'chin/chin-prominent': .4})
    if has('dimple'): D['shape']['mouth/mouth-dimples'] = .8
    if has('pale fierce', 'pale odd', 'pale of the sky'): L['iris'] = 'grey'
    if has('crimson lipstick'): L.update(lipstick=1., lipcol=(.34, .015, .02))
    # things worn and carried on the head
    ex[:] = [x for x in ex if not (isinstance(x, tuple) and x[0] == 'specs')] # only who is written with glasses wears them
    if has('spectacles', 'glasses', 'pince-nez', 'cat-eye', 'loupe on'): k = 'pince' if has('pince') else 'half' if has('half-moon', 'low on the nose', 'reading glasses') else 'cat' if has('cat-eye') else 'round'; ex[:] = [x for x in ex if not (isinstance(x, tuple) and x[0] == 'specs')]; ex.append(('specs', dict(kind=k, slide=.5 if has('low on') else 0.)))
    if has('goggles') and not has('goggle marks'): ex.append(('goggles', dict(up=.062)))
    if has('pencil behind each ear', 'pencil behind'): ex += [('pencil', dict(side=1)), ('pencil', dict(side=-1))]
    if has('corncob pipe'): ex.append('pipe')
    if has('gold hoops'): ex.append(('earrings', dict(r=.012)))
    if has('pearls'): ex.append('pearls') if 'pearls' not in ex else None
    if has('visor', 'eyeshade'): ex.append('visor') if 'visor' not in ex else None
    hat = D.get('hat'); f_ = lambda i: felt(FELTS[i]); r = rng_of(id + 'hat')
    if has('black straw'): hat = ('hat', dict(kind='straw', brim=6., crown=9., seed=1), {0: ('straw', (.03, .03, .032)), 1: ('cotton', (.01, .01, .01))})
    elif has('straw boater'): hat = ('hat', dict(kind='boater', crown=7.5, brim=5.6), STRAW)
    elif has('straw hat', 'garden hat', 'sun hat', 'canvas hat'): hat = ('hat', dict(kind='straw', brim=8.5, crown=9.5, seed=sd, soft=.5), STRAW)
    elif has('white hat'): hat = ('hat', dict(kind='western', crown=12., brim=8.5), felt(((.44, .41, .35), (.52, .49, .43))))
    elif has('grey hat'): hat = ('hat', dict(kind='western', crown=11., brim=6.8, curl=.5), f_(0))
    elif has("porter's cap", "conductor's cap", "trucker's cap", 'muskrat cap', 'cap on', 'to his cap'): hat = ('cap', dict(kind='train' if has('porter', 'conductor') else 'flat'), {0: ('twill', (.03, .035, .05), (.05, .055, .075)), 1: ('cotton', (.02, .02, .025)), 4: BLACKL})
    elif has('hard hat'): hat = ('hat', dict(kind='bowler', crown=11., brim=5.), {0: ('rubber', (.07, .065, .06)), 1: ('stripe', (.5, .5, .48), (.3, .03, .03), 1.)})
    elif has('headscarf', 'head wrap', 'turban'): hat = ('scarf', dict(kind='turban' if has('turban', 'head wrap') else 'head'), {0: ('cotton', (.62, .61, .56) if has('white', 'towel') else (.10, .20, .33))})
    elif has('sun bonnet'): hat = ('scarf', dict(kind='bonnet'), {0: PRINTS[4], 1: ('cotton', CREAM)})
    elif has('black straw'): hat = ('hat', dict(kind='straw', brim=6., crown=9., seed=1), {0: ('straw', (.03, .03, .032)), 1: ('cotton', (.01, .01, .01))})
    elif has('rough rider'): hat = ('hat', dict(kind='campaign', crown=11., brim=8., soft=.8, seed=2), felt(((.20, .165, .11), (.27, .23, .16))))
    elif has("man's hat", 'hat pushed', 'one good hat', 'hat turning', 'hats?band', 'new hat'): hat = hat or ('hat', dict(kind='felt', brim=6.2, crown=10.), f_(sd))
    elif has('bald', 'hair', 'bob', 'bun', 'plait', 'hairnet', 'curls', 'beehive', 'headset', 'ponytail', 'finger-wave', 'brow like') or pr in ('banker', 'clerk'): hat = hat if pr in ('waitress', 'nurse', 'police', 'sheriff') else None
    D['hat'] = hat
    if hat and not fem: L['hatline'] = .8 # a pale forehead under the hat of an outdoor man
    # a few clothes named in the text
    w = D['wear']; top = next((i for i, x in enumerate(w) if x[0] == 'jacket' and x[1].get('kind') != 'waistcoat'), None)
    def jacket(kind, s, **k): j = ('jacket', dict(sex=q['sex'], kind=kind, **k), cloth(s, k.pop('b', HORN) if 'b' in k else HORN)); w[top:top + 1] = [j] if top is not None else (w.append(j) or [])
    if has('bow tie') and w[0][0] == 'shirt': w[0][1]['tie'] = 'bow'
    if has('dark cardigan', 'cardigan') and not any(x[1].get('kind') == 'cardigan' for x in w): c_ = (.30, .22, .36) if has('lavender') else pick(r, [(.12, .14, .17), (.22, .07, .05), (.24, .20, .13)]); j = ('jacket', dict(sex=q['sex'], kind='cardigan'), {0: ('knit', c_), 1: ('knit', c_), 2: HORN}); w[top:] = [j] if top is not None else w[top:]; w.append(j) if top is None else None
    if has('burgundy greatcoat'): j = ('jacket', dict(kind='coat'), cloth(('twill', (.11, .012, .02), (.17, .024, .034)), BRASS)); w[-1] = j if top is not None else w[-1]; w.append(j) if top is None else None; D['hat'] = ('cap', dict(kind='train'), {0: ('twill', (.11, .012, .02), (.17, .024, .034)), 1: ('satin', (.40, .28, .08)), 4: BLACKL})
    if has('leather coat', 'leather jacket'): j = ('jacket', dict(sex=q['sex'], kind='leather'), cloth(BROWNL)); w[top if top is not None else len(w):] = [j]
    if has('white jacket', 'white coat') and not fem and pr != 'doctor': j = ('jacket', dict(kind='suit'), cloth(('cotton', (.62, .61, .57)), PEARLB)); w[top if top is not None else len(w):] = [j]
    if has('seersucker'): s_ = ('stripe', (.55, .55, .52), (.24, .31, .42), .8); w[:] = [(a, b, ({**c, 0: s_} if a in ('trousers', 'jacket') else c), *d) for a, b, c, *d in w]
    if has('linen jacket'): s_ = ('linen', (.48, .43, .33)); w[:] = [(a, b, ({**c, 0: s_} if a in ('trousers', 'jacket') else c), *d) for a, b, c, *d in w]
    if has('checked suit in three yellows'): s_ = ('plaid', (.44, .32, .09), (.26, .17, .04), 4.5, (.55, .46, .22)); w[:] = [(a, b, ({**c, 0: s_} if a in ('trousers', 'jacket') else c), *d) for a, b, c, *d in w]
    if has('dinner jacket') or has('three-piece'): pass
    if fem and w[0][0] == 'dress':
        for k, s_ in (('green satin', ('satin', (.03, .13, .07))), ('plain blue', ('cotton', (.07, .12, .22))), ('yellow dress', ('cotton', (.50, .36, .10))), ('cornflower', ('floral', (.52, .49, .41), None, 2.4, [(.10, .16, .42), (.12, .20, .40), (.12, .18, .08)])), ('peach', ('cotton', (.56, .33, .22))), ('grey uniform', ('cotton', (.22, .23, .24))), ("white attendant", ('cotton', (.62, .62, .59))), ('black bombazine', ('satin', (.02, .02, .022))), ('scarlet jacket', ('cotton', (.03, .03, .035))), ('grey suit', ('herring', (.16, .16, .165), (.26, .26, .265))), ('flowered', PRINTS[3])):
            if k in t: w[0] = (w[0][0], w[0][1], {**w[0][2], 0: s_, 1: w[0][2][1] if k not in ('black bombazine',) else s_})
        if 'grey suit' in t: w[:] = w[:2] + [('jacket', dict(sex='female', kind='suit'), cloth(('herring', (.16, .16, .165), (.26, .26, .265))))]
        if 'scarlet jacket' in t: w[:] = w[:2] + [('jacket', dict(sex='female', kind='uniform'), cloth(('twill', (.30, .02, .018), (.42, .035, .03)), BRASS))]
    if has('clean', 'spotless', 'immaculate', 'pressed', 'ironed', 'starched', 'crisp', 'neat', 'fine-boned', 'tailored'): D['grime'] = .02; D['wearing'] = min(D['wearing'], .25)
    if has('cement'): D['dust'] = (.36, .35, .32); D['grime'] = .9; L['dirt'] = .5
    if has('oil to the hairline', 'oil-spotted'): L['dirt'] = .5; D['dust'] = (.03, .025, .02); D['grime'] = .5
    if has('flour to the elbows'): D['dust'] = (.55, .52, .46); D['grime'] = .3
    if has('barefoot'): w[:] = [x for x in w if x[0] != 'shoes']
    if has('apron over', 'leather apron', 'apron') and not fem: w.append(('apron', dict(sex='male', bib=has('leather'), long_=.46), {0: BROWNL if has('leather') else ('linen', (.58, .55, .48))}))
    if id == 'emma_parker': D['shape'].update({'eyebrows/eyebrows-angle': -.35, 'eyebrows/eyebrows-trans': .1, 'mouth/mouth-angles': .05, 'cheek/{}-cheek-bones': .4, 'head/head-fat': -.3, 'nose/nose-scale-horiz': -.25}); D['build']['weight'] = .30; D['tall'] = 1.58; D['brow_z'] = .06; L.update(iris='blue', hair=tuple(HAIRC['light']), grey=.45, bags=.85, lipstick=0., powder=0., blotch=.3); D['hair'] = [('women', dict(style='bun', wave=.2, seed=2))]; D['hat'] = None; w[:] = [('dress', dict(kind='day', sleeve='long', long_=.68, collar_='flat', flare=.24, buttons=6), {0: ('cotton', (.060, .066, .085)), 1: ('linen', (.56, .53, .45)), 2: HORN, 3: BRASS}), w[1]]; D['wearing'] = .6
    if id == 'cumie_barrow': D['shape']['eyebrows/eyebrows-angle'] = -.15; L.update(sun=.95, hem=1.2)
    return D
