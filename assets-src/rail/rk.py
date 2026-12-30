"""Rail-yard and structure kit for Nanite: real parts, metre-true UVs, shared 2K surfaces (materials.json) and masks in vertex colours
(R random per part, G cavity, B dust and grime, A edge wear: same meaning as the building kit).
Axes as docs/BLENDER.md: Z up, front -Y. Track runs along Y, axles along X. Rolling stock has its origin at the TOP OF RAIL."""
import bpy, math, os, sys, json, struct, random
import numpy as np
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
sys.path.insert(0, os.path.join(kit_root := os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'props'))
import kit, tex, stage, hashlib, time
V = Vector; pi = math.pi; OUT = os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'rail'); TEX = os.path.join(OUT, 'textures')
X, Y, Z = V((1, 0, 0)), V((0, 1, 0)), V((0, 0, 1))
def lerp(a, b, t): return a + (b - a) * t

# ------------------------------------------------------------------ materials
DEFS = {}                                      # key -> (maker, kwargs, normal strength)
SMALL = set('letter_black letter_red leather safe_black cream lino mahog mahog2 letter nickel brass rod rod2 bare railtop blackp rubber backhead cabgreen white redp yellowp'.split()); META = {}; KINDS = dict(boards='wood', timber='wood', shingle='wood', steel='metal', rusty='metal', bare='metal', corrugated='metal', concrete='stone', brick='stone', gravel='stone', cloth='cloth'); CHIP = dict(wood=(.36, .30, .23), metal=(.20, .135, .095), stone=(.5, .48, .45), cloth=(.5, .46, .38))
DUSTL = (.33, .25, .165)
def define(key, maker, strength=1., name=None, chip=None, grime=1., **kw): DEFS[key] = (maker, kw, strength, name or key, chip, grime)
def _tex(key):
    """Writes T_<key>_BC/N/ORM.jpg (normal is DirectX, green down) once per recipe."""
    maker, kw, st, *_ = DEFS[key]; os.makedirs(TEX, exist_ok=True); kw = dict(kw); kw['n'] = 1024 if maker is tex.cloth or key in SMALL else 2048; h0 = hashlib.md5(f'{maker.__name__}{sorted(kw.items())}{st}v4'.encode()).hexdigest(); jf = os.path.join(kit.ROOT, '.tmp', 'rail', key + '.json'); fs = [os.path.join(TEX, f'T_{key}_{x}.jpg') for x in ('BC', 'ORM', 'N')]
    if os.path.exists(jf) and all(map(os.path.exists, fs)):
        d = json.load(open(jf))
        if d['h'] == h0: return fs, d['S'], d['k'], d['avg']
    from PIL import Image
    c, r, m, h, S, k = maker(**kw); n = c.shape[0]; gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * n / S / 2 * st; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * n / S / 2 * st
    N = np.dstack([-gx, gy, np.ones_like(gx)]); N /= np.linalg.norm(N, axis=2, keepdims=True); ones = np.ones((n, n)); lo = (h - h.min()) / (np.ptp(h) + 1e-9)
    for f, a in zip(fs, (c, np.dstack([np.clip(.55 + lo, 0, 1), np.clip(r, .04, 1) * ones, np.clip(m, 0, 1) * ones]), N * .5 + .5)): Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)[::-1]).save(f, quality=90 if f.endswith('_N.jpg') else 87, subsampling=0 if f.endswith('_N.jpg') else 2)
    d = dict(h=h0, S=S, k=k, avg=[*[float(x) for x in (np.clip(c, 0, 1) ** 2.2).mean((0, 1))], float(np.mean(r)), float(np.mean(m))]); os.makedirs(os.path.dirname(jf), exist_ok=True); json.dump(d, open(jf, 'w')); return fs, S, k, d['avg']
