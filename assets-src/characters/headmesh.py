from headform import *
XF = [0, .30, .62, .95, 1.30, 1.72, 2.2, 2.7, 3.2, 3.7, 4.2, 4.7]; THF = [math.atan2(x, 9.0) for x in XF] + [math.radians(a) for a in (32, 37, 42.5, 48.5, 55, 62, 69, 76, 82, 87, 92, 97, 102, 108, 115, 123, 129, 135.5, 142, 148.5, 155, 161.5, 168, 174, 180)]
HALF = len(THF) - 1; NC = 2 * HALF; THETA = np.array(THF + [2 * math.pi - t for t in THF[-2:0:-1]])
# rows: front height z, back height z, axis forward, slope of the ray at the front and back (degrees)
RK = [(-20.5, -19.0, -2.6, 0, 0), (-18.6, -17, -2.4, 0, 0), (-17, -15.2, -2.2, 0, 0), (-15.6, -13.6, -2, 0, 0), (-14.4, -12.1, -1.2, 0, 0), (-13.3, -10.9, .4, -14, 0), (-11.6, -9.7, 2.6, -48, 0), (-10.7, -8.6, 3.4, -44, 0), (-10.6, -7.6, 3.5, -31, 0), (-10.6, -6.7, 3.4, -21, 0), (-10.75, -6.05, 3.0, -11, 0)]
ZF = [-10.95, -10.45, -9.95, -9.5, -9.1, -8.65, -8.2, -7.75, -7.3, -6.85, -6.4, -5.95, -5.5, -5.1, -4.9, -4.72, -4.5, -4.28, -4.06, -3.8, -3.5, -3.05, -2.55, -2.05, -1.6, -1.2, -.8, -.4, 0, .4, .8, 1.2, 1.62, 2.1, 2.65, 3.3, 4.1, 5.0]
RK += [(z, mix(-5.5, 5.2, (i / (len(ZF) - 1))), mix(1.8, 0, min(1, i / 8)), 0, 0) for i, z in enumerate(ZF)]
RK += [(5.1, 5.3, 0, 8, 6), (5.0, 5.2, 0, 20, 16), (4.8, 5.0, -.3, 33, 27), (4.6, 4.8, -.6, 45, 38)]
RK = A(RK); NR = len(RK); ROW = lambda z: 11 + ZF.index(z)
EYE_B = (4, 11, ROW(-1.2), ROW(1.62)); MOUTH_B = (-8, 8, ROW(-9.5), ROW(-5.1)); EAR_B = (20, 26, ROW(-4.72), ROW(1.2)) # columns i0..i1, rows j0..j1
KE, KM, KA = 9, 11, 13
class HeadTopo:
    def __init__(s):
        t = Topo(); ids = t.add(NC * NR, 'g').reshape(NR, NC); L = HALF * 2
        eL = EYE_B; eR = (L - EYE_B[1], L - EYE_B[0], *EYE_B[2:]); aL = EAR_B; aR = (L - EAR_B[1], L - EAR_B[0], *EAR_B[2:]); mo = (L + MOUTH_B[0], L + MOUTH_B[1], *MOUTH_B[2:]); s.blocks = dict(eye_l=eL, eye_r=eR, ear_l=aL, ear_r=aR, mouth=mo)
        hit = lambda i, j: any(b[2] <= j < b[3] and any(b[0] <= c < b[1] for c in (i, i + NC)) for b in s.blocks.values())
        t.grid(ids, True, hit); s.ids = ids; s.ring = {k: t.rings(block_loop(ids, *b), KE if 'eye' in k else KM if k == 'mouth' else KA) for k, b in s.blocks.items()}
        t2 = [t.cap(s.ring[k][-1][np.r_[0:len(s.ring[k][-1])]]) if len(s.ring[k][-1]) % 4 == 0 else None for k in ('ear_l', 'ear_r')]; s.earcap = t2
        # crown: the loop starts at the front right so that the square lines up with the head
        r = ids[-1]; k = NC // 4; s.crown = t.cap(np.roll(r, k // 2)) if NC % 4 == 0 else None
        s.F, s.used, s.map = compact(t.F, t.n); s.n = len(s.used); m = s.map; s.ids = m[ids]; s.ring = {k: m[v] for k, v in s.ring.items()}; s.crown = m[s.crown]; s.earcap = [m[c] for c in t2]
