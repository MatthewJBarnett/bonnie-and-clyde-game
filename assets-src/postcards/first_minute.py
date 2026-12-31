"""The first minute of the Grapevine game as one row of pictures, to judge whether light, colour, letters and photographs are of one hand.
1  BC_ART_ROOT=<checkout with SourceArt> tools/blender.sh assets-src/postcards/first_minute.py [title town walk] [quick]    three views in Blender, to .tmp/postcards/first_<name>.jpg
2  python3 assets-src/postcards/first_sheet.py    draws the interface over them as BCUI does, writes docs/unreal/shots/art/first_minute.jpg
Blender, not the engine: houses, cars, people and the direction of the sun are ours; air, exposure and the ground are not those of the game."""
import math, random, sys
import cards as K
from cards import A, bpy, put, earth, trees, belt, across, row, Vector
import os
sys.path[:0] = [os.path.join(K.REPO, 'assets-src', d) for d in ('people', 'cast', 'characters')]


def person(who, clip, x, y, face, at=1., z=0.):
    """One of our people in a moment of a clip. face: degrees, 0 looks along -Y."""
    import anim, check, acts
    from mathutils import Matrix
    check.ART = os.path.join(K.ART, 'cast' if who == 'clyde' else 'characters')
    if clip in check.P: a = check.Actor(who, clip, (x, y), face); check.skins(); return a
    rig = person.rig = getattr(person, 'rig', None) or anim.Rig()
    Q, H, loop = (acts.bake if clip in acts.CLIPS else anim.bake)(clip, rig); k = min(len(H) - 1, int(at * anim.FPS)); a = check.Actor(who, 'rest'); B = a.arm.pose.bones
    sc = a.H['hips'].z / rig.hipz
    for b, q in Q.items():
        if b in B: B[b].rotation_mode = 'QUATERNION'; B[b].rotation_quaternion = q[k]
    B['hips'].location = H[k] * sc; a.arm.rotation_mode = 'XYZ'; a.arm.rotation_euler.z += math.radians(face); a.arm.location.x += x; a.arm.location.y += y; a.arm.location.z += z; bpy.context.view_layer.update()
    if hasattr(a, 'hat'): a.hat.matrix_world = a.arm.matrix_world @ B['hat'].matrix @ Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))
    check.skins(); return a


def bank():
    b = A.joplin_bank()
    for r in b.rows:
        if r['piece'] == 'carved_miners_state_bank': r['piece'] = 'carved_home_bank_of_grapevine'
    return b


def mark(name, x, y, along, across, turn):
    """A stain on the ground: the picture of a decal on a sheet just above it."""
    m = bpy.data.materials.get(name)
    if not m:
        m = bpy.data.materials.new(name); m.use_nodes = True; t = m.node_tree; b = t.nodes['Principled BSDF']; i = t.nodes.new('ShaderNodeTexImage'); i.image = bpy.data.images.load(os.path.join(K.ART, 'materials', 'decals', name, name + '_basecolor.png')); t.links.new(i.outputs[0], b.inputs['Base Color']); t.links.new(i.outputs[1], b.inputs['Alpha']); b.inputs['Roughness'].default_value = .55
    me = bpy.data.meshes.new(name); w, h = across / 2, along / 2; me.from_pydata([(-h, -w, 0), (h, -w, 0), (h, w, 0), (-h, w, 0)], [], [(0, 1, 2, 3)]); uv = me.uv_layers.new(); uv.data.foreach_set('uv', [0, 0, 0, 1, 1, 1, 1, 0]); me.materials.append(m)
    o = bpy.data.objects.new(name, me); o.location = (x, y, -.012); o.rotation_euler.z = math.radians(turn); bpy.context.collection.objects.link(o)


def street(S, T, sun, haze):
    """Main Street, +X is east. The bank stands on the north side; its fronts look south."""
    w = row(T, S, [A.joplin_drugs(), bank(), A.joplin_white(), A.dallas_hardware()]); A.walk(S, -3, w + 3, road='dirt', slot='concrete'); earth((.42, .31, .20), -.055, ruts=[-7.4, -11.4]); S.light(sun, haze=haze)
    across(T, [A.joplin_white(), A.joplin_drugs(), A.dallas_dry_goods(), A.joplin_white()], 4, -18.5); trees(['tree_pecan_mature', 'tree_live_oak_mature'], [(-9, 8), (w + 10, 6)]); belt(['tree_pecan_mature', 'tree_live_oak_mature'], -14, w + 14, w + 46, 7, 22)
    q = random.Random(5)
    for _ in range(16): mark('decal_stain_oil', q.uniform(0, 32), q.choice((-5.6, -5.9, -14.9, -15.3)) + q.uniform(-.3, .3), q.uniform(.7, 1.5), q.uniform(.6, 1.1), q.uniform(-30, 30))
    for _ in range(5): mark('decal_stain_water', q.uniform(0, 32), q.choice((-4.4, -16.5)), q.uniform(2, 3.8), 1.1, q.uniform(-5, 5))
    for _ in range(11): put('buildings/' + q.choice(('horse_dung', 'horse_dung_old', 'horse_dung_old')), q.uniform(3, 30), q.uniform(-14, -6.5), q.uniform(0, 360), -.03)
    for _ in range(14): put('nature/' + q.choice(('straw_scatter', 'litter_leaves_sparse', 'stones_gravel')), q.uniform(0, 34), q.choice((-3.9, -17.)) + q.uniform(-.25, .25), q.uniform(0, 360), -.06)
    for data in bpy.data.meshes:
        if data.name.startswith('horse_dung'): [c.data.foreach_set('color', [1.] * (len(c.data) * 4)) for c in data.color_attributes]
    for n, x, y, t in (('ford_v8_b400', 21, -5.9, 84), ('truck_flatbed', 30, -6., 88), ('ford_model_t', 27, -15.6, -86)): put('vehicles/' + n, x, y, t, -.07)
    return w


def title(S, T):
    street(S, T, (7, 58), 1.6); put('vehicles/ford_model_a', 13, -13.2, -90, -.07); person(KEEPER, 'stand', 9.5, -17.6, 20)
    return (-7, -11.2, 1.5), (13, -14.9, 1.35), 44

def town(S, T):
    street(S, T, (41, 96), 1.); person('knuckles_doyle', 'stand', 17, -2.0, 200); return (-6, -15.5, 6.2), (14, -2, 3.2), 33

def walk(S, T):
    street(S, T, (41, 96), 1.); person('clyde', 'walk', 5.6, -15.5, 180 - 38); person(PASSER, 'stand', 12.5, -17.4, -70); return (3.4, -18.1, 1.95), (12.5, -4, 2.6), 27


KEEPER, PASSER = 'man_town_3', 'woman_town'
if __name__ == '__main__':
    import time
    want = [a for a in sys.argv[1:] if a != 'quick']; quick = 'quick' in sys.argv; K.CARDS = [title, town, walk]; K.SIZE = (1152, 748)
    for f in K.CARDS:
        if want and f.__name__ not in want: continue
        K._models.clear(); t = time.time(); S, T = A.scene('first_' + f.__name__); eye, look, lens = f(S, T)
        S.shot('first_' + f.__name__, eye, look, lens, (576, 374) if quick else (1152, 748), 10 if quick else 24, 1.75 if f is title else .75); print(f.__name__, round(time.time() - t), 's', flush=True)
