"""Hats, caps and scarves, shaped on the average head; made to fit any head by width, length and height. Kinds: 0 body, 1 band, 2 peak or second colour, 3 metal, 4 dark leather, 5 lamp glass.
Units while building: centimetres from between the eyes, y FORWARD, z up (as in hair.py)."""
from garments import *; import hair as H
def _ring(z, tilt, n, off, th=None):
    """outline of the skull where the hat sits; tilt = rise per cm forward"""
    th = np.linspace(0, 2 * np.pi, n) if th is None else th; d = np.stack([np.sin(th), np.cos(th), 0 * th], 1); lo = np.zeros(n); hi = np.full(n, 14.)
    for _ in range(30): # walk outwards in the tilted plane to the skull
        m = (lo + hi) / 2; q = H.CEN * A(1, 1, 0) + d * m[:, None]; q[:, 2] = z + tilt * (q[:, 1] - H.CEN[1]); v = q - H.CEN; ins = np.linalg.norm(v, axis=1) < H.radius(nrm(v)); lo = np.where(ins, m, lo); hi = np.where(ins, hi, m)
    r = np.convolve(np.r_[lo[-6:-1], lo, lo[1:6]], np.ones(11) / 11, 'valid'); return th, d, np.maximum(r, lo - .15) + off
def _done(ps, z, tilt, name, line=None):
    for q in ps: q.setdefault('part', np.full(len(q.F), 9)); q.P = q.P * A(.01, -.01, .01) + A(0, 0, head().eyec[2]); q.F = q.F[:, ::-1]; q.uv = q.uv[:, ::-1] / 100; q.st = q.st[:, ::-1] / 100; q.hem = q.hem / 100
    J = join(ps); J.line = (z if line is None else line, tilt); J.name = name; return J
