"""1930s clothes on the tailor's shells: three-piece suit, shirt, tie, shoes, fedora. Sizes in metres; every function takes the wearer, so other people get their own fit."""
import bpy, math, numpy as np, kit, figure as fig, tailor as T, fitting as FT
from figure import ss, nrm, NT
from mathutils import Vector
from mathutils.bvhtree import BVHTree
A = np.array

def clip(V, F, f, attrs=()):
    """keeps the part where f >= 0, with a clean edge exactly on f = 0"""
    V = np.asarray(V, float); f = np.where(np.abs(f) < 1e-7, 1e-7, f); add = {}; NV = [V]; ex = [[np.asarray(a, float)] for a in attrs]; n = len(V); out = []; cut = []
    def mid(a, b):
        k = (min(a, b), max(a, b))
        if k not in add: add[k] = n + len(add); t = f[k[0]] / (f[k[0]] - f[k[1]]); cut.append((k, t))
        return add[k]
    for q in F:
        s = [f[i] > 0 for i in q]
        if all(s): out.append(list(q)); continue
        if not any(s): continue
        p = []
        for a, b in zip(q, list(q[1:]) + [q[0]]):
            if f[a] > 0: p.append(a)
            if (f[a] > 0) != (f[b] > 0): p.append(mid(a, b))
        if len(p) >= 3: out.append(p)
    if cut: i = A([k for k, _ in cut]); t = A([t for _, t in cut])[:, None]; NV.append(V[i[:, 0]] * (1 - t) + V[i[:, 1]] * t); [e.append(e[0][i[:, 0]] * (1 - t) + e[0][i[:, 1]] * t) for e in ex]
    V = np.concatenate(NV); used = np.unique([i for q in out for i in q]); mp = np.full(len(V), -1); mp[used] = np.arange(len(used)); F = [[int(mp[i]) for i in q] for q in out]; r = [np.concatenate(e)[used] for e in ex]; return (V[used], F, *r)

class Skin:
    """a draped surface that patches are laid on"""
    def __init__(s, V, F): s.V = np.asarray(V); s.F = F; s.b = BVHTree.FromPolygons([Vector(v) for v in s.V], [list(map(int, f)) for f in F])
    def front(s, x, z, y0=-1.): h = s.b.ray_cast(Vector((x, y0, z)), Vector((0, 1, 0))); return (A(h[0]), A(h[1]) * (1 if h[1][1] < 0 else -1)) if h[0] else (None, None)
    def near(s, P): h = [s.b.find_nearest(Vector(q)) for q in P]; return A([a[0] for a in h]), A([a[1] for a in h])
    def lay(s, xz, off):
        """grid of (x,z) -> points `off` above the surface seen from the front. Missing hits are filled from their neighbours"""
        xz = np.asarray(xz, float); sh = xz.shape[:-1]; q = xz.reshape(-1, 2); P = np.full((len(q), 3), np.nan); N = np.tile(A([0, -1., 0]), (len(q), 1))
        for i, (x, z) in enumerate(q):
            a, n = s.front(x, z)
            if a is not None: P[i] = a; N[i] = n
        bad = np.isnan(P[:, 0]); good = np.where(~bad)[0]
        for i in np.where(bad)[0]: j = good[np.abs(q[good] - q[i]).sum(1).argmin()]; P[i] = [q[i][0], P[j][1], q[i][1]]; N[i] = N[j]
        N = N.reshape(*sh, 3)
        for _ in range(3): N = nrm(N + sum(np.roll(N, k, 0) for k in (1, -1)) * .0 + A([0, -.15, 0]))
        return P.reshape(*sh, 3) + N * np.broadcast_to(off, sh)[..., None], N

def grid(P, flip=False, close=False):
    n, m = P.shape[:2]; k = m if close else m - 1; F = [[i * m + j, i * m + (j + 1) % m, (i + 1) * m + (j + 1) % m, (i + 1) * m + j] for i in range(n - 1) for j in range(k)]; return P.reshape(-1, 3), [f[::-1] for f in F] if flip else F

def part(name, w, V, F, mat, thick=0., sub=0, weights=None, fab=None, offset=-1, bevel=0., crease=False):
    o = kit.mesh(name, np.asarray(V).tolist(), [list(map(int, f)) for f in F], mat); fig.set_attr(o.data, 'rest', V); fab = np.asarray(V)[:, [0, 2, 1]] if fab is None else np.asarray(fab); fig.set_attr(o.data, 'fab', fab if fab.shape[1] == 3 else np.c_[fab, 0 * fab[:, 0]])
    fig.add_weights(o, weights or w.form.weights(np.asarray(V)))
    if thick: m = o.modifiers.new('t', 'SOLIDIFY'); m.thickness = thick; m.offset = offset; m.use_even_offset = False; m.use_rim_only = not bevel and offset == -1  # the inside of a garment is never seen: only its turned edge
    if bevel: m = o.modifiers.new('b', 'BEVEL'); m.width = bevel; m.segments = 2; m.angle_limit = .8
    if sub: m = o.modifiers.new('s', 'SUBSURF'); m.levels = m.render_levels = sub
    if thick or sub or bevel: kit.apply_modifiers(o)
    o.data.shade_smooth(); return o

def tube(path, r, n=8, squash=1., up=(0, 0, 1)):
    path = np.asarray(path, float); t = nrm(np.gradient(path, axis=0)); s = nrm(np.cross(t, A(up) + 1e-4)); u = np.cross(s, t); a = np.linspace(0, 2 * np.pi, n, endpoint=False); r = np.broadcast_to(r, len(path)); return grid(np.stack([path + (s * np.cos(b) + u * np.sin(b) * squash) * r[:, None] for b in a], 1), False, True)

def join(name, objs):
    objs = [o for o in objs if o]; kit.select(objs); bpy.ops.object.join(); o = objs[0]; o.name = name; o.data.name = name; return o

# ---------------------------------------------------------------- cloth materials
def wool(name, a, b, stripe=None, rough=.86, scale=1., weave=1., lint=.14):
    """worsted: two tones of yarn in a herringbone, slubs, a little lint and wear; optional chalk stripe (colour, spacing, strength)"""
    s = NT(name); f = s.n('Attribute', 1, dict(attribute_name='fab')); x = s.t.nodes.new('ShaderNodeSeparateXYZ'); s.set(x.inputs[0], f); u, v = x.outputs[0], x.outputs[1]; W = .008 * scale; zig = s.math('PINGPONG', u, W); d = s.math('MULTIPLY', s.add(v, zig), 1 / (.0016 * scale)); tw = s.math('SINE', s.mul(d, 2 * math.pi)); tw = s.ramp(tw, -.6, .6)
    yarn = s.noise(900 / scale, 2, .6); big = s.noise(9, 4, .6); mid = s.noise(70, 4, .65); c = s.mix(s.add(s.mul(tw, .55 * weave), s.mul(yarn, .45)), a, b); c = s.mix(s.ramp(big, .3, .75), c, s.mix(.5, c, tuple(A(a) * .55))); c = s.mix(s.mul(s.ramp(mid, .50, .9), lint), c, tuple(np.minimum(A(b) * 1.5, 1)))
    if stripe: q = s.math('PINGPONG', u, stripe[1]); q = s.ramp(q, .0011, .0004); c = s.mix(s.mul(s.mul(q, s.ramp(yarn, .25, .6)), stripe[2]), c, stripe[0])
    h = s.add(s.mul(tw, .6 * weave), s.add(s.mul(yarn, .7), s.mul(mid, .9))); return s.put(Base_Color=c, Roughness=rough, Specular_IOR_Level=.22, Sheen_Weight=.22, Sheen_Roughness=.45, Normal=s.n('Bump', 0, Strength=.8, Distance=.0005, Height=h))
def stitches(s, at=.0052, long=.0026):
    """one line of machine stitches beside a turned edge; `seam` holds the way along the edge and the distance from it"""
    f = s.n('Attribute', 1, dict(attribute_name='seam')); x = s.t.nodes.new('ShaderNodeSeparateXYZ'); s.set(x.inputs[0], f); gap = s.math('ABSOLUTE', s.add(x.outputs[1], -at)); return s.mul(s.mul(s.ramp(gap, .00055, .00025), s.ramp(s.math('PINGPONG', x.outputs[0], long / 2), .0002, .0005)), x.outputs[2])
def cotton(name, c0=(.70, .68, .63), dirt=0.):
    """dirt: 0 fresh from the laundry, 1 slept in"""
    s = NT(name); y = s.noise(1100, 2); m = s.noise(24, 4); c = s.mix(s.ramp(m, .3, .75), c0, tuple(A(c0) * A([.90, .87, .80]))); st = stitches(s); c = s.mix(s.mul(st, .28), c, tuple(A(c0) * .45)); cr = s.math('ABSOLUTE', s.add(s.noise(13, 3, .45, dist=.6), -.5)); cr = s.ramp(cr, .035, .0)
    if dirt: gm = s.n('Attribute', 1, dict(attribute_name='grime')); gx = s.t.nodes.new('ShaderNodeSeparateXYZ'); s.set(gx.inputs[0], gm); c = s.mix(s.mul(s.mul(gx.outputs[0], s.ramp(s.noise(60, 4, .65), .25, .65, .45, 1.)), .62 * dirt), c, tuple(A(c0) * A([.52, .46, .37]))); c = s.mix(s.mul(s.ramp(s.noise(7, 4, .6), .50, .75), .22 * dirt), c, tuple(A(c0) * A([.74, .70, .62])))
    return s.put(Base_Color=c, Roughness=.78, Specular_IOR_Level=.25, Subsurface_Weight=.12, Subsurface_Radius=(.6, .55, .5), Subsurface_Scale=.002, Normal=s.n('Bump', 0, Strength=.6, Distance=.0004, Height=s.add(s.add(y, s.mul(s.noise(55, 4), 2.6)), s.add(s.mul(st, -3.), s.mul(cr, 5.5 * dirt)))))
def silk(name, a, b, pitch=.018):
    """tie: small woven figure on a diagonal"""
    s = NT(name); f = s.n('Attribute', 1, dict(attribute_name='fab')); x = s.t.nodes.new('ShaderNodeSeparateXYZ'); s.set(x.inputs[0], f); d = s.math('PINGPONG', s.add(x.outputs[1], x.outputs[0]), pitch / 2); q = s.ramp(d, .0052, .0062); rib = s.math('SINE', s.mul(s.add(x.outputs[1], s.mul(x.outputs[0], -1)), 5200.)); c = s.mix(q, a, b); return s.put(Base_Color=c, Roughness=s.ramp(rib, -1, 1, .42, .56), Specular_IOR_Level=.5, Sheen_Weight=.1, Normal=s.n('Bump', 0, Strength=.5, Distance=.0003, Height=s.add(rib, s.mul(s.noise(60, 3), 3.))))
def leather(name, c0=(.030, .013, .007), c1=(.085, .038, .018)):
    s = NT(name); g = s.voro(1400, (1, 1, 1), 'DISTANCE_TO_EDGE'); n = s.noise(26, 5, .65); cr = s.noise(120, 4, .7, (1, .35, 1)); c = s.mix(s.ramp(n, .3, .75), c0, c1); c = s.mix(s.mul(s.ramp(cr, .60, .75), .5), c, tuple(A(c1) * 1.5)); return s.put(Base_Color=c, Roughness=s.ramp(n, .3, .8, .26, .46), Specular_IOR_Level=.5, Coat_Weight=.25, Coat_Roughness=.2, Normal=s.n('Bump', 0, Strength=.5, Distance=.0004, Height=s.add(s.mul(g, 2.), s.mul(cr, 1.5))))
def felt(name, a, b):
    s = NT(name); y = s.noise(1300, 3, .7); m = s.noise(18, 5, .6); c = s.mix(s.ramp(m, .3, .72), a, b); c = s.mix(s.mul(y, .35), c, tuple(np.minimum(A(b) * 1.6, 1))); return s.put(Base_Color=c, Roughness=.93, Specular_IOR_Level=.18, Sheen_Weight=.35, Sheen_Roughness=.4, Normal=s.n('Bump', 0, Strength=.7, Distance=.0005, Height=s.add(y, s.mul(s.noise(240, 3), 1.2))))
def horn(name='button_horn', c=(.022, .013, .008)): s = NT(name); return s.put(Base_Color=s.mix(s.noise(180, 3), c, tuple(A(c) * 3.2)), Roughness=.30)

# ---------------------------------------------------------------- shoes
def shoe_form(p, side):
    """where the foot stands: heel point, direction, outer length"""
    f = [i for i in p.isl_foot[side]]; c = p.co[f]; heel = c[c[:, 1].argmax()]; toes = c[c[:, 1] < c[:, 1].min() + .02].mean(0); d = nrm(A([toes[0] - heel[0], toes[1] - heel[1]])); L = ((c[:, :2] - heel[:2]) @ d).max(); mid = c[:, 0].min() + np.ptp(c[:, 0]) / 2; return heel, d, L
