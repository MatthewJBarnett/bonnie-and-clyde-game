"""Rail-yard kit: builds one model at three detail levels from real parts, with metre-true UVs, shared tileable textures and ray-traced grime in vertex colours.
Axes as docs/BLENDER.md: Z up, front -Y. Track runs along Y, axles along X. Rolling stock has its origin at the TOP OF RAIL."""
import bpy, math, os, sys, json, struct, random
import numpy as np
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
import kit, tex
V = Vector; pi = math.pi; TEX = os.path.join(kit.ROOT, '.tmp', 'rail', 'tex'); OUT = os.path.join(kit.ROOT, 'public', 'assets', 'rail')
X, Y, Z = V((1, 0, 0)), V((0, 1, 0)), V((0, 0, 1))
def lerp(a, b, t): return a + (b - a) * t

# ------------------------------------------------------------------ materials
DEFS = {}                                      # key -> (maker, kwargs, normal strength)
META = {}
def define(key, maker, strength=1., name=None, **kw): DEFS[key] = (maker, kw, strength, name or key)
def _tex(key):
    maker, kw, st, _ = DEFS[key]; os.makedirs(TEX, exist_ok=True); c, r, m, h, S, k = maker(**kw); n = c.shape[0]; from PIL import Image
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * n / S / 2 * st; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * n / S / 2 * st
    N = np.dstack([-gx, -gy, np.ones_like(gx)]); N /= np.linalg.norm(N, axis=2, keepdims=True); out = []
    for suf, a in (('c', c), ('o', np.dstack([np.ones_like(r), np.clip(r, .04, 1), np.clip(m, 0, 1) * np.ones_like(r)])), ('n', N * .5 + .5)):
        a = (np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)[::-1]; f = os.path.join(TEX, f'{key}_{suf}.png'); im = Image.fromarray(a)
        if suf == 'o' and n > 256: im = im.resize((n // 2, n // 2), Image.LANCZOS)
        im.save(f); out.append(f)
    return out, S, k
def mat(key):
    if key in bpy.data.materials: return bpy.data.materials[key]
    if key not in DEFS: raise KeyError(key)
    maker, kw, st, name = DEFS[key]
    if maker == 'const':
        m = kit.material(name, **{a: b for a, b in kw.items() if a not in ('alpha', 'emit')}); META[key] = (1, 1); b = kit.principled(m)
        if 'alpha' in kw: b.inputs['Alpha'].default_value = kw['alpha']; m.surface_render_method = 'BLENDED'
        if 'emit' in kw: b.inputs['Emission Color'].default_value = (*kw['emit'][:3], 1); b.inputs['Emission Strength'].default_value = kw['emit'][3]
        return m
    fs, S, k = _tex(key); META[key] = (S, k); m = kit.material(name); nt = m.node_tree; b = kit.principled(m)
    def im(f, cs): n = nt.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(f, check_existing=True); n.image.colorspace_settings.name = cs; return n
    c = im(fs[0], 'sRGB'); c.name = 'COL'; nt.links.new(c.outputs[0], b.inputs['Base Color']); o = im(fs[1], 'Non-Color'); s = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(o.outputs[0], s.inputs[0])
    nt.links.new(s.outputs[1], b.inputs['Roughness']); nt.links.new(s.outputs[2], b.inputs['Metallic']); n = im(fs[2], 'Non-Color'); nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(n.outputs[0], nm.inputs['Color']); nt.links.new(nm.outputs[0], b.inputs['Normal'])
    return m
define('glass', 'const', color=(.09, .11, .1), rough=.12, alpha=.42)
define('window_lit', 'const', color=(.12, .13, .11), rough=.15, alpha=.5)
define('letter', 'const', color=(.62, .56, .42), rough=.7)
define('lamp', 'const', color=(.9, .85, .7), rough=.2, emit=(1, .82, .5, 1.5), name='light_head')
define('lamp_red', 'const', color=(.5, .02, .01), rough=.2, emit=(1, .05, .02, .8), name='light_tail')
define('lamp_green', 'const', color=(.02, .35, .12), rough=.2, emit=(.05, .9, .35, .6), name='light_green')

# ------------------------------------------------------------------ builder
class Builder:
    def __init__(s, name, level=0, seed=1, cull=((0, 0), (.24, .035), (.95, .11)), ao=1.3, aomin=.32, ground=0.):
        s.name, s.level, s.cullv, s.ao, s.aomin, s.ground = name, level, cull[level], ao, aomin, ground
        s.nodes = {}; s.cur = None; s.M = Matrix(); s.stack = []; s.m = None; s.t = (1, 1, 1); s.r = random.Random(seed); s.var = .07; s.empties = []; s.cols = []; s.node('body')
    def node(s, name, origin=(0, 0, 0), parent=None):
        if name not in s.nodes: s.nodes[name] = dict(o=V(origin), v=[], f=[], uv=[], m=[], c=[], sm=[], parent=parent)
        s.cur = s.nodes[name]; return s
    def mat(s, key, tint=None): s.m = key; mat(key); s.t = tint or (1, 1, 1); return s
    def push(s, m): s.stack.append(s.M.copy()); s.M = s.M @ m; return s
    def pop(s): s.M = s.stack.pop(); return s
    def at(s, x=0, y=0, z=0, rz=0, rx=0, ry=0): return s.push(Matrix.Translation((x, y, z)) @ Matrix.Rotation(rz, 4, 'Z') @ Matrix.Rotation(ry, 4, 'Y') @ Matrix.Rotation(rx, 4, 'X'))
    def mirror(s, sx=-1): return s.push(Matrix.Diagonal((sx, 1, 1, 1)))
    def empty(s, name, p): s.empties.append((name, s.M @ V(p))); return s
    def col(s, c, size): s.cols.append((V(c), V(size))); return s
    def skip(s, dims, keep):
        if s.level == 0 or keep is True: return False
        if keep is not None and keep is not False: return s.level > keep
        d = sorted(dims, reverse=True); return d[0] < s.cullv[0] or d[1] < s.cullv[1]
    def add(s, vs, fs, uvs, smooth=True, tint=None, off=True):
        """vs local points, fs index tuples, uvs per face tuple of (u,v) in metres."""
        n = s.cur; b = len(n['v']); S, k = META[s.m]; o = n['o']; M = s.M; flip = M.determinant() < 0
        n['v'] += [(M @ V(v)) - o for v in vs]; ou = s.r.random() if off else 0; ov = (s.r.randrange(k) / k if k > 1 else s.r.random()) if off else 0
        j = 1 + (s.r.random() - .5) * 2 * s.var; t = tint or s.t; t = tuple(min(1, x * j) for x in t)
        for f, uv in zip(fs, uvs):
            f = [i + b for i in f]; uv = [(u / S + ou, w / S + ov) for u, w in uv]
            if flip: f.reverse(); uv.reverse()
            n['f'].append(tuple(f)); n['uv'].append(uv); n['m'].append(s.m); n['c'].append(t); n['sm'].append(smooth)
        return s
    # -- primitives
    def box(s, c, size, ch=None, grain=None, grid=True, keep=None, rot=None, tint=None, faces='xXyYzZ'):
        sx, sy, sz = size
        if s.skip(size, keep): return s
        if rot is not None: s.push(Matrix.Translation(c) @ (rot if isinstance(rot, Matrix) else Matrix.Rotation(rot, 4, 'Z'))); c = (0, 0, 0)
        g = grain if grain is not None else max(range(3), key=lambda i: size[i]); mn = min(size); cx = V(c); h = [sx / 2, sy / 2, sz / 2]
        if ch is None: ch = min(.02, mn * .14) if mn >= .075 and faces == 'xXyYzZ' else 0
        big = sorted(size)[1] > .7 and sorted(size)[2] > 2.4 and s.level == 0 and grid
        if s.level or big: ch = 0
        vs, fs, uv = [], [], []
        def quad(ax, sg):
            a, b = [i for i in range(3) if i != ax]
            if b == g or (a != g and size[b] > size[a]): a, b = b, a
            na = nb = 1
            if big: na = max(1, min(12, math.ceil(size[a] / 1.5))) if size[b] > .3 else 1; nb = max(1, min(12, math.ceil(size[b] / 1.5))) if size[a] > .3 else 1
            i0 = len(vs); hx = h[ax] * sg
            for i in range(na + 1):
                for j in range(nb + 1):
                    p = [0, 0, 0]; p[ax] = hx; p[a] = (h[a] - ch) * (2 * i / na - 1); p[b] = (h[b] - ch) * (2 * j / nb - 1); vs.append(cx + V(p))
            e = V([0, 0, 0]); ea = V([1. if i == a else 0 for i in range(3)]); eb = V([1. if i == b else 0 for i in range(3)]); pos = ea.cross(eb)[ax] * sg > 0
            for i in range(na):
                for j in range(nb):
                    q = [i0 + i * (nb + 1) + j, i0 + (i + 1) * (nb + 1) + j, i0 + (i + 1) * (nb + 1) + j + 1, i0 + i * (nb + 1) + j + 1]
                    if not pos: q.reverse()
                    fs.append(tuple(q)); uv.append([(vs[t][a] - cx[a] + h[a], vs[t][b] - cx[b] + h[b] + ax * .37) for t in q])
            return i0
        ids = {}
        for ax, l in enumerate('xyz'):
            if l in faces: ids[(ax, -1)] = quad(ax, -1)
            if l.upper() in faces: ids[(ax, 1)] = quad(ax, 1)
        if ch:
            idx = {}
            for i, p in enumerate(vs):
                q = p - cx; ax = max(range(3), key=lambda k: abs(q[k]) - h[k]); idx[(ax, tuple(1 if x > 0 else -1 for x in q))] = i
            def face(l, n):
                a = vs[l[0]]; nn = (vs[l[1]] - a).cross(vs[l[2]] - a)
                if nn.dot(n) < 0: l = l[::-1]
                ps = [vs[i] - cx for i in l]; o = [i for i in range(3) if i != g][0]; fs.append(tuple(l)); uv.append([(p[g] + h[g], p[o] + h[o]) for p in ps])
            for a in range(3):
                b, d = [i for i in range(3) if i != a]
                for sb in (-1, 1):
                    for sd in (-1, 1):
                        k = lambda sa, which: idx[(which, tuple(sa if i == a else sb if i == b else sd for i in range(3)))]
                        n = V([0, 0, 0]); n[b] = sb; n[d] = sd; face([k(-1, b), k(1, b), k(1, d), k(-1, d)], n)
            for q in [(i, j, k) for i in (-1, 1) for j in (-1, 1) for k in (-1, 1)]: face([idx[(0, q)], idx[(1, q)], idx[(2, q)]], V(q))
        s.add(vs, fs, uv, True, tint)
        if rot is not None: s.pop()
        return s
    def frame(s, p0, p1, up=None):
        d = V(p1) - V(p0); L = d.length; d.normalize(); up = V(up) if up else (Z if abs(d.z) < .95 else Y); a = d.cross(up).normalized(); return d, L, a, a.cross(d).normalized()
    def sweep(s, prof, p0, p1, up=None, keep=None, closed=True, caps=True, tint=None):
        """prof: 2D points (side, up), counter-clockwise seen from the end."""
        xs = [p[0] for p in prof]; ys = [p[1] for p in prof]; d, L, a, u = s.frame(p0, p1, up)
        if s.skip((max(xs) - min(xs), max(ys) - min(ys), L), keep): return s
        n = len(prof); vs = [V(q) + a * x + u * y for q in (p0, p1) for x, y in prof]; fs, uv = [], []; w = 0; ar = sum(prof[i][0] * prof[(i + 1) % n][1] - prof[(i + 1) % n][0] * prof[i][1] for i in range(n)) if closed else 1
        for i in range(n if closed else n - 1):
            j = (i + 1) % n; l = math.dist(prof[i], prof[j]); q = [i, j, j + n, i + n]; t = [(0, w), (0, w + l), (L, w + l), (L, w)]
            if ar > 0: q.reverse(); t.reverse()
            fs.append(tuple(q)); uv.append(t); w += l
        if caps and closed:
            o = list(range(n)); f0, f1 = (o, [i + n for i in o][::-1]) if ar > 0 else (o[::-1], [i + n for i in o])
            for f in (f0, f1): fs.append(tuple(f)); uv.append([(prof[i % n][0], prof[i % n][1]) for i in f])
        return s.add(vs, fs, uv, True, tint)
    def beam(s, p0, p1, w, h=None, kind='box', up=None, t=None, keep=None, tint=None):
        h = h or w; t = t or max(.008, min(w, h) * .09); a, b = w / 2, h / 2
        if s.level == 2 or (s.level == 1 and max(w, h) < .16): kind = 'box'
        p = dict(box=[(-a, -b), (a, -b), (a, b), (-a, b)], I=[(-a, -b), (a, -b), (a, -b + t), (t / 2, -b + t), (t / 2, b - t), (a, b - t), (a, b), (-a, b), (-a, b - t), (-t / 2, b - t), (-t / 2, -b + t), (-a, -b + t)],
            C=[(-a, -b), (a, -b), (a, -b + t), (-a + t, -b + t), (-a + t, b - t), (a, b - t), (a, b), (-a, b)], L=[(-a, -b), (a, -b), (a, -b + t), (-a + t, -b + t), (-a + t, b), (-a, b)], T=[(-a, b - t), (-t / 2, b - t), (-t / 2, -b), (t / 2, -b), (t / 2, b - t), (a, b - t), (a, b), (-a, b)])[kind]
        return s.sweep(p, p0, p1, up, keep, tint=tint)
    def segs(s, r, seg=None):
        q = seg or max(6, min(40, int(7 + r * 30))); return q if s.level == 0 else max(5, int(q * .55)) if s.level == 1 else max(4, int(q * .3)) if r < .4 else max(8, int(q * .38))
    def lathe(s, prof, o=(0, 0, 0), axis=(0, 0, 1), seg=None, keep=None, swap=False, arc=None, tint=None, smooth=True, ref=None):
        """prof: (radius, height) list, bottom to top on the outside; swap puts the grain along the axis."""
        R = max(p[0] for p in prof); hs = [p[1] for p in prof]
        if s.skip((R * 2, R * 2, max(hs) - min(hs)), keep) if max(hs) - min(hs) > .05 or R > .3 else s.skip((R * 2, max(hs) - min(hs), R * 2), keep): return s
        n = s.segs(R, seg); ax = V(axis).normalized(); a = (V(ref) if ref else (X if abs(ax.x) < .9 else Y)); a = (a - ax * a.dot(ax)).normalized(); b = ax.cross(a); o = V(o); a0, a1 = arc or (0, 2 * pi); full = arc is None; m = n if full else n + 1
        vs = []; vid = []
        for r, h in prof:
            if r < 1e-5: vid.append([len(vs)] * (n + 1)); vs.append(o + ax * h)
            else: i0 = len(vs); vs += [o + ax * h + (a * math.cos(lerp(a0, a1, i / n)) + b * math.sin(lerp(a0, a1, i / n))) * r for i in range(m)]; vid.append([i0 + i % m if full else i0 + i for i in range(n + 1)])
        S = META[s.m][0]; per = max(1, round(2 * pi * R / S)) * S if full else (a1 - a0) * R; fs, uv = [], []; w = 0
        for j in range(len(prof) - 1):
            l = math.dist(prof[j], prof[j + 1])
            for i in range(n):
                q = [vid[j][i], vid[j][i + 1], vid[j + 1][i + 1], vid[j + 1][i]]; t = [(per * i / n, w), (per * (i + 1) / n, w), (per * (i + 1) / n, w + l), (per * i / n, w + l)]
                if swap: t = [(y, x) for x, y in t]
                k = [z for z in range(4) if q[z] != q[z - 1]]
                if len(k) < 3: continue
                fs.append(tuple(q[z] for z in k)); uv.append([t[z] for z in k])
            w += l
        return s.add(vs, fs, uv, smooth, tint)
    def cyl(s, p0, p1, r, r2=None, seg=None, caps=True, keep=None, ch=0, tint=None, swap=None):
        d = V(p1) - V(p0); L = d.length; r2 = r if r2 is None else r2; ch = 0 if s.level else ch
        if s.skip((L, 2 * max(r, r2), 2 * max(r, r2)), keep): return s
        p = [(r - ch, 0), (r, ch), (r2, L - ch), (r2 - ch, L)] if ch else [(r, 0), (r2, L)]
        if r > .3 and L > 2.2 and s.level == 0: k = min(14, int(L / 1.1)); i = 1 if ch else 0; p[i:i + 2] = [(lerp(p[i][0], p[i + 1][0], j / k), lerp(p[i][1], p[i + 1][1], j / k)) for j in range(k + 1)]
        if caps: p = [(0, p[0][1])] + p + [(0, p[-1][1])]
        return s.lathe(p, p0, d, seg, True, swap=(L > 2 * r) if swap is None else swap, tint=tint)
    def tube(s, pts, r, seg=None, keep=None, tint=None, caps=True):
        pts = [V(p) for p in pts]; L = sum((pts[i + 1] - pts[i]).length for i in range(len(pts) - 1))
        if s.skip((L, 2 * r, 2 * r), keep): return s
        if s.level and len(pts) > 5: pts = pts[::2] + ([pts[-1]] if len(pts) % 2 == 0 else [])
        n = min(s.segs(r, seg), 12); vs = []; T = [(pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized() for i in range(len(pts))]; a = T[0].orthogonal().normalized(); w = [0]
        for i, p in enumerate(pts):
            a = (a - T[i] * a.dot(T[i])).normalized(); b = T[i].cross(a); vs += [p + (a * math.cos(2 * pi * k / n) + b * math.sin(2 * pi * k / n)) * r for k in range(n)]
            if i: w.append(w[-1] + (p - pts[i - 1]).length)
        fs, uv = [], []; c = 2 * pi * r
        for i in range(len(pts) - 1):
            for k in range(n): q = (k + 1) % n; fs.append((i * n + k, i * n + q, (i + 1) * n + q, (i + 1) * n + k)); uv.append([(w[i], c * k / n), (w[i], c * (k + 1) / n), (w[i + 1], c * (k + 1) / n), (w[i + 1], c * k / n)])
        if caps: e = (len(pts) - 1) * n; fs += [tuple(range(n))[::-1], tuple(e + k for k in range(n))]; uv += [[(0, 0)] * n] * 2
        return s.add(vs, fs, uv, True, tint)
    def prism(s, pts, o, u, v, t, keep=None, tint=None, both=True):
        """Flat outline pts (2D, counter-clockwise) in the plane (u,v) at o, thickness t along u x v (centred)."""
        u, v = V(u).normalized(), V(v).normalized(); n = u.cross(v); o = V(o); xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
        if s.skip((max(xs) - min(xs), max(ys) - min(ys), t), keep): return s
        if sum(pts[i][0] * pts[(i + 1) % len(pts)][1] - pts[(i + 1) % len(pts)][0] * pts[i][1] for i in range(len(pts))) < 0: pts = pts[::-1]
        k = len(pts); vs = [o + u * x + v * y + n * (t / 2) for x, y in pts] + [o + u * x + v * y - n * (t / 2) for x, y in pts]; sw = max(ys) - min(ys) > max(xs) - min(xs); uvp = [(y, x) if sw else (x, y) for x, y in pts]
        fs = [tuple(range(k)), tuple(range(k, 2 * k))[::-1]]; uv = [uvp, uvp[::-1]]; w = 0
        for i in range(k): j = (i + 1) % k; l = math.dist(pts[i], pts[j]); fs.append((i, i + k, j + k, j)); uv.append([(w, 0), (w, t), (w + l, t), (w + l, 0)]); w += l
        return s.add(vs, fs, uv, True, tint)
    def wall(s, o, u, v, W, H, t, holes=(), grain='u', du=1.6, dv=1.6, keep=True, tint=None, inner=None, reveal=None):
        """Panel W x H from corner o along u, v; outer face looks along u x v; thickness t behind it; holes (u0,v0,u1,v1). inner = material of the back."""
        u, v = V(u).normalized(), V(v).normalized(); n = u.cross(v); o = V(o); E = 1e-4
        def cuts(L, k, d):
            c = sorted({0., L} | {min(max(h[k], 0), L) for h in holes} | {min(max(h[k + 2], 0), L) for h in holes}); out = [c[0]]
            for a, b in zip(c, c[1:]):
                q = max(1, round((b - a) / d)) if s.level == 0 else 1; out += [lerp(a, b, i / q) for i in range(1, q + 1)]
            return out
        us, vs_ = cuts(W, 0, du), cuts(H, 1, dv); solid = lambda i, j: 0 <= i < len(us) - 1 and 0 <= j < len(vs_) - 1 and not any(h[0] - E < us[i] and us[i + 1] < h[2] + E and h[1] - E < vs_[j] and vs_[j + 1] < h[3] + E for h in holes)
        def side(back):
            idx, vs, fs, uv = {}, [], [], []
            for i in range(len(us) - 1):
                for j in range(len(vs_) - 1):
                    if not solid(i, j): continue
                    q = []
                    for a, b in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                        if (a, b) not in idx: idx[a, b] = len(vs); vs.append(o + u * us[a] + v * vs_[b] - n * (t if back else 0))
                        q.append((idx[a, b], (us[a], vs_[b]) if grain == 'u' else (vs_[b], us[a])))
                    if back: q.reverse()
                    fs.append(tuple(z[0] for z in q)); uv.append([z[1] for z in q])
            s.add(vs, fs, uv, True, tint if not back else None, off=False)
        side(False); m = (s.m, s.t)
        if t > 0:
            if inner: s.mat(*(inner if isinstance(inner, tuple) else (inner,)))
            side(True)
            if reveal: s.mat(reveal)
            else: s.m, s.t = m
            vs, fs, uv = [], [], []
            for i in range(len(us) - 1):
                for j in range(len(vs_) - 1):
                    if not solid(i, j): continue
                    for di, dj, a, b in ((0, -1, (i, j), (i + 1, j)), (1, 0, (i + 1, j), (i + 1, j + 1)), (0, 1, (i + 1, j + 1), (i, j + 1)), (-1, 0, (i, j + 1), (i, j))):
                        if solid(i + di, j + dj): continue
                        k = len(vs); pa, pb = [o + u * us[q[0]] + v * vs_[q[1]] for q in (a, b)]; vs += [pa, pb, pb - n * t, pa - n * t]; l = (pb - pa).length; fs.append((k + 3, k + 2, k + 1, k)); uv.append([(0, t), (l, t), (l, 0), (0, 0)])
            s.add(vs, fs, uv, True, tint)
        s.m, s.t = m; return s
    def grid(s, fn, nu, nv, two=False, wu=1., wv=1., keep=True, tint=None, thick=0):
        """Surface fn(a,b)->point, a,b in 0..1, normal d/da x d/db."""
        if s.level: nu = max(1, round(nu * (.6, .35)[s.level - 1])); nv = max(1, round(nv * (.6, .35)[s.level - 1]))
        P = [[V(fn(i / nu, j / nv)) for j in range(nv + 1)] for i in range(nu + 1)]; vs = [p for r in P for p in r]; fs, uv = [], []; w = nv + 1
        for i in range(nu):
            for j in range(nv): fs.append((i * w + j, (i + 1) * w + j, (i + 1) * w + j + 1, i * w + j + 1)); uv.append([(a / nu * wu, b / nv * wv) for a, b in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))])
        s.add(vs, fs, uv, True, tint)
        if two: s.add(vs, [f[::-1] for f in fs], [t[::-1] for t in uv], True, tint)
        return s
    def rivets(s, p0, p1, sp=.09, n=(0, 0, 1), r=.012, tint=None):
        if s.level: return s
        p0, p1 = V(p0), V(p1); k = max(1, round((p1 - p0).length / sp))
        for i in range(k + 1): s.rivet(p0.lerp(p1, i / k), n, r, tint)
        return s
    def rivet(s, p, n, r=.012, tint=None, k=5):
        if s.level: return s
        n = V(n).normalized(); a = n.orthogonal().normalized(); b = n.cross(a); p = V(p); v = [p + (a * math.cos(2 * pi * i / k) + b * math.sin(2 * pi * i / k)) * r - n * .001 for i in range(k)] + [p + n * r * .62]
        return s.add(v, [(i, (i + 1) % k, k) for i in range(k)], [[(0, 0), (.01, 0), (.01, .01)]] * k, True, tint)
    def ring(s, o, axis, R, k, r=.012, out=True, arc=(0, 2 * pi), ref=None):
        """Rivets round a cylinder (out) or on a flat disc (not out)."""
        if s.level: return s
        ax = V(axis).normalized(); a = V(ref) if ref else (X if abs(ax.x) < .9 else Y); a = (a - ax * a.dot(ax)).normalized(); b = ax.cross(a)
        for i in range(k): t = lerp(arc[0], arc[1], i / k); d = a * math.cos(t) + b * math.sin(t); s.rivet(V(o) + d * R, d if out else ax, r)
        return s
    def bolt(s, p, n, r=.02, h=.018): return s if s.level else s.cyl(p, V(p) + V(n).normalized() * h, r, seg=6)
    def text(s, txt, o, u, v, h, weight=.17, key='letter', wide=1., keep=0, align='c', gap=.24, tint=None):
        """Painted block lettering from our own stroke alphabet, cut as thin mesh 4 mm off the surface."""
        if s.level > keep: return s
        m = (s.m, s.t); s.mat(key, tint); u, v = V(u).normalized(), V(v).normalized(); n = u.cross(v); w = h * .62 * wide; tot = sum(ADV.get(c, 1.) for c in txt) * w + gap * h * (len(txt) - 1); x = -tot / 2 if align == 'c' else 0; o = V(o) + n * .004; W = weight * h
        for c in txt:
            cw = ADV.get(c, 1.) * w
            for st in FONT.get(c, ()):
                P = [V((x + W / 2 + p[0] * (cw - W), W / 2 + p[1] * (h - W), 0)) for p in st]; cl = (P[0] - P[-1]).length < 1e-6; P = P[:-1] if cl else P; k = len(P); vs = []
                for i, p in enumerate(P):
                    a = (P[i] - P[i - 1]).normalized() if i or cl else None; b = (P[(i + 1) % k] - P[i]).normalized() if i < k - 1 or cl else None
                    if a is None: d = V((-b.y, b.x, 0)); q = p - b * W / 2; e = d * W / 2
                    elif b is None: d = V((-a.y, a.x, 0)); q = p + a * W / 2; e = d * W / 2
                    else: na, nb = V((-a.y, a.x, 0)), V((-b.y, b.x, 0)); d = (na + nb).normalized(); q = p; e = d * min(W, W / 2 / max(.3, d.dot(na)))
                    vs += [q - e, q + e]
                fs = [(2 * i, 2 * ((i + 1) % k), 2 * ((i + 1) % k) + 1, 2 * i + 1) for i in range(k if cl else k - 1)]
                s.add([o + u * p.x + v * p.y for p in vs], fs, [[(0, 0)] * 4] * len(fs), True)
            x += cw + gap * h
        s.m, s.t = m; return s
_r = [(0, .2), (.22, 0), (.78, 0), (1, .2), (1, .8), (.78, 1), (.22, 1), (0, .8), (0, .2)]
FONT = {'A': [[(0, 0), (0, .75), (.25, 1), (.75, 1), (1, .75), (1, 0)], [(.1, .42), (.9, .42)]], 'B': [[(0, 0), (0, 1), (.75, 1), (1, .85), (1, .65), (.8, .52), (1, .38), (1, .16), (.75, 0), (0, 0)], [(.1, .52), (.7, .52)]], 'C': [[(1, .7), (1, .8), (.78, 1), (.22, 1), (0, .8), (0, .2), (.22, 0), (.78, 0), (1, .2), (1, .3)]],
 'D': [[(0, 0), (0, 1), (.72, 1), (1, .78), (1, .22), (.72, 0), (0, 0)]], 'E': [[(1, 1), (0, 1), (0, 0), (1, 0)], [(.1, .52), (.75, .52)]], 'F': [[(1, 1), (0, 1), (0, 0)], [(.1, .52), (.75, .52)]], 'G': [[(1, .75), (1, .8), (.78, 1), (.22, 1), (0, .8), (0, .2), (.22, 0), (.78, 0), (1, .2), (1, .48), (.6, .48)]], 'H': [[(0, 0), (0, 1)], [(1, 0), (1, 1)], [(.1, .52), (.9, .52)]],
 'I': [[(.5, 0), (.5, 1)]], 'J': [[(1, 1), (1, .2), (.78, 0), (.22, 0), (0, .2), (0, .3)]], 'K': [[(0, 0), (0, 1)], [(1, 1), (.12, .48), (1, 0)]], 'L': [[(0, 1), (0, 0), (1, 0)]], 'M': [[(0, 0), (0, 1), (.5, .4), (1, 1), (1, 0)]], 'N': [[(0, 0), (0, 1), (1, 0), (1, 1)]], 'O': [_r], 'P': [[(0, 0), (0, 1), (.78, 1), (1, .82), (1, .62), (.78, .45), (.1, .45)]], 'Q': [_r, [(.6, .3), (1, 0)]],
 'R': [[(0, 0), (0, 1), (.78, 1), (1, .82), (1, .64), (.78, .48), (.1, .48)], [(.55, .42), (1, 0)]], 'S': [[(1, .74), (1, .82), (.78, 1), (.22, 1), (0, .82), (0, .66), (.2, .54), (.8, .46), (1, .34), (1, .18), (.78, 0), (.22, 0), (0, .18), (0, .26)]], 'T': [[(0, 1), (1, 1)], [(.5, .9), (.5, 0)]], 'U': [[(0, 1), (0, .2), (.22, 0), (.78, 0), (1, .2), (1, 1)]], 'V': [[(0, 1), (.5, 0), (1, 1)]], 'W': [[(0, 1), (.25, 0), (.5, .65), (.75, 0), (1, 1)]],
 'X': [[(0, 0), (1, 1)], [(0, 1), (1, 0)]], 'Y': [[(0, 1), (.5, .48), (1, 1)], [(.5, .44), (.5, 0)]], 'Z': [[(0, 1), (1, 1), (0, 0), (1, 0)]], '&': [[(1, 0), (.15, .7), (.15, .88), (.3, 1), (.6, 1), (.72, .86), (.72, .72), (0, .32), (0, .15), (.2, 0), (.6, 0), (1, .4)]], '-': [[(.1, .5), (.9, .5)]], '.': [[(.5, 0), (.5, .02)]], "'": [[(.5, 1), (.5, .8)]],
 '0': [_r], '1': [[(.2, .8), (.55, 1), (.55, 0)]], '2': [[(0, .72), (0, .82), (.22, 1), (.78, 1), (1, .82), (1, .62), (0, .1), (0, 0), (1, 0)]], '3': [[(0, .8), (.22, 1), (.78, 1), (1, .84), (1, .66), (.8, .53), (1, .4), (1, .18), (.78, 0), (.22, 0), (0, .2)], [(.4, .53), (.76, .53)]], '4': [[(.75, 0), (.75, 1), (0, .3), (1, .3)]], '5': [[(1, 1), (.05, 1), (.05, .56), (.75, .6), (1, .42), (1, .2), (.78, 0), (.22, 0), (0, .18)]],
 '6': [[(1, .8), (.78, 1), (.22, 1), (0, .8), (0, .2), (.22, 0), (.78, 0), (1, .2), (1, .38), (.78, .55), (.1, .55)]], '7': [[(0, 1), (1, 1), (.4, 0)]], '8': [[(.22, .53), (0, .68), (0, .84), (.22, 1), (.78, 1), (1, .84), (1, .68), (.78, .53), (.22, .53), (0, .38), (0, .18), (.22, 0), (.78, 0), (1, .18), (1, .38), (.78, .53)]], '9': [[(0, .2), (.22, 0), (.78, 0), (1, .2), (1, .8), (.78, 1), (.22, 1), (0, .8), (0, .62), (.22, .45), (.9, .45)]]}
ADV = {'I': .35, '1': .7, '.': .3, "'": .3, ' ': .55, 'M': 1.25, 'W': 1.35, '-': .7, 'L': .88, 'J': .9, '&': 1.15}

# ------------------------------------------------------------------ assembly
def _dirs(n):
    out = []
    for i in range(n): u = (i + .5) / n; r = math.sqrt(u); t = i * 2.399963; out.append((r * math.cos(t), r * math.sin(t), math.sqrt(1 - u)))
    return out
DIRS = _dirs(18)
def realise(b, root):
    """Turns a Builder into mesh objects under an empty called root; nodes first merged into one mesh for LOD1 and LOD2."""
    objs = []; suf = f'_LOD{b.level}' if b.level else ''; nodes = {k: n for k, n in b.nodes.items() if n['f']}
    if b.level:
        allm = dict(o=V((0, 0, 0)), v=[], f=[], uv=[], m=[], c=[], sm=[], parent=None)
        for n in nodes.values(): k = len(allm['v']); allm['v'] += [v + n['o'] for v in n['v']]; allm['f'] += [tuple(i + k for i in f) for f in n['f']]; [allm[q].extend(n[q]) for q in ('uv', 'm', 'c', 'sm')]
        nodes = {b.name + suf: allm}
    wv, wf = [], []
    for n in nodes.values():
        k = len(wv); wv += [v + n['o'] for v in n['v']]; wf += [tuple(i + k for i in f) for f, m in zip(n['f'], n['m']) if m not in ('glass', 'window_lit', 'letter')]
    bvh = BVHTree.FromPolygons(wv, wf)
    for name, n in nodes.items():
        me = bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in n['v']], [], n['f']); ks = list(dict.fromkeys(n['m'])); [me.materials.append(mat(k)) for k in ks]; ix = {k: i for i, k in enumerate(ks)}
        me.polygons.foreach_set('material_index', [ix[k] for k in n['m']]); me.polygons.foreach_set('use_smooth', n['sm']); ul = me.uv_layers.new(name='UVMap'); ul.data.foreach_set('uv', [x for f in n['uv'] for p in f for x in p])
        me.update(); me.set_sharp_from_angle(angle=math.radians(38)); nrm = me.corner_normals; ca = me.color_attributes.new('Col', 'BYTE_COLOR', 'CORNER') if False else me.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER'); cache = {}; cols = []; o = n['o']
        for p, t, mk in zip(me.polygons, n['c'], n['m']):
            for li in p.loop_indices:
                vi = me.loops[li].vertex_index; N = nrm[li].vector; key = (vi, round(N.x, 1), round(N.y, 1), round(N.z, 1)); a = cache.get(key)
                if a is None:
                    if mk in ('glass', 'window_lit') or not b.ao: a = 1.
                    else:
                        P = me.vertices[vi].co + o; q = P.lerp(p.center + o, .06) + N * .012; A = N.orthogonal().normalized(); B = N.cross(A); hit = 0.
                        for dx, dy, dz in DIRS:
                            d = A * dx + B * dy + N * dz; r = bvh.ray_cast(q, d, b.ao); dist = r[3] if r[0] is not None else 9e9
                            if b.ground is not None and d.z < -1e-3: dist = min(dist, max(0, (q.z - b.ground) / -d.z))
                            if dist < b.ao: hit += 1 - .55 * dist / b.ao
                        a = 1 - hit / len(DIRS); a = b.aomin + (1 - b.aomin) * min(1, a * 1.12) ** 1.15
                    cache[key] = a
                cols += [t[0] * a, t[1] * a, t[2] * a, 1.]
        ca.data.foreach_set('color', cols); me.color_attributes.active_color = ca
        ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob); ob.location = o; objs.append((ob, n['parent']))
    if b.level: objs[0][0].parent = None; return [objs[0][0]]
    e = bpy.data.objects.new(root, None); bpy.context.collection.objects.link(e); by = {o.name: o for o, _ in objs}
    for o, p in objs:
        if p and p in by: o.parent = by[p]; o.location = o.location - b.nodes[p]['o']
        else: o.parent = e
    res = [e] + [o for o, _ in objs]
    for nm, p in b.empties: q = bpy.data.objects.new(nm, None); q.empty_display_size = .1; bpy.context.collection.objects.link(q); q.location = p; q.parent = e; res.append(q)
    return res