@once
def hat(kind='fedora', crown=10.5, brim=6.0, dent=1., curl=1., z=4.6, tilt=.16, soft=0., seed=1, width=1.):
    n = 97; rng = np.random.default_rng(seed); th, d, r = _ring(z, tilt, n, .75); c0 = H.CEN * A(1, 1, 0); base_ = c0 + d * r[:, None]; base_[:, 2] = z + tilt * (base_[:, 1] - c0[1]); ax = nrm(A(0, -tilt, 1)); ps = []
    top_ = dict(fedora=.80, western=.84, campaign=.62, boater=.985, bowler=.93, straw=.80, felt=.84)[kind]; prof = np.r_[np.linspace(0, .6, 8), np.linspace(.66, 1, 11)]; R = []
    round_ = dict(bowler=1., boater=.10, felt=.8)[kind] if kind in ('bowler', 'boater', 'felt') else .30
    for v in prof: # up the side, over the edge, to the middle
        if v <= .6001: a = v / .6; s = mix(1, top_, a ** (2.5 if kind == 'bowler' else 1.2)); h = crown * a * (1 - round_ * .45)
        else: a = (v - .6) / .4; q = a * np.pi / 2; s = top_ * (np.cos(q) ** (.55 if kind != 'boater' else .12) if a < 1 else 0) ; h = crown * (1 - round_ * .45) + crown * round_ * .45 * np.sin(q)
        P = c0 + (base_ - c0) * A(1, 1, 0) * max(s, .002) + ax * h + Z * (z + tilt * (base_[:, 1] - c0[1]) * (1 - .6 * v))[:, None] - 0; xx, yy = P[:, 0], P[:, 1] - c0[1]; hi = ss(.45, .75, v)
        if kind in ('fedora', 'western', 'felt'): # creased by hand: a sharp valley front to back, two thumbs in front
            hard = 1. if kind != 'felt' else .7; f = ss(.40, .72, v); wd = 1.05 + .55 * ss(4, -6, yy); val = np.exp(-(np.abs(xx) / wd) ** 1.35); ln = ss(-7.6, -4.5, yy) * ss(9.5, 7.0, yy); P[:, 2] -= dent * hard * f * (2.5 * val * ln - .35 * np.exp(-((np.abs(xx) - 2.6) / 1.0) ** 2) * ln); ph_ = dent * hard * ss(.30, .55, v) * ss(1.02, .80, v) * 1.75 * np.exp(-(np.abs(yy - 5.6 - .5 * v) / 1.75) ** 1.7); P[:, 0] -= np.sign(xx) * np.minimum(ph_ * ss(.5, 2.4, np.abs(xx)), np.abs(xx) * .62)
        if kind == 'campaign': P[:, :2] -= (nrm(P - c0) * A(1, 1, 0))[:, :2] * (1.5 * ss(.3, .8, v) * np.cos(2 * (np.arctan2(xx, yy) - np.pi / 4) * 2) ** 2)[:, None] * -1 * -1
        if soft: P += soft * .45 * ss(.1, .5, v) * np.stack([noise3(np.stack([xx * .3, yy * .3, P[:, 2] * .3], 1) + k * 9 + seed, 5 + k) for k in range(3)], 1)
        R.append(P)
    ps.append(grid(np.stack(R), n, len(prof), 0, thick=0, name='main', flip=True)); W = np.r_[np.linspace(0, .94, 7), 1.]; Br = []; br = brim * width
    for w in W:
        y_ = np.cos(th); x_ = np.abs(np.sin(th)); up = dict(fedora=curl * (1.7 * ss(.1, -.9, y_) - 1.3 * ss(.2, 1, y_)), felt=curl * (.6 * ss(.1, -.9, y_) - 1.5 * ss(.2, 1, y_)), western=curl * (4.2 * x_ ** 2.2 - .9 * ss(.4, 1, y_)), bowler=1.6 * x_ ** 2, campaign=0 * y_, boater=0 * y_, straw=-1.2 + .8 * np.sin(th * 3 + seed) * .6)[kind]; P = base_ + d * (br * w * (1 + .12 * np.abs(y_) * (kind == 'western')))[:, None] + Z * (up * w ** 1.7 + 0 * y_ + (.35 if kind == 'bowler' else 0) * w * 2 * (w > .8))[:, None] + ax * .1
        if soft or kind == 'straw': P[:, 2] += (soft + .4 * (kind == 'straw')) * w * 1.1 * noise3(np.stack([np.sin(th) * 1.6, np.cos(th) * 1.6, 0 * th + seed], 1), 9)
        Br.append(P)
    th_ = .22 if kind != 'straw' else .16; k_ = len(Br); edge_ = [Br[-1] + d * .5 * th_ * math.sin(x) - Z * th_ * .5 * (1 - math.cos(x)) for x in np.linspace(.5, math.pi - .5, 4)]; ps.append(grid(np.stack([*Br, *edge_, *[q - Z * th_ for q in Br[::-1]]]), n, 2 * k_ + 4, 0, thick=0, name='brim', flip=True))
    if kind != 'straw' or seed % 2: wd = dict(fedora=3.4, western=2.0, campaign=1.6, boater=3.8, bowler=2.8, straw=2.4, felt=2.8)[kind]; bb = [c0 + (R[i] - c0) for i in range(3)]; f = lambda h: base_ + (R[3] - base_) * (h / np.maximum(np.linalg.norm(R[3] - base_, axis=1, keepdims=True), .1)) + d * .14; ps.append(grid(np.stack([f(h) for h in np.linspace(.15, wd, 4)]), n, 4, 1, thick=.12, name='band', flip=True)); i = 14; q = np.stack([f(h) for h in np.linspace(.3, wd - .15, 4)])[:, i - 3:i + 4] + d[i] * .22; ps.append(grid(q, 7, 4, 1, thick=.15, name='bow', flip=True))
    return _done(ps, z, tilt, kind)
