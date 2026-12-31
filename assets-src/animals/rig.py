"""One skeleton for horse and mule: joints, weights, and the mule as a change of shape. Own axes (f, x, z), see field.py. numpy only."""
from field import *
import shape
h3 = shape.h3
def _bones():
    B = [('root', None, (0, 0, 0)), ('pelvis', 'root', (-.42, 0, 1.38)), ('spine1', 'pelvis', (-.28, 0, 1.36)), ('spine2', 'spine1', (0, 0, 1.33)), ('chest', 'spine2', (.26, 0, 1.33)), ('belly', 'spine2', (-.02, 0, 1.02)),
         ('neck1', 'chest', (.55, 0, 1.33)), ('neck2', 'neck1', (.76, 0, 1.54)), ('neck3', 'neck2', (.93, 0, 1.73)), ('head', 'neck3', tuple(h3(.055, .085, 0))), ('jaw', 'head', tuple(h3(.150, .120, 0))), ('lip', 'head', tuple(h3(.560, .040, 0))),
         ('tail1', 'pelvis', (-.79, 0, 1.41)), ('tail2', 'tail1', (-.895, 0, 1.29)), ('tail3', 'tail2', (-.920, 0, 1.08)), ('tail4', 'tail3', (-.925, 0, .85))]
    for s, m in (('_l', 1), ('_r', -1)):
        p = lambda f, x, z: (f, m * x, z)
        B += [('ear' + s, 'head', p(*h3(.020, .036, .050))), ('shoulder' + s, 'chest', p(.42, .17, 1.46)), ('upper_arm' + s, 'shoulder' + s, p(.735, .19, 1.09)), ('forearm' + s, 'upper_arm' + s, p(.475, .185, .895)), ('fore_cannon' + s, 'forearm' + s, p(.515, .166, .475)), ('fore_pastern' + s, 'fore_cannon' + s, p(.508, .160, .165)), ('fore_hoof' + s, 'fore_pastern' + s, p(.560, .160, .070)),
              ('thigh' + s, 'pelvis', p(-.56, .15, 1.22)), ('gaskin' + s, 'thigh' + s, p(-.385, .185, .895)), ('hind_cannon' + s, 'gaskin' + s, p(-.760, .168, .560)), ('hind_pastern' + s, 'hind_cannon' + s, p(-.745, .160, .165)), ('hind_hoof' + s, 'hind_pastern' + s, p(-.690, .160, .070))]
    # things that hang on the wagon and on the driver: moved by the game, all on the root
    B += [('yoke', 'root', (.90, 0, .82))]
    for s, m in (('_l', 1), ('_r', -1)): B += [('trace' + s, 'root', (-1.22, m * .39, .70)), ('rein_mid' + s, 'root', (-.75, m * .20, 1.72)), ('rein_hand' + s, 'root', (-1.90, m * .06, 1.98))]
    # places for people, without skin: where a hand takes the bridle, where somebody stands to hold or stroke, the rail in front
    B += [('bridle', 'head', tuple(h3(.545, .165, .066))), ('stand_hold', 'root', (1.12, .47, 0)), ('stand_pet', 'root', (.80, .66, 0)), ('rail', 'root', (1.85, 0, 1.0))]
    return B
