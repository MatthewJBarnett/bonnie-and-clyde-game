"""Procedural materials for props. Each returns a node material with sockets (color, rough, metal, height) that plib bakes to textures."""
import bpy
IMG = {}
class G:
    """Tiny node-expression helper."""
    def __init__(s, nt): s.nt = nt; s.l = nt.links
    def n(s, t, **k):
        x = s.nt.nodes.new(t)
        for a, b in k.items(): setattr(x, a, b)
        return x
    def put(s, sock, v):
        if v is None: return
        if isinstance(v, bpy.types.NodeSocket): s.l.new(v, sock)
        elif isinstance(v, (tuple, list)) and sock.type == 'RGBA': sock.default_value = (*v[:3], 1)
        else: sock.default_value = v
    def m(s, op, a, b=None, c=None, clamp=False):
        x = s.n('ShaderNodeMath', operation=op, use_clamp=clamp)
        for i, v in enumerate((a, b, c)): s.put(x.inputs[i], v)
        return x.outputs[0]
    def add(s, *a):
        r = a[0]
        for b in a[1:]: r = s.m('ADD', r, b)
        return r
    def mul(s, *a):
        r = a[0]
        for b in a[1:]: r = s.m('MULTIPLY', r, b)
        return r
    def sat(s, a): return s.m('ADD', a, 0., clamp=True)
    def inv(s, a): return s.m('SUBTRACT', 1., a, clamp=True)
    def step(s, x, lo, hi, a=0., b=1.):
        n = s.n('ShaderNodeMapRange', interpolation_type='SMOOTHSTEP')
        for i, v in enumerate((x, lo, hi, a, b)): s.put(n.inputs[i], v)
        return n.outputs[0]
    def mix(s, f, a, b):
        n = s.n('ShaderNodeMix', data_type='RGBA', clamp_factor=True); I = {i.identifier: i for i in n.inputs}
        s.put(I['Factor_Float'], f); s.put(I['A_Color'], a); s.put(I['B_Color'], b)
        return next(o for o in n.outputs if o.identifier == 'Result_Color')
    def lerp(s, f, a, b): return s.step2(f, a, b)
    def step2(s, f, a, b):
        n = s.n('ShaderNodeMapRange')
        for i, v in enumerate((f, 0., 1., a, b)): s.put(n.inputs[i], v)
        return n.outputs[0]
    def scale(s, v, sc):
        n = s.n('ShaderNodeVectorMath', operation='MULTIPLY'); s.put(n.inputs[0], v); n.inputs[1].default_value = sc if isinstance(sc, tuple) else (sc,) * 3
        return n.outputs[0]
    def noise(s, v, sc=1., d=4., r=.55, dist=0.):
        n = s.n('ShaderNodeTexNoise'); s.put(n.inputs['Vector'], s.scale(v, sc)); n.inputs['Scale'].default_value = 1; n.inputs['Detail'].default_value = d
        n.inputs['Roughness'].default_value = r; n.inputs['Distortion'].default_value = dist; return n.outputs[0]
    def voro(s, v, sc, feat='F1', out='Distance'):
        n = s.n('ShaderNodeTexVoronoi', feature=feat); s.put(n.inputs['Vector'], s.scale(v, sc)); n.inputs['Scale'].default_value = 1; return n.outputs[out]
    def attr(s, name, out='Vector'): return s.n('ShaderNodeAttribute', attribute_name=name).outputs[out]
    def hsv(s, c, v, sat=1.):
        n = s.n('ShaderNodeHueSaturation'); s.put(n.inputs['Color'], c); s.put(n.inputs['Value'], v); s.put(n.inputs['Saturation'], sat); return n.outputs[0]
    def sep(s, v): n = s.n('ShaderNodeSeparateXYZ'); s.put(n.inputs[0], v); return n.outputs

RUST = ((.055, .022, .012), (.20, .075, .028)); DUST = (.30, .225, .15); GREY = (.27, .25, .225)

