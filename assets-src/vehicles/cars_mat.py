"""Surfaces for the cars: procedural Cycles materials driven by position, height, slope and crevices (dust, mud, rust, wear), then baked into atlases.
make(car, spec) turns a Build into Blender objects; bake(...) replaces the procedural materials with image materials; shoot(...) renders."""
import bpy, math, os, json, time, numpy as np, kit
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from cars_mesh import A, sstep, lerp
TMP = os.path.join(kit.ROOT, '.tmp', 'cars'); os.makedirs(TMP, exist_ok=True)
FD = '/usr/share/fonts/truetype/'
def font(n, s): return ImageFont.truetype(FD + {'serif': 'liberation/LiberationSerif-Bold', 'sans': 'liberation/LiberationSans-Bold', 'narrow': 'crosextra/Carlito-Bold', 'ital': 'liberation/LiberationSerif-BoldItalic', 'thin': 'crosextra/Carlito-Regular'}[n] + '.ttf', int(s))
def lin(h): c = [(h >> 16 & 255) / 255, (h >> 8 & 255) / 255, (h & 255) / 255]; return tuple(v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4 for v in c)
DUST = (.33, .235, .15); MUD = (.115, .072, .042); RUST = (.17, .055, .018)

# ---- tiny node language ----
class S:
    def __init__(s, g, k): s.g, s.k = g, k
    def _m(s, op, o, r=False): return s.g.math(op, o, s) if r else s.g.math(op, s, o)
    def __add__(s, o): return s._m('ADD', o)
    __radd__ = __add__
    def __mul__(s, o): return s._m('MULTIPLY', o)
    __rmul__ = __mul__
    def __sub__(s, o): return s._m('SUBTRACT', o)
    def __rsub__(s, o): return s._m('SUBTRACT', o, True)
    def __truediv__(s, o): return s._m('DIVIDE', o)
    def ss(s, a, b): return s.g.ss(s, a, b)
    def clip(s): n = s.g.new('ShaderNodeClamp'); s.g.put(n.inputs[0], s); return S(s.g, n.outputs[0])
    def pow(s, o): return s._m('POWER', o)
    def abs(s): return s._m('ABSOLUTE', 0)
class G:
    def __init__(g, m):
        g.m = m; g.t = m.node_tree; g.t.nodes.clear(); geo = g.new('ShaderNodeNewGeometry'); g.pos = S(g, geo.outputs['Position']); g.nor = S(g, geo.outputs['Normal']); g.point = S(g, geo.outputs['Pointiness'])
        uv = g.new('ShaderNodeUVMap'); uv.uv_map = 'metric'; g.uv = S(g, uv.outputs[0]); g.x, g.y, g.z = g.sep(g.pos); g.nz = g.sep(g.nor)[2]; g.u, g.v = g.sep(g.uv)[:2]
    def new(g, t): return g.t.nodes.new(t)
    def put(g, i, v):
        if isinstance(v, S): g.t.links.new(v.k, i)
        elif hasattr(i.default_value, '__len__'): i.default_value = (*v, 1)[:len(i.default_value)] if hasattr(v, '__len__') else (v,) * len(i.default_value)
        else: i.default_value = v
    def math(g, op, a, b): n = g.new('ShaderNodeMath'); n.operation = op; g.put(n.inputs[0], a); g.put(n.inputs[1], b); return S(g, n.outputs[0])
    def max(g, a, b): return g.math('MAXIMUM', a, b)
    def min(g, a, b): return g.math('MINIMUM', a, b)
    def frac(g, a): return g.math('FRACT', a, 0)
    def sin(g, a): return g.math('SINE', a, 0)
    def sep(g, v): n = g.new('ShaderNodeSeparateXYZ'); g.put(n.inputs[0], v); return [S(g, o) for o in n.outputs]
    def com(g, x, y, z=0): n = g.new('ShaderNodeCombineXYZ'); [g.put(n.inputs[i], v) for i, v in enumerate((x, y, z))]; return S(g, n.outputs[0])
    def scale(g, v, k): n = g.new('ShaderNodeVectorMath'); n.operation = 'MULTIPLY'; g.put(n.inputs[0], v); g.put(n.inputs[1], k); return S(g, n.outputs[0])
    def ss(g, x, a, b): n = g.new('ShaderNodeMapRange'); n.interpolation_type = 'SMOOTHSTEP'; g.put(n.inputs[0], x); n.inputs[1].default_value = a; n.inputs[2].default_value = b; return S(g, n.outputs[0])
    def noise(g, k, d=3, v=None, r=.55, off=0): n = g.new('ShaderNodeTexNoise'); g.put(n.inputs['Vector'], g.scale(v or g.pos, k) if hasattr(k, '__len__') else (v or g.pos)); n.inputs['Scale'].default_value = 1 if hasattr(k, '__len__') else k; n.inputs['Detail'].default_value = d; n.inputs['Roughness'].default_value = r; return S(g, n.outputs[0])
    def cells(g, k, v=None, feature='F1', out=0): n = g.new('ShaderNodeTexVoronoi'); n.feature = feature; g.put(n.inputs['Vector'], v or g.pos); n.inputs['Scale'].default_value = k; return S(g, n.outputs[out])
    def mix(g, f, a, b): n = g.new('ShaderNodeMix'); n.data_type = 'RGBA'; n.clamp_factor = True; g.put(n.inputs[0], f); g.put(n.inputs[6], a); g.put(n.inputs[7], b); return S(g, n.outputs[2])
    def mixf(g, f, a, b): n = g.new('ShaderNodeMix'); n.data_type = 'FLOAT'; n.clamp_factor = True; g.put(n.inputs[0], f); g.put(n.inputs[2], a); g.put(n.inputs[3], b); return S(g, n.outputs[0])
    def mul(g, c, f): n = g.new('ShaderNodeVectorMath'); n.operation = 'SCALE'; g.put(n.inputs[0], c); g.put(n.inputs['Scale'], f); return S(g, n.outputs[0])
    def crev(g, d, inside=False): n = g.new('ShaderNodeAmbientOcclusion'); n.samples = 5; n.inputs['Distance'].default_value = d; n.inside = inside; n.name = 'CREV'; return 1 - S(g, n.outputs['AO'])
    def img(g, f, uv, alpha=False, raw=False):
        n = g.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(f, check_existing=True); n.extension = 'CLIP'; g.put(n.inputs[0], uv)
        if raw: n.image.colorspace_settings.name = 'Non-Color'
        return S(g, n.outputs[1 if alpha else 0])

