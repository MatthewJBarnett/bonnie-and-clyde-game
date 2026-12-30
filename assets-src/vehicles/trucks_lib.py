"""Geometry helpers and the bake/export pipeline for trucks, service cars and farm vehicles.
Blender axes: Z up, metres, front faces -Y, +X is the driver's (left) side."""
import bpy, bmesh, math, os, sys, json, numpy as np
from mathutils import Vector as V, Matrix as M
import kit, trucks_mat as TM
from trucks_mat import style, flat, spec, SPEC
pi = math.pi; HP = pi / 2
PARTS = []; CUR = {'node': 'body', 'lod': None, 'uv': 1.}; PIV = {}; PAR = {}; EMPTY = {}; WHEELS = []
FLAT = ('glass', 'light_', 'plate', 'decal', 'siren_light')
lerp = lambda a, b, t: a + (b - a) * t
def mat(st): return flat(st) if st.startswith(FLAT) else style(st)

class at:
    """with at(node='door_fl', uv=.5, lod=1): parts made inside get these tags. lod: 1 = close-up only, 2 = also in LOD1."""
    def __init__(s, **k): s.k = k
    def __enter__(s): s.o = dict(CUR); CUR.update(s.k)
    def __exit__(s, *a): CUR.clear(); CUR.update(s.o)

class Part:
    def __init__(s, me, reg=True): s.me = me; s.node = CUR['node']; s.lod = CUR['lod']; s.uv = CUR['uv']; s.dups = []; reg and PARTS.append(s)
    def dup(s, *ms, node=None):
        for m in ms: s.dups.append((m, node or s.node))
        return s
    def move(s, *d, node=None): return s.dup(M.Translation(d), node=node)
    def mir(s, node=None):
        """Mirrored copy across the centre line, of the part and of its copies."""
        F = M.Scale(-1, 4, (1, 0, 0)); sw = lambda n: node or (n[:-1] + 'r' if n[-2:] in ('_l', 'fl', 'rl') else n)
        s.dups += [(F, sw(s.node))] + [(F @ m, sw(n)) for m, n in s.dups]; return s
    def copy(s): p = Part(s.me.copy()); p.node, p.lod, p.uv = s.node, s.lod, s.uv; return p
    def drop(s): PARTS.remove(s); return s
    def xf(s, m): s.me.transform(m); (m.determinant() < 0) and s.me.flip_normals(); return s

def tobj(me): o = bpy.data.objects.new('t', me); bpy.context.collection.objects.link(o); return o
def domod(p, typ, **k):
    o = tobj(p.me); m = o.modifiers.new('m', typ)
    for a, v in k.items(): setattr(m, a, v)
    dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); bpy.data.objects.remove(o); p.me = me; return p
def frombm(bm, st, ref=None, recalc=True):
    if recalc: bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if ref is not None:
        r = V(ref)
        if sum((f.calc_center_median() - r).dot(f.normal) * f.calc_area() for f in bm.faces) < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces)
    me = bpy.data.meshes.new('p'); bm.to_mesh(me); bm.free()
    for s in ([st] if isinstance(st, str) else st): me.materials.append(mat(s))
    return Part(me)
def raw(vs, fs, st, ref=None, thick=0, inner=None, weld=True):
    bm = bmesh.new(); b = [bm.verts.new(v) for v in vs]
    for f in fs:
        g = []
        for i in f:
            if b[i] not in g: g.append(b[i])
        if len(g) > 2:
            try: bm.faces.new(g)
            except ValueError: pass
    if weld: bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    p = frombm(bm, st, ref)
    if thick:
        if inner: p.me.materials.append(mat(inner))
        domod(p, 'SOLIDIFY', thickness=thick, offset=-1, use_even_offset=False, material_offset=1 if inner else 0)
    return p
def grid(rows, st, wrap=False, ref=None, thick=0, inner=None, cap=False):
    n = len(rows[0]); vs = [v for r in rows for v in r]; fs = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(len(rows) - 1) for j in range(n if wrap else n - 1)]
    if cap: fs += [tuple(range(n)), tuple((len(rows) - 1) * n + j for j in range(n))]
    return raw(vs, fs, st, ref, thick, inner)
def box(x, y, z, sx, sy, sz, st, bev=.008, seg=1, rot=None, taper=None):
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
    for v in bm.verts:
        k = taper if taper and v.co.z > 0 else (1, 1); v.co = V((v.co.x * sx * k[0], v.co.y * sy * k[1], v.co.z * sz))
    if bev: bmesh.ops.bevel(bm, geom=list(bm.edges), offset=min(bev, .45 * min(sx, sy, sz)), segments=seg, profile=.5, affect='EDGES')
    m = M.Translation((x, y, z))
    if rot:
        from mathutils import Euler; m = m @ Euler(rot).to_matrix().to_4x4()
    bmesh.ops.transform(bm, matrix=m, verts=bm.verts); return frombm(bm, st)
def bar(a, b, w, h, st, bev=.006, up=(0, 0, 1)):
    """Square-section member from a to b: w across, h along 'up'."""
    a, b = V(a), V(b); t = b - a; L = t.length; t.normalize(); s = t.cross(V(up))
    if s.length < 1e-3: s = t.cross(V((1, 0, 0)))
    s.normalize(); u = s.cross(t); p = box(0, 0, 0, w, L, h, st, bev); return p.xf(M.Translation((a + b) / 2) @ M((s, t, u)).transposed().to_4x4())
def smooth(pts, n=4):
    P = [V(p) for p in pts]; out = []
    for i in range(len(P) - 1):
        a, b, c, d = P[max(0, i - 1)], P[i], P[i + 1], P[min(len(P) - 1, i + 2)]
        for k in range(n): t = k / n; out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return out + [P[-1]]
def sweep(pts, prof, st, up=None, closed=False, cap=True):
    """Sweeps a closed 2D profile [(side,up)] along pts; prof may be a function of t in 0..1."""
    P = [V(p) for p in pts]; n = len(P); rows = []; u = None
    for i, p in enumerate(P):
        t = (P[(i + 1) % n] - P[i - 1]) if closed else (P[min(n - 1, i + 1)] - P[max(0, i - 1)]); t.normalize()
        if up is not None: s = t.cross(V(up)).normalized(); w = s.cross(t)
        else:
            if u is None: u = V((0, 0, 1)) if abs(t.z) < .9 else V((1, 0, 0))
            s = t.cross(u).normalized(); w = s.cross(t); u = w
        q = prof(i / (n - 1)) if callable(prof) else prof; rows.append([p + s * a + w * b for a, b in q])
    if closed: rows.append(rows[0])
    return grid(rows, st, wrap=True, cap=cap and not closed)
def circ(r, n): return [(math.cos(2 * pi * i / n) * r, math.sin(2 * pi * i / n) * r) for i in range(n)]
def rod(pts, r, st, n=8, sm=0, closed=False, cap=True):
    p = smooth(pts, sm) if sm else pts; return sweep(p, (lambda t: circ(r(t), n)) if callable(r) else circ(r, n), st, closed=closed, cap=cap)
def basis(axis):
    a = {'x': V((1, 0, 0)), 'y': V((0, 1, 0)), 'z': V((0, 0, 1)), '-y': V((0, -1, 0)), '-x': V((-1, 0, 0))}[axis] if isinstance(axis, str) else V(axis).normalized()
    u = V((0, 0, 1)) if abs(a.z) < .9 else V((1, 0, 0)); s = u.cross(a).normalized(); return a, s, a.cross(s)
def lathe(prof, pos, axis, n, st, sx=1., closed=False, arc=None):
    """prof [(radius, height along axis)]."""
    a, s, u = basis(axis); o = V(pos); m = n if arc is None else n + 1; A = [(arc[0] + (arc[1] - arc[0]) * i / n) if arc else 2 * pi * i / n for i in range(m)]
    pr = prof + [prof[0]] if closed else prof; rows = [[o + a * h + (s * math.cos(t) * sx + u * math.sin(t)) * r for t in A] for r, h in pr]; return grid(rows, st, wrap=arc is None)
def cyl(pos, axis, r, h, st, n=12, bev=.004): b = min(bev, r * .4, h * .4); return lathe([(0, -h / 2), (r - b, -h / 2), (r, -h / 2 + b), (r, h / 2 - b), (r - b, h / 2), (0, h / 2)], pos, axis, n, st)
def rr(u0, u1, v0, v1, r, n=4):
    out = []
    for cx, cy, a in ((u1 - r, v1 - r, 0), (u0 + r, v1 - r, 1), (u0 + r, v0 + r, 2), (u1 - r, v0 + r, 3)): out += [(cx + r * math.cos((a + i / n) * HP), cy + r * math.sin((a + i / n) * HP)) for i in range(n + 1)]
    return out
