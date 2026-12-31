"""Looks at the exported files the way the game will: loads them fresh, poses them, renders them.
tools/blender.sh assets-src/cast/check.py <who> <pose> <views>       poses: stand walk aim sit rest; MORPH=smile,blink HAT=0
tools/blender.sh assets-src/cast/check.py lineup                     everybody who has been exported, side by side: shots/blender/lineup.jpg"""
import sys, os, math, bpy, kit
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import studio; from mathutils import Matrix, Vector, Quaternion
env = os.environ.get; ART = env('CAST_OUT') or os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'cast')
P = {'stand': dict(ual=(.16, -.02, -1), lal=(.06, -.22, -1), uar=(-.16, .02, -1), lar=(-.05, -.28, -1), ull=(.05, -.02, -1), lll=(.03, .04, -1), ulr=(-.07, .04, -1), llr=(-.05, .06, -1)),
     'walk': dict(ual=(.16, .38, -1), lal=(.08, -.10, -1), uar=(-.16, -.42, -1), lar=(-.02, -.80, -1), ull=(.05, -.48, -1), lll=(.03, .02, -1), ulr=(-.05, .25, -1), llr=(-.04, .75, -1)),
     'aim': dict(ual=(.25, -.85, -.55), lal=(-.55, -1, .28), uar=(-.55, -.55, -.55), lar=(.45, -1, .35), ull=(.10, -.25, -1), lll=(.06, .10, -1), ulr=(-.14, .18, -1), llr=(-.10, .22, -1)),
     'sit': dict(ual=(.2, -.35, -1), lal=(-.05, -1, -.2), uar=(-.2, -.35, -1), lar=(.05, -1, -.2), ull=(.12, -1, -.08), lll=(.03, -.12, -1), ulr=(-.12, -1, -.08), llr=(-.03, -.12, -1))}

class Actor:
    """one exported person in the scene"""
    def __init__(s, who, pose='stand', at=(0, 0), face=0.):
        d = os.path.join(ART, who); sc = bpy.context.scene; old = set(sc.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(d, 'body.glb')); s.objs = [o for o in sc.objects if o not in old]; s.arm = next(o for o in s.objs if o.type == 'ARMATURE'); s.H = {b.name: s.arm.matrix_world @ b.head_local for b in s.arm.data.bones}
        if pose in P: s.pose(pose)
        for o in s.objs:
            if o.type == 'MESH' and o.data.shape_keys:
                for k in o.data.shape_keys.key_blocks: k.value = float(k.name in env('MORPH', '').split(','))
        if env('HAT', '1') == '1':
            for f in os.listdir(d):
                if f.startswith('hat_') and f.endswith('.glb'): old = set(sc.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(d, f)); s.hat = next(o for o in sc.objects if o not in old and o.type == 'MESH')
        s.arm.location.x += at[0]; s.arm.location.y += at[1]; s.arm.rotation_mode = 'XYZ'; s.arm.rotation_euler.z += math.radians(face); bpy.context.view_layer.update()
        if hasattr(s, 'hat'): s.hat.parent = None; s.hat.matrix_world = s.arm.matrix_world @ s.arm.pose.bones['hat'].matrix @ Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))  # mesh axes (up Z, front -Y) into the bone's (up Y, front Z)
    def turn(s, bone, axis, deg):
        """turns a bone about a world axis, on top of what its parents already do"""
        b = s.arm.pose.bones[bone]; bpy.context.view_layer.update(); w = s.arm.matrix_world; m = w @ b.matrix; c = m.translation.copy(); b.matrix = w.inverted() @ (Matrix.Translation(c) @ Matrix.Rotation(math.radians(deg), 4, Vector(axis)) @ Matrix.Translation(-c) @ m); bpy.context.view_layer.update()
    def point(s, bone, child, to):
        bpy.context.view_layer.update(); B = s.arm.pose.bones; w = s.arm.matrix_world; ax, an = ((w @ B[child].head) - (w @ B[bone].head)).normalized().rotation_difference(Vector(to).normalized()).to_axis_angle(); s.turn(bone, ax, math.degrees(an))
    def pose(s, pose):
        q = P[pose]
        for e in 'lr': s.point('upper_leg_' + e, 'lower_leg_' + e, q['ul' + e]); s.point('lower_leg_' + e, 'foot_' + e, q['ll' + e])
        for e, sg in (('l', 1), ('r', -1)): s.turn('shoulder_' + e, (0, 1, 0), sg * float(env('DROP', 11 if pose != 'aim' else 3)))  # collarbones sink when the arms hang
        for e in 'lr': s.point('upper_arm_' + e, 'lower_arm_' + e, q['ua' + e]); s.point('lower_arm_' + e, 'hand_' + e, q['la' + e])
        for e, sg in (('l', 1), ('r', -1)):
            s.point('hand_' + e, 'finger2_' + e, (.10 * sg, -1, .15) if pose == 'aim' else (0, -1, -.3) if pose == 'sit' else (.10 * sg, -.10, -1))
            for b in s.arm.pose.bones:
                if b.name.startswith('finger') and b.name.endswith('_' + e): b.rotation_mode = 'QUATERNION'; b.rotation_quaternion = b.rotation_quaternion @ Quaternion((1, 0, 0), math.radians(48 if pose == 'aim' else 24))
        if pose == 'walk': s.turn('head', (0, 0, 1), 12)
        bpy.context.view_layer.update(); w = s.arm.matrix_world; s.arm.location.z -= min((w @ s.arm.pose.bones['foot_' + e].head).z for e in 'lr') - s.H['foot_l'].z; bpy.context.view_layer.update()

