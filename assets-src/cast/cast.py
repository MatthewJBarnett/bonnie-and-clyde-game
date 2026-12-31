"""The ten playable characters. tools/blender.sh assets-src/cast/cast.py <id|all> draft [views]   portraits in shots/blender/<id>.jpg
tools/blender.sh assets-src/cast/cast.py <id|all> final          textures, skeleton, export to SourceArt/cast/<id>
Views: studio.py. Settings: BARE=1 (head only), HAT=0, MORPH=smile, SIZE=460x560, SAMPLES=20, OUT=name, TEX=.25 (quick, small textures)."""
import sys, os, copy, numpy as np, bpy, kit
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import base, figure as fig, studio, looks, hands
from figure import ss, nrm
A = np.array; NECK = 1.4210  # height of Clyde's neck joint: clothes are cut at his size and scaled to the wearer

CUTS = {  # how each man's jacket is cut (fitting.py)
 'clyde': dict(corner=0.035, pad=0.098, sleeve=(.062, .054, .049, .046), waist=0.000), 'buck': dict(corner=0.041, pad=0.094, sleeve=(.066, .059, .054, .049), waist=-0.045, slope=.018), 'dillinger': dict(corner=0.045, pad=0.102, sleeve=(.064, .056, .051, .047), waist=0.010),
 'floyd': dict(corner=0.055, pad=0.104, sleeve=(.068, .060, .054, .048), waist=-0.005), 'nelson': dict(corner=0.029, pad=0.099, sleeve=(.059, .051, .047, .044), waist=0.015), 'kelly': dict(corner=0.053, pad=0.104, sleeve=(.070, .062, .056, .050), waist=-0.060)}

class Round:
    """closest points with a normal that turns evenly from face to face: on flat faces combed hair breaks into zigzags at every edge"""
    def __init__(s, bvh, co, tri, vn): s.bvh, s.co, s.tri, s.vn = bvh, co, tri, vn
    def find_nearest(s, q):
        c, n, t, d = s.bvh.find_nearest(q); k = s.tri[t]; a, b, e = s.co[k]; v0, v1, v2 = b - a, e - a, A(c) - a; d00, d01, d11, d20, d21 = v0 @ v0, v0 @ v1, v1 @ v1, v2 @ v0, v2 @ v1; g = d00 * d11 - d01 * d01 + 1e-18; y, z = (d11 * d20 - d01 * d21) / g, (d00 * d21 - d01 * d20) / g; m = (1 - y - z) * s.vn[k[0]] + y * s.vn[k[1]] + z * s.vn[k[2]]; return c, m / (np.linalg.norm(m) + 1e-12), t, d

