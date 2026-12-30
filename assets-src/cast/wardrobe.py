"""1930s clothes on the tailor's shells: three-piece suit, shirt, tie, shoes, fedora. Sizes in metres; every function takes the wearer, so other people get their own fit."""
import bpy, math, numpy as np, kit, figure as fig, tailor as T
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
    if thick: m = o.modifiers.new('t', 'SOLIDIFY'); m.thickness = thick; m.offset = offset; m.use_even_offset = False
    if bevel: m = o.modifiers.new('b', 'BEVEL'); m.width = bevel; m.segments = 2; m.angle_limit = .8
    if sub: m = o.modifiers.new('s', 'SUBSURF'); m.levels = m.render_levels = sub
    if thick or sub or bevel: kit.apply_modifiers(o)
    o.data.shade_smooth(); return o

def tube(path, r, n=8, squash=1., up=(0, 0, 1)):
    path = np.asarray(path, float); t = nrm(np.gradient(path, axis=0)); s = nrm(np.cross(t, A(up) + 1e-4)); u = np.cross(s, t); a = np.linspace(0, 2 * np.pi, n, endpoint=False); r = np.broadcast_to(r, len(path)); return grid(np.stack([path + (s * np.cos(b) + u * np.sin(b) * squash) * r[:, None] for b in a], 1), False, True)

def join(name, objs):
    objs = [o for o in objs if o]; kit.select(objs); bpy.ops.object.join(); o = objs[0]; o.name = name; o.data.name = name; return o

# ---------------------------------------------------------------- cloth materials
def wool(name, a, b, stripe=None, rough=.86, scale=1., weave=1.):
    """worsted: two tones of yarn in a herringbone, slubs, a little lint and wear; optional chalk stripe (colour, spacing, strength)"""
    s = NT(name); f = s.n('Attribute', 1, dict(attribute_name='fab')); x = s.t.nodes.new('ShaderNodeSeparateXYZ'); s.set(x.inputs[0], f); u, v = x.outputs[0], x.outputs[1]; W = .008 * scale; zig = s.math('PINGPONG', u, W); d = s.math('MULTIPLY', s.add(v, zig), 1 / (.0016 * scale)); tw = s.math('SINE', s.mul(d, 2 * math.pi)); tw = s.ramp(tw, -.6, .6)
    yarn = s.noise(900 / scale, 2, .6); big = s.noise(9, 4, .6); mid = s.noise(70, 4, .65); c = s.mix(s.add(s.mul(tw, .55 * weave), s.mul(yarn, .45)), a, b); c = s.mix(s.ramp(big, .3, .75), c, s.mix(.5, c, tuple(A(a) * .55))); c = s.mix(s.mul(s.ramp(mid, .55, .8), .35), c, tuple(np.minimum(A(b) * 1.5, 1)))
    if stripe: q = s.math('PINGPONG', u, stripe[1]); q = s.ramp(q, .0011, .0004); c = s.mix(s.mul(s.mul(q, s.ramp(yarn, .25, .6)), stripe[2]), c, stripe[0])
    h = s.add(s.mul(tw, .6 * weave), s.add(s.mul(yarn, .7), s.mul(mid, .9))); return s.put(Base_Color=c, Roughness=rough, Specular_IOR_Level=.22, Sheen_Weight=.22, Sheen_Roughness=.45, Normal=s.n('Bump', 0, Strength=.8, Distance=.0005, Height=h))
def cotton(name, c0=(.70, .68, .63)):
    s = NT(name); y = s.noise(1100, 2); m = s.noise(24, 4); c = s.mix(s.ramp(m, .3, .75), c0, tuple(A(c0) * A([.90, .87, .80]))); return s.put(Base_Color=c, Roughness=.78, Specular_IOR_Level=.25, Subsurface_Weight=.12, Subsurface_Radius=(.6, .55, .5), Subsurface_Scale=.002, Normal=s.n('Bump', 0, Strength=.6, Distance=.0004, Height=s.add(y, s.mul(s.noise(55, 4), 2.6))))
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

