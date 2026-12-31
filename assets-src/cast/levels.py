"""What a person costs. Limits: docs/unreal/performance.md, section 16. Trims the near version and makes the lighter ones:
  SourceArt/cast/<id>/body.glb          near, at most 250,000 triangles with the hat: head 70,000, brows and lashes 20,000, hair and beard 60,000, clothes, hands and hat 100,000; 16 materials
  SourceArt/cast_lod/<id>/lod1.glb      from 2.4 m: 60,000, 12 materials. Hair of fewer, wider strands, most of them at the edges, no shell: the scalp is painted; the face with all its expressions
  SourceArt/cast_lod/<id>/lod2.glb      from 5 m: 25,000, 8 materials. Hair is a closed shell, brows and lashes are the painted ones; expressions stay
  SourceArt/cast_lod/<id>/lod3.glb      from 13 m: 10,000, no expressions
Layout: docs/ASSETS.md. Every lighter file has the nodes of the near one (body, head, hair_<id>, outfit_...) and its materials, without pictures; only the shell of hair has a material of its own, `cloth_shell`, in a plain colour.
Left out: cornea and wet line from lod1 on, teeth, tongue, brows and lashes from lod2 on (brows, moustache, lash line and scalp are painted into the skin).
The hat has none, the engine halves it well. Table: COST.md, written by cost.py."""
import bpy, math, numpy as np, kit, figure as fig
from mathutils import Vector
from mathutils.bvhtree import BVHTree
NEAR = dict(jacket=28000, trousers=17000, waistcoat=7500, shirt=10000, tie=4000, shoes=7500, boots=9000, top=24000, skirt=18000, breeches=15000, scarf=2500, stockings=3000, belt=1000, body=13000, hat=10000)
FROM2 = dict(jacket=6500, trousers=3600, waistcoat=1600, shirt=2200, tie=700, shoes=1800, boots=2200, top=6500, skirt=4200, breeches=3800, scarf=900, stockings=800, belt=350, glasses=700, body=3400, fur=5500)
FROM5 = dict(jacket=3000, trousers=1700, waistcoat=700, shirt=900, tie=250, shoes=800, boots=900, top=2900, skirt=1800, breeches=1600, scarf=400, stockings=350, belt=150, glasses=300, body=1500, fur=2400)
FROM13 = dict(jacket=1300, trousers=800, waistcoat=300, shirt=400, tie=100, shoes=350, boots=400, top=1200, skirt=800, breeches=700, scarf=180, stockings=160, belt=80, glasses=100, body=700, fur=900)
HAIR = 59000; HAIR_BITS = 20000  # near: hair and beard; brows and lashes
kind = lambda n: n if n in ('head', 'body') else 'hair' if n.startswith('hair_') else 'hat' if n.startswith('hat') else n.split('_')[-1]

def fewer(o, most, care=None):
    """collapses edges until at most `most` triangles are left; the layout of the pictures stays. care: 0..1 per vertex, where they are to stay"""
    n = kit.tris([o])
    if n > most: yarn = Yarn(o); m = o.modifiers.new('d', 'DECIMATE'); m.ratio = most / n; m.use_collapse_triangulate = True; care is not None and careful(o, m, care); kit.apply_modifiers(o); yarn.back(o); o.data.shade_smooth()
    return o
