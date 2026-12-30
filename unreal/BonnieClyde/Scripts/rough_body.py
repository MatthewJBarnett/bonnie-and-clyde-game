"""One rough body for everybody whose own model is not finished: average build, plain painted suit, no hair, clothes or face shapes.
Needs assets-src/cast/base.py (the shared base) and assets-src/characters/axes.json (the turn of every bone). From the root of the repository:
  tools/blender.sh unreal/BonnieClyde/Scripts/rough_body.py [<out.glb> [<folder for two pictures>]]
Without arguments it writes unreal/BonnieClyde/SourceArt/cast/default.glb, which Content/Python/bc/characters.py turns into DA_Body_default."""
import os, sys, numpy as np, bpy
from mathutils import Vector
sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..', 'assets-src', 'cast')))
import base
OUT = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(base.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'cast', 'default.glb'); PICS = sys.argv[2] if len(sys.argv) > 2 else None
for o in list(bpy.data.objects): bpy.data.objects.remove(o)

def between(co):  # half way between the average man and the average woman
    out = base.base()[0].copy()
    for sex in ('male', 'female'):
        for n, w in base.macro(sex=sex, age=28, ideal=.6).items(): out += base.target(n) * w * .5
    # a stand-in needs no anatomy: smooth the front of the trunk
    F = base.base()[2]['body'][0]; near = {}
    for f in F:
        for a, b in zip(f, f[1:] + f[:1]): near.setdefault(a, set()).add(b); near.setdefault(b, set()).add(a)
    wj = __import__('json').load(open(os.path.join(base.data_dir(), 'rigs', 'default_weights.mhw')))['weights']; pick = set()
    for b in ('breast.L', 'breast.R'): pick |= {int(i) for i, w in wj.get(b, []) if w > .05}
    pick = [i for i in pick if i in near]
    M = np.zeros((len(pick), len(out)))
    for k, i in enumerate(pick): M[k, list(near[i])] = 1 / len(near[i])
    for _ in range(300): out[pick] = M @ out
    return out
p = base.person({}, {}, tall=1.72, edit=between)

def paint(name, rgb, rough):
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; b = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    i = bpy.data.images.new(name + '_colour', 8, 8); i.pixels[:] = list(rgb + (1,)) * 64; i.pack()
    t = nt.nodes.new('ShaderNodeTexImage'); t.image = i; nt.links.new(t.outputs[0], b.inputs['Base Color']); b.inputs['Roughness'].default_value = rough; return m
MATS = [paint('suit', (.36, .37, .40), .85), paint('skin', (.80, .62, .52), .55), paint('shoe', (.12, .09, .07), .5), paint('eye_white', (.90, .89, .86), .2), paint('eye_iris', (.16, .11, .08), .15)]

names = list(p.bones); W = np.stack([p.weights[n] for n in names]); region = np.zeros(len(names), int)
for i, n in enumerate(names):
    if n in ('neck', 'head', 'jaw') or n.startswith(('eye_', 'hand_', 'finger', 'thumb')): region[i] = 1
    elif n.startswith(('foot_', 'toe_')): region[i] = 2
score = np.stack([W[region == r].sum(0) for r in range(3)])
faces, uvs, mat = [], [], []
def add(group, pick):
    for f, u in zip(*p.G[group]): faces.append(f); uvs.append(u); mat.append(pick(f))
add('body', lambda f: int(score[:, f].sum(1).argmax()))
for g in ('helper-l-eye', 'helper-r-eye'):
    v = np.unique([i for f in p.G[g][0] for i in f]); c = p.co[v]; front = c[:, 1].min(); mid = (c.min(0) + c.max(0)) / 2; r = (c[:, 0].max() - c[:, 0].min()) / 2
    add(g, lambda f: 4 if p.co[f].mean(0)[1] < mid[1] and np.hypot(*(p.co[f].mean(0) - mid)[[0, 2]]) < r * .5 else 3)
used = np.unique([i for f in faces for i in f]); new = -np.ones(len(p.co), int); new[used] = np.arange(len(used))
me = bpy.data.meshes.new('body'); me.from_pydata(p.co[used].tolist(), [], [[int(new[i]) for i in f] for f in faces]); body = bpy.data.objects.new('body', me); bpy.context.collection.objects.link(body)
for m in MATS: me.materials.append(m)
me.polygons.foreach_set('material_index', mat); me.polygons.foreach_set('use_smooth', [True] * len(faces))
uv = me.uv_layers.new(name='UVMap')
for poly, u in zip(me.polygons, uvs):
    for l, i in zip(poly.loop_indices, u): uv.data[l].uv = p.T[i]

