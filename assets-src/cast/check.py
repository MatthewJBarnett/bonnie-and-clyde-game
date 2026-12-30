"""Looks at the exported file the way the game will: loads it fresh, poses it, renders it.
tools/blender.sh assets-src/cast/check.py <who> <pose> <views>    poses: stand walk aim sit rest; MORPH=smile,blink HAT=0"""
import sys, os, math, bpy, kit
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import studio; from mathutils import Matrix, Vector, Quaternion
who, pose, views = (sys.argv[1:] + ['clyde', 'stand', 'full'][len(sys.argv) - 1:])[:3]; env = os.environ.get
s = kit.reset(); studio.setup(s); d = os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'cast', who); bpy.ops.import_scene.gltf(filepath=os.path.join(d, 'body.glb')); arm = next(o for o in s.objects if o.type == 'ARMATURE'); arm.name = 'rig'
H = {b.name: arm.matrix_world @ b.head_local for b in arm.data.bones}; print('bones', len(H), 'meshes', sorted(o.name for o in s.objects if o.type == 'MESH' and o.parent == arm))
def turn(bone, axis, deg):
    """turns a bone about a world axis, on top of what its parents already do"""
    b = arm.pose.bones[bone]; bpy.context.view_layer.update(); m = arm.matrix_world @ b.matrix; c = m.translation.copy(); b.matrix = arm.matrix_world.inverted() @ (Matrix.Translation(c) @ Matrix.Rotation(math.radians(deg), 4, Vector(axis)) @ Matrix.Translation(-c) @ m); bpy.context.view_layer.update()
def point(bone, child, to):
    """points a bone in a world direction"""
    bpy.context.view_layer.update(); a = arm.matrix_world @ arm.pose.bones[bone].head; b = arm.matrix_world @ arm.pose.bones[child].head; q = (b - a).normalized().rotation_difference(Vector(to).normalized()); ax, an = q.to_axis_angle(); turn(bone, ax, math.degrees(an))
P = {'stand': dict(ual=(.16, -.02, -1), lal=(.06, -.22, -1), uar=(-.16, .02, -1), lar=(-.05, -.28, -1), ull=(.05, -.02, -1), lll=(.03, .04, -1), ulr=(-.07, .04, -1), llr=(-.05, .06, -1)),
     'walk': dict(ual=(.16, .38, -1), lal=(.08, -.10, -1), uar=(-.16, -.42, -1), lar=(-.02, -.80, -1), ull=(.05, -.48, -1), lll=(.03, .02, -1), ulr=(-.05, .25, -1), llr=(-.04, .75, -1)),
     'aim': dict(ual=(.25, -.85, -.55), lal=(-.55, -1, .28), uar=(-.55, -.55, -.55), lar=(.45, -1, .35), ull=(.10, -.25, -1), lll=(.06, .10, -1), ulr=(-.14, .18, -1), llr=(-.10, .22, -1)),
     'sit': dict(ual=(.2, -.35, -1), lal=(-.05, -1, -.2), uar=(-.2, -.35, -1), lar=(.05, -1, -.2), ull=(.12, -1, -.08), lll=(.03, -.12, -1), ulr=(-.12, -1, -.08), llr=(-.03, -.12, -1))}
if pose in P:
    q = P[pose]
    for s_ in 'lr': point('upper_leg_' + s_, 'lower_leg_' + s_, q['ul' + s_]); point('lower_leg_' + s_, 'foot_' + s_, q['ll' + s_])
    for s_ in 'lr': point('upper_arm_' + s_, 'lower_arm_' + s_, q['ua' + s_]); point('lower_arm_' + s_, 'hand_' + s_, q['la' + s_])
    for s_, sg in (('l', 1), ('r', -1)):
        f = (Vector((.10 * sg, -.10 if pose != 'aim' else -1, -1 if pose != 'aim' else .15))); point('hand_' + s_, 'finger2_' + s_, f if pose not in ('sit',) else Vector((0, -1, -.3)))
        for b in arm.pose.bones:
            if b.name.startswith('finger') and b.name.endswith('_' + s_): b.rotation_mode = 'QUATERNION'; b.rotation_quaternion = b.rotation_quaternion @ Quaternion((1, 0, 0), math.radians(24 if pose != 'aim' else 48))
    if pose == 'walk': turn('head', (0, 0, 1), 12)
bpy.context.view_layer.update(); z = min((arm.matrix_world @ arm.pose.bones['foot_' + s_].head).z for s_ in 'lr') - H['foot_l'].z
if pose in P and pose != 'sit': arm.location.z -= z
for o in list(s.objects):
    if o.type == 'MESH' and o.data.shape_keys:
        for k in o.data.shape_keys.key_blocks: k.value = float(k.name in env('MORPH', '').split(','))
for m in bpy.data.materials:
    if m.name.startswith('skin'): b = kit.principled(m); b.inputs['Subsurface Weight'].default_value = 1; b.inputs['Subsurface Radius'].default_value = (1, .42, .25); b.inputs['Subsurface Scale'].default_value = .0012
if env('HAT', '1') == '1':
    for f in os.listdir(d):
        if f.startswith('hat_'):
            old = set(s.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(d, f)); h = next(o for o in s.objects if o not in old and o.type == 'MESH'); b = arm.pose.bones['hat']; h.parent = None; h.matrix_world = arm.matrix_world @ b.matrix @ Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))  # mesh axes (up Z, front -Y) into the bone's (up Y, front Z)
bpy.context.view_layer.update(); hd = arm.matrix_world @ arm.pose.bones['head'].head; top = H['hat'].z; fs = studio.shoot(who + '_' + pose, top, views.split(','), size=tuple(map(int, env('SIZE', '460x640').split('x'))), samples=int(env('SAMPLES', 20)), head=(hd.x, hd.y - .025, 0)); print(studio.sheet(fs, os.path.join(kit.ROOT, 'shots', 'blender', env('OUT', who + '_' + pose) + '.jpg')))
