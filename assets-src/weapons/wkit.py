"""Hand-held asset kit. Author in millimetres as (x, f, z): f = forward (Blender -Y), z up. The gun's right side is -x.
Parts are built with procedural materials, unwrapped into one atlas, baked (colour, occlusion-roughness-metal, normal) and joined per node."""
import bpy, bmesh, math, os, json, time, numpy as np
from mathutils import Vector, Matrix
import kit
PI = math.pi; PARTS = []; PROJ = {}; SOCK = {}; OFF = [0, 0, 0]; ZONES = []; COL = []
CAT = os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'weapons', 'catalog.json'); os.makedirs(os.path.dirname(CAT), exist_ok=True); TMP = os.path.join(kit.ROOT, '.tmp', 'weapons'); os.makedirs(TMP, exist_ok=True)

def start(off=(0, 0, 0)):
    """off: point (x,f,z) in authoring space that becomes the model origin (the grip)."""
    kit.reset(); PARTS.clear(); PROJ.clear(); SOCK.clear(); ZONES.clear(); COL.clear(); OFF[:] = off
def P(x, f, z): return ((x - OFF[0]) / 1000, -(f - OFF[1]) / 1000, (z - OFF[2]) / 1000)

# ---------------------------------------------------------------- shapes
def add(verts, faces, mat, node='', bevel=0, seg=3, sharp=42, small=False, uvw=1, proj=None, solid=True, keep=True, thick=0):
    """verts in mm (x,f,z). bevel in mm."""
    me = bpy.data.meshes.new('p'); me.from_pydata([P(*v) for v in verts], [], faces); me.update()
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    if solid: bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new('p', me); bpy.context.collection.objects.link(o); me.materials.append(mat)
    o['node'] = node; o['bevel'] = bevel; o['seg'] = seg; o['sharp'] = sharp; o['small'] = small; o['uvw'] = uvw; o['thick'] = thick
    if proj: PROJ[o.name] = proj
    if keep: PARTS.append(o.name)
    return o
def ob(n): return bpy.data.objects[n]
def cut(o, *cutters):
    if o.get('bevel'):                     # round the outside before holes are cut; set o['bevel'] again for the new edges
        b = o.modifiers.new('v', 'BEVEL'); b.width = o['bevel'] / 1000; b.segments = o['seg']; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(33); b.use_clamp_overlap = True; kit.apply_modifiers(o); o['bevel'] = 0
    for c in cutters:
        m = o.modifiers.new('b', 'BOOLEAN'); m.object = c; m.operation = 'DIFFERENCE'; m.solver = 'EXACT'
    kit.apply_modifiers(o)
    for c in cutters:
        if c.name in PARTS: PARTS.remove(c.name)
        bpy.data.objects.remove(c)
    return o
def prism(pts, a, b, mat, axis='x', **k):
    """Extrudes a 2D polygon. axis x: pts (f,z); axis f: pts (x,z); axis z: pts (x,f). a..b along the axis."""
    n = len(pts); q = {'x': lambda p, t: (t, p[0], p[1]), 'f': lambda p, t: (p[0], t, p[1]), 'z': lambda p, t: (p[0], p[1], t)}[axis]
    v = [q(p, a) for p in pts] + [q(p, b) for p in pts]
    return add(v, [list(range(n)), list(range(2 * n - 1, n - 1, -1))] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], mat, **k)
def plate(pts, w, mat, x=0, **k): return prism(pts, x - w / 2, x + w / 2, mat, 'x', **k)
def box(c, s, mat, rot=0, **k):
    """rot turns the box in the f-z plane (radians)."""
    ca, sa = math.cos(rot), math.sin(rot); h = [(-1, -1), (1, -1), (1, 1), (-1, 1)]
    return plate([(c[1] + a * s[1] / 2 * ca - b * s[2] / 2 * sa, c[2] + a * s[1] / 2 * sa + b * s[2] / 2 * ca) for a, b in h], s[0], mat, x=c[0], **k)
def lathe(prof, mat, o=(0, 0, 0), axis='f', n=64, closed=False, phase=0, arc=2 * PI, cap=True, **k):
    """prof: [(t, r)]. Turned around the axis through o. closed: the profile is a loop (tube)."""
    v = []; m = len(prof)
    for t, r in prof:
        for i in range(n):
            a = phase + arc * i / n; c, s = math.cos(a) * r, math.sin(a) * r
            v.append({'f': (o[0] + c, o[1] + t, o[2] + s), 'z': (o[0] + c, o[1] + s, o[2] + t), 'x': (o[0] + t, o[1] + c, o[2] + s)}[axis])
    fs = [(j * n + i, j * n + (i + 1) % n, ((j + 1) % m) * n + (i + 1) % n, ((j + 1) % m) * n + i) for j in range(m if closed else m - 1) for i in range(n)]
    if not closed and cap:
        for j in (0, m - 1):
            if prof[j][1] > 1e-6: fs.append([j * n + i for i in range(n)])
    return add(v, [f for f in fs], mat, **k)
def cyl(a, b, r, mat, o=(0, 0, 0), axis='f', ch=.4, n=40, **k):
    """Solid cylinder from a to b along the axis with chamfered ends."""
    return lathe([(a, r - ch), (a + ch, r), (b - ch, r), (b, r - ch)], mat, o, axis, n, **k)
def tube(a, b, r, ri, mat, o=(0, 0, 0), axis='f', ch=.5, n=48, **k):
    return lathe([(a, ri), (a, r - ch), (a + ch, r), (b - ch, r), (b, r - ch), (b, ri)], mat, o, axis, n, closed=True, **k)
def loft(secs, mat, n=40, sq=2.4, cap=True, fine=0, **k):
    """secs: (f, z, half_width, half_height[, tilt radians[, exponent[, x]]]). Section normals follow the tilt: 0 = perpendicular to f."""
    if fine: secs = cr([(tuple(s) + (0, sq, 0)[len(s) - 4:]) for s in secs], fine)
    v = []
    for s in secs:
        f, z, w, h = s[:4]; t = s[4] if len(s) > 4 else 0; e = s[5] if len(s) > 5 else sq; x = s[6] if len(s) > 6 else 0
        for i in range(n):
            a = 2 * PI * (i + .5) / n; c, d = math.cos(a), math.sin(a); X = math.copysign(abs(c) ** (2 / e), c) * w; H = math.copysign(abs(d) ** (2 / e), d) * h
            v.append((x + X, f - H * math.sin(t), z + H * math.cos(t)))
    m = len(secs); fs = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(m - 1) for i in range(n)]
    if cap: fs += [list(range(n)), list(range((m - 1) * n, m * n))]
    return add(v, fs, mat, **k)
def sweep(path, r, mat, n=14, flat=None, closed=False, taper=None, cap=True, **k):
    """Tube along 3D points (x,f,z). flat=(half width, half thickness) gives a strap whose width lies along x."""
    p = [Vector(q) for q in path]; m = len(p); v = []; prev = None
    if taper is not None and len(taper) != m: taper = [float(np.interp(j / (m - 1), np.linspace(0, 1, len(taper)), taper)) for j in range(m)]
    for j in range(m):
        t = ((p[(j + 1) % m] - p[j - 1]) if closed else (p[min(j + 1, m - 1)] - p[max(j - 1, 0)])).normalized()
        if flat: s = Vector((1, 0, 0)); s = (s - t * s.dot(t)).normalized()
        else:
            s = prev if prev else (Vector((1, 0, 0)) if abs(t.x) < .9 else Vector((0, 0, 1))); s = (s - t * s.dot(t)).normalized()
        prev = s; u = t.cross(s); R = r * (taper[j] if taper else 1)
        if flat:
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)): v.append(tuple(p[j] + s * a * flat[0] * (taper[j] if taper else 1) + u * b * flat[1]))
        else:
            for i in range(n): a = 2 * PI * i / n; v.append(tuple(p[j] + s * math.cos(a) * R + u * math.sin(a) * R))
    if flat: n = 4
    fs = [(j * n + i, j * n + (i + 1) % n, ((j + 1) % m) * n + (i + 1) % n, ((j + 1) % m) * n + i) for j in range(m if closed else m - 1) for i in range(n)]
    if not closed and cap: fs += [list(range(n)), list(range((m - 1) * n, m * n))]
    return add(v, fs, mat, **k)
