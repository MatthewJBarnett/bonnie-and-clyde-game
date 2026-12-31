"""What a person costs. Trims the near version and makes the two lighter ones:
  SourceArt/cast/<id>/body.glb          near: at most about 250,000 triangles with the hat
  SourceArt/cast_lod/<id>/lod1.glb      from about 3 m: about 60,000. Hair of fewer, wider strands on a shell
  SourceArt/cast_lod/<id>/lod2.glb      from about 10 m: about 12,000. Hair is a closed shell
The lighter files have the same nodes and material names as the near one but no pictures; `facehair` (brows, lashes, moustache) and `hairlevel1` / `hairlevel2` are nodes of their own. Table: COST.md, written by cost.py."""
import bpy, math, numpy as np, kit, figure as fig
from mathutils import Vector
from mathutils.bvhtree import BVHTree
NEAR = dict(jacket=30000, trousers=22000, waistcoat=9000, shirt=12000, tie=5200, shoes=8000, boots=11000, top=24000, skirt=18000, breeches=16000, scarf=2500, stockings=3000, belt=1000, body=14000, hat=12000)
MID = dict(jacket=8000, trousers=4500, waistcoat=2200, shirt=3000, tie=1000, shoes=2400, boots=2600, top=7000, skirt=4500, breeches=4000, scarf=1000, stockings=900, belt=400, glasses=700, body=4500, fur=6000)
FAR = dict(jacket=1800, trousers=1000, waistcoat=500, shirt=700, tie=200, shoes=600, boots=700, top=1700, skirt=1000, breeches=900, scarf=300, stockings=250, belt=120, glasses=200, body=1100, fur=1200)
HAIR = 72000; HAIR_LONG = 86000  # near: long hair and curls need more joints
kind = lambda n: n if n in ('head', 'body') else 'hair' if n.startswith('hair_') else 'hat' if n.startswith('hat') else n.split('_')[-1]

def fewer(o, most, care=None):
    """collapses edges until at most `most` triangles are left; the layout of the pictures stays. care: 0..1 per vertex, where they are to stay"""
    n = kit.tris([o])
    if n > most: m = o.modifiers.new('d', 'DECIMATE'); m.ratio = most / n; m.use_collapse_triangulate = True; care is not None and careful(o, m, care); kit.apply_modifiers(o); o.data.shade_smooth()
    return o
def careful(o, m, care):
    g = o.vertex_groups.new(name='care_'); [g.add([i], float(c), 'REPLACE') for i, c in enumerate(care) if c > .01]; m.vertex_group = 'care_'; m.invert_vertex_group = True; m.vertex_group_factor = .8
def copy_of(o, name):
    c = o.copy(); c.data = o.data.copy(); c.name = c.data.name = name; bpy.context.collection.objects.link(c); c.modifiers.clear(); c.parent = None; return c
def free(o):
    """gives up its expressions"""
    if o.data.shape_keys: o.shape_key_clear()
    return o
def groups(o, i=0): names = {g.index: g.name for g in o.vertex_groups}; return {names[g.group]: g.weight for g in o.data.vertices[i].groups}

class Strands:
    """a mesh of ribbons (figure.strand_object) read back: strands, joints, two edges"""
    def __init__(s, o, most=None):
        me = o.data; nv = len(me.vertices); uv = np.empty(len(me.loops) * 2, 'f4'); me.uv_layers[0].data.foreach_get('uv', uv); idx = np.empty(len(me.loops), 'i4'); me.loops.foreach_get('vertex_index', idx); u = np.zeros((nv, 2)); u[idx] = uv.reshape(-1, 2); nv = most or nv
        s.k = int(np.where(u[2:nv, 1] < 1e-6)[0][0] + 2) // 2; s.n = nv // (2 * s.k); q = s.n * s.k * 2; sh = lambda a: a[:q].reshape(s.n, s.k, 2, 3); get = lambda d: (lambda b: (d.foreach_get('co', b), b.reshape(-1, 3))[1])(np.empty(len(d) * 3, 'f4'))
        s.V = sh(get(me.vertices)); s.keys = {b.name: sh(get(b.data)) for b in me.shape_keys.key_blocks[1:]} if me.shape_keys else {}; w = u[:q].reshape(s.n, s.k, 2, 2); s.u = w[:, 0, 0, 0], w[:, 0, 1, 0]
        cn = np.empty(len(me.loops) * 3, 'f4'); me.corner_normals.foreach_get('vector', cn); N = np.zeros((len(me.vertices), 3)); N[idx] = cn.reshape(-1, 3); s.N = N[:q].reshape(s.n, s.k, 2, 3)[:, :, 0]; s.mat = me.materials[0]; s.w = groups(o)
    def thin(s, name, share=1., wide=1., joints=9):
        i = np.where((np.arange(s.n) * .6180339887) % 1. < share)[0]; j = np.unique(np.round(np.linspace(0, s.k - 1, min(joints, s.k))).astype(int))
        def cut(V): V = V[i][:, j].astype(float); m = V.mean(2, keepdims=True); return m + (V - m) * wide
        V = cut(s.V); return fig.strand_object(name, V, s.mat, {b: np.full(V.shape[0] * V.shape[1] * 2, w) for b, w in s.w.items()}, {a: cut(v) for a, v in s.keys.items()}, (s.u[0][i], s.u[1][i]), s.N[i][:, j])
    def tris(s): return s.n * (s.k - 1) * 2

