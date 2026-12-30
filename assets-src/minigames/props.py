"""Small things of the minigames: a deck of cards, chips, a die, fishing tackle, shooting targets.
tools/blender.sh assets-src/minigames/props.py [name ...] [--preview]
Writes SourceArt/minigames/<model>.glb and catalog.json. Part names are used by Source/BCMinigames (docs/unreal/minigames.md)."""
import json, math, os, sys
import bpy, bmesh
import kit
from PIL import Image, ImageDraw
from math import cos, sin, pi

AREA = os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'minigames')
MODELS = {}


def model(name, tags, notes):
    def add(f):
        MODELS[name] = (f, tags, notes)
        return f
    return add


# ---------------------------------------------------------------- drawing the deck
S = 4                                   # drawn four times larger and reduced: smooth edges
CW, CH = 126, 178                       # one card in the atlas, 2 px per mm
COLS, ROWS = 14, 4                      # thirteen ranks and the backs
INK, RED, STOCK = (24, 21, 19), (150, 26, 20), (226, 214, 186)
# Ranks as strokes in a box of 1 x 1.5, y down: no font files are needed.
STROKES = {
    'A': [[(0, 1.5), (.5, 0), (1, 1.5)], [(.2, .95), (.8, .95)]],
    '2': [[(.05, .35), (.2, .06), (.5, 0), (.82, .08), (.95, .38), (.8, .75), (.03, 1.5), (1, 1.5)]],
    '3': [[(.05, .2), (.3, 0), (.7, 0), (.95, .3), (.7, .66), (.4, .68)], [(.7, .66), (1, 1.05), (.75, 1.45), (.35, 1.5), (.03, 1.25)]],
    '4': [[(.75, 1.5), (.75, 0), (0, 1.05), (1, 1.05)]],
    '5': [[(.92, 0), (.15, 0), (.1, .65), (.5, .55), (.9, .75), (.97, 1.1), (.75, 1.45), (.35, 1.5), (.03, 1.28)]],
    '6': [[(.85, .1), (.5, .02), (.15, .4), (.03, 1.0), (.2, 1.42), (.55, 1.5), (.92, 1.3), (.95, .9), (.6, .65), (.2, .75), (.06, 1.0)]],
    '7': [[(.03, .22), (.03, 0), (.97, 0), (.35, 1.5)]],
    '8': [[(.5, .68), (.12, .45), (.15, .1), (.5, 0), (.85, .1), (.88, .45), (.5, .68), (.05, .98), (.1, 1.38), (.5, 1.5), (.9, 1.38), (.95, .98), (.5, .68)]],
    '9': [[(.15, 1.4), (.5, 1.48), (.85, 1.1), (.97, .5), (.8, .08), (.45, 0), (.08, .2), (.05, .6), (.4, .85), (.8, .75), (.94, .5)]],
    '10': [[(.0, .25), (.16, 0), (.16, 1.5)], [(.7, 0), (.44, .3), (.44, 1.2), (.7, 1.5), (.96, 1.2), (.96, .3), (.7, 0)]],
    'J': [[(.35, 0), (1, 0)], [(.75, 0), (.75, 1.15), (.5, 1.48), (.2, 1.42), (.03, 1.1)]],
    'Q': [[(.5, 0), (.1, .25), (.03, .75), (.1, 1.25), (.5, 1.5), (.9, 1.25), (.97, .75), (.9, .25), (.5, 0)], [(.55, 1.05), (1.02, 1.58)]],
    'K': [[(.08, 0), (.08, 1.5)], [(.95, 0), (.08, .85)], [(.38, .6), (1, 1.5)]],
}
RANKS = ['2', '3', '4', '5', '6', '7', '8', '9', '10', 'J', 'Q', 'K', 'A']
PIPS = {2: [(.5, .14), (.5, .86)], 3: [(.5, .14), (.5, .5), (.5, .86)], 4: [(.3, .14), (.7, .14), (.3, .86), (.7, .86)]}
PIPS[5] = PIPS[4] + [(.5, .5)]
PIPS[6] = PIPS[4] + [(.3, .5), (.7, .5)]
PIPS[7] = PIPS[6] + [(.5, .32)]
PIPS[8] = PIPS[7] + [(.5, .68)]
PIPS[9] = [(x, y) for x in (.3, .7) for y in (.14, .38, .62, .86)] + [(.5, .5)]
PIPS[10] = PIPS[9][:8] + [(.5, .26), (.5, .74)]


