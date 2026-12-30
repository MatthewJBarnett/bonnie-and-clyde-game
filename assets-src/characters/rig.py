"""Rest axes of the shared skeleton of assets-src/cast/base.py, weights, posing. base.py says where joints are and who the parent is; a skeleton also needs the turn of every bone,
and that must be equal for everybody or a clip bends people differently. It is fixed here once: axes.json, made from the average man, the same for every person. Only the places of the joints differ.
Y runs along the bone. X is the hinge: a positive turn about X bends elbow and knee, curls fingers and thumb, bows spine, neck and head forward, lifts nothing sideways. Z completes a right-handed frame.
Leaves added after the bones of base.py: weapon (in the right hand: Z along the barrel, Y up) and hat (on the crown: Y up, Z to the front)."""
import json, math
from small import *
AX = os.path.join(H_, 'axes.json'); EXTRA = ('weapon', 'hat')
@once
def table(): return [(b[0], b[1]) for b in base.bone_table()] + [('weapon', 'hand_r'), ('hat', 'head')]
@once
def names(): return [n for n, _ in table()]
@once
def parents(): return dict(table())
def places(p):
    """joint places of a person {bone: xyz}"""
    o = {n: np.array(p.bones[n][1]) for n in p.bones}; h, k1, k2, k4 = (o[n] for n in ('hand_r', 'finger1_r', 'finger2_r', 'finger4_r')); palm = nrm(np.cross(k1 - h, k4 - h)); o['weapon'] = h * .30 + k2 * .70 + palm * .030
    q = p.co[p.bodyv]; m = q[(np.abs(q[:, 0]) < .02 * p.height / 1.75) & (q[:, 2] > o['head'][2])]; t = m[m[:, 2].argmax()]; o['hat'] = np.array([0, t[1], t[2]]); return o
def _make():
    p = base.person(dict(sex='male', age=30), {}, 1.75); B = p.bones; o = places(p); X, Y, Z = np.eye(3); d = lambda n: nrm(np.array(B[n][2]) - np.array(B[n][1])); R = {}
    def f(n, y, hinge): y = nrm(y); x = nrm(hinge - y * (hinge @ y)); R[n] = np.stack([x, y, np.cross(x, y)], 1)
    f('hips', Z, X); R['hat'] = np.stack([X, Z, -Y], 1)
    for n in ('spine', 'chest', 'neck', 'head', 'jaw'): f(n, d(n), X)
    for s, m in (('_l', 1), ('_r', -1)):
        f('eye' + s, -Y, X); f('shoulder' + s, d('shoulder' + s), Z * m); f('upper_leg' + s, d('upper_leg' + s), X); f('lower_leg' + s, d('lower_leg' + s), X); f('foot' + s, d('foot' + s), X); f('toe' + s, d('toe' + s), X)
        hinge = np.cross(d('upper_arm' + s), d('lower_arm' + s)); f('upper_arm' + s, d('upper_arm' + s), hinge); f('lower_arm' + s, d('lower_arm' + s), hinge); h, k1, k4 = o['hand' + s], o['finger1' + s], o['finger4' + s]; across = nrm(k1 - k4); palm = nrm(np.cross(k1 - h, k4 - h)) * -m; curl = np.cross(d('hand' + s), palm)
        f('hand' + s, d('hand' + s), curl); [f(n, d(n), curl) for n in B if n[:6] == 'finger' and n.endswith(s)]
        t = np.cross(d('thumb1' + s), d('thumb3' + s)); [f(f'thumb{k}{s}', d(f'thumb{k}{s}'), t) for k in (1, 2, 3)]
        if m < 0: z = d('hand_r'); y = nrm(across - z * (across @ z)); R['weapon'] = np.stack([np.cross(y, z), y, z], 1)
    json.dump({n: [[round(float(v), 6) for v in R[n][:, k]] for k in range(3)] for n in names()}, open(AX, 'w'), indent=0)
@once
def axes():
    """{bone: 3x3, columns are x, y, z in Blender axes}"""
    if not os.path.exists(AX): _make()
    r = {}
    for n, m in json.load(open(AX)).items(): u, _, v = np.linalg.svd(np.array(m).T); r[n] = u @ v
    return r
def weights(p, n=4):
    """(all vertices, bones) at most n each, in the order of names()"""
    if not hasattr(p, 'W'):
        w = np.stack([p.weights.get(b, np.zeros(len(p.co))) for b in names()], 1); w[w.sum(1) < .01, names().index('head')] = 1; p.W = limit(w, n)
    return p.W
def limit(w, n=4): w = np.array(w); c = np.sort(w, 1)[:, -n - 1][:, None]; w[w <= c] = 0; w[w < .005] = 0; return w / np.maximum(w.sum(1, keepdims=True), 1e-9)
def armature(p, name='people'):
    """Blender armature of a person with the fixed axes"""
    import bpy; from mathutils import Matrix
    d = bpy.data.armatures.new(name); a = bpy.data.objects.new(name, d); bpy.context.collection.objects.link(a); bpy.context.view_layer.objects.active = a; bpy.ops.object.mode_set(mode='EDIT'); o, R = places(p), axes()
    for n, q in table():
        e = d.edit_bones.new(n); L = .06 if n not in p.bones else max(.012, float(np.linalg.norm(np.array(p.bones[n][2]) - o[n]))); M = np.eye(4); M[:3, :3] = R[n]; M[:3, 3] = o[n]; e.tail = (0, L, 0); e.matrix = Matrix(M.tolist()); e.parent = d.edit_bones[q] if q else None; e.use_deform = n not in EXTRA
    bpy.ops.object.mode_set(mode='OBJECT'); return a
# ---------------------------------------------------------------- posing without Blender
def rot(axis, deg): x, y, z = nrm(A(axis)); a = math.radians(deg); K = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]]); return np.eye(3) + math.sin(a) * K + (1 - math.cos(a)) * K @ K
def world(places_, local, move=None):
    """local {bone: 3x3 turn in its own axes}; move = hips offset. Returns {bone: (R, t)} in the scene"""
    X = axes(); o = {}
    for n, q in table():
        L = local.get(n)
        if q is None: R = X[n] if L is None else X[n] @ L; t = places_[n] + (0 if move is None else A(move))
        else: Rq, tq = o[q]; rel = X[q].T @ X[n]; R = Rq @ rel if L is None else Rq @ rel @ L; t = tq + Rq @ (X[q].T @ (places_[n] - places_[q]))
        o[n] = (R, t)
    return o
def bend(P, W, places_, wld):
    """skins points"""
    X = axes(); o = np.zeros((len(P), 3))
    for k, n in enumerate(names()):
        w = W[:, k]; i = np.where(w > 0)[0]
        if len(i): R, t = wld[n]; o[i] += w[i, None] * ((P[i] - places_[n]) @ (R @ X[n].T).T + t)
    return o
if __name__ == '__main__': _make(); print('wrote', AX)