def shell(name, S, head, mat, most, inset=0., h=.0048):
    """a closed skin round all strands: what hair is from ten metres away. The side that lies on the head is left out"""
    P = S.V.mean(2); a = np.linspace(0, 1, 5)[:-1][None, None, :, None]; P = (P[:, :-1, None] * (1 - a) + P[:, 1:, None] * a).reshape(-1, 3); o = P.min(0) - 6 * h; I = np.floor((P - o) / h).astype(int); D = np.zeros(I.max(0) + 7); np.add.at(D, tuple(I.T), 1.); B = D > 1.
    def grow(B, n):
        for _ in range(n): B = B | np.logical_or.reduce([np.roll(B, k, x) for x in range(3) for k in (1, -1)])
        return B
    B = ~grow(~grow(B, 3), 3); ids = {}; V, F = [], []; corner = {0: ((0, 0), (1, 0), (1, 1), (0, 1))}[0]
    for x in range(3):
        for sg in (1, -1):
            u, v = (x + 1) % 3, (x + 2) % 3
            for c in np.argwhere(B & ~np.roll(B, -sg, x)):
                f = []
                for p, q in corner if sg > 0 else corner[::-1]:
                    k = list(c); k[x] += sg > 0; k[u] += p; k[v] += q; k = tuple(int(t) for t in k)
                    if k not in ids: ids[k] = len(V); V.append(k)
                    f.append(ids[k])
                F.append(f)
    V = np.array(V, float) * h + o; F = np.array(F); E = np.unique(np.sort(np.concatenate([F[:, [i, (i + 1) % 4]] for i in range(4)]), 1), axis=0); n = np.bincount(E.ravel(), minlength=len(V))[:, None]
    for i in range(40):  # smooth without shrinking
        m = np.zeros_like(V); np.add.at(m, E[:, 0], V[E[:, 1]]); np.add.at(m, E[:, 1], V[E[:, 0]]); V = V + (m / n - V) * (.55 if i % 2 == 0 else -.57)
    tmp = kit.mesh('n_', V.tolist(), F.tolist()); V = V - np.array([v.normal[:] for v in tmp.data.vertices]) * (.0022 + inset); bpy.data.objects.remove(tmp)
    hv = np.array([v.co[:] for v in head.data.vertices]); b = BVHTree.FromPolygons([Vector(v) for v in hv], [list(p.vertices) for p in head.data.polygons]); C = V[F].mean(1); N = np.cross(V[F[:, 2]] - V[F[:, 0]], V[F[:, 3]] - V[F[:, 1]]); keep = []
    for f, c, m in zip(F, C, N):
        q, qn, _, d = b.find_nearest(Vector(c)); m = Vector(m).normalized(); inside = (Vector(c) - q).dot(qn) < -.0005; keep.append(not inside and not (d < .012 and m.dot(qn) < -.25))
    F = F[np.array(keep)]; used = np.unique(F); mp = np.full(len(V), -1); mp[used] = np.arange(len(used)); V = V[used]; F = mp[F]; r = kit.mesh(name, V.tolist(), F.tolist(), mat); fewer(r, most); q = r.data; r.data.uv_layers.new(name='UVMap'); fig.add_weights(r, {b: np.full(len(r.data.vertices), w) for b, w in S.w.items()}); r.data.shade_smooth(); return r

