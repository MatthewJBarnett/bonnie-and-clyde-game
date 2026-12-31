"""Working harness of 1933 for one animal: collar and hames, bridle with blinders and bit, back band, belly band, breeching, traces, yoke strap and reins.
Made on the horse; the mule wears it reshaped with the same weights. numpy only."""
from field import *
import shape, rig, coat, hair
from scipy.spatial import ConvexHull, cKDTree
h3 = shape.h3; unit = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
BAND = dict(leather=(.02, .23), collar=(.27, .48), wood=(.52, .63), steel=(.67, .78), brass=(.82, .88), rope=(.92, .98))
class Kit:
    def __init__(s, sides=1.): s.o = []; s.q = sides; s.far = sides < .6
    def add(s, P, F, uv, bind=None): s.o.append((np.asarray(P, 'f8'), np.asarray(F), np.asarray(uv, 'f8'), bind))
    def sweep(s, path, sec, mat, up, closed=False, bind=None, scale=None, tile=.25):
        """section (k,2): first number along `up` (away from the body), second across"""
        p = np.asarray(path, 'f8'); n = len(p); sec = np.asarray(sec, 'f8'); k = len(sec); T = unit(np.roll(p, -1, 0) - np.roll(p, 1, 0) if closed else np.gradient(p, axis=0)); u = np.broadcast_to(np.asarray(up, 'f8'), p.shape); u = unit(u - T * (u * T).sum(1, keepdims=True)); r = np.cross(T, u); sc = np.ones((n, 1, 2)) if scale is None else np.asarray(scale).reshape(n, 1, -1) * np.ones((1, 1, 2)); q = sec[None] * sc; P = p[:, None] + u[:, None] * q[..., :1] + r[:, None] * q[..., 1:]
        L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(np.concatenate([p, p[:1]]) if closed else p, axis=0), axis=1))] / tile; a, b = BAND[mat]; per = np.r_[0, np.cumsum(np.linalg.norm(np.roll(sec, -1, 0) - sec, axis=1))]; per /= per[-1]; F, U = [], []; m = n if closed else n - 1
        for i in range(m):
            for j in range(k): c = [(i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j)]; F.append([(x % n) * k + y % k for x, y in c]); U.append([(L[x], a + (b - a) * per[y]) for x, y in c])
        F, U = A(F), A(U); F = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]]); U = np.concatenate([U[:, [0, 1, 2]], U[:, [0, 2, 3]]]); P = P.reshape(-1, 3)
        if not closed: 
            for i, o in ((0, 1), (n - 1, -1)): f = A([(i * k, i * k + j, i * k + j + 1)[::o] for j in range(1, k - 1)]); F = np.concatenate([F, f]); U = np.concatenate([U, np.stack([np.zeros_like(f) + L[i], a + (b - a) * (.2 + .6 * (f % k) / k)], -1)])
        s.add(P, F, U, bind)
    def strap(s, path, out, w=.032, t=.005, bind=None, closed=False): s.sweep(path, [(0, -w * .6), (t * 1.6, 0), (0, w * .6)] if s.far else [(0, -w / 2), (t, -w * .42), (t, w * .42), (0, w / 2)] if s.q < 1 else [(0, -w / 2), (t * .8, -w / 2), (t, -w * .38), (t, w * .38), (t * .8, w / 2), (0, w / 2)], 'leather', out, closed, bind)
    def rod(s, path, r, mat, bind=None, closed=False, k=7, up=(.13, .21, .97), scale=None): k = max(3 if s.far else 4, int(k * s.q)); a = np.arange(k) / k * 2 * np.pi; s.sweep(path, np.stack([np.cos(a), np.sin(a)], 1) * r, mat, up, closed, bind, scale, .12)
    def ring(s, c, axis, R, r, mat='steel', bind=None, n=16, oval=1.):
        if s.far: return
        n = max(8, int(n * s.q)); x = unit(np.cross(axis, (.3, .2, .93))); y = unit(np.cross(axis, x)); a = np.arange(n) / n * 2 * np.pi; s.rod(A(c) + R * (np.cos(a)[:, None] * x + np.sin(a)[:, None] * y * oval), r, mat, bind, True, 6, axis)
    def plate(s, corners, nrm, t, mat, bind=None): # flat outline with thickness
        c = A(corners, 'f8'); n = unit(A(nrm, 'f8')); k = len(c); P = np.concatenate([c + n * t / 2, c - n * t / 2]); a, b = BAND[mat]; F = [(0, i, i + 1) for i in range(1, k - 1)] + [(k, k + i + 1, k + i) for i in range(1, k - 1)]; [F.extend([(i, k + i, k + (i + 1) % k), (i, k + (i + 1) % k, (i + 1) % k)]) for i in range(k)]; F = A(F); w = c - c.mean(0); e = unit(w[0]); g = np.cross(n, e); q = np.concatenate([w, w]); uv = np.stack([q @ e / .25, a + (b - a) * (.5 + .45 * np.clip(q @ g / np.abs(w @ g).max(), -1, 1))], 1); s.add(P, F, uv[F], bind)
