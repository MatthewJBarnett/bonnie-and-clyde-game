"""Builds the rail and structure models without Blender: python3 assets-src/rail/export.py <name>... | all  [--look | --look=0,2] [--noexport] [--size=900x600]
Same modelling scripts as build.py (which renders them in Cycles). --look writes quick point renders to .tmp/props/s_<name>_<i>.png. Needs numpy, scipy, Pillow."""
import sys, types, os, math, json, fcntl, time
H = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(H)); sys.path[:0] = [os.path.join(H, 'nobpy'), H]
sys.modules['bpy'] = types.SimpleNamespace(data=types.SimpleNamespace(materials={})); sys.modules['kit'] = types.SimpleNamespace(ROOT=ROOT); sys.modules['stage'] = types.SimpleNamespace()
import mathutils, rk, npx, numpy as np
from PIL import Image
def mat(key):
    base = key.partition('__')[0]
    if base not in rk.DEFS: raise KeyError(base)
    d = rk.DEFS[base]; rk.META[key] = (1, 1) if d[0] == 'const' else rk._tex(base)[1:3]
rk.mat = mat
import build
def entry(key):
    base, _, t = key.partition('__'); maker, kw, st, name, chip, grime = rk.DEFS[base]; kd = rk.KINDS[maker.__name__]; fs, S, k, avg = rk._tex(base); tint = [int(t[i:i + 2], 16) / 255 for i in (0, 2, 4)] if t else [1, 1, 1]
    return dict(base_color=f'textures/T_{base}_BC.jpg', normal=f'textures/T_{base}_N.jpg', orm=f'textures/T_{base}_ORM.jpg', size_m=[S, S], kind=kd, tint=tint, chip=list(chip or rk.CHIP[kd]), grime=grime), avg
def matdef(key):
    d = rk.DEFS[key.partition('__')[0]]
    if d[0] == 'const':
        kw = d[1]; m = dict(name=d[3], extras=dict(flat=1), pbrMetallicRoughness=dict(baseColorFactor=[*kw['color'][:3], kw.get('alpha', 1)], metallicFactor=0, roughnessFactor=kw.get('rough', .7)))
        if 'alpha' in kw: m['alphaMode'] = 'BLEND'; m['doubleSided'] = True
        if 'emit' in kw: m['emissiveFactor'] = [min(1, x) for x in kw['emit'][:3]]
        return m
    e, a = entry(key); return dict(name=key, pbrMetallicRoughness=dict(baseColorFactor=[*[min(1, x * y) for x, y in zip(a[:3], e['tint'])], 1], metallicFactor=min(1, a[4]), roughnessFactor=min(1, a[3])))
def locked(name, fn):
    with open(os.path.join(ROOT, '.tmp', name), 'w') as lk: fcntl.flock(lk, fcntl.LOCK_EX); fn()
def save(b, name, prims, O, info, area, tags, notes):
    f = os.path.join(os.path.dirname(rk.OUT), area, name + '.glb'); npx.glb(f, name, prims, O, {k: n['parent'] for k, n in b.nodes.items()}, b.empties, b.cols, matdef); keys = sorted({p[0] for q in prims.values() for p in q}); sz = [round(float(x), 2) for x in info['hi'] - info['lo']]
    def w():
        mf = os.path.join(rk.OUT, 'materials.json'); d = json.load(open(mf)) if os.path.exists(mf) else {}; d['_about'] = 'Slots used by SourceArt/rail and by props whose catalog entry says surfaces: rail/materials.json. GLBs hold no images; UVs are already in tiles. Normals DirectX, ORM packed.'; d['_formula'] = rk.FORMULA; d.update({k: entry(k)[0] for k in keys if rk.DEFS[k.partition('__')[0]][0] != 'const'}); d.update({q[3]: dict(kind='flat', color=list(q[1]['color'][:3]), roughness=q[1].get('rough', .7), opacity=q[1].get('alpha', 1), **({'emission': list(q[1]['emit'])} if 'emit' in q[1] else {})) for q in rk.DEFS.values() if q[0] == 'const'}); json.dump(d, open(mf, 'w'), indent=1)
        cf = os.path.join(os.path.dirname(rk.OUT), area, 'catalog.json'); c = json.load(open(cf)) if os.path.exists(cf) else []
        c = [x for x in c if x['name'] != name] + [dict(name=name, file=f'{area}/{name}.glb', size=sz, tris=info['tris'], tags=list(tags), sockets=[e[0] for e in b.empties], notes=notes, nodes=list(prims), materials=[rk.DEFS[k][3] if k in rk.DEFS else k for k in keys], surfaces='rail/materials.json', build=f'python3 assets-src/rail/export.py {name}', collision=len(b.cols))]; c.sort(key=lambda x: x['name']); open(cf, 'w').write('[\n' + ',\n'.join(json.dumps(x) for x in c) + '\n]\n')
    locked('rail.lock', w); print('EXPORTED', name, info['tris'], 'tris (modelled', info['base'], f") {os.path.getsize(f) // 1024} KB, size {sz}, {len(prims)} nodes, {len(keys)} materials", flush=True)
