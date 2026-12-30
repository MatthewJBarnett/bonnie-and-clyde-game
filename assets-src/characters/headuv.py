"""One UV layout shared by every head, computed on the neutral head and cached."""
from headmesh import *; from uvs import *; import os
CACHE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '.tmp', 'head_uv.npz')
def layout(force=False):
    """returns dict(uv (faces,4,2) 0..1, part (faces), cm: centimetres per unit of uv at the face)"""
    if os.path.exists(CACHE) and not force: return dict(np.load(CACHE))
    M = build(dict(P0)); T, P = M['T'], M['P']; n0 = T.n; F0 = np.asarray(T.F); S = M['S']; cage = P[:n0] # the cage vertices come first after a subdivision
    # tag the cage faces: 1,2 ears; 3 inside of the mouth; 0 the rest
    m = np.zeros(n0, int); m[T.ring['ear_l'][1:]] = 1; m[T.earcap[0]] = 1; m[T.ring['ear_r'][1:]] = 2; m[T.earcap[1]] = 2; m[T.ring['mouth'][7:]] = 3; part = m[F0].max(1); part = np.where((part == 3) & ~(m[F0] == 3).all(1), 0, part)
    uv = np.zeros((len(F0), 4, 2)); cen = {1: (-1, 0), 2: (1, 0)}
    for p, nm, cap_ in ((1, 'ear_l', 0), (2, 'ear_r', 1)):
        r = T.ring[nm]; U = np.zeros((n0, 2)); q = polar(cage, r); U[r] = q; c = T.earcap[cap_]; kk = len(c) - 1; B = U[c]
        for a in range(1, kk):
            for b in range(1, kk): s, t = b / kk, a / kk; U[c[a, b]] = .5 * (B[a, 0] * (1 - s) + B[a, -1] * s + B[0, b] * (1 - t) + B[-1, b] * t)
        uv[part == p] = U[F0[part == p]]
    r = T.ring['mouth'][7:]; U = np.zeros((n0, 2)); U[r] = polar(cage, r); uv[part == 3] = U[F0[part == 3]]
    real = cage; cage = cage.copy()
    for e_, kx, ky, last in (('eye_l', .84, .55, 9), ('eye_r', .84, .55, 9), ('mouth', .80, .45, 7)): # flat stand-ins for the parts that turn inwards: rings closing in on a slit
        r = T.ring[e_]; o = cage[r[1]].copy(); c_ = o.mean(0); L_ = [0.]
        for k_ in range(2, last + 1): L_.append(L_[-1] + np.linalg.norm(real[r[k_]] - real[r[k_ - 1]], axis=1).mean())
        L_ = np.array(L_) / L_[-1]
        for k_ in range(2, last + 1): t_ = L_[k_ - 1]; cage[r[k_]] = c_ + (o - c_) * A(1 + (kx - 1) * t_, 1 + (kx - 1) * t_, 1 + (ky - 1) * t_) + A(0, .3 * t_, 0)
    # main island, cut down the back and over the crown
    ro = np.zeros(n0, bool)
    for e_ in ('eye_l', 'eye_r', 'mouth'): ro[T.ring[e_][2:]] = True
    main = part == 0; f = F0[main]; ids = T.ids; hc = HALF; cr = T.crown; k = len(cr) - 1; back = list(ids[ids[:, hc] >= 0][:, hc]); cv = cage[f].mean(1)
    # crown line at x=0
    mid = [v for v in cr.ravel() if abs(cage[v, 0]) < 1e-3 and cage[v, 1] < 3.0]; seam = set(back) | set(mid); mp = np.arange(n0); extra = {}
    for v in seam: extra[v] = n0 + len(extra)
    f2 = f.copy(); right = cv[:, 0] < 0
    end = max(mid, key=lambda v: cage[v, 1])
    for i in np.where(right)[0]:
        for j in range(4):
            v = f[i, j]
            if v in extra and v != end: f2[i, j] = extra[v]
    P2 = np.concatenate([cage, cage[list(extra)]]) if extra else cage; an = np.arctan2(P2[:, 0], P2[:, 1] + .5); an[n0:] = -np.pi; isb = np.zeros(len(P2), bool); isb[list(seam)] = True; an[isb] = np.pi; an[end] = 0
    z = P2[:, 2].copy(); r3 = np.hypot(P2[:, 0], P2[:, 1]); hi = z > 4.5; z = np.where(hi, 4.5 + 9 * np.arctan2(z - 4.5, r3 + 1e-6), z); U0 = np.stack([an * 8.6 * np.where(hi, np.maximum(.35, np.cos(np.clip((z - 4.5) / 9, 0, 1.4))), 1), z], 1)
    f0 = f2; cap_ = [] # close the slits so that the flattening cannot cross them
    for e_, last in (('eye_l', 9), ('eye_r', 9), ('mouth', 7)):
        l = T.ring[e_][last]; m_ = len(l); b0 = {'eye_l': 3, 'eye_r': 3, 'mouth': 5}[e_] ; w_ = {'eye_l': 7, 'eye_r': 7, 'mouth': 16}[e_]
        z_ = np.argsort(cage[l, 0]); st = int(z_[0]); up = [l[(st - q) % m_] for q in range(m_ // 2 + 1)]; dn = [l[(st + q) % m_] for q in range(m_ // 2 + 1)]
        cap_ += [(dn[q], dn[q + 1], up[q + 1], up[q]) for q in range(m_ // 2)]
    f2 = np.concatenate([f2, np.array(cap_)]); used, inv = np.unique(f2, return_inverse=True); Um = arap(P2[used], inv.reshape(f2.shape), tutte(P2[used], inv.reshape(f2.shape)), 250); Um -= Um[np.where(used == ids[ROW(0), 0])[0][0]] if ids[ROW(0), 0] in used else 0
    a = P2[used]; fr = np.argsort(np.abs(a[:, 0]) + np.abs(a[:, 1] - 9.7) + np.abs(a[:, 2] - 4))[0]; ch = np.argsort(np.abs(a[:, 0]) + np.abs(a[:, 1] - 9.8) + np.abs(a[:, 2] + 10.4))[0]; d = Um[fr] - Um[ch]; g = math.atan2(d[0], d[1]); Um = Um @ A([[math.cos(g), math.sin(g)], [-math.sin(g), math.cos(g)]]); Um[:, 0] -= Um[fr, 0]
    sgn = np.sign(Um[np.argmax(a[:, 0] * (a[:, 2] > -1)), 0]); print('mirror', sgn); Um[:, 0] *= sgn
    # give the face more room than the scalp and neck
    x = Um[:, 0]; L0 = 11.; Um[:, 0] = np.sign(x) * np.where(np.abs(x) < L0, np.abs(x), L0 + (np.abs(x) - L0) * .52); y = Um[:, 1]; y0 = Um[ch, 1] - 2; Um[:, 1] = np.where(y < y0, y0 + (y - y0) * .52, y); yt = Um[fr, 1] + 2; y = Um[:, 1]; Um[:, 1] = np.where(y > yt, yt + (y - yt) * .55, y)
    uv[main] = Um[inv.reshape(f2.shape)][:len(f0)]; V2 = np.zeros((n0, 2)); ok_ = f0 < n0; V2[f0[ok_]] = uv[main][ok_]
    for e_, kx, ky, last in (('eye_l', .80, .10, 9), ('eye_r', .80, .10, 9), ('mouth', .86, .10, 7)): # now give the lips and lid edges their share
        r = T.ring[e_]; o = V2[r[0]] * .25 + V2[r[1]] * .75; V2[r[1]] = o; c_ = o.mean(0); L_ = [0.]
        for k_ in range(2, last + 1): L_.append(L_[-1] + np.linalg.norm(real[r[k_]] - real[r[k_ - 1]], axis=1).mean())
        L_ = np.array(L_) / L_[-1]
        for k_ in range(2, last + 1): t_ = L_[k_ - 1]; V2[r[k_]] = c_ + (o - c_) * A(1 + (kx - 1) * t_, 1 + (ky - 1) * t_)
        rr_ = np.zeros(n0, bool); rr_[r[1:]] = True; q_ = main & rr_[F0].any(1); uv[q_] = V2[F0[q_]]
    lo, hi_ = Um.min(0), Um.max(0); print('main island', lo, hi_); W = max(hi_[0] - lo[0], hi_[1] - lo[1]); s = 1 / (W * 1.01)
    # pack: main centred; ears and mouth in the free corners at the bottom
    off = A(.5, .995) - A((lo[0] + hi_[0]) / 2, hi_[1]) * s; out = uv.copy(); out[part == 0] = uv[part == 0] * s + off
    np.savez('/tmp/_uvdbg.npz', uv=out, part=part)
    for p, c, sc in ((1, None, .70), (2, None, .70), (3, None, 0)):
        q = uv[part == p]; R = np.abs(q).max(); sc = sc or .10 / (R * s); rad = R * s * sc; c = {1: (1 - rad - .004, rad + .004), 2: (rad + .004, rad + .004), 3: (.5, rad + .004)}[p]; out[part == p] = q * s * sc + A(c)
    # to the fine mesh: every quad becomes four, bilinear
    e = (out + np.roll(out, -1, 1)) / 2; c = out.mean(1, keepdims=True); fine = np.concatenate([np.stack([out[:, i], e[:, i], c[:, 0], e[:, i - 1]], 1) for i in range(4)]); r = dict(uv=fine, part=np.tile(part, 4), cm=A(1 / s)); np.savez(CACHE, **r); return r
if __name__ == '__main__':
    from PIL import Image, ImageDraw
    r = layout(True); im = Image.new('RGB', (1100, 1100), 'white'); d = ImageDraw.Draw(im); print(r['cm'], r['uv'].min(), r['uv'].max())
    for q, p in zip(r['uv'], r['part']): d.polygon([(a * 1100, 1100 - b * 1100) for a, b in q], outline=('black', 'red', 'blue', 'green')[p])
    im.save(os.path.join(os.path.dirname(CACHE), '..', 'shots/blender/characters/uv.png'))