def grid(fn, nu, nv, mat, **k):
    """Open surface fn(u,v)->(x,f,z), u,v in 0..1. Use thick=mm for cloth and paper."""
    v = [fn(i / nu, j / nv) for j in range(nv + 1) for i in range(nu + 1)]; w = nu + 1
    k.setdefault('solid', False); return add(v, [(j * w + i, j * w + i + 1, (j + 1) * w + i + 1, (j + 1) * w + i) for j in range(nv) for i in range(nu)], mat, **k)
def screw(x, f, z, r, mat, side=1, node='', ang=.5):
    ang += (f * 1.7 + z * .9) % 2
    """Slotted domed screw head on a side face (side 1 = +x)."""
    o = lathe([(-side, r), (side * .25, r), (side * .5, r * .93), (side * .75, r * .72), (side * .9, r * .4), (side * .95, 0)], mat, (x, f, z), 'x', 32, node=node, small=True, sharp=50)
    ca, sa = math.cos(ang), math.sin(ang); s = [(-r * 1.1, -.11 * r), (r * 1.1, -.11 * r), (r, .11 * r), (-r, .11 * r)]
    return cut(o, plate([(f + a * ca - b * sa, z + a * sa + b * ca) for a, b in s], 1, mat, x=x + side * 1, keep=False))
def cr(pts, k=4, closed=False):
    """Catmull-Rom through points of any dimension."""
    n = len(pts); out = []
    for i in range(n if closed else n - 1):
        g = lambda j: pts[j % n] if closed else pts[max(0, min(n - 1, j))]
        a, b, c, d = g(i - 1), g(i), g(i + 1), g(i + 2)
        for s in range(k):
            t = s / k; out.append(tuple(.5 * (2 * B + (C - A) * t + (2 * A - 5 * B + 4 * C - D) * t * t + (3 * B - A - 3 * C + D) * t ** 3) for A, B, C, D in zip(a, b, c, d)))
    if not closed: out.append(tuple(pts[-1]))
    return out
def fuse(parts, vox=.35, smooth=3, tris=40000, node='', **k):
    """Welds overlapping parts into one casting with small natural fillets. vox in mm."""
    m = parts[0].data.materials[0]; js = []
    for o in parts:
        if o['bevel']: b = o.modifiers.new('v', 'BEVEL'); b.width = o['bevel'] / 1000; b.segments = max(3, o['seg']); b.limit_method = 'ANGLE'; b.angle_limit = math.radians(33); kit.apply_modifiers(o)
        PARTS.remove(o.name)
    o = join(parts, 'fused'); r = o.modifiers.new('r', 'REMESH'); r.mode = 'VOXEL'; r.voxel_size = vox / 1000; r.use_smooth_shade = True
    if smooth: q = o.modifiers.new('q', 'SMOOTH'); q.factor = .5; q.iterations = smooth
    kit.apply_modifiers(o); n = kit.tris([o])
    if n > tris: d = o.modifiers.new('d', 'DECIMATE'); d.ratio = tris / n; kit.apply_modifiers(o)
    o.data.materials.clear(); o.data.materials.append(m)
    for a, b in dict(node=node, bevel=0, seg=2, sharp=k.get('sharp', 50), small=False, uvw=k.get('uvw', 1), thick=0).items(): o[a] = b
    PARTS.append(o.name); return o
def inside(p, poly):
    c = False; n = len(poly)
    for i in range(n):
        a, b = poly[i], poly[i - 1]
        if (a[1] > p[1]) != (b[1] > p[1]) and p[0] < (b[0] - a[0]) * (p[1] - a[1]) / (b[1] - a[1]) + a[0]: c = not c
    return c
def bvh(objs):
    from mathutils.bvhtree import BVHTree
    vs = []; fs = []
    for o in objs: k = len(vs); vs += [o.matrix_world @ v.co for v in o.data.vertices]; fs += [[k + i for i in f.vertices] for f in o.data.polygons]
    return BVHTree.FromPolygons(vs, fs)
def hit(tree, x, f, z, d):
    """Ray in mm from (x,f,z) along d (x,f,z). Returns (point, normal) in mm or None."""
    v = Vector((d[0], -d[1], d[2])).normalized(); h = tree.ray_cast(Vector(P(x, f, z)), v)
    if h[0] is None: return None
    n = h[1] if h[1].dot(v) < 0 else -h[1]; q = h[0] * 1000; return Vector((q.x + OFF[0], -q.y + OFF[1], q.z + OFF[2])), Vector((n.x, -n.y, n.z))
def checker(target, region, side, mat, pitch=1.35, h=.42, ang=.52, node='', sink=.02, seed=1, skip=()):
    """Real cut checkering: one connected sheet of pyramids laid on the side of a part. region: polygon (f,z)."""
    t = bvh([target]); rng = np.random.default_rng(seed); q = pitch / 2; ca, sa = math.cos(ang), math.sin(ang); C = [sum(p[i] for p in region) / len(region) for i in (0, 1)]; R = max(math.hypot(p[0] - C[0], p[1] - C[1]) for p in region); N = int(R / q / min(ca, sa) / 1.2) + 2
    idx = {}; v = []
    for i in range(-N, N + 1):
        for j in range(-N, N + 1):
            f = C[0] + (i + j) * q * sa; z = C[1] + (i - j) * q * ca
            if abs(f - C[0]) > R or abs(z - C[1]) > R or not inside((f, z), region) or any(abs(f - a) / p + abs(z - b) / q2 < 1 for a, b, p, q2 in skip): continue
            r = hit(t, side * 300, f, z, (-side, 0, 0))
            if not r: continue
            u = (h * (1 - .35 * rng.random() ** 2) if i % 2 and j % 2 else 0) - sink; idx[i, j] = len(v); v.append(tuple(r[0] + r[1] * u))
    fs = [(idx[i, j], idx[i + 1, j], idx[i + 1, j + 1], idx[i, j + 1]) for (i, j) in idx if (i + 1, j) in idx and (i, j + 1) in idx and (i + 1, j + 1) in idx]
    # split each quad towards its peak
    f3 = []
    for a, b, c, d in fs: f3 += [(a, b, c), (a, c, d)]
    o = add(v, f3, mat, node=node, solid=False, sharp=25)
    if o.data.polygons[0].normal.x * side < 0: o.data.flip_normals()
    o['uvp'] = 'x'; return o
def checker_cap(x, f, z, r, mat, node, pitch=1., h=.3):
    """Checkered round button facing forward."""
    v = []; idx = {}; q = pitch / 2; N = int(r / q) + 1
    for i in range(-N, N + 1):
        for j in range(-N, N + 1):
            if math.hypot(i * q, j * q) <= r: idx[i, j] = len(v); v.append((x + i * q, f - .1 + (h if i % 2 and j % 2 else 0), z + j * q))
    o = add(v, [(idx[i, j], idx[i + 1, j], idx[i + 1, j + 1], idx[i, j + 1]) for (i, j) in idx if (i + 1, j) in idx and (i, j + 1) in idx and (i + 1, j + 1) in idx], mat, node=node, solid=False, sharp=25)
    if len(o.data.polygons) and o.data.polygons[0].normal.y > 0: o.data.flip_normals()
    o['uvp'] = 'f'; return o
