"""Who looks like what. describe(seed, preset, sex, age, origin) invents a stranger; resident(id) follows the words written about each named person in src/content/residents (story.py has the exceptions).
Nobody may look like one of the ten playable characters: their shapes are kept away from here (see distance())."""
import sys, os, re, json, math, hashlib, numpy as np
from anat import *
ORIGIN = dict(british=(.27, {'caucasian': 1}), german=(.24, {'caucasian': 1}), irish=(.20, {'caucasian': 1}), nordic=(.20, {'caucasian': 1}), slavic=(.28, {'caucasian': .86, 'asian': .14}), italian=(.62, {'caucasian': 1}), jewish=(.42, {'caucasian': 1}), cajun=(.70, {'caucasian': .93, 'african': .07}), mexican=(1.05, {'caucasian': .52, 'asian': .48}), black=(2.45, {'african': 1}), brown=(1.75, {'african': .78, 'caucasian': .22}), choctaw=(1.15, {'asian': .72, 'caucasian': .28}), chinese=(.55, {'asian': 1}))
HAIRC = dict(black=(.012, .009, .008), dark=(.030, .018, .011), brown=(.070, .036, .018), chestnut=(.095, .040, .018), light=(.16, .095, .045), blond=(.30, .19, .085), straw=(.40, .28, .14), red=(.19, .055, .018), auburn=(.12, .034, .014), white=(.52, .50, .47), iron=(.20, .19, .185), henna=(.17, .035, .018), brass=(.36, .20, .06))
# how much a face may vary: shape -> spread. 'x/{}-y' moves both sides, plus a little of one side alone
SPREAD = {'head/head-scale-horiz': .35, 'head/head-scale-vert': .35, 'head/head-scale-depth': .25, 'head/head-fat': .35, 'forehead/forehead-scale-vert': .45, 'forehead/forehead-temple': .4, 'forehead/forehead-nubian': .35, 'forehead/forehead-trans': .25, 'eyebrows/eyebrows-trans': .3, 'eyebrows/eyebrows-angle': .45, 'eyes/{}-eye-scale': .28, 'eyes/{}-eye-trans-in': .0, 'eyes/{}-eye-corner1': .4, 'eyes/{}-eye-corner2': .45, 'eyes/{}-eye-height2': .35, 'eyes/{}-eye-eyefold': .5, 'eyes/{}-eye-push1': .3, 'nose/nose-hump': .55, 'nose/nose-scale-vert': .4, 'nose/nose-scale-horiz': .4, 'nose/nose-scale-depth': .4, 'nose/nose-point': .5, 'nose/nose-point-width': .5, 'nose/nose-width1': .4, 'nose/nose-width2': .45, 'nose/nose-width3': .45, 'nose/nose-nostrils-width': .3, 'nose/nose-base': .4, 'nose/nose-curve': .4, 'nose/nose-volume': .4, 'nose/nose-greek': .3, 'mouth/mouth-scale-horiz': .45, 'mouth/mouth-upperlip-height': .45, 'mouth/mouth-lowerlip-height': .45, 'mouth/mouth-upperlip-volume': .4, 'mouth/mouth-lowerlip-volume': .4, 'mouth/mouth-angles': .4, 'mouth/mouth-cupidsbow': .5, 'mouth/mouth-philtrum-volume': .4, 'mouth/mouth-trans-forward': .0, 'mouth/mouth-dimples': .25, 'chin/chin-width': .5, 'chin/chin-height': .4, 'chin/chin-prominent': .4, 'chin/chin-prognathism': .22, 'chin/chin-cleft': .3, 'chin/chin-bones': .4, 'chin/chin-jaw-drop': .35, 'cheek/{}-cheek-volume': .5, 'cheek/{}-cheek-bones': .55, 'cheek/{}-cheek-inner': .35, 'cheek/{}-cheek-trans': .3, 'ears/{}-ear-wing': .45, 'ears/{}-ear-scale': .35, 'ears/{}-ear-lobe': .5, 'ears/{}-ear-scale-vert': .3, 'neck/neck-scale-horiz': .3, 'neck/neck-scale-depth': .25, 'neck/neck-scale-vert': .25}
MALE = {'mouth/mouth-cupidsbow': -.30, 'mouth/mouth-upperlip-height': -.05, 'mouth/mouth-upperlip-volume': -.10, 'chin/chin-bones': .12, 'neck/neck-scale-horiz': .10}
FEMALE = {'nose/nose-scale-depth': -.25, 'head/head-rectangular': .22, 'chin/chin-width': -.30, 'chin/chin-bones': -.35, 'chin/chin-height': -.18, 'chin/chin-prominent': -.12, 'forehead/forehead-temple': .15, 'eyebrows/eyebrows-trans': .02, 'eyes/{}-eye-scale': .08, 'eyes/{}-eye-height2': -.10, 'nose/nose-scale-horiz': -.20, 'nose/nose-scale-vert': -.12, 'nose/nose-hump': -.22, 'nose/nose-volume': -.15, 'nose/nose-width3': -.15, 'mouth/mouth-upperlip-height': .20, 'mouth/mouth-lowerlip-height': .20, 'mouth/mouth-upperlip-volume': .18, 'mouth/mouth-lowerlip-volume': .28, 'mouth/mouth-cupidsbow': .2, 'neck/neck-scale-horiz': -.25, 'cheek/{}-cheek-volume': .12}
WILD = dict(nose=1.5, mouth=1.35, chin=1.4, ears=1.7, cheek=1.3, head=1.25, forehead=1.3, eyes=1.35, eyebrows=1.3, neck=1.2)
MORE = {'head/head-back-scale-depth': .5, 'eyes/{}-eye-eyefold-angle': .6, 'eyes/{}-eye-height1': .4, 'eyes/{}-eye-height3': .4, 'eyes/{}-eye-push2': .4, 'eyes/{}-eye-trans-in': .25, 'ears/{}-ear-flap': .6, 'ears/{}-ear-rot': .5, 'ears/{}-ear-trans': .4, 'mouth/mouth-scale-vert': .4, 'mouth/mouth-scale-depth': .4, 'mouth/mouth-lowerlip-width': .5, 'mouth/mouth-upperlip-width': .5, 'mouth/mouth-lowerlip-middle': .4, 'mouth/mouth-upperlip-middle': .4, 'mouth/mouth-cupidsbow-width': .5, 'nose/nose-compression': .4, 'nose/nose-flaring': .5, 'nose/nose-nostrils-angle': .5, 'nose/nose-septumangle': .5, 'nose/nose-trans': .3}
LEAN = {'cheek/{}-cheek-volume': -.30, 'head/head-scale-horiz': -.08, 'chin/chin-width': -.18, 'eyes/{}-eye-height1': -.10, 'eyes/{}-eye-height2': -.10, 'eyes/{}-eye-height3': -.08, 'nose/nose-scale-depth': .06, 'mouth/mouth-scale-horiz': -.10, 'mouth/mouth-angles': .10}
SHAPES = ('oval', 'round', 'rectangular', 'square', 'triangular', 'invertedtriangular', 'diamond'); ASYM = {'brown': 2, 'cheek': 2, 'ear': 4, 'eye': 8, 'jaw': 3, 'mouth': 2, 'nose': 4, 'temple': 2, 'top': 2}
BONESF = os.path.join(H_, 'bones.json')
def rng_of(x): return np.random.default_rng(int(hashlib.md5(str(x).encode()).hexdigest()[:12], 16))
def _valid(k):
    try: list(base.signed({k: .1})); return True
    except KeyError: return False