_B = []
def bodypts():
    if not _B: P, F, W = coat.high(); _B.append((P, W))
    return _B[0]
def slice_(c, n, keep, up, m=48, off=.004, thick=.006):
    """a strap pulled tight round the body where the plane through c with normal n cuts it: closed path, outward directions; starts on top and runs down the left side"""
    P, W = bodypts(); n = unit(A(n, 'f8')); q = P[(np.abs((P - c) @ n) < thick) & keep(P)]; u = unit(A(up, 'f8') - n * (A(up, 'f8') @ n)); v = np.cross(n, u); v = v * (np.sign(v[1]) or 1); xy = np.stack([(q - c) @ v, (q - c) @ u], 1); h = xy[ConvexHull(xy).vertices]; h = np.concatenate([h, h[:1]]); t = np.r_[0, np.cumsum(np.linalg.norm(np.diff(h, axis=0), axis=1))]; f = np.linspace(0, t[-1], 400, endpoint=False); xy = np.stack([np.interp(f, t, h[:, i]) for i in (0, 1)], 1); ctr = xy.mean(0); a = np.arctan2(xy[:, 0] - ctr[0], xy[:, 1] - ctr[1]); o = np.argsort(a % (2 * np.pi)); xy = xy[o]; xy = gaussian_filter(xy, (4, 0), mode='wrap'); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(np.concatenate([xy, xy[:1]]), axis=0), axis=1))]; g = np.linspace(0, s[-1], m, endpoint=False); xy = np.stack([np.interp(g, s, np.r_[xy[:, i], xy[0, i]]) for i in (0, 1)], 1); t = np.roll(xy, -1, 0) - np.roll(xy, 1, 0); nn = unit(np.stack([t[:, 1], -t[:, 0]], 1)); nn *= np.sign((nn * (xy - ctr)).sum(1).mean()); xy = xy + nn * off; return c + xy[:, :1] * v + xy[:, 1:] * u, nn[:, :1] * v + nn[:, 1:] * u
def cling(path, off=.004, m=24, bone=None):
    """an open path drawn onto the skin"""
    P, W = bodypts(); p = spline(path, m); N = clingN()
    if bone: g = W[:, [rig.NAMES.index(b) for b in bone]].sum(1) > .6; P, N = P[g], N[g]
    t = cKDTree(P)
    for _ in range(2): d, i = t.query(p, k=10); c = P[i].mean(1); n = unit(N[i].mean(1)); p = p + n * ((c - p) * n).sum(1, keepdims=True)
    p = gaussian_filter(p, (1.2, 0), mode='nearest'); d, i = t.query(p, k=10); n = unit(N[i].mean(1)); return p + n * (off + np.maximum(((P[i] - p[:, None]) * n[:, None]).sum(2).max(1), 0) * .8)[:, None], n