# ---------------- quick look
TX = {}; SHADER = None
def tx(base):
    if base not in TX: fs = rk._tex(base)[0]; op = lambda f: np.asarray(Image.open(f).resize((1024, 1024), Image.BILINEAR), 'f4')[::-1] / 255; TX[base] = (op(fs[0]) ** 2.2, op(fs[1]), op(fs[2]))
    return TX[base]
def shade(prims, O, n, view=None):
    """Surface samples with the master material worked out: position, normal, colour, rough, metal, cavity, alpha."""
    rg = np.random.default_rng(1); L = [(k, q) for k, p in prims.items() for q in p]; ar = [np.linalg.norm(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]), axis=1) / 2 for _, (m, P, N, U, C, T) in L]; out = []
    if view:   # sample by size on screen
        eye, f, r, up, fl, hw, hh = view
        for i, (k, (m, P, N, U, C, T)) in enumerate(L):
            q = (P[T] + O[k]) - eye; Z = q @ f; c = q.mean(1); zc = c @ f; rad = np.linalg.norm(q - c[:, None], axis=2).max(1); inside = (zc > -rad) & (np.abs(c @ r) - rad * 1.5 < np.maximum(zc, 0) * hw / fl) & (np.abs(c @ up) - rad * 1.5 < np.maximum(zc, 0) * hh / fl); zn = np.maximum(np.maximum(zc - rad * .7, Z.min(1)), .15); fnn = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]); cs = np.abs((fnn * c).sum(1)) / (np.linalg.norm(fnn, axis=1) * np.linalg.norm(c, axis=1) + 1e-9); ar[i] = np.where(inside, ar[i] * (fl / zn) ** 2 * np.clip(cs + .12, 0, 1), 0)
    tot = sum(a.sum() for a in ar)
    if view: n = min(n, tot * 2.2)
    for (k, (key, P, N, U, C, T)), a in zip(L, ar):
        c = np.floor(a / tot * n + rg.random(len(a))).astype(int); c = np.where(a > 0, np.maximum(c, 1), 0) if not view else np.minimum(c, 60000); I = np.repeat(np.arange(len(T)), c); s = np.sqrt(rg.random(len(I))); t = rg.random(len(I)); w = np.stack([1 - s, s * (1 - t), s * t], 1)[:, :, None].astype('f4'); g = lambda X: (X[T[I]] * w).sum(1); p = g(P) + O[k]; nn = g(N); nn /= np.linalg.norm(nn, axis=1, keepdims=True) + 1e-9; V = g(C / 255.); base = key.partition('__')[0]; H0 = SHADER(key) if SHADER else None; d = rk.DEFS[base] if not SHADER else ('const', dict(color=H0['flat'], alpha=H0['alpha'], **({'emit': H0['emit']} if H0['emit'] else {}))) if 'flat' in H0 else (0,)
        if d[0] == 'const': kw = d[1]; col = np.tile(np.array(kw['color'][:3], 'f4'), (len(p), 1)); u = g(U); im = H0['img'] if SHADER else None; col = col if im is None else im[(u[:, 1].clip(0, .999) * im.shape[0]).astype(int), (u[:, 0].clip(0, .999) * im.shape[1]).astype(int)]; out.append((p, nn, col * (1 + (np.array(kw['emit'][:3]) * .8 if 'emit' in kw else 0)), np.full(len(p), .1), np.zeros(len(p)), np.ones(len(p)), np.full(len(p), kw.get('alpha', 1.)))); continue
        u = g(U); bc, orm, nm = H0['maps'] if SHADER else tx(base); sh_ = lambda m_: ((u[:, 1] % 1 * m_.shape[0]).astype(int) % m_.shape[0], (u[:, 0] % 1 * m_.shape[1]).astype(int) % m_.shape[1]); ij = sh_(bc); e = H0['entry'] if SHADER else entry(key)[0]; col = bc[ij] * np.array(e['tint'], 'f4'); o = orm[sh_(orm)]; q = nm[sh_(nm)] * 2 - 1
        tri = P[T]; ut = U[T]; e1, e2 = tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]; d1, d2 = ut[:, 1] - ut[:, 0], ut[:, 2] - ut[:, 0]; det = d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]; det = np.where(np.abs(det) < 1e-12, 1e-12, det); tg = ((e1 * d2[:, 1:2] - e2 * d1[:, 1:2]) / det[:, None])[I]; tg -= nn * (tg * nn).sum(1, keepdims=True); tg /= np.linalg.norm(tg, axis=1, keepdims=True) + 1e-9; bt = np.cross(nn, tg) * np.sign(det)[I][:, None]; nn = nn * q[:, 2:3] + tg * q[:, :1] - bt * q[:, 1:2]; nn /= np.linalg.norm(nn, axis=1, keepdims=True) + 1e-9
        big, fine, sk = npx.noise3(p, .8, 1), npx.noise3(p, 9., 2), npx.noise3(p * [4, 4, .28], 1.4, 3); sm = npx.sm; col = col * ((.84 + .32 * V[:, 0]) * (.82 + .28 * sm(big, .3, .7)))[:, None]; f = (.6 * V[:, 3] * sm(fine, .40, .58))[:, None]; col = col * (1 - f) + np.array(e['chip']) * f; f = (.55 * e['grime'] * sm(sk, .52, .74))[:, None]; col = col * (1 - f + f * np.array([.40, .30, .21])); col *= (.58 + .42 * V[:, 1])[:, None]; dd = np.clip(.85 * e['grime'] * V[:, 2] * (.25 + .75 * sm((big + fine) / 2, .34, .62)), 0, 1)[:, None]; col = col * (1 - dd) + np.array([.33, .25, .165]) * dd; out.append((p, nn, col, o[:, 1] * (1 - dd[:, 0]) + .95 * dd[:, 0], o[:, 2] * (1 - dd[:, 0]), V[:, 1], np.ones(len(p))))
    return [np.concatenate([x[i] for x in out]).astype('f4') for i in range(7)]