class Cut:
    """how the hair is combed. parted, loose, slick, wavy: men's barber cuts. bob, waves, curls, pinned: women's"""
    def __init__(s, p, kind):
        s.p, s.L, s.kind, s.top, s.ez = p, p.L, kind, p.height, p.L['eye'][2]; s.k = p.height / 1.68; s.long = kind in ('bob', 'waves', 'curls', 'pinned'); s.part = {'slick': .034, 'loose': .026, 'wavy': .032, 'bob': .022, 'waves': .026, 'curls': .020, 'pinned': .012}.get(kind, .030)
        s.wave = {'wavy': .55, 'loose': .35, 'bob': .80, 'waves': .85, 'curls': 1.3, 'slick': .08, 'pinned': .45}.get(kind, .22); s.n = {'curls': 11000, 'bob': 10500, 'waves': 11000}.get(kind, 10500); s.hat = p.who != 'blanche'; s.wild = {'loose': .10, 'curls': .12, 'waves': .03}.get(kind, .0)
        s.lay = {'waves': .60, 'bob': .50}.get(kind, .25); s.knots = []; s.steps = {'curls': 13}.get(kind); s.wide = {'curls': 1.25}.get(kind, 1.); s.set = kind in ('waves', 'curls', 'pinned', 'bob')  # hair set in waves: combed along one common field (comb), so that the waves of all strands fall together
        if s.set: s.n = {'waves': 11000, 'curls': 7300, 'pinned': 11000, 'bob': 10500}[kind]; s.wild = {'curls': .03}.get(kind, .0); s.step, s.amp, s.ridge, s.free = {'waves': (.050, .80, .0060, .046), 'curls': (.038, .95, .0050, .026), 'pinned': (.048, .80, .0060, .022), 'bob': (.085, .55, .0050, .036)}[kind]
    def surface(s, sel):
        """what the strands lie on. Set hair passes over the ears on a skin stretched across them; a bob goes round them"""
        p = s.p; e = np.asarray(p.ear) > 0
        if not s.set: return fig.Surface(p, [f for f in sel if not e[f].any()])
        E = A([(a, b) for f in sel if e[f].any() for a, b in zip(f, f[1:] + f[:1])]); E = np.r_[E, E[:, ::-1]]; co = p.co.copy(); n = np.zeros(len(co)); np.add.at(n, E[:, 0], 1); m = e & (n > 0); dome = np.zeros(len(co))
        for _ in range(500):
            q = np.zeros_like(co); np.add.at(q, E[:, 0], co[E[:, 1]]); co[m] = q[m] / n[m][:, None]; u = np.zeros(len(co)); np.add.at(u, E[:, 0], dome[E[:, 1]]); dome[m] = u[m] / n[m] + .02
        co[:, 0] += np.sign(co[:, 0]) * dome / max(dome.max(), 1e-9) * {'waves': .010, 'curls': .008, 'pinned': .004, 'bob': .024}[s.kind]; q = copy.copy(p); q.co = co; o = fig.Surface(q, sel); fn = np.cross(co[o.tri[:, 1]] - co[o.tri[:, 0]], co[o.tri[:, 2]] - co[o.tri[:, 0]]); vn = np.zeros_like(co)
        for i in range(3): np.add.at(vn, o.tri[:, i], fn)
        z = s.L['ear'][2] - .010; m = (np.abs(co[:, 0]) < .012) & (np.abs(co[:, 2] - z) < .008) & (co[:, 1] > s.L['ear'][1]); u = np.zeros(len(co), bool); u[o.tri] = True; s.knots = []
        if s.kind == 'pinned': s.knots = [(A([0, co[m & u, 1].max() + .008, z]), A([0, 1., 0]), .029 * s.k, -1.)]
        if s.kind == 'curls':
            for row, dz in enumerate((.020, -.004, -.026)):  # rolled curls in rows from ear to ear round the back
                for i, w in enumerate(np.radians(np.arange(-108, 109, 24) + 12 * (row % 2))):
                    z = s.L['ear'][2] + dz * s.k; d = A([np.sin(w), np.cos(w), 0]); c0 = A([0, s.L['ear'][1] + .015, z]); hit = o.bvh.ray_cast(fig.Vector(c0 + d * .3), fig.Vector(-d))
                    if hit[0] is not None and hit[0][1] > s.L['ear'][1] + .006: s.knots.append((A(hit[0]) + d * .002, d, .0135 * s.k, 1. if (i + row) % 2 else -1.))
        o.bvh = Round(o.bvh, co, o.tri, nrm(vn)); return o
    def inknot(s, S, full=False):
        """1 within the round of a knot or rolled curl, seen from outside. full: also its centre, radius, the way round and the way in"""
        on = np.zeros(len(S)); C = np.zeros((len(S), 3)); r = np.ones(len(S)); turn = np.zeros((len(S), 3))
        for c, ax, rad, way in s.knots:
            v = S - c; v = v - np.outer(v @ ax, ax); e = np.linalg.norm(v, axis=1); q = ss(1.12, .88, e / rad) * ((S - c) @ ax > -.06); k = q > on; on[k] = q[k]; C[k] = c; r[k] = rad; turn[k] = ((np.cross(v, ax) * way - .55 * v) / np.maximum(e, 1e-4)[:, None])[k]
        return (on, C, r, turn) if full else on
    def along(s, S):
        """how far from the parting, over the crown and down the side, metres: the waves run across this"""
        c = s.top - .095 * s.k; q = s.part * ss(.06, -.02, S[:, 1]); sg = np.where(S[:, 0] > q, 1., -1.); r = .084 * s.k; on = np.arctan2(S[:, 0] * sg, np.maximum(S[:, 2] - c, 1e-5)) - np.arctan2(q * sg, .090 * s.k); a = r * on + np.maximum(c - S[:, 2], 0)
        return a + (.75 * S[:, 1] if s.kind == 'pinned' else .22 * S[:, 1]) + .0035 * np.sin(S[:, 1] * 55 + (S[:, 0] > s.part) * 1.7)
    def lift(s, S, N, R, t):
        """the ridges of the waves, and what is rolled up, metres off the head"""
        if s.kind == 'wavy': c = np.cos(2 * np.pi * s.along(S) / .036); return .0062 * (np.abs(c + 1) / 2) ** 1.8 * (1 - .45 * ss(s.ez + .050 * s.k, s.ez + .066 * s.k, S[:, 2])) * (1 - .8 * s.side(S)) * min(1, t * 4) * ss(.0, .012, np.abs(S[:, 0] - s.part))
        if not s.set: return np.zeros(len(S))
        c = np.cos(2 * np.pi * s.along(S) / s.step); flat = 1 - (.55 if s.hat else 0) * ss(s.ez + .036 * s.k, s.ez + .052 * s.k, S[:, 2]); h = s.ridge * (1 - (.75 if s.kind == 'waves' else 0) * ss(-.040, -.080, S[:, 1])) * (np.abs(c + 1) / 2) ** 1.6 * flat * min(1, t * 4); ear = s.L['ear']
        if s.knots: on, C, r, _ = s.inknot(S, True); v = C - S; b = (v * N).sum(1); q = b * b - (v * v).sum(1) + r * r; h = np.where((q > 0) & (on > 0), np.maximum(h, (b + np.sqrt(np.maximum(q, 0))) * min(1, t * 6)), h)  # the knot at the nape and each curl is a ball, and the hair lies on it
        return h
    def comb(s, S, N, R, t):
        left = S[:, 0] > s.part * ss(.06, -.02, S[:, 1]); sg = np.where(left, 1., -1.); d = s.side(S); back = ss(.0, .06, S[:, 1]); front = ss(-.045, -.085, S[:, 1]); low = ss(s.L['ear'][2] + .01, s.L['mouth'][2] + .005, S[:, 2]); z = 0 * d
        if s.kind == 'pinned': f = np.stack([sg * (1 - d) * (.75 - .5 * back) - S[:, 0] * 9 * back * d, .95 - .75 * back + 0 * d, -.10 - .55 * d - .5 * back], 1); f[:, 2] += 1.4 * ss(s.L['ear'][2] - .010, s.L['ear'][2] - .035, S[:, 2]) * back + 1.1 * ss(s.p.eartop + .016, s.p.eartop - .002, S[:, 2]) * ss(s.L['ear'][1] + .034, s.L['ear'][1] + .018, S[:, 1])
        else: f = np.stack([sg * (1 - d) * (1 - .4 * back), .22 + (.65 if s.kind == 'waves' else .30) * front - .25 * d - {'waves': .45, 'bob': 1.1}.get(s.kind, .1) * low * (1 - back), -.25 - .9 * d - .4 * back], 1)
        by = (.80 * np.exp(-((S[:, 0] - s.part * ss(.06, -.02, S[:, 1])) / .0065) ** 2) * (1 - d))[:, None]; f = nrm(f) * (1 - by) + np.stack([sg * .12, 1. + z, z], 1) * by  # beside the parting the hair first runs along it, then turns off
        if s.knots: on, _, _, turn = s.inknot(S, True); on = on[:, None]; f = nrm(f) * (1 - on) + turn * on  # coiled
        off = (ss(.024, .004, fig.hairline(s.p, S)) * ss(s.L['ear'][1] - s.free, s.L['ear'][1] - s.free - .028, S[:, 1]))[:, None]; f = nrm(f) * (1 - off) + np.stack([sg * (.85 - .5 * d), 1.5 + z, .25 - .35 * d], 1) * off * 1.6  # off the forehead and the cheeks
        f -= N * (f * N).sum(1, keepdims=True); f = nrm(f); w = (1 - off[:, 0]) ** 2 * s.amp * np.sin(2 * np.pi * s.along(S) / s.step) * ss(.0, .02, np.abs(S[:, 0] - s.part) + .05 * d); return f + np.cross(N, f) * (w * sg)[:, None]
    LOCKS = ((.012, .0058), (-.012, .0034))  # middle and half width, for a head of 1.68 m
    def astray(s, R):
        """1 for the locks that have fallen on the forehead of a man who does not comb himself often"""
        if s.kind != 'loose': return np.zeros(len(R))
        k = s.k; fore = s.ez + s.p.hairline['fore']; at = np.maximum.reduce([np.exp(-((R[:, 0] - x * k) / (w * k)) ** 2) for x, w in s.LOCKS]); return ((at > .45) & (R[:, 2] < fore + .024 * k) & (R[:, 1] < -.05)).astype(float)
    def side(s, R): return np.clip(ss(s.top - .030, s.top - .075, R[:, 2]), 0, 1)
    def density(s, P): return (1 + (1.4 * ss(-.050, -.080, P[:, 1]) if s.kind == 'waves' else 0)) * (1 + (1.5 * np.exp(-((P[:, 0] - s.part * ss(.06, -.02, P[:, 1])) / .009) ** 2) * ss(s.top - .075, s.top - .045, P[:, 2]) if s.set else 0)) * (1 + 3.5 * s.inknot(P)) * (1 + (2.6 * np.exp(-((P[:, 0] - s.part) / .013) ** 2) * ss(s.top - .060, s.top - .030, P[:, 2]) if s.long else 4.2 * np.exp(-((P[:, 0] - s.part) / (.012 + .012 * ss(-.045, -.085, P[:, 1]))) ** 2) * (P[:, 1] < .03) * ss(s.ez + .030, s.ez + .045, P[:, 2]))) * (1 + .8 * ss(.0, -.09, P[:, 1])) * (1 + 1.6 * ss(s.L['ear'][2] + .06, s.L['ear'][2] + .02, P[:, 2])) * (1 + 1.1 * ss(s.top - .045, s.top - .012, P[:, 2]))
    def size(s, R):
        L, v = s.size_(R); return L, np.maximum(v * (1 - (.62 if s.hat else 0) * ss(s.ez + .036 * s.k, s.ez + .052 * s.k, R[:, 2])), .0011)  # flat where a hat sits
    def size_(s, R):
        d = s.side(R); near = np.exp(-((R[:, 0] - s.part) / (.006 if s.long else .0032)) ** 2) * (R[:, 1] < .02)
        if s.set:
            ear = s.L['ear'][2]; end = {'waves': s.L['mouth'][2] - .006, 'bob': s.L['mouth'][2] + .008, 'curls': ear - .030, 'pinned': ear - .045}[s.kind]; most = {'waves': .100, 'bob': .115, 'curls': .072, 'pinned': .100}[s.kind]; L = np.clip((R[:, 2] - end) * 1.15 + .012, .016, most); L = np.where((s.kind == 'pinned') & (R[:, 1] < s.L['ear'][1] + .022) & (R[:, 2] < s.p.eartop + .012), np.minimum(L, .022), L); L = np.where((s.kind in ('bob', 'waves')) & (R[:, 2] < end + .012), np.clip((R[:, 2] - end + .030) * .45, .004, .020), L); L = np.where(s.inknot(R) > .3, .034 if s.kind == 'pinned' else .045, L); edge = ss(.0, .030 if s.kind == 'waves' else .014, R[:, 2] - s.ez - s.p.hairline['fore'] + .002 + .05 * d) * .6 + .4
            v = {'waves': (.0085 + .0085 * d) * (1 - .45 * ss(-.045, -.080, R[:, 1])), 'bob': .0085 + .0095 * d, 'curls': .0095 + .0075 * d, 'pinned': .0065 + .0020 * d}[s.kind]; return L, v * (1 - .45 * near) * edge + .0012
        if s.long:
            end = {'bob': s.L['mouth'][2] - .012, 'waves': s.L['chin'][2] - .004, 'curls': s.L['mouth'][2] + .012, 'pinned': s.L['ear'][2] - .030}[s.kind]; end = end - .010 * ss(-.05, .03, R[:, 1]); L = np.clip((R[:, 2] - end) * 1.35, .012, .20); v = {'bob': .017 + .011 * d * ss(s.L['mouth'][2] - .01, s.L['ear'][2] + .02, R[:, 2]), 'waves': .019, 'curls': .024, 'pinned': .010}[s.kind]; return L, v * (.55 + .45 * d) * (1 - .5 * near) * ss(-.004, .05, R[:, 2] - end + .02) + .0015
        low = ss(s.L['ear'][2] + .045, s.L['ear'][2] - .035, R[:, 2]); left = R[:, 0] > s.part; t = {'wavy': 1.12, 'loose': 1.25, 'slick': 1.10}.get(s.kind, 1.); L = .078 * t * (1 - d) + .034 * d; L = (np.where(left, np.minimum(L, .045), L) if s.kind != 'slick' else L) * (1 - .72 * low); L = np.where(s.astray(R) > 0, (.046 + .5 * R[:, 0]) * s.k, L); vol = ({'wavy': .0165, 'loose': .0150, 'slick': .0068}.get(s.kind, .0125) * (1 - d) + .0050 * d) * (1 - .75 * low); return L, np.maximum(vol * (1 - .45 * near), .0011)
    def flow(s, S, N, R, t):
        if s.set: return s.comb(S, N, R, t)
        left = (R[:, 0] > s.part)[:, None]; d = s.side(S)[:, None]; back = ss(-.03, .04, S[:, 1])[:, None]; sg = np.where(left, 1., -1.)
        if s.long:
            fr = ss(-.05, -.10, S[:, 1])[:, None]; hang = 1. if s.kind in ('bob', 'waves') else 0.; low = ss(s.L['ear'][2] + .020, s.L['mouth'][2], S[:, 2])[:, None]; f = np.concatenate([sg * (1 - d) * (1 - .6 * back), .30 + .55 * fr * (1 - hang * d) + .1 * d - hang * d * (.36 + .55 * low * (1 - back)), -.35 - .9 * d - .6 * back], 1)  # a bob hangs over the top of the ear and turns forward at its ends
            if s.kind == 'pinned': f = np.concatenate([sg * (1 - d) * .35 - S[:, :1] * 6 * back, 1.0 - .8 * back, -.25 - .55 * d - .5 * back], 1)
            fore = s.ez + s.p.hairline['fore']; fm = (ss(fore + .016, fore + .002, S[:, 2]) * ss(-.045, -.070, S[:, 1]) * ss(.080, .066, np.abs(S[:, 0])))[:, None]; f = nrm(f) * (1 - fm) + np.concatenate([sg * .85, 1.2 + 0 * sg, .45 + 0 * sg], 1) * fm * 1.4  # off the face
            w = np.sin(S[:, 2] * {'bob': 150, 'waves': 170, 'curls': 330, 'pinned': 210}[s.kind] + 1.3 * np.sin(S[:, 1] * 40) + S[:, 0] * 25)[:, None] * s.wave; return nrm(f) + w * np.stack([-N[:, 1], N[:, 0], 0 * N[:, 0]], 1)
        over = A([-1., .62, .15]) * (1 - back) + A([-.30, .75, -.75]) * back; down = A([0, .85, -.62]) * (1 - back) + A([0, .15, -1.]) * back; lf = A([.75, .75, -.25]) * (1 - d) + down * d; rf = over * (1 - d) + down * d
        if s.kind == 'slick': rf = A([-.32, 1., .05]) * (1 - d) + down * d; lf = A([.30, 1., -.05]) * (1 - d) + down * d
        f = np.where(left, lf, rf); burn = (ss(s.L['ear'][1] + .004, s.L['ear'][1] - .006, R[:, 1]) * ss(s.p.eartop + .016, s.p.eartop + .004, R[:, 2]))[:, None]; f = nrm(f) * (1 - burn) + A([0, -.10, -1.]) * burn; fm = (ss(.014, .001, fig.hairline(s.p, S)) * ss(-.050, -.085, S[:, 1]) * ss(.072, .056, np.abs(S[:, 0])))[:, None]; f = nrm(f) * (1 - fm) + np.concatenate([np.where(left, .4, -.4), 1. + 0 * fm, .9 + 0 * fm], 1) * fm * 1.4; wave = np.sin(S[:, 1] * 95 + S[:, 0] * 60)[:, None] * s.wave; f = nrm(f); by = .80 * np.exp(-((S[:, :1] - s.part) / .0065) ** 2) * (1 - d) * (1 - back); f = f * (1 - by) + np.concatenate([sg * .12, 1. + 0 * sg, 0 * sg], 1) * by  # beside the parting the hair first runs along it, then turns off
        if s.kind == 'wavy': f = f - N * (f * N).sum(1, keepdims=True); return nrm(f) + np.cross(N, nrm(f)) * (1.05 * (1 - .6 * d) * np.where(left, 1., -1.) * np.sin(2 * np.pi * s.along(S) / .036)[:, None] * (1 - .7 * fm))
        a = s.astray(R)[:, None]; c = np.array([x * s.k for x, _ in s.LOCKS]); c = c[np.abs(R[:, :1] - c).argmin(1)] - .030 * s.k * t ** 1.4; pull = np.clip((c - S[:, 0]) / (.010 * s.k), -1.2, 1.2) * (.4 + 1.1 * t); return (f + wave * A([.4, .1, .5])) * (1 - a) + a * np.stack([pull - .55 * t, -.5 + 0 * pull, -1. + .25 * t + 0 * pull], 1)

