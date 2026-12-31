"""Checks every clip by numbers, on three real bodies: feet in the ground, hands in the body, hands off their things, loops that do not close, steps against speed, joints beyond what people can do.
  python3 assets-src/people/check_clips.py [--art <checkout with SourceArt>] [--only clip,clip] [--worst 20] [--csv file] [--strict]
  ... --cast <folder with <id>/body.glb>    on everybody in it instead, with their hats; and then: eyes and lids, and the hat under the roof of each closed car
Needs numpy and scipy, no Blender and no Unreal. Reads SourceArt/characters/anim, people/anim, cast/anim and the bodies in SourceArt/characters. --strict: exit code 1 when anything is over twice its limit.
The bodies are moved as in the game: turns from the clip, length of the bones from the person, way of the hips by the height of the hips."""
import sys, os, glob, json, struct, argparse, numpy as np
from scipy.spatial import cKDTree
HERE = os.path.dirname(os.path.abspath(__file__)); A = lambda *a: np.array(a if len(a) > 1 else a[0], float)
BODIES = [('small', 'cricket_malloy'), ('average', 'dell_harker'), ('tall', 'tiny_mazur')]
CLIP_HIPS = .941
# what the clip has to do with the ground: S stands, L lies or sits on it, N has nothing to do with it
FREE = set('swim swim_idle ladder climb vault jump fall ride_horse ride_motorcycle drive drive_high sit_car lean_out enter_car_l enter_car_r exit_car_l exit_car_r hotwire slide step skip_rope kick takedown wagon_drive wagon_sit wagon_go wagon_stop climb_down_l climb_down_r'.split())
LIES = set('get_up_front get_up_back dive_aside fear_down fear_floor sleep down crawl death death_back death_front die_back die_front helped_up'.split())
SPEEDS = dict(walk=0, walk_b=180, walk_l=90, walk_r=-90, run=0, run_b=180, run_l=90, run_r=-90, sprint=0, crouch_walk=0, crouch_walk_b=180, crouch_walk_l=90, crouch_walk_r=-90, carry_walk=0)
# clips in which a hand is meant to lie on the body, cm that are no fault
TOUCH = dict(fear_head=5, fear_floor=5, fear_shock=5, fear_hide=5, lean_wall=5, doze_sit=5, cower=5, cover_ears=5, ears_ring=5, pray=4, clap=4, mask=6, bandage=5, laugh=5, idle_dillinger=5, eat=4, drink=4, smoke=4, light_cigarette=4, unlock=5, sax=3, takedown=3, count=2, sit=2, sit_talk=2, sit_smoke=5, idle_2=2, kneel=2, revive=2, phone=4, wipe_brow=4, tip_hat=4, sleep=6, down=6, idle_st_clair=5, idle_kelly=5)
# quick by nature: a blow, a jump, a runner's arm
QUICK = set('run run_b run_l run_r sprint melee melee_2 melee_3 melee_heavy throw kick hit stagger equip holster equip_long holster_long vault climb jump shove takedown parry slide step climb_down_l climb_down_r wagon_go fear_start fear_down sit_up sit_rise sit_drop dive_aside get_up_front get_up_back'.split())
# what looks like a fault and is none
MAY = {('serve', 'wrist'): 95, ('helped_up', 'wrist'): 95, ('helped_up', 'hip'): 145, ('down', 'wrist'): 85, ('climb', 'hip'): 155, ('ladder', 'knee'): 162, ('block', 'elbow'): 162}
LIMIT = dict(ground=2., hover=3., hand=3., loop=2., jerk=30., slip=8., elbow=150., knee=155., wrist=75., neck=80., back=75., ankle=60., hip=130., prop=5.)
WHAT = dict(ground='cm a foot is in the ground', hover='cm the feet never come down', hand='cm a palm is in the body', loop='cm between last and first pose', jerk='degrees a joint turns in one frame', slip='% speed of the standing foot is off', elbow='degrees elbow', knee='degrees knee', wrist='degrees wrist', neck='degrees head against chest', back='degrees back', ankle='degrees ankle', hip='degrees thigh', prop='cm a hand is off its thing')