def shirt(w, mat, button, vee=1.27):
    """collar with long 1930s points, front, cuffs"""
    objs = []; n = 128; th, c, D, r, ax = w.neck_ring(.014, n); st = np.interp(np.abs(th), [0, 1.2, np.pi], [.017, .021, .029]); base = c + D * (r + .0035)[:, None]; topp = base + ax * st[:, None] + D * .0012
    # stand and leaf in one sheet: up the inside, over the fold, down the outside
    long = np.interp(np.abs(th), [0, .32, .55, 1.0, np.pi], [.068, .066, .050, .036, .037]); down = nrm(-ax[None] * 1. + D * .16); P = []
    for k in np.linspace(0, 1, 6): P.append(base + (topp - base) * k)
    for k in (.33, .66, 1.): P.append(topp + ax * .0022 * math.sin(k * math.pi) + D * .0042 * k)
    for k in np.linspace(.1, 1, 12): P.append(topp + D * (.0042 + .004 * k)  + down * (long * k)[:, None])
    P = np.stack(P); m = P.shape[0]; ab = np.abs(th); sg = np.sign(th); V = P.reshape(-1, 3); F = grid(P, False, True)[1]; row = np.repeat(np.arange(m), n); K = np.clip((row - 8) / 12, 0, 1); gap = np.where(row < 6, -.02, .045 + .0 * K + .22 * K ** 1.15) # the leaf opens towards the points
    f = np.tile(ab, m) - gap; S = T_front(w, .0065, 'shirt'); near = row > 8; sk = Skin(*S); q, nn = sk.near(V[near]); dd = ((V[near] - q) * nn).sum(1); V[near] += nn * np.maximum(.0035 - dd, 0)[:, None]; V, F = clip(V, F, f); objs.append(part('c', w, V, F, mat, .0016, weights={'neck': np.full(len(V), .55), 'chest': np.full(len(V), .45)}))
    V, F = S; V, F = clip(V, F, np.minimum(.108 - np.abs(V[:, 0]), .055 - V[:, 1])); objs.append(part('f', w, V, F, mat))
    for s in 'lr':  # cuffs
        e, h = w.B['lower_arm_' + s][1], w.B['hand_' + s][1]; d = nrm(h - e); u = nrm(np.cross(d, A([0, 1., .2]))); v = np.cross(d, u); a = np.linspace(0, 2 * np.pi, 40, endpoint=False); L = np.linalg.norm(h - e); P = []
        for t, g in ((-.05, .0), (-.006, .0), (.006, .0002), (.0075, -.001), (.006, -.0022), (-.03, -.0022)): P.append(e + d * (L + t) + (u * np.cos(a)[:, None] * (.0375 + g) + v * np.sin(a)[:, None] * (.0325 + g)))
        V, F = grid(np.stack(P), False, True); objs.append(part('cf', w, V, F, mat, weights={'lower_arm_' + s: np.full(len(V), .85), 'hand_' + s: np.full(len(V), .15)}))
    return join('outfit_suit_shirt', objs)

def T_front(w, ease, key, x1=.13, z0=1.00, z1=None, steps=2):
    """front and shoulder sheet of a close garment, from the form"""
    f = w.form; co = f.co; nk = w.B['neck'][1]; z1 = z1 or nk[2] + .012; ids, F = T.pick(f, (co[:, 2] > z0 - .05) & (co[:, 2] < T.neckline(f, co) + .03) & (f.arm < .25) & (co[:, 1] < .12)); V = co[ids].copy(); a, r, cy = T.polar(f.hull, V); R = np.maximum(f.hull.at(V[:, 2], a), r) + ease; H = np.stack([np.sin(a) * R, cy - np.cos(a) * R, V[:, 2]], 1); t = ss(1.24, 1.34, V[:, 2])[:, None]; V = H * (1 - t) + (V + f.N[ids] * ease) * t; V, F = T.sub(V, F, steps); return clip(V, F, np.minimum(V[:, 2] - z0, T.neckline(f, V) + .006 - V[:, 2]))