def cols(b):
    out = []
    for i, (c, z) in enumerate(b.cols):
        vs = [c + V((x * z.x / 2, y * z.y / 2, w * z.z / 2)) for x in (-1, 1) for y in (-1, 1) for w in (-1, 1)]; o = kit.mesh(f'col_{i}', vs, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], smooth=False); out.append(o)
    return out

def shrink(f):
    """Packs normals to int8 and vertex colours to uint8 (KHR_mesh_quantization, read natively by three.js)."""
    d = open(f, 'rb').read(); jl = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20 + jl]); bn = d[28 + jl:]; bv = j['bufferViews']; ac = j['accessors']; new = {}; kinds = {}
    for m in j['meshes']:
        for p in m['primitives']:
            for k, a in p['attributes'].items(): kinds[a] = k
    for i, a in enumerate(ac):
        k = kinds.get(i)
        if k not in ('NORMAL', 'COLOR_0'): continue
        v = bv[a['bufferView']]; o = v.get('byteOffset', 0) + a.get('byteOffset', 0); ct = {5126: '<f4', 5123: '<u2', 5121: 'u1'}[a['componentType']]; nc = {'VEC3': 3, 'VEC4': 4}[a['type']]
        x = np.frombuffer(bn, ct, a['count'] * nc, o).reshape(-1, nc).astype(float)
        if k == 'NORMAL' and ct == '<f4': q = np.zeros((len(x), 4), np.int8); q[:, :3] = np.round(np.clip(x, -1, 1) * 127); new[i] = (q.tobytes(), 5120, 'VEC3')
        if k == 'COLOR_0':
            x = x / {'<f4': 1, '<u2': 65535, 'u1': 255}[ct]; q = np.full((len(x), 4), 255, np.uint8); q[:, :3] = np.round(np.clip(x[:, :3], 0, 1) * 255); new[i] = (q.tobytes(), 5121, 'VEC4')
    out = bytearray(); nb = []; done = {}
    used = {a['bufferView']: i for i, a in enumerate(ac) if 'bufferView' in a}
    for i, v in enumerate(bv):
        ai = used.get(i); o = v.get('byteOffset', 0); data = bn[o:o + v['byteLength']]; w = dict(v)
        if ai in new: data, c, t = new[ai]; ac[ai].update(componentType=c, type=t, normalized=True, byteOffset=0); w['byteStride'] = 4; [ac[ai].pop(z, None) for z in ('min', 'max')]
        while len(out) % 4: out.append(0)
        w['byteOffset'] = len(out); w['byteLength'] = len(data); out += data; nb.append(w)
    while len(out) % 4: out.append(0)
    j['bufferViews'] = nb; j['buffers'][0]['byteLength'] = len(out); e = 'KHR_mesh_quantization'
    for k in ('extensionsUsed', 'extensionsRequired'): j[k] = sorted(set(j.get(k, []) + [e]))
    s = json.dumps(j, separators=(',', ':')).encode(); s += b' ' * (-len(s) % 4); open(f, 'wb').write(struct.pack('<III', 0x46546C67, 2, 28 + len(s) + len(out)) + struct.pack('<II', len(s), 0x4E4F534A) + s + struct.pack('<II', len(out), 0x004E4942) + bytes(out))