_T = None
def topo():
    global _T
    if _T is None: _T = HeadTopo()
    return _T
def loop_t(n, m):
    """position along a block loop, 0..1, starting where the loop crosses the middle of the right side (person's left)"""
    return None
def eye_rings(H, sdf, outer):
    """left eye. outer (n,3): ring 0 on the face. Returns rings 1..KE; the last one is tucked behind the lid."""
    n = len(outer); fe = H['fem']; R = H['eye_r']; C = A(H['eye_x'], H['eye_f'], 0.); W = 1.46 * H['fis_w']; up = (.375 + .06 * fe) * H['fis_h']; lo = (-.53) * (.6 + .4 * H['fis_h']); ti = H['tilt'] + .07 * fe
    i0, i1, j0, j1 = EYE_B; a, b = i1 - i0, j1 - j0; k = np.arange(n) # angle: bottom row first
    ang = np.empty(n)
    # corners of the eye sit half way up the sides: lateral at k=a+b/2, medial at k=2a+3b/2
    kl, km = a + 3, 2 * a + b + 4; hl = (kl - (km - n)); hu = km - kl
    s = np.where((k > kl) & (k < km), 1 - (k - kl) / hu, 0.); lowr = ~((k > kl) & (k < km)); kk = np.where(k >= km, k - n, k); s = np.where(lowr, (kk - (km - n)) / hl, s) # 0 medial .. 1 lateral
    s = .5 - .5 * np.cos(np.pi * (.12 + .76 * s)) ; s = (s - s.min()) / (s.max() - s.min()); dx = mix(-W * 1.02, W * .98, s); u = np.abs(2 * s - 1); arch = np.where(lowr, lo * (1 - np.abs(2 * s - 1.12).clip(0, 1) ** 2.3), up * (1 - np.abs(2 * s - .94).clip(0, 1) ** 2.2)); arch = np.where((s < .001) | (s > .999), 0, arch)
    line = ti * (dx / W) - .06; sgn = np.where(lowr, -1., 1.); amp = (1 - u ** 2.6)
    def on(rad, X, Z):
        """smooth union of the eyeball shell and the skin sheet that spans the corners"""
        r2 = rad * rad - X * X - Z * Z; sh = np.sqrt(np.maximum(r2, 0)); pl = .32 - .10 * (X / W) - .42 * np.maximum(X / W, 0) ** 2 + .28 * np.maximum(-X / W, 0) ** 2 + (rad - R) * .75; return C[1] + (-smin(-sh, -pl, .35))
    M = np.stack([dx, line + arch], 1); out = []
    def ring(dz, rad, dn=0, wide=0.): # dz upward from the margin for the upper lid (mirrored for the lower)
        X = M[:, 0] * (1 + wide * u ** 3); Z = M[:, 1] + sgn * dz; return np.stack([C[0] + X, on(rad, X, Z) + dn, C[2] + Z], 1)
    cr = np.where(lowr, .30, .40 + .06 * fe - .16 * H['hood']) * (.35 + .65 * amp) # distance to the crease
    ca = np.clip(amp, .0, 1)
    out.append(ring(.02, R + .03, -.02)) # inner edge
    out.append(ring(.0, R + .035)); out.append(ring(.015, R + .15 + .02 * lowr, 0, .01)); out.append(ring(.07 * (.5 + .5 * ca), R + .185, 0, .035)); out.append(ring(cr * .62, R + .20, 0, .09)); out.append(ring(cr, R + np.where(lowr, .20, .16), -.05 * ca * ~lowr - .02 * lowr, .13)) # crease
    inner = out[0].copy(); C2 = C; v = nrm(inner - C2); inner = C2 + v * (R - .06); inner += (np.stack([dx * .0, 0 * dx - .15, sgn * .26 * ca], 1)); inner = np.where((np.linalg.norm(inner - C2, axis=1) > R - .05)[:, None], C2 + nrm(inner - C2) * (R - .05), inner)
    fold = ring(cr + .07, R + np.where(lowr, .24, .27), -.01 + .03 * ~lowr, .17); hd = H['hood'] + .35 * H['age']; fold[:, 2] -= np.where(lowr, 0, (.10 + .22 * hd) * ca * (1 + .5 * hd * ss(.5, .9, s)))
    fold[:, 1] += np.where(lowr, 0, .05 * ca * (1 + hd))
    rs = [fold]
    q = outer
    mid1 = fold * .55 + q * .45; mid1 = project(sdf, mid1, 5); wsp = np.where(lowr, .5, .35); mid1[:, 1] = mix(mid1[:, 1], fold[:, 1] * .5 + mid1[:, 1] * .5, .5)
    rs = [mid1, fold] + out[::-1] + [inner]
    if H['epi']: # skin fold over the inner corner
        for r in rs[:4]: g = ga(s, .16) * H['epi']; r[:, 0] += .0 * g; r[:, 1] += .10 * g; r[:, 2] -= .10 * g * ~lowr
    return np.array(rs), dict(s=s, lower=lowr, C=C, margin=out[2], amp=amp)
