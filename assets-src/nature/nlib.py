"""Nature helpers: vertex-array mesh builder, leaf geometry, atlas rendering, periodic bark painting, impostors, compact GLB writing.
Vertex colour of every nature mesh: R = wind weight, G = phase (random per branch or card), B = baked sky occlusion. It is data, not a tint."""
import bpy, kit, math, os, json, struct, io
import numpy as np
from PIL import Image
TMP = os.path.join(kit.ROOT, '.tmp', 'nature'); OUT = os.path.join(kit.ROOT, 'public', 'assets', 'nature')
os.makedirs(TMP, exist_ok=True); os.makedirs(OUT, exist_ok=True)
MATS = {}   # name -> dict(color=, normal=, rough=, mask=, double=)

def nz(v): v = np.asarray(v, float); return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
def lin(c): c = np.asarray(c, float); return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def hexc(h): return np.array([int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)])
def smooth(a, b, x): t = np.clip((np.asarray(x, float) - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)

class MB:
    """Mesh builder; each vertex has its own position, normal, uv, colour."""
    def __init__(s): s.P = []; s.N = []; s.U = []; s.C = []; s.F = []; s.M = []; s.n = 0
    def add(s, P, F, N=None, U=None, C=None, m=0):
        P = np.asarray(P, float).reshape(-1, 3); k = len(P); F = np.asarray(F, int)
        if F.shape[1] == 4: F = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
        if N is None: N = np.zeros((k, 3)); a, b, c = P[F[:, 0]], P[F[:, 1]], P[F[:, 2]]; fn = np.cross(b - a, c - a); [np.add.at(N, F[:, i], fn) for i in range(3)]; N = nz(N)
        s.P.append(P); s.N.append(np.broadcast_to(np.asarray(N, float), (k, 3)).copy()); s.U.append(np.zeros((k, 2)) if U is None else np.asarray(U, float))
        s.C.append(np.broadcast_to(np.array([0, 0, 1.]) if C is None else np.asarray(C, float), (k, 3)).copy()); s.F.append(F + s.n); s.M.append(np.full(len(F), m)); s.n += k; return s
    def merge(s, o, T=None, t=(0, 0, 0)):
        for P, N, U, C, F, M in zip(o.P, o.N, o.U, o.C, o.F, o.M):
            s.P.append((P @ T.T if T is not None else P) + np.asarray(t)); s.N.append(nz(N @ np.linalg.inv(T)) if T is not None else N); s.U.append(U); s.C.append(C); s.F.append(F + s.n); s.M.append(M)
        s.n += o.n; return s
    def arr(s): return [np.concatenate(x) for x in (s.P, s.N, s.U, s.C, s.F, s.M)]
    def tris(s): return sum(len(f) for f in s.F)
    def build(s, name, mats):
        P, N, U, C, F, M = s.arr(); me = bpy.data.meshes.new(name); me.from_pydata(P.tolist(), [], F.tolist())
        for m in mats: me.materials.append(blmat(m) if isinstance(m, str) else m)
        me.polygons.foreach_set('material_index', M.astype(np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(F), bool))
        vi = np.empty(len(me.loops), np.int32); me.loops.foreach_get('vertex_index', vi)
        me.uv_layers.new(name='UVMap').data.foreach_set('uv', U[vi].ravel().astype(np.float32))
        a = me.color_attributes.new('Color', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.c_[C, np.ones(len(C))].ravel().astype(np.float32)); me.color_attributes.active_color = a
        n = me.attributes.new('nrm', 'FLOAT_VECTOR', 'POINT'); n.data.foreach_set('vector', N.ravel().astype(np.float32))
        me.update(); me.normals_split_custom_set_from_vertices(N.tolist())
        o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); return o

# ---------- textures ----------
def tex(name, arr, nonc=False):
    """Stores a float array (h,w,3|4), top row first, as .tmp/nature/<name>.png."""
    f = os.path.join(TMP, name + '.png'); Image.fromarray((np.clip(arr, 0, 1) * 255 + .5).astype(np.uint8)).save(f); return f
def rd(name): return np.asarray(Image.open(os.path.join(TMP, name + '.png'))).astype(float) / 255

def defmat(name, color, normal=None, rough=.85, mask=None, double=False, nscale=1.): MATS[name] = dict(color=color, normal=normal, rough=rough, mask=mask, double=double, nscale=nscale); return name