@once
def cap(kind='flat', z=4.9, tilt=.12, puff=1., lamp=True):
    """flat (newsboy), police and train (peaked), miner, sailor-like waitress and nurse caps"""
    n = 81; th, d, r = _ring(z, tilt, n, .6); c0 = H.CEN * A(1, 1, 0); base_ = c0 + d * r[:, None]; base_[:, 2] = z + tilt * (base_[:, 1] - c0[1]); ps = []; y_ = np.cos(th); x_ = np.sin(th)
    if kind in ('flat', 'miner'):
        R = []
        for v in np.linspace(0, 1, 15): a = v * np.pi; s = np.where(v < .35, 1 + .20 * puff * np.sin(min(v / .35, 1) * np.pi / 2), (1 + .20 * puff) * np.cos((v - .35) / .65 * np.pi / 2) ** .75 if v < 1 else 0); h = mix(-.6, 5.6, np.sin(min(v * 1.25, 1) * np.pi / 2)) - 2.4 * ss(-2, 9, (base_[:, 1] - c0[1]) * s) * ss(.1, .5, v) * (kind == 'flat'); P = c0 + (base_ - c0) * A(1, 1, 0) * np.reshape(np.maximum(s, .003), (-1, 1)) + Z * (base_[:, 2] + h)[:, None]; P[:, 2] += .35 * puff * np.sin(th * 8) * ss(.15, .3, v) * ss(.95, .5, v) * (kind == 'flat') + .25 * noise3(P * .4, 3) * ss(.1, .4, v); P[:, 1] += 1.6 * ss(.1, .4, v) * (kind == 'flat') * ss(1, .6, v); R.append(P)
        ps.append(grid(np.stack(R), n, 15, 0, thick=0, name='main', flip=True))
    if kind in ('police', 'train'):
        R = [base_ + Z * h + d * o for h, o in ((-.4, .05), (3.6, .25), (3.8, .2))]; wide = 3.0 if kind == 'police' else .7; tp = 6.4 if kind == 'police' else 5.6
        rise = 1.7 * ss(-1, 1, y_) if kind == 'police' else 0 * y_; ps.append(grid(np.stack(R), n, 3, 1, name='band', flip=True)); R = [base_ + Z * (3.6 + (tp - 3.6) * a + rise * a)[:, None] + d * (.15 + wide * np.sin(a * np.pi / 2)) for a in np.linspace(0, 1, 5)]; rim = R[-1]; cc = c0 + Z * (z + tp + .35 + .85 * (kind == 'police')); R += [cc + (rim - cc) * s + Z * (.5 * (1 - s) + .2 * noise3(rim * .3 * s, 4))[:, None] for s in (.985, .93, .75, .5, .25, .01)]; ps.append(grid(np.stack(R), n, len(R), 0, name='main', flip=True))
        if kind == 'police': f = base_[0] + Z * 4.6 + A(0, 1.9, 0); a = np.linspace(0, 2 * np.pi, 21); o = [np.stack([f[0] + np.sin(a) * 1.7 * s * (1 + .22 * np.cos(a * 5)), f[1] + .55 * (1 - s) + 0 * a - .1, f[2] + np.cos(a) * 1.9 * s * (1 + .22 * np.cos(a * 5))], 1) for s in (1, .8, .45, .02)]; ps.append(grid(np.stack(o), 21, 4, 3, name='badge', flip=True))
    if kind in ('flat', 'police', 'train', 'miner'):
        m = np.linspace(-1.02, 1.02, 21) if kind != 'miner' else np.linspace(-.8, .8, 21); t2, d2, r2 = _ring(z, tilt, 21, .7, m); b = c0 + d2 * r2[:, None]; b[:, 2] = z + tilt * (b[:, 1] - c0[1]) - (.3 if kind != 'flat' else .2); L = (5.2 if kind != 'miner' else 3.2) * np.cos(m / 1.02 * np.pi / 2 * .97) ** .55; slope = dict(flat=-.32, police=-.75, train=-.55, miner=-.2)[kind]; ps.append(grid(np.stack([b + A(0, 1, 0) * (L * w)[:, None] + Z * (slope * L * w - .5 * np.abs(np.sin(m)) ** 2 * w * 2)[:, None] for w in np.linspace(0, 1, 6)]), 21, 6, 4 if kind in ('police', 'train', 'miner') else 0, thick=.35, name='peak', flip=True))
    if kind == 'miner' and lamp: f = base_[0] + Z * 3.2 + A(0, .8, 0); a = np.linspace(0, 2 * np.pi, 25); rows = [(0.3, 0), (2.0, .2), (3.6, 1.6), (3.7, 1.9), (3.4, 1.5), (.7, .4), (.4, 1.2), (.05, 1.25)]; ps.append(grid(np.stack([np.stack([f[0] + np.sin(a) * q, f[1] + y + 0 * a, f[2] + np.cos(a) * q], 1) for q, y in rows]), 25, len(rows), 3, name='lamp', flip=True)); ps.append(grid(np.stack([np.stack([f[0] + np.sin(a) * 1.5, f[1] - 0 * a + np.cos(a) * 1.5 + .3, f[2] + h + 0 * a], 1) for h in (-1.2, -5.0, -5.1)]), 25, 3, 3, name='tank'))
    if kind == 'nurse': m = np.linspace(-1.9, 1.9, 33); q = H.onto(H.CEN + np.stack([np.sin(m) * 8, 2.2 + 0 * m, np.cos(m) * 8], 1), np.full(33, 1.0)); ps.append(grid(np.stack([q + A(0, -2.5 * v, 0) + nrm(q - H.CEN) * (4.2 * v * np.cos(m / 1.9 * np.pi / 2) ** .6)[:, None] for v in np.linspace(1, 0, 6)]), 33, 6, 0, thick=.12, name='main')); q2 = q; ps.append(grid(np.stack([q + A(0, -.2 - 7.5 * v, 0) + nrm(q - H.CEN) * ((1.2 + 1.6 * np.sin(v * 3)) * np.cos(m / 1.9 * np.pi / 2) ** .5)[:, None] for v in np.linspace(0, 1, 7)]), 33, 7, 0, thick=.1, name='back')); ps.append(grid(np.stack([q + nrm(q - H.CEN) * (h * np.cos(m / 1.9 * np.pi / 2) ** .6)[:, None] + A(0, .12 - .6 * h, 0) for h in (2.6, 2.0)]), 33, 2, 1, name='stripe'))
    if kind == 'waitress': m = np.linspace(-1.35, 1.35, 41); q = H.onto(H.CEN + np.stack([np.sin(m) * 8, 3.4 + 0 * m, np.cos(m) * 8], 1), np.full(41, .95)); w = np.cos(m / 1.35 * np.pi / 2) ** .6; ps.append(grid(np.stack([q + nrm(q - H.CEN + A(0, 3, 0)) * ((3.6 * v + .3 * np.sin(m * 17) * v) * w)[:, None] for v in np.linspace(1, 0, 6)]), 41, 6, 0, thick=.1, name='main')); ps.append(grid(np.stack([q + nrm(q - H.CEN + A(0, 3, 0)) * (h * w)[:, None] + A(0, .15, 0) for h in (.9, .1)]), 41, 2, 1, name='stripe'))
    return _done(ps, z if kind not in ('nurse', 'waitress') else 99, tilt, kind)