def mouth_rings(H, sdf, outer):
    n = len(outer); i0, i1, j0, j1 = MOUTH_B; a, b = i1 - i0, j1 - j0; k = np.arange(n); kl, km = a + b / 2, 2 * a + b * 1.5; kk = np.where(k >= km, k - n, k); upper = (k > kl) & (k < km)
    s = np.where(upper, 1 - 2 * (k - kl) / (km - kl), 2 * (kk - (km - n)) / (kl - km + n) - 1); fe = H['fem']; s = np.sign(s) * np.abs(s) ** .92; W = 2.62 * H['mouth_w'] * (1 - .05 * fe); x = W * s; e = np.clip(1 - np.abs(s), 0, 1)
    zc = -7.28 - H['phil'] * .5; mf = H['mouth_f']; bow = .055 * ga(np.abs(x) - .62, .5) - .06 * ga(x, .35); z0 = zc - .09 * ga(np.abs(s) - .55, .35) + .05 * ga(s, .25) - .02 * np.abs(s) ** 2
    f0 = 9.92 + mf - .235 * (x / 1.) ** 2 * (1 - .02 * np.abs(x)) # the arch of the teeth
    hu = (.66 + .05 * fe) * H['lip_u']; hl = (.84 + .05 * fe) * H['lip_l']; prof = np.where(upper, (1 - np.abs(s) ** 1.75) ** .85, (1 - np.abs(s) ** 2.1) ** .95); prof = np.maximum(prof, 0)
    hgt = np.where(upper, hu * prof * (1 + .10 * ga(np.abs(x) - .55, .35) - .10 * ga(x, .25)), -hl * prof); full = np.where(upper, H['lip_u'], H['lip_l']) ** .6
    def r(t, out, extra=0): return np.stack([x * (1 + extra * np.abs(s) ** 6), f0 + out * full * (.15 + .85 * prof), z0 + hgt * t], 1)
    sg = np.where(upper, 1., -1.)
    tub = np.where(upper, .10 * ga(x, .40) - .02, .05 * ga(np.abs(x) - .65, .5))
    R3 = r(1.0, np.where(upper, .40, .20), .012); R3[:, 1] = mix(R3[:, 1], project(sdf, R3, 6)[:, 1] + .06, .35 * (1 - e ** 2))
    roll = r(1.0, 0); roll[:, 2] += sg * .10 * (.3 + .7 * prof); roll[:, 0] *= 1.03; pj = project(sdf, roll, 6); roll[:, 1] = R3[:, 1] * .75 + pj[:, 1] * .25 + np.where(upper, -.03, -.09)
    R2 = r(.62, np.where(upper, .50, .44) + tub * .7); R1 = r(.30, np.where(upper, .48, .50) + tub); R0 = r(.08, np.where(upper, .30, .32) + tub * .6); 
    con = r(0., .10); con[:, 2] -= sg * .004; back = con.copy(); back[:, 1] -= .35; back[:, 0] *= .985; back[:, 2] += sg * .10 * e
    inn = con.copy(); inn[:, 1] -= .75; inn[:, 0] *= .97; inn[:, 2] += sg * .9 * e ** .5; deep = inn.copy(); deep[:, 1] = f0 - 1.6; deep[:, 0] *= .98; deep[:, 2] = z0 + sg * 1.7 * e ** .4
    bag = deep.copy(); bag[:, 1] = 4.6 + e; bag[:, 0] *= .9; bag[:, 2] = zc + sg * 1.5 * e ** .4; end = bag.copy(); end[:, 1] = 2.0 + e; end[:, 0] *= .6; end[:, 2] = zc - .5 + sg * .7 * e ** .4
    return np.array([roll, R3, R2, R1, R0, con, back, inn, deep, bag, end]), dict(s=s, upper=upper, W=W, zc=zc)