def suit(d, cx, cy, r, which, colour, flip=False):
    """0 clubs, 1 diamonds, 2 hearts, 3 spades; r is half the height."""
    f = -1 if flip else 1
    p = lambda x, y: (cx + x * r, cy + y * r * f)
    ball = lambda x, y, q: d.ellipse([cx + x * r - q * r, cy + y * r * f - q * r, cx + x * r + q * r, cy + y * r * f + q * r], fill=colour)
    if which == 0:
        ball(0, -.5, .43); ball(-.47, .2, .43); ball(.47, .2, .43); d.polygon([p(-.06, -.2), p(.06, -.2), p(.3, 1), p(-.3, 1)], fill=colour)
    elif which == 1:
        d.polygon([p(0, -1), p(.34, -.45), p(.74, 0), p(.34, .45), p(0, 1), p(-.34, .45), p(-.74, 0), p(-.34, -.45)], fill=colour)
    elif which == 2:
        ball(-.42, -.38, .46); ball(.42, -.38, .46); d.polygon([p(-.84, -.18), p(.84, -.18), p(.4, .42), p(0, 1), p(-.4, .42)], fill=colour)
    else:
        ball(-.42, .24, .45); ball(.42, .24, .45); d.polygon([p(0, -1), p(.4, -.42), p(.86, .1), p(-.86, .1), p(-.4, -.42)], fill=colour); d.polygon([p(-.06, .1), p(.06, .1), p(.32, 1), p(-.32, 1)], fill=colour)


def rank(d, x, y, h, name, colour, flip=False):
    k = h / 1.5
    f = -1 if flip else 1
    for line in STROKES[name]:
        pts = [(x + (px - .5) * k * f, y + (py - .75) * k * f) for px, py in line]
        d.line(pts, fill=colour, width=max(2, int(k * .17)), joint='curve')
        for q in (pts[0], pts[-1]):
            w = k * .085
            d.ellipse([q[0] - w, q[1] - w, q[0] + w, q[1] + w], fill=colour)


def court(d, w, h, which, name, colour):
    """A half figure, mirrored: crown, face, hair and a patterned coat, in the three printing inks of a cheap deck."""
    gold, skin, dark = (196, 146, 42), (232, 206, 168), (28, 40, 78)
    d.rectangle([w * .22, h * .11, w * .78, h * .89], outline=INK, width=S)
    for flip in (False, True):
        f = -1 if flip else 1
        p = lambda x, y: (w * (.5 + (x - .5) * f), h * (.5 + (y - .5) * f))
        def poly(pts, fill): d.polygon([p(*q) for q in pts], fill=fill, outline=INK)
        def oval(x, y, rx, ry, fill): (ax, ay), (bx, by) = p(x - rx, y - ry), p(x + rx, y + ry); d.ellipse([min(ax, bx), min(ay, by), max(ax, bx), max(ay, by)], fill=fill, outline=INK, width=2)
        poly([(.25, .5), (.25, .43), (.38, .35), (.62, .35), (.75, .43), (.75, .5)], colour)
        for i in range(6):
            poly([(.27 + i * .08, .5), (.31 + i * .08, .5), (.42 + i * .03, .36), (.40 + i * .03, .36)], gold if i % 2 else dark)
        oval(.5, .265, .145, .085, dark if name != 'Q' else gold)
        oval(.5, .275, .10, .085, skin)
        for s in (-1, 1):
            oval(.5 + s * .038, .265, .014, .006, INK)
        d.line([p(.475, .315), p(.525, .315)], fill=RED, width=S)
        d.line([p(.5, .268), p(.49, .295), p(.505, .297)], fill=INK, width=2)
        if name == 'K':
            poly([(.41, .305), (.59, .305), (.54, .365), (.5, .38), (.46, .365)], dark)
            poly([(.36, .205), (.34, .13), (.43, .165), (.5, .12), (.57, .165), (.66, .13), (.64, .205)], gold)
        elif name == 'Q':
            poly([(.38, .20), (.37, .155), (.44, .175), (.5, .135), (.56, .175), (.63, .155), (.62, .20)], gold)
            oval(.68, .37, .035, .025, RED)
        else:
            poly([(.35, .205), (.37, .155), (.62, .145), (.68, .19), (.64, .21)], colour)
            d.line([p(.7, .15), p(.7, .46)], fill=INK, width=S)
        suit(d, *p(.30, .175), h * .042, which, colour, flip)