def prism(axis, outline, a0, a1, st='dark', bev=0, holes=()):
    f = {'x': lambda u, v, w: (w, u, v), 'y': lambda u, v, w: (u, w, v), 'z': lambda u, v, w: (u, v, w)}[axis]; bm = bmesh.new(); es = []
    for ol in (outline, *holes):
        vs = [bm.verts.new(f(u, v, a0)) for u, v in ol]; es += [bm.edges.new((vs[i - 1], vs[i])) for i in range(len(vs))]
    if holes: bmesh.ops.triangle_fill(bm, edges=es, use_beauty=True)
    else: bm.faces.new(bm.verts)
    ex = bmesh.ops.extrude_face_region(bm, geom=list(bm.faces)); bmesh.ops.translate(bm, vec=f(0, 0, a1 - a0), verts=[v for v in ex['geom'] if isinstance(v, bmesh.types.BMVert)])
    if bev:
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bmesh.ops.dissolve_limit(bm, angle_limit=.01, verts=bm.verts, edges=bm.edges); bmesh.ops.bevel(bm, geom=[e for e in bm.edges if e.is_manifold and e.calc_face_angle(0) > .7], offset=bev, segments=1, profile=.5, affect='EDGES')
    return frombm(bm, st)
def cut(p, cutters, op='DIFFERENCE'):
    """Boolean with one or more cutter parts (consumed)."""
    bm = bmesh.new()
    for c in cutters: c.drop(); bm.from_mesh(c.me)
    me = bpy.data.meshes.new('c'); bm.to_mesh(me); bm.free()
    for m in cutters[0].me.materials: me.materials.append(m)
    o = tobj(me); domod(p, 'BOOLEAN', object=o, operation=op, solver='EXACT', material_mode='TRANSFER', use_self=len(cutters) > 1); bpy.data.objects.remove(o); return p
def split(p, cutter_fn, node, pivot, gap=.004):
    """Takes the piece inside cutter_fn(grow) out of p as its own node, leaving a real panel gap."""
    d = p.copy(); d.node = node; d.dups = []; cut(d, [cutter_fn(0)], 'INTERSECT'); cut(p, [cutter_fn(gap)]); PIV[node] = V(pivot); return d
def curve(ks):
    def f(t):
        if t <= ks[0][0]: return ks[0][1]
        for (a, x), (b, y) in zip(ks, ks[1:]):
            if t <= b: s = (t - a) / (b - a); s = s * s * (3 - 2 * s); return lerp(x, y, s)
        return ks[-1][1]
    return f
def sup(w, z0, z1, n=3., N=10):
    """Half arch from (w,z0) over to (0,z1)."""
    return [(w * math.cos(i / N * HP) ** (2 / n) if i < N else 0., z0 + (z1 - z0) * math.sin(i / N * HP) ** (2 / n)) for i in range(N + 1)]
def full(half): return half + [(-x, z) for x, z in reversed(half[:-1])]

class Body:
    """Coachbuilt box: straight or curved plan, tumblehome, rounded corners and roof. x(y,z) gives the side surface."""
    def __init__(s, y0, y1, W, z0, belt, top, tum=.05, low=.03, r=.14, crown=.05, rf=.05, rr=.18, rake=.05, rake2=0., kf=.6, kr=.6, ny=.16, thick=.028):
        s.__dict__.update({k: v for k, v in locals().items() if k != 's'}); s.W = W if callable(W) else (lambda y: W); s.top = top if callable(top) else (lambda y: top)
        a = [i * HP / 5 for i in range(6)]; ys = [y0 + rf * (1 - math.cos(q)) for q in a]; e = [y1 - rr * (1 - math.cos(q)) for q in reversed(a)]; n = max(1, round((e[0] - ys[-1]) / ny)); s.ys = ys + [lerp(ys[-1], e[0], i / n) for i in range(1, n)] + e
    def inset(s, y):
        q = 0.
        for d, r in ((y - s.y0, s.rf), (s.y1 - y, s.rr)):
            if r and d < r: q += r - math.sqrt(max(0, r * r - (r - max(d, 0)) ** 2))
        return q
    def zt(s, y): return s.top(y) - s.inset(y) * (s.kf if y < (s.y0 + s.y1) / 2 else s.kr)
    def x(s, y, z):
        w = s.W(y) - s.inset(y); zt = s.zt(y) - s.r
        return w - s.low * ((s.belt - z) / (s.belt - s.z0)) ** 2 if z <= s.belt else w - s.tum * (min(z, zt) - s.belt) / (zt - s.belt)
    def sy(s, y, z): # slope of the windscreen and tail
        k = max(0, z - s.belt); return y + s.rake * k * max(0, 1 - (y - s.y0) / .6) - s.rake2 * k * max(0, 1 - (s.y1 - y) / .6)
    def roof(s, x, y): X = s.x(y, 9) - s.r; return s.zt(y) + s.crown * (1 - min(1, abs(x) / X) ** 2)
    def half(s, y):
        zt = s.zt(y) - s.r; zs = [lerp(s.z0, s.belt, i / 4) for i in range(5)] + [lerp(s.belt, zt, i / 4) for i in range(1, 5)]; o = [(s.x(y, z), z) for z in zs]; X = o[-1][0] - s.r
        o += [(X + s.r * math.cos(i / 5 * HP), zt + s.r * math.sin(i / 5 * HP)) for i in range(1, 6)]; return o + [(X * k, s.roof(X * k, y)) for k in (.75, .5, .25, 0)]
    def shell(s, st='paint', inner='liner', floor=False):
        rows = [[V((x, s.sy(y, z), z)) for x, z in full(s.half(y))] for y in s.ys]; n = len(rows[0]); m = len(rows); vs = [v for r in rows for v in r]; fs = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(m - 1) for j in range(n - 1)]
        for b in (0, (m - 1) * n): fs += [(b + j, b + j + 1, b + n - 2 - j, b + n - 1 - j) for j in range(n // 2)]
        return raw(vs, fs, st, (0, (s.y0 + s.y1) / 2, (s.z0 + s.belt) / 2), s.thick, inner)
    def line(s, y0, y1, z, off=0., n=8): return [V((s.x(y, z) + off, s.sy(y, z), z)) for y in [lerp(y0, y1, i / n) for i in range(n + 1)]]
    def panel(s, y0, y1, z0, z1, st, off=.004, nu=4, nv=2, side=1, uv=True):
        """Patch that follows the side, for signs and appliques. UV runs so that text reads correctly from outside."""
        return patch(lambda u, v: (side * (s.x(yy(u, y0, y1, side), lerp(z0, z1, v)) + off), s.sy(yy(u, y0, y1, side), lerp(z0, z1, v)), lerp(z0, z1, v)), st, nu, nv, (0, (y0 + y1) / 2, z0))
    def glass(s, y0, y1, z0, z1, off=-.014, node='glass_l', side=1, g=.012):
        with at(node=node): return patch(lambda u, v: (side * (s.x(lerp(y0 - g, y1 + g, u), lerp(z0 - g, z1 + g, v)) + off), s.sy(lerp(y0 - g, y1 + g, u), lerp(z0 - g, z1 + g, v)), lerp(z0 - g, z1 + g, v)), 'glass', 2, 1, (0, (y0 + y1) / 2, (z0 + z1) / 2))
yy = lambda u, y0, y1, side: lerp(y0, y1, u) if side > 0 else lerp(y1, y0, u)
def patch(f, st, nu=1, nv=1, ref=None):
    """Grid of f(u,v) with a 0..1 UV map."""
    bm = bmesh.new(); L = bm.loops.layers.uv.new('UVMap'); g = [[bm.verts.new(f(i / nu, j / nv)) for j in range(nv + 1)] for i in range(nu + 1)]
    for i in range(nu):
        for j in range(nv):
            q = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]; F = bm.faces.new([g[a][b] for a, b in q])
            for l, (a, b) in zip(F.loops, q): l[L].uv = (a / nu, b / nv)
    bm.normal_update()
    if ref is not None and sum((F.calc_center_median() - V(ref)).dot(F.normal) for F in bm.faces) < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces)
    return frombm(bm, st, recalc=False)