def ear_rings(H, sdf, outer):
    """left ear: the skin runs from the head, up the back of the ear, over the rim and down into the bowl"""
    n = len(outer); i0, i1, j0, j1 = EAR_B; sc = .94 * H['ear'] * (1 - .06 * H['fem']); c0 = A(0, -.55, -1.35); d = outer - c0; o = np.arctan2(d[:, 2] / 3.2, -d[:, 1] / 1.6)
    def P(*kv, at=None): x = ps if at is None else at; return CubicSpline(np.radians([v[0] for v in kv] + [kv[0][0] + 360]), [v[1] for v in kv] + [kv[0][1]], bc_type='periodic')((x - math.radians(kv[0][0])) % (2 * math.pi) + math.radians(kv[0][0]))
    # psi: 0 = towards the back, 90 = up, 180 = front, -90 = down. Outline of the rim (b = towards the back, h = up)
    out_ = ((-110, 2.86), (-90, 3.0), (-70, 2.86), (-45, 2.42), (-20, 2.12), (5, 2.08), (30, 2.38), (60, 2.92), (90, 3.18), (120, 2.75), (150, 1.75), (180, 1.22), (205, 1.34), (228, 2.15))
    a_ = np.linspace(0, 2 * math.pi, 721); r_ = P(*out_, at=a_); e_ = np.stack([np.cos(a_) * r_, np.sin(a_) * r_], 1); l_ = np.r_[0, np.cumsum(np.linalg.norm(np.diff(e_, axis=0), axis=1))]; l_ /= l_[-1]
    o_ = np.unwrap(o); o_ = o_ if o_[-1] > o_[0] else -o_; sgn = 1 if np.unwrap(o)[-1] > np.unwrap(o)[0] else -1; tt = np.interp(np.unwrap(o) % (2 * math.pi), a_, l_); u_ = sgn * np.arange(n) / n; off = np.angle(np.mean(np.exp(2j * np.pi * (tt - u_)))) / (2 * np.pi); ps = np.interp((u_ + off) % 1, l_, a_); ps = np.where(ps > math.radians(250), ps - 2 * math.pi, ps)
    rr = P(*out_) * sc
    free = np.clip(P((-90, .75), (-60, .95), (-30, 1), (0, 1), (30, 1), (60, 1), (90, 1.), (120, .75), (150, .30), (180, .10), (210, .10), (240, .40)), 0, 1.05)
    B = np.cos(ps) * rr; Hh = np.sin(ps) * rr; lob = ga(((ps + math.pi) % (2 * math.pi) - math.pi) + math.radians(85), .55)
    tilt = math.radians(14); fl = math.radians(24) + H['ear_out']
    def place(b, h, out):
        """ear plane: b back, h up, out along the ear's own normal"""
        bb = b * math.cos(tilt) - h * math.sin(tilt) * -1 * .0 + h * math.sin(tilt); hh = h * math.cos(tilt) - b * math.sin(tilt); y = -.35 - bb * math.cos(fl) + out * math.sin(fl) * .4; z = -1.35 + hh; x = 7.02 * H['cran_w'] ** .5 + (bb + .75) * math.sin(fl) + out * math.cos(fl) + .10 * np.maximum(hh, 0) - .10 * np.maximum(-hh, 0); return np.stack([x, y, z], -1)
    def head(b, h, lift=0): p = place(b, h, 0); p[:, 0] = 9; o_ = p.copy(); o_[:, 0] = 2; q = trace(sdf, o_, np.tile(A(1, 0, 0), (n, 1)), 8.); q[:, 0] += lift; return q
    f = free[:, None]
    root = head(B * .60, Hh * .66); r0 = head(B * mix(.98, .70, free), Hh * mix(.98, .74, free), .02)
    bk1 = mix(head(B * .97, Hh * .97, .06), place(B * .74, Hh * .78, -.28), f); bk2 = mix(head(B * .93, Hh * .93, .10), place(B * .93, Hh * .94, -.12), f)
    he = np.clip(P((-90, -.3), (-60, 0), (-30, .7), (0, 1), (30, 1.05), (60, 1.15), (90, 1.2), (120, 1.2), (150, .85), (180, .45), (210, .4), (240, -.1)), -.3, 2) # helix roll
    rim = mix(head(B * .90, Hh * .90, .16 + .22 * np.exp(-((ps % (2 * math.pi)) - math.radians(195)) ** 2 / .08)), place(B * 1.0, Hh * 1.0, .10), f); r1 = mix(head(B * .84, Hh * .84, .22), place(B * .985, Hh * .985, .10 + .22 * he), f)
    r2 = mix(head(B * .78, Hh * .80, .16), place(B * .90, Hh * .91, .12 + .24 * he + .07 * lob), f); sca = mix(head(B * .74, Hh * .76, .06), place(B * .845, Hh * .86, -.04 - .04 * he + .22 * lob), f)
    an = np.clip(P((-90, .0), (-60, .45), (-30, .95), (0, 1), (30, .9), (60, .75), (90, .55), (120, .25), (150, 0), (180, .1), (210, .55), (240, .30)), 0, 1.2)
    tr = np.exp(-((ps % (2 * math.pi)) - math.radians(196)) ** 2 / .07); ant = place(B * .71, Hh * .74, .08 + .36 * an + .12 * lob); ant2 = place(B * (.61 - .25 * tr), Hh * .61, .06 + .34 * an + .30 * tr); wall = place(B * (.53 - .30 * tr), Hh * .52 - .05, -.24 + .02 * an + .18 * tr); bowl = place(B * .38 + .02, Hh * .37 - .1, -.62 + 0 * an); can = place(B * .16 - .35, Hh * .15 - .15, -.85 + 0 * an)
    fr = 1 - np.clip(free * 1.4, 0, 1)
    R = [r0, bk1, bk2, rim, r1, r2, sca, ant, ant2, wall, bowl, can]; mid = .55 * outer + .45 * r0; mid = project(sdf, mid, 6); return np.array([mid] + R), dict(psi=ps)