def tie(w, mat, end=1.20):
    th, c, D, r, ax = w.neck_ring(.014); i = np.abs(th).argmin(); K = c + D[i] * (r[i] + .010) + ax * .004; sk = Skin(*T_front(w, .0065, 'shirt')); objs = []; rows = []
    for k, (z, hw, dep) in enumerate(((.012, .0125, .007), (.010, .0150, .010), (.002, .0150, .0125), (-.010, .0125, .0125), (-.020, .0098, .0105), (-.024, .0090, .008))):
        a = np.linspace(-np.pi, np.pi, 25)[:-1]; x = np.sign(np.sin(a)) * np.abs(np.sin(a)) ** .8 * hw; y = -np.cos(a) * dep; skew = .0022 * math.sin(k * 1.1); q = np.stack([x + skew, y, np.full(24, z) + x * .16], 1); rows.append(K + q + A([0, 0, 0]))
    V, F = grid(np.stack(rows), True, True); objs.append(part('k', w, V, F, mat, sub=1, weights={'neck': np.full(len(V), .4), 'chest': np.full(len(V), .6)}))
    zt = K[2] - .020; z = np.linspace(zt, end, 40); hw = np.interp(z, [end, zt - .10, zt - .02, zt], [.0275, .0205, .0125, .0092]); u = np.linspace(-1, 1, 15); X = u[None] * hw[:, None]; off = .0022 + .0026 * (1 - np.abs(u) ** 3)[None] * np.ones((40, 1)) + .0030 * np.exp(-((z - zt) / .03) ** 2)[:, None]; dim = -.0028 * np.exp(-(u / .22) ** 2)[None] * np.exp(-((z - zt) / .035) ** 2)[:, None]; P, N = sk.lay(np.stack([X, np.repeat(z[:, None], 15, 1)], -1), off + dim); P[:, :, 1] = np.minimum(P[:, :, 1], P[:, 7:8, 1] + .010); f = ss(zt, zt - .05, z)[:, None]; P[:, :, 1] = P[:, :, 1] * f + np.minimum(P[:, :, 1], K[1] - .0085 + .002 * u[None] ** 2) * (1 - f); V, F = grid(P, True); objs.append(part('b', w, V, F, mat, .0018)); return join('outfit_suit_tie', objs)

def buttonpart(w, P, N, r, mat, holes=4):
    N = nrm(N); u = nrm(np.cross(N, A([0, 0, 1.]))); v = np.cross(N, u); a = np.linspace(0, 2 * np.pi, 24, endpoint=False); ring = lambda q, h: P + (u * np.cos(a)[:, None] + v * np.sin(a)[:, None]) * q + N * h; V, F = grid(np.stack([ring(r * .8, .0), ring(r, .0008), ring(r, .0018), ring(r * .88, .0025), ring(r * .68, .0016), ring(r * .02, .0016)]), True, True); o = [part('bt', w, V, F, mat)]
    for k in range(2): q = P + N * .0019; e = (u + v) * (.18 * r) * (1 if k else -1); g = (u - v) * r * .22; Vt, Ft = tube(np.stack([q + e - g, q + e + N * .0005, q + e + g]), .0005, 5); o.append(part('th', w, Vt, Ft, kit.material('thread', (.03, .02, .015), .8)))
    return o

def waistcoat(w, mat, but, vee=1.245, z0=.985, buttons=5):
    V, F = T_front(w, .0135, 'vest', z0=z0 - .02, z1=1.46); x = V[:, 0]; z = V[:, 2]; hw = np.interp(z, [vee, 1.44], [.0, .098]); f = np.where(z > vee - .02, np.abs(x) - hw - .0015 * 0, .1); f = np.where((z > vee - .02) & (z <= vee), np.maximum(f, z - z + .001), f); lo = z - (z0 - .012 * np.exp(-((np.abs(x) - .055) / .03) ** 2) + .02 * ss(.012, 0, np.abs(x))); V, F = clip(V, F, np.minimum.reduce([f, lo, np.interp(V[:, 2], [1.20, 1.33], [.165, .105]) - np.abs(V[:, 0]), .045 - V[:, 1]])); o = [part('v', w, V, F, mat, .002)]; sk = Skin(V, F)
    e = np.linspace(z0 + .01, vee, 30); P, N = sk.lay(np.stack([np.stack([np.full(30, -.011 + d), e], 1) for d in (0, .001, .012)]), A([.0002, .0022, .0004])[:, None]); V, F = grid(P); o.append(part('e', w, V, F, mat))
    for k in range(buttons): zz = vee - .012 - k * .045; P, N = sk.lay(A([[.001, zz]]), .0024); o += buttonpart(w, P[0], N[0], .0068, but)
    return join('outfit_suit_waistcoat', o)

