"""Clothes for the shared body, all our own cutting: a loose shell is laid round the body, then draped with cloth simulation, so folds fall as they do in life.
Results are kept in .tmp/cast (by content), because draping takes a minute."""
import bpy, bmesh, hashlib, math, os, numpy as np, kit, figure as fig
from figure import ss, nrm
from mathutils import Vector
from mathutils.bvhtree import BVHTree
CACHE = os.path.join(kit.ROOT, '.tmp', 'cast')

class Form:
    """the dress form: the smooth body suit of the base, split into torso, arms and legs"""
    def __init__(s, p):
        s.p = p; F = p.G['helper-tights'][0]; s.ids = np.unique([i for f in F for i in f]); mp = np.full(len(p.co), -1); mp[s.ids] = np.arange(len(s.ids)); s.co = p.co[s.ids]; s.F = np.array([[mp[i] for i in f] for f in F]); s.W = {n: w[s.ids] for n, w in p.weights.items()}
        o = kit.mesh('form_', s.co.tolist(), s.F.tolist()); s.N = np.array([v.normal[:] for v in o.data.vertices]); bpy.data.objects.remove(o); side = lambda k: sum(w for n, w in s.W.items() if n[:-2] in k)
        s.arm = sum(w for n, w in s.W.items() if n[:9] in ('upper_arm', 'lower_arm') or n[:4] in ('hand', 'fing', 'thum')); s.leg = sum(w for n, w in s.W.items() if n[:9] in ('upper_leg', 'lower_leg') or n[:3] in ('foo', 'toe')); s.B = p.bones
        s.bvh = BVHTree.FromPolygons([Vector(v) for v in s.co], s.F.tolist()); t = s.arm < .35; s.hull = Hull(s.co[t])
        s.tri = np.concatenate([s.F[:, :3], s.F[:, [0, 2, 3]]])
    def weights(s, P, smooth=0):
        """bone weights of the nearest place on the form"""
        b = BVHTree.FromPolygons([Vector(v) for v in s.co], s.tri.tolist()); T = np.empty(len(P), int); B = np.empty((len(P), 3))
        for i, q in enumerate(P):
            c, n, t, d = b.find_nearest(Vector(q)); T[i] = t; k = 1 / (np.linalg.norm(s.co[s.tri[t]] - np.array(c), axis=1) + 1e-4); B[i] = k / k.sum()
        return {n: (w[s.tri[T]] * B).sum(1) for n, w in s.W.items() if w.max() > 0}

class Hull:
    """radius of the body's outline without its hollows, by height and direction: cloth spans hollows"""
    def __init__(s, co, z0=.70, z1=1.50, nz=81, na=96):
        s.z0, s.z1, s.nz, s.na = z0, z1, nz, na; a = np.linspace(-np.pi, np.pi, na, endpoint=False); D = np.stack([np.sin(a), -np.cos(a)], 1); R = np.zeros((nz, na)); s.cy = np.zeros(nz)
        for i, z in enumerate(np.linspace(z0, z1, nz)):
            q = co[np.abs(co[:, 2] - z) < .022][:, :2]
            if len(q) < 8: R[i] = R[i - 1]; s.cy[i] = s.cy[i - 1]; continue
            s.cy[i] = (q[:, 1].min() + q[:, 1].max()) / 2; h = ((q - [0, s.cy[i]]) @ D.T).max(0); R[i] = np.array([(h / np.maximum(np.cos(a - b), 1e-3))[np.cos(a - b) > .05].min() for b in a])
        k = np.array([1, 4, 6, 4, 1]) / 16; f = lambda M: sum(w * np.pad(M, ((2, 2), (0, 0)), 'edge')[i:i + nz] for i, w in enumerate(k)); s.R = f(f(R)); s.cy = f(s.cy[:, None])[:, 0]
    def at(s, z, a):
        u = np.clip((z - s.z0) / (s.z1 - s.z0), 0, 1) * (s.nz - 1.001); v = ((a + np.pi) / (2 * np.pi) % 1) * s.na; i, j = u.astype(int), v.astype(int); f, g = u - i, v - j; R = s.R; j2 = (j + 1) % s.na; j %= s.na; return (R[i, j] * (1 - g) + R[i, j2] * g) * (1 - f) + (R[i + 1, j] * (1 - g) + R[i + 1, j2] * g) * f
    def cyat(s, z): return np.interp(z, np.linspace(s.z0, s.z1, s.nz), s.cy)