def load(path):
    d = open(path, 'rb').read(); n = struct.unpack('<I', d[12:16])[0]; return json.loads(d[20:20 + n]), d[28 + n:]
def read(j, b, i):
    if 'bufferView' not in j['accessors'][i]: # a shape that moves few points: only those are written down
        c = j['accessors'][i]; x = np.zeros((c['count'], 3)); q = c.get('sparse')
        if q:
            def raw(e, t, k): v = j['bufferViews'][e['bufferView']]; return np.frombuffer(b, t, q['count'] * k, v.get('byteOffset', 0) + e.get('byteOffset', 0))
            x[raw(q['indices'], {5121: 'u1', 5123: 'u2', 5125: 'u4'}[q['indices']['componentType']], 1)] = raw(q['values'], 'f4', 3).reshape(-1, 3)
        return x
    a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; t = {5120: 'i1', 5121: 'u1', 5122: 'i2', 5123: 'u2', 5125: 'u4', 5126: 'f4'}[a['componentType']]; k = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]; o = v.get('byteOffset', 0) + a.get('byteOffset', 0); s = v.get('byteStride'); w = np.dtype(t).itemsize * k
    x = np.frombuffer(b, t, a['count'] * k, o).reshape(-1, k) if not s or s == w else np.lib.stride_tricks.as_strided(np.frombuffer(b, 'u1', offset=o), (a['count'], w), (s, 1)).copy().view(t).reshape(-1, k)
    x = x.astype(float); return x / (np.iinfo(t).max) if a.get('normalized') else x
def mats(q):
    x, y, z, w = np.moveaxis(q / np.linalg.norm(q, axis=-1, keepdims=True), -1, 0); return np.stack([1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)], -1).reshape(*q.shape[:-1], 3, 3)
def ang(u, v): return np.degrees(np.arccos(np.clip((u * v).sum(-1) / np.maximum(np.linalg.norm(u, axis=-1) * np.linalg.norm(v, axis=-1), 1e-9), -1, 1)))

