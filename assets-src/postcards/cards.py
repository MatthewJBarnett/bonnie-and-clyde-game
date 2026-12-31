"""Pictures for waiting: our own houses, cars and trees photographed in Blender, then printed like a snapshot of the thirties (printing.py).
Run: BC_THREADS=2 tools/blender.sh assets-src/postcards/cards.py [id ..] [quick]     raw pictures go to .tmp/postcards, prints to Content/Data/UI/still_<id>.png
BC_ART_ROOT: the checkout that holds SourceArt, when this one does not."""
import math, os, random, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.dirname(os.path.dirname(HERE)); ROOT = os.environ.get('BC_ART_ROOT', REPO)
sys.path[:0] = [os.path.join(ROOT, 'assets-src', 'buildings'), os.path.join(ROOT, 'assets-src', 'lib'), HERE]
os.chdir(ROOT)
import bpy
from mathutils import Euler, Matrix, Vector
import assemble as A, bk
ART = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt'); RAW = os.path.join(REPO, '.tmp', 'postcards'); os.makedirs(RAW, exist_ok=True); bk.SHOTS = RAW
SIZE = (1536, 1024)
_models = {}


def model(path):
    """A GLB once; every further one shares its meshes. Collision shells and lighter versions stay out."""
    if path not in _models:
        before = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(ART, path + '.glb')); new = [o for o in bpy.data.objects if o not in before]
        bpy.context.view_layer.update(); parts = [(o.data, o.matrix_world.copy()) for o in new if o.type == 'MESH' and not o.name.startswith('UCX')]
        if path.startswith('nature'):                                         # their vertex colours hold wind and shade for the game, no paint
            for data, _ in parts:
                for q in data.color_attributes: q.data.foreach_set('color', [1.] * (len(q.data) * 4))
        for o in new: bpy.data.objects.remove(o, do_unlink=True)
        _models[path] = parts
    return _models[path]


def put(path, x, y, turn=0., z=0., size=1., lean=0.):
    """turn: 0 looks along -Y (towards the camera side of a street), degrees against the clock."""
    m = Matrix.Translation((x, y, z)) @ Euler((math.radians(lean), 0, math.radians(turn))).to_matrix().to_4x4() @ Matrix.Scale(size, 4)
    for data, at in model(path): o = bpy.data.objects.new('p', data); o.matrix_world = m @ at; bpy.context.collection.objects.link(o)


