"""Dresses a person: skin of hands, neck and legs, teeth, clothes in layers, hat; hides what nobody can see; gives everything weights and expressions."""
from people import *; import hair, garments as gm, shoes as sh, hats, fabric, rig; from cloth import *
U_ = 'expression/units/caucasian/'
def _u(**k): return {U_ + a.replace('_', '-'): w for a, w in k.items()}
def _both(n, w): a, b = n.split('*'); return {f'{U_}{a}{s}{b}': w for s in ('left', 'right')}
MORPHS = dict(blink=_both('eye-*-closure', 1), smile={**_u(mouth_corner_puller=.85, mouth_elevation=.12), **_both('eye-*-slit', .25)}, frown={**_u(mouth_depression=.8), **_both('eyebrows-*-inner-up', .25)}, brow_up=_both('eyebrows-*-up', .9), brow_down={**_both('eyebrows-*-down', 1), **_u(nose_compression=.3)}, eyes_wide=_both('eye-*-opened-up', .9), jaw_open=_u(mouth_open=1, mouth_corner_puller=.14, mouth_elevation=.08), lips_round=_u(mouth_pursing=.7, mouth_protusion=.4), lips_wide=_u(mouth_retraction=.8, mouth_part_later=.4),
    vis_aa=_u(mouth_open=.62, mouth_corner_puller=.16, mouth_elevation=.14), vis_ee=_u(mouth_retraction=.6, mouth_part_later=.55, mouth_open=.10), vis_oh=_u(mouth_open=.38, mouth_pursing=.45, mouth_protusion=.25), vis_oo=_u(mouth_pursing=.95, mouth_protusion=.5, mouth_open=.08), vis_fv=_u(mouth_compression=.35, mouth_part_later=.25), vis_mbp=_u(mouth_compression=.6), vis_l=_u(mouth_open=.25, mouth_part_later=.3), vis_ch=_u(mouth_eversion=.6, mouth_protusion=.4, mouth_open=.10))
def delta(p, n): d = sum(base.target(t) * w for t, w in MORPHS[n].items()) * p.k; return np.stack([d[:, 0], -d[:, 2], d[:, 1]], 1)
@once
def flesh():
    """the skin below the head: quads, layout in cm (hands largest), what each texel is"""
    f, u, l = islands(); ps = []; T = base.base()[1]; p = base.person(dict(NEUTRAL), {}, 1.75); tot = np.zeros(len(p.co)); nail = np.zeros(len(p.co)); knu = np.zeros(len(p.co))
    for s in 'lr':
        for q in ['thumb3_' + s] + [f'finger{i}_3_{s}' for i in (1, 2, 3, 4)]:
            _, h, t = p.bones[q]; d = nrm(t - h); w = p.weights[q]; sg = 1 if s == 'l' else -1; bk = nrm(A(.6 * sg, 0, .8) if q[0] == 'f' else A(.2 * sg, -.85, .5)); bk = nrm(bk - d * (bk @ d)); sd = np.cross(d, bk); L = ((p.co[w > .5] - h) @ d).max(); v = p.co - h; a = (v @ d - L + .0068) / .0066; b = (v @ sd) / (.0056 if q[0] == 'f' else .0070); nail = np.maximum(nail, ss(1.12, .80, np.hypot(a, b)) * ss(.0010, .0030, v @ bk) * (w > .5))
    for n, (par, h, t) in p.bones.items():
        if n[:4] in ('fing', 'thum'): knu = np.maximum(knu, ga(np.linalg.norm(p.co - h, axis=1), .011))
    for isl, k in ((4, 1.7), (7, 1.7), (2, .62), (5, .5), (8, .5)): m = l == isl; ps.append(Bag(P=p.co, F=f[m], uv=T[u[m]] * 200 * k, name=str(isl)))
    side = pack(ps); F = np.concatenate([q.F for q in ps]); uv = np.concatenate([q.uvn for q in ps]); ix = np.concatenate([np.where(l == i)[0] for i in (4, 7, 2, 5, 8)]); return Bag(F=F, uv=uv, isl=l[ix], P=p.co, N=vnormals(p.co, f), nail=nail, knu=knu, side=side, bone=p.bones)