def cartridge(f, x, z, r, L, br, total, kind, node, tilt=0, case=None, neck=0, axis=1, primer=True):
    """One round, base at f pointing forward. r case radius, L case length, br bullet radius, total bullet length showing. neck: bottleneck radius."""
    case = case or brass(); o = (x, 0, z); a = [(0, 0), (.0, r * .45), (.25, r * .47), (.25, r * .5), (0, r * .52), (0, r - .4), (.4, r), (1.2, r), (1.5, r * .87), (2.4, r * .88), (3, r * .985)]
    if neck: a += [(L * .77, r * .955), (L * .86, neck), (L, neck), (L, neck - .3)]
    else: a += [(L - .6, r * .97), (L, r * .93)]
    c = lathe(a, case, o, n=48, node=node, small=True); m = bpy.data.materials.get('lead') or mat('lead', (.2, .2, .205), (.13, .13, .135), rough=.5, metal=1., scratch=.4, dust=.05)
    if kind == 'jacket' or kind == 'round': m = bpy.data.materials.get('jacket') or mat('jacket', (.5, .3, .2), (.42, .24, .15), rough=.3, metal=1., scratch=.4, dust=.04)
    P_ = {'round': [(0, 1), (.35, .97), (.6, .84), (.8, .62), (.94, .34), (1, 0)], 'jacket': [(0, 1), (.3, .97), (.55, .82), (.78, .52), (.95, .18), (1, 0)], 'lead': [(0, 1), (.35, .96), (.62, .8), (.85, .5), (.97, .2), (1, 0)]}[kind]
    b = lathe(cr([(L - 1 + (total + 1) * t, br * q) for t, q in P_], 5), m, o, n=48, node=node, small=True)
    for q in (c, b):
        for w in q.data.vertices: w.co.y -= f / 1000
        if tilt: rotmm(q, (x, f, z), 'x', -tilt)
    return c, b
def stamp(text, at, size, mat, targets, d=(-1, 0, 0), up=(0, 0, 1), node='', lift=.03, font='/usr/share/fonts/truetype/freefont/FreeSansBold.ttf', space=1.05, spin=0):
    """Roll-marked lettering laid onto the surface. at: centre (x,f,z), d: view direction onto the surface (mm axes)."""
    cu = bpy.data.curves.new('t', 'FONT'); cu.body = text; cu.size = size; cu.align_x = 'CENTER'; cu.align_y = 'CENTER'; cu.resolution_u = 2; cu.space_character = space
    if os.path.exists(font): cu.font = bpy.data.fonts.load(font, check_existing=True)
    o = bpy.data.objects.new('t', cu); bpy.context.collection.objects.link(o); bpy.context.view_layer.update(); me = bpy.data.meshes.new_from_object(o); bpy.data.objects.remove(o)
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm, faces=bm.faces); bmesh.ops.subdivide_edges(bm, edges=[e for e in bm.edges if e.calc_length() > size * .25], cuts=2); bm.to_mesh(me); bm.free()
    D = Vector((d[0], -d[1], d[2])).normalized(); U = Vector((up[0], -up[1], up[2])); U = (U - D * U.dot(D)).normalized(); X = D.cross(U); t = bvh(targets if isinstance(targets, list) else [targets]); c = Vector(P(*at)); M = Matrix.Rotation(spin, 3, D); v = []
    for w in me.vertices:
        p = c + (M @ (X * w.co.x + U * w.co.y)) / 1000 - D * .02; h = t.ray_cast(p, D)
        if h[0] is None or (h[0] - p).length > .15: q = c + (M @ (X * w.co.x + U * w.co.y)) / 1000
        else: n = h[1] if h[1].dot(D) < 0 else -h[1]; q = h[0] + n * lift / 1000
        v.append((q.x * 1000 + OFF[0], -q.y * 1000 + OFF[1], q.z * 1000 + OFF[2]))
    o = add(v, [tuple(f.vertices) for f in me.polygons], mat, node=node, solid=False)
    if len(o.data.polygons) and sum((f.normal.dot(D) for f in o.data.polygons)) > 0: o.data.flip_normals()
    o['uvp'] = 'x' if abs(d[0]) > .7 else 'f' if abs(d[1]) > .7 else 'z'; return o
def seam(pts, targets, d, mat, r=.16, node=''):
    """Hairline joint between two fitted parts, laid along points on a surface."""
    t = bvh(targets if isinstance(targets, list) else [targets]); out = []
    for p in pts:
        h = hit(t, *[p[i] - d[i] * 40 for i in range(3)], d)
        if h: out.append(tuple(h[0]))
    return sweep(out, r, mat, n=5, node=node, small=True) if len(out) > 1 else None
def arc(cx, cy, r, a0, a1, n=8): return [(cx + r * math.cos(a0 + (a1 - a0) * i / n), cy + r * math.sin(a0 + (a1 - a0) * i / n)) for i in range(n + 1)]
def transform(o, M):
    """M acts in metres in Blender space."""
    o.data.transform(M); return o
def rotmm(o, c, axis, ang):
    """Turns a part about point c (mm). axis is 'x','f' or 'z'."""
    p = Vector(P(*c)); ax = {'x': 'X', 'f': 'Y', 'z': 'Z'}[axis]; return transform(o, Matrix.Translation(p) @ Matrix.Rotation(ang, 4, ax) @ Matrix.Translation(-p))
def planar(u0, u1, v0, v1, u='x', v='z'):
    """Projects an image onto a part; ranges in mm."""
    ix = dict(x=0, f=1, z=2); return lambda c: ((c[:, ix[u]] - u0) / (u1 - u0), (c[:, ix[v]] - v0) / (v1 - v0))
def wrap(cx, cf, z0, z1, a0=0, turns=1):
    """Projects an image around a vertical cylinder. a0: angle at the image's left edge."""
    def q(c):
        a = ((np.arctan2(c[:, 0] - cx, c[:, 1] - cf) - a0) / (2 * PI)) % 1; return a / turns, (c[:, 2] - z0) / (z1 - z0)
    q.wrapped = turns; return q

# ---------------------------------------------------------------- materials
class G:
    def __init__(s, name): s.m = bpy.data.materials.new(name); s.t = s.m.node_tree; s.b = kit.principled(s.m)
    def n(s, ty, inp=None, **props):
        d = s.t.nodes.new('ShaderNode' + ty)
        for k, v in props.items(): setattr(d, k, v)
        for k, v in (inp or {}).items():
            if v is None: continue
            sk = d.inputs[k]
            if hasattr(v, 'node'): s.t.links.new(v, sk)
            else: sk.default_value = (*v, 1) if sk.type == 'RGBA' and len(v) == 3 else v
        return d
    def math(s, op, a, b=0, c=0, clamp=False): return s.n('Math', {0: a, 1: b, 2: c}, operation=op, use_clamp=clamp).outputs[0]
    def mix(s, f, a, b, blend='MIX'):
        d = s.n('Mix', data_type='RGBA', blend_type=blend, clamp_factor=True)
        for i, v in ((0, f), (6, a), (7, b)):
            if hasattr(v, 'node'): s.t.links.new(v, d.inputs[i])
            else: d.inputs[i].default_value = (*v, 1) if i and len(v) == 3 else v
        return d.outputs[2]
    def lerp(s, f, a, b): return s.math('ADD', s.math('MULTIPLY', f, b) if not hasattr(b, 'node') else s.math('MULTIPLY', f, b), s.math('MULTIPLY', s.math('SUBTRACT', 1, f), a))
    def step(s, v, a, b): return s.n('MapRange', {'Value': v, 'From Min': a, 'From Max': b}, interpolation_type='SMOOTHSTEP').outputs[0]
    def noise(s, scale, stretch=(1, 1, 1), detail=5, rough=.55, off=0, dist=0):
        p = s.n('NewGeometry').outputs['Position']; v = s.n('Mapping', {'Vector': p, 'Scale': tuple(scale * a for a in stretch), 'Location': (off, off * 1.7, off * .6)}).outputs[0]
        return s.n('TexNoise', {'Vector': v, 'Scale': 1., 'Detail': float(detail), 'Roughness': rough, 'Distortion': dist}).outputs[0]