def mat(key):
    if key in bpy.data.materials: return bpy.data.materials[key]
    base, _, tint = key.partition('__'); tint = tuple(int(tint[i:i + 2], 16) / 255 for i in (0, 2, 4)) if tint else None
    if base not in DEFS: raise KeyError(base)
    maker, kw, st, name, chip, grime = DEFS[base]
    if maker == 'const':
        m = kit.material(name, **{a: b for a, b in kw.items() if a not in ('alpha', 'emit')}); META[key] = (1, 1); b = kit.principled(m)
        if 'alpha' in kw: b.inputs['Alpha'].default_value = kw['alpha']; m.surface_render_method = 'BLENDED'
        if 'emit' in kw: b.inputs['Emission Color'].default_value = (*kw['emit'][:3], 1); b.inputs['Emission Strength'].default_value = kw['emit'][3]
        return m
    fs, S, k, avg = _tex(base); META[key] = (S, k); m = kit.material(key); kd = KINDS[maker.__name__]; chip = chip or CHIP[kd]; tl = tint or (1, 1, 1)
    m['avg'] = [a * t for a, t in zip(avg[:3], tl)] + avg[3:]; m['entry'] = json.dumps({'base_color': f'textures/T_{base}_BC.jpg', 'normal': f'textures/T_{base}_N.jpg', 'orm': f'textures/T_{base}_ORM.jpg', 'size_m': [S, S], 'kind': kd, 'tint': list(tl), 'chip': list(chip), 'grime': grime})
    return graph(m, fs, tint, chip, grime)
def graph(m, fs, tint, chip, grime, layer='Col'):
    """The master material: the same steps as _formula in materials.json."""
    nt = m.node_tree; b = kit.principled(m); L = nt.links
    def n(t, *i, **q):
        x = nt.nodes.new('ShaderNode' + t); [setattr(x, a, c) for a, c in q.items()]
        for j, v in enumerate(i):
            if v is None: continue
            if isinstance(v, bpy.types.NodeSocket): L.new(v, x.inputs[j])
            else: x.inputs[j].default_value = v
        return x
    def ma(op, *i, c=False): return n('Math', *i, operation=op, use_clamp=c).outputs[0]
    def mx(f, p, q, bt='MIX'): x = n('Mix', data_type='RGBA', blend_type=bt); I = {i.identifier: i for i in x.inputs}; [(L.new(v, I[k]) if isinstance(v, bpy.types.NodeSocket) else setattr(I[k], 'default_value', v)) for k, v in (('Factor_Float', f), ('A_Color', p), ('B_Color', q))]; return next(o for o in x.outputs if o.identifier == 'Result_Color')
    def smo(v, lo, hi, a=0., c=1.): return n('MapRange', v, lo, hi, a, c, interpolation_type='SMOOTHSTEP').outputs[0]
    def noi(sc, d, scale=(1, 1, 1)): x = n('TexNoise', n('VectorMath', n('NewGeometry').outputs['Position'], scale, operation='MULTIPLY').outputs[0]); x.inputs['Scale'].default_value = sc; x.inputs['Detail'].default_value = d; return x.outputs[0]
    def im(f, cs): x = n('TexImage'); x.image = bpy.data.images.load(f, check_existing=True); x.image.colorspace_settings.name = cs; return x.outputs[0]
    grey = lambda v: n('CombineColor', v, v, v).outputs[0]
    vc = n('VertexColor', layer_name=layer); sp = n('SeparateColor', vc.outputs[0]).outputs; rnd, cav, gr = sp[0], sp[1], sp[2]; ew = vc.outputs[1]; c = im(fs[0], 'sRGB'); o = n('SeparateColor', im(fs[1], 'Non-Color')).outputs
    if tint: c = mx(1., c, (*tint, 1), 'MULTIPLY')
    big = noi(.8, 5.); streak = noi(1.4, 5., (4., 4., .28)); fine = noi(9., 5.); var = ma('MULTIPLY', ma('ADD', .84, ma('MULTIPLY', .32, rnd)), smo(big, .3, .7, .82, 1.1)); c = mx(1., c, grey(var), 'MULTIPLY')
    wm = ma('MULTIPLY', ew, smo(fine, .40, .58)); c = mx(ma('MULTIPLY', wm, .6), c, (*chip, 1)); stk = ma('MULTIPLY', smo(streak, .52, .74), .55 * grime, ); c = mx(stk, c, mx(1., c, (.40, .30, .21, 1), 'MULTIPLY'))
    c = mx(1., c, grey(smo(cav, 0., 1., .30, 1.)), 'MULTIPLY'); d = ma('MULTIPLY', ma('MULTIPLY', gr, smo(ma('ADD', ma('MULTIPLY', big, .5), ma('MULTIPLY', fine, .5)), .34, .62, .25, 1.)), .85 * grime, c=True); c = mx(d, c, (*DUSTL, 1)); L.new(c, b.inputs['Base Color'])
    ro = ma('ADD', ma('MULTIPLY', o[1], ma('SUBTRACT', 1., d)), ma('MULTIPLY', d, .95)); L.new(ro, b.inputs['Roughness']); L.new(ma('MULTIPLY', o[2], ma('SUBTRACT', 1., d)), b.inputs['Metallic'])
    q = n('SeparateColor', im(fs[2], 'Non-Color')).outputs; nm = n('NormalMap'); L.new(n('CombineColor', q[0], ma('SUBTRACT', 1., q[1]), q[2]).outputs[0], nm.inputs['Color']); L.new(nm.outputs[0], b.inputs['Normal']); return m