def draw_deck():
    path = os.path.join(kit.ROOT, '.tmp', 'minigames', 'deck.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    out = Image.new('RGB', (CW * COLS, CH * ROWS), STOCK)
    for which in range(4):
        for k, name in enumerate(RANKS):
            w, h = CW * S, CH * S
            c = Image.new('RGB', (w, h), STOCK)
            d = ImageDraw.Draw(c)
            colour = RED if which in (1, 2) else INK
            if name in 'JQK':
                court(d, w, h, which, name, colour)
            elif name == 'A':
                suit(d, w * .5, h * .5, h * (.2 if which == 3 else .12), which, colour)
            else:
                for x, y in PIPS[int(name)]:
                    suit(d, w * (.5 + (x - .5) * 1.05), h * y, h * .066, which, colour, y > .5)
            for flip in (False, True):
                x, y = (w * .1, h * .085) if not flip else (w * .9, h * .915)
                rank(d, x, y, h * .092, name, colour, flip)
                suit(d, x, y + h * (.098 if not flip else -.098), h * .034, which, colour, flip)
            out.paste(c.resize((CW, CH), Image.LANCZOS), (k * CW, which * CH))
    w, h = CW * S, CH * S
    c = Image.new('RGB', (w, h), STOCK)
    d = ImageDraw.Draw(c)
    d.rounded_rectangle([w * .05, h * .036, w * .95, h * .964], 18, fill=RED)
    step = 22 * S // 4
    for a in range(-h, w + h, step):
        d.line([(a, 0), (a + h, h)], fill=(196, 116, 92), width=3)
        d.line([(a, h), (a + h, 0)], fill=(196, 116, 92), width=3)
    d.rectangle([0, 0, w, h * .036], fill=STOCK); d.rectangle([0, h * .964, w, h], fill=STOCK); d.rectangle([0, 0, w * .05, h], fill=STOCK); d.rectangle([w * .95, 0, w, h], fill=STOCK)
    d.ellipse([w * .3, h * .36, w * .7, h * .64], fill=STOCK, outline=RED, width=8)
    suit(d, w * .5, h * .5, h * .08, 3, RED)
    out.paste(c.resize((CW, CH), Image.LANCZOS), (13 * CW, 0))
    # Handling: grey at the corners and a few creases, printed into the paper.
    px = out.load()
    import random
    rnd = random.Random(4)
    for _ in range(9000):
        x, y = rnd.randrange(out.width), rnd.randrange(out.height)
        k = .9 + .08 * rnd.random()
        px[x, y] = tuple(int(v * k) for v in px[x, y])
    out.save(path)
    return path


# ---------------------------------------------------------------- meshes
def finish(name, bm, mats, smooth=True, bevel=0.):
    """Mesh object from a bmesh. The front faces -Y."""
    if bevel:
        edges = [e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > .6]
        bmesh.ops.bevel(bm, geom=edges, offset=bevel, segments=3, affect='EDGES', profile=.5)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me); bm.free()
    for m in mats:
        me.materials.append(m)
    if smooth:
        me.shade_smooth()
    o = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(o)
    if smooth:
        # Hard edges stay hard without splitting by hand.
        me.set_sharp_from_angle(angle=math.radians(38))
    return o