def relief(p, K, o, rest):
    """folds, pads and tendons (sculpt.py), on the outside only: not in the mouth, not behind the lids"""
    import sculpt; me = o.data; N = np.empty(len(me.vertices) * 3, 'f4'); me.vertices.foreach_get('normal', N); N = N.reshape(-1, 3); c = np.empty(len(me.vertices) * 4, 'f4'); me.attributes['mB'].data.foreach_get('color', c); inner = np.maximum(c.reshape(-1, 4)[:, 2], c.reshape(-1, 4)[:, 3]); eye = np.minimum.reduce([np.linalg.norm(rest - np.array([sg * p.L['eye'][0], p.L['eye'][1], p.L['eye'][2]]), axis=1) for sg in (1, -1)]); ok = (1 - ss(.02, .3, inner)) * ss(.0142, .0156, eye); C = K.get('sculpt') or {}; h = sculpt.offsets(p, rest, N, {**C, 'uneven': 0.}); h = (h + (sculpt.offsets(p, rest, N, C) - h) * ss(.019, .032, eye)) * ok; folds = sculpt.offsets(p, rest, N, {**(K.get('sculpt') or {}), 'cheek': 0., 'neck': 0., 'uneven': 0.}) * ok; deep = np.clip((-folds - .00025) / .0011, 0, 1) * ss(p.L['chin'][2] - .030, p.L['chin'][2] - .005, rest[:, 2]); up, lo = fig.lid_edges(p, rest); fig.set_attr(me, 'mD', np.stack([deep, up, lo, ss(.0190, .0162, eye) * ss(-.0005, .0025, rest[:, 2] - p.L['eye'][2]) * ss(.02, -.02, N[:, 1])], 1)); fig.set_attr(me, 'mF', fig.painted(p, rest, brow_line(p, K), K.get('moustache'))); return N * h[:, None]

