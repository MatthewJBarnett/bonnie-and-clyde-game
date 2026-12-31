"""People who are too important for chance: the last hand on a few faces, bodies and clothes, after faces.character()."""
from story import *
def knuckles_doyle(D):
    """Fifty, once a boxer, runs a gym: broad, not fat, a neck like a post, a nose that was broken. One likes him and does not trust him"""
    r = rng_of('knuckles by hand'); D['build'].update(age=51, muscle=.80, weight=.50, ideal=.45); D['tall'] = 1.80; sh = D['shape']; D['recede'] = .55
    for k in [q for q in sh if q.split('/')[0] in ('nose', 'mouth', 'chin', 'cheek', 'head', 'eyes', 'eyebrows', 'neck', 'asym')]: sh[k] *= .15
    sh.update({'nose/nose-hump': .72, 'nose/nose-width1': .75, 'nose/nose-width2': .75, 'nose/nose-width3': .30, 'nose/nose-scale-depth': -.12, 'nose/nose-scale-vert': .05, 'nose/nose-point-width': .45, 'nose/nose-volume': .25, 'asym/asym-nose-1-l': 1.35, 'asym/asym-nose-2-l': .8, 'asym/asym-nose-3-l': .7, 'nose/nose-curve': .2,
        'head/head-square': .38, 'head/head-rectangular': .15, 'head/head-age': .42, 'head/head-fat': .05, 'chin/chin-width': .42, 'chin/chin-bones': .45, 'chin/chin-prominent': .28, 'chin/chin-height': .08, 'chin/chin-cleft': .25, 'cheek/{}-cheek-bones': .42, 'cheek/{}-cheek-volume': -.22,
        'eyes/{}-eye-scale': -.16, 'eyes/{}-eye-eyefold': .35, 'eyes/{}-eye-corner2': -.18, 'eyes/{}-eye-height2': -.10, 'eyes/{}-eye-bag': .22, 'eyebrows/eyebrows-trans': -.12, 'eyebrows/eyebrows-angle': .10,
        'mouth/mouth-scale-horiz': .22, 'mouth/mouth-lowerlip-height': .10, 'mouth/mouth-upperlip-height': -.05, 'mouth/mouth-lowerlip-volume': .12, 'mouth/mouth-angles': .14, 'mouth/mouth-laugh-lines': .55, 'asym/asym-mouth-1-l': .55, 'asym/asym-brown-1-l': .45,
        'ears/{}-ear-wing': .10, 'ears/{}-ear-scale': .02, 'ears/{}-ear-lobe': .35, 'ears/{}-ear-flap': .55, 'neck/neck-scale-horiz': .88, 'neck/neck-scale-depth': .66, 'neck/neck-scale-vert': -.22,
        'armslegs/{}-upperarm-shoulder-muscle': -.45, 'armslegs/{}-upperarm-muscle': -.05, 'armslegs/{}-upperarm-fat': -.15, 'armslegs/{}-lowerarm-muscle': .35, 'torso/torso-scale-horiz': -.20, 'torso/torso-vshape': -.10, 'torso/torso-scale-depth': -.30, 'torso/torso-muscle-pectoral': -.25, 'torso/torso-muscle-dorsi': -.20})
    for k in ('armslegs/{}-hand-scale', 'hands/{}-hand-scale'):
        if _valid(k): sh[k] = .55
    D['look'].update(iris='grey', hair=tuple(HAIRC['dark']), grey=.62, stubble=.45, beard=.85, sun=.55, blotch=.25, raw=.18, spots=.05, bags=.55, freckle=.05, moles=.3, scar=1, oil=1.1, tone=.34, bald=0.); D['brow_z'] = -.04; D['arch'] = .25; D['thick'] = 1.35
    D['hair'] = [('men', dict(style='crop', seed=2, recede=.5, lift=.8, long=.8, mess=.05))]
    D['hat'] = ('hat', dict(kind='fedora', crown=10.5, brim=6., curl=1., dent=1.1, seed=1), felt(((.40, .39, .37), (.50, .49, .47)), ('cotton', (.060, .058, .060))))
    D['wear'] = [('shirt', dict(tie='loose', sleeve='rolled', open_=True, pockets=0, collar_='point'), shirt(('stripe', (.62, .60, .54), (.20, .24, .34), 1.1), t=('tie', (.16, .025, .025), (.34, .27, .14))), dict(tuck=1)), ('shoes', {}, leather(BROWNL)), ('trousers', dict(wide=.088, belt='none', crease=True), trousers(('twill', (.105, .070, .042), (.165, .115, .072)))), ('suspenders', {}, {0: ('cotton', (.10, .045, .03)), 3: BRASS, 4: BROWNL})]
    D['extras'] = []; D['grime'] = .12; D['wearing'] = .42; D['nose'] = 'broken'; D['mouth'] = 'by hand'; D['rest'] = 'wry'; h = 24.4; t = D['tall']; rest = dict(smile=.20, brow_down=.05); D['head_cm'] = h; D['edit'] = lambda co: faces._fit(co, t, h, rest); return D
import faces
from faces import _valid
HAND = dict(knuckles_doyle=knuckles_doyle)
def finish(D): return HAND[D['id']](D) if D['id'] in HAND else D