def lathe(name, profile, mat, segs=48, bevel=0.):
    """profile: (radius, height) from bottom to top."""
    bm = bmesh.new()
    rings = []
    for r, z in profile:
        rings.append([bm.verts.new((0, 0, z))] if r < 1e-6 else [bm.verts.new((r * cos(2 * pi * i / segs), r * sin(2 * pi * i / segs), z)) for i in range(segs)])
    for a, b in zip(rings, rings[1:]):
        for i in range(segs):
            j = (i + 1) % segs
            q = [a[i % len(a)], a[j % len(a)], b[j % len(b)], b[i % len(b)]]
            q = [v for k, v in enumerate(q) if v not in q[:k]]
            if len(q) > 2:
                bm.faces.new(q)
    return finish(name, bm, [mat], bevel=bevel)


def tube(name, points, radii, mat, segs=16):
    """A round rod along points (they must not double back)."""
    from mathutils import Vector
    bm = bmesh.new()
    rings = []
    for i, p in enumerate(points):
        a = Vector(points[max(0, i - 1)]); b = Vector(points[min(len(points) - 1, i + 1)])
        t = (b - a).normalized(); u = t.cross(Vector((0, 0, 1)) if abs(t.z) < .9 else Vector((1, 0, 0))).normalized(); v = t.cross(u)
        rings.append([bm.verts.new(Vector(p) + (u * cos(2 * pi * k / segs) + v * sin(2 * pi * k / segs)) * radii[i]) for k in range(segs)])
    for a, b in zip(rings, rings[1:]):
        for k in range(segs):
            bm.faces.new((a[k], a[(k + 1) % segs], b[(k + 1) % segs], b[k]))
    bm.faces.new(rings[0][::-1]); bm.faces.new(rings[-1])
    return finish(name, bm, [mat])


def join(name, objs):
    kit.select(objs)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active
    o.name = o.data.name = name
    return o


def box(name, size, at, mat, bevel=.002):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    for v in bm.verts:
        v.co = (v.co.x * size[0] + at[0], v.co.y * size[1] + at[1], v.co.z * size[2] + at[2])
    return finish(name, bm, [mat], bevel=bevel)


# ---------------------------------------------------------------- the models
@model('cards', 'card poker', 'card_0 to card_51: rank * 4 + suit (clubs, diamonds, hearts, spades), two is 0. Lie face up, bottom edge to the front.')
def cards():
    m = kit.material('mg_cards', rough=.55)
    t = m.node_tree.nodes.new('ShaderNodeTexImage')
    t.image = bpy.data.images.load(draw_deck())
    m.node_tree.links.new(t.outputs[0], kit.principled(m).inputs['Base Color'])
    w, h, z, r = .0315, .0445, .00034, .0035
    outline = []
    for cx, cy, a0 in ((w - r, h - r, 0), (-w + r, h - r, 90), (-w + r, -h + r, 180), (w - r, -h + r, 270)):
        outline += [(cx + r * cos(math.radians(a0 + a)), cy + r * sin(math.radians(a0 + a))) for a in range(0, 91, 18)]
    for card in range(52):
        k, which = divmod(card, 4)
        bm = bmesh.new()
        uv = bm.loops.layers.uv.new('UVMap')
        top = [bm.verts.new((x, y, z)) for x, y in outline]
        low = [bm.verts.new((x, y, 0)) for x, y in outline]
        def face(verts, col, row, mirror):
            f = bm.faces.new(verts)
            for l in f.loops:
                u, v = (l.vert.co.x + w) / (2 * w), (l.vert.co.y + h) / (2 * h)
                l[uv].uv = ((col + (1 - u if mirror else u)) / COLS, 1 - (row + 1 - v) / ROWS)
        face(top, k, which, False)
        face(low[::-1], 13, 0, True)
        for i in range(len(top)):
            j = (i + 1) % len(top)
            f = bm.faces.new((low[i], low[j], top[j], top[i]))
            for l in f.loops:
                l[uv].uv = ((13.02) / COLS, 1 - .02 / ROWS)
        finish(f'card_{card}', bm, [m], smooth=False)