def blmat(name):
    """Blender preview of a game material: texture x occlusion (B), alpha clip."""
    m = bpy.data.materials.get(name)
    if m: return m
    d = MATS[name]; m = kit.material(name, rough=d['rough']); nt = m.node_tree; p = kit.principled(m); N = nt.nodes.new; L = nt.links.new
    t = N('ShaderNodeTexImage'); t.image = bpy.data.images.load(os.path.join(TMP, d['color'] + '.png')); t.name = 'tc'
    at = N('ShaderNodeVertexColor'); at.layer_name = 'Color'; sp = N('ShaderNodeSeparateColor'); L(at.outputs[0], sp.inputs[0])
    mx = N('ShaderNodeVectorMath'); mx.operation = 'SCALE'; L(t.outputs[0], mx.inputs[0]); L(sp.outputs[2], mx.inputs['Scale']); L(mx.outputs[0], p.inputs['Base Color'])
    if d['mask']: g = N('ShaderNodeMath'); g.operation = 'GREATER_THAN'; g.inputs[1].default_value = d['mask']; L(t.outputs[1], g.inputs[0]); L(g.outputs[0], p.inputs['Alpha'])
    if d['normal']:
        i = N('ShaderNodeTexImage'); i.image = bpy.data.images.load(os.path.join(TMP, d['normal'] + '.png')); i.image.colorspace_settings.name = 'Non-Color'
        nm = N('ShaderNodeNormalMap'); nm.inputs[0].default_value = d['nscale']; L(i.outputs[0], nm.inputs[1]); L(nm.outputs[0], p.inputs['Normal'])
    return m

def bleed(a):
    """Fills colour under transparent texels from their neighbours, so mip levels have no dark or white fringe."""
    rgb, al = a[..., :3], a[..., 3:]; lv = [(rgb * al, al)]
    while min(lv[-1][0].shape[:2]) > 1:
        c, w = lv[-1]; h, k = c.shape[0] // 2, c.shape[1] // 2; f = lambda x: x[:h * 2, :k * 2].reshape(h, 2, k, 2, -1).mean((1, 3)); lv.append((f(c), f(w)))
    c, w = lv[-1]; cur = c / np.maximum(w, 1e-4)
    for c, w in lv[-2::-1]:
        up = cur.repeat(2, 0).repeat(2, 1); H, W = c.shape[:2]; up = np.pad(up, ((0, H - up.shape[0]), (0, W - up.shape[1]), (0, 0)), 'edge'); k = np.clip(w * 4, 0, 1); cur = up * (1 - k) + c / np.maximum(w, 1e-4) * k
    return np.concatenate([np.where(al > .98, rgb, cur), al], -1)

