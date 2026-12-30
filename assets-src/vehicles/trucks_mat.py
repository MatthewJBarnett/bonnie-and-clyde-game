"""Procedural surface styles for the truck family. Every style gives colour, roughness, metalness and height in object space,
so the same graph can be previewed directly or baked into the vehicle atlas."""
import bpy, os, kit
from kit import principled
DUST = (.31, .225, .145)   # pale road dust
MUD = (.105, .066, .040)
OUT = {}      # material name -> sockets used when baking
SPEC = {}
DIRT = [1.]   # per vehicle: 0 = just washed, 1 = working truck
PAINT = [(.05, .06, .05)]

def spec(name, **k): SPEC[name] = k; return name
B = dict(col=(.5, .5, .5), rough=.6, metal=0., var=.12, vs=5., edge=None, ea=.6, dust=.5, hz=.9, bump=0., bs=60., rust=0., grain=None, kind=None, chip=0., fade=.0, hue=None, oil=0.)
for n, k in {
 'paint': dict(kind='paint', rough=.24, var=.06, edge=(.17, .10, .065), ea=.8, dust=.62, chip=.8, fade=.35, rust=.02),
 'paint2': dict(kind='paint', col=(.35, .31, .22), rough=.27, var=.06, edge=(.17, .10, .065), ea=.8, dust=.62, chip=.8, fade=.3, rust=.02),
 'stripe': dict(col=(.42, .30, .10), rough=.30, var=.1, dust=.5, chip=.6),
 'paint_in': dict(kind='paint', rough=.5, var=.1, edge=(.17, .10, .065), dust=.5, chip=.5),
 'reflector': dict(col=(.80, .79, .76), rough=.08, metal=1., var=.03, dust=.06),
 'rubber_t': dict(col=(.024, .0235, .023), rough=.80, var=.25, dust=.72, hz=1.4, bump=.10, bs=150),
 'rubber_w': dict(col=(.52, .49, .42), rough=.75, var=.12, dust=.6, hz=1.2, bump=.05),
 'straw': dict(col=(.44, .32, .125), rough=.9, var=.3, dust=.1, hue=.5),
 'gold': dict(col=(.62, .40, .10), rough=.35, metal=.7, var=.15, dust=.3, chip=.5),
 'oilpaint': dict(col=(.02, .019, .018), rough=.32, var=.3, dust=.5, hz=1.),
 'castal': dict(col=(.38, .375, .36), rough=.48, metal=.85, var=.25, dust=.35, bump=.07, bs=420, oil=.8),
 'finned': dict(col=(.05, .05, .05), rough=.6, metal=.3, var=.3, dust=.4, rust=.15, bump=.10, bs=260, oil=.5),
 'enamel': dict(col=(.0085, .0085, .009), rough=.20, var=.2, edge=(.14, .085, .055), ea=.7, dust=.60, hz=.75, chip=.8, fade=.12, rust=.02),
 'chassis': dict(col=(.02, .019, .018), rough=.72, var=.3, edge=(.12, .08, .05), dust=.85, hz=1.3, rust=.35, bump=.15),
 'iron': dict(col=(.045, .042, .04), rough=.62, metal=.35, var=.3, edge=(.22, .19, .17), dust=.45, rust=.3, bump=.25, bs=90),
 'steel': dict(col=(.42, .41, .40), rough=.42, metal=.9, var=.2, dust=.35, rust=.18),
 'chrome': dict(col=(.68, .67, .64), rough=.14, metal=1., var=.06, dust=.28, rust=.05),
 'nickel': dict(col=(.60, .56, .49), rough=.26, metal=1., var=.12, dust=.35, rust=.10),
 'brass': dict(col=(.62, .42, .16), rough=.34, metal=1., var=.2, dust=.3),
 'rust': dict(col=(.105, .052, .030), rough=.88, metal=.15, var=.5, vs=14, dust=.35, bump=.4, bs=70),
 'galv': dict(col=(.40, .41, .41), rough=.52, metal=.75, var=.3, vs=16, dust=.35, rust=.2),
 'rubber': dict(col=(.028, .027, .026), rough=.86, var=.2, dust=.75, hz=1.2, bump=.05),
 'dark': dict(col=(.008, .008, .008), rough=.9, var=.1, dust=.15),
 'inner': dict(col=(.06, .053, .043), rough=.85, var=.2, dust=.3),
 'liner': dict(col=(.23, .19, .135), rough=.95, var=.18, dust=.1, bump=.12, bs=260),
 'mat': dict(col=(.03, .028, .026), rough=.92, var=.3, dust=.75, hz=2.5, bump=.2, bs=160),
 'leather': dict(col=(.045, .026, .017), rough=.5, var=.35, vs=9, edge=(.16, .10, .06), dust=.2, kind='pleat', bump=.10, bs=140),
 'leather_tan': dict(col=(.19, .092, .04), rough=.55, var=.35, vs=8, edge=(.30, .19, .10), dust=.2, kind='pleat', bump=.10, bs=140),
 'hide_tan': dict(col=(.21, .105, .045), rough=.5, var=.4, vs=7, edge=(.34, .22, .12), dust=.2, bump=.10, bs=140, chip=.3),
 'hide_blk': dict(col=(.03, .026, .023), rough=.45, var=.4, vs=7, edge=(.14, .09, .06), dust=.25, bump=.12, bs=140, chip=.3),
 'saddle': dict(col=(.10, .042, .018), rough=.45, var=.4, vs=9, edge=(.20, .11, .06), dust=.2, bump=.10, bs=140),
 'canvas': dict(col=(.155, .145, .092), rough=.95, var=.28, vs=4, dust=.45, hz=3.2, bump=.12, bs=240, kind='canvas'),
 'canvas_w': dict(col=(.42, .37, .27), rough=.95, var=.25, vs=4, dust=.4, hz=3.2, bump=.12, bs=240, kind='canvas'),
 'topcloth': dict(col=(.03, .029, .028), rough=.7, var=.2, dust=.5, hz=4, bump=.08, bs=260),
 'burlap': dict(col=(.33, .24, .135), rough=.97, var=.25, vs=7, dust=.3, bump=.35, bs=190),
 'rope': dict(col=(.36, .27, .15), rough=.95, var=.25, dust=.2, bump=.3, bs=220),
 'wood_bed': dict(kind='wood', col=(.23, .165, .105), rough=.88, grain='y', dust=.6, hz=2.4, bump=.35, var=.35),
 'wood_x': dict(kind='wood', col=(.22, .155, .10), rough=.88, grain='x', dust=.5, hz=2, bump=.35, var=.35),
 'wood_z': dict(kind='wood', col=(.22, .155, .10), rough=.86, grain='z', dust=.45, hz=1.6, bump=.35, var=.35),
 'wood_oil': dict(kind='wood', col=(.13, .065, .03), rough=.5, grain='y', dust=.35, bump=.15, var=.3),
 'wood_oakz': dict(kind='wood', col=(.24, .14, .07), rough=.75, grain='z', dust=.4, bump=.2, var=.3),
 'stoneware': dict(col=(.36, .29, .20), rough=.35, var=.2, dust=.25),
 'cork': dict(col=(.35, .22, .11), rough=.9, var=.4, bump=.3),
 'jar': dict(col=(.30, .38, .36), rough=.08, var=.05, dust=.12),
 'oak': dict(kind='wood', col=(.30, .17, .075), rough=.62, grain='z', dust=.3, bump=.2, var=.3),
 'oak_y': dict(kind='wood', col=(.30, .17, .075), rough=.62, grain='y', dust=.3, bump=.2, var=.3),
 'core': dict(kind='core', col=(.055, .05, .045), rough=.6, metal=.5, dust=.35),
 'tread': dict(kind='tread', col=(.028, .027, .026), rough=.88, var=.2, dust=.8, hz=1.2),
 'hay': dict(kind='wood', col=(.55, .40, .15), rough=.95, grain='x', dust=.1, bump=1., var=.6),
 'white': dict(col=(.72, .69, .60), rough=.4, var=.08, edge=(.3, .22, .15), dust=.45, rust=.08),
 'cloth': dict(col=(.17, .15, .12), rough=.95, var=.15, dust=.1, bump=.15, bs=200),
}.items(): spec(n, **k)

