"""Our own lettering, drawn from skeletons: no font file is read anywhere in assets-src/brands.
A letter is a set of pen paths. A style decides the pen (thick, thin, angle), the corners, the terminals and the set width, so one
skeleton gives gothic, egyptian, tuscan, roman, deco... Script and blackletter have their own skeletons with small letters.
    line('EATS', 'tuscan') -> Line: .w (width when capitals are 1 high), .g [(positive polygons, negative polygons)] with y up, baseline 0
    paint(mask, line, x, y, h)     fits into any Pillow 'L' mask; see logos_draw.py for arcs, arches and ribbons
Test sheet: python3 assets-src/brands/logos_type.py out.png"""
import math, zlib
import numpy as np
A = np.array
# ---- capitals: 'width; path | path'. Points x,y in 0..1; * = rounded corner; leading t / T = always thin / thick; leading s = a slanted end is cut flat
CAPS = r"""
A .92;t0,0 .5,1|T.5,1 1,0|t.17,.32 .83,.32
B .78;T0,0 0,1|0,1 .42,1 .9,1* .9,.53* .42,.53 0,.53|0,.53 .46,.53 1,.53* 1,0* .46,0 0,0
C .84;1,.74 1,1* 0,1* 0,0* 1,0* 1,.26
D .84;T0,0 0,1|0,1 .3,1 1,1* 1,0* .3,0 0,0
E .68;T0,0 0,1|t0,1 1,1|t0,.53 .82,.53|t0,0 1,0
F .66;T0,0 0,1|t0,1 1,1|t0,.51 .82,.51
G .88;1,.76 1,1* 0,1* 0,0* 1,0* 1,.44|t.58,.44 1,.44
H .84;T0,0 0,1|T1,0 1,1|t0,.52 1,.52
I .0;T0,0 0,1
J .58;T1,1 1,.36|1,.36 1,0* 0,0* 0,.3
K .84;T0,0 0,1|t.98,1 0,.36|T.34,.58 1,0
L .66;T0,0 0,1|t0,0 1,0
M 1.02;t0,0 0,1|T0,1 .5,.14|t.5,.14 1,1|T1,1 1,0
N .86;t0,0 0,1|T0,1 1,0|t1,0 1,1
O .92;0,.5 0,1* 1,1* 1,0* 0,0* 0,.5
P .76;T0,0 0,1|0,1 .45,1 1,1* 1,.44* .45,.44 0,.44
Q .92;0,.5 0,1* 1,1* 1,0* 0,0* 0,.5|T.56,.26 1.02,-.1
R .82;T0,0 0,1|0,1 .45,1 .97,1* .97,.48* .45,.48 0,.48|T.5,.48 1,0
S .74;.95,.78 .95,1* .02,1* .02,.55* 1,.47* 1,0* 0,0* 0,.25
T .78;T.5,0 .5,1|t0,1 1,1
U .84;T0,1 0,.44|0,.44 0,0* 1,0* 1,.44|T1,1 1,.44
V .88;T0,1 .5,0|t.5,0 1,1
W 1.24;T0,1 .27,0|t.27,0 .5,.86|T.5,.86 .73,0|t.73,0 1,1
X .84;T0,1 1,0|t0,0 1,1
Y .84;T0,1 .5,.46|t1,1 .5,.46|T.5,.46 .5,0
Z .74;t0,1 1,1|T1,1 0,0|t0,0 1,0
0 .74;0,.5 0,1* 1,1* 1,0* 0,0* 0,.5
1 .34;t0,.8 .74,1|T.74,1 .74,0
2 .72;0,.72 0,1* 1,1* 1,.58* .5,.32 0,0|t0,0 1,0
3 .72;.02,.8 .02,1* .94,1* .94,.54* .4,.54|.4,.54 1,.54* 1,0* 0,0* 0,.22
4 .78;T.74,0 .74,1|t.74,1 0,.27|t0,.27 1,.27
5 .72;t.94,1 .1,1|t.1,1 .06,.55|.06,.55 .1,.63* 1,.66* 1,0* 0,0* 0,.2
6 .74;.94,.84 .9,1* 0,1* 0,0* 1,0* 1,.6* .04,.6* .02,.3
7 .68;t0,1 1,1|T1,1 .34,0
8 .74;.5,.53 .06,.53* .06,1* .94,1* .94,.53* .5,.53|.5,.53 0,.53* 0,0* 1,0* 1,.53* .5,.53
9 .74;.06,.16 .1,0* 1,0* 1,1* 0,1* 0,.4* .96,.4* .98,.7
& .92;T1,0 .16,.74* .2,1* .74,1* .74,.66* 0,.4* 0,0* .72,0* .96,.42
$ .74;.95,.75 .95,.94* .02,.94* .02,.55* 1,.47* 1,.06* 0,.06* 0,.28|t.5,-.1 .5,1.1
? .66;0,.7 0,1* 1,1* 1,.56* .46,.56* .46,.27|d.46,.03
! .0;T0,.3 0,1|d0,.03
. .0;d0,.03
, .0;d0,.03|t.0,.04 -.12,-.16
: .0;d0,.03|d0,.62
; .0;d0,.03|t.0,.04 -.12,-.16|d0,.62
' .0;t.03,1 -.03,.74
" .22;t0,1 0,.74|t1,1 1,.74
- .34;t0,.44 1,.44
( .22;1,1.08 0,.9* 0,.1* 1,-.08
) .22;0,1.08 1,.9* 1,.1* 0,-.08
/ .4;t0,-.06 1,1.06
· .0;d0,.46
* .3;d.5,.5"""
SK = {}
for r in CAPS.strip().split('\n'):
    c, w = r[0], r[2:].split(';')[0]; SK[c] = (float(w), r[2:].split(';', 1)[1].split('|'))