def flatsign(st, c, w, h, normal='-y', off=0):
    """Rectangle with readable UVs. normal: '-y' (front), 'y' (back), 'x', '-x'."""
    x, y, z = c; f = {'-y': lambda u, v: (x + (u - .5) * w, y, z + (v - .5) * h), 'y': lambda u, v: (x - (u - .5) * w, y, z + (v - .5) * h), 'x': lambda u, v: (x, y + (u - .5) * w, z + (v - .5) * h), '-x': lambda u, v: (x, y - (u - .5) * w, z + (v - .5) * h)}[normal]; r = {'-y': (0, 1, 0), 'y': (0, -1, 0), 'x': (-1, 0, 0), '-x': (1, 0, 0)}[normal]; return patch(f, st, 1, 1, V(c) + V(r))

def fender(st, path, xi, xo, crown=.05, lip=.07, lipi=.03, thick=.004, nx=7, sm=3, inner='chassis', bead=True, mir=True, p=2.4):
    """Pressed mudguard: path [(y,z)] front to back; xi, xo numbers or functions of 0..1."""
    P = [V((0, y, z)) for y, z in path]; P = smooth(P, sm) if sm else P; n = len(P); fi = xi if callable(xi) else (lambda t: xi); fo = xo if callable(xo) else (lambda t: xo); rows = []; edge = []
    for i, q in enumerate(P):
        t = (P[min(n - 1, i + 1)] - P[max(0, i - 1)]).normalized(); N = V((0, -t.z, t.y)); a, b = fi(i / (n - 1)), fo(i / (n - 1)); r = [V((a, 0, 0)) + q - N * (crown * .5 + lipi)]
        for j in range(nx): u = j / (nx - 1); r.append(V((lerp(a, b, u), 0, 0)) + q + N * crown * ((1 - abs(2 * u - 1) ** p) - .5))
        r += [V((b + .004, 0, 0)) + q - N * (crown * .5 + lip * .5), V((b, 0, 0)) + q - N * (crown * .5 + lip)]; rows.append(r); edge.append(r[-1])
    c = sum(P, V()) / n; f = grid(rows, st, ref=(c.x + (fi(.5) + fo(.5)) / 2, c.y, c.z - .5), thick=thick, inner=inner); out = [f]
    if bead: out.append(rod(edge, .007, st, 5))
    if mir: [o.mir() for o in out]
    return f

# ---------- running gear ----------
def tyre(h, r, w, rim, st='tread', n=30, nt=30):
    x, y, z = h; name = f'tread_{len(SPEC)}'; spec(name, **{**SPEC['tread'], 'hub': h, 'r': r, 'w': w, 'n': nt}); a = w / 2; H = r - rim
    pr = [(rim, -a * .62), (rim + H * .10, -a * .80), (rim + H * .34, -a * .99), (rim + H * .58, -a), (r - H * .20, -a * .90), (r - .016, -a * .74), (r - .004, -a * .52), (r, 0)]; pr += [(q, -b) for q, b in reversed(pr[:-1])]
    p = lathe(pr, h, 'x', n, name); p.uv = 1.5; return p
def wheel_disc(h, r, w, rim, dish=.03, st='wheel', nh=6, hub='nickel', cap=.055, lugs=6, back=True, hr=.016):
    """Pressed steel wheel, outside face towards +x."""
    x, y, z = h; a = w / 2; n = 30; R = rim
    lathe([(R - .012, -a * .72), (R + .010, -a * .78), (R + .012, -a * .66), (R - .020, -a * .55), (R - .034, 0), (R - .020, a * .55), (R + .012, a * .66), (R + .010, a * .78), (R - .014, a * .70), (R - .044, 0), (R - .012, -a * .72)], h, 'x', n, st)
    d = lathe([(R - .034, a * .10), (R - .055, a * .22 + .01), (R * .72, a * .22 + dish), (R * .52, a * .22 + dish * .7), (R * .46, a * .22 + dish * .2), (.02, a * .22 + dish * .2), (.02, a * .22 + dish * .2 - .01), (R * .45, a * .22 + dish * .2 - .010), (R * .51, a * .22 + dish * .7 - .012), (R * .71, a * .22 + dish - .012), (R - .058, a * .1), (R - .036, a * .05)], h, 'x', n, st)
    if nh: cut(d, [prism('x', [(y + math.cos(t) * R * .79 + math.cos(q) * hr * math.cos(t) - math.sin(q) * hr * 2.1 * math.sin(t), z + math.sin(t) * R * .79 + math.cos(q) * hr * math.sin(t) + math.sin(q) * hr * 2.1 * math.cos(t)) for q in [i * pi / 5 for i in range(10)]], x - .2, x + .2) for t in [2 * pi * i / nh for i in range(nh)]])
    f = x + a * .22 + dish * .2; lathe([(R * .33, 0), (R * .32, .02), (cap, .03), (cap, .055), (cap * .85, .068), (cap * .4, .076), (0, .077)], (f, y, z), 'x', 18, hub)
    with at(lod=1):
        for i in range(lugs):
            t = 2 * pi * i / lugs; q = cyl((f + .008, y + math.cos(t) * R * .40, z + math.sin(t) * R * .40), 'x', .012, .022, 'steel', 6, .003)
            if i == 0: L0 = q
            else: L0.dup(M.Translation(V((0, y, z))) @ M.Rotation(t, 4, 'X') @ M.Translation(V((0, -y, -z)))); q.drop()
        cyl((x + a * .5, y + R * .84, z), 'x', .005, .05, 'brass', 5)
    if back: lathe([(0, -a * .5), (R * .78, -a * .5), (R * .80, -a * .3), (R * .80, a * .02), (R * .74, a * .06), (0, a * .06)], h, 'x', 20, 'iron')
def spokes(h, n, r0, r1, a, st, maker):
    """Radial copies of one spoke made by maker() at angle 0 (pointing to +y)."""
    p = maker(); x, y, z = h
    for i in range(1, n): p.dup(M.Translation((0, y, z)) @ M.Rotation(2 * pi * i / n, 4, 'X') @ M.Translation((0, -y, -z)))
    return p
def rimring(h, R, w, st):
    a = w / 2; return lathe([(R - .010, -a * .72), (R + .012, -a * .78), (R + .012, -a * .62), (R - .016, -a * .5), (R - .026, 0), (R - .016, a * .5), (R + .012, a * .62), (R + .012, a * .78), (R - .010, a * .72), (R - .036, a * .3), (R - .036, -a * .3)], h, 'x', 30, st, closed=True)
def wheel_wire(h, r, w, rim, st='wheel', n=20, hub='nickel', hr=.055, rs=.0045, drum=True, wide=.05, cap=True):
    x, y, z = h; rimring(h, rim, w, st)
    for s, off in ((1, 0), (-1, .5)):
        def mk(s=s, off=off):
            t0 = 2 * pi * off / n; t1 = t0 + .35; return rod([(x + s * wide, y + math.cos(t1) * hr, z + math.sin(t1) * hr), (x + s * .006, y + math.cos(t0) * (rim - .03), z + math.sin(t0) * (rim - .03))], rs, st, 4, cap=False)
        spokes(h, n, 0, 0, 0, st, mk)
    lathe([(0, wide + .035), (hr * .55, wide + .03), (hr * .72, wide + .01), (hr * .8, wide - .005), (hr * 1.05, wide - .008), (hr * 1.05, wide - .02), (hr * .62, .02), (hr * .62, -.02), (hr * 1.05, -wide + .02), (hr * 1.05, -wide), (0, -wide)], h, 'x', 16, hub)
    if drum: lathe([(0, -w * .55), (rim * .74, -w * .55), (rim * .76, -w * .4), (rim * .76, -.012), (rim * .70, -.006), (0, -.006)], h, 'x', 20, 'iron')
def wheels4(fy, ry, tf, tr, r, front, rear=None, rr_=None):
    """Builds the front wheel at (tf,fy,r) and the rear wheel at (tr,ry,rr_) and registers all four."""
    h = (tf, fy, r)
    with at(node='wheel_fl'): front(h)
    PIV['wheel_fl'] = V(h); WHEELS.append(('wheel_fr', 'wheel_fl', V((-tf, fy, r)))); h2 = (tr, ry, rr_ or r)
    if rear:
        with at(node='wheel_rl'): rear(h2)
        PIV['wheel_rl'] = V(h2)
    else: WHEELS.append(('wheel_rl', 'wheel_fl', V(h2)))
    WHEELS.append(('wheel_rr', 'wheel_rl' if rear else 'wheel_fl', V((-h2[0], ry, h2[2]))))