def earth(color, z=0., size=400., hills=0., seed=1, ruts=None):
    """Bare ground with a little swell, and hills at the horizon when asked. ruts: y of roads along x, each a pair of wheel tracks."""
    n = 160; r = random.Random(seed); ph = [(r.uniform(.6, 2.6) / 90, r.uniform(0, 6.28), r.uniform(0, 6.28)) for _ in range(9)]; vs, fs = [], []
    for i in range(n + 1):
        for j in range(n + 1):
            x, y = [(k / n - .5) * abs(k / n - .5) * 4 * size for k in (i, j)]; d = math.hypot(x, y); h = .05 * math.sin(x * 1.3 + y * .7) * math.sin(y * .9) * min(1, max(0, d - 14) / 10)
            h += hills * max(0, min(1, (d - 90) / 260)) ** 1.5 * (.55 + .5 * sum(math.sin(f * (x * math.cos(a) + y * math.sin(a)) + b) for f, a, b in ph) / 4); vs.append((x, y, z - .02 + h))
    for i in range(n):
        for j in range(n): a = i * (n + 1) + j; fs.append((a, a + n + 1, a + n + 2, a + 1))
    me = bpy.data.meshes.new('earth'); me.from_pydata(vs, [], fs); me.shade_smooth(); ob = bpy.data.objects.new('earth', me); bpy.context.collection.objects.link(ob)
    mt = bpy.data.materials.new('earth'); mt.use_nodes = True; t = mt.node_tree; b = t.nodes['Principled BSDF']; b.inputs['Roughness'].default_value = .95
    c = t.nodes.new('ShaderNodeTexCoord'); a_, b_ = [t.nodes.new('ShaderNodeTexNoise') for _ in range(2)]; mix = t.nodes.new('ShaderNodeMix'); mix.data_type = 'RGBA'; bump = t.nodes.new('ShaderNodeBump')
    for q, s, d in ((a_, .35, 8), (b_, 9., 6)): q.inputs['Scale'].default_value = s; q.inputs['Detail'].default_value = d; t.links.new(c.outputs['Object'], q.inputs['Vector'])
    mix.inputs[6].default_value = (*[v * .34 for v in color], 1); mix.inputs[7].default_value = (*[min(1, v * 1.15) for v in color], 1); con = t.nodes.new('ShaderNodeMapRange'); con.inputs[1].default_value, con.inputs[2].default_value = .36, .66; t.links.new(a_.outputs[0], con.inputs[0]); t.links.new(con.outputs[0], mix.inputs[0]); last = mix.outputs[2]
    if ruts:
        def m(op, a, b=0.): q = t.nodes.new('ShaderNodeMath'); q.operation = op; [t.links.new(v, q.inputs[i]) if hasattr(v, 'links') else setattr(q.inputs[i], 'default_value', v) for i, v in enumerate((a, b))]; return q.outputs[0]
        sep = t.nodes.new('ShaderNodeSeparateXYZ'); t.links.new(c.outputs['Object'], sep.inputs[0]); wob = m('MULTIPLY', m('SINE', m('MULTIPLY', sep.outputs[0], .11)), .5); depth = 0.
        for y0 in ruts:
            for off, wide, strong in ((0, .16, 1.), (.27, .10, .7), (-.35, .09, .6)):
                e = m('SUBTRACT', m('ABSOLUTE', m('SUBTRACT', m('ADD', sep.outputs[1], wob), y0 + off)), .71); g = m('MULTIPLY', m('EXPONENT', m('MULTIPLY', m('POWER', m('DIVIDE', m('ABSOLUTE', e), wide), 2.), -1.)), strong); depth = m('MAXIMUM', depth, g)
        dark = t.nodes.new('ShaderNodeMix'); dark.data_type = 'RGBA'; dark.inputs[7].default_value = (*[v * .30 for v in color], 1); t.links.new(m('MULTIPLY', depth, m('ADD', con.outputs[0], .25)), dark.inputs[0]); t.links.new(last, dark.inputs[6]); last = dark.outputs[2]
    t.links.new(last, b.inputs['Base Color'])
    bump.inputs['Strength'].default_value = .5; bump.inputs['Distance'].default_value = .03; t.links.new(b_.outputs[0], bump.inputs['Height']); t.links.new(bump.outputs[0], b.inputs['Normal']); me.materials.append(mt)


def trees(names, spots, seed=2):
    r = random.Random(seed)
    for x, y in spots: put('nature/' + r.choice(names), x, y, r.uniform(0, 360), size=r.uniform(.8, 1.15))


def belt(names, y, x0, x1, step, deep=9., seed=3):
    r = random.Random(seed); x = x0; out = []
    while x < x1: out.append((x + r.uniform(-1, 1), y + r.uniform(0, deep))); x += step * r.uniform(.6, 1.4)
    trees(names, out, seed)


def weeds(names, n, area, seed=4, keep=None):
    r = random.Random(seed)
    for _ in range(n):
        x, y = r.uniform(area[0], area[2]), r.uniform(area[1], area[3])
        if not keep or keep(x, y): put('nature/' + r.choice(names), x, y, r.uniform(0, 360), size=r.uniform(.7, 1.3))


def across(T, houses, x, y=-18.5, z=0.):
    """The other side of the street, so that it does not end in a plain. y: its fronts."""
    for a in houses: T(a, x + a.W / 2, y - a.D / 2, z, 180); x += a.W
    return x


def row(T, S, houses, road='tar', slot='concrete', steps=None):
    x = 0
    for i, a in enumerate(houses): dz = (steps or [0] * 9)[i]; T(a, x + a.W / 2, a.D / 2, dz); x += a.W
    return x


