"""Things at arm's length, from the files the game imports, seen from where its camera is. Judges models and materials; light, skin and glass of Unreal are others.
    tools/blender.sh assets-src/environment/look_close.py <folder for the pictures> <car|gun|face|money>[:which] ...      BC_SOURCEART: where the art is"""
import bpy, math, os, sys
from mathutils import Matrix, Vector as V, Quaternion
HERE = os.path.dirname(os.path.abspath(__file__))
ART = os.environ.get('BC_SOURCEART') or os.path.join(HERE, '../../unreal/BonnieClyde/SourceArt')
CAST = os.environ.get('BC_CAST') or os.path.join(ART, 'cast')   # Bonnie is on a branch of her own
SIZE, SAMPLES = (960, 540), int(os.environ.get('BC_SAMPLES', 40))

def world(noon=True, strength=1.):
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene; s.render.engine = 'CYCLES'; c = s.cycles
    c.samples = SAMPLES; c.use_denoising = True; c.use_adaptive_sampling = True; c.max_bounces = 6; c.transparent_max_bounces = 24; s.render.use_persistent_data = True
    s.render.threads_mode = 'FIXED'; s.render.threads = int(os.environ.get('BC_THREADS') or 3)
    s.render.resolution_x, s.render.resolution_y = SIZE; s.render.image_settings.file_format = 'JPEG'; s.render.image_settings.quality = 92
    s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; b = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND')
    b.inputs[0].default_value = (.30, .44, .70, 1) if noon else (.9, .8, .62, 1); b.inputs[1].default_value = (1.1 if noon else .12) * strength
    if noon:
        d = bpy.data.lights.new('sun', 'SUN'); d.energy = 5; d.angle = .01; d.color = (1, .95, .87); o = bpy.data.objects.new('sun', d); s.collection.objects.link(o); o.rotation_euler = (math.radians(22), math.radians(14), 0)
        flat('ground', 60, (0, 0, 0), (.30, .23, .155))
        for i in range(9): block((-9.5 if i % 2 else 9.5, -8 - 6 * (i // 2) * 1.2, 2.6), (5, 6.8, 5.2 + i % 3), ((.35, .13, .09), (.55, .5, .42), (.3, .33, .28))[i % 3])
    return s
def mat(n, c, r=.9):
    m = bpy.data.materials.new(n); m.use_nodes = True; p = next(x for x in m.node_tree.nodes if x.type == 'BSDF_PRINCIPLED'); p.inputs['Base Color'].default_value = (*c, 1); p.inputs['Roughness'].default_value = r; return m
def flat(n, size, at, c): bpy.ops.mesh.primitive_plane_add(size=size, location=at); bpy.context.object.data.materials.append(mat(n, c))
def block(at, dim, c): bpy.ops.mesh.primitive_cube_add(size=1, location=at); o = bpy.context.object; o.scale = dim; o.data.materials.append(mat('b', c))
def lamp(at, power, size=.25, color=(1, .74, .46)):
    d = bpy.data.lights.new('l', 'AREA'); d.energy = power; d.size = size; d.color = color; o = bpy.data.objects.new('l', d); bpy.context.collection.objects.link(o); o.location = at; return o
def load(path):
    before = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=path); out = [o for o in bpy.data.objects if o not in before]
    for o in list(out):
        if o.name.startswith('UCX') or o.name.startswith('rig_marker') or o.name.startswith('Icosphere'): out.remove(o); bpy.data.objects.remove(o)
    return out
def shoot(out, eye, to, fov, roll=0.):
    s = bpy.context.scene; d = bpy.data.cameras.new('c'); o = bpy.data.objects.new('c', d); s.collection.objects.link(o); d.angle = math.radians(fov); d.clip_start = .05; o.location = eye
    o.rotation_euler = (V(to) - V(eye)).to_track_quat('-Z', 'Y').to_euler(); s.camera = o; s.render.filepath = out; bpy.ops.render.render(write_still=True); print('wrote', out, flush=True)

def glassy():
    """Glass of a glTF without transmission is a white wall here."""
    for m in bpy.data.materials:
        if m.name.split('.')[0] in ('glass',):
            p = next(x for x in m.node_tree.nodes if x.type == 'BSDF_PRINCIPLED'); p.inputs['Alpha'].default_value = .10; p.inputs['Roughness'].default_value = .02; p.inputs['Base Color'].default_value = (.5, .55, .5, 1)
def car(out, name):
    name, _, high = name.partition('/')   # high: centimetres of the eye over the hips
    s = world(); s.view_settings.exposure = .3; load('%s/vehicles/%s.glb' % (ART, name)); glassy(); hip = bpy.data.objects['seat_0'].matrix_world.translation; eye = hip + V((0, -.13, float(high or 69) * .01))
    shoot(out + '_1st.jpg', eye, eye + V((0, -1, -.09 if high else -.16)), 92)
    if high: return
    shoot(out + '_right.jpg', eye, eye + V((-1, -.75, -.35)), 92); shoot(out + '_dials.jpg', eye, eye + V((-.18, -1, -.75)), 55); shoot(out + '_back.jpg', eye, eye + V((-.5, 1, -.3)), 92)

def person(path, clip, t=.4):
    p = load(path); arm = next(o for o in p if o.type == 'ARMATURE'); q = load('%s/characters/anim/%s.glb' % (ART, clip)); a2 = next(o for o in q if o.type == 'ARMATURE'); act = a2.animation_data.action
    names = [b.name for b in arm.data.bones]; src = {b.name: b for b in a2.data.bones}; s = bpy.context.scene; f = act.frame_range; s.frame_set(int(f[0] + (f[1] - f[0]) * t)); bpy.context.view_layer.update()
    # Pose by the turn against each skeleton's own rest, as the game does for skeletons of other heights.
    for b in arm.pose.bones:
        if b.name in src: b.rotation_mode = 'QUATERNION'; b.rotation_quaternion = a2.pose.bones[b.name].matrix_basis.to_quaternion()
    if 'hips' in src: arm.pose.bones['hips'].location = a2.pose.bones['hips'].location
    for o in q: o.hide_render = True
    bpy.context.view_layer.update(); return p, arm
def face(out, path, clip, t, noon):
    s = world(noon); s.view_settings.exposure = .6 if noon else 1.6; p, arm = person(path, clip, t)
    if noon: pass
    else: block((0, 2.2, 1.6), (6, .1, 3.2), (.62, .55, .42)); lamp((.5, -.7, 2.7), 28, .3); w = lamp((-2.6, -1.4, 1.7), 60, 1.2, (.75, .86, 1)); w.rotation_euler = (V((0, 0, 1.5)) - w.location).to_track_quat('-Z', 'Y').to_euler()
    for o in p:
        k = getattr(o.data, 'shape_keys', None) if o.type == 'MESH' else None
        if k:
            for n, v in (('vis_aa', .55), ('jaw_open', .15)):
                if n in k.key_blocks: k.key_blocks[n].value = v
    h = arm.matrix_world @ arm.pose.bones['head'].head; eye = h + V((.35, -1.45, .06)); shoot(out + '.jpg', eye, h + V((0, 0, -.06)), 34); shoot(out + '_near.jpg', h + V((.18, -.62, .06)), h + V((0, 0, .06)), 34)
def hands(arm, s):
    m = arm.matrix_world; at = lambda n: m @ arm.pose.bones[n].head; return at('hand_' + s), at('finger2_' + s), at('finger1_' + s), at('finger4_' + s)
def quat(x=None, z=None, y=None):
    """Axes of a frame as columns. Blender is right-handed and Unreal is not: the third axis comes from the caller."""
    return Matrix((x, y, z)).transposed()
GRIPS = dict(revolver=((.6, 0, 0), 6, (26, 40, 60, 62, 62)), shotgun=((-1.5, 0, 1), 28, (34, 36, 52, 54, 54)), thompson=((.4, 0, .3), 14, (26, 40, 60, 62, 62)))
def gun(out, path, name, clip):
    s = world(); s.view_settings.exposure = .6; p, arm = person(path, clip, .5); shift, pitch, bend = GRIPS[name]
    # Rest shape of the hand: Z to the fingertips, X to the thumb, Y out of the palm (BCWeaponGrip.cpp).
    w, mid, a, b = hands(arm, 'r'); z = (mid - w).normalized(); x = (a - b); x = (x - z * x.dot(z)).normalized(); y = z.cross(x) if False else x.cross(z); k = (mid - w).length / .109
    palm = w + (y * 3.0 + z * 7.5) * .01 * k; r = math.radians(pitch); fwd = x * 0 + z * math.cos(r) + x * math.sin(r); up = x * math.cos(r) - z * math.sin(r); right = fwd.cross(up)
    print(name, 'palm way', [round(v, 2) for v in y], 'barrel', [round(v, 2) for v in fwd])
    # A finger bends about the line across the palm.
    for i, n in enumerate(('thumb1', 'finger1', 'finger2', 'finger3', 'finger4')):
        for part in ((n[:-1] + j for j in '123') if n == 'thumb1' else (n, n + '_2', n + '_3')):
            pb = arm.pose.bones.get(part + '_r')
            if pb and n != 'thumb1': pb.matrix = Matrix.Translation(pb.head) @ Quaternion(arm.matrix_world.inverted().to_3x3() @ x * -1, math.radians(-bend[i])).to_matrix().to_4x4() @ Matrix.Translation(-pb.head) @ pb.matrix; bpy.context.view_layer.update()
    g = load('%s/weapons/%s.glb' % (ART, name)); root = next(o for o in g if o.name.split('.')[0] == name); own = root.matrix_world.copy()
    at = palm + (fwd * shift[0] + right * shift[1] + up * shift[2]) * .01
    # In Blender the model points its barrel along +X, its up is Z.
    frame = Matrix((fwd, up.cross(fwd), up)).transposed().to_4x4(); root.matrix_world = Matrix.Translation(at) @ frame
    h = arm.matrix_world @ arm.pose.bones['head'].head; face_ = V((0, -1, 0)); side = V((-1, 0, 0)); eye = h + face_ * .13 + V((0, 0, .09)); feet = V((h.x, h.y, 0))
    third = V((h.x, h.y, 1.64)) + side * .56 - face_ * 1.65; shoot(out + '_over.jpg', third, third + face_ * 5, 62)
    for o in p:
        if o.type == 'MESH' and (o.name.split('.')[0] in ('head',) or 'hair' in o.name or 'hat' in o.name): o.hide_render = True
    shoot(out + '_1st.jpg', eye, eye + face_ * 5 + V((0, 0, -.6)), 65); shoot(out + '_hand.jpg', at + V((-.35, -.18, .12)), at + fwd * .05, 48)
def money(out, _):
    s = world(False); s.view_settings.exposure = 1.6; lamp((.3, -.5, 2.4), 45); cage = load(ART + '/furniture/teller_cage.glb'); bpy.data.objects['drawer'].location.y += .0
    top = max((o.matrix_world @ V(c)).z for o in cage if o.type == 'MESH' for c in o.bound_box); print('cage top', top, {o.name: tuple(round(v, 2) for v in o.matrix_world.translation) for o in cage})
    d = bpy.data.objects['drawer']; c = bpy.data.objects['anchor_teller'].matrix_world.translation; m = d.matrix_world.translation; way = V((c.x - m.x, c.y - m.y, 0)).normalized(); d.location += d.parent.matrix_world.to_3x3().inverted() @ (way * .24) if d.parent else way * .24
    bpy.context.view_layer.update(); eye = V((c.x, c.y, 1.62)); shoot(out + '_drawer.jpg', eye + V((.18, 0, 0)), m + way * .15, 55); shoot(out + '_front.jpg', bpy.data.objects['anchor_customer'].matrix_world.translation + V((.25, 0, 1.62 - bpy.data.objects['anchor_customer'].matrix_world.translation.z)), V((m.x, m.y, 1.25)), 62)
    return cage
def pile(out, _):
    s = world(False); s.view_settings.exposure = 1.6; lamp((.3, -.5, 1.4), 22); block((0, 0, -.02), (3, 2, .04), (.24, .12, .06))
    for n, x, y in (('money_bag', -.34, .12), ('cash_bundle', .0, -.08), ('cash_pile', .26, .12), ('cash_loose', .05, .2), ('coins', -.08, -.18)):
        for o in load('%s/weapons/%s.glb' % (ART, n)):
            if not o.parent: low = min([(c.matrix_world @ V(k)).z for c in [o, *o.children_recursive] if c.type == 'MESH' for k in c.bound_box] or [0]); o.location += V((x, y, -low))
    shoot(out + '.jpg', (.0, -.75, .55), (0, .05, .05), 50)
if __name__ == '__main__':
    folder = sys.argv[1]; os.makedirs(folder, exist_ok=True)
    for job in sys.argv[2:]:
        kind, _, which = job.partition(':'); out = os.path.join(folder, job.replace(':', '_').replace('/', '_'))
        if kind == 'car': car(out, which)
        elif kind == 'gun': n, who = which.split('/'); gun(out, '%s/%s/body.glb' % (CAST, who) if os.path.exists('%s/%s/body.glb' % (CAST, who)) else '%s/cast/%s/body.glb' % (ART, who), n, 'aim_pistol' if n == 'revolver' else 'aim_rifle')
        elif kind == 'face': who, clip, t, light = which.split('/'); face(out, '%s/%s/body.glb' % (ART, who.replace('=', '/')), clip, float(t), light == 'noon')
        elif kind == 'pile': pile(out, which)
        elif kind == 'cage': money(out, which)