def leaf(x, y, z, L, n=5, drop=.10, w=.055, st='chassis'):
    """Semi-elliptic leaf spring, eyes at height z, belly at z-drop."""
    for i in range(n):
        k = 1 - i * .17; q = []
        for j in range(9): t = (j / 8 * 2 - 1) * k; q.append((x, y + t * L / 2, z - drop * (1 - t * t) - i * .009))
        sweep(q, [(-w / 2, -.004), (w / 2, -.004), (w / 2, .004), (-w / 2, .004)], st, up=(0, 0, 1)).mir()
    for s in (-1, 1): box(x, y + s * .05, z - drop - n * .0045, w + .02, .016, n * .009 + .03, 'iron', .003).mir()
    for s in (-1, 1): cyl((x, y + s * L / 2, z), 'x', .02, w + .02, st, 8).mir()
def chassis(y0, y1, zt, fy, ry, wr, tf, tr, w=.36, h=.15, cross=(), diff=.17, ex=None, tank=None, axz=0, engine=None, uv=.55):
    """Ladder frame, axles, springs, driveline and exhaust. zt: top of the rails."""
    with at(uv=uv, lod=2):
        kick = curve([(y0, zt - .05), (fy + .35, zt - .05), (fy + .9, zt), (y1, zt)]); ys = [y0, fy - .1, fy + .3, fy + .6, fy + .9, lerp(fy, ry, .6), y1]
        sweep([(w, y, kick(y) - h / 2) for y in ys], lambda t: [(-.024, -h * .5), (.024, -h * .5), (.024, -h * .5 + .008), (-.012, -h * .5 + .008), (-.012, h * .5 - .008), (.024, h * .5 - .008), (.024, h * .5), (-.024, h * .5)], 'chassis', up=(0, 0, 1)).mir()
        for y in (y0 + .05, lerp(fy, ry, .45), ry - .3, ry + .3, y1 - .04, *cross): box(0, y, kick(y) - h / 2, w * 2 - .03, .07, h * .8, 'chassis', .008)
        sweep([(-tf + .06, fy, wr), (-.5, fy, wr), (-.36, fy, wr - .05), (.36, fy, wr - .05), (.5, fy, wr), (tf - .06, fy, wr)], [(-.022, -.03), (.022, -.03), (.022, -.018), (.008, -.012), (.008, .012), (.022, .018), (.022, .03), (-.022, .03), (-.022, .018), (-.008, .012), (-.008, -.012), (-.022, -.018)], 'chassis', up=(0, 0, 1))
        rod([(-tf + .10, fy + .16, wr - .03), (tf - .10, fy + .16, wr - .03)], .013, 'iron', 6)
        lathe([(0, -tr + .06), (.045, -tr + .06), (.045, -.22), (.075, -.17), (diff, -.06), (diff, .06), (.075, .17), (.045, .22), (.045, tr - .06), (0, tr - .06)], (0, ry, wr), 'x', 12, 'chassis')
        leaf(w + .02, fy, zt - .10, .92, 4, max(.05, zt - .13 - wr)); leaf(w + .06, ry, zt - .07, 1.15, 6, max(.05, zt - .13 - wr))
        rod([(0, ry - .12, wr), (0, lerp(fy, ry, .42), wr + .10)], .036, 'chassis', 8); box(0, lerp(fy, ry, .36), wr + .12, .26, .42, .28, 'iron', .05, 2)
        if ex:
            x, ye = ex; rod([(x * .55, fy + .75, zt - .02), (x * .8, fy + 1.0, zt - .2), (x, fy + 1.3, zt - .26), (x, ye, zt - .26)], .026, 'rust', 8, sm=3); lathe([(0, -.36), (.05, -.36), (.075, -.33), (.075, .33), (.05, .36), (0, .36)], (x, lerp(fy, ry, .55), zt - .26), 'y', 12, 'rust'); EMPTY['exhaust'] = V((x, ye + .02, zt - .26))
    if engine:
        y, z, L = engine
        with at(uv=.5, lod=1):
            box(0, y, z, .24, L, .30, 'iron', .02); box(0, y, z + .19, .22, L * .98, .08, 'iron', .015); box(0, y, z - .20, .28, L * .9, .12, 'chassis', .03)
            for i in range(4): cyl((.05, y - L * .36 + i * L * .24, z + .25), 'z', .011, .06, 'white', 6)
            box(-.17, y, z + .08, .08, L * .8, .09, 'rust', .02); box(-.20, y + .05, z - .05, .12, .13, .18, 'iron', .03, 2); cyl((.19, y - L * .2, z + .05), 'y', .055, .2, 'iron', 10); cyl((0, y - L * .5 - .03, z + .05), 'y', .07, .05, 'steel', 12)
            for k in range(2): box(0, y - L * .5 - .07, z + .05, .42, .008, .07, 'steel', .002, rot=(.35, k * HP, 0)); 

# ---------- front end ----------
def radiator(y, w, z0, z1, n=3.2, st='nickel', rim=.035, depth=.10, bars=0, bst='nickel', badge='nickel', hbars=0, cap=True, rake=0.):
    o = full(sup(w, z0, z1, n, 12)); i = full(sup(w - rim, z0 + rim * 1.2, z1 - rim * 1.25, n, 12)); f = lambda P, d, g=0: [V((a * (1 - g), y + d + rake * (b - z0), b)) for a, b in P]
    grid([f(i, .030), f(i, .004), f([(lerp(a[0], b[0], .5), lerp(a[1], b[1], .5)) for a, b in zip(o, i)], -.012), f(o, .002), f(o, depth)], st, wrap=True, ref=(0, y + depth / 2, (z0 + z1) / 2))
    c = f(i, .028); raw(c, [tuple(range(len(c)))], 'core', (0, y + 1, z0))
    with at(lod=1):
        for k in range(bars): x = lerp(-w + rim * 1.5, w - rim * 1.5, k / (bars - 1)); zt = z0 + rim + (z1 - z0 - rim * 2.1) * max(0, 1 - (abs(x) / (w - rim)) ** n) ** (1 / n); box(x, y + .012, (z0 + rim + zt) / 2, .006, .008, zt - z0 - rim, bst, 0)
        for k in range(hbars): z = lerp(z0 + rim * 1.6, z1 - rim * 2.6, k / (hbars - 1)); X = (w - rim) * max(0, 1 - ((z - z0) / (z1 - z0)) ** n) ** (1 / n); box(0, y + .010, z, X * 2, .010, .010, bst, .003)
        if badge: lathe([(0, -.012), (.022, -.010), (.026, 0)], (0, y - .008, z1 - rim * .9), 'y', 12, badge, sx=1.5)
    if cap: lathe([(.034, 0), (.036, .012), (.030, .022), (.018, .028), (.014, .05), (.03, .06), (.03, .07), (0, .075)], (0, y + depth * .45, z1 - .004), 'z', 12, st)
def hood(y0, y1, a, b, n0=3.2, n1=3.4, louv=16, lz=(.85, 1.08), st='paint', lst=None, side=.0, vent=None):
    """a, b = (w, z0, z1) at the front and back. Own node, hinged at the cowl."""
    A, C = sup(*a, n0, 12), sup(*b, n1, 12); N = 7
    def pt(t, j): return (lerp(A[j][0], C[j][0], t), lerp(y0, y1, t), lerp(A[j][1], C[j][1], t) + math.sin(t * pi) * .006)
    with at(node='hood'):
        F = lambda t: [pt(t, j) for j in range(13)] + [(-x, y, z) for x, y, z in [pt(t, j) for j in range(11, -1, -1)]]
        grid([F(i / N) for i in range(N + 1)], st, ref=(0, (y0 + y1) / 2, a[1]), thick=.006, inner='inner')
        with at(lod=1):
            rod([(0, y0 + .005, a[2] + .003), (0, (y0 + y1) / 2, (a[2] + b[2]) / 2 + .009), (0, y1 - .005, b[2] + .003)], .0065, 'nickel', 6)
            def sx(y, z):
                t = (y - y0) / (y1 - y0); w, zl, zh = [lerp(a[i], b[i], t) for i in range(3)]; return w * max(0, 1 - ((z - zl) / (zh - zl)) ** (2 * 1.6)) ** (1 / 3.2)
            zz = lerp(a[1], a[2], .74); rod([(sx(lerp(y0, y1, t), zz) + .001, lerp(y0, y1, t), zz) for t in (0.01, .3, .6, .99)], .005, st, 5).mir()
            if louv:
                L = (y1 - y0) * .78; ya = y0 + (y1 - y0) * .11
                for i in range(louv):
                    y = ya + L * i / (louv - 1); d = L / louv * .62; z = [lz[0], lz[0] + .015, lz[1] - .015, lz[1]]; o = [sx(y, q) for q in z]; h = [0, .013, .013, 0]
                    v = [(o[k] - .002, y, z[k]) for k in range(4)] + [(o[k] + h[k], y + d, z[k]) for k in range(4)] + [(o[k] - .003, y + d + .002, z[k]) for k in range(4)]
                    p = raw(v, [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (4, 5, 9, 8), (5, 6, 10, 9), (6, 7, 11, 10)], lst or st, (0, y, z[1])); p.mir()
            for y in (lerp(y0, y1, .12), lerp(y0, y1, .88)):
                zc = a[1] + .05; box(sx(y, zc) + .012, y, zc, .014, .028, .07, 'nickel', .004).mir(); rod([(sx(y, zc + .04) + .02, y, zc + .03), (sx(y, zc + .04) + .028, y, zc + .055)], .007, 'nickel', 5).mir()
    PIV['hood'] = V((0, y1, b[2]))