def brow_line(p, K):
    k = p.height / 1.68; thick, high = K['brow']; return [(x * k, z * high * k, h * thick * k) for x, z, h in K.get('browline') or [(.0122, .0136, .0026), (.020, .0154, .0034), (.031, .0180, .0029), (.041, .0188, .0018), (.0530, .0148, .0005)]]

def head(p, K, final=False):
    F, TF = p.G['body']; L = p.L; p.hairline = K['line']; A_, B_ = fig.masks(p); k = p.height / 1.68
    zc = A([p.co[f, 2].mean() for f in F]); xc = A([np.abs(p.co[f, 0]).max() for f in F]); hd = np.where((zc > p.B_['neck'][1][2] - .034) & ((xc < .092 * k) | (zc > p.B_['neck'][1][2] + .035 * k)))[0]; nz = p.B_['neck'][1][2]
    if 'top' in WEARS[p.who]: hd = np.where(np.isin(np.arange(len(F)), hd) | (zc < nz + .036 * k) & (np.array([p.isle[i] for i in range(len(F))]) != p.isl['mouth_id']) & ((xc < .118 * k) & (zc > nz - .115 * k) | (xc < .172 * k) & (zc > nz - .066 * k)))[0]  # an open neck belongs to the head, all of it: no seam of the skin is seen
    p.head_faces = set(hd.tolist()); sel = [F[i] for i in hd]; ts = [TF[i] for i in hd]; uvs = None
    if final: import finish; ts, uvs = finish.even_uv(p, sel, ts)
    root, tip = K['hair']; m = fig.skin('skin_head', K['tone'], beard=K['beard'], sun=K.get('sun', .35), lips=K.get('lips'), hairc=tuple(A(root) * (.95 if K['beard'] else 1.5)), browc=tuple(A(root) * .80 + A(tip) * .44) if K['beard'] else tuple(A(root) * .75 + A(tip) * .28), blotch=K.get('blotch'), freckles=K.get('freckles', 0.), age=(K.get('sculpt') or {}).get('age', 0.)); o = [fig.piece('head', p, sel, ts, m, 2, fig.MORPHS, dict(mA=A_, mB=B_, mC=p.zones, mE=p.lipzones), uvs, relief=lambda o, rest: relief(p, K, o, rest))]; o += fig.eyes(p, K['eyes']); o.append(fig.wetline(p))
    if final: p.coarse = [fig.piece('head_' + str(n), p, sel, ts, fig.plain('coarse', (.5, .5, .5)), n, fig.MORPHS, dict(mA=A_, mB=B_, mC=p.zones, mE=p.lipzones), uvs, relief=lambda o, rest: relief(p, K, o, rest)) for n in (1, 0)]  # for levels.py
    if os.environ.get('CLAY'): return o + fig.mouth(p)  # the bones alone
    surf = fig.Surface(p, sel); thick, high = K['brow']; o += fig.mouth(p); bm = fig.plain('hair_brow', tuple(A(root) * .80 + A(tip) * .44) if K['beard'] else tuple(A(root) * .75 + A(tip) * .28), .75); o.append(fig.lashes(p, fig.plain('hair_lash', (.004, .003, .0025), .62), .92 * K.get('lash', .62 if K['beard'] else 1)))
    o.append(fig.brows(p, surf, bm, dict(line=brow_line(p, K), dens=int(1050 * (.45 + .55 * thick)), long=.0085 * min(1, .6 + .4 * thick), soft=.0 if not K['beard'] else 1.)))
    if K.get('moustache'): u = K['moustache']; o.append(fig.moustache(p, surf, fig.plain('hair_brow_lip', u.get('tone', tuple(A(root) * .6 + A(tip) * .6)), .7), **{n: v for n, v in u.items() if n != 'tone'}))
    cut = Cut(p, K['cut']); hs = surf
    if cut.long: hs = cut.surface(sel)  # long hair passes over the ears
    o.append(fig.groom('hair_' + p.who, p, hs, fig.hair_material('hair_' + p.who, root, tip), cut, n=int(cut.n * (1. if cut.long else 1.2)), wild=cut.wild + .02, width=.0017 if cut.long else .0014, steps=9 if cut.long else 5)); return o

