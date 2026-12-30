"""Models one tile of a surface as real geometry and records it from straight above. tools/blender.sh assets-src/materials/geo.py <res> <name>...
Each builder in geo_build.py fills the tile [0,W]x[0,W] metres (seen from +Z, image up = +Y); anything that crosses an edge is repeated on the other side.
Result: .tmp/matgeo/<name>_<res>.npz with z, normal, loc (position inside its own piece, metres), rid (random per piece), part (what it is), obj."""
import bpy, numpy as np, os, sys, struct, time, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
OUT = os.path.join(kit.ROOT, '.tmp', 'matgeo'); os.makedirs(OUT, exist_ok=True)

def rng(s): return np.random.default_rng(zlib.crc32(str(s).encode()))

def shader():
    m = bpy.data.materials.get('rec')
    if m: return m
    m = bpy.data.materials.new('rec'); m.use_nodes = True; t = m.node_tree; N = t.nodes; L = t.links
    def aov(name, sock): a = N.new('ShaderNodeOutputAOV'); a.aov_name = name; L.new(sock, a.inputs['Color'])
    g = N.new('ShaderNodeNewGeometry'); aov('pos', g.outputs['Position']); aov('nrm', g.outputs['Normal'])
    a = N.new('ShaderNodeAttribute'); a.attribute_name = 'loc'; aov('loc', a.outputs['Vector'])
    a = N.new('ShaderNodeAttribute'); a.attribute_name = 'ids'; oi = N.new('ShaderNodeObjectInfo'); s = N.new('ShaderNodeSeparateXYZ'); s2 = N.new('ShaderNodeSeparateColor'); c = N.new('ShaderNodeCombineXYZ')
    L.new(a.outputs['Vector'], s.inputs[0]); L.new(oi.outputs['Color'], s2.inputs[0]); L.new(s.outputs[0], c.inputs[0]); L.new(s.outputs[1], c.inputs[1]); L.new(s2.outputs[0], c.inputs[2]); aov('ids', c.outputs[0])
    return m

def mesh(name, v, f, loc=None, ids=None, link=True, smooth=True):
    """v (n,3), f (m,3|4) numpy arrays; loc (n,3), ids (n,2): piece random, part number."""
    v = np.asarray(v, 'f4'); f = np.asarray(f, 'i4'); k = f.shape[1]; me = bpy.data.meshes.new(name)
    me.vertices.add(len(v)); me.vertices.foreach_set('co', v.ravel()); me.loops.add(f.size); me.loops.foreach_set('vertex_index', f.ravel())
    me.polygons.add(len(f)); me.polygons.foreach_set('loop_start', np.arange(len(f), dtype='i4') * k); me.update(calc_edges=True)
    if smooth: me.polygons.foreach_set('use_smooth', np.ones(len(f), bool))
    a = np.zeros((len(v), 3), 'f4'); a[:] = v if loc is None else loc; me.attributes.new('loc', 'FLOAT_VECTOR', 'POINT').data.foreach_set('vector', a.ravel())
    b = np.zeros((len(v), 3), 'f4')
    if ids is not None: b[:, :2] = ids
    me.attributes.new('ids', 'FLOAT_VECTOR', 'POINT').data.foreach_set('vector', b.ravel()); me.materials.append(shader())
    if not link: return me
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); return o

def grid_faces(nu, nv):
    i = np.arange((nu - 1) * (nv - 1)).reshape(nv - 1, nu - 1); a = i + np.arange(nv - 1)[:, None]; return np.stack([a, a + 1, a + nu + 1, a + nu], -1).reshape(-1, 4)

def noise2(s, n=1024, beta=1.8, lo=1, hi=None, ax=1., ay=1.):
    """Periodic noise picture, std 1."""
    hi = hi or n // 2; k = np.fft.fftfreq(n) * n; r = np.hypot(k[None] / ax, k[:, None] / ay); f = np.fft.fft2(rng(s).standard_normal((n, n)))
    a = np.where((r >= lo) & (r <= hi), np.maximum(r, 1) ** -beta, 0); o = np.fft.ifft2(f * a).real; return (o / o.std()).astype('f4')