def sub(V, F, n=1, extra=None):
    """Catmull-Clark steps; extra: per-vertex columns that are carried along"""
    o = kit.mesh('t_', np.asarray(V).tolist(), [list(map(int, f)) for f in F]); m = o.modifiers.new('s', 'SUBSURF'); m.levels = m.render_levels = n
    if extra is not None:
        for i in range(extra.shape[1]): o.data.attributes.new(f'x{i}', 'FLOAT', 'POINT').data.foreach_set('value', extra[:, i].astype('f4'))
    kit.apply_modifiers(o); out = arrays(o); ex = None
    if extra is not None:
        ex = np.empty((len(out[0]), extra.shape[1]), 'f4')
        for i in range(extra.shape[1]): t = np.empty(len(ex), 'f4'); o.data.attributes[f'x{i}'].data.foreach_get('value', t); ex[:, i] = t
    bpy.data.objects.remove(o); return out if extra is None else (*out, ex)
def arrays(o): return np.array([v.co[:] for v in o.data.vertices]), [list(q.vertices) for q in o.data.polygons]

def drape(name, V, F, pin, colliders, frames=36, bend=2.5, tension=25., mass=.35, gap=.0025, quality=7, shrink=0., damp=3.):
    """cloth simulation. pin: per vertex 0..1. colliders: (vertices, faces)"""
    key = hashlib.sha1(b''.join(np.asarray(a, 'f4').round(5).tobytes() for a in [V, pin, *[c[0] for c in colliders]]) + repr((len(F), frames, bend, tension, mass, gap, quality, shrink, damp)).encode()).hexdigest()[:12]; f = os.path.join(CACHE, f'{name}_{key}.npy')
    if os.path.exists(f): return np.load(f)
    s = bpy.context.scene; s.frame_set(1); cs = []
    for cv, cf in colliders: c = kit.mesh('collider', np.asarray(cv).tolist(), [list(map(int, x)) for x in cf]); m = c.modifiers.new('c', 'COLLISION'); c.collision.thickness_outer = gap; c.collision.cloth_friction = 12; cs.append(c)
    o = kit.mesh('cloth', np.asarray(V).tolist(), F); g = o.vertex_groups.new(name='pin')
    for i in np.where(pin > .01)[0].tolist(): g.add([i], float(pin[i]), 'REPLACE')
    m = o.modifiers.new('cloth', 'CLOTH'); q = m.settings; q.quality = quality; q.mass = mass; q.tension_stiffness = q.compression_stiffness = tension; q.shear_stiffness = tension * .35; q.bending_stiffness = bend; q.tension_damping = q.compression_damping = q.shear_damping = damp; q.bending_damping = .5; q.vertex_group_mass = 'pin'; q.pin_stiffness = 1.; q.shrink_min = shrink; q.air_damping = 2.
    m.collision_settings.distance_min = gap; m.collision_settings.collision_quality = 3; m.collision_settings.use_self_collision = False; m.point_cache.frame_start = 1; m.point_cache.frame_end = frames
    for k in range(1, frames + 1): s.frame_set(k)
    dg = bpy.context.evaluated_depsgraph_get(); e = o.evaluated_get(dg); me = e.to_mesh(); r = np.empty(len(me.vertices) * 3, 'f4'); me.vertices.foreach_get('co', r); e.to_mesh_clear(); r = r.reshape(-1, 3)
    for x in [o, *cs]: bpy.data.objects.remove(x)
    s.frame_set(1); os.makedirs(CACHE, exist_ok=True); np.save(f, r); return r

def polar(H, V): cy = H.cyat(V[:, 2]); d = V[:, :2] - np.stack([0 * cy, cy], 1); return np.arctan2(d[:, 0], -d[:, 1]), np.hypot(d[:, 0], d[:, 1]), cy

def boundary(F):
    c = {}
    for f in F:
        for a, b in zip(f, f[1:] + f[:1]): c.setdefault((min(a, b), max(a, b)), []).append((a, b))
    nx = {v[0][0]: v[0][1] for v in c.values() if len(v) == 1}; loops = []
    while nx:
        a = next(iter(nx)); l = []
        while a in nx: l.append(a); a = nx.pop(a)
        loops.append(l)
    return loops