# ---------------------------------------------------------------- the cards: each sets a scene and returns eye, look, lens
def dallas(S, T):
    w = row(T, S, [A.dallas_dry_goods(), A.dallas_hardware(), A.dallas_drugs(), A.dallas_palace(), A.dallas_hotel()]); A.walk(S, -3, w + 3); S.light((38, 215))
    for n, x, y, t in (('ford_v8_b400', 13.5, -5.7, 90), ('ford_model_a', 20.5, -5.7, 90), ('plymouth', 34, -5.7, 90), ('truck_flatbed', 27, -9.6, 90), ('ford_model_t', 16, -12, -90)): put('vehicles/' + n, x, y, t, -.15)
    e = across(T, [A.joplin_saloon(), A.dallas_bank(), A.dallas_hardware(), A.dallas_hotel(), A.dallas_dry_goods()], 14, -20.5); across(T, [A.dallas_hotel()], w + 16, -4); A.walk(S, w + 14, w + 40)
    return (1.5, -14.2, 2.1), (27, -4.5, 6.4), 25

def west_dallas(S, T):
    for i, (f, x, y) in enumerate(((A.shack_house, 0, 0), (A.shotgun_house, 11, 1), (A.shack_house, 21, 0), (A.shotgun_house, 32, 2))): T(f(), x, y)
    earth((.50, .47, .42), ruts=[-7.6]); S.light((34, 235)); put('vehicles/ford_model_t', 5.4, -6.5, 62); weeds(['weed_ragweed', 'weed_dead_stalks', 'grass_dust'], 90, (-12, -7, 40, 9), keep=lambda x, y: y > -2.6 or y < -6); trees(['tree_mesquite_mature', 'tree_dead_oak'], [(-9, 12), (16, 16), (43, 13)])
    return (-10, -11.5, 1.5), (9, 0, 2.7), 28

def joplin(S, T):
    x = 0
    for a, dz in ((A.joplin_white(), 0), (A.joplin_drugs(), .5), (A.joplin_saloon(), 1.0), (A.joplin_bank(), 1.6)): T(a, x + a.W / 2, a.D / 2, dz); A.walk(S, x, x + a.W, z=dz, road='brick_road', deep=1.8, lane=dz == 0); x += a.W
    S.light((36, 232)); put('vehicles/chevrolet_confederate', 9, -6.2, 90, -.15); put('vehicles/ford_model_a', 17.5, -6.2, 90, -.15); put('vehicles/plymouth', 13, -11.5, -90, -.15)
    across(T, [A.dallas_dry_goods(), A.joplin_drugs(), A.dallas_hardware(), A.joplin_white()], 6, -19.5); belt(['tree_post_oak_mature', 'tree_pecan_mature'], -20, x + 6, x + 40, 6, 24); return (-8, -13.0, 2.0), (18, -4.2, 5.0), 25

def gibsland(S, T):
    T(A.church()); earth((.36, .17, .09), hills=6, ruts=[-11.]); S.light((40, 228)); belt(['tree_loblolly_mature', 'tree_loblolly_old', 'tree_loblolly_young'], 17, -46, 52, 5.5, 16); trees(['tree_live_oak_old'], [(-16, 5)]); put('vehicles/ford_model_a', 8.6, -6, 25)
    weeds(['fern_sword', 'grass_meadow_a', 'weed_dock', 'fern_lady'], 110, (-24, -9, 24, 12), keep=lambda x, y: abs(x) > 6 or y > 9); return (-13, -23, 1.6), (0, 0, 6.6), 27

def boise_city(S, T):
    T(A.farm_house()); T(A.shack_house(), 17, 8); earth((.46, .33, .21), ruts=[-10.5]); S.light((30, 245), haze=3.); trees(['tree_dead_plains', 'tree_dead_plains'], [(-9, 3), (11, -1)]); weeds(['tumbleweed_a', 'tumbleweed_b', 'weed_dead_stalks', 'shrub_dead'], 60, (-26, -13, 34, 14), keep=lambda x, y: abs(x) > 6 or abs(y) > 7)
    put('vehicles/truck_flatbed', 9.5, -8, 118); return (-13, -18.5, 1.3), (4, 0, 4.0), 29