def samp(img, u, v):
    """Reads a periodic picture at u, v in tiles (1 = whole picture), smooth."""
    n = img.shape[0]; x = np.mod(u, 1) * n; y = np.mod(v, 1) * n; i = np.floor(x).astype('i4'); j = np.floor(y).astype('i4'); fx = x - i; fy = y - j; i1 = (i + 1) % n; j1 = (j + 1) % n; i %= n; j %= n
    return (img[j, i] * (1 - fx) + img[j, i1] * fx) * (1 - fy) + (img[j1, i] * (1 - fx) + img[j1, i1] * fx) * fy

def ground(W, n, fn, part=0, name='ground', margin=.06):
    """Displaced sheet that covers the tile. fn(u,v) -> height in metres, u v in tiles."""
    t = np.linspace(-margin, 1 + margin, n); u, v = np.meshgrid(t, t); z = fn(u, v); P = np.stack([u * W, v * W, z], -1).reshape(-1, 3)
    return mesh(name, P, grid_faces(n, n), ids=np.array([[0, part]]))

def pieces(W, items, nu, nv, fn, part=1, name='pieces', skirt=.02):
    """Many rectangular pieces as one mesh. items: rows (cx, cy, w, h, angle). fn(a, b, w, h, i) gets coordinates in metres from the piece centre, arrays shaped
    (count, nv, nu), and returns (dx, dy, z). Points bunch towards the edges, where the shape matters. Repeats pieces over tile edges."""
    it = np.asarray(items, 'f8'); r = rng(name).random(len(it)); full = []
    R = np.hypot(it[:, 2], it[:, 3]) / 2 if np.any(it[:, 4]) else None
    for ox in (-1, 0, 1):
        for oy in (-1, 0, 1):
            cx = it[:, 0] + ox * W; cy = it[:, 1] + oy * W; rx = it[:, 2] / 2 if R is None else R; ry = it[:, 3] / 2 if R is None else R
            ok = np.nonzero((cx + rx > -.02) & (cx - rx < W + .02) & (cy + ry > -.02) & (cy - ry < W + .02))[0]
            full += [(k, ox * W, oy * W) for k in ok]
    k = np.array([f[0] for f in full]); off = np.array([[f[1], f[2]] for f in full])
    def spread(n): t = np.linspace(-1, 1, n - 2); t = np.sign(t) * (1 - (1 - np.abs(t)) ** 1.6); return np.r_[-1, t, 1]
    tu = spread(nu); tv = spread(nv); w = it[k, 2][:, None, None]; h = it[k, 3][:, None, None]; a = tu[None, None, :] * w / 2; b = tv[None, :, None] * h / 2
    a = np.broadcast_to(a, (len(k), nv, nu)).copy(); b = np.broadcast_to(b, (len(k), nv, nu)).copy(); dx, dy, z = fn(a, b, w, h, k); z = np.broadcast_to(z, a.shape).copy()
    z[:, 0, :] -= skirt; z[:, -1, :] -= skirt; z[:, :, 0] -= skirt; z[:, :, -1] -= skirt
    X = a + dx; Y = b + dy; an = it[k, 4][:, None, None]; c, s = np.cos(an), np.sin(an); PX = X * c - Y * s + (it[k, 0] + off[:, 0])[:, None, None]; PY = X * s + Y * c + (it[k, 1] + off[:, 1])[:, None, None]
    P = np.stack([PX, PY, z], -1).reshape(-1, 3); L = np.stack([a, b, np.broadcast_to(np.float64(0), a.shape)], -1).reshape(-1, 3)
    f = grid_faces(nu, nv); F = (f[None] + (np.arange(len(k)) * nu * nv)[:, None, None]).reshape(-1, 4)
    ids = np.stack([np.repeat(r[k], nu * nv), np.full(len(k) * nu * nv, part, 'f8')], -1); return mesh(name, P, F, L, ids)