# every bone turned as in assets-src/characters/axes.json, so that shared clips fit; weapon and hat placed as rig.py does
import json; from mathutils import Matrix
AX = json.load(open(os.path.join(base.ROOT, 'assets-src', 'characters', 'axes.json'))); nrm = lambda v: v / np.linalg.norm(v)
o = {n: np.array(v[1]) for n, v in p.bones.items()}; h, k1, k2, k4 = (o[n] for n in ('hand_r', 'finger1_r', 'finger2_r', 'finger4_r'))
o['weapon'] = h * .30 + k2 * .70 + nrm(np.cross(k1 - h, k4 - h)) * .030
q = p.co[p.bodyv]; m = q[(np.abs(q[:, 0]) < .02 * p.height / 1.75) & (q[:, 2] > o['head'][2])]; top = m[m[:, 2].argmax()]; o['hat'] = np.array([0, top[1], top[2]])
arm = bpy.data.armatures.new('people'); rig = bpy.data.objects.new('people', arm); bpy.context.collection.objects.link(rig); bpy.context.view_layer.objects.active = rig
bpy.ops.object.mode_set(mode='EDIT')
for n, par in [(n, v[0]) for n, v in p.bones.items()] + [('weapon', 'hand_r'), ('hat', 'head')]:
    b = arm.edit_bones.new(n); L = .06 if n not in p.bones else max(.012, float(np.linalg.norm(np.array(p.bones[n][2]) - o[n])))
    M = np.eye(4); M[:3, :3] = np.array(AX[n]).T; M[:3, 3] = o[n]; b.tail = (0, L, 0); b.matrix = Matrix(M.tolist()); b.use_deform = n not in ('weapon', 'hat')
    if par: b.parent = arm.edit_bones[par]
bpy.ops.object.mode_set(mode='OBJECT')
for k, n in enumerate(names):
    g = body.vertex_groups.new(name=n); w = W[k][used]
    for i in np.nonzero(w > 1e-3)[0]: g.add([int(i)], float(w[i]), 'REPLACE')
body.parent = rig; body.modifiers.new('rig', 'ARMATURE').object = rig
none = int((W[:, used].sum(0) < .99).sum())
print('BODY', len(used), 'points', len(faces), 'faces', len(arm.bones), 'bones, height %.3f m, points without a bone %d' % (p.height, none), 'lowest %.3f' % p.co[used][:, 2].min())
os.makedirs(os.path.dirname(OUT), exist_ok=True)
bpy.ops.export_scene.gltf(filepath=OUT, export_format='GLB', export_yup=True, export_animations=False, export_image_format='AUTO')
print('EXPORTED', os.path.getsize(OUT) // 1024, 'KB')

if not PICS: sys.exit()
s = bpy.context.scene; s.render.engine = 'CYCLES'; s.cycles.samples = 32; s.render.resolution_x, s.render.resolution_y = 900, 900
w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.6, .65, .72, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .7
sun = bpy.data.lights.new('sun', 'SUN'); sun.energy = 3; so = bpy.data.objects.new('sun', sun); s.collection.objects.link(so); so.rotation_euler = (.9, .1, -.5)
cam = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', cam); s.collection.objects.link(co); s.camera = co; cam.lens = 60
def shot(name, at, frm): co.location = Vector(frm); co.rotation_euler = (Vector(at) - Vector(frm)).to_track_quat('-Z', 'Y').to_euler(); s.render.filepath = os.path.join(PICS, name); bpy.ops.render.render(write_still=True)
shot('body_front.png', (0, 0, .88), (1.2, -3.6, 1.2))
# a bent pose shows whether the skin follows the bones
for n, a in (('upper_leg_l', -.9), ('lower_leg_l', 1.1), ('lower_arm_r', 1.0), ('head', .2)):
    b = rig.pose.bones[n]; b.rotation_mode = 'XYZ'; ax = (rig.matrix_world @ b.bone.matrix_local).inverted().to_3x3() @ Vector((1, 0, 0)); b.rotation_mode = 'AXIS_ANGLE'; b.rotation_axis_angle = (a, *ax)
shot('body_bent.png', (0, 0, .88), (2.6, -2.8, 1.2))