class G:
    def __init__(s, m): s.t = m.node_tree; s.m = m
    def n(s, typ, **k):
        x = s.t.nodes.new(typ)
        for a, v in k.items(): setattr(x, a, v)
        return x
    def put(s, sock, v):
        if v is None: return
        if hasattr(v, 'links'): s.t.links.new(v, sock)
        elif isinstance(v, (tuple, list)) and len(sock.default_value) == 4: sock.default_value = (*v[:3], 1)
        else: sock.default_value = v
    def math(s, op, a, b=None, clamp=False):
        x = s.n('ShaderNodeMath', operation=op, use_clamp=clamp); s.put(x.inputs[0], a); s.put(x.inputs[1], b); return x.outputs[0]
    def mix(s, f, a, b, mode='MIX'):
        x = s.n('ShaderNodeMix', data_type='RGBA', blend_type=mode); s.put(x.inputs[0], f); s.put(x.inputs[6], a); s.put(x.inputs[7], b); return x.outputs[2]
    def fmix(s, f, a, b): return s.math('ADD', s.math('MULTIPLY', a, s.math('SUBTRACT', 1., f)), s.math('MULTIPLY', b, f))
    def ramp(s, v, a, b):
        x = s.n('ShaderNodeMapRange', interpolation_type='SMOOTHSTEP'); s.put(x.inputs[0], v); x.inputs[1].default_value = a; x.inputs[2].default_value = b; return x.outputs[0]
    def noise(s, scale, detail=5, vec=None, stretch=None):
        if stretch: mp = s.n('ShaderNodeMapping'); s.put(mp.inputs[0], vec or s.co); mp.inputs['Scale'].default_value = stretch; vec = mp.outputs[0]
        x = s.n('ShaderNodeTexNoise'); s.put(x.inputs['Vector'], vec or s.co); x.inputs['Scale'].default_value = scale; x.inputs['Detail'].default_value = detail; return x.outputs[0]