def tubes(W, paths, rad, sides=8, part=2, name='tubes', flat=1., taper=None):
    """Swept round strands: paths (count, points, 3), rad scalar or (count,) or (count, points). loc = (along, around 0..1, 0)."""
    P = np.asarray(paths, 'f8'); n, m, _ = P.shape; T = np.gradient(P, axis=1); T /= np.linalg.norm(T, axis=-1, keepdims=True) + 1e-12
    up = np.zeros_like(T); up[..., 2] = 1; S = np.cross(T, up); S /= np.linalg.norm(S, axis=-1, keepdims=True) + 1e-9; U = np.cross(S, T)
    r = np.asarray(rad, 'f8'); r = r.reshape(r.shape + (1,) * (2 - r.ndim)) if r.ndim else r; r = np.broadcast_to(r, (n, m)).copy()
    if taper is not None: r = r * taper[None]
    th = np.linspace(0, 2 * np.pi, sides, endpoint=False); V = P[:, :, None] + S[:, :, None] * (r[..., None] * np.cos(th))[..., None] + U[:, :, None] * (r[..., None] * np.sin(th) * flat)[..., None]
    ln = np.concatenate([np.zeros((n, 1)), np.cumsum(np.linalg.norm(np.diff(P, axis=1), axis=-1), 1)], 1); L = np.zeros(V.shape); L[..., 0] = ln[..., None]; L[..., 1] = np.abs(((th / (2 * np.pi) + .25) % 1) * 2 - 1)[None, None]
    i = np.arange(m - 1)[:, None] * sides + np.arange(sides)[None]; j = np.arange(m - 1)[:, None] * sides + (np.arange(sides)[None] + 1) % sides; f = np.stack([i, j, j + sides, i + sides], -1).reshape(-1, 4)
    F = (f[None] + (np.arange(n) * m * sides)[:, None, None]).reshape(-1, 4); ids = np.stack([np.repeat(rng(name).random(n), m * sides), np.full(n * m * sides, part, 'f8')], -1); return mesh(name, V.reshape(-1, 3), F, L.reshape(-1, 3), ids)

def scatter(W, protos, pts, name='sc'):
    """Instances prototype meshes. pts: rows (x, y, z, scale, rx, ry, rz, proto, tone 0..1). Repeats over tile edges."""
    from mathutils import Matrix, Euler, Vector
    col = bpy.context.scene.collection; rad = [max(v.co.length for v in p.vertices) for p in protos]; n = 0
    for p in pts:
        x, y, z, s, rx, ry, rz, k, tone = p; k = int(k); R = rad[k] * s; M = Matrix.LocRotScale(Vector((0, 0, 0)), Euler((rx, ry, rz)), Vector((s, s, s)))
        for ox in ((0, W) if x - R < 0 else (0, -W) if x + R > W else (0,)):
            for oy in ((0, W) if y - R < 0 else (0, -W) if y + R > W else (0,)):
                o = bpy.data.objects.new(name, protos[k]); m = M.copy(); m.translation = (x + ox, y + oy, z); o.matrix_world = m; o.color = (tone, 0, 0, 1); col.objects.link(o); n += 1
    print('  instances', n, flush=True)

def stone(name, s, sub=4, flat=.7, rough=.22, facets=9, part=1):
    """An angular broken stone: a ball cut by random planes, then roughened. Radius about 1."""
    import bmesh
    r = rng(s); b = bmesh.new(); bmesh.ops.create_icosphere(b, subdivisions=sub, radius=1); v = np.array([q.co[:] for q in b.verts]); f = np.array([[q.index for q in p.verts] for p in b.faces]); b.free()
    d = v / np.linalg.norm(v, axis=1, keepdims=True); R = np.ones(len(d)) * 1.0
    for _ in range(facets):
        n = r.standard_normal(3); n /= np.linalg.norm(n); h = r.uniform(.55, .92); c = d @ n; R = np.minimum(R, np.where(c > .05, h / np.maximum(c, .05), 9))
    K = r.standard_normal((14, 3)) * np.geomspace(2, 14, 14)[:, None]; ph = r.uniform(0, 6.28, 14); R = R * (1 + rough * sum(np.sin(d @ K[i] + ph[i]) / (i + 3) for i in range(14)))
    v = d * R[:, None] * np.array([1, r.uniform(.65, .95), flat]); return mesh(name, v, f, ids=np.array([[r.random(), part]]), link=False)

