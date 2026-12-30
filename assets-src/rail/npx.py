"""Mesh finishing without Blender: triangulate, smooth normals, densify, masks in vertex colours, GLB. Used by export.py; needs only numpy, scipy and Pillow.
Masks: R random per part, G cavity (sky visibility within ~1.5 m, 1 open), B dust, A edge wear."""
import numpy as np, math, json, struct, os
def earclip(P):
    """Indices of triangles for one planar polygon (k,3)."""
    k = len(P); n = np.zeros(3)
    for i in range(k): n += np.cross(P[i], P[(i + 1) % k])
    ax = np.argmax(np.abs(n)); q = np.delete(P, ax, 1); s = 1 if (n[ax] > 0) ^ (ax == 1) else -1; q = q * [1, s]; idx = list(range(k)); out = []
    cr = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    if all(cr(q[i - 1], q[i], q[(i + 1) % k]) >= -1e-12 for i in range(k)): return [(0, i, i + 1) for i in range(1, k - 1)]
    g = 0
    while len(idx) > 3 and g < 4000:
        for j in range(len(idx)):
            g += 1; a, b, c = idx[j - 1], idx[j], idx[(j + 1) % len(idx)]
            if cr(q[a], q[b], q[c]) <= 1e-14: continue
            o = [i for i in idx if i not in (a, b, c)]
            if any(cr(q[a], q[b], q[i]) >= 0 and cr(q[b], q[c], q[i]) >= 0 and cr(q[c], q[a], q[i]) >= 0 for i in o): continue
            out.append((a, b, c)); idx.pop(j); break
        else: break
    if len(idx) >= 3: out += [(idx[0], idx[i], idx[i + 1]) for i in range(1, len(idx) - 1)]
    return out
def soup(node, keys):
    """-> P (T,3,3) local positions, N, U, m, r, A (T,3) edge wear seed."""
    V = np.array([tuple(v) for v in node['v']], float); tri = []; fi = []; uv = []; Fk = {}
    for i, (f, u) in enumerate(zip(node['f'], node['uv'])): Fk.setdefault(len(f), []).append(i)
    for k, ids in Fk.items():
        F = np.array([node['f'][i] for i in ids]); U = np.array([[tuple(p) for p in node['uv'][i]] for i in ids], float)
        if k <= 4: T = [(0, 1, 2)] if k == 3 else [(0, 1, 2), (0, 2, 3)]; [(tri.append(F[:, t]), uv.append(U[:, t]), fi.append(np.array(ids))) for t in map(list, T)]
        else:
            for j, i in enumerate(ids):
                t = np.array(earclip(V[F[j]])); 
                if len(t): tri.append(F[j][t]); uv.append(U[j][t]); fi.append(np.full(len(t), i))
    T = np.concatenate(tri); U = np.concatenate(uv); fi = np.concatenate(fi); P = V[T]; n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); ar = np.linalg.norm(n, axis=1); ok = ar > 1e-11; T, U, fi, P, n, ar = T[ok], U[ok], fi[ok], P[ok], n[ok], ar[ok]; fn = n / ar[:, None]
    N, conv = normals(V, T, fn, ar); sz = np.sqrt(ar); A = np.clip((conv - .12) / .3, 0, 1) * np.clip(.05 / (sz[:, None] + 1e-6), .22, 1)
    m = np.array([keys.setdefault(node['m'][i], len(keys)) for i in range(len(node['m']))])[fi]; r = np.array(node['c'], float)[fi]; sm = np.array(node['sm'], bool)[fi]; N[~sm] = fn[~sm][:, None]; return P, N, U, m, r, A