def emis(kind, src=None, cam=None):
    """Emission material for texture renders. kind col|nrm. src: game material (for impostors) or None for plain vertex colour geometry."""
    nm = f'_{kind}_{src}'; m = bpy.data.materials.get(nm)
    if m: bpy.data.materials.remove(m)
    m = bpy.data.materials.new(nm)
    if not m.node_tree: m.use_nodes = True
    nt = m.node_tree; nt.nodes.clear(); N = nt.nodes.new; L = nt.links.new; out = N('ShaderNodeOutputMaterial'); e = N('ShaderNodeEmission'); sh = e.outputs[0]
    vc = N('ShaderNodeVertexColor'); vc.layer_name = 'Color'
    def mul(a, f): x = N('ShaderNodeVectorMath'); x.operation = 'SCALE'; L(a, x.inputs[0]); L(f, x.inputs['Scale']); return x.outputs[0]
    if src: t = N('ShaderNodeTexImage'); t.image = bpy.data.images.load(os.path.join(TMP, MATS[src]['color'] + '.png'), check_existing=True); sp = N('ShaderNodeSeparateColor'); L(vc.outputs[0], sp.inputs[0])
    if kind == 'col':
        ao = N('ShaderNodeAmbientOcclusion'); ao.samples = 6; ao.inputs['Distance'].default_value = .12 if not src else 1.
        mr = N('ShaderNodeMapRange'); mr.inputs[3].default_value = .38 if not src else .75; L(ao.outputs['AO'], mr.inputs[0])
        L(mul(mul(t.outputs[0], sp.outputs[2]) if src else vc.outputs[0], mr.outputs[0]), e.inputs[0])
    else:
        if src: g = N('ShaderNodeAttribute'); g.attribute_name = 'nrm'; no = g.outputs['Vector']
        else: g = N('ShaderNodeNewGeometry'); no = g.outputs['Normal']
        vals = []
        for ax in (cam or ((1, 0, 0), (0, 1, 0), (0, 0, 1))): d = N('ShaderNodeVectorMath'); d.operation = 'DOT_PRODUCT'; d.inputs[1].default_value = ax; L(no, d.inputs[0]); h = N('ShaderNodeMath'); h.operation = 'MULTIPLY_ADD'; h.inputs[1].default_value = .5; h.inputs[2].default_value = .5; L(d.outputs['Value'], h.inputs[0]); vals.append(h.outputs[0])
        cb = N('ShaderNodeCombineXYZ'); [L(v, cb.inputs[i]) for i, v in enumerate(vals)]; L(cb.outputs[0], e.inputs[0])
    if src and MATS[src]['mask']:
        tr = N('ShaderNodeBsdfTransparent'); mx = N('ShaderNodeMixShader'); g = N('ShaderNodeMath'); g.operation = 'GREATER_THAN'; g.inputs[1].default_value = MATS[src]['mask']; L(t.outputs[1], g.inputs[0]); L(g.outputs[0], mx.inputs[0]); L(tr.outputs[0], mx.inputs[1]); L(sh, mx.inputs[2]); sh = mx.outputs[0]
    L(sh, out.inputs[0]); return m

def ortho(file, res, center, cam, width, raw, samples=16):
    """Orthographic render with alpha. cam = (right, up, toward viewer) axes. width = metres across the larger side."""
    import mathutils
    s = bpy.context.scene; c = bpy.data.cameras.new('o'); c.type = 'ORTHO'; c.ortho_scale = width; c.clip_end = 1000; o = bpy.data.objects.new('o', c); s.collection.objects.link(o); s.camera = o
    R = mathutils.Matrix([[cam[j][i] for j in range(3)] for i in range(3)]); o.matrix_world = mathutils.Matrix.Translation(np.asarray(center, float) + np.array(cam[2]) * 200) @ R.to_4x4()
    r = s.render; r.resolution_x, r.resolution_y = res; r.film_transparent = True; s.cycles.samples = samples; dn = s.cycles.use_denoising; s.cycles.use_denoising = False; s.cycles.transparent_max_bounces = 48
    vt = s.view_settings.view_transform; s.view_settings.view_transform = 'Raw' if raw else 'Standard'; r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'; r.filepath = file; bpy.ops.render.render(write_still=True)
    s.view_settings.view_transform = vt; r.film_transparent = False; s.cycles.use_denoising = dn; bpy.data.objects.remove(o); r.image_settings.color_mode = 'RGB'
    return np.asarray(Image.open(file)).astype(float) / 255

