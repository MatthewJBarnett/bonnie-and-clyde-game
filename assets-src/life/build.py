"""What hangs on the front of a place after something happened there: a mourning wreath, a reward bill, a kerosene lamp on a bracket.
tools/blender.sh assets-src/life/build.py [wreath notice window_lamp] [preview]     ->  SourceArt/life/*.glb
The back of each model lies in the plane Y = 0 (the wall) and the front faces -Y."""
import math, os, random, sys, tempfile
import bpy, kit
from mathutils import Matrix, Vector

TMP = tempfile.mkdtemp(prefix='bclife')


def join(objs, name):
    for o in objs: kit.apply_modifiers(o)
    kit.select(objs); bpy.ops.object.join(); o = bpy.context.view_layer.objects.active; o.name = o.data.name = name
    return o


def image_material(name, img, rough, normal=None):
    m = kit.material(name, rough=rough); t = m.node_tree; b = kit.principled(m)
    n = t.nodes.new('ShaderNodeTexImage'); n.image = img; t.links.new(n.outputs['Color'], b.inputs['Base Color'])
    return m


def tube(name, pts, radius, mat, sides=8, closed=False):
    """A round bar along points. radius may be a list."""
    v, f = [], []; k = len(pts); r = radius if isinstance(radius, (list, tuple)) else [radius] * k
    for i, p in enumerate(pts):
        a = pts[(i - 1) % k] if closed or i else pts[0]; b = pts[(i + 1) % k] if closed or i < k - 1 else pts[-1]
        d = (Vector(b) - Vector(a)).normalized(); q = d.to_track_quat('Z', 'Y')
        for j in range(sides):
            w = 2 * math.pi * j / sides; v.append(Vector(p) + q @ Vector((math.cos(w) * r[i], math.sin(w) * r[i], 0)))
    for i in range(k if closed else k - 1):
        for j in range(sides):
            a, b = i * sides + j, i * sides + (j + 1) % sides; c, d = ((i + 1) % k) * sides + (j + 1) % sides, ((i + 1) % k) * sides + j; f.append((a, b, c, d))
    if not closed: f += [tuple(reversed(range(sides))), tuple(range((k - 1) * sides, k * sides))]
    return kit.mesh(name, v, f, mat)


def lathe(name, profile, mat, sides=48, thickness=0):
    v, f = [], []
    for r, z in profile:
        for j in range(sides): w = 2 * math.pi * j / sides; v.append((math.cos(w) * r, math.sin(w) * r, z))
    for i in range(len(profile) - 1):
        for j in range(sides): f.append((i * sides + j, i * sides + (j + 1) % sides, (i + 1) * sides + (j + 1) % sides, (i + 1) * sides + j))
    o = kit.mesh(name, v, f, mat)
    if thickness: s = o.modifiers.new('t', 'SOLIDIFY'); s.thickness = thickness; s.offset = -1
    return o


