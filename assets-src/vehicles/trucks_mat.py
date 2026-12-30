"""Procedural surface styles for the truck family. Every style gives colour, roughness, metalness and height in object space,
so the same graph can be previewed directly or baked into the vehicle atlas."""
import bpy, os
from kit import principled
DUST = (.40, .29, .185)
OUT = {}      # material name -> sockets used when baking
SPEC = {}
PAINT = [(.05, .06, .05)]

def spec(name, **k): SPEC[name] = k; return name
B = dict(col=(.5, .5, .5), rough=.6, metal=0., var=.12, vs=5., edge=None, ea=.6, dust=.5, hz=.9, bump=0., bs=60., rust=0., grain=None, kind=None)
for n, k in {
 'paint': dict(kind='paint', col=(.80, .80, .80), rough=.30, var=.05, edge=(.32, .27, .24), ea=.7, dust=.55),
 'paint_in': dict(kind='paint', col=(.62, .62, .62), rough=.55, var=.08, edge=(.32, .27, .24), dust=.6),
 'enamel': dict(col=(.012, .012, .013), rough=.26, var=.2, edge=(.16, .13, .11), ea=.6, dust=.62),
 'chassis': dict(col=(.02, .019, .018), rough=.72, var=.3, edge=(.12, .08, .05), dust=.85, hz=1.3, rust=.35, bump=.15),
 'iron': dict(col=(.045, .042, .04), rough=.62, metal=.35, var=.3, edge=(.22, .19, .17), dust=.45, rust=.3, bump=.25, bs=90),
 'steel': dict(col=(.42, .41, .40), rough=.42, metal=.9, var=.2, dust=.35, rust=.18),
 'chrome': dict(col=(.68, .67, .64), rough=.14, metal=1., var=.06, dust=.28, rust=.05),
 'nickel': dict(col=(.60, .56, .49), rough=.26, metal=1., var=.12, dust=.35, rust=.10),
 'brass': dict(col=(.62, .42, .16), rough=.34, metal=1., var=.2, dust=.3),
 'rust': dict(col=(.17, .075, .035), rough=.88, metal=.15, var=.5, vs=14, dust=.35, bump=.4, bs=70),
 'galv': dict(col=(.40, .41, .41), rough=.52, metal=.75, var=.3, vs=16, dust=.35, rust=.2),
 'rubber': dict(col=(.028, .027, .026), rough=.86, var=.2, dust=.75, hz=1.2, bump=.05),
 'dark': dict(col=(.008, .008, .008), rough=.9, var=.1, dust=.15),
 'inner': dict(col=(.06, .053, .043), rough=.85, var=.2, dust=.3),
 'liner': dict(col=(.23, .19, .135), rough=.95, var=.18, dust=.1, bump=.12, bs=260),
 'mat': dict(col=(.03, .028, .026), rough=.92, var=.3, dust=.75, hz=2.5, bump=.2, bs=160),
 'leather': dict(col=(.045, .026, .017), rough=.5, var=.35, vs=9, edge=(.16, .10, .06), dust=.2, kind='pleat', bump=.10, bs=140),
 'leather_tan': dict(col=(.19, .092, .04), rough=.55, var=.35, vs=8, edge=(.30, .19, .10), dust=.2, kind='pleat', bump=.10, bs=140),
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
 'oak': dict(kind='wood', col=(.30, .17, .075), rough=.62, grain='z', dust=.3, bump=.2, var=.3),
 'oak_y': dict(kind='wood', col=(.30, .17, .075), rough=.62, grain='y', dust=.3, bump=.2, var=.3),
 'core': dict(kind='core', col=(.055, .05, .045), rough=.6, metal=.5, dust=.35),
 'tread': dict(kind='tread', col=(.028, .027, .026), rough=.88, var=.2, dust=.8, hz=1.2),
 'hay': dict(kind='wood', col=(.55, .40, .15), rough=.95, grain='x', dust=.1, bump=1., var=.6),
 'white': dict(col=(.72, .69, .60), rough=.4, var=.08, edge=(.3, .22, .15), dust=.45, rust=.08),
 'cloth': dict(col=(.30, .27, .22), rough=.95, var=.15, dust=.1, bump=.15, bs=200),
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
    k = {**B, **SPEC[name]}; m = bpy.data.materials.new('st_' + name)
    if not m.node_tree: m.use_nodes = True
    g = G(m); b = principled(m); g.co = g.n('ShaderNodeTexCoord').outputs['Object']
    sx = g.n('ShaderNodeSeparateXYZ'); g.put(sx.inputs[0], g.co); X, Y, Z = sx.outputs
    geo = g.n('ShaderNodeNewGeometry'); sn = g.n('ShaderNodeSeparateXYZ'); g.put(sn.inputs[0], geo.outputs['Normal']); up = sn.outputs[2]
    c, r, me, h = k['col'], k['rough'], k['metal'], None
    big = g.noise(k['vs']); fine = g.noise(38., 4)
    kind = k['kind']
    if kind == 'wood':
        st = {'x': (1.2, 22, 22), 'y': (22, 1.2, 22), 'z': (22, 22, 1.2)}[k['grain']]; gr = g.noise(2.2, 7, stretch=st); f2 = g.noise(7., 3, stretch=st)
        c = g.mix(g.ramp(gr, .3, .68), tuple(q * .42 for q in c), tuple(min(1, q * 1.45) for q in c)); c = g.mix(g.math('MULTIPLY', g.ramp(f2, .60, .72), .55), c, tuple(q * .22 for q in k['col'])); h = g.math('SUBTRACT', gr, g.math('MULTIPLY', g.ramp(f2, .60, .72), .5))
        r = g.math('ADD', r, g.math('MULTIPLY', g.math('SUBTRACT', gr, .5), .15), True)
    elif kind == 'core':
        w = g.math('MULTIPLY', g.math('SINE', g.math('MULTIPLY', X, 560.)), 1.); q = g.math('SINE', g.math('MULTIPLY', Z, 700.)); cell = g.ramp(g.math('MAXIMUM', w, q), -.1, .7)
        c = g.mix(cell, (.004, .004, .004), k['col']); h = cell
    elif kind == 'tread':
        hx, hy, hz = k['hub']; w, n = k['w'], k['n']; dy = g.math('SUBTRACT', Y, hy); dz = g.math('SUBTRACT', Z, hz); an = g.math('ARCTAN2', dy, dz); ax = g.math('ABSOLUTE', g.math('SUBTRACT', X, hx))
        ph = g.math('ADD', g.math('MULTIPLY', an, float(n)), g.math('MULTIPLY', ax, 34. / w * .6)); bl = g.ramp(g.math('SINE', ph), -.25, .1); rib = g.ramp(g.math('SINE', g.math('MULTIPLY', ax, 6.283 * 2.6 / w)), -.85, -.5)
        rad = g.math('SQRT', g.math('ADD', g.math('MULTIPLY', dy, dy), g.math('MULTIPLY', dz, dz))); on = g.ramp(rad, k['r'] - .030, k['r'] - .012); h = g.math('MULTIPLY', g.math('MULTIPLY', bl, rib), on); c = g.mix(g.math('MULTIPLY', on, g.math('SUBTRACT', 1., h)), c, (.012, .011, .010))
    elif kind == 'pleat': h = g.math('POWER', g.math('ABSOLUTE', g.math('SINE', g.math('MULTIPLY', X, 3.1416 / .075))), .45); c = g.mix(g.math('MULTIPLY', g.ramp(h, .55, 0), .6), c, tuple(q * .3 for q in k['col']))
    elif kind == 'canvas': h = g.math('MULTIPLY', g.noise(3.2, 4), 3.); c = g.mix(g.ramp(g.noise(1.7, 6), .5, .72), c, tuple(q * .62 for q in k['col']))
    c = g.mix(1., c, g.mix(big, (1 - k['var'] * 1.6,) * 3, (1 + k['var'] * 1.6,) * 3), 'MULTIPLY'); r = g.math('ADD', r, g.math('MULTIPLY', g.math('SUBTRACT', fine, .5), .22), True)
    if k['rust']:
        rm = g.math('MULTIPLY', g.ramp(g.noise(6.5, 8), .62 - k['rust'] * .22, .74 - k['rust'] * .15), min(1, k['rust'] * 2.4)); c = g.mix(rm, c, (.15, .062, .028)); r = g.fmix(rm, r, .88); me = g.fmix(rm, me, .1)
    if k['edge']:
        bv = g.n('ShaderNodeBevel', samples=6); bv.inputs[0].default_value = .012; dt = g.n('ShaderNodeVectorMath', operation='DOT_PRODUCT'); g.put(dt.inputs[0], bv.outputs[0]); g.put(dt.inputs[1], geo.outputs['Normal'])
        e = g.math('MULTIPLY', g.ramp(g.math('SUBTRACT', 1., dt.outputs['Value']), .015, .09), g.ramp(g.noise(11., 6), .47, .60)); e = g.math('MULTIPLY', e, k['ea']); c = g.mix(e, c, k['edge']); r = g.fmix(e, r, .7)
        ch = g.math('MULTIPLY', g.ramp(g.noise(27., 3), .715, .74), k['ea']); c = g.mix(ch, c, k['edge']); r = g.fmix(ch, r, .75)
    # road dust: thick low down, on ledges, and in streaks
    dn = g.noise(3.1, 6); st = g.noise(5., 5, stretch=(6, 6, .5)); low = g.ramp(Z, k['hz'], .15)
    d = g.math('ADD', g.math('MULTIPLY', low, g.ramp(dn, .22, .68)), g.math('MULTIPLY', g.ramp(up, .35, .95), g.math('MULTIPLY', g.ramp(dn, .40, .75), .45))); d = g.math('ADD', d, g.math('MULTIPLY', g.math('MULTIPLY', g.ramp(st, .52, .75), low), .3)); d = g.math('MULTIPLY', d, k['dust'], True)
    if kind == 'paint': c = g.mix(g.math('MULTIPLY', d, .8), c, (1., .87, .68))
    else: c = g.mix(d, c, DUST)
    r = g.fmix(d, r, .93); me = g.fmix(d, me, 0.)
    if k['bump']:
        hh = g.noise(k['bs'], 3); h = g.math('ADD', g.math('MULTIPLY', h, 1.), g.math('MULTIPLY', hh, .35)) if h is not None else hh
    if h is not None:
        bp = g.n('ShaderNodeBump'); bp.inputs['Strength'].default_value = {'tread': 1., 'core': .8, 'pleat': .8}.get(kind, min(1, k['bump'] * 2.2)); bp.inputs['Distance'].default_value = {'tread': .012, 'core': .004, 'pleat': .012, 'canvas': .012, 'wood': .004}.get(kind, .003); g.put(bp.inputs['Height'], h); g.put(b.inputs['Normal'], bp.outputs[0])
    show = g.mix(1., c, PAINT[0], 'MULTIPLY') if kind == 'paint' else c
    g.put(b.inputs['Base Color'], show); g.put(b.inputs['Roughness'], r); g.put(b.inputs['Metallic'], me)
    cm = g.n('ShaderNodeCombineColor'); g.put(cm.inputs[1], r); g.put(cm.inputs[2], me); cm.inputs[0].default_value = 1
    OUT[m.name] = (c, cm.outputs[0], b.outputs[0]); m.use_backface_culling = True; return m

def bake_mode(mode):
    """mode: 'color' | 'orm' | None (normal shading)."""
    for n, (c, o, sh) in OUT.items():
        t = bpy.data.materials[n].node_tree; out = next(x for x in t.nodes if x.type == 'OUTPUT_MATERIAL'); em = next((x for x in t.nodes if x.type == 'EMISSION'), None) or t.nodes.new('ShaderNodeEmission')
        if mode is None: t.links.new(sh, out.inputs[0])
        else: t.links.new(c if mode == 'color' else o, em.inputs[0]); t.links.new(em.outputs[0], out.inputs[0])

def flat(name):
    """Materials that stay as they are in the game (not part of the atlas)."""
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name)
    if not m.node_tree: m.use_nodes = True
    b = principled(m); i = b.inputs
    def s(c, r, me=0): i['Base Color'].default_value = (*c, 1); i['Roughness'].default_value = r; i['Metallic'].default_value = me
    if name == 'glass': s((.10, .125, .12), .06); i['Alpha'].default_value = .30; m.use_backface_culling = False; m.surface_render_method = 'BLENDED'
    elif name == 'light_head': s((.78, .77, .70), .12, .25); i['Emission Color'].default_value = (1, .86, .6, 1); i['Emission Strength'].default_value = 0; m.use_backface_culling = True
    elif name == 'light_tail': s((.42, .012, .008), .18); m.use_backface_culling = True
    elif name == 'siren_light': s((.55, .02, .012), .15); m.use_backface_culling = True
    else:
        g = G(m); im = bpy.data.images.load(os.path.join(os.path.dirname(__file__), '..', '..', '.tmp', 'bake', 'trucks', name.replace(':', '_') + '.png')); im.name = name.replace(':', '_'); t = g.n('ShaderNodeTexImage'); t.image = im; g.put(i['Base Color'], t.outputs[0]); s2 = .55; i['Roughness'].default_value = s2
        if name.startswith('decal'): x = g.math('GREATER_THAN', t.outputs[1], .45); g.put(i['Alpha'], x)
        m.use_backface_culling = True
    return m