def suit_jacket(w, V, F, fab, mat, but, top=1.075, step=.100, hem=.755):
    """cuts the front of the draped shell and lays on lapels, collar, pockets, buttons and edges"""
    nk = w.B['neck'][1]; sk0 = Skin(V, F); x, z = V[:, 0], V[:, 2]; fr = V[:, 1] < nk[1] + .015; gorge = 1.405; fold = lambda q: np.interp(q, [top, top + .02, 1.25, gorge, 1.47], [.004, .012, .048, .070, .078]); low = lambda q: np.interp(q, [hem - .02, hem, hem + .02, hem + .05, hem + .10, top - .06], [.11, .070, .040, .022, .008, -.02])
    f = np.where(fr, np.where(z > top, np.abs(x) - fold(z), np.abs(x) - low(z)), 1.); f = np.where(fr & (z > gorge), np.maximum(f, -1), f); V, F, fab = clip(V, F, f, [fab]); W = skirt_weights(w, V); o = [part('j', w, V, F, mat, .0024, weights=W, fab=fab)]
    for sg in (1, -1):
        n, m = 46, 13; zz = np.linspace(top - .004, gorge + .004, n); t = (zz - top) / (gorge - top); wid = .070 * np.sin(np.clip(t, 0, 1) ** .72 * np.pi * .56) ** .9; nz = t > .90; wid = np.where(nz, wid.max() * np.interp(t, [.90, .93, 1.0], [1., .93, .60]), wid); u = np.linspace(0, 1, m); X = (fold(zz)[:, None] - .001 + wid[:, None] * u[None]); Z = zz[:, None] + u[None] * wid[:, None] * (.16 + .10 * t[:, None])
        off = (.0052 + .0062 * np.exp(-(u / .20) ** 2) * (1 - .3 * t[:, None])) * np.ones((n, 1)); off[:, 0] = .0012; P, N = sk0.lay(np.stack([sg * X, Z], -1), off); Vv, Ff = grid(P, sg < 0); o.append(part('lp', w, Vv, Ff, mat, .0036, offset=0, bevel=.0008, fab=np.stack([X * 1.0 + .3, Z], -1).reshape(-1, 2)))
        z = top - .165; pw = .150; xs = np.linspace(.070, .070 + pw, 20); v = np.linspace(0, 1, 8); xz = np.stack([sg * np.repeat(xs[None], 8, 0), z + .006 * np.linspace(0, 1, 20)[None] - v[:, None] * .052 * np.ones((1, 20))], -1); a = np.linspace(-.35, 1.05, 20); P = side_lay(w, sk0, sg, a, z, v, .052); Vv, Ff = grid(P, sg > 0); o.append(part('fl', w, Vv, Ff, mat, .0032, offset=0, bevel=.0008, fab=np.stack([np.repeat(a[None] * .15, 8, 0), -v[:, None] * .052 * np.ones((1, 20)) + z], -1).reshape(-1, 2)))
    # collar: round the back of the neck, meeting the lapels
    n = 72; th, c, D, r, ax = w.neck_ring(-.004, n); k = np.abs(th) > .62; order = np.argsort(np.where(th < 0, th + 2 * np.pi, th)); order = order[k[order]]; Q = c + D * (np.minimum(r, np.median(r) * 1.12) + .0085)[:, None]; Q = Q[order]; Dq = D[order]; ab = np.abs(th[order]); hgt = np.interp(ab, [.6, 1.1, 1.8, np.pi], [.004, .020, .029, .030]); fall = np.interp(ab, [.6, .9, 1.4, np.pi], [.030, .046, .054, .060]); rows = []
    for q in np.linspace(0, 1, 4): rows.append(Q - ax * .012 + ax * ((hgt + .012) * q)[:, None] + Dq * .0015 * q)
    T0 = rows[-1]; rows.append(T0 + ax * .0018 + Dq * .003)
    for q in np.linspace(.08, 1, 9): rows.append(T0 + Dq * (.0060 + .016 * q ** 1.3) - ax * (fall * q)[:, None])
    P = np.stack(rows); q, nn = sk0.near(P[5:].reshape(-1, 3)); dd = ((P[5:].reshape(-1, 3) - q) * nn).sum(1); tgt = np.repeat(np.linspace(1, 0, 9), P.shape[1]) * .010 + .0036; mv = (nn * np.where(dd < tgt, tgt - dd, (tgt - dd) * np.repeat(np.linspace(0, 1, 9), P.shape[1]))[:, None]).reshape(P[5:].shape); mv *= np.minimum(1, .018 / np.maximum(np.linalg.norm(mv, axis=-1, keepdims=True), 1e-6))
    for _ in range(14): mv = (np.concatenate([mv[:, :1], mv[:, :-1]], 1) + 2 * mv + np.concatenate([mv[:, 1:], mv[:, -1:]], 1)) / 4
    P[5:] += mv; Vv, Ff = grid(P, False); o.append(part('cl', w, Vv, Ff, mat, .0024, offset=0, sub=1))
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
    return o