def dirt(g, k, axles):
    """Dust and mud masks shared by all outside surfaces."""
    n1, n2, n3 = g.noise(2.1, 4), g.noise(13, 5), g.noise(70, 3); z = g.z; low = 1 - (z + (n1 - .5) * .5).ss(.06, .72); spl = None
    for a in axles: b = (g.y - a).ss(-.35, .25) * (1 - (g.y - a).ss(.45, 1.15)) * (1 - (z + (n2 - .5) * .4).ss(.30, .95)); spl = b if spl is None else g.max(spl, b)
    up = g.nz.ss(.45, 1.) * (n1 * .6 + n2 * .5 - .12); cr = g.crev(.05); streak = g.noise((38, 38, 2.2), 3).ss(.55, .78) * (1 - g.nz.abs().ss(.2, .7)) * n1.ss(.4, .65) * .16
    dust = (low * (n2 * 1.3 - .16) * .78 + up * .42 + cr * (.12 + n2 * .42) + streak + spl * .45 * n2) * k
    speck = g.noise(42, 2).ss(.60, .66); mud = ((spl * 1.0 + low * .25) * k * speck + (cr * low * n2 * k).ss(.30, .55) * .7).clip()
    return dust.clip(), mud, n1, n2, n3, cr

def finish(g, col, rough, metal, dust, mud, height, hd=.001, dcol=None, spec=.5):
    dcol = dcol or DUST
    col = g.mix(g.math('MULTIPLY', dust, .82), col, g.mix(g.noise(5, 3), tuple(c * .8 for c in dcol), tuple(min(1, c * 1.15) for c in dcol))); col = g.mix(mud, col, g.mix(g.noise(30, 3), MUD, tuple(c * 1.9 for c in MUD)))
    rough = g.mixf(dust.pow(1.6) * 1.35, rough, .92); rough = g.mixf(mud, rough, .95); metal = g.mixf(g.max(dust * .9, mud), metal, 0.); height = height + mud * .6 * g.noise(160, 2)
    b = g.new('ShaderNodeBump'); b.inputs['Distance'].default_value = hd; b.inputs['Strength'].default_value = 1.; g.put(b.inputs['Height'], height)
    p = g.new('ShaderNodeBsdfPrincipled'); g.put(p.inputs['Base Color'], col); g.put(p.inputs['Roughness'], rough); g.put(p.inputs['Metallic'], metal); p.inputs['Specular IOR Level'].default_value = spec; g.t.links.new(b.outputs[0], p.inputs['Normal'])
    o = g.new('ShaderNodeOutputMaterial'); o.name = 'OUT'; g.t.links.new(p.outputs[0], o.inputs[0]); g.out = dict(col=col, rough=rough, metal=metal, dust=g.max(dust, mud), bsdf=p, o=o)
    return g