BONES = _bones(); NAMES = [b[0] for b in BONES]; PARENT = {b[0]: b[1] for b in BONES}; JOINT = {b[0]: A(b[2], 'f8') for b in BONES}
def weights(P, F=None):
    """(points, bones), rows sum to 1. The body is cut across at every joint by a soft plane"""
    n = len(P); W = np.zeros((n, len(NAMES))); I = {k: i for i, k in enumerate(NAMES)}; side = P[:, [0, 2]]
    def chain(names, free, first=None, soft=None, dirs=None):
        """free = share of the skin this chain owns; each joint hands what lies beyond its plane to the next bone"""
        rest = free.copy()
        for k, b in enumerate(names[:-1]):
            c = names[k + 1]; q = JOINT[c]; d = dirs[k] if dirs else JOINT[c] - JOINT[b]; d = A(d, 'f8'); d /= np.linalg.norm(d); t = smoothstep(-soft[k], soft[k], (P - q) @ d); W[:, I[b]] += rest * (1 - t); rest = rest * t
        W[:, I[names[-1]]] += rest
    left = np.ones(n); s = P[:, 1]; r = side - shape.POLL; S, Q = r @ shape.Ui, r @ shape.Wi; ears = {}
    for sf, m in (('_l', 1), ('_r', -1)):
        X = np.maximum(s * m, 0); a = JOINT['ear' + sf]; tip = A(h3(-.10, .044, .070)) * A([1, m, 1]); d = tip - a; d /= np.linalg.norm(d); e = smoothstep(.000, .045, (P - a) @ d) * smoothstep(.075, .045, np.linalg.norm(P - a - ((P - a) @ d)[:, None] * d, axis=1)) * smoothstep(.0, .02, X); W[:, I['ear' + sf]] = e; left = left * (1 - e)
        # hind leg: everything behind and below a line from the loin to the flank
        hq = inside(shape.outline([(-.30, 1.10), (-.36, 1.28), (-.52, 1.40), (-.70, 1.38), (-.95, 1.25), (-.95, .5), (-.6, -.1), (-.2, .6), (-.27, .95)]), side); g = smoothstep(-.05, .10, hq) * smoothstep(.015, .12, X + .10 * smoothstep(.95, .75, P[:, 2])); g = np.maximum(g, (P[:, 2] < .72) * (P[:, 0] < -.2) * (X > .01)); own = left * g * smoothstep(0, .02 + .10 * smoothstep(.66, .80, P[:, 2]), s * m); left = left - own
        chain(['thigh' + sf, 'gaskin' + sf, 'hind_cannon' + sf, 'hind_pastern' + sf, 'hind_hoof' + sf], own, soft=(.11, .055, .035, .022), dirs=[(.02, 0, -1), (-.35, 0, -1), (.05, 0, -1), (.5, 0, -1)])
        fq = inside(shape.outline([(.28, 1.42), (.38, 1.54), (.50, 1.52), (.80, 1.20), (.84, .98), (.74, .5), (.7, -.1), (.35, -.1), (.30, .7), (.27, .95), (.27, 1.2)]), side); g = smoothstep(-.03, .09, fq) * smoothstep(.04, .17, X + .13 * smoothstep(.90, .74, P[:, 2])); g = np.maximum(g, (P[:, 2] < .70) * (P[:, 0] > .2) * (X > .01) * (P[:, 0] < .8)); own = left * g * smoothstep(0, .02 + .10 * smoothstep(.66, .80, P[:, 2]), s * m); left = left - own
        chain(['shoulder' + sf, 'upper_arm' + sf, 'forearm' + sf, 'fore_cannon' + sf, 'fore_pastern' + sf, 'fore_hoof' + sf], own, soft=(.13, .08, .045, .032, .022), dirs=[(.35, 0, -1), (-.1, 0, -1), (0, 0, -1), (0, 0, -1), (.5, 0, -1)])
    t = smoothstep(.015, -.04, P[:, 0] + .845) * smoothstep(.09, .05, np.abs(s)); d = (P[:, 0] < -.78) & (np.abs(s) < .06) & (np.linalg.norm(np.stack([P[:, 0] + .84, P[:, 2] - 1.38], 1), axis=1) < .10); t = np.maximum(t, d * smoothstep(1.37, 1.42, P[:, 2]) * .8); own = left * t; left = left - own; chain(['tail1', 'tail2', 'tail3', 'tail4'], own, soft=(.05, .06, .06))
    # trunk, neck and head by planes across
    chain(['pelvis', 'spine1', 'spine2', 'chest', 'neck1', 'neck2', 'neck3', 'head'], left, soft=(.10, .14, .13, .15, .11, .10, .055), dirs=[(1, 0, 0), (1, 0, 0), (1, 0, 0), (1, 0, .55), (.72, 0, .69), (.74, 0, .67), (.95, 0, .25)])
    hd = W[:, I['head']]; j = smoothstep(-.008, .012, Q - np.interp(S, [.10, .20, .30, .42, .50, .60, .67], [.24, .225, .175, .135, .116, .101, .086])) * smoothstep(.10, .20, S) * hd; W[:, I['jaw']] += j; hd = hd - j; l = .7 * smoothstep(.53, .62, S) * hd; W[:, I['lip']] += l; W[:, I['head']] = hd - l
    b = smoothstep(1.15, .85, P[:, 2]) * smoothstep(.42, .10, np.abs(P[:, 0] - .02)) * .7
    for k in ('spine1', 'spine2', 'chest'): W[:, I['belly']] += W[:, I[k]] * b; W[:, I[k]] *= 1 - b
    if F is not None: W = relax(F, W, int(round(10 * (.005 / np.median(np.linalg.norm(P[F[:, 0]] - P[F[:, 1]], axis=1))) ** 2)) or 1)
    W[W < .01] = 0; o = np.sort(W, 1)[:, -5][:, None]; W[W <= o] = 0; return W / W.sum(1, keepdims=True)
