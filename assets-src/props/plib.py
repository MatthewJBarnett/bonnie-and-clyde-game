"""Prop builder: parts with grain-aligned coordinates -> one baked material -> LODs -> GLB + catalog entry."""
import bpy, bmesh, math, os, sys, json, random, fcntl, time
sys.path.insert(0, os.path.dirname(__file__))
import kit, pmat
from mathutils import Vector as V, Matrix as Mx, Euler, noise as mnoise
OUT = os.path.join(kit.ROOT, 'public', 'assets', 'props'); TMP = os.path.join(kit.ROOT, '.tmp', 'bake', 'props'); os.makedirs(TMP, exist_ok=True)
pi = math.pi

def M(kind, **p): return (kind, p)          # material spec
def T(loc=(0, 0, 0), rot=(0, 0, 0)): return Mx.Translation(loc) @ Euler(rot).to_matrix().to_4x4()

def frame(a, b):
    """Matrix taking local X to the direction a->b, origin at a."""
    x = (V(b) - V(a)).normalized(); up = V((0, 0, 1)) if abs(x.z) < .95 else V((0, 1, 0)); y = up.cross(x).normalized(); z = x.cross(y)
    m = Mx((x, y, z)).transposed().to_4x4(); m.translation = V(a); return m

class Asset:
    def __init__(s, name, tex=512, seed=1):
        kit.reset(); pmat.IMG.clear(); s.name = name; s.tex = tex; s.r = random.Random(seed); s.parts = []; s.dups = []; s.mats = {}; s.keepm = {}; s.st = [Mx()]; s.chunk = None; s.empties = []; s.lodkeep = 0
    # --- transforms
    def push(s, loc=(0, 0, 0), rot=(0, 0, 0)): s.st.append(s.st[-1] @ (loc if isinstance(loc, Mx) else T(loc, rot)))
    def pop(s): s.st.pop()
    def u(s, a, b): return s.r.uniform(a, b)
    # --- materials
    def mat(s, spec):
        if isinstance(spec, bpy.types.Material): return spec
        k = repr(sorted(spec[1].items(), key=lambda x: x[0])) + spec[0]
        if k not in s.mats: s.mats[k] = pmat.make(spec[0], dict(spec[1]))
        return s.mats[k][0]
    def solid(s, name, color, rough=.4, metal=0., alpha=1., emit=None, img=None, mask=False):
        """A material kept as its own slot in the GLB (glass, signal lenses, sign...)."""
        if name in s.keepm: return s.keepm[name]
        m = kit.material(name, color, rough, metal); b = kit.principled(m); m['keep'] = 1; nt = m.node_tree
        if alpha < 1: b.inputs['Alpha'].default_value = alpha; m.surface_render_method = 'BLENDED'
        if emit: b.inputs['Emission Color'].default_value = (*emit[:3], 1); b.inputs['Emission Strength'].default_value = emit[3]
        if img:
            t = nt.nodes.new('ShaderNodeTexImage'); t.image = img; uv = nt.nodes.new('ShaderNodeUVMap'); uv.uv_map = 'UVMap'; nt.links.new(uv.outputs[0], t.inputs[0]); nt.links.new(t.outputs[0], b.inputs['Base Color'])
            if mask: rd = nt.nodes.new('ShaderNodeMath'); rd.operation = 'ROUND'; nt.links.new(t.outputs[1], rd.inputs[0]); nt.links.new(rd.outputs[0], b.inputs['Alpha'])
        m.use_backface_culling = False; s.keepm[name] = m; return m
    # --- raw part
    def add(s, vs, fs, mat, mx=None, tc=None, tco=None, smooth=True, sharp=35, w=1., src=None, mi=None, mats=None, lod=None, fuv=None, off=None):
        """src: callable(co_world, normal)->(u,v)|None for lettering. lod: highest LOD this part is kept in, None = automatic."""
        me = bpy.data.meshes.new('p'); W = s.st[-1] @ (mx or Mx()); vs = [V(v) for v in vs]; me.from_pydata([W @ v for v in vs], [], fs)
        ml = [s.mat(x) for x in (mats or [mat])]
        for x in ml: me.materials.append(x)
        if mi: me.polygons.foreach_set('material_index', mi)
        if W.determinant() < 0: me.flip_normals()
        me.update(); n = len(vs)
        lo = [min(v[i] for v in vs) for i in range(3)]; hi = [max(v[i] for v in vs) for i in range(3)]; ex = [hi[i] - lo[i] for i in range(3)]
        ax = tco or sorted(range(3), key=lambda i: -ex[i]); o = off or (s.u(0, 30), s.u(0, 30), s.u(0, 30))
        a = me.attributes.new('tc', 'FLOAT_VECTOR', 'POINT'); t = tc or [(v[ax[0]], v[ax[1]], v[ax[2]]) for v in vs]; a.data.foreach_set('vector', [x + o[i] for v in t for i, x in enumerate(v)])
        a = me.attributes.new('op', 'FLOAT_VECTOR', 'POINT'); a.data.foreach_set('vector', [x for v in me.vertices for x in v.co])
        a = me.attributes.new('rnd', 'FLOAT', 'POINT'); a.data.foreach_set('value', [s.r.random()] * n)
        a = me.attributes.new('w', 'FLOAT', 'FACE'); a.data.foreach_set('value', [w] * len(me.polygons))
        a = me.attributes.new('pid', 'INT', 'FACE'); a.data.foreach_set('value', [len(s.parts)] * len(me.polygons))
        if smooth: me.shade_smooth(); me.set_sharp_from_angle(angle=math.radians(sharp))
        else: me.shade_flat()
        u1 = me.uv_layers.new(name='UVMap'); u2 = me.uv_layers.new(name='src')
        for p in me.polygons:
            for li in p.loop_indices:
                uv = src(me.vertices[me.loops[li].vertex_index].co, p.normal) if src else None; u2.data[li].uv = uv or (-9, -9)
        if fuv:
            for p in me.polygons:
                for li in p.loop_indices: u1.data[li].uv = fuv(vs[me.loops[li].vertex_index])
        ob = bpy.data.objects.new(f'p{len(s.parts)}', me); bpy.context.collection.objects.link(ob)
        P = dict(o=ob, keep=bool(ml[0].get('keep')), chunk=s.chunk, lod=lod, name=ml[0].name, i=len(s.parts)); s.parts.append(P); return P
    # --- shapes. Local X is the long/grain direction.
    def box(s, sz, loc=(0, 0, 0), rot=(0, 0, 0), mat=None, b=0., mx=None, taper=1., **k):
        x, y, z = (a / 2 for a in sz); t = taper
        vs = [(-x, -y, -z), (x, -y, -z), (x, y, -z), (-x, y, -z), (-x * t, -y * t, z), (x * t, -y * t, z), (x * t, y * t, z), (-x * t, y * t, z)]
        fs = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
        if b:
            bm = bmesh.new(); bv = [bm.verts.new(v) for v in vs]; [bm.faces.new([bv[i] for i in f]) for f in fs]; bm.normal_update()
            bmesh.ops.bevel(bm, geom=bm.edges[:], offset=b, segments=1, affect='EDGES', profile=.5); bm.verts.index_update(); vs = [v.co.copy() for v in bm.verts]; fs = [[v.index for v in f.verts] for f in bm.faces]; bm.free(); k.setdefault('sharp', 50)
        return s.add(vs, fs, mat, mx or T(loc, rot), **k)
    def beam(s, a, b, w, t, mat, roll=0., **k):
        """Board from point a to b, w wide (local Y), t thick (local Z)."""
        L = (V(b) - V(a)).length; m = frame(a, b) @ Euler((roll, 0, 0)).to_matrix().to_4x4() @ Mx.Translation((L / 2, 0, 0)); return s.plank(L, w, t, mat, mx=m, **k)
    def plank(s, L, W, Th, mat, loc=(0, 0, 0), rot=(0, 0, 0), mx=None, jag=(0, 0), bend=None, n=1, cut=None, wf=None, x0=None, x1=None, **k):
        """Board along X. jag: splinter depth at each end. bend(x,y,z)->xyz deforms it. wf(x)->width factor. n: segments along the length."""
        x0 = -L / 2 if x0 is None else x0; x1 = L / 2 if x1 is None else x1; m = 6 if max(jag) > 0 else 1; ys = [-.5 + i / m for i in range(m + 1)]
        def prof(d, sg):
            r = []
            for i in range(m + 1): r.append(sg * d * s.r.random() * (1 if i % 2 else .25) if d else 0.)
            return r
        e0, e1 = prof(jag[0], -1), prof(jag[1], 1); xs = [x0 + (x1 - x0) * i / n for i in range(n + 1)]; vs = []; fs = []; mi = []
        for zi in (-.5, .5):
            for i, x in enumerate(xs):
                for j, y in enumerate(ys):
                    X = x - e0[j] if i == 0 else x + e1[j] if i == n else x
                    vs.append((X, y * W * (wf(X) if wf else 1), zi * Th))
        N = (n + 1) * (m + 1); q = lambda z, i, j: z * N + i * (m + 1) + j
        for i in range(n):
            for j in range(m): fs += [(q(0, i, j), q(0, i, j + 1), q(0, i + 1, j + 1), q(0, i + 1, j)), (q(1, i, j), q(1, i + 1, j), q(1, i + 1, j + 1), q(1, i, j + 1))]; mi += [0, 0]
            fs += [(q(0, i, 0), q(0, i + 1, 0), q(1, i + 1, 0), q(1, i, 0)), (q(0, i, m), q(1, i, m), q(1, i + 1, m), q(0, i + 1, m))]; mi += [0, 0]
        for j in range(m):
            fs += [(q(0, 0, j), q(1, 0, j), q(1, 0, j + 1), q(0, 0, j + 1)), (q(0, n, j), q(0, n, j + 1), q(1, n, j + 1), q(1, n, j))]; mi += [1 if jag[0] else 0, 1 if jag[1] else 0]
        tc = [tuple(v) for v in vs]
        if bend: vs = [bend(*v) for v in vs]
        return s.add(vs, fs, mat, mx or T(loc, rot), tc=tc, mats=[mat, FRESH], mi=mi, **k)
    def lathe(s, prof, seg=16, mat=None, loc=(0, 0, 0), rot=(0, 0, 0), mx=None, arc=(0, 2 * pi), cap=(True, True), sq=None, jit=0., **k):
        """prof: [(r, z)] bottom to top (outer side faces out)."""
        full = abs(arc[1] - arc[0] - 2 * pi) < 1e-4; ns = seg if full else seg + 1; vs = []; tc = []; fs = []
        for (r, z) in prof:
            for i in range(ns):
                a = arc[0] + (arc[1] - arc[0]) * i / seg; rr = r * (1 + (s.u(-jit, jit) if jit else 0)); vs.append((rr * math.cos(a), rr * math.sin(a), z)); tc.append((z, rr * math.cos(a), rr * math.sin(a)))
        for j in range(len(prof) - 1):
            for i in range(seg): i2 = (i + 1) % ns; fs.append((j * ns + i, j * ns + i2, (j + 1) * ns + i2, (j + 1) * ns + i))
        if full:
            if cap[0] and prof[0][0] > 1e-5: fs.append(tuple(range(ns - 1, -1, -1)))
            if cap[1] and prof[-1][0] > 1e-5: fs.append(tuple((len(prof) - 1) * ns + i for i in range(ns)))
        me = bmesh.new(); L = me.verts.layers.float_vector.new('t'); bv = [me.verts.new(v) for v in vs]
        for v, t in zip(bv, tc): v[L] = t
        for f in fs: me.faces.new([bv[i] for i in f])
        bmesh.ops.remove_doubles(me, verts=me.verts[:], dist=1e-5); me.verts.index_update(); vs = [v.co.copy() for v in me.verts]; tc = [tuple(v[L]) for v in me.verts]; fs = [[v.index for v in f.verts] for f in me.faces]; me.free()
        return s.add(vs, fs, mat, mx or T(loc, rot), tc=tc, **k)
    def cyl(s, a, b, r0, mat, r1=None, seg=10, cap=(True, True), split=1, jag=(0, 0), **k):
        """Round bar from a to b, optionally split into stretches so long poles unwrap well."""
        r1 = r0 if r1 is None else r1; L = (V(b) - V(a)).length; m = frame(a, b) @ Euler((0, pi / 2, 0)).to_matrix().to_4x4(); k['off'] = k.get('off') or tuple(s.u(0, 30) for _ in range(3)); out = []
        for i in range(split):
            t0, t1 = i / split, (i + 1) / split; p = [(r0 + (r1 - r0) * t, L * t) for t in (t0, t1)]
            if (i == 0 and jag[0]) or (i == split - 1 and jag[1]): out.append(s._jagcyl(p, seg, mat, m, jag, i == 0, i == split - 1, cap, **k))
            else: out.append(s.lathe(p, seg, mat, mx=m, cap=(cap[0] and i == 0, cap[1] and i == split - 1), **k))
        return out
    def _jagcyl(s, p, seg, mat, m, jag, first, last, cap, **k):
        vs = []; fs = []; mi = []
        for e, (r, z) in enumerate(p):
            d = (jag[0] if first else 0) if e == 0 else (jag[1] if last else 0)
            for i in range(seg): a = 2 * pi * i / seg; vs.append((r * math.cos(a), r * math.sin(a), z + (d * s.r.random() * (1 if i % 2 else .3)) * (-1 if e == 0 else 1)))
            vs.append((0, 0, z + d * .1 * (1 if e else -1)))
        n = seg + 1
        for i in range(seg):
            j = (i + 1) % seg; fs.append((i, j, n + j, n + i)); mi.append(0); fs.append((j, i, seg)); mi.append(1 if jag[0] and first else 0); fs.append((n + i, n + j, n + seg)); mi.append(1 if jag[1] and last else 0)
        return s.add(vs, fs, mat, m, tc=[(v[2], v[0], v[1]) for v in vs], mats=[mat, FRESH], mi=mi, **k)
    def tube(s, pts, r, mat, seg=6, closed=False, cap=True, **k):
        pts = [V(p) for p in pts]; n = len(pts); vs = []; tc = []; fs = []; up = None; d = 0.
        for i, p in enumerate(pts):
            t = (pts[(i + 1) % n] - pts[i - 1]) if closed else pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)]; t.normalize()
            if up is None: up = V((0, 0, 1)) if abs(t.z) < .9 else V((1, 0, 0))
            x = t.cross(up).normalized(); up = x.cross(t).normalized(); rr = r[i] if isinstance(r, (list, tuple)) else r
            if i: d += (p - pts[i - 1]).length
            for j in range(seg): a = 2 * pi * j / seg; q = (x * math.cos(a) + up * math.sin(a)) * rr; vs.append(p + q); tc.append((d, rr * math.cos(a), rr * math.sin(a)))
        for i in range(n if closed else n - 1):
            for j in range(seg): a, b = i * seg, ((i + 1) % n) * seg; fs.append((a + j, b + j, b + (j + 1) % seg, a + (j + 1) % seg))
        if cap and not closed: fs += [tuple(range(seg)), tuple((n - 1) * seg + j for j in range(seg - 1, -1, -1))]
        return s.add(vs, fs, mat, tc=tc, **k)
    def prism(s, pts, th, mat, loc=(0, 0, 0), rot=(0, 0, 0), mx=None, **k):
        """Outline [(x,z)] counter-clockwise seen from the front (-Y), th thick along Y."""
        n = len(pts); vs = [(x, -th / 2, z) for x, z in pts] + [(x, th / 2, z) for x, z in pts]; fs = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))]
        fs += [((i + 1) % n, i, n + i, n + (i + 1) % n) for i in range(n)]
        return s.add(vs, fs, mat, mx or T(loc, rot), **k)
    def grid(s, fn, nu, nv, mat, th=0., **k):
        """Sheet fn(u,v)->xyz, front side = du x dv. th gives it thickness."""
        vs = [V(fn(i / nu, j / nv)) for i in range(nu + 1) for j in range(nv + 1)]; q = lambda i, j: i * (nv + 1) + j
        fs = [(q(i, j), q(i + 1, j), q(i + 1, j + 1), q(i, j + 1)) for i in range(nu) for j in range(nv)]
        o = vs[0]; du = sum((vs[q(i + 1, 0)] - vs[q(i, 0)]).length for i in range(nu)); dv = sum((vs[q(0, j + 1)] - vs[q(0, j)]).length for j in range(nv)); tc = [(du * i / nu, dv * j / nv, 0) for i in range(nu + 1) for j in range(nv + 1)]
        if th:
            bm = bmesh.new(); bv = [bm.verts.new(v) for v in vs]; [bm.faces.new([bv[i] for i in f]) for f in fs]; bm.normal_update(); N = len(vs); vs = vs + [v.co - v.normal * th for v in bm.verts]; bm.free(); f2 = [tuple(i + N for i in reversed(f)) for f in fs]
            rim = [q(i, 0) for i in range(nu)] + [q(nu, j) for j in range(nv)] + [q(i, nv) for i in range(nu, 0, -1)] + [q(0, j) for j in range(nv, 0, -1)]; fs = fs + f2 + [(rim[(i + 1) % len(rim)], rim[i], rim[i] + N, rim[(i + 1) % len(rim)] + N) for i in range(len(rim))]; tc = tc + tc
        return s.add(vs, fs, mat, tc=tc, **k)
    def blob(s, sz, mat, loc=(0, 0, 0), rot=(0, 0, 0), e=.6, nz=.06, nf=3., nu=12, nv=8, flat=0., mx=None, **k):
        """Superellipsoid sack/rock. e<1 boxier. nz: relative noise. flat: squash the underside."""
        sp = lambda x: math.copysign(abs(x) ** e, x); vs = []; o = V((s.u(0, 90), s.u(0, 90), s.u(0, 90)))
        for j in range(nv + 1):
            ph = -pi / 2 + pi * j / nv
            for i in range(nu): a = 2 * pi * i / nu; vs.append(V((sz[0] / 2 * sp(math.cos(ph)) * sp(math.cos(a)), sz[1] / 2 * sp(math.cos(ph)) * sp(math.sin(a)), sz[2] / 2 * sp(math.sin(ph)))))
        out = []
        for v in vs: f = 1 + nz * 2 * mnoise.noise(V((v.x / sz[0], v.y / sz[1], v.z / sz[2])) * nf + o); w = v * f; w.z = max(w.z, -sz[2] / 2 * (1 - flat)); out.append(w)
        fs = [(j * nu + i, j * nu + (i + 1) % nu, (j + 1) * nu + (i + 1) % nu, (j + 1) * nu + i) for j in range(nv) for i in range(nu)]
        bm = bmesh.new(); bv = [bm.verts.new(v) for v in out]; [bm.faces.new([bv[i] for i in f]) for f in fs]; bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=sz[2] * .004); bm.verts.index_update(); vs = [v.co.copy() for v in bm.verts]; fs = [[v.index for v in f.verts] for f in bm.faces]; bm.free()
        k.setdefault('sharp', 80); return s.add(vs, fs, mat, mx or T(loc, rot), **k)
    def ring(s, r, z, mat, rb=.004, w=.03, seg=16, taper=0., **k):
        """Flat hoop."""
        return s.lathe([(r, z - w / 2), (r + rb, z - w / 2), (r + rb + taper, z + w / 2), (r + taper, z + w / 2)], seg, mat, cap=(False, False), **k)
    def bolt(s, p, d, r, mat, h=None, seg=6, **k): p = V(p); d = V(d).normalized(); h = h or r * .7; k.setdefault('lod', 0); return s.cyl(p, p + d * h, r, mat, r1=r * .82, seg=seg, cap=(False, True), **k)
    def empty(s, name, loc): s.empties.append((name, tuple(s.st[-1] @ V(loc))))
    def dup(s, parts, *mxs):
        """Copies that share the texture space of already added parts (world-space matrices)."""
        ids = [p['i'] for p in parts]
        for m in mxs: s.dups.append((ids, m, s.chunk))
    def mark(s): return len(s.parts)
    def since(s, i): return s.parts[i:]

    # --- pipeline
    def finish(s, tags='', notes='', lods=(.32, .08), col=None, spp=10, views=None, chunks=False, floor=True, quality=78, prev=True, margin=.004):
        t0 = time.time(); base = [p for p in s.parts if not p['keep']]; kept = [p for p in s.parts if p['keep']]; sc = bpy.context.scene; occ = []
        for ids, m, ch in s.dups:
            for i in ids: o = s.parts[i]['o'].copy(); o.matrix_world = m; bpy.context.collection.objects.link(o); occ.append(o)
        if chunks:   # spread pieces so cut faces do not bake black
            for p in base: p['o'].location = (0, 0, 50 * (p['chunk'] or 0))
        elif floor: occ.append(kit.mesh('gnd', [(-30, -30, 0), (30, -30, 0), (30, 30, 0), (-30, 30, 0)], [(0, 1, 2, 3)]))
        final = None
        if base:
            for p in base: p['o']['pid'] = p['i']
            objs = [p['o'] for p in base]; kit.select(objs)
            if len(objs) > 1: bpy.ops.object.join()
            J = bpy.context.view_layer.objects.active; bpy.ops.object.transform_apply(location=True, rotation=False, scale=False); s.occ = occ; s._unwrap(J, margin); imgs = {}
            for kind in 'CON':
                for m, mode in s.mats.values(): mode(kind)
                im = bpy.data.images.new(f'{s.name}_{dict(C="color", O="orm", N="normal")[kind]}', s.tex, s.tex, alpha=False)
                if kind != 'C': im.colorspace_settings.name = 'Non-Color'
                im.generated_color = (.5, .5, 1, 1) if kind == 'N' else (.2, .17, .13, 1) if kind == 'C' else (1, .8, 0, 1)
                nodes = []
                for m, _ in s.mats.values(): n = m.node_tree.nodes.new('ShaderNodeTexImage'); n.image = im; m.node_tree.nodes.active = n; nodes.append((m, n))
                for o in occ: o.hide_render = False
                kit.select([J]); sc.cycles.samples = spp if kind != 'O' else max(4, spp // 2); sc.render.bake.use_clear = False; bpy.ops.object.bake(type='NORMAL' if kind == 'N' else 'EMIT', margin=6)
                for m, n in nodes: m.node_tree.nodes.remove(n)
                if kind == 'O' and s.tex >= 512: im.scale(s.tex // 2, s.tex // 2)
                f = os.path.join(TMP, im.name + '.png'); im.filepath_raw = f; im.file_format = 'PNG'; im.save(); im.pack(); imgs[kind] = im
            final = s._final(imgs)
            final.use_backface_culling = getattr(s, 'cull', True)
        for o in occ: bpy.data.objects.remove(o)
        # split back into parts
        src = {}
        if base:
            me = J.data; vals = [0] * len(me.polygons); me.attributes['pid'].data.foreach_get('value', vals); by = {}
            for i, v in enumerate(vals): by.setdefault(v, []).append(i)
            for p in base: src[p['i']] = (s._sub(J, by[p['i']], final, -50 * (p['chunk'] or 0) if chunks else 0), p)
            bpy.data.objects.remove(J)
        for p in kept: src[p['i']] = (p['o'].data, p); bpy.data.objects.remove(p['o'])
        inst = [(me, p, Mx(), p['chunk']) for me, p in src.values()] + [(src[i][0], src[i][1], m, ch) for ids, m, ch in s.dups for i in ids]
        res = []
        if chunks:
            groups = {}
            for me, p, m, ch in inst: groups.setdefault(ch, []).append((me, p, m))
            root = bpy.data.objects.new(s.name, None); bpy.context.collection.objects.link(root)
            for i, ch in enumerate(sorted(groups)):
                o = s._join([(me, m) for me, p, m in groups[ch]], f'chunk_{i}'); c = sum((V(b) for b in o.bound_box), V()) / 8; o.data.transform(Mx.Translation(-c)); o.location = c; o.parent = root; res.append(o)
            nt = kit.tris(res); info = [nt]
        else:
            o = s._join([(me, m) for me, p, m, ch in inst], s.name); res.append(o); nt = kit.tris([o]); info = [nt]; diag = o.dimensions.length
            for li, r in enumerate(lods):
                want = max(12, nt * r); L = []
                for me, p, m, ch in inst:
                    if p['lod'] is not None and p['lod'] <= li: continue
                    sz = max((V(v.co) for v in me.vertices), key=lambda x: 0) if 0 else s._dim(me); L.append((sz, me, m, p))
                L.sort(key=lambda x: -x[0]); n = len(L); lim = diag * (.012, .05)[li]; L = [x for x in L if x[0] > lim or x[3]['lod']]
                need = lambda q: sum(12 if len(x[1].polygons) <= 6 else max(10, s._nt(x[1]) * q) for x in L)
                q = 1.
                while need(q) > want and q > .1: q *= .85
                while need(q) > want * 1.5 and len(L) > 3 and L[-1][0] < diag * (.12, .4)[li]: L.pop()
                ob = s._join([(s._dec(me, max(q, 10 / max(1, s._nt(me)))) if len(me.polygons) > 6 else me, m) for sz, me, m, p in L], f'{s.name}_LOD{li + 1}', True); info.append(kit.tris([ob])); res.append(ob)
        for n, l in s.empties: e = bpy.data.objects.new(n, None); e.location = l; bpy.context.collection.objects.link(e); res.append(e)
        pts = [o.matrix_world @ V(c) for o in (res if chunks else res[:1]) if o.type == 'MESH' for c in o.bound_box] if not bpy.context.view_layer.update() else 0
        lo = [min(p[i] for p in pts) for i in range(3)]; hi = [max(p[i] for p in pts) for i in range(3)]; size = [round(hi[i] - lo[i], 2) for i in range(3)]; size = [size[0], size[2], size[1]]
        if chunks: res = [o.parent for o in res[:1]] + res
        path = os.path.join(OUT, s.name + '.glb'); kit.select(res)
        import io, contextlib
        with contextlib.redirect_stdout(io.StringIO()): bpy.ops.export_scene.gltf(filepath=path, export_format='GLB', use_selection=True, export_apply=True, export_yup=True, export_animations=False, export_image_format='WEBP', export_image_quality=quality, export_extras=False, export_cameras=False, export_lights=False)
        cols = [dict(size=[c[0][0], c[0][2], c[0][1]], pos=[c[1][0], c[1][2], -c[1][1]]) for c in col] if col else ([] if chunks else [dict(size=size, pos=[round((lo[0] + hi[0]) / 2, 3), round((lo[2] + hi[2]) / 2, 3), round(-(lo[1] + hi[1]) / 2, 3)])])
        catalog(dict(name=s.name, file=f'props/{s.name}.glb', size=size, tris=info[0], lodTris=info[1:], tags=tags.split(), notes=notes, collision=cols, **({'chunks': len([o for o in res if o.type == 'MESH'])} if chunks else {})))
        print(f'ASSET {s.name} tris {info} {size} {os.path.getsize(path) // 1024}KB bake {time.time() - t0:.0f}s', flush=True)
        if prev and '--noprev' not in sys.argv:
            for o in res:
                if '_LOD' in o.name: o.hide_render = True
            show = [o for o in res if o.type == 'MESH' and '_LOD' not in o.name]
            with contextlib.redirect_stdout(io.StringIO()): kit.preview('prop_' + s.name, show, size=(640, 520), views=views or ((-.9, -1.5, .55),), samples=20)
            if '--lod' in sys.argv and not chunks:
                for o in show: o.hide_render = True
                for o in res:
                    if o.name.endswith('_LOD1'): o.hide_render = False; o.location.x += 0
                    if o.name.endswith('_LOD2'): o.hide_render = False; o.location.x += size[0] * 1.2
                kit.preview('prop_' + s.name + '_lod', [o for o in res if '_LOD' in o.name], size=(640, 520), views=((-.9, -1.5, .55),), samples=12)
        return res
    def _nt(s, me): me.calc_loop_triangles(); return len(me.loop_triangles)
    def _dim(s, me):
        c = [v.co for v in me.vertices]; return (V([max(v[i] for v in c) for i in range(3)]) - V([min(v[i] for v in c) for i in range(3)])).length
    def _dec(s, me, q):
        o = bpy.data.objects.new('d', me); bpy.context.collection.objects.link(o); d = o.modifiers.new('d', 'DECIMATE'); d.ratio = q; dg = bpy.context.evaluated_depsgraph_get(); r = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); bpy.data.objects.remove(o); return r
    def _sub(s, J, polys, final, dz):
        bm = bmesh.new(); bm.from_mesh(J.data); keep = set(polys); bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.index not in keep], context='FACES'); me = bpy.data.meshes.new('s'); bm.to_mesh(me); bm.free(); me.materials.clear(); me.materials.append(final); me.polygons.foreach_set('material_index', [0] * len(me.polygons))
        if dz: me.transform(Mx.Translation((0, 0, dz)))
        return me
    def _join(s, items, name, cull=False):
        obs = []
        for me, m in items:
            c = me.copy(); c.transform(m)
            if m.determinant() < 0: c.flip_normals()
            if cull and 'hid' in c.attributes:
                bm = bmesh.new(); bm.from_mesh(c); h = bm.faces.layers.int['hid']; bmesh.ops.delete(bm, geom=[f for f in bm.faces if f[h]], context='FACES'); bm.to_mesh(c); bm.free()
            for a in ('tc', 'op', 'rnd', 'w', 'pid', 'hid'):
                if a in c.attributes: c.attributes.remove(c.attributes[a])
            if 'src' in c.uv_layers: c.uv_layers.remove(c.uv_layers['src'])
            o = bpy.data.objects.new('j', c); bpy.context.collection.objects.link(o); obs.append(o)
        kit.select(obs)
        if len(obs) > 1: bpy.ops.object.join()
        o = bpy.context.view_layer.objects.active; o.name = name; o.data.name = name; return o
    def _unwrap(s, J, margin):
        me = J.data; me.uv_layers.active = me.uv_layers['UVMap']; me.uv_layers['UVMap'].active_render = True; kit.select([J]); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0., correct_aspect=False, scale_to_bounds=False)
        from mathutils.bvhtree import BVHTree
        bpy.ops.object.mode_set(mode='OBJECT'); tv = [v.co.copy() for v in me.vertices]; tf = [tuple(p.vertices) for p in me.polygons]
        for o in s.occ:
            b0 = len(tv); tv += [o.matrix_world @ v.co for v in o.data.vertices]; tf += [tuple(i + b0 for i in p.vertices) for p in o.data.polygons]
        for p in s.parts:
            if p['keep'] and p['o'].data.materials[0].name == 'sign': b0 = len(tv); tv += [p['o'].matrix_world @ v.co for v in p['o'].data.vertices]; tf += [tuple(i + b0 for i in q.vertices) for q in p['o'].data.polygons]
        bvh = BVHTree.FromPolygons(tv, tf); rays = [V((math.sin(a) * math.cos(b), math.sin(a) * math.sin(b), math.cos(a))) for a, m in ((.25, 3), (.9, 6), (1.35, 7)) for b in [2 * pi * i / m for i in range(m)]]; hid = me.attributes.new('hid', 'INT', 'FACE')
        for p in me.polygons:
            n = p.normal; q = n.to_track_quat('Z', 'Y'); c = p.center; vis = False
            for pt in [c] + [c.lerp(me.vertices[i].co, .85) for i in list(p.vertices)[:8]]:
                if any(bvh.ray_cast(pt + n * .0008, q @ d, .7)[0] is None for d in rays): vis = True; break
            hid.data[p.index].value = 0 if vis else 1
        wa = me.attributes['w'].data
        for p in me.polygons:
            if hid.data[p.index].value: wa[p.index].value *= .2
        bpy.ops.object.mode_set(mode='EDIT'); bm = bmesh.from_edit_mesh(me); wl = bm.faces.layers.float['w']; uv = bm.loops.layers.uv['UVMap']
        for f in bm.faces:
            q = f[wl]
            if q != 1:
                for l in f.loops: l[uv].uv *= q
        bmesh.update_edit_mesh(me); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(rotate=True, rotate_method='CARDINAL', scale=True, margin_method='FRACTION', margin=margin, shape_method='AABB'); bpy.ops.object.mode_set(mode='OBJECT')
    def _final(s, im):
        m = kit.material(s.name, (1, 1, 1), .8); nt = m.node_tree; b = kit.principled(m); L = nt.links
        def tex(i): t = nt.nodes.new('ShaderNodeTexImage'); t.image = i; return t
        c, o, n = tex(im['C']), tex(im['O']), tex(im['N']); L.new(c.outputs[0], b.inputs['Base Color']); sp = nt.nodes.new('ShaderNodeSeparateColor'); L.new(o.outputs[0], sp.inputs[0]); L.new(sp.outputs[1], b.inputs['Roughness']); L.new(sp.outputs[2], b.inputs['Metallic'])
        nm = nt.nodes.new('ShaderNodeNormalMap'); L.new(n.outputs[0], nm.inputs['Color']); L.new(nm.outputs[0], b.inputs['Normal'])
        gr = bpy.data.node_groups.get('glTF Material Output') or bpy.data.node_groups.new('glTF Material Output', 'ShaderNodeTree')
        if not len(gr.interface.items_tree): gr.interface.new_socket('Occlusion', in_out='INPUT', socket_type='NodeSocketFloat')
        x = nt.nodes.new('ShaderNodeGroup'); x.node_tree = gr; L.new(sp.outputs[0], x.inputs[0]); return m

