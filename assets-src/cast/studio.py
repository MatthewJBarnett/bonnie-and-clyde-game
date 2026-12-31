"""A portrait studio for judging people: soft key from the front left, cool fill, rim light, neutral backdrop. Cycles only."""
import bpy, math, os, mathutils, kit
V = mathutils.Vector
VIEWS = {  # name: (target z as a fraction of height, distance m, azimuth degrees (0 front, + = the person's left), camera height above target m, lens mm)
 'front': (.922, 1.6, 0, 0, 150), 'three': (.922, 1.6, 35, .03, 150), 'side': (.922, 1.6, 90, 0, 150), 'back': (.922, 1.6, 180, .05, 150), 'eye': (.938, .62, 12, 0, 100), 'low': (.915, 1.5, -40, -.18, 140), 'bust': (.86, 2.3, 22, .02, 85),
 'chest': (.76, 1.9, 14, .05, 85), 'full': (.505, 5.2, 24, .1, 70), 'fullfront': (.505, 5.2, 0, .1, 70), 'fullback': (.505, 5.2, 205, .1, 70), 'fullside': (.505, 5.2, 90, .1, 70), 'legs': (.26, 2.9, 28, .1, 70), 'shoes': (.05, 1.5, 38, .5, 85), 'hand': (.60, 1.25, 50, .05, 170), 'bustback': (.84, 2.3, 205, .05, 100), 'mouth': (.897, .62, 8, 0, 110), 'face': (.930, 1.3, 20, -.02, 150)}

def setup(s, back=(.42, .41, .39), expo=0):
    s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'; s.view_settings.exposure = expo
    s.cycles.use_adaptive_sampling = True; s.cycles.adaptive_threshold = .02; s.cycles.max_bounces = 6; s.cycles.transparent_max_bounces = 24
    if not s.world.node_tree: s.world.use_nodes = True
    bg = next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.60, .68, .80, 1); bg.inputs[1].default_value = .16
    def area(n, loc, to, size, watts, col):
        d = bpy.data.lights.new(n, 'AREA'); d.shape = 'RECTANGLE'; d.size, d.size_y = size; d.energy = watts; d.color = col; o = bpy.data.objects.new(n, d); s.collection.objects.link(o); o.location = loc; o.rotation_euler = (V(to) - V(loc)).to_track_quat('-Z', 'Y').to_euler(); return o
    if os.environ.get('LIGHT') == 'day':  # LIGHT=day: a clear afternoon out of doors, one hard sun from the side: shows shapes and skin as the game does
        bg.inputs[0].default_value = (.52, .66, .92, 1); bg.inputs[1].default_value = .95; d = bpy.data.lights.new('sun', 'SUN'); d.energy = 5.2; d.angle = .0095; d.color = (1, .93, .82); o = bpy.data.objects.new('sun', d); s.collection.objects.link(o); o.rotation_euler = V((-1.0, 1.15, -1.0)).to_track_quat('-Z', 'Y').to_euler()
        area('ground', (0, -1.2, .1), (0, 0, 1.4), (3, 3), 26, (1, .88, .72)); back = (.36, .33, .27); s.view_settings.look = 'AgX - Medium High Contrast'; s.view_settings.exposure = expo - .85
    else: area('key', (1.5, -2.2, 2.55), (0, 0, 1.35), (.9, 1.3), 95, (1, .93, .84)); area('fill', (-2.6, -1.9, 1.5), (0, 0, 1.1), (1.8, 2.2), 26, (.80, .89, 1)); area('rim', (-1.5, 2.1, 2.4), (0, 0, 1.4), (.6, 1.6), 20, (1, .95, .88))
    m = kit.material('studio_back', back, .95); n, prof = 96, [(0, 0), (5, 0), (6, .15), (6.7, .6), (7, 1.4), (7, 9)]
    wall = kit.mesh('studio_back', [(r * math.cos(2 * math.pi * k / n), r * math.sin(2 * math.pi * k / n), z) for r, z in prof for k in range(n)], [(a * n + k, a * n + (k + 1) % n, (a + 1) * n + (k + 1) % n, (a + 1) * n + k) for a in range(len(prof) - 1) for k in range(n)], m)
    if os.environ.get('LIGHT') == 'day': wall.visible_shadow = wall.visible_diffuse = wall.visible_glossy = False  # the wall must not keep the sun and the sky away

def shoot(name, height, views, size=(640, 760), samples=40, out=None, head=None):
    """head: optional (x,y,z) the head views aim at"""
    s = bpy.context.scene; s.render.resolution_x, s.render.resolution_y = size; s.cycles.samples = samples; cam = bpy.data.cameras.new('cam'); c = bpy.data.objects.new('cam', cam); s.collection.objects.link(c); s.camera = c; fs = []
    for v in views:
        z, d, az, up, lens = VIEWS[v]; t = V((0, -.03, z * height)) if d > 1.61 or head is None else V((head[0], head[1], z * height)); a = math.radians(az); cam.lens = lens; cam.sensor_fit = 'VERTICAL'; cam.sensor_height = 36
        if v == 'eye': t.x += .015
        if v == 'mouth': t.x -= .0
        if v == 'hand': t = V((.40, -.12, z * height))
        c.location = t + V((math.sin(a) * d, -math.cos(a) * d, up)); c.rotation_euler = (t - c.location).to_track_quat('-Z', 'Y').to_euler()
        f = os.path.join(out or os.path.join(kit.ROOT, 'shots', 'blender'), f'{name}_{v}.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); fs.append(f)
    return fs

def sheet(files, path, cols=None, quality=90):
    from PIL import Image
    im = [Image.open(f).convert('RGB') for f in files]; w, h = im[0].size; cols = cols or len(im); rows = -(-len(im) // cols); S = Image.new('RGB', (w * cols, h * rows))
    for i, m in enumerate(im): S.paste(m, (i % cols * w, i // cols * h))
    S.save(path, quality=quality); return path