class Body:
    """bones at rest, and for each bone the skin that hangs on it, in the space of the bone"""
    def __init__(s, path):
        j, b = load(path); N = j['nodes']; sk = j['skins'][0]; J = sk['joints']; par = {c: i for i, n in enumerate(N) for c in n.get('children', [])}; s.names = [N[i]['name'] for i in J]; ix = {i: k for k, i in enumerate(J)}
        order = []; seen = set()
        def walk(i):
            if i in ix and i not in seen: seen.add(i); order.append(ix[i])
            for c in N[i].get('children', []): walk(c)
        [walk(i) for i in J if par.get(i) not in ix]; s.order = order; s.par = [ix.get(par.get(i), -1) for i in J]
        s.T = A([N[i].get('translation', [0, 0, 0]) for i in J]); s.R = mats(A([N[i].get('rotation', [0, 0, 0, 1]) for i in J])); s.ix = {n: k for k, n in enumerate(s.names)}
        P, M = s.fk(s.R[None], s.T[None, s.ix['hips']]); s.rest, s.restM = P[0], M[0]; s.hipz = s.rest[s.ix['hips'], 1]; V = {}; sole = []
        for n in N:
            if 'mesh' not in n or 'skin' not in n: continue
            for p in j['meshes'][n['mesh']]['primitives']:
                a = p['attributes']
                if 'JOINTS_0' not in a: continue
                m = j['materials'][p['material']]['name'].lower() if 'material' in p else ''
                if any(w in m for w in ('hair', 'eye', 'lash', 'brow', 'teeth', 'tongue')): continue
                v, nr, jo, we = (read(j, b, a[k]) for k in ('POSITION', 'NORMAL', 'JOINTS_0', 'WEIGHTS_0')); jo = jo.astype(int); k = jo[np.arange(len(jo)), we.argmax(1)]
                for q in np.unique(k): f = k == q; V.setdefault(q, []).append((v[f], nr[f]))
        s.skin = {}
        for q, L in V.items():
            v = np.concatenate([x for x, _ in L]); nr = np.concatenate([x for _, x in L]); s.skin[s.names[q]] = ((v - s.rest[q]) @ s.restM[q], nr @ s.restM[q])
        s.soles = {}
        for e in 'lr':  # heel and ball of the shoe, from its lowest skin
            v, _ = s.skin['foot_' + e]; w = v @ s.restM[s.ix['foot_' + e]].T + s.rest[s.ix['foot_' + e]]; low = w[:, 1].min(); heel = w[w[:, 1] < low + .012]; t = 'toe_' + e; vt = s.skin.get(t, s.skin['foot_' + e])[0]; tb = s.ix[t] if t in s.skin else s.ix['foot_' + e]; wt = vt @ s.restM[tb].T + s.rest[tb]; tl = wt[wt[:, 1] < wt[:, 1].min() + .012]
            pts = [('foot_' + e, heel[heel[:, 2].argmin()]), ('foot_' + e, heel[heel[:, 2].argmax()]), (s.names[tb], tl[tl[:, 2].argmax()]), (s.names[tb], tl.mean(0))]; s.soles[e] = [(n, (A(p) - s.rest[s.ix[n]]) @ s.restM[s.ix[n]]) for n, p in pts]
        s.floor = min((s.rest[s.ix[n]] + s.restM[s.ix[n]] @ p)[1] for e in 'lr' for n, p in s.soles[e])
    def fk(s, R, hips):
        F = len(R); M = np.zeros((F, len(s.names), 3, 3)); P = np.zeros((F, len(s.names), 3))
        for k in s.order:
            q = s.par[k]
            if q < 0: M[:, k] = R[:, k]; P[:, k] = hips if s.names[k] == 'hips' else s.T[k]
            else: M[:, k] = M[:, q] @ R[:, k]; P[:, k] = P[:, q] + (M[:, q] @ s.T[k])
        return P, M
    def inside(s, P, M, pts):
        """cm that points are under the skin of trunk, head and legs: the nearest of the whole posed body counts, one bone alone is an open shell"""
        if not hasattr(s, 'part'):
            s.part = []; r = np.random.default_rng(1)
            for n in ('hips', 'spine', 'chest', 'neck', 'head', 'upper_leg_l', 'upper_leg_r', 'lower_leg_l', 'lower_leg_r', 'hat'):
                if n not in s.skin: continue
                v, m = s.skin[n]; kid = [q for q, p in enumerate(s.par) if p == s.ix.get(n) and s.names[q] in ('spine', 'chest', 'neck', 'head', 'lower_leg_l', 'lower_leg_r', 'foot_l', 'foot_r')]; ax = s.T[kid[0]] if kid else A(0, .1, 0); ax = ax / np.linalg.norm(ax)
                # the lining of a coat looks inwards, and would turn outside into inside: only what looks away from the bone counts
                mid = np.median(v, 0) if n != 'hat' else v.mean(0); c = v - mid; f = ((c - np.outer(c @ ax, ax)) * m).sum(1) > -.002; v, m = v[f], m[f]; k = r.permutation(len(v))[:1400]; s.part.append((s.ix[n], v[k], m[k]))
        out = np.zeros(pts.shape[:2])
        for f in range(len(pts)):
            V = np.concatenate([v @ M[f, k].T + P[f, k] for k, v, _ in s.part]); N = np.concatenate([m @ M[f, k].T for k, _, m in s.part]); d, i = cKDTree(V).query(pts[f], k=7, distance_upper_bound=.16)
            for q in range(pts.shape[1]):
                g = np.isfinite(d[q])
                if g.sum() >= 5 and ((((pts[f, q] - V[i[q][g]]) * N[i[q][g]]).sum(1)) < 0).mean() > .8: out[f, q] = d[q][0]
        return out * 100