@model('chips', 'chip poker', 'stack: eight clay chips; loose: a few thrown in the pot.')
def chips():
    import random
    rnd = random.Random(7)
    clay = [kit.material('mg_clay_red', (.30, .025, .02), .62), kit.material('mg_clay_cream', (.62, .54, .38), .6), kit.material('mg_clay_blue', (.02, .045, .14), .62)]
    def chip(x, y, z, colour, tilt=0.):
        base = lathe('chip', [(0, 0), (.0190, 0), (.0195, .0006), (.0195, .0026), (.0190, .0032), (.0150, .0032), (.0145, .0028), (0, .0028)], clay[colour], 40)
        parts = [base]
        for i in range(6):
            # Edge inlays, pressed into the clay.
            a = i * pi / 3 + rnd.random()
            s = box('inlay', (.0065, .0036, .00325), (0, 0, 0), clay[(colour + 1) % 3 if colour else 1], .0004)
            s.location = (.0179 * cos(a), .0179 * sin(a), .0016); s.rotation_euler = (0, 0, a + pi / 2)
            parts.append(s)
        kit.select(parts); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
        o = join('chip', parts)
        o.location = (x, y, z); o.rotation_euler = (tilt, tilt * .6, rnd.random() * 6)
        return o
    pile = [chip(rnd.uniform(-.0008, .0008), rnd.uniform(-.0008, .0008), i * .00325, 0 if i % 5 else 1) for i in range(8)]
    kit.select(pile); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    join('stack', pile)
    thrown = [chip(0, 0, 0, 1), chip(.031, .008, 0, 0), chip(.012, .026, .0012, 2, .09)]
    kit.select(thrown); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    join('loose', thrown)


@model('dice', 'die dice', 'die: one on top, two in front, three on its right (Unreal +Y), opposite sides make seven. Origin in the middle.')
def dice():
    bone, pip = kit.material('mg_bone', (.66, .58, .42), .42), kit.material('mg_pip', (.012, .01, .009), .5)
    s = .016
    parts = [box('die', (s, s, s), (0, 0, 0), bone, .0016)]
    spots = {1: [(0, 0)], 2: [(-1, -1), (1, 1)], 3: [(-1, -1), (0, 0), (1, 1)], 4: [(-1, -1), (-1, 1), (1, -1), (1, 1)]}
    spots[5] = spots[4] + [(0, 0)]; spots[6] = spots[4] + [(-1, 0), (1, 0)]
    # Blender: front is -Y, and what Unreal calls the right side (+Y) is -X here.
    sides = {1: ((0, 0, 1), (1, 0, 0)), 6: ((0, 0, -1), (1, 0, 0)), 2: ((0, -1, 0), (1, 0, 0)), 5: ((0, 1, 0), (1, 0, 0)), 3: ((-1, 0, 0), (0, 1, 0)), 4: ((1, 0, 0), (0, 1, 0))}
    from mathutils import Vector
    for n, (normal, side) in sides.items():
        normal, side = Vector(normal), Vector(side); up = normal.cross(side)
        for a, b in spots[n]:
            d = lathe('pip', [(0, -.0002), (.0013, -.0002), (.0015, .00005), (0, .00012)], pip, 16)
            d.location = normal * s / 2 + (side * a + up * b) * s * .27
            d.rotation_euler = normal.to_track_quat('Z', 'Y').to_euler()
            parts.append(d)
    kit.select(parts); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    join('die', parts)


