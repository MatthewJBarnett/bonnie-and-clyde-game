"""Geometry helpers and the bake/export pipeline for trucks, service cars and farm vehicles.
Blender axes: Z up, metres, front faces -Y, +X is the driver's (left) side."""
import bpy, bmesh, math, os, sys, json, numpy as np
from mathutils import Vector as V, Matrix as M
import kit, trucks_mat as TM
from trucks_mat import style, flat, spec, SPEC
pi = math.pi; HP = pi / 2
PARTS = []; CUR = {'node': 'body', 'lod': None, 'uv': 1.}; PIV = {}; PAR = {}; EMPTY = {}; WHEELS = []
FLAT = ('glass', 'light_', 'plate', 'decal', 'siren_light', 'window_lit')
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
    def mirx(s, x):
        """Copy mirrored about the plane x (the other face of a wheel)."""
        return s.dup(M.Translation((2 * x, 0, 0)) @ M.Scale(-1, 4, (1, 0, 0)))
    def copy(s): p = Part(s.me.copy()); p.node, p.lod, p.uv = s.node, s.lod, s.uv; return p
    def drop(s): PARTS.remove(s); return s
    def xf(s, m):
        if s.dups: iv = m.inverted(); s.dups = [(m @ a @ iv, nd) for a, nd in s.dups]
        s.me.transform(m); (m.determinant() < 0) and s.me.flip_normals(); return s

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
def bevel_prof(pr, cap=.006, closed=False):
    """Rounds the corners of a lathe profile so every turned edge catches light."""
    out = []; n = len(pr)
    for i, b in enumerate(pr):
        if not closed and i in (0, n - 1): out.append(b); continue
        a, c = pr[i - 1], pr[(i + 1) % n]; u = (a[0] - b[0], a[1] - b[1]); w = (c[0] - b[0], c[1] - b[1]); lu, lw = math.hypot(*u), math.hypot(*w)
        if min(lu, lw) < 2e-4 or (u[0] * w[0] + u[1] * w[1]) / (lu * lw) < -.995: out.append(b); continue
        du, dw = min(.32 * lu, cap) / lu, min(.32 * lw, cap) / lw; p, q = (b[0] + u[0] * du, b[1] + u[1] * du), (b[0] + w[0] * dw, b[1] + w[1] * dw)
        out += [p, ((p[0] + q[0]) / 4 + b[0] / 2, (p[1] + q[1]) / 4 + b[1] / 2), q]
    return out
def grid(rows, st, wrap=False, ref=None, thick=0, inner=None, cap=False):
    n = len(rows[0]); vs = [v for r in rows for v in r]; fs = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(len(rows) - 1) for j in range(n if wrap else n - 1)]
    if cap: fs += [tuple(range(n)), tuple((len(rows) - 1) * n + j for j in range(n))]
    return raw(vs, fs, st, ref, thick, inner)
def box(x, y, z, sx, sy, sz, st, bev=.008, seg=2, rot=None, taper=None):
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
    n = max(2, n * 2)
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
def circ(r, n):
    n = n if n <= 4 else round(n * 1.6)
    return [(math.cos(2 * pi * i / n) * r, math.sin(2 * pi * i / n) * r) for i in range(n)]
def rod(pts, r, st, n=8, sm=0, closed=False, cap=True):
    p = smooth(pts, sm) if sm else pts; return sweep(p, (lambda t: circ(r(t), n)) if callable(r) else circ(r, n), st, closed=closed, cap=cap)
def basis(axis):
    a = {'x': V((1, 0, 0)), 'y': V((0, 1, 0)), 'z': V((0, 0, 1)), '-y': V((0, -1, 0)), '-x': V((-1, 0, 0))}[axis] if isinstance(axis, str) else V(axis).normalized()
    u = V((0, 0, 1)) if abs(a.z) < .9 else V((1, 0, 0)); s = u.cross(a).normalized(); return a, s, a.cross(s)
def lathe(prof, pos, axis, n, st, sx=1., closed=False, arc=None, cap=.005, ref=None):
    """prof [(radius, height along axis)]."""
    prof = bevel_prof(prof, cap, closed) if cap else prof; n = n if n <= 6 else round(n * 2.2); a, s, u = basis(axis); o = V(pos); m = n if arc is None else n + 1; A = [(arc[0] + (arc[1] - arc[0]) * i / n) if arc else 2 * pi * i / n for i in range(m)]
    pr = prof + [prof[0]] if closed else prof; rows = [[o + a * h + (s * math.cos(t) * sx + u * math.sin(t)) * r for t in A] for r, h in pr]; return grid(rows, st, wrap=arc is None, ref=ref)
def cyl(pos, axis, r, h, st, n=12, bev=.004): b = min(bev, r * .4, h * .4); return lathe([(0, -h / 2), (r - b, -h / 2), (r, -h / 2 + b), (r, h / 2 - b), (r - b, h / 2), (0, h / 2)], pos, axis, n, st)
def rr(u0, u1, v0, v1, r, n=8):
    out = []
    for cx, cy, a in ((u1 - r, v1 - r, 0), (u0 + r, v1 - r, 1), (u0 + r, v0 + r, 2), (u1 - r, v0 + r, 3)): out += [(cx + r * math.cos((a + i / n) * HP), cy + r * math.sin((a + i / n) * HP)) for i in range(n + 1)]
    return out
def dense(o, step=.04):
    """Closed outline with long edges cut up, so trim can follow a curved panel."""
    out = []
    for (a, b), (c, d) in zip(o, o[1:] + o[:1]): n = max(1, math.ceil(math.hypot(c - a, d - b) / step)); out += [(lerp(a, c, i / n), lerp(b, d, i / n)) for i in range(n)]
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
    N *= 2
    """Half arch from (w,z0) over to (0,z1)."""
    return [(w * math.cos(i / N * HP) ** (2 / n) if i < N else 0., z0 + (z1 - z0) * math.sin(i / N * HP) ** (2 / n)) for i in range(N + 1)]
def full(half): return half + [(-x, z) for x, z in reversed(half[:-1])]

