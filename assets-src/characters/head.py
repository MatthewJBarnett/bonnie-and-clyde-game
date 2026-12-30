"""Faces. One distance field with named controls, sampled on a grid whose rows follow the lids and the lips."""
from geo import *
import math
# everything is in head space: origin on the axis of the head at eye height
BASE = dict(cran=(1, 1, 1), brow=0., socket=0., eye=.0315, eyeh=1., nose=(1, 1, 1), nosedrop=0., bump=0., jaw=1., jawd=0., chin=0., chinw=1., cheek=0., bone=0., lip=1., mouth=1., neck=1., fat=0., age=0., fem=0., fore=0.)
def head_sdf(H):
    fe, ag, fat, nw, nl, np_ = H['fem'], H['age'], H['fat'], *H['nose']; ex = H['eye']; cw, chh, cd = H['cran']; bw = H['brow'] - .0055 * fe; jw = H['jaw'] * (.965 - .085 * fe); jd = H['jawd']; ck = H['cheek'] + .0022 * fe; mw = H['mouth']; lp = H['lip']; ch = H['chin'] - .003 * fe; bn = H['bone'] - .0025 * fe; nd = H['nosedrop']; bp = H['bump']; ne = H['neck'] * (1 - .17 * fe)
    def sdf(p):
        q = p.copy(); q[:, 0] = np.abs(q[:, 0]); d = ell(q, (0, .028, -.006), (.0755 * cw, .089 * chh, .0985 * cd))
        d = smin(d, ell(q, (0, .034 + .004 * fe, .030), (.063 * cw, .058, .0655 + H['fore'])), .02)
        d = smin(d, ell(q, (0, -.045, .026), (.053 + .005 * fat, .074, .060)), .025)
        d = smin(d, ell(q, (.0465 + bn * .4, -.019, .050 + bn), (.0215 + .001 * fat, .0135, .0255)), .018)
        d = smin(d, cap(q, (.0595 * jw, -.012, .002), (.0475 * jw + .003 * fat, -.066 - jd * .6, .008), .0115, .0135 + .003 * fat), .02)
        d = smin(d, cap(q, (.0465 * jw + .003 * fat, -.066 - jd * .6, .010), (.013 * H['chinw'], -.1025 - jd, .074 + ch), .0145 + .003 * fat, .0145), .022)
        d = smin(d, ell(q, (0, -.1035 - jd, .0800 + ch), (.0175 * H['chinw'], .0135, .0145)), .014)
        d = smin(d, ell(q, (0, -.088 - jd, .035), (.041 * jw, .028 + .009 * fat, .044)), .02)
        d = smin(d, cap(q, (0, -.05, -.022), (0, -.225, -.040), .0525 * ne + .004 * fat, .0585 * ne + .005 * fat), .022)
        d = smin(d, cap(q, (.052 * ne, -.075, -.02), (.018, -.215, .010), .007, .008), .02) # neck muscle
        if fe < .5: d = smin(d, ell(q, (0, -.155, .012 * ne), (.009, .013, .012)), .012)
        d = smin(d, ell(q, (.036, -.045, .052), (.0205 + .005 * fat, .024 + .004 * fat, .0265 + ck + .006 * fat)), .018)
        if fat > .35 or ag > .6: d = smin(d, ell(q, (0, -.122 - jd, .035), (.034, .016 + .010 * max(fat, 0), .034)), .02)
        # brows and sockets
        d = smin(d, cap(q, (.009, .0135, .0855 + bw), (.044, .0165, .0665 + bw), .0085, .0070), .013)
        d = smax(d, -ell(q, (ex + .0005, -.0015, .1005 - H['socket']), (.0175, .0125, .0175)), .012)
        # nose
        n = cap(q, (0, .003, .0855 + bw * .5), (0, -.022, .0985 + bp + (np_ - 1) * .010), .0072 * nw ** .5, .0084 * nw ** .6)
        n = smin(n, cap(q, (0, -.022, .0985 + bp + (np_ - 1) * .010), (0, -.0395 * nl - nd, .1105 + (np_ - 1) * .022), .0082 * nw ** .6, .0092 * nw ** .5), .006)
        n = smin(n, ball(q, (0, -.0412 * nl - nd, .1120 + (np_ - 1) * .024), .0094 * nw ** .5), .005)
        n = smin(n, ell(q, (.0118 * nw, -.0440 * nl - nd * .5, .0970), (.0063 * nw, .0072, .0105)), .0045)
        n = smin(n, cap(q, (0, -.0465 * nl - nd, .1105), (0, -.0510 * nl, .0965), .0042, .0050), .004)
        n = smax(n, -ell(q, (.0062 * nw, -.0520 * nl - nd * .6, .1050), (.0032 * nw, .0042, .0062)), .0025)
        d = smin(d, ell(q, (0, -.028, .082), (.0135 * nw, .028, .0142)), .014)
        d = smin(d, n, .0062)
        # mouth
        d = smin(d, ell(q, (0, -.070, .0700), (.0290 * mw, .0225, .0285)), .013)
        d = smax(d, -cap(q, (0, -.0545, .1085), (0, -.0640, .1080), .0036, .0040), .005)
        lw = .0245 * mw
        up = np.minimum(cap(q, (0, -.0690, .0962), (.0085, -.0677, .0950), .0040 * lp, .0043 * lp), cap(q, (.0085, -.0677, .0950), (lw, -.0727, .0815), .0043 * lp, .0022)); d = smin(d, up, .0035)
        lo = np.minimum(cap(q, (0, -.0795, .0945), (.0100, -.0788, .0920), .0053 * lp, .0049 * lp), cap(q, (.0100, -.0788, .0920), (lw, -.0738, .0810), .0049 * lp, .0022)); d2 = smin(d, lo, .0038)
        d = d2
        d = smax(d, -cap(q, (0, -.0737, .1010), (lw * 1.0, -.0735, .0870), .0010, .0012), .0022) # line between the lips
        d = smax(d, -ell(q, (0, -.0925 - jd * .4, .1035), (.022, .0035, .0085)), .008)
        if ag > .05: # folds beside the mouth, bags, sunken cheeks
            d = smax(d, -cap(q, (.0165, -.0450, .0965), (.0290 * mw, -.0770, .0855), .0022 * ag, .0022 * ag), .0075); d = smax(d, -cap(q, (.0145, -.0115, .0920), (.0380, -.0185, .0840), .0016 * ag, .0010), .005)
            d = smax(d, -ell(q, (.045, -.058, .072), (.012, .020, .012 * (ag - fat * .8))), .014) if ag - fat * .8 > .2 else d
        # lids wrap the eyeball
        d = smin(d, ball(q, (ex, 0, .0712), .0137), .0030)
        return d
    return sdf