def mirror_loop(n, a, b): # index map from a left block loop to the mirrored right one
    k = np.arange(n); return (a - k) % n
def build(H, sub=1, relaxit=30, detail=True):
    """returns dict(P, F, tags...) of the finished head"""
    T = topo(); sdf0 = head_sdf(H); P = np.zeros((T.n, 3)); th = THETA; ids = T.ids; w = .5 + .5 * np.cos(th)
    O = np.zeros((NR, NC, 3)); D = O.copy(); fr = ss(0, 1, np.clip((np.cos(th) + .55) / 1.45, 0, 1))
    for j, (zf, zb, ax, ef, eb) in enumerate(RK):
        e = np.radians(mix(eb, ef, fr)); O[j] = np.stack([0 * th, np.full(NC, ax), mix(zb, zf, fr)], 1); D[j] = np.stack([np.sin(th) * np.cos(e), np.cos(th) * np.cos(e), np.sin(e)], 1)
    G = trace(sdf0, O.reshape(-1, 3), D.reshape(-1, 3), 16.); m = ids.ravel() >= 0; P[ids.ravel()[m]] = G[m]
    xs = 9.0 * np.tan(np.where(np.cos(th) > .5, th, 0)); xs = np.where(np.cos(th) > .5, xs, 9); nw, nl, npr, _, _, nup, _ = nose_pts(H); wn = ss(1.95, 1.35, np.abs(xs) / nw)
    for z_, e_ in ((-5.1, -112), (-4.9, -92), (-4.72, -72), (-4.5, -52), (-4.28, -32), (-4.06, -14), (-3.8, 2)):
        j = ROW(z_); c_ = np.where(wn > 0)[0]; e_ = math.radians(e_); O_ = np.stack([xs[c_] * .96, np.full(len(c_), 10.55 + npr * .5) - .25 * np.abs(xs[c_]), np.full(len(c_), -4.15 - nl + nup * .5)], 1); D_ = np.tile(A(0, math.cos(e_), math.sin(e_)), (len(c_), 1)); q_ = trace(sdf0, O_, D_, 3.5); v = ids[j, c_]; g_ = v >= 0; P[v[g_]] = mix(P[v[g_]], q_[g_], wn[c_][g_][:, None] * (.75 if z_ < -5 else 1))
    k = len(T.crown) - 1; g = np.linspace(-1, 1, k + 1); u, v = np.meshgrid(g, g); rad = np.maximum(np.abs(u), np.abs(v)); an = np.arctan2(v, u); ln = np.hypot(u, v) + 1e-9; dv = np.stack([u, v], -1) / ln[..., None] * rad[..., None]
    # square to disc: rows of the crown run from front (v=-1) ... orientation taken from the boundary itself
    bd = P[T.crown]; cc = A(0, -1.2, 4.6); ring = np.concatenate([T.crown[0, :-1], T.crown[:-1, -1], T.crown[-1, :0:-1], T.crown[:0:-1, 0]]); rp = P[ring] - cc; el0 = np.arctan2(rp[:, 2], np.hypot(rp[:, 0], rp[:, 1])); az = np.unwrap(np.arctan2(rp[:, 0], rp[:, 1])); 
    ku = np.concatenate([np.stack([g[:-1], -np.ones(k)], 1), np.stack([np.ones(k), g[:-1]], 1), np.stack([g[:0:-1], np.ones(k)], 1), np.stack([-np.ones(k), g[:0:-1]], 1)]); ka = np.unwrap(np.arctan2(ku[:, 1], ku[:, 0])); q = an.ravel(); q = (q - ka[0]) % (2 * np.pi) + ka[0]
    azz = np.interp(q, np.r_[ka, ka[0] + 2 * np.pi], np.r_[az, az[0] + np.sign(az[-1] - az[0]) * 2 * np.pi]); e0 = np.interp(q, np.r_[ka, ka[0] + 2 * np.pi], np.r_[el0, el0[0]]); el = np.pi / 2 - (np.pi / 2 - e0) * rad.ravel(); d = np.stack([np.sin(azz) * np.cos(el), np.cos(azz) * np.cos(el), np.sin(el)], 1); cp = trace(sdf0, np.tile(cc, (len(d), 1)), d, 14.); ci = T.crown.copy(); inn = np.zeros(ci.shape, bool); inn[1:-1, 1:-1] = True; P[ci[inn]] = cp.reshape(k + 1, k + 1, 3)[inn]
    info = {}; mir = A(-1, 1, 1)
    # let the grid settle on the surface first
    fx = np.ones(T.n); ringv = np.concatenate([T.ring[b][1:].ravel() for b in T.ring] + [c.ravel() for c in T.earcap]); fx[ringv] = 0; fx[ids[0]] = 0
    P[ringv] = 0; W, _ = laplace(T.F, T.n); fz = fx.copy(); fz[np.concatenate([T.ring[b][0] for b in T.ring])] = 0; P = relax(P, T.F, sdf0, fz, 6, .4, W)
    for nm, fn in (('eye', eye_rings), ('ear', ear_rings)):
        r = T.ring[nm + '_l']; q, info[nm] = fn(H, sdf0, P[r[0]]); P[r[1:]] = q; n = r.shape[1]; b = T.blocks[nm + '_l']; a = b[1] - b[0]; mp = mirror_loop(n, a, b[3] - b[2]); r2 = T.ring[nm + '_r']; P[r2[1:]] = q[:, mp] * mir
    r = T.ring['mouth']; q, info['mouth'] = mouth_rings(H, sdf0, P[r[0]]); P[r[1:]] = q
    for c, sd in zip(T.earcap, (1, -1)):
        kk = len(c) - 1; g2 = np.linspace(0, 1, kk + 1)[:, None]; B = P[c]
        for a_ in range(1, kk):
            for b_ in range(1, kk): s_, t_ = b_ / kk, a_ / kk; P[c[a_, b_]] = .5 * (B[a_, 0] * (1 - s_) + B[a_, -1] * s_ + B[0, b_] * (1 - t_) + B[-1, b_] * t_)
    # fair the seams between features and face
    fz = np.zeros(T.n); fz[ids[ids >= 0]] = 1; fz[ids[0]] = 0; fz[T.crown.ravel()] = 1
    for b in ('eye_l', 'eye_r', 'mouth', 'ear_l', 'ear_r'): fz[T.ring[b][0]] = 1; fz[T.ring[b][1]] = 1. if 'ear' in b else .7
    P = relax(P, T.F, sdf0, fz, relaxit, .5, W); P = (P + 0)
    ux = np.abs(P[:, 0]); nz = ss(2.6, 1.7, ux) * ss(-5.6, -5.1, P[:, 2]) * ss(-1.6, -2.6, P[:, 2]) * ss(8.6, 9.3, P[:, 1]) * (fz >= 1); ch = ss(-9.8, -10.6, P[:, 2]) * ss(-15.5, -14, P[:, 2]) * ss(-1, 2, P[:, 1]) * (fz >= 1); P = relax_len(P, T.F, sdf0, np.maximum(nz, ch), 40, 1.5)
    F = T.F; reg = np.zeros(T.n); reg[fz > 0] = 1; lip = np.zeros(T.n); lip[T.ring['mouth'][2:7]] = 1; lip[T.ring['mouth'][7:]] = 2; Ss = sp.identity(T.n).tocsr()
    for _ in range(sub): F, S = catmull(F, len(P)); P = S @ P; reg = S @ reg; lip = S @ lip; Ss = S @ Ss
    k = reg > .995; Q = project(sdf0, P[k], 4); P[k] = Q; ux = np.abs(P[:, 0]); nz = ss(2.4, 1.5, ux) * ss(-5.5, -5.0, P[:, 2]) * ss(-2., -3., P[:, 2]) * ss(9.2, 9.8, P[:, 1]) * k; P = relax_len(P, F, sdf0, nz, 40, 1.5)
    return dict(P=P, F=F, S=Ss, H=H, sdf=sdf0, info=info, reg=reg, T=T, lip=lip)