def body(p, K, bare=None):
    """what the clothes leave bare. None: hands. Otherwise hands, neck and collarbones, and the arms from `bare` onwards (0 shoulder, 1 wrist)"""
    F, TF = p.G['body']; hw = sum(w for n, w in p.weights.items() if n[:4] in ('hand', 'fing', 'thum')); aw = hw + sum(w for n, w in p.weights.items() if n[:9] in ('upper_arm', 'lower_arm')); nz = p.B_['neck'][1][2]; k = p.height / 1.68; along = np.zeros(len(p.co))
    for e, sg in (('l', 1), ('r', -1)):
        u, m, h = (p.bones[b + e][1] for b in ('upper_arm_', 'lower_arm_', 'hand_')); la, lb = np.linalg.norm(m - u), np.linalg.norm(h - m); t = np.where((p.co - m) @ nrm(h - m) > 0, la + (p.co - m) @ nrm(h - m), (p.co - u) @ nrm(m - u)) / (la + lb); q = p.co[:, 0] * sg > u[0] * sg; along[q] = t[q]
    show = lambda f: hw[f].mean() > .02 or bare is not None and (along[f].min() > bare and aw[f].mean() > .3 or np.abs(p.co[f, 0]).max() < .118 * k and p.co[f, 2].mean() > nz - .115 * k or np.abs(p.co[f, 0]).max() < .172 * k and p.co[f, 2].mean() > nz - .066 * k); ids = [i for i, f in enumerate(F) if i not in p.head_faces and p.isle[i] != p.isl['mouth_id'] and p.co[f, 2].mean() < p.height * .90 and show(f)]
    kn = np.zeros(len(p.co)); nail = np.zeros(len(p.co)); hs = p.k * 10; M = np.zeros((len(p.co), 4))
    for n, (par, h, t) in p.bones.items():
        if n[:4] in ('fing', 'thum'): kn = np.maximum(kn, np.exp(-((p.co - h) ** 2).sum(1) / .011 ** 2) * .8)
    for s in 'lr':
        for q in ['thumb3_' + s] + [f'finger{i}_3_{s}' for i in (1, 2, 3, 4)]:
            _, h, t = p.bones[q]; d = nrm(t - h); up = p.co[p.weights[q] > .5]; sx = 1 if s == 'l' else -1; bk = A([.6 * sx, 0, .8]) if q[0] == 'f' else A([.2 * sx, -.85, .5]); bk = nrm(bk - d * (bk @ d)); sd = np.cross(d, bk); L = ((up - h) @ d).max(); v = p.co - h; a = (v @ d - L + .0065 * hs) / (.0062 * hs); b = (v @ sd) / (.0056 * hs); nail = np.maximum(nail, ss(1.15, .75, np.hypot(a, b)) * ss(.0010, .0030, v @ bk) * (p.weights[q] > .5))
    M[:, 1] = kn; M[:, 3] = nail; o = fig.piece('body', p, [F[i] for i in ids], [TF[i] for i in ids], fig.skin('skin_hands', K['tone'], beard=0, sun=K.get('sun', .35), face=False), 2, None, dict(mA=M, mB=np.zeros((len(p.co), 4))), relief=lambda o, rest: hands.relief(p, o, rest, K.get('hands', (1. if K['beard'] else .4) + .022 * max(0, K['build']['age'] - 25)))); m = o.modifiers.new('d', 'DECIMATE'); m.ratio = .42; kit.apply_modifiers(o); o.data.shade_smooth(); return o