EYE = (0, .0712); EYER = .0121
#      front(y,z)      side(y,x,z)          back(y,z)      axis(y,z)   rows to next
ROWS = [('neck0', (-.225, .02), (-.225, .06, -.04), (-.225, -.10), (-.225, -.040), 2), ('neck1', (-.160, .03), (-.150, .05, -.03), (-.150, -.09), (-.155, -.028), 3), ('throat', (-.132, .03), (-.118, .05, -.02), (-.115, -.08), (-.122, -.010), 3),
 ('submental', (-.150, .058), (-.100, .06, .0), (-.093, -.08), (-.092, .030), 2), ('menton', (-.150, .100), (-.088, .06, .01), (-.080, -.09), (-.086, .040), 3), ('pogonion', (-.1050, .1), (-.073, .06, .01), (-.066, -.09), (-.1000, .005), 3), ('labio', (-.0925, .1), (-.062, .06, .01), (-.054, -.09), (-.0905, .0), 2), ('lowlip', (-.0855, .1), (-.055, .07, .01), (-.046, -.09), (-.0845, 0), 3),
 ('mouthlo', (-.0744, .1), (-.047, .07, 0), (-.039, -.09), (-.0744, 0), 1), ('mouthlo2', (-.0739, .1), (-.0462, .07, 0), (-.0385, -.09), (-.0739, 0), 1), ('mouthup2', (-.0732, .1), (-.0452, .07, 0), (-.0375, -.09), (-.0732, 0), 1), ('mouthup', (-.0727, .1), (-.0445, .07, 0), (-.037, -.09), (-.0727, 0), 3),
 ('uplip', (-.0632, .1), (-.0385, .07, 0), (-.031, -.09), (-.0632, 0), 3), ('subnasale', (-.0530, .1), (-.032, .07, 0), (-.025, -.1), (-.0530, 0), 4), ('nosetip', (-.0405, .11), (-.025, .07, 0), (-.018, -.1), (-.0405, 0), 5), ('midnose', (-.0220, .11), (-.0150, .07, 0), (-.009, -.1), (-.0220, 0), 6),
 ('lidlo', (-.0035, .1), (-.0035, .07, 0), (.002, -.1), (-.0035, 0), 1), ('lidlo2', (-.0012, .1), (-.0012, .07, 0), (.004, -.1), (-.0012, 0), 1), ('lidup2', (.0012, .1), (.0012, .07, 0), (.006, -.1), (.0012, 0), 1), ('lidup', (.0035, .1), (.0035, .07, 0), (.008, -.1), (.0035, 0), 3),
 ('crease', (.0100, .1), (.0100, .07, 0), (.013, -.1), (.0100, 0), 4), ('brow', (.0230, .1), (.0220, .07, 0), (.022, -.1), (.0230, 0), 5), ('hairline', (.0600, .1), (.0550, .07, 0), (.050, -.1), (.0450, 0), 2), ('top1', (.112, .098), (.104, .074, 0), (.104, -.102), (.038, -.003), 3), ('top2', (.150, .050), (.150, .038, 0), (.150, -.056), (.032, -.006), 3), ('crown', (.2, .001), (.2, .001, 0), (.2, -.001), (.03, -.006), 0)]