def paint_flesh(L0_, size=1024, dirt=0.):
    """hands, neck, arms, legs in the same skin as the face"""
    S = flesh(); L = dict(L0); L.update(L0_); c = head().eyec; hw = np.zeros(len(S.P)); W = _w0(); nm = rig.names(); hand = sum(W[:, nm.index(n)] for n in nm if n[:4] in ('hand', 'fing', 'thum')); fore = sum(W[:, nm.index(n)] for n in nm if n[:9] == 'lower_arm'); at = np.concatenate([to_cm(S.P), S.N * A(1, -1, 1), np.stack([S.nail, S.knu, hand, fore], 1)], 1)[S.F]; o, cov = texels(S.F, S.uv, at, size); i = distance_transform_edt(~cov, return_distances=False, return_indices=True); o = o[i[0], i[1]]; P, N = o[..., :3], nrm(o[..., 3:6]); nail, knu, hand, fore = (o[..., k] for k in (6, 7, 8, 9)); z = P[..., 2]; y = P[..., 1]; s = int(L['seed']); Q = (P + s * 17.3).astype('f4'); mel = TONE[L['tone']] if isinstance(L['tone'], str) else L['tone']; dk = min(1, mel / 2.2); ag = L['age']; n1 = fbm(Q * .55, 4, s); n2 = fbm(Q * 2.2, 3, s + 9); n3 = noise3(Q * 9, s + 3)
    back = ss(-.2, .5, N[..., 2] * .6 + np.abs(N[..., 0]) * .8) ; palm = hand * (1 - back); exposed = np.clip(hand * back + fore * .7 * back + ss(-22, -13, z) * (y > 2) * (np.abs(P[..., 0]) < 9), 0, 1); m = mel * (1 + .07 * n1 + .05 * n2 + .03 * n3) * (1 - .55 * palm * dk) + L['sun'] * .30 * exposed * (1 + .3 * n2); h = L['hem'] * (.31 + .06 * n1 + .08 * n2 + .07 * n3 + .38 * knu * hand + .16 * hand + .22 * palm + .20 * L['sun'] * ss(-11.5, -14, z) * ss(-24, -15, z) * (y > 4)) * (1 - .45 * dk)
    v = np.abs(noise3(Q * A(.9, .9, .5) + .4 * n1[..., None], s + 60)); vein = ss(.07, .0, v) * back * (hand + fore * .6); m = m + .04 * vein
    if ag > .5: g1, g2, gid = worley(Q * 1.4, s + 12); m = m + (ag - .5) * 1.0 * ss(.36, .2, g1 / (.4 + gid)) * (gid > .6) * hand * back
    fk1, _, fid = worley(Q * 2.7, s + 11); m = m + L['freckle'] * .9 * ss(.30, .12, fk1 / (.35 + .8 * fid)) * (fid > .4) * exposed; C = A(.700, .565, .455) * np.exp(-m[..., None] * mix(A(.51, .80, 1.07), A(.60, .79, .93), dk) - h[..., None] * A(.10, .70, .56) * .92); C = mix(C, C * A(.80, .92, 1.0), (vein * .5 * (1 - dk))[..., None]); C = mix(C, C * A(1.18, .98, .95) + A(.03, .015, .015), (nail * .8)[..., None])
    d1, d2, _ = worley(Q * 6., s + 5); e1, e2, _ = worley(Q * 14., s + 6); hg = -.006 * ss(.14, .0, d2 - d1) * back * (.5 + ag) - .006 * ss(.12, 0, e2 - e1) + .005 * n3 + .010 * vein * (.4 + ag) - .014 * knu * hand * back * ss(.25, .0, np.abs(noise3(Q * A(3.4, 3.4, 3.4), s + 71))) + .006 * n2 * ag; hg = hg * (1 - ss(.2, .7, nail)) + .02 * ss(.35, .7, nail)
    if dirt: q = np.clip(ss(-.1, .5, fbm(Q * .8, 4, s + 51)) * .7 + .8 * ss(.10, .0, d2 - d1) * hand + .9 * hand * ss(.9, .3, np.abs(nail - .35) * 3), 0, 1) * dirt * np.clip(hand + .4 * fore, 0, 1); C = mix(C, A(.085, .06, .042), (q * .75)[..., None])
    nr = relief(P, N, hg.astype('f4'), cov); return dict(name='skin_body', rgb=np.clip(C, .002, .95).astype('f4'), nrm=nr, rough=np.clip(.50 + .05 * n2 + .05 * n3 - .22 * nail, .2, .9).astype('f4'), spec=.42)