def normals(V, T, fn, ar, ang=38):
    """Corner normals: faces round a vertex that turn less than ang are smoothed together. Also convexity per corner."""
    P = V[T]
    nT = len(T); cv = T.ravel(); cf = np.repeat(np.arange(nT), 3); o = np.argsort(cv, kind='stable'); sv = cv[o]; sf = cf[o]; st = np.flatnonzero(np.r_[True, sv[1:] != sv[:-1]]); ln = np.diff(np.r_[st, len(sv)]); N = np.repeat(fn[:, None], 3, 1).reshape(-1, 3); acc = np.zeros((len(cv), 3)); cen = P.mean(1); conv = np.zeros(len(cv)); cs = math.cos(math.radians(ang))
    for L in np.unique(ln):
        s = st[ln == L]; idx = s[:, None] + np.arange(L)
        for B in np.array_split(np.arange(len(s)), max(1, len(s) * L * L // 3000000 + 1)):
            I = idx[B]; f = sf[I]; a = fn[f]; d = np.einsum('ijk,ilk->ijl', a, a); w = (d > cs) * np.minimum(ar[f], 1.)[:, None, :]; acc[o[I]] = np.einsum('ijl,ilk->ijk', w, a); v = V[sv[I[:, 0]]]; e = cen[f] - v[:, None]; e /= np.linalg.norm(e, axis=2, keepdims=True) + 1e-9; nm = a.mean(1); nm /= np.linalg.norm(nm, axis=1, keepdims=True) + 1e-9; conv[o[I]] = -(e * nm[:, None]).sum(2).mean(1)[:, None]
    return (acc / (np.linalg.norm(acc, axis=1, keepdims=True) + 1e-12)).reshape(-1, 3, 3), conv.reshape(-1, 3)
def warp(S, field, ang=38):
    """Moves the dense mesh by a displacement field(points) and works out its normals again."""
    P, N, U, m, r, A = S; q = P.reshape(-1, 3); k = np.c_[np.round(q / 2e-6), np.repeat(np.round(r * 1e7), 3)].astype(np.int64); _, f, iv = np.unique(k, axis=0, return_index=True, return_inverse=True); V = q[f]; V = V + field(V, np.repeat(r, 3)[f]); T = iv.ravel().reshape(-1, 3); P2 = V[T]; n = np.cross(P2[:, 1] - P2[:, 0], P2[:, 2] - P2[:, 0]); ar = np.linalg.norm(n, axis=1); fn = n / (ar[:, None] + 1e-15); flat = np.abs((N * fn[:, None]).sum(2) - 1).max(1) < 1e-9; N2, _ = normals(V, T, fn, ar, ang); return P2, N2, U, m, r, A
def densify(S, L, cap):
    """Splits every edge longer than L at its middle, all triangles alike, so no cracks."""
    for _ in range(12):
        P, N, U, m, r, A = S; e = np.linalg.norm(P - np.roll(P, -1, 1), axis=2) > L; k = e.sum(1)
        if not k.any() or len(P) > cap: break
        D = np.concatenate([P, N, U, A[..., None]], 2); M = (D + np.roll(D, -1, 1)) / 2; M[..., 3:6] /= np.linalg.norm(M[..., 3:6], axis=2, keepdims=True) + 1e-9; M[..., 8] *= .15; out = [D[k == 0]]; ii = [np.flatnonzero(k == 0)]
        def put(t, i): out.append(np.stack(t, 1)); ii.append(i)
        i = np.flatnonzero(k == 3); d, q = D[i], M[i]; [put(t, i) for t in ((d[:, 0], q[:, 0], q[:, 2]), (q[:, 0], d[:, 1], q[:, 1]), (q[:, 2], q[:, 1], d[:, 2]), (q[:, 0], q[:, 1], q[:, 2]))]
        for c in range(3):
            i = np.flatnonzero((k == 1) & e[:, c]); d, q = D[i], M[i]; a, b = (c + 1) % 3, (c + 2) % 3; put((d[:, c], q[:, c], d[:, b]), i); put((q[:, c], d[:, a], d[:, b]), i)
            i = np.flatnonzero((k == 2) & ~e[:, c]); d, q = D[i], M[i]; put((q[:, a], d[:, b], q[:, b]), i); put((d[:, c], d[:, a], q[:, a]), i); put((d[:, c], q[:, a], q[:, b]), i)
        D = np.concatenate(out); i = np.concatenate(ii); S = D[..., :3], D[..., 3:6], D[..., 6:8], m[i], r[i], D[..., 8]
    return S
def noise3(P, f, seed=0, oct_=4):
    """Cheap value noise 0..1 at points."""
    out = 0; amp = .5; tot = 0
    for o in range(oct_):
        q = P * f * 2 ** o + 17.3 * o + seed; i = np.floor(q).astype(np.int64); t = q - i; t = t * t * (3 - 2 * t); v = 0
        for c in range(8):
            d = np.array([c & 1, c >> 1 & 1, c >> 2 & 1]); j = i + d; h = (j[:, 0] * 73856093 ^ j[:, 1] * 19349663 ^ j[:, 2] * 83492791 ^ (o * 7919)) & 0xffffff; h = (h * 1103515245 + 12345 >> 8) & 0xffff; w = np.prod(np.where(d, t, 1 - t), 1); v = v + w * (h / 65535.)
        out = out + v * amp; tot += amp; amp *= .55
    return out / tot
def sm(x, a, b): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def occlusion(TP, Q, N, reach=1.4, dirs=72, ground=None, skip=None, pxmin=.012):
    """Share of the sky visible from points Q with normals N, counting blockers nearer than reach. Depth maps from many directions, on surface samples."""
    rg = np.random.default_rng(5); T = TP if skip is None else TP[~skip]; e1, e2 = T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]; ar = np.linalg.norm(np.cross(e1, e2), axis=1) / 2; tot = ar.sum(); px = max(pxmin, math.sqrt(tot / 1600000)); c = np.minimum(np.floor(ar / px ** 2 * 1.7 + rg.random(len(ar))).astype(int) + 1, 200000); I = np.repeat(np.arange(len(T)), c); a = np.sqrt(rg.random(len(I)))[:, None]; b = rg.random(len(I))[:, None]; S = (T[I, 0] * (1 - a) + T[I, 1] * a * (1 - b) + T[I, 2] * a * b).astype('f4'); lo = S.min(0) - px * 4; hi = S.max(0) + px * 4
    vis = np.zeros(len(Q)); wt = np.zeros(len(Q)) + 1e-6; q0 = (Q + N * px * 1.4).astype('f4')
    slab = max(.0012, min(.02, px * 1.7))
    for k in range(dirs):
        z = 1 - 2 * (k + .5) / dirs; ph = k * 2.399963; s = math.sqrt(1 - z * z); d = np.array([s * math.cos(ph), s * math.sin(ph), z], 'f4'); x = np.cross(d, [0, 0, 1.] if abs(d[2]) < .9 else [1., 0, 0]); x = (x / np.linalg.norm(x)).astype('f4'); y = np.cross(d, x).astype('f4'); w = N @ d; use = w > .02
        if not use.any(): continue
        u, v, h = S @ x, S @ y, S @ d; u0, v0 = u.min(), v.min(); W = int((u.max() - u0) / px) + 2; H = int((v.max() - v0) / px) + 2; i = ((v - v0) / px).astype(np.int64) * W + ((u - u0) / px).astype(np.int64)
        # keep the blocker closest above each query: bucket by height slabs of size reach
        qs = q0[use]; qi = ((qs @ y - v0) / px).astype(np.int64).clip(0, H - 1) * W + ((qs @ x - u0) / px).astype(np.int64).clip(0, W - 1); qh = qs @ d; h0 = h.min(); K = i * 65536 + np.clip((h - h0) / slab, 0, 65535).astype(np.int64); K.sort(); t = qi * 65536 + np.clip((qh - h0) / slab + 1.6, 0, 65535).astype(np.int64); j = np.searchsorted(K, t); g = K[np.minimum(j, len(K) - 1)]; same = (g // 65536 == qi) & (j < len(K)); dist = np.where(same, (g - t) * slab + slab, 9e9); o = np.clip(1 - dist / reach, 0, 1) ** .6
        if ground is not None and d[2] < -.03: gd = (qs[:, 2] - ground) / -d[2]; o = np.maximum(o, np.clip(1 - gd / reach, 0, 1) * .8)
        vis[use] += w[use] * (1 - o); wt[use] += w[use]
    return vis / wt
def finish(b, target=160000, dust=.8, mud=1.2, ground=0., reach=1.3, lmin=.03, pxmin=.012, field=None, cavmin=0., ang=38):
    """Builder -> {node: arrays} with masks."""
    keys = {}; nodes = {k: n for k, n in b.nodes.items() if n['f']}; S = {k: soup(n, keys) for k, n in nodes.items()}; area = sum((np.linalg.norm(np.cross(s[0][:, 1] - s[0][:, 0], s[0][:, 2] - s[0][:, 0]), axis=1) / 2).sum() for s in S.values()); base = sum(len(s[0]) for s in S.values()); L = max(lmin, math.sqrt(area * 2 / target) * 1.25); names = list(keys); O = {k: np.array(tuple(n['o'])) for k, n in nodes.items()}
    for _ in range(4):
        D = {k: densify(s, L, max(len(s[0]) * 3, target * 3)) for k, s in S.items()}; n_ = sum(len(s[0]) for s in D.values())
        if n_ < max(target * 2.2, base * 1.6): break
        L *= max(1.25, min(2.5, (n_ / (target * 1.8)) ** .7))
    S = D
    if field: S = {k: warp(s, lambda v, r, k=k: field(v + O[k], r), ang) for k, s in S.items()}
    W = np.concatenate([s[0] + O[k] for k, s in S.items()]); mi = np.concatenate([s[3] for s in S.values()]); thin = np.array([names[i].partition('__')[0] in ('glass', 'window_lit', 'letter', 'letter_black', 'letter_red') for i in range(len(names))])[mi]; Q = W.reshape(-1, 3); N = np.concatenate([s[1] for s in S.values()]).reshape(-1, 3); Kq, inv = np.unique(np.round(np.c_[Q / min(.004, lmin * .3), N * 6]).astype(np.int32), axis=0, return_inverse=True); inv = inv.ravel(); first = np.zeros(len(Kq), int); first[inv] = np.arange(len(inv)); vis = occlusion(W, Q[first], N[first], reach, ground=ground, skip=thin, pxmin=pxmin)[inv]
    nz = noise3(Q, 1.6 / max(.2, min(1, mud))); g = -9e9 if ground is None else ground; low = 1 - sm(Q[:, 2] + nz * mud * .9, g + mud * .25, g + mud * 1.5); up = sm(N[:, 2], .4, .95); d = np.clip(dust * (low * .75 + up * .55 * (.35 + .65 * sm(vis, .2, .7)) + (1 - sm(vis, .15, .6)) * .25), 0, 1); cav = cavmin + (1 - cavmin) * sm(vis, .02, .92); out = {}; p = 0; nt = 0
    A = np.concatenate([s[5] for s in S.values()]).ravel(); tq = np.repeat(thin, 3); A = np.where(tq, 0, A); d = np.where(tq, d * .5, d); R = np.repeat(np.concatenate([s[4] for s in S.values()]), 3); C = (np.stack([R, cav, d, A], 1).clip(0, 1) * 255 + .5).astype('u1'); C[:, 1:] = C[:, 1:] // 6 * 6 + 2
    for k, s in S.items():
        n = len(s[0]) * 3; c = C[p:p + n]; p += n; prim = []
        for j in np.unique(s[3]):
            f = np.repeat(s[3] == j, 3); P_, N_, U_, C_ = s[0].reshape(-1, 3)[f], s[1].reshape(-1, 3)[f], s[2].reshape(-1, 2)[f], c[f]; q = np.empty(len(P_), [('p', 'i4', 3), ('n', 'i2', 3), ('u', 'i4', 2), ('c', 'u1', 4)]); q['p'] = np.round(P_ / 5e-5); q['n'] = np.round(N_ * 200); q['u'] = np.round(U_ * 20000); q['c'] = C_; _, fi, iv = np.unique(q.view(np.dtype((np.void, q.dtype.itemsize))).ravel(), return_index=True, return_inverse=True); iv = iv.ravel().reshape(-1, 3); ok = (iv[:, 0] != iv[:, 1]) & (iv[:, 1] != iv[:, 2]) & (iv[:, 0] != iv[:, 2]); prim.append((names[j], P_[fi], N_[fi], U_[fi], C_[fi], iv[ok])); nt += ok.sum()
        out[k] = prim
    return out, O, dict(tris=int(nt), base=base, edge=round(L, 3), lo=Q.min(0), hi=Q.max(0))
def glb(path, root, prims, O, parents, empties, boxes, matdef):
    """boxes: [(centre, size)] -> UCX_body_nn, UCX_<mesh>_nn, or one per piece. matdef(name) -> glTF material."""
    buf = bytearray(); views = []; acc = []; meshes = []; nodes = [dict(name=root, children=[])]; mats = []; ix = {}; nid = {}
    def put(a, comp, typ, target, mm=False, norm=False):
        while len(buf) % 4: buf.append(0)
        x = a.tobytes(); views.append(dict(buffer=0, byteOffset=len(buf), byteLength=len(x), target=target)); buf.extend(x); d = dict(bufferView=len(views) - 1, componentType=comp, count=len(a), type=typ)
        if mm: d['min'] = a.min(0).tolist(); d['max'] = a.max(0).tolist()
        if norm: d['normalized'] = True
        acc.append(d); return len(acc) - 1
    Y = lambda v: np.stack([v[..., 0], v[..., 2], -v[..., 1]], -1).astype('<f4')
    for k, pr in prims.items():
        ps = []
        for (m, P, N, U, C, T) in pr:
            if m not in ix: ix[m] = len(mats); mats.append(matdef(m))
            if mats[ix[m]].get('alphaMode') or 'emissiveFactor' in mats[ix[m]]: C = np.full_like(C, 255)   # glTF multiplies opacity by vertex alpha
            ps.append(dict(attributes=dict(POSITION=put(Y(P), 5126, 'VEC3', 34962, True), NORMAL=put(Y(N / (np.linalg.norm(N, axis=1, keepdims=True) + 1e-9)), 5126, 'VEC3', 34962), TEXCOORD_0=put(np.stack([U[:, 0], 1 - U[:, 1]], 1).astype('<f4'), 5126, 'VEC2', 34962), COLOR_0=put(C, 5121, 'VEC4', 34962, norm=True)), indices=put(T.astype('<u4').ravel(), 5125, 'SCALAR', 34963), material=ix[m]))
        nid[k] = len(nodes); meshes.append(dict(name=k, primitives=ps)); o = O[k] - (O[parents[k]] if parents.get(k) in prims else 0); nodes.append(dict(name=k, mesh=len(meshes) - 1, translation=Y(np.asarray(o, float)).tolist()))
    for k in prims: p = parents.get(k); nodes[nid[p] if p in nid else 0].setdefault('children', []).append(nid[k])
    for n, p in empties: nodes[0]['children'].append(len(nodes)); nodes.append(dict(name=n, translation=Y(np.array(tuple(p), float)).tolist()))
    for i, (c, z) in enumerate(boxes):
        c, z = np.array(tuple(c)), np.array(tuple(z)); V = np.array([c + z / 2 * [x, y, w] for x in (-1, 1) for y in (-1, 1) for w in (-1, 1)]); T = np.array([[0, 1, 3], [0, 3, 2], [4, 6, 7], [4, 7, 5], [0, 4, 5], [0, 5, 1], [2, 3, 7], [2, 7, 6], [0, 2, 6], [0, 6, 4], [1, 5, 7], [1, 7, 3]]); nm = f'UCX_body_{i + 1:02d}' if 'body' in prims else f'UCX_{list(prims)[0]}_{i + 1:02d}' if len(prims) == 1 else f'UCX_{list(prims)[i]}_01'; meshes.append(dict(name=nm, primitives=[dict(attributes=dict(POSITION=put(Y(V), 5126, 'VEC3', 34962, True)), indices=put(T.astype('<u4').ravel(), 5125, 'SCALAR', 34963))])); nodes[0]['children'].append(len(nodes)); nodes.append(dict(name=nm, mesh=len(meshes) - 1))
    js = dict(asset=dict(version='2.0', generator='bonnie-clyde rail kit'), scene=0, scenes=[dict(nodes=[0])], nodes=nodes, meshes=meshes, materials=mats, accessors=acc, bufferViews=views, buffers=[dict(byteLength=len(buf))]); j = json.dumps(js, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4); buf += b'\0' * (-len(buf) % 4); os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f: f.write(struct.pack('<III', 0x46546C67, 2, 28 + len(j) + len(buf)) + struct.pack('<II', len(j), 0x4E4F534A) + j + struct.pack('<II', len(buf), 0x004E4942)); f.write(buf)