def style(name):
    """Returns the preview material for a style, building it once."""
    m = bpy.data.materials.get('st_' + name)
    if m: return m
    k = {**B, **SPEC[name]}; q = DIRT[0]; k.update(dust=k['dust'] * q, chip=k['chip'] * min(1, q * 1.1), ea=k['ea'] * min(1, .2 + q), fade=k['fade'] * q, rust=k['rust'] * min(1, .3 + q), rough=k['rough'] * ((.45 + .55 * min(1, q)) if name in ('paint', 'paint2', 'enamel', 'carved', 'walnut') else 1)); m = bpy.data.materials.new('st_' + name)
    if not m.node_tree: m.use_nodes = True
    g = G(m); b = principled(m); g.co = co0 = g.n('ShaderNodeTexCoord').outputs['Object']
    sx = g.n('ShaderNodeSeparateXYZ'); g.put(sx.inputs[0], g.co); X, Y, Z = sx.outputs
    geo = g.n('ShaderNodeNewGeometry'); sn = g.n('ShaderNodeSeparateXYZ'); g.put(sn.inputs[0], geo.outputs['Normal']); up = sn.outputs[2]; isl = geo.outputs['Random Per Island']
    kind = k['kind']; c, r, me, h = (PAINT[0] if kind == 'paint' and 'col' not in SPEC[name] else k['col']), k['rough'], k['metal'], None; base = c; M_ = g.math
    dirt_wood = None
    if kind == 'wood': # every plank gets its own piece of timber
        cb = g.n('ShaderNodeCombineXYZ'); [g.put(cb.inputs[i], M_('MULTIPLY', isl, q)) for i, q in enumerate((37., 53., 71.))]; ad = g.n('ShaderNodeVectorMath', operation='ADD'); g.put(ad.inputs[0], co0); g.put(ad.inputs[1], cb.outputs[0]); g.co = ad.outputs[0]
        ax = 'xyz'.index(k['grain']); st = lambda a, l: tuple(l if i == ax else a for i in range(3))
        warp = g.noise(1., 3, stretch=st(5., .7)); rg = g.n('ShaderNodeTexNoise'); mp = g.n('ShaderNodeMapping'); g.put(mp.inputs[0], g.co); mp.inputs['Scale'].default_value = st(11., .45); g.put(rg.inputs['Vector'], mp.outputs[0]); rg.inputs['Scale'].default_value = 1.; rg.inputs['Detail'].default_value = 1.
        ring = M_('FRACT', M_('MULTIPLY', M_('ADD', rg.outputs[0], M_('MULTIPLY', warp, .25)), 9.)); ring = M_('MULTIPLY', g.ramp(ring, 0., .75), g.ramp(ring, 1., .86)); fib = g.noise(1., 5, stretch=st(260., 5.)); fib2 = g.noise(1., 4, stretch=st(90., 1.6)); crack = g.ramp(g.noise(1., 3, stretch=st(48., .8)), .665, .70)
        c = g.mix(ring, tuple(q * .55 for q in base), tuple(min(1, q * 1.18) for q in base)); c = g.mix(g.ramp(fib2, .3, .75), g.mix(1., c, (.68, .66, .64), 'MULTIPLY'), c); c = g.mix(M_('MULTIPLY', g.ramp(fib, .5, .75), .45), c, tuple(q * .35 for q in base)); tone = M_('ADD', .62, M_('MULTIPLY', isl, .72)); cc = g.n('ShaderNodeCombineColor'); [g.put(cc.inputs[i], tone) for i in range(3)]; c = g.mix(1., c, cc.outputs[0], 'MULTIPLY')
        if k['rough'] > .7: gray = g.ramp(g.noise(2.3, 6), .35, .75); c = g.mix(M_('MULTIPLY', gray, .6), c, g.mix(fib2, (.12, .108, .09), (.33, .30, .255)))
        c = g.mix(crack, c, (.012, .009, .006)); h = M_('SUBTRACT', M_('ADD', M_('MULTIPLY', fib, .6), M_('MULTIPLY', fib2, .7)), M_('MULTIPLY', crack, 1.6)); r = M_('ADD', r, M_('MULTIPLY', M_('SUBTRACT', fib2, .5), .2), True)
    elif kind == 'tread': pass
    elif kind == 'pleat': h = M_('MULTIPLY', M_('POWER', M_('ABSOLUTE', M_('SINE', M_('MULTIPLY', X, 3.1416 / .075))), .45), 1.); c = g.mix(M_('MULTIPLY', g.ramp(h, .55, 0), .6), c, tuple(q * .3 for q in base)); ck = g.n('ShaderNodeTexVoronoi', feature='DISTANCE_TO_EDGE'); g.put(ck.inputs['Vector'], g.co); ck.inputs['Scale'].default_value = 85.; cr = M_('MULTIPLY', g.ramp(ck.outputs[0], .05, .0), g.ramp(g.noise(6., 4), .5, .65)); c = g.mix(M_('MULTIPLY', cr, .7), c, tuple(q * 2.6 for q in base)); h = M_('SUBTRACT', h, M_('MULTIPLY', cr, .08))
    elif kind == 'canvas':
        w1 = M_('SINE', M_('MULTIPLY', M_('ADD', Y, Z), 2400.)); w2 = M_('SINE', M_('MULTIPLY', M_('SUBTRACT', M_('ADD', X, Y), Z), 2400.)); h = M_('ADD', M_('MULTIPLY', g.noise(3.2, 5), 3.), M_('MULTIPLY', M_('MAXIMUM', w1, w2), .04)); c = g.mix(g.ramp(g.noise(1.7, 8), .48, .74), c, tuple(q * .55 for q in base)); c = g.mix(M_('MULTIPLY', g.ramp(g.noise(1., 5, stretch=(9., 9., .8)), .56, .72), .5), c, tuple(q * .42 for q in base))
    if k['hue']: tone = M_('ADD', 1 - k['hue'], M_('MULTIPLY', isl, 2 * k['hue'])); cc = g.n('ShaderNodeCombineColor'); [g.put(cc.inputs[i], tone) for i in range(3)]; c = g.mix(1., c, cc.outputs[0], 'MULTIPLY')
    g.co = co0; big = g.noise(k['vs'], 7); fine = g.noise(70., 5)
    c = g.mix(1., c, g.mix(big, (1 - k['var'] * 1.6,) * 3, (1 + k['var'] * 1.6,) * 3), 'MULTIPLY'); r = M_('ADD', r, M_('MULTIPLY', M_('SUBTRACT', fine, .5), .20 if k['rough'] > .3 else .10), True)
    if k['fade']: f = M_('MULTIPLY', M_('MULTIPLY', g.ramp(up, .2, .95), g.ramp(g.noise(2.2, 8), .05, .95)), k['fade']); lum = sum(base) / 3; c = g.mix(f, c, tuple(q * .45 + lum * .55 + .018 for q in base)); r = g.fmix(f, r, .62)
    wear = 0.
    if k['rust']:
        n1 = g.noise(6.5, 9); lo = .64 - k['rust'] * .22; rm = M_('MULTIPLY', g.ramp(n1, lo, lo + .11), min(1, k['rust'] * 2.4 + .25)); rc = g.mix(g.noise(45., 5), (.075, .028, .014), (.24, .10, .038)); c = g.mix(rm, c, rc); r = g.fmix(rm, r, .88); me = g.fmix(rm, me, .1); wear = rm
    if k['edge']:
        bv = g.n('ShaderNodeBevel', samples=6); bv.inputs[0].default_value = .007; dt = g.n('ShaderNodeVectorMath', operation='DOT_PRODUCT'); g.put(dt.inputs[0], bv.outputs[0]); g.put(dt.inputs[1], geo.outputs['Normal'])
        e = M_('MULTIPLY', g.ramp(M_('SUBTRACT', 1., dt.outputs['Value']), .012, .08), g.ramp(g.noise(13., 8), .50, .58)); e = M_('MULTIPLY', e, k['ea']); c = g.mix(e, c, k['edge']); r = g.fmix(e, r, .7); wear = M_('MAXIMUM', wear, e)
    if k['chip']: # stone chips with a primer ring, denser low down; hairline scratches along the body
        dens = M_('ADD', M_('MULTIPLY', g.ramp(Z, 1.1, .4), .035), M_('MULTIPLY', M_('SUBTRACT', g.noise(2.4, 3), .5), .16)); n1 = M_('ADD', g.noise(62., 3), dens); pr = M_('MULTIPLY', g.ramp(n1, .735, .745), k['chip']); ru = M_('MULTIPLY', g.ramp(n1, .765, .775), k['chip']); c = g.mix(pr, c, (.13, .075, .05)); c = g.mix(ru, c, (.065, .026, .014)); r = g.fmix(pr, r, .8); wear = M_('MAXIMUM', wear, pr)
        sc = M_('MULTIPLY', g.ramp(g.noise(1., 2, stretch=(120., 2.2, 160.)), .755, .77), .55 * k['chip']); c = g.mix(sc, c, tuple(min(1, q * 1.5 + .06) for q in base)); r = g.fmix(sc, r, .55)
    if k['oil']: # black oil weeping down the castings, dust stuck to it
        ol = M_('MULTIPLY', g.ramp(M_('ADD', M_('MULTIPLY', g.noise(1., 5, stretch=(26., 26., 7.)), .6), M_('MULTIPLY', g.noise(60., 5), .4)), .46, .62), k['oil']); c = g.mix(ol, c, g.mix(g.noise(120., 3), (.012, .009, .006), (.055, .038, .024))); r = g.fmix(ol, r, .42); me = g.fmix(ol, me, .05)
    # dirt: film everywhere, dust low down and on ledges, washed streaks, mud spatter near the wheels
    dn = g.noise(3.1, 9); d2 = g.noise(16., 7); st = g.noise(1., 6, stretch=(34., 34., 1.5)); low = g.ramp(Z, k['hz'], .12); side = g.ramp(M_('ABSOLUTE', up), .6, .2)
    nf = M_('ADD', M_('MULTIPLY', dn, .45), M_('MULTIPLY', d2, .55)); nw = g.ramp(nf, .22, .80)
    d = M_('ADD', M_('ADD', .06, M_('MULTIPLY', nw, .12)), M_('MULTIPLY', M_('POWER', low, 1.4), M_('ADD', .32, M_('MULTIPLY', nw, .62)))); d = M_('ADD', d, M_('MULTIPLY', g.ramp(up, .55, 1.), M_('ADD', .16, M_('MULTIPLY', nw, .36)))); d = M_('ADD', d, M_('MULTIPLY', M_('MULTIPLY', g.ramp(st, .54, .78), side), M_('ADD', .07, M_('MULTIPLY', low, .22)))); d = M_('MULTIPLY', d, k['dust'], True)
    c = g.mix(M_('MULTIPLY', d, .92), c, g.mix(d2, tuple(q * .72 for q in DUST), tuple(q * 1.15 for q in DUST))); r = g.fmix(M_('POWER', d, .6), r, .93); me = g.fmix(d, me, 0.)
    sp = M_('ADD', g.noise(105., 2), M_('MULTIPLY', M_('SUBTRACT', g.noise(9., 4), .5), .35)); sp = M_('MULTIPLY', M_('MULTIPLY', g.ramp(sp, .715, .735), g.ramp(Z, .95, .3)), min(1., k['dust'] * 1.3)); c = g.mix(sp, c, g.mix(d2, MUD, tuple(q * .7 for q in DUST))); r = g.fmix(sp, r, .95); me = g.fmix(sp, me, 0.); d = M_('MAXIMUM', d, sp)
    if k['bump']: hh = g.noise(k['bs'], 4); h = M_('ADD', h, M_('MULTIPLY', hh, .35)) if h is not None else hh
    if h is not None:
        bp = g.n('ShaderNodeBump'); bp.inputs['Strength'].default_value = {'pleat': .8, 'wood': .9}.get(kind, min(1, k['bump'] * 2.2)); bp.inputs['Distance'].default_value = {'pleat': .012, 'canvas': .012, 'wood': .0022}.get(kind, .003); g.put(bp.inputs['Height'], h); g.put(b.inputs['Normal'], bp.outputs[0])
    g.put(b.inputs['Base Color'], c); g.put(b.inputs['Roughness'], r); g.put(b.inputs['Metallic'], me)
    cm = g.n('ShaderNodeCombineColor'); g.put(cm.inputs[1], r); g.put(cm.inputs[2], me); cm.inputs[0].default_value = 1
    mk = g.n('ShaderNodeCombineColor'); g.put(mk.inputs[1], d); g.put(mk.inputs[2], wear); g.put(mk.inputs[0], M_('MULTIPLY', M_('SUBTRACT', 1., M_('MAXIMUM', d, wear)), 1. if kind == 'paint' and name != 'paint2' else 0.))
    OUT[m.name] = (c, cm.outputs[0], b.outputs[0], mk.outputs[0]); m.use_backface_culling = True; return m