KEY = {}; _i = 0
for _r in ROWS: KEY[_r[0]] = _i; _i += _r[5]
NV = _i; NU = 64
_K = np.array([[KEY[r[0]], *r[1], *r[2], *r[3], *r[4]] for r in ROWS], 'f8')
def theta(u): s = A(u) * 2 - 1; return math.pi * (.36 * s + .64 * s ** 3)
def utheta(th):
    s = np.linspace(-1, 1, 2001); return np.interp(th, math.pi * (.36 * s + .64 * s ** 3), (s + 1) / 2)
def head_f(H, wr=1.):
    sdf = head_sdf(H); ex = H['eye']; oh = H['eyeh']; tilt = .0008
    def f(u, v, B=None):
        th = theta(u); r = v * NV; n = len(u); k = np.empty((n, 9))
        for i in range(9): # linear between keys keeps rows on their features
            k[:, i] = np.interp(r, _K[:, 0], _K[:, i + 1])
        T = loop(th, (k[:, 0], k[:, 1]), (k[:, 2], k[:, 3], k[:, 4]), (k[:, 5], k[:, 6]), np.full(n, 2.)); O = np.stack([np.zeros(n), k[:, 7], k[:, 8]], 1)
        face = (r >= KEY['labio']) & (r <= KEY['hairline'])
        # rows bend to follow the lids
        x = .0893 * np.sin(np.abs(th)); t = (x - (ex - .0150)) / .0292; ins = (t > 0) & (t < 1); tc = np.clip(t, 0, 1); shp = (4 * tc * (1 - tc)) ** .62; upc = .0056 * oh * shp * (1 + .22 * (.45 - tc)); loc = -.0053 * shp * (.92 + .25 * tc) * (.5 + .5 * oh)
        yc = tilt * (tc - .5) * 2; near = np.exp(-(np.maximum(np.maximum(-t, t - 1), 0) / .32) ** 2) * (np.abs(th) < 1.2)
        rows = [KEY[q] for q in ('midnose', 'lidlo', 'lidlo2', 'lidup2', 'lidup', 'crease', 'brow')]
        dy = [0, 0, 0, 0, 0, 0, 0]; tgt = {1: yc + loc - .0004, 2: yc + loc + .0004, 3: yc + upc - .0004, 4: yc + upc + .0004, 5: yc + .0040 + upc * .85 + .0012 * shp}
        base = [np.interp(rows[i], _K[:, 0], _K[:, 1]) for i in range(7)]; D = np.stack([np.zeros(n)] + [(tgt[i] - base[i]) * near for i in range(1, 6)] + [np.zeros(n)], 1); j = np.clip(np.searchsorted(rows, r, 'right') - 1, 0, 5); fr = clip01((r - A(rows)[j]) / (A(rows)[j + 1] - A(rows)[j])); d = D[np.arange(n), j] * (1 - fr) + D[np.arange(n), j + 1] * fr; d = np.where((r >= rows[0]) & (r <= rows[-1]), d, 0)
        # and the corner of the mouth
        T[:, 1] += d; O[:, 1] += d
        flat = (np.abs(th) < 1.0) & face; ym = np.interp(r, _K[:, 0], _K[:, 1]) + d; w = ss(1.25, .75, np.abs(th)) * ss(KEY['pogonion'], KEY['labio'], r) * ss(KEY['hairline'], KEY['brow'] + 2, r); T[:, 1] = mix(T[:, 1], ym, w); O[:, 1] = mix(O[:, 1], T[:, 1], w)
        # chin rows aim down under the jaw
        P = trace(sdf, O, norm(T - O), .21)
        # pockets behind lids and lips
        lid = np.where((r > KEY['lidlo']) & (r < KEY['lidup']), 1 - np.abs((r - (KEY['lidlo'] + 1.5)) / 1.5) ** 6, 0) * ins * ss(0, .06, t) * ss(1, .94, t)
        if lid.any():
            E = np.stack([np.sign(th) * ex, np.zeros(n), np.full(n, EYE[1])], 1); q = P - E; inn = E + norm(q) * .0103; P = P + (inn - P) * np.minimum(lid * 1.0, 1)[:, None]
        mo = np.where((r > KEY['mouthlo']) & (r < KEY['mouthup']), 1 - np.abs((r - (KEY['mouthlo'] + 1.5)) / 1.5) ** 6, 0) * ss(.0245 * H['mouth'], .020 * H['mouth'], np.abs(P[:, 0]))
        P[:, 2] -= mo * .010
        return P
    return f