class Yarn:
    """the measures across and along the cloth (`fab`). Collapsing edges bends them, and stripes get kinks: afterwards every point asks the full mesh again"""
    def __init__(s, o):
        me = o.data; s.on = 'fab' in me.attributes
        if not s.on: return
        e = np.empty(len(me.edges) * 2, 'i4'); me.edges.foreach_get('vertices', e); e = e.reshape(-1, 2); q = np.arange(len(me.vertices))  # which patch of cloth a point belongs to
        while True:
            m = np.minimum(q[e[:, 0]], q[e[:, 1]]); n = q.copy(); np.minimum.at(n, e[:, 0], m); np.minimum.at(n, e[:, 1], m); n = n[n]
            if (n == q).all(): break
            q = n
        s.i = np.unique(q, return_inverse=True)[1]; me.attributes.new('patch_', 'FLOAT', 'POINT').data.foreach_set('value', s.i.astype('f4')); me.calc_loop_triangles(); s.P, s.f = s.read(me); s.t = np.empty(len(me.loop_triangles) * 3, 'i4'); me.loop_triangles.foreach_get('vertices', s.t); s.t = s.t.reshape(-1, 3); s.b = BVHTree.FromPolygons([Vector(p) for p in s.P], s.t.tolist())
    def read(s, me): P = np.empty(len(me.vertices) * 3, 'f4'); me.vertices.foreach_get('co', P); f = np.empty(len(P), 'f4'); me.attributes['fab'].data.foreach_get('vector', f); return P.reshape(-1, 3), f.reshape(-1, 3)
    def back(s, o):
        if not s.on: return
        P, f = s.read(o.data); a = o.data.attributes['patch_']; own = np.empty(len(P), 'f4'); a.data.foreach_get('value', own); o.data.attributes.remove(a); own = np.round(own).astype(int)
        for i, p in enumerate(P):
            best = None
            for c, _, k, d in s.b.find_nearest_range(Vector(p), .0045)[:40]:
                if s.i[s.t[k, 0]] != own[i]: continue  # another piece of cloth, only near by
                a, b, e = s.P[s.t[k]].astype(float); u, v, w = b - a, e - a, np.array(c) - a; uu, uv, vv, wu, wv = u @ u, u @ v, v @ v, w @ u, w @ v; q = uu * vv - uv * uv
                if q < 1e-18: continue
                y, z = (vv * wu - uv * wv) / q, (uu * wv - uv * wu) / q; g = s.f[s.t[k, 0]] * (1 - y - z) + s.f[s.t[k, 1]] * y + s.f[s.t[k, 2]] * z; m = np.abs(g - f[i]).sum() + d * 2
                if best is None or m < best[0]: best = (m, g)
            if best and best[0] < .04: f[i] = best[1]
        o.data.attributes['fab'].data.foreach_set('vector', f.astype('f4').ravel())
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
        i = share if np.ndim(share) else np.where((np.arange(s.n) * .6180339887) % 1. < share)[0]; wide = np.reshape(wide, (-1, 1, 1, 1)); j = np.unique(np.round(np.linspace(0, 1, min(joints, s.k)) ** 1.35 * (s.k - 1)).astype(int))
        def cut(V): V = V[i][:, j].astype(float); m = V.mean(2, keepdims=True); return m + (V - m) * wide
        V = cut(s.V); return fig.strand_object(name, V, s.mat, {b: np.full(V.shape[0] * V.shape[1] * 2, w) for b, w in s.w.items()}, {a: cut(v) for a, v in s.keys.items()}, (s.u[0][i], s.u[1][i]), s.N[i][:, j])
    def chosen(s, name, most, joints):
        """at most `most` triangles, spent where the eye looks: nearly all strands at the hairline, beside the parting and in loose locks, thin as they are; between them few and wide ones"""
        from mathutils.kdtree import KDTree
        R, tip = s.V[:, 0].mean(1), s.V[:, -1].mean(1); D = tip - R; D /= np.linalg.norm(D, axis=1)[:, None] + 1e-9; t = KDTree(s.n); [t.insert(Vector(p), i) for i, p in enumerate(R)]; t.balance(); edge, part, free = np.zeros(s.n), np.zeros(s.n), np.zeros(s.n)
        for i in range(s.n):
            q = t.find_range(Vector(R[i]), .011); j = [x[1] for x in q]; edge[i] = np.linalg.norm(R[j].mean(0) - R[i]) / .011 if len(j) > 2 else 1.; part[i] = 1 - np.linalg.norm(D[j].mean(0)); free[i] = t.find(Vector(tip[i]))[2]
        lock = (free > .012) & (edge > .20) & (R[:, 1] < np.percentile(R[:, 1], 20)) if s.k < 8 and s.short() else np.zeros(s.n, bool); w = 1 + 5 * np.clip((edge - .22) / .2, 0, 1) + 7 * np.clip((part - .08) / .14, 0, 1); w[lock] = 1e3
        joints = min(joints, s.k); want = most / ((joints - 1) * 2); lo, hi = 0., 1.
        for _ in range(40): m = (lo + hi) / 2; lo, hi = (m, hi) if np.minimum(w * m, 1).sum() < want else (lo, m)
        share = np.minimum(w * lo, 1); i = np.where(np.floor(np.cumsum(share) + .5) > np.floor(np.cumsum(share) - share + .5))[0]  # evenly, in the order they grow
        return s.thin(name, i, share[i] ** -.72, joints)
    def short(s): return np.median(np.linalg.norm(np.diff(s.V.mean(2), axis=1), axis=2).sum(1)) < .060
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