def samples(prims, O, n):
    rg = np.random.default_rng(1); L = [(k, q) for k, p in prims.items() for q in p]; ar = [np.linalg.norm(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]), axis=1) / 2 for _, (m, P, N, U, C, T) in L]; tot = sum(a.sum() for a in ar); out = []; al = []
    for (k, (key, P, N, U, C, T)), a in zip(L, ar): c = np.floor(a / tot * n + rg.random(len(a))).astype(int); I = np.repeat(np.arange(len(T)), c); s = np.sqrt(rg.random(len(I)))[:, None]; t = rg.random(len(I))[:, None]; q = P[T[I]]; out.append((q[:, 0] * (1 - s) + q[:, 1] * s * (1 - t) + q[:, 2] * s * t + O[k]).astype('f4')); H0 = SHADER(key) if SHADER else None; d = rk.DEFS[key.partition('__')[0]] if not SHADER else None; al.append(np.full(len(I), H0.get('alpha', 1.) if SHADER else d[1].get('alpha', 1.) if d[0] == 'const' else 1.))
    return np.concatenate(out), 0, 0, 0, 0, 0, np.concatenate(al)
def look(name, prims, O, views, ground, W=900, H_=600, n=3000000):
    P, N, C, R, M, G, A = samples(prims, O, n); lo, hi = P.min(0), P.max(0); L = np.array([-.55, -.62, .72]); L /= np.linalg.norm(L); S = 2 if '--hq' in sys.argv else 1; nP = len(P)
    x = np.cross(L, [0, 0, 1.]); x /= np.linalg.norm(x); y = np.cross(x, L); c0 = (lo + hi) / 2; u, v, h = (P - c0) @ x, (P - c0) @ y, (P - c0) @ L; ex = max(np.ptp(u[:nP]), np.ptp(v[:nP])) / 2; DG = float(np.linalg.norm(hi - lo)); BI = min(.012, DG * .0035); px = max(ex / 1100, .0008); K = int(ex / px) * 2 + 4; iu, iv = ((u / px) + K / 2).astype(int), ((v / px) + K / 2).astype(int); ok = (iu >= 0) & (iu < K) & (iv >= 0) & (iv < K); sh = np.full(K * K, -1e9, 'f4'); op = ok & (A > .9); np.maximum.at(sh, iv[op] * K + iu[op], h[op]);
    SH = (sh, K, px, c0, x, y)
    for i, (eye, tgt, lens) in views:
        eye = np.array(eye, float); f = np.array(tgt, float) - eye; f /= np.linalg.norm(f); r = np.cross(f, [0, 0, 1.]); r /= np.linalg.norm(r); up = np.cross(r, f); fl = W * S * lens / 36; P, N, C, R, M, G, A = shade(prims, O, 9000000, (eye, f, r, up, fl, W * S / 2, H_ * S / 2)); sh, K, px, c0, x, y = SH
        if ground is not None:   # ground points spread evenly on the picture
            rg = np.random.default_rng(3); a, b = rg.random(int(650000 * S * S)) * W * S, rg.random(int(650000 * S * S)) * H_ * S; dr = f + r * ((a - W * S / 2) / fl)[:, None] - up * ((b - H_ * S / 2) / fl)[:, None]; t = (ground - .003 - eye[2]) / np.where(np.abs(dr[:, 2]) < 1e-6, -1e-6, dr[:, 2]); u = (t > 0) & (t < 400); g = (eye + dr[u] * t[u][:, None]).astype('f4'); t = npx.noise3(g, .7, 4)[:, None]; q = npx.noise3(g, 25., 5, 2)[:, None]; P = np.concatenate([P, g]); N = np.concatenate([N, np.tile(np.array([0, 0, 1.], 'f4'), (len(g), 1))]); C = np.concatenate([C, (np.array([.17, .125, .085]) * (.6 + 1.1 * t) * (.6 + .8 * q)).astype('f4')]); R = np.r_[R, np.full(len(g), .95)]; M = np.r_[M, np.zeros(len(g))]; G = np.r_[G, np.ones(len(g))]; A = np.r_[A, np.ones(len(g))]
        u, v, h = (P - c0) @ x, (P - c0) @ y, (P - c0) @ L; iu, iv = ((u / px) + K / 2).astype(int), ((v / px) + K / 2).astype(int); lit = np.ones(len(P), 'f4'); j = np.flatnonzero((iu >= 0) & (iu < K) & (iv >= 0) & (iv < K)); acc = 0
        for dx, dy in ((0, 0), (1, 0), (0, 1), (-1, 0), (0, -1)): acc = acc + (sh[np.clip(iv[j] + dy, 0, K - 1) * K + np.clip(iu[j] + dx, 0, K - 1)] < h[j] + px * 3 + BI)
        lit[j] = acc / 5.; d = P - eye; Z = d @ f; Zs = np.maximum(Z, .03); a = (W * S / 2 + d @ r / Zs * fl).astype(int); b = (H_ * S / 2 - d @ up / Zs * fl).astype(int); vis = np.flatnonzero((a >= 0) & (a < W * S) & (b >= 0) & (b < H_ * S) & (Z > .05)); D = np.full(W * S * H_ * S, 1e9, 'f4'); id_ = b[vis] * W * S + a[vis]; so = vis[A[vis] > .9]; ido = b[so] * W * S + a[so]; np.minimum.at(D, ido, Z[so].astype('f4'))
        D2 = D.reshape(H_ * S, W * S); 
        for _ in range(2):   # close pinholes in near surfaces
            m = np.minimum.reduce([np.maximum(np.roll(D2, 1, 0), np.roll(D2, -1, 0)), np.maximum(np.roll(D2, 1, 1), np.roll(D2, -1, 1)), np.maximum(np.roll(D2, (1, 1), (0, 1)), np.roll(D2, (-1, -1), (0, 1)))]); D2 = np.where(D2 > m * 1.02, m, D2)
        tol = .0006 + Z[vis] / fl * .6; k = vis[Z[vis] < D2.ravel()[id_] + tol]; idk = b[k] * W * S + a[k]; V = -d[k] / np.linalg.norm(d[k], axis=1, keepdims=True); nn = N[k]; fl_ = np.sign((nn * V).sum(1)); nn = nn * np.where(fl_ == 0, 1, fl_)[:, None]; ndl = np.clip(nn @ L, 0, 1) * lit[k]; hv = L + V; hv /= np.linalg.norm(hv, axis=1, keepdims=True); ro = np.clip(R[k], .08, 1); al = ro ** 2; nh = np.clip((nn * hv).sum(1), 0, 1); Dg = al ** 2 / (np.pi * (nh ** 2 * (al ** 2 - 1) + 1) ** 2); vh = np.clip((V * hv).sum(1), 0, 1); mt = M[k][:, None]; F0 = .04 * (1 - mt) + C[k] * mt; F = F0 + (1 - F0) * ((1 - vh) ** 5)[:, None]; nv = np.clip((nn * V).sum(1), .05, 1); spec = F * (Dg / (4 * np.maximum(nv, .1) * .8 + .2))[:, None]; rf = 2 * (nn * V).sum(1, keepdims=True) * nn - V; sky = lambda q: np.where(q[:, 2:3] > 0, np.array([.42, .58, .85]) * (1 - np.clip(q[:, 2:3], 0, 1) ** .5 * .45) + .12 * (1 - np.clip(q[:, 2:3], 0, 1)), np.array([.20, .15, .10])); amb = np.where(nn[:, 2:3] > 0, 1, 1) * (np.array([.20, .16, .12]) * (.5 - .5 * nn[:, 2:3]) + np.array([.42, .55, .78]) * (.5 + .5 * nn[:, 2:3])); g = G[k][:, None]; Fr = F0 + (np.maximum(1 - ro[:, None], F0) - F0) * ((1 - nv) ** 5)[:, None]; col = C[k] * (1 - mt) * (ndl[:, None] * np.array([3.3, 3.0, 2.6]) + amb * .75) + spec * ndl[:, None] * np.array([3.3, 3.0, 2.6]) + Fr * sky(rf) * g * (1 - .6 * ro[:, None])
        ac = A[k][:, None]; w = (1.0 * ac).ravel(); I = np.zeros((W * S * H_ * S, 4)); 
        for q in range(3): I[:, q] = np.bincount(idk, col[:, q] * w, W * S * H_ * S)
        I[:, 3] = np.bincount(idk, w, W * S * H_ * S); hitn = I[:, 3] > 0; I[:, :3][hitn] /= I[hitn, 3:]; im = I[:, :3].reshape(H_ * S, W * S, 3); got = hitn.reshape(H_ * S, W * S); want = D2 < 1e8
        for _ in range(3):   # fill remaining holes inside surfaces
            s0 = sum(np.roll(im * got[..., None], q, (0, 1)) for q in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (-1, -1))); c1 = sum(np.roll(got, q, (0, 1)).astype(int) for q in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (-1, -1))); fx = want & ~got & (c1 > 0); im[fx] = s0[fx] / c1[fx][:, None]; got |= fx
        yy = np.linspace(0, 1, H_ * S)[:, None, None]; bg = np.array([.30, .45, .72]) * (1 - yy) + np.array([.72, .78, .84]) * yy; im = np.where(got[..., None], im, bg); im = im * .8; im = im * (2.51 * im + .03) / (im * (2.43 * im + .59) + .14); im = np.clip(im, 0, 1) ** (1 / 2.2); fn = os.path.join(ROOT, '.tmp', 'props', f's_{name}_{i}.png'); os.makedirs(os.path.dirname(fn), exist_ok=True); Image.fromarray((im * 255).astype('u1')).resize((W, H_), Image.LANCZOS).save(fn); print('LOOK', fn, flush=True)