def lin(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)]; return tuple(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c)
def mat(name, c1, c2=None, rough=.5, metal=0., rvar=.12, var=30, stretch=(1, 1, 1), contrast=(.35, .65), wear=None, wear_amt=.5, wear_rough=.35, wear_metal=1., edge=.8,
        dirt=.7, dust=.12, scratch=0., spots=None, spot_amt=.0, bump=.0, bump_scale=900, bump_stretch=(1, 1, 1), image=None, height=None, himp=.6, wood=0., ao=.006, checker=None, multiply=False, off=0., weave=0, smudge=.0, wspot=1.):
    """Layered procedural surface: two-tone base, scratches, worn edges, spots (rust or stains), grime in corners, dust on top."""
    if name in SOCK: return bpy.data.materials[name]
    g = G(name); c1 = lin(c1) if isinstance(c1, str) else c1; c2 = lin(c2) if isinstance(c2, str) else (c2 or c1)
    col = g.mix(g.step(g.noise(var, stretch, 6, .6, 3.1 + off), *contrast), c1, c2); H = g.noise(bump_scale, bump_stretch, 3, .5, 7.7); hs = [(H, bump)]
    if wood:
        fig = g.step(g.noise(var * 9, stretch, 5, .65, 17 + off, .6), .35, .7); col = g.mix(g.math('MULTIPLY', fig, .38 * wood), col, tuple(x * .5 for x in c1)); hs.append((g.math('SUBTRACT', 1, fig), .012 * wood))
        ring = g.step(g.noise(var * 3.2, stretch, 3, .5, 9 + off, 1.2), .4, .62); col = g.mix(g.math('MULTIPLY', ring, .55 * wood), col, tuple(x * .35 for x in c1))
        pore = g.step(g.noise(var * 28, tuple(a if a > .5 else a * .35 for a in stretch), 2, .5, 1.3), .57, .7); col = g.mix(g.math('MULTIPLY', pore, .5 * wood), col, tuple(x * .22 for x in c1)); hs.append((g.math('SUBTRACT', 1, pore), .045 * wood))
    if image:
        uv = g.n('UVMap', uv_map='src').outputs[0]; im = g.n('TexImage', {'Vector': uv}, image=bpy.data.images.load(image), extension='EXTEND').outputs[0]
        col = g.mix(.35, im, col, 'MULTIPLY') if not multiply else g.mix(1., im, g.mix(.15, col, (1, 1, 1)), 'MULTIPLY')
    R = g.math('ADD', rough, g.math('MULTIPLY', g.math('SUBTRACT', g.noise(120, (1, 1, 1), 6, .65, 5), .5), rvar * 2)); M = metal
    if scratch:
        sc = g.math('MAXIMUM', g.step(g.noise(1500, (1, .03, .25), 2, .5, 2), .69, .74), g.step(g.noise(1300, (.2, 1, .035), 2, .5, 8), .70, .75)); sc = g.math('MULTIPLY', g.math('MULTIPLY', sc, scratch), g.step(g.noise(25, (1, 1, 1), 3, .5, 6), .45, .65))
        col = g.mix(sc, col, lin(wear) if wear else tuple(min(1, x * 1.8 + .02) for x in c2)); R = g.math('ADD', R, g.math('MULTIPLY', sc, .12)); hs.append((sc, -.05))
    g.ao = ao; g.edge = edge; uvm = g.n('UVMap', uv_map='atlas').outputs[0]; g.mk = g.n('TexImage', {'Vector': uvm}); spm = g.n('SeparateColor', {0: g.mk.outputs[0]}); A = spm.outputs[0]; g.wide = spm.outputs[2]
    if smudge:   # finger grease and handling: broad soft patches of different gloss
        sm = g.step(g.noise(38, (1, 1, 1), 5, .6, 21, 1.5), .42, .62); R = g.math('ADD', R, g.math('MULTIPLY', sm, smudge)); R = g.math('ADD', R, g.math('MULTIPLY', g.step(g.noise(650, (1, 1, 1), 3, .6, 23), .5, .7), smudge * .35))
    if wear:
        e = spm.outputs[1]; e = g.math('MULTIPLY', e, g.step(A, .55, .9)); e = g.math('ADD', e, g.math('MULTIPLY', g.math('SUBTRACT', g.noise(160, (1, 1, 1), 6, .7, 4), .62), 1.6 * wspot))
        for zx, zf, zz, zr, za in ZONES:   # places that hands, holsters and tables polish
            ds = g.n('VectorMath', {0: g.n('NewGeometry').outputs['Position'], 1: P(zx, zf, zz)}, operation='DISTANCE').outputs['Value']; near = g.math('SUBTRACT', 1, g.step(ds, zr * .0004, zr * .001)); e = g.math('ADD', e, g.math('MULTIPLY', near, g.math('MULTIPLY', g.noise(75, (1, 1, 1), 8, .7, 31), za * 1.15)))
        w = g.math('MULTIPLY', g.step(e, .12, .62), wear_amt * 1.4, clamp=True); col = g.mix(w, col, lin(wear)); R = g.lerp(w, R, wear_rough); M = g.lerp(w, M, wear_metal) if metal != wear_metal else M
    if spots:
        sp = g.math('MULTIPLY', g.step(g.noise(90, (1, 1, 1), 8, .72, 11), .66 - .22 * spot_amt, .74 - .1 * spot_amt), g.step(g.noise(18, (1, 1, 1), 2, .5, 12), .4, .6)); col = g.mix(sp, col, lin(spots)); R = g.lerp(sp, R, .85); M = g.lerp(sp, M, 0.); hs.append((sp, .12))
    if checker:
        p = g.n('NewGeometry').outputs['Position']; sx = g.n('SeparateXYZ', {0: p}); k = 2 * PI / (checker / 1000)
        a = g.math('SINE', g.math('MULTIPLY', g.math('ADD', g.math('MULTIPLY', sx.outputs[1], 1.), g.math('MULTIPLY', sx.outputs[2], .62)), k)); b = g.math('SINE', g.math('MULTIPLY', g.math('SUBTRACT', g.math('MULTIPLY', sx.outputs[1], 1.), g.math('MULTIPLY', sx.outputs[2], .62)), k))
        d = g.math('MULTIPLY', g.math('ADD', g.math('MINIMUM', a, b), 1), .5); hs.append((d, .8)); col = g.mix(g.math('MULTIPLY', g.step(d, .35, 0), .65), col, (.01, .006, .004))
    if weave:
        p = g.n('NewGeometry').outputs['Position']; sx = g.n('SeparateXYZ', {0: p}); k = 2 * PI / (weave / 1000); q = [g.math('SINE', g.math('MULTIPLY', sx.outputs[i], k)) for i in (0, 1, 2)]
        d = g.math('ADD', g.math('MULTIPLY', g.math('MULTIPLY', g.math('ADD', q[0], q[1]), q[2]), .25), .5); hs.append((d, .5)); col = g.mix(g.math('MULTIPLY', g.step(d, .5, .1), .4), col, tuple(x * .3 for x in c1))
    gr = g.math('MULTIPLY', g.math('SUBTRACT', 1, g.step(A, .25, .95)), dirt); col = g.mix(gr, col, tuple(.05 * x + y for x, y in zip(c1, (.012, .009, .006)))); R = g.lerp(g.math('MULTIPLY', gr, .7), R, .8)
    if dust:
        nz = g.n('SeparateXYZ', {0: g.n('NewGeometry').outputs['Normal']}).outputs[2]; du = g.math('MULTIPLY', g.math('MULTIPLY', g.math('ADD', g.math('MULTIPLY', g.step(nz, .3, 1), .85), .1), g.math('MULTIPLY', g.step(g.noise(45, (1, 1, 1), 7, .7, 15), .3, .8), g.step(g.noise(900, (1, 1, 1), 4, .7, 16), .3, .62))), dust); col = g.mix(du, col, lin('#a08a68')); R = g.lerp(du, R, .95); M = g.lerp(du, M, 0.)
    nrm = None
    if height:
        uv = g.n('UVMap', uv_map='src').outputs[0]; hi = g.n('TexImage', {'Vector': uv}, image=bpy.data.images.load(height), extension='EXTEND').outputs[0]; hs.append((hi, himp))
    tot = None
    for h, a in hs:
        if a: x = g.math('MULTIPLY', h, a); tot = x if tot is None else g.math('ADD', tot, x)
    if tot is not None: nrm = g.n('Bump', {'Height': tot, 'Strength': 1., 'Distance': .0006}).outputs[0]; g.t.links.new(nrm, g.b.inputs['Normal'])
    R = g.math('MAXIMUM', g.math('MINIMUM', R, 1.), .08)
    for sk, v in (('Base Color', col), ('Roughness', R), ('Metallic', M)):
        if hasattr(v, 'node'): g.t.links.new(v, g.b.inputs[sk])
        else: g.b.inputs[sk].default_value = v
    SOCK[name] = (g, col, R, M); return g.m