def bake_mode(mode):
    """mode: 'color' | 'orm' | 'mask' | None (normal shading)."""
    for n, (c, o, sh, mk) in OUT.items():
        t = bpy.data.materials[n].node_tree; out = next(x for x in t.nodes if x.type == 'OUTPUT_MATERIAL'); em = next((x for x in t.nodes if x.type == 'EMISSION'), None) or t.nodes.new('ShaderNodeEmission')
        if mode is None: t.links.new(sh, out.inputs[0])
        else: t.links.new({'color': c, 'orm': o, 'mask': mk}[mode], em.inputs[0]); t.links.new(em.outputs[0], out.inputs[0])

def glass_dirt():
    """Shared window film: clear in the wiped middle, dusty and streaked at the edges."""
    f = os.path.join(kit.ROOT, '.tmp', 'bake', 'trucks', 'glass_dirt.png'); os.makedirs(os.path.dirname(f), exist_ok=True)
    if not os.path.exists(f):
        import numpy as np
        from PIL import Image
        g = np.random.default_rng(5); S = 1024
        def nz(a, b): return np.asarray(Image.fromarray((g.random((a, b)) * 255).astype('uint8')).resize((S, S), Image.BICUBIC)).astype(float) / 255
        n = sum(nz(4 * 2 ** i, 4 * 2 ** i) * .5 ** i for i in range(8)) / 2; st = nz(8, 340) * .6 + nz(24, 700) * .4; v, u = np.mgrid[0:S, 0:S] / S; e = np.minimum(np.minimum(u, 1 - u), np.minimum(v, (1 - v))) ; ed = np.clip(1 - e / .16, 0, 1) ** 1.8; low = np.clip(v * 1.5 - .7, 0, 1); dr = nz(420, 420) > .985
        a = .05 + .08 * n + ed * (.25 + .55 * n) + low * .22 * n + .10 * np.clip(st - .55, 0, 1) * 3 + dr * .22; Image.fromarray(np.dstack([np.stack([170 + 0 * a, 152 + 0 * a, 124 + 0 * a], -1), np.clip(a, 0, .85) * 255]).astype('uint8')).save(f)
    return bpy.data.images.load(f, check_existing=True)