def shot(name, objs, views, samples=14, size=(900, 600), ground=0.):
    """views: (eye, look, lens). Vertex colours are multiplied in for the picture only."""
    s = bpy.context.scene; s.cycles.samples = samples; s.render.resolution_x, s.render.resolution_y = size; s.view_settings.view_transform = 'AgX'; links = []
    for m in bpy.data.materials:
        c = m.node_tree.nodes.get('COL') if m.node_tree else None
        if c and m.users:
            nt = m.node_tree; b = kit.principled(m); a = nt.nodes.new('ShaderNodeVertexColor'); a.layer_name = 'Col'; x = nt.nodes.new('ShaderNodeMix'); x.data_type = 'RGBA'; x.blend_type = 'MULTIPLY'; x.inputs[0].default_value = 1; nt.links.new(c.outputs[0], x.inputs[6]); nt.links.new(a.outputs[0], x.inputs[7]); nt.links.new(x.outputs[2], b.inputs['Base Color']); links.append((nt, a, x, c, b))
    vis = set(objs); hid = [o for o in s.objects if o.type == 'MESH' and o not in vis]
    for o in hid: o.hide_render = True
    made = []; sun = bpy.data.lights.new('sun', 'SUN'); sun.energy = 3.6; sun.angle = .02; sun.color = (1, .93, .82); so = bpy.data.objects.new('sun', sun); so.rotation_euler = (.85, .15, .75); s.collection.objects.link(so); made.append(so)
    w = s.world; w.use_nodes = True; bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.5, .62, .8, 1); bg.inputs[1].default_value = .75
    if ground is not None: made.append(kit.mesh('floor_', [(-200, -200, ground - .003), (200, -200, ground - .003), (200, 200, ground - .003), (-200, 200, ground - .003)], [(0, 1, 2, 3)], kit.material('floor_', (.3, .25, .18), .95)))
    cam = bpy.data.cameras.new('cam'); c = bpy.data.objects.new('cam', cam); s.collection.objects.link(c); s.camera = c; made.append(c)
    for i, (e, l, f) in enumerate(views):
        c.location = V(e); c.rotation_euler = (V(l) - V(e)).to_track_quat('-Z', 'Y').to_euler(); cam.lens = f; s.render.filepath = os.path.join(kit.ROOT, 'shots', 'blender', f'rail_{name}_{i}.png'); bpy.ops.render.render(write_still=True)
    for o in made: bpy.data.objects.remove(o)
    for o in hid: o.hide_render = False
    for nt, a, x, c, b in links: nt.links.new(c.outputs[0], b.inputs['Base Color']); nt.nodes.remove(a); nt.nodes.remove(x)