def at_size(p, k):
    q = copy.copy(p); q.co = p.co / k; q.height = p.height / k; q.k = p.k / k; q.bones = {n: (a, h / k, t / k) for n, (a, h, t) in p.bones.items()}; q.L = {n: v / k for n, v in p.L.items()}; q.eartop = p.eartop / k; return q

def lighter(o, most):
    """fewer triangles where cloth is flat; folds are in the baked relief"""
    n = kit.tris([o])
    if n > most: m = o.modifiers.new('d', 'DECIMATE'); m.ratio = max(.5, most / n); kit.apply_modifiers(o); o.data.shade_smooth()

def dressed(p):
    """returns (parts, hat or None, arms bare)"""
    import wardrobe as W
    from mathutils import Matrix
    k = p.B_['neck'][1][2] / NECK; q = at_size(p, k); w = p.who; S = W.wool; band = lambda c=(.012, .010, .009): kit.material('grosgrain_band', c, .7); hat = None; arms = None  # arms: see body()
    suits = {  # yarn dark, yarn light, stripe; shirt; tie; waistcoat; shoe leather
     'clyde': lambda: (S('wool_suit', (.030, .026, .024), (.066, .056, .048), ((.20, .18, .15), .0105, .22)), (.70, .68, .63), ((.060, .010, .012), (.17, .12, .070)), True, None),
     'buck': lambda: (S('wool_suit', (.052, .034, .020), (.120, .082, .050), None, scale=1.5), (.52, .50, .44), None, False, ((.020, .012, .008), (.060, .034, .020))),
     'dillinger': lambda: (S('wool_suit', (.105, .108, .112), (.190, .192, .195), ((.42, .42, .42), .0125, .30)), (.72, .72, .70), ((.012, .020, .055), (.20, .22, .26)), True, ((.006, .005, .005), (.018, .014, .012))),
     'floyd': lambda: (S('wool_suit', (.016, .019, .027), (.038, .043, .056)), (.66, .69, .72), ((.050, .050, .055), (.20, .19, .17)), True, ((.006, .005, .005), (.018, .014, .012))),
     'nelson': lambda: (S('wool_suit', (.085, .062, .036), (.170, .128, .080), ((.060, .030, .018), .0220, .55), scale=1.3), (.70, .67, .58), ((.030, .055, .030), (.150, .130, .060)), True, None),
     'kelly': lambda: (S('wool_suit', (.215, .200, .170), (.330, .312, .270), ((.13, .10, .08), .0140, .35)), (.20, .27, .40), ((.110, .012, .016), (.260, .200, .120)), False, ((.110, .050, .020), (.240, .125, .055)))}
    if w in suits:
        cloth, sh, ti, vest, lea = suits[w](); dirt = {'clyde': .8, 'buck': 1., 'dillinger': .25, 'floyd': .6, 'nelson': .45, 'kelly': 0.}[w]; wr, o = W.suit(q, cloth, W.cotton('cotton_shirt', sh, dirt), W.silk('silk_tie', *ti, pitch={'clyde': .018, 'dillinger': .030, 'floyd': .012, 'nelson': .022, 'kelly': .040}[w]) if ti else None, with_vest=vest, leather_c=lea, cut=CUTS[w], dirt=dirt)
        hat = {'clyde': lambda: W.fedora(wr, W.felt('felt_hat', (.050, .040, .033), (.092, .074, .060)), band(), tilt=(.11, .09)), 'buck': lambda: W.fedora(wr, W.felt('felt_hat', (.026, .017, .012), (.056, .037, .025)), band((.020, .013, .009)), brim=.070, crown=.106, tilt=(.05, -.10), hair=.0105),
               'dillinger': lambda: W.boater(wr, W.straw(), band((.010, .012, .030))), 'floyd': lambda: W.fedora(wr, W.felt('felt_hat', (.095, .097, .102), (.165, .168, .174)), band((.012, .012, .014)), brim=.058, crown=.100, tilt=(.02, .09)),
               'nelson': lambda: W.newsboy(wr, S('wool_cap', (.060, .046, .030), (.130, .100, .066), scale=1.4, weave=.45), None), 'kelly': lambda: W.fedora(wr, W.felt('felt_hat', (.36, .32, .25), (.50, .46, .37)), band((.030, .012, .010)), brim=.063, crown=.101, tilt=(.10, .03))}[w]()
    else:
        wr = W.Wearer(q); o = []; name = {'bonnie': 'knit', 'blanche': 'riding', 'ma_barker': 'dress', 'st_clair': 'coat'}[w]; stock = lambda c: W.stockings(wr, W.nylon('nylon_stocking', c), name, top={'bonnie': .435, 'ma_barker': .395, 'st_clair': .385}[w])  # not far above the hem, or a stride pushes the knee through the skirt
        if w == 'bonnie':
            arms = .33; t, sh = W.blouse(q, wr, W.knit('knit_top', (.330, .062, .030), (.50, .42, .30), .020), name, ease=.006, sleeve=.40, sleeve_r=(.045, .040, .036), hem=.985); s = W.skirt(q, wr, S('wool_skirt', (.030, .022, .018), (.060, .045, .036)), name, hem=.335, flare=.030, folds=6, depth=.010, over=[], belt=W.leather('leather_belt')); o = [t, *s, stock((.44, .285, .215)), W.shoe_pair(wr, W.leather('leather_shoe', (.022, .010, .006), (.065, .030, .016)), name)]; hat = W.beret(wr, W.felt('felt_hat', (.030, .014, .012), (.075, .032, .026)))
        if w == 'blanche':
            arms = .90; t, sh = W.blouse(q, wr, W.cotton('cotton_blouse', (.62, .58, .50)), name, ease=.013, sleeve=.955, sleeve_r=(.054, .050, .040), neck='round', hem=.978, shrink=-.025); f = wr.form; V, F, pin = W.T.trousers(f, waist=1.02, hem=.34, hemr=.050, knee=.062, thigh=.138, ease=.016); V, F, pin = W.clip(V, F, np.minimum(V[:, 2] - .335, 1.004 - V[:, 2]), [pin[:, None]]); pin = np.maximum(pin, ss(.95, .985, V[:, 2])[:, None]); D = W.T.drape('breeches', V, F, pin[:, 0], [(f.co, f.F)], frames=22, bend=4.); D = W.hug(f, D, ss(.440, .395, V[:, 2]), .0022); H = W.low_hull(f); th = np.linspace(-np.pi, np.pi, 96, endpoint=False); z = np.full(96, 1.0); R = H.at(z, th) + .013; c = H.cyat(z); ring = np.stack([np.sin(th) * R, c - np.cos(th) * R, z], 1)
            lea = W.leather('leather_boot', (.030, .014, .007), (.105, .050, .024)); o = [t, W.part('outfit_riding_breeches', wr, D, F, S('wool_breeches', (.135, .105, .066), (.235, .190, .125)), .0022, fab=W.fab_of(f, V)), W.belt_(wr, lea, name, 1.0, ring), W.boots(wr, lea, kit.material('leather_sole', (.018, .010, .007), .55), name), W.scarf(wr, W.crepe('silk_scarf', (.24, .020, .022), ((.60, .56, .46), (.60, .56, .46)), .016, .16), name), W.spectacles(wr, kit.material('metal_frames', (.35, .28, .16), .3, 1.), kit.material('glass_dark', (.010, .012, .010), .05, 0, Alpha=.72), name)]
        if w == 'ma_barker':
            m = W.crepe('crepe_dress', (.028, .030, .058), ((.36, .34, .36), (.22, .050, .050)), .020, .22); arms = .88; t, sh = W.blouse(q, wr, m, name, neck='high', ease=.014, sleeve=.93, sleeve_r=(.060, .054, .042), hem=.998, shrink=-.022); s = W.skirt(q, wr, m, name, waist=1.02, hem=.300, flare=.050, folds=10, depth=.014, belt=W.leather('leather_belt', (.008, .007, .007), (.020, .017, .016))); o = [t, *s, stock((.20, .115, .08)), W.shoe_pair(wr, W.leather('leather_shoe', (.008, .006, .006), (.022, .016, .014)), name)]; hat = W.cloche(wr, W.felt('felt_hat', (.016, .014, .020), (.036, .031, .042)), band((.055, .020, .024)))
        if w == 'st_clair':
            m = S('wool_coat', (.060, .012, .026), (.120, .028, .052), weave=.6); t, sh = W.blouse(q, wr, m, name, ease=.017, sleeve=.965, sleeve_r=(.060, .054, .047), neck='vee', hem=.998, shrink=-.02, drop=.0); s = W.skirt(q, wr, m, name, waist=1.02, hem=.285, flare=.045, folds=7, depth=.010, ease=.012, belt=W.leather('leather_belt', (.006, .005, .005), (.016, .013, .012))); arms = .92
            fr = W.fur(wr, fig.hair_material('hair_fur', (.016, .011, .008), (.060, .040, .028), .6), name); o = [t, *s, stock((.115, .058, .038)), W.shoe_pair(wr, W.leather('leather_shoe', (.006, .005, .005), (.016, .012, .012)), name), W.join('outfit_coat_fur', fr)]; hat = W.cloche(wr, W.felt('felt_hat', (.030, .008, .015), (.070, .018, .032)), band((.010, .008, .010)), low=.026, jewel=kit.material('metal_jewel', (.75, .62, .30), .18, 1.))
    for x in o: lighter(x, 40000)
    if hat: lighter(hat, 24000)
    for x in o + ([hat] if hat else []): x.data.transform(Matrix.Scale(k, 4))
    return o, hat, arms