STYLES = dict(  # v,h: stem and bar; k: contrast curve; wide: set width; corner: 'e' ellipse, else radius of a rounded rectangle; end: terminal
    gothic=dict(v=.21, h=.17, wide=1.0, corner='e', end='cut', gap=.15),
    condensed=dict(v=.17, h=.135, wide=.53, corner=.9, end='cut', gap=.10),
    egyptian=dict(v=.20, h=.12, wide=1.04, corner='e', end='slab', ser=.10, sh=.125, gap=.16),
    tuscan=dict(v=.19, h=.075, wide=.92, corner='e', end='fork', ser=.12, sh=.17, gap=.15, spur=1),
    roman=dict(v=.165, h=.05, wide=1.0, corner='e', end='roman', ser=.085, sh=.045, gap=.15, stress=14),
    deco=dict(v=.085, h=.075, wide=1.05, corner='e', end='cut', gap=.13, waist=.3, inline=1),
    stencil=dict(v=.2, h=.16, wide=.88, corner=.8, end='slab', ser=.06, sh=.13, gap=.13, cut=.065),
    showcard=dict(v=.17, h=.125, wide=.92, corner='e', end='brush', gap=.13, bounce=.05, slant=.07),
    typewriter=dict(v=.095, h=.09, wide=.8, corner='e', end='slabround', ser=.13, sh=.09, gap=.22, mono=1),
    rope=dict(v=.15, h=.135, wide=.98, corner=.7, end='round', gap=.15, rope=1),
    chalk=dict(v=.085, h=.08, wide=.86, corner='e', end='round', gap=.15, wob=.022),
    hand=dict(v=.13, h=.11, wide=.88, corner='e', end='round', gap=.15, wob=.03, bounce=.025),
    latin=dict(v=.17, h=.075, wide=.86, corner='e', end='wedge', ser=.12, sh=.17, gap=.14),
    block=dict(v=.24, h=.20, wide=.80, corner=.38, end='cut', gap=.12),
    thin=dict(v=.105, h=.10, wide=.92, corner='e', end='cut', gap=.22))
def conic(a, p, b, n=9):
    t = np.linspace(0, 1, n)[:, None]; w = .7071; d = (1 - t) ** 2 + 2 * w * t * (1 - t) + t * t; return ((1 - t) ** 2 * a + 2 * w * t * (1 - t) * p + t * t * b) / d
def rounded(P, R, corner):
    """Polyline with its marked corners turned into quarter ellipses (or arcs of one radius)."""
    n = len(P); o = [P[0]]
    for i in range(1, n - 1):
        if not R[i]: o.append(P[i]); continue
        a, p, b = P[i - 1], P[i], P[i + 1]; u, v = a - p, b - p; lu, lv = np.hypot(*u), np.hypot(*v); fu = lu * (.5 if R[i - 1] else 1); fv = lv * (.5 if R[i + 1] else 1)
        if corner != 'e': r = max(.02, corner); fu, fv = min(fu, r), min(fv, r)
        o += list(conic(p + u / max(lu, 1e-6) * fu, p, p + v / max(lv, 1e-6) * fv))
    o.append(P[-1]); q = [o[0]]
    for x in o[1:]:
        if np.hypot(*(x - q[-1])) > 1e-4: q.append(x)
    return A(q)
def ribbon(Q, W, closed=False, round_=False):
    """A stroke of changing width as overlapping quads with mitred joints."""
    n = len(Q); D = np.diff(Q, axis=0); D = D / np.maximum(np.hypot(D[:, 0], D[:, 1]), 1e-9)[:, None]; N = np.c_[-D[:, 1], D[:, 0]]; L, R = [], []
    for i in range(n):
        a = N[i - 1] if i else (N[-1] if closed else N[0]); b = N[i] if i < n - 1 else (N[0] if closed else N[-1]); m = a + b; l = np.hypot(*m)
        m = b if l < .5 else m / l; k = min(1 / max(.3, float(m @ b)), 1.9); L.append(Q[i] + m * W[i] / 2 * k); R.append(Q[i] - m * W[i] / 2 * k)
    o = [A([L[i], L[i + 1], R[i + 1], R[i]]) for i in range(n - 1)]
    if round_: o += [disc(Q[i], W[i] / 2) for i in (0, n - 1)]
    return o
def disc(c, r, ry=None, n=22): t = np.linspace(0, 2 * np.pi, n, endpoint=False); return np.c_[c[0] + r * np.cos(t), c[1] + (ry or r) * np.sin(t)]
def clip_y(P, y, keep_above):
    o = []; n = len(P); s = 1 if keep_above else -1
    for i in range(n):
        a, b = P[i], P[(i + 1) % n]; da, db = s * (a[1] - y), s * (b[1] - y)
        if da >= 0: o.append(a)
        if da * db < 0: o.append(a + (b - a) * da / (da - db))
    return A(o) if len(o) > 2 else None