def read_exr(p):
    """Uncompressed multi-part scanline float EXR, as written by Blender -> {channel: array}."""
    b = np.memmap(p, 'u1', 'r'); head = bytes(b[:1 << 16]); i = 8; parts = []; out = {}
    def cs(q, i): j = q.index(b'\0', i); return q[i:j].decode(), j + 1
    while head[i]:
        h = {}
        while head[i]:
            k, i = cs(head, i); t, i = cs(head, i); n = struct.unpack_from('<i', head, i)[0]; h[k] = head[i + 4:i + 4 + n]; i += 4 + n
        i += 1; parts.append(h)
    i += 1
    for h in parts: h['off'] = struct.unpack_from('<Q', bytes(b[i:i + 8]))[0]; i += 8 * struct.unpack('<i', h['chunkCount'])[0]
    for h in parts:
        x0, y0, x1, y1 = struct.unpack('<4i', h['dataWindow']); w = x1 - x0 + 1; H = y1 - y0 + 1; c = h['channels']; j = 0; ch = []
        while c[j]: n, e = cs(c, j); assert struct.unpack_from('<i', c, e)[0] == 2, n; ch.append(n); j = e + 16
        assert h['compression'][0] == 0; rec = 12 + w * 4 * len(ch); a = b[h['off']:h['off'] + rec * H].reshape(H, rec)[:, 12:].reshape(H, len(ch), w * 4)
        for k, n in enumerate(ch): out[n] = np.ascontiguousarray(a[:, k]).view('<f4').reshape(H, w)
    return out

def record(name, W, res, spp=12):
    s = bpy.context.scene; vl = s.view_layers[0]
    for a in ('pos', 'nrm', 'loc', 'ids'): v = vl.aovs.add(); v.name = a; v.type = 'COLOR'
    s.cycles.samples = spp; s.cycles.use_adaptive_sampling = False; s.cycles.use_denoising = False; s.cycles.max_bounces = 0; s.cycles.pixel_filter_type = 'BOX'
    vl.cycles.use_denoising = False; s.render.threads = 3
    s.render.resolution_x = s.render.resolution_y = res; s.render.resolution_percentage = 100; c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = W; c.clip_end = 50; o = bpy.data.objects.new('c', c); o.location = (W / 2, W / 2, 10); s.collection.objects.link(o); s.camera = o
    im = s.render.image_settings
    if hasattr(im, 'media_type'): im.media_type = 'MULTI_LAYER_IMAGE'
    im.file_format = 'OPEN_EXR_MULTILAYER'; im.color_depth = '32'; im.exr_codec = 'NONE'; f = os.path.join(OUT, name + '.exr'); s.render.filepath = f; t = time.time(); bpy.ops.render.render(write_still=True)
    e = read_exr(f); os.remove(f)
    def g(a, c): return next(v for k, v in e.items() if k.endswith(f'{a}.{c}'))
    c3 = 'XYZ' if any(k.endswith('pos.X') for k in e) else 'RGB'
    np.savez(os.path.join(OUT, f'{name}_{res}.npz'), W=W, z=g('pos', c3[2]), nx=g('nrm', c3[0]).astype('f2'), ny=g('nrm', c3[1]).astype('f2'), nz=g('nrm', c3[2]).astype('f2'), lx=g('loc', c3[0]), ly=g('loc', c3[1]), rid=g('ids', c3[0]).astype('f2'), part=g('ids', c3[1]).astype('f2'), obj=g('ids', c3[2]).astype('f2'))
    print('GEO', name, res, 'tris', kit.tris([q for q in s.objects if q.type == 'MESH' and q.name[:2] != 'sc']), f'{time.time() - t:.0f}s', flush=True)

if __name__ == '__main__':
    import geo_build
    a = sys.argv[1:]; res = int(a[0])
    for n in a[1:]:
        if os.path.exists(os.path.join(OUT, f'{n}_{res}.npz')): continue
        try: kit.reset(); W = getattr(geo_build, n)(); record(n, W, res, 10)
        except Exception: import traceback; print('FAILED', n); traceback.print_exc()