@once
def spread_(): return {k: v for k, v in SPREAD.items() if v and _valid(k)}
def skull(sh):
    """seen in clay: these measures move the crown by centimetres and make eggs and cones; a real skull is about as high above the eyes as the chin lies below"""
    for k, m in (('forehead/forehead-nubian', .11), ('forehead/forehead-scale-vert', .16), ('head/head-scale-vert', .22), ('head/head-triangular', .28), ('head/head-diamond', .24), ('head/head-oval', .30), ('nose/nose-scale-depth', .50), ('nose/nose-point', .55), ('nose/nose-trans', .4), ('mouth/mouth-angles', .34), ('mouth/mouth-upperlip-middle', .35), ('mouth/mouth-lowerlip-middle', .35), ('mouth/mouth-scale-depth', .4)):
        if k in sh: sh[k] = float(m * np.tanh(sh[k] / m))
BONES = json.load(open(BONESF)) if os.path.exists(BONESF) else {} # id -> number: people who came out too much like somebody else, given other bones (clay.py apart writes bones.json)
def other_bones(D):
    n = BONES.get(D['id'], 0)
    if not n: return D
    r = rng_of(f"{D['id']}:bones{n}"); sh = D['shape']
    for k, s in {**spread_(), **MORE}.items():
        q = float(r.normal(0, .8)) * s
        if abs(sh.get(k, 0)) >= .6 and k.split('/')[0] != 'mouth': continue # said in the description, or already strong
        if _valid(k) and k.split('/')[0] in ('nose', 'mouth', 'chin', 'cheek', 'head', 'eyes', 'eyebrows'): sh[k] = float(np.clip(sh.get(k, 0) * .6 + q, -.95, .95))
    skull(sh); return D