WEARS = {'clyde': 'shoes trousers jacket shirt tie waistcoat', 'buck': 'shoes trousers jacket shirt', 'dillinger': 'shoes trousers jacket shirt tie waistcoat', 'floyd': 'shoes trousers jacket shirt tie waistcoat', 'nelson': 'shoes trousers jacket shirt tie waistcoat', 'kelly': 'shoes trousers jacket shirt tie',
         'bonnie': 'top skirt belt stockings shoes', 'blanche': 'top breeches belt boots scarf glasses', 'ma_barker': 'top skirt belt stockings shoes', 'st_clair': 'top skirt belt stockings shoes fur'}

def big_head(K, by=.045):
    """a slightly larger head than the average of the base: under a hat and above padded shoulders heads look small"""
    def edit(co):
        rig = __import__('json').load(open(os.path.join(base.data_dir(), 'rigs', 'default.mhskel'))); j = lambda n: co[rig['joints'][rig['bones'][n]['head']]].mean(0); a, h = j('neck02'), j('head'); k = ss(a[1], h[1] + .15, co[:, 1]) * (np.abs(co[:, 0]) < 1.6); import bones; return bones.shape(co + (co - (a + h) / 2) * (by * k)[:, None], {**(bones.WOMAN if K['build'].get('sex') == 'female' else {}), **(K.get('bones') or {})})
    return edit