_N = []
def clingN():
    if not _N: P, F, W = coat.high(); _N.append(relax(F, normals(P, F), 6))
    return _N[0]
HAME = {}
def harness(light=0):
    """light 0 near, 1 middle, 2 far. Returns (P, N, F, uv, W for motion, W for reshaping)"""
    q = (1., .7, .5)[light]; m = (1., .6, .22)[light]; K = Kit(q); I = {n: i for i, n in enumerate(rig.NAMES)}; M = lambda n: max(8, int(n * m)); trunk = lambda P: (P[:, 0] > -.9) & (P[:, 2] > .70)
    # ---- collar: leaning back at the top, stuffed, thick at the shoulder
    c = A([.665, 0, 1.24]); n = A([.86, 0, .51]); up = A([-.51, 0, .86]); path, out = slice_(c, n, lambda P: (P[:, 2] > .93) & (P[:, 0] > .3) & (np.abs(P[:, 1]) < .30), up, M(56), .034, .012); rel = (path - path.mean(0)) @ up; hh = (rel - rel.min()) / np.ptp(rel); fat = 1.0 + .45 * np.exp(-((hh - .33) / .26) ** 2) - .25 * hh ** 3; a = np.arange((14, 9, 5)[light]) / (14, 9, 5)[light] * 2 * np.pi; sec = np.stack([np.cos(a) * .038, np.sin(a) * .058 * (1 - .15 * np.cos(a))], 1); K.sweep(path, sec, 'collar', out, True, 'collar', fat)
    rim = path + out * (.020 * fat)[:, None] + n * .050 * fat[:, None]; light < 2 and K.rod(rim, .017, 'collar', 'collar', True, 9) # the thin roll in front: between both rolls lies the hame
    # ---- hames: bent ash with iron, brass balls on top, in the groove of the collar
    groove = path + out * (.040 * fat + .002)[:, None] + n * .026 * fat[:, None]; k = len(path)
    for s in (1, -1):
        i = np.where((path[:, 1] * s > .012) & (hh > .02))[0]; i = i[np.argsort(-hh[i])]; g = groove[i]; o = out[i]; top = g[0] + up * .13 + A([0, s * .016, 0]) + n * .01; g = np.concatenate([[top, g[0] + up * .06 + A([0, s * .010, 0])], g]); o = np.concatenate([[A([0, s, 0])] * 2, o]); g = spline(g, M(26)); o = unit(A([np.interp(np.linspace(0, 1, len(g)), np.linspace(0, 1, len(o)), o[:, j]) for j in range(3)]).T); w = np.interp(np.linspace(0, 1, len(g)), [0, .1, .3, .6, .9, 1], [.55, .8, 1, 1.15, .9, .7]); K.sweep(g, [(-.004, -.015), (.014, -.017), (.021, 0), (.014, .017), (-.004, .015)], 'wood', o, False, 'collar', w); light < 2 and K.sweep(g + o * .0215 * w[:, None], [(-.002, -.006), (.0025, -.006), (.0025, .006), (-.002, .006)], 'steel', o, False, 'collar')
        K.rod(np.stack([g[0] + up * d for d in (-.012, .002, .012, .022, .032, .036)]), .017, 'brass', 'collar', k=10, scale=[.4, .5, .95, 1, .6, .1])
        z = (g - path.mean(0)) @ up; ih = np.abs(z - (rel.min() + .66 * np.ptp(rel))).argmin(); rr = g[ih] + o[ih] * .045; K.ring(rr, unit(A([.9, 0, .4])), .024, .0042, 'brass', 'collar'); HAME[s] = rr; it = np.abs(z - (rel.min() + .27 * np.ptp(rel))).argmin(); tug = g[it] + o[it] * .032; K.plate([tug + n * a_ + up * b_ - o[it] * .006 for a_, b_ in ((-.035, -.022), (.012, -.024), (.012, .024), (-.035, .022))], o[it], .012, 'steel', 'collar'); HAME[s, 'tug'] = tug
    for hv in (.03, .97): j = np.abs(hh - hv).argmin(); e = path[j]; ends = [groove[np.argsort(np.abs(hh - hv) + 9 * (path[:, 1] * s <= .004))[:1 if light else 2]].mean(0) for s in (1, -1)]; K.strap(np.linspace(ends[0] + up * (.05 if hv > .5 else -.005), ends[1] + up * (.05 if hv > .5 else -.005), 6), up if hv > .5 else -up, .022, .004, 'collar')
    # ---- back band with pad, belly band
    f0 = .13; ring, o = slice_(A([f0, 0, 1.2]), (1, 0, .03), lambda P: P[:, 2] > .70, (0, 0, 1), M(56), .003); K.strap(ring, o, .045, .006, None, True); z = ring[:, 2]; j = np.where(z > z.max() - .10)[0]; j = j[np.argsort(ring[j, 1])]; K.sweep(ring[j] + o[j] * .008, [(-.006, -.055), (.008, -.050), (.013, 0), (.008, .050), (-.006, .055)], 'collar', o[j])
    # ---- traces: from the hame tug along the ribs to the singletree, leather with a chain at the end
    P, W = bodypts(); at = hair.surface()
    for s in (1, -1):
        sf = '_l' if s > 0 else '_r'; a = HAME[s, 'tug']; e = A([-1.22, s * .39, .70]); t = np.linspace(0, 1, M(40)); p = a + (e - a) * t[:, None]; x = at(p[:, 0], p[:, 2]); hug = np.where((p[:, 0] > -.80) & (x > .05), x + .012, 0); x = np.maximum(np.abs(p[:, 1]), hug); x = np.maximum.reduce([np.interp(t, [t[i], 1], [x[i], .39]) * (t >= t[i]) for i in range(0, len(t), 2)] + [np.interp(t, [0, t[i]], [abs(a[1]), x[i]]) * (t <= t[i]) for i in range(1, len(t), 2)] + [x]); x = gaussian_filter(x, 1.5 * m, mode='nearest'); x[-1] = .39; x[0] = abs(a[1]); p[:, 1] = s * x; HAME[s, 'trace'] = p; cut = np.where(t < .86)[0]; o = np.tile(A([0, s, .1]), (len(t), 1)); b = ('trace', sf); K.strap(p[cut], o[cut], .042, .009, b)
        T = unit(e - p[cut[-1]]); L = np.linalg.norm(e - p[cut[-1]]); nl = max(3, int(L / (.034 if light == 0 else .07)))
        if light < 2: [K.ring(p[cut[-1]] + T * L * (i + .5) / nl, unit(np.cross(T, (0, 0, 1) if i % 2 else (0, 1, 0))), L / nl * .42, .0042, 'steel', b, 10, 1.45 if False else 1.) for i in range(nl)]
        else: K.rod(np.linspace(p[cut[-1]], e, 3), .008, 'steel', b, k=4)
        i = np.abs(p[:, 0] - f0).argmin(); K.ring(p[i] + A([0, s * .010, 0]), (0, 1, 0), .026, .004, 'steel')
    # ---- breeching: broad strap round the quarters, hip straps over the croup, back strap to the collar, quarter straps forward under the belly
    c = A([-.50, 0, 1.10]); br, o = slice_(c, (-.06, 0, 1), lambda P: (P[:, 0] < -.30) & (P[:, 0] > -.95) & ~((np.abs(P[:, 1]) < .05) & (P[:, 0] < -.872)), (-1, 0, 0), 96, .020, .008); j = np.where(br[:, 0] < -.40)[0]; j = j[np.argsort(np.arctan2(br[j, 1], -(br[j, 0] + .40)))]; j = j[::2] if light else j; K.strap(br[j], o[j], .058, .008); ends = {np.sign(br[j[i], 1]): br[j[i]] for i in (0, -1)}
    top = lambda f: A([f, 0, np.interp(f, A(shape.TRUNK)[::-1, 0], A(shape.TRUNK)[::-1, 1])])
    for s in (1, -1):
        e = ends[s]; K.ring(e + A([0, s * .008, 0]), (0, 1, 0), .028, .0045, 'steel')
        for f1, x1 in ((-.46, e + A([-.02, 0, .02])), (-.62, br[j[np.abs(br[j, 0] + .74 + 9 * (br[j, 1] * s < 0)).argmin()]] + A([0, 0, .02]))): tp = top(f1); mid = (tp + x1) / 2 + A([0, s * .25, .10]); q_, n_ = cling([tp, tp + A([.0, s * .14, -.02]), mid, x1], .016, M(26)); K.strap(q_, n_, .028, .005)
        g = A([.02, s * .16, .745]); mid = (e + g) / 2 + A([.0, s * .04, -.02]); q_, n_ = cling([e, e + A([.12, s * .02, -.06]), mid, g], .009, M(26)); K.strap(q_, n_, .028, .005)
    q_, n_ = cling([top(f) for f in (-.66, -.50, -.30, -.05, .13, .30)], .004, M(24)); K.strap(q_, n_, .034, .005)
    # crupper-less: martingale from the belly band between the fore legs to the yoke strap
    y = A([.90, 0, .82]); q_ = spline([(.13, 0, ring[:, 2].min() - .006), (.40, 0, .735), (.66, 0, .765), (.84, 0, .80), tuple(y)], M(20)); K.strap(q_, A([0, 0, -1.]), .036, .006, 'yoke'); lowc = path[hh.argmin()]; K.strap(spline([lowc - A([0, 0, .03]), lowc + A([.06, 0, -.09]), y + A([0, 0, .01])], M(8)), A([1., 0, .3]), .030, .006, 'yoke'); K.ring(y, (0, 1, 0), .034, .0055, 'steel', 'yoke')
    # ---- bridle
    hd = lambda s_, q0, q1, x: A(h3(s_, q0 + (q1 - q0) * 0, x)); r2 = lambda P: P[:, [0, 2]] - shape.POLL; onhead = lambda P: (r2(P) @ shape.Ui > -.03) & (r2(P) @ shape.Wi < .36) & (P[:, 2] > 1.25) & (P[:, 0] > 1.0) & ~((r2(P) @ shape.Ui < .02) & (np.abs(P[:, 1]) > .055)); u3, w3 = A([shape.U[0], 0, shape.U[1]]), A([shape.W[0], 0, shape.W[1]]); Bh = 'head'
    nose, o = slice_(A(h3(.415, .09, 0)), u3, onhead, -w3, M(36), .003); K.strap(nose, o, .026, .005, Bh, True)
    brow, o = slice_(A(h3(.085, .09, 0)), unit(u3 - .12 * w3), onhead, -w3, 72, .003); j = np.where((brow - A(h3(.085, .115, 0))) @ w3 < 0)[0]; j = j[np.argsort(brow[j, 1])]; j = j[::3] if light else j; K.strap(brow[j], o[j], .024, .005, Bh); bits = {}
    for s in (1, -1):
        bit = A(h3(.525, .114, s * .078)); bits[s] = bit; crown = [h3(-.016, .062, 0), h3(-.008, .080, s * .045), h3(.045, .105, s * .092), h3(.14, .130, s * .108), h3(.26, .135, s * .10), h3(.40, .125, s * .076)]; q_, n_ = cling(crown, .005, M(26)); K.strap(np.concatenate([q_, [bit + A([0, s * .004, 0]) - u3 * .024]]), np.concatenate([n_, [A([0, s, 0])]]), .024, .005, Bh); K.ring(bit, (0, 1, 0), .030, .0046, 'steel', Bh)
        # blinder: square leather cup beside the eye, standing off at the front
        e = A(shape.EYE['c']) * [1, s, 1]; cen = e + A([0, s * .046, 0]) + u3 * .012 + w3 * .006; ax = unit(-w3 * .92 + A([0, s * .34, 0])); al = u3; hh_ = .062; ww = .060; co = [(-.95, -.75), (-.80, -1), (.80, -1), (.98, -.70), (.98, .62), (.62, 1), (-.62, 1), (-.95, .62)]; K.plate([cen + al * a_ * hh_ + ax * b_ * ww + A([0, s, 0]) * .006 * (1 - a_ * a_) for a_, b_ in co], np.cross(al, ax), .006, 'collar', Bh); K.strap(np.linspace(cen - al * hh_ * .9 + ax * ww * .7, A(h3(.02, .02, s * .02)), 6), A([0, s, 0]), .016, .004, Bh)
    lash, o = slice_(A(h3(.095, .20, 0)), unit(u3 * .70 - w3 * .71), lambda P: (r2(P) @ shape.Ui > -.05) & (r2(P) @ shape.Ui < .24) & (r2(P) @ shape.Wi < .34) & (P[:, 2] > 1.5) & ~((r2(P) @ shape.Ui < .02) & (np.abs(P[:, 1]) > .06) & (r2(P) @ shape.Wi < .07)), -w3, M(40), .004, .008); K.strap(lash, o, .018, .004, Bh, True)
    K.rod([bits[1], bits[-1]], .0065, 'steel', Bh)
    # ---- reins: bit, ring on the hame, along the back in a slack bow, to the hands
    for s in (1, -1):
        sf = '_l' if s > 0 else '_r'; r = HAME[s]; h = rig.JOINT['rein_hand' + sf]; b = rig.JOINT['rein_mid' + sf]; q1 = spline([bits[s] + A([-.03, s * .004, .004]), (bits[s] + r) / 2 + A([0, s * .045, -.035]), r], M(16)); x = at(q1[:, 0], q1[:, 2]); q1[:, 1] = s * np.maximum(np.abs(q1[:, 1]), np.where(q1[:, 0] < 1.02, x + .010, 0)); K.strap(q1, A([0, s, .2]), .021, .0035, ('rein1', sf)); q2 = spline([r, (r + b) / 2 + A([0, s * .03, -.01]), b, (b + h) / 2 + A([0, 0, -.045]), h], M(34)); K.strap(q2, A([0, s * .5, 1.]), .021, .0035, ('rein2', sf)); K.strap(h + np.outer(np.linspace(0, 1, 7), A([-.06, 0, -.34])) + np.outer(np.sin(np.linspace(0, 3, 7)), A([-.05, 0, 0])), A([0, 1., 0]), .021, .0035, ('hand', sf))
    # ---- together, with weights
    P, F, U, Wt, Ws = [], [], [], [], []; k = 0; nb = len(rig.NAMES); one = lambda n, w: np.eye(nb)[I[w]][None].repeat(n, 0)
    for p, f, uv, b in K.o:
        near = hair.hang('harness', p)
        if b == 'collar': w = .0 * near; w[:, I['neck1']] = .30; w[:, I['chest']] = .70
        elif b == 'head': w = one(len(p), 'head')
        elif b == 'yoke': t = smoothstep(.45, .88, p[:, 0])[:, None]; w = near * (1 - t) + one(len(p), 'yoke') * t
        elif b is None: # straps slide over the moving limbs instead of turning with them
            w = near.copy()
            for limb, trunk_ in (('thigh', 'pelvis'), ('gaskin', 'pelvis'), ('shoulder', 'chest'), ('upper_arm', 'chest'), ('forearm', 'chest')):
                for sf in ('_l', '_r'): d_ = w[:, I[limb + sf]] * (.03 + .45 * smoothstep(-.72, -.42, p[:, 0]) if limb in ('thigh', 'gaskin') else .72); w[:, I[limb + sf]] -= d_; w[:, I[trunk_]] += d_
        elif b[0] == 'trace': t = smoothstep(.0, -1.15, p[:, 0])[:, None]; t = t * (p[:, :1] < .1); base = .0 * near; base[:, I['chest']] = 1; w = base * (1 - t) + one(len(p), 'trace' + b[1]) * t
        elif b[0] == 'rein1': t = smoothstep(bits[1][0] - .02, HAME[1][0] + .02, p[:, 0])[:, None]; g = np.zeros_like(near); g[:, I['neck1']] = .30; g[:, I['chest']] = .70; w = one(len(p), 'head') * (1 - t) + g * t
        elif b[0] == 'rein2': g = np.zeros_like(near); g[:, I['neck1']] = .30; g[:, I['chest']] = .70; mf, hf = rig.JOINT['rein_mid_l'][0], rig.JOINT['rein_hand_l'][0]; t = np.clip((HAME[1][0] - p[:, :1]) / (HAME[1][0] - mf), 0, 1); t2 = np.clip((mf - p[:, :1]) / (mf - hf), 0, 1); w = g * (1 - t) + one(len(p), 'rein_mid' + b[1]) * t * (1 - t2) + one(len(p), 'rein_hand' + b[1]) * t2
        else: w = one(len(p), 'rein_hand' + b[1])
        # another set for changing the shape: there everything on the body follows the skin under it, and only what hangs on the wagon stays
        free = w[:, [i for i, n in enumerate(rig.NAMES) if n.startswith(rig.FREE)]].sum(1, keepdims=True); fw = np.zeros_like(w); fi = [i for i, n in enumerate(rig.NAMES) if n.startswith(rig.FREE)]; fw[:, fi] = w[:, fi]; Ws.append(near * (1 - free) + fw)
        c_ = np.sort(w, 1)[:, -5][:, None]; w = np.where(w <= c_, 0, w); w /= w.sum(1, keepdims=True); P.append(p); F.append(f + k); U.append(uv); Wt.append(w); k += len(p)
    P, F, U, Wt, Ws = (np.concatenate(v) for v in (P, F, U, Wt, Ws)); return P, normals(P, F), F, U, Wt, Ws
