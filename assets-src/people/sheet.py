"""Contact sheet of the clips of acts.py: real townspeople, the things placed between their palms by the rule of BCNPCActs.cpp.
BC_ART_ROOT=<checkout with SourceArt> tools/blender.sh assets-src/people/sheet.py <out.jpg> clip:person[:seconds[:turn]] ..."""
import sys, os, math
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, '..', 'cast'), os.path.join(HERE, '..', 'lib')]
import bpy, kit, studio, check, acts, anim, numpy as np
from mathutils import Vector, Matrix
V = Vector; ART = os.path.join(os.environ.get('BC_ART_ROOT', kit.ROOT), 'unreal', 'BonnieClyde', 'SourceArt'); check.ART = os.path.join(ART, 'characters')
HOLD = dict(sweep=('people/act_broom', 'stick'), read=('people/act_paper', 'page'), read_sit=('people/act_paper', 'page'), fan_sit=('people/act_fan', 'fist'), play_sit=('people/act_tile', 'fist'), sew_sit=('people/act_needlework', 'lap'), wash_board=('people/act_tub', 'ground'), hang_line=('people/act_line', 'line'), fix_wheel=('people/act_spanner', 'fist'), stir=('people/act_spoon', 'fist'), skip_rope=('people/act_rope', 'rope'))

def palm(a, e):
    B = a.arm.pose.bones; w = a.arm.matrix_world; p = lambda n: w @ B[n].head; W, f, l = p('hand_' + e), p('finger1_' + e), p('finger4_' + e); F = ((f + l) / 2 - W).normalized(); T = (f - l).normalized(); return W + F * .075 + F.cross(T) * (-.03 if e == 'r' else .03), F, T
def frame(z=None, x=None, first='z'):
    if first == 'z': z = z.normalized(); y = z.cross(x).normalized(); x = y.cross(z)
    else: x = x.normalized(); y = z.cross(x).normalized(); z = x.cross(y)
    return Matrix((x, y, z)).transposed()
def place(a, name, part, floor):
    if name not in HOLD: return
    f, how = HOLD[name]; old = set(bpy.context.scene.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(ART, f + '.glb')); new = [o for o in bpy.context.scene.objects if o not in old]
    L, lf, lt = palm(a, 'l'); R, rf, rt = palm(a, 'r'); M = (L + R) / 2; X = (L - R).normalized(); up = V((0, 0, 1)); ahead = a.arm.matrix_world.to_3x3() @ V((0, 0, 1)); ahead = V((ahead.x, ahead.y, 0)).normalized() if abs(ahead.z) < .9 else V((a.arm.matrix_world.to_3x3() @ V((0, -1, 0))).to_tuple()).normalized(); S = V((1, 1, 1)); P = M
    if how == 'stick': z = (L - R).normalized(); Q = frame(z, X=0) if 0 else frame(z, ahead); P = L; S.z = min(1.2, max(.7, (L.z - floor) / max(.3, z.z) / 1.31))
    elif how == 'page': eye = a.arm.matrix_world @ a.arm.pose.bones['head'].head + up * .08; z = (eye - M).cross(X); z = -z if z.z < 0 else z; Q = frame(z, X, 'x'); P = M + Q @ V((0, 0, .09))
    elif how == 'fist': Q = frame(rt, rf); P = R
    elif how == 'lap': Q = frame(up, X, 'x'); P = L + up * .03
    elif how in ('ground', 'line'): Q = frame(up, X); hip = a.arm.matrix_world @ a.arm.pose.bones['foot_l'].head; P = (hip + a.arm.matrix_world @ a.arm.pose.bones['foot_r'].head) / 2 + ahead * (.50 if how == 'ground' else .25); P.z = floor + (.10 if how == 'ground' else 0.)
    else: Q = Matrix.Rotation(2 * math.pi * (.5 + 2 * part), 3, X) @ frame(up, X, 'x'); S = V(((L - R).length / .8, 1, min(1.15, max(.5, (M.z - floor) / .97))))
    m = Matrix.Translation(P) @ Q.to_4x4() @ Matrix.Diagonal((*S, 1))
    for o in new:
        if o.parent is None: o.matrix_world = m @ o.matrix_world

def from_file(a, who, name, t):
    """a clip of clips.py, read back from its file: every bone turned as in the game"""
    import check_clips as c
    b = c.Body(os.path.join(ART, 'characters', who, 'body.glb')); P, M, T = c.clip(os.path.join(ART, 'characters', 'anim', name + '.glb'), b); k = min(len(P) - 1, int(round(t / T * (len(P) - 1)))); up = Matrix(((1, 0, 0), (0, 0, -1), (0, 1, 0))); B = a.arm.pose.bones
    for q in b.order:
        n = b.names[q]
        if n not in B: continue
        W = up @ Matrix((M[k, q] @ b.restM[q].T).tolist()) @ up.transposed(); m = (W @ B[n].bone.matrix_local.to_3x3()).to_4x4(); m.translation = up @ V(P[k, q].tolist()) if n == 'hips' else B[n].matrix.translation; B[n].matrix = m; bpy.context.view_layer.update()

out = sys.argv[1]; jobs = [j.split(':') for j in sys.argv[2:]]; s = kit.reset(); studio.setup(s); rig = anim.Rig(); GAP = 1.25
for i, j in enumerate(jobs):
    n, who = j[:2]; ours = n not in acts.CLIPS and n not in anim.CLIPS; Q, H, loop = ({}, [V((0, 0, 0))] * 99, 0) if ours else (acts.bake if n in acts.CLIPS else anim.bake)(n, rig); t = float(j[2]) if len(j) > 2 else 1.; k = min(len(H) - 1, int(t * anim.FPS)); a = check.Actor(who, 'rest'); B = a.arm.pose.bones; sc = a.H['hips'].z / rig.hipz
    for b, q in Q.items():
        if b in B: B[b].rotation_mode = 'QUATERNION'; B[b].rotation_quaternion = q[k]
    if ours: from_file(a, who, n, t)
    else: B['hips'].location = H[k] * sc
    a.arm.rotation_mode = 'XYZ'; a.arm.rotation_euler.z += math.radians(float(j[3]) if len(j) > 3 else 35); a.arm.location.x += (i - (len(jobs) - 1) / 2) * GAP; bpy.context.view_layer.update()
    if hasattr(a, 'hat'): a.hat.matrix_world = a.arm.matrix_world @ B['hat'].matrix @ Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))
    place(a, n, k / max(1, len(H) - 1), 0.); print('POSED', n, who, flush=True)
check.skins(); W = len(jobs) * GAP + .3
for l, e in (('key', 330), ('fill', 110), ('rim', 260)): q = bpy.data.objects[l]; q.location = q.location * 1.9; q.data.energy = e; q.data.size = 3; q.rotation_euler = (V((0, 0, .9)) - q.location).to_track_quat('-Z', 'Y').to_euler()
c = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); s.collection.objects.link(c); s.camera = c; c.data.type = 'ORTHO'; c.data.ortho_scale = W; c.location = (0, -6.3, 2.0); c.rotation_euler = (V((0, -.4, .85)) - c.location).to_track_quat('-Z', 'Y').to_euler()
s.render.resolution_x = 1900; s.render.resolution_y = int(1900 * 2.3 / W); s.cycles.samples = int(os.environ.get('SAMPLES', 14)); f = out.rsplit('.', 1)[0] + '.png'; s.render.filepath = os.path.abspath(f); bpy.ops.render.render(write_still=True)
from PIL import Image; Image.open(f).convert('RGB').save(out, quality=88); os.remove(f); print('SHEET', out)