def skirt_weights(w, V, legs=.42):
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

def fedora(w, mat, band, brim=.064, crown=.112, tilt=(.09, .06), hair=.0115):
    """snap brim down in front, up behind; centre crease and two pinches; grosgrain band with a flat bow. Rigid: rides on the head bone"""
    p = w.p; L = p.L; ez = L['eye'][2]; n = 96; th = np.linspace(-np.pi, np.pi, n, endpoint=False); cz = ez + .049; cy = L['ear'][1] - .012; r = []
    for t in th:
        d = Vector((math.sin(t), -math.cos(t), 0)); q = [w.body.ray_cast(Vector((0, cy, cz + e)), d, .3)[0] for e in (-.006, .004, .016, .030)]; r.append(max([(A(h) - A([0, cy, 0]))[:2] @ A(d[:2]) for h in q if h] + [.07]))
    r = A(r)
    for _ in range(12): r = (np.roll(r, 1) + 2 * r + np.roll(r, -1)) / 4
    r = r + np.interp(np.abs(th), [0, .8, 1.3, np.pi], [.005, .008, hair, hair]); X = np.stack([np.sin(th), -np.cos(th)], 1); ab = np.abs(th); rows = []; objs = []
    crease = lambda x, y: -.030 * np.exp(-(x / .021) ** 2) * ss(.092, .035, np.abs(y - .004)); pinch = lambda a, u: .0205 * np.exp(-((a - .60) / .24) ** 2) * ss(.15, .75, u)
    for u in np.r_[-.05, np.linspace(0, 1, 16)]:  # side wall
        k = 1 - .125 * max(u, 0) ** 1.5; hgt = crown * (1 - .13 * ss(1.2, np.pi, ab) + .015 * np.cos(ab)); R = r * k - pinch(ab, u); rows.append(np.stack([X[:, 0] * R, cy + X[:, 1] * R, cz + hgt * u], 1))
    T0 = rows[-1].copy(); c0 = A([0, cy, 0])
    for q in (.985, .955, .90, .82, .72, .60, .46, .32, .18, .05): xy = (T0[:, :2] - c0[:2]) * q; e = math.sqrt(max(0, 1 - q ** 5)) * .012; rows.append(np.stack([xy[:, 0], cy + xy[:, 1], T0[:, 2] * q + (T0[:, 2].mean()) * (1 - q) + e + crease(xy[:, 0], xy[:, 1]) * ss(1., .86, q)], 1))
    V, F = grid(np.stack(rows), False, True); objs.append(part('cr', w, V, F, mat, .0022, sub=1, weights={'head': np.ones(len(V))})); br = []
    for q in np.linspace(0, 1, 9): R = r - .0012 + brim * q * (1 + .06 * np.cos(2 * th)); lift = brim * (np.interp(ab, [0, .7, 1.35, 2.2, np.pi], [-.20, -.10, .18, .30, .28])) * q ** 1.5 - .003 * (1 - q); br.append(np.stack([X[:, 0] * R, cy + X[:, 1] * R, cz + lift], 1))
    V, F = grid(np.stack(br), True, True); objs.append(part('br', w, V, F, mat, .0024, sub=1, offset=0, weights={'head': np.ones(len(V))})); bd = []
    for q, g in ((-.05, .0006), (-.045, .0022), (.25, .0024), (.75, .0024), (1, .0022), (1, .0004)): u = .012 + q * .285; k = 1 - .125 * max(u, 0) ** 1.5; R = r * k - pinch(ab, u) + g; bd.append(np.stack([X[:, 0] * R, cy + X[:, 1] * R, cz + crown * (1 - .13 * ss(1.2, np.pi, ab)) * u], 1))
    V, F = grid(np.stack(bd), False, True); objs.append(part('bd', w, V, F, band, weights={'head': np.ones(len(V))})); j = np.abs(th - 1.62).argmin(); bw = []
    for q, g in ((-1, .0026), (-.96, .0046), (-.5, .0050), (-.16, .0048), (-.12, .0066), (.12, .0066), (.16, .0048), (.5, .0050), (.96, .0046), (1, .0026)):
        t = 1.62 + q * .23; d = A([math.sin(t), -math.cos(t)]); R = np.interp(t, th, r); bw.append([[d[0] * (R * (1 - .125 * u ** 1.5) + g), cy + d[1] * (R * (1 - .125 * u ** 1.5) + g), cz + crown * .95 * u] for u in ((.03, .05, .15, .245, .265) if abs(q) > .14 else (.05, .06, .15, .235, .245))])
    V, F = grid(A(bw), True); objs.append(part('bw', w, V, F, band, .0012, weights={'head': np.ones(len(V))})); o = join('hat_fedora', objs)
    piv = Vector((0, cy, cz + .02)); from mathutils import Matrix; M = Matrix.Translation(piv) @ Matrix.Rotation(tilt[0], 4, 'X') @ Matrix.Rotation(tilt[1], 4, 'Y') @ Matrix.Translation(-piv); o.data.transform(M); return o