def glyph(c, st, seed=0):
    """One capital: (positives, negatives, width)."""
    if c not in SK: c = {'’': "'", '–': '-', '—': '-', '¢': 'C', '+': '&'}.get(c, '.')
    w0, paths = SK[c]; S = st; v, h = S['v'], S['h']; W = w0 * S['wide'] * (1 if w0 > .5 else .9); W = W + v * (.55 if w0 else 1) if S.get('wide', 1) < .7 else max(W, v * (1 if w0 < .1 else 1.6)); pos, neg = [], []
    waist = S.get('waist'); rng = np.random.default_rng(zlib.crc32(c.encode()) + seed * 7919); wob = S.get('wob', 0); punct = c in ".,:;!?'\"-()/·*&$"
    def mp(p):
        x, y = p
        if waist and c in 'ABEFHKPRSXY3568&GM' : y = (y / .5 * waist if y < .5 else waist + (y - .5) / .5 * (1 - waist)) if 0 < y < 1 else y
        return A([v / 2 + x * (W - v), h / 2 + y * (1 - h)])
    for s in paths:
        mod = s[0] if s[0] in 'tTd' else ''; s = s[len(mod):]; pts = s.split(); R = [p.endswith('*') for p in pts]; P = A([mp([float(q) for q in p.rstrip('*').split(',')]) for p in pts])
        if mod == 'd': r = max(v, .09) * .56; pos.append(disc(P[0], r) if S['end'] in ('round', 'brush', 'roman', 'fork', 'slabround') else A([[P[0][0] - r, P[0][1] - r], [P[0][0] + r, P[0][1] - r], [P[0][0] + r, P[0][1] + r], [P[0][0] - r, P[0][1] + r]])); continue
        raw = [[float(q) for q in p.rstrip('*').split(',')] for p in pts]; closed = len(P) > 2 and np.allclose(P[0], P[-1])
        if wob: P = P + rng.normal(0, wob, P.shape) * (0 if closed else 1) + (rng.normal(0, wob * .6, P.shape) if not closed else rng.normal(0, wob * .8, 2))
        Q = rounded(P, R, 'e' if S['corner'] == 'e' else S['corner'] * W / 2)
        if len(Q) == 2 and (wob or S.get('rope') or S['end'] == 'brush'): t = np.linspace(0, 1, 9)[:, None]; Q = Q[0] * (1 - t) + Q[1] * t; Q = Q + (np.sin(t * np.pi) * rng.normal(0, wob, 2) if wob else 0)
        # end cuts: strokes that reach the top or bottom line run through it and are cut flat
        ends = [];
        for e, i, j in ((0, 0, 1), (1, -1, -2)):
            y = raw[i][1]; d = Q[i] - Q[j]; d = d / max(np.hypot(*d), 1e-6); lim = y in (0, 1) and abs(d[1]) > .35; ends.append((Q[i].copy(), d, y, lim, raw[i][0]))
            if lim and S['end'] not in ('round',) and not closed: Q[i] = Q[i] + d * (h / 2 + v * .6) / max(.5, abs(d[1]))
            elif not closed and S['end'] in ('cut', 'slab', 'fork', 'wedge', 'roman') and abs(d[0]) > .8 and raw[i][0] in (0, 1): Q[i] = Q[i] + d * v / 2
        T = np.gradient(Q, axis=0) if len(Q) > 2 else np.repeat((Q[1] - Q[0])[None], 2, 0); T = T / np.maximum(np.hypot(T[:, 0], T[:, 1]), 1e-9)[:, None]
        if closed: g = Q[1] - Q[-2]; T[0] = T[-1] = g / max(np.hypot(*g), 1e-9)
        a = np.arctan2(T[:, 1], T[:, 0]) - math.radians(S.get('stress', 0)); k = np.abs(np.sin(a)) ** (1.6 if v / h > 2 else 1.0); wd = h + (v - h) * k
        if mod == 't': steep = abs(T[0][1]); wd = np.full(len(Q), h + (min(v, h * 1.35) - h) * steep if v / h > 1.6 else h + (v * .9 - h) * steep)
        if mod == 'T': wd = np.full(len(Q), v)
        if S['end'] == 'brush': t = np.linspace(0, 1, len(Q)); wd = wd * (1.1 - .3 * t)
        rnd = S['end'] in ('round', 'brush', 'slabround'); q = ribbon(Q, wd, closed, rnd and not closed)
        if punct and c != '&': pos += q
        else:
            for z in q:
                if S['end'] in ('round',): pos.append(z); continue
                z = clip_y(z, 0 if min(r_[1] for r_ in raw) >= 0 else -1, True); z = clip_y(z, 1, False) if z is not None else None
                if z is not None: pos.append(z)
        if S.get('rope') and len(Q) > 1:
            L = np.r_[0, np.cumsum(np.hypot(*np.diff(Q, axis=0).T))]; m = max(2, int(L[-1] / .085))
            for i in range(m):
                s0 = (i + .5) / m * L[-1]; p = A([np.interp(s0, L, Q[:, 0]), np.interp(s0, L, Q[:, 1])]); d = A([np.interp(s0, L, T[:, 0]), np.interp(s0, L, T[:, 1])]); n = A([-d[1], d[0]]); u = d * .035 + n * v * .36; neg += ribbon(A([p - u, p + d * .008, p + u]), [.02] * 3)
        if S['end'] in ('slab', 'fork', 'roman', 'slabround', 'wedge') and not punct:
            ser, sh = S.get('ser', .08), S.get('sh', .08)
            for (p, d, y, lim, x0) in ([] if closed else ends):
                x = p[0]; up = 1 if y == 0 else -1; b = 0 if y == 0 else 1; half = (wd[0] if p[1] == ends[0][0][1] and p[0] == ends[0][0][0] else wd[-1]) / 2
                shared = sum(1 for s2 in paths for q2 in s2.lstrip('tTd').split() if q2.rstrip('*').split(',') == [f'{x0:g}'.replace('0.', '.') if 0 < x0 < 1 else f'{x0:g}', f'{y:g}']) > 1
                if lim:
                    if c in 'AMN' and (y == 1 and c == 'A' or c in 'MN' and shared and x0 in (.5, 1) and y in (0,) or c == 'M' and y == 1 and x0 == 1 and mod == 't') or c in 'VWY147' and y == 0 and c in 'VW' or c == 'W' and x0 == .5: continue
                    lx = -half - ser; rx = half + ser
                    if c in 'BDPREFL' and x0 == 0 or c in 'N' and x0 == 0 and y == 1: rx = half * .5
                    if c in 'KMHNU' and W < .7: lx *= .93; rx *= .93
                    if S['end'] == 'slab': pos.append(A([[x + lx, b], [x + rx, b], [x + rx, b + up * sh], [x + lx, b + up * sh]]))
                    elif S['end'] == 'slabround': pos += ribbon(A([[x + lx, b + up * sh / 2], [x + rx, b + up * sh / 2]]), [sh, sh], round_=True)
                    elif S['end'] == 'roman': f = lambda s_, e_: [[x + s_ * half * .98, b + up * (sh + .10)], [x + s_ * half * 1.12, b + up * (sh + .045)], [x + e_ * .72, b + up * sh * .85], [x + e_, b + up * sh * .55], [x + e_, b]]; a1 = f(-1, lx); a2 = f(1, rx) if abs(rx) > half else [[x + half, b + up * .1], [x + half, b]]; pos.append(A(a1 + a2[::-1]))
                    elif S['end'] == 'wedge': pos.append(A([[x - half, b + up * sh], [x + lx, b], [x + rx, b], [x + (half if rx > half else rx), b + up * sh]]))
                    elif S['end'] == 'fork':
                        f = lambda s_, e_: [[x + s_ * half, b + up * (sh + .07)], [x + s_ * (half + ser * .15), b + up * sh * .75], [x + e_, b + up * sh * .62], [x + e_ * 1.06, b + up * sh * .2], [x + e_ * .8, b], [x + s_ * half * .72, b + up * .012], [x, b + up * sh * .85]]; q = f(-1, lx) + (f(1, rx) if rx > half else [[x + half, b + up * .1], [x + half, b]])[::-1]; pos.append(A(q))
                elif S['end'] != 'slabround' and x0 not in (0,) or c in 'SZT' and x0 == 0 and not (c == 'Z' and y in (.5,)):  # ends of arms and of C, S, G
                    s_ = 1 if d[0] >= 0 else -1; e = sh * 1.0; X = p[0] + (v / 2 if abs(d[0]) > .8 else half) * s_
                    if abs(d[0]) > .8 and y in (0, 1, .53, .51): 
                        l = (.30 if y in (0, 1) else .24) if S['end'] != 'slab' else (.33 if y in (0, 1) else .27); t0 = A([[X, b - 0 if y in (0, 1) else p[1] - l / 2], [X, b + up * l if y in (0, 1) else p[1] + l / 2]]); tw = max(h, .05) if S['end'] != 'slab' else sh * .9
                        if S['end'] == 'slab': pos.append(A([t0[0], t0[1], [X - s_ * tw, t0[1][1]], [X - s_ * tw, t0[0][1]]]))
                        else: pos.append(A([t0[0], t0[1], [X - s_ * tw * 2.6, p[1] if y not in (0, 1) else b + up * h], [X - s_ * tw * 2.6, t0[0][1]]]))
                    elif abs(d[1]) > .5 and c in 'CGS235690&J': r = max(v, h * 1.6) * .5; pos.append(disc(p + A([-s_ * r * .3 if x0 > .5 else r * .3, 0]), r * 1.05)) if S['end'] in ('fork', 'roman') and c not in 'CGS' else pos.append(A([[p[0] + half, p[1] - np.sign(d[1]) * -.02], [p[0] - half * 1.1, p[1] + d[1] * .02], [p[0] + (half if x0 > .5 else -half) * 1.0, b_ if (b_ := (1.0 if p[1] > .5 else 0.)) or True else 0]]))
        if S.get('spur') and mod == 'T' and abs(T[0][1]) > .95 and c in 'BDEFHIKLNPRTUJ': x, y = Q[0][0], .5; neg.append(A([[x - v * .16, y], [x, y + .055], [x + v * .16, y], [x, y - .055]])); pos += [A([[x + s_ * v * .48, y - .07], [x + s_ * v * .5 + s_ * .05, y], [x + s_ * v * .48, y + .07]]) for s_ in ((-1, 1) if c in 'IT' else (-1,))]
        if S.get('inline') and mod == 'T': x = Q; pos += ribbon(Q + A([S['v'] * 1.55 * (1 if (Q[:, 0].mean() < W / 2 or c in 'AVWXY\\') else -1), 0]) if abs(T[0][1]) > .5 else Q, [v * 1.15] * len(Q)) if False else []
    if S.get('inline'):  # two-weight deco: the leading stem is a slab
        if c in 'BDEFHKLPRMNU': pos.append(A([[0, 0], [v * 2.7, 0], [v * 2.7, 1], [0, 1]]))
        elif c in 'IT1J' : x = (W / 2 if c == 'T' else W * (.74 if c == '1' else 1) - v * .5 if c != 'I' else v / 2); pos.append(A([[x - v * 1.35, 0 if c != 'J' else .25], [x + v * 1.35, 0 if c != 'J' else .25], [x + v * 1.35, 1], [x - v * 1.35, 1]]))
        elif c in 'OCGQ0': pos.append(A(np.r_[P_half(W, v, -1), [[v * 2.75, .24]]])) if False else pos.append(lune(W, h, v * 2.4))
    if S.get('cut') and not punct:
        b = S['cut'] / 2; xs = [W / 2] if c in 'OCGQS0368925&AUJ' else [v + b * 1.4] if c in 'BDPREFLKHN4' else [W * .5] if c in 'TZVWXYM7' and False else []
        neg += [A([[x - b, -.2], [x + b, -.2], [x + b, 1.2], [x - b, 1.2]]) for x in xs]
        if c in 'MWIVXYTZ17': neg.append(A([[-.1, .5 - b * .8], [W + .1, .5 - b * .8], [W + .1, .5 + b * .8], [-.1, .5 + b * .8]])) if c in 'MWI' else None
    return pos, neg, W