def streak_(g): return g.noise((55, 55, 1.6), 3).ss(.58, .76) * (1 - g.nz.abs().ss(.2, .6)) * g.noise(3.1, 2).ss(.42, .62)
def rust_on(g, col, rough, metal, amount, h, n2, cr):
    """Rust where water sits and on edges."""
    e = g.point.ss(.53, .62); r = (g.noise(24, 5).ss(.80 - amount * .5, .90 - amount * .45) + (e * n2 * amount * 1.2) + cr * amount * .5).clip()
    c = g.mix(g.noise(60, 4), RUST, (.30, .13, .05)); return g.mix(r, col, c), g.mixf(r, rough, .9), g.mixf(r, metal, 0.), h + r * g.noise(220, 2) * .5, r

def surface(name, kind, axles, dirty=1., col=(.5, .5, .5), img=None, **k):
    m = bpy.data.materials.new('P_' + name); m.use_nodes = True if not m.node_tree else m.use_nodes; g = G(m); d = {'paint': .75, 'chrome': .55, 'rubber': 1., 'chassis': 1.25, 'inside': .30, 'engine': .8, 'cloth': .35, 'canvas': .7}.get(k.get('dirt', kind), .8) * dirty
    dust, mud, n1, n2, n3, cr = dirt(g, d, axles); dust0 = dust
    if k.get('indoor'): dust = (g.nz.ss(.5, 1) * .22 * n2 + cr * .35 * n2 + (1 - (g.z).ss(.42, .75)) * .45 * n2) * dirty; mud = dust * 0
    if kind == 'paint':
        fade = g.nz.ss(.2, 1.) * .5 + n1 * .25; c = g.mix(fade * k.get('fade', .35), col, tuple(v * .55 + .10 for v in col)); c = g.mul(c, .93 + n2 * .13); edge = g.point.ss(.54, .60)
        if img: # lettering or stripes placed in panel coordinates
            f, u0, u1, v0, v1 = img; fl = g.x.ss(-.001, .001); u = (g.u - u0) / (u1 - u0); u = g.mixf(fl, 1 - u, u) if k.get('flip', True) else u; q = g.com(u, (g.v - v0) / (v1 - v0)); w = g.noise(28, 5).ss(.30, .42); c = g.mix(g.img(f, q, alpha=True) * w * .94, c, g.img(f, q))
        c = g.mix(cr.ss(.18, .65) * .8, c, tuple(v * .16 + .004 for v in col)); gr = (g.noise((9, 9, 3.2), 5).ss(.50, .72) * (1 - g.z.ss(.55, 1.15)) * .5 + streak_(g) * .4).clip(); c = g.mix(gr, c, tuple(v * .38 + .006 for v in col)); chip = (g.noise(46, 4).ss(.70, .735) * (edge * .55 * k.get('wear', 1) + (1 - g.z.ss(.35, .8)) * .55 + .06) + edge * n3.ss(.52, .60) * .5 * k.get('wear', 1)).clip(); c = g.mix(chip.ss(.25, .5), c, g.mix(g.noise(90), (.20, .075, .03), (.24, .20, .17)))
        scr = g.noise((22, 90, 300), 2).ss(.70, .74) * .35; r = .055 + n1 * .05 + n3 * .035 + scr * .3 + fade * .14 * k.get('fade', .35) + chip * .5 + k.get('rough', 0.); h = g.noise(5.5, 1) * .9 + g.noise(420, 1) * .012 - chip * .25
        return m, finish(g, c, r, 0., dust, mud, h, .0011)
    if kind in ('chrome', 'nickel', 'steel', 'alu', 'brass'):
        c = {'chrome': (.62, .625, .63), 'nickel': (.60, .55, .47), 'steel': (.38, .37, .355), 'alu': (.58, .575, .56), 'brass': (.60, .40, .16)}[kind]; pit = g.noise(150, 3).ss(.66, .72) * n1.ss(.35, .7); r = {'chrome': .07, 'nickel': .16, 'steel': .32, 'alu': .42, 'brass': .28}[kind] + n2 * .10 + n3 * .05 + pit * .4
        c = g.mix(pit * .85, c, (.13, .075, .04)); c = g.mix(cr * .6 + n2 * .12, c, tuple(v * .35 for v in c_t(kind))); h = pit * -.3 + (g.noise(260, 2) * .5 if kind == 'alu' else 0); return m, finish(g, c, r, 1. if kind != 'alu' else .92, dust * .8, mud, h, .0006)
    if kind in ('chassis', 'iron', 'engine', 'exhaust'):
        base = {'chassis': (.018, .018, .019), 'iron': (.10, .092, .085), 'engine': col, 'exhaust': (.13, .075, .05)}[kind]; am = {'chassis': .28, 'iron': .42, 'engine': .10, 'exhaust': .85}[kind]; h = g.noise(180, 3) * (.5 if kind != 'chassis' else .15) + n3 * .2
        c, r, mt, h, _ = rust_on(g, g.mul(g.mix(.0, base, base), .75 + n2 * .5), .45 + n2 * .25, .55 if kind == 'iron' else 0., am, h, n2, cr)
        if kind == 'engine' or k.get('grease'): gr = (cr * 1.3 + g.noise(9, 4).ss(.50, .68) * .75).clip(); c = g.mix(gr * .85, c, (.016, .012, .009)); r = g.mixf(gr, r, .33); 
        return m, finish(g, c, r, mt, dust, mud, h, .0012)
    if kind == 'rubber':
        txt = g.img(img[0], g.com(g.u / img[1], g.v / img[2]), raw=True) if img else 0.
        c = g.mul((.030, .029, .028), .75 + n2 * .6); worn = g.point.ss(.52, .58) * .5; c = g.mix(worn + n1 * .22, c, (.085, .078, .070)); h = g.noise(330, 2) * .35 + g.cells(160, feature='DISTANCE_TO_EDGE').ss(0, .05) * .12 + txt * 1.6; return m, finish(g, c, .74 + n2 * .15, 0., dust * 1.05, mud * .7, h, .0006)
    if kind == 'mat':
        rib = (g.sin(g.v * (2 * math.pi / .011)) * .5 + .5).ss(.35, .7); c = g.mix(rib * .5, (.016, .015, .015), (.045, .042, .039)); w = n1.ss(.5, .7); return m, finish(g, c, .62 + n2 * .2, 0., (dust * 1.0 + (1 - rib) * dust * .8).clip(), mud, rib * (1 - w * .6), .0022)
    if kind == 'leather':
        ce = g.cells(290, feature='DISTANCE_TO_EDGE'); grain = ce.ss(0, .10); crk = 1 - g.cells(34, v=g.scale(g.pos, (1, 1, 1)), feature='DISTANCE_TO_EDGE').ss(0, .035); crk = crk * g.noise(6, 3).ss(.48, .64); worn = (g.noise(4.5, 4).ss(.45, .72) * .6 + g.point.ss(.51, .57) * .5).clip()
        c = g.mul(col, .7 + n2 * .5); c = g.mix(worn * .7, c, tuple(min(1, v * 2.1 + .035) for v in col)); c = g.mix(crk * .75, c, tuple(v * .22 for v in col)); c = g.mix(cr * .7, c, tuple(v * .25 for v in col)); return m, finish(g, c, .50 - worn * .14 + n3 * .1 + crk * .3, 0., dust, mud, grain * .30 + g.noise(40, 4) * .8 - crk * .8, .0010)
    if kind in ('cloth', 'canvas'):
        s = .0016 if kind == 'cloth' else .0022; a, b = g.sin(g.u * (2 * math.pi / s)), g.sin(g.v * (2 * math.pi / s)); wv = (a * b) * .5 + .5; st = g.noise(3, 5).ss(.45, .7); fz = g.noise(700, 2)
        c = g.mul(col, .72 + n2 * .35 + fz * .22); c = g.mix(st * (.35 if kind == 'canvas' else .2), c, tuple(v * .55 for v in col)); c = g.mix(cr * .5, c, tuple(v * .4 for v in col)); 
        if kind == 'canvas': c = g.mix(g.nz.ss(.4, 1) * .35, c, tuple(v * .7 + .16 for v in col))
        return m, finish(g, c, .93, 0., dust, mud, wv * .5 + fz * .6 + g.noise(16, 4) * 1.6, .0010, spec=.25)
    if kind == 'wood':
        ax = g.noise((8, 8, 90) if k.get('along') != 'y' else (90, 6, 90), 4); c = g.mix(ax, col, tuple(v * .35 for v in col)); c = g.mix(cr, c, tuple(v * .2 for v in col)); return m, finish(g, c, .42 + ax * .25 + k.get('rough', 0), 0., dust, mud, ax * .8, .0008)
    if kind == 'core':
        fu, fv = g.frac(g.u / .0085), g.frac(g.v / .0028); tb = (fu - .5).abs().ss(.30, .36); fin = (fv - .5).abs().ss(.18, .30); c = g.mix(tb, g.mix(fin, (.006, .006, .006), (.075, .07, .062)), (.10, .085, .065)); return m, finish(g, c, .6, .4, dust * .6, mud, fin * .5 + tb, .0015)
    if kind == 'image':
        f, r, mt = img[0], k.get('rough', .4), k.get('metal', 0.); c = g.img(f, g.uv); c = g.mul(c, .88 + n2 * .2); return m, finish(g, c, r + n2 * .1, mt, dust * k.get('dk', 1), mud * .6, n3 * .1, .0004)
    raise KeyError(kind)