def shoes(w, mat, sole, side):
    p = w.p; sg = 1 if side == 'l' else -1; heel, d, L = shoe_form(p, side); L = L + .024; n = A([-d[1], d[0]]) * 1.; n = n if n[0] * sg > 0 else -n; o = heel[:2] - d * .011 + n * 0; S = np.linspace(0, 1, 64); q = lambda k: np.interp(S, *zip(*k))
    sm = lambda v: np.convolve(np.pad(v, 3, 'edge'), np.hanning(9)[1:-1] / np.hanning(9)[1:-1].sum(), 'valid'); out = sm(q([(0, .010), (.03, .023), (.10, .033), (.38, .034), (.55, .043), (.70, .048), (.84, .0435), (.92, .035), (.97, .023), (1, .010)])); inn = sm(q([(0, .010), (.03, .023), (.10, .032), (.38, .026), (.55, .036), (.70, .044), (.84, .041), (.92, .033), (.97, .022), (1, .010)])); top = sm(q([(0, .058), (.05, .070), (.18, .078), (.30, .092), (.40, .089), (.52, .073), (.64, .058), (.78, .049), (.90, .042), (.97, .031), (1, .018)])); bed = sm(q([(0, .024), (.28, .022), (.48, .010), (.62, .006), (.85, .007), (1, .011)])); en = np.sqrt(np.clip(1 - ((S - .955) / .045) ** 2, 0, 1)) * (S > .955) + (S <= .955); out, inn, top = out * np.maximum(en, .02), inn * np.maximum(en, .02), bed + (top - bed) * np.maximum(en, .02)
    fl = np.linspace(0, math.pi, 41); objs = []; put = lambda a, b, z: np.stack([o[0] + d[0] * a + n[0] * b, o[1] + d[1] * a + n[1] * b, z], -1)
    def sec(i, grow=0.):  # one cross-section, from the outer welt over the top to the inner welt
        c, si = np.cos(fl), np.sin(fl); wd = np.where(c > 0, out[i], inn[i]) + grow; lat = np.sign(c) * np.abs(c) ** .62 * wd; hgt = bed[i] + (top[i] - bed[i] + grow) * si ** .82; lat = lat * (1 - .20 * ss(.55, 1, si) * (S[i] < .5) - .03 * (1 - si) ** 4); return lat, hgt
    G = np.stack([put(np.full(41, S[i] * L), *sec(i)) for i in range(64)]); wr = np.zeros((64, 41)); up = np.sin(fl)[None] ** 2
    for k, c0 in ((.585, .8), (.625, 1.), (.66, .6)): wr -= .0018 * c0 * np.exp(-((S[:, None] - k - .015 * np.cos(fl)[None] ** 2) / .008) ** 2) * up
    capedge = .815; wr += .0017 * ss(capedge - .003, capedge + .003, S[:, None] + .010 * np.cos(fl)[None] ** 2); quarter = S[:, None] - .50 - .06 * np.cos(fl)[None] ** 2; wr += .0017 * ss(.003, -.003, quarter); Nn = np.cross(np.gradient(G, axis=0), np.gradient(G, axis=1)); Nn = nrm(Nn); Nn *= np.sign((Nn * (G - G.mean(1, keepdims=True))).sum(-1).mean()); G = G + Nn * wr[..., None]; W = {'foot_' + side: ss(.80, .66, np.repeat(S, 41)), 'toe_' + side: ss(.66, .80, np.repeat(S, 41))}
    V, F = grid(G, sg > 0); objs.append(part('u', w, V, F, mat, weights=W))
    for off, z0, z1, a0, a1, m in ((.0042, None, 0., 0, 64, sole), (.0008, 0., None, 0, 19, sole)):  # welted sole, stacked heel
        idx = np.arange(a0, a1); lo = np.concatenate([np.stack([S[idx] * L, (out[idx] + off)], 1), np.stack([S[idx[::-1]] * L, -(inn[idx[::-1]] + off)], 1)]); bz = np.r_[bed[idx], bed[idx[::-1]]]
        if m is sole and z0 is None: zt, zb = bz + .0012, np.maximum(bz - .0062, 0)
        else: zt, zb = bz - .005, bz * 0
        zb = np.where(zb < .0015, 0, zb); lo[:, 0] += np.where(lo[:, 0] < L * .5, -off * .6, off * .8) * (np.abs(lo[:, 1]) < .03); rows = [(1, zt), (1.0, zt * .8 + zb * .2), (1.0, zt * .2 + zb * .8), (.985, zb)]; P = np.stack([put(lo[:, 0], lo[:, 1] * k, z) for k, z in rows]); V, F = grid(P, sg < 0, True); m_ = len(lo); cap = [[j, j + 1, m_ - 2 - j, m_ - 1 - j] for j in range(m_ // 2 - 1)]; F = F + [[3 * m_ + i for i in (c if sg < 0 else c[::-1])] for c in cap] + [c[::-1] if sg < 0 else c for c in cap]
        q2 = np.tile(lo[:, 0] / L, 4); objs.append(part('s', w, V, F, m, weights={'foot_' + side: ss(.80, .66, q2), 'toe_' + side: ss(.66, .80, q2)}))
    R = Skin(objs[0].data and A([v.co[:] for v in objs[0].data.vertices]), [list(f.vertices) for f in objs[0].data.polygons]); wf = lambda V: {'foot_' + side: np.ones(len(V))}
    for k in range(5):  # laces and eyelets
        s0 = .335 + k * .036; a = s0 * L; t = np.linspace(-1, 1, 9); hw = .0125; P = put(np.full(9, a), t * hw, np.full(9, .15)); hit = [R.b.ray_cast(Vector(x), Vector((0, 0, -1)))[0] for x in P]
        if any(h is None for h in hit): continue
        P = A(hit) + A([0, 0, 1.]) * (.0012 + .0009 * (1 - t ** 2))[:, None]; V, F = tube(P, .0014, 6, .6); objs.append(part('l', w, V, F, kit.material('leather_lace', (.012, .008, .006), .7), weights=wf(V)))
    return objs

# ---------------------------------------------------------------- the wearer
class Wearer:
    def __init__(w, p):
        w.p = p; w.form = T.Form(p); F, TF = p.G['body']; w.B = p.bones; p.isl_foot = {}
        for s, sg in (('l', 1), ('r', -1)): t = p.weights['foot_' + s] + p.weights['toe_' + s]; i = p.bodyv; p.isl_foot[s] = i[(t[i] > .5) & (p.co[i, 0] * sg > 0)]
        w.bodyF = [[int(i) for i in f] for f in F]; w.body = BVHTree.FromPolygons([Vector(v) for v in p.co], w.bodyF)
    def neck_ring(w, up, n=64):
        """neck outline in a plane tilted like a collar; up = height along the neck from its root"""
        a, b = w.B['neck'][1], w.B['head'][1]; ax = nrm(b - a); c = a + ax * up + A([0, .002, 0]); th = np.linspace(-np.pi, np.pi, n, endpoint=False); f = nrm(np.cross(A([1., 0, 0]), ax)); f = f if f[1] < 0 else -f; tilt = .30; out = []
        for t in th:
            d = A([math.sin(t), 0, 0]) + f * math.cos(t); d = nrm(d - ax * math.cos(t) * tilt); h = w.body.ray_cast(Vector(c), Vector(d), .14); out.append(np.linalg.norm(A(h[0]) - c) if h[0] else .06)
        r = A(out); r = np.minimum(r, np.median(r) * 1.35)
        for _ in range(4): r = (np.roll(r, 1) + 2 * r + np.roll(r, -1)) / 4
        D = nrm(np.stack([np.sin(th), 0 * th, 0 * th], 1) + f * np.cos(th)[:, None] - ax * (np.cos(th) * tilt)[:, None]); return th, c, D, r, ax

def smooth(M, n, closed=False, axis=0):
    """evens out a row of points, its ends stay"""
    M = np.array(M, float)
    for _ in range(n):
        q = (np.roll(M, 1, axis) + 2 * M + np.roll(M, -1, axis)) / 4
        if not closed: i = [slice(None)] * M.ndim; i[axis] = [0, -1]; q[tuple(i)] = M[tuple(i)]
        M = q
    return M

class Neckband:
    """where a collar folds: a slanting line round the neck, low under the throat, higher at the nape. th: 0 in front, + = the wearer's left"""
    def __init__(s, w, front=.003, back=.045, n=180):
        s.w = w; nk = w.B['neck'][1]; s.th = np.linspace(-np.pi, np.pi, n, endpoint=False); s.z = lambda t: nk[2] + front + (back - front) * ((1 - np.cos(t)) / 2) ** 1.15; s.nk = nk; s.rows = np.linspace(-.045, .012, 20); s.R = np.stack([s.cast(s.th, d) for d in s.rows]); s.R = smooth(smooth(s.R, 8, True, 1), 2)
    def mid(s, z): return s.nk[1] - .008 - .30 * (z - s.nk[2])
    def cast(s, th, d):
        out = []
        for t, z in zip(th, s.z(th) + d): h = s.w.body.ray_cast(Vector((0, s.mid(z), z)), Vector((math.sin(t), -math.cos(t), 0)), .16); out.append(np.hypot(h[0][0], h[0][1] - s.mid(z)) if h[0] else .16)
        return np.minimum(A(out), .115)
    def at(s, t, d=0., off=0.):
        """points round the neck at the angles t, d above the fold, off the skin"""
        t = np.asarray(t, float); d = np.broadcast_to(d, t.shape).astype(float); v = (np.interp(d, s.rows, np.arange(len(s.rows)))); i = np.clip(v.astype(int), 0, len(s.rows) - 2); g = v - i; u = ((t + np.pi) / (2 * np.pi) % 1) * len(s.th); j = u.astype(int) % len(s.th); h = u - u.astype(int); k = (j + 1) % len(s.th); q = lambda i: s.R[i, j] * (1 - h) + s.R[i, k] * h; r = q(i) * (1 - g) + q(i + 1) * g + off; z = s.z(t) + d; return np.stack([np.sin(t) * r, s.mid(z) - np.cos(t) * r, z], -1)

def leaf(start, way, length, gap, skins, rows, lift=.35, calm=10):
    """a collar's leaf: from its fold every thread runs down along `way`, over whatever lies under it. gap(k): distance kept, k = 0 at the fold, 1 at the edge.
    skins: (skin, more or less distance, True = the leaf sinks onto it, distance forgiven beside the fold). Returns (rows, columns, 3)"""
    n = len(start); m = 28; P = [start]; q = start
    def off(q, k, pull):
        for sk, g, sink, ease in skins:
            c, nn = sk.near(q); nn = nrm(smooth(nn, 3)); dd = ((q - c) * nn).sum(1); over = ss(.011, .004, np.linalg.norm(q - c - nn * dd[:, None], axis=1)); need = g + gap(k) - ease * max(0, 1 - k / .22) - dd; q = q + nn * (np.where(need > 0, np.minimum(need, .012), np.maximum(need, -.0016) * min(1, k / .3) * (sink and pull)) * over)[:, None]
        return q
    for i in range(1, m + 1):
        k = i / m; step = (length / m)[:, None]; e = nrm(way[0] * max(0, 1 - k / lift) + way[1] * min(1, k / lift)); q = off(q + e * step, k, True); q = P[-1] + nrm(q - P[-1]) * step; P.append(q)
    P = np.stack(P); P[1:] = smooth(P[1:], calm, axis=1); P = smooth(P, 3)
    for _ in range(2): P[3:] = np.stack([off(q, (i + 3) / m, False) for i, q in enumerate(P[3:])]); P[1:] = smooth(P[1:], 3, axis=1); P = smooth(P, 1)
    L = np.concatenate([np.zeros((1, n)), np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=2), 0)]); out = np.empty((len(rows), n, 3))
    for j in range(n):
        d = A([r(L[-1, j]) for r in rows])
        for c in range(3): out[:, j, c] = np.interp(d, L[:, j], P[:, j, c])
    return out

HEM = (0., .0010, .0042, .0052, .0062, .0095)  # rows of points beside a stitched edge: the seam sinks in a little
def hemmed(P, front=False):
    """distance of every point of a leaf from its free edges, and how far along them it lies"""
    e = P[-1]; far = np.linalg.norm(np.diff(P, axis=0), axis=2); d = np.concatenate([np.cumsum(far[::-1], 0)[::-1], np.zeros((1, P.shape[1]))]); u = np.r_[0, np.cumsum(np.linalg.norm(np.diff(e, axis=0), axis=1))]; along = np.tile(u, (len(P), 1))
    if front:
        c = np.concatenate([np.zeros((len(P), 1)), np.cumsum(np.linalg.norm(np.diff(P, axis=1), axis=2), 1)], 1); v = np.r_[0, np.cumsum(far[:, 0])]; t = nrm(P[:, 1] - P[:, 0]); a = nrm(P[-1, 0] - P[0, 0]); c = c * np.sqrt(np.clip(1 - (t @ a) ** 2, .05, 1))[:, None]; along = np.where(c < d, v[:, None], along); d = np.minimum(c, d)
    return d, along
def seamed(o, d, along, on=1.): fig.set_attr(o.data, 'seam', np.stack([along, d, 0 * d + on], -1).reshape(-1, 3)); return o

def shirt_collar(w, band, sk, shirt_):
    """the leaf with its long 1930s points, both halves in one sheet: (grid, distance from the edge, along)"""
    half = []; t = np.r_[.020 + A([0, .0012, .0042, .0052, .0062, .0095]) * 14, np.linspace(.235, np.pi, 44)]
    for sg in (1, -1):
        F = band.at(t, .0014, .0020); out = nrm(np.stack([np.sin(t), -np.cos(t), 0 * t], 1)); L = np.interp(t, [.05, .30, .60, 1.0, 1.6, np.pi], [.068, .063, .051, .043, .039, .041]); L = smooth(L, 3); side = np.interp(t, [.05, .5, 1.1, 1.8, np.pi], [.52, .56, .30, .05, 0]); tan = np.stack([np.cos(t), np.sin(t), 0 * t], 1); down = nrm(A([0, 0, -1.]) + tan * side[:, None] + out * .30); first = nrm(out * 1.1 + A([0, 0, -.35]))
        m = lambda P: P * A([sg, 1, 1]); g = lambda k: .0100 - .0035 * max(0, 1 - k / .3) + .0040 * np.exp(-(t / .20) ** 2) * math.sin(min(1, k * 1.3) * math.pi)
        rows = [lambda L, q=q: q * (L - .0095) for q in (0, .018, .045, .09, .18, .30, .44, .58, .72, .86)] + [lambda L, q=q: L - q for q in HEM[::-1]]
        G = leaf(m(F), (m(first), m(down)), L, g, [(sk, 0., False, .03), (shirt_, -.0062, True, 0.)], rows, .16); d, al = hemmed(G, True); half.append((G, d, al))
    (a, da, ua), (b, db, ub) = half; mid = (a[:, -1:] + b[:, -1:]) / 2; mid[..., 0] = 0; a[:, -1:] = b[:, -1:] = mid
    G = np.concatenate([b, a[:, -2::-1]], 1); d = np.concatenate([db, da[:, -2::-1]], 1); al = np.concatenate([ub, ua[:, -2::-1]], 1); n = len(t); G[:, n - 6:n + 5] = smooth(G[:, n - 6:n + 5], 4, axis=1)
    o = kit.mesh('n_', *[x.tolist() if hasattr(x, 'tolist') else x for x in grid(G)]); N = A([v.normal[:] for v in o.data.vertices]).reshape(G.shape); bpy.data.objects.remove(o); N *= np.sign((N[8, n - 1] @ A([0, 1., 0]))); G = G - N * (.00055 * np.exp(-((d - .0052) / .0008) ** 2))[..., None]; return G, d, al

def body_skin(w):
    if not hasattr(w, 'skin_'): w.skin_ = Skin(w.p.co, w.bodyF)
    return w.skin_