def smooth_rows():
    k = KEY; full = list(range(NV + 1)); l1 = sorted(set([0, 2, 5, 8, 10, 11, 13, 16, 18, 19, k['mouthlo'], k['mouthup'], k['mouthup'] + 2, k['subnasale'], k['subnasale'] + 2, k['nosetip'], k['nosetip'] + 2, k['midnose'], k['midnose'] + 3, k['lidlo'], k['lidlo2'], k['lidup2'], k['lidup'], k['crease'], k['crease'] + 2, k['brow'], k['brow'] + 3, k['hairline'], k['hairline'] + 2, k['hairline'] + 4, k['hairline'] + 6, NV]))
    l2 = [0, k['throat'], k['menton'], k['pogonion'], k['mouthlo'], k['subnasale'], k['nosetip'], k['lidlo'], k['crease'], k['brow'], k['hairline'], k['hairline'] + 4, NV]; return [full, l1, l2]
BROW = [(.0085, .0165), (.0180, .0200), (.0300, .0222), (.0400, .0208), (.0490, .0160)]
def head_paint(H, seed=0, old=0.):
    fe = H['fem']; ex = H['eye']
    def paint(u, v, P, cav):
        x = np.abs(P[:, 0]); y = P[:, 1]; z = P[:, 2]; r = v * NV; th = np.abs(theta(u)); n1 = fbm(u * 40, v * 40, 4, seed + 1); n2 = noise(u * 400, v * 400, seed + 2); fr = z > .03
        lum = .5 + .035 * n1 + .016 * n2 + .03 * old * fbm(u * 90, v * 90, 2, seed + 5)
        red = .16 + .05 * n1 + .22 * gauss(np.hypot(x - .036, y + .032), .020) * fr + .24 * gauss(np.hypot(x * .8, y + .043), .012) * (z > .088) + .15 * gauss(np.hypot(x - ex, y), .013) * fr + .10 * gauss(np.hypot(x, y + .105), .014) * fr + .12 * (y < -.12) * old
        mw = .0245 * H['mouth']; t = clip01(x / mw); yup = -.0628 + .0010 * gauss(x - .006, .003) - .0010 * gauss(x, .0025) - .0098 * t ** 2.6; ylo = -.0868 + .0128 * t ** 2.4
        lips = ss(yup + .0008, yup - .0010, y) * ss(ylo - .0010, ylo + .0010, y) * (x < mw * 1.02) * fr; red = np.maximum(red, lips * (.62 + .06 * noise(u * 500, v * 20, 3))); lum -= .06 * lips
        inner = ((r > KEY['mouthlo'] + .6) & (r < KEY['mouthup'] - .6) & (x < mw * .98) & fr) * 1.; lum = lum * (1 - .85 * inner)
        # hair: brows, scalp shadow, beard shadow
        bx = A([b[0] for b in BROW]); by = A([b[1] for b in BROW]) + H['brow'] * .15 + .0022 * fe - .0010; yb = np.interp(x, bx, by); half = np.interp(x, [.0075, .012, .030, .046, .051], [.0018, .0036, .0030, .0016, .0002]) * (.62 if fe > .5 else 1.12)
        st = noise((x * 1.0 - y * .55) * 1500, (y + x * .5) * 260, 9) * .5 + noise((x - y * .8) * 2600, y * 300, 11) * .5; brow = ss(1.25, .55, np.abs(y - yb) / half + .30 * st) * (x > .0072) * (x < .0515) * fr * (.80 + .3 * st)
        hl = np.interp(th, [0, .35, .6, .85, 1.0, 1.25, 1.6, 2.2, 3.2], [.064, .066, .066, .050, .010, .006, -.010, -.060, -.072]); scalp = ss(-.004, .007, y - hl + .004 * noise(u * 260, v * 90, 21)) * (th < 3.3)
        ym = np.interp(th, [0, .28, .5, .8, 1.15, 1.35], [-.057, -.060, -.074, -.062, -.030, -.012]); beard = ss(.004, -.006, y - ym) * ss(-.150, -.118, y) * ss(1.45, 1.2, th) * (1 - lips) * (1 - .5 * gauss(np.hypot(x - .012, y + .092), .008)); beard *= (.72 + .28 * noise(u * 520, v * 520, 31))
        lash = (ss(1.0, .4, np.abs(r - KEY['lidup'] + .35)) * (x > ex - .012) * (x < ex + .0155) * fr) * (.95 if fe > .5 else .6) + ss(.8, .3, np.abs(r - KEY['lidlo'] - .2)) * (x > ex - .009) * (x < ex + .0145) * fr * (.35 if fe > .5 else .22)
        lum = lum * (1 - .75 * clip01(lash)); lum -= .045 * gauss(np.hypot(x - ex, (y + .0125) * 1.6), .010) * fr * (.6 + old); inlid = ((r > KEY['lidlo'] + .7) & (r < KEY['lidup'] - .7) & (np.abs(x - ex) < .0145) & fr); red = np.where(inlid, .5, red); lum = np.where(inlid, .30, lum)
        if old: lum -= .06 * ss(.45, .75, noise(u * 70, v * 70, 77)) * old * .6
        b = np.where(brow > .25, .70 + .30 * clip01(brow), np.where(scalp > .02, .35 + .25 * scalp, .30 * clip01(beard)))
        gl = .40 + .10 * gauss(np.hypot(x * .7, y - .04), .03) * fr + .16 * gauss(np.hypot(x, y + .035), .013) * fr + .18 * lips - .08 * beard + .04 * n2; gl = np.where(inlid, .8, gl)
        return lum, red, b, gl
    return paint