def add_hat(b, path):
    """the hat, rigid on its bone, so that hands and guns can meet it. Returns how high it stands above the bone"""
    j, d = load(path); k = b.ix.get('hat', b.ix['head']); V = []; W = []
    for n in j['nodes']:
        if 'mesh' not in n or n.get('name', '').startswith('UCX'): continue
        for p in j['meshes'][n['mesh']]['primitives']: a = p['attributes']; V.append(read(j, d, a['POSITION']) + A(n.get('translation', [0, 0, 0]))); W.append(read(j, d, a['NORMAL']))
    b.skin['hat'] = (np.concatenate(V), np.concatenate(W)); b.ix.setdefault('hat', k); return float(b.skin['hat'][0][:, 1].max())
def eyes(path, b):
    """mm between the bone of an eye and the middle of its ball; share of the ball that the closed lids leave free"""
    j, d = load(path); out = []; balls, lids = {}, []
    for n in j['nodes']:
        if 'mesh' not in n or 'skin' not in n: continue
        m = j['meshes'][n['mesh']]; names = m.get('extras', {}).get('targetNames', [])
        for p in m['primitives']:
            a = p['attributes']; mat = j['materials'][p['material']]['name'].lower() if 'material' in p else ''; v = read(j, d, a['POSITION'])
            if mat.startswith('eye') and not any(w in mat for w in ('lash', 'brow')):
                jo, we = read(j, d, a['JOINTS_0']).astype(int), read(j, d, a['WEIGHTS_0']); k = jo[np.arange(len(jo)), we.argmax(1)]
                for e in 'lr': f = k == b.ix.get('eye_' + e, -1); balls.setdefault(e, []).append(v[f])
            elif mat.startswith('skin') and 'blink' in names and 'head' in mat + n.get('name', ''): t = p['targets'][names.index('blink')]; lids.append(v + read(j, d, t['POSITION']))
    for e in 'lr':
        v = np.concatenate(balls.get(e) or [np.zeros((0, 3))])
        if not len(v): out.append((None, None)); continue
        mid = (v.max(0) + v.min(0)) / 2; o = b.rest[b.ix['eye_' + e]]; half = (v.max(0) - v.min(0)) / 2; free = None
        if lids:
            q = np.concatenate(lids); g = [(x, y) for x in np.linspace(-.6, .6, 13) for y in np.linspace(-.5, .5, 21)]; q = q[(np.abs(q - mid) < half * 1.4 + .004).all(1) & (q[:, 2] > mid[2])]; tr = cKDTree(q[:, :2]) if len(q) else None
            front = lambda x, y: mid[2] + half[2] * max(0., 1 - x * x - y * y) ** .5; bad = sum(1 for x, y in g if tr is None or not any(q[i][2] > front(x, y) - .0015 for i in tr.query_ball_point(mid[:2] + A(x, y) * half[:2], .0022))); free = bad / len(g)
        out.append((float(np.linalg.norm(mid - o)) * 1000, free))
    return out
def roofs(root):
    """{car: (seat, cm from the hip point of the driver to the metal above the head)} from the models: what lies over a circle of 14 cm above the seat"""
    out = {}
    for p in sorted(glob.glob(os.path.join(root, 'vehicles', '*.glb'))):
        n0 = os.path.basename(p)[:-4]
        if any(w in n0 for w in ('_far', '_damage', '_burnt', '_lite')): continue
        j, d = load(p); N = j['nodes']; par = {c: i for i, n in enumerate(N) for c in n.get('children', [])}
        def place(i): v = A(0, 0, 0); k = i; return sum((A(N[q].get('translation', [0, 0, 0])) for q in chain_of(k)), v)
        def chain_of(i):
            while i is not None: yield i; i = par.get(i)
        seat = next((i for i, n in enumerate(N) if n.get('name') == 'seat_0'), None)
        if seat is None: continue
        s0 = place(seat); low = []
        for i, n in enumerate(N):
            if 'mesh' not in n or n.get('name', '').startswith('UCX') or 'glass' in n.get('name', ''): continue
            for p_ in j['meshes'][n['mesh']]['primitives']:
                if 'indices' not in p_: continue
                v = read(j, d, p_['attributes']['POSITION']) + place(i); t = v[read(j, d, p_['indices']).astype(int).reshape(-1, 3)]; c = t.mean(1); low.append(c[(np.hypot(c[:, 0] - s0[0], c[:, 2] - s0[2]) < .16) & (c[:, 1] > s0[1] + .55)][:, 1])
        q = np.concatenate(low) if low else np.zeros(0); out[n0] = float((q.min() - s0[1]) * 100) if len(q) else None
    return out