@once
def scarf(kind='head', bulge=1.):
    """head: kerchief knotted behind. turban. bonnet: deep stiff brim. cloche"""
    ps = []; nt, nv = 61, 17
    if kind in ('head', 'turban'):
        a = np.linspace(0, 2 * np.pi, nt); R = []
        for v in np.linspace(0, 1, nv): e = mix(0, np.pi / 2, v); edge = np.interp(np.abs(((a + np.pi) % (2 * np.pi)) - np.pi), [0, .9, 1.5, 2.0, np.pi], [.62, .42, -.05, -.45, -.62]); b = mix(edge, np.pi / 2 - .001, v); dr = np.stack([np.sin(a) * np.cos(b), np.cos(a) * np.cos(b), np.sin(b)], 1); of = .7 + bulge * (.9 * ss(0, .3, v) * (1 + .5 * ss(0, -1, np.cos(a)))) + (.25 * np.sin(b * 16 + np.sin(a) * 3) * ss(.02, .2, v) * ss(1, .7, v) if kind == 'turban' else .14 * np.sin(b * 9 + a * 2) * ss(0, .3, v)); R.append(H.CEN + dr * (H.radius(dr) + of)[:, None])
        ps.append(grid(np.stack(R), nt, nv, 0, thick=.15, name='main', flip=True)); k = H.onto(A(0, -5, -2.6)[None], A(1.6))[0] if kind == 'head' else H.onto(A(0, 12, 6.5)[None], A(1.9))[0]; t = np.linspace(0, 2 * np.pi, 13); ps.append(grid(np.stack([k + np.stack([np.sin(t) * 1.5 * s, .9 * h + 0 * t, np.cos(t) * 1.2 * s], 1) for s, h in ((.02, 1.), (.7, .8), (1, 0), (.7, -.8), (.02, -1.))]), 13, 5, 0, name='knot'))
        if kind == 'head':
            for s in (1, -1): u, v = np.meshgrid(np.linspace(-1, 1, 6), np.linspace(0, 1, 8)); ps.append(grid(np.stack([k[0] + s * (.6 + 2.2 * v) + u * 1.3 * v ** .5, k[1] - .6 - .8 * np.sin(v * 2) + .25 * np.sin(u * 4), k[2] - 7.0 * v + .3 * u], -1), 6, 8, 0, thick=.1, name='tail'))
    if kind in ('bonnet', 'cloche'):
        a = np.linspace(0, 2 * np.pi, nt); R = []; low = kind == 'cloche'
        for v in np.linspace(0, 1, nv): f = np.abs(((a + np.pi) % (2 * np.pi)) - np.pi); edge = np.interp(f, [0, .9, 1.5, 2.0, np.pi], [.36, .28, .0, -.22, -.32] if low else [.75, .62, .15, -.35, -.55]); b = mix(edge, np.pi / 2 - .001, v); dr = np.stack([np.sin(a) * np.cos(b), np.cos(a) * np.cos(b), np.sin(b)], 1); R.append(H.CEN + dr * (H.radius(dr) + 1.0 + (1.0 if low else 1.5) * ss(0, .5, v))[:, None])
        ps.append(grid(np.stack(R), nt, nv, 0, thick=.2, name='main', flip=True)); e = R[0]; dd = nrm((e - H.CEN) * A(1, 1, 0)); f = np.abs(((a + np.pi) % (2 * np.pi)) - np.pi)
        L = np.interp(f, [0, 1.2, 1.8, np.pi], [2.6, 3.2, 2.0, 1.2]) if low else np.interp(f, [0, 1.0, 1.7, 2.2, np.pi], [7.5, 8.2, 6.0, 3.5, 5.0]); g = np.stack([.45 * dd[:, 0], np.where(f < 1.9, .9, -.4), np.where(f < 1.9, .12 if not low else -.55, -.85)], 1); g = nrm(g); ps.append(grid(np.stack([e + g * (L * w)[:, None] + (.12 * np.sin(a * 24) * w * (0 if low else 1))[:, None] * dd for w in np.linspace(0, 1, 6)]), nt, 6, 0, thick=.2, name='brim', flip=False)); ps.append(grid(np.stack([R[i] + nrm(R[i] - H.CEN) * .15 for i in (0, 1, 2)]), nt, 3, 1, thick=.1, name='band', flip=True))
    return _done(ps, -99 if kind != 'cloche' else 3.0, .1 if kind != 'cloche' else .35, kind, line=(5.6 if kind == 'bonnet' else 2.6 if kind in ('head', 'turban') else 3.0))