def lune(W, h, t):
    a = np.linspace(np.pi * .5, np.pi * 1.5, 25); o = np.c_[W / 2 + W / 2 * np.cos(a), .5 + .5 * np.sin(a)]; i = np.c_[W / 2 + (W / 2 - t) * np.cos(a), .5 + (.5 - h) * np.sin(a)]; return np.r_[o, i[::-1]]
# ---- script: x height .46, Catmull-Rom through the points; the pen is thick going down, thin going up. / = lift the pen
LOW = r"""
a .50;0,.08 .12,.30 .30,.45 .40,.41 / .40,.41 .24,.47 .08,.32 .08,.08 .20,.0 .33,.14 .42,.44 / .42,.44 .37,.14 .42,.01 .50,.08
b .44;0,.08 .16,.45 .28,.88 .20,1.0 .11,.80 .09,.30 .12,.05 .24,.0 .36,.14 .34,.38 .24,.42 / .27,.41 .36,.36 .44,.40
c .38;0,.08 .10,.32 .24,.46 .33,.38 / .30,.46 .14,.42 .06,.2 .12,.02 .24,.0 .38,.10
d .52;0,.08 .12,.30 .30,.45 .40,.41 / .40,.41 .24,.47 .08,.32 .08,.08 .20,.0 .33,.14 .46,1.0 / .46,1.0 .38,.20 .42,.01 .52,.08
e .36;0,.08 .14,.2 .27,.36 .20,.47 .08,.34 .07,.1 .18,.0 .36,.10
f .34;0,.08 .16,.46 .30,.90 .22,1.0 .14,.80 .11,.10 .08,-.32 .16,-.36 .22,-.1 .14,.06 .34,.10
g .48;0,.08 .12,.30 .30,.45 .40,.41 / .40,.41 .24,.47 .08,.32 .08,.08 .20,.0 .33,.14 .42,.44 / .42,.44 .36,-.10 .24,-.36 .10,-.30 .16,-.12 .48,.10
h .50;0,.08 .16,.45 .28,.88 .20,1.0 .12,.80 .06,.0 / .07,.10 .20,.40 .34,.44 .36,.30 .33,.08 .39,.0 .50,.10
i .26;0,.08 .13,.44 / .13,.44 .10,.12 .15,.0 .26,.10 / .19,.63 .195,.65
j .26;0,.08 .15,.44 / .15,.44 .10,-.2 -.02,-.36 -.12,-.28 .0,-.1 .26,.10 / .20,.63 .205,.65
k .48;0,.08 .16,.45 .28,.88 .20,1.0 .12,.80 .06,.0 / .07,.10 .22,.42 .34,.42 .28,.26 .13,.22 / .16,.23 .30,.14 .36,.0 .48,.10
l .28;0,.08 .16,.45 .28,.88 .20,1.0 .11,.80 .08,.16 .14,.0 .28,.10
m .70;0,.08 .09,.40 .13,.42 / .13,.44 .07,.0 / .08,.1 .2,.4 .31,.44 .33,.3 .28,.0 / .29,.1 .42,.4 .53,.44 .56,.30 .52,.08 .58,.0 .70,.10
n .50;0,.08 .09,.40 .13,.42 / .13,.44 .07,.0 / .08,.1 .21,.4 .33,.44 .36,.30 .32,.08 .38,.0 .50,.10
o .44;0,.08 .10,.32 .26,.46 / .26,.46 .10,.40 .06,.14 .16,.0 .30,.10 .34,.32 .26,.46 / .26,.46 .30,.36 .44,.38
p .46;0,.08 .10,.40 .15,.44 / .15,.46 .02,-.36 / .06,.05 .20,.40 .34,.44 .38,.24 .28,.0 .13,.04 / .22,.0 .34,.0 .46,.10
q .46;0,.08 .12,.30 .30,.45 .40,.41 / .40,.41 .24,.47 .08,.32 .08,.08 .20,.0 .33,.14 .42,.44 / .42,.44 .32,-.36 .42,-.2 .46,.10
r .38;0,.08 .10,.40 .13,.50 .17,.41 .30,.42 / .30,.42 .22,.12 .27,.0 .38,.10
s .34;0,.08 .13,.34 .20,.50 / .20,.50 .22,.30 .28,.12 .18,.0 .06,.04 / .16,.0 .26,.03 .34,.10
t .30;0,.08 .20,.78 / .20,.78 .12,.16 .18,.0 .30,.10 / .04,.55 .32,.57
u .50;0,.08 .10,.44 / .10,.44 .07,.10 .18,.0 .32,.16 .40,.44 / .40,.44 .35,.12 .41,.0 .50,.10
v .44;0,.08 .08,.40 .13,.40 .12,.10 .20,.0 .33,.18 .34,.44 .38,.38 .44,.38
w .62;0,.08 .10,.44 / .10,.44 .07,.08 .18,.0 .30,.16 .34,.42 / .34,.42 .30,.08 .40,.0 .52,.18 .53,.44 .57,.38 .62,.38
x .44;0,.08 .10,.40 .18,.40 .26,.06 .34,.0 .44,.10 / .36,.44 .06,.0
y .48;0,.08 .10,.44 / .10,.44 .07,.10 .18,.0 .32,.16 .40,.44 / .40,.44 .34,-.12 .22,-.36 .08,-.28 .16,-.10 .48,.10
z .42;0,.08 .08,.38 .20,.46 .30,.40 .10,.04 / .10,.04 .22,.08 .22,-.24 .10,-.34 .06,-.22 .18,-.06 .42,.10"""
CAPSC = r"""
A .78;.04,.12 .10,.0 .26,.14 .56,.98 / .56,1.0 .55,.4 .60,.04 .78,.10 / .20,.38 .40,.32 .66,.40
B .72;.10,.84 .24,1.0 / .30,.98 .24,.4 .16,.02 .04,.10 / .12,.80 .34,1.0 .58,.92 .54,.62 .28,.54 / .28,.54 .62,.50 .66,.16 .42,.0 .22,.08
C .62;.56,.78 .46,.88 .42,.76 .54,.70 .62,.86 .50,1.0 .22,.86 .08,.44 .20,.04 .42,.02 .62,.18
D .80;.36,.96 .30,.4 .20,.06 / .20,.06 .10,.12 .06,.03 .24,.04 .52,.0 .74,.26 .72,.70 .46,.98 .16,.94 .08,.78 .18,.72
E .60;.54,.80 .46,.86 .44,.96 .56,.92 .48,1.0 .20,.92 .18,.64 .40,.54 / .40,.54 .12,.48 .06,.18 .24,.0 .44,.04 .60,.18
F .66;.06,.80 .12,.94 .34,.92 .66,1.0 / .44,.94 .36,.5 .26,.06 .10,.0 .04,.12 / .20,.50 .40,.48 .56,.56
G .70;.56,.80 .60,.94 .44,1.0 .20,.82 .10,.46 .22,.24 .42,.30 .58,.56 / .58,.58 .52,.2 .40,-.04 .20,-.08 .04,.04 .20,.10 .70,.12
H .84;.04,.80 .14,.96 .24,.98 / .24,.98 .20,.4 .14,.02 .02,.08 / .72,1.0 .60,.6 .54,.1 .62,.0 .84,.12 / .12,.48 .30,.54 .62,.50
I .46;.04,.66 .12,.60 .28,.80 .38,1.0 / .38,1.0 .32,.4 .20,.02 .04,.08 .10,.22 .46,.16
J .48;.04,.70 .12,.62 .30,.80 .40,1.0 / .40,1.0 .34,.2 .22,-.28 .06,-.30 .08,-.12 .48,.12
K .78;.04,.80 .14,.96 .24,.98 / .24,.98 .20,.4 .14,.02 .02,.08 / .70,.98 .44,.60 .22,.50 / .28,.52 .44,.40 .54,.06 .64,.0 .78,.12
L .64;.10,.72 .30,.70 .46,.88 .38,1.0 .28,.84 .24,.3 .10,.02 .02,.10 .14,.14 .40,.0 .64,.12
M .96;.02,.08 .08,.0 .18,.2 .30,.98 / .30,1.0 .36,.4 .42,.06 / .42,.06 .56,.5 .72,1.0 / .72,1.0 .72,.3 .78,.0 .96,.12
N .80;.02,.08 .08,.0 .18,.2 .30,.98 / .30,1.0 .42,.4 .56,.02 / .56,.02 .62,.5 .70,.92 .82,1.0
O .78;.48,.98 .20,.86 .08,.42 .22,.02 .48,.04 .70,.36 .66,.80 .44,.98 .34,.80 .52,.72 .80,.84
P .66;.36,.96 .28,.4 .18,.0 .04,.08 / .08,.72 .20,.94 .46,1.0 .66,.82 .54,.54 .28,.50
Q .80;.48,.98 .20,.86 .08,.42 .22,.02 .48,.04 .70,.36 .66,.80 .44,.98 / .26,.20 .50,.10 .62,-.10 .82,-.04
R .76;.36,.96 .28,.4 .18,.0 .04,.08 / .08,.72 .20,.94 .46,1.0 .64,.82 .52,.56 .28,.52 / .36,.53 .50,.34 .54,.04 .62,.0 .76,.12
S .62;.02,.10 .20,.24 .44,.70 .46,.96 .34,1.0 .24,.80 .44,.50 .46,.16 .26,.0 .08,.08 .12,.22 .62,.10
T .66;.04,.78 .10,.94 .34,.92 .66,1.0 / .42,.94 .34,.5 .26,.06 .10,.0 .04,.12
U .76;.02,.82 .12,.98 .20,.90 .16,.3 .28,.0 .46,.16 .60,.96 / .60,.98 .55,.3 .60,.0 .76,.12
V .66;.02,.82 .12,.98 .22,.84 .24,.02 / .24,.02 .42,.5 .56,.94 .70,.96
W .96;.02,.82 .12,.98 .20,.84 .22,.02 / .22,.02 .38,.5 .50,.86 / .50,.88 .54,.02 / .54,.02 .72,.5 .84,.94 .98,.96
X .72;.06,.80 .16,.96 .28,.84 .42,.2 .54,.0 .72,.14 / .62,.98 .34,.5 .10,.0
Y .72;.02,.82 .12,.98 .20,.88 .18,.54 .32,.46 .48,.62 .58,.98 / .58,.98 .50,.2 .36,-.28 .16,-.32 .16,-.14 .72,.12
Z .66;.10,.78 .24,.96 .56,.96 / .58,.98 .36,.5 .06,.04 / .06,.04 .28,.14 .46,.0 .66,.12"""
def _rows(t): return {r[0]: (float(r[2:].split(';')[0]), [[[float(q) for q in p.split(',')] for p in s.split()] for s in r.split(';', 1)[1].split('/')]) for r in t.strip().split('\n')}
SCR = {**_rows(LOW), **_rows(CAPSC)}
def spline(P, closed=False, n=9):
    P = A(P, float)
    if len(P) == 2 and not closed: t = np.linspace(0, 1, n)[:, None]; return P[0] * (1 - t) + P[1] * t
    E = np.r_[P[-1:], P, P[:2]] if closed else np.r_[2 * P[:1] - P[1:2], P, 2 * P[-1:] - P[-2:-1]]; o = []
    for i in range(1, len(E) - 2):
        a, b, c, d = E[i - 1:i + 3]; tb, tc = (c - a) / 2, (d - b) / 2; L = np.hypot(*(c - b)); tb, tc = [q * min(1, L * 1.5 / max(np.hypot(*q), 1e-9)) for q in (tb, tc)]; t = np.linspace(0, 1, n, endpoint=False)[:, None]; o.append((2 * t ** 3 - 3 * t ** 2 + 1) * b + (t ** 3 - 2 * t ** 2 + t) * tb + (-2 * t ** 3 + 3 * t ** 2) * c + (t ** 3 - t ** 2) * tc)
    o.append(E[-2:-1] if not closed else P[:1]); return np.concatenate(o)