def clip(path, body):
    j, b = load(path); N = j['nodes']; a = j['animations'][0]; F = max(j['accessors'][s['input']]['count'] for s in a['samplers']); T = max(j['accessors'][s['input']]['max'][0] for s in a['samplers']); R = np.repeat(body.R[None], F, 0); H = np.repeat(A(0, CLIP_HIPS, 0)[None], F, 0)
    for c in a['channels']:
        n = N[c['target']['node']].get('name'); s = a['samplers'][c['sampler']]
        if n not in body.ix: continue
        v = read(j, b, s['output'])
        if s.get('interpolation') == 'CUBICSPLINE': v = v[1::3]
        if len(v) != F: v = np.repeat(v[:1], F, 0) if len(v) == 1 else v[np.linspace(0, len(v) - 1, F).round().astype(int)]
        if c['target']['path'] == 'rotation': R[:, body.ix[n]] = mats(v)
        elif c['target']['path'] == 'translation' and n == 'hips': H = v
    P, M = body.fk(R, H * (body.hipz / CLIP_HIPS)); return P, M, T

def palm(b, P, M, e):
    w, f, l = (P[:, b.ix[n + e]] for n in ('hand_', 'finger1_', 'finger4_')); F = (f + l) / 2 - w; F /= np.linalg.norm(F, axis=1, keepdims=True); T = f - l; T /= np.linalg.norm(T, axis=1, keepdims=True); return w + F * .075 + np.cross(F, T) * (-.03 if e == 'r' else .03), F, T

