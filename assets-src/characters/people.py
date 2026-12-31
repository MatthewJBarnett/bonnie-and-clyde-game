"""Puts one person together from a description (see faces.py), as plain parts: name, points (Blender metres), faces, uv, material. scene.py brings them into Blender."""
from skin import *; from eyes import *; import binder
H0 = dict(brow_z=0., fem=0.)
def part(name, P, F, mat, uv=None, N=None, **k): return dict(name=name, P=np.asarray(P), F=np.asarray(F), mat=mat, uv=uv, N=N, **k)
def face(D, size=2048):
    """the whole head without hair: skin, eyes, lashes, brows. D: a description. Returns parts"""
    M = head(); p = D['person'] if 'person' in D else base.person(D['build'], D.get('shape', {}), D.get('tall'), D.get('edit')); D['person'] = p; L = dict(L0); L.update(D['look']); import forms, hair; L['_comb'] = next((hair.comb_of(h) for h in D.get('hair', []) if h[0] != 'beard'), None); R = M.S @ p.co[M.ids]; R, hv = forms.apply(R, D, L); D['R'] = R; Fl, Ul, fx = light(); RN = vnormals(R, M.F2); R = R.copy(); R[fx[:, 0]] = (R[fx[:, 1]] + R[fx[:, 2]]) / 2; C = R[:M.n]; fem = float(D['build'].get('sex') == 'female'); H = dict(H0, fem=fem, **{k: v for k, v in D.items() if k in ('brow_z', 'recede', 'arch', 'thick')}, scar=L['scar']); o = []; i = D['id']
    tx = paint(H, L, size, forms.params(D, L), hv); ao = mix(.35, 1, ss(.1, .75, ground(size)['open'])); dark = (TONE[L['tone']] if isinstance(L['tone'], str) else L['tone']) > 1.6
    if size >= 2048: half = lambda a: (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2]) / 4; tx['rough'] = half(tx['rough']); ao = half(ao) # colour and relief are sharp, shine need not be
    o.append(part('head', R, Fl, dict(name='skin_head_' + i, rgb=tx['rgb'], nrm=tx['nrm'], rough=tx['rough'], ao=ao, sss=.05 if dark else .12, spec=.42), Ul, RN))
    R = D['R']; ey = dict(name='eye_' + i, rgb=iris_tex(L.get('iris', 'brown'), L['seed'], 512, L['age']), r=.055, spec=.5); wet = dict(name='eye_wet', col=(1, 1, 1), r=.03, spec=.9, alpha1=.07); hc = A(L['hair']); la = dict(name='lash_' + i, col=tuple(hc * .35 + .003), r=.6)
    for s, n in ((1, 'l'), (-1, 'r')):
        c, Re = eye_place(p, s); P, F, uv, Pc, Fc = eyeball(Re); gz = D.get('gaze', (0, 0)); ca, sa = math.cos(gz[0] + .015 * s), math.sin(gz[0] + .015 * s); q = lambda X: (X * A(1, -1, 1) @ np.array([[ca, sa, 0], [-sa, ca, 0], [0, 0, 1]])) * .01 + c
        rot_ = lambda X: X * A(1, -1, 1) @ np.array([[ca, sa, 0], [-sa, ca, 0], [0, 0, 1]]); o.append(part('eye_' + n, q(P), F, ey, uv[F], rot_(cornea_normals(Re))))
        for j, (P, F, uv, near) in enumerate(lashes(M, C, s, L['seed'], .62 + .42 * fem * (1 - .4 * L['age']))): o.append(part(f'lash_{n}{j}', P, F, la, uv, near=near))
        P, F, near = tearline(M, C, s, c, Re); o.append(part('tear_' + n, P, F, wet, near=near))
    P, F, uv, bd = brows(int(L['seed']), L['brow'], fem, H); o.append(part('brow', binder.follow(bd, R), F, dict(name='brow_' + i, col=tuple(mix(hc, A(.42, .40, .38), np.clip(L['grey'] * (1.05 - .3 * fem), 0, 1)) * (.55 - .10 * fem)), r=.55), uv, bind=bd)); return o