def fab_of(form, V):
    """yarn directions: across and along each piece of cloth"""
    a, r, cy = T.polar(form.hull, V); out = np.stack([a * .165, V[:, 2]], 1); B = form.B; best = np.full(len(V), .0)
    W = form.weights(V); arm = sum(w for n, w in W.items() if n[:9] in ('upper_arm', 'lower_arm') or n[:4] == 'hand')
    for s in 'lr':
        base = 0.
        for A0, C in ((B['upper_arm_' + s][1], B['lower_arm_' + s][1]), (B['lower_arm_' + s][1], B['hand_' + s][1])):
            d = C - A0; l = np.linalg.norm(d); d = d / l; t = (V - A0) @ d; q = V - A0 - d * t[:, None]; u = nrm(np.cross(d, A([0, 1., 0]))); v = np.cross(d, u); k = (arm > .5) & (V[:, 0] * (1 if s == 'l' else -1) > 0) & ((t > 0) | (base == 0)); out[k] = np.stack([np.arctan2(q @ v, q @ u) * .052, -(base + t)], 1)[k]; base += l
    return out

def vnormals(V, F): o = kit.mesh('n_', np.asarray(V).tolist(), F); n = A([v.normal[:] for v in o.data.vertices]); bpy.data.objects.remove(o); return n

def under(f, torso=.0175, hips=.026, arm=.004):
    """a smooth form of the wearer with shirt, waistcoat and trousers on: what a jacket hangs from"""
    V = f.co; a, r, cy = T.polar(f.hull, V); e = torso + (hips - torso) * ss(1.02, .92, V[:, 2]); R = np.maximum(f.hull.at(V[:, 2], a), r) + e; H = np.stack([np.sin(a) * R, cy - np.cos(a) * R, V[:, 2]], 1); t = ss(1.22, 1.34, V[:, 2])[:, None]; H = H * (1 - t) + (V + f.N * torso) * t; k = np.maximum(ss(.15, .6, f.arm), ss(.76, .70, V[:, 2]))[:, None]; return H * (1 - k) + (V + f.N * arm) * k