def script_glyph(c, thick, thin):
    w, S = SCR[c]; pos = []
    for s in S:
        Q = spline(s); T = np.gradient(Q, axis=0); T /= np.maximum(np.hypot(T[:, 0], T[:, 1]), 1e-9)[:, None]; k = np.clip(-T[:, 1] * 1.15, 0, 1); k = np.convolve(np.pad(k, 3, 'edge'), np.ones(7) / 7, 'valid'); W = thin + (thick - thin) * k
        if len(s) == 2 and abs(s[0][1] - s[1][1]) < .05: W = np.full(len(Q), thin * 1.3 if abs(s[0][0] - s[1][0]) > .05 else thick * 1.1)
        pos += ribbon(Q, W, round_=True) + [disc(q, w_ / 2, n=10) for q, w_ in zip(Q[2::4], W[2::4])]
    return pos, [], w
# ---- blackletter: a broad nib held at 40 degrees; every path is swept with it
BLK_L = r"""
a .46;.06,.46 .16,.52 .32,.42 .32,.06 .40,.0|.32,.28 .10,.24 .06,.08 .14,.0 .32,.08
b .46;.02,1.0 .10,.92 .10,.08 .20,.0 .36,.10 .36,.40 .26,.50 .10,.42
c .38;.34,.44 .24,.52 .08,.42 .08,.10 .18,.0 .34,.08
d .46;.08,.86 .36,.60 .36,.10 .20,.0 .08,.10 .08,.42 .22,.52 .36,.42
e .40;.08,.24 .34,.36 .24,.52 .08,.42 .08,.10 .18,.0 .34,.08
f .34;.02,.0 .12,.06 .12,.86 .22,1.0 .34,.92|.0,.50 .28,.50
g .46;.34,.42 .20,.52 .08,.42 .08,.12 .18,.02 .34,.12|.34,.52 .34,-.14 .20,-.26 .04,-.18
h .48;.02,1.0 .10,.92 .10,.0|.10,.40 .26,.52 .37,.42 .37,.02 .28,-.16
i .22;.02,.46 .10,.52 .10,.06 .18,.0|.08,.76 .13,.72
j .22;.02,.46 .10,.52 .10,-.14 .0,-.24|.08,.76 .13,.72
k .44;.02,1.0 .10,.92 .10,.0|.10,.28 .28,.52 .36,.42 .22,.28 .36,.06 .42,.0
l .22;.02,1.0 .10,.92 .10,.06 .18,.0
m .70;.02,.46 .10,.52 .10,.0|.10,.42 .24,.52 .34,.42 .34,.0|.34,.42 .48,.52 .58,.42 .58,.06 .66,.0
n .48;.02,.46 .10,.52 .10,.0|.10,.42 .26,.52 .36,.42 .36,.06 .44,.0
o .44;.08,.42 .08,.10 .20,.0 .36,.10 .36,.42 .24,.52 .08,.42
p .46;.02,.46 .10,.52 .10,-.26|.10,.42 .26,.52 .37,.42 .37,.10 .24,.0 .10,.08
q .46;.36,.42 .22,.52 .08,.42 .08,.10 .20,.0 .36,.10|.36,.52 .36,-.26
r .34;.02,.46 .10,.52 .10,.06 .18,.0|.10,.40 .24,.52 .32,.44
s .38;.32,.44 .22,.52 .08,.42 .10,.32 .30,.20 .30,.08 .18,.0 .04,.08
t .30;.12,.72 .10,.08 .18,.0 .28,.08|.0,.50 .26,.50
u .48;.02,.46 .10,.52 .10,.10 .20,.0 .36,.12|.36,.52 .36,.06 .44,.0
v .46;.02,.46 .10,.52 .10,.12 .22,.0 .36,.12 .36,.40 .28,.52
w .68;.02,.46 .10,.52 .10,.10 .20,.0 .33,.10|.33,.52 .33,.10 .44,.0 .57,.12 .57,.40 .49,.52
x .40;.04,.48 .14,.48 .26,.04 .36,.02|.34,.50 .06,.0
y .46;.02,.46 .10,.52 .10,.10 .20,.0 .36,.10|.36,.52 .36,-.10 .20,-.26
z .40;.04,.50 .34,.50 .06,.02 .36,.02"""
BLK_U = r"""
A .74;.04,.84 .22,1.0 .46,.86 .60,.92|.24,.94 .20,.30 .06,.04|.52,.88 .54,.10 .68,.0|.14,.42 .52,.42
B .70;.06,.90 .20,1.0 .20,.10 .40,.0 .62,.12 .62,.40 .42,.54 .20,.48|.20,.92 .42,1.0 .54,.88 .54,.66 .40,.54
C .66;.60,.86 .40,1.0 .12,.84 .10,.20 .32,.0 .62,.14|.34,.90 .34,.14
D .74;.06,.88 .26,1.0 .62,.84 .64,.24 .40,.0 .08,.08|.26,.90 .24,.10
E .64;.58,.88 .38,1.0 .12,.84 .10,.20 .32,.0 .60,.14|.32,.90 .32,.12|.32,.54 .54,.56
F .62;.06,.84 .22,1.0 .58,.92|.24,.94 .24,.10 .06,.0|.24,.54 .52,.56|.40,.94 .40,.60
G .72;.62,.88 .40,1.0 .12,.84 .10,.20 .34,.0 .62,.12 .62,.48 .46,.56|.34,.90 .34,.14
H .74;.06,.88 .20,1.0 .20,.0|.20,.52 .46,.62 .62,.48 .60,.06 .44,-.12|.20,.90 .52,.96
I .42;.06,.80 .24,1.0 .24,.12 .06,.0|.24,.96 .40,.90
J .46;.06,.80 .28,1.0 .28,.02 .06,-.16|.28,.96 .42,.90
K .72;.06,.88 .20,1.0 .20,.0|.20,.46 .48,.94 .62,.86|.32,.56 .52,.40 .54,.08 .68,.0
L .62;.08,.84 .24,1.0 .24,.12 .08,.02 .40,.06 .58,.0|.24,.94 .46,.94
M .92;.04,.84 .20,1.0 .20,.10 .06,.0|.20,.88 .40,1.0 .46,.88 .46,.06|.46,.88 .66,1.0 .76,.86 .76,.08 .88,.0
N .74;.04,.84 .20,1.0 .22,.10 .06,.0|.22,.84 .46,1.0 .60,.84 .58,.08 .70,.0
O .72;.12,.82 .10,.20 .34,.0 .62,.18 .62,.80 .38,1.0 .12,.82|.34,.88 .34,.12
P .68;.06,.88 .22,1.0 .22,-.10|.22,.90 .46,1.0 .60,.84 .60,.52 .40,.40 .22,.48
Q .74;.12,.82 .10,.20 .34,.0 .62,.18 .62,.80 .38,1.0 .12,.82|.34,.88 .34,.12|.44,.10 .70,-.14
R .72;.06,.88 .22,1.0 .22,.08 .08,.0|.22,.90 .46,1.0 .58,.84 .56,.62 .36,.52|.36,.52 .54,.38 .54,.08 .68,.0
S .64;.58,.86 .36,1.0 .12,.82 .16,.60 .54,.42 .56,.16 .32,.0 .08,.12|.34,.94 .34,.60
T .66;.06,.84 .22,1.0 .60,.92|.34,.94 .16,.76 .14,.20 .34,.0 .58,.12|.40,.92 .40,.14
U .74;.04,.86 .18,1.0 .18,.16 .36,.0 .58,.14|.58,.96 .58,.08 .70,.0
V .70;.04,.86 .18,1.0 .18,.16 .36,.0 .60,.18 .60,.78 .44,1.0
W .94;.04,.86 .18,1.0 .18,.14 .32,.0 .48,.14|.48,.98 .48,.14 .62,.0 .80,.18 .80,.78 .66,1.0
X .66;.06,.92 .20,.94 .44,.06 .60,.02|.56,.96 .10,.0|.16,.50 .48,.50
Y .70;.04,.86 .18,1.0 .18,.54 .36,.42 .58,.54|.58,.98 .56,.06 .30,-.14
Z .64;.08,.90 .56,.94 .10,.04 .58,.06|.18,.50 .48,.50"""
BLK = {r[0]: (float(r[2:].split(';')[0]), r.split(';', 1)[1].split('|')) for r in (BLK_L + BLK_U).strip().split('\n') if r}
NIB = A([math.cos(math.radians(38)), math.sin(math.radians(38))])
def hull_quad(a, b, n): return [A([a - n, a + n, b + n, b - n])]
def black_glyph(c, nib=.155):
    w, S = BLK[c]; pos = []; k = 1.12 if c.islower() else 1.05
    for s in S:
        P = A([[float(q) for q in p.split(',')] for p in s.split()]) * [k, 1]; n = NIB * nib * (.5 if c.islower() else .52); e = A([-NIB[1], NIB[0]]) * .016
        for a, b in zip(P, P[1:]): pos += hull_quad(a, b, n) + [A([a - n - e, a + n - e, a + n + e, a - n + e]), A([b - n - e, b + n - e, b + n + e, b - n + e])]
    return pos, [], w * k + .02