define('glass', 'const', color=(.09, .11, .1), rough=.12, alpha=.42)
define('window_lit', 'const', color=(.12, .13, .11), rough=.15, alpha=.5)
define('letter', tex.steel, color=(.80, .76, .66), rust=.10, dust=.5, rough=.7, seed=77, S=1.3, n=1024)
define('letter_black', tex.steel, color=(.11, .105, .10), rust=0, dust=.45, rough=.7, seed=78, S=1.3)
define('letter_red', tex.steel, color=(.46, .12, .09), rust=0, dust=.4, rough=.7, seed=79, S=1.3)
define('lamp', 'const', color=(.9, .85, .7), rough=.2, emit=(1, .82, .5, 1.5), name='light_head')
define('lamp_red', 'const', color=(.5, .02, .01), rough=.2, emit=(1, .05, .02, .8), name='light_tail')
define('lamp_green', 'const', color=(.02, .35, .12), rough=.2, emit=(.05, .9, .35, .6), name='light_green')

# ------------------------------------------------------------------ builder
class Builder:
    def __init__(s, name, level=0, seed=1, cull=((0, 0), (.24, .035), (.95, .11)), ao=1.3, aomin=.32, ground=0.):
        s.name, s.level, s.cullv, s.ao, s.aomin, s.ground = name, level, cull[level], ao, aomin, ground
        s.target = 300000; s.mud = 1.2; s.nodes = {}; s.cur = None; s.M = Matrix(); s.stack = []; s.m = None; s.t = (1, 1, 1); s.dust = .8; s.r = random.Random(seed); s.var = .07; s.empties = []; s.cols = []; s.node('body')
    def node(s, name, origin=(0, 0, 0), parent=None):
        if name not in s.nodes: s.nodes[name] = dict(o=V(origin), v=[], f=[], uv=[], m=[], c=[], sm=[], parent=parent)
        s.cur = s.nodes[name]; return s
    def mat(s, key, tint=None):
        if tint and tint != (1, 1, 1) and DEFS[key][0] != 'const': key = key + '__' + ''.join('%02x' % int(max(0, min(1, x)) * 255) for x in tint)
        s.m = key; mat(key); s.t = (1, 1, 1); return s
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
        t = s.r.random(); mk = s.m
        if tint and tint != (1, 1, 1): s.mat(s.m.partition('__')[0], tint); mk, s.m = s.m, mk
        for f, uv in zip(fs, uvs):
            f = [i + b for i in f]; uv = [(u / S + ou, w / S + ov) for u, w in uv]
            if flip: f.reverse(); uv.reverse()
            n['f'].append(tuple(f)); n['uv'].append(uv); n['m'].append(mk); n['c'].append(t); n['sm'].append(smooth)
        return s
    # -- primitives
    def box(s, c, size, ch=None, grain=None, grid=True, keep=None, rot=None, tint=None, faces='xXyYzZ'):
        sx, sy, sz = size
        if s.skip(size, keep): return s
        if rot is not None: s.push(Matrix.Translation(c) @ (rot if isinstance(rot, Matrix) else Matrix.Rotation(rot, 4, 'Z'))); c = (0, 0, 0)
        g = grain if grain is not None else max(range(3), key=lambda i: size[i]); mn = min(size); cx = V(c); h = [sx / 2, sy / 2, sz / 2]
        if ch is None: ch = min(.012, mn * .12) if mn >= .012 and faces == 'xXyYzZ' else 0
        big = sorted(size)[1] > .7 and sorted(size)[2] > 2.4 and s.level == 0 and grid
        if s.level: ch = 0
        ch = min(ch, mn * .3)
        if ch: big = False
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
        e = min(.010, min(a, b) * .22); bx = [(-a + e, -b), (a - e, -b), (a, -b + e), (a, b - e), (a - e, b), (-a + e, b), (-a, b - e), (-a, -b + e)]
        p = dict(box=bx, I=[(-a, -b), (a, -b), (a, -b + t), (t / 2, -b + t), (t / 2, b - t), (a, b - t), (a, b), (-a, b), (-a, b - t), (-t / 2, b - t), (-t / 2, -b + t), (-a, -b + t)],
            C=[(-a, -b), (a, -b), (a, -b + t), (-a + t, -b + t), (-a + t, b - t), (a, b - t), (a, b), (-a, b)], L=[(-a, -b), (a, -b), (a, -b + t), (-a + t, -b + t), (-a + t, b), (-a, b)], T=[(-a, b - t), (-t / 2, b - t), (-t / 2, -b), (t / 2, -b), (t / 2, b - t), (a, b - t), (a, b), (-a, b)])[kind]
        return s.sweep(p, p0, p1, up, keep, tint=tint)
    def segs(s, r, seg=None):
        q = seg if seg and seg <= 6 else max(int((seg or 0) * 2.2), 12, min(96, int(14 + r * 90))); return q if s.level == 0 else max(5, int(q * .55)) if s.level == 1 else max(4, int(q * .3)) if r < .4 else max(8, int(q * .38))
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
    def tube(s, pts, r, seg=None, keep=None, tint=None, caps=True, curve=True):
        pts = [V(p) for p in pts]; L = sum((pts[i + 1] - pts[i]).length for i in range(len(pts) - 1))
        if s.skip((L, 2 * r, 2 * r), keep): return s
        if s.level and len(pts) > 5: pts = pts[::2] + ([pts[-1]] if len(pts) % 2 == 0 else [])
        pts = [V(p) for p in smooth(pts)] if len(pts) > 3 and curve else pts; n = max(8, min(s.segs(r, seg), 16)); vs = []; T = [(pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized() for i in range(len(pts))]; a = T[0].orthogonal().normalized(); w = [0]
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
    def rivet(s, p, n, r=.012, tint=None, k=8):
        if s.level: return s
        n = V(n).normalized(); a = n.orthogonal().normalized(); b = n.cross(a); p = V(p); v = [p + (a * math.cos(2 * pi * i / k) + b * math.sin(2 * pi * i / k)) * r * q + n * (r * h - .001) for q, h in ((1, 0), (.86, .42), (.5, .68)) for i in range(k)] + [p + n * r * .76]
        f = [(j * k + i, j * k + (i + 1) % k, (j + 1) * k + (i + 1) % k, (j + 1) * k + i) for j in range(2) for i in range(k)] + [(2 * k + i, 2 * k + (i + 1) % k, 3 * k) for i in range(k)]
        return s.add(v, f, [[(.0, 0), (.004, 0), (.004, .004), (0, .004)][:len(q)] for q in f], True, tint)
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
        key = {'blackp': 'letter_black', 'redp': 'letter_red'}.get(key, key); m = (s.m, s.t); s.mat(key, tint); u, v = V(u).normalized(), V(v).normalized(); n = u.cross(v); w = h * .62 * wide; tot = sum(ADV.get(c, 1.) for c in txt) * w + gap * h * (len(txt) - 1); x = -tot / 2 if align == 'c' else 0; o = V(o) + n * .004; W = weight * h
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
def _none(f):
    def w(*a, **k): f(*a, **k)            # primitives return None, so 'a or b' and lists run every part
    return w
for _n in 'box sweep beam lathe cyl tube prism wall grid rivets rivet ring bolt text'.split(): setattr(Builder, _n, _none(getattr(Builder, _n)))
_r = [(0, .2), (.22, 0), (.78, 0), (1, .2), (1, .8), (.78, 1), (.22, 1), (0, .8), (0, .2)]
FONT = {'A': [[(0, 0), (0, .75), (.25, 1), (.75, 1), (1, .75), (1, 0)], [(.1, .42), (.9, .42)]], 'B': [[(0, 0), (0, 1), (.75, 1), (1, .85), (1, .65), (.8, .52), (1, .38), (1, .16), (.75, 0), (0, 0)], [(.1, .52), (.7, .52)]], 'C': [[(1, .7), (1, .8), (.78, 1), (.22, 1), (0, .8), (0, .2), (.22, 0), (.78, 0), (1, .2), (1, .3)]],
 'D': [[(0, 0), (0, 1), (.72, 1), (1, .78), (1, .22), (.72, 0), (0, 0)]], 'E': [[(1, 1), (0, 1), (0, 0), (1, 0)], [(.1, .52), (.75, .52)]], 'F': [[(1, 1), (0, 1), (0, 0)], [(.1, .52), (.75, .52)]], 'G': [[(1, .75), (1, .8), (.78, 1), (.22, 1), (0, .8), (0, .2), (.22, 0), (.78, 0), (1, .2), (1, .48), (.6, .48)]], 'H': [[(0, 0), (0, 1)], [(1, 0), (1, 1)], [(.1, .52), (.9, .52)]],
 'I': [[(.5, 0), (.5, 1)]], 'J': [[(1, 1), (1, .2), (.78, 0), (.22, 0), (0, .2), (0, .3)]], 'K': [[(0, 0), (0, 1)], [(1, 1), (.12, .48), (1, 0)]], 'L': [[(0, 1), (0, 0), (1, 0)]], 'M': [[(0, 0), (0, 1), (.5, .4), (1, 1), (1, 0)]], 'N': [[(0, 0), (0, 1), (1, 0), (1, 1)]], 'O': [_r], 'P': [[(0, 0), (0, 1), (.78, 1), (1, .82), (1, .62), (.78, .45), (.1, .45)]], 'Q': [_r, [(.6, .3), (1, 0)]],
 'R': [[(0, 0), (0, 1), (.78, 1), (1, .82), (1, .64), (.78, .48), (.1, .48)], [(.55, .42), (1, 0)]], 'S': [[(1, .74), (1, .82), (.78, 1), (.22, 1), (0, .82), (0, .66), (.2, .54), (.8, .46), (1, .34), (1, .18), (.78, 0), (.22, 0), (0, .18), (0, .26)]], 'T': [[(0, 1), (1, 1)], [(.5, .9), (.5, 0)]], 'U': [[(0, 1), (0, .2), (.22, 0), (.78, 0), (1, .2), (1, 1)]], 'V': [[(0, 1), (.5, 0), (1, 1)]], 'W': [[(0, 1), (.25, 0), (.5, .65), (.75, 0), (1, 1)]],
 'X': [[(0, 0), (1, 1)], [(0, 1), (1, 0)]], 'Y': [[(0, 1), (.5, .48), (1, 1)], [(.5, .44), (.5, 0)]], 'Z': [[(0, 1), (1, 1), (0, 0), (1, 0)]], '&': [[(1, 0), (.15, .7), (.15, .88), (.3, 1), (.6, 1), (.72, .86), (.72, .72), (0, .32), (0, .15), (.2, 0), (.6, 0), (1, .4)]], '-': [[(.1, .5), (.9, .5)]], '.': [[(.5, 0), (.5, .02)]], "'": [[(.5, 1), (.5, .8)]],
 '0': [_r], '1': [[(.2, .8), (.55, 1), (.55, 0)]], '2': [[(0, .72), (0, .82), (.22, 1), (.78, 1), (1, .82), (1, .62), (0, .1), (0, 0), (1, 0)]], '3': [[(0, .8), (.22, 1), (.78, 1), (1, .84), (1, .66), (.8, .53), (1, .4), (1, .18), (.78, 0), (.22, 0), (0, .2)], [(.4, .53), (.76, .53)]], '4': [[(.75, 0), (.75, 1), (0, .3), (1, .3)]], '5': [[(1, 1), (.05, 1), (.05, .56), (.75, .6), (1, .42), (1, .2), (.78, 0), (.22, 0), (0, .18)]],
 '6': [[(.92, .90), (.74, 1), (.22, 1), (0, .8), (0, .2), (.22, 0), (.78, 0), (1, .2), (1, .38), (.78, .55), (.1, .55)]], '7': [[(0, 1), (1, 1), (.4, 0)]], '8': [[(.22, .53), (0, .68), (0, .84), (.22, 1), (.78, 1), (1, .84), (1, .68), (.78, .53), (.22, .53), (0, .38), (0, .18), (.22, 0), (.78, 0), (1, .18), (1, .38), (.78, .53)]], '9': [[(.08, .10), (.26, 0), (.78, 0), (1, .2), (1, .8), (.78, 1), (.22, 1), (0, .8), (0, .62), (.22, .45), (.9, .45)]]}
ADV = {'I': .35, '1': .7, '.': .3, "'": .3, ' ': .55, 'M': 1.25, 'W': 1.35, '-': .7, 'L': .88, 'J': .9, '&': 1.15}

# ------------------------------------------------------------------ assembly
def _dirs(n):
    out = []
    for i in range(n): u = (i + .5) / n; r = math.sqrt(u); t = i * 2.399963; out.append((r * math.cos(t), r * math.sin(t), math.sqrt(1 - u)))
    return out
DIRS = _dirs(18)
def smooth(P, k=4):
    P = [V(p) for p in P]; n = len(P); out = [P[0]]
    for i in range(n - 1):
        a, b = P[i], P[i + 1]; L = (b - a).length
        if L < 1e-6: continue
        ta = (b - P[i - 1]).normalized() * L if i else b - a; tb = (P[i + 2] - a).normalized() * L if i + 2 < n else b - a
        for j in range(1, k + 1): t = j / k; t2, t3 = t * t, t ** 3; out.append(a * (2 * t3 - 3 * t2 + 1) + ta * (t3 - 2 * t2 + t) + b * (3 * t2 - 2 * t3) + tb * (t3 - t2))
    return out
def masks(objs, b, samples=12):
    """Cavity, dust and edge wear computed by Cycles straight into vertex colours."""
    import bmesh
    if '--draft' in sys.argv:
        for o in objs:
            me = o.data; r = np.empty(len(me.polygons), 'f4'); me.attributes['rnd'].data.foreach_get('value', r); lt = np.empty(len(me.polygons), 'i4'); me.polygons.foreach_get('loop_total', lt); q = np.zeros((len(me.loops), 4), 'f4'); q[:, 0] = np.repeat(r, lt); q[:, 1] = 1; q[:, 2] = .15; ca = me.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER'); ca.data.foreach_set('color', q.ravel())
        return
    m = bpy.data.materials.new('mask_'); m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); L = nt.links
    def n(t, *i, **q):
        x = nt.nodes.new('ShaderNode' + t); [setattr(x, a, c) for a, c in q.items()]
        for j, v in enumerate(i):
            if isinstance(v, bpy.types.NodeSocket): L.new(v, x.inputs[j])
            elif v is not None: x.inputs[j].default_value = v
        return x
    ma = lambda op, *i, c=False: n('Math', *i, operation=op, use_clamp=c).outputs[0]; ss = lambda v, lo, hi, a=0., c=1.: n('MapRange', v, lo, hi, a, c, interpolation_type='SMOOTHSTEP').outputs[0]
    g = n('NewGeometry'); ao = n('AmbientOcclusion', samples=6); ao.inputs['Distance'].default_value = b.ao; a2 = n('AmbientOcclusion', samples=6); a2.inputs['Distance'].default_value = .22; P = n('SeparateXYZ', g.outputs['Position']).outputs; N = n('SeparateXYZ', g.outputs['Normal']).outputs
    noi = n('TexNoise', g.outputs['Position']); noi.inputs['Scale'].default_value = 1.6; noi.inputs['Detail'].default_value = 6; low = ss(ma('ADD', P[2], ma('MULTIPLY', noi.outputs[0], b.mud * .9)), b.ground + b.mud * .25, b.ground + b.mud * 1.5, 1., 0.); up = ss(N[2], .4, .95)
    dust = ma('MULTIPLY', b.dust, ma('ADD', ma('ADD', ma('MULTIPLY', low, .75), ma('MULTIPLY', up, .55)), ma('MULTIPLY', ss(a2.outputs['AO'], .2, .8, 1., 0.), .3)), c=True); cav = ma('MULTIPLY', ss(ao.outputs['AO'], .02, .95, 0., 1.), ss(a2.outputs['AO'], 0., .75, .35, 1.)); ed = ss(g.outputs['Pointiness'], .53, .62)
    em = n('Emission', n('CombineColor', cav, dust, ed).outputs[0]); L.new(em.outputs[0], n('OutputMaterial').inputs[0]); sc = bpy.context.scene; fl = []
    if b.ground is not None: fl = [kit.mesh('gnd_', [(-60, -60, b.ground), (60, -60, b.ground), (60, 60, b.ground), (-60, 60, b.ground)], [(0, 1, 2, 3)])]
    area = sum(p.area for o in objs for p in o.data.polygons); Lm = max(.02, math.sqrt(area * 2 / b.target) * 1.3)
    for o in objs:
        bm = bmesh.new(); bm.from_mesh(o.data)
        for _ in range(9):
            es = [e for e in bm.edges if e.calc_length() > Lm]
            if not es or len(bm.faces) > b.target * 1.5: break
            bmesh.ops.triangulate(bm, faces=list({f for e in es for f in e.link_faces if len(f.verts) > 4})); es = [e for e in bm.edges if e.calc_length() > Lm]; bmesh.ops.subdivide_edges(bm, edges=es, cuts=1, use_grid_fill=True)
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4]); bm.to_mesh(o.data); bm.free(); me = o.data; ca = me.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER'); me.color_attributes.active_color = ca; me.color_attributes.render_color_index = 0
        keep = [s.material for s in o.material_slots]; [setattr(s, 'material', m) for s in o.material_slots]; kit.select([o]); sc.cycles.samples = samples; sc.render.bake.target = 'VERTEX_COLORS'; bpy.ops.object.bake(type='EMIT'); [setattr(s, 'material', k) for s, k in zip(o.material_slots, keep)]
        me = o.data; q = np.empty(len(me.loops) * 4, 'f4'); me.color_attributes['Col'].data.foreach_get('color', q); q = q.reshape(-1, 4); r = np.empty(len(me.polygons), 'f4'); me.attributes['rnd'].data.foreach_get('value', r); lt = np.empty(len(me.polygons), 'i4'); me.polygons.foreach_get('loop_total', lt); vi = np.empty(len(me.loops), 'i4'); me.loops.foreach_get('vertex_index', vi); cn = np.maximum(1, np.bincount(vi, minlength=len(me.vertices))); q = np.stack([np.round(np.bincount(vi, q[:, k], len(me.vertices)) / cn * 63)[vi] / 63 for k in range(3)], 1); q = np.stack([np.repeat(r, lt), q[:, 0], q[:, 1], q[:, 2]], 1); me.color_attributes['Col'].data.foreach_set('color', np.clip(q, 0, 1).astype('f4').ravel()); me.attributes.remove(me.attributes['rnd'])
    for o in fl: bpy.data.objects.remove(o)
    sc.render.bake.target = 'IMAGE_TEXTURES'; bpy.data.materials.remove(m)