def cowl(y0, y1, a, W, belt, z0, n0=3.4, st='paint', n1=6., vents=True, tip=0.):
    """Scuttle between hood and windscreen."""
    A = sup(*a, n0, 12); C = sup(W, z0, belt, n1, 12); rows = []
    for i in range(6): t = i / 5; s = t * t * (3 - 2 * t); s = lerp(t, s, .6); r = [(lerp(p[0], q[0], s), lerp(y0, y1, t), lerp(p[1], q[1], s)) for p, q in zip(A, C)]; rows.append(r + [(-x, y, z) for x, y, z in reversed(r[:-1])])
    p = grid(rows, st, ref=(0, (y0 + y1) / 2, z0), thick=.012, inner='inner'); n = len(rows[0]); raw([V(v) + V((0, .01, 0)) for v in rows[0]], [tuple(range(n))], 'inner', (0, y0 + 1, z0)).lod = 2
    if vents:
        with at(lod=1): box(0, lerp(y0, y1, .6), lerp(a[2], belt, .55) + .012, .26, .14, .012, st, .005, rot=(.05, 0, 0))
    return p
def headlamp(x, y, z, r, st='nickel', depth=1., post=None, i=0, tail=True):
    """Pair of headlamps. The lens is its own node lamp_l / lamp_r."""
    q = lathe([(0, .95 * r * depth), (r * .35, .90 * r * depth), (r * .72, .62 * r * depth), (r * .93, .25 * r * depth), (r, .02), (r * 1.05, .010), (r * 1.06, -.012), (r * .97, -.022), (r * .93, -.012)], (x, y, z), 'y', 18, st); q.mir()
    with at(node='lamp_l'): p = lathe([(r * .95, -.012), (r * .8, -.030), (r * .45, -.044), (0, -.050)], (x, y, z), 'y', 16, 'light_head'); p.mir()
    PIV['lamp_l'] = V((x, y, z)); PIV['lamp_r'] = V((-x, y, z))
    if post: rod([(x, y + .03, z - r * .9), (x, y + .03, z - r - .02), post], .016, 'enamel', 7).mir()
def taillamp(x, y, z, r=.045, both=True, st='enamel'):
    lathe([(0, -.05), (r * .7, -.045), (r, -.015), (r * 1.08, 0), (r * 1.08, .008), (r * .9, .010)], (x, y, z), 'y', 12, st).mir() if both else lathe([(0, -.05), (r * .7, -.045), (r, -.015), (r * 1.08, 0), (r * 1.08, .008), (r * .9, .010)], (x, y, z), 'y', 12, st)
    with at(node='tail_l'):
        p = lathe([(r * .92, .006), (r * .6, .018), (0, .023)], (x, y, z), 'y', 12, 'light_tail'); both and p.mir()
    PIV['tail_l'] = V((x, y, z)); PIV['tail_r'] = V((-x, y, z))
def plate(x, y, z, normal='y', bracket=True):
    with at(node='plate'): flatsign('plate', (x, y, z), .30, .145, normal)
    PIV['plate'] = V((x, y, z)); s = -1 if normal == 'y' else 1
    box(x, y + s * .006, z, .31, .008, .155, 'enamel', .002)
def bumper(y, z, w, st='enamel', h=.09, bow=.06, arms=.36, arm=.3, d=.012):
    s = 1 if y > 0 else -1; q = [(lerp(-w, w, i / 12), y - s * bow * (2 * i / 12 - 1) ** 2, z) for i in range(13)]; sweep(q, [(-d, -h / 2), (0, -h / 2 - .003), (d, -h / 2), (d, h / 2), (0, h / 2 + .003), (-d, h / 2)], st, up=(0, 0, 1))
    for x in (arms, -arms): bar((x, y - s * .02, z), (x, y - s * arm, z + .02), .012, .06, 'chassis')
def steering(x, y, z, r, tilt=.75, st='rubber', spokes_=3, base=None, n=26):
    """Steering wheel node, origin on the hub; axis tilts forward by 'tilt' from vertical."""
    a = V((0, math.sin(tilt), math.cos(tilt))); _, s, u = basis(a); o = V((x, y, z))
    with at(node='steering_wheel'):
        rod([o + (s * math.cos(t) + u * math.sin(t)) * r for t in [2 * pi * i / n for i in range(n)]], .012, st, 7, closed=True)
        for i in range(spokes_): t = HP + 2 * pi * i / spokes_; rod([o - a * .03, o + (s * math.cos(t) + u * math.sin(t)) * r * .55 - a * .02, o + (s * math.cos(t) + u * math.sin(t)) * r], .008, 'steel', 6)
        lathe([(.04, -.045), (.045, -.03), (.03, -.012), (0, -.008)], o, a, 12, st)
    PIV['steering_wheel'] = o; b = o - a * (base or .75); rod([o - a * .03, b], .020, 'enamel', 8)
def cushion(x, y, z, sx, sy, sz, st='leather', r=.05, rot=None): return box(x, y, z, sx, sy, sz, st, r, 3, rot)
def cabin(b, xw, ys, zs, zf, yd, zd, sx=.34, seat='leather', back=.52, wheel_r=.215, dash='paint_in', two=True, tilt=.72, gap=.40):
    """Driver's compartment: ys/zs seat centre and cushion top, zf floor, yd/zd dash."""
    with at(uv=.6):
        box(0, (yd + ys + .3) / 2, zf - .015, xw * 2, ys + .3 - yd + .1, .03, 'mat', 0); cushion(0, ys, zs - .07, xw * 2 - .06, .48, .15, seat); cushion(0, ys + .235, zs + back / 2 - .02, xw * 2 - .06, .13, back, seat, .05, (-.12, 0, 0)); box(0, ys + .02, (zf + zs - .14) / 2, xw * 2 - .10, .42, zs - .14 - zf, 'inner', .01)
        with at(lod=1):
            box(0, yd, zd - .06, xw * 2 - .02, .05, .17, dash, .015, 2)
            for i, (x, r) in enumerate(((0, .045), (.10, .032), (-.10, .032))): lathe([(r, .020), (r * 1.12, .028), (r * 1.1, .034), (r * .95, .034), (r * .94, .028)], (x, yd + .005, zd - .055), 'y', 14, 'nickel'); lathe([(r * .95, .029), (0, .029)], (x, yd + .005, zd - .055), 'y', 12, 'white')
            rod([(.0, yd + .30, zf), (0, yd + .33, zf + .18), (.02, yd + .40, zf + .42)], .011, 'iron', 6); lathe([(0, -.02), (.02, -.012), (.024, 0), (.018, .018), (0, .024)], (.02, yd + .40, zf + .43), 'z', 8, 'rubber'); rod([(-.09, yd + .22, zf), (-.09, yd + .36, zf + .34)], .010, 'steel', 6)
            for i in (-.09, .02, .13): box(sx + i, yd + .12, zf + .09, .055, .015, .075, 'rubber', .004, rot=(.6, 0, 0)); rod([(sx + i, yd + .12, zf + .08), (sx + i, yd, zf + .02)], .007, 'iron', 5)
    steering(sx, ys - gap, zs + .30, wheel_r, tilt); EMPTY['seat_0'] = V((sx, ys - .02, zs)); two and EMPTY.__setitem__('seat_1', V((-sx, ys - .02, zs)))