def c_t(k): return {'chrome': (.62, .625, .63), 'nickel': (.60, .55, .47), 'steel': (.38, .37, .355), 'alu': (.58, .575, .56), 'brass': (.60, .40, .16)}[k]

def plain(name, col, rough, metal=0., **inp):
    m = bpy.data.materials.new(name); m.use_nodes = True if not m.node_tree else m.use_nodes; p = kit.principled(m); p.inputs['Base Color'].default_value = (*col, 1); p.inputs['Roughness'].default_value = rough; p.inputs['Metallic'].default_value = metal
    for a, b in inp.items(): p.inputs[a.replace('_', ' ')].default_value = b
    return m

# ---- atlas ----
def pack(items, size, lo=20., hi=6000., pad=5):
    """items: [(w, h, dens)] metres. Shelf packing, returns pixel rects (x, y, w, h, turned) and density."""
    W = A([i[0] * i[2] for i in items]); H = A([i[1] * i[2] for i in items]); turn = H > W; a = np.where(turn, H, W); b = np.where(turn, W, H)
    def go(d):
        w = np.maximum(2, np.ceil(a * d)).astype(int) + pad; h = np.maximum(2, np.ceil(b * d)).astype(int) + pad
        if w.max() > size or h.max() > size: return None
        o = np.lexsort((-w, -h)); out = np.zeros((len(w), 4), int); shelves = []; y = 0
        for i in o:
            best = None
            for s in shelves:
                if s[1] >= h[i] and size - s[2] >= w[i]: best = s; break
            if best is None:
                if y + h[i] > size: return None
                best = [y, h[i], 0]; shelves.append(best); y += h[i]
            out[i] = (best[2], best[0], w[i], h[i]); best[2] += w[i]
            if size - best[2] < 12: shelves.remove(best)
        return out
    for _ in range(20):
        m = math.sqrt(lo * hi)
        if go(m) is not None: lo = m
        else: hi = m
    return go(lo), turn, lo