def head_bump(H, seed=0, old=0.):
    ex = H['eye']
    def bump(u, v, P):
        x = np.abs(P[:, 0]); y = P[:, 1]; fr = P[:, 2] > .03; m = noise(u * 560, v * 560, seed + 40) * .000045 + fbm(u * 230, v * 230, 2, seed + 41) * .00007
        mw = .0245 * H['mouth']; lipz = gauss(y + .0745, .009) * (x < mw) * fr; m += lipz * noise(P[:, 0] * 900, y * 60, 50) * .00016
        if old:
            fo = ss(.028, .040, y) * ss(.066, .056, y) * ss(.050, .030, x) * fr; m -= old * fo * .00055 * (ridge(P[:, 0] * 16, y * 125 + .5 * noise(P[:, 0] * 40, y * 10, 5), 1, 60) > .0) * ridge(P[:, 0] * 10, y * 130, 1, 60) ** 4
            a = np.arctan2(y + .001, x - ex - .010); rr = np.hypot(y + .001, x - ex - .010); m -= old * .00050 * gauss(rr - .012, .008) * (np.abs(a) < 1.0) * np.maximum(0, np.cos(a * 9 + noise(rr * 300, a * 2, 7))) ** 4 * fr # crow's feet
            m -= old * .0005 * gauss(x - .0055, .0012) * ss(.010, .016, y) * ss(.032, .024, y) * fr; m -= old * .00028 * ridge(P[:, 0] * 60, y * 200, 1, 71) ** 5 * ss(-.115, -.135, y) # frown, neck
            m -= old * .00022 * ridge((P[:, 0] + y) * 130, (P[:, 0] - y) * 45, 2, 81) ** 4 * fr
        return m
    return bump