def clear(name, color, alpha=.3, rough=.06, metal=0.):
    """Constant see-through material (glass, liquid); it is not baked."""
    if name in ('glass_clear', 'glass_crystal'): color = tuple(c * .1 for c in color)            # clear glass has reflections, not a milky body colour
    m = kit.material(name, color, rough, metal); b = kit.principled(m); b.inputs['Alpha'].default_value = alpha; b.inputs['IOR'].default_value = 1.5
    m.surface_render_method = 'BLENDED'; m.use_backface_culling = True; return m

# ---- the family palette
def blued(**k): return mat('blued', (.045, .05, .066), (.075, .08, .1), rough=.3, metal=1., wear='#b9b4a8', wear_amt=.5, scratch=.22, dust=.06, dirt=.6, spots='#5a3a22', spot_amt=.1, smudge=.16, bump=.012, bump_scale=2600, bump_stretch=(1, .04, 1), **k)
def park(**k): return mat('park', (.05, .052, .05), (.085, .088, .082), rough=.55, metal=1., wear='#a9a59a', wear_amt=.45, scratch=.2, dust=.1, bump=.05, spots='#5a3a22', spot_amt=.15, **k)
def bright(**k): return mat('bright', (.42, .41, .39), (.3, .29, .275), rough=.3, metal=1., scratch=.4, dust=.03, dirt=.7, spots='#5d4025', spot_amt=.1, **k)
def nickel(**k): return mat('nickel', (.62, .6, .56), (.48, .46, .42), rough=.18, metal=1., scratch=.4, dust=.05, dirt=.75, **k)
def iron(**k): return mat('iron', (.06, .055, .05), (.12, .1, .085), rough=.6, metal=1., wear='#8d8579', wear_amt=.5, spots='#6b3d20', spot_amt=.7, scratch=.4, dust=.15, bump=.25, **k)
def brass(**k): return mat('brass', (.52, .33, .1), (.36, .21, .07), rough=.28, metal=1., scratch=.35, dust=.05, dirt=.8, wear='#e0bd72', wear_amt=.35, **k)
def walnut(along=(1, .07, 1), **k): k.setdefault('bump', .05); return mat('walnut', '#462917', '#69422a', rough=.4, contrast=(.3, .7), smudge=.12, var=70, stretch=along, wood=.9, wear='#a27748', wear_amt=.33, wear_metal=0., wear_rough=.5, scratch=.35, dust=.08, edge=2.2, **k)
def checkwood(**k): return mat('checkwood', '#3f2415', '#623c25', rough=.42, contrast=(.3, .7), var=95, stretch=(1, .5, .07), wood=1., wear='#8d6238', wear_amt=.3, wear_metal=0., wear_rough=.5, dust=.06, scratch=.3, bump=.04, smudge=.1, ao=.0025, dirt=.8, **k)
def black(**k): return mat('black', (.012, .012, .012), (.02, .019, .018), rough=.35, dust=.12, scratch=.3, wear='#4a4640', wear_metal=0., wear_amt=.3, **k)
def dark(**k): return mat('dark', (.004, .004, .004), rough=.9, dust=0, rvar=0, **k)
def leather(**k): return mat('leather', '#4d2c17', '#6d4224', rough=.55, var=60, bump=.5, bump_scale=700, wear='#94683d', wear_metal=0., wear_rough=.7, wear_amt=.4, scratch=.3, edge=1.5, **k)

def kitstamp(): return mat('stamp', (.15, .145, .13), (.07, .068, .062), rough=.7, metal=1., dust=.3, dirt=.1)

# ---------------------------------------------------------------- cook, bake, export
def cook():
    objs = []
    for nme in PARTS:
        o = ob(nme); o['nf'] = len(o.data.polygons)
        if o['thick']: m = o.modifiers.new('s', 'SOLIDIFY'); m.thickness = o['thick'] / 1000; m.offset = 0
        if o['bevel']: m = o.modifiers.new('v', 'BEVEL'); m.width = o['bevel'] / 1000; m.segments = o['seg']; m.limit_method = 'ANGLE'; m.angle_limit = math.radians(33); m.use_clamp_overlap = True
        kit.apply_modifiers(o); me = o.data
        for uv in list(me.uv_layers): me.uv_layers.remove(uv)
        bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.dissolve_degenerate(bm, dist=1e-6, edges=bm.edges); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4]); bm.to_mesh(me); bm.free()
        me.shade_smooth(); me.set_sharp_from_angle(angle=math.radians(o['sharp'])); w = o.modifiers.new('w', 'WEIGHTED_NORMAL'); w.keep_sharp = True; w.weight = 60; kit.apply_modifiers(o); me = o.data
        me.uv_layers.new(name='atlas'); s = me.uv_layers.new(name='src'); n = len(me.vertices); c = np.empty(n * 3); me.vertices.foreach_get('co', c); c = c.reshape(-1, 3) * 1000; c[:, 1] *= -1; c += np.array(OFF)
        li = np.empty(len(me.loops), int); me.loops.foreach_get('vertex_index', li)
        if nme in PROJ:
            q = PROJ[nme]
            if q == 'flat': fa = np.empty(n * 2, 'f'); me.attributes['flat'].data.foreach_get('vector', fa); u, v = fa.reshape(-1, 2).T.astype(float)
            else: u, v = q(c)
            u = u[li].copy(); v = v[li]
            if getattr(q, 'wrapped', 0):
                for p in me.polygons:
                    r = range(p.loop_start, p.loop_start + p.loop_total); mx = max(u[i] for i in r)
                    for i in r:
                        if mx - u[i] > .5 / q.wrapped: u[i] += 1 / q.wrapped
            s.uv.foreach_set('vector', np.stack([u, v], 1).astype('f').ravel())
        me.uv_layers.active = me.uv_layers['atlas']; me.uv_layers['atlas'].active_render = True; objs.append(o)
    return objs