FRESH = M('wood', color=(.46, .33, .19), grey=0., crack=.4, dust=.15)

def catalog(e):
    f = os.path.join(OUT, 'catalog.json')
    with open(f + '.lock', 'w') as lk:
        fcntl.flock(lk, fcntl.LOCK_EX); d = json.load(open(f)) if os.path.exists(f) else []; d = [x for x in d if x['name'] != e['name']] + [e]; d.sort(key=lambda x: x['name']); open(f, 'w').write('[\n' + ',\n'.join(json.dumps(x) for x in d) + '\n]\n')
    os.remove(f + '.lock')

def planar(x0, z0, x1, z1, back=False, axis='x', only=None):
    """src mapping: lettering seen from the front (-Y) in the rectangle; back=True also on the rear."""
    def f(co, n):
        if axis == 'x':
            if n.y < -.15: return ((co.x - x0) / (x1 - x0), (co.z - z0) / (z1 - z0))
            if back and n.y > .15: return ((-co.x - x0) / (x1 - x0), (co.z - z0) / (z1 - z0))
        elif axis == 'y':
            if n.x > .15: return ((co.y - x0) / (x1 - x0), (co.z - z0) / (z1 - z0))
            if back and n.x < -.15: return ((-co.y - x0) / (x1 - x0), (co.z - z0) / (z1 - z0))
        elif axis == 'z':
            if n.z > .3: return ((co.x - x0) / (x1 - x0), (co.y - z0) / (z1 - z0))
        return None
    return f