def fit(J, R):
    """places a hat on a person's refined head R: scaled by the breadth and length of the skull, not bent"""
    R0 = binder_head(); top_ = lambda X: X[(R0[:, 2] > head().eyec[2] + .045)]; a, b = top_(R0), top_(R); lo0, hi0, lo1, hi1 = a.min(0), a.max(0), b.min(0), b.max(0); s = (hi1 - lo1) / (hi0 - lo0); s[2] = (s[0] + s[1]) / 2; s = s * A(1.022, 1.022, 1); e = head().eyec; c0 = A(0, (lo0[1] + hi0[1]) / 2, hi0[2]); c1 = A((lo1[0] + hi1[0]) / 2, (lo1[1] + hi1[1]) / 2, hi1[2]); return (J.P - c0) * s + c1
def binder_head(): import binder; return binder.tree()[0]
def tuck(D, R, parts, J):
    """hair that would come through the hat goes"""
    z0, t = J.line; e = head().eyec; R0 = binder_head(); import binder; o = []
    for q in parts:
        if not q['name'].startswith('hair'): o.append(q); continue
        b = q['bind']; P0 = (R0[b['tri']] * b['bary'][..., None]).sum(1) + b['off']; c = to_cm(P0); over = c[:, 2] > z0 + t * (c[:, 1] - H.CEN[1]) - .3; q = dict(q); q['F'] = q['F'][~over[q['F']].any(1)]; o.append(q)
    return o
