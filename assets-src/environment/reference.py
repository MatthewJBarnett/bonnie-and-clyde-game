"""Lighting targets for BCEnvironment, rendered in Cycles with physical units.
    tools/blender.sh assets-src/environment/reference.py noon golden night dust [--fast]
One Blender watt is 179 lumens here, so 179 * radiance is cd/m2 and the exposure is a real EV100.
Writes docs/unreal/reference/<name>.jpg and measured values to values.json. The street is a stand-in: judge the light, not the models."""
import bpy, bmesh, json, math, os, random, sys
import numpy as np
from mathutils import Vector as V
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'docs', 'unreal', 'reference'); TEX = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'buildings', 'textures')
TMP = os.path.join(ROOT, '.tmp', 'envref'); os.makedirs(OUT, exist_ok=True); os.makedirs(TMP, exist_ok=True)
LM = 179.; FAST = '--fast' in sys.argv; R = random.Random(4); rad = math.radians
# sun altitude, sun azimuth from the view direction (positive = right), EV100, aerosol
SHOTS = {'noon': (62, 118, 15, 1.2), 'golden': (7, 28, 11.6, 1.8), 'night': (-20, 0, 3.6, 1.), 'dust': (38, 150, 13, 3.)}

def link(o): bpy.context.scene.collection.objects.link(o); return o
def nodes(m): return m.node_tree.nodes, m.node_tree.links
def tex_mat(name, tile, tint=(1, 1, 1), wet=False, rough=1.):
    key = f'{name}{tile}{tint}{wet}'
    if key in bpy.data.materials: return bpy.data.materials[key]
    m = bpy.data.materials.new(key); m.use_nodes = True; N, L = nodes(m); b = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
    co = N.new('ShaderNodeTexCoord'); mp = N.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value = (1 / tile,) * 3; L.new(co.outputs['Object'], mp.inputs[0])
    def img(sfx, data):
        f = next((os.path.join(TEX, f'T_{name}_{sfx}.{e}') for e in ('jpg', 'png') if os.path.exists(os.path.join(TEX, f'T_{name}_{sfx}.{e}'))), None)
        t = N.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(f, check_existing=True); t.projection = 'BOX'; t.projection_blend = .1; L.new(mp.outputs[0], t.inputs[0])
        if data: t.image.colorspace_settings.name = 'Non-Color'
        return t.outputs[0]
    mul = N.new('ShaderNodeMix'); mul.data_type = 'RGBA'; mul.blend_type = 'MULTIPLY'; mul.inputs[0].default_value = 1; L.new(img('BC', False), mul.inputs[6]); mul.inputs[7].default_value = (*tint, 1)
    sep = N.new('ShaderNodeSeparateColor'); L.new(img('ORM', True), sep.inputs[0]); nm = N.new('ShaderNodeBump'); nm.inputs['Strength'].default_value = .35; nm.inputs['Distance'].default_value = .01
    bw = N.new('ShaderNodeRGBToBW'); L.new(mul.outputs[2], bw.inputs[0]); L.new(bw.outputs[0], nm.inputs['Height']); col, ro = mul.outputs[2], sep.outputs[1]
    if wet:  # water fills the low places: darker, smooth, flat
        nz = N.new('ShaderNodeTexNoise'); nz.inputs['Scale'].default_value = .45; nz.inputs['Detail'].default_value = 5; L.new(co.outputs['Object'], nz.inputs['Vector'])
        rm = N.new('ShaderNodeMapRange'); rm.interpolation_type = 'SMOOTHSTEP'; rm.inputs[1].default_value = .51; rm.inputs[2].default_value = .59; L.new(nz.outputs[0], rm.inputs[0])
        d = N.new('ShaderNodeMix'); d.data_type = 'RGBA'; d.blend_type = 'MULTIPLY'; d.inputs[0].default_value = 1; L.new(col, d.inputs[6]); d.inputs[7].default_value = (.42, .42, .44, 1); col = d.outputs[2]
        r = N.new('ShaderNodeMix'); L.new(rm.outputs[0], r.inputs[0]); r.inputs[2].default_value = .22; r.inputs[3].default_value = .03; ro = r.outputs[0]
        s = N.new('ShaderNodeMath'); s.operation = 'MULTIPLY_ADD'; L.new(rm.outputs[0], s.inputs[0]); s.inputs[1].default_value = -.33; s.inputs[2].default_value = .35; L.new(s.outputs[0], nm.inputs['Strength'])
    L.new(col, b.inputs['Base Color']); L.new(ro, b.inputs['Roughness']); L.new(nm.outputs[0], b.inputs['Normal']); return m