# --- lettering drawn with PIL
FN = '/usr/share/fonts/truetype/'; FONTS = dict(sans=FN + 'freefont/FreeSansBold.ttf', serif=FN + 'freefont/FreeSerifBold.ttf', slab=FN + 'dejavu/DejaVuSerif-Bold.ttf', italic=FN + 'freefont/FreeSerifBoldItalic.ttf', gothic=FN + 'liberation/LiberationSans-Bold.ttf', stencil=FN + 'liberation/LiberationMono-Bold.ttf', oblique=FN + 'freefont/FreeSansBoldOblique.ttf')
class Art:
    """Transparent (or filled) canvas; px coordinates from the top left."""
    def __init__(s, w, h, bg=None):
        from PIL import Image, ImageDraw
        s.w, s.h = w, h; s.im = Image.new('RGBA', (w, h), bg or (0, 0, 0, 0)); s.d = ImageDraw.Draw(s.im)
    def text(s, t, cx, cy, h, font='sans', fill=(20, 20, 20), w=None, stroke=0, sfill=None, shadow=None, spacing=0):
        """Text centred at cx,cy with cap height h, stretched to width w if given."""
        from PIL import Image, ImageDraw, ImageFont
        f = ImageFont.truetype(FONTS[font], 200); W = int(sum(f.getlength(c) + spacing * 200 for c in t)) + 80; L = Image.new('L', (W, 320), 0); S = Image.new('L', (W, 320), 0); d = ImageDraw.Draw(L); d2 = ImageDraw.Draw(S); x = 40
        if spacing == 0: d.text((40, 40), t, 255, f); d2.text((40, 40), t, 255, f, stroke_width=int(stroke))
        else:
            for c in t: d.text((x, 40), c, 255, f); d2.text((x, 40), c, 255, f, stroke_width=int(stroke)); x += f.getlength(c) + spacing * 200
        cap = f.getbbox('H'); bb = L.getbbox(); k = h / (cap[3] - cap[1]); nw = int(w or (bb[2] - bb[0]) * k); box = (bb[0] - stroke, 40 + cap[1] - 60, bb[2] + stroke, min(320, 40 + cap[3] + 60)); sx = nw / (bb[2] - bb[0])
        siz = (max(1, int((box[2] - box[0]) * sx)), max(1, int((box[3] - box[1]) * k))); L = L.crop(box).resize(siz, Image.LANCZOS); S = S.crop(box).resize(siz, Image.LANCZOS); p = (int(cx - siz[0] / 2), int(cy - siz[1] / 2))
        def put(m, col, q): s.im.paste(Image.new('RGBA', siz, (*col, 255)), q, m)
        if shadow: put(S if stroke else L, shadow[0], (p[0] + shadow[1], p[1] + shadow[1]))
        if stroke: put(S, sfill, p)
        put(L, fill, p); return s
    def bpy(s, name):
        f = os.path.join(TMP, 'art_' + name + '.png'); s.im.save(f); im = bpy.data.images.load(f, check_existing=False); im.pack(); return im

def run(table):
    """python script.py [names...] builds all or the named assets."""
    a = [x for x in sys.argv[1:] if not x.startswith('--')]; bad = 0
    for n, f in table.items():
        if a and n not in a: continue
        try: f()
        except Exception as e: import traceback; traceback.print_exc(); bad += 1; print('FAILED', n, flush=True)
    sys.exit(1 if bad else 0)