class Line:
    def __init__(s, g, w, lo=0., hi=1.): s.g, s.w, s.lo, s.hi = g, w, lo, hi
def _prof(pos, side, n=26, lo=0., hi=1.):
    """Outline seen from one side, per height band."""
    v = np.full(n, 9. if side < 0 else -9.); ys = lo + (np.arange(n) + .5) / n * (hi - lo)
    for P in pos:
        B = np.roll(P, -1, 0)
        for (x0, y0), (x1, y1) in zip(P, B):
            a, b = (y0, y1) if y0 < y1 else (y1, y0); m = (ys >= a - .02) & (ys <= b + .02)
            if m.any(): x = np.interp(ys[m], [a, b], [x0, x1] if y0 < y1 else [x1, x0]) if b - a > 1e-6 else np.full(m.sum(), min(x0, x1) if side < 0 else max(x0, x1)); v[m] = np.minimum(v[m], x) if side < 0 else np.maximum(v[m], x)
    return v
_G = {}
def line(text, style='gothic', track=0., **over):
    """Sets one line. Spacing is by eye, that is by the white area between neighbours, not by a fixed side bearing."""
    text = text.replace('’', "'"); S = {**STYLES.get(style, {}), **over}
    if style in ('script', 'spencerian'): return _script(text, style, track, **over)
    small = style == 'blackletter'; text = text if small else text.upper()
    if small: S = dict(gap=.085, v=.12)
    x = 0.; out = []; prev = None; key = style + repr(sorted(over.items())); wob = S.get('wob')
    for i, c in enumerate(text):
        if c == ' ': x += (.30 if not small else .24) * (.75 if S.get('wide', 1) < .7 else 1) + track + S['gap'] * .5; prev = None if prev is None else ('sp', prev[1]); continue
        sd = i if wob else 0; k = (key, c, sd)
        if k not in _G:
            if small and c in BLK: q = black_glyph(c)
            elif small: q = glyph(c, STYLES['latin'] | dict(v=.13, h=.05, wide=.7))
            else: q = glyph(c, S)
            _G[k] = q + (_prof(q[0], -1), _prof(q[0], 1))
        pos, neg, w, L, R = _G[k]
        if prev is not None and prev[0] != 'sp':
            r0 = np.where(prev[1] < -8, np.nan, prev[1]); l0 = np.where(L > 8, np.nan, L); mr, ml = np.nanmax(r0), np.nanmin(l0); cap = S['gap'] * 1.25 + .06; dr = np.minimum(np.nan_to_num(mr - r0, nan=cap), cap); dl = np.minimum(np.nan_to_num(l0 - ml, nan=cap), cap); air = np.minimum(dr + dl, cap * 1.25); off = max(S['gap'] * 1.55 - air.mean() * 1.05, S['gap'] * .42 - (dr + dl).min(), S['gap'] * .1); x = prev[2] + mr + off + track - ml
        elif prev is not None: x -= min(0, np.where(L > 8, 0, L).min())
        elif not out: x = -np.min(np.where(L > 8, 9, L))
        dy = 0.
        if S.get('bounce'): dy = S['bounce'] * math.sin(i * 2.4 + len(text)) 
        sl = S.get('slant', 0); f = lambda P: np.c_[P[:, 0] + x + sl * P[:, 1], P[:, 1] + dy]; out.append(([f(p) for p in pos], [f(p) for p in neg])); prev = ('g', R, x); xr = x + max(np.max(R), w * .3); x = xr
    lo = min((p[:, 1].min() for g in out for p in g[0]), default=0); hi = max((p[:, 1].max() for g in out for p in g[0]), default=1); w = max((p[:, 0].max() for g in out for p in g[0]), default=.1); return Line(out, w, lo, hi)