# the mule: how much longer (along), deeper (in the side view across) and wider every part is than the horse's
MULE = dict(root=(1, 1, 1), pelvis=(.93, .915, .83), spine1=(.95, .90, .82), spine2=(.95, .89, .81), chest=(.94, .90, .82), belly=(.95, .88, .81), neck1=(.95, .86, .76), neck2=(.97, .80, .74), neck3=(.98, .80, .78), head=(1.05, .93, .90), jaw=(1.05, .90, .88), lip=(1.05, .97, .90), bridle=(1.05, .93, .90), ear=(1.62, 1.50, 1.42), tail1=(.9, .9, .9), tail2=(1, .9, .9), tail3=(1, .9, .9), tail4=(1, .9, .9),
    shoulder=(.94, .90, .82), upper_arm=(.94, .90, .82), forearm=(.985, .84, .82), fore_cannon=(1.0, .84, .84), fore_pastern=(1, .84, .82), fore_hoof=(1.03, .80, .72), thigh=(.95, .90, .82), gaskin=(.97, .86, .82), hind_cannon=(1.0, .85, .84), hind_pastern=(1, .84, .82), hind_hoof=(1.03, .80, .72))
FREE = ('root', 'yoke', 'trace', 'rein', 'stand', 'rail') # these stay where they are: the wagon is the same for both
def _along():
    kid = {}
    for n, p, _ in BONES: kid.setdefault(p, n)
    d = {n: JOINT[kid[n]] - JOINT[n] if n in kid and n not in ('root', 'chest', 'pelvis', 'spine1', 'spine2') else A([1., 0, 0]) for n in NAMES}
    for s in ('_l', '_r'): d['ear' + s] = A(h3(-.17, .03, .06)) - A(h3(.02, .036, .05)); d['fore_hoof' + s] = d['hind_hoof' + s] = A([0, 0, -1.])
    d['head'] = d['jaw'] = d['lip'] = A([shape.U[0], 0, shape.U[1]]); d['tail4'] = A([0, 0, -1.]); d['neck3'] = JOINT['head'] - JOINT['neck3']
    for n in d: v = d[n] * A([1, 0, 1]); d[n] = v / np.linalg.norm(v)
    return d
def reshape(P, W, table=MULE, height=1.52, quiet=False):
    """other animal from the same points and weights: (points, joints). Every part is stretched in its own frame, and the parts stay joined at the joints"""
    D = _along(); M, J = {}, {}
    for n in NAMES:
        a, dp, w = (1, 1, 1) if n.startswith(FREE) else table.get(n) or table[n[:-2]]; u = D[n]; v = A([-u[2], 0, u[0]]); y = A([0, 1., 0]); M[n] = a * np.outer(u, u) + dp * np.outer(v, v) + w * np.outer(y, y); q = PARENT[n]; J[n] = JOINT[n] if q is None else J[q] + M[q] @ (JOINT[n] - JOINT[q])
    R = sum(W[:, i, None] * (J[n] + (P - JOINT[n]) @ M[n].T) for i, n in enumerate(NAMES) if W[:, i].any())
    ground = R[:, 2].min(); top = R[(np.abs(P[:, 0] - .40) < .05) & (np.abs(P[:, 1]) < .02), 2].max(); k = height / (top - ground); o = A([0, 0, ground]); legs = [i for i, n in enumerate(NAMES) if 'hoof' in n]; hoof = W[:, legs].sum(1)
    R = (R - o) * k; J = {n: (j - o) * k for n, j in J.items()}; [J.__setitem__(n, JOINT[n]) for n in NAMES if n.startswith(FREE)]
    for i, n in enumerate(NAMES):
        if n.startswith(FREE) and W[:, i].any(): R += W[:, i, None] * (P - (P - o) * k)
    for i in legs: # all four soles flat on the ground
        m = W[:, i] > .5; dz = R[m, 2].min(); n = NAMES[i]; R[:, 2] -= dz * W[:, i] + dz * W[:, NAMES.index(PARENT[n])] ; J[n] = J[n] - [0, 0, dz]
    if not quiet: print('mule: withers', round(height, 3), 'scale', round(k, 3))
    return R, J