N_ = lambda **k: {'nose/nose-' + a.replace('_', '-'): v for a, v in k.items()}
NOSES = dict(straight=N_(hump=.05, curve=0), roman=N_(hump=.55, greek=.25, scale_vert=.18, point=-.22, curve=.45), snub=N_(curve=-.60, point=.55, scale_vert=-.45, hump=-.40, base=.28, scale_depth=-.15), button=N_(scale_vert=-.52, scale_depth=-.32, point_width=.50, volume=.15, hump=-.40, point=.25), broad=N_(width1=.30, width2=.50, width3=.55, scale_depth=-.38, nostrils_width=.45, flaring=.35, hump=-.20, point_width=.40, scale_vert=-.12), beak=N_(hump=.40, scale_depth=.32, point=-.50, scale_horiz=-.30, width2=-.35, scale_vert=.12), bulb=N_(point_width=.70, volume=.50, width3=.35, scale_vert=-.05, hump=-.1), thin=N_(scale_horiz=-.48, width1=-.38, width2=-.38, width3=-.38, point_width=-.40, nostrils_width=-.28, scale_vert=-.08))
WHOSE = dict(black=dict(broad=5, button=2, straight=2, bulb=1), brown=dict(broad=4, button=2, straight=2, bulb=1, snub=1), mexican=dict(broad=2, roman=2, straight=2, button=1, beak=1, bulb=1), choctaw=dict(broad=2, roman=2, straight=2, beak=1, button=1), chinese=dict(button=3, broad=2, straight=2), italian=dict(roman=3, beak=2, bulb=2, straight=2, thin=1), jewish=dict(roman=2, beak=2, bulb=2, straight=2, thin=1), cajun=dict(roman=2, straight=2, bulb=2, thin=1, snub=1)); NORTH = dict(straight=2, snub=3, button=2.4, thin=2, roman=1.2, beak=1, bulb=1.6)
M_ = lambda **k: {'mouth/mouth-' + a.replace('_', '-'): v for a, v in k.items()}
MOUTHS = dict(plain=(2, {}), full=(2.4, M_(upperlip_height=.32, lowerlip_height=.36, upperlip_volume=.35, lowerlip_volume=.42)), low=(1.6, M_(lowerlip_height=.42, lowerlip_volume=.50, upperlip_height=-.12)), wide=(1.5, M_(scale_horiz=.45, upperlip_height=.05, lowerlip_height=.12)), small=(1.4, M_(scale_horiz=-.45, upperlip_height=.22, lowerlip_height=.22, cupidsbow=.3)), bow=(1.2, M_(upperlip_height=.28, cupidsbow=.45, lowerlip_volume=.2)), thin=(1.2, M_(upperlip_height=-.28, lowerlip_height=-.20, lowerlip_volume=-.2)))
# how a face rests when nobody looks at it: weights of our own expression shapes, and the corners of the mouth
RESTS = dict(friendly=(3., dict(smile=.24, lips_wide=.05), .22), pleased=(1.3, dict(smile=.36, brow_up=.08), .15), curious=(1.8, dict(brow_up=.30, jaw_open=.045), .10), bored=(2., dict(blink=.08, jaw_open=.055), .0), calm=(2.2, dict(), .10), wry=(1.6, dict(smile=.10), .10), thoughtful=(1.2, dict(brow_down=.12, lips_round=.12), .0), stern=(.9, dict(brow_down=.16, frown=.10), -.08), dreamy=(1., dict(brow_up=.12, jaw_open=.07, smile=.06), .08))
def pick_(r, d): k = list(d); w = np.array([d[q] if np.isscalar(d[q]) else d[q][0] for q in k], float); return k[int(r.choice(len(k), p=w / w.sum()))]
@once
def marks():
    """crown and chin among the points of the base"""
    M = head(); q = to_cm(M.P0); f = np.where((np.abs(q[:, 0]) < 1.5) & (q[:, 1] > q[:, 1].max() - 5) & (M.part_v if hasattr(M, 'part_v') else True))[0]; return M.ids[q[:, 2].argmax()], M.ids[f[q[f, 2].argmin()]]