def _wood(g, c, p, k):
    base = p.get('color', (.30, .19, .10)); grey = p.get('grey', .6)
    ring = g.noise(c, (.7, 9, 9), 2); y = g.sep(c)
    band = g.m('SINE', g.add(g.mul(y[1], 170.), g.mul(ring, 26.), g.mul(y[2], 60.))); band = g.step2(band, .5, 1.); band = g.sat(g.mul(g.add(band, 0.), .5))
    g1 = g.noise(c, (2.2, 34, 34), 5, .6); g2 = g.noise(c, (7, 210, 210), 3, .6)
    g3 = g.noise(c, (3.5, 95, 95), 4, .7); f = g.sat(g.add(g.mul(g1, .55), g.mul(g3, .55), g.mul(g2, .3), g.mul(band, .22), -.32)); f = g.step(f, .22, .74)
    col = g.mix(f, tuple(x * .38 for x in base), tuple(min(1, x * 1.45) for x in base))
    gg = g.mix(f, tuple(x * .42 for x in GREY), tuple(x * 1.55 for x in GREY))
    gm = g.sat(g.add(g.mul(g.step(g.noise(c, (.9, 5, 5), 3), .3, .7), .7), grey * 1.5 - .6))
    col = g.mix(g.mul(gm, 1. if grey > 0 else 0.), col, gg)
    kn = g.voro(c, (1.7, 5.5, 5.5)); knot = g.inv(g.step(kn, .06, .17)); col = g.mix(g.mul(knot, .75), col, (.035, .02, .012))
    st = g.mul(g.step(g.noise(c, (.7, 16, 16), 5, .65), .52, .72), .62); col = g.mix(st, col, tuple(x * .22 for x in base))
    pore = g.mul(g.step(g.noise(c, (9, 420, 420), 2, .5), .58, .72), .5); col = g.mix(pore, col, tuple(x * .18 for x in base)); so = g.step(g.noise(k['wp'], 4.5, 6, .65), .48, .74); col = g.mix(g.mul(so, .5 * p.get('soil', 1.)), col, (.045, .032, .021))
    col = g.mix(g.mul(k['edge'], .3), col, tuple(min(1, x * 1.5) for x in base)); cr = g.m('ABSOLUTE', g.m('SUBTRACT', g.noise(c, (.8, 24, 24), 2, .4), .5)); crack = g.mul(g.inv(g.step(cr, .004, .02)), g.step(g.noise(c, (1.3, 7, 7), 1), .47, .6))
    col = g.mix(g.mul(crack, .9 * p.get('crack', 1.)), col, (.018, .012, .008))
    col = g.hsv(col, g.step2(k['rnd'], .72, 1.25), .95)
    h = g.add(g.mul(f, .6), g.mul(pore, -.3), g.mul(crack, -1.2 * p.get('crack', 1.)), g.mul(knot, .15)); rough = g.step2(f, .93, .74)
    if p.get('soot'): s = g.sat(g.mul(g.step(g.noise(c, 9., 4), .3, .6), p['soot'])); col = g.mix(s, col, (.012, .011, .01))
    if p.get('paint'):
        wear = p.get('wear', .4); q = g.add(g.mul(g.noise(c, (3, 26, 26), 5, .65), .62), g.mul(g.noise(c, 7., 4), .38), g.mul(k['edge'], -.30), g.mul(crack, -.3))
        t = .28 + wear * .36; pm = g.step(q, t - .012, t + .012); pc = p['paint']
        pcol = g.mix(g.noise(c, 5., 4), tuple(x * .72 for x in pc), tuple(min(1, x * 1.12) for x in pc)); pcol = g.mix(g.mul(g.step(cr, .0, .05, .35, 0.), 1.), pcol, tuple(x * .25 for x in pc))
        if k.get('decal'): pcol = g.mix(k['da'], pcol, k['decal'])
        col = g.mix(pm, col, pcol); h = g.add(g.mul(h, g.step2(pm, 1., .35)), g.mul(pm, .35)); rough = g.step2(pm, rough, .62)
    elif k.get('decal'): col = g.mix(g.mul(k['da'], g.step(g.add(f, g.mul(crack, -.5)), .18, .5, .25, .93)), col, k['decal'])
    return col, rough, 0., h, .0022

def _rust(g, c):
    a = g.noise(c, 18., 6, .65); b = g.noise(c, 85., 4, .6); return g.mix(g.step(g.add(g.mul(a, .6), g.mul(b, .4)), .35, .68), *RUST), b

def _paint(g, c, p, k):
    pc = p.get('color', (.3, .03, .02)); wear = p.get('wear', .35); w = k['wp']
    n1 = g.noise(c, 5., 5); n2 = g.noise(c, 46., 5, .62); n3 = g.noise(w, (24, 24, 1.6), 4)
    col = g.mix(n1, tuple(x * .78 for x in pc), tuple(min(1, x * 1.16) for x in pc)); col = g.mix(g.mul(k['up'], .16), col, tuple(min(1, x * 1.3 + .1) for x in pc))
    if k.get('decal'): col = g.mix(k['da'], col, k['decal'])
    streak = g.mul(g.step(n3, .53, .76), .55 * min(1, wear * 1.6)); col = g.mix(streak, col, (.13, .055, .025))
    q = g.add(g.mul(n2, .62), g.mul(n1, .38), g.mul(k['edge'], .30), g.mul(k['cav'], .05)); t = .80 - wear * .34
    rm = g.step(q, t, t + .02); ring = g.step(q, t - .035, t); rust, b = _rust(g, c)
    col = g.mix(g.mul(ring, .55), col, tuple(x * .45 for x in pc)); col = g.mix(rm, col, rust)
    rough = g.step2(rm, g.add(p.get('rough', .42), g.mul(n1, .16), g.mul(streak, .2)), .92)
    return col, rough, g.mul(rm, .15), g.add(g.mul(rm, -.55), g.mul(rm, g.mul(b, .55)), g.mul(n1, .05)), .0016