def pick(form, mask_v):
    """faces of the form whose corners all pass"""
    F = form.F[mask_v[form.F].all(1)]; ids = np.unique(F); mp = np.full(len(form.co), -1); mp[ids] = np.arange(len(ids)); return ids, mp[F].tolist()

# ---------------------------------------------------------------- garments
def trousers(form, waist=1.075, hem=.060, hemr=.084, knee=.088, thigh=.104, ease=.016, steps=2, colliders=()):
    """high waist, full leg, straight fall"""
    B = form.B; z = form.co[:, 2]; ids, F = pick(form, (z < waist + .03) & (z > hem - .02) & (form.arm < .3)); V = form.co[ids].copy(); N = form.N[ids]; crotch = B['upper_leg_l'][1][2] - .075; low = ss(crotch + .03, crotch - .05, V[:, 2]); a, r, cy = polar(form.hull, V); R = np.maximum(form.hull.at(V[:, 2], a), r) + ease * ss(waist, waist - .10, V[:, 2]) + .004
    T = np.stack([np.sin(a) * R, cy - np.cos(a) * R, V[:, 2]], 1); inner = np.abs(V[:, 0]) < .035; T[inner & (V[:, 2] < crotch + .06)] = (V + N * .012)[inner & (V[:, 2] < crotch + .06)]; L = V.copy()
    for s, sg in (('l', 1), ('r', -1)):
        k = V[:, 0] * sg > 0; h, n, f = (B[b + s][1] for b in ('upper_leg_', 'lower_leg_', 'foot_')); zz = V[k, 2]; ax = np.interp(zz, [f[2], n[2], h[2]], [f[0], n[0], h[0]]); ay = np.interp(zz, [f[2], n[2], h[2]], [f[1] - .004, n[1] - .006, h[1]]); d = V[k, :2] - np.stack([ax, ay], 1); q = np.hypot(*d.T); want = np.interp(zz, [hem, n[2], crotch], [hemr, knee, thigh]); e = np.maximum(q + .006, want); L[k, :2] = np.stack([ax, ay], 1) + d / np.maximum(q, 1e-4)[:, None] * e[:, None]
    L[:, 0] = np.where(V[:, 0] > 0, np.maximum(L[:, 0], .004), np.minimum(L[:, 0], -.004)) * (np.abs(V[:, 0]) > 1e-4); V = T + (L - T) * low[:, None]; V[:, 2] -= .012 * ss(crotch + .10, hem, V[:, 2]) * 0; V, F = sub(V, F, steps); pin = ss(waist - .045, waist - .02, V[:, 2]); return V, F, pin