def grapevine(S, T):
    w = row(T, S, [A.joplin_drugs(), A.joplin_white(), A.dallas_hardware()]); A.walk(S, -3, w + 3, road='dirt', slot='concrete'); earth((.42, .31, .20), -.17); S.light((33, 225)); trees(['tree_pecan_mature', 'tree_live_oak_mature'], [(-8, 7), (w + 9, 6)])
    put('vehicles/ford_model_a', 6.5, -6, 78, -.15); put('vehicles/ford_model_t', 13, -6, 82, -.15); put('vehicles/truck_flatbed', 20, -6.2, 86, -.15); put('vehicles/ford_model_a', 17, -12, -88, -.15)
    across(T, [A.joplin_white(), A.dallas_dry_goods(), A.joplin_drugs()], 8, -20); belt(['tree_pecan_mature', 'tree_live_oak_mature'], -16, w + 14, w + 44, 7, 22); return (-7.5, -13.2, 1.8), (13, -4.4, 4.4), 26

def the_road(S, T):
    T(A.tourist_court(), 0, 4); earth((.42, .32, .21), hills=9, ruts=[-9.]); S.light((28, 240)); put('vehicles/ford_v8_b400', -1.5, -7.5, 72); trees(['tree_cottonwood_mature', 'tree_post_oak_old'], [(-15, 9), (17, 12), (24, 3)]); weeds(['grass_bluestem_a', 'grass_dust', 'sunflower_wild'], 120, (-26, -4, 30, 14), keep=lambda x, y: abs(x) > 12)
    return (-10.5, -15.5, 1.2), (1, 0, 3.3), 30

def hideout(S, T):
    T(A.joplin_hideout()); earth((.33, .27, .19), hills=10, ruts=[-9.5]); S.light((36, 222)); trees(['tree_post_oak_mature', 'tree_pecan_old'], [(-11, 9), (13, 10), (20, 2)]); put('vehicles/ford_v8_b400', 3.2, -8, 30); weeds(['grass_meadow_a', 'weed_dock', 'grass_short_a'], 80, (-18, -5, 20, 9), keep=lambda x, y: abs(x) > 6)
    return (-10.5, -15, 1.3), (0, 0, 4.0), 28

def depot(S, T):
    T(A.depot()); T(A.Asm('p').add(A._canopies()), 0, -9.5); earth((.30, .26, .21), -.02); S.light((34, 226)); put('vehicles/truck_mail', -15, -3, 105); return (-17, -15, 1.6), (1, 0, 3.9), 26

def courthouse(S, T):
    T(A.courthouse()); earth((.36, .31, .22), -.02); S.light((40, 224)); trees(['tree_pecan_old', 'tree_live_oak_mature'], [(-21, -9), (22, -6), (-27, 8), (30, 6)]); put('vehicles/ford_police', -9, -20, 100); return (-24, -39, 1.8), (0, 0, 9.5), 30


CARDS = [dallas, west_dallas, joplin, gibsland, boise_city, grapevine, the_road, hideout, depot, courthouse]


def shoot(f, quick):
    _models.clear(); t = time.time(); S, T = A.scene(f.__name__); eye, look, lens = f(S, T); size = (768, 512) if quick else SIZE
    S.shot('postcard_' + f.__name__, eye, look, lens, size, 10 if quick else 16); return time.time() - t


if __name__ == '__main__':
    want = [a for a in sys.argv[1:] if a != 'quick']; quick = 'quick' in sys.argv
    for f in CARDS:
        if want and f.__name__ not in want: continue
        print(f.__name__, round(shoot(f, quick)), 's', flush=True)
    # Printing needs no Blender: python3 assets-src/postcards/printing.py