def one(name, a):
    fn, kw = build.ITEMS[name]; t = time.time(); ground = kw.get('ground', 0.); b = rk.Builder(name); b.dust = .8; fn(b); prims, O, info = npx.finish(b, kw.get('target', 160000), kw.get('dust', .8 if 'rolling_stock' not in kw.get('tags', []) else .55), kw.get('mud', 1.2 if 'rolling_stock' not in kw.get('tags', []) else .6), ground, kw.get('ao', 1.3))
    if '--noexport' not in a: save(b, name, prims, O, info, kw.get('area', 'rail'), kw.get('tags', []), kw.get('notes', ''))
    lk = next((x for x in a if x.startswith('--look')), None)
    if lk: vs = list(enumerate(kw.get('views') or build.SV(4))); s = lk.partition('=')[2]; vs = [vs[int(i)] for i in s.split(',')] if s else vs; look(name, prims, O, vs, ground)
    print('done', name, f'{time.time() - t:.0f}s', flush=True)
if __name__ == '__main__':
    a = sys.argv[1:]; ns = [x for x in a if not x.startswith('--')]; ns = list(build.ITEMS) if ns == ['all'] else ns
    for n in ns:
        try: one(n, a)
        except Exception: import traceback; print('FAILED', n); traceback.print_exc()