def ear_patch(S, H=None):
    """Left ear on a polar grid. u = angle, v = 0 at the rim .. 1 at the centre."""
    def f(u, v, B=None):
        a = u * 2 * math.pi; r = 1 - v; ca = np.cos(a); sa = np.sin(a); hy = np.where(sa > 0, .031, .031); wz = np.where(ca > 0, .013, .020 - .004 * np.maximum(0, -sa)); Y = sa * hy * r * .9; Z = ca * wz * r * .92; back = ss(.55, -.35, ca)
        helix = .0062 * gauss(r - .86, .13) * (.25 + .75 * np.maximum(back, ss(0, .7, sa))) * ss(-.95, -.55, sa); anti = .0055 * gauss(r - .52, .13) * back * ss(-.9, -.3, sa); concha = -.0085 * gauss(r, .38); lobe = .0035 * gauss(np.hypot(Y + .024, Z), .010); tragus = .0045 * gauss(np.hypot(Y + .006, Z - .010), .0045)
        h = helix + anti + concha + lobe + tragus + np.where(r > .97, -.004, 0); flare = .24; x = .0692 + h + (-Z + .013) * math.sin(flare) - .003 * ca; z = -.004 + Z * math.cos(flare) - Y * .22; y = -.013 + Y * .97 + Z * .12
        return np.stack([x, y, z], 1)
    return f