def character(D):
    """the last word on a face: a kind of nose, a kind of mouth, what it does at rest, and a head as large as heads are"""
    if D['preset'] in ('boy', 'girl'): return D
    r = rng_of(D['id'] + ':character' + str(BONES.get(D['id'], ''))); sh = D['shape']; fem = D['build']['sex'] == 'female'; age = D['age']; told = D['id'] in ('wd_jones', 'raymond', 'henry_methvin', 'hamer', 'emma_parker', 'cumie_barrow')
    said = {k: v for k, v in sh.items() if abs(v) >= .7 and k in ('nose/nose-hump', 'nose/nose-width2', 'mouth/mouth-dimples')}
    if not said.get('nose/nose-hump'):
        n = pick_(r, WHOSE.get(D['origin'], NORTH)); D['nose'] = n; f = .5 if told else 1.
        for k in [q for q in sh if q.startswith('nose/')]: sh[k] = sh[k] * (.34 + .3 * (1 - f))
        for k, v in NOSES[n].items(): sh[k] = float(np.clip(sh.get(k, 0) + v * f * r.uniform(.75, 1.2) * (.85 if fem else 1), -.95, .95))
        if age > 50: sh['nose/nose-scale-vert'] = sh.get('nose/nose-scale-vert', 0) + .10; sh['nose/nose-volume'] = sh.get('nose/nose-volume', 0) + .12
    m = pick_(r, MOUTHS); D['mouth'] = m
    for k in [q for q in sh if q.startswith('mouth/') and 'laugh' not in q and 'dimple' not in q]: sh[k] = sh[k] * .55
    old = 1 - .5 * ss(45, 70, age)
    for k, v in MOUTHS[m][1].items(): sh[k] = float(np.clip(sh.get(k, 0) + v * old * r.uniform(.75, 1.2), -.95, .95))
    e = pick_(r, {k: v[0] for k, v in RESTS.items()}) if not told else dict(wd_jones='curious', raymond='wry', henry_methvin='bored', hamer='stern', emma_parker='calm', cumie_barrow='thoughtful')[D['id']]; D['rest'] = e; sh['mouth/mouth-angles'] = float(np.clip(sh.get('mouth/mouth-angles', 0) * .5 + RESTS[e][2] + (.0 if fem else .07) + r.normal(0, .06), -.4, .5))
    if e == 'wry' or r.random() < .3: sh[f'asym/asym-mouth-{r.integers(1, 3)}-{r.choice(["l", "r"])}'] = float(r.uniform(.35, .7))
    lean = 0. if D['build']['weight'] > .7 else .15; sh['armslegs/{}-upperarm-shoulder-muscle'] = -.85 if not fem else -.45; sh['armslegs/{}-upperarm-muscle'] = -.45 if not fem else -.2; sh['armslegs/{}-upperarm-fat'] = -.30 - lean; D['build']['muscle'] = float(.16 + .66 * D['build']['muscle']) # people who work and eat little, not athletes
    for k, m, f in (('torso/torso-scale-horiz', -.36, -.20), ('torso/torso-vshape', -.52, -.25), ('torso/torso-scale-depth', -.45, -.15), ('torso/torso-muscle-pectoral', -.6, 0), ('torso/torso-muscle-dorsi', -.5, -.3)): sh[k] = f if fem else m # the base is 53 cm over the shoulders, men are 48; measured
    D['head_cm'] = float(np.clip(D['tall'] * 100 / (7.2 if fem else 7.25), 21.8 if fem else 22.9, 23.9 if fem else 25.8) + np.clip(r.normal(0, .35), -.6, .6)); w = {k: v * float(r.uniform(.8, 1.2)) for k, v in RESTS[e][1].items()}; D['edit'] = lambda co, t=D['tall'], h=D['head_cm'], w=w: _fit(co, t, h, w); return D