def unwrap(objs, margin):
    kit.select(sorted(objs, key=lambda o: 'uvp' in o)); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=0, area_weight=.3, scale_to_bounds=False); bpy.ops.object.mode_set(mode='OBJECT')
    for o in objs:
        me = o.data; uv = me.uv_layers['atlas'].uv; a = np.empty(len(me.loops) * 2, 'f'); uv.foreach_get('vector', a); a = a.reshape(-1, 2); A = U = 0.
        for p in me.polygons:
            A += p.area; q = a[p.loop_start:p.loop_start + p.loop_total]; U += abs(np.dot(q[:, 0], np.roll(q[:, 1], -1)) - np.dot(q[:, 1], np.roll(q[:, 0], -1))) / 2
        if U > 0: a *= math.sqrt(A / U) * o['uvw']; uv.foreach_set('vector', a.ravel())
    for o in objs:
        if PROJ.get(o.name) == 'flat' and 'uvp' not in o:      # printed sheets keep their picture in one piece; the hidden side is a small second piece
            me = o.data; L = len(me.loops); a = np.empty(L * 2, 'f'); me.uv_layers['src'].uv.foreach_get('vector', a); a = a.reshape(-1, 2).copy(); sz = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', sz); sz = np.ptp(sz.reshape(-1, 3), 0); a[:, 0] *= max(1e-3, sz[0]) * o['uvw']; a[:, 1] *= max(1e-3, sz[1]) * o['uvw'] * o.get('vs', 1)
            for q in me.polygons[o['nf']:2 * o['nf']] if o['thick'] else (): a[q.loop_start:q.loop_start + q.loop_total] *= o.get('back', 1); a[q.loop_start:q.loop_start + q.loop_total, 0] += 10
            me.uv_layers['atlas'].uv.foreach_set('vector', a.ravel()); continue
        if 'uvp' not in o: continue
        me = o.data; n = len(me.vertices); c = np.empty(n * 3, 'f'); me.vertices.foreach_get('co', c); c = c.reshape(-1, 3); li = np.empty(len(me.loops), int); me.loops.foreach_get('vertex_index', li); ix = {'x': (1, 2), 'f': (0, 2), 'z': (0, 1)}[o['uvp']]
        me.uv_layers['atlas'].uv.foreach_set('vector', (c[:, ix][li] * o['uvw']).astype('f').ravel())
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(rotate=True, scale=True, margin_method='FRACTION', margin=margin, shape_method='CONCAVE' if len(objs) < 150 else 'CONVEX'); bpy.ops.object.mode_set(mode='OBJECT')
def bake(objs, name, size, samples):
    s = bpy.context.scene; s.cycles.use_denoising = False; mats = {m.name: m for o in objs for m in o.data.materials}; out = {}
    mimg = bpy.data.images.new('mask', size // 2, size // 2, alpha=False, float_buffer=True); mimg.colorspace_settings.name = 'Non-Color'; mimg.generated_color = (1, 0, 1, 1); tmp = []
    for m in mats.values():
        g = SOCK[m.name][0]; t = g.t; i = t.nodes.new('ShaderNodeTexImage'); i.image = mimg; t.nodes.active = i; outn = next(n for n in t.nodes if n.type == 'OUTPUT_MATERIAL')
        bv = g.n('Bevel', {'Radius': g.edge / 1000}, samples=6).outputs[0]; nm = g.n('NewGeometry').outputs['Normal']; ed = g.math('MULTIPLY', g.math('SUBTRACT', 1, g.n('VectorMath', {0: bv, 1: nm}, operation='DOT_PRODUCT').outputs['Value']), 5.)
        em = g.n('Emission', {0: g.n('CombineColor', {0: g.n('AmbientOcclusion', {'Distance': g.ao}, samples=6).outputs['AO'], 1: ed, 2: g.n('AmbientOcclusion', {'Distance': .03}, samples=6).outputs['AO']}).outputs[0]}); t.links.new(em.outputs[0], outn.inputs['Surface']); tmp.append((t, i))
    s.cycles.samples = 6; kit.select(objs); bpy.ops.object.bake(type='EMIT', margin=8, margin_type='EXTEND', use_clear=False)
    for t, i in tmp: t.nodes.remove(i)
    for m in mats.values(): SOCK[m.name][0].mk.image = mimg
    for ch in ('color', 'orm', 'normal'):
        img = bpy.data.images.new(f'{name}_{ch}', size, size, alpha=False)
        if ch != 'color': img.colorspace_settings.name = 'Non-Color'
        img.generated_color = (.5, .5, 1, 1) if ch == 'normal' else (.02, .02, .02, 1); tmp = []
        for m in mats.values():
            g, col, R, M = SOCK[m.name]; t = g.t; i = t.nodes.new('ShaderNodeTexImage'); i.image = img; t.nodes.active = i; outn = next(n for n in t.nodes if n.type == 'OUTPUT_MATERIAL'); tmp.append((t, i))
            if ch != 'normal':
                em = t.nodes.new('ShaderNodeEmission')
                if ch == 'color': src = col
                else: A = g.wide; src = g.n('CombineColor', {0: A, 1: R, 2: M}).outputs[0]
                if hasattr(src, 'node'): t.links.new(src, em.inputs[0])
                else: em.inputs[0].default_value = (*src[:3], 1)
                t.links.new(em.outputs[0], outn.inputs['Surface'])
            else: t.links.new(g.b.outputs[0], outn.inputs['Surface'])
        s.cycles.samples = samples if ch != 'normal' else 2; kit.select(objs); bpy.ops.object.bake(type='EMIT' if ch != 'normal' else 'NORMAL', margin=6, margin_type='EXTEND', use_clear=True); print('PASS', ch, time.time(), flush=True)
        for t, i in tmp: t.nodes.remove(i)
        img.filepath_raw = os.path.join(TMP, f'{name}_{ch}.' + ('png' if ch == 'normal' else 'jpg')); img.file_format = 'PNG' if ch == 'normal' else 'JPEG'; img.save(quality=94 if ch != 'normal' else 100); img.pack(); out[ch] = img
    return out
def baked_material(name, im):
    m = bpy.data.materials.new(name); t = m.node_tree; b = kit.principled(m); T = {}
    for ch, i in im.items(): n = t.nodes.new('ShaderNodeTexImage'); n.image = i; T[ch] = n
    t.links.new(T['color'].outputs[0], b.inputs['Base Color']); sp = t.nodes.new('ShaderNodeSeparateColor'); t.links.new(T['orm'].outputs[0], sp.inputs[0]); t.links.new(sp.outputs[1], b.inputs['Roughness']); t.links.new(sp.outputs[2], b.inputs['Metallic'])
    nm = t.nodes.new('ShaderNodeNormalMap'); t.links.new(T['normal'].outputs[0], nm.inputs['Color']); t.links.new(nm.outputs[0], b.inputs['Normal'])
    gr = bpy.data.node_groups.get('glTF Material Output') or bpy.data.node_groups.new('glTF Material Output', 'ShaderNodeTree')
    if not gr.interface.items_tree: gr.interface.new_socket('Occlusion', in_out='INPUT', socket_type='NodeSocketFloat')
    gn = t.nodes.new('ShaderNodeGroup'); gn.node_tree = gr; t.links.new(sp.outputs[0], gn.inputs[0]); return m
def join(objs, name):
    kit.select(objs)
    if len(objs) > 1: bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active; o.name = name; o.data.name = name; return o
def finish(name, size=4096, pivots=None, empties=None, views=((-1.5, -.45, .5), (1.2, -1.2, .7)), tags=(), notes='', samples=2, margin=.0025, lods=(), matname=None, zoom=None, px=(900, 600)):
    """pivots {node:(x,f,z)} and empties {name:(x,f,z)} in authoring mm. A part with node '' joins the root mesh."""
    size = int(os.environ.get('SIZE', size)); t0 = time.time(); pivots = pivots or {}; objs = cook(); solid = [o for o in objs if o.data.materials[0].name in SOCK]; unwrap(solid, margin); print('UNWRAP', round(time.time() - t0), flush=True); cps = []
    for o in solid: c = o.copy(); c.data = o.data.copy(); bpy.context.collection.objects.link(c); cps.append(c)
    one = join(cps, 'bake_copy')                       # one object bakes far faster than hundreds
    for o in objs: o.hide_render = True
    im = bake([one], name, size, samples); bpy.data.objects.remove(one)
    for o in objs: o.hide_render = False
    print('BAKED', round(time.time() - t0), flush=True); bm = baked_material(matname or name, im)
    for o in solid: o.data.materials.clear(); o.data.materials.append(bm)
    for o in objs:
        o.data.uv_layers.remove(o.data.uv_layers['src'])
        if o in solid: continue
    low = [o for o in objs if not o['small']]; L = []
    for i, r in enumerate(lods):
        cs = []
        for o in low: c = o.copy(); c.data = o.data.copy(); bpy.context.collection.objects.link(c); cs.append(c)
        c = join(cs, f'{name}_LOD{i + 1}'); me = c.data
        if me.attributes.get('custom_normal'): me.attributes.remove(me.attributes['custom_normal'])
        bmm = bmesh.new(); bmm.from_mesh(me); bmesh.ops.remove_doubles(bmm, verts=bmm.verts, dist=.0002); bmm.to_mesh(me); bmm.free()
        full = kit.tris(objs); d = c.modifiers.new('d', 'DECIMATE'); d.ratio = min(1, r * full / max(1, kit.tris([c]))); kit.apply_modifiers(c); c.data.shade_smooth(); c.data.set_sharp_from_angle(angle=math.radians(50)); L.append(c)
    groups = {}
    for o in objs: groups.setdefault(o['node'], []).append(o)
    root = join(groups.pop(''), name); nodes = [root]
    for nd, os_ in groups.items():
        o = join(os_, nd); pv = Vector(P(*pivots.get(nd, OFF))); o.data.transform(Matrix.Translation(-pv)); o.location = pv; o.parent = root; nodes.append(o)
    for nd, p in (empties or {}).items(): e = bpy.data.objects.new(nd, None); e.empty_display_size = .01; e.location = P(*p); e.parent = root; bpy.context.collection.objects.link(e); nodes.append(e)
    for o in nodes + L:
        for k in ('node', 'bevel', 'seg', 'sharp', 'small', 'uvw', 'thick', 'uvp', 'nf', 'vs', 'back'):
            if k in o: del o[k]
    bpy.context.view_layer.update(); ms = [o for o in nodes if o.type == 'MESH']; n = kit.tris(ms); ux = []
    if COL: hs = [[(c[0] + a * z[0] / 2, c[1] + b * z[1] / 2, c[2] + d * z[2] / 2) for a in (-1, 1) for b in (-1, 1) for d in (-1, 1)] for c, z in COL]
    else: hs = [[(v.co.x * 1000 + OFF[0], -v.co.y * 1000 + OFF[1], v.co.z * 1000 + OFF[2]) for v in root.data.vertices]]
    for i, h in enumerate(hs):
        b = bmesh.new(); [b.verts.new(P(*q)) for q in h]; bmesh.ops.convex_hull(b, input=b.verts); [b.verts.remove(v) for v in list(b.verts) if not v.link_faces]; me = bpy.data.meshes.new('ux'); b.to_mesh(me); b.free(); u = bpy.data.objects.new(f'UCX_{name}_{i + 1:02d}', me); bpy.context.collection.objects.link(u)
        if len(me.polygons) > 60: d = u.modifiers.new('d', 'DECIMATE'); d.ratio = 60 / len(me.polygons); kit.apply_modifiers(u)
        u.name = f'UCX_{name}_{i + 1:02d}'; u.parent = root; ux.append(u)
    kit.export('weapons/' + name, nodes + ux)
    for u in ux: bpy.data.objects.remove(u)
    pts = [o.matrix_world @ v.co for o in ms for v in o.data.vertices]; sz = [max(p[i] for p in pts) - min(p[i] for p in pts) for i in range(3)]
    cat = json.load(open(CAT)) if os.path.exists(CAT) else []; cat = [c for c in cat if c['name'] != name]
    cat.append(dict(name=name, file=f'weapons/{name}.glb', size=[round(sz[0], 3), round(sz[2], 3), round(sz[1], 3)], tris=n, tags=list(tags), nodes=[o.name for o in nodes[1:] if o.type == 'MESH'], sockets=sorted(empties or {}), textures=size, notes=notes)); json.dump(sorted(cat, key=lambda c: c['name']), open(CAT, 'w'), indent=1)
    for o in L: o.hide_render = True
    print('TRIS', name, n, [kit.tris([o]) for o in L], 'size', sz)
    bpy.context.scene.cycles.use_denoising = True
    if os.environ.get('NOVIEW'): return
    k = int(os.environ.get('VIEWS', 9)); studio('wp_' + name, ms, px, views[:k]); zoom = (zoom or [])[:k]
    if zoom: closeup(name, zoom)
    if os.environ.get('LODVIEW'):
        for o in ms: o.hide_render = True
        for i, o in enumerate(L): o.hide_render = False; kit.preview(f'wp_{name}_LOD{i + 1}', [o], (600, 400), views[:1]); o.hide_render = True
def studio(name, objs, size=(1100, 620), views=((-1, -1, .5),), samples=40, floor=(.16, .13, .1)):
    """Product-photo light: large soft boxes over a dark table, so metal has something to reflect."""
    if 'VIEWS' in os.environ: samples = 14; size = (int(size[0] * .8), int(size[1] * .8))
    s = bpy.context.scene; s.cycles.samples = samples; s.render.resolution_x, s.render.resolution_y = size; s.cycles.use_denoising = True; s.cycles.max_bounces = 5; made = []
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]; lo = Vector([min(p[i] for p in pts) for i in range(3)]); hi = Vector([max(p[i] for p in pts) for i in range(3)]); mid = (lo + hi) / 2; r = (hi - lo).length / 2
    ap = [(o.matrix_world @ Vector(c)).z for o in s.objects if o.type == 'MESH' and not o.hide_render for c in o.bound_box]
    def put(n, d): o = bpy.data.objects.new(n, d); s.collection.objects.link(o); made.append(o); return o
    if not s.world.node_tree: s.world.use_nodes = True
    nt = s.world.node_tree; bg = next((n for n in nt.nodes if n.type == 'BACKGROUND'), None) or nt.nodes.new('ShaderNodeBackground'); on = next((n for n in nt.nodes if n.type == 'OUTPUT_WORLD'), None) or nt.nodes.new('ShaderNodeOutputWorld'); nt.links.new(bg.outputs[0], on.inputs[0]); bg.inputs[0].default_value = (.5, .56, .66, 1); bg.inputs[1].default_value = .7
    def soft(v, sz, e, c, asp=1.):
        l = bpy.data.lights.new('a', 'AREA'); l.shape = 'RECTANGLE'; l.size = sz * r; l.size_y = sz * r * asp; l.energy = e * r * r * 130; l.color = c; o = put('a', l); d = Vector(v).normalized(); o.location = mid + d * r * 4; o.rotation_euler = (d).to_track_quat('Z', 'Y').to_euler()
    v0 = Vector(views[0]); sd = 1 if v0.x > 0 else -1
    for i, v in enumerate(views):
        for o in made: bpy.data.objects.remove(o)
        made.clear(); d = Vector(v).normalized(); side = d.cross(Vector((0, 0, 1))).normalized()
        soft(d * .25 + Vector((0, 0, 1)) + side * .3, 3.2, 1.5, (1, .96, .9), .7); soft(d * .4 - side * 1.1 + Vector((0, 0, .5)), 1.6, 1., (1, .93, .84), 2.); soft(-d * 1. + side * .8 + Vector((0, 0, .7)), 1.4, 1.3, (.8, .89, 1), 2.4)
        fl = kit.mesh('floor_', [(-50, -50, min(ap)), (50, -50, min(ap)), (50, 50, min(ap)), (-50, 50, min(ap))], [(0, 1, 2, 3)], kit.material('table_', floor, .75)); made.append(fl)
        cam = bpy.data.cameras.new('cam'); cam.lens = 85; cam.clip_start = .001; c = put('cam', cam); s.camera = c; c.location = mid + d * r * 5.2; c.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
        s.render.filepath = os.path.join(kit.ROOT, 'shots', 'blender', f'{name}_{i}.png'); bpy.ops.render.render(write_still=True); print('PREVIEW', s.render.filepath)
    for o in made: bpy.data.objects.remove(o)