def make(name, fn, views=(), tags=(), notes='', levels=(0, 1, 2), ground=0., lodshot=False, ao=1.3, cull=None, q=82, **kw):
    kit.reset(); META.clear(); objs = []; counts = []; n0 = None; cs = []
    for lv in levels:
        a = dict(ao=ao, ground=ground, **kw)
        if cull: a['cull'] = cull
        b = Builder(name, lv, **a); fn(b); o = realise(b, name); objs.append(o); counts.append(kit.tris([x for x in o if x.type == 'MESH']))
        if lv == 0: cs = cols(b)
    if '--noexport' not in sys.argv:
        f = os.path.join(OUT, name + '.glb'); os.makedirs(OUT, exist_ok=True); kit.select([x for o in objs for x in o] + cs)
        bpy.ops.export_scene.gltf(filepath=f, export_format='GLB', use_selection=True, export_yup=True, export_animations=False, export_image_format='WEBP', export_image_quality=q, export_vertex_color='ACTIVE', export_all_vertex_colors=False, export_extras=False)
        shrink(f); pts = [x.matrix_world @ V(c) for x in objs[0] if x.type == 'MESH' for c in x.bound_box]; bpy.context.view_layer.update(); pts = [x.matrix_world @ V(c) for x in objs[0] if x.type == 'MESH' for c in x.bound_box]
        sz = [round(max(p[i] for p in pts) - min(p[i] for p in pts), 2) for i in range(3)]
        d = os.path.join(kit.ROOT, '.tmp', 'rail', 'cat'); os.makedirs(d, exist_ok=True); json.dump(dict(name=name, file=f'rail/{name}.glb', size=[sz[0], sz[2], sz[1]], tris=counts[0], lods=counts, tags=list(tags), notes=notes), open(os.path.join(d, name + '.json'), 'w'))
        print('EXPORTED', name, os.path.getsize(f) // 1024, 'KB', 'lods', counts, 'size', sz)
    if '--noshot' not in sys.argv:
        shot(name, objs[0], views, ground=ground)
        if lodshot and len(objs) > 1: shot(name + '_lod1', objs[1], views[:1], ground=ground); shot(name + '_lod2', objs[2], views[:1], ground=ground)
