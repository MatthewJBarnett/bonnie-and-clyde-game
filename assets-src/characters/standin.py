"""Plain dressed stand-ins, so that nobody is invisible before the finished people arrive. Pure Python, seconds, no Blender:
    ~/bc-blender/bin/python assets-src/characters/standin.py      (needs numpy, scipy, pillow)
Writes SourceArt/characters/{default,clyde,bonnie}.glb on the shared skeleton. A finished model in SourceArt/cast with the same name wins."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from glb import *
import base

def normals(P, F):
    n = np.zeros_like(P); c = np.cross(P[F[:, 2]] - P[F[:, 0]], P[F[:, 3]] - P[F[:, 1]])
    for k in range(4): np.add.at(n, F[:, k], c)
    return n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)

def smooth(P, F, rounds):
    """evens out a cloth surface so that it hangs instead of clinging"""
    e = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 3]], F[:, [3, 0]]]); e = np.concatenate([e, e[:, ::-1]])
    for _ in range(rounds):
        s = np.zeros_like(P); c = np.zeros(len(P)); np.add.at(s, e[:, 0], P[e[:, 1]]); np.add.at(c, e[:, 0], 1); m = c > 0; P = P.copy(); P[m] = P[m] * .5 + s[m] / c[m, None] * .5
    return P

def fedora(p, n=48):
    """a snap brim hat on the crown, skinned to the hat bone. Head-sized from the person"""
    c = np.array(places(p)['hat']); hd = p.co[p.bodyv]; hd = hd[hd[:, 2] > c[2] - .075]; mid = (hd.min(0) + hd.max(0)) / 2; rx, ry = (hd.max(0) - hd.min(0))[:2] / 2 + .007; z0 = c[2] - .072; a = np.linspace(0, 2 * np.pi, n, endpoint=False); rows = []
    for r, z in ((1.62, .012), (1.66, .014), (1.62, .017), (1.25, .004), (1.02, .004), (1.0, .03), (.97, .075), (.90, .108), (.72, .121), (.40, .112), (.05, .106)):
        dip = np.where(np.abs(np.cos(a)) < .35, -.012, 0) * (z > .1); brim = -.016 * np.maximum(0, -np.sin(a)) * (r > 1.2); rows.append(np.stack([mid[0] + np.cos(a) * rx * r, mid[1] + np.sin(a) * ry * r, z0 + z + dip + brim], 1))
    P = np.concatenate(rows); i = np.arange(n); F = np.concatenate([np.stack([k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i], 1) for k in range(len(rows) - 1)]); band = np.arange(len(F)) // n == 4
    return P, F, band

def make(name, build, tall, coat, legs, skirt=None, hat=None, hair=(.10, .055, .03), skin=(.60, .38, .28)):
    p = base.person(build, {}, tall); W = weights(p); N = names(); top = W.argmax(1); G = {k: np.array(v[0]) for k, v in p.G.items() if len(v[0]) and len(v[0][0]) == 4}
    bone = lambda *s: np.isin(top, [k for k, n in enumerate(N) if n.startswith(s)]); F = G['body']; prims = []; P = p.co; Nb = normals(P, F)
    def add(P, N_, F, mat, w=None): prims.append((P, N_, F, None, mat, W if w is None else w, {}))
    mat = lambda n, c, r=.8: dict(name='standin_' + n, col=c, r=r)
    neck = places(p)['neck'][2]; bare = bone('head', 'jaw', 'neck', 'hand', 'finger', 'thumb') | (P[:, 2] > neck); 
    if skirt is not None: bare |= bone('lower_leg')
    add(P, Nb, F[bare[F].any(1)], mat('skin', skin, .5)); SF = F[bone('foot', 'toe')[F].any(1)]; shoe = smooth(P + Nb * .005, SF, 14); NS = normals(shoe, SF); shoe = shoe + NS * .008; add(shoe, NS, SF, mat('shoe', (.03, .018, .012), .35))
    for s in 'lr': add(P, normals(P, G[f'helper-{s}-eye']), G[f'helper-{s}-eye'], mat('eye', (.75, .73, .70), .15))
    # Hair: the scalp itself, lifted. Short at the sides for men, a bob to the jaw for women.
    h = P[p.bodyv][top[p.bodyv] == N.index('head')]; hi, lo = h[:, 2].max(), places(p)['jaw'][2]; front, back = h[:, 1].min(), h[:, 1].max(); bob = build['sex'] == 'female'
    u = (P[:, 2] - lo) / (hi - lo); v = (P[:, 1] - front) / (back - front); line = np.interp(v, (0, .28, .42, .5, .62, .8, 1), (.80, .74, .50, .30, .08, -.12, -.2) if not bob else (.78, .66, .20, -.05, -.25, -.35, -.4))
    scalp = bone('head', 'neck') & (u > line); lift = (.010 + .012 * bob * np.clip(1.1 - u, 0, 1)) * np.clip((u - line) * 6 + .35, 0, 1); HP = P + Nb * lift[:, None]; HF = F[scalp[F].all(1)]; HP = smooth(HP, HF, 3) + Nb * .004; add(HP, normals(HP, HF), HF, dict(mat('hair', hair, .55), two=True))
    T = G['helper-tights']; Q = smooth(P, T, 6); Q = Q + normals(Q, T) * .011; NQ = normals(Q, T); waist = places(p)['hips'][2] + .02; wrist = ~bone('hand', 'finger', 'thumb'); foot = bone('foot', 'toe'); upper = Q[T].mean(1)[:, 2] > waist; ok = wrist[T].all(1) & (Q[T].mean(1)[:, 2] < neck + .015)
    add(Q, NQ, T[upper & ok], dict(mat('coat', coat), two=True))
    if skirt is None: add(Q, NQ, T[~upper & ok & ~foot[T].all(1)], dict(mat('trousers', legs), two=True))
    else: S = G['helper-skirt']; add(P + normals(P, S) * .012, normals(P, S), S, dict(mat('skirt', skirt), two=True)); add(Q, NQ, T[~upper & ok & (Q[T].mean(1)[:, 2] > waist - .12)], dict(mat('skirt', skirt), two=True))
    if hat is not None: hp, hf, band = fedora(p); hw = np.zeros((len(hp), len(N))); hw[:, N.index('hat')] = 1; hn = normals(hp, hf); add(hp, hn, hf[~band], dict(mat('hat', hat), two=True), hw); add(hp + hn * .002, hn, hf[band], dict(mat('band', (.02, .015, .012), .5), two=True), hw)
    g = Glb(); sk = g.skeleton(places(p)); t = g.mesh('body', prims, skin=sk); f = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'characters', name + '.glb'); print(name, t, 'triangles', g.save(f) // 1024, 'KB', round(p.height, 3), 'm'); return p, prims

ALL = dict(default=(dict(sex='male', age=35), 1.76, (.12, .10, .08), (.07, .06, .055), None, None),
           clyde=(dict(sex='male', age=23, muscle=.45, weight=.38), 1.68, (.085, .075, .068), (.085, .075, .068), None, (.16, .12, .085)),
           bonnie=(dict(sex='female', age=23, muscle=.4, weight=.35), 1.50, (.33, .045, .04), None, (.05, .045, .055), None))
if __name__ == '__main__':
    for n, (b, h, c, l, s, t) in ALL.items(): make(n, b, h, c, l, s, t, hair=(.33, .15, .055) if n == 'bonnie' else (.07, .04, .025))