def flat(name, c, rough=.6, metal=0, emit=0, trans=0, coat=0):
    if name in bpy.data.materials: return bpy.data.materials[name]
    m = bpy.data.materials.new(name); m.use_nodes = True; b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value = (*c, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal; b.inputs['Coat Weight'].default_value = coat
    b.inputs['Transmission Weight'].default_value = trans
    if emit: b.inputs['Emission Color'].default_value = (*c, 1); b.inputs['Emission Strength'].default_value = emit / LM / (.2126 * c[0] + .7152 * c[1] + .0722 * c[2])
    return m
def box(x0, x1, y0, y1, z0, z1, m, bev=.012):
    me = bpy.data.meshes.new('b'); p = [(x, y, z) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
    me.from_pydata(p, [], [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)]); me.materials.append(m); o = link(bpy.data.objects.new('b', me))
    if bev: b = o.modifiers.new('v', 'BEVEL'); b.width = bev; b.segments = 2
    return o
def tube(pts, r, m, res=4):
    c = bpy.data.curves.new('t', 'CURVE'); c.dimensions = '3D'; c.bevel_depth = r; c.bevel_resolution = res; s = c.splines.new('POLY'); s.points.add(len(pts) - 1)
    for q, p in zip(s.points, pts): q.co = (*p, 1)
    c.use_fill_caps = True; o = link(bpy.data.objects.new('t', c)); c.materials.append(m); return o
def ball(c, r, m, seg=48):
    bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=seg // 2, radius=r); me = bpy.data.meshes.new('s'); bm.to_mesh(me); bm.free(); me.shade_smooth(); me.materials.append(m)
    o = link(bpy.data.objects.new('s', me)); o.location = c; return o
def lamp(kind, loc, lumens, c, size=.05, **k):
    d = bpy.data.lights.new('l', kind); d.energy = lumens / LM; lum = .2126 * c[0] + .7152 * c[1] + .0722 * c[2]; d.color = [v / lum for v in c]
    if kind == 'AREA': d.shape = 'RECTANGLE'; d.size, d.size_y = size
    else: d.shadow_soft_size = size
    for a, b in k.items(): setattr(d, a, b)
    o = link(bpy.data.objects.new('l', d)); o.location = loc; return o
TUNG = (1., .62, .28)  # 2700 K incandescent in linear sRGB, scaled to its red

def store(side, y, w, floors, style, night):
    """One brick front. side -1 is the left of the street. Its face stands at x = side * 9.2."""
    f = 9.2; X = lambda d: side * (f + d)
    bx = lambda d0, d1, y0, y1, z0, z1, m, b=.012: box(min(X(d0), X(d1)), max(X(d0), X(d1)), y0, y1, z0, z1, m, b)
    tint, trimc = style; wall = tex_mat('brick', 1.6, tint); stone = tex_mat('limestone', 1.6); paint = tex_mat('paintwood', 1.2, trimc); glass = flat('glass', (.9, .95, .95), .02, 0, 0, 1.)
    dark = flat('room', (.10, .085, .07), .9); H = 4.4 + 3.6 * (floors - 1); y1 = y + w; lit = night and R.random() < .75
    bx(6, 14, y, y1, 0, H, dark, 0)
    for a in (y, y1 - .3): bx(.4, 14, a, a + .3, 0, H + .9, wall, 0)
    bx(.3, 14, y, y1, H - .2, H, tex_mat('tar', 2), 0)
    # shop front: piers, bulkhead, plate glass with the door set back in the middle, transom, sign board
    for a, b in ((y, y + .55), (y1 - .55, y1)): bx(0, .5, a, b, 0, 4.4, wall)
    c = (y + y1) / 2
    for a, b in ((y + .55, c - .9), (c + .9, y1 - .55)):
        bx(.12, .3, a, b, .1, .62, paint); bx(.2, .215, a, b, .62, 2.75, glass, 0)
        for q in (a, b - .06): bx(.12, .28, q, q + .06, .62, 2.75, paint)
    for q in (c - .9, c + .84): bx(.12, .3, q, q + .06, .1, 3.35, paint); bx(.2, 1.3, q, q + .015, .62, 2.75, glass, 0)
    bx(1.3, 1.35, c - .5, c + .5, .9, 2.2, glass, 0); bx(1.28, 1.38, c - .5, c + .5, .1, .9, paint); bx(.12, .28, y + .55, y1 - .55, 2.75, 2.85, paint); bx(.2, .215, y + .55, y1 - .55, 2.85, 3.4, glass, 0)
    for k in range(1, int(w * 1.2)): bx(.17, .24, y + .55 + k / 1.2, y + .58 + k / 1.2, 2.85, 3.4, paint, 0)
    bx(.05, .3, y + .55, y1 - .55, 3.4, 4.15, paint); bx(-.12, .3, y, y1, 4.15, 4.4, stone)
    bx(.3, 6, y + .5, y1 - .5, .02, .06, tex_mat('oakfloor', 1.5), 0); bx(.3, 6, y + .5, y1 - .5, 3.5, 3.6, flat('ceil', (.55, .5, .42), .9), 0)
    for q in range(4): bx(1.9 + R.random(), 3.2 + R.random(), y + .8 + q * w / 5, y + 1.6 + q * w / 5, .06, .9 + R.random() * 1.1, tex_mat('rawwood', 1, (.6, .4, .3)))
    if lit:
        for q in (.3, .7): lamp('POINT', (X(2.4), y + w * q, 3.1), 2100, TUNG, .08); ball((X(2.4), y + w * q, 3.1), .1, flat('globe', TUNG, .4, 0, 9000))
    # upper windows sit 12 cm back in the wall
    n = max(2, round(w / 2.6))
    for fl in range(1, floors):
        z = 4.4 + (fl - 1) * 3.6; ys = [y + w * (i + .5) / n for i in range(n)]; e = [y] + [v for q in ys for v in (q - .55, q + .55)] + [y1]
        for i in range(0, len(e), 2): bx(0, .4, e[i], e[i + 1], z, z + 3.6, wall, 0)
        for q in ys:
            bx(0, .4, q - .55, q + .55, z, z + .8, wall, 0); bx(0, .4, q - .55, q + .55, z + 2.85, z + 3.6, wall, 0); bx(-.05, .3, q - .65, q + .65, z + .72, z + .84, stone); bx(-.03, .2, q - .7, q + .7, z + 2.8, z + 3.05, stone)
            on = night and R.random() < .3; bx(.2, .21, q - .5, q + .5, z + .84, z + 2.8, glass, 0); bx(.14, .24, q - .55, q + .55, z + 1.78, z + 1.84, paint, 0)
            for s in (-.55, .49): bx(.12, .26, q + s, q + s + .06, z + .84, z + 2.8, paint, 0)
            drop = z + 1.6 + R.random() * .9; shade = flat('shade_lit', (.9, .62, .33), .9, 0, 90) if on else flat('shade', (.62, .55, .40), .9)
            bx(.27, .28, q - .48, q + .48, drop, z + 2.8, shade, 0); bx(.9, .92, q - 1, q + 1, z + .5, z + 3, flat('wall_lit', (.8, .55, .3), .9, 0, 25) if on else dark, 0)
    bx(0, .4, y, y1, H, H + .9, wall, 0); bx(-.28, .3, y, y1, H - .25, H, stone); bx(-.4, .2, y, y1, H, H + .12, stone); bx(-.06, .45, y, y1, H + .9, H + 1.02, stone)
    for k in range(int(w / .6)): bx(-.22, 0, y + .2 + k * .6, y + .36 + k * .6, H - .5, H - .25, stone)
    if R.random() < .6:  # canvas awning with a hanging edge
        me = bpy.data.meshes.new('aw'); a, b = y + .4, y1 - .4; me.from_pydata([(X(.02), a, 3.35), (X(.02), b, 3.35), (X(-2), b, 2.65), (X(-2), a, 2.65), (X(-2.01), b, 2.4), (X(-2.01), a, 2.4)], [], [(0, 1, 2, 3), (3, 2, 4, 5)])
        me.materials.append(tex_mat('canvas', 2, R.choice([(.9, .85, .7), (.45, .5, .4), (.7, .4, .3)]))); o = link(bpy.data.objects.new('aw', me)); s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = .004
        for q in (a, b): tube([(X(0), q, 2.5), (X(-2), q, 2.65)], .012, flat('iron', (.05, .05, .05), .5, 1))

def car(x, y, yaw, colour, lights):
    """A plain 1932 sedan, about right in size and curves, for highlights and headlamps."""
    n0 = set(bpy.data.objects); pm = flat(f'car{colour}', colour, .28, 0, 0, 0, .8); bk = flat('carblack', (.012, .012, .013), .25, 0, 0, 0, .8); ch = flat('chrome', (.8, .8, .8), .08, 1); rb = flat('rubber', (.02, .02, .02), .85); gl = flat('carglass', (.03, .035, .035), .03, 0, 0, 0, 1)
    def shell(sec, m, sub=2):  # sections (y, half width bottom, half width top, z bottom, z top)
        vs = [(s * w, yy, z) for yy, wb, wt, zb, zt in sec for s, w, z in ((-1, wb, zb), (-1, (wb + wt) / 2 + .02, (zb + zt) / 2), (-1, wt, zt), (1, wt, zt), (1, (wb + wt) / 2 + .02, (zb + zt) / 2), (1, wb, zb))]
        fs = [(i * 6 + k, i * 6 + (k + 1) % 6, i * 6 + 6 + (k + 1) % 6, i * 6 + 6 + k) for i in range(len(sec) - 1) for k in range(6)] + [tuple(range(6))[::-1], tuple(range(len(vs) - 6, len(vs)))]
        me = bpy.data.meshes.new('sh'); me.from_pydata(vs, [], fs); me.shade_smooth(); me.materials.append(m); o = link(bpy.data.objects.new('sh', me)); b = o.modifiers.new('b', 'BEVEL'); b.width = .07; b.segments = 4; b.limit_method = 'ANGLE'; b.angle_limit = rad(35); return o
    shell([(-1.5, .30, .28, .55, 1.12), (-1.2, .33, .32, .52, 1.17), (-.35, .56, .50, .5, 1.22)], pm); shell([(-.35, .62, .6, .48, 1.2), (.4, .68, .66, .48, 1.2), (1.45, .64, .62, .5, 1.2), (1.72, .55, .5, .55, 1.15)], pm)
    shell([(-.32, .59, .55, 1.17, 1.66), (.1, .64, .58, 1.17, 1.74), (1.2, .62, .56, 1.17, 1.74), (1.62, .55, .46, 1.17, 1.62)], pm)
    for s in (-1, 1):
        for a, b in ((-.18, .42), (.52, 1.12)): box(min(s * .60, s * .645), max(s * .60, s * .645), a, b, 1.23, 1.6, gl, .02)
        for w in (-1.35, 1.35):
            tube([(s * .73, w + math.cos(t) * .36, .37 + math.sin(t) * .36) for t in np.linspace(0, 2 * math.pi, 41)], .062, rb); tube([(s * .66, w, .37), (s * .78, w, .37)], .09, ch)
            for t in np.linspace(0, 2 * math.pi, 21)[:-1]: tube([(s * .74, w, .37), (s * .72, w + math.cos(t) * .31, .37 + math.sin(t) * .31)], .006, pm, 1)
            arc = [(w + math.cos(t) * .46, .40 + math.sin(t) * .47) for t in np.linspace(rad(-12), rad(178 if w < 0 else 200), 18)]; me = bpy.data.meshes.new('f'); vs = [(s * d, q[0], q[1] - e) for q in arc for d, e in ((.60, .02), (.72, 0), (.86, .05), (.87, .12))]
            me.from_pydata(vs, [], [(i * 4 + k, i * 4 + k + 1, i * 4 + k + 5, i * 4 + k + 4) for i in range(17) for k in range(3)]); me.shade_smooth(); me.materials.append(bk); o = link(bpy.data.objects.new('f', me)); q = o.modifiers.new('s', 'SOLIDIFY'); q.thickness = .012; q = o.modifiers.new('u', 'SUBSURF'); q.render_levels = 2
        box(min(s * .62, s * .84), max(s * .62, s * .84), -.95, .95, .36, .4, bk); ball((s * .42, -1.52, .92), .115, ch); tube([(s * .42, -1.60, .92), (s * .42, -1.625, .92)], .1, flat('lens_on', TUNG, .1, 0, 60000) if lights else gl)
    box(-.55, .55, -.36, -.33, 1.24, 1.6, gl, .02); box(-.29, .29, -1.55, -1.5, .5, 1.14, ch, .02); box(-.255, .255, -1.56, -1.52, .54, 1.1, flat('core', (.02, .02, .02), .4, 1), 0)
    for q in (-1.95, 1.95): tube([(-.78, q, .48), (.78, q, .48)], .028, ch)
    made = [o for o in bpy.data.objects if o not in n0]; e = link(bpy.data.objects.new('car', None))
    for o in made: o.parent = e
    if lights:
        for s in (-1, 1): l = lamp('SPOT', (s * .42, -1.66, .92), 4 * 400 * 5, TUNG, .08, spot_size=rad(34), spot_blend=1.); l.rotation_euler = (rad(87), 0, 0); l.parent = e  # 32 candlepower bulb, reflector gathers it into a beam
    e.location = (x, y, .0); e.rotation_euler.z = rad(yaw)

def world(name):
    alt, az, ev, aer = SHOTS[name]; s = bpy.context.scene; w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; N, L = nodes(w); bg = next((n for n in N if n.type == 'BACKGROUND'), None) or N.new('ShaderNodeBackground')
    if name == 'night':  # skyglow and a half moon: about 0.05 lux, far below the lamps
        bg.inputs[0].default_value = (.35, .5, 1, 1); bg.inputs[1].default_value = .004 / LM; return
    t = N.new('ShaderNodeTexSky'); t.sky_type = 'MULTIPLE_SCATTERING'; t.sun_elevation = rad(alt); t.sun_rotation = rad(az); t.sun_disc = True; t.altitude = 150; t.aerosol_density = aer; L.new(t.outputs[0], bg.inputs[0])

def calibrate(name):
    """Scales the sky so that level ground gets the light the game's almanac gives it: BCAlmanac::DaylightLux."""
    alt = SHOTS[name][0]; want = 10 ** float(np.interp(alt, (0, 2, 5, 10, 20, 30, 45, 60, 90), (2.85, 3.35, 3.82, 4.17, 4.54, 4.74, 4.91, 5.01, 5.08)))
    s = bpy.context.scene; m = flat('cal', (.5, .5, .5), 1.); bpy.data.materials['cal'].node_tree.nodes['Principled BSDF'].inputs['Specular IOR Level'].default_value = 0; box(-5, 5, -5, 5, -1, 0, m, 0)
    c = bpy.data.cameras.new('k'); c.type = 'ORTHO'; c.ortho_scale = 2; o = link(bpy.data.objects.new('k', c)); o.location = (0, 0, 3); s.camera = o; s.render.engine = 'CYCLES'; s.cycles.samples = 512; s.cycles.use_denoising = False
    s.render.resolution_x = s.render.resolution_y = 24; s.render.image_settings.file_format = 'OPEN_EXR'; f = os.path.join(TMP, 'cal.exr'); s.render.filepath = f; bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load(f); px = np.array(im.pixels[:]).reshape(-1, 4)[:, :3].mean(0); got = float(px @ [.2126, .7152, .0722]) * LM * math.pi / .5; bpy.data.images.remove(im)
    next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND').inputs[1].default_value *= want / got; print('CALIBRATED', name, round(got), 'to', round(want), 'lux')
    for q in list(s.objects): bpy.data.objects.remove(q)

def scene(name):
    bpy.ops.wm.read_factory_settings(use_empty=True); R.seed(4); s = bpy.context.scene; night = name == 'night'; world(name)
    if not night: calibrate(name)
    ground = tex_mat('asphalt', 2.5, (.8, .78, .75), wet=night) if name != 'dust' else tex_mat('concrete', 3, (.62, .47, .32)); walk = tex_mat('concrete', 2.4, (.8, .78, .74), wet=False)
    box(-6, 6, -40, 220, -.3, 0, ground, 0); box(-400, 400, -300, 1200, -.6, -.31, tex_mat('stucco', 6, (.6, .5, .35)), 0)
    for q in (-1, 1): box(min(q * 6, q * 9.4), max(q * 6, q * 9.4), -40, 130, -.3, .13, walk, .02)
    styles = [((.9, .75, .65), (.25, .35, .25)), ((.75, .55, .45), (.6, .55, .42)), ((1., .9, .75), (.3, .18, .12)), ((.65, .5, .45), (.7, .68, .6))]
    for side in (-1, 1):
        y = -22.; i = 0
        while y < 75: w = R.choice([7.5, 7.5, 10, 12.5]); store(side, y, w, R.choice([2, 2, 3, 1]), styles[(i + (side > 0) * 2) % 4], night); y += w; i += 1
    iron = flat('iron', (.05, .05, .05), .5, 1); wood = tex_mat('rawwood', 1, (.5, .4, .32))
    for k, y in enumerate((4, 38, 72, 106)):  # poles, crossarms, sagging wires, street lamps
        tube([(-6.6, y, 0), (-6.6, y, 9.6)], .14, wood); box(-7.7, -5.5, y - .05, y + .05, 8.9, 9.02, wood)
        for x in (-7.55, -7, -6.2, -5.65): tube([(x, y + 34 * t, 9.1 - 1.6 * t * (1 - t)) for t in np.linspace(0, 1, 13)], .006, iron, 1); tube([(x, y, 9.02), (x, y, 9.14)], .03, flat('ins', (.3, .5, .4), .1), 2)
        for q, yy in ((6.5, y + 6), (-6.5, y + 20)):
            tube([(q, yy, .1), (q, yy, 3.9)], .055, iron); tube([(q, yy, .1), (q, yy, .7)], .12, iron); ball((q, yy, 4.13), .22, flat('globe_on', TUNG, .5, 0, 4000 / (math.pi * 4 * math.pi * .22 ** 2)) if night else flat('opal', (.85, .85, .8), .3, 0, 0, .3))
            if night: lamp('POINT', (q, yy, 4.13), 4000, TUNG, .22)
    car(4.6, 15, 0, (.02, .035, .06), False); car(-4.7, 21, 180, (.10, .03, .02), False); car(4.6, 33, 0, (.05, .05, .045), False)
    if name != 'dust': car(-1.9, 46, 0, (.03, .03, .03), night)
    if not night and not FAST:
        bpy.ops.import_scene.gltf(filepath=os.path.join(ROOT, 'unreal/BonnieClyde/SourceArt/nature/tree_cottonwood_young.glb')); t = [o for o in bpy.context.selected_objects if o.parent is None]
        me = [o for o in bpy.context.selected_objects if o.type == 'MESH']
        for k in range(14):
            for o in me: c = o.copy(); link(c); c.parent = None; c.matrix_world = __import__('mathutils').Matrix.Translation((R.uniform(-55, 55), R.uniform(95, 170), 0)) @ o.matrix_world @ __import__('mathutils').Matrix.Scale(1.5 + R.random(), 4)
    if night:  # red neon: 15 mm tube, 1500 cd/m2 on its own colour
        neon = flat('neon', (1, .09, .03), .3, 0, 5000); pts = lambda y, z: [(8.0 - .9 * (1 - abs(2 * t - 1)) if 0 else 7.2 + .55 * math.cos(a), y, z + .9 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 40) for t in (0,)]
        tube(pts(24, 5.4), .009, neon); box(6.5, 7.9, 24.03, 24.12, 4.3, 6.5, flat('signback', (.02, .05, .05), .4)); tube([(6.9, 23.98, 5.1), (7.2, 23.98, 5.8), (7.5, 23.98, 5.1)], .009, neon); tube([(7.9, 24.08, 5.4), (9.2, 24.08, 5.4)], .02, iron)
    # calibration: 18 % grey card in the light, one in the shade, chrome and white balls
    grey = flat('grey18', (.18, .18, .18), 1.); white = flat('white80', (.8, .8, .8), 1.)
    cx = .2; cy = 4.2 if name != 'dust' else 6.2; ball((cx + 1.0, cy, .30), .17, flat('mirror', (.95, .95, .95), .01, 1)); ball((cx + 1.45, cy, .30), .17, white); ball((cx + 1.9, cy, .30), .17, grey)
    for k in range(3): tube([(cx + 1 + .45 * k, cy, 0), (cx + 1 + .45 * k, cy, .14)], .02, iron)
    if name == 'dust': dust()
    c = bpy.data.cameras.new('c'); c.lens = 32; c.sensor_width = 36; c.dof.use_dof = True; c.dof.focus_distance = 16; c.dof.aperture_fstop = 5.6; o = link(bpy.data.objects.new('c', c)); s.camera = o
    o.location = (.9, -2.5, 1.65); o.rotation_euler = (rad(91.5 if name != 'dust' else 95), 0, rad(2))

def billow(P, cell, seed):
    """Worley noise: 1 on top of a rounded head, 0 in the crease between heads."""
    r = np.random.default_rng(seed); n = 64; pts = r.random((n, n, n, 3)); c = P / cell; i = np.floor(c).astype(int); f = c - i; best = np.full(len(P), 9.)
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            for d in (-1, 0, 1): j = (i + (a, b, d)) % n; best = np.minimum(best, (((a, b, d) + pts[j[:, 0], j[:, 1], j[:, 2]] - f) ** 2).sum(-1))
    return np.clip(1 - best, 0, 1)

def dust():
    """The wall: 600 m away, 250 to 330 m high, three kilometres wide. A closed skin of billows around real scattering soil."""
    NU, NV = (420, 260) if FAST else (1100, 620); H = 270.
    # outline seen from the side: up the face, which leans out over its foot, over the top, down the back
    pr = np.array([(620, -20), (610, 20), (585, 90), (580, 160), (605, 225), (660, H), (760, H + 20), (900, H), (1100, 120), (1150, -20)], float); t = np.linspace(0, 1, len(pr)) ** 1.3; q = np.linspace(0, 1, NV) ** 1.5; Y, Z = np.interp(q, t, pr[:, 0]), np.interp(q, t, pr[:, 1])
    x = np.linspace(-1500, 1500, NU); X = np.repeat(x[:, None], NV, 1); P = np.stack([X, np.broadcast_to(Y, X.shape), np.broadcast_to(Z, X.shape)], -1).reshape(-1, 3)
    dy, dz = np.gradient(Y), np.gradient(Z); N = np.stack([np.zeros(NV), -dz, dy], -1); N /= np.linalg.norm(N, axis=1, keepdims=True); N[..., 1] = -np.abs(N[..., 1]) * np.where(q < .75, 1, -1); N = np.broadcast_to(N, (NU, NV, 3)).reshape(-1, 3).copy()
    big = (billow(P * (1, .7, .7), 300, 1) - .5) * 120; P2 = P + N * big[:, None]; N[:, 0] += .4 * np.gradient(big.reshape(NU, NV), axis=0).ravel() * -.1
    out = P2.copy()
    for k, (cell, amp) in enumerate(((120, 62), (52, 30), (23, 13), (10, 5.5), (4.5, 2.2))): out += N * (amp * billow(out, cell, 7 + k))[:, None]
    keep = np.minimum(1, np.maximum(0, (P[:, 2] + 20) / 40)); out[:, 2] = np.where(P[:, 2] < 0, -20, out[:, 2]); g = np.arange(NU * NV).reshape(NU, NV)
    f = np.stack([g[:-1, :-1], g[:-1, 1:], g[1:, 1:], g[1:, :-1]], -1).reshape(-1, 4); f = np.vstack([f, np.stack([g[:-1, -1], g[:-1, 0], g[1:, 0], g[1:, -1]], -1)])
    me = bpy.data.meshes.new('wall'); me.from_pydata(out.tolist(), [], f.tolist() + [g[0, ::-1].tolist(), g[-1].tolist()]); me.update(); o = link(bpy.data.objects.new('wall', me)); bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
    m = bpy.data.materials.new('soil'); m.use_nodes = True; Nn, L = nodes(m); Nn.clear(); oo = Nn.new('ShaderNodeOutputMaterial'); v = Nn.new('ShaderNodeVolumePrincipled'); L.new(v.outputs[0], oo.inputs['Volume']); me.materials.append(m)
    v.inputs['Color'].default_value = (.90, .74, .53, 1); v.inputs['Density'].default_value = .16; v.inputs['Anisotropy'].default_value = .35

def render(name):
    s = bpy.context.scene; alt, az, ev, aer = SHOTS[name]; s.render.engine = 'CYCLES'; c = s.cycles; c.device = 'CPU'; c.samples = 24 if FAST else {'dust': 160, 'night': 220}.get(name, 128); c.use_adaptive_sampling = True; c.adaptive_threshold = .02
    c.use_denoising = True; c.max_bounces = 28 if name == 'dust' else 8; c.volume_bounces = 24 if name == 'dust' else 0; c.sample_clamp_indirect = 0 if name != 'night' else 4 * 2 ** ev / LM * 10; c.caustics_reflective = False; c.caustics_refractive = False
    s.render.threads_mode = 'FIXED'; s.render.threads = 3; s.render.resolution_x, s.render.resolution_y = (640, 360) if FAST else (1280, 720); s.render.image_settings.file_format = 'OPEN_EXR'; s.render.image_settings.color_depth = '32'
    exr = os.path.join(TMP, name + '.exr'); s.render.filepath = exr; bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load(exr); W, H = im.size; px = np.empty(W * H * 4, 'f'); im.pixels.foreach_get(px); px = px.reshape(H, W, 4)[..., :3]; np.save(os.path.join(TMP, name + '.npy'), px)
    Y = px @ [.2126, .7152, .0722] * LM; pc = np.percentile(Y, [1, 10, 50, 90, 99]); from bpy_extras.object_utils import world_to_camera_view as wc
    def at(p, r=4): q = wc(s, s.camera, V(p)); x, y = int(q.x * W), int(q.y * H); a = px[max(0, y - r):y + r, max(0, x - r):x + r].reshape(-1, 3).mean(0); return [round(float(a @ [.2126, .7152, .0722]) * LM, 3), [round(float(v / max(a.max(), 1e-9)), 3) for v in a]]
    r = {'sun_altitude': alt, 'sun_azimuth_from_view': az, 'EV100': ev, 'luminance_percentiles_1_10_50_90_99_cd_m2': [round(float(v), 3) for v in pc], 'mean_log_luminance': round(float(np.exp(np.log(Y + 1e-4).mean())), 3),
         'points_cd_m2_and_colour': {'road_near': at((-1.5, 6, 0)), 'left_wall': at((-9.2, 24, 4.25)), 'right_wall': at((9.2, 24, 4.25)), 'white_ball': at((1.65, 4.03 if name != 'dust' else 6.03, .32), 2), 'grey_ball': at((2.1, 4.03 if name != 'dust' else 6.03, .32), 2), 'sky_12_degrees_up': at((0, 97.5, 22.9)), 'far_end_of_street': at((0, 1500, 60))}}
    f = os.path.join(OUT, 'values.json'); d = json.load(open(f)) if os.path.exists(f) else {}; d[name] = r; d['units'] = 'cd/m2; exposure scale is 1 / (1.2 * 2^EV100), as in Unreal'; json.dump(d, open(f, 'w'), indent=1)
    vs = s.view_settings; vs.view_transform = 'AgX'; vs.look = 'AgX - Medium High Contrast' if name != 'night' else 'AgX - Base Contrast'; vs.exposure = math.log2(LM / (1.2 * 2 ** ev)); vs.use_white_balance = True; vs.white_balance_temperature = 4700 if name == 'night' else 6500; s.render.image_settings.file_format = 'JPEG'; s.render.image_settings.quality = 92; s.render.image_settings.color_mode = 'RGB'
    p = os.path.join(TMP if FAST else OUT, name + '.jpg'); im.save_render(p, scene=s); print('WROTE', p, json.dumps(r['points_cd_m2_and_colour']))
for n in [a for a in sys.argv[1:] if a in SHOTS]: scene(n); render(n)