def colour(o, slot=0):
    """what one material of o looks like from afar: the mean of its picture where the piece uses it; and how rough"""
    m = o.data.materials[slot]; b = kit.principled(m); k = b.inputs['Base Color']; rough = b.inputs['Roughness'].default_value if not b.inputs['Roughness'].is_linked else .7
    if not k.is_linked: return tuple(k.default_value)[:3], rough
    im = k.links[0].from_node.image; w, h = im.size; a = np.empty(w * h * 4, 'f4'); im.pixels.foreach_get(a); a = a.reshape(h, w, 4)[..., :3]; uv = np.empty(len(o.data.loops) * 2, 'f4'); o.data.uv_layers[0].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2) % 1.; ps = [p for p in o.data.polygons if p.material_index == slot]; li = np.concatenate([list(p.loop_indices) for p in ps]); area = np.concatenate([[p.area / p.loop_total] * p.loop_total for p in ps]) + 1e-12; c = a[np.minimum((uv[li, 1] * h).astype(int), h - 1), np.minimum((uv[li, 0] * w).astype(int), w - 1)]
    if im.colorspace_settings.name == 'sRGB': c = np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
    return tuple((c * area[:, None]).sum(0) / area.sum()), rough
def palette(objs, name, only=lambda m, o: True):
    """gives several plain materials one common one with a small picture of their colours, so that they are drawn at once"""
    old = [(o, i) for o in objs for i, m in enumerate(o.data.materials) if only(m.name, o)]; keys = {}
    for o, i in old: q, r = colour(o, i); keys.setdefault(tuple(np.round(q, 3)), []).append((o, i, r))
    if not old: return
    side = 16; n = 1
    while n < len(keys): n *= 2
    a = np.ones((side, side * n, 4), 'f4'); at = {}
    for j, (c, us) in enumerate(keys.items()):
        a[:, j * side:(j + 1) * side, :3] = c
        for o, i, r in us: at[o.name, i] = (j + .5) / n
    for q in (bpy.data.materials.get(name), bpy.data.images.get(name + '_color')):  # one of an earlier level: it must not lend its picture
        if q: q.name = 'old_' + q.name
    m = bpy.data.materials.new(name); m.use_nodes = True; b = kit.principled(m); t = m.node_tree.nodes.new('ShaderNodeTexImage'); t.image = fig.image(name + '_color', a); t.image.name = name + '_color'; m.node_tree.links.new(t.outputs[0], b.inputs['Base Color']); b.inputs['Roughness'].default_value = float(np.mean([r for u in keys.values() for _, _, r in u]))
    for o in {o.name: o for o, _ in old}.values():
        me = o.data; uv = me.uv_layers[0] if me.uv_layers else me.uv_layers.new(name='UVMap'); idx = np.empty(len(me.polygons), 'i4'); me.polygons.foreach_get('material_index', idx); new = idx.copy(); mats = list(me.materials); keep = [i for i in range(len(mats)) if (o.name, i) not in at]; to = {i: q for q, i in enumerate(keep)}
        for p in me.polygons:
            i = p.material_index
            if (o.name, i) in at:
                for l in p.loop_indices: uv.data[l].uv = (at[o.name, i], .5)
                new[p.index] = len(keep)
            else: new[p.index] = to[i]
        me.materials.clear(); [me.materials.append(mats[i]) for i in keep]; me.materials.append(m); me.polygons.foreach_set('material_index', new); me.update()