def nostrils(M):
    """opens the nostrils: pushes the skin up inside the wing"""
    H = M['H']; w, L, pr, b, br, up, bw = nose_pts(H); P = M['P']; q = P.copy(); q[:, 0] = np.abs(q[:, 0]); c = A(.60 * w, 10.82 + pr * .55, -4.95 - L + up * .3); ax = nrm(A(.16, 1, .0)); d = (q - c) / A(.30 * w, .52, .42); d[:, 0] -= (q[:, 1] - c[1]) * -.25; e = np.linalg.norm(d, axis=1); N = normals(P, M['F']); m = ss(1.18, .45, e) * (M['reg'] > .5) * ss(.35, -.25, N[:, 2]) * ss(.9, .25, N[:, 1])
    L, _ = laplace(M['F'], len(P)); f = m[:, None] * np.stack([-np.sign(P[:, 0]) * .12, 0 * m - .15, 0 * m + .85], 1)
    for _ in range(3): f = f * .4 + (L @ f) * .6
    P = P + f; M['P'] = P; M['nostril'] = m; return M

def uneven(P, seed, amp=.075):
    """nobody is symmetric: a slow warp, the same for skin, eyes, teeth and hair"""
    Q = np.asarray(P, 'f8') * .16 + seed * 13.7; return np.asarray(P) + np.stack([noise3(Q, seed), noise3(Q, seed + 1), noise3(Q, seed + 2)], -1) * amp * 1.6 * (1 - .8 * ss(-11, -18, np.asarray(P)[..., 2]))[..., None]