def _script(text, style, track, thick=None, thin=None, slant=None, **_):
    sp = style == 'spencerian'; thick = thick or (.105 if sp else .135); thin = thin or (.022 if sp else .06); slant = slant if slant is not None else (.62 if sp else .36); x = 0.; out = []; wide = 1.12 if sp else 1.
    prev = ''
    for i, c in enumerate(text):
        if c == ' ': x += .34; prev = ''; continue
        if c in SCR: pos, neg, w = script_glyph(c, thick, thin)
        else: pos, neg, w = glyph(c, STYLES['gothic'] | dict(v=thick, h=max(thin, .05), end='round', wide=.75)); x += .05; pos = [p * [1, .8] for p in pos] if c.isdigit() or c in '&' else pos; w += .08
        if prev in 'ovwb' and prev and c in SCR and c.islower(): x -= .04
        f = lambda P: np.c_[P[:, 0] * wide + x + slant * P[:, 1], P[:, 1]]; out.append(([f(p) for p in pos], [f(p) for p in neg])); x += w * wide + track - (.0 if c.islower() else .02); prev = c
    P = [p for g in out for p in g[0]]
    if not P: return Line([], .1)
    x0 = min(p[:, 0].min() for p in P); out = [([p - [x0, 0] for p in a], [p - [x0, 0] for p in b]) for a, b in out]; return Line(out, max(p[:, 0].max() for p in P) - x0, min(p[:, 1].min() for p in P), max(p[:, 1].max() for p in P))