def trim(parts, extra):
    """the near version: before the pictures are baked"""
    for n in list(parts):
        k = kind(n); o = parts[n]
        if k in NEAR: fewer(o, NEAR[k])
        elif k == 'hair':
            S = Strands(o); beard = sum(Strands(q).n * 4 for q in extra if q.name.startswith('hair_brows_lip')); most = HAIR - beard; joints = min(S.k, 7); each = (joints - 1) * 2; share = min(1., most / (S.n * each))
            if share < 1 or joints < S.k: o.name = o.data.name = n + '_all'; parts[n] = S.thin(n, share, share ** -.75, joints); parts[n].data.name = n; bpy.data.objects.remove(o)
    for i, o in enumerate(extra):
        if o.name.startswith(('hair_brows', 'hair_mous', 'moustache')): n = o.name; o.name = n + '_all'; extra[i] = Strands(o).thin(n, 1., 1.15, 3); bpy.data.objects.remove(o)

def lighter(parts, extra, far_head):
    """[(name -> objects) for lod1, lod2, lod3]; taken before the near parts are joined and bound"""
    out = []; eyes = [np.array([v.co[:] for v in o.data.vertices]).mean(0) for o in extra if o.name.startswith('eyeball')]; mouths = [(np.array([v.co[:] for v in o.data.vertices]).mean(0) + [0, -.02, 0], .034, .6) for o in extra if o.name.startswith('mouth')][:1]; hair = next((o for n, o in parts.items() if kind(n) == 'hair'), None); S = Strands(hair) if hair else None; c = hair_colour(hair) if hair else None; dark = kit.material('cloth_shell', tuple(c * .44), .6) if hair else None
    for lv, most in ((1, FROM2), (2, FROM5), (3, FROM13)):
        L = {}; t = f'_l{lv}'; h = copy_of(far_head, 'head' + t); h.data.materials.clear(); h.data.materials.append(parts['head'].data.materials[0]); bits = [h]
        if lv == 3: q = np.array([v.co[:] for v in h.data.vertices]); fewer(free(h), 2700, np.max([a * np.exp(-(np.linalg.norm(q - c, axis=1) / r) ** 4) for c, r, a in [(e, .021, 1.) for e in eyes] + mouths], 0)); 'care_' in h.vertex_groups and h.vertex_groups.remove(h.vertex_groups['care_'])
        for o in extra:
            if o.name.startswith('eyeball'): bits.append(fewer(copy_of(o, o.name + t), (500, 300, 260)[lv - 1]))
            elif o.name.startswith('mouth') and lv == 1: bits.append(copy_of(o, o.name + t) if o.data.shape_keys else fewer(copy_of(o, o.name + t), 1200))
            elif o.name.startswith(('hair_', 'lash')) and lv == 1: bits.append(Strands(o).thin(o.name + t, .30, 2.4, 2))
        L['head'] = bits
        for n, o in parts.items():
            k = kind(n)
            if k in most and k != 'fur': q = fewer(copy_of(o, n + t), most[k]); L[n] = [q]
            elif k == 'fur':
                nv = 1 + max(max(p.vertices) for p in o.data.polygons if p.material_index == 0); s = Strands(o, nv); core = copy_of(o, n + 'c' + t); kit.select([core]); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='DESELECT'); core.active_material_index = 0; bpy.ops.object.material_slot_select(); bpy.ops.mesh.delete(type='VERT'); bpy.ops.object.mode_set(mode='OBJECT'); fewer(core, most[k] // 3); q = most[k] * .66 / s.tris(); q = [s.thin(n + t, q, min(q ** -.5, 4.), 5 if lv == 1 else 3), core]; L[n] = q
        if hair:
            n = hair.name
            if lv == 1: L[n] = [S.chosen('hair' + t, 17000, 3 if S.short() else 4)]  # no shell: the scalp is painted
            else: L[n] = [shell('shell' + t, S, far_head, dark, 3500 if lv == 2 else 1500)]
        out.append(L)
    return out