def _metal(g, c, p, k):
    mc = p.get('color', (.42, .41, .40)); tarn = p.get('tarnish', .4); n1 = g.noise(c, 7., 5); n2 = g.noise(c, 60., 4)
    if p.get('spangle'): v = g.voro(c, 55., out='Color'); n1 = g.sat(g.add(g.mul(n1, .5), g.mul(g.sep(v)[0], .45)))
    col = g.mix(n1, tuple(x * .62 for x in mc), tuple(min(1, x * 1.2) for x in mc)); rust, b = _rust(g, c); tc = p.get('tcolor')
    n3 = g.noise(k['wp'], (20, 20, 1.8), 4); q = g.add(g.mul(n2, .3), g.mul(n1, .25), g.mul(n3, .3), g.mul(k['cav'], .32), .02); t = .82 - tarn * .5
    rm = g.step(q, t - .05, t + .09); col = g.mix(rm, col, g.mix(b, tuple(x * .5 for x in tc), tc) if tc else rust); col = g.mix(g.mul(k['edge'], .35), col, tuple(min(1, x * 1.35) for x in mc))
    if k.get('decal'): col = g.mix(g.mul(k['da'], g.inv(g.mul(rm, .8))), col, k['decal'])
    r0 = p.get('rough', .38); met = g.step2(rm, p.get('metal', 1.), .1)
    return col, g.step2(rm, g.add(r0, g.mul(n2, .2)), .9), met, g.add(g.mul(n2, p.get('bump', .15)), g.mul(rm, g.mul(b, .5))), .0015

def _cloth(g, c, p, k):
    cc = p.get('color', (.42, .36, .25)); n1 = g.noise(c, 2.6, 6, .6); fine = p.get('weave', 420.); y = g.sep(c)
    wv = g.mul(g.m('SINE', g.mul(y[0], fine)), g.m('SINE', g.mul(y[1], fine))); wv = g.step2(wv, .2, .8); n2 = g.noise(c, fine * .35, 3, .7)
    col = g.mix(g.sat(g.add(g.mul(n1, .8), g.mul(n2, .5), -.15)), tuple(x * .6 for x in cc), tuple(min(1, x * 1.2) for x in cc)); col = g.hsv(col, g.step2(k['rnd'], .82, 1.15))
    stain = g.mul(g.step(g.noise(c, 3.3, 5, .6, .6), .54, .66), p.get('stain', .5)); col = g.mix(stain, col, tuple(x * .42 for x in (cc[0], cc[1] * .9, cc[2] * .75)))
    if k.get('decal'): col = g.mix(g.mul(k['da'], g.step(n2, .28, .5, .35, .92)), col, k['decal'])
    if p.get('hole'): col = g.mix(g.step(n1, .70, .73), col, (.02, .016, .012))
    return col, .93, 0., g.add(g.mul(wv, .35), g.mul(n2, .5), g.mul(g.noise(c, 11., 4, .5, .8), p.get('fold', 1.5))), p.get('depth', .002)

def _stone(g, c, p, k):
    sc = p.get('color', (.36, .34, .31)); n1 = g.noise(c, 3.5, 7, .62); n2 = g.noise(c, 75., 4, .7); v = g.voro(c, 120.)
    col = g.mix(g.sat(g.add(g.mul(n1, .75), g.mul(n2, .5), -.12)), tuple(x * .5 for x in sc), tuple(min(1, x * 1.35) for x in sc)); col = g.hsv(col, g.step2(k['rnd'], .78, 1.18))
    if p.get('lichen'):
        l = g.mul(g.step(g.noise(c, 13., 5, .65), .56, .62), p['lichen']); col = g.mix(l, col, (.23, .25, .12)); l2 = g.mul(g.step(g.noise(k['wp'], 9., 5, .7), .62, .66), p['lichen']); col = g.mix(l2, col, (.40, .27, .08))
    st = g.mul(g.step(g.noise(k['wp'], (13, 13, .9), 4), .5, .75), .55 * p.get('streak', 1.)); col = g.mix(st, col, tuple(x * .22 for x in sc))
    if k.get('decal'): col = g.mix(g.mul(k['da'], .85), col, k['decal'])
    if p.get('soot'): col = g.mix(g.sat(g.mul(g.step(g.noise(c, 8., 4), .25, .6), p['soot'])), col, (.012, .011, .01))
    h = g.add(g.mul(n1, 1.6), g.mul(n2, .4), g.mul(v, .2))
    return col, p.get('rough', .92), 0., h, p.get('depth', .004)