@once
def _w0(): return rig.weights(base.person(dict(NEUTRAL), {}, 1.75))
def teeth(p, L, i):
    """fourteen above, fourteen below, gums and tongue, along the base's own arch"""
    o = []; r = np.random.default_rng(int(L['seed']) + 77); col = mix(A(.62, .56, .46), A(.50, .40, .25), np.clip(L['age'] * .8 + r.uniform(-.1, .2), 0, 1)); gone = set(r.integers(0, 28, int(max(0, L['age'] - .45) * 8)))
    for up, g, b in ((1, 'helper-upper-teeth', 'head'), (-1, 'helper-lower-teeth', 'jaw')):
        q = p.co[np.unique(p.G[g][0])]; lo, hi = q.min(0), q.max(0); y0 = lo[1] + .0015; w = (hi[0] - lo[0]) * .43; dp = (hi[1] - lo[1]) * .80; zc = (lo[2] + hi[2]) / 2; f = q[q[:, 1] < lo[1] + .004]; edge = (f[:, 2].min() - .0042 if up > 0 else f[:, 2].max() - .0038) * 1.; a = np.linspace(-1.25, 1.25, 400); C = np.stack([w * np.sin(a) / np.sin(1.25), y0 + dp * (1 - np.cos(a)) / (1 - np.cos(1.25)), 0 * a], 1); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(C, axis=0), axis=1))]; ws = np.array([8.6, 6.8, 7.8, 7., 6.8, 9.5, 9.] if up > 0 else [5.4, 6., 6.9, 7., 7., 10.5, 10.]); ws = ws / ws.sum() * s[-1] / 2 * .97; at = lambda d: np.stack([np.interp(s[-1] / 2 + d, s, C[:, k]) for k in range(3)]); P, F, n = [], [], 0; h = .0098 if up > 0 else .0088
        for sd in (1, -1):
            x = 0
            for k, wd in enumerate(ws):
                c = at(sd * (x + wd / 2)); t = nrm(at(sd * (x + wd / 2) + .001) - c); x += wd
                if (0 if up > 0 else 14) + (k + 7 * (sd < 0)) in gone and k > 1: continue
                nn = A(t[1], -t[0], 0); nn = nn if nn @ (c - A(0, y0 + dp, 0)) > 0 else -nn; uu, vv = np.meshgrid(np.linspace(-1, 1, 6), np.linspace(0, 1, 5)); deep = .0030 if k < 3 else .0046 # only the front, a little rounded, shoulder to shoulder with its neighbours; nothing for the thinning to turn into pegs
                pt = c + t * (uu * wd * .515 * mix(1, .93, vv ** 2))[..., None] + nn * (deep * (1 - .14 * np.abs(uu) ** 6) * (.80 + .20 * np.sin(np.pi * np.clip(vv * .8 + .15, 0, 1))) + r.normal(0, .00012))[..., None] + Z * (up * vv * h * (1.06 if k == 2 else 1) + up * .0007 * (np.abs(uu) ** 4) * (1 - vv) + edge - up * (.0005 * (k == 1)) + r.normal(0, .00016))[..., None]
                g_ = grid(np.concatenate([(pt[:1] - nn * .0022), pt]), 6, 6, 0, thick=0); P.append(g_.P); F.append(g_.F + n); n += len(g_.P)
        P, F = np.concatenate(P), np.concatenate(F); N = vnormals(P, F); cen = A(0, y0 + dp, 0); flip = np.mean(((P - P.mean(0)) * N)[:, :2].sum(1)) < 0; F = F[:, ::-1] if flip else F; o.append(part('teeth_' + ('up' if up > 0 else 'low'), P, F, dict(name='teeth_' + i, col=tuple(col), r=.22, sss=.05), bone=b))
        aa = np.linspace(0, 2 * np.pi, 9); u = np.linspace(-.99, .99, 31) * s[-1] / 2; cc = np.stack([at(x) for x in u]); tt = nrm(np.gradient(cc, axis=0)); nn = np.stack([tt[:, 1], -tt[:, 0], 0 * u], 1); G = np.stack([cc + nn * ((.0046 if up > 0 else .0030) * np.cos(x) - (0 if up > 0 else .0012)) + Z * (edge + up * (h + (.0025 if up > 0 else -.0008)) + (.0056 if up > 0 else .0036) * np.sin(x)) for x in aa]); g_ = grid(G, 31, 9, 0, thick=0); o.append(part('gum_' + ('up' if up > 0 else 'low'), g_.P, g_.F, dict(name='gum', col=(.36, .11, .10), r=.3, sss=.1), bone=b))
    f = np.array(p.G['helper-tongue'][0]); ids = np.unique(f); mp = np.full(len(p.co), -1); mp[ids] = np.arange(len(ids)); o.append(part('tongue', p.co[ids], mp[f], dict(name='tongue', col=(.38, .13, .12), r=.35, sss=.1), bone='jaw')); return o
