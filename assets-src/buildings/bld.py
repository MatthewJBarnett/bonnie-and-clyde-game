"""Building kit for Blender: parts are emitted as faces with their own normals, UVs in metres and paint tints, then baked and exported
with three detail levels. Local frame while modelling a wall: x along it, y INTO the building, z up, outside at y = 0."""
import bpy, math, os, json, struct, random, zlib, contextlib
import numpy as np
from mathutils import Matrix, Vector as V
import kit
HERE = os.path.dirname(os.path.abspath(__file__)); TEX = os.path.join(kit.ROOT, 'public/assets/buildings/tex'); DEC = json.load(open(HERE + '/decals.json'))
TILE = dict(stone=1., paint=1., metal=1., canvas=1.)              # all others repeat every 2 m
GRAIN = {'paint', 'boards_h'}; INSIDE = {'plaster', 'floor', 'checker'}
WHITE = (1, 1, 1)
def lin(h):
    if not isinstance(h, str): return h
    return tuple((lambda c: c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4)(int(h.lstrip('#')[i:i + 2], 16) / 255) for i in (0, 2, 4))
def _img(f, data=False):
    n = os.path.basename(f); im = bpy.data.images.get(n) or bpy.data.images.load(f)
    if data: im.colorspace_settings.name = 'Non-Color'
    return im
def matdef(n):
    """glTF side of each material; image paths are relative to public/assets."""
    t = 'buildings/tex/'
    if n == 'glass': return dict(name=n, alphaMode='BLEND', doubleSided=True, pbrMetallicRoughness=dict(baseColorFactor=[.30, .36, .34, .30], metallicFactor=0, roughnessFactor=.06))
    if n == 'window_lit': return dict(name=n, _c=t + 'window_lit_c.webp', _e=t + 'window_lit_e.webp', emissiveFactor=[1, .82, .55], extensions={'KHR_materials_emissive_strength': {'emissiveStrength': 0}}, pbrMetallicRoughness=dict(metallicFactor=0, roughnessFactor=.12))
    if n == 'bulb': return dict(name=n, emissiveFactor=[1, .72, .38], extensions={'KHR_materials_emissive_strength': {'emissiveStrength': .6}}, pbrMetallicRoughness=dict(baseColorFactor=[1, .86, .62, 1], metallicFactor=0, roughnessFactor=.3))
    if n == 'decals': return dict(name=n, _c=t + 'decals.webp', alphaMode='BLEND', pbrMetallicRoughness=dict(metallicFactor=0, roughnessFactor=.8))
    if n.startswith('sign_'): return dict(name=n, _c=f'{t}{n}.webp', pbrMetallicRoughness=dict(metallicFactor=0, roughnessFactor=.6))
    return dict(name=n, _c=f'{t}{n}_c.webp', _n=f'{t}{n}_n.webp', _m=f'{t}{n}_m.webp', pbrMetallicRoughness=dict(metallicFactor=1, roughnessFactor=1))
def mat(n):
    m = bpy.data.materials.get(n)
    if m: return m
    m = kit.material(n); d = matdef(n); nt = m.node_tree; b = kit.principled(m); L = nt.links; p = d['pbrMetallicRoughness']; A = lambda k: _img(os.path.join(kit.ROOT, 'public/assets', d[k]), k in '_n_m')
    va = nt.nodes.new('ShaderNodeVertexColor'); va.layer_name = 'Col'; mx = nt.nodes.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.blend_type = 'MULTIPLY'; mx.inputs[0].default_value = 1
    ci = [i for i in mx.inputs if i.type == 'RGBA']; co = [o for o in mx.outputs if o.type == 'RGBA'][0]; L.new(va.outputs[0], ci[1]); ci[0].default_value = p.get('baseColorFactor', [1, 1, 1, 1])
    if '_c' in d:
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = A('_c'); L.new(t.outputs[0], ci[0])
        if d.get('alphaMode'): L.new(t.outputs[1], b.inputs['Alpha'])
    L.new(co, b.inputs['Base Color'])
    b.inputs['Roughness'].default_value = p['roughnessFactor']
    if n == 'glass': b.inputs['Alpha'].default_value = p['baseColorFactor'][3]
    if '_n' in d: t = nt.nodes.new('ShaderNodeTexImage'); t.image = A('_n'); q = nt.nodes.new('ShaderNodeNormalMap'); L.new(t.outputs[0], q.inputs['Color']); L.new(q.outputs[0], b.inputs['Normal'])
    if '_m' in d: t = nt.nodes.new('ShaderNodeTexImage'); t.image = A('_m'); q = nt.nodes.new('ShaderNodeSeparateColor'); L.new(t.outputs[0], q.inputs[0]); L.new(q.outputs[1], b.inputs['Roughness']); L.new(q.outputs[2], b.inputs['Metallic'])
    if n == 'bulb': b.inputs['Emission Color'].default_value = (1, .72, .38, 1); b.inputs['Emission Strength'].default_value = .6
    return m