def _fit(co, tall, cm, rest):
    """base points in decimetres, y up: the resting face, then the head enlarged or reduced from the neck up until it measures cm from chin to crown"""
    from wear import MORPHS
    co = co.copy()
    for n, w in rest.items():
        for t, v in MORPHS[n].items(): co += base.target(t) * (v * w)
    top, chin = marks(); b = np.unique([i for f in base.base()[2]['body'][0] for i in f])
    for _ in range(3): y = co[:, 1]; k = tall / np.ptp(co[b, 1]) * 100; s = cm / ((y[top] - y[chin]) * k); c = A(0, y[chin] - .15, co[np.abs(y - y[chin] + .35) < .1][:, 2].mean() if False else co[chin, 2] - .75); w = ss(y[chin] - .75, y[chin] - .02, y) * ss(1.25, .85, np.abs(co[:, 0])) ; w = np.where(y > y[chin] + .1, 1, w); co = c + (co - c) * (1 + (s - 1) * w)[:, None]
    return co
def stranger(seed, sex='male', age=None, origin=None, weight=None, muscle=None, tall=None, strength=1.):
    """an invented face and build, never the average"""
    r = rng_of(seed); fem = sex == 'female'; age = age or int(np.clip(r.normal(40, 13), 18, 82)); origin = origin or r.choice(['british', 'german', 'irish', 'nordic', 'slavic', 'italian', 'mexican', 'black', 'brown', 'choctaw', 'jewish'], p=[.30, .11, .13, .06, .05, .05, .09, .10, .05, .03, .03]); mel, anc = ORIGIN[origin]
    sh = {}
    for k, s in spread_().items(): v = float(np.clip(r.normal(0, .62) * s * strength * (.8 if fem else 1), -.95, .95)); sh[k] = float(np.clip(v * WILD.get(k.split('/')[0], 1.), -1., 1.))
    r2 = rng_of(str(seed) + ':more')
    for k, sd in MORE.items():
        if _valid(k): sh[k] = float(np.clip(r2.normal(0, .62) * sd, -.9, .9))
    for k, d in LEAN.items():
        if _valid(k): sh[k] = float(np.clip(sh.get(k, 0) + d, -1., 1.)) # the base is a doll: broad, full in the cheeks, small in the nose
    sh['eyes/{}-eye-scale'] = sh.get('eyes/{}-eye-scale', 0) - (.30 if fem else .42); sh['mouth/mouth-upperlip-height'] = sh.get('mouth/mouth-upperlip-height', 0) - (.02 if fem else .06) * (mel < 1.4); sh['mouth/mouth-lowerlip-height'] = sh.get('mouth/mouth-lowerlip-height', 0) - (.02 if fem else .05) * (mel < 1.4); sh['mouth/mouth-lowerlip-volume'] = sh.get('mouth/mouth-lowerlip-volume', 0) - .12 * (mel < 1.4) # the base has a doll's big eyes and full lips
    if not fem:
        for k, d in dict(MALE).items():
            if _valid(k): sh[k] = float(np.clip(sh.get(k, 0) * (.6 if 'cupid' in k else 1) + d, -1, 1))
    for k in [q for q in sh if q.startswith('ears/')]: sh[k] = float(np.clip(sh[k], -.62, .55))
    if fem: # the bones of a woman's face: smaller jaw, rounder forehead, higher and softer brow, lids that show, lips
        for k, d in FEMALE.items():
            if _valid(k): sh[k] = float(np.clip(sh.get(k, 0) * .85 + d * (1 if 'lip' not in k or age < 55 else .3), -.95, .95))
    rect_ = sh.get('head/head-rectangular', 0)
    a, b = r.choice(len(SHAPES), 2, replace=False); sh['head/head-' + SHAPES[a]] = float(r.uniform(.25, .75)); sh['head/head-' + SHAPES[b]] = float(r.uniform(0, .3))
    if fem: sh['head/head-rectangular'] = float(max(sh.get('head/head-rectangular', 0), rect_, .22)) if SHAPES[a] != 'round' else .1
    for n, c in ASYM.items():
        if r.random() < .8: sh[f'asym/asym-{n}-{r.integers(1, c + 1)}-{r.choice(["l", "r"])}'] = float(r.uniform(.08, .42))
    skull(sh); old = np.clip((age - 35) / 40, 0, 1); sh['head/head-age'] = float(np.clip((age - (37 if fem else 35)) / 36 + r.normal(0, .1), -.45, 1.)); sh['mouth/mouth-laugh-lines'] = float(np.clip(.95 * old + .06 + r.normal(0, .1), 0, 1.)); sh['eyes/{}-eye-bag'] = float(np.clip(.30 * old - .05 + r.normal(0, .15), -.4, .40)); sh['ears/{}-ear-scale'] = sh.get('ears/{}-ear-scale', 0) + .35 * old; sh['nose/nose-scale-vert'] = float(sh.get('nose/nose-scale-vert', 0) + .2 * old)
    w = float(np.clip(r.normal(.46 if age < 40 else .52, .13), .16, .92)) if weight is None else weight; mu = float(np.clip(r.normal(.55 if not fem else .42, .12), .2, .9)) if muscle is None else muscle; h = tall or float(np.clip(r.normal(1.63 if fem else 1.745, .06), 1.48, 1.96)); hc = str(r.choice(['black', 'dark', 'brown'], p=[.5, .4, .1])) if origin in ('mexican', 'italian', 'jewish', 'cajun') else 'black' if origin in ('black', 'brown', 'choctaw', 'chinese') else str(r.choice(dict(nordic=['blond', 'straw', 'light'], irish=['red', 'brown', 'dark', 'auburn'], german=['brown', 'light', 'blond'], slavic=['brown', 'light', 'dark']).get(origin, ['brown', 'dark', 'chestnut', 'light', 'brown', 'auburn'])))
    iris = str(r.choice(['dark', 'brown'])) if mel > .9 else str(r.choice(['brown', 'hazel', 'green'])) if mel > .4 else str(r.choice(['blue', 'grey', 'green', 'hazel', 'brown'], p=[.36, .16, .12, .14, .22])); grey = float(np.clip((age - 40) / 32 + r.normal(0, .14), 0, 1)) if age > 34 else 0.
    look = dict(seed=int(r.integers(1, 9999)), tone=float(max(.12, mel * r.uniform(.82, 1.2))), age=float(np.clip((age - 22) / 46 if fem else (age - 20) / 48, 0, 1)), sun=float(r.uniform(.25, .85)), hem=float(r.uniform(.85, 1.2)), freckle=float(max(0, r.normal(.0 if mel > .6 else .12, .25)) * (1.6 if origin == 'irish' else 1)), iris=iris, hair=tuple(HAIRC[hc]), grey=grey, stubble=0. if fem else float(r.uniform(.30, .95)), beard=0. if fem else float(r.uniform(.6, 1.)), bags=float(np.clip(old * .7 + r.normal(.15, .15), 0, 1)), moles=float(r.uniform(.2, 1)), raw=float(.5 * r2.beta(1.4, 3.) * (1 if mel < .9 else .3)), spots=float(r2.beta(1.2, 2.5) * (1.6 if age < 30 else 1)), oil=float(r2.uniform(.5, 1.4)), grain=float(r2.uniform(.8, 1.25) * (1 if not fem else .85)), blotch=float(r.beta(1.6, 2.6) * .55), patch=float(np.exp(r.normal(0, .28))), brow=float(r.uniform(.75, 1.25)), lipstick=float(r.uniform(.25, .7)) if fem and age < 60 and r.random() < .6 else 0., lipcol=((.30, .03, .035), (.36, .06, .06), (.26, .035, .05))[int(r.integers(3))], powder=float(r.uniform(0, .4)) if fem else 0.)
    return dict(build=dict(sex=sex, age=int(min(age + (0 if fem else 4) + max(0, age - (40 if fem else 32)) * (.45 if fem else .3), 90)), muscle=mu, weight=w, ancestry=anc, ideal=float(np.clip(r.normal(.42, .16), .05, .8))), shape=sh, tall=h, look=look, brow_z=float(r.normal(0, .10)), arch=float(np.clip(r2.normal(.45, .33), 0, 1.1)), thick=float(np.clip(r2.normal(1.12 if fem else 1.05, .24), .6, 1.7)), recede=float(max(0, r.normal((age - 34) / 40, .3))) if not fem else 0., origin=origin, age=age, sex=sex, gaze=(float(r.normal(0, .02)), 0))