def shirt(w, mat, button, open_=False):
    """collar with long 1930s points, front, cuffs; without a tie (open_) its buttons are seen"""
    objs = []; S = T_front(w, .0065, 'shirt'); band = Neckband(w); G, d, al = shirt_collar(w, band, body_skin(w), Skin(*S)); W_ = lambda V: (lambda k: {'neck': .55 * k + .10, 'chest': .90 - .55 * k})(ss(-.030, .010, V[:, 2] - band.z(np.arctan2(V[:, 0], -(V[:, 1] - band.nk[1])))))
    V, F = grid(G); o = part('c', w, V, F, mat, weights=W_(V), fab=np.stack([al, d], -1).reshape(-1, 2)); seamed(o, d, al); L_ = (d[:1] - d) ; fig.set_attr(o.data, 'grime', np.repeat(ss(.016, .001, L_).reshape(-1, 1), 3, 1)); m = o.modifiers.new('t', 'SOLIDIFY'); m.thickness = .0016; m.offset = -1; m.use_even_offset = False; kit.apply_modifiers(o); o.data.shade_smooth(); objs.append(o)
    # the band the leaf is sewn to: up along the neck, over the edge, down again. Its left end laps over the right one under the throat
    t = np.linspace(-np.pi - .0, np.pi + .16, 150) + 0.; lap = ss(np.pi - .10, np.pi + .0, t) * .0014; R = [band.at(t - np.pi, dz, off + lap) for dz, off in ((-.036, .0022), (-.018, .0020), (-.004, .0018), (-.0004, .0022), (.0004, .0030), (-.0006, .0038), (-.004, .0042), (-.012, .0044), (-.022, .0050), (-.036, .0056))]
    V, F = grid(np.stack(R)); objs.append(part('sd', w, V, F, mat, weights=W_(V))); fig.set_attr(objs[-1].data, 'grime', np.ones((len(V), 3)))
    V, F = S; V, F = clip(V, F, np.minimum(.100 - np.abs(V[:, 0]), .012 - V[:, 1])); objs.append(part('f', w, V, F, mat))
    if open_:
        x = A([-1.03, -1, -.74, -.68, -.62, 0, .62, .68, .74, 1, 1.03]) * .0170; z = np.linspace(band.nk[2] - .026, 1.01, 60); k = Skin(*S); P, N = k.lay(np.stack(np.meshgrid(x, z), -1), A([-.0010, .0018, .0018, .0014, .0018, .0018, .0018, .0014, .0018, .0018, -.0010])); V, F = grid(smooth(P, 4), True); o = part('pl', w, V, F, mat); d = np.tile(.0170 - np.abs(x), (60, 1)); objs.append(seamed(o, d, np.repeat(z[:, None], 11, 1)))
        for zz in np.arange(band.nk[2] - .075, 1.02, -.082): P, N = k.lay(A([[0., zz]]), .0022); objs += buttonpart(w, P[0], N[0], .0054, button)
    objs += buttonpart(w, band.at(A([0.]), -.014, .0062)[0], A([0, -1., .15]), .0052, button)  # the button of the collar band
    for s in 'lr':  # cuffs
        e, h = w.B['lower_arm_' + s][1], w.B['hand_' + s][1]; d = nrm(h - e); u = nrm(np.cross(d, A([0, 1., .2]))); v = np.cross(d, u); a = np.linspace(0, 2 * np.pi, 40, endpoint=False); L = np.linalg.norm(h - e); P = []
        for t, g in ((-.05, .0), (-.006, .0), (.006, .0002), (.0075, -.001), (.006, -.0022), (-.03, -.0022)): P.append(e + d * (L + t) + (u * np.cos(a)[:, None] * (.0375 + g) + v * np.sin(a)[:, None] * (.0325 + g)))
        V, F = grid(np.stack(P), False, True); objs.append(part('cf', w, V, F, mat, weights={'lower_arm_' + s: np.full(len(V), .85), 'hand_' + s: np.full(len(V), .15)}))
    return join('outfit_suit_shirt', objs)

def T_front(w, ease, key, x1=.13, z0=1.00, z1=None, steps=2):
    """front and shoulder sheet of a close garment, from the form"""
    f = w.form; co = f.co; nk = w.B['neck'][1]; z1 = z1 or nk[2] + .012; ids, F = T.pick(f, (co[:, 2] > z0 - .05) & (co[:, 2] < T.neckline(f, co) + .03) & (f.arm < .25) & (co[:, 1] < .12)); V = co[ids].copy(); a, r, cy = T.polar(f.hull, V); R = np.maximum(f.hull.at(V[:, 2], a), r) + ease; H = np.stack([np.sin(a) * R, cy - np.cos(a) * R, V[:, 2]], 1); t = ss(1.24, 1.34, V[:, 2])[:, None]; V = H * (1 - t) + (V + f.N[ids] * ease) * t; V, F = T.sub(V, F, steps); return clip(V, F, np.minimum(V[:, 2] - z0, T.neckline(f, V) + .006 - V[:, 2]))