def look(name, info, b, P, M, T):
    """{measure: (value, seconds)}"""
    I = b.ix; F = len(P); t = lambda i: round(float(i) * T / max(1, F - 1), 2); out = {}; loop = bool(info.get('loop')); size = b.hipz / CLIP_HIPS
    def put(k, v, sign=1): i = int(np.argmax(v)); out[k] = (float(v[i]), t(i))
    S = {e: np.stack([P[:, I[n]] + M[:, I[n]] @ p for n, p in b.soles[e]], 1) for e in 'lr'}; low = np.stack([S[e][:, :, 1].min(1) for e in 'lr'], 1) * 100 - b.floor * 100
    if name not in FREE and not name.startswith(('enter_', 'exit_')):
        put('ground', -low.min(1))
        if name not in LIES: near = low.min(1); out['hover'] = (float(np.percentile(near, 20)), t(near.argmin()))
    for e, o in (('l', 'r'), ('r', 'l')):
        p, f, th = palm(b, P, M, e); w = P[:, I['hand_' + e]]; g = np.arange(0, F, max(1, F // 45)); worst = np.zeros(F); worst[g] = b.inside(P[g], M[g], np.stack([p, w + f * .10], 1)[g]).max(1)
        v = max(0, worst.max() - TOUCH.get(name, 0))
        if v > out.get('hand', (0,))[0]: out['hand'] = (float(v), t(worst.argmax()))
    if loop: d = np.linalg.norm(P[-1] - P[0], axis=1) * 100; out['loop'] = (float(d.max()), t(F - 1))
    rel = np.stack([np.einsum('fji,fjk->fik', M[:, b.par[k]], M[:, k]) if b.par[k] >= 0 else M[:, k] for k in range(len(b.names))], 1); step = np.degrees(np.arccos(np.clip((np.einsum('fkij,fkij->fk', rel[1:], rel[:-1]) - 1) / 2, -1, 1))) * (T / max(1, F - 1) * 30) ** -1 if F > 1 else np.zeros((1, 1)); big = [k for k, n in enumerate(b.names) if not n.startswith(('finger', 'thumb', 'toe', 'eye', 'jaw', 'hat', 'weapon'))]; put('jerk', step[:, big].max(1))
    seg = lambda a, c: P[:, I[c]] - P[:, I[a]]
    for e in 'lr':
        fin = (P[:, I['finger2_' + e]] + P[:, I['finger3_' + e]]) / 2 - P[:, I['hand_' + e]]; up = M[:, I['chest']] @ b.restM[I['chest']].T
        shin = seg('lower_leg_' + e, 'foot_' + e); foot = seg('foot_' + e, 'toe_' + e); r0 = ang(b.rest[I['foot_' + e]] - b.rest[I['lower_leg_' + e]], b.rest[I['toe_' + e]] - b.rest[I['foot_' + e]])
        for k, v in (('elbow', ang(seg('upper_arm_' + e, 'lower_arm_' + e), seg('lower_arm_' + e, 'hand_' + e))), ('knee', ang(seg('upper_leg_' + e, 'lower_leg_' + e), shin)), ('wrist', ang(seg('lower_arm_' + e, 'hand_' + e), fin)), ('ankle', abs(ang(shin, foot) - r0)), ('hip', ang(seg('upper_leg_' + e, 'lower_leg_' + e), np.einsum('fij,j->fi', M[:, I['hips']] @ b.restM[I['hips']].T, A(0, -1, 0))))):
            if v.max() > out.get(k, (0,))[0]: put(k, v)
    turn = lambda a, c: np.degrees(np.arccos(np.clip((np.einsum('fij,fij->f', M[:, I[a]] @ b.restM[I[a]].T, M[:, I[c]] @ b.restM[I[c]].T) - 1) / 2, -1, 1)))
    put('neck', turn('chest', 'head')); put('back', turn('hips', 'chest'))
    if name in SPEEDS and info.get('speed'):
        a = np.radians(SPEEDS[name]); way = A(np.sin(a), 0, np.cos(a)); dt = T / (F - 1); v = []
        for e in 'lr':
            z = S[e].mean(1); q = S[e][:, :, 1].min(1) * 100 - b.floor * 100; hold = (q[1:] < 1.2) & (q[:-1] < 1.2); k = S[e][:, :, 1].argmin(1); d = np.stack([(S[e][i + 1, k[i]] - S[e][i, k[i]]) @ way for i in range(F - 1)]) / dt; v += list(-d[hold])
        want = info['speed'] / 100 * size
        if v: out['slip'] = (abs(float(np.median(v)) / want - 1) * 100, 0.)
    for k, v in prop(name, b, P, M, size).items(): put(k, v)
    return out

def prop(name, b, P, M, size):
    """distance of the hands from the thing that BCNPCActs.cpp puts there, cm"""
    L, R = palm(b, P, M, 'l')[0], palm(b, P, M, 'r')[0]; gap = np.linalg.norm(L - R, axis=1); fl = b.floor; X = lambda v: abs(v) * 100
    if name == 'sweep': u = (L - R) / gap[:, None]; z = (L[:, 1] - fl) / np.maximum(.3, u[:, 1]) / 1.31; end = L[:, 1] - u[:, 1] * 1.31 * np.clip(z, .7, 1.35) - fl; return dict(prop=X(end))
    if name in ('read', 'read_sit'): return dict(prop=np.sort(X(gap - .43 * np.clip(gap / .43, .35, 1.1)))[:int(len(gap) * .7)].max() * np.ones(1))
    if name == 'carry': return dict(prop=X(gap - .539 * np.clip(gap / .539, .4, 1.1)))
    if name == 'hang_line': k = np.maximum(L[:, 1], R[:, 1]) > (1.62 * size + fl); return dict(prop=np.median(X(np.maximum(L[k, 1], R[k, 1]) - fl - 1.83 * size)) * np.ones(1)) if k.any() else {}
    if name == 'skip_rope': return dict(prop=np.maximum(0, 8 - (S_low(b, P, M))[P[:, b.ix['hips'], 1].argmax()][None]))
    return {}
def S_low(b, P, M): return np.stack([(P[:, b.ix[n]] + M[:, b.ix[n]] @ p)[:, 1] for e in 'lr' for n, p in b.soles[e]], 1).min(1) * 100 - b.floor * 100

def most(n, k): return MAY.get((n, k), 50. if k == 'jerk' and n in QUICK else LIMIT[k])
if __name__ == '__main__':
    q = argparse.ArgumentParser(); q.add_argument('--art', default=os.environ.get('BC_ART_ROOT', os.path.join(HERE, '..', '..'))); q.add_argument('--only'); q.add_argument('--cast'); q.add_argument('--worst', type=int, default=20); q.add_argument('--csv'); q.add_argument('--strict', action='store_true'); o = q.parse_args()
    root = os.path.join(o.art, 'unreal', 'BonnieClyde', 'SourceArt'); B = [(n, Body(os.path.join(root, 'characters', w, 'body.glb'))) for n, w in BODIES]; C, info = {}, {}; tops = {}
    if o.cast:
        B = []
        for p in sorted(glob.glob(os.path.join(o.cast, '*', 'body.glb'))): n = os.path.basename(os.path.dirname(p)); b = Body(p); B.append((n, b)); hats = glob.glob(os.path.join(os.path.dirname(p), 'hat_*.glb')); tops[n] = (p, add_hat(b, hats[0]) if hats else None)
    for area in ('characters', 'cast', 'people'):
        d = os.path.join(root, area, 'anim')
        if os.path.isdir(d):
            C.update({f[:-4]: os.path.join(d, f) for f in sorted(os.listdir(d)) if f.endswith('.glb')}); p = os.path.join(d, 'clips.json'); info.update(json.load(open(p)) if os.path.exists(p) else {})
    rows = []
    for n in (o.only.split(',') if o.only else C):
        for size, b in B:
            for k, (v, t) in look(n, info.get(n, {}), b, *clip(C[n], b)).items(): rows.append((v / most(n, k), n, k, v, t, size))
    best = {}
    for r in rows: best[r[1:3]] = max(best.get(r[1:3], (0,)), r)
    top = sorted(best.values(), reverse=True); bad = [r for r in top if r[0] > 1]
    print(f'{len(C) if not o.only else len(o.only.split(","))} clips, {len(B)} bodies: {len(bad)} of {len(best)} measures over their limit, in {len({r[1] for r in bad})} clips'); print('\n| Clip | Measured | Limit | What | Second | Body |\n|---|---|---|---|---|---|')
    for r in bad[:o.worst]: print(f'| {r[1]} | {r[3]:.1f} | {most(r[1], r[2]):.0f} | {WHAT[r[2]]} | {r[4]:.2f} | {r[5]} |')
    if o.cast:
        print('\n| Person | Eye bone off, mm | Eye not covered in a blink | From the seat to the top of the head, with the hat, driving, cm |\n|---|---|---|---|'); need, bare = {}, {}
        for n, b in B:
            P, M, T = clip(C.get('drive', C['sit']), b); up = lambda k: ((b.skin[k][0] @ M[0, b.ix[k]].T + P[0, b.ix[k]])[:, 1].max() - P[0, b.ix['hips'], 1]) * 100; bare[n] = up('head'); need[n] = max(bare[n], up('hat') if 'hat' in b.skin else 0); e = eyes(tops[n][0], b); f = lambda i, w: ' '.join('-' if x[i] is None else w % x[i] for x in e)
            print(f'| {n} | {f(0, "%.1f")} | {" ".join("-" if x[1] is None else "%d%%" % round(100 * x[1]) for x in e)} | {bare[n]:.0f}, {need[n]:.0f} |')
        room = {k: v for k, v in roofs(root).items() if v}; print('\nRoofs lower than the hats, cm of hat in the metal: ' + ('; '.join(f'{k} ({v:.0f} cm): ' + ', '.join(f'{n} {need[n] - v:.0f}' for n in need if need[n] > v) for k, v in room.items() if max(need.values()) > v) or 'none') + f'. {len(room)} cars with a roof.')
    if o.csv: open(o.csv, 'w').write('clip,measure,value,limit,second,body\n' + ''.join(f'{r[1]},{r[2]},{r[3]:.2f},{most(r[1], r[2])},{r[4]},{r[5]}\n' for r in sorted(rows, key=lambda r: -r[0])))
    if o.strict and any(r[0] > 2 for r in top): sys.exit(1)