def wreath():
    rnd = random.Random(5); R = .19
    greens = [kit.material(f'cedar_{i}', c, .62) for i, c in enumerate([(.030, .058, .020), (.045, .075, .024), (.022, .044, .022), (.085, .080, .030)])]
    twig = kit.material('twig_wood', (.10, .055, .03), .85); crape = kit.material('crape_cloth', (.0065, .006, .0075), .93); wire = kit.material('wire_iron', (.12, .09, .07), .55, .9)
    parts = [tube('hoop', [(math.cos(a) * R, -.028, math.sin(a) * R) for a in [2 * math.pi * i / 48 for i in range(48)]], .013, twig, closed=True)]
    data = {i: ([], []) for i in range(4)}; stems = []
    # Cedar: flat fans of scale leaves on short stems, wound on in one direction, longer at the bottom where the last ones were pushed in.
    for s in range(330):
        a = 2 * math.pi * s / 330 + rnd.uniform(-.03, .03); ring = rnd.uniform(0, 2 * math.pi)
        base = Vector((math.cos(a) * (R + .014 * math.cos(ring)), -.028 + .014 * math.sin(ring), math.sin(a) * (R + .014 * math.cos(ring))))
        if base.y > -.006: base.y = -.006
        along = Vector((-math.sin(a), 0, math.cos(a))); out = (Vector((math.cos(a) * math.cos(ring), math.sin(ring) if math.sin(ring) < 0 else -.15, math.sin(a) * math.cos(ring))) + along * rnd.uniform(.75, 1.5)).normalized()
        length = rnd.uniform(.055, .095) * (1.15 - .15 * math.sin(a)); side = out.cross(Vector((rnd.uniform(-1, 1), -1, rnd.uniform(-1, 1)))).normalized(); up = side.cross(out).normalized()
        droop = Vector((0, 0, -1)); g = 3 if rnd.random() < .09 else rnd.randrange(3); V, F = data[g]
        def point(t): return base + out * (length * t) + droop * (length * .35 * t * t)
        stems.append([tuple(point(t)) for t in (0, .5, 1)])
        for k in range(1, 9):
            t = k / 8.5; p = point(t); reach = length * .42 * (1 - t * .72)
            for sgn in (-1, 1):
                d = (out * .8 + side * sgn + up * rnd.uniform(-.25, .25)).normalized()
                for c in range(5):
                    q = p + d * reach * (c / 5) + droop * reach * .1 * c / 5; w = .0021 * (1 - c * .12); l = reach / 4.2; n = len(V); s2 = d.cross(up).normalized() * w; h = up * w * .8
                    V += [q - s2, q + h, q + s2, q - h, q + d * l]; F += [(n, n + 1, n + 4), (n + 1, n + 2, n + 4), (n + 2, n + 3, n + 4), (n + 3, n, n + 4)]
    for i, (V, F) in data.items():
        if F: parts.append(kit.mesh(f'fans{i}', V, F, greens[i], smooth=False))
    for s in stems: parts.append(tube('stem', s, [.0016, .0012, .0006], twig, sides=4))
    for i in range(9):
        a = 2 * math.pi * (i + .3) / 9; c = Vector((math.cos(a) * R, -.028, math.sin(a) * R)); o = Vector((math.cos(a), 0, math.sin(a)))
        parts.append(tube('wire', [tuple(c + (o * math.cos(w) + Vector((0, 1, 0)) * math.sin(w)) * .0155) for w in [2 * math.pi * j / 14 for j in range(14)]], .0007, wire, sides=5, closed=True))
    # A crape bow, tied by somebody who was thinking of something else.
    def ribbon(pts, normals, width):
        V, F = [], []
        for i, (p, n) in enumerate(zip(pts, normals)):
            p = Vector(p); d = (Vector(pts[min(i + 1, len(pts) - 1)]) - Vector(pts[max(i - 1, 0)])).normalized(); s = d.cross(Vector(n)).normalized()
            for j in range(7):
                u = j / 6 - .5; V.append(p + s * width * u + Vector(n).normalized() * .0022 * math.sin(u * 17 + i * .8))
        for i in range(len(pts) - 1):
            for j in range(6): a = i * 7 + j; F.append((a, a + 1, a + 8, a + 7))
        o = kit.mesh('ribbon', V, F, crape); m = o.modifiers.new('t', 'SOLIDIFY'); m.thickness = .0007; m2 = o.modifiers.new('s', 'SUBSURF'); m2.levels = m2.render_levels = 1; return o
    K = Vector((0, -.062, -R + .012))
    for sx, drop in ((-1, .02), (1, .035)):
        pts = []; nr = []
        for i in range(19):
            w = i / 18 * 2 * math.pi; x = sx * (.056 * (1 - math.cos(w)) / 1); y = -.030 * math.sin(w); pts.append(tuple(K + Vector((x, y * .8, -drop * (1 - math.cos(w)) / 2)))); nr.append((sx * -math.sin(w) * .5, -math.cos(w), .05))
        parts.append(ribbon(pts, nr, .046))
        L = .20 if sx < 0 else .245; pts = [tuple(K + Vector((sx * (.012 + .05 * t + .010 * math.sin(t * 7)), .010 + .012 * math.sin(t * 6 + sx), -.015 - L * t))) for t in [i / 14 for i in range(15)]]
        parts.append(ribbon(pts, [(0, -1, .15 * math.cos(i * .9))for i in range(15)], .044))
    parts.append(tube('knot', [tuple(K + Vector((x, -.004 * (1 - (x / .013) ** 2), 0))) for x in (-.013, -.007, 0, .007, .013)], [.010, .016, .0175, .016, .010], crape, sides=14))
    return join(parts, 'wreath')