def neck_yoke():
    """the bar at the end of the tongue that both animals carry: origin in its middle, along x. (P, N, F, uv)"""
    K = Kit(1.4); x = np.linspace(-.63, .63, 25); K.rod(np.stack([0 * x, x, .012 * np.cos(x * 2.4)], 1), .030, 'wood', k=10, up=(0, 0, 1), scale=1.0 - .42 * np.abs(x / .63) ** 2.2)
    for m in (1, -1):
        c = A([0, m * .56, 0]); K.sweep(np.stack([[0, m * (.56 + d), .004] for d in (-.03, 0, .03)]), np.stack([np.cos(np.arange(10) * .2 * np.pi), np.sin(np.arange(10) * .2 * np.pi)], 1) * .0235, 'steel', (0, 0, 1)); K.ring(c + A([0, 0, .034]), (0, 1, 0), .032, .0055); K.ring(c + A([0, 0, .078]), (1, 0, 0), .026, .005)
        K.sweep(np.stack([[0, m * (.045 + d), .012] for d in (-.018, 0, .018)]), np.stack([np.cos(np.arange(10) * .2 * np.pi), np.sin(np.arange(10) * .2 * np.pi)], 1) * .034, 'steel', (0, 0, 1))
    K.ring((0, 0, -.045), (1, 0, 0), .060, .009, n=22); P, F, U = [], [], []; k = 0
    for p, f, u, _ in K.o: P.append(p); F.append(f + k); U.append(u); k += len(p)
    P, F, U = map(np.concatenate, (P, F, U)); return P, normals(P, F), F, U