FLAT = ('glass', 'light_head', 'light_tail', 'plate', 'plate_f')
def objects(B, spec, atlases, sizes):
    """Creates one mesh object per node with metric and atlas UVs. atlases: style -> atlas name."""
    keys = {}; by = {}
    for c in B.chunks:
        if c.st in FLAT: continue
        at = atlases.get(c.st, 'trim')
        if (at, c.key) not in keys: lo, hi = c.UV.min(0), c.UV.max(0); keys[(at, c.key)] = [lo, hi, c.dens]; by.setdefault(at, []).append((at, c.key))
    rect = {}
    for at, ks in by.items():
        out, turn, d = pack([(*(keys[k][1] - keys[k][0]), keys[k][2]) for k in ks], sizes[at]); print(f'ATLAS {at}: {len(ks)} islands, {d:.0f} px/m')
        for k, r, t in zip(ks, out, turn): rect[k] = (r, t)
    for c in B.chunks:
        if c.st in FLAT: continue
        k = (atlases.get(c.st, 'trim'), c.key); (x, y, w, h), t = rect[k]; lo, hi, _ = keys[k]; q = (c.UV - lo) / np.maximum(hi - lo, 1e-9); q = np.clip(q, 0, 1)
        if t: q = q[:, ::-1]
        c.at = (A([x + 2.5, y + 2.5]) + q * A([w - 5, h - 5])) / sizes[k[0]]
    mats = {}; objs = {}
    nodes = {}
    for c in B.chunks: nodes.setdefault(c.node, []).append(c)
    for n, cs in nodes.items(): objs[n] = to_mesh(n, cs, spec, mats, B.pivot.get(n, np.zeros(3)))
    for n, p in B.parent.items():
        if n in objs and p in objs: objs[n].parent = objs[p]; objs[n].location = A(B.pivot[n]) - A(B.pivot[p])
    for n, p in B.empties.items(): e = bpy.data.objects.new(n, None); e.location = p; e.empty_display_size = .1; bpy.context.collection.objects.link(e); objs[n] = e
    return objs, mats

def to_mesh(n, cs, spec, mats, piv):
    P = np.concatenate([c.P for c in cs]) - piv; N = np.concatenate([c.N for c in cs]); off = np.cumsum([0] + [len(c.P) for c in cs]); T = np.concatenate([c.T + o for c, o in zip(cs, off)]); sts = []; mi = np.concatenate([np.full(len(c.T), sts.index(c.st) if c.st in sts else (sts.append(c.st) or len(sts) - 1)) for c in cs])
    me = bpy.data.meshes.new(n); me.vertices.add(len(P)); me.vertices.foreach_set('co', P.astype('f').ravel()); me.loops.add(len(T) * 3); me.loops.foreach_set('vertex_index', T.astype('i').ravel()); me.polygons.add(len(T)); me.polygons.foreach_set('loop_start', np.arange(len(T), dtype='i') * 3); me.polygons.foreach_set('material_index', mi.astype('i'))
    UV = np.concatenate([c.UV for c in cs]); AT = np.concatenate([getattr(c, 'at', c.UV) for c in cs])
    for nm, q in (('UVMap', AT), ('metric', UV)): l = me.uv_layers.new(name=nm); l.data.foreach_set('uv', q[T.ravel()].astype('f').ravel())
    me.update(); me.polygons.foreach_set('use_smooth', np.ones(len(T), bool)); me.normals_split_custom_set_from_vertices(N.astype('f').tolist()) if len(N) < 0 else me.normals_split_custom_set(N[T.ravel()].astype('f'))
    for s in sts:
        if s not in mats: mats[s] = spec['material'](s)
        x = mats[s]; me.materials.append(x[0] if isinstance(x, tuple) else x)
    o = bpy.data.objects.new(n, me); o.location = piv; bpy.context.collection.objects.link(o); return o