F6 = {'l': (0, -1), 'r': (0, 1), 'f': (1, -1), 'b': (1, 1), 'd': (2, -1), 'u': (2, 1)}
class B:
    def __init__(s, name, lod): s.name, s.lod = name, lod; s.M = Matrix(); s.nodes = {}; s.cur = 'body'; s.cols = []; s.anchors = {}; s.rng = random.Random(zlib.crc32(name.encode())); s.nodes['body'] = ([], V((0, 0, 0)))
    # -- frames and nodes
    @contextlib.contextmanager
    def at(s, x=0, y=0, z=0, rot=0, M=None):
        o = s.M; s.M = o @ (M or Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(rot), 4, 'Z')); yield s; s.M = o
    def side(s, k, W, D): return s.at(*{'f': (0, -D / 2, 0, 0), 'r': (W / 2, 0, 0, 90), 'b': (0, D / 2, 0, 180), 'l': (-W / 2, 0, 0, 270)}[k])
    @contextlib.contextmanager
    def node(s, name, x=0, y=0, z=0):
        """Separate node with its origin (hinge) at x,y,z of the current frame. Far detail levels keep it in the body."""
        if s.lod: yield s; return
        o = s.cur; s.nodes[name] = ([], s.M @ V((x, y, z))); s.cur = name; yield s; s.cur = o
    def anchor(s, name, x, y, z, rot=0):
        if not s.lod: s.anchors['anchor_' + name] = s.M @ Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(rot), 4, 'Z')
    def col(s, x0, y0, z0, x1, y1, z1):
        if not s.lod: a, b = s.M @ V((x0, y0, z0)), s.M @ V((x1, y1, z1)); s.cols.append(([min(a[i], b[i]) for i in range(3)], [max(a[i], b[i]) for i in range(3)]))
    # -- faces
    def face(s, m, pts, uv=None, nrm=None, tint=WHITE, off=(0, 0)):
        pts = [V(p) for p in pts]; n = (pts[1] - pts[0]).cross(pts[2] - pts[0])
        if n.length < 1e-9 and len(pts) > 3: n = (pts[2] - pts[0]).cross(pts[3] - pts[0])
        if n.length < 1e-10: return
        n.normalize(); t = TILE.get(m, 2.)
        if uv is None:
            a = max(range(3), key=lambda i: abs(n[i])); uv = [((p.x if a != 0 else p.y) / t + off[0], (p.z if a != 2 else p.y) / t + off[1]) for p in pts]
        R = s.M.to_3x3(); N = nrm or [n] * len(pts); s.nodes[s.cur][0].append((m, [s.M @ p for p in pts], [(R @ V(q)).normalized() for q in N], uv, lin(tint)))
    def poly(s, m, pts, tint=WHITE, off=(0, 0), d=2):
        """Planar polygon with UVs in its own plane: u along the first edge."""
        if s.lod > d: return
        pts = [V(p) for p in pts]; n = (pts[1] - pts[0]).cross(pts[2] - pts[0]).normalized(); u = (pts[1] - pts[0]).normalized(); w = n.cross(u); t = TILE.get(m, 2.); s.face(m, pts, [((p - pts[0]).dot(u) / t + off[0], (p - pts[0]).dot(w) / t + off[1]) for p in pts], tint=tint)
    def quad(s, m, a, b, c, d_, cell=2., tint=WHITE, off=(0, 0), d=2):
        """Four corners, subdivided so that baked shading has points to live on."""
        if s.lod > d: return
        a, b, c, e = map(V, (a, b, c, d_)); cell = [cell, cell * 2, 99][s.lod]; nu = max(1, round(max((b - a).length, (c - e).length) / cell)); nv = max(1, round(max((e - a).length, (c - b).length) / cell)); P = lambda i, j: (a.lerp(b, i / nu)).lerp(e.lerp(c, i / nu), j / nv)
        n = (b - a).cross(e - a) if (e - a).length > 1e-6 else (b - a).cross(c - a); n.normalize(); u = (b - a).normalized(); w = n.cross(u); t = TILE.get(m, 2.); T = lambda p: ((p - a).dot(u) / t + off[0], (p - a).dot(w) / t + off[1])
        for i in range(nu):
            for j in range(nv): q = [P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1)]; s.face(m, q, [T(p) for p in q], tint=tint)
    def slab(s, pts, th, m='shingle', edge='paint', tint=WHITE, etint=WHITE, under=None, cell=2., d=2):
        """Roof plane: pts counter-clockwise seen from above starting along the eave; th = thickness downwards."""
        if s.lod > d: return
        pts = [V(p) for p in pts]; dn = V((0, 0, -th)); lo = [p + dn for p in pts]
        if len(pts) == 4: s.quad(m, *pts, cell=cell, tint=tint)
        else: s.poly(m, pts, tint)
        if s.lod < 2:
            s.poly(under or edge, lo[::-1], etint)
            for i in range(len(pts)): j = (i + 1) % len(pts); s.poly(edge, [lo[i], lo[j], pts[j], pts[i]], etint, d=1)
    def _ruv(s, m, a, b, r):  # uv for a face of size a,b with grain along the longer side
        t = TILE.get(m, 2.); return ((lambda x, y: (x / t + r[0], y / t + r[1])) if a >= b else (lambda x, y: (y / t + r[0], x / t + r[1]))) if m in GRAIN else (lambda x, y: (x / t + r[0], y / t + r[1]))
    def box(s, x0, y0, z0, x1, y1, z1, m='paint', tint=WHITE, skip='', bev=0, d=1, off=None):
        """skip: letters of faces left out (l r f b d u). bev: chamfered edges at full detail."""
        if s.lod > d: return
        lo, hi = (min(x0, x1), min(y0, y1), min(z0, z1)), (max(x0, x1), max(y0, y1), max(z0, z1)); bev = min(bev, min(hi[i] - lo[i] for i in range(3)) * .45) if s.lod == 0 else 0; r = off or ((s.rng.random(), s.rng.random()) if m in TILE else (0, 0))
        on = {F6[k]: k not in skip for k in F6}; ins = lambda ax, sg: bev if on[(ax, sg)] else 0
        def co(main, sg): return [(hi[i] if sg[i] > 0 else lo[i]) - (0 if i == main else sg[i] * ins(i, sg[i])) for i in range(3)]
        for (ax, sg), k in on.items():
            if not k: continue
            a, b = [(1, 2), (0, 2), (0, 1)][ax]; q = [(-1, -1), (1, -1), (1, 1), (-1, 1)]; flip = (sg > 0) if ax != 1 else (sg < 0)
            if not flip: q = q[::-1]
            pts = []
            for u, v in q: g = [0, 0, 0]; g[ax] = sg; g[a] = u; g[b] = v; pts.append(co(ax, g))
            f = s._ruv(m, hi[a] - lo[a], hi[b] - lo[b], r); s.face(m, pts, [f(p[a], p[b]) for p in pts], tint=tint)
        if not bev: return
        def nv(ax, sg): n = [0, 0, 0]; n[ax] = sg; return n
        def ff(pts, ns):
            c = (V(pts[1]) - V(pts[0])).cross(V(pts[2]) - V(pts[0]))
            if c.dot(sum((V(n) for n in ns), V())) < 0: pts, ns = pts[::-1], ns[::-1]
            f = s._ruv(m, 1, 0, r); s.face(m, pts, [f(p[0] + p[1], p[2] + p[1]) for p in pts], ns, tint)
        for A, C_ in ((0, 1), (0, 2), (1, 2)):
            E = 3 - A - C_
            for sa in (-1, 1):
                for sc in (-1, 1):
                    if on[(A, sa)] and on[(C_, sc)]:
                        g0 = [0, 0, 0]; g0[A] = sa; g0[C_] = sc; g1 = g0[:]; g0[E] = -1; g1[E] = 1; ff([co(A, g0), co(A, g1), co(C_, g1), co(C_, g0)], [nv(A, sa)] * 2 + [nv(C_, sc)] * 2)
        for g in ((a, b, c) for a in (-1, 1) for b in (-1, 1) for c in (-1, 1)):
            if all(on[(i, g[i])] for i in range(3)): ff([co(0, g), co(1, g), co(2, g)], [nv(i, g[i]) for i in range(3)])
    def beam(s, p, q, w, h, m='paint', tint=WHITE, d=1, up=(0, 0, 1), skip=''):
        """Straight timber from p to q; h measured towards `up`, centred."""
        if s.lod > d: return
        p, q = V(p), V(q); x = (q - p).normalized(); y = V(up).cross(x)
        if y.length < 1e-4: y = V((0, 1, 0)).cross(x)
        y.normalize(); z = x.cross(y); M = Matrix((x, y, z)).transposed().to_4x4(); M.translation = p
        with s.at(M=M): s.box(0, -w / 2, -h / 2, (q - p).length, w / 2, h / 2, m, tint, skip, d=d)
    def lathe(s, x, y, prof, m='stone', seg=16, tint=WHITE, d=1, flute=0, a0=0, a1=360):
        """prof: [(radius, z)] from bottom to top. Smooth unless the profile turns sharply."""
        if s.lod > d: return
        seg = [seg, max(5, seg // 2), 4][s.lod]; fl = flute if not s.lod else 0; t = TILE.get(m, 2.); k = len(prof); tang = [V((prof[i + 1][1] - prof[i][1], prof[i][0] - prof[i + 1][0])) for i in range(k - 1)]; tang = [v.normalized() if v.length else V((1, 0)) for v in tang]
        def nn(i, j): o = tang[i - 1] if j == 0 and i > 0 else tang[i + 1] if j == 1 and i < k - 2 else tang[i]; return (tang[i] + o).normalized() if tang[i].dot(o) > .6 else tang[i]
        A = [math.radians(a0 + (a1 - a0) * i / seg) for i in range(seg + 1)]; R = lambda r, i: r * (1 - (fl if i % 2 else 0)); ln = 0
        for i in range(k - 1):
            (r0, z0), (r1, z1) = prof[i], prof[i + 1]; l1 = ln + math.hypot(r1 - r0, z1 - z0); n0, n1 = nn(i, 0), nn(i, 1); w = max(r0, r1) * 2 * math.pi
            for j in range(seg):
                P = lambda r, z, a: (x + R(r, a) * math.cos(A[a]), y + R(r, a) * math.sin(A[a]), z); N = lambda n, a: V((n.x * math.cos(A[a]), n.x * math.sin(A[a]), n.y))
                pts = [P(r0, z0, j), P(r0, z0, j + 1), P(r1, z1, j + 1), P(r1, z1, j)]; ns = [N(n0, j), N(n0, j + 1), N(n1, j + 1), N(n1, j)]
                if fl: ns = None
                uv = [(j / seg * w / t, ln / t), ((j + 1) / seg * w / t, ln / t), ((j + 1) / seg * w / t, l1 / t), (j / seg * w / t, l1 / t)]
                if r0 < 1e-6: pts, uv, ns = pts[1:], uv[1:], ns and ns[1:]
                elif r1 < 1e-6: pts, uv, ns = pts[:3], uv[:3], ns and ns[:3]
                s.face(m, pts, uv, ns, tint)
            ln = l1
    def tube(s, p, q, r, m='metal', seg=8, tint=WHITE, d=1, caps=False):
        if s.lod > d: return
        p, q = V(p), V(q); z = (q - p).normalized(); x = z.orthogonal().normalized(); M = Matrix((x, z.cross(x), z)).transposed().to_4x4(); M.translation = p; l = (q - p).length
        with s.at(M=M): s.lathe(0, 0, ([(0, 0)] if caps else []) + [(r, 0), (r, l)] + ([(0, l)] if caps else []), m, seg, tint, d)
    def mold(s, prof, path, m='stone', tint=WHITE, closed=False, d=1, caps=True, top=None):
        """Moulding: prof [(outwards, z)] bottom to top, swept along plan path [(x, y)]; outside is right of travel. Mitred corners."""
        if s.lod > d: return
        if s.lod == 2 and len(prof) > 3: far = max(range(len(prof)), key=lambda i: prof[i][0]); prof = [prof[0], prof[far], prof[-1]] if 0 < far < len(prof) - 1 else [prof[0], prof[-1]]
        elif s.lod == 1 and len(prof) > 6: prof = prof[::2] + ([prof[-1]] if len(prof) % 2 == 0 else [])
        P = [V((*p, 0)) for p in path]; n = len(P); segs = n if closed else n - 1; dr = [(P[(i + 1) % n] - P[i]).normalized() for i in range(segs)]; rt = [V((v.y, -v.x, 0)) for v in dr]; t = TILE.get(m, 2.); mit = []
        for i in range(n):
            a = rt[(i - 1) % segs] if closed or i > 0 else rt[0]; b = rt[i % segs] if closed or i < segs else rt[-1]; v = a + b; mit.append(v * (1 / max(.2, 1 + a.dot(b))))
        kp = len(prof); tn = [V((prof[i + 1][1] - prof[i][1], prof[i][0] - prof[i + 1][0], 0)) for i in range(kp - 1)]; tn = [v.normalized() for v in tn]
        def nn(i, j): o = tn[i - 1] if j == 0 and i > 0 else tn[i + 1] if j == 1 and i < kp - 2 else tn[i]; return (tn[i] + o).normalized() if tn[i].dot(o) > .75 else tn[i]
        for q in range(segs):
            a, b = P[q], P[(q + 1) % n]; ma, mb = mit[q], mit[(q + 1) % n]; L = (b - a).length; ln = 0
            for i in range(kp - 1):
                (o0, z0), (o1, z1) = prof[i], prof[i + 1]; l1 = ln + math.hypot(o1 - o0, z1 - z0); pts = [a + ma * o0 + V((0, 0, z0)), b + mb * o0 + V((0, 0, z0)), b + mb * o1 + V((0, 0, z1)), a + ma * o1 + V((0, 0, z1))]; N = [rt[q] * v.x + V((0, 0, v.y)) for v in (nn(i, 0), nn(i, 0), nn(i, 1), nn(i, 1))]
                s.face(m, pts, [(0, ln / t), (L / t, ln / t), (L / t, l1 / t), (0, l1 / t)], N, tint); ln = l1
        if caps and not closed and s.lod < 2:
            for e, w, fl in ((P[0], mit[0], 0), (P[-1], mit[-1], 1)):
                pts = [e + w * o + V((0, 0, z)) for o, z in prof] + [e + V((0, 0, prof[-1][1])), e + V((0, 0, prof[0][1]))]; pts = [p for i, p in enumerate(pts) if i == 0 or (p - pts[i - 1]).length > 1e-5]; pts = pts if fl else pts[::-1]
                c = sum(pts, V()) / len(pts)
                for i in range(len(pts)): s.poly(m, [c, pts[i], pts[(i + 1) % len(pts)]], tint, d=1) if ((pts[i] - c).cross(pts[(i + 1) % len(pts)] - c)).length > 1e-7 else None
    def decal(s, name, x, z, w, h, y=-.006, tint=WHITE, d=0):
        if s.lod > d: return
        u, v, uw, vh = DEC[name]; v = 1 - v; s.face('decals', [(x, y, z), (x + w, y, z), (x + w, y, z + h), (x, y, z + h)], [(u, v - vh), (u + uw, v - vh), (u + uw, v), (u, v)], tint=tint)
    def sign(s, tex, x0, z0, x1, z1, y=-.05, th=.05, frame='#2b2622', node='sign_main', back=False, d=2):
        """Sign board; the painted face has UV 0..1 and its own material sign_<tex>."""
        with s.node(node, (x0 + x1) / 2, y, (z0 + z1) / 2):
            U = [(0, 0), (1, 0), (1, 1), (0, 1)]; s.face('sign_' + tex, [(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)], U)
            if back: s.face('sign_' + tex, [(x1, y + th, z0), (x0, y + th, z0), (x0, y + th, z1), (x1, y + th, z1)], U)
            if frame:
                s.box(x0, y + .001, z0, x1, y + th, z1, 'paint', frame, skip='f' + ('b' if back else '')); f = .035
                for a in ((x0 - f, z0 - f, x1 + f, z0), (x0 - f, z1, x1 + f, z1 + f), (x0 - f, z0, x0, z1), (x1, z0, x1 + f, z1)): s.box(a[0], y - .02, a[1], a[2], y + th, a[3], 'paint', frame, d=0)
    # -- walls
    def wall(s, x0, x1, z0, z1, m='brick_red', ops=(), t=.3, inner='plaster', cell=1.6, tint=WHITE, zin=None, col=True, itint=WHITE, top=False):
        """ops: openings dict(x,z,w,h,door,arch) with x the centre, z the bottom. inner: material of the room side up to zin (None = no room side)."""
        if s.lod: ops = ()
        ops = [o for o in ops if o['x'] - o['w'] / 2 < x1 and o['x'] + o['w'] / 2 > x0 and o['z'] < z1 and o['z'] + o['h'] > z0]; cell = [cell, 4, 99][s.lod]
        def grid(xs, zs, cell):
            def fill(a, b, L):
                L = sorted({round(min(max(v, a), b), 4) for v in list(L) + [a, b]}); o = [L[0]]
                for v in L[1:]:
                    k = max(1, math.ceil((v - o[-1]) / cell - .3)); p = o[-1]; o += [p + (v - p) * (i + 1) / k for i in range(k)]
                return o
            return fill(x0, x1, xs), fill(zs[0], zs[1], zs[2:])
        xs = [o['x'] - o['w'] / 2 for o in ops] + [o['x'] + o['w'] / 2 for o in ops]; zs = [o['z'] for o in ops] + [o['z'] + o['h'] for o in ops]; hole = lambda x, z: any(abs(x - o['x']) < o['w'] / 2 and o['z'] < z < o['z'] + o['h'] for o in ops)
        gx, gz = grid(xs, [z0, z1] + zs + ([.35, 1.] if z0 < .3 and s.lod < 2 else []), cell)
        for i in range(len(gx) - 1):
            for j in range(len(gz) - 1):
                if not hole((gx[i] + gx[i + 1]) / 2, (gz[j] + gz[j + 1]) / 2): a, b, c, e = gx[i], gx[i + 1], gz[j], gz[j + 1]; s.face(m, [(a, 0, c), (b, 0, c), (b, 0, e), (a, 0, e)], tint=tint)
        zi = min(z1, zin or z1)
        if inner and not s.lod:
            gx, gz = grid(xs, [max(z0, 0), zi] + [z for z in zs if z < zi], 3.)
            for i in range(len(gx) - 1):
                for j in range(len(gz) - 1):
                    if not hole((gx[i] + gx[i + 1]) / 2, (gz[j] + gz[j + 1]) / 2): a, b, c, e = gx[i], gx[i + 1], gz[j], gz[j + 1]; s.face(inner, [(b, t, c), (a, t, c), (a, t, e), (b, t, e)], tint=itint)
        if top: s.face(m, [(x0, 0, z1), (x1, 0, z1), (x1, t, z1), (x0, t, z1)], tint=tint)
        for o in ops:
            a, b, c, e = o['x'] - o['w'] / 2, o['x'] + o['w'] / 2, o['z'], o['z'] + o['h']; dp = t if inner and c < zi else .2; r = o.get('arch', 0); sp = e - r
            s.face(m, [(a, 0, c), (a, dp, c), (a, dp, sp), (a, 0, sp)][::-1], tint=tint); s.face(m, [(b, 0, c), (b, dp, c), (b, dp, sp), (b, 0, sp)], tint=tint)
            if not o.get('door'): s.face(m, [(a, 0, c), (b, 0, c), (b, dp, c), (a, dp, c)], tint=tint)
            if not r: s.face(m, [(a, 0, e), (a, dp, e), (b, dp, e), (b, 0, e)], tint=tint)
            else:
                A = arch(a, b, sp, r, 10)
                for p, q in zip(A, A[1:]):
                    s.face(m, [(p[0], 0, p[1]), (p[0], dp, p[1]), (q[0], dp, q[1]), (q[0], 0, q[1])], tint=tint)
                    s.face(m, [(p[0], 0, p[1]), (q[0], 0, q[1]), (q[0], 0, e), (p[0], 0, e)], tint=tint)
                    if inner and e <= zi: s.face(inner, [(q[0], t, q[1]), (p[0], t, p[1]), (p[0], t, e), (q[0], t, e)], tint=itint)
        if col and not s.lod:
            ds = sorted([o for o in ops if o.get('door')], key=lambda o: o['x']); x = x0
            for o in ds: s.col(x, 0, z0, o['x'] - o['w'] / 2, t, z1); s.col(o['x'] - o['w'] / 2, 0, o['z'] + o['h'], o['x'] + o['w'] / 2, t, z1); x = o['x'] + o['w'] / 2
            if x1 - x > .02: s.col(x, 0, z0, x1, t, z1)
    def pane(s, x0, z0, x1, z1, y, kind='window_lit', r=0, cell=None):
        k = s.rng.randrange(8) if cell is None else cell; u, v = k % 4 * .25 + .004, 1 - (k // 4 * .5) - .004; T = lambda x, z: (u + (x - x0) / (x1 - x0) * .242, v - .492 + (z - z0) / (z1 - z0 + 1e-9) * .492)
        P = [(x0, z0), (x1, z0)] + ([(x1, z1), (x0, z1)] if not r else arch(x0, x1, z1 - r, r, [10, 6, 3][s.lod])[::-1]); s.face(kind, [(a, y, b) for a, b in P], [T(a, b) for a, b in P])
    def window(s, ops, x, z, w, h, style='1/1', pane='window_lit', arch_=0, trim='#e6e0d0', sill='stone', head='stone', depth=.1, casing=None, node=None, streak=.6, stint='#cfc4ad', cell=None, bars=False, fr=.07):
        """Double-hung window in an opening. style 'top/bottom' lights: 1, 2, 4, 6 or 'fix'. casing: colour of timber surround (frame houses)."""
        ops.append(dict(x=x, z=z, w=w, h=h, arch=arch_)); a, b, e = x - w / 2, x + w / 2, z + h; y = depth if not s.lod else -.012; kind = pane if not s.lod else 'window_lit'; L = s.lod; ck = 6 if (pane == 'glass' and cell is None) else cell
        if L == 0:
            with (s.node(node, x, y, z + h / 2) if node else contextlib.nullcontext()): s.pane(a + .02, z + .02, b - .02, e - .02 if not arch_ else e, y + .035, kind, arch_, ck)
        else: s.pane(a, z, b, e, y, kind, arch_, ck)
        if L == 0:
            sk = 'b' if pane != 'glass' else ''; zt = e - arch_; f = fr; P = lambda *q, **k: s.box(*q, 'paint', trim, **k)
            P(a, y, z, a + f, y + .07, zt, skip=sk + 'lud'); P(b - f, y, z, b, y + .07, zt, skip=sk + 'rud'); P(a + f, y, z, b - f, y + .06, z + f * 1.2, skip=sk + 'lrd')
            if arch_:
                A = arch(a, b, zt, arch_, 10); I = arch(a + f, b - f, zt, arch_ - f, 10)
                for i in range(10): s.face('paint', [(A[i][0], y, A[i][1]), (I[i][0], y, I[i][1]), (I[i + 1][0], y, I[i + 1][1]), (A[i + 1][0], y, A[i + 1][1])], tint=trim); s.face('paint', [(I[i][0], y, I[i][1]), (I[i][0], y + .06, I[i][1]), (I[i + 1][0], y + .06, I[i + 1][1]), (I[i + 1][0], y, I[i + 1][1])], tint=trim)
            else: P(a + f, y, e - f, b - f, y + .06, e, skip=sk + 'lru')
            if style != 'fix':
                mid = z + (zt - z if arch_ else h) * (.5 if not arch_ else .62); P(a + f, y - .015, mid - .025, b - f, y + .055, mid + .025, skip=sk + 'lr'); up, dn = (int(q) for q in style.split('/')); g = .012
                for n, z0, z1 in ((up, mid, e if arch_ else e - f), (dn, z + f, mid)):
                    nc, nr = {1: (1, 1), 2: (2, 1), 3: (3, 1), 4: (2, 2), 6: (3, 2), 9: (3, 3)}[n]
                    for i in range(1, nc): q = a + f + (w - 2 * f) * i / nc; P(q - g, y + .012, z0, q + g, y + .034, z1 - (arch_ * .12 if n == up else 0), skip='bud')
                    for i in range(1, nr): q = z0 + (z1 - z0) * i / nr; P(a + f, y + .012, q - g, b - f, y + .034, q + g, skip='blr')
            if bars:
                for i in range(1, max(3, round(w / .13))): q = a + w * i / max(3, round(w / .13)); s.tube((q, .04, z), (q, .04, e - arch_ * .4), .011, seg=5, tint='#2a2826')
                for q in (.3, .7): s.box(a, .03, z + h * q - .02, b, .05, z + h * q + .02, 'metal', '#2a2826')
        cs = casing
        if cs:
            c = .11; T = -.028
            if L == 0: s.box(a - c, T, z, a, .05, e, 'paint', cs, skip='bd'); s.box(b, T, z, b + c, .05, e, 'paint', cs, skip='bd'); s.box(a - c - .02, T - .012, e, b + c + .02, .05, e + c + .03, 'paint', cs, skip='b'); s.box(a - c - .05, T - .05, e + c + .03, b + c + .05, 0, e + c + .06, 'paint', cs, skip='b'); s.box(a - c - .04, T - .05, z - .05, b + c + .04, .06, z, 'paint', cs, skip='b', bev=.01); s.box(a - c, T, z - .15, b + c, 0, z - .05, 'paint', cs, skip='b')
            elif L == 1: s.box(a - c, T, e, b + c, 0, e + c, 'paint', cs, skip='b'); s.box(a - c, T, z - .1, b + c, 0, z, 'paint', cs, skip='b'); s.box(a - c, T, z, a, 0, e, 'paint', cs, skip='bud'); s.box(b, T, z, b + c, 0, e, 'paint', cs, skip='bud')
        else:
            if sill: s.box(a - .08, -.07, z - .13, b + .08, .1, z, sill, stint, skip='b', bev=.015)
            if head == 'stone' and not arch_: s.box(a - .14, -.018, e, b + .14, .05, e + .22, 'stone', stint, skip='b', bev=.012)
            if head == 'arch' or (arch_ and head == 'stone'):
                n = 9 if L == 0 else 5; A = arch(a, b, e - arch_, arch_, n) if arch_ else None
                if arch_ and L < 2:
                    O = arch(a - .22, b + .22, e - arch_, arch_ + .22, n)
                    for i in range(n): q = lambda p, yy: (p[0], yy, p[1]); s.poly('stone', [q(O[i], -.025), q(A[i], -.025), q(A[i + 1], -.025), q(O[i + 1], -.025)], stint, (i * .37, 0)); s.poly('stone', [q(O[i], 0), q(O[i], -.025), q(O[i + 1], -.025), q(O[i + 1], 0)], stint, d=0)
                    if L == 0: s.box(x - .11, -.06, e - .03, x + .11, .02, e + .32, 'stone', stint, skip='b', bev=.012)
            if head == 'soldier' and L < 2: s.box(a - .1, -.012, e, b + .1, .04, e + .2, 'brick_red', '#b0a098', skip='b', off=(.3, .1))
        if L == 0 and s.rng.random() < streak: k = s.rng.randrange(3); ww = w * s.rng.uniform(.8, 1.15); s.decal('streak%d' % k, x - ww / 2, z - .15 - ww * .95, ww, ww * .95 + .02)
    def knob(s, x, y, z, tint='#8a6a34'):
        for sg in (-1, 1): s.tube((x, y, z), (x, y + sg * .05, z), .011, seg=6, tint=tint, d=0); s.tube((x, y + sg * .045, z), (x, y + sg * .075, z), .028, seg=8, tint=tint, d=0, caps=True)
        s.box(x - .03, y - .03, z - .12, x + .03, y + .03, z + .08, 'metal', tint, d=0)
    def leaf(s, name, x0, x1, z0, z1, y=.1, style='panel', tint='#4a3222', hinge='l', glass_z=1.0, th=.045, kick=False):
        """One door leaf on its hinge. style: panel | shop (glazed) | half (glazed upper) | plank | flush."""
        hx = x0 if hinge == 'l' else x1; m = 'paint'
        with s.node(name, hx, y + th / 2, z0):
            if s.lod: s.box(x0, -.01, z0, x1, .02, z1, m, tint, skip='bd', d=2); (s.pane(x0 + .12, z0 + (.35 if style == 'shop' else glass_z), x1 - .12, z1 - .14, -.015, 'window_lit', cell=6) if style in ('shop', 'half') else None); return
            P = lambda *q, **k: s.box(*q, m, tint, **k); w = x1 - x0; g = .004; a, b, c, e = x0 + g, x1 - g, z0 + .01, z1 - g; st = min(.12, w * .16); yb = y + th; k0 = y + .013; k1 = yb - .013
            if style in ('plank', 'flush'):
                n = max(4, round(w / .16)) if style == 'plank' else 1
                for i in range(n): P(a + (b - a) * i / n + (.003 if i else 0), y, c, a + (b - a) * (i + 1) / n, yb, e, bev=.004)
                if style == 'plank':
                    for q in (.12, .5, .86): P(a + .03, y - .028, c + (e - c) * q - .07, b - .03, y, c + (e - c) * q + .07, bev=.006)
                else:
                    for q in (.06, .5, .94): s.box(a + .01, y - .008, c + (e - c) * q - .03, b - .01, yb + .008, c + (e - c) * q + .03, 'metal', '#3a3632')
            else:
                P(a, y, c, a + st, yb, e, bev=.005); P(b - st, y, c, b, yb, e, bev=.005); P(a + st, y, e - st, b - st, yb, e, skip='lr', bev=.005); br = .24; P(a + st, y, c, b - st, yb, c + br, skip='lr', bev=.005)
                gz = c + br if style == 'shop' else c + glass_z
                if style in ('shop', 'half'): s.face('glass', [(a + st, y + th / 2, gz), (b - st, y + th / 2, gz), (b - st, y + th / 2, e - st), (a + st, y + th / 2, e - st)])
                if style == 'shop': s.box(a + st, y - .05, c + 1.02, b - st, y - .03, c + 1.06, 'metal', '#8a6a34')
                if style == 'half': P(a + st, y, gz - st, b - st, yb, gz, skip='lr', bev=.005); P(a + st, k0, c + br, b - st, k1, gz - st, skip='lrud'); P(a + st + .05, k0 - .007, c + br + .05, b - st - .05, k1 + .007, gz - st - .05, bev=.007)
                if style == 'panel':
                    mx = (a + b) / 2; P(mx - .045, y, c + br, mx + .045, yb, e - st, skip='ud'); zz = [c + br, c + .92, c + 1.12, e - st]; P(a + st, y + .001, zz[1], b - st, yb - .001, zz[2], skip='lr')
                    for u0, u1 in ((a + st, mx - .045), (mx + .045, b - st)):
                        for v0, v1 in ((zz[0], zz[1]), (zz[2], zz[3])): P(u0, k0, v0, u1, k1, v1, skip='lrud'); P(u0 + .035, k0 - .008, v0 + .035, u1 - .035, k1 + .008, v1 - .035, bev=.008)
                if kick: s.box(a + .02, y - .003, c + .02, b - .02, yb + .003, c + .2, 'metal', '#8a6a34')
            s.knob(x1 - .06 if hinge == 'l' else x0 + .06, y + th / 2, z0 + 1.0)
            for q in (.2, .85): s.box(hx - .012, y - .008, z0 + (z1 - z0) * q - .05, hx + .012, y + .01, z0 + (z1 - z0) * q + .05, 'metal', '#6d5a34', d=0)
    def door(s, ops, x, z, w, h, style='panel', tint='#4a3222', frame='#e6e0d0', double=False, transom=0, casing=None, y=.1, hinge='l', name='door_main', glass_z=1.0, kick=False, head=None, stint='#cfc4ad', arch_=0, pane='glass'):
        """Door with frame, optional transom light; the opening really is open when the leaf turns."""
        H = h + (transom + .07 if transom else 0) + .06; W = w + .12; ops.append(dict(x=x, z=z, w=W, h=H + arch_, door=True, arch=arch_)); a, b = x - W / 2, x + W / 2; P = lambda *q, **k: s.box(*q, 'paint', frame, **k)
        if s.lod == 0:
            P(a, y - .02, z, a + .06, y + .12, z + H, skip='l'); P(b - .06, y - .02, z, b, y + .12, z + H, skip='r'); P(a + .06, y - .02, z + H - .06, b - .06, y + .12, z + H, skip='lr'); s.box(a, y - .06, z - .02, b, y + .2, z + .012, 'stone', '#9a9184')
            if transom: P(a + .06, y - .02, z + h, b - .06, y + .12, z + h + .07, skip='lr'); s.face(pane, [(a + .06, y + .03, z + h + .07), (b - .06, y + .03, z + h + .07), (b - .06, y + .03, z + H - .06), (a + .06, y + .03, z + H - .06)], None if pane == 'glass' else [(.01, .51), (.24, .51), (.24, .7), (.01, .7)])
            if arch_: s.pane(a, z + H, b, z + H + arch_, y + .03, pane, arch_, 0); [s.beam((x, y + .02, z + H), (x + math.cos(q) * (W / 2 - .02), y + .02, z + H + math.sin(q) * (arch_ - .02)), .03, .03, 'paint', frame) for q in (.6, 1.18, 1.96, 2.54)]
        else:
            if transom: s.pane(a, z + h, b, z + H, -.012, 'window_lit', cell=6)
            if arch_: s.pane(a, z + H, b, z + H + arch_, -.012, 'window_lit', arch_, 0)
        if double: s.leaf(name + '_l', x - w / 2, x, z, z + h, y, style, tint, 'l', glass_z, kick=kick); s.leaf(name + '_r', x, x + w / 2, z, z + h, y, style, tint, 'r', glass_z, kick=kick)
        else: s.leaf(name, x - w / 2, x + w / 2, z, z + h, y, style, tint, hinge, glass_z, kick=kick)
        if casing: c = .12; s.box(a - c, -.03, z, a, .08, z + H, 'paint', casing, skip='bd'); s.box(b, -.03, z, b + c, .08, z + H, 'paint', casing, skip='bd'); s.box(a - c - .02, -.045, z + H, b + c + .02, .08, z + H + .15, 'paint', casing, skip='b'); s.box(a - c - .05, -.09, z + H + .15, b + c + .05, 0, z + H + .19, 'paint', casing, skip='b')
        if head: s.box(a - .16, -.02, z + H, b + .16, .06, z + H + .24, 'stone', stint, skip='b', bev=.012)
        s.anchor('door' if name == 'door_main' else name, x, -.8, z)
    def room(s, x0, y0, x1, y1, z, h, floor='floor', ftint=WHITE, ctint=WHITE):
        if s.lod: return
        s.quad(floor, (x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z), cell=2.5, tint=ftint)
        if h: s.quad('plaster', (x0, y1, z + h), (x1, y1, z + h), (x1, y0, z + h), (x0, y0, z + h), cell=2.5, tint=ctint)
        s.col(x0 - .2, y0 - .2, z - .3, x1 + .2, y1 + .2, z); s.anchor('inside', (x0 + x1) / 2, (y0 + y1) / 2, z)
    def steps(s, x0, x1, y1, z0, z1, m='concrete', tint=WHITE, run=.3, n=None, cheek=0, open_=False):
        """Stairs going up towards +y and ending at y1 with height z1."""
        n = n or max(1, round((z1 - z0) / .17)); r = (z1 - z0) / n
        if s.lod == 2: s.poly(m, [(x0, y1 - run * n, z0), (x1, y1 - run * n, z0), (x1, y1, z1), (x0, y1, z1)], tint); return
        for i in range(n):
            y = y1 - run * (n - i)
            if open_: s.box(x0, y - .025, z0 + r * (i + 1) - .04, x1, y + run, z0 + r * (i + 1), m, tint, bev=.006)
            else: s.box(x0, y, z0 + r * i if i else z0 - .4, x1, y1, z0 + r * (i + 1), m, tint, skip='bd', bev=.012 if s.lod == 0 else 0)
            s.col(x0, y, z0 if not open_ else z0 + r * i, x1, y + run if open_ else y1, z0 + r * (i + 1))
        if cheek:
            for a in (x0 - cheek, x1): s.box(a, y1 - run * n - .15, z0 - .4, a + cheek, y1, z1 + .12, m, tint, bev=.02); s.col(a, y1 - run * n - .15, z0, a + cheek, y1, z1 + .12)
    def flat_roof(s, W, D, z, m='tar', t=.3, drop=0):
        s.quad(m, (-W / 2 + t, -D / 2 + t, z), (W / 2 - t, -D / 2 + t, z - drop), (W / 2 - t, D / 2 - t, z - drop), (-W / 2 + t, D / 2 - t, z), cell=3); s.col(-W / 2, -D / 2, z - .3, W / 2, D / 2, z)
    def parapet_back(s, W, D, z0, z1, m='brick_red', t=.3, cope='stone', ctint='#c4b9a4', sides='frbl', capz=.1, over=.04):
        """Inner faces of parapets above the roof, and their coping stones."""
        for k in sides:
            L = W if k in 'fb' else D
            with s.side(k, W, D):
                if s.lod < 2: s.face(m, [(L / 2, t, z0), (-L / 2, t, z0), (-L / 2, t, z1), (L / 2, t, z1)])
                s.box(-L / 2 - over, -over, z1, L / 2 + over, t + over, z1 + capz, cope, ctint, bev=.015, d=2)
    def chimney(s, x, y, z0, z1, w=.6, dd=.6, m='brick_red'):
        s.box(x - w / 2, y - dd / 2, z0, x + w / 2, y + dd / 2, z1 - .25, m, skip='ud', d=2); s.box(x - w / 2 - .05, y - dd / 2 - .05, z1 - .25, x + w / 2 + .05, y + dd / 2 + .05, z1 - .08, m, skip='', d=1); s.box(x - w / 2 - .02, y - dd / 2 - .02, z1 - .08, x + w / 2 + .02, y + dd / 2 + .02, z1, 'concrete', bev=.02, d=1); s.lathe(x, y, [(.13, z1), (.11, z1 + .3), (.13, z1 + .32), (.09, z1 + .32), (.09, z1 + .1)], 'brick_red', 8, '#c08a6a', d=0)
    def lamp(s, x, y, z, arm=.35, tint='#2b2a28', shade='#2f4a3c'):
        """Gooseneck wall lamp on a wall at y; the bulb glows."""
        P = [(x, y, z), (x, y - arm * .5, z + .16), (x, y - arm, z + .1), (x, y - arm, z - .02)]
        for a, b in zip(P, P[1:]): s.tube(a, b, .013, seg=6, tint=tint, d=0)
        s.lathe(x, y - arm, [(.15, z - .14), (.13, z - .1), (.045, z - .03), (.03, z)], 'metal', 12, shade); s.lathe(x, y - arm, [(.145, z - .139), (.03, z - .03)][::-1], 'metal', 12, '#e8e2d0', d=0); s.lathe(x, y - arm, [(0, z - .15), (.035, z - .12), (.02, z - .05)], 'bulb', 8, d=1); s.anchor('light_%d' % len([k for k in s.anchors if 'light' in k]), x, y - arm, z - .12)
    def awning(s, x0, x1, z, out=1.3, drop=.75, c1='#7c2f26', c2='#e6dcc2', stripes=True, val=.24):
        """Canvas awning hung from height z on the local wall."""
        n = max(1, round((x1 - x0) / .25)) if stripes and s.lod < 2 else 1; pr = [(0, z), (-out * .5, z - drop * .53 - .02), (-out, z - drop)]
        for i in range(n):
            a, b = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n; c = c1 if (i % 2 == 0) else c2
            for (y0, z0), (y1, z1) in (zip(pr, pr[1:]) if s.lod == 0 else [(pr[0], pr[2])]): s.poly('canvas', [(a, y1, z1), (b, y1, z1), (b, y0, z0), (a, y0, z0)], c); s.poly('canvas', [(a, y0, z0 - .004), (b, y0, z0 - .004), (b, y1, z1 - .004), (a, y1, z1 - .004)], c, d=0)
            m_ = (a + b) / 2; v = z - drop - val
            s.face('canvas', [(a, -out, v + .05), (m_, -out, v), (b, -out, v + .05), (b, -out, z - drop), (a, -out, z - drop)], tint=c); s.lod or s.face('canvas', [(a, -out + .004, z - drop), (b, -out + .004, z - drop), (b, -out + .004, v + .05), (m_, -out + .004, v), (a, -out + .004, v + .05)], tint=c)
        for x, sg in ((x0, 1), (x1, -1)):
            t = [(x, -out, z - drop), (x, 0, z), (x, 0, z - drop)]; s.poly('canvas', t if sg > 0 else t[::-1], c1); s.poly('canvas', [(p[0] + .004 * sg, p[1], p[2]) for p in (t[::-1] if sg > 0 else t)], c1, d=0)
            s.tube((x, 0, z - drop - .05), (x, -out, z - drop), .014, seg=6, tint='#4a4640', d=0)
        s.tube((x0, -out, z - drop), (x1, -out, z - drop), .016, seg=6, tint='#4a4640', d=0)
def arch(a, b, z, r, n):
    """Points of an arch from the right springing to the left: semi-ellipse of rise r."""
    c, w = (a + b) / 2, (b - a) / 2; return [(c + w * math.cos(math.pi * i / n), z + r * math.sin(math.pi * i / n)) for i in range(n + 1)]
def lancet(a, b, z, r, n):
    pass
# ---------------------------------------------------------------- turning it into objects
def _obj(name, faces, pivot, coll):
    mats = list(dict.fromkeys(f[0] for f in faces)); me = bpy.data.meshes.new(name); vs = [tuple(p - pivot) for f in faces for p in f[1]]; i = 0; fs = []
    for f in faces: fs.append(list(range(i, i + len(f[1])))); i += len(f[1])
    me.from_pydata(vs, [], fs); [me.materials.append(mat(m)) for m in mats]; ix = {m: k for k, m in enumerate(mats)}; me.polygons.foreach_set('material_index', [ix[f[0]] for f in faces]); uv = me.uv_layers.new(name='UVMap'); uv.data.foreach_set('uv', np.array([c for f in faces for t in f[3] for c in t], 'f4')); me.polygons.foreach_set('use_smooth', [True] * len(fs)); me.normals_split_custom_set([tuple(n) for f in faces for n in f[2]])
    ca = me.color_attributes.new('Col', 'FLOAT_COLOR', 'CORNER'); me.color_attributes.new('AO', 'FLOAT_COLOR', 'CORNER'); me.update(); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); o.location = pivot; o['_f'] = len(faces); return o
def _shade(o, faces, bake, samples):
    me = o.data; n = len(me.loops); ao = np.ones(n)
    if bake:
        me.color_attributes.active_color = me.color_attributes['AO']; kit.select([o]); bpy.context.scene.cycles.samples = samples; bpy.ops.object.bake(type='AO', target='VERTEX_COLORS'); a = np.empty(n * 4, 'f4'); me.color_attributes['AO'].data.foreach_get('color', a); ao = np.clip(a.reshape(-1, 4)[:, 0], 0, 1)
    else: ao *= .85
    col = np.array([f[4] for f in faces for _ in f[1]]); P = np.array([tuple(p) for f in faces for p in f[1]]); N = np.array([tuple(q) for f in faces for q in f[2]]); ms = [f[0] for f in faces for _ in f[1]]; ins = np.array([m in INSIDE for m in ms]); clean = np.array([m in ('glass', 'bulb', 'decals', 'window_lit') for m in ms])
    k = .30 + .70 * ao ** .85; k = np.where(ins, np.maximum(k, .45), k); g = np.exp(-np.maximum(P[:, 2], 0) / .38) * .42 * ~ins; low = .5 + .25 * np.sin(P[:, 0] * .9 + P[:, 2] * 1.7 + 1) + .25 * np.sin(P[:, 1] * 1.1 - P[:, 2] * .8); k *= .93 + .09 * low
    dust = np.array([.50, .39, .27]); c = col * k[:, None]; c = c * (1 - g[:, None]) + g[:, None] * dust * (.35 + .65 * k[:, None]) * np.minimum(1, col * .6 + .35); c = np.where(clean[:, None], 1, c); me.color_attributes.remove(me.color_attributes['AO'])
    me.color_attributes['Col'].data.foreach_set('color', np.concatenate([np.clip(c, 0, 1), np.ones((n, 1))], 1).astype('f4').ravel()); me.color_attributes.active_color = me.color_attributes['Col']; me.color_attributes.render_color_index = 0
def make(name, fn, views=None, bake=32, lods=(0, 1, 2), size=(900, 600), notes='', tags=(), look_only=False, dims=None):
    """Builds, bakes, previews and exports one asset. fn(b) emits parts for b.lod. Returns the catalog row."""
    s = kit.reset(); s.world.light_settings.distance = 2.5; root = bpy.data.objects.new(name, None); bpy.context.collection.objects.link(root); L0, LODS, allo = [], [], []
    bs = [B(name, l) for l in lods]
    for b in bs: fn(b)
    gr = kit.mesh('ground_', [(-60, -60, -.01), (60, -60, -.01), (60, 60, -.01), (-60, 60, -.01)], [(0, 1, 2, 3)], kit.material('ground_', (.30, .24, .17), .95), smooth=False); made = []
    for b in bs:
        for n, (faces, piv) in b.nodes.items():
            if faces: o = _obj(n if not b.lod else f'{name}_LOD{b.lod}', faces, piv, None); made.append((b.lod, o, faces)); o.hide_render = b.lod > 0; o.parent = root if not b.lod else None
    for l, o, f in made: o.hide_render = l != 1 if False else False
    for lod in lods:
        for l, o, f in made: o.hide_render = l != lod
        for l, o, f in made:
            if l == lod: _shade(o, f, lod < 2 and bake, bake or 1)
    for l, o, f in made: o.hide_render = l > 0
    b0 = bs[0]
    if views: look(name, views, size)
    if look_only: return
    ex = [root] + [o for _, o, _ in made]
    for n, M in b0.anchors.items(): e = bpy.data.objects.new(n, None); bpy.context.collection.objects.link(e); e.matrix_world = M; e.parent = root; ex.append(e)
    for i, (a, c) in enumerate(b0.cols):
        if min(c[k] - a[k] for k in range(3)) < .005: continue
        v = [(x, y, z) for x in (a[0], c[0]) for y in (a[1], c[1]) for z in (a[2], c[2])]; o = kit.mesh('col_%d' % i, v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], None, smooth=False, parent=root); o.hide_render = True; ex.append(o)
    T = [sum(kit.tris([o]) for l, o, _ in made if l == q) for q in range(3)]; bpy.data.objects.remove(gr)
    P = np.array([tuple(p) for f in b0.nodes['body'][0] for p in f[1]]); ext = P.max(0) - np.array([P[:, 0].min(), P[:, 1].min(), 0])
    for im in bpy.data.images: im.scale(4, 4) if im.size[0] else None
    f = kit.export('buildings/' + name, ex); post(f); print(name, 'tris', T, 'nodes', [k for k in b0.nodes], os.path.getsize(f) // 1024, 'KB', flush=True)
    row = dict(name=name, file=f'buildings/{name}.glb', size=[round(float(v), 2) for v in (dims or (ext[0], ext[2], ext[1]))], tris=T[0], trisLOD=T[1:], tags=list(tags), notes=notes); cat(row); return row
def cat(row):
    p = os.path.join(kit.ROOT, 'public/assets/buildings/catalog.json'); c = json.load(open(p)) if os.path.exists(p) else []; c = [r for r in c if r['name'] != row['name']] + [row]; c.sort(key=lambda r: (r['name'].startswith('kit_'), r['name'])); open(p, 'w').write('[\n' + ',\n'.join(json.dumps(r, ensure_ascii=False) for r in c) + '\n]\n')
def post(f):
    """Swaps the embedded pictures for the shared files in buildings/tex, writes final materials, packs normals and tints."""
    d = open(f, 'rb').read(); n = struct.unpack('<I', d[12:16])[0]; g = json.loads(d[20:20 + n]); bn = d[20 + n + 8:]; imgs, texs = [], []
    def tx(p):
        if p not in imgs: imgs.append(p); texs.append({'sampler': 0, 'extensions': {'EXT_texture_webp': {'source': len(imgs) - 1}}})
        return {'index': imgs.index(p)}
    out = []
    for m in g.get('materials', []):
        q = matdef(m['name']); p = q['pbrMetallicRoughness']; c, nn, mm, e = (q.pop(k, None) for k in ('_c', '_n', '_m', '_e'))
        if c: p['baseColorTexture'] = tx(c)
        if nn: q['normalTexture'] = tx(nn)
        if mm: p['metallicRoughnessTexture'] = tx(mm); q['occlusionTexture'] = tx(mm)
        if e: q['emissiveTexture'] = tx(e)
        out.append(q)
    g['materials'] = out; g['images'] = [{'uri': p, 'mimeType': 'image/webp'} for p in imgs]; g['textures'] = texs; g['samplers'] = [{'magFilter': 9729, 'minFilter': 9987, 'wrapS': 10497, 'wrapT': 10497}]
    if not imgs: [g.pop(k) for k in ('images', 'textures', 'samplers')]
    nrm = {p['attributes']['NORMAL'] for m in g['meshes'] for p in m['primitives'] if 'NORMAL' in p['attributes']}; blob = bytearray(); bv = []
    for i, a in enumerate(g['accessors']):
        v = g['bufferViews'][a['bufferView']]; o = v.get('byteOffset', 0) + a.get('byteOffset', 0); size = {5126: 4, 5123: 2, 5125: 4, 5121: 1, 5122: 2, 5120: 1}[a['componentType']] * {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']] * a['count']; raw = bn[o:o + size]; w = {'buffer': 0, 'byteOffset': len(blob)}
        if 'target' in v: w['target'] = v['target']
        if i in nrm: x = np.frombuffer(raw, 'f4').reshape(-1, 3); q = np.zeros((len(x), 4), 'i1'); q[:, :3] = np.round(x * 127); raw = q.tobytes(); a['componentType'] = 5120; a['normalized'] = True; w['byteStride'] = 4; a.pop('min', 0); a.pop('max', 0)
        w['byteLength'] = len(raw); blob += raw; blob += b'\0' * (-len(blob) % 4); a['bufferView'] = len(bv); a.pop('byteOffset', 0); bv.append(w)
    g['bufferViews'] = bv; g['buffers'] = [{'byteLength': len(blob)}]; ext = {'KHR_mesh_quantization'} | {k for m in out for k in m.get('extensions', {})} | ({'EXT_texture_webp'} if imgs else set()); g['extensionsUsed'] = sorted(ext); g['extensionsRequired'] = ['KHR_mesh_quantization'] + (['EXT_texture_webp'] if imgs else [])
    j = json.dumps(g, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4); open(f, 'wb').write(struct.pack('<III', 0x46546C67, 2, 28 + len(j) + len(blob)) + struct.pack('<II', len(j), 0x4E4F534A) + j + struct.pack('<II', len(blob), 0x004E4942) + bytes(blob))
def look(name, views, size=(900, 600), samples=24):
    """views: [(camera xyz, target xyz, lens)]. Sheets to shots/blender/bld_<name>.png"""
    from PIL import Image
    s = bpy.context.scene; s.cycles.samples = samples; s.render.resolution_x, s.render.resolution_y = size; s.view_settings.view_transform = 'AgX'; sun = bpy.data.lights.new('sun', 'SUN'); sun.energy = 4.2; sun.angle = .01; sun.color = (1, .93, .82); so = bpy.data.objects.new('sun', sun); s.collection.objects.link(so); so.rotation_euler = (math.radians(50), 0, math.radians(-38))
    if not s.world.node_tree: s.world.use_nodes = True
    bg = next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.50, .64, .85, 1); bg.inputs[1].default_value = .75; cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); s.collection.objects.link(cam); s.camera = cam; fs = []
    for i, (p, t, l) in enumerate(views):
        cam.location = p; cam.data.lens = l; cam.rotation_euler = (V(t) - V(p)).to_track_quat('-Z', 'Y').to_euler(); fs.append(os.path.join(kit.ROOT, '.tmp', 'bld', f'{name}_{i}.png')); s.render.filepath = fs[-1]; bpy.ops.render.render(write_still=True)
    c = 2 if len(fs) > 1 else 1; r = -(-len(fs) // c); sh = Image.new('RGB', (size[0] * c, size[1] * r)); [sh.paste(Image.open(p).convert('RGB'), (i % c * size[0], i // c * size[1])) for i, p in enumerate(fs)]; o = os.path.join(kit.ROOT, 'shots/blender', f'bld_{name}.png'); sh.save(o); print('PREVIEW', o, flush=True); bpy.data.objects.remove(cam); bpy.data.objects.remove(so)