def hair_colour(o):
    """mean colour of the picture of the hair, linear"""
    im = next(n.image for n in o.data.materials[0].node_tree.nodes if n.type == 'TEX_IMAGE' and n.image); a = np.empty(im.size[0] * im.size[1] * 4, 'f4'); im.pixels.foreach_get(a); a = a.reshape(-1, 4); a = a[a[:, 3] > .5, :3] if (a[:, 3] > .5).any() else a[:, :3]; return np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4).mean(0)

def trim(parts, extra):
    """the near version: before the pictures are baked"""
    for n in list(parts):
        k = kind(n); o = parts[n]
        if k in NEAR: fewer(o, NEAR[k])
        elif k == 'hair':
            S = Strands(o); most = HAIR if S.k < 8 else HAIR_LONG
            if S.tris() > most: q = most / S.tris(); o.name = o.data.name = n + '_all'; parts[n] = S.thin(n, q, q ** -.6, S.k); parts[n].data.name = n; bpy.data.objects.remove(o)
    for i, o in enumerate(extra):
        if o.name.startswith(('hair_brows', 'hair_mous', 'moustache')): n = o.name; o.name = n + '_all'; extra[i] = Strands(o).thin(n, 1., 1.15, 3); bpy.data.objects.remove(o)

def lighter(parts, extra, far_head):
    """[(name -> object) for lod1, lod2]; taken before the near parts are joined and bound"""
    out = []; eyes = [np.array([v.co[:] for v in o.data.vertices]).mean(0) for o in extra if o.name.startswith('eyeball')]; mouths = [(np.array([v.co[:] for v in o.data.vertices]).mean(0) + [0, -.02, 0], .034, .6) for o in extra if o.name.startswith('mouth')][:1]; hair = next((o for n, o in parts.items() if kind(n) == 'hair'), None); S = Strands(hair) if hair else None; c = hair_colour(hair) if hair else None; dark = kit.material('cloth_shell', tuple(c * .62), .6) if hair else None
    for lv, most in ((1, MID), (2, FAR)):
        L = {}; t = f'_l{lv}'; h = copy_of(far_head, 'head' + t); h.data.materials.clear(); h.data.materials.append(parts['head'].data.materials[0]); bits = [h]; strands = []
        if lv == 2: q = np.array([v.co[:] for v in h.data.vertices]); fewer(free(h), 3300, np.max([a * np.exp(-(np.linalg.norm(q - c, axis=1) / r) ** 4) for c, r, a in [(e, .021, 1.) for e in eyes] + mouths], 0)); 'care_' in h.vertex_groups and h.vertex_groups.remove(h.vertex_groups['care_'])
        for o in extra:
            if o.name.startswith('eyeball'): bits.append(fewer(copy_of(o, o.name + t), 500 if lv == 1 else 400))
            elif o.name.startswith('mouth') and lv == 1: bits.append(copy_of(o, o.name + t))
            elif o.name.startswith(('hair_', 'lash', 'moustache')): s = Strands(o); q = (.30, 2.4) if lv == 1 else (.16, 6.); strands.append(s.thin(o.name + t, *q, 3 if lv == 1 else 2))
        L['head'] = bits; L['facehair'] = strands if lv == 1 else [free(o) for o in strands]
        for n, o in parts.items():
            k = kind(n)
            if k in most and k != 'fur': L[n] = [fewer(copy_of(o, n + t), most[k])]
            elif k == 'fur':
                m = o.data.materials[0]; nv = 1 + max(max(p.vertices) for p in o.data.polygons if p.material_index == 0); s = Strands(o, nv); core = copy_of(o, n + 'c' + t); kit.select([core]); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='DESELECT'); core.active_material_index = 0; bpy.ops.object.material_slot_select(); bpy.ops.mesh.delete(type='VERT'); bpy.ops.object.mode_set(mode='OBJECT'); fewer(core, most[k] // 3); q = most[k] * .66 / s.tris(); L[n] = [s.thin(n + t, q, min(q ** -.5, 4.), 5 if lv == 1 else 3), core]
        if hair:
            if lv == 1: j = 4 if S.k < 8 else 5; q = 12500 / (S.n * (j - 1) * 2); L['hairlevel1'] = [S.thin('hair' + t, q, min(q ** -.55, 3.2), j), shell('shell' + t, S, far_head, dark, 1800, .0045)]
            else: L['hairlevel2'] = [shell('shell' + t, S, far_head, dark, 1700)]
        out.append(L)
    return out