def side_windows(b, cells, z0, z1, r=.03, st='rubber'): return [prism('x', rr(y0, y1, z0, z1, r), -2, 2, st) for y0, y1 in cells]
def make_door(b, sh, y0, y1, z0, z1, win=None, r=.05, node='door_fl', hinge='front', sides=(1, -1), handle='nickel', glass='glass_l', bead=True, hz=None, lod=None, trim=None):
    """Cuts a hinged door out of the shell on both sides, with glass, handle, hinges and inner trim."""
    out = []
    for s in sides:
        nd = node if s > 0 else node[:-1] + 'r'; gl = glass if s > 0 else glass.replace('_l', '_r'); yh = y0 if hinge == 'front' else y1; ye = y1 if hinge == 'front' else y0; k = 1 if hinge == 'front' else -1
        d = split(sh, lambda g, s=s: prism('x', rr(y0 - g, y1 + g, z0 - g, z1 + g, r), .30 * s, 2.2 * s, 'paint_in'), nd, (s * (b.x(yh, (z0 + b.belt) / 2) - .01), yh, z0)); out.append(d)
        if win: b.glass(*win, node=gl, side=s); PAR[gl] = nd; PIV[gl] = V((s * b.x((win[0] + win[1]) / 2, win[2]), (win[0] + win[1]) / 2, win[2]))
        with at(node=nd, lod=1):
            hz = hz or b.belt - .14; yk = ye - k * .07; xk = b.x(yk, hz); lathe([(.022, 0), (.022, .006), (.012, .012), (.010, .035), (0, .036)], (s * xk, yk, hz), (s, 0, 0), 10, handle); rod([(s * (xk + .034), yk + k * .012, hz), (s * (xk + .036), yk - k * .05, hz), (s * (xk + .030), yk - k * .115, hz)], lambda t: .010 - .003 * t, handle, 7)
            if win: rod([(s * (b.x(yh, b.belt - .20) - .035), (y0 + y1) / 2, b.belt - .20), (s * (b.x(yh, b.belt - .20) - .05), (y0 + y1) / 2, b.belt - .20), (s * (b.x(yh, b.belt - .2) - .052), (y0 + y1) / 2 + .08, b.belt - .23)], .007, 'nickel', 5)
            for z in (z0 + .12, lerp(z0, b.belt, .93)): cyl((s * (b.x(yh, z) + .004), yh, z), 'z', .010, .07, 'paint', 7)
    return out
def rivets(pts, normal, st='paint', r=.009):
    """Round-head rivets at pts (cheap 5-sided domes)."""
    with at(lod=1):
        p = None
        for q in pts:
            if p is None: p = lathe([(r, 0), (r * .7, r * .55), (0, r * .75)], q, normal, 5, st); o = V(q)
            else: p.dup(M.Translation(V(q) - o))
    return p