@model('fishing', 'fishing rod fish', 'rod: grip at the origin, tip 2.4 m to the front. line: one metre, stretched by the game. float, fish (nose to the front): origin in the middle.')
def fishing():
    cane, cork, thread, brass = kit.material('mg_cane', (.33, .19, .065), .38), kit.material('mg_cork', (.38, .23, .11), .85), kit.material('mg_thread', (.16, .02, .015), .6), kit.material('mg_reel', (.42, .27, .09), .34, 1.)
    n = 40
    rod = [tube('rod', [(0, -2.4 * i / n + .3, .0) for i in range(n + 1)], [.0062 - .0050 * i / n + (.0011 if i % 6 == 0 and i > 8 else 0) for i in range(n + 1)], cane, 12)]
    rod.append(tube('grip', [(0, .34, 0), (0, .30, 0), (0, .15, 0), (0, 0, 0), (0, -.07, 0), (0, -.09, 0)], [.011, .0145, .0125, .0145, .012, .007], cork, 24))
    for i in range(9):
        y = -.35 - i * .215
        r = .0075 - i * .0005
        rod.append(tube('wrap', [(0, y - .008, 0), (0, y + .008, 0)], [.0066 - i * .0005] * 2, thread, 12))
        ring = [(r * sin(a), y, -.006 - r + r * cos(a)) for a in [2 * pi * k / 20 for k in range(20)]]
        rod.append(tube('eye', ring + [ring[0]], [.0007] * 21, brass, 8))
    reel = lathe('reel', [(0, 0), (.031, 0), (.032, .001), (.032, .002), (.013, .003), (.013, .019), (.032, .020), (.032, .021), (.031, .022), (0, .022)], brass, 48)
    reel.location = (-.011, .17, -.047); reel.rotation_euler = (0, pi / 2, 0)
    foot = tube('foot', [(0, .22, -.013), (0, .17, -.017), (0, .12, -.013)], [.003, .0045, .003], brass, 10)
    crank = tube('crank', [(.013, .17, -.047), (.016, .15, -.062), (.03, .15, -.062)], [.002, .002, .0045], brass, 10)
    rod += [reel, foot, crank]
    kit.select(rod); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    join('rod', rod)
    tube('line', [(0, .5, 0), (0, 0, 0), (0, -.5, 0)], [.0009] * 3, kit.material('mg_line', (.45, .42, .33), .5), 6)
    red, white = kit.material('mg_float_red', (.38, .02, .015), .3), kit.material('mg_float_white', (.72, .68, .58), .35)
    fl = [lathe('float', [(0, .042), (.0012, .042), (.0014, .017), (.008, .014), (.0135, .006), (.0148, 0)], red, 32), lathe('low', [(.0148, 0), (.0132, -.008), (.007, -.017), (.0016, -.022), (.0012, -.05), (0, -.05)], white, 32)]
    join('float', fl)
    # A fish: sections along the body, deepest a third of the way back.
    back, belly, fin, eye = kit.material('mg_scale', (.075, .085, .035), .26, .15), kit.material('mg_belly', (.5, .46, .34), .3, .1), kit.material('mg_fin', (.13, .1, .045), .45), kit.material('mg_eye', (.02, .015, .01), .08)
    L, segs = .42, 28
    prof = [(0, .002), (.03, .018), (.1, .036), (.2, .051), (.34, .058), (.5, .050), (.68, .032), (.82, .018), (.9, .014), (.93, .015)]
    bm = bmesh.new(); rings = []
    for t, r in prof:
        rings.append([bm.verts.new((r * .48 * sin(2 * pi * k / segs), -L / 2 + t * L, r * (cos(2 * pi * k / segs) - .08))) for k in range(segs)])
    for a, b in zip(rings, rings[1:]):
        for k in range(segs):
            f = bm.faces.new((a[k], a[(k + 1) % segs], b[(k + 1) % segs], b[k])); f.material_index = 1 if abs((k + .5) / segs - .5) < .17 else 0
    bm.faces.new(rings[0][::-1]); bm.faces.new(rings[-1])
    parts = [finish('fish', bm, [back, belly])]
    def blade(pts, spread=.0012):
        """A fin in the plane X = 0 with rays that stand a little proud."""
        b2 = bmesh.new(); m = len(pts) // 2
        for s in (-1, 1):
            vs = [b2.verts.new((s * (spread if i % 2 else spread * .4), y, z)) for i, (y, z) in enumerate(pts)]
            for i in range(m - 1): b2.faces.new((vs[i], vs[i + 1], vs[m + i + 1], vs[m + i]) if s > 0 else (vs[m + i], vs[m + i + 1], vs[i + 1], vs[i]))
        return finish('fin', b2, [fin], smooth=False)
    k = 13
    parts.append(blade([(-.06 + .15 * i / (k - 1), .045 - .012 * i / k) for i in range(k)] + [(-.045 + .16 * i / (k - 1), .078 - .02 * abs(i / k - .3) - .016 * i / k) for i in range(k)]))
    parts.append(blade([(.07 + .05 * i / (k - 1), -.036 + .014 * i / k) for i in range(k)] + [(.085 + .055 * i / (k - 1), -.062 + .025 * i / k) for i in range(k)]))
    parts.append(blade([(.175, -.012 + .024 * i / (k - 1)) for i in range(k)] + [(.232 - .022 * (1 - abs(2 * i / (k - 1) - 1)), -.05 + .1 * i / (k - 1)) for i in range(k)]))
    for s in (-1, 1):
        e = lathe('eye', [(0, .0042), (.003, .0035), (.0052, .001), (.0056, 0)], eye, 20); e.location = (s * .0118, -.172, .012); e.rotation_euler = (0, s * pi / 2, 0); parts.append(e)
        f = blade([(-.098 + .001 * i, -.012 - .0016 * i) for i in range(k)] + [(-.06 + .003 * i, -.002 - .004 * i) for i in range(k)]); f.location = (s * .026, 0, 0); f.rotation_euler = (0, 0, -s * .5); parts.append(f)
    kit.select(parts); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    join('fish', parts)