class Body:
    """Coachbuilt box: straight or curved plan, tumblehome, rounded corners and roof. x(y,z) gives the side surface."""
    def __init__(s, y0, y1, W, z0, belt, top, tum=.05, low=.03, r=.14, crown=.05, rf=.05, rr=.18, rake=.05, rake2=0., kf=.6, kr=.6, ny=.08, thick=.028):
        s.__dict__.update({k: v for k, v in locals().items() if k != 's'}); s.W = W if callable(W) else (lambda y: W); s.top = top if callable(top) else (lambda y: top)
        a = [i * HP / 10 for i in range(11)]; ys = [y0 + rf * (1 - math.cos(q)) for q in a]; e = [y1 - rr * (1 - math.cos(q)) for q in reversed(a)]; n = max(1, round((e[0] - ys[-1]) / ny)); s.ys = ys + [lerp(ys[-1], e[0], i / n) for i in range(1, n)] + e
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
        zt = s.zt(y) - s.r; zs = [lerp(s.z0, s.belt, i / 8) for i in range(9)] + [lerp(s.belt, zt, i / 5) for i in range(1, 6)]; o = [(s.x(y, z), z) for z in zs]; X = o[-1][0] - s.r
        o += [(X + s.r * math.cos(i / 10 * HP), zt + s.r * math.sin(i / 10 * HP)) for i in range(1, 11)]; return o + [(X * k, s.roof(X * k, y)) for k in (.875, .75, .625, .5, .375, .25, .125, 0)]
    def shell(s, st='paint', inner='liner', floor=False):
        rows = [[V((x, s.sy(y, z), z)) for x, z in full(s.half(y))] for y in s.ys]; n = len(rows[0]); m = len(rows); vs = [v for r in rows for v in r]; fs = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(m - 1) for j in range(n - 1)]
        for b in (0, (m - 1) * n): fs += [(b + j, b + j + 1, b + n - 2 - j, b + n - 1 - j) for j in range(n // 2)]
        return raw(vs, fs, st, (0, (s.y0 + s.y1) / 2, (s.z0 + s.belt) / 2), s.thick, inner)
    def line(s, y0, y1, z, off=0., n=8):
        n *= 2
        return s._line(y0, y1, z, off, n)
    def _line(s, y0, y1, z, off=0., n=8): return [V((s.x(y, z) + off, s.sy(y, z), z)) for y in [lerp(y0, y1, i / n) for i in range(n + 1)]]
    def panel(s, y0, y1, z0, z1, st, off=.0012, nu=10, nv=6, side=1, uv=True):
        """Patch that follows the side, for signs and appliques. UV runs so that text reads correctly from outside."""
        return patch(lambda u, v: (side * (s.x(yy(u, y0, y1, side), lerp(z0, z1, v)) + off), s.sy(yy(u, y0, y1, side), lerp(z0, z1, v)), lerp(z0, z1, v)), st, nu, nv, (0, (y0 + y1) / 2, z0))
    def glass(s, y0, y1, z0, z1, off=-.014, node='glass_l', side=1, g=.012):
        with at(node=node): return patch(lambda u, v: (side * (s.x(lerp(y0 - g, y1 + g, u), lerp(z0 - g, z1 + g, v)) + off), s.sy(lerp(y0 - g, y1 + g, u), lerp(z0 - g, z1 + g, v)), lerp(z0 - g, z1 + g, v)), 'glass', 6, 4, (0, (y0 + y1) / 2, (z0 + z1) / 2))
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

def fender(st, path, xi, xo, crown=.05, lip=.07, lipi=.03, thick=.004, nx=17, sm=4, inner='chassis', bead=True, mir=True, p=2.4):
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
_LET = {}
def lettering(txt, size, depth):
    """Solid letters in the XY plane, centred, reading along +X, facing +Z."""
    k = (txt, size, depth)
    if k not in _LET:
        c = bpy.data.curves.new('t', 'FONT'); c.body = txt; c.size = size; c.extrude = depth / 2; c.resolution_u = 2; c.align_x = 'CENTER'; c.align_y = 'CENTER'; c.space_character = 1.15
        c.font = bpy.data.fonts.load(__import__('os').environ.get('BC_FONTS', '/usr/share/fonts/truetype') + '/liberation/LiberationSans-Bold.ttf', check_existing=True); o = bpy.data.objects.new('t', c); bpy.context.collection.objects.link(o); bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get(); _LET[k] = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); bpy.data.objects.remove(o)
    return _LET[k].copy()
def tread_blocks(w, kind):
    """One pitch: list of polygons in (across, along) with along in 0..1."""
    a = w / 2
    if kind == 'knob': return [[(x - .3 * a, .12), (x + .3 * a, .12), (x + .26 * a, .62), (x - .26 * a, .62)] for x in (-.55 * a, .55 * a)] + [[(-.24 * a, .62), (.24 * a, .62), (.2 * a, 1.04), (-.2 * a, 1.04)]]
    if kind == 'rib': return [[(x - g * a, 0), (x + g * a, 0), (x + g * a + .05 * a, .5), (x + g * a, 1), (x - g * a, 1), (x - g * a + .05 * a, .5)] for x, g in ((-.66 * a, .13), (-.33 * a, .13), (0, .13), (.33 * a, .13), (.66 * a, .13))]
    return [[(0, -.02), (.20 * a, .38), (0, .78), (-.20 * a, .38)]] + [[(s * .27 * a, .50), (s * .52 * a, .92), (s * .52 * a, 1.28), (s * .16 * a, .86)][::s] for s in (1, -1)] + [[(s * .60 * a, .10), (s * .93 * a, -.02), (s * .97 * a, .46), (s * .60 * a, .62)][::s] for s in (1, -1)] + [[(s * .60 * a, .72), (s * .97 * a, .56), (s * .95 * a, .86), (s * .60 * a, .94)][::s] for s in (1, -1)]
def tyre(h, r, w, rim, st='rubber_t', n=42, nt=44, kind='block', name='BRAZOS  HEAVY  DUTY', size='32 x 6 - 10 PLY', depth=.009, wall=None):
    """Real carcass, moulded tread blocks, sidewall ribs and raised lettering."""
    x, y, z = h; a = w / 2; H = r - rim; rb = r - depth
    k = [(rim - .004, -a * .60), (rim + H * .06, -a * .76), (rim + H * .22, -a * .95), (rim + H * .48, -a * 1.0), (rim + H * .72, -a * .985), (rb - H * .07, -a * .93), (rb - H * .015, -a * .72), (rb, -a * .35), (rb + .001, 0)]; k += [(q, -b) for q, b in reversed(k[:-1])]
    pr = [(p.x, p.y) for p in smooth([(u, v, 0) for u, v in k], 2)]; p = lathe(pr, h, 'x', n, st, cap=0); p.uv = 1.3
    def crown(ax): return np.interp(abs(ax), [0, a * .35, a * .72, a * .97], [r, r - .001, r - H * .035, r - H * .10])
    vs, fs = [], []; th = 2 * pi / nt
    for poly in tread_blocks(w, kind):
        c = (sum(q[0] for q in poly) / len(poly), sum(q[1] for q in poly) / len(poly)); m = len(poly); b0 = len(vs)
        for g, dr in ((1.06, depth + .004), (.96, .0016), (.88, 0)):
            for u, v in poly:
                u, v = c[0] + (u - c[0]) * g, c[1] + (v - c[1]) * g; R = crown(u) - dr; t = v * th; vs.append((x + u, y + math.cos(t) * R, z + math.sin(t) * R))
        for l in (0, 1): fs += [(b0 + l * m + i, b0 + l * m + (i + 1) % m, b0 + (l + 1) * m + (i + 1) % m, b0 + (l + 1) * m + i) for i in range(m)]
        fs.append(tuple(b0 + 2 * m + i for i in range(m)))
    q = raw(vs, fs, st, weld=False); q.uv = 1.2; mid = V((x, y, z))
    if sum((f.center - mid).dot(f.normal) for f in q.me.polygons) < 0: q.me.flip_normals()
    for i in range(1, nt): q.dup(M.Translation(mid) @ M.Rotation(i * th, 4, 'X') @ M.Translation(-mid))
    prr = sorted((u, v) for u, v in pr if v > 0); wx = lambda R: float(np.interp(R, [u for u, v in prr], [v for u, v in prr]))
    for f in (.16, .30, .84): R = rim + H * f; lathe([(R - .0035, wx(R - .0035) - .001), (R - .001, wx(R) + .0022), (R + .001, wx(R) + .0022), (R + .0035, wx(R + .0035) - .001)], h, 'x', n, st, cap=0).mirx(x)
    R = rim + H * .56; hh = H * .20
    for txt, t0 in ((name, HP), (size, -HP)):
        me = lettering(txt, hh * 1.25, .002)
        for v in me.vertices:
            t = t0 - v.co.x / R; rr_ = R + v.co.y; v.co = V((x + wx(rr_) + v.co.z + .0004, y + math.cos(t) * rr_, z + math.sin(t) * rr_))
        me.materials.clear(); me.materials.append(mat(st)); me.flip_normals() if sum(f.normal.x * f.area for f in me.polygons if abs(f.normal.x) > .8 and f.center.x > x) < 0 else None; l = Part(me); l.uv = .6
    return p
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
        for y in (fy - .03, lerp(fy, ry, .45), ry - .3, ry + .3, y1 - .04, *cross): box(0, y, kick(y) - h / 2, w * 2 - .03, .07, h * .8, 'chassis', .008)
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
    c = f(i, .040); raw(c, [tuple(range(len(c)))], 'dark', (0, y + 1, z0))
    zi0, zi1, wi = z0 + rim * 1.2, z1 - rim * 1.25, w - rim; nf = int((zi1 - zi0) / .0042); hw = lambda b: wi * max(0, 1 - max(0, (b - zi0) / (zi1 - zi0)) ** n) ** (1 / n)
    with at(uv=.5):
        for k in range(1, nf): b = lerp(zi0, zi1, k / nf); X = hw(b); X > .03 and box(0, y + .034 + rake * (b - z0), b, X * 2, .012, .0011, 'core', 0)
        for k in range(int(wi * 2 / .013)): a = -wi + .0065 + k * .013; b = zi0 + (zi1 - zi0) * max(0, 1 - (abs(a) / wi) ** n) ** (1 / n); box(a, y + .034 + rake * ((zi0 + b) / 2 - z0), (zi0 + b) / 2, .0022, .014, max(.01, b - zi0), 'core', 0, rot=(-math.atan(rake), 0, 0))
    with at(lod=1):
        for k in range(bars): x = lerp(-w + rim * 1.5, w - rim * 1.5, k / (bars - 1)); zt = z0 + rim + (z1 - z0 - rim * 2.1) * max(0, 1 - (abs(x) / (w - rim)) ** n) ** (1 / n); box(x, y + .012, (z0 + rim + zt) / 2, .006, .008, zt - z0 - rim, bst, 0)
        for k in range(hbars): z = lerp(z0 + rim * 1.6, z1 - rim * 2.6, k / (hbars - 1)); X = (w - rim) * max(0, 1 - ((z - z0) / (z1 - z0)) ** n) ** (1 / n); box(0, y + .010, z, X * 2, .010, .010, bst, .003)
        if badge: lathe([(0, -.012), (.022, -.010), (.026, 0)], (0, y - .008, z1 - rim * .9), 'y', 12, badge, sx=1.5)
    if cap: lathe([(.034, 0), (.036, .012), (.030, .022), (.018, .028), (.014, .05), (.03, .06), (.03, .07), (0, .075)], (0, y + depth * .45, z1 - .004), 'z', 12, st)
def hood(y0, y1, a, b, n0=3.2, n1=3.4, louv=16, lz=(.85, 1.08), st='paint', lst=None, side=.0, vent=None):
    """a, b = (w, z0, z1) at the front and back. Own node, hinged at the cowl."""
    A, C = sup(*a, n0, 12), sup(*b, n1, 12); N = 16
    def pt(t, j): return (lerp(A[j][0], C[j][0], t), lerp(y0, y1, t), lerp(A[j][1], C[j][1], t) + math.sin(t * pi) * .006)
    with at(node='hood'):
        F = lambda t: [pt(t, j) for j in range(25)] + [(-x, y, z) for x, y, z in [pt(t, j) for j in range(23, -1, -1)]]
        grid([F(i / N) for i in range(N + 1)], st, ref=(0, (y0 + y1) / 2, a[1]), thick=.006, inner='inner')
        with at(lod=1):
            rod([(0, y0 + .005, a[2] + .003), (0, (y0 + y1) / 2, (a[2] + b[2]) / 2 + .009), (0, y1 - .005, b[2] + .003)], .0065, 'nickel', 6)
            def sx(y, z):
                t = (y - y0) / (y1 - y0); w, zl, zh = [lerp(a[i], b[i], t) for i in range(3)]; return w * max(0, 1 - ((z - zl) / (zh - zl)) ** (2 * 1.6)) ** (1 / 3.2)
            zz = lerp(a[1], a[2], .74); rod([(sx(lerp(y0, y1, t), zz) + .001, lerp(y0, y1, t), zz) for t in (0.01, .3, .6, .99)], .005, st, 5).mir()
            if louv:
                L = (y1 - y0) * .78; ya = y0 + (y1 - y0) * .11
                for i in range(louv):
                    y = ya + L * i / (louv - 1); d = L / louv * .66; K = 14; z = [lerp(lz[0], lz[1], k / K) for k in range(K + 1)]; hh = [.014 * min(1, math.sin(pi * k / K) * 3.2) ** .7 for k in range(K + 1)]; rows = []
                    for u, q in ((0, -.05), (.18, .08), (.45, .55), (.75, .93), (.92, 1.), (1., .96), (1., .72)): rows.append([(sx(y + d * u, z[k]) + hh[k] * q - (.001 if q <= 0 else 0), y + d * u, z[k]) for k in range(K + 1)])
                    p = grid(rows, lst or st, ref=(0, y, z[1])); p.mir()
                    raw([(sx(y, z[1]) + .0012, y + d * .80, z[1]), (sx(y, z[1]) + .0012, y + d * 1.12, z[1]), (sx(y, z[-2]) + .0012, y + d * 1.12, z[-2]), (sx(y, z[-2]) + .0012, y + d * .80, z[-2])], [(0, 1, 2, 3)], 'dark', (0, y, z[1])).mir()
            for y in (lerp(y0, y1, .12), lerp(y0, y1, .88)):
                zc = a[1] + .05; box(sx(y, zc) + .012, y, zc, .014, .028, .07, 'nickel', .004).mir(); rod([(sx(y, zc + .04) + .02, y, zc + .03), (sx(y, zc + .04) + .028, y, zc + .055)], .007, 'nickel', 5).mir()
    PIV['hood'] = V((0, y1, b[2]))
def cowl(y0, y1, a, W, belt, z0, n0=3.4, st='paint', n1=6., vents=True, tip=0.):
    """Scuttle between hood and windscreen."""
    A = sup(*a, n0, 12); C = sup(W, z0, belt, n1, 12); rows = []
    for i in range(13): t = i / 12; s = t * t * (3 - 2 * t); s = lerp(t, s, .6); r = [(lerp(p[0], q[0], s), lerp(y0, y1, t), lerp(p[1], q[1], s)) for p, q in zip(A, C)]; rows.append(r + [(-x, y, z) for x, y, z in reversed(r[:-1])])
    p = grid(rows, st, ref=(0, (y0 + y1) / 2, z0), thick=.012, inner='inner'); n = len(rows[0]); raw([V(v) + V((0, .01, 0)) for v in rows[0]], [tuple(range(n))], 'inner', (0, y0 + 1, z0)).lod = 2
    if vents:
        with at(lod=1): box(0, lerp(y0, y1, .6), lerp(a[2], belt, .55) + .012, .26, .14, .012, st, .005, rot=(.05, 0, 0))
    return p
def headlamp(x, y, z, r, st='nickel', depth=1., post=None, i=0, tail=True):
    """Pair of headlamps: spun shell, clamp rim, reflector, bulb and fluted lens. Lens and bulb are lamp_l / lamp_r."""
    lathe([(0, .95 * r * depth), (r * .35, .90 * r * depth), (r * .72, .62 * r * depth), (r * .93, .25 * r * depth), (r, .02), (r * 1.05, .012), (r * 1.075, .002), (r * 1.07, -.012), (r * 1.0, -.022), (r * .94, -.020), (r * .93, -.010)], (x, y, z), 'y', 22, st).mir()
    lathe([(r * .94, -.006), (r * .90, r * .12), (r * .72, r * .38), (r * .42, r * .56), (0, r * .62)], (x, y, z), 'y', 20, 'reflector', ref=(x, y + 9, z)).mir(); cyl((x, y - .008, z - r * 1.10), 'z', .010, .03, st, 10).mir()
    with at(node='lamp_l'):
        n = 40; m = 28; rows = []; P = [(.955, -.010), (.9, -.020), (.75, -.029), (.5, -.037), (.25, -.041)]
        def pt(a, b): u = lerp(-.95, .95, a / n); v = lerp(-.95, .95, b / m) * math.sqrt(max(0, 1 - u * u)); q = math.hypot(u, v); return (x + u * r, y + float(np.interp(q, [0, .25, .5, .75, .9, .955], [-.042, -.041, -.037, -.029, -.020, -.010])) - .0016 * abs(math.sin(u * 34)), z + v * r)
        grid([[pt(a, b) for b in range(m + 1)] for a in range(n + 1)], 'light_lens', ref=(x, y + 1, z)).mir(); lathe([(0, -.012), (.008, -.009), (.011, .002), (.007, .016), (.007, .03)], (x, y + r * .30, z), 'y', 10, 'light_head').mir()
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
def bolts(pts, normal, st='steel', r=.008, washer=True):
    """Hex heads with washers, one mesh repeated."""
    p = None; o = V(pts[0]); prof = [(r, 0), (r, r * .75), (r * .84, r * .95), (0, r * .98)]
    for q in pts:
        if p is None: p = [lathe(prof, q, normal, 6, st, cap=.0006)] + ([lathe([(r * 1.45, 0), (r * 1.45, r * .16), (r * .9, r * .2)], q, normal, 8, st, cap=0)] if washer else [])
        else: [x.dup(M.Translation(V(q) - o)) for x in p]
    return p
def rivets(pts, normal, st='paint', r=.009):
    """Round-head rivets at pts (cheap 5-sided domes)."""
    with at(lod=1):
        p = None
        for q in pts:
            if p is None: p = lathe([(r * 1.05, 0), (r * .92, r * .34), (r * .62, r * .62), (0, r * .74)], q, normal, 7, st, cap=0); o = V(q)
            else: p.dup(M.Translation(V(q) - o))
    return p

# ---------- images for lettering and plates ----------
FONTS = dict(serif='liberation/LiberationSerif-Bold.ttf', sans='liberation/LiberationSans-Bold.ttf', ital='liberation/LiberationSerif-BoldItalic.ttf', narrow='liberation/LiberationSans-Bold.ttf', slab='crosextra/Caladea-Bold.ttf', slabi='crosextra/Caladea-BoldItalic.ttf')
def picture(name, w, h, draw, bg=(0, 0, 0, 0), wear=.25, seed=3):
    """Paints lettering at 3x and scales it down. Brush edges, craquelure, scuffs and road dust make it read as old sign paint."""
    from PIL import Image, ImageDraw, ImageFilter
    f = os.path.join(kit.ROOT, '.tmp', 'bake', 'trucks', name.replace(':', '_') + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True); w, h = w * 2, h * 2; K = 4; im = Image.new('RGBA', (w * 2, h * 2), bg); d = ImageDraw.Draw(im); d.im_ = im; draw(d, None, w * 2, h * 2, K)
    a = np.asarray(im.resize((w, h), Image.LANCZOS)).astype(float); g = np.random.default_rng(seed); nz = lambda c: np.asarray(Image.fromarray((g.random((h // c + 3, w // c + 3)) * 255).astype('uint8')).resize((w, h), Image.BICUBIC)).astype(float) / 255
    # hand edge: shift pixels by a small smooth field
    dx, dy = ((nz(14) - .5) * 1.7).round().astype(int), ((nz(14) - .5) * 1.7).round().astype(int); Y, X = np.mgrid[0:h, 0:w]; a = a[np.clip(Y + dy, 0, h - 1), np.clip(X + dx, 0, w - 1)]
    n = nz(60) * .45 + nz(16) * .3 + nz(5) * .25; q = nz(40) * .4 + nz(9) * .3 + nz(2) * .3; crack = np.abs(nz(7) - .5) * nz(30); col = a[..., :3].copy()
    if bg[3] == 0:
        m = col[a[..., 3] > 200].mean(0) if (a[..., 3] > 200).any() else 0; k = a[..., 3:] / 255; col = col * k + m * (1 - k)
    col *= (.70 + .42 * n)[..., None]; al = a[..., 3] * (1 if bg[3] else np.clip((q - wear * .82) * 14, 0, 1) * (crack > .012)); dust = np.clip((nz(90) * .5 + nz(20) * .3 + nz(3) * .2 - .5) * 2.2, 0, .5)[..., None]; col = col * (1 - dust) + np.array([150, 128, 102]) * dust
    if bg[3]: r = np.clip((wear * .9 - q) * 9, 0, 1)[..., None]; col = col * (1 - r) + np.array([82, 48, 30]) * (.6 + .6 * n)[..., None] * r
    Image.fromarray(np.dstack([np.clip(col, 0, 255), al]).astype('uint8')).save(f); return name
def text(d, F, s, cx, cy, size, col, fam='slab', b=True, i=False, K=3, shadow=None, sp=0, arc=0, sq=1., outline=None):
    """Sign-painter lettering centred at (cx, cy) in the picture's nominal pixels: squash, letter spacing, arch, block shade, outline."""
    from PIL import Image, ImageDraw, ImageFont
    sq *= .74 if fam == 'narrow' else 1
    f = ImageFont.truetype('/usr/share/fonts/truetype/' + FONTS['ital' if i and fam == 'serif' else fam], int(size * K)); W = [f.getlength(c) * sq + sp * K for c in s]; T = sum(W) - sp * K; lim = .93 * d.im_.width
    if T > lim: q = lim / T; sq *= q; sp *= q; W = [w * q for w in W]; T = lim
    x = cx * K - T / 2; P = int(size * K * .35)
    for pas in ((0, 1) if shadow else (1,)):
        x = cx * K - T / 2
        for c, w in zip(s, W):
            if c != ' ':
                L = f.getlength(c); g = Image.new('L', (int(L) + 2 * P, int(size * K * 1.5) + 2 * P)); gd = ImageDraw.Draw(g); y0 = g.height // 2; sw = int(outline[1] * K) if outline else 0; u = (x + w / 2 - cx * K) / (T / 2 or 1); y = cy * K + arc * K * u * u
                def put(mask, colr, ox, oy):
                    mk = mask.resize((max(1, int(mask.width * sq)), mask.height), Image.LANCZOS); lay = Image.new('RGBA', mk.size, colr); d.im_.paste(lay, (int(x - P * sq + ox), int(y - y0 + oy)), mk)
                gd.text((P, y0), c, font=f, fill=255, anchor='lm')
                if pas == 0:
                    for t in range(0, int(shadow[1] * K) + 1, 2): put(g, shadow[0], t, t)
                else:
                    if sw: o = Image.new('L', g.size); ImageDraw.Draw(o).text((P, y0), c, font=f, fill=255, anchor='lm', stroke_width=sw); put(o, outline[0], 0, 0)
                    put(g, col, 0, 0)
            x += w
def plate_image(txt, state='TEXAS', yr='33', bg=(24, 25, 28, 255), fg=(222, 205, 160, 255)):
    def dr(d, F, w, h, K):
        d.rounded_rectangle((8, 8, w - 9, h - 9), 34, outline=fg, width=9); text(d, F, txt, 256, 100, 138, fg, 'narrow', K=K, sp=8); text(d, F, f'{state}  19{yr}', 256, 208, 40, fg, 'narrow', K=K, sp=8)
        for x in (.12, .88): d.ellipse((w * x - 16, 36, w * x + 16, 68), fill=(8, 8, 8, 255))
    picture('plate', 512, 248, dr, bg=bg, wear=.30)

# ---------- assembly, bake, LODs, export ----------
_SPEC0 = {}
def reset(paint, dirt=1.):
    _SPEC0 or _SPEC0.update(SPEC); SPEC.clear(); SPEC.update(_SPEC0); kit.reset(); _LET.clear(); PARTS.clear(); PIV.clear(); PAR.clear(); EMPTY.clear(); WHEELS.clear(); TM.OUT.clear(); TM.PAINT[0] = paint; TM.DIRT[0] = dirt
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

def world(s):
    """Clear late-morning sky with a treeline, so paint and nickel have something true to reflect."""
    w = s.world; w.node_tree or setattr(w, 'use_nodes', True); t = w.node_tree; bg = next(n for n in t.nodes if n.type == 'BACKGROUND')
    if bg.inputs[0].links: return
    g = TM.G(w); sk = g.n('ShaderNodeTexSky'); sk.sky_type = 'MULTIPLE_SCATTERING'; sk.sun_disc = False; sk.sun_elevation = math.radians(42); sk.sun_rotation = math.radians(145); g.co = g.n('ShaderNodeTexCoord').outputs['Generated']; sp = g.n('ShaderNodeSeparateXYZ'); g.put(sp.inputs[0], g.co); z = sp.outputs[2]
    hgt = g.math('ADD', .015, g.math('MULTIPLY', g.ramp(g.noise(9., 9), .35, .8), .045)); tr = g.ramp(g.math('SUBTRACT', z, hgt), .006, -.006); gr = g.ramp(z, .0, -.02); c = g.mix(tr, sk.outputs[0], (.16, .19, .10)); c = g.mix(gr, c, (1.1, .85, .6)); g.put(bg.inputs[0], c); bg.inputs[1].default_value = .115
def ground():
    m = bpy.data.materials.get('ground_')
    if m: return m
    m = bpy.data.materials.new('ground_'); m.node_tree or setattr(m, 'use_nodes', True); g = TM.G(m); b = kit.principled(m); g.co = g.n('ShaderNodeTexCoord').outputs['Object']; a, f = g.noise(.6, 8), g.noise(22., 9); c = g.mix(g.ramp(g.math('ADD', g.math('MULTIPLY', a, .5), g.math('MULTIPLY', f, .5)), .35, .65), (.13, .093, .062), (.30, .225, .155)); g.put(b.inputs['Base Color'], c); b.inputs['Roughness'].default_value = .95; bp = g.n('ShaderNodeBump'); bp.inputs['Distance'].default_value = .03; g.put(bp.inputs['Height'], f); g.put(b.inputs['Normal'], bp.outputs[0]); return m
def shots(name, objs, views, size=(900, 600), samples=24, focus=None):
    """Contact sheet: every view in one PNG under shots/blender/. A view is (x,y,z direction[, target, distance factor])."""
    from PIL import Image
    s = bpy.context.scene; s.cycles.samples = samples; s.render.resolution_x, s.render.resolution_y = size; s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'; s.view_settings.exposure = .35; bpy.context.view_layer.update(); world(s)
    P = [o.matrix_world @ V(c) for o in objs if o.type == 'MESH' for c in o.bound_box]; lo = V([min(p[i] for p in P) for i in range(3)]); hi = V([max(p[i] for p in P) for i in range(3)]); mid = (lo + hi) / 2; R = (hi - lo).length / 2; made = []
    def add(n, d): o = bpy.data.objects.new(n, d); s.collection.objects.link(o); made.append(o); return o
    sun = bpy.data.lights.new('sun', 'SUN'); sun.energy = 5.6; sun.angle = .0095; sun.color = (1, .93, .84); add('sun', sun).rotation_euler = (.80, .10, -.60)
    fl = kit.mesh('floor_', [(-60, -60, lo.z), (60, -60, lo.z), (60, 60, lo.z), (-60, 60, lo.z)], [(0, 1, 2, 3)], ground()); made.append(fl); cam = bpy.data.cameras.new('cam'); cam.lens = 55; c = add('cam', cam); s.camera = c; ims = []
    for i, v in enumerate(views):
        tgt, k = (mid, 1.) if len(v) == 3 else (V(v[3]), v[4]); d = V(v[:3]).normalized(); c.location = tgt + d * R * 2.95 * k; c.location.z = max(c.location.z, .12); c.rotation_euler = (tgt - c.location).to_track_quat('-Z', 'Y').to_euler(); f = os.path.join(kit.ROOT, '.tmp', 'bake', 'trucks', f'v_{name}_{i}.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); ims.append(Image.open(f).convert('RGB'))
    n = 2 if len(ims) > 1 else 1; W, H = size; sh = Image.new('RGB', (W * n, H * math.ceil(len(ims) / n)))
    for i, im in enumerate(ims): sh.paste(im, (i % n * W, i // n * H))
    f = os.path.join(kit.ROOT, 'shots', 'blender', name + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True); sh.save(f); print('SHEET', f)
    for o in made: bpy.data.objects.remove(o)
VIEWS = [(-1.1, -1.5, .5), (1.25, 1.35, .75), (1., -.02, .12), (.05, -1., .15)]

def xform(a, m):
    c, t, n, u = a; Q = np.array(m); c = c @ Q[:3, :3].T + Q[:3, 3]; return (c, t[:, ::-1] if np.linalg.det(Q[:3, :3]) < 0 else t, n, u[:, ::-1] if np.linalg.det(Q[:3, :3]) < 0 else u)
def finish(name, paint, final=False, views=None, size=4096, note='', tags=(), zoom=(), hulls=6):
    """Draft: contact sheet of the procedural look. Final: one 4096 atlas (color, normal, occlusion-roughness-metal, masks), nodes, collision, GLB, catalog entry."""
    for im in bpy.data.images: im.source == 'FILE' and im.reload()
    views = views or VIEWS; raws = [arrays(p) for p in PARTS]; wm = M.Rotation(pi, 4, 'Z'); allit = raws + [xform(raws[i], m) for i, p in enumerate(PARTS) for m, _ in p.dups]
    whe = [xform(xform(xform(raws[i], md), M.Translation(-PIV[src])), M.Translation(pos) @ (wm if dst[-1] == 'r' else M())) for dst, src, pos in WHEELS for i, p in enumerate(PARTS) if p.node == src for md in [M()] + [q for q, _ in p.dups]]
    get = lambda n: bpy.data.materials[n]; n0 = sum(len(a[1]) for a in allit) + sum(len(a[1]) for a in whe); print('PARTS', len(PARTS), 'TRIS', n0)
    if not final: shots(name + '_draft', [applyall(build('draft', allit + whe, get))], list(views) + list(zoom), size=(750, 500), samples=14); return
    s = bpy.context.scene; s.render.threads = 3; isflat = lambda m: m.startswith(FLAT); keep = [np.array([not isflat(m) for m in a[2]]) for a in raws]; items = []; pid = []
    for i, (a, k) in enumerate(zip(raws, keep)):
        if k.any(): items.append((a[0], a[1][k], a[2][k], a[3][k])); pid += [i] * int(k.sum())
    pid = np.array(pid); bk = build('bake', items, get); me = bk.data; kit.select([bk]); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=0., area_weight=.3, correct_aspect=False, scale_to_bounds=False); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.average_islands_scale(); bpy.ops.object.mode_set(mode='OBJECT')
    def getuv(): L = me.uv_layers.active; q = np.empty(len(me.loops) * 2); L.uv.foreach_get('vector', q); return q.reshape(-1, 3, 2)
    # small fixings need less of the atlas than panels do
    uv = getuv() * np.array([PARTS[i].uv * (.6 if float((raws[i][0].max(0) - raws[i][0].min(0)).max()) < .06 else 1) for i in pid])[:, None, None]; me.uv_layers.active.uv.foreach_set('vector', uv.reshape(-1))
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(rotate=True, margin_method='FRACTION', margin=.0007, shape_method='CONVEX' if len(pid) < 400000 else 'AABB'); bpy.ops.object.mode_set(mode='OBJECT'); uv = getuv(); fill = float(np.abs((lambda a, b: a[:, 0] * b[:, 1] - a[:, 1] * b[:, 0])(uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0])).sum() / 2); print('UNIQUE', len(pid), 'UV fill', round(fill, 3), uv.min(), uv.max(), flush=True)
    occ = [(a[0], a[1][k], a[2][k], a[3][k]) for a in allit[len(raws):] + whe for k in [np.array([not m.startswith(('glass', 'light_lens', 'decal')) for m in a[2]])] if k.any()]; oc = build('occ', occ, get, wn=False) if occ else None
    def bake(kind, sz, sm):
        im = bpy.data.images.new('b_' + kind, sz, sz, alpha=False, float_buffer=kind == 'normal'); im.colorspace_settings.name = 'sRGB' if kind == 'color' else 'Non-Color'; s.cycles.samples = sm; TM.bake_mode(kind if kind in ('color', 'orm', 'mask') else None)
        for m in me.materials: t = m.node_tree; n = t.nodes.get('BK') or t.nodes.new('ShaderNodeTexImage'); n.name = 'BK'; n.image = im; t.nodes.active = n
        kit.select([bk]); bpy.ops.object.bake(type={'color': 'EMIT', 'orm': 'EMIT', 'mask': 'EMIT', 'ao': 'AO', 'normal': 'NORMAL'}[kind], margin=5 if sz > 2048 else 3, use_clear=True); q = np.empty(sz * sz * 4, 'f'); im.pixels.foreach_get(q); bpy.data.images.remove(im); print('baked', kind, flush=True); return q.reshape(sz, sz, 4)
    s.world.light_settings.distance = .35; H = size // 2; ao = bake('ao', H, 20)[..., 0]; col = bake('color', size, 4); orm = bake('orm', H, 5); msk = bake('mask', H, 4); nor = bake('normal', size, 4); TM.bake_mode(None)
    k5 = [.06, .24, .4, .24, .06]; ao = sum(w * np.roll(ao, i - 2, 0) for i, w in enumerate(k5)); ao = sum(w * np.roll(ao, i - 2, 1) for i, w in enumerate(k5)); ao = np.clip(ao * 1.12, 0, 1); up2 = lambda a: np.repeat(np.repeat(a, 2, 0), 2, 1)
    # grime settles where the air does not reach
    cv = np.clip((.62 - ao) / .5, 0, 1) * (msk[..., 0] + msk[..., 1] + .55).clip(0, 1) * min(1, .25 + TM.DIRT[0]); C2 = up2(cv)[..., None] * .62; col[..., :3] = col[..., :3] * (1 - C2) + np.array([.31, .25, .19]) * C2; orm[..., 1] += (.92 - orm[..., 1]) * cv * .7; orm[..., 2] *= 1 - cv * .6; orm[..., 0] = ao; msk[..., 1] = np.maximum(msk[..., 1], cv); D = os.path.join(kit.ROOT, '.tmp', 'bake', 'trucks')
    from PIL import Image
    def img(n, a, sp, jpg):
        f = os.path.join(D, f'{name}_{n}.' + ('jpg' if jpg else 'png')); Image.fromarray((np.clip(a[::-1, :, :3], 0, 1) * 255 + .5).astype('uint8')).save(f, **(dict(quality=94, subsampling=0) if jpg else {})); im = bpy.data.images.load(f); im.name = f'{name}_{n}'; im.colorspace_settings.name = sp; return im
    ic, io, inn = img('color', col, 'sRGB', 1), img('orm', orm, 'Non-Color', 1), img('normal', nor, 'Non-Color', 0); OUTD = os.path.join(kit.ROOT, 'unreal/BonnieClyde/SourceArt/vehicles'); os.makedirs(OUTD, exist_ok=True); Image.fromarray((np.clip(msk[::-1, :, :3], 0, 1) * 255).astype('uint8')).save(os.path.join(OUTD, name + '_mask.png')); del col, nor, orm, msk
    grp = bpy.data.node_groups.new('glTF Material Output', 'ShaderNodeTree'); grp.interface.new_socket('Occlusion', in_out='INPUT', socket_type='NodeSocketFloat')
    def final_mat(n):
        m = bpy.data.materials.new(n); m.node_tree or setattr(m, 'use_nodes', True); g = TM.G(m); b = kit.principled(m); T = []
        for im in (ic, io, inn): t = g.n('ShaderNodeTexImage'); t.image = im; T.append(t.outputs[0])
        g.put(b.inputs['Base Color'], T[0]); sp = g.n('ShaderNodeSeparateColor'); g.put(sp.inputs[0], T[1]); g.put(b.inputs['Roughness'], sp.outputs[1]); g.put(b.inputs['Metallic'], sp.outputs[2]); nm = g.n('ShaderNodeNormalMap'); g.put(nm.inputs[1], T[2]); g.put(b.inputs['Normal'], nm.outputs[0]); q = g.n('ShaderNodeGroup'); q.node_tree = grp; g.put(q.inputs[0], sp.outputs[0]); m.use_backface_culling = True; return m
    MP, MD = final_mat('paint'), final_mat('detail'); fm = lambda n: get(n) if isflat(n) else (MP if n == 'P' else MD); full_ = {}; c = 0
    for i, (a, k) in enumerate(zip(raws, keep)): nk = int(k.sum()); u = a[3].copy(); u[k] = uv[c:c + nk]; c += nk; full_[i] = (a[0], a[1], np.array([m if isflat(m) else ('P' if m == 'st_paint' else 'D') for m in a[2]], dtype=object), u)
    nodes = {}; oc and bpy.data.objects.remove(oc); bpy.data.objects.remove(bk)
    for i, p in enumerate(PARTS):
        for m, nd in [(None, p.node)] + p.dups: nodes.setdefault(nd, []).append(full_[i] if m is None else xform(full_[i], m))
    root = bpy.data.objects.new(name, None); bpy.context.collection.objects.link(root); objs = [root]; ob = {}; shift = lambda items, d: [(a[0] - np.array(d), *a[1:]) for a in items]
    def empty(n, loc, par): h = bpy.data.objects.new(n, None); bpy.context.collection.objects.link(h); h.location = loc; h.parent = par; objs.append(h); return h
    for nd, it in nodes.items():
        pv = PIV.get(nd, V()); o = applyall(build(nd, shift(it, pv), fm)); ob[nd] = o; objs.append(o); o.location = pv
        if nd.startswith('wheel_'): o.name = nd + '_mesh'; h = empty(nd, pv, root); o.location = (0, 0, 0); o.parent = h; ob[nd] = h
    for nd in nodes:
        if nd.startswith('wheel_') and PAR.get(nd) in ob: ob[nd].parent = ob[PAR[nd]]; ob[nd].location = PIV[nd] - PIV[PAR[nd]]
    for nd in nodes:
        if not nd.startswith('wheel_'):
            pr = PAR.get(nd); ob[nd].parent = ob[pr] if pr in ob else root
            if pr in ob: ob[nd].location = PIV.get(nd, V()) - PIV[pr]
    for dst, src, pos in WHEELS:
        h = empty(dst, pos, root); q = bpy.data.objects.new(dst + '_mesh', bpy.data.objects[src + '_mesh'].data); bpy.context.collection.objects.link(q); q.parent = h; objs.append(q)
        if dst[-1] == 'r': q.rotation_euler = (0, 0, pi)
    for e, p in EMPTY.items(): empty(e, p, root)
    bpy.context.view_layer.update(); ms = [o for o in objs if o.type == 'MESH']; nt = kit.tris(ms)
    # collision: boxes that hug slices of the coachwork from front to back
    B_ = np.concatenate([a[0] for k, it in nodes.items() if not k.startswith(('wheel_', 'steering')) for a in it]); ya, yb = B_[:, 1].min(), B_[:, 1].max(); ucx = []
    for i in range(hulls):
        u0, u1 = lerp(ya, yb, i / hulls), lerp(ya, yb, (i + 1) / hulls); q = B_[(B_[:, 1] >= u0 - .05) & (B_[:, 1] <= u1 + .05)]
        if len(q) < 8: continue
        l, h = np.percentile(q, .5, 0), np.percentile(q, 99.5, 0); x0, x1, z0, z1 = l[0], h[0], l[2], h[2]; o = kit.mesh(f'UCX_body_{i + 1:02d}', [(x, y, z) for z in (z0, z1) for x, y in ((x0, u0), (x1, u0), (x1, u1), (x0, u1))], [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], smooth=False, parent=root); ucx.append(o)
    f = kit.export(f'vehicles/{name}', objs + ucx); [bpy.data.objects.remove(o) for o in ucx]; shots(name, ms, [views[0], views[1], *(list(zoom)[:2] or views[2:4])], size=(900, 600), samples=20)
    P = np.array([o.matrix_world @ V(c) for o in ms for c in o.bound_box]); sz = P.max(0) - P.min(0); cat = os.path.join(OUTD, 'catalog_trucks.json'); J = json.load(open(cat)) if os.path.exists(cat) else []; r3 = lambda v: [round(float(q), 3) for q in v]; wh = {k: r3(PIV[k]) for k in nodes if k.startswith('wheel_')}; wh.update({d: r3(p) for d, _, p in WHEELS})
    J = [j for j in J if j['name'] != name] + [dict(name=name, file=f'vehicles/{name}.glb', mask=f'vehicles/{name}_mask.png', size=r3(sz), tris=nt, mb=round(os.path.getsize(f) / 1e6, 1), tags=list(tags), nodes=sorted(nodes) + [w[0] for w in WHEELS], sockets={k: r3(v) for k, v in EMPTY.items()}, wheels=wh, build=f'tools/blender.sh assets-src/vehicles/trucks.py {name} final', notes=note)]
    json.dump(sorted(J, key=lambda j: j['name']), open(cat, 'w'), indent=1); print('DONE', name, nt, sz, flush=True)