def picture(size=1024):
    """one picture for all of it, repeating along u"""
    y, x = np.mgrid[0:size, 0:size].astype('f4') / size; v = 1 - y; rng = np.random.default_rng(8); per = lambda fx, fy, seed: sum(np.sin(2 * np.pi * (a * x + b * v * 1.0) + c) * d for a, b, c, d in zip(np.random.default_rng(seed).integers(-fx, fx + 1, 24), np.random.default_rng(seed + 1).uniform(-fy, fy, 24), np.random.default_rng(seed + 2).uniform(0, 6.28, 24), np.random.default_rng(seed + 3).normal(0, .28, 24))); g = gaussian_filter(rng.normal(0, 1, (size, size)), 1.2, mode='wrap') * 3; big = per(6, 18, 3); big = .38 * big / big.std(); H = np.zeros_like(x); rgb = np.zeros((size, size, 3), 'f4'); ro = np.full_like(x, .6); me = np.zeros_like(x)
    def band(n, col, r, m, vary): a, b = BAND[n]; k = (v >= a - .02) & (v < b + .02); t = (v - a) / (b - a); rgb[k] = (A(col) * (1 + vary * (big * .5 + g * .25))[..., None])[k]; ro[k] = (r + .08 * g)[k]; me[k] = m; return k, t
    k, t = band('leather', (.030, .018, .011), .48, 0, .25); crack = np.maximum(0, gaussian_filter(rng.normal(0, 1, (size, size)), (.8, 7), mode='wrap') * 5 - .7); edge = np.minimum(np.abs(t - .14), np.abs(t - .66)); st = (np.abs(((t * 6) % 1) - .5) < .055) * (((x * 40) % 1) < .62) * k; H[k] += (g * .25 - crack * .8)[k]; wear = np.clip(.4 * big + .25, 0, 1); rgb[k] += (A([.055, .034, .019]) * (wear * .5 + crack * .5)[..., None])[k]; H += st * 1.6; rgb[st > 0] = A([.17, .135, .085]); ro[k] += (.22 * wear)[k]
    k, t = band('collar', (.040, .022, .012), .52, 0, .22); H[k] += (g * .4)[k]; rgb[k] += (A([.05, .032, .018]) * np.clip(big * .3 + g * .15 + .2, 0, 1)[..., None])[k]; seam = np.abs(t - .5) < .012; rgb[k & seam] *= .4; H[k & seam] -= 2
    k, t = band('wood', (.085, .050, .026), .62, 0, .3); gr = gaussian_filter(rng.normal(0, 1, (size, size)), (1, 40), mode='wrap') * 14; rgb[k] *= (1 + .35 * gr[k])[:, None].clip(.3, 2); H[k] += gr[k]; red = np.clip(.8 + big, 0, 1)[..., None]; rgb[k] = (rgb * (1 - .65 * red) + A([.13, .018, .010]) * .65 * red)[k]
    k, t = band('steel', (.21, .195, .18), .46, 1, .25); ru = np.clip(big * .9 + g * .3 + .15, 0, 1); rgb[k] = (rgb * (1 - ru[..., None]) + A([.105, .045, .020]) * ru[..., None])[k]; me[k] = (1 - ru)[k]; ro[k] += (.3 * ru)[k]
    k, t = band('brass', (.55, .37, .13), .36, 1, .2); ta = np.clip(big * .7 + .1, 0, 1); rgb[k] *= (1 - .6 * ta[k])[:, None]; ro[k] += .2 * ta[k]
    k, t = band('rope', (.22, .16, .09), .9, 0, .3); du = np.clip(.09 + .10 * big + .05 * g, 0, .35)[..., None]; rgb = rgb * (1 - du) + A([.25, .18, .115]) * du * np.where(me > .5, .6, 1)[..., None]; H = gaussian_filter(H, .7, mode='wrap'); gx = (np.roll(H, -1, 1) - np.roll(H, 1, 1)) * .35; gy = (np.roll(H, 1, 0) - np.roll(H, -1, 0)) * .35; nr = np.stack([-gx, -gy, np.ones_like(gx)], -1); nr /= np.linalg.norm(nr, axis=-1, keepdims=True); return dict(rgb=np.clip(rgb, .002, .9).astype('f4'), rough=np.clip(ro + .12 * du[..., 0], .25, .95).astype('f4'), metal=np.clip(me, 0, 1).astype('f4'), nrm=nr.astype('f4'))