def settle(V, D, hh, lo=.035, hi=.075):
    """the hem follows the cloth just above it instead of crumpling on the shoe"""
    from mathutils.kdtree import KDTree
    b = np.where((hh > lo) & (hh < hi))[0]; k = KDTree(len(b)); [k.insert(Vector(V[i]), j) for j, i in enumerate(b)]; k.balance(); m = D - V; out = D.copy()
    for i in np.where(hh < hi)[0]:
        q = V[i] + A([0, 0, max(0, (lo + hi) / 2 - hh[i])]); n = [b[j] for _, j, _ in k.find_n(Vector(q), 24)]; t = float(ss(hi, lo, hh[i])); out[i] = D[i] * (1 - t) + (V[i] + m[n].mean(0)) * t
    return out

def suit(p, cloth, shirt_m, tie_m, vest=None, name='suit', frames=26):
    """the whole outfit, as separate parts"""
    w = Wearer(p); f = w.form; sh = leather('leather_shoe'); so = kit.material('leather_sole', (.018, .010, .007), .55); but = horn(); out = []; col = [(f.co, f.F)]
    for s in 'lr': o = shoes(w, sh, so, s); out.append(join('sh_' + s, o)); V, F = T.arrays(out[-1]); col.append((V, F))
    V, F, pin = T.trousers(f, hem=.03); sb = [BVHTree.FromPolygons([Vector(v) for v in a], [list(map(int, g)) for g in b]) for a, b in col[1:]]
    def rest(q):  # the top of the shoe under a point
        h = [b.ray_cast(Vector((q[0], q[1], .4)), Vector((0, 0, -1)))[0] for b in sb]; return max([x[2] for x in h if x] + [0])
    low = np.array([rest(q) if q[2] < .16 else 0 for q in V]); hh = V[:, 2] - np.maximum(low + .006, .036 + .010 * ss(.02, -.10, V[:, 1])); V, F, pin, hh = clip(V, F, hh, [pin[:, None], hh[:, None]]); pin, hh = pin[:, 0], hh[:, 0]; fab = np.stack([V[:, 0], V[:, 2]], 1); lf = np.where(V[:, 0] > 0, 1, -1); ax = np.interp(V[:, 2], [.07, .49, .88], [w.B['foot_l'][1][0], w.B['lower_leg_l'][1][0], w.B['upper_leg_l'][1][0]]); ang = np.arctan2(np.abs(V[:, 0]) - ax, -(V[:, 1] - f.hull.cyat(V[:, 2]))); fab[:, 0] = ang * .095
    D = T.drape('trousers', V, F, pin, col, frames=frames, bend=3., shrink=-.012); crease = lf * 0 + np.exp(-(ang / .055) ** 2) * ss(.92, .80, V[:, 2]) * ss(.05, .15, V[:, 2] + .1); D = settle(V, D, hh); D[:, 1] -= crease * .0045; tr = part('t', w, D, F, cloth, .0022, fab=fab); cv, cf, cfab, cn = clip(D, F, .040 - hh, [fab, vnormals(D, F)]); parts = [tr, part('tu', w, cv + cn * .0042, cf, cloth, .0036, fab=cfab)]; out.append(join('outfit_%s_trousers' % name, parts)); vest_ = waistcoat(w, vest or cloth, but); col2 = [(under(f), f.F)]
    V, F = T.jacket(f); cut = np.ones(len(V))
    for s, sg in (('l', 1), ('r', -1)): e, h = w.B['lower_arm_' + s][1], w.B['hand_' + s][1]; d = nrm(h - e); t = np.linalg.norm(h - e) - (V - e) @ d - .004; k = V[:, 0] * sg > .30; cut[k] = t[k]
    V, F = clip(V, F, np.minimum.reduce([cut, V[:, 2] - .7555, T.neckline(f, V) - V[:, 2]])); fab = fab_of(f, V); pin = np.maximum(ss(1.325, 1.365, V[:, 2]) * .9, 0); D = T.drape('jacket', V, F, pin, col2, frames=frames, bend=3.5, tension=30., shrink=-.022); out.append(suit_jacket(w, D, F, fab, cloth, but))
    out += [shirt(w, shirt_m, but), tie(w, tie_m), vest_]; l, r = out[0], out[1]; out = [join('outfit_%s_shoes' % name, [l, r])] + out[2:]; return w, out