def bake(B, mats, atlases, sizes, name, outdir, samples=1, tex=True):
    """Bakes every atlas and returns final materials by atlas name."""
    s = bpy.context.scene; final = {}; seen = set(); per = {}
    for o in s.objects: o.hide_render = True  # the car would sit exactly on the copies that are baked
    for c in B.chunks:
        if c.st in FLAT: continue
        at = atlases.get(c.st, 'trim')
        if (at, c.key, len(c.P)) in seen: continue
        seen.add((at, c.key, len(c.P))); per.setdefault(at, []).append(c)
    os.makedirs(outdir, exist_ok=True)
    import hashlib; here = os.path.dirname(os.path.abspath(__file__)); src = ''.join(open(os.path.join(here, x)).read() for x in ('cars_mesh.py', 'carlib.py', 'cars_parts.py')) + repr(getattr(B, 'spec', '')) + open(__file__).read().split('# ---- photographs')[0]; key = hashlib.md5(src.encode()).hexdigest()
    for at, cs in per.items():
        kf = os.path.join(TMP, f'{name}_{at}.key'); done = {t: os.path.join(TMP, f'T_{name}_{at}_{t}.{e}') for t, e in (('BC', 'jpg'), ('ORM', 'jpg'), ('N', 'png'))}
        if os.path.exists(kf) and open(kf).read() == key: final[at] = image_material(at, done); print('REUSED', at); continue
        S_ = sizes[at]; ids = {id(c) for c in cs}; o = to_mesh('bake_' + at, cs, None, mats, np.zeros(3)); occ = to_mesh('occ', [c for c in B.chunks if id(c) not in ids and c.st not in FLAT], None, mats, np.zeros(3))
        o.data.uv_layers.active = o.data.uv_layers['UVMap']; o.data.uv_layers['UVMap'].active_render = True; me = o.data; l0 = me.uv_layers.new(name='atlas0', do_init=False); q_ = np.empty(len(me.loops) * 2, 'f'); me.uv_layers['UVMap'].data.foreach_get('uv', q_); l0.data.foreach_set('uv', q_); me.uv_layers.active = me.uv_layers['UVMap']; used = [m for m in me.materials]
        uv0 = np.empty(len(o.data.loops) * 2, 'f'); o.data.uv_layers['UVMap'].data.foreach_get('uv', uv0); uv0 = uv0.reshape(-1, 2)
        def run(kind, size, spp, color):
            T_ = min(size, 2048); im = bpy.data.images.new('b', T_, T_, alpha=False, float_buffer=False); im.colorspace_settings.name = 'sRGB' if color else 'Non-Color'; tmp = []
            for m in used:
                g = next(x[1] for x in mats.values() if isinstance(x, tuple) and x[0] == m); t = m.node_tree; n = t.nodes.new('ShaderNodeTexImage'); n.image = im; t.nodes.active = n; tmp.append((t, n))
                if kind != 'normal':
                    e = t.nodes.new('ShaderNodeEmission'); tmp.append((t, e)); G_ = g
                    if kind == 'col': G_.put(e.inputs[0], G_.out['col'])
                    elif kind == 'orm': c = t.nodes.new('ShaderNodeCombineColor'); tmp.append((t, c)); [G_.put(c.inputs[i], v) for i, v in enumerate((G_.out['dust'], G_.out['rough'], G_.out['metal']))]; t.links.new(c.outputs[0], e.inputs[0])
                    elif kind == 'ao': a = t.nodes.new('ShaderNodeAmbientOcclusion'); a.samples = 24; a.inputs['Distance'].default_value = .30; b2 = t.nodes.new('ShaderNodeAmbientOcclusion'); b2.samples = 16; b2.inputs['Distance'].default_value = .05; cc = t.nodes.new('ShaderNodeCombineColor'); tmp += [(t, a), (t, b2), (t, cc)]; t.links.new(a.outputs['AO'], cc.inputs[0]); t.links.new(b2.outputs['AO'], cc.inputs[1]); t.links.new(cc.outputs[0], e.inputs[0])
                    t.links.new(e.outputs[0], G_.out['o'].inputs[0])
            s.cycles.samples = spp; s.cycles.use_denoising = False; kit.select([o]); full = np.zeros((size, size, 3), 'u1'); q = size // T_; lay = o.data.uv_layers['UVMap'].data
            for ty in range(q): # in tiles, to keep memory low
                for tx in range(q):
                    if q > 1: lay.foreach_set('uv', (uv0 * q - A([tx, ty], 'f')).ravel()); o.data.update()
                    bpy.ops.object.bake(type='NORMAL' if kind == 'normal' else 'EMIT', margin=6, use_clear=True); px = np.empty(T_ * T_ * 4, 'f'); im.pixels.foreach_get(px); full[ty * T_:(ty + 1) * T_, tx * T_:(tx + 1) * T_] = (np.clip(px.reshape(T_, T_, 4)[..., :3], 0, 1) * 255 + .5).astype('u1'); del px
            if q > 1: lay.foreach_set('uv', uv0.ravel()); o.data.update()
            bpy.data.images.remove(im)
            for t, n in tmp: t.nodes.remove(n)
            for m in used: g = next(x[1] for x in mats.values() if isinstance(x, tuple) and x[0] == m); m.node_tree.links.new(g.out['bsdf'].outputs[0], g.out['o'].inputs[0])
            return full[::-1]
        ao = run('ao', S_ // 4, 2, False); f8 = os.path.join(TMP, f'{name}_{at}_ao.png'); Image.fromarray(ao).filter(ImageFilter.GaussianBlur(.7)).save(f8); aoi = bpy.data.images.load(f8); aoi.colorspace_settings.name = 'Non-Color'; tmpn = []
        for m in used:
            t = m.node_tree; q = t.nodes.get('CREV')
            if q and q.outputs['AO'].links: n = t.nodes.new('ShaderNodeTexImage'); n.image = aoi; u = t.nodes.new('ShaderNodeUVMap'); u.uv_map = 'atlas0'; t.links.new(u.outputs[0], n.inputs[0]); c_ = t.nodes.new('ShaderNodeSeparateColor'); t.links.new(n.outputs[0], c_.inputs[0]); L = [k.to_socket for k in q.outputs['AO'].links]; [t.links.new(c_.outputs[1], k) for k in L]; tmpn.append((t, q, L, (n, u, c_)))
        col = run('col', S_, samples, True); orm = run('orm', S_, samples, False); nor = run('normal', S_, samples, False); ao = ao[..., 0]
        for t, q, L, ns in tmpn: [t.links.new(q.outputs['AO'], k) for k in L]; [t.nodes.remove(n) for n in ns]
        ao = np.asarray(Image.fromarray(ao).filter(ImageFilter.GaussianBlur(1)).resize((S_, S_), Image.BICUBIC)); orm = orm.copy(); dust = orm[..., 0].copy(); orm[..., 0] = ao; f = {}
        def sv(a, tag, ext, **q): p = os.path.join(outdir if tag == 'MASK' else TMP, f'T_{name}_{at}_{tag}.{ext}'); Image.fromarray(a).save(p, **q); f[tag] = p
        sv(col, 'BC', 'jpg', quality=94, subsampling=0); sv(orm, 'ORM', 'jpg', quality=93, subsampling=0); sv(nor, 'N', 'png')
        if at == 'paint': pm = np.zeros_like(col); pm[..., 0] = paint_mask(cs, S_); pm[..., 1] = dust; pm[..., 2] = np.clip((orm[..., 1].astype('f') - 90) * 2, 0, 255); sv(pm, 'MASK', 'jpg', quality=90)
        open(kf, 'w').write(key); final[at] = image_material(at, f); bpy.data.objects.remove(o); bpy.data.objects.remove(occ); print('BAKED', at, S_, time.strftime('%T'), flush=True)
    for o in s.objects: o.hide_render = False
    return final
def paint_mask(cs, S_):
    im = Image.new('L', (S_, S_)); d = ImageDraw.Draw(im)
    for c in cs:
        if c.st.startswith('paint'): q = c.at * S_; a, b = q.min(0) - 3, q.max(0) + 3; d.rectangle((a[0], S_ - b[1], b[0], S_ - a[1]), fill=255)
    return np.asarray(im)
def image_material(name, f):
    m = bpy.data.materials.new(name); m.use_nodes = True if not m.node_tree else m.use_nodes; t = m.node_tree; p = kit.principled(m)
    def tex(k, raw): n = t.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(f[k]); n.image.colorspace_settings.name = 'Non-Color' if raw else 'sRGB'; return n
    t.links.new(tex('BC', False).outputs[0], p.inputs['Base Color']); s = t.nodes.new('ShaderNodeSeparateColor'); t.links.new(tex('ORM', True).outputs[0], s.inputs[0]); t.links.new(s.outputs[1], p.inputs['Roughness']); t.links.new(s.outputs[2], p.inputs['Metallic'])
    n = t.nodes.new('ShaderNodeNormalMap'); t.links.new(tex('N', True).outputs[0], n.inputs[1]); t.links.new(n.outputs[0], p.inputs['Normal'])
    ng = bpy.data.node_groups.get('glTF Material Output')
    if not ng: ng = bpy.data.node_groups.new('glTF Material Output', 'ShaderNodeTree'); ng.interface.new_socket('Occlusion', in_out='INPUT', socket_type='NodeSocketFloat')
    q = t.nodes.new('ShaderNodeGroup'); q.node_tree = ng; t.links.new(s.outputs[0], q.inputs[0]); return m
def swap(objs, mats, final, atlases):
    """Puts the baked materials on the finished objects and merges slots."""
    inv = {}
    for st, x in mats.items(): inv[(x[0] if isinstance(x, tuple) else x).name] = final[atlases.get(st, 'trim')] if isinstance(x, tuple) else x
    for o in objs.values():
        if o.type != 'MESH': continue
        me = o.data; new = []; idx = []
        for m in me.materials:
            f = inv[m.name]
            if f not in new: new.append(f)
            idx.append(new.index(f))
        a = np.empty(len(me.polygons), 'i'); me.polygons.foreach_get('material_index', a); me.materials.clear(); [me.materials.append(m) for m in new]; me.polygons.foreach_set('material_index', A(idx, 'i')[a]); me.uv_layers.remove(me.uv_layers['metric'])

# ---- photographs ----
def studio(sun=(.9, 0, -.7), power=3.2):
    s = bpy.context.scene; w = s.world; w.use_nodes = True if not w.node_tree else w.use_nodes; t = w.node_tree; t.nodes.clear(); o = t.nodes.new('ShaderNodeOutputWorld'); b = t.nodes.new('ShaderNodeBackground'); k = t.nodes.new('ShaderNodeTexSky'); types = [i.identifier for i in k.bl_rna.properties['sky_type'].enum_items]; k.sky_type = next(x for x in ('MULTIPLE_SCATTERING', 'NISHITA', 'SINGLE_SCATTERING', 'HOSEK_WILKIE') if x in types)
    try: k.sun_disc = False; k.sun_elevation = math.pi / 2 - sun[0]; k.sun_rotation = 2.4; k.dust_density = 2.
    except AttributeError: pass
    b.inputs[1].default_value = .13; t.links.new(k.outputs[0], b.inputs[0]); t.links.new(b.outputs[0], o.inputs[0]); made = []
    l = bpy.data.lights.new('sun', 'SUN'); l.energy = power; l.angle = .012; l.color = (1, .93, .82); q = bpy.data.objects.new('sun', l); q.rotation_euler = sun; s.collection.objects.link(q); made.append(q)
    g = bpy.data.materials.new('ground_'); g.use_nodes = True if not g.node_tree else g.use_nodes; x = G(g); n = x.noise(1.2, 6); c = x.mix(n, (.20, .135, .08), (.36, .26, .165)); gr = x.noise(35, 4).ss(.55, .75); finish(x, x.mix(gr * .4, c, (.12, .08, .05)), .95, 0., x.math('MULTIPLY', n, 0.), x.math('MULTIPLY', n, 0.), n * 3 + x.noise(60, 4) * .6, .02)
    made.append(kit.mesh('floor_', [(-90, -90, 0), (90, -90, 0), (90, 90, 0), (-90, 90, 0)], [(0, 1, 2, 3)], g)); a = np.linspace(0, 2 * math.pi, 241); rng = np.random.default_rng(3); h = 5 + 3.5 * np.abs(np.sin(a * 7)) * rng.uniform(.4, 1, 241); h[-1] = h[0]; V = [(70 * math.cos(t), 70 * math.sin(t), z) for t, hh in zip(a, h) for z in (-1, hh)]
    made.append(kit.mesh('trees_', V, [(2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) for i in range(240)], plain('trees_', (.045, .055, .028), .95))); s.view_settings.view_transform = 'AgX'
    try: s.view_settings.look = 'AgX - Medium High Contrast'
    except TypeError: pass
    return made
def shoot(name, views, size=(900, 600), samples=16, ev=0.):
    """views: {tag: (camera, target, lens)}."""
    import mathutils
    s = bpy.context.scene; s.cycles.samples = samples; s.cycles.use_denoising = True; s.render.resolution_x, s.render.resolution_y = size; s.view_settings.exposure = ev; c = bpy.data.objects.get('cam_') or bpy.data.objects.new('cam_', bpy.data.cameras.new('cam_'))
    if c.name not in s.collection.objects: s.collection.objects.link(c)
    s.camera = c; c.data.clip_start = .02
    for tag, (p, t, lens) in views.items(): c.location = p; c.data.lens = lens; c.rotation_euler = (mathutils.Vector(t) - mathutils.Vector(p)).to_track_quat('-Z', 'Y').to_euler(); f = os.path.join(kit.ROOT, 'shots', 'blender', f'{name}_{tag}.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); print('SHOT', f, flush=True)