def load_picture(name):
    """Lettering may be painted after the part that wears it, so a blank stands in until finish() reloads it."""
    from PIL import Image
    f = os.path.join(kit.ROOT, '.tmp', 'bake', 'trucks', name.replace(':', '_') + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True)
    if not os.path.exists(f): Image.new('RGBA', (8, 8)).save(f)
    return bpy.data.images.load(f)

def flat(name):
    """Materials that stay as they are in the game (not part of the atlas)."""
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name)
    if not m.node_tree: m.use_nodes = True
    b = principled(m); i = b.inputs
    def s(c, r, me=0): i['Base Color'].default_value = (*c, 1); i['Roughness'].default_value = r; i['Metallic'].default_value = me
    if name == 'glass':
        s((.3, .27, .22), .08); g = G(m); t = g.n('ShaderNodeTexImage'); t.image = glass_dirt(); g.put(i['Alpha'], t.outputs[1]); g.put(i['Base Color'], t.outputs[0]); m.use_backface_culling = False; m.surface_render_method = 'BLENDED'
    elif name == 'light_lens': s((.72, .74, .72), .05); i['Alpha'].default_value = .22; m.use_backface_culling = False; m.surface_render_method = 'BLENDED'
    elif name == 'light_head': s((.85, .84, .80), .15); i['Emission Color'].default_value = (1, .86, .6, 1); i['Emission Strength'].default_value = 0; m.use_backface_culling = True
    elif name == 'light_tail': s((.36, .010, .006), .14); m.use_backface_culling = True
    elif name == 'light_amber': s((.65, .22, .02), .15); m.use_backface_culling = True
    elif name == 'siren_light': s((.55, .02, .012), .15); m.use_backface_culling = True
    else:
        g = G(m); im = load_picture(name); im.name = name.replace(':', '_'); t = g.n('ShaderNodeTexImage'); t.image = im; g.put(i['Base Color'], t.outputs[0]); s2 = .55; i['Roughness'].default_value = s2
        if name.startswith('window_lit'): g.put(i['Emission Color'], t.outputs[0]); i['Emission Strength'].default_value = 1.
        if name.startswith('decal'): x = g.math('GREATER_THAN', t.outputs[1], .45); g.put(i['Alpha'], x)
        m.use_backface_culling = True
    return m