def realise(b, root):
    """Turns a Builder into mesh objects under an empty called root."""
    objs = []; nodes = {k: n for k, n in b.nodes.items() if n['f']}
    for name, n in nodes.items():
        me = bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in n['v']], [], n['f']); ks = list(dict.fromkeys(n['m'])); [me.materials.append(mat(k)) for k in ks]; ix = {k: i for i, k in enumerate(ks)}
        me.polygons.foreach_set('material_index', [ix[k] for k in n['m']]); me.polygons.foreach_set('use_smooth', n['sm']); ul = me.uv_layers.new(name='UVMap'); ul.data.foreach_set('uv', [x for f in n['uv'] for p in f for x in p]); me.attributes.new('rnd', 'FLOAT', 'FACE').data.foreach_set('value', n['c'])
        me.update(); me.set_sharp_from_angle(angle=math.radians(38)); ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob); ob.location = n['o']; objs.append((ob, n['parent']))
    masks([o for o, _ in objs], b)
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

def make(name, fn, views=(), tags=(), notes='', ground=0., ao=1.3, target=160000, dust=.8, mud=1.2, area='rail', ctx=None, **kw):
    """Builds, bakes masks, renders, exports SourceArt/<area>/<name>.glb without images; surfaces are in SourceArt/rail/materials.json."""
    kit.reset(); META.clear(); t0 = time.time(); b = Builder(name, 0, ao=ao, ground=ground, **kw); b.target, b.dust, b.mud = target, dust, mud; fn(b); objs = realise(b, name); ms = [o for o in objs if o.type == 'MESH']; bpy.context.view_layer.update()
    nt = kit.tris(ms); pts = [x.matrix_world @ V(c) for x in ms for c in x.bound_box]; sz = [round(max(p[i] for p in pts) - min(p[i] for p in pts), 2) for i in range(3)]
    print('BUILT', name, nt, sz, f'{time.time() - t0:.0f}s', flush=True)
    if '--noshot' not in sys.argv:
        v = [views[int(a[7:])] for a in sys.argv if a.startswith('--view=')] or views; stage.shoot('rail_' + name, ms, v or None, z0=ground, samples=int(next((a[10:] for a in sys.argv if a.startswith('--samples=')), 24)))
    if '--noexport' not in sys.argv and '--draft' not in sys.argv:
        cs = cols(b); [setattr(c, 'name', f'UCX_body_{i + 1:02d}') for i, c in enumerate(cs)]; mats = {}
        for m in {m for o in ms for m in o.data.materials}:
            p = kit.principled(m); a = m.get('avg')
            if a:
                mats[m.name] = json.loads(m['entry'])
                for k in ('Base Color', 'Roughness', 'Metallic', 'Normal'): [m.node_tree.links.remove(l) for l in list(p.inputs[k].links)]
                p.inputs['Base Color'].default_value = (*a[:3], 1); p.inputs['Roughness'].default_value = min(1, a[3]); p.inputs['Metallic'].default_value = a[4]
        f = os.path.join(os.path.dirname(OUT), area, name + '.glb'); os.makedirs(os.path.dirname(f), exist_ok=True); kit.select(objs + cs); import io, contextlib
        with contextlib.redirect_stdout(io.StringIO()): bpy.ops.export_scene.gltf(filepath=f, export_format='GLB', use_selection=True, export_apply=True, export_yup=True, export_animations=False, export_image_format='NONE', export_vertex_color='ACTIVE', export_all_vertex_colors=False, export_extras=False)
        import fcntl; mf = os.path.join(OUT, 'materials.json'); cf = os.path.join(os.path.dirname(OUT), area, 'catalog.json')
        with open(os.path.join(kit.ROOT, '.tmp', 'rail.lock'), 'w') as lk:
            fcntl.flock(lk, fcntl.LOCK_EX); d = json.load(open(mf)) if os.path.exists(mf) else {'_about': 'Slots used by SourceArt/rail and by props flagged surfaces=rail. UVs are already in tiles. Normals DirectX.', '_formula': FORMULA}; d['_formula'] = FORMULA; d.update(mats); json.dump(d, open(mf, 'w'), indent=1)
            c = json.load(open(cf)) if os.path.exists(cf) else []; c = [x for x in c if x['name'] != name] + [dict(name=name, file=f'{area}/{name}.glb', size=sz, tris=nt, tags=list(tags), sockets=[o.name for o in objs if o.type == 'EMPTY'][1:], notes=notes, nodes=[o.name for o in ms], materials=sorted({m.name for o in ms for m in o.data.materials}), surfaces='rail/materials.json', build=f'tools/blender.sh assets-src/rail/build.py {name}', collision=len(cs))]; c.sort(key=lambda x: x['name']); open(cf, 'w').write('[\n' + ',\n'.join(json.dumps(x) for x in c) + '\n]\n')
        print('EXPORTED', name, os.path.getsize(f) // 1024, 'KB', f'{time.time() - t0:.0f}s', flush=True)
FORMULA = 'Vertex colour: R random per part, G cavity (1 open), B dust, A edge wear. big/fine/streak = world-space noise 0..1. c = BC*tint*(.84+.32R)*lerp(.82,1.1,big); c = lerp(c, chip, .6*A*smoothstep(.40,.58,fine)); c = lerp(c, c*(.40,.30,.21), .55*grime*smoothstep(.52,.74,streak)); c *= lerp(.30,1,G); d = .85*grime*B*lerp(.25,1,smoothstep(.34,.62,(big+fine)/2)); c = lerp(c, (.33,.25,.165) linear, d); roughness = lerp(ORM.g,.95,d); metallic = ORM.b*(1-d).'