# ---------- images for lettering and plates ----------
def picture(name, w, h, draw, bg=(0, 0, 0, 0), wear=.25, seed=3):
    """Paints lettering at 3x, scales down, scuffs it. draw(d, F, w, h) with F(size, 'serif'|'sans', bold, italic)."""
    from PIL import Image, ImageDraw, ImageFont
    f = os.path.join(kit.ROOT, '.tmp', 'bake', 'trucks', name.replace(':', '_') + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True); K = 3; im = Image.new('RGBA', (w * K, h * K), bg); d = ImageDraw.Draw(im); L = '/usr/share/fonts/truetype/liberation/Liberation'
    F = lambda s, fam='sans', b=True, i=False: ImageFont.truetype(f"{L}{'Serif' if fam == 'serif' else 'Sans'}-{('Bold' if b else '') + ('Italic' if i else '') or 'Regular'}.ttf", int(s * K)); draw(d, F, w * K, h * K, K)
    a = np.asarray(im.resize((w, h), Image.LANCZOS)).astype(float); g = np.random.default_rng(seed); n = np.asarray(Image.fromarray((g.random((h // 6 + 2, w // 6 + 2)) * 255).astype('uint8')).resize((w, h), Image.BICUBIC)).astype(float) / 255; n2 = g.random((h, w)); q = n * .65 + n2 * .35
    solid = a[..., 3] > 40; col = a[..., :3].copy()
    if bg[3] == 0 and solid.any(): # spread colour under transparent pixels so edges do not go dark
        m = col[a[..., 3] > 200].mean(0) if (a[..., 3] > 200).any() else col[solid].mean(0); col[~solid] = m
    col *= (.82 + .25 * n)[..., None]; al = a[..., 3] * ((q > wear) if bg[3] == 0 else 1)
    if bg[3]: col[q < wear * .8] = col[q < wear * .8] * .45 + np.array([60, 38, 24]) * .5
    Image.fromarray(np.dstack([np.clip(col, 0, 255), al]).astype('uint8')).save(f); return name
def text(d, F, s, cx, cy, size, col, fam='sans', b=True, i=False, K=3, shadow=None, sp=0, arc=0):
    """Centred text (coordinates in final pixels) with optional drop shade, letter spacing and arch."""
    f = F(size, fam, b, i); W = [f.getlength(c) + sp * K for c in s]; T = sum(W) - sp * K; x = cx * K - T / 2
    for c, w in zip(s, W):
        u = (x + w / 2 - cx * K) / (T / 2 or 1); y = cy * K + arc * K * u * u
        if shadow: d.text((x + shadow[1] * K, y + shadow[1] * K), c, font=f, fill=shadow[0], anchor='lm')
        d.text((x, y), c, font=f, fill=col, anchor='lm'); x += w
def plate_image(txt, state='TEXAS', yr='33', bg=(24, 25, 28, 255), fg=(222, 205, 160, 255)):
    def dr(d, F, w, h, K):
        d.rounded_rectangle((6, 6, w - 7, h - 7), 24, outline=fg, width=7); text(d, F, txt, 128, 52, 62, fg, sp=3); text(d, F, f'{state}  19{yr}', 128, 104, 22, fg, sp=4)
        for x in (.12, .88): d.ellipse((w * x - 10, 24, w * x + 10, 44), fill=(8, 8, 8, 255))
    picture('plate', 256, 124, dr, bg=bg, wear=.16)

# ---------- assembly, bake, LODs, export ----------
def reset(paint): kit.reset(); PARTS.clear(); PIV.clear(); PAR.clear(); EMPTY.clear(); WHEELS.clear(); TM.OUT.clear(); TM.PAINT[0] = paint
def arrays(p):
    me = p.me; me.calc_loop_triangles(); n = len(me.vertices); co = np.empty(n * 3); me.vertices.foreach_get('co', co); T = len(me.loop_triangles); tv = np.empty(T * 3, int); tl = np.empty(T * 3, int); mi = np.empty(T, int); me.loop_triangles.foreach_get('vertices', tv); me.loop_triangles.foreach_get('loops', tl); me.loop_triangles.foreach_get('material_index', mi)
    uv = np.zeros((T * 3, 2)); L = me.uv_layers.active
    if L: q = np.empty(len(me.loops) * 2); L.uv.foreach_get('vector', q); uv = q.reshape(-1, 2)[tl]
    names = [m.name for m in me.materials]; return co.reshape(-1, 3), tv.reshape(-1, 3), np.array([names[i] for i in np.minimum(mi, len(names) - 1)], dtype=object), uv.reshape(-1, 3, 2)
def build(name, items, mats, smooth=40, wn=True):
    """items: [(co, tris, matnames, uv)] -> object with split normals by angle."""
    co = np.concatenate([i[0] for i in items]); o = np.cumsum([0] + [len(i[0]) for i in items]); tr = np.concatenate([i[1] + k for i, k in zip(items, o)]); mn = np.concatenate([i[2] for i in items]); uv = np.concatenate([i[3] for i in items])
    me = bpy.data.meshes.new(name); me.from_pydata(co.tolist(), [], tr.tolist()); used = sorted(set(mn))
    for u in used: me.materials.append(mats(u))
    me.polygons.foreach_set('material_index', [used.index(q) for q in mn]); L = me.uv_layers.new(name='UVMap'); L.uv.foreach_set('vector', uv.reshape(-1)); me.update(); me.shade_smooth(); me.set_sharp_from_angle(angle=math.radians(smooth)); ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob)
    if wn: m = ob.modifiers.new('wn', 'WEIGHTED_NORMAL'); m.keep_sharp = True; m.weight = 80
    return ob
def applyall(o): return kit.apply_modifiers(o)

def shots(name, objs, views, size=(720, 480), samples=20, focus=None):
    """Contact sheet: every view in one PNG under shots/blender/."""
    from PIL import Image
    s = bpy.context.scene; s.cycles.samples = samples; s.render.resolution_x, s.render.resolution_y = size; s.view_settings.view_transform = 'AgX'; bpy.context.view_layer.update()
    P = [o.matrix_world @ V(c) for o in objs if o.type == 'MESH' for c in o.bound_box]; lo = V([min(p[i] for p in P) for i in range(3)]); hi = V([max(p[i] for p in P) for i in range(3)]); mid = (lo + hi) / 2; R = (hi - lo).length / 2; made = []
    def add(n, d): o = bpy.data.objects.new(n, d); s.collection.objects.link(o); made.append(o); return o
    sun = bpy.data.lights.new('sun', 'SUN'); sun.energy = 3.4; sun.angle = .03; sun.color = (1, .93, .82); add('sun', sun).rotation_euler = (.85, .15, .65); w = s.world
    if not w.node_tree: w.use_nodes = True
    t = w.node_tree; bg = next(n for n in t.nodes if n.type == 'BACKGROUND')
    if not bg.inputs[0].links:
        g = t.nodes.new('ShaderNodeTexCoord'); sp = t.nodes.new('ShaderNodeSeparateXYZ'); r = t.nodes.new('ShaderNodeValToRGB'); mr = t.nodes.new('ShaderNodeMapRange'); mr.inputs[1].default_value = -1; t.links.new(g.outputs['Generated'], sp.inputs[0]); t.links.new(sp.outputs[2], mr.inputs[0]); t.links.new(mr.outputs[0], r.inputs[0]); t.links.new(r.outputs[0], bg.inputs[0]); e = r.color_ramp.elements; e[0].position = .47; e[0].color = (.12, .095, .07, 1); e[1].position = .51; e[1].color = (.75, .72, .66, 1); q = e.new(.62); q.color = (.40, .52, .72, 1); q = e.new(1.); q.color = (.10, .2, .45, 1); bg.inputs[1].default_value = .8
    fl = kit.mesh('floor_', [(-60, -60, lo.z), (60, -60, lo.z), (60, 60, lo.z), (-60, 60, lo.z)], [(0, 1, 2, 3)], kit.material('floor_', (.26, .20, .14), .95)); made.append(fl); cam = bpy.data.cameras.new('cam'); cam.lens = 55; c = add('cam', cam); s.camera = c; ims = []
    for i, v in enumerate(views):
        tgt, k = (mid, 1.) if len(v) == 3 else (V(v[3]), v[4]); d = V(v[:3]).normalized(); c.location = tgt + d * R * 3.05 * k; c.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); f = os.path.join(kit.ROOT, '.tmp', 'bake', 'trucks', f'v_{name}_{i}.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); ims.append(Image.open(f).convert('RGB'))
    n = 2 if len(ims) > 1 else 1; W, H = size; sh = Image.new('RGB', (W * n, H * math.ceil(len(ims) / n)))
    for i, im in enumerate(ims): sh.paste(im, (i % n * W, i // n * H))
    f = os.path.join(kit.ROOT, 'shots', 'blender', name + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True); sh.save(f); print('SHEET', f)
    for o in made: bpy.data.objects.remove(o)
VIEWS = [(-1.1, -1.5, .5), (1.25, 1.35, .75), (1., -.02, .12), (.05, -1., .15)]

def xform(a, m):
    c, t, n, u = a; Q = np.array(m); c = c @ Q[:3, :3].T + Q[:3, 3]; return (c, t[:, ::-1] if np.linalg.det(Q[:3, :3]) < 0 else t, n, u[:, ::-1] if np.linalg.det(Q[:3, :3]) < 0 else u)
def finish(name, paint, final=False, views=None, size=2048, note='', tags=(), lod=(.30, .07), zoom=()):
    views = views or VIEWS; raws = [arrays(p) for p in PARTS]
    allit = [a for a in raws] + [xform(raws[i], m) for i, p in enumerate(PARTS) for m, _ in p.dups]; wm = M.Rotation(pi, 4, 'Z')
    whe = [xform(xform(xform(raws[i], M.Translation(-PIV[src])), wm if dst[-1] == 'r' else M()), M.Translation(pos)) for dst, src, pos in WHEELS for i, p in enumerate(PARTS) if p.node == src] + [xform(xform(raws[i], md), M.Translation(pos) @ (wm if dst[-1] == 'r' else M()) @ M.Translation(-PIV[src])) for dst, src, pos in WHEELS for i, p in enumerate(PARTS) if p.node == src for md, _ in p.dups]
    get = lambda n: bpy.data.materials[n]; n0 = sum(len(a[1]) for a in allit) + sum(len(a[1]) for a in whe); print('PARTS', len(PARTS), 'TRIS', n0)
    if not final:
        o = applyall(build('draft', allit + whe, get)); shots(name + '_draft', [o], list(views) + list(zoom)); return
    s = bpy.context.scene; s.render.threads = 3; s.render.use_persistent_data = False
    # unique surfaces get their own space in the atlas; copies reuse it, moved one tile over so the bake ignores them
    isflat = lambda m: m.startswith(FLAT); keep = [np.array([not isflat(m) for m in a[2]]) for a in raws]; items = []; pid = []
    for i, (a, k) in enumerate(zip(raws, keep)):
        if k.any(): items.append((a[0], a[1][k], a[2][k], a[3][k])); pid += [i] * int(k.sum())
    pid = np.array(pid); bk = build('bake', items, get); me = bk.data; kit.select([bk]); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=0., area_weight=.3, correct_aspect=False, scale_to_bounds=False); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.average_islands_scale(); bpy.ops.object.mode_set(mode='OBJECT')
    L = me.uv_layers.active; uv = np.empty(len(me.loops) * 2); L.uv.foreach_get('vector', uv); uv = uv.reshape(-1, 3, 2); uv *= np.array([PARTS[i].uv for i in pid])[:, None, None]; L.uv.foreach_set('vector', uv.reshape(-1))
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(rotate=True, margin_method='FRACTION', margin=.0016, shape_method='CONVEX'); bpy.ops.object.mode_set(mode='OBJECT'); L = me.uv_layers.active; uv = np.empty(len(me.loops) * 2); L.uv.foreach_get('vector', uv); uv = uv.reshape(-1, 3, 2); print('UV fill', round(float(np.abs(np.cross(uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0])).sum() / 2), 3), uv.min(), uv.max())
    occ = [xform(raws[i], m) for i, p in enumerate(PARTS) for m, _ in p.dups] + whe; occ = [(a[0], a[1][k], a[2][k], a[3][k]) for a in occ for k in [np.array([m != 'glass' for m in a[2]])] if k.any()]; oc = build('occ', occ, get, wn=False)
    def bake(kind, sz, sm):
        im = bpy.data.images.new('b_' + kind, sz, sz, alpha=False); im.colorspace_settings.name = 'sRGB' if kind == 'color' else 'Non-Color'; s.cycles.samples = sm; TM.bake_mode(kind if kind in ('color', 'orm') else None)
        for m in me.materials: t = m.node_tree; n = t.nodes.get('BK') or t.nodes.new('ShaderNodeTexImage'); n.name = 'BK'; n.image = im; t.nodes.active = n
        kit.select([bk]); bpy.ops.object.bake(type={'color': 'EMIT', 'orm': 'EMIT', 'ao': 'AO', 'normal': 'NORMAL'}[kind], margin=6 if sz > 1024 else 4, use_clear=True); q = np.empty(sz * sz * 4, 'f'); im.pixels.foreach_get(q); print('baked', kind); return q.reshape(sz, sz, 4)
    s.world.light_settings.distance = .6; H = size // 2; ao = bake('ao', H, 24)[..., 0]; col = bake('color', size, 5); orm = bake('orm', H, 5); nor = bake('normal', H, 6); TM.bake_mode(None)
    k = np.ones(3) / 3; ao = sum(np.roll(np.roll(ao, a, 0), b, 1) for a in (-1, 0, 1) for b in (-1, 0, 1)) / 9 * .7 + ao * .3; A2 = np.repeat(np.repeat(ao, 2, 0), 2, 1); col[..., :3] *= (.55 + .45 * np.clip(A2 * 1.15, 0, 1))[..., None]; orm[..., 0] = np.clip(ao * 1.1, 0, 1); D = os.path.join(kit.ROOT, '.tmp', 'bake', 'trucks')
    def img(n, a, sp):
        im = bpy.data.images.new(f'{name}_{n}', a.shape[1], a.shape[0], alpha=False); im.colorspace_settings.name = sp; im.pixels.foreach_set(a.astype('f').reshape(-1)); im.filepath_raw = os.path.join(D, f'{name}_{n}.png'); im.file_format = 'PNG'; im.save(); return im
    ic, io, inn = img('color', col, 'sRGB'), img('orm', orm, 'Non-Color'), img('normal', nor, 'Non-Color'); grp = bpy.data.node_groups.new('glTF Material Output', 'ShaderNodeTree'); grp.interface.new_socket('Occlusion', in_out='INPUT', socket_type='NodeSocketFloat')
    def final_mat(n, tint=None):
        m = bpy.data.materials.new(n)
        if not m.node_tree: m.use_nodes = True
        g = TM.G(m); b = kit.principled(m); T = []
        for im in (ic, io, inn): t = g.n('ShaderNodeTexImage'); t.image = im; T.append(t.outputs[0])
        if tint: g.put(b.inputs['Base Color'], g.mix(1., T[0], tint, 'MULTIPLY'))
        else: g.put(b.inputs['Base Color'], T[0])
        sp = g.n('ShaderNodeSeparateColor'); g.put(sp.inputs[0], T[1]); g.put(b.inputs['Roughness'], sp.outputs[1]); g.put(b.inputs['Metallic'], sp.outputs[2]); nm = g.n('ShaderNodeNormalMap'); g.put(nm.inputs[1], T[2]); g.put(b.inputs['Normal'], nm.outputs[0]); q = g.n('ShaderNodeGroup'); q.node_tree = grp; g.put(q.inputs[0], sp.outputs[0]); m.use_backface_culling = True; return m
    MP, MD = final_mat('paint', paint), final_mat('detail'); fm = lambda n: get(n) if isflat(n) else (MP if n == 'P' else MD)
    # split back into nodes
    full_ = {}; c = 0
    for i, (a, k) in enumerate(zip(raws, keep)):
        nk = int(k.sum()); u = a[3].copy(); u[k] = uv[c:c + nk]; c += nk; mn = np.array([m if isflat(m) else ('P' if m[3:].startswith('paint') else 'D') for m in a[2]], dtype=object); full_[i] = (a[0], a[1], mn, u, k)
    def inst(i, m=None):
        a = full_[i]
        if m is None: return a[:4]
        u = a[3].copy(); u[a[4], :, 0] += 1; return xform((a[0], a[1], a[2], u), m)
    ext = lambda a: float((a[0].max(0) - a[0].min(0)).max()); mid_ = lambda a: float(sorted(a[0].max(0) - a[0].min(0))[1]); nodes = {}; lodn = {1: {}, 2: {}}; bpy.data.objects.remove(oc)
    for i, p in enumerate(PARTS):
        for m, nd in [(None, p.node)] + p.dups:
            a = inst(i, m); nodes.setdefault(nd, []).append(a); wk = nd if nd.startswith('wheel_') else 'body'
            if p.lod == 1 or ext(a) < .10: continue
            lodn[1].setdefault(wk, []).append(a)
            if p.lod == 2 or p.uv < .8 and not wk.startswith('wheel') or ext(a) < .42 or mid_(a) < .035: continue
            lodn[2].setdefault(wk, []).append(a)
    root = bpy.data.objects.new(name, None); bpy.context.collection.objects.link(root); objs = [root]; ob = {}
    def shift(items, d): return [(a[0] - np.array(d), *a[1:]) for a in items]
    for nd, it in nodes.items():
        pv = PIV.get(nd, V()); o = applyall(build(nd, shift(it, pv), fm)); ob[nd] = o; objs.append(o); o.location = pv
        if nd.startswith('wheel_'): # empty hub node + mesh, so the right-hand copy can face outwards without a rotation on the hub
            o.name = nd + '_mesh'; h = bpy.data.objects.new(nd, None); bpy.context.collection.objects.link(h); h.location = pv; o.location = (0, 0, 0); o.parent = h; h.parent = root; objs.append(h); ob[nd] = h
    for nd in nodes:
        if not nd.startswith('wheel_'):
            pr = PAR.get(nd); ob[nd].parent = ob[pr] if pr in ob else root
            if pr in ob: ob[nd].location = PIV.get(nd, V()) - PIV[pr]
    def wheelcopies(suffix, src_, par):
        for dst, src, pos in WHEELS:
            h = bpy.data.objects.new(dst + suffix, None); bpy.context.collection.objects.link(h); h.location = pos; h.parent = par; q = bpy.data.objects.new(dst + suffix + '_mesh', src_(src)); bpy.context.collection.objects.link(q); q.parent = h
            if dst[-1] == 'r': q.rotation_euler = (0, 0, pi)
            objs.extend((h, q))
    wheelcopies('', lambda s_: bpy.data.objects[s_ + '_mesh'].data, root)
    for e, p in EMPTY.items(): o = bpy.data.objects.new(e, None); bpy.context.collection.objects.link(o); o.location = p; o.parent = root; objs.append(o)
    full_t = kit.tris([o for o in objs if o.type == 'MESH']); lods = []; wt = {}
    def dec(o, target):
        n = len(o.data.polygons)
        if n > target: d = o.modifiers.new('d', 'DECIMATE'); d.ratio = target / n; o.modifiers.move(len(o.modifiers) - 1, 0)
        o = applyall(o); o.data.shade_smooth(); o.data.set_sharp_from_angle(angle=math.radians(48)); return o
    for lv in (1, 2):
        nw = 4 if WHEELS or 'wheel_rl' in lodn[1] else 2; wb = full_t * lod[lv - 1] * (.28 if nw == 4 else .4); bt = full_t * lod[lv - 1] - wb; L = lodn[lv]; r = bpy.data.objects.new(f'{name}_LOD{lv}', None); bpy.context.collection.objects.link(r); objs.append(r); b = dec(build(f'body_LOD{lv}', L['body'], fm, wn=False), bt); b.parent = r; objs.append(b); lods.append([b])
        for w in [k for k in L if k.startswith('wheel_')]:
            o = dec(build(f'{w}_LOD{lv}_mesh', shift(L[w], PIV[w]), fm, wn=False), wb / nw); h = bpy.data.objects.new(f'{w}_LOD{lv}', None); bpy.context.collection.objects.link(h); h.location = PIV[w]; h.parent = r; o.parent = h; objs.extend((h, o))
        wheelcopies(f'_LOD{lv}', lambda s_: bpy.data.objects[f'{s_}_LOD{lv}_mesh'].data, r); r['x'] = 0; del r['x']
    bpy.data.objects.remove(bk)
    f = kit.export(f'vehicles/{name}', objs); T = {}
    for lv in (0, 1, 2):
        ms = [o for o in objs if o.type == 'MESH' and (f'_LOD{lv}' in o.name if lv else '_LOD' not in o.name)]; T[lv] = kit.tris(ms)
        for o in objs: o.hide_render = o.type == 'MESH' and o not in ms
        bpy.context.view_layer.update(); shots(f'{name}{"_LOD%d" % lv if lv else ""}', ms, (list(views) + list(zoom)) if lv == 0 else [views[0], views[1]], size=(720, 480) if lv == 0 else (480, 320), samples=20 if lv == 0 else 10)
    P = np.array([o.matrix_world @ V(c) for o in objs if o.type == 'MESH' and '_LOD' not in o.name for c in o.bound_box]); sz = P.max(0) - P.min(0); cat = os.path.join(kit.ROOT, 'public/assets/vehicles/catalog_trucks.json'); J = json.load(open(cat)) if os.path.exists(cat) else []
    r3 = lambda v: [round(v[0], 3), round(v[2], 3), round(-v[1], 3)]; wh = {k: r3(PIV[k]) for k in nodes if k.startswith('wheel_')}; wh.update({d: r3(p) for d, _, p in WHEELS})
    J = [j for j in J if j['name'] != name] + [dict(name=name, file=f'vehicles/{name}.glb', size=[round(float(sz[0]), 2), round(float(sz[2]), 2), round(float(sz[1]), 2)], tris=T[0], lodTris=[T[1], T[2]], kb=os.path.getsize(f) // 1024, tags=list(tags), nodes=sorted(k for k in nodes) + [w[0] for w in WHEELS] + sorted(EMPTY), wheels=wh, notes=note)]
    json.dump(sorted(J, key=lambda j: j['name']), open(cat, 'w'), indent=1); print('DONE', name, T, sz)