def bake_atlas(name, cells, grid=(2, 2), size=1024, gain=1.25, samples=20):
    """cells: list of MB, each in the unit square x -0.5..0.5, y 0..1, vertex colours linear. Writes <name>_c and <name>_n textures. Cell 0 is top left."""
    gx, gy = grid; mb = MB()
    for i, c in enumerate(cells): mb.merge(c, None, (i % gx + .5, -(i // gx) - 1, 0))
    o = mb.build('_atlas', [emis('col')]); w = size; h = size * gy // gx; cen = (gx / 2, -gy / 2, 0); ax = ((1, 0, 0), (0, 1, 0), (0, 0, 1)); hid = [x for x in bpy.context.scene.objects if x is not o and not x.hide_render]
    for x in hid: x.hide_render = True
    a = ortho(os.path.join(TMP, name + '_c.png'), (w, h), cen, ax, max(gx, gy), False, samples); a[..., 3] = np.clip(a[..., 3] * gain, 0, 1); a = bleed(a); tex(name + '_c', a)
    o.data.materials[0] = emis('nrm'); b = ortho(os.path.join(TMP, name + '_n.png'), (w, h), cen, ax, max(gx, gy), True, 6); b = bleed(b)[..., :3]; tex(name + '_n', b)
    bpy.data.objects.remove(o); [setattr(x, 'hide_render', False) for x in hid]; print('ATLAS', name, 'coverage', [round(float((a[(i // gx) * h // gy:(i // gx + 1) * h // gy, (i % gx) * w // gx:(i % gx + 1) * w // gx, 3] > .4).mean()), 2) for i in range(len(cells))])

def cell_uv(i, grid=(2, 2), flip=False, pad=.004):
    """uv corners (bottom left, bottom right, top right, top left) of an atlas cell."""
    gx, gy = grid; x0, x1 = (i % gx) / gx + pad, (i % gx + 1) / gx - pad; y1 = 1 - (i // gx) / gy - pad; y0 = 1 - (i // gx + 1) / gy + pad
    if flip: x0, x1 = x1, x0
    return np.array([[x0, y0], [x1, y0], [x1, y1], [x0, y1]])

# periodic noise, all functions tile over the unit square
def pn(h, w, fy, fx, rng):
    g = rng.random((fy, fx)); y = np.arange(h) * fy / h; x = np.arange(w) * fx / w; yi, xi = y.astype(int), x.astype(int); a, b = y - yi, x - xi; a = (a * a * (3 - 2 * a))[:, None]; b = (b * b * (3 - 2 * b))[None]
    G = lambda i, j: g[np.ix_((yi + i) % fy, (xi + j) % fx)]
    return (G(0, 0) * (1 - b) + G(0, 1) * b) * (1 - a) + (G(1, 0) * (1 - b) + G(1, 1) * b) * a
def fbm(h, w, fy, fx, rng, o=5, g=.5):
    r = 0; a = 1; t = 0
    for i in range(o):
        if fy * 2 ** i > h or fx * 2 ** i > w: break
        r = r + a * pn(h, w, fy * 2 ** i, fx * 2 ** i, rng); t += a; a *= g
    return r / t
def worley(h, w, ny, nx, rng, wx=0, wy=0, jit=.8):
    """returns F1, F2 in cell units and the id of the nearest cell; wx, wy are warp fields in cells."""
    yy, xx = np.mgrid[0:h, 0:w]; X = xx / w * nx + wx; Y = yy / h * ny + wy; f1 = np.full((h, w), 9.); f2 = f1.copy(); idd = np.zeros((h, w), int)
    for j in range(ny):
        for i in range(nx):
            px = i + .5 + (j % 2) * .5 + rng.uniform(-.5, .5) * jit; py = j + .5 + rng.uniform(-.5, .5) * jit
            dx = (X - px + nx / 2) % nx - nx / 2; dy = (Y - py + ny / 2) % ny - ny / 2; d = np.hypot(dx, dy); n = d < f1; f2 = np.where(n, f1, np.minimum(f2, d)); idd = np.where(n, j * nx + i, idd); f1 = np.where(n, d, f1)
    return f1, f2, idd
def hnormal(H, s):
    """height (in texels) to an OpenGL normal map, wrapping."""
    dx = (np.roll(H, -1, 1) - np.roll(H, 1, 1)) / 2 * s; dy = (np.roll(H, -1, 0) - np.roll(H, 1, 0)) / 2 * s; return nz(np.stack([-dx, dy, np.ones_like(H)], -1)) * .5 + .5
def ramp(x, stops):
    xs = [s[0] for s in stops]; cs = np.array([hexc(s[1]) for s in stops]); return np.stack([np.interp(x, xs, cs[:, i]) for i in range(3)], -1)

# ---------- geometry ----------
def tube(mb, pts, rad, sides, C=None, m=0, vscale=1., ureps=1, bump=None, u0=0., cap=False):
    """Tube along pts with parallel transported frame. C: (n,3) colours per ring. bump(ring index, angles, point)->radius factor."""
    pts = np.asarray(pts, float); n = len(pts); T = nz(np.gradient(pts, axis=0)); a = np.array([1., 0, 0]) if abs(T[0][0]) < .8 else np.array([0, 1., 0]); u = nz(np.cross(T[0], a)); ang = np.linspace(0, 2 * np.pi, sides + 1); P = []; NN = []; U = []; CC = []; v = 0
    for i in range(n):
        u = nz(u - T[i] * np.dot(u, T[i])); w = np.cross(T[i], u)
        if i: v += np.linalg.norm(pts[i] - pts[i - 1]) * vscale
        d = np.cos(ang)[:, None] * u + np.sin(ang)[:, None] * w; r = rad[i] * (bump(i, ang, pts[i]) if bump else np.ones(sides + 1)); P.append(pts[i] + d * r[:, None]); NN.append(d); U.append(np.c_[u0 + np.linspace(0, ureps, sides + 1), np.full(sides + 1, v)]); CC.append(np.broadcast_to(C[i] if C is not None else (0, 0, 1), (sides + 1, 3)))
    F = [(i * (sides + 1) + j, i * (sides + 1) + j + 1, (i + 1) * (sides + 1) + j + 1, (i + 1) * (sides + 1) + j) for i in range(n - 1) for j in range(sides)]
    P = np.concatenate(P); F = np.array(F); N = np.concatenate(NN)
    if bump:  # real normals, with the seam averaged
        g = np.zeros_like(P); a, b, c, d = (P[F[:, k]] for k in range(4)); fn = np.cross(c - a, d - b); [np.add.at(g, F[:, k], fn) for k in range(4)]; g = g.reshape(n, sides + 1, 3); q = g[:, 0] + g[:, -1]; g[:, 0] = g[:, -1] = q; N = nz(g.reshape(-1, 3))
    mb.add(P, F, N, np.concatenate(U), np.concatenate(CC), m)

def leaf(mb, p, d, up, L, W, shape, col, curl=.15, fold=.25, rows=8, cols=4, vein=.18, rng=None, tip=None):
    """One real leaf: base p, direction d, face normal near up. shape(t)->half width 0..1. col linear rgb."""
    d = nz(d); s = nz(np.cross(d, up)); n = np.cross(s, d); t = np.linspace(0, 1, rows + 1); q = np.linspace(-1, 1, cols + 1); hw = shape(t) * W / 2
    T, Q = np.meshgrid(t, q, indexing='ij'); X = Q * hw[:, None]; Z = np.abs(X) * fold - curl * L * T ** 2
    P = np.asarray(p) + X[..., None] * s + (T * L)[..., None] * d + Z[..., None] * n
    k = 1 + vein * (np.exp(-(Q * 3) ** 2) * 1.2 - .3) + .07 * np.sin(T * 26 - np.abs(Q) * 5); c = np.asarray(col) * k[..., None]
    if tip is not None: c = c + (np.asarray(tip) - c) * smooth(.6, 1, T)[..., None]
    c1 = cols + 1; F = [(i * c1 + j, i * c1 + j + 1, (i + 1) * c1 + j + 1, (i + 1) * c1 + j) for i in range(rows) for j in range(cols)]
    mb.add(P.reshape(-1, 3), F, None, None, np.clip(c, 0, 1).reshape(-1, 3))
def twig(mb, pts, r0, r1, col, sides=4): n = len(pts); tube(mb, pts, np.linspace(r0, r1, n), sides, np.broadcast_to(np.asarray(col, float), (n, 3)))
def curve(p, d, L, rng, n=7, wob=.12, bend=(0, 0, 0)):
    p = np.asarray(p, float); d = nz(d); pts = [p]
    for i in range(n - 1): d = nz(d + rng.normal(0, wob, 3) + np.asarray(bend, float) / n); p = p + d * L / (n - 1); pts.append(p)
    return np.array(pts)
def at(pts, t): x = t * (len(pts) - 1); i = min(int(x), len(pts) - 2); f = x - i; return pts[i] * (1 - f) + pts[i + 1] * f, nz(pts[i + 1] - pts[i])
def blob(mb, c, r, col, rng, seg=10, sq=(1, 1, 1), noise=.06, m=0):
    """Rounded organic ball, for fruit, bolls, flower centres."""
    th, ph = np.meshgrid(np.linspace(0, np.pi, seg // 2 + 1), np.linspace(0, 2 * np.pi, seg + 1), indexing='ij'); D = np.stack([np.sin(th) * np.cos(ph), np.sin(th) * np.sin(ph), np.cos(th)], -1); k = 1 + noise * np.sin(D @ rng.normal(0, 3, 3) + rng.random() * 6)
    P = np.asarray(c) + D * k[..., None] * r * np.array(sq); w = seg + 1; F = [(i * w + j, i * w + j + 1, (i + 1) * w + j + 1, (i + 1) * w + j) for i in range(seg // 2) for j in range(seg)]
    mb.add(P.reshape(-1, 3), [f[::-1] for f in F], D.reshape(-1, 3), None, np.asarray(col), m)
def fit(mb, m=.02, keep=False):
    """Scales a spray to fill its unit cell (base centre stays at the bottom)."""
    P = np.concatenate(mb.P); lo, hi = P.min(0), P.max(0); h = max(hi[1], 1e-6); w = 2 * max(-lo[0], hi[0]); s = (1 - 2 * m) / (max(h, w) if keep else 1); sx = s if keep else (1 - 2 * m) / w; sy = s if keep else (1 - 2 * m) / h; T = np.diag([sx, sy, min(sx, sy)]); o = MB(); return o.merge(mb, T, (0, m, 0))

def card(mb, p, d, face, s, uv, C, asp=1., N=None, m=0, back=.06):
    """Leaf card growing from p along d, facing 'face'. s = length. C: (4,3) or (3,) colour."""
    d = nz(d); w = nz(np.cross(d, face)); b = np.asarray(p) - d * s * back; hw = s * asp / 2; P = np.array([b - w * hw, b + w * hw, b + w * hw + d * s, b - w * hw + d * s])
    mb.add(P, [(0, 1, 2, 3)], np.cross(w, d) if N is None else N, uv, C, m); return P

# ---------- output ----------
def impostor(sp, variants, height=512):
    """variants: [(name, LOD0 object, [mats])]. Renders two side views each into <sp>_imp_c/_n and returns crossed-quad objects <name>_IMP."""
    ex = [];
    for n, o, _ in variants: P = np.empty(len(o.data.vertices) * 3, np.float32); o.data.vertices.foreach_get('co', P); P = P.reshape(-1, 3); ex.append((max(abs(P[:, :2]).max(), .1), P[:, 2].max()))
    hw = max(e[0] for e in ex) * 1.01; hh = max(e[1] for e in ex) * 1.01; asp = 2 * hw / hh; H = height if asp <= 1 else int(height / asp) // 8 * 8; W = int(H * asp) // 8 * 8; sc = bpy.context.scene
    A = np.zeros((H * len(variants), W * 2, 4)); B = A.copy(); cams = [((1, 0, 0), (0, 0, 1), (0, -1, 0)), ((0, 1, 0), (0, 0, 1), (1, 0, 0))]; objs = []; hid = [(x, x.hide_render) for x in sc.objects]
    for i, (n, o, ms) in enumerate(variants):
        for x, _ in hid: x.hide_render = x is not o
        for v, cam in enumerate(cams):
            for kind, buf in (('col', A), ('nrm', B)):
                for k, mm in enumerate(ms): o.data.materials[k] = emis(kind, mm, cam)
                buf[i * H:(i + 1) * H, v * W:(v + 1) * W] = ortho(os.path.join(TMP, '_imp.png'), (W, H), (0, 0, hh / 2), cam, max(2 * hw, hh), kind == 'nrm', 12 if kind == 'col' else 4)
        for k, mm in enumerate(ms): o.data.materials[k] = blmat(mm)
    for x, h in hid: x.hide_render = h
    A[..., 3] = np.clip(A[..., 3] * 1.15, 0, 1); tex(sp + '_imp_c', bleed(A)); tex(sp + '_imp_n', bleed(B)[..., :3]); mt = defmat('imp_' + sp, sp + '_imp_c', sp + '_imp_n', .95, .4, True)
    for i, (n, o, _) in enumerate(variants):
        mb = MB(); nv = len(variants)
        for v in range(2):
            x = np.array([-hw, hw, hw, -hw]); z = np.array([0, 0, hh, hh]); P = np.c_[x, 0 * x, z] if v == 0 else np.c_[0 * x, x, z]; e = .5 / W / 2
            U = np.array([[v / 2 + e, 1 - (i + 1) / nv + .001], [(v + 1) / 2 - e, 1 - (i + 1) / nv + .001], [(v + 1) / 2 - e, 1 - i / nv - .001], [v / 2 + e, 1 - i / nv - .001]]); mb.add(P, [(0, 1, 2, 3)], (0, -1, 0) if v == 0 else (1, 0, 0), U, np.array([[0, .5, 1], [0, .5, 1], [.6, .5, 1], [.6, .5, 1]]))
        objs.append(mb.build(n + '_IMP', [mt]))
    return objs

def write(name, objs, q=80):
    """Exports through Blender, then rewrites the GLB: our own WebP encoding (keeps bled colour), material settings, compact vertex formats."""
    kit.select(objs); f = os.path.join(OUT, name + '.glb')
    bpy.ops.export_scene.gltf(filepath=f, export_format='GLB', use_selection=True, export_apply=False, export_yup=True, export_animations=False, export_image_format='NONE', export_extras=False, export_vertex_color='ACTIVE', export_attributes=False)
    b = open(f, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; J = json.loads(b[20:20 + n]); B = b[28 + n:]; out = bytearray(); BV = []; CT = {5120: 'i1', 5121: 'u1', 5122: '<i2', 5123: '<u2', 5125: '<u4', 5126: '<f4'}; NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}
    def put(x, **k):
        while len(out) % 4: out.append(0)
        BV.append(dict(buffer=0, byteOffset=len(out), byteLength=len(x), **k)); out.extend(x); return len(BV) - 1
    def get(a): v = J['bufferViews'][a['bufferView']]; c = NC[a['type']]; return np.frombuffer(B, CT[a['componentType']], a['count'] * c, v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, c)
    role = {}
    for m in J['meshes']:
        for p in m['primitives']:
            for k in [k for k in p['attributes'] if k not in ('POSITION', 'NORMAL', 'TEXCOORD_0', 'COLOR_0')]: del p['attributes'][k]
            role[p['indices']] = 'I'; [role.__setitem__(v, k) for k, v in p['attributes'].items()]
    acc = []; remap = {}
    for i, a in enumerate(J['accessors']):
        if i not in role: continue
        x = get(a); r = role[i]; a = {k: v for k, v in a.items() if k not in ('byteOffset', 'normalized')}
        if a['componentType'] in (5121, 5123) and r == 'COLOR_0': x = x / (255. if a['componentType'] == 5121 else 65535.)
        if r == 'I': x = x.astype('<u2') if x.max() < 65535 else x.astype('<u4'); a['componentType'] = 5123 if x.dtype == np.dtype('<u2') else 5125; a['bufferView'] = put(x.tobytes(), target=34963)
        elif r == 'NORMAL': y = np.zeros((len(x), 4), 'i1'); y[:, :3] = np.round(x * 127); a.update(componentType=5120, normalized=True, bufferView=put(y.tobytes(), target=34962, byteStride=4))
        elif r == 'COLOR_0': y = np.full((len(x), 4), 255, 'u1'); y[:, :3] = np.round(np.clip(x[:, :3], 0, 1) * 255); a.update(componentType=5121, normalized=True, type='VEC4', bufferView=put(y.tobytes(), target=34962))
        elif r == 'TEXCOORD_0' and x.min() >= 0 and x.max() <= 1: a.update(componentType=5123, normalized=True, bufferView=put(np.round(x * 65535).astype('<u2').tobytes(), target=34962))
        else: a['bufferView'] = put(x.astype('<f4').tobytes(), target=34962)
        if r != 'POSITION': a.pop('min', None); a.pop('max', None)
        remap[i] = len(acc); acc.append(a)
    for m in J['meshes']:
        for p in m['primitives']: p['indices'] = remap[p['indices']]; p['attributes'] = {k: remap[v] for k, v in p['attributes'].items()}
    imgs = []; tix = {}
    def T(t, nq):
        if t not in tix:
            im = Image.open(os.path.join(TMP, t + '.png')); bio = io.BytesIO(); im.save(bio, 'WEBP', quality=nq, method=6, alpha_quality=70, exact=True); imgs.append(dict(name=t, mimeType='image/webp', bufferView=put(bio.getvalue()))); tix[t] = len(imgs) - 1
        return tix[t]
    for m in J['materials']:
        d = MATS[m['name']]; nm = m['name']; m.clear(); m.update(name=nm, pbrMetallicRoughness=dict(baseColorTexture=dict(index=T(d['color'], q)), metallicFactor=0, roughnessFactor=d['rough']))
        if d['normal']: m['normalTexture'] = dict(index=T(d['normal'], q - 8), scale=d['nscale'])
        if d['mask']: m.update(alphaMode='MASK', alphaCutoff=d['mask'])
        if d['double']: m['doubleSided'] = True
    J.update(accessors=acc, bufferViews=BV, images=imgs, samplers=[dict(magFilter=9729, minFilter=9987, wrapS=10497, wrapT=10497)], textures=[dict(sampler=0, extensions=dict(EXT_texture_webp=dict(source=i))) for i in range(len(imgs))]); ex = ['EXT_texture_webp', 'KHR_mesh_quantization']; J['extensionsUsed'] = ex; J['extensionsRequired'] = ex
    while len(out) % 4: out.append(0)
    J['buffers'] = [dict(byteLength=len(out))]; j = json.dumps(J, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4)
    open(f, 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(out)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(out), b'BIN\0') + bytes(out)); print('WROTE', name, os.path.getsize(f) // 1024, 'KB', 'images', [(i['name'], BV[i['bufferView']]['byteLength'] // 1024) for i in imgs])

def record(entries):
    """Merges entries into catalog.json, keyed by name."""
    f = os.path.join(OUT, 'catalog.json'); c = {e['name']: e for e in (json.load(open(f)) if os.path.exists(f) else [])}
    for e in entries: c[e['name']] = e
    open(f, 'w').write('[\n' + ',\n'.join(json.dumps(c[k]) for k in sorted(c)) + '\n]\n')
def entry(name, file, o, tags, notes, lods=()):
    t = kit.tris([o]); d = o.dimensions; return dict(name=name, file=f'nature/{file}.glb', node=name, size=[round(d.x, 2), round(d.z, 2), round(d.y, 2)], tris=t, lods={l.name[len(name) + 1:]: kit.tris([l]) for l in lods}, tags=tags, notes=notes)

def look(name, objs, views=((0, -1, .12),), size=(900, 600), dist=None, samples=16, sun=(1.0, .15, .5), aim=None, gap=1.1):
    """Preview: objects side by side, evening-ish sun, horizon sky. Writes shots/blender/nature_<name>_<i>.png."""
    import mathutils
    s = bpy.context.scene; hid = [(x, x.hide_render) for x in s.objects]; made = []; x0 = 0; keep = []
    for o in s.objects: o.hide_render = True
    bpy.context.view_layer.update(); hs = []
    for o in objs: w = max(o.dimensions.x, .1); cx = (o.bound_box[0][0] + o.bound_box[6][0]) / 2; keep.append((o, o.location.copy())); o.location = (x0 + w / 2 - cx, 0, 0); x0 += w * gap; o.hide_render = False; hs.append(max(v[2] for v in o.bound_box))
    W = x0 / gap; H = max(hs)
    def add(n, d): o = bpy.data.objects.new(n, d); s.collection.objects.link(o); made.append(o); return o
    l = bpy.data.lights.new('sun', 'SUN'); l.energy = 4; l.angle = .02; l.color = (1, .93, .82); add('sun', l).rotation_euler = sun
    if not s.world.node_tree: s.world.use_nodes = True
    bg = next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.5, .62, .8, 1); bg.inputs[1].default_value = .75
    made.append(kit.mesh('floor_', [(-900, -900, 0), (900, -900, 0), (900, 900, 0), (-900, 900, 0)], [(0, 1, 2, 3)], kit.material('floor_', (.2, .17, .1), .95)))
    c = bpy.data.cameras.new('cam'); c.lens = 50; c.clip_end = 3000; co = add('cam', c); s.camera = co; s.render.resolution_x, s.render.resolution_y = size; s.cycles.samples = samples; s.cycles.transparent_max_bounces = 32; a = size[0] / size[1]; D = dist or max(W / .72, H * a / .72) * 1.08
    for i, v in enumerate(views): d = mathutils.Vector(v).normalized(); t = mathutils.Vector(aim or (W / 2, 0, H * .48)); co.location = t + d * D; co.location.z = max(co.location.z, .05); co.rotation_euler = (t - co.location).to_track_quat('-Z', 'Y').to_euler(); f = os.path.join(kit.ROOT, 'shots', 'blender', f'nature_{name}_{i}.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); print('LOOK', f)
    for o in made: bpy.data.objects.remove(o)
    for o, p in keep: o.location = p
    for o, h in hid: o.hide_render = h