def vec(D): return np.array([D['shape'].get(k, 0) for k in sorted(spread_())])
def distance(a, b): return float(np.linalg.norm(vec(a) - vec(b)))
def child(seed, sex='male', age=None, origin=None):
    """a child of 6 to 13. Only for the background: never armed, never a target. The base's grown body is exchanged for its child shapes"""
    r = rng_of(str(seed) + 'child'); age = age or int(r.integers(6, 14)); D = stranger(seed, sex, 25, origin, .45, .5, 1.12 + (age - 6) * .057 + float(r.normal(0, .025)), .7); b = D['build']; b.update(age=25, ideal=.5, weight=.5, muscle=.5); k = float(np.clip((16 - age) / 8, .35, 1)); s = D['shape']; s.pop('mouth/mouth-laugh-lines', 0); s['head/head-age'] = -.2; s['eyes/{}-eye-bag'] = -.3
    for n, w in base.macro(**{q: v for q, v in b.items()}).items():
        if '-young' in n: c = n.replace('-young', '-child'); s[n] = s.get(n, 0) - w * k; s[c] = s.get(c, 0) + w * k
    D['look'].update(age=0., grey=0., stubble=0., beard=0., lipstick=0., powder=0., bags=0., moles=.2, brow=.7, sun=.5); D['age'] = age; D['recede'] = 0.; return D