def _plain(g, c, p, k):
    pc = p['color']; n = g.noise(c, p.get('scale', 14.), 5, .6); col = g.mix(n, tuple(x * p.get('lo', .7) for x in pc), tuple(min(1, x * 1.2) for x in pc))
    if p.get('color2'): col = g.mix(g.step(g.noise(c, p.get('scale2', 6.), 5), .45, .6), col, p['color2'])
    col = g.hsv(col, g.step2(k['rnd'], .85, 1.12))
    if k.get('decal'): col = g.mix(k['da'], col, k['decal'])
    return col, g.add(p.get('rough', .6), g.mul(n, .1)), p.get('metal', 0.), n, p.get('depth', .0008)

KIND = dict(wood=_wood, paint=_paint, metal=_metal, cloth=_cloth, stone=_stone, plain=_plain)

def make(kind, p):
    m = bpy.data.materials.new(kind); m['kind'] = kind
    if not m.node_tree: m.use_nodes = True
    nt = m.node_tree; nt.nodes.clear(); g = G(nt); c = g.attr('tc'); wp = g.attr('op'); k = dict(wp=wp, rnd=g.attr('rnd', 'Fac'))
    geo = g.n('ShaderNodeNewGeometry'); bev = g.n('ShaderNodeBevel', samples=4); bev.inputs['Radius'].default_value = p.get('bevel', .005)
    d = g.n('ShaderNodeVectorMath', operation='DOT_PRODUCT'); g.put(d.inputs[0], bev.outputs[0]); g.put(d.inputs[1], geo.outputs['Normal']); k['edge'] = g.step(g.m('SUBTRACT', 1., d.outputs['Value']), .015, .28)
    ao = g.n('ShaderNodeAmbientOcclusion', samples=5); ao.inputs['Distance'].default_value = .09; k['cav'] = g.step(g.inv(ao.outputs['AO']), .25, .85)
    ao2 = g.n('ShaderNodeAmbientOcclusion', samples=5); ao2.inputs['Distance'].default_value = .6; nz = g.sep(geo.outputs['Normal'])[2]; k['up'] = g.step(nz, .45, .95)
    if p.get('img'):
        t = g.n('ShaderNodeTexImage', image=p['img'], extension='CLIP'); uv = g.n('ShaderNodeUVMap', uv_map='src'); g.put(t.inputs[0], uv.outputs[0]); k['decal'] = t.outputs[0]; k['da'] = t.outputs[1]
    col, rough, metal, h, depth = KIND[kind](g, c, p, k)
    z = g.sep(wp)[2]; nd = g.noise(wp, 7., 5); du = p.get('dust', .6); fine = g.noise(wp, 60., 3)
    low = g.mul(g.inv(g.step(g.add(z, g.mul(nd, .22)), .06, p.get('mud', .42))), .75)
    f = g.sat(g.mul(g.add(low, g.mul(k['cav'], .5), g.mul(k['up'], g.step(nd, .35, .7), .5)), du, g.step2(fine, .6, 1.3)))
    col = g.mix(f, col, p.get('dustc', DUST)); rough = g.step2(f, rough, .95); metal = g.mul(metal, g.inv(f)) if metal != 0. else 0.
    aof = g.step2(ao2.outputs['AO'], .25, 1.); col = g.mix(g.mul(g.inv(ao.outputs['AO']), .55), col, (.015, .011, .008))
    orm = g.n('ShaderNodeCombineColor'); g.put(orm.inputs[0], aof); g.put(orm.inputs[1], rough); g.put(orm.inputs[2], metal)
    bump = g.n('ShaderNodeBump'); bump.inputs['Strength'].default_value = 1.; bump.inputs['Distance'].default_value = depth; g.put(bump.inputs['Height'], h); g.put(bump.inputs['Normal'], bev.outputs[0])
    em = g.n('ShaderNodeEmission'); df = g.n('ShaderNodeBsdfDiffuse'); g.put(df.inputs['Normal'], bump.outputs[0]); out = g.n('ShaderNodeOutputMaterial')
    def mode(x):
        for l in list(em.inputs[0].links) + list(out.inputs[0].links): nt.links.remove(l)
        if x == 'N': nt.links.new(df.outputs[0], out.inputs[0])
        else: nt.links.new(col if x == 'C' else orm.outputs[0], em.inputs[0]); nt.links.new(em.outputs[0], out.inputs[0])
    return m, mode