def _hidden(P, N, trees, far=.045, start=-.002):
    h = np.zeros(len(P), bool)
    for t in trees: h |= t.ray(P + N * start, N, far)[1] >= 0
    return h
def _whole(F, hid, share=.55):
    """straps, pockets and buttons that are mostly covered go altogether"""
    n = len(hid); e = edges(F); _, c = connected_components(sp.coo_matrix((np.ones(len(e)), (e[:, 0], e[:, 1])), (n, n)), directed=False); k = np.bincount(c); h = np.bincount(c, weights=hid.astype('f8')); return hid | ((h / np.maximum(k, 1) > np.where(k > 150, .97, share))[c] & (k[c] < 1500))
def _keep(F, hid, n, grow=2):
    """faces to keep: a margin of hidden points round everything visible stays"""
    vis = ~hid
    for _ in range(grow): f = vis[F].any(1); vis = vis.copy(); vis[F[f].ravel()] = True
    return vis[F].any(1)
SMALL = ('shoes', 'suspenders', 'gunbelt') # half the picture size, like hats
def outfit(D, size=1024, ao=True):
    """everything: list of parts with W (weights), morphs (for the head)"""
    M = head(); L = dict(L0); L.update(D['look']); D['look'] = L; parts = face(D, min(size * 2, 4096) if D.get('fine') else size); p, R = D['person'], D['R']; i = D['id']; W = rig.weights(p); hd = [q for q in parts]; H_ = []
    for h in D.get('hair', []): H_.append(hair.grow(D, R, h, name='hair' if h[0] != 'beard' else 'beard', col=h[2] if len(h) > 2 else None))
    J = None
    if D.get('hat'): hfn, hkw, hspec = D['hat'][:3]; J = getattr(hats, hfn)(**hkw); JP = hats.fit(J, R); H_ = hats.tuck(D, R, H_, J)
    f, u, l = islands(); skinF = f[np.isin(l, (0, 2, 4, 5, 7, 8))]; bN = vnormals(p.co, f); pc = plain_skin(p, ref('female' if D['build'].get('sex') == 'female' else 'male')); bN = vnormals(pc, f); bt = Tree(pc, skinF); blt = Tree(pc, f[np.isin(l, (0, 2, 4, 7)) | (np.isin(l, (5, 8)) & (p.co[f][:, :, 2].min(1) > .095 * p.height / 1.75))]); worn = []; out = []
    wr = list(D.get('wear', [])); vest = [g for g in wr if g[1].get('kind') == 'waistcoat']; top1 = next((k for k, g in enumerate(wr) if g[0] == 'jacket' and g not in vest), None)
    if vest and top1 is not None and wr.index(vest[0]) > top1: wr.remove(vest[0]); wr.insert(top1, vest[0]) # a waistcoat goes under the jacket
    for g in wr:
        fn, kw, specs = g[:3]; opt = g[3] if len(g) > 3 else {}; kw = dict(kw, crease=False) if fn == 'trousers' and D.get('wearing', 0) > .62 else kw; G = getattr(gm if hasattr(gm, fn) else sh, fn)(**kw); B = ref(G.sex); under = [(t, n) for _, _, t, n, _, _, f_ in worn if not opt.get('free') and f_ != 'shoes']; X = G.P + G.M @ (p.co - B.p.co)
        X = dress(G, B, p, (blt if fn != 'shoes' else bt, bN), opt.get('gap', .003 if fn != 'shoes' else -.05), under if fn != 'shoes' else (), .20 if kw.get('kind') in ('coat', 'lab', 'tails') or fn == 'apron' else .06, cap=.036 if fn == 'jacket' else .022)
        if fn in ('shirt', 'dress') and any(w_[0] == 'jacket' and w_[1].get('kind') != 'waistcoat' for w_ in wr): # under a jacket a shirt lies flat, or it blows up the sleeves
            fi, w, c, d = bt.near(X, .2); n = nrm((bN[bt.T[fi]] * w[..., None]).sum(1)); sd = ((X - c) * n).sum(1); on_ = ss(.13, .19, np.abs(X[:, 0]) / (p.height / 1.75)) * ss(p.bones['hand_l'][1][2] - 1, p.bones['hand_l'][1][2] - .9, X[:, 2]); hd_ = ss(.93, .86, arm(B, G.P)[0]); X = X + n * (np.minimum(.0035 - sd, 0) * on_ * hd_)[:, None]
        if fn in ('apron', 'suspenders', 'gunbelt') and under: 
            X0_ = X; X = hug(X0_, (bt, bN), under)
            if fn == 'apron' and any(w_[6] == 'dress' for w_ in worn): kk_ = p.height / 1.75; hz_ = p.bones['upper_leg_l'][1][2]; w_ = ss(hz_ + .05 * kk_, hz_ - .06 * kk_, X[:, 2]) * ss(.235, .185, np.abs(X[:, 0]) / kk_) * (X[:, 1] < p.bones['upper_leg_l'][1][1]); X = mix(X, hug(X0_, (bt, bN), under, gap=.013, far=.17, most=.17), w_[:, None]) # an apron lies on the skirt, it does not stand before it and it moves with the cloth below it
            if fn == 'apron' and any(w_[6] == 'dress' for w_ in worn): import copy; d_ = next(w_ for w_ in worn if w_[6] == 'dress'); fi, bw_, _, _ = d_[2].near(X, .3); Wd = (np.asarray(d_[1].W)[d_[2].T[fi]] * bw_[..., None]).sum(1); G = copy.copy(G); G.W = rig.limit(mix(np.asarray(G.W), Wd, ss(hz_ + .16 * kk_, hz_ + .08 * kk_, X[:, 2])[:, None])) # G is shared by everybody who wears this apron: a copy
        if opt.get('tuck'): zt = p.bones['spine'][1][2] + (B.waist - B.pl['spine'][2]) + .02; fi, w, c, d = bt.near(X, .2); n = nrm((bN[bt.T[fi]] * w[..., None]).sum(1)); k = ss(zt + .03, zt - .01, X[:, 2]) * (np.abs(X[:, 0]) < .26); X = mix(X, c + n * .003, k[:, None])
        sho = [w[2] for w in worn if w[6] == 'shoes']
        if fn in ('trousers', 'overalls') and sho and not opt.get('boots'): X = rest_on(X, G, sho[0])
        if fn in ('shirt', 'jacket', 'dress') and kw.get('kind') != 'waistcoat': X = gusset(X, G, p)
        worn.append((g, G, Tree(X, G.F), vnormals(X, G.F), X, opt, fn))
    for k, (g, G, t, N, X, opt, fn) in enumerate(worn): # what lies under later layers goes
        later = [w[2] for w in worn[k + 1:] if w[6] not in ('shoes', 'suspenders', 'gunbelt')]; hid = _hidden(X, N, later, .09, -.045 if fn in ('overalls', 'suspenders') else -.022) if later and fn != 'shoes' else np.zeros(len(X), bool); coat_ = any(w[6] == 'jacket' and w[0][1].get('kind') != 'waistcoat' for w in worn[k + 1:]); j_ = p.bones['upper_arm_l'][1]; kk = p.height / 1.75
        if fn == 'shirt' and not coat_ and any(w[6] == 'jacket' for w in worn[k + 1:]): hid &= ~((np.abs(X[:, 0]) > .085 * kk) & (X[:, 2] > j_[2] - .33 * kk)) # the armhole of a waistcoat opens when the arm goes up: there is shirt behind it
        hid = _whole(G.F, hid) if hid.any() else hid; keep = _keep(G.F, hid, len(X)) if hid.any() else np.ones(len(G.F), bool)
        if fn == 'shoes': tr = [w[2] for w in worn if w[6] in ('trousers', 'overalls')]; hid = _hidden(X, N, tr, .06) | (X[:, 2] > .125 * p.height / 1.75) if tr else hid; keep = _keep(G.F, hid, len(X), 1) if hid.any() else keep
        if (fn in ('shirt', 'dress') or g[1].get('kind') == 'waistcoat') and any(w[6] == 'jacket' and w[0][1].get('kind') != 'waistcoat' for w in worn[k + 1:]): # what nobody can see under a coat's arm would only come through when the arm goes up
            j_ = p.bones['upper_arm_l'][1]; kk = p.height / 1.75; c_ = X[G.F].mean(1); t_, _, r_, La_ = arm(ref(G.sex), G.P); tt = t_[G.F].mean(1); xx = np.abs(c_[:, 0]); keep = keep & ~((xx > .118 * kk) & (c_[:, 2] > j_[2] - .30 * kk) & (tt < .80) & (c_[:, 2] < j_[2] + .20 * kk))
        if fn in ('overalls', 'suspenders') and coat_: c_ = X[G.F].mean(1); keep = keep & ~((c_[:, 2] > j_[2] - .36 * kk) & (np.abs(c_[:, 0]) > .055 * kk))
        if fn in ('trousers', 'overalls') and coat_: # what lies well under the tails of a coat would come through them in a wide stance; the gap in front stays filled
            hem_ = max(w[4][: w[1].get('nmain', 0) or len(w[4])][:, 2].min() for w in worn[k + 1:] if w[6] == 'jacket' and w[0][1].get('kind') != 'waistcoat'); c_ = X[G.F].mean(1); keep = keep & ~((c_[:, 2] > hem_ + (.055 if hem_ > p.bones['lower_leg_l'][1][2] else .085) * kk) & (np.abs(c_[:, 0]) > (.080 if hem_ > p.bones['lower_leg_l'][1][2] else -1) * kk) & (c_[:, 2] < p.bones['spine'][1][2] - .02))
        out.append((g, G, X, N, keep, opt, fn))
    S = flesh(); hid = _hidden(p.co, bN, [w[2] for w in worn], .10, -.022); top_ = max([o[1].get('top', 0) for o in out if o[6] == 'shoes'] + [0]); keepb = _keep(S.F, hid, len(p.co), 1)
    if top_: keepb &= ~(np.isin(S.isl, (5, 8)) & (p.co[S.F][:, :, 2].mean(1) < top_ + .012)); keepb &= ~((S.isl == 2) & (p.co[S.F][:, :, 2].max(1) < top_ - .03))
    tops = [dict(long=.80, elbow=.32, rolled=.30, short=.18, puff=.12).get(o[0][1].get('sleeve', 'long' if o[6] != 'dress' else 'short'), .20) if o[6] != 'jacket' else .80 for o in out if o[6] in ('shirt', 'dress') or o[6] == 'jacket' and o[0][1].get('kind') != 'waistcoat']
    if tops: # no shoulder and no armpit under a sleeve: they would come through when the arm goes up
        B_ = ref('female' if D['build'].get('sex') == 'female' else 'male'); ta, _, ra, _ = arm(B_, B_.p.co); kk = p.height / 1.75; j_ = p.bones['upper_arm_l'][1]; f_ = S.F; keepb &= ~(((ta[f_].max(1) < max(tops)) | (ra[f_].min(1) > .072 * B_.k)) & (np.abs(p.co[f_][:, :, 0]).min(1) > np.where(p.co[f_][:, :, 2].max(1) < j_[2] - .04 * kk, .080, .115) * kk) & (p.co[f_][:, :, 2].min(1) > j_[2] - .34 * kk) & (p.co[f_][:, :, 2].max(1) < j_[2] + .075 * kk))
    if any(o[6] == 'dress' for o in out): keepb &= ~((S.isl == 2) & (p.co[S.F][:, :, 2].max(1) < p.bones['upper_arm_l'][1][2] - .15 * p.height / 1.75) & (p.co[S.F][:, :, 2].min(1) > p.bones['upper_leg_l'][1][2]) & (np.abs(p.co[S.F][:, :, 0]).max(1) < .24 * p.height / 1.75)) # a dress covers the whole trunk below the neckline
    nz_ = p.bones['neck'][1][2]; q_ = p.co[S.F]; keepb |= (S.isl == 2) & (q_[:, :, 2].min(1) > nz_ - .035 * p.height / 1.75) & (np.abs(q_[:, :, 0]).max(1) < .098 * p.height / 1.75) # the neck stays whole down into the collar: when the head turns one looks in there
    skirts = [o[2][:, 2].min() for o in out if o[6] in ('dress', 'skirt')]
    if skirts: # no thigh under a skirt: in a stride it would come through the cloth. The legs begin a hand's breadth above the hem
        zc = p.co[S.F][:, :, 2]; keepb &= ~((S.isl == 2) & (zc.max(1) > min(skirts) + .13 * p.height / 1.75) & (zc.min(1) < p.bones['spine'][1][2]) & (np.abs(p.co[S.F][:, :, 0]).max(1) < .30 * p.height / 1.75))
    alltris = [Tree(X, G.F[k]) for _, G, X, N, k, _, _ in out]; P_ = np.concatenate([p.co] + [X for _, _, X, _, _, _, _ in out] + ([JP] if J else [])); nn = np.cumsum([0, len(p.co)] + [len(X) for _, _, X, _, _, _, _ in out]); F_ = np.concatenate([np.concatenate([S.F[keepb], f[l == 0]])] + [G.F[k] + nn[j + 1] for j, (_, G, _, _, k, _, _) in enumerate(out)] + ([J.F + nn[-1]] if J else [])); scene_ = Tree(P_, F_); op = lambda X, N: scene_.openness(X, N, 22, .10, .0015) if ao else None
    if D.get('extras'): import extras; H_ += extras.make(D, R, p, scene_)
    parts = []; m = dict(paint_flesh(L, size, D.get('grime', .15))); m['name'] = 'skin_body_' + i
    if L.get('stocking'): m['rgb'] = mix(m['rgb'], A(L['stocking']) * np.ones(3), .72 * ss(-60, -70, _zmap(size))[..., None])
    if keepb.any(): parts.append(part('body', p.co, S.F[keepb], m, S.uv[keepb], bN, W=W, face_ids=S.isl[keepb]))
    hw = M.S @ W[M.ids]; hw = rig.limit(hw)
    for q in hd + teeth(p, L, i):
        n = q['name']
        if n == 'head': q['W'] = hw; q['morph'] = {k: M.S @ delta(p, k)[M.ids] for k in MORPHS}; o_ = op(q['P'], q['N']); q['open'] = o_
        elif n[:3] == 'eye': w = np.zeros((len(q['P']), W.shape[1])); w[:, rig.names().index('eye_' + n[-1])] = 1; q['W'] = w
        elif 'bone' in q: w = np.zeros((len(q['P']), W.shape[1])); w[:, rig.names().index(q['bone'])] = 1; q['W'] = w; q['morph'] = {k: np.where(q['bone'] == 'jaw', 1, 0) * jaw_move(p, k, q['P']) for k in MORPHS} if q['bone'] == 'jaw' else {}
        parts.append(q)
    for q in [x for x in parts if x['name'][:4] in ('lash', 'tear', 'brow')] + H_:
        if 'bind' in q: b = q['bind']; q['W'] = rig.limit(binder.carry(b, hw)); q['morph'] = {k: binder.carry(b, parts_head(parts)['morph'][k]) for k in MORPHS}
        elif 'bone' in q: w = np.zeros((len(q['P']), W.shape[1])); w[:, rig.names().index(q['bone'])] = 1; q['W'] = w; q['morph'] = {}
        elif 'near' in q: q['W'] = hw[q['near']]; q['morph'] = {k: parts_head(parts)['morph'][k][q['near']] for k in MORPHS}
        if q in H_: parts.append(q)
    for j, (g, G, X, N, keep, opt, fn) in enumerate(out):
        lk = fabric.look(G, g[2], int(opt.get('size', size // 2 if fn in SMALL else size)), X, opt.get('wear', D.get('wearing', .35)), opt.get('dirt', D.get('grime', .15) + .1), L['seed'] + j * 7, opened=op(X, N), stain=opt.get('stain', 0.), dust=D.get('dust', (.21, .145, .085))); lk['name'] = ('leather_' if fn in ('shoes', 'gunbelt') else 'cloth_') + fn + (str(j) if sum(o[6] == fn for o in out[:j]) else '') + '_' + i; # a name of its own, or a jacket wears the pictures of the waistcoat
        lk['metal'] = lk['metal']; F2 = G.F[keep]; parts.append(part('outfit_default_' + fn + (str(j) if sum(o[6] == fn for o in out[:j]) else ''), X, F2, lk, G.uvn[keep], N, W=G.W))
    if J: N = vnormals(JP, J.F); w = np.zeros((len(JP), W.shape[1])); w[:, rig.names().index('head')] = 1; lk = fabric.look(J, hspec, size // 2, (JP - JP.mean(0)) * 1.0, D.get('wearing', .35), D.get('grime', .15), L['seed'] + 99, opened=op(JP, N)); lk['name'] = 'felt_hat_' + i; parts.append(part('outfit_default_hat', JP, J.F, lk, J.uvn, N, W=w))
    D['turned'] = face_out(parts)
    return parts
def face_out(parts):
    """every piece must show its front: Unreal does not draw backs. Each connected piece is tested against the open air around it and turned when most of it looks inwards"""
    solid = [q for q in parts if 'alpha' not in q['mat'] or q['mat'].get('alpha') is None]; n = 0; Ps, Ts = [], []
    for q in solid: F = q['F']; Ps.append(q['P']); Ts.append((F if F.shape[1] == 3 else np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])) + n); n += len(q['P'])
    t = Tree(np.concatenate(Ps), np.concatenate(Ts)); turned_ = []
    for q in solid:
        if q['name'][:4] in ('body', 'head', 'lash', 'brow', 'tear', 'eye_', 'tong'): continue
        P, F = q['P'], np.asarray(q['F']); k = F.shape[1]; e = np.concatenate([F[:, [i, (i + 1) % k]] for i in range(k)]); _, c = connected_components(sp.coo_matrix((np.ones(len(e)), (e[:, 0], e[:, 1])), (len(P), len(P))), directed=False); fc = c[F[:, 0]]; nf = nrm(np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])) if k == 3 else nrm(np.cross(P[F[:, 2]] - P[F[:, 0]], P[F[:, 3]] - P[F[:, 1]])); m = P[F].mean(1)
        sm_ = np.random.default_rng(1).permutation(len(F))[:4000]; a = np.zeros(len(F)); a[sm_] = t.openness(m[sm_], nf[sm_], 16, .45, .0006) - t.openness(m[sm_], -nf[sm_], 16, .45, .0006); tested = np.zeros(len(F)); tested[sm_] = 1; s = np.bincount(fc, weights=a) / np.maximum(np.bincount(fc, weights=tested), 1); bad = np.where(s < -.12)[0]
        if len(bad): f = np.isin(fc, bad); turned_.append((q['name'], int(f.sum()), len(F))); uv = q.get('uv'); q['F'] = F.copy(); q['F'][f] = F[f][:, ::-1]; q['uv'] = uv if uv is None or np.ndim(uv) == 2 else np.where(f[:, None, None], np.asarray(uv)[:, ::-1], uv); 
        if q.get('N') is not None: Fq = q['F'] if k == 4 else np.c_[q['F'], q['F'][:, 2]]; g = vnormals(P, Fq); q['N'] = np.where(((g * q['N']).sum(1) < 0)[:, None], -q['N'], q['N'])
    return turned_
def parts_head(ps): return next(q for q in ps if q['name'] == 'head')
def jaw_move(p, k, P): a = delta(p, k)[np.unique(p.G['helper-lower-teeth'][0])]; return np.broadcast_to(a.mean(0), P.shape) * 1.0
_z = {}
def _zmap(size):
    if size not in _z: S = flesh(); o, c = texels(S.F, S.uv, to_cm(S.P)[S.F], size); i = distance_transform_edt(~c, return_distances=False, return_indices=True); _z[size] = o[i[0], i[1], 2]
    return _z[size]