def closeup(name, zoom):
    """zoom: [(centre mm (x,f,z), radius mm, view dir)]"""
    for i, (c, r, v) in enumerate(zoom):
        b = bpy.data.meshes.new('q'); p = Vector(P(*c)); h = r / 1000 / 1.7; b.from_pydata([tuple(p + Vector((a, d, e)) * h) for a in (-1, 1) for d in (-1, 1) for e in (-1, 1)], [], []); o = bpy.data.objects.new('q', b); bpy.context.collection.objects.link(o); bpy.context.view_layer.update()
        o.data.materials.clear(); studio(f'wp_{name}_z{i}', [o], (1000, 667), (v,)); bpy.data.objects.remove(o)
def run(table, argv):
    for n in (argv or list(table)): table[n]()

# ---------------------------------------------------------------- soft things
def cloth_strand(path, r, mat, folds=5, amp=.35, twist=1.2, n=48, taper=None, seed=1, fine=6, **k):
    """A rag or bunched cloth pulled through a hole: a tube whose section is pleated and twists along its length."""
    rng = np.random.default_rng(seed); a1, a2 = rng.random(2) * 6.28; p = [Vector(q) for q in cr(path, fine)]; m = len(p); v = []; prev = None
    for j in range(m):
        t = (p[min(j + 1, m - 1)] - p[max(j - 1, 0)]).normalized(); s = prev if prev else Vector((1, 0, .01)); s = (s - t * s.dot(t)).normalized(); prev = s; u = t.cross(s); q = j / (m - 1); R = r * (float(np.interp(q, [i / (len(taper) - 1) for i in range(len(taper))], taper)) if taper else 1)
        for i in range(n):
            a = 2 * PI * i / n; w = a + twist * q * 2; d = 1 + amp * (abs(math.sin(w * folds / 2 + a1 + 2 * math.sin(q * 5))) * 2 - 1) * .8 + amp * .5 * math.sin(w * (folds + 2) + a2 + q * 7); v.append(tuple(p[j] + (s * math.cos(a) + u * math.sin(a)) * R * d))
    fs = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(m - 1) for i in range(n)] + [list(range(n)), list(range((m - 1) * n, m * n))]
    return add(v, fs, mat, **k)