def tie(w, mat, end=1.20):
    """a small four-in-hand: the band under the collar, the knot between its points, the blade that comes out of the knot with a dimple"""
    band = Neckband(w); objs = []; W_ = lambda V: {'neck': np.full(len(V), .35), 'chest': np.full(len(V), .65)}; t = np.linspace(-.75, .75, 40); R = [band.at(t, dz - .0085 * ss(.42, .22, np.abs(t)) * (dz > -.02), off) for dz, off in ((-.0050, .0046), (-.0045, .0066), (-.013, .0072), (-.0225, .0078), (-.023, .0056))]; V, F = grid(np.stack(R)); objs.append(part('n', w, V, F, mat, weights=W_(V), fab=np.stack([V[:, 2] * 1.0, V[:, 0] * 1.2], 1)))
    top = band.at(A([0.]), -.0026, .0062)[0]; low = band.at(A([0.]), -.034, .0050)[0]; ax = nrm(low - top); ax = nrm(A([0, max(ax[1] / -ax[2], -.45) - .10, -1.])); L = .0335; fw = nrm(np.cross(ax, A([1., 0, 0]))); fw = fw if fw[1] < 0 else -fw; n = 56; a = np.linspace(-np.pi, np.pi, n, endpoint=False); rows = []; fb = []
    for k, sc in [(-.045, .02), (-.040, .35), (-.024, .60), (.015, .80), (.0, .92), (.03, 1.), (.09, 1.02)] + [(q, 1.) for q in np.linspace(.16, .86, 15)] + [(.92, .99), (.965, .95), (.985, .86), (.97, .74), (.90, .66)]:  # closed at the top, rolled in below
        hw = np.interp(k, [0, .12, .5, 1], [.0148, .0150, .0118, .0084]) * sc; dep = np.interp(k, [0, .2, .6, 1], [.0072, .0088, .0082, .0062]) * sc; x = np.sign(np.sin(a)) * np.abs(np.sin(a)) ** .86 * hw; y = np.sign(np.cos(a)) * np.abs(np.cos(a)) ** .80 * dep; fr = ss(-.2, .5, np.cos(a)); u = x / .015
        wrap = k - .30 - .16 * u; fold = -.0013 * np.exp(-(wrap / .035) ** 2) + .0007 * np.exp(-((wrap - .10) / .06) ** 2); low_ = k - .80 + .10 * u; fold += -.0006 * np.exp(-(low_ / .03) ** 2) - .0016 * np.exp(-((x + .0005) / .0028) ** 2) * ss(.62, .98, k); lean = .0012 * (k - .3)  # the turn of cloth across the knot, and the beginning of the dimple
        slant = .0016 * u * (1 - k); p = top + ax * (k * L)[..., None] if np.ndim(k) else top + ax * (k * L); rows.append(p + A([1., 0, 0]) * (x + lean)[:, None] + fw * (y + .0050 + fold * fr)[:, None] + ax * slant[:, None]); s = k * L; fb.append(np.stack([-(x * .92 + s * .38) + .004, s * .92 - x * .38], 1))
    V, F = grid(np.stack(rows), False, True); m = kit.mesh('n_', V.tolist(), F); c = V.mean(0); out = sum(1 if v.normal @ (v.co - Vector(c)) > 0 else -1 for v in m.data.vertices) > 0; bpy.data.objects.remove(m); objs.append(part('k', w, V, F if out else [q[::-1] for q in F], mat, weights=W_(V), fab=np.concatenate(fb)))
    sk = Skin(*T_front(w, .0065, 'shirt')); e = top + ax * L * .86 + fw * .0050; zt = e[2]; nz, nu = 48, 25; q = np.linspace(0, 1, nz) ** 1.25; z = zt + (end - zt) * q; dz = zt - z; hw = np.interp(dz, [0, .008, .03, .10, .24], [.0066, .0092, .0135, .0215, .0300]); hw = smooth(hw, 3); u = np.linspace(-1, 1, nu); X = u[None] * hw[:, None] + .0010 * np.exp(-dz / .02)[:, None]; P, N = sk.lay(np.stack([X, np.repeat(z[:, None], nu, 1)], -1), .0026); mid = smooth(P[:, nu // 2, 1], 6); Y = np.minimum(P[..., 1], mid[:, None] + .008); f = ss(0, .055, dz)[:, None]; Y = np.minimum(Y, Y * f + (e[1] - .0008) * (1 - f)); Y = smooth(Y, 5)
    dim = .0052 * np.exp(-((X - .0010 * np.exp(-dz / .02)[:, None]) / (.0024 + .020 * np.minimum(dz, .2)[:, None])) ** 2) * np.exp(-(dz / .040) ** 1.5)[:, None]; Y = Y - .0024 * (1 - np.abs(u) ** 2.5)[None] - .0032 * np.exp(-dz / .035)[:, None] * (1 - u ** 2)[None] + dim; V, F = grid(np.stack([X, Y, np.repeat(z[:, None], nu, 1)], -1), True); objs.append(part('b', w, V, F, mat, .0018)); return join('outfit_suit_tie', objs)

def buttonpart(w, P, N, r, mat, holes=4):
    N = nrm(N); u = nrm(np.cross(N, A([0, 0, 1.]))); v = np.cross(N, u); a = np.linspace(0, 2 * np.pi, 24, endpoint=False); ring = lambda q, h: P + (u * np.cos(a)[:, None] + v * np.sin(a)[:, None]) * q + N * h; V, F = grid(np.stack([ring(r * .8, .0), ring(r, .0008), ring(r, .0018), ring(r * .88, .0025), ring(r * .68, .0016), ring(r * .02, .0016)]), True, True); o = [part('bt', w, V, F, mat)]
    for k in range(2): q = P + N * .0019; e = (u + v) * (.18 * r) * (1 if k else -1); g = (u - v) * r * .22; Vt, Ft = tube(np.stack([q + e - g, q + e + N * .0005, q + e + g]), .0005, 5); o.append(part('th', w, Vt, Ft, kit.material('thread', (.03, .02, .015), .8)))
    return o

def waistcoat(w, mat, but, vee=1.245, z0=.985, buttons=5):
    V, F = T_front(w, .0135, 'vest', z0=z0 - .02, z1=1.46); x = V[:, 0]; z = V[:, 2]; hw = np.interp(z, [vee, 1.44], [.0, .098]); f = np.where(z > vee - .02, np.abs(x) - hw - .0015 * 0, .1); f = np.where((z > vee - .02) & (z <= vee), np.maximum(f, z - z + .001), f); lo = z - (z0 - .012 * np.exp(-((np.abs(x) - .055) / .03) ** 2) + .02 * ss(.012, 0, np.abs(x))); V, F = clip(V, F, np.minimum.reduce([f, lo, np.interp(V[:, 2], [1.20, 1.33], [.165, .105]) - np.abs(V[:, 0]), .025 - V[:, 1]])); o = [part('v', w, V, F, mat, .002)]; sk = Skin(V, F)
    e = np.linspace(z0 + .01, vee, 30); P, N = sk.lay(np.stack([np.stack([np.full(30, -.011 + d), e], 1) for d in (0, .001, .012)]), A([.0002, .0022, .0004])[:, None]); V, F = grid(P); o.append(part('e', w, V, F, mat))
    for k in range(buttons): zz = vee - .012 - k * .045; P, N = sk.lay(A([[.001, zz]]), .0024); o += buttonpart(w, P[0], N[0], .0068, but)
    return join('outfit_suit_waistcoat', o)

def armhole(w, D):
    """where the sleeve is sewn in: > 0 on the sleeve"""
    o = np.full(len(D), -1.); TT, J = FT.hang(w.B); M = FT.blend(w.form.weights(D), TT, len(D)); H = np.einsum('nij,nj->ni', M, np.c_[D, np.ones(len(D))])[:, :3]; out = getattr(w, 'corner', .012)  # seen with the arms down: a seam that falls from the corner of the shoulder and turns in under the arm
    for s, sg in (('l', 1), ('r', -1)): u, e = w.B['upper_arm_' + s][1], w.B['lower_arm_' + s][1]; ax = nrm(e - u); q = D - u; j = J[s][0]; d = H[:, 0] * sg - (j[0] * sg + min(out, .036) - .014 - (min(out, .036) + .002) * ss(.02, -.075, H[:, 2] - j[2])); rad = np.linalg.norm(q - (q @ ax)[:, None] * ax, axis=1); a2 = nrm(w.B['hand_' + s][1] - e); q2 = D - e; rad = np.where(q2 @ a2 > 0, np.minimum(rad, np.linalg.norm(q2 - (q2 @ a2)[:, None] * a2, axis=1)), rad); k = D[:, 0] * sg > 0; far = .070 + .12 * np.maximum((D - u) @ ax, 0) - rad; o[k] = (.5 * (d + far - np.sqrt((d - far) ** 2 + .016 ** 2)) + .003)[k]  # close under the arm, and round: no corner where the two cuts meet
    return o

def suit_jacket(w, V, F, fab, mat, but, top=1.075, step=.100, hem=.755):
    """cuts the front of the draped shell and lays on lapels, collar, pockets, buttons and edges"""
    nk = w.B['neck'][1]; sk0 = Skin(V, F); x, z = V[:, 0], V[:, 2]; fr = V[:, 1] < nk[1] + .015; gorge = 1.405; fold = lambda q: np.interp(q, [top, top + .02, 1.25, 1.34, gorge, gorge + .015, 1.47], [.004, .012, .042, .055, .058, .072, .085]); low = lambda q: np.interp(q, [hem - .02, hem, hem + .02, hem + .05, hem + .10, top - .06], [.11, .070, .040, .022, .008, -.02])
    f = np.where(fr, np.where(z > top, np.abs(x) - fold(z), np.abs(x) - low(z)), 1.); f = np.where(fr & (z > gorge), np.maximum(f, -1), f); V, F, fab = clip(V, F, f, [fab]); sew = armhole(w, V); sew = T.relax(np.repeat(sew[:, None], 3, 1), F, 24, np.ones(len(V)))[:, 0]; o = []  # an even line
    VN = vnormals(V, F)
    for q, c in ((-sew, slice(0, 2)), (sew + .006, slice(2, 4))): Vq, Fq, fq, nq, sq = clip(V, F, q, [fab, VN, sew[:, None]]); Vq = Vq - nq * (.0036 * ss(.0005, -.0030, sq)) if c.start else Vq; o.append(part('j', w, Vq, Fq, mat, .0024, weights=skirt_weights(w, Vq), fab=fq[:, c]))  # body and sleeves are separate pieces of cloth with a seam between them
    lapels = []
    for sg in (1, -1):
        n = 52; zz = np.r_[np.linspace(top - .004, gorge - .002, n - 5), gorge + A([-.0012, -.0004, .0004, .0012, .0020])]; t = np.clip((zz - top) / (gorge - top), 0, 1); wid = .074 * np.sin(t ** .72 * np.pi * .54) ** .9 + .0012; F0, N0 = sk0.lay(np.stack([sg * (fold(zz) - .001), zz], -1), .0012); up = nrm(F0[n - 6] - F0[n - 9]); q, nn = sk0.near(F0[n - 6] + up * (zz[n - 5:] - zz[n - 6])[:, None]); nn *= np.sign(-nn[:, 1:2]); F0[n - 5:] = q + nn * .0012; F0 = smooth(F0, 6)  # near the shoulder a look from the front would find the back
        G = leaf(F0, (nrm(np.stack([sg * (.55 + 2. * ss(.86, .98, t)), 0 * t - 1, .05 - 1.2 * ss(.86, .98, t)], 1)), nrm(np.stack([sg + 0 * t, 0 * t, .14 - .80 * ss(.66, 1, t)], 1))), wid, lambda k: .0046 + .0036 * math.exp(-((k - .13) / .14) ** 2) * (1 - .85 * ss(.84, .97, t)), [(sk0, 0., True, .006)], [lambda L, q=q: q * max(L - .0095, L * .2) for q in (0, .025, .06, .11, .18, .28, .42, .58, .76)] + [lambda L, q=q: L - min(q, L * .8 * q / .0095) for q in HEM[::-1]], .10, 10)
        Vv, Ff = grid(G, sg < 0); far = np.concatenate([np.zeros((1, n)), np.cumsum(np.linalg.norm(np.diff(G, axis=0), axis=2), 0)]); lp = Skin(Vv, Ff); nr = lp.near(Vv[::9])[1]; Ff = Ff if nr[:, 1].mean() < 0 else [q[::-1] for q in Ff]; lapels.append(Skin(Vv, Ff)); o.append(part('lp', w, Vv, Ff, mat, .0030, offset=0, bevel=.0008, fab=np.stack([.3 + fold(zz)[None] + far, zz[None] + 0 * far], -1).reshape(-1, 2)))
        z = top - .165; pw = .150; xs = np.linspace(.070, .070 + pw, 20); v = np.linspace(0, 1, 8); xz = np.stack([sg * np.repeat(xs[None], 8, 0), z + .006 * np.linspace(0, 1, 20)[None] - v[:, None] * .052 * np.ones((1, 20))], -1); a = np.linspace(-.35, 1.05, 20); P = side_lay(w, sk0, sg, a, z, v, .052); Vv, Ff = grid(P, sg > 0); o.append(part('fl', w, Vv, Ff, mat, .0032, offset=0, bevel=.0008, fab=np.stack([np.repeat(a[None] * .15, 8, 0), -v[:, None] * .052 * np.ones((1, 20)) + z], -1).reshape(-1, 2)))
    # collar: round the back of the neck, meeting the lapels
    band = Neckband(w); C, _, _ = shirt_collar(w, band, body_skin(w), Skin(*T_front(w, .0065, 'shirt'))); under_ = Skin(*grid(C)); t0 = .66; t = np.r_[t0 + A([0, .0012, .0042, .0052, .0062, .0095]) * 14, np.linspace(t0 + .19, 2 * np.pi - t0 - .19, 72), 2 * np.pi - t0 - A([.0095, .0062, .0052, .0042, .0012, 0]) * 14]; ab = np.minimum(t, 2 * np.pi - t); sd = np.sign(np.sin(t)); X = np.interp
    drop = X(ab, [.6, 1.0, 1.6, np.pi], [-.026, -.019, -.0135, -.0115]); F0 = band.at(t, drop, X(ab, [.6, 1.1, np.pi], [.0135, .0125, .0075])); q, nn = under_.near(F0); dd = ((F0 - q) * nn).sum(1); hz = nrm(np.stack([np.sin(t), -np.cos(t), 0 * t], 1)); nn *= np.sign((nn * hz).sum(1))[:, None]; dd = ((F0 - q) * nn).sum(1); F0 = smooth(F0 + hz * np.maximum(.0042 - dd, 0)[:, None], 6); tan = np.stack([np.cos(t), np.sin(t), 0 * t], 1) * sd[:, None]
    for sg in (1, -1): g0, gn = sk0.lay(A([[sg * (fold(gorge) - .003), gorge - .003]]), .0070); F0 += (g0[0] - F0[0 if sg > 0 else -1]) * (ss(1.25, t0, ab) * (sd == sg))[:, None]  # its fold runs on into the fold of the lapel
    L = smooth(X(ab, [.6, .8, 1.1, 1.6, np.pi], [.036, .043, .049, .052, .056]), 3); down = nrm(A([0, 0, -1.]) + hz * X(ab, [.8, 2.5, np.pi], [.45, .45, .30])[:, None] + tan * X(ab, [.6, 1.2, 1.9, np.pi], [1.15, .35, .05, 0])[:, None]); G = leaf(F0, (nrm(hz * X(ab, [.8, 2.5, np.pi], [1.2, 1.15, .8])[:, None] + A([0, 0, -.3])), down), L, lambda k: .0054 + .0020 * math.sin(min(1, k * 1.2) * math.pi) * ss(t0, t0 + .5, ab) * ss(3.1, 2.3, ab), [(under_, -.0010, False, .0), (sk0, .0010, True, .006)] + [(q, -.0010, False, .004) for q in lapels], [lambda L, q=q: q * (L - .0095) for q in (0, .03, .07, .13, .22, .34, .48, .63, .80)] + [lambda L, q=q: L - q for q in HEM[::-1]], .20, 14)
    sh = ss(t0, t0 + .30, ab)[:, None]; st = [F0 + (A([0, 0, dz]) - hz * off) * (sh * .96 + .04) for dz, off in ((-.024, .0030), (-.012, .0034), (-.003, .0024))]; Vv, Ff = grid(np.concatenate([np.stack(st), G])); lg = np.r_[0, np.cumsum(np.linalg.norm(np.diff(F0, axis=0), axis=1))]; fb = np.stack([np.tile(lg, (len(G) + 3, 1)) - lg[-1] / 2, np.r_[-.024, -.012, -.003, np.r_[0, np.cumsum(np.linalg.norm(np.diff(G, axis=0), axis=2).mean(1))]][:, None] * np.ones((1, len(t)))], -1).reshape(-1, 2); o.append(part('cl', w, Vv, Ff, mat, .0024, offset=0, bevel=.0008, fab=fb))
    # welt pocket, front edge, buttons
    P, N = sk0.lay(np.stack([np.stack([np.linspace(.088, .172, 14), 1.268 + d + .10 * (np.linspace(.088, .172, 14) - .088)], 1) for d in (0, .001, .020, .021)]), A([.0002, .0024, .0024, .0002])[:, None]); Vv, Ff = grid(P); o.append(part('wp', w, Vv, Ff, mat, sub=1))
    e = np.linspace(hem + .10, top + .004, 40); xe = -.018 * ss(hem + .10, hem + .17, e); P, N = sk0.lay(np.stack([np.stack([xe + d, e], 1) for d in (-.0004, .0, .0015, .020)]), A([.0002, .0024, .0030, .0004])[:, None]); Vv, Ff = grid(P); o.append(part('ed', w, Vv, Ff, mat))
    for z in (top - .008, top - .008 - step): P, N = sk0.lay(A([[.0, z]]), .0032); o += buttonpart(w, P[0], N[0], .0100, but)
    for s in 'lr':  # three sleeve buttons at the back of the cuff
        e_, h = w.B['lower_arm_' + s][1], w.B['hand_' + s][1]; d = nrm(h - e_); out = nrm(A([.55 if s == 'l' else -.55, .75, -.1])); out = nrm(out - d * (out @ d)); L = np.linalg.norm(h - e_)
        for k in range(3):
            q = e_ + d * (L - .034 - k * .016); hit = sk0.b.ray_cast(Vector(q + out * .12), Vector(-out))
            if hit[0]: nn = A(hit[1]); nn = nn if nn @ out > 0 else -nn; o += buttonpart(w, A(hit[0]) + nn * .0022, nn, .0068, but)
    o = join('outfit_suit_jacket', o); v = A([q.co[:] for q in o.data.vertices]); low = v[:, 2] < 1.02; W = skirt_weights(w, v)  # flaps, edges and buttons move with the cloth under them
    for n in [g.name for g in o.vertex_groups if g.name[:9] in ('upper_leg', 'lower_leg') or g.name in ('hips', 'spine', 'chest')]:
        g = o.vertex_groups[n]
        for i in np.where(low)[0].tolist(): g.add([i], float(W.get(n, np.zeros(len(v)))[i]), 'REPLACE')
    W, free = off_arm(w, v, W); free = np.where(free & ~low)[0]
    for n, q in W.items():
        g = o.vertex_groups.get(n) or o.vertex_groups.new(name=n)
        for i in free.tolist(): g.add([i], float(q[i]), 'REPLACE')
    return o

def off_arm(w, v, W, long=.090):
    """under the arm the coat hangs from the shoulder: a raised arm takes the cloth with it at the seam, and nothing any more `long` below. By place alone, so that body, sleeve, lapel and pocket stay together"""
    d = -armhole(w, v); top = np.where(v[:, 0] > 0, w.B['upper_arm_l'][1][2], w.B['upper_arm_r'][1][2]); k = ss(.0, long, d) * ss(top + .02, top - .06, v[:, 2]); W = {n: np.asarray(q, float).copy() for n, q in W.items()}; took = np.zeros(len(v))
    for n in W:
        if n[:9] in ('upper_arm', 'lower_arm'): took += W[n] * k; W[n] *= 1 - k
    rest = sum(q for n, q in W.items() if n in ('chest', 'spine', 'hips')); to = took * np.where(rest > .02, .70, 0.)
    for n in ('chest', 'spine', 'hips'):
        if n in W: W[n] += to * W[n] / np.maximum(rest, 1e-6)
    for s, m in (('l', v[:, 0] > 0), ('r', v[:, 0] <= 0)): W['shoulder_' + s] = W.get('shoulder_' + s, np.zeros(len(v))) + (took - to) * m
    return W, k > .001

def skirt_weights(w, V, legs=.50):
    """a jacket hangs from the shoulders: its skirt follows the hips and only a little of each leg, evenly from side to side"""
    W = w.form.weights(V); z = V[:, 2]; low = ss(1.00, .90, z); L = {n: v for n, v in W.items() if n[:9] in ('upper_leg', 'lower_leg')}; hip = w.B['upper_leg_l'][1][2]; amount = legs * ss(hip + .06, hip - .12, z); side = ss(-.10, .10, V[:, 0])
    for n in W: W[n] = W[n] * (1 - low)
    z_ = np.zeros(len(V)); W['hips'] = W.get('hips', z_) + low * (1 - amount); W['upper_leg_l'] = W.get('upper_leg_l', z_) + low * amount * side; W['upper_leg_r'] = W.get('upper_leg_r', z_) + low * amount * (1 - side); return W

def side_lay(w, sk, sg, a, z, v, h):
    """a flap that follows the hip: rays from the body's axis outwards"""
    H = w.form.hull; P = np.zeros((len(v), len(a), 3)); cy = H.cyat(A([z]))[0]
    for i, q in enumerate(v):
        for j, b in enumerate(a):
            an = sg * (.62 + b * .52); zz = z - q * h + .010 * b; d = A([math.sin(an), -math.cos(an), 0]); o = A([0, cy, zz]); hit = sk.b.ray_cast(Vector(o + d * .5), Vector(-d)); p = A(hit[0]) if hit[0] else o + d * .16; P[i, j] = p + d * (.0030 + .0025 * math.sin(q * 2.6) + (-.0018 if i == 0 else 0))
    return P

def fedora(w, mat, band, brim=.064, crown=.111, tilt=(.09, .06), hair=.0080):
    """snap brim down in front, up behind; centre crease and two pinches; grosgrain band with a flat bow. Rigid: rides on the head bone"""
    p = w.p; L = p.L; ez = L['eye'][2]; n = 96; th = np.linspace(-np.pi, np.pi, n, endpoint=False); cz = ez + .041; cy = L['ear'][1] - .012; r = []
    for t in th:
        d = Vector((math.sin(t), -math.cos(t), 0)); q = [w.body.ray_cast(Vector((0, cy, cz + e)), d, .3)[0] for e in (-.006, .004, .016, .030)]; r.append(max([(A(h) - A([0, cy, 0]))[:2] @ A(d[:2]) for h in q if h] + [.07]))
    r = A(r)
    for _ in range(12): r = (np.roll(r, 1) + 2 * r + np.roll(r, -1)) / 4
    r = r + np.interp(np.abs(th), [0, .8, 1.3, np.pi], [.004, .006, hair, hair]); top = p.height - cz; crown = min(crown, top + .031); X = np.stack([np.sin(th), -np.cos(th)], 1); ab = np.abs(th); rows = []; objs = []
    crease = lambda x, y: -.021 * np.exp(-(x / .021) ** 2) * ss(.092, .035, np.abs(y - .004)); pinch = lambda a, u: .0155 * np.exp(-((a - .58) / .26) ** 2) * ss(.15, .75, u)
    for u in np.r_[-.05, np.linspace(0, 1, 16)]:  # side wall
        k = 1 - .185 * max(u, 0) ** 1.6; hgt = crown * (1 - .17 * ss(1.0, np.pi, ab) + .02 * np.cos(ab)); R = r * k - pinch(ab, u); rows.append(np.stack([X[:, 0] * R, cy + X[:, 1] * R, cz + hgt * u], 1))
    T0 = rows[-1].copy(); c0 = A([0, cy, 0])
    for q in (.985, .955, .90, .82, .72, .60, .46, .32, .18, .05): xy = (T0[:, :2] - c0[:2]) * q; e = math.sqrt(max(0, 1 - q ** 5)) * .012; rows.append(np.stack([xy[:, 0], cy + xy[:, 1], T0[:, 2] * q + (T0[:, 2].mean()) * (1 - q) + e + crease(xy[:, 0], xy[:, 1]) * ss(1., .86, q)], 1))
    V, F = grid(np.stack(rows), False, True); objs.append(part('cr', w, V, F, mat, .0022, sub=1, weights={'head': np.ones(len(V))})); br = []
    for q in np.linspace(0, 1, 9): R = r - .0012 + brim * q * (1 + .06 * np.cos(2 * th)); lift = brim * (np.interp(ab, [0, .7, 1.35, 2.2, np.pi], [-.20, -.10, .18, .30, .28])) * q ** 1.5 - .003 * (1 - q); br.append(np.stack([X[:, 0] * R, cy + X[:, 1] * R, cz + lift], 1))
    V, F = grid(np.stack(br), True, True); objs.append(part('br', w, V, F, mat, .0024, sub=1, offset=0, weights={'head': np.ones(len(V))})); bd = []
    for q, g in ((-.05, .0006), (-.045, .0022), (.25, .0024), (.75, .0024), (1, .0022), (1, .0004)): u = .012 + q * .285; k = 1 - .185 * max(u, 0) ** 1.6; R = r * k - pinch(ab, u) + g; bd.append(np.stack([X[:, 0] * R, cy + X[:, 1] * R, cz + crown * (1 - .17 * ss(1.0, np.pi, ab)) * u], 1))
    V, F = grid(np.stack(bd), False, True); objs.append(part('bd', w, V, F, band, weights={'head': np.ones(len(V))})); j = np.abs(th - 1.62).argmin(); bw = []
    for q, g in ((-1, .0026), (-.96, .0046), (-.5, .0050), (-.16, .0048), (-.12, .0066), (.12, .0066), (.16, .0048), (.5, .0050), (.96, .0046), (1, .0026)):
        t = 1.62 + q * .23; d = A([math.sin(t), -math.cos(t)]); R = np.interp(t, th, r); bw.append([[d[0] * (R * (1 - .185 * u ** 1.6) + g), cy + d[1] * (R * (1 - .185 * u ** 1.6) + g), cz + crown * .95 * u] for u in ((.03, .05, .15, .245, .265) if abs(q) > .14 else (.05, .06, .15, .235, .245))])
    V, F = grid(A(bw), True); objs.append(part('bw', w, V, F, band, .0012, weights={'head': np.ones(len(V))})); o = join('hat_fedora', objs)
    piv = Vector((0, cy, cz + .02)); from mathutils import Matrix; M = Matrix.Translation(piv) @ Matrix.Rotation(tilt[0], 4, 'X') @ Matrix.Rotation(tilt[1], 4, 'Y') @ Matrix.Translation(-piv); o.data.transform(M); return o

def fab_of(form, V, sleeve=None):
    """yarn directions: across and along each piece of cloth"""
    a, r, cy = T.polar(form.hull, V); z0 = 1.29; g = np.linspace(0, np.pi, 181); R0 = form.hull.at(np.full(181, 1.22), g); X0 = np.sin(g) * R0; side = int(X0.argmax()); a0 = np.abs(a); fx = np.interp(np.abs(V[:, 0]), X0[:side + 1], g[:side + 1]); bx = np.interp(np.abs(V[:, 0]), X0[side:][::-1], g[side:][::-1]); b_ = np.where(a0 < g[side], fx, bx); k_ = ss(.94, .70, np.abs(V[:, 0]) / X0[side]); a = np.sign(a) * (b_ * k_ + a0 * (1 - k_))  # stripes hang straight down in front and behind, and follow the outline only at the sides
    up = V[:, 2] > z0; rh = form.hull.at(np.full(len(V), z0), a); v = np.where(up, z0 + np.hypot(V[:, 2] - z0, np.maximum(rh - r - .008, 0) * ss(z0, z0 + .03, V[:, 2])), V[:, 2]); out = np.stack([np.abs(a) * .165, v], 1)  # over the shoulder the measure follows the cloth, not the height
    B = form.B; best = np.full(len(V), .0)
    W = form.weights(V); arm = sum(w for n, w in W.items() if n[:9] in ('upper_arm', 'lower_arm') or n[:4] == 'hand')
    for s in 'lr':  # both halves of the sleeve are measured everywhere and blended at the elbow; mirrored round the arm, like the two pieces a sleeve is cut from
        P0, P1, P2 = B['upper_arm_' + s][1], B['lower_arm_' + s][1], B['hand_' + s][1]; both = []; base = 0.
        for A0, C in ((P0, P1), (P1, P2)):
            d = C - A0; l = np.linalg.norm(d); d = d / l; t = (V - A0) @ d; q = V - A0 - d * t[:, None]; u = nrm(np.cross(d, A([0, 1., 0]))); v = np.cross(d, u); both.append(np.stack([np.abs(np.arctan2(q @ v, q @ u)) * .052, -(base + t)], 1)); base += l
        g = ss(-.045, .045, t)[:, None]; k = (arm > .5 if sleeve is None else arm > sleeve) & (V[:, 0] * (1 if s == 'l' else -1) > 0); out[k] = (both[0] * (1 - g) + both[1] * g)[k]
    return out

def vnormals(V, F): o = kit.mesh('n_', np.asarray(V).tolist(), F); n = A([v.normal[:] for v in o.data.vertices]); bpy.data.objects.remove(o); return n

def under(f, torso=.0175, hips=.026, arm=.004):
    """a smooth form of the wearer with shirt, waistcoat and trousers on: what a jacket hangs from"""
    V = f.co; a, r, cy = T.polar(f.hull, V); e = torso + (hips - torso) * ss(1.02, .92, V[:, 2]); R = np.maximum(f.hull.at(V[:, 2], a), r) + e; H = np.stack([np.sin(a) * R, cy - np.cos(a) * R, V[:, 2]], 1); t = ss(1.22, 1.34, V[:, 2])[:, None]; sh = torso * ss(.165, .110, np.abs(V[:, 0])) * ss(1.46, 1.37, V[:, 2]) + .003; H = H * (1 - t) + (V + f.N * sh[:, None]) * t; H = T.relax(H, f.F.tolist(), 6, ss(1.24, 1.33, V[:, 2]) * ss(.5, .2, f.arm) * .9); k = np.maximum(ss(.15, .6, f.arm), ss(.76, .70, V[:, 2]))[:, None]; H = H * (1 - k) + (V + f.N * arm) * k; keepf = f.F[(V[f.F][:, :, 2] > .90).all(1)].tolist()  # below the hips: one smooth tube round both legs
    L = low_hull(f); th = np.linspace(-np.pi, np.pi, 96, endpoint=False); rows = []; best = np.zeros(96)
    for z in np.linspace(.965, .70, 16): q = np.full(96, z); best = np.maximum(best * .999, L.at(np.maximum(q, .84), th)); c = L.cyat(np.maximum(q, .84)); rows.append(np.stack([np.sin(th) * (best + hips - .004), c - np.cos(th) * (best + hips - .004), q], 1))
    a, b = grid(np.stack(rows), True, True); return np.concatenate([H, a]), keepf + [[i + len(H) for i in g] for g in b]

def iron(w, D, F, n=130, r=(.200, .115)):
    """presses the sleeve heads smooth; the folds further down stay"""
    a, b = w.B['upper_arm_l'][1], w.B['upper_arm_r'][1]; d = np.minimum(np.linalg.norm(D - a, axis=1), np.linalg.norm(D - b, axis=1)); k = ss(r[0], r[1], d); out = T.relax(D, F, n, k)
    o = kit.mesh('n_', out.tolist(), F); N = A([v.normal[:] for v in o.data.vertices]); bpy.data.objects.remove(o); return out + N * (.0012 * k)[:, None]  # smoothing draws cloth in: give it back

def shoulders(w, D, F, pad=.013):
    """what makes a coat of the time a coat: a firm padded edge at the end of the shoulder, a seam round the armhole, and a sleeve that hangs from it"""
    o = kit.mesh('n_', D.tolist(), F); N = A([v.normal[:] for v in o.data.vertices]); bpy.data.objects.remove(o); D = D.copy()
    for s, sg in (('l', 1), ('r', -1)):
        u, e = w.B['upper_arm_' + s][1], w.B['lower_arm_' + s][1]; n = nrm(nrm(e - u) * .55 + A([sg, 0, 0]) * .45); d = (D - (u + A([sg * .010, 0, 0]))) @ n; far = np.linalg.norm(D - u, axis=1); near = ss(.150, .100, far); top = ss(-.015, .045, D[:, 2] - u[2]); ridge = np.where(d < 0, np.exp(-(d / .045) ** 2), np.exp(-(d / .013) ** 2)); lift = nrm(A([sg * .55, 0, 1.])); D += lift * (pad * ridge * top * near)[:, None]; D -= N * (.0032 * np.exp(-((d - .006) / .0045) ** 2) * near)[:, None]
    return D

def settle(V, D, hh, lo=.035, hi=.075):
    """the hem follows the cloth just above it instead of crumpling on the shoe"""
    from mathutils.kdtree import KDTree
    b = np.where((hh > lo) & (hh < hi))[0]; k = KDTree(len(b)); [k.insert(Vector(V[i]), j) for j, i in enumerate(b)]; k.balance(); m = D - V; out = D.copy()
    for i in np.where(hh < hi)[0]:
        q = V[i] + A([0, 0, max(0, (lo + hi) / 2 - hh[i])]); n = [b[j] for _, j, _ in k.find_n(Vector(q), 24)]; t = float(ss(hi, lo, hh[i])); out[i] = D[i] * (1 - t) + (V[i] + m[n].mean(0)) * t
    return out

def off_shoes(D, trees, gap=.0050):
    """the bottom of the trouser leg lies on the shoe, never in it: lifted where it rests on the instep, pushed outwards at the sides and the heel"""
    D = D.copy(); near = D[:, 2] < .17
    for sg, b in ((1, trees[0]), (-1, trees[1])):
        k = np.where(near & (D[:, 0] * sg > 0))[0]; m = D[k].mean(0)
        ph = np.arctan2((D[k, 0] - m[0]) * sg, -(D[k, 1] - m[1])); bins = np.linspace(-1.5, 1.5, 31); need = np.zeros(31); top = [b.ray_cast(Vector((x, y, .4)), Vector((0, 0, -1)))[0] for x, y, _ in D[k]]
        for h, z, a in zip(top, D[k, 2], ph):  # in front the whole hem is lifted, cuff and all, until it rests on the instep
            if h and abs(a) < 1.25: c = np.abs(bins - a).argmin(); need[c] = max(need[c], min(h[2] + gap - z, .045))
        need = np.maximum(need, np.convolve(np.pad(need, 3, 'edge'), np.ones(7) / 7, 'valid')); need = np.convolve(np.pad(need, 3, 'edge'), np.ones(7) / 7, 'valid') * ss(1.5, 1.0, np.abs(bins)); D[k, 2] += np.interp(ph, bins, need) * ss(.17, .11, D[k, 2])
        for i in k:
            q = D[i]; u = A([q[0] - m[0], q[1] - m[1], 0]); r = np.linalg.norm(u); u = u / max(r, 1e-6)
            if u[1] < -.75: continue  # towards the toe the shoe goes on
            e = b.ray_cast(Vector(A([m[0], m[1], q[2]]) + u * .25), Vector(-u), .25)[0]
            if e: D[i] += u * np.clip(np.linalg.norm(A(e)[:2] - m[:2]) + gap - r, 0, .030)
    return D

def tuck(o, V, F, gap=.0045, xmin=.03):
    """what is worn under the coat stays under it"""
    c = [k.co[:] for k in o.data.vertices]; P = A(c); k = Skin(V, F); q, nn = k.near(P); far = np.linalg.norm(P - q, axis=1); nn *= np.sign((nn * (q * A([1., 1., 0]))).sum(1))[:, None]; dd = ((P - q) * nn).sum(1); on = (np.abs(P[:, 0]) > xmin) & (far < .03) & (np.abs(np.abs(dd) - far) < .003); P -= nn * (np.clip(dd + gap, 0, .025) * on)[:, None]; o.data.vertices.foreach_set('co', P.astype('f4').ravel()); fig.set_attr(o.data, 'rest', P); o.data.update()

def worn(w, D, F, top=1.075, much=1.):
    """what a day in it does to a coat: folds at the elbows, a pull at the closed button, a sag of the sleeve above the cuff"""
    n = vnormals(D, F); h = np.zeros(len(D)); g = lambda x, a: np.exp(-(x / a) ** 2)
    for s, sg in (('l', 1), ('r', -1)):
        u, e, c = (w.B[b + s][1] for b in ('upper_arm_', 'lower_arm_', 'hand_')); d = nrm(c - u); q = D - e; t = q @ d; v = q - t[:, None] * d; r = np.linalg.norm(v, axis=1); inn = nrm(A([0, -1., 0]) - d * (A([0, -1., 0]) @ d)); side = np.cross(d, inn); ph = np.arctan2(v @ side, v @ inn); on = ss(.095, .070, r) * (D[:, 0] * sg > .12); f = ss(-.6, .9, np.cos(ph))
        h += on * f * g(t + .008, .055) * .0030 * np.cos(2 * np.pi * (t + .011 * np.abs(ph) ** 1.4 + .004 * np.sin(ph * 3 + sg)) / .030)  # they run round the bend and die out at the back
        h += on * g(t - .035, .10) * .0014 * np.cos(2 * np.pi * (t + .040 * ph * sg) / .062 + 1.)
        l = np.linalg.norm(c - e); h += on * g(t - l + .045, .030) * .0013 * np.cos(2 * np.pi * (t + .012 * np.sin(ph * 2 + sg)) / .034); h += on * g(t + np.linalg.norm(e - u) - .11, .05) * .0016 * np.cos(2 * np.pi * (t - .030 * ph * sg) / .058)
    x, z = D[:, 0], D[:, 2] - top + .008; fr = ss(-.02, -.06, D[:, 1]); rho = np.hypot(x, z); th = np.arctan2(z, np.abs(x) + 1e-5); h += fr * ss(.012, .035, rho) * np.exp(-rho / .060) * .0034 * np.cos(th * 9 + .8 * np.sin(rho * 60)) * ss(1.45, 1.1, np.abs(th))  # drawn towards the button
    return D + n * (h * much)[:, None]

def bends(w, D):
    """1 at the elbows and under the arms, where cloth that has been bent there and back is crumpled"""
    k = np.zeros(len(D))
    for s in 'lr': u, e = w.B['upper_arm_' + s][1], w.B['lower_arm_' + s][1]; d = nrm(e - u); pit = u + d * .060 + nrm(np.cross(np.cross(d, A([0, 0, -1.])), d)) * .075; k = np.maximum.reduce([k, ss(.100, .060, np.linalg.norm(D - e, axis=1)), ss(.115, .075, np.linalg.norm(D - pit, axis=1)) * ss(.03, -.02, (D - u) @ A([0, 0, 1.]))])
    x = np.abs(D[:, 0]); return np.maximum(k * .95, .85 * ss(.135, .115, x) * ss(w.B['neck'][1][2] - .055, w.B['neck'][1][2] - .025, D[:, 2]))  # and beside the neck, where the padding begins

def suit(p, cloth, shirt_m, tie_m, vest=None, name='suit', frames=26, leather_c=None, with_vest=True, cut=None, dirt=0.):
    """the whole outfit, as separate parts"""
    style = dict(cut or {}); w = Wearer(p); w.corner = style.get('corner', .030); f = w.form; sh = leather('leather_shoe', *(leather_c or ())); so = kit.material('leather_sole', (.018, .010, .007), .55); but = horn(); out = []; col = [(f.co, f.F)]
    for s in 'lr': o = shoes(w, sh, so, s); out.append(join('sh_' + s, o)); V, F = T.arrays(out[-1]); col.append((V, F))
    V, F, pin = T.trousers(f, hem=.03); sb = [BVHTree.FromPolygons([Vector(v) for v in a], [list(map(int, g)) for g in b]) for a, b in col[1:]]
    def rest(q):  # the top of the shoe under a point
        h = [b.ray_cast(Vector((q[0], q[1], .4)), Vector((0, 0, -1)))[0] for b in sb]; return max([x[2] for x in h if x] + [0])
    low = np.array([rest(q) if q[2] < .16 else 0 for q in V]); rise = np.zeros(len(V))
    for sg in (1, -1):  # the hem is one slanting cut: on the instep in front, near the heel behind
        k = V[:, 0] * sg > 0; b = k & (V[:, 2] > .05) & (V[:, 2] < .14); m = V[b].mean(0); ph = np.arctan2(V[:, 0] - m[0], -(V[:, 1] - m[1])); front = low[b & (np.abs(ph) < .55)]; zf = float(np.clip(np.percentile(front[front > 0], 90) if (front > 0).any() else .08, .06, .105)); rise[k] = (.030 + (zf + .004 - .030) * ((1 + np.cos(ph)) / 2) ** 1.25)[k]
    hh = V[:, 2] - rise; V, F, pin, hh = clip(V, F, hh, [pin[:, None], hh[:, None]]); pin, hh = pin[:, 0], hh[:, 0]; fab = np.stack([V[:, 0], V[:, 2]], 1); lf = np.where(V[:, 0] > 0, 1, -1); ax = np.interp(V[:, 2], [.07, .49, .88], [w.B['foot_l'][1][0], w.B['lower_leg_l'][1][0], w.B['upper_leg_l'][1][0]]); ang = np.arctan2(np.abs(V[:, 0]) - ax, -(V[:, 1] - f.hull.cyat(V[:, 2]))); fab[:, 0] = ang * .095
    D = T.drape('trousers', V, F, pin, col, frames=frames, bend=3., shrink=-.012); crease = 1.9 * np.exp(-(ang / .050) ** 2) * ss(.92, .80, V[:, 2]) * ss(.05, .15, V[:, 2] + .1); D = settle(V, D, hh); D[:, 1] -= crease * .0045; D = T.relax(off_shoes(D, sb), F, 5, ss(.19, .12, V[:, 2]) * .7); D = off_shoes(smooth_edge(D, F, 10), sb); tr = part('t', w, D, F, cloth, .0022, fab=fab); cv, cf, cfab, cn = clip(D, F, .040 - hh, [fab, vnormals(D, F)]); parts = [tr, part('tu', w, cv + cn * .0042, cf, cloth, .0036, fab=cfab)]; out.append(join('outfit_%s_trousers' % name, parts)); vest_ = waistcoat(w, vest or cloth, but) if with_vest else None; col2 = [under(f)]
    V, F = T.jacket(f); cut = np.ones(len(V))
    for s, sg in (('l', 1), ('r', -1)): e, h = w.B['lower_arm_' + s][1], w.B['hand_' + s][1]; d = nrm(h - e); t = np.linalg.norm(h - e) - (V - e) @ d - .004; k = V[:, 0] * sg > .30; cut[k] = t[k]
    V, F = clip(V, F, np.minimum.reduce([cut, V[:, 2] - .7555, T.neckline(f, V) - V[:, 2]])); fab = np.concatenate([fab_of(f, V, 9.), fab_of(f, V, -1.)], 1); pin = np.maximum(ss(1.315, 1.350, V[:, 2]), ss(.05, .015, T.neckline(f, V) - V[:, 2])) * .97; heads = np.minimum(np.linalg.norm(V - w.B['upper_arm_l'][1], axis=1), np.linalg.norm(V - w.B['upper_arm_r'][1], axis=1)); pin = np.maximum(pin, ss(.125, .080, heads) * ss(-.045, .0, V[:, 2] - w.B['upper_arm_l'][1][2]) * .97); D = T.drape('jacket', V, F, pin, col2, frames=frames, bend=3.5, tension=30., shrink=-.022); D = iron(w, D, F); D = FT.fit(w, D, f.weights(D), **style); D = T.relax(D, F, 2, np.full(len(D), .35)); D = T.relax(D, F, 40, bends(w, D)); D = worn(w, D, F, much=.6 + .7 * dirt); D = shoulders(w, D, F, 0.); mid = ss(.075, .030, np.abs(D[:, 0])) * ss(1.16, 1.20, D[:, 2]) * ss(1.39, 1.35, D[:, 2]) * (D[:, 1] > f.hull.cyat(D[:, 2])); D = T.relax(D, F, 60, mid)  # the cloth had caught itself in a small S between the shoulder blades
    if vest_: tuck(vest_, D, F)
    out.append(suit_jacket(w, D, F, fab, cloth, but))
    out += [shirt(w, shirt_m, but, not tie_m)] + ([tie(w, tie_m, 1.20 if with_vest else 1.055)] if tie_m else []) + ([vest_] if with_vest else []); l, r = out[0], out[1]; out = [join('outfit_%s_shoes' % name, [l, r])] + out[2:]; return w, out


# ---------------------------------------------------------------- other cuts
def blouse(p, w, mat, name, ease=.010, sleeve=.55, sleeve_r=(.052, .046, .040), neck='round', hem=.95, bend=2.5, frames=22, drop=.0, shrink=-.01, wide=.092):
    """a soft top: sleeve = how far down the arm (1 = wrist, .45 = above the elbow). neck: round, vee, high"""
    f = w.form; B = w.B; V, F = T.jacket(f, hem=min(hem, B['upper_leg_l'][1][2]), ease=ease, sleeve=sleeve_r, pad=0., lift=ease); cut = np.full(len(V), .1)
    for s, sg in (('l', 1), ('r', -1)):
        u, e, h = (B[b + s][1] for b in ('upper_arm_', 'lower_arm_', 'hand_')); la, lb = np.linalg.norm(e - u), np.linalg.norm(h - e); da, db = nrm(e - u), nrm(h - e); k = V[:, 0] * sg > (u[0] * sg + .02); t = np.where((V - e) @ db > 0, la + (V - e) @ db, (V - u) @ da) / (la + lb); cut[k] = ((sleeve - t) * (la + lb))[k]
    ring_ = (np.sqrt((V[:, 0] / {'round': wide, 'high': .088, 'vee': .072}[neck]) ** 2 + ((V[:, 1] - B['neck'][1][1]) / np.where(V[:, 1] < B['neck'][1][1], {'round': .130, 'high': .105, 'vee': .085}[neck], .085)) ** 2) - 1) * .06  # the neck hole never reaches the shoulders
    nk = T.neckline(f, V); y = V[:, 1] - B['neck'][1][1]; fr = ss(.03, -.05, y); low = nk - {'round': .022, 'vee': .0, 'high': -.004}[neck] * fr - (np.maximum(0, .125 - 1.55 * np.abs(V[:, 0])) * fr if neck == 'vee' else {'round': .030, 'high': .010}[neck] * np.clip(1 - (V[:, 0] / .085) ** 2, 0, 1) * fr) - drop; low_field = lambda v: np.interp(v[:, 1], *lowfit) - v[:, 2]; oo = np.argsort(y); lowfit = (V[oo][:, 1], np.convolve(np.pad(low[oo], 20, 'edge'), np.ones(41) / 41, 'valid')); fab0 = np.concatenate([fab_of(f, V, 9.), fab_of(f, V, -1.)], 1); lv = ss(.13, .06, np.abs(V[:, 0])) * (V[:, 1] < B['neck'][1][1]); fab0[:, 1] += (V[:, 2] - fab0[:, 1]) * lv; an = T.polar(f.hull, V)[0]; fab0[:, 0] = np.sign(an) * np.minimum(np.abs(an), np.pi - np.abs(an)) * .165; a_ = low - V[:, 2]; nf = a_ if neck == 'vee' else .5 * (a_ + ring_ + np.sqrt((a_ - ring_) ** 2 + .020 ** 2)); V, F, fab, nf = clip(V, F, np.minimum.reduce([cut, V[:, 2] - hem, nf]), [fab0, nf[:, None]]); nf = nf[:, 0]; pin = np.maximum(ss(B['neck'][1][2] - .085, B['neck'][1][2] - .045, V[:, 2]), ss(hem + .03, hem + .005, V[:, 2])) * .95; heads = np.minimum(np.linalg.norm(V - B['upper_arm_l'][1], axis=1), np.linalg.norm(V - B['upper_arm_r'][1], axis=1)); pin = np.maximum(pin, ss(.110, .070, heads) * ss(-.045, .0, V[:, 2] - B['upper_arm_l'][1][2]) * .95)
    D = T.drape('blouse', V, F, pin, [(f.co, f.F)], frames=frames, bend=bend, shrink=shrink); D = iron(w, D, F, 40); D = FT.fit(w, D, f.weights(D), coat=False, sleeve=(.062, .054, .047, sleeve_r[2])); D = hug(f, D, ss(.050, .004, low_field(V) if neck == 'vee' else nf) * (1 if neck != 'vee' else .6 + .4 * ss(-.060, -.020, V[:, 1] - B['neck'][1][1])), .0028, w.body); D = smooth_edge(D, F, 14); D = hug(f, D, ss(hem + .055, hem + .020, V[:, 2]), .0022); D = clear(D, body_skin(w), .0034); D = clear(T.relax(D, F, 14, ss(.150, .115, np.abs(D[:, 0])) * ss(B['neck'][1][2] - .075, B['neck'][1][2] - .045, D[:, 2]) * .9), body_skin(w), .0034); n = vnormals(D, F); sew = armhole(w, D); sew = T.relax(np.repeat(sew[:, None], 3, 1), F, 16, np.ones(len(D)))[:, 0]; o = []
    # Under the arm the pull is shared out over a hand's breadth of cloth. By the bones alone one stripe of a sweater had to do all of it, and looked torn.
    WW = f.weights(D); bones = sorted(WW); M = np.stack([WW[n] for n in bones], 1); near_ = ss(.105, .045, np.abs(sew)) * ss(B['upper_arm_l'][1][2] + .035, B['upper_arm_l'][1][2] - .015, D[:, 2]) * .9
    for i in range(0, len(bones), 3): t = np.zeros((len(D), 3)); t[:, :M[:, i:i + 3].shape[1]] = M[:, i:i + 3]; M[:, i:i + 3] = T.relax(t, F, 60, near_)[:, :M[:, i:i + 3].shape[1]]
    M = np.maximum(M, 0); M /= np.maximum(M.sum(1), 1e-6)[:, None]
    for q, c in ((-sew, slice(0, 2)), (sew, slice(2, 4))):
        Vq, Fq, fq, mq = clip(D, F, q, [fab, M])
        if len(Fq): o.append(part('b', w, Vq, Fq, mat, .0016, fab=fq[:, c], weights={n: mq[:, i] for i, n in enumerate(bones)}))
    for l in T.boundary([list(q) for q in F]):  # turned edges
        if len(l) < 20: continue
        P = D[l]; nn = n[l]
        if neck == 'round' and np.abs(P[:, 0].mean()) < .03 and P[:, 2].mean() > 1.30: o.append(neck_rib(w, P, mat)); continue
        V2, F2 = tube(np.concatenate([P, P[:1]]) + 0, .0019, 6); o.append(part('e', w, V2, F2, mat))
    if neck == 'high': o += small_collar(w, D, F, mat)
    return join('outfit_%s_top' % name, o), (D, F)

def neck_rib(w, P, mat, wide=.0115):
    """a knitted band round the neck opening; it lies on the skin and turns in at its upper edge"""
    P = np.roll(P, -int(P[:, 1].argmax()), 0); k = np.r_[0, np.cumsum(np.linalg.norm(np.diff(np.concatenate([P, P[:1]]), axis=0), axis=1))]; n = 160; u = np.linspace(0, k[-1], n, endpoint=False); E = np.stack([np.interp(u, k, np.r_[P[:, c], P[0, c]]) for c in range(3)], 1); E = smooth(E, 60, True); sk = body_skin(w); t = nrm(np.roll(E, -1, 0) - np.roll(E, 1, 0)); q, N = sk.near(E); N = nrm(smooth(N, 12, True)); B = np.cross(N, t); up = w.B['neck'][1] + A([0, 0, .06]) - E; B *= np.sign((B * up).sum(1).mean()); rows = []; fb = []
    for d, h in ((-.0040, .0024), (-.0036, .0044), (-.0010, .0050), (wide * .35, .0050), (wide * .7, .0048), (wide * .92, .0042), (wide, .0030), (wide * .98, .0006), (wide * .7, .0002)): c, _ = sk.near(E + B * d); rows.append(smooth(c + N * h, 6, True)); fb.append(np.stack([u * round(k[-1] / .0032) * .0032 / k[-1], 0 * u + .0004 + abs(d) * .05], 1))
    V, F = grid(np.stack(rows), False, True); m = vnormals(V, F)[3 * n:4 * n]; F = F if (m * N).sum() > 0 else [g[::-1] for g in F]; return part('nr', w, V, F, mat, fab=np.concatenate(fb))
def small_collar(w, D, F, mat):
    """a plain round collar on a printed dress, open in front"""
    band = Neckband(w, -.006, .032); top = Skin(D, F); o = []; t = np.r_[.045 + A([0, .0012, .0042, .0052, .0062, .0095]) * 14, np.linspace(.23, np.pi, 40)]; half = []
    for sg in (1, -1):
        m = A([sg, 1, 1]); S = band.at(t, .0010, .0030) * m; out = nrm(np.stack([np.sin(t), -np.cos(t), 0 * t], 1)) * m; tan = np.stack([np.cos(t), np.sin(t), 0 * t], 1) * m; L = .056 - .006 * ss(.6, 2.2, t) - .030 * np.clip(1 - (t - .045) / .36, 0, 1) ** 2.4; down = nrm(A([0, 0, -1.]) + out * .35 + tan * np.interp(t, [.04, .5, 1.1, 1.8, np.pi], [.30, .50, .30, .05, 0])[:, None]); half.append(leaf(S, (nrm(out + A([0, 0, -.3])), down), L, lambda k: .0052, [(body_skin(w), .0010, False, .03), (top, -.0010, True, 0.)], [lambda L, q=q: q * (L - .0095) for q in (0, .03, .08, .16, .28, .42, .58, .74, .88)] + [lambda L, q=q: L - q for q in HEM[::-1]], .16, 6))
    a, b = half; mid = (a[:, -1:] + b[:, -1:]) / 2; a[:, -1:] = b[:, -1:] = mid; G = np.concatenate([b, a[:, -2::-1]], 1); n = len(t); G[:, n - 6:n + 5] = smooth(G[:, n - 6:n + 5], 4, axis=1); st = [band.at(np.r_[-t, t[-2::-1]], dz, off) for dz, off in ((-.024, .0016), (-.008, .0016), (-.0010, .0018))]; V, F2 = grid(np.concatenate([np.stack(st), G])); q = part('sc', w, V, F2, mat, .0016); fig.set_attr(q.data, 'plain', np.ones((len(q.data.vertices), 3))); return [q]

def smooth_edge(D, F, n):
    """evens out the line of every open edge (neck, cuffs, hem), and lets the cloth beside it follow"""
    D = D.copy(); D0 = D.copy()
    for l in T.boundary([list(q) for q in F]):
        if len(l) > 20:
            for _ in range(n): D[l] = (np.roll(D[l], 1, 0) + 2 * D[l] + np.roll(D[l], -1, 0)) / 4
    from mathutils.kdtree import KDTree
    e = np.where(np.linalg.norm(D - D0, axis=1) > 1e-6)[0]
    if not len(e): return D
    k = KDTree(len(e)); [k.insert(Vector(D0[i]), j) for j, i in enumerate(e)]; k.balance(); on = set(e.tolist())
    for i in range(len(D)):
        if i in on: continue
        _, j, r = k.find(Vector(D0[i]))
        if r < .022: D[i] = D0[i] + (D[e[j]] - D0[e[j]]) * (1 - r / .022)
    return D

def clear(D, sk, gap, z0=1.25):
    """no bone comes through the cloth of the shoulders"""
    k = np.where(D[:, 2] > z0)[0]; q, n = sk.near(D[k]); dd = ((D[k] - q) * n).sum(1); D = D.copy(); D[k] += n * np.clip(gap - dd, 0, .012)[:, None]; return D

def hug(f, D, k, gap, b=None):
    """lays cloth close to the body where k is 1: necklines and tucked-in edges"""
    D = D.copy(); b = b or BVHTree.FromPolygons([Vector(v) for v in f.co], f.F.tolist())
    for i in np.where(k > .01)[0]: c, n, _, _ = b.find_nearest(Vector(D[i])); D[i] += (A(c) + A(n) * gap - D[i]) * k[i]
    return D

def low_hull(f):
    if not hasattr(f, 'hull2'): f.hull2 = T.Hull(f.co[f.arm < .35], .02, 1.50, 149, 96)
    return f.hull2

def leg_weights(w, V, waist, spread=.06, follow=.90):
    """a skirt: hips at the top, then more and more of the nearer leg, evenly from side to side"""
    hip = w.B['upper_leg_l'][1][2]; knee = w.B['lower_leg_l'][1][2]; z = V[:, 2]; leg = follow * ss(hip + .05, hip - .22, z); side = ss(-spread, spread, V[:, 0]); low = leg * .55 * ss(knee + .11, knee - .18, z); W = {'hips': (1 - leg) * ss(waist + .05, waist - .02, z), 'spine': (1 - leg) * (1 - ss(waist + .05, waist - .02, z))}
    for s, k in (('l', side), ('r', 1 - side)): W['upper_leg_' + s] = (leg - low) * k; W['lower_leg_' + s] = low * k
    return W

def room(w, D, add=.026, back=.033):
    """below the knee a skirt needs room to sit down and to stride in: a little on every side, more behind. Tried on Bonnie in five poses: with it no leg comes through"""
    j = w.B['lower_leg_l'][1]; g = ss(j[2] + .17, j[2] - .07, D[:, 2]); o = np.c_[D[:, 0], D[:, 1] - j[1]]; o /= np.maximum(np.hypot(*o.T), 1e-6)[:, None]; D = D.copy(); y = D[:, 1] - j[1]; D[:, :2] += o * (add * g)[:, None]; D[:, 1] += back * g * ss(-.02, .06, y); return D

def skirt(p, w, mat, name, waist=1.01, hem=.36, flare=.05, folds=9, depth=.012, ease=.007, over=(), frames=30, bend=1.8, belt=None, seed=1):
    f = w.form; H = low_hull(f); rng = np.random.default_rng(seed); n, m = 168, 84; th = np.linspace(-np.pi, np.pi, n, endpoint=False); z = np.linspace(waist + .012, hem, m); k = (waist - z) / (waist - hem); ph = rng.uniform(0, 6.28, 3); wave = np.cos(folds * th + ph[0]) + .6 * np.cos((folds - 2) * th + ph[1]) + .5 * np.cos((folds + 3) * th + ph[2]); P = []; hipz = w.B['upper_leg_l'][1][2] - .02; best = np.zeros(n)
    for i in range(m):
        q = np.full(n, z[i]); R = H.at(q, th); best = np.maximum(best * (.9985 if z[i] < hipz else 0), R); R = R - .003 * ss(.06, .02, k[i]); base = R * (1 - ss(hipz + .04, hipz - .04, z[i])) + best * ss(hipz + .04, hipz - .04, z[i]); R = base + ease + .004 + flare * max(k[i], 0) ** 1.3 + wave * depth * ss(.18, .9, k[i]); c = H.cyat(q); P.append(np.stack([np.sin(th) * R, c - np.cos(th) * R, q], 1))
    P = np.stack(P); V, F = grid(P, True, True); pin = np.repeat(ss(.10, .02, k), n); D = T.drape('skirt', V, F, pin, [(f.co, f.F), *over], frames=frames, bend=bend, shrink=-.01); D = room(w, D); fab = np.stack([np.tile(th, m) * .17, V[:, 2]], 1); o = [part('s', w, D, F, mat, .0016, weights=leg_weights(w, D, waist), fab=fab)]; G = D.reshape(m, n, 3)
    e = G[-1]; V2, F2 = tube(np.concatenate([e, e[:1]]), .0020, 6); o.append(part('h', w, V2, F2, mat, weights=leg_weights(w, V2, waist))); j = join('outfit_%s_skirt' % name, o); out = [j]
    if belt: out.append(belt_(w, belt, name, waist, G[3], G))
    return out

def belt_(w, mat, name, z, ring, G=None, h=.030):
    n = len(ring); f = w.form; th = np.linspace(-np.pi, np.pi, n, endpoint=False); rows = []; H = low_hull(f); c = H.cyat(np.array([z]))[0]; r = np.minimum(np.hypot(ring[:, 0], ring[:, 1] - c), H.at(np.full(n, z), th) + .0085)
    for _ in range(6): r = np.maximum(r, (np.roll(r, 1) + np.roll(r, -1)) / 2)
    for d, g in ((-.5, .0002), (-.48, .0032), (.48, .0032), (.5, .0002)): rows.append(np.stack([np.sin(th) * (r + g), c - np.cos(th) * (r + g), np.full(n, z + d * h)], 1))
    V, F = grid(np.stack(rows), False, True); o = [part('bl', w, V, F, mat, weights={'hips': np.full(len(V), .5), 'spine': np.full(len(V), .5)})]; i = np.abs(th).argmin(); P = rows[1][i] * .5 + rows[2][i] * .5 + A([0, -.002, 0]); q = A([[-1, -1], [1, -1], [1, 1], [-1, 1], [-1, -1], [1, -1]]) * A([.019, h * .62]); V, F = tube(np.stack([P[0] + q[:, 0], np.full(6, P[1]), P[2] + q[:, 1]], 1), .0021, 6); o.append(part('bk', w, V, F, kit.material('metal_buckle', (.55, .45, .28), .3, 1.), weights={'hips': np.full(len(V), .5), 'spine': np.full(len(V), .5)})); return join('outfit_%s_belt' % name, o)

def stockings(w, mat, name, top=.53, ease=.0008):
    f = w.form; ids, F = T.pick(f, (f.co[:, 2] < top) & (f.arm < .2)); V, F = T.sub(f.co[ids] + f.N[ids] * (ease - .0015), F, 1); V, F = clip(V, F, V[:, 2] - .062); return part('outfit_%s_stockings' % name, w, V, F, mat)

def boots(w, mat, sole, name, top=.385):
    """lace-up riding boots: the shoe with a shaft round the calf"""
    o = [q for s in 'lr' for q in shoes(w, mat, sole, s)]; f = w.form; ids, F = T.pick(f, (f.co[:, 2] < top + .04) & (f.co[:, 2] > .045) & (f.arm < .2)); V = f.co[ids] + f.N[ids] * .007; V, F = T.sub(V, F, 1); V, F = clip(V, F, np.minimum(top + .012 * np.cos(V[:, 0] * 9) - V[:, 2], V[:, 2] - .060)); w1 = .0016 * np.sin(V[:, 2] * 210) * ss(.20, .10, V[:, 2]); n = vnormals(V, F); o.append(part('sh', w, V + n * w1[:, None], F, mat, .0025)); return join('outfit_%s_boots' % name, o)

def shoe_pair(w, mat, name, sole=None): so = sole or kit.material('leather_sole', (.018, .010, .007), .55); return join('outfit_%s_shoes' % name, [q for s in 'lr' for q in shoes(w, mat, so, s)])

def scarf(w, mat, name, tails=True):
    """a neckerchief: a rolled ring and two short ends with a knot in front"""
    n = 60; band = Neckband(w, -.008, .030); th = np.linspace(-np.pi, np.pi, n, endpoint=False); hz = np.stack([np.sin(th), -np.cos(th), 0 * th], 1); rows = []
    for a in np.linspace(0, 2 * np.pi, 12, endpoint=False): rows.append(band.at(th, .0, .0100 + .0085 * math.cos(a) + .0010 * np.sin(th * 7 + a) + .0010 * np.sin(th * 3 + 2 * a)) + A([0, 0, 1.]) * (.0125 * math.sin(a) + .0014 * np.sin(th * 5))[:, None])
    P = np.stack(rows + rows[:1]); V, F = grid(P, False, True); o = [part('r', w, V, F, mat, weights={'neck': np.full(len(V), .3), 'chest': np.full(len(V), .7)})]; K = band.at(A([0.]), -.004, .0215)[0]; a = np.linspace(0, 2 * np.pi, 16, endpoint=False); k = np.stack([np.stack([K[0] + np.cos(a) * q * .016, K[1] - .012 * u + 0 * a, K[2] + np.sin(a) * q * .013], 1) for u, q in ((-.6, .6), (-.2, 1), (.5, 1), (.9, .55), (1., .05))]); V, F = grid(k, True, True); o.append(part('k', w, V, F, mat, sub=1, weights={'chest': np.ones(len(V))}))
    for sg in ((1, -1) if tails else ()):
        t = np.linspace(0, 1, 14); u = np.linspace(-1, 1, 9); hw = .009 + .021 * t ** .8; X = K[0] + sg * (.004 + .030 * t)[:, None] + u[None] * hw[:, None]; Z = K[2] - .006 - .085 * t[:, None] - .006 * np.abs(u)[None] * t[:, None]; Y = K[1] - .010 + .004 * np.cos(u * 5)[None] * t[:, None] + .022 * t[:, None] * 0; f = T_front(w, .016, 'x'); sk = Skin(*f); S, _ = sk.lay(np.stack([X, np.minimum(Z, K[2] - .012)], -1), .004); G = np.stack([X, np.minimum(Y, S[..., 1] + .003 * np.cos(u * 6)[None]), Z], -1); V, F = grid(G, True); o.append(part('t', w, V, F, mat, .0010, weights={'chest': np.ones(len(V))}))
    return join('outfit_%s_scarf' % name, o)

# ---------------------------------------------------------------- hats
class HatForm:
    def __init__(s, w, height=.049, hair=.0115, front=.005):
        p = w.p; L = p.L; s.w = w; n = 96; s.th = np.linspace(-np.pi, np.pi, n, endpoint=False); s.cz = L['eye'][2] + height; s.cy = L['ear'][1] - .012; r = []
        for t in s.th: d = Vector((math.sin(t), -math.cos(t), 0)); q = [w.body.ray_cast(Vector((0, s.cy, s.cz + e)), d, .3)[0] for e in (-.006, .004, .016, .030)]; r.append(max([(A(h) - A([0, s.cy, 0]))[:2] @ A(d[:2]) for h in q if h] + [.07]))
        r = A(r)
        for _ in range(12): r = (np.roll(r, 1) + 2 * r + np.roll(r, -1)) / 4
        s.ab = np.abs(s.th); s.r = r + np.interp(s.ab, [0, .8, 1.3, np.pi], [front, front + .003, hair, hair]); s.X = np.stack([np.sin(s.th), -np.cos(s.th)], 1); s.top = p.height
    def dome(s, up, off):
        """a ring of points `off` above the skull, `up` degrees above the level of the hat's edge"""
        q = []; f = math.radians(up)
        for t in s.th: h = s.w.body.ray_cast(Vector((0, s.cy, s.cz)), Vector((math.sin(t) * math.cos(f), -math.cos(t) * math.cos(f), math.sin(f))), .3)[0]; q.append((h - Vector((0, s.cy, s.cz))).length if h else .1)
        q = smooth(q, 8, True) + off; return np.stack([s.X[:, 0] * q * math.cos(f), s.cy + s.X[:, 1] * q * math.cos(f), s.cz + q * math.sin(f)], 1)
    def ring(s, k=1., g=0., z=0., dx=0., dy=0.): R = s.r * k + g; z = np.broadcast_to(z, s.r.shape); return np.stack([s.X[:, 0] * R + dx, s.cy + s.X[:, 1] * R + dy, s.cz + z], 1)
    def done(s, name, objs, tilt=(0, 0), shift=(0, 0, 0)):
        from mathutils import Matrix; o = join('hat_' + name, objs); piv = Vector((0, s.cy, s.cz + .02)); o.data.transform(Matrix.Translation(Vector(shift)) @ Matrix.Translation(piv) @ Matrix.Rotation(tilt[0], 4, 'X') @ Matrix.Rotation(tilt[1], 4, 'Y') @ Matrix.Translation(-piv)); return o
    def piece(s, rows, mat, thick=.002, sub=1, flip=False, offset=-1): V, F = grid(np.stack(rows), flip, True); return part('h', s.w, V, F, mat, thick, sub=sub, offset=offset, weights={'head': np.ones(len(V))})

def straw(name='straw_hat', a=(.42, .30, .15), b=(.62, .48, .27)):
    s = NT(name); f = s.n('Attribute', 1, dict(attribute_name='fab')); x = s.t.nodes.new('ShaderNodeSeparateXYZ'); s.set(x.inputs[0], f); u = s.math('SINE', s.mul(x.outputs[0], 1100.)); v = s.math('SINE', s.mul(x.outputs[1], 1100.)); h = s.ramp(s.mul(u, v), -.9, .9); c = s.mix(s.ramp(h, 0, 1, .28, .72), a, b); c = s.mix(s.ramp(s.noise(30, 4), .3, .8), c, s.mix(.5, c, a)); return s.put(Base_Color=c, Roughness=.62, Normal=s.n('Bump', 0, Strength=.45, Distance=.0006, Height=h))
def boater(w, mat, band):
    """flat straw hat: hard, round and level, worn a little forward"""
    H = HatForm(w, .046, .008); t_ = min(.0765, H.top - H.cz + .013); a = [H.ring(1, 0, z * t_ / .0765) for z in (-.004, .0, .02, .045, .066, .074)] + [H.ring(q, 0, t_ + .001 * (1 - q)) for q in (.985, .93, .8, .6, .4, .2, .03)]; b = [H.ring(1, g, .001 * 0 - .002) for g in (-.002, .009, .019, .030, .040, .049)]; c = [H.ring(1, g, z) for z, g in ((.000, .0006), (.001, .0022), (.012, .0026), (.036, .0026), (.044, .0022), (.045, .0006))]; return H.done('boater', [H.piece(a, mat, .0030), H.piece(b, mat, .0040, flip=True, offset=0), H.piece(c, band, 0, 0)], (.07, .03))
def newsboy(w, mat, button):
    """eight-panel cap: full crown that falls over the visor"""
    H = HatForm(w, .035, .008, .004); th, ab = H.th, H.ab; pan = 1 - .030 * np.abs(np.cos(th * 4)) ** 8; fr = np.cos(th) * .5 + .5; rows = [H.ring(1, 0, z) for z in (-.004, .004, .013)]; top = H.top - H.cz
    for g, z in ((.006, .019), (.013, .028), (.018, .040), (.017, .054)): rows.append(H.ring(pan, g + .006 * fr, z - .007 * fr, dy=-.003))
    for q, z in ((.93, .066), (.80, .076), (.62, .084), (.42, .089), (.22, .091), (.04, .092)): rows.append(H.ring(pan * q, .017 * q + .006 * fr * q, z * (top + .014) / .092 - .007 * fr * q + .0014 * np.sin(th * 5) * q, dy=-.003))
    a = np.linspace(-1.05, 1.05, 40); vis = []
    for k in np.linspace(0, 1, 8): R = np.interp(a, th, H.r) + -.001 + .046 * k * np.cos(a * .95) ** .6; vis.append(np.stack([np.sin(a) * R, H.cy - np.cos(a) * R, H.cz + .006 - .020 * k ** 1.2 * np.cos(a) - .010 * k * np.abs(a)], 1))
    V, F = grid(np.stack(vis), True); v = part('v', w, V, F, mat, .0045, sub=1, offset=0, weights={'head': np.ones(len(V))}); top = rows[-1].mean(0); b = buttonpart(w, top + A([0, 0, .001]), A([0, 0, 1.]), .008, mat); return H.done('newsboy', [H.piece(rows, mat, .0022), v] + b, (.06, .04))
def beret(w, mat, side=-1):
    """soft wool, pulled down over one side"""
    H = HatForm(w, .046, .011, .006); th = H.th; lean = np.sin(th) * side; back = .5 - .5 * np.cos(th); rows = [H.ring(1, -.001, z + .012 * back) for z in (-.003, .002, .009)]; W_ = lambda q: np.stack([H.X[:, 0] * .128 * q + side * .012, H.cy + .004 + H.X[:, 1] * .130 * q], 1)  # about 26 cm across, whatever the head
    def lie(xy, q):  # it lies on the hair and hangs from its edge
        z = []; c = xy.mean(0)
        for (x, y) in c + (xy - c) * (1 - .16 * q ** 2): h = w.body.ray_cast(Vector((x, y, H.top + .1)), Vector((0, 0, -1)), .3)[0]; z.append(h.z if h and h.z > H.cz + .004 else H.cz + .004)
        return smooth(z, 6, True) - H.cz + .0145 - .030 * np.maximum(lean, 0) * ss(.80, 1., q) + .0022 * np.sin(th * 6 + 1) * q + .0016 * np.sin(th * 11) * q ** 2
    for q, d in ((.80, -.004), (.93, -.002), (1.0, .006)): xy = W_(q); z = np.minimum(lie(xy, q), .028) - .010 + d; base = H.ring(1, .004, .012 + .012 * back); k = np.maximum(np.hypot(xy[:, 0], xy[:, 1] - H.cy), np.hypot(base[:, 0], base[:, 1] - H.cy)); rows.append(np.stack([H.X[:, 0] * k, H.cy + H.X[:, 1] * k, H.cz + np.maximum(z, .004 - .034 * np.maximum(lean, 0) * q)], 1))
    Z = [lie(W_(q), q) for q in (.97, .88, .76, .62, .47, .32, .17, .03)]
    for _ in range(3): Z = [(Z[max(i - 1, 0)] + 2 * Z[i] + Z[min(i + 1, len(Z) - 1)]) / 4 for i in range(len(Z))]
    for q, z in zip((.97, .88, .76, .62, .47, .32, .17, .03), Z): rows.append(np.c_[W_(q), H.cz + z + .003])
    tip = rows[-1].mean(0); V, F = tube(np.stack([tip, tip + A([.001, 0, .006]), tip + A([.003, 0, .012])]), .0022, 6); return H.done('beret', [H.piece(rows, mat, .0026), part('t', w, V, F, mat)], (-.03, side * .07))
def cloche(w, mat, band, low=.020, jewel=None):
    """bell-shaped felt, close to the head and low on the brow"""
    H = HatForm(w, .042, .011, .006); th, ab = H.th, H.ab; rows = []
    for g, z in ((.012, -.025), (.008, -.016), (.004, -.007), (.001, .003), (.0, .013), (-.0005, .022)): rows.append(H.ring(1, g + .003 * np.sin(th * 3 + .5) * (z < 0), z + ((low * .5 * np.sin(th) - .016 * ss(.9, 2.4, ab) + .004) * min(1, -z / .02) if z < 0 else 0)))
    for up in (27, 38, 49, 60, 70, 79, 88): rows.append(H.dome(up, .0125))  # it follows the skull
    b = [H.piece([H.ring(1, g + .0024, z) for z, g in ((-.009, .0030), (-.008, .0046), (.0, .0030), (.0095, .0018), (.0105, -.0012))], band, 0, 0)]
    if jewel: P = H.ring(1, .006, .001)[np.abs(th - 1.15).argmin()]; b.append(part('j', w, *(lambda a: grid(np.stack([P + A([math.sin(1.15), -math.cos(1.15), 0]) * d + np.stack([np.cos(a) * math.cos(1.15), np.cos(a) * math.sin(1.15), np.sin(a)], 1) * q for d, q in ((-.004, .013), (.002, .014), (.005, .010), (.007, .001))]), True, True))(np.linspace(0, 2 * np.pi, 20, endpoint=False)), jewel, weights={'head': np.ones(80)}))
    return H.done('cloche', [H.piece(rows, mat, .0024)] + b, (.05, .05))

def spectacles(w, frame, lens, name):
    """round tinted glasses on the nose and ears"""
    p = w.p; L = p.L; e = L['eye']; o = []; y = L['nose'][1] + .022; a = np.linspace(0, 2 * np.pi, 33); W = lambda V: {'head': np.ones(len(V))}
    for sg in (1, -1):
        c = A([sg * (e[0] + .002), y - .006, e[2] - .002]); ring = np.stack([c[0] + np.cos(a) * .0225, c[1] + np.abs(np.cos(a)) * 0 + .003 * (np.cos(a) * sg), c[2] + np.sin(a) * .0215], 1); V, F = tube(ring, .0013, 8); o.append(part('f', w, V, F, frame, weights=W(V))); q = np.stack([c + (ring - c) * k + A([0, -.0022 * (1 - k * k), 0]) for k in (.98, .7, .4, .02)]); V, F = grid(q, True); o.append(part('g', w, V, F, lens, weights=W(V))); s = A([c[0] + sg * .0225, c[1] + .003, c[2] + .004]); ear = A([sg * (abs(L['ear'][0]) - .004), L['ear'][1] + .004, p.eartop - .004]); t = np.linspace(0, 1, 12)[:, None]; pth = s * (1 - t) + ear * t + A([sg * .004, 0, 0]) * np.sin(np.pi * t); pth = np.concatenate([pth, [ear + A([0, .012, -.008]), ear + A([-sg * .002, .018, -.022])]]); V, F = tube(pth, .0012, 6); o.append(part('t', w, V, F, frame, weights=W(V)))
    b = np.stack([np.linspace(-1, 1, 9) * (e[0] - .0200), np.full(9, y - .008), e[2] + .004 + .004 * (1 - np.linspace(-1, 1, 9) ** 2)], 1); V, F = tube(b, .0013, 8); o.append(part('b', w, V, F, frame, weights=W(V))); return join('outfit_%s_glasses' % name, o)

# ---------------------------------------------------------------- more cloth
def crepe(name, ground, figure=None, size=.012, share=.30):
    """soft dress cloth, plain or with a small printed flower"""
    s = NT(name); y = s.noise(1000, 2); m = s.noise(20, 4); c = s.mix(s.ramp(m, .3, .75), ground, tuple(A(ground) * .78))
    if figure:
        f = s.n('Attribute', 1, dict(attribute_name='fab')); v = s.n('TexVoronoi', 0, dict(voronoi_dimensions='2D'), Vector=f, Scale=1 / size, Randomness=.55); k = s.t.nodes[-1]; pet = s.ramp(v, share + .05, share - .02); c = s.mix(pet, c, figure[0]); c = s.mix(s.ramp(v, .11, .08), c, figure[1]); x = s.t.nodes.new('ShaderNodeSeparateXYZ'); s.set(x.inputs[0], s.n('Attribute', 1, dict(attribute_name='plain'))); c = s.mix(x.outputs[0], c, figure[0])
    return s.put(Base_Color=c, Roughness=.74, Specular_IOR_Level=.28, Sheen_Weight=.15, Normal=s.n('Bump', 0, Strength=.5, Distance=.0004, Height=s.add(y, s.mul(s.noise(90, 4), 1.6))))
def knit(name, a, b=None, stripe=.0, gauge=.0032):
    """ribbed jersey, optionally with bands of a second colour"""
    s = NT(name); f = s.n('Attribute', 1, dict(attribute_name='fab')); x = s.t.nodes.new('ShaderNodeSeparateXYZ'); s.set(x.inputs[0], f); u = s.math('SINE', s.mul(x.outputs[0], 2 * math.pi / gauge)); v = s.math('SINE', s.add(s.mul(x.outputs[1], 2 * math.pi / (gauge * .7)), s.mul(u, .9))); h = s.add(s.mul(u, .65), s.mul(v, .35)); c = s.mix(s.ramp(h, -1, 1), tuple(A(a) * .6), a)
    if b: q = s.math('PINGPONG', x.outputs[1], stripe); c = s.mix(s.ramp(q, stripe * .48, stripe * .52), c, s.mix(s.ramp(h, -1, 1), tuple(A(b) * .6), b))
    return s.put(Base_Color=c, Roughness=.88, Specular_IOR_Level=.2, Sheen_Weight=.3, Normal=s.n('Bump', 0, Strength=.9, Distance=.0011, Height=h))
def nylon(name='stocking', c=(.30, .165, .105)): s = NT(name); return s.put(Base_Color=s.mix(s.noise(1200, 1), c, tuple(A(c) * 1.12)), Roughness=.52, Specular_IOR_Level=.45, Sheen_Weight=.2)
def fur(w, mat, name, seed=4):
    """a fur collar: thousands of short hairs on a rolled ring"""
    rng = np.random.default_rng(seed); n = 3100; th, c, D, r, ax = w.neck_ring(-.004, 96); t = rng.uniform(-np.pi, np.pi, n); a = rng.uniform(-1.7, 3.6, n); per = lambda M: np.stack([np.interp(t, th, M[:, k], period=2 * np.pi) for k in range(3)], 1); d = nrm(per(D)); r = r + .015 + .017 * ss(1.7, .5, np.abs(th)); c = c + ax * .012; rr = np.interp(t, th, r, period=2 * np.pi); thick = .022 + .010 * np.cos(t); o = nrm(d * np.cos(a)[:, None] + ax * np.sin(a)[:, None]); ce = c + d * (rr + .026)[:, None] - ax * (.018 + .030 * ss(.5, 0, np.abs(t)))[:, None]; tan = nrm(np.cross(d, ax)); root = ce + o * .0165; lay = nrm(-ax * .85 + d * .35 + tan * rng.choice([-1, 1], n)[:, None] * .55 + rng.normal(0, .30, (n, 3))); k = np.linspace(0, 1, 5); L = rng.uniform(.020, .034, n); P = root[:, None] + (o[:, None] * (.42 * np.sin(k * 1.9))[None, :, None] + lay[:, None] * (k ** 1.25 * .85)[None, :, None]) * L[:, None, None]; V = fig.ribbons(P, nrm(o + rng.normal(0, .3, (n, 3))), .0075 * np.array([.7, 1, 1, .7, .3])[None] * np.ones((n, 1))); f = fig.strand_object('fur', V, mat, {'chest': np.full(n * 10, .8), 'neck': np.full(n * 10, .2)}, None, (lambda q: (q / 4 + .004, q / 4 + .246))(rng.choice(4, n))); a2 = np.linspace(0, 2 * np.pi, 12, endpoint=False); core = np.stack([c + D * (r + .026 + .017 * math.cos(q))[:, None] + ax * (.017 * math.sin(q) - .018 - .030 * ss(.5, 0, np.abs(th)))[:, None] for q in a2] + [c + D * (r + .026 + .017)[:, None] + ax * (-.018 - .030 * ss(.5, 0, np.abs(th)))[:, None]]); V, F = grid(core, False, True); g = part('c', w, V, F, kit.material('fur_base', (.014, .010, .008), .9), weights={'chest': np.full(len(V), .8), 'neck': np.full(len(V), .2)}); return [f, g]