def jacket(form, hem=.755, ease=.029, sleeve=(.050, .048, .045), steps=2, pad=.004, wrist=.012, lift=.0215):
    """body and sleeves in one shell, with a skirt over the hips; closed in front, the opening is cut later"""
    B = form.B; co = form.co; hip = B['upper_leg_l'][1][2] + .055; w = np.zeros(len(co))
    for s in 'lr': e, h = B['lower_arm_' + s][1], B['hand_' + s][1]; d = nrm(h - e); t = (co - e) @ d; w = np.maximum(w, ((t > np.linalg.norm(h - e) - wrist + .004) & (co[:, 0] * (1 if s == 'l' else -1) > .2)) * 1.)
    neck = co[:, 2] > neckline(form, co) + .022
    ids, F = pick(form, ((co[:, 2] > hip) | (form.arm > .3)) & (w < .5) & ~neck); V = co[ids].copy(); N = form.N[ids]; arm = form.arm[ids]; a, r, cy = polar(form.hull, V); front = np.cos(a); waist = np.exp(-((V[:, 2] - 1.055) / .075) ** 2); E = ease * (1 - .35 * waist) + .008 * ss(1.05, hip, V[:, 2]); R = np.maximum(form.hull.at(V[:, 2], a), r) + E
    T = np.stack([np.sin(a) * R, cy - np.cos(a) * R, V[:, 2]], 1); top = ss(1.22, 1.34, V[:, 2]); li = lift * ss(.175, .115, np.abs(V[:, 0])) * ss(1.47, 1.38, V[:, 2]) + .0045; T = T + (V + N * (li + .003 * front)[:, None] - T) * top[:, None]; S = V.copy()
    for s, sg in (('l', 1), ('r', -1)):
        k = V[:, 0] * sg > 0; u, e, h = (B[b + s][1] for b in ('upper_arm_', 'lower_arm_', 'hand_')); q = V[k]; best = None
        for A, C, r0, r1 in ((u, e, sleeve[0], sleeve[1]), (e, h, sleeve[1], sleeve[2])):
            d = C - A; l = np.linalg.norm(d); d = d / l; t = np.clip((q - A) @ d, -.03 if A is u else 0, l + (.02 if C is h else 0)); c = A + d * t[:, None]; o = q - c; D = np.linalg.norm(o, axis=1); P = c + o / np.maximum(D, 1e-4)[:, None] * np.maximum(D + .0040, r0 + (r1 - r0) * np.clip(t / l, 0, 1))[:, None]; best = (D, P) if best is None else (np.minimum(D, best[0]), np.where((D < best[0])[:, None], P, best[1]))
        S[k] = best[1]; g = np.exp(-(np.linalg.norm(V[k] - (u + [sg * .012, 0, .030]), axis=1) / .050) ** 2); T[k] += np.array([sg * .5, 0, 1.]) * (g * pad)[:, None]; S[k] += np.array([sg * .5, 0, 1.]) * (g * pad)[:, None]
    V = T + (S - T) * ss(.25, .75, arm)[:, None]; V = relax(V, F, 8, ss(1.24, 1.33, V[:, 2]) * .9)
    # skirt: the lower edge continues straight down over the hips
    loop = min(boundary(F), key=lambda l: V[l, 2].mean()); m = 6; ring = V[loop]; new = [loop]; H = form.hull
    for k in range(1, m + 1):
        z = ring[:, 2] + (hem - ring[:, 2]) * k / m; an = np.arctan2(ring[:, 0], -(ring[:, 1] - H.cyat(ring[:, 2]))); Rr = np.maximum(H.at(np.maximum(z, crotch_z(form)), an) + ease + .012, np.hypot(ring[:, 0], ring[:, 1] - H.cyat(ring[:, 2]))) + .012 * k / m; c = H.cyat(np.maximum(z, crotch_z(form))); new.append(list(range(len(V), len(V) + len(loop)))); V = np.concatenate([V, np.stack([np.sin(an) * Rr, c - np.cos(an) * Rr, z], 1)])
    n = len(loop); F = F + [[new[k][(i + 1) % n], new[k][i], new[k + 1][i], new[k + 1][(i + 1) % n]] for k in range(m) for i in range(n)]; V, F = sub(V, F, steps); return V, F
def relax(V, F, n, k):
    """evens out a shell where the body is hollow (nape, armpits); k: per vertex 0..1. Open edges stay"""
    a = np.concatenate([[(f[i], f[(i + 1) % len(f)]) for i in range(len(f))] for f in F]); e = np.unique(np.sort(a, 1), axis=0); c = np.bincount(e.ravel(), minlength=len(V)).astype(float); b = np.zeros(len(V), bool); b[[i for l in boundary([list(f) for f in F]) for i in l]] = True; k = np.where(b, 0, k)[:, None]; V = V.copy()
    for _ in range(n):
        m = np.zeros_like(V); np.add.at(m, e[:, 0], V[e[:, 1]]); np.add.at(m, e[:, 1], V[e[:, 0]]); V += (m / np.maximum(c, 1)[:, None] - V) * k * .6
    return V
def neckline(form, V):
    """where a collar is sewn on: low at the collarbones, high at the nape"""
    nk = form.B['neck'][1]; return nk[2] + .006 + .32 * (np.clip(V[:, 1], nk[1] - .05, nk[1] + .07) - nk[1])
def crotch_z(form): return form.B['upper_leg_l'][1][2] - .03

def garment(name, form, V, F, mat, thick=.0022, attrs=None, weights=None):
    o = kit.mesh(name, V.tolist(), F, mat); fig.set_attr(o.data, 'rest', V)
    for k, v in (attrs or {}).items(): fig.set_attr(o.data, k, v)
    fig.add_weights(o, weights or form.weights(V))
    if thick: m = o.modifiers.new('t', 'SOLIDIFY'); m.thickness = thick; m.offset = -1; kit.apply_modifiers(o)
    o.data.shade_smooth(); return o