def ear_paint(u, v, P, cav): return .47 + .02 * noise(u * 40, v * 30, 3), .34 + .12 * v, 0 * u, .38 + 0 * u
def eye_f(ex):
    def f(u, v, B=None):
        a = u * 2 * math.pi; p = (1 - v) * 1.45; r = EYER; bulge = .0007 * ss(.58, .30, p); return np.stack([ex + np.cos(a) * np.sin(p) * (r + bulge), np.sin(a) * np.sin(p) * (r + bulge), EYE[1] + np.cos(p) * (r + bulge)], 1)
    return f
def eye_paint(u, v, P, cav):
    p = (1 - v) * 1.45 * EYER; a = u * 2 * math.pi; ir = ss(.0062, .0057, p); pu = ss(.0026, .0021, p); s = noise(a * 9, p * 200, 3, None) * .5 + noise(a * 24, p * 300, 4) * .5
    lum = mix(.44 - .10 * ss(.008, .015, p) , (.50 + .22 * s + .18 * gauss(p - .0034, .0009)) * (1 - .55 * ss(.0050, .0061, p)), ir); lum = lum * (1 - .97 * pu); spec = ss(.0010, .0007, np.hypot(np.cos(a) * p + .0021, np.sin(a) * p - .0024)); lum = np.maximum(lum, spec); g = ir * (1 - spec); return lum, g, .12 * ss(.007, .013, p) * (1 - ir), .93 + 0 * u
FACES_M = { # shape keys, all differences from the base man
 'wide': dict(jaw=1.13, cran=(1.05, .98, 1), chinw=1.35, bone=.002), 'long': dict(jawd=.010, cran=(.96, 1.04, 1.02), jaw=.95, nose=(.95, 1.06, 1.05)), 'nose': dict(nose=(1.12, 1.10, 1.35), bump=.0035, nosedrop=.002), 'broad': dict(nose=(1.42, .97, .82), lip=1.38, mouth=1.10, bone=.002),
 'heavy': dict(fat=1.0, jaw=1.08, neck=1.14), 'gaunt': dict(cheek=-.009, bone=.004, socket=.005, fat=-.45, neck=.92), 'brow': dict(brow=.005, socket=.004, eyeh=.82, chinw=1.2), 'chin': dict(chin=.006, jawd=.003, chinw=1.15), 'weak': dict(chin=-.007, jaw=.95, lip=1.1), 'aged': dict(age=1.0, socket=.003, nosedrop=.0025, eyeh=.80, cheek=-.004), 'soft': dict(brow=-.003, eyeh=1.18, lip=1.18, jaw=.95)}
FACES_F = {'wide': dict(jaw=1.10, cran=(1.05, .98, 1), bone=.002), 'long': dict(jawd=.008, cran=(.96, 1.03, 1.02), jaw=.94), 'nose': dict(nose=(1.05, 1.08, 1.30), bump=.0025), 'broad': dict(nose=(1.36, .97, .84), lip=1.32, mouth=1.08), 'heavy': dict(fat=.95, neck=1.12), 'gaunt': dict(cheek=-.007, bone=.004, fat=-.4, neck=.93), 'chin': dict(chin=.005, chinw=1.1), 'aged': dict(age=.9, socket=.003, eyeh=.82, cheek=-.004), 'soft': dict(eyeh=1.16, lip=1.2, nose=(.92, .95, .92), jaw=.96)}
def params(fem=0., **k): H = dict(BASE); H.update(fem=fem); (H.update(eyeh=1.14, lip=1.12, mouth=.94, nose=(.80, .93, .86), chinw=.74, jawd=-.003) if fem else None); H.update(k); return H
def morph_params(H, d):
    o = dict(H)
    for k, v in d.items():
        b = BASE[k]; o[k] = tuple(a * x for a, x in zip(H[k], v)) if isinstance(b, tuple) else (H[k] * v if b == 1. else H[k] + v)
    return o