def paint(im, ln, fn, on=255, off=0):
    """fn maps glyph points (x, y up, capitals 1 high) to pixels."""
    from PIL import ImageDraw
    d = ImageDraw.Draw(im)
    for pos, neg in ln.g:
        for p in pos: d.polygon([tuple(q) for q in fn(p)], fill=on)
        for p in neg: d.polygon([tuple(q) for q in fn(p)], fill=off)
if __name__ == '__main__':
    import sys; from PIL import Image
    T = ['ABCDEFGHIJKLMNOPQRSTUVWXYZ', "0123456789 &$?!.,:;'\"-()", 'THE LAST NATIONAL BANK EST. 1932']; ST = list(STYLES); H = 46; im = Image.new('L', (3600, (len(ST) + 6) * 3 * 40 * 2), 255); y = 20
    for s in ST + ['script', 'spencerian', 'blackletter']:
        x = 20
        for t in (T if s in ST else ['abcdefghijklmnopqrstuvwxyz', 'ABCDEFGHIJKLMNOPQRSTUVWXYZ', 'Judge Overby Kentucky Whiskey', 'Eventually Cafe']):
            l = line(t, s); m = Image.new('L', im.size, 0); paint(im, l, lambda P: np.c_[x + P[:, 0] * 90, y + 90 - P[:, 1] * 90 + 20], 0, 255); x += l.w * 90 + 90
            if x > 2300: x = 20; y += 150
        y += 150 if x > 20 else 0
    im = im.crop((0, 0, 3600, y)); im.resize((1800, y // 2), 1).save(sys.argv[1])
