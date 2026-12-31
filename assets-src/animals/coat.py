"""The mesh of the game and its pictures: thinned skin, unwrapped, every picture point painted from its place on the body. Horse and mule share mesh, layout and weights."""
import os, sys, pickle, hashlib
from field import *
import shape, rig
from scipy.spatial import cKDTree
HERE = os.path.dirname(os.path.abspath(__file__)); TMP = os.path.join(HERE, '..', '..', '.tmp', 'animals')
def kept(name, make):
    """remembers a result until one of the sources changes"""
    os.makedirs(TMP, exist_ok=True); k = hashlib.sha1(b''.join(open(os.path.join(HERE, f), 'rb').read() for f in ('field.py', 'shape.py', 'rig.py'))).hexdigest()[:10]; f = os.path.join(TMP, f'{name}_{k}.pkl')
    if os.path.exists(f): return pickle.load(open(f, 'rb'))
    r = make(); pickle.dump(r, open(f, 'wb')); return r
def high(): 
    def make(): P, F = shape.body(.004); return P, F, rig.weights(P, F)
    return kept('high', make)
def low(tris):
    """thinned to about so many triangles, the head less than the rest; with uv per corner"""
    def make():
        import bpy, clay, kit
        P, F, W = high(); kit.reset(); o = clay.show('low', P, F, kit.material('skin')); head = W[:, [rig.NAMES.index(n) for n in ('head', 'jaw', 'lip', 'ear_l', 'ear_r')]].sum(1); hoof = sum(W[:, i] for i, n in enumerate(rig.NAMES) if 'hoof' in n or 'pastern' in n)
        g = o.vertex_groups.new(name='keep'); q = np.round(np.clip(1 - .85 * head - .45 * hoof, 0, 1), 1)
        for v in np.unique(q): g.add(np.where(q == v)[0].tolist(), float(v), 'REPLACE')
        d = o.modifiers.new('d', 'DECIMATE'); d.ratio = tris / (2 * len(F)); d.use_collapse_triangulate = True; d.vertex_group = 'keep'; d.vertex_group_factor = 1.; kit.apply_modifiers(o); kit.select([o])
        bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=1.13, island_margin=.001, area_weight=.3, correct_aspect=False); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.average_islands_scale(); bpy.ops.uv.pack_islands(shape_method='CONCAVE', margin_method='FRACTION', margin=.0015, rotate=True); bpy.ops.object.mode_set(mode='OBJECT')
        me = o.data; n = len(me.vertices); co = np.empty(n * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3); f = np.empty(len(me.loops), 'i4'); me.loops.foreach_get('vertex_index', f); uv = np.empty(len(me.loops) * 2); me.uv_layers[0].data.foreach_get('uv', uv); L = np.stack([-co[:, 1], co[:, 0], co[:, 2]], 1); t = cKDTree(P); d_, i = t.query(L, k=4); w = 1 / (d_ + 1e-4); w /= w.sum(1, keepdims=True); Wl = (W[i] * w[..., None]).sum(1); c = np.sort(Wl, 1)[:, -5][:, None]; Wl[Wl <= c] = 0; Wl /= Wl.sum(1, keepdims=True); print('low', len(f) // 3, 'triangles'); return L, f.reshape(-1, 3), uv.reshape(-1, 3, 2), Wl
    def clean():
        L, F, uv, W = kept(f'low5_{tris}', make); ids, _ = raster(uv, 2048); c = uv.mean(1) * 2048; k = np.arange(len(F)); own = ids[np.clip(c[:, 1].astype(int), 0, 2047), np.clip(c[:, 0].astype(int), 0, 2047)]; C = L[F].mean(1); bad = (own != k) & (own >= 0) & (np.linalg.norm(C[np.maximum(own, 0)] - C, axis=1) > .02); good = np.where(~bad)[0]
        _, j = cKDTree(C[good]).query(C[bad]); uv = uv.copy(); print('triangles that shared their place in the picture:', bad.sum())
        for t, g in zip(np.where(bad)[0], good[j]): uv[t] = [uv[g][np.linalg.norm(L[F[g]] - p, axis=1).argmin()] * .5 + uv[g].mean(0) * .5 + i * 1e-4 for i, p in enumerate(L[F[t]])]
        return L, F, uv, W
    return kept(f'clean5_{tris}', clean)
def raster(uv, size):
    """for every picture point: triangle (-1 outside) and barycentric weights"""
    ids = np.full((size, size), -1, 'i4'); bc = np.zeros((size, size, 3), 'f4'); q = uv * size - .5
    for k, (a, b, c) in enumerate(q):
        lo = np.maximum(np.floor(np.minimum(np.minimum(a, b), c)).astype(int), 0); hi = np.minimum(np.ceil(np.maximum(np.maximum(a, b), c)).astype(int) + 1, size); D = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
        if abs(D) < 1e-12 or (hi <= lo).any(): continue
        x = np.arange(lo[0], hi[0])[None]; y = np.arange(lo[1], hi[1])[:, None]; v = ((x - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (y - a[1])) / D; w = ((b[0] - a[0]) * (y - a[1]) - (x - a[0]) * (b[1] - a[1])) / D; u = 1 - v - w; m = (u >= -1e-6) & (v >= -1e-6) & (w >= -1e-6)
        ids[lo[1]:hi[1], lo[0]:hi[0]][m] = k; bc[lo[1]:hi[1], lo[0]:hi[0]][m] = np.stack(np.broadcast_arrays(u, v, w), -1)[m]
    return ids, bc
def hash3(i): i = i.astype('u4'); h = i[..., 0] * np.uint32(73856093) ^ i[..., 1] * np.uint32(19349663) ^ i[..., 2] * np.uint32(83492791); h ^= h >> np.uint32(13); h *= np.uint32(1274126177); h ^= h >> np.uint32(16); return (h & np.uint32(0xffffff)).astype('f4') / 0xffffff
def noise(p, scale, oct=1):
    """smooth 3d noise, about -1..1"""
    r = 0; a = 1.; t = 0
    for o in range(oct):
        q = p * (scale * 2 ** o) + 91.7 * (o + 1); i = np.floor(q).astype('i4'); f = (q - i).astype('f4'); f = f * f * (3 - 2 * f); v = 0
        for c in range(8): k = A([c & 1, c >> 1 & 1, c >> 2]); v = v + hash3(i + k) * np.prod(np.where(k, f, 1 - f), -1)
        r = r + a * (v * 2 - 1); t += a; a *= .5
    return r / t
def flow(P):
    """which way the hair lies: back and down on the body, down the face and legs, forwards up in the flank"""
    d = np.zeros_like(P); r = P[:, [0, 2]] - shape.POLL; S = r @ shape.Ui; hd = smoothstep(1.52, 1.68, P[:, 2]) * smoothstep(.98, 1.10, P[:, 0]); leg = smoothstep(.95, .75, P[:, 2]); fl = np.exp(-((P[:, 0] + .33) ** 2 + (P[:, 2] - 1.12) ** 2) / .012)
    d[:, 0] = -1 + .9 * leg + 1.6 * fl; d[:, 2] = -.55 - 1.5 * leg + 1.3 * fl; d[:, 0] = d[:, 0] * (1 - hd) + shape.U[0] * hd; d[:, 2] = d[:, 2] * (1 - hd) + shape.U[1] * hd; return d
COATS = dict( # linear colours: body, dark parts, belly, mane, skin of the nose
 bay=dict(body=(.135, .046, .017), light=(.23, .095, .042), dark=(.013, .009, .007), hair=(.012, .009, .008), nose=(.030, .022, .018), points=1., dapple=.10, grey=0, white=.9),
 grey=dict(body=(.235, .232, .228), light=(.40, .39, .37), dark=(.050, .051, .055), hair=(.25, .24, .22), nose=(.055, .048, .046), points=.85, dapple=1., grey=1, white=0),
 mule=dict(body=(.082, .036, .018), light=(.27, .17, .095), dark=(.017, .012, .010), hair=(.013, .010, .009), nose=(.30, .21, .14), points=.7, dapple=.05, grey=0, white=0))
def paint(name, size=2048, tris=22000):
    """pictures of one coat: dict(rgb, rough, nrm (OpenGL, green up), ao), all painted on the shape of the horse, so that they fit the mule as well"""
    c = COATS[name]; L, F, uv, W = low(tris); ids, bc = kept(f'raster5_{tris}_{size}', lambda: raster(uv, size)); m = ids >= 0; t = ids[m]; b = bc[m][..., None]; P = (L[F[t]] * b).sum(1); HP, HF, HW = high(); HN = normals(HP, HF); _, near = cKDTree(HP).query(P, k=3, workers=-1); N = HN[near].mean(1); N /= np.linalg.norm(N, axis=1, keepdims=True); LN = normals(L, F)
    if name == 'mule': MP, _ = kept('mulehigh', lambda: rig.reshape(HP, HW)); ML = kept(f'mulelow6_{tris}', lambda: rig.reshape(np.concatenate([L, HP]), np.concatenate([W, HW]), quiet=True)[0][:len(L)]); N = normals(MP, HF)[near].mean(1); N /= np.linalg.norm(N, axis=1, keepdims=True); LN = normals(ML, F); base = ML
    else: base = L
    # hair: white noise smeared along the way it lies
    Fl = flow(P); Fl -= N * (Fl * N).sum(1, keepdims=True); Fl /= np.maximum(np.linalg.norm(Fl, axis=1, keepdims=True), 1e-6); X = np.cross(N, Fl); Fl = Fl + X * .35 * noise(P, 14.)[:, None]
    def hairs(p, cell, length, steps): return sum(hash3(np.floor((p + Fl * (k / steps - .5) * length) / cell).astype('i4')) for k in range(steps + 1)) / (steps + 1)
    def hair(p): return .65 * hairs(p, .0011, .016, 13) + .35 * hairs(p + 3.1, .0024, .034, 11)
    a = hair(P); gx = hair(P + X * .0008) - hair(P - X * .0008)
    x = np.abs(P[:, 1]); f, z = P[:, 0], P[:, 2]; r = P[:, [0, 2]] - shape.POLL; S, Q = r @ shape.Ui, r @ shape.Wi; I = {n: i for i, n in enumerate(rig.NAMES)}; w = (W[F[t]] * b).sum(1); part = lambda *k: sum(w[:, i] for n, i in I.items() if any(n.startswith(q) for q in k)); head = part('head', 'jaw', 'lip', 'ear'); hoof = part('fore_hoof', 'hind_hoof') + part('fore_pastern', 'hind_pastern'); front = f > 0
    big, mid, small = noise(P, 3.2, 2), noise(P, 11., 2), noise(P, 48., 2); wob = .03 * mid + .012 * small
    B, Li, D = (A(c[k])[None] for k in ('body', 'light', 'dark')); low_ = smoothstep(1.02, .82, z + wob) * smoothstep(.6, -.3, N[:, 2] + .4); col = B * (1 + .20 * big[:, None] + .10 * mid[:, None]); col = col + (Li - col) * np.clip(.65 * low_ * smoothstep(.62, .84, z + wob) + .30 * smoothstep(.12, .0, x) * (N[:, 2] < -.2), 0, 1)[:, None]
    # dapples: a net of darker hair round light patches, on barrel and quarters
    cell = lambda P, s: (lambda q: (lambda i: np.min([np.linalg.norm(q - (i + k + np.stack([hash3(i + k + 7), hash3(i + k + 31), hash3(i + k + 77)], -1) * .8 + .1), axis=-1) for k in np.stack(np.meshgrid(*[(-1, 0, 1)] * 3, indexing='ij'), -1).reshape(-1, 3)], 0))(np.floor(q).astype('i4')))(P * s)
    if c['dapple'] > .02: q = P + .012 * np.stack([noise(P + 5, 22.), noise(P + 17, 22.), noise(P + 29, 22.)], 1); pick = smoothstep(-.35, .35, noise(P + 41, 4.5)); dp = (smoothstep(.10, .95, cell(q, 12.) + .16 * mid) * pick + smoothstep(.10, .95, cell(q + 3.3, 19.) + .16 * mid) * (1 - pick)) * np.clip(.55 + .75 * noise(P + 60, 5., 2), .1, 1.1); where = np.clip(smoothstep(.72, .95, z) * smoothstep(1.75, 1.35, z + f * .1) * smoothstep(.34, .12, f + .25 * wob) * (.55 + .45 * smoothstep(.0, -.35, f)), 0, 1) * c['dapple']; col = col * (1 + (.22 - .72 * dp) * where)[:, None]
    if c['grey']: col = col * (1 + .75 * np.clip(smoothstep(.55, 1.0, f) + .3 * big, 0, 1.2))[:, None] # the head turns white first
    leg = np.where(front, smoothstep(.70, .50, z + wob), smoothstep(.80, .60, z + wob)) * c['points']; col = col + (D - col) * np.clip(leg, 0, 1)[:, None]
    ne = np.clip(smoothstep(.50, .60, S + wob * .6) * head, 0, 1); rims = np.linalg.norm(P * [1, 0, 1] + np.stack([0 * x, x, 0 * x], 1) - A(shape.EYE['c']), axis=1); eye = smoothstep(.052, .034, rims + wob * .15)
    if name == 'mule': col = col + (A([.33, .24, .16]) - col) * np.clip(ne * .9 + smoothstep(.068, .045, rims + wob * .2) * .32, 0, 1)[:, None]; ne2 = smoothstep(.62, .66, S + wob * .3) * head; col = col + (A([.045, .034, .030]) - col) * ne2[:, None] * .8
    else: col = col + (A(c['nose']) - col) * (ne * .92)[:, None]
    col = col + (A([.012, .009, .008]) - col) * (smoothstep(.038, .031, rims) * .9)[:, None]
    ear = part('ear'); col = col + (D * 1.2 - col) * (ear * np.clip(.35 + smoothstep(-.12, -.17, S), 0, 1) * (.4 + .6 * c['points']))[:, None]
    if c['white'] > 0: # a star that runs into a thin stripe, one white sock behind
        st = smoothstep(.010, -.006, np.sqrt(((S - .155) / 1.5) ** 2 + P[:, 1] ** 2) - .030 + wob * .5) + smoothstep(.006, -.004, np.abs(P[:, 1] - .006) - .009 - .006 * noise(P, 9.) + wob * .15) * smoothstep(.17, .20, S) * smoothstep(.50, .44, S); st = np.clip(st, 0, 1) * (Q < .06) * head; sock = smoothstep(.27, .22, z + wob * 1.2) * (P[:, 1] > 0) * (f < 0) * (z > .06); col = col + (A([.60, .56, .50]) - col) * np.clip(st + sock, 0, 1)[:, None]
    if name in ('bay', 'mule'): back = smoothstep(.030, .008, x + wob * .2) * smoothstep(1.3, 1.5, z) * smoothstep(.5, .3, f) * (N[:, 2] > .5); col = col * (1 - .45 * back)[:, None]
    dock = part('tail') * smoothstep(1.42, 1.32, z + wob); col = col + (A(c['hair']) - col) * dock[:, None]
    # hoof: horn with rings, no hair. Its upper edge is the coronet
    edge = np.interp(f, [.49, .62] if False else [-.75, -.62], [.050, .092]); edge = np.where(front, np.interp(f, [.49, .62], [.050, .094]), edge); hf = smoothstep(edge + .004, edge - .002, z) * (hoof > .3); rings = noise(np.stack([f * .3, x * .3, z * 3], 1), 60., 2); horn = A([.050, .038, .030])[None] * (1 + .35 * rings[:, None] + .25 * small[:, None]); col = col + (horn - col) * hf[:, None]
    fur = 1 - np.clip(hf + ne * .75 + smoothstep(.038, .032, rims), 0, 1); col = col * (1 + (a - .5)[:, None] * 1.5 * fur[:, None])
    # sweat where harness rubs, darker and slick; dust and mud rise from the road
    straps = [smoothstep(.075, .030, np.abs(f - .13 + .4 * wob)), smoothstep(.13, .05, np.abs((f - .60) * .80 + (z - 1.33) * .33 - .03 + .6 * wob))]; sw = np.zeros(len(P)); 
    for s in straps: sw = np.maximum(sw, relaxed(s, mid, small))
    sw = sw * (z > .70) * (z < 1.62) * (1 - head) * (f > -.2); flank = np.exp(-((f + .33) ** 2 + (z - 1.0) ** 2) / .010) * .6; sw = np.clip(np.maximum(sw, flank) * (.65 + .5 * mid), 0, 1) * fur; col = col * (1 - .42 * sw)[:, None]
    # hair rubbed short and pale under the edge of the collar and along the traces
    tr = .985 - .235 * (.72 - f); rub = np.exp(-((z - tr) / .022) ** 2) * smoothstep(-.70, -.55, f) * smoothstep(.62, .50, f) + 1.1 * np.exp(-(((f - .60) * .86 + (z - 1.28) * .51 + .015) / .020) ** 2) * smoothstep(.98, 1.05, z) * smoothstep(1.50, 1.35, z); rub = np.clip(rub * (.45 + .9 * noise(P + 13, 16., 2)), 0, .75) * fur * (N[:, 1] * np.sign(P[:, 1]) > .25); col = col + (A([.17, .125, .09]) * (1 + 1.2 * c['grey']) - col) * (rub * .62)[:, None]
    dust = np.clip(1.25 * smoothstep(.62, .04, z + .16 * mid + .05 * small) ** 1.5 * (.75 + .4 * small) + .34 * smoothstep(.25, .95, N[:, 2]) * (z > 1.2) * (1 - head) * (.55 + .8 * mid + .3 * small) + .10 + .05 * mid, 0, .82); DU = A([.27, .195, .125]); col = col + (DU - col) * (dust * (.62 + .5 * (a - .5) * 2 * fur))[:, None].clip(0, .8)
    rough = .70 + .10 * (a - .5) * 2 * fur - .07 * sw + .22 * dust + .05 * small; rough = rough + (.42 - rough) * (ne * .7 * (1 - dust)) + .0; rough = np.where(hf > .5, .55 + .25 * dust, rough); inn = smoothstep(.55, .59, S) * head
    # shade in the folds from how far the high surface lies under its own smoothed self
    cav = kept('cavity', lambda: ((relax(HF, HP, 60) - HP) * HN).sum(1)); ao = np.clip(1 - 38 * np.maximum(cav[near].mean(1), 0), .35, 1); mouth = ao; col = col * (.55 + .45 * ao)[:, None]
    # normals into the frame of the thinned mesh
    T0, T1, T2 = (base[F[:, i]] for i in range(3)); e1, e2 = T1 - T0, T2 - T0; d1, d2 = uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0]; det = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]; det = np.where(np.abs(det) < 1e-12, 1e-12, det)[:, None]; Tt = (e1 * d2[:, 1:] - e2 * d1[:, 1:]) / det
    key = np.concatenate([F.ravel()[:, None].astype('f8'), np.round(uv.reshape(-1, 2), 6)], 1); _, inv = np.unique(key, axis=0, return_inverse=True); inv = inv.ravel(); acc = np.stack([np.bincount(inv, np.repeat(Tt[:, i], 3)) for i in range(3)], 1); Tc = acc[inv].reshape(-1, 3, 3); Tp = (Tc[t] * b).sum(1); Np = (LN[F[t]] * b).sum(1); Np /= np.linalg.norm(Np, axis=1, keepdims=True); Tp -= Np * (Tp * Np).sum(1, keepdims=True); Tp /= np.maximum(np.linalg.norm(Tp, axis=1, keepdims=True), 1e-9); Bp = np.cross(Np, Tp) * np.sign(det[t]); own = N - X * (gx * 1.1 * fur)[:, None] + (X * noise(P, 140., 2)[:, None] + Fl * noise(P + 9, 140., 2)[:, None]) * (.10 * ne * (1 - hf))[:, None] ; tn = np.stack([(own * Tp).sum(1), (own * Bp).sum(1), (own * Np).sum(1)], 1); tn[:, 2] = np.maximum(tn[:, 2], .15); tn /= np.linalg.norm(tn, axis=1, keepdims=True)
    out = {}; from scipy.ndimage import distance_transform_edt; ix = distance_transform_edt(~m, return_distances=False, return_indices=True)
    for k, v, z0 in (('rgb', np.clip(col, .002, .9), 0), ('rough', np.clip(rough, .2, .97), .7), ('nrm', tn, 0), ('ao', ao, 1)): im = np.zeros((size, size) + v.shape[1:], 'f4'); im[m] = v; out[k] = im[ix[0], ix[1]][::-1]
    return out
def relaxed(s, mid, small): return s * np.clip(.8 + .5 * mid + .3 * small, 0, 1)
def kept_picture(name, size, tris):
    k = hashlib.sha1(open(os.path.join(HERE, 'coat.py'), 'rb').read()).hexdigest()[:8]; return kept(f'paint_{name}_{size}_{tris}_{k}', lambda: paint(name, size, tris))