@model('gallery', 'target gallery', 'bottle, tin_duck, balloon, plate: origin in the middle, seen from the front. rail: one metre to the front, stretched by the game. post: middle.')
def gallery():
    glass = kit.material('g_bottle', (.045, .10, .035), .06, Transmission_Weight=1.)
    h = -.14
    lathe('bottle', [(0, h), (.031, h), (.036, h + .005), (.0365, h + .02), (.0365, h + .155), (.034, h + .172), (.022, h + .2), (.0148, h + .222), (.0138, h + .255), (.0165, h + .257), (.0168, h + .272), (.0145, h + .276), (.0105, h + .276), (.0105, h + .222), (.030, h + .165), (.0325, h + .15), (.0325, h + .012), (0, h + .010)], glass, 56)
    tin, white, orange, black = kit.material('mg_tin', (.33, .32, .30), .5, .9), kit.material('mg_duck', (.55, .47, .27), .55, .2), kit.material('mg_bill', (.45, .15, .03), .5, .2), kit.material('mg_black', (.02, .018, .016), .5)
    # Pressed sheet: an outline in the plane X-Z, domed towards the shooter.
    pts = [(-.115, -.045), (-.095, -.07), (-.03, -.085), (.04, -.082), (.085, -.055), (.105, -.01), (.128, .012), (.092, .012), (.055, -.005), (.012, -.002), (-.02, .012), (-.032, .035), (-.03, .062), (-.045, .084), (-.072, .09), (-.095, .075), (-.1, .055), (-.09, .03), (-.085, .005), (-.108, -.02)]
    def duck_sheet(shrink, y, mat):
        cx, cz = -.005, -.02
        bm = bmesh.new()
        front = [bm.verts.new((cx + (x - cx) * shrink, y, cz + (z - cz) * shrink)) for x, z in pts]
        back = [bm.verts.new((x, y + .012, z)) for x, z in pts]
        bm.faces.new(front)
        for i in range(len(pts)):
            j = (i + 1) % len(pts); bm.faces.new((front[i], back[i], back[j], front[j]))
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
        return finish('sheet', bm, [mat])
    parts = [duck_sheet(.97, -.006, tin), duck_sheet(.93, -.0105, white)]
    bill = lathe('bill', [(0, 0), (.011, .002), (.008, .018), (0, .032)], orange, 20); bill.rotation_euler = (0, -pi / 2 + .15, 0); bill.location = (-.094, -.008, .062); bill.scale = (.6, .55, 1.); parts.append(bill)
    e = lathe('eye', [(.0055, 0), (.004, .0025), (0, .003)], black, 18); e.rotation_euler = (pi / 2, 0, 0); e.location = (-.071, -.0105, .066); parts.append(e)
    for i in range(3):
        parts.append(tube('wing', [(-.015 + .03 * i + .012 * t, -.0125, -.022 - .008 * i - .03 * t * t) for t in (0, .35, .7, 1)], [.0016, .0024, .0022, .0008], tin, 8))
    kit.select(parts); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    join('tin_duck', parts)
    rubber, cord = kit.material('mg_rubber', (.42, .36, .25), .42, Subsurface_Weight=.2), kit.material('mg_cord', (.3, .24, .15), .9)
    prof = [(0, .48)] + [(.4 * sin(a) * (1 - .12 * max(0, cos(pi - a)) ** 2), .02 + .46 * cos(a)) for a in [pi * i / 40 for i in range(1, 39)]] + [(.022, -.445), (.014, -.462), (.02, -.478), (.016, -.482), (0, -.47)]
    join('balloon', [lathe('balloon', prof, rubber, 72), tube('cord', [(.004 * sin(i), 0, -.47 - .03 * i) for i in range(16)], [.0016] * 16, cord, 6)])
    iron, ring_red = kit.material('mg_plate', (.58, .53, .42), .55, .3), kit.material('mg_plate_red', (.34, .03, .02), .55, .3)
    parts = []
    for i, (a, b) in enumerate(((0, .045), (.045, .095), (.095, .15), (.15, .21), (.21, .23))):
        bm = bmesh.new(); n = 64
        dome = lambda r: -.012 + .05 * (r / .23) ** 2 * .3
        c0 = [bm.verts.new((a * cos(2 * pi * k / n), dome(a), a * sin(2 * pi * k / n))) for k in range(n)] if a else [bm.verts.new((0, dome(0), 0))]
        c1 = [bm.verts.new((b * cos(2 * pi * k / n), dome(b), b * sin(2 * pi * k / n))) for k in range(n)]
        for k in range(n):
            j = (k + 1) % n; bm.faces.new((c0[k], c0[j], c1[j], c1[k]) if a else (c0[0], c1[j], c1[k]))
        parts.append(finish('ring', bm, [ring_red if i % 2 == 0 else iron]))
    disc = lathe('back', [(0, 0), (.23, 0), (.232, .002), (.232, .006), (.23, .008), (0, .008)], tin, 64); disc.rotation_euler = (-pi / 2, 0, 0); disc.location = (0, .004, 0); parts.append(disc)
    kit.select(parts); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    join('plate', parts)
    wood = kit.material('mg_grey_wood', (.17, .145, .115), .88)
    box('rail', (.09, 1., .05), (0, 0, 0), wood, .006)
    o = box('post', (.10, .10, 1.3), (0, 0, 0), wood, .009)
    for v in o.data.vertices:
        # Set by hand and never quite square.
        v.co.x += .006 * sin(v.co.z * 5.1); v.co.y += .005 * cos(v.co.z * 4.3)


def main():
    asked = [a for a in sys.argv[1:] if not a.startswith('-')] or list(MODELS)
    os.makedirs(AREA, exist_ok=True)
    path = os.path.join(AREA, 'catalog.json')
    catalog = {r['name']: r for r in json.load(open(path))} if os.path.exists(path) else {}
    for name in asked:
        make, tags, notes = MODELS[name]
        kit.reset()
        make()
        objs = [o for o in bpy.context.scene.objects if o.type == 'MESH']
        kit.export('minigames/' + name, objs)
        catalog[name] = dict(name=name, tags=tags.split(), notes=notes, parts=sorted(o.name for o in objs), tris=kit.tris(objs))
        if '--preview' in sys.argv:
            for i, o in enumerate(objs[:9]):
                o.location = ((i % 3) * .12 * (6 if name == 'gallery' else 3 if name == 'fishing' else 1), (i // 3) * .12 * (6 if name == 'gallery' else 1), o.location.z)
            for o in objs[9:]:
                bpy.data.objects.remove(o)
            kit.preview('minigame_' + name, objs[:9])
    json.dump([catalog[k] for k in sorted(catalog)], open(path, 'w'), indent=1)


main()