def rope(path, r, mat, strands=3, lay=4.2, n=10, closed=False, **k):
    """Laid cord: strands twisted round the path. lay: turns pitch in radii."""
    p = [Vector(q) for q in path]; out = []; L = [0]
    for a, b in zip(p, p[1:]): L.append(L[-1] + (b - a).length)
    N = max(8, int(L[-1] / (r * .55))); prev = None; fr = []
    for j in range(N + 1):
        d = L[-1] * j / N; i = max(0, min(len(p) - 2, next((q - 1 for q in range(1, len(L)) if L[q] >= d), len(p) - 2))); f = (d - L[i]) / max(1e-6, L[i + 1] - L[i]); c = p[i].lerp(p[i + 1], f); t = (p[min(i + 2, len(p) - 1)] - p[max(0, i - 1)]).normalized()
        s = prev if prev else (Vector((1, 0, 0)) if abs(t.x) < .8 else Vector((0, 0, 1))); s = (s - t * s.dot(t)).normalized(); prev = s; fr.append((c, s, t.cross(s), d))
    for q in range(strands): out.append(sweep([tuple(c + (s * math.cos(d / (r * lay) + q * 2 * PI / strands) + u * math.sin(d / (r * lay) + q * 2 * PI / strands)) * r * .5) for c, s, u, d in fr], r * .56, mat, n=n, **k))
    return out
def settle(o, frames=40, pressure=0, mass=.3, stiff=12, bend=.4, floor=True, pins=None, shrink=0, quality=6, collide=()):
    """Short cloth simulation; keeps the result. pins: function(x,f,z mm)->weight 0..1."""
    s = bpy.context.scene; s.frame_start = 1; s.frame_end = frames; s.gravity = (0, 0, -9.81)
    if pins:
        g = o.vertex_groups.new(name='pin')
        for v in o.data.vertices:
            w = pins(v.co.x * 1000 + OFF[0], -v.co.y * 1000 + OFF[1], v.co.z * 1000 + OFF[2])
            if w > 0: g.add([v.index], w, 'REPLACE')
    cols = list(collide)
    if floor: fl = kit.mesh('settle_', [(-2, -2, 0), (2, -2, 0), (2, 2, 0), (-2, 2, 0)], [(0, 1, 2, 3)]); fl.location.z = P(0, 0, 0)[2]; cols.append(fl)
    for c in cols: c.modifiers.new('c', 'COLLISION'); c.collision.thickness_outer = .0015; c.collision.cloth_friction = 20
    m = o.modifiers.new('cl', 'CLOTH'); c = m.settings; c.quality = quality; c.mass = mass; c.tension_stiffness = c.compression_stiffness = stiff; c.shear_stiffness = stiff * .4; c.bending_stiffness = bend; c.air_damping = 2; c.shrink_min = shrink
    if pins: c.vertex_group_mass = 'pin'
    if pressure: c.use_pressure = True; c.uniform_pressure_force = pressure
    m.collision_settings.distance_min = .0012; m.collision_settings.use_self_collision = True; m.collision_settings.self_distance_min = .0012; m.point_cache.frame_start = 1; m.point_cache.frame_end = frames
    for f in range(1, frames + 1): s.frame_set(f)
    kit.apply_modifiers(o); s.frame_set(1)
    if floor: bpy.data.objects.remove(fl)
    return o
def glass(name='glass_clear', color=(.75, .82, .78), alpha=.22, **k): return clear(name, color, alpha, .05, **k)
def paper(name, image, tone=.85, **k): return mat(name, '#e8dfc8', '#ddd0b4', rough=.78, var=60, image=image, multiply=True, dust=.08, dirt=.4, bump=.04, bump_scale=1800, **k)