def glance(name, parts, views=((0, 0), (35, 2)), c=None, r=None, size=(560, 680), spp=8, **k):
    """a picture in seconds without Blender. views (degrees round, up[, centre, half height]) in metres"""
    import quick
    L = quick.Look()
    for q in parts:
        m = q['mat']; al = m.get('alpha'); 
        if m.get('alpha1', 1) < .5: i = L.mat((.6, .6, .6), .04, 0, 2.2, a=np.full((2, 2), .10))
        else: i = L.mat(m.get('col', (1, 1, 1)) if m.get('rgb') is None else (1, 1, 1), m.get('r', .5), min(m.get('sss', 0) * 5, .8), m.get('spec', .5) * 2, m.get('sheen', 0), m.get('rgb'), m.get('nrm'), None if m.get('rough') is None else np.dstack([m['rough'], np.ones_like(m['rough']) if m.get('ao') is None else m['ao']]), al)
        uv = q.get('uv'); uv = uv if uv is None or np.ndim(uv) == 3 else np.asarray(uv)[q['F']]; N = q.get('N'); N = quick.normals(q['P'], q['F'] if q['F'].shape[1] == 4 else np.c_[q['F'], q['F'][:, 2]]) if N is None else N; L.add(q['P'] * A(100, -100, 100), q['F'], i, uv=uv, N=N * A(1, -1, 1))
    c = A(c) * A(100, -100, 100); vs = [(v[0], v[1], *((A(v[2]) * A(100, -100, 100), v[3] * 100) if len(v) > 2 else ())) for v in views]; L.shoot(name, vs, c, r * 100, size=size, spp=spp, **k)
def brows(seed, dens, fem, H):
    """single hairs: the bed, which lies along the brow, and stray ones; a woman's are finer, fewer and plucked below, but never a line"""
    rng = np.random.default_rng(seed + 5); m = 1 - fem; n = int((950 + 420 * m) * dens); stray = rng.random(n) < .10 + .16 * m; x = np.where(stray, .60 + 4.7 * rng.random(n), .78 + 4.42 * rng.beta(1.2, 1.35, n)); side = np.where(rng.random(n) < .5, 1, -1); b, h = brow_line(x, H); v = np.where(stray, rng.normal(.25 * fem, .95, n), rng.normal(0, .55, n)); z = b + h * v + .04 * np.sin(x * 7 + seed) * side; p = binder.front(x * side, z); inn = ss(2.0, .8, x)
    d = nrm(np.stack([side * (mix(.88, .10, inn) + rng.normal(0, .16, n)), 0 * x - .30 + ss(3, 5, x) * .5, mix(.22, 1.0, inn) - v * .34 * (1 - inn) + rng.normal(0, .17, n)], 1)); L = (.56 + .22 * rng.normal(0, 1, n).clip(-1.5, 2)) * mix(1, .85, inn) * (1 - .20 * fem) * (1 + .25 * m * rng.random(n) ** 3) * .01
    kp = ~((side > 0) & (np.abs(x - 3.35 - .22 * (z - 1.9)) < .20)) if H.get('scar') else np.ones(n, bool); p, d, L, v = p[kp], d[kp], L[kp], v[kp]; side, x, n = side[kp], x[kp], int(kp.sum())
    P, F, uv = strips(p, d, L, (.000135 - .00003 * fem) * rng.uniform(.6, 1.5, n), np.stack([.18 * side, .30 + 0 * x, -.25 - .2 * v.clip(-1, 1)], 1), 2, N=np.tile(A(0, -.2, 1), (n, 1))); bd = binder.surface(np.repeat(p, 6, 0)); bd['off'] = P - np.repeat(p, 6, 0) + A(0, -.0002, 0); return P, F, uv, bd