def make(who, final=False):
    K = looks.LOOK[who]; p = base.person(K['build'], {n: v * K.get('strong', 1.) for n, v in K['shape'].items()}, K['tall'], big_head(K)); p.who = who; p.B_ = p.bones; fig.landmarks(p); fig.close_lips(p); fig.clear_eyes(p); p.isl['mouth_id'] = next(r for r in set(p.isle.tolist()) if 350 < (p.isle == r).sum() < 450); parts = head(p, K, final); hat = None
    if not (os.environ.get('BARE') or os.environ.get('CLAY')): o, hat, arms = dressed(p); parts += [body(p, K, arms)] + o; have = {x.name.split('_')[-1] for x in o if len(x.data.polygons) > 50}; miss = set(WEARS[who].split()) - have; assert not miss, f'{who} would go out without {miss}'
    return p, parts, hat

if __name__ == '__main__':
    a = sys.argv[1:]; ids = list(looks.LOOK) if a[0] == 'all' else a[0].split(','); mode = a[1] if len(a) > 1 else 'draft'; views = (a[2] if len(a) > 2 else 'bust,full').split(','); env = os.environ.get; row = []
    for who in ids:
        s = kit.reset(); fig.kit = kit; p, parts, hat = make(who, mode == 'final'); print(who, 'tris', kit.tris(parts + ([hat] if hat else [])), {o.name: kit.tris([o]) // 1000 for o in parts + ([hat] if hat else []) if kit.tris([o]) > 3000})
        if mode == 'final':
            import finish; by = {o.name: o for o in parts}; by['_with_head'] = [by.pop(n) for n in list(by) if n.startswith(('eye', 'lashes', 'hair_brows', 'mouth'))]; by['_coarse'] = p.coarse; finish.export(who, p, by, {hat.name: hat} if hat else {}, float(env('TEX', 1))); continue
        studio.setup(s)
        for o in parts:
            for q in (o.data.shape_keys.key_blocks if o.data.shape_keys else []): q.value = float(q.name in env('MORPH', '').split(','))
        if env('CLAY'):  # CLAY=1: grey clay without hair, brows and colour, everybody in one picture: can they be told apart?
            clay = kit.material('clay', (.34, .32, .30), .62)
            for o in parts: o.data.materials.clear(); o.data.materials.append(clay); o.hide_render = o.name.startswith('lash') or 'wet' in o.name
        if hat and env('HAT') == '0': hat.hide_render = True
        hd = p.bones['head'][1]; fs = studio.shoot(who, p.height, views, size=tuple(map(int, env('SIZE', '460x560').split('x'))), samples=int(env('SAMPLES', 20)), head=(0, -.07, 0)); studio.sheet(fs, os.path.join(kit.ROOT, 'shots', 'blender', env('OUT', who) + '.jpg')); row += fs
    if env('CLAY') and mode != 'final': studio.sheet(row, os.path.join(kit.ROOT, 'shots', 'blender', env('OUT', 'clay') + '.jpg'), cols=len(views) * min(3, len(ids)))