def notice():
    from PIL import Image, ImageDraw, ImageFilter, ImageFont
    import numpy as np
    W, H = 720, 1000; rng = np.random.default_rng(3); im = Image.new('RGB', (W, H), (196, 178, 140)); d = ImageDraw.Draw(im); ink = (34, 28, 24)
    def font(size, bold=True):
        for p in ('DejaVuSerif-Bold.ttf' if bold else 'DejaVuSerif.ttf', '/System/Library/Fonts/Supplemental/Times New Roman Bold.ttf', 'timesbd.ttf'):
            try: return ImageFont.truetype(p, size)
            except OSError: pass
        return ImageFont.load_default(size)
    def line(y, text, width, bold=True, tall=1.0):
        f = font(100, bold); b = d.textbbox((0, 0), text, font=f); g = Image.new('L', (b[2] - b[0] + 8, b[3] - b[1] + 8), 0); ImageDraw.Draw(g).text((4 - b[0], 4 - b[1]), text, font=f, fill=255)
        h = int(g.height * width / g.width * tall); g = g.resize((width, h), Image.LANCZOS); im.paste(ink, ((W - width) // 2, y), g); return y + h
    d.rectangle((26, 26, W - 27, H - 27), outline=ink, width=7); d.rectangle((39, 39, W - 40, H - 40), outline=ink, width=2)
    y = line(66, 'REWARD', 570, tall=1.75); y = line(y + 26, '$250.00', 350, tall=1.25); d.line((150, y + 24, W - 150, y + 24), fill=ink, width=4)
    y = line(y + 46, 'WILL BE PAID FOR INFORMATION', 560); y = line(y + 14, 'LEADING TO THE ARREST OF THE', 540, False); y = line(y + 14, 'PERSON OR PERSONS', 470); y = line(y + 14, 'WHO ROBBED THIS PLACE', 590, tall=1.15)
    d.line((150, y + 26, W - 150, y + 26), fill=ink, width=2)
    for t, w, b in (('They are armed. Do not approach them.', 560, False), ('Go to the nearest telephone', 440, False), ('and ask for the', 210, False), ('SHERIFF', 330, True)): y = line(y + (44 if t[0] == 'T' else 12), t, w, b)
    line(H - 82, 'Printed by order of the merchants', 360, False)
    # Damp, sun, and a printer who was sparing with the ink.
    a = np.asarray(im).astype(float) / 255
    def noise(scale, seed): n = Image.fromarray((np.random.default_rng(seed).random((H // scale + 2, W // scale + 2)) * 255).astype('uint8')).resize((W, H), Image.BICUBIC); return np.asarray(n).astype(float)[..., None] / 255
    dark = (a.mean(2, keepdims=True) < .4); a = np.where(dark, a + noise(3, 1) * .10 + noise(60, 2) * .08, a * (.86 + .2 * noise(120, 4)) * (.97 + .05 * noise(2, 5)))
    yy, xx = np.mgrid[0:H, 0:W]; run = np.clip(noise(90, 6) - .52, 0, 1) * 1.6; a *= 1 - run * np.array([.28, .36, .50]); edge = np.minimum(np.minimum(xx, W - xx), np.minimum(yy, H - yy))[..., None]; a *= 1 - .22 * np.exp(-edge / 16.)
    for cy in (H // 2, ): a *= 1 - .13 * np.exp(-np.abs(yy - cy)[..., None] / 2.2)
    path = os.path.join(TMP, 'life_notice.png'); Image.fromarray((np.clip(a, 0, 1) * 255).astype('uint8')).filter(ImageFilter.GaussianBlur(.5)).save(path)
    paper = image_material('notice_paper', bpy.data.images.load(path), .88); w, h = .24, .333; nx, nz = 36, 50; rnd = random.Random(2); V, F = [], []
    for j in range(nz + 1):
        for i in range(nx + 1):
            u, v = i / nx, j / nz; x = (u - .5) * w; z = (v - .5) * h
            lift = .0008 + .0022 * (math.sin(u * 5 + v * 3) * math.sin(v * 7 + 1) * .5 + .5) * math.sin(math.pi * u) + .0011 * math.exp(-abs(v - .5) * 40)
            c = max(0, .20 - (u + v) * .9); lift += c * c * 1.0  # the corner that came off its tack
            c2 = max(0, .10 - ((1 - u) + v)); lift += c2 * c2 * 1.2
            V.append((x + c * .012, -lift, z + c * .02))
    for j in range(nz):
        for i in range(nx): p = j * (nx + 1) + i; F.append((p, p + 1, p + nx + 2, p + nx + 1))
    o = kit.mesh('paper', V, F, paper); uv = o.data.uv_layers.new(name='UVMap')
    for l in o.data.loops: k = l.vertex_index; uv.data[l.index].uv = ((k % (nx + 1)) / nx, (k // (nx + 1)) / nz)
    m = o.modifiers.new('t', 'SOLIDIFY'); m.thickness = .00025; m.offset = 1; parts = [o]; iron = kit.material('tack_iron', (.16, .10, .07), .5, .85)
    for x, z in ((-.106, .152), (.105, .153), (.107, -.151)):
        prof = [(0, .0021), (.0018, .0019), (.0034, .0012), (.0042, .0003), (.0042, 0)]; t = lathe('tack', list(reversed(prof)), iron, 20); t.data.transform(Matrix.Translation((x, -.0016, z)) @ Matrix.Rotation(math.pi / 2, 4, 'X') @ Matrix.Rotation(rnd.uniform(-.1, .1), 4, 'Y')); parts.append(t)
    return join(parts, 'notice')


def window_lamp():
    iron = kit.material('bracket_iron', (.028, .025, .023), .58, .85); brass = kit.material('burner_brass', (.34, .21, .075), .42, .95); wood = kit.material('shelf_wood', (.115, .07, .042), .8)
    glass = kit.material('lamp_glass', (.86, .90, .86), .06, Alpha=.22); oil = kit.material('kerosene', (.62, .50, .20), .08, Alpha=.55); wick = kit.material('wick_cloth', (.30, .26, .20), .95); soot = kit.material('chimney_glass', (.80, .78, .72), .16, Alpha=.26)
    for m in (glass, oil, soot): m.surface_render_method = 'BLENDED'
    parts = []; zs = 1.12; c = Vector((0, -.085, 0))   # the shelf is 1.12 m above the pavement, below a window sill
    b = bpy.ops.mesh.primitive_cube_add; b(size=1, location=(0, -.088, zs - .009)); s = bpy.context.object; s.scale = (.20, .172, .018); bpy.ops.object.transform_apply(scale=True); s.data.materials.append(wood); bv = s.modifiers.new('b', 'BEVEL'); bv.width = .003; bv.segments = 3; parts.append(s)
    for x in (-.072, .072):
        parts.append(tube('scroll', [(x, -.004 - .148 * t - .006 * math.sin(t * 9), zs - .172 + .152 * t ** 1.7) for t in [i / 24 for i in range(25)]], .0042, iron, 10)); parts.append(tube('plate', [(x, -.0035, zs - .20), (x, -.0035, zs - .02)], .0065, iron, 6))
        for z in (zs - .185, zs - .05): parts.append(tube('nail', [(x, -.006, z), (x, -.0105, z)], [.0058, .0035], iron, 12))
    def at(o, z=0): o.data.transform(Matrix.Translation((c.x, c.y, zs + z))); parts.append(o); return o
    font = [(.044, 0), (.047, .003), (.045, .008), (.030, .013), (.019, .024), (.0165, .036), (.021, .045), (.041, .053), (.0535, .066), (.0575, .081), (.054, .097), (.042, .110), (.026, .118), (.0195, .122)]
    at(lathe('font', font, glass, 64, .0028)); at(lathe('oil', [(0, .0535), (.037, .0535), (.050, .066), (.0540, .081), (.0535, .0835), (0, .0835)], oil, 48))
    at(lathe('collar', [(.0205, .119), (.0215, .121), (.0215, .129), (.0195, .131), (.0225, .133), (.031, .139), (.034, .146), (.034, .150), (.0325, .1505), (.012, .163), (.0065, .166)], brass, 56, .0008))
    for i in range(18):
        a = 2 * math.pi * i / 18; at(tube('prong', [(math.cos(a) * .0335, math.sin(a) * .0335, .148), (math.cos(a) * .0355, math.sin(a) * .0355, .156), (math.cos(a) * .0332, math.sin(a) * .0332, .166)], .0010, brass, 6))
    at(tube('spindle', [(.028, 0, .142), (.062, 0, .142)], .0013, brass, 8)); k = lathe('knob', [(0, 0), (.0085, 0), (.0092, .0012), (.0085, .0024), (0, .0024)], brass, 24); k.data.transform(Matrix.Translation((.060, 0, .142)) @ Matrix.Rotation(math.pi / 2, 4, 'Y')); at(k)
    at(tube('wick', [(0, 0, .085), (0, 0, .169)], .0045, wick, 10))
    at(lathe('chimney', [(.0315, .151), (.0318, .160), (.036, .172), (.0405, .188), (.0395, .204), (.032, .224), (.0255, .245), (.0225, .27), (.0220, .30), (.0225, .334), (.0232, .338)], soot, 64, .0014))
    return join(parts, 'window_lamp')


MODELS = {'wreath': wreath, 'notice': notice, 'window_lamp': window_lamp}
if __name__ == '__main__':
    names = [a for a in sys.argv[1:] if a in MODELS] or list(MODELS)
    for n in names:
        kit.reset(); o = MODELS[n]()
        o.data.materials.update() if hasattr(o.data.materials, 'update') else None
        kit.export('life/' + n, [o])
        if 'preview' in sys.argv:
            s = bpy.context.scene; wall = kit.mesh('wall', [(-1, .001, -1), (1, .001, -1), (1, .001, 2), (-1, .001, 2)], [(0, 1, 2, 3)], kit.material('w', (.35, .20, .13), .9)); z = 1.24 if n == 'window_lamp' else -.03 if n == 'wreath' else 0
            cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); s.collection.objects.link(cam); s.camera = cam; cam.location = (.28, -.95, z + .16); cam.rotation_euler = (Vector((0, -.04, z)) - cam.location).to_track_quat('-Z', 'Y').to_euler(); cam.data.lens = 62
            l = bpy.data.objects.new('l', bpy.data.lights.new('l', 'AREA')); s.collection.objects.link(l); l.data.energy = 22; l.data.size = .7; l.location = (-1.0, -1.1, z + 1.1); l.rotation_euler = (Vector((0, 0, z)) - l.location).to_track_quat('-Z', 'Y').to_euler()
            s.world.use_nodes = True; s.world.node_tree.nodes['Background'].inputs[0].default_value = (.5, .6, .75, 1); s.world.node_tree.nodes['Background'].inputs[1].default_value = .35
            s.render.resolution_x, s.render.resolution_y = 620, 620; s.render.filepath = os.path.join(kit.ROOT, 'shots', 'blender', 'life_' + n + '.png'); bpy.ops.render.render(write_still=True)