def idle(who, at, face, frame=.18):
    """one frame of the person's own idle (anim.py)"""
    import anim; global RIG
    RIG = globals().get('RIG') or anim.Rig(); a = Actor(who, 'rest', at, face); k = a.H['hips'].z / RIG.hipz; Q, H, _ = anim.bake('idle_' + who, RIG); f = int(frame * len(H))
    for b, q in Q.items(): pb = a.arm.pose.bones[b]; pb.rotation_mode = 'QUATERNION'; pb.rotation_quaternion = q[f]
    a.arm.pose.bones['hips'].location = H[f] * k; bpy.context.view_layer.update()
    if hasattr(a, 'hat'): a.hat.matrix_world = a.arm.matrix_world @ a.arm.pose.bones['hat'].matrix @ Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))
    return a

def skins():
    for m in bpy.data.materials:
        if m.name.startswith('skin'): b = kit.principled(m); b.inputs['Subsurface Weight'].default_value = 1; b.inputs['Subsurface Radius'].default_value = (1, .42, .25); b.inputs['Subsurface Scale'].default_value = .0012

if __name__ == '__main__':
    who, pose, views = (sys.argv[1:] + ['clyde', 'stand', 'full'][len(sys.argv) - 1:])[:3]; s = kit.reset(); studio.setup(s); size = lambda d: tuple(map(int, env('SIZE', d).split('x'))); n = int(env('SAMPLES', 20))
    if who == 'lineup':
        order = env('IDS', 'nelson,ma_barker,floyd,blanche,buck,clyde,bonnie,dillinger,st_clair,kelly').split(','); order = [w for w in order if os.path.exists(os.path.join(ART, w, 'body.glb'))]; m = (len(order) - 1) / 2
        for i, w in enumerate(order): idle(w, ((i - m) * .60, .10 * (i % 2)), -(i - m) * 2.2)
        skins(); k = bpy.data.objects['key']; k.location = (2.6, -4.2, 3.2); k.data.energy = 420; k.data.size, k.data.size_y = 2.2, 2.2; f = bpy.data.objects['fill']; f.location = (-4.2, -3.6, 1.9); f.data.energy = 130; f.data.size = 3; r = bpy.data.objects['rim']; r.location = (0, 3.2, 3.6); r.data.energy = 330; r.data.size = 6
        for o in (k, f, r): o.rotation_euler = (Vector((0, 0, 1.0)) - o.location).to_track_quat('-Z', 'Y').to_euler()
        c = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); s.collection.objects.link(c); s.camera = c; c.data.lens = 58; c.data.sensor_fit = 'HORIZONTAL'; W = max(len(order) * .60 + .5, 4.6); c.data.lens = 34; c.location = (0, -min(W * 34 / 36, 6.6), 1.20); c.rotation_euler = (Vector((0, 0, .93)) - c.location).to_track_quat('-Z', 'Y').to_euler(); s.render.resolution_x, s.render.resolution_y = size('1500x620'); s.cycles.samples = n; f = os.path.join(kit.ROOT, 'shots', 'blender', 'lineup.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); studio.sheet([f], f.replace('.png', '.jpg'), quality=88); print(f, order); sys.exit()
    a = Actor(who, pose); print('bones', len(a.H), sorted(o.name for o in a.objs if o.type == 'MESH')); skins(); hd = a.arm.matrix_world @ a.arm.pose.bones['head'].head
    fs = studio.shoot(who + '_' + pose, a.H['hat'].z, views.split(','), size=size('460x640'), samples=n, head=(hd.x, hd.y - .025, 0)); print(studio.sheet(fs, os.path.join(kit.ROOT, 'shots', 'blender', env('OUT', who + '_' + pose) + '.jpg')))
