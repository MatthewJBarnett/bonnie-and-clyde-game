"""Clips for the shared skeleton, made from goals: where the hips, feet and hands are, where the person looks. Joint angles follow by inverse kinematics, so feet stay planted and hands stay on things.
tools/blender.sh assets-src/cast/anim.py build            all clips to SourceArt/characters/anim/<clip>.glb, 30 frames a second
tools/blender.sh assets-src/cast/anim.py look <clip> <who> [n]   n pictures of one exported person playing it: shots/blender/clip_<clip>.jpg
Space: metres, the person faces -Y, their left is +X, feet on z = 0, average man of 1.75 m. The hips are the first bone of the skeleton, so a clip carries the body itself (no root motion).
Cars: the person stands at the door point of ABCVehicle::GetDoorTransform, facing the car. Measures below are the average of the seat table in BCVehicleSpecs.cpp."""
import sys, os, math, json, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import base
A = lambda *a: np.array(a if len(a) > 1 else a[0], float); nrm = lambda v: v / max(np.linalg.norm(v), 1e-9); FPS = 30; UP = A(0, 0, 1)
def rot(axis, deg): x, y, z = nrm(A(axis)); a = math.radians(deg); K = A([[0, -z, y], [z, 0, -x], [-y, x, 0]]); return np.eye(3) + math.sin(a) * K + (1 - math.cos(a)) * K @ K
def quat(R):
    t = np.trace(R)
    if t > 0: s = math.sqrt(t + 1) * 2; return A(.25 * s, (R[2, 1] - R[1, 2]) / s, (R[0, 2] - R[2, 0]) / s, (R[1, 0] - R[0, 1]) / s)
    i = int(np.argmax(np.diag(R))); j, k = (i + 1) % 3, (i + 2) % 3; s = math.sqrt(max(1 + R[i, i] - R[j, j] - R[k, k], 1e-12)) * 2; q = np.zeros(4); q[0] = (R[k, j] - R[j, k]) / s; q[1 + i] = .25 * s; q[1 + j] = (R[j, i] + R[i, j]) / s; q[1 + k] = (R[k, i] + R[i, k]) / s; return q

class Rig:
    def __init__(s, p=None):
        import finish; p = p or base.person(dict(sex='male', age=30), {}, 1.75); s.pos = {n: A(p.bones[n][1]) for n in p.bones}; s.par = {b[0]: b[1] for b in base.bone_table()}; s.names = [b[0] for b in base.bone_table()]; s.R = {n: M.T for n, M in finish.axes().items()}; s.tip = {n: A(p.bones[n][2]) for n in p.bones}; s.hipz = s.pos['hips'][2]; s.ankle = s.pos['foot_l'][2]
    def solve(s, g):
        """goals of one moment -> {bone: turn in its own axes}, hips offset. See POSE for the goals"""
        D, W, P, R = {}, {}, {'hips': A(g['hips'])}, s.R  # D: world turn away from rest; P: joint places
        yaw, pitch, roll = g['turn']; B = rot(UP, yaw); D['hips'] = B @ rot((1, 0, 0), pitch) @ rot((0, -1, 0), roll); tw, bend, side = g['spine']  # positive pitch and bend lean forward
        put = lambda n: P.__setitem__(n, P[s.par[n]] + D[s.par[n]] @ (s.pos[n] - s.pos[s.par[n]]))
        for n, k in (('spine', .45), ('chest', .55)): put(n); D[n] = D[s.par[n]] @ rot(UP, tw * k) @ rot((1, 0, 0), bend * k) @ rot((0, -1, 0), side * k)
        ly, lp, lr = g['look']; H = rot(UP, ly) @ rot((1, 0, 0), lp) @ rot((0, -1, 0), lr); put('neck'); c = D['chest']; e = c.T @ H; ang = math.degrees(math.acos(np.clip((np.trace(e) - 1) / 2, -1, 1))); ax = A(e[2, 1] - e[1, 2], e[0, 2] - e[2, 0], e[1, 0] - e[0, 1]); ang = min(ang, 85); D['neck'] = c @ (rot(ax, ang * .4) if ang > .01 else np.eye(3)); put('head'); D['head'] = c @ (rot(ax, ang) if ang > .01 else np.eye(3))
        for n in ('jaw', 'eye_l', 'eye_r'): put(n); D[n] = D['head']
        for i, (e, sg) in enumerate((('l', 1), ('r', -1))):
            put('shoulder_' + e); D['shoulder_' + e] = D['chest'] @ rot((0, 1, 0), sg * g['drop'][i]) @ rot(UP, -sg * g['shrug'][i])
            s.limb(D, P, put, 'upper_arm_' + e, 'lower_arm_' + e, 'hand_' + e, A(g['hand_' + e]), nrm(A(g['elbow_' + e])))
            y = nrm(A(g['point_' + e])); x = np.cross(y, nrm(A(g['palm_' + e]))); x = nrm(x); D['hand_' + e] = np.stack([x, y, np.cross(x, y)], 1) @ R['hand_' + e].T
            put('upper_leg_' + e); s.limb(D, P, put, 'upper_leg_' + e, 'lower_leg_' + e, 'foot_' + e, A(g['foot_' + e]), nrm(A(g['knee_' + e])), leg=True); fy, fp = g['toes_' + e]; D['foot_' + e] = rot(UP, fy) @ rot((1, 0, 0), fp); put('toe_' + e); D['toe_' + e] = rot(UP, fy) @ rot((1, 0, 0), min(fp, 0) if fp < 0 else fp * .25)
            c1, c2 = g['curl_' + e]
            for n in s.names:
                if n.endswith('_' + e) and n[:6] in ('finger', 'thumb1', 'thumb2', 'thumb3'):
                    k = c2 * .55 if n[0] == 't' else c1 * (1.15 if '_2_' in n else .8 if '_3_' in n else .95) * (1 + .06 * (int(n[6]) - 2) if n[0] == 'f' else 1); D[n] = D[s.par[n]] @ R[n] @ rot((1, 0, 0), k) @ R[n].T
        out = {}
        for n in s.names:
            q = s.par[n]; rel = R[n].T @ (np.eye(3) if q is None else D[q].T) @ D[n] @ R[n]; out[n] = quat(rel)
        return out, R['hips'].T @ (P['hips'] - s.pos['hips'])
    def limb(s, D, P, put, a, b, c, goal, pole, leg=False):
        """two-bone IK. pole: the way elbow or knee points"""
        put(a); l1 = np.linalg.norm(s.pos[b] - s.pos[a]); l2 = np.linalg.norm(s.pos[c] - s.pos[b]); v = goal - P[a]; d = np.clip(np.linalg.norm(v), abs(l1 - l2) + .02, (l1 + l2) * .998); v = nrm(v); k = nrm(pole - v * (pole @ v)); ca = np.clip((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d), -1, 1); u1 = nrm(v * ca + k * math.sqrt(1 - ca * ca)); m = P[a] + u1 * l1; u2 = nrm(P[a] + v * d - m)
        h = nrm(np.cross(u1, u2) if np.linalg.norm(np.cross(u1, u2)) > 1e-3 else np.cross(v, -k)); h0 = lambda n: s.R[n][:, 0]
        for n, ch, u in ((a, b, u1), (b, c, u2)):
            d0 = nrm(s.pos[ch] - s.pos[n]); x0 = nrm(h0(n) - d0 * (h0(n) @ d0)); x1 = nrm(h - u * (h @ u)); F0 = np.stack([d0, x0, np.cross(d0, x0)], 1); F1 = np.stack([u, x1, np.cross(u, x1)], 1); D[n] = F1 @ F0.T
            put(ch)

def stand(rig, **k):
    """a person standing easily. Every goal can be replaced"""
    z = rig.hipz - .012; g = dict(hips=(0, .005, z), turn=(0, 0, 0), spine=(0, 0, 0), look=(0, 0, 0), drop=(9, 9), shrug=(0, 0), foot_l=(.105, .01, rig.ankle), foot_r=(-.105, -.01, rig.ankle), toes_l=(9, 0), toes_r=(-9, 0), knee_l=(.18, -1, 0), knee_r=(-.18, -1, 0),
     hand_l=(.250, -.045, z - .112), hand_r=(-.250, -.045, z - .112), elbow_l=(.16, 1., 0), elbow_r=(-.16, 1., 0), point_l=(.02, -.10, -1), point_r=(-.02, -.10, -1), palm_l=(-1, .12, 0), palm_r=(1, .12, 0), curl_l=(20, 16), curl_r=(20, 16)); g.update(k); return g

def seated(rig, at, F, hands='wheel', car=True, **k):
    """sitting with the hips at `at`, facing the direction F. In a car the floor is close below the seat and the legs reach ahead: ankles .155 below the hips and .76 ahead (measured in all models, see BCVehicleFit.inl)"""
    f, u = (.76, -.155) if car else (.60, -.335)
    at, F = A(at), nrm(A(F)); L = np.cross(UP, F); yaw = math.degrees(math.atan2(F[0], -F[1])); w = lambda f, l, u: at + F * f + L * l + UP * u; v = lambda f, l, u: F * f + L * l + UP * u
    g = stand(rig, hips=at, turn=(yaw, -10, 0), spine=(0, 2, 0), look=(yaw, 3, 0), foot_l=w(f, .13, u), foot_r=w(f, -.15, u), toes_l=(yaw + 6, -38 if car else -14), toes_r=(yaw - 6, -38 if car else -14), knee_l=v(.3, .25, 1), knee_r=v(.3, -.25, 1), drop=(4, 4))
    if hands == 'wheel': g.update(hand_l=w(.365, .185, .265), hand_r=w(.365, -.185, .265), elbow_l=v(-.2, .8, -1), elbow_r=v(-.2, -.8, -1), point_l=v(.75, -.35, .5), point_r=v(.75, .35, .5), palm_l=v(.45, -.75, -.35), palm_r=v(.45, .75, -.35), curl_l=(52, 38), curl_r=(52, 38))
    else: g.update(hand_l=w(.27, .115, .075), hand_r=w(.27, -.115, .075), elbow_l=v(-.4, .8, -.5), elbow_r=v(-.4, -.8, -.5), point_l=v(.92, -.18, -.28), point_r=v(.92, .18, -.28), palm_l=v(-.25, -.05, -1), palm_r=v(-.25, .05, -1), curl_l=(24, 14), curl_r=(24, 14))
    g.update(k); return g

def mirror(g):
    m = {}; flip = lambda v: (-v[0], *v[1:]); sw = lambda n: n[:-1] + ('r' if n[-1] == 'l' else 'l') if n[-2:] in ('_l', '_r') else n
    for n, v in g.items():
        if n in ('turn', 'look'): m[n] = (-v[0], v[1], -v[2])
        elif n == 'spine': m[n] = (-v[0], v[1], -v[2])
        elif n in ('drop', 'shrug'): m[n] = (v[1], v[0])
        elif n[:4] == 'toes': m[sw(n)] = (-v[0], v[1])
        elif n[:4] == 'curl': m[sw(n)] = v
        else: m[sw(n)] = flip(v)
    return m

def curve(T, V, t, loop=False):
    """smooth through the keys without overshoot, so that what is held still stays still"""
    T, V = A(T), A(V)
    if loop: T = np.r_[T[-2] - T[-1] + T[0], T, T[-1] + T[1] - T[0]]; V = np.r_[V[-2:-1], V, V[1:2]]
    h = np.diff(T); d = np.diff(V, axis=0) / h[:, None]; m = np.zeros_like(V); s = d[:-1] * d[1:]; w1, w2 = 2 * h[1:] + h[:-1], h[1:] + 2 * h[:-1]
    with np.errstate(divide='ignore', invalid='ignore'): m[1:-1] = np.where(s > 0, (w1 + w2)[:, None] / (w1[:, None] / d[:-1] + w2[:, None] / d[1:]), 0)
    i = np.clip(np.searchsorted(T, t, 'right') - 1, 0, len(T) - 2); u = ((t - T[i]) / h[i])[:, None]; H = h[i][:, None]; return (1 + 2 * u) * (1 - u) ** 2 * V[i] + u * (1 - u) ** 2 * H * m[i] + u * u * (3 - 2 * u) * V[i + 1] + u * u * (u - 1) * H * m[i + 1]

def play(keys, loop=False, life=None):
    """keys: [(seconds, goals)] -> goals for every frame. life(t, goals) adds breathing and the like"""
    T = [k for k, _ in keys]; n = int(round((T[-1] - T[0]) * FPS)) + 1; t = np.linspace(T[0], T[-1], n); C = {g: curve(T, [np.asarray(q[g], float) for _, q in keys], t, loop) for g in keys[0][1]}; out = []
    for i in range(n):
        g = {k: C[k][i].copy() for k in C}
        if life: life(t[i], g)
        out.append(g)
    return out

# ---------------------------------------------------------------- the clips
CLIPS = {}
def clip(name, loop=False, **info): return lambda f: CLIPS.__setitem__(name, (f, loop, info)) or f
SEAT = A(-.12, -1.21, .82); CAR = A(1., 0, 0)  # left door: the seat as seen from the door point; the car's nose is on the person's left

def getting_in(rig):
    a = rig.ankle; S = lambda **k: stand(rig, **k); sit = seated(rig, SEAT, CAR); F = lambda f, l, u: SEAT + CAR * f + A(0, 1, 0) * l + UP * u  # l: towards the open door
    return [(0., S()),
     (.22, S(hips=(.035, -.10, rig.hipz - .02), turn=(8, 5, -2), spine=(4, 8, 0), look=(10, 14, 0), foot_r=(-.09, -.12, a + .09), toes_r=(-4, 18), hand_l=(.30, -.50, 1.12), elbow_l=(.7, .4, -.6), point_l=(-.1, -1, .15), palm_l=(-1, 0, -.1), curl_l=(34, 20), hand_r=(-.25, -.12, .90))),
     (.48, S(hips=(-.01, -.40, rig.hipz + .02), turn=(24, 20, -4), spine=(6, 24, 0), look=(34, 26, 0), foot_r=(-.02, -.80, .50), toes_r=(16, 0), knee_r=(-.1, -1, .4), hand_l=(.32, -.62, 1.14), elbow_l=(.8, .5, -.5), point_l=(.1, -1, .2), palm_l=(-1, 0, 0), curl_l=(55, 34), hand_r=(-.30, -.72, 1.12), elbow_r=(-.8, .2, -.6), point_r=(-.1, -.9, -.2), palm_r=(.2, -.2, -1), curl_r=(26, 14))),
     (.74, S(hips=(-.085, -.86, .93), turn=(60, 16, 2), spine=(8, 30, 2), look=(72, 24, 0), foot_l=(.14, -.10, a + .16), toes_l=(38, 26), knee_l=(.8, -.7, .4), foot_r=(.24, -1.18, .51), toes_r=(62, 0), knee_r=(.8, -.5, .7), hand_l=(.36, -.72, 1.13), elbow_l=(.4, .9, -.4), point_l=(.5, -.8, .1), palm_l=(-.6, -.6, 0), curl_l=(50, 30), hand_r=(-.16, -1.32, .93), elbow_r=(-.7, -.5, .2), point_r=(.15, -.75, -.65), palm_r=(-.2, -.4, -1), curl_r=(14, 8))),
     (.98, dict(sit, hips=F(0, 0, .012), turn=(86, -2, 0), spine=(4, 16, 0), look=(96, 16, 0), foot_l=F(.44, .40, -.16), toes_l=(80, 6), knee_l=(.3, .3, 1), foot_r=F(.66, -.13, -.150), hand_l=F(.36, .54, .30), elbow_l=(-.2, .8, -.5), point_l=(.5, .75, .1), palm_l=(.7, -.5, -.1), curl_l=(22, 12), hand_r=F(.24, -.22, .22), elbow_r=(-.4, -.8, -.5))),
     (1.20, dict(sit, turn=(90, -8, 0), spine=(8, 8, 2), look=(112, 8, 0), foot_l=F(.70, .15, -.14), hand_l=F(.30, .50, .16), elbow_l=(-.4, .7, -.6), point_l=(.55, .80, -.05), palm_l=(.8, -.5, 0), curl_l=(56, 34), hand_r=F(.36, -.18, .30))),
     (1.36, dict(sit, spine=(3, 4, 0), look=(98, 4, 0), hand_l=F(.22, .30, .16), elbow_l=(-.6, .7, -.5), point_l=(.75, .55, .05), palm_l=(.6, -.7, 0), curl_l=(50, 30))),
     (1.50, sit)]
@clip('enter_car_l')
def _(rig): return play(getting_in(rig))
@clip('enter_car_r')
def _(rig): return play([(t, mirror(g)) for t, g in getting_in(rig)])

def getting_out(rig):
    """left door again. The person ends standing at the door point with the car behind them"""
    a = rig.ankle; P0 = A(.12, 1.21, .82); N = A(-1., 0, 0); sit = seated(rig, P0, N); F = lambda f, l, u: P0 + N * f + A(0, -1, 0) * l + UP * u; S = lambda **k: stand(rig, **k)
    return [(0., sit),
     (.18, dict(sit, spine=(10, 8, 0), look=(-74, 8, 0), hand_l=F(.36, .46, .16), elbow_l=(.4, -.7, -.6), point_l=(-.6, -.75, 0), palm_l=(-.7, .6, 0), curl_l=(50, 30))),
     (.42, dict(sit, hips=F(.02, .10, .03), turn=(-62, 4, 0), spine=(12, 20, 0), look=(-30, 16, 0), foot_l=F(.34, .72, -.40), toes_l=(-36, 4), knee_l=(-.4, -.7, .7), hand_l=F(.24, .68, .26), elbow_l=(.2, -.6, -.7), point_l=(-.3, -.95, .1), palm_l=(-.9, .3, -.2), curl_l=(46, 30), hand_r=F(.20, -.36, .12), elbow_r=(.2, .9, .0), point_r=(-.4, .1, -.9), palm_r=(.2, 0, -1), curl_r=(12, 8))),
     (.70, S(hips=(.05, .62, .90), turn=(-34, 18, 0), spine=(6, 26, 0), look=(-8, 18, 0), foot_l=(.10, .12, a), toes_l=(-6, 0), knee_l=(-.1, -1, .2), foot_r=(-.12, .74, .52), toes_r=(-30, 12), knee_r=(-.5, -.8, .3), hand_l=(.42, .20, .94), elbow_l=(.8, .5, -.3), point_l=(.15, -.75, -.60), palm_l=(-.75, .1, -.5), curl_l=(30, 18), hand_r=(-.26, .72, .92), elbow_r=(-.6, .7, -.2), point_r=(-.1, -.3, -.9), palm_r=(.9, .2, -.2))),
     (.96, S(hips=(.03, .20, rig.hipz - .015), turn=(-10, 9, 0), spine=(3, 12, 0), look=(6, 8, 0), foot_l=(.10, .06, a), toes_l=(4, 0), foot_r=(-.13, .30, a + .15), toes_r=(-14, 20), hand_l=(.34, .16, .94), hand_r=(-.27, .10, .90))),
     (1.18, S(hips=(-.01, .03, rig.hipz - .010), turn=(0, 2, 0), spine=(-3, 3, 0), look=(24, 2, 0), foot_r=(-.11, .0, a + .02), toes_r=(-9, 4), hand_l=(.275, .02, .86), hand_r=(-.262, -.12, .87))),
     (1.40, S())]
@clip('exit_car_l')
def _(rig): return play(getting_out(rig))
@clip('exit_car_r')
def _(rig): return play([(t, mirror(g)) for t, g in getting_out(rig)])

def breath(t, g, rate=.25, k=1.): b = math.sin(2 * math.pi * rate * t); g['spine'][1] -= .8 * b * k; g['drop'] -= 1.0 * b * k; g['look'][1] += .5 * b * k
ORIGIN = lambda rig: A(0, 0, rig.hipz); AHEAD = A(0, -1., 0)
@clip('drive', True)
def _(rig): return driving(rig)
@clip('drive_high', True)
def _(rig): return driving(rig, foot_l=(.17, -.52, -.300), foot_r=(-.17, -.52, -.300), toes_l=(8, -12), toes_r=(-8, -12))  # Mack and tractor: upright, the floor far below, feet either side
def driving(rig, foot_l=None, foot_r=None, **k):  # small corrections on the wheel, a look at the mirror, the road in the back
    o = ORIGIN(rig); s = lambda w, look, lean=0: seated(rig, o, AHEAD, look=(look, 3, 0), spine=(0, 2, lean), hand_l=o + A(.185, -.365, .265 + w), hand_r=o + A(-.185, -.365, .265 - w), **({} if not foot_l else dict(k, foot_l=o + A(foot_l), foot_r=o + A(foot_r))))
    def life(t, g): breath(t, g); j = .0035 * math.sin(t * 2 * math.pi * 1.5) + .002 * math.sin(t * 2 * math.pi * 2.5 + 1); g['spine'][1] += j * 180; g['look'][1] -= j * 150
    return play([(0, s(0, 0)), (1.2, s(.022, 2)), (2.2, s(-.012, -3)), (3.0, s(.006, -26)), (3.7, s(.004, -24)), (4.4, s(-.022, 1)), (6.0, s(0, 0))], True, life)
@clip('sit', True)
def _(rig):  # a passenger: hands on the thighs, watching the fields go by
    return passenger(rig, False)
@clip('sit_car', True)
def _(rig): return passenger(rig, True)  # the same in a car, legs stretched out
def passenger(rig, car):
    o = ORIGIN(rig); s = lambda look, tip=3, lean=0, **k: seated(rig, o, AHEAD, 'lap', car, look=(look, tip, 0), spine=(look * .12, 4, lean), **k)
    def life(t, g): breath(t, g); g['spine'][1] += .5 * math.sin(t * 2 * math.pi * 1.25); g['spine'][2] += .5 * math.sin(t * 2 * math.pi * .5)
    return play([(0, s(0)), (1.4, s(2)), (2.4, s(-34, 1, 1)), (4.2, s(-38, 2, 1)), (5.2, s(4, 6)), (6.6, s(22, 2, -1)), (8, s(0))], True, life)
@clip('hotwire', True)
def _(rig):  # bent under the dash, twisting two wires, glancing up at the street
    o = ORIGIN(rig); H = lambda a, b, tip, look, lean: seated(rig, o, AHEAD, spine=(-6, lean, 0), look=(look, tip, 0), hand_l=o + A(.045, -.50, .085) + A(*a), hand_r=o + A(-.055, -.50, .075) + A(*b), elbow_l=(.9, .2, -.6), elbow_r=(-.9, .2, -.6), point_l=(-.35, -.8, .35), point_r=(.35, -.8, .35), palm_l=(-.8, .2, -.3), palm_r=(.8, .2, -.3), curl_l=(46, 44), curl_r=(46, 44))
    return play([(0, H((0, 0, 0), (0, 0, 0), 40, -4, 34)), (.35, H((.012, .01, .012), (-.004, 0, -.010), 42, -4, 35)), (.7, H((-.004, 0, -.008), (.010, .012, .010), 41, -2, 35)), (1.05, H((.010, .012, .008), (-.008, 0, -.006), 42, -5, 34)), (1.5, H((.004, .03, .015), (0, .02, .0), 8, 30, 27)), (1.95, H((.004, .03, .015), (0, .02, 0), 10, -28, 27)), (2.4, H((0, 0, 0), (0, 0, 0), 40, -4, 34))], True, breath)

# ---------------------------------------------------------------- how each of the ten waits
def idle(rig, keys, rate=.25, sway=1.):
    def life(t, g): breath(t, g, rate); s = .004 * sway * math.sin(2 * math.pi * t / keys[-1][0] * 2); g['hips'][0] += s; g['hand_l'][0] += s; g['hand_r'][0] += s
    return play(keys, True, life)
def lean_on(rig, side, k=.045, drop=.018, **g):
    """weight on one leg: hips out to that side, the other knee soft"""
    z = rig.hipz - .012 - drop * .5; d = dict(hips=(side * k, .005, z), turn=(0, 0, side * 3.5), spine=(0, 1, -side * 4)); f = 'r' if side > 0 else 'l'; d['foot_' + f] = (-side * .135, -.075, rig.ankle); d['toes_' + f] = (-side * 20, 0)
    for e, sg in (('l', 1), ('r', -1)): d['hand_' + e] = (side * k * .6 + sg * .250, -.045, z - .108)
    d.update(g); return stand(rig, **d)
def on_hip(rig, e, x=0.): sg = 1 if e == 'l' else -1; z = rig.hipz; return {'hand_' + e: (x + sg * 0.240, 0.015, z + .085), 'elbow_' + e: (sg * 1., .45, -.05), 'point_' + e: (-sg * .55, -.65, -.45), 'palm_' + e: (-sg * .8, .45, .3), 'curl_' + e: (30, 6)}
def pocket(rig, e, x=0.): sg = 1 if e == 'l' else -1; z = rig.hipz; return {'hand_' + e: (x + sg * .188, -.050, z - .060), 'elbow_' + e: (sg * .42, 1., 0), 'point_' + e: (-sg * .12, -.25, -1), 'palm_' + e: (-sg * 1, .1, 0), 'curl_' + e: (16, 6)}
def folded(rig, x=0.): z = rig.hipz; return dict(hand_l=(x - .125, -.255, z + .255), hand_r=(x + .135, -.285, z + .225), elbow_l=(.8, -.1, -.8), elbow_r=(-.8, -.1, -.8), point_l=(-.62, .78, .10), point_r=(.62, .78, .05), palm_l=(.72, .62, 0), palm_r=(-.72, .62, 0), curl_l=(34, 24), curl_r=(34, 24), drop=(3, 3))
@clip('idle_clyde', True)
def _(rig):  # weight off the bad foot, looking down the road for the car
    a = lean_on(rig, -1, look=(4, 2, 0), **pocket(rig, 'l', -.03)); b = dict(a, look=(-42, 0, 0), spine=(-7, 1, 4)); c = dict(a, look=(34, 1, 0), spine=(6, 1, 4)); d = lean_on(rig, 1, .02, look=(0, 8, 0), **pocket(rig, 'l', .01)); return idle(rig, [(0, a), (1.4, a), (2.0, b), (3.4, b), (4.2, d), (5.0, d), (5.7, c), (7.0, c), (8, a)])
@clip('idle_bonnie', True)
def _(rig):  # one hand on her hip, as in the photographs
    a = lean_on(rig, 1, .060, .03, look=(-8, -3, 5), **on_hip(rig, 'l', .05)); b = dict(a, look=(26, 0, -5), spine=(5, 1, -5)); c = dict(a, look=(-30, 4, 4)); return idle(rig, [(0, a), (1.6, a), (2.3, b), (3.9, b), (4.8, c), (6.2, c), (7.2, a)], .27, 1.4)
@clip('idle_blanche', True)
def _(rig):  # holding her own arm, checking behind her
    z = rig.hipz; h = dict(hand_r=(.17, -.19, z + .21), elbow_r=(-.8, -.5, -.6), point_r=(.93, .36, .12), palm_r=(.35, .9, 0), curl_r=(44, 26), hand_l=(.280, -.045, z - .112)); a = stand(rig, spine=(0, 4, 0), look=(0, 9, 0), foot_l=(.085, 0, rig.ankle), foot_r=(-.085, 0, rig.ankle), toes_l=(2, 0), toes_r=(-2, 0), shrug=(3, 5), drop=(4, 3), **h); b = dict(a, look=(-58, 2, 0), spine=(-6, 3, 0)); c = dict(a, look=(46, 1, 0), spine=(5, 3, 0)); return idle(rig, [(0, a), (1.0, a), (1.5, b), (2.5, b), (3.2, a), (4.0, a), (4.5, c), (5.6, c), (6.4, a)], .36)
@clip('idle_buck', True)
def _(rig):  # thumbs in his belt, chewing on something, in no hurry
    z = rig.hipz; belt = lambda e, sg: {'hand_' + e: (sg * .150, -0.180, z + .055), 'elbow_' + e: (sg * 1, .35, -.2), 'point_' + e: (-sg * .35, -.2, -.9), 'palm_' + e: (-sg * .3, .9, 0), 'curl_' + e: (34, 2)}; a = stand(rig, spine=(0, -5, 0), turn=(0, -3, 0), look=(0, -2, 0), foot_l=(.15, 0, rig.ankle), foot_r=(-.15, 0, rig.ankle), toes_l=(16, 0), toes_r=(-16, 0), **belt('l', 1), **belt('r', -1)); b = dict(a, hips=(.03, .005, z - .012), look=(18, 2, 6), spine=(3, -4, -2)); c = dict(a, hips=(-.03, .005, z - .012), look=(-22, -4, -4), spine=(-3, -6, 2)); return idle(rig, [(0, a), (1.5, b), (3.3, b), (4.6, c), (6.6, c), (8, a)], .22)
@clip('idle_dillinger', True)
def _(rig):  # hand in his pocket, sizing up the building
    a = lean_on(rig, 1, .040, look=(-6, -4, 0), **pocket(rig, 'r', .03)); b = dict(a, look=(-34, -14, 0), spine=(-6, -3, -4)); c = dict(a, look=(30, -10, 0), spine=(6, -3, -4)); d = dict(a, look=(4, 16, 0), hand_l=(.10, -.26, rig.hipz + .13), elbow_l=(.8, .3, -.8), point_l=(-.75, -.6, .1), palm_l=(-.3, .9, .3), curl_l=(40, 24)); return idle(rig, [(0, a), (1.2, b), (2.6, b), (3.6, c), (4.8, c), (5.7, d), (6.7, d), (7.6, a)], .24)
@clip('idle_floyd', True)
def _(rig):  # easy on his feet, nods to somebody he knows
    a = lean_on(rig, -1, .035, look=(0, 1, 0), **pocket(rig, 'l', -.02), ); a.update(pocket(rig, 'r', -.02)); b = dict(a, look=(24, 2, 3), spine=(4, 1, 3)); n = dict(b, look=(24, 13, 3)); return idle(rig, [(0, a), (1.8, a), (2.5, b), (3.1, b), (3.4, n), (3.75, b), (4.8, b), (5.8, a), (7.4, a)], .22)
@clip('idle_nelson', True)
def _(rig):  # cannot stand still: rolls his shoulders, bounces, stares
    z = rig.hipz - .025; w = lambda dx, look, up=0, sh=(0, 0): stand(rig, hips=(dx, -.01, z + up), spine=(look * .1, 7, 0), look=(look, 4, 0), foot_l=(.14, -.05, rig.ankle), foot_r=(-.14, .05, rig.ankle), drop=(9 - sh[0], 9 - sh[1]), shrug=(sh[0] * .5, sh[1] * .5), hand_l=(.272, -.10, z - .045), hand_r=(-.272, -.10, z - .045), curl_l=(68, 40), curl_r=(68, 40)); return idle(rig, [(0, w(0, 0)), (.6, w(.03, 6, .012)), (1.2, w(-.03, -4, 0)), (1.8, w(.02, -38, .010)), (2.6, w(.0, -40)), (3.2, w(-.02, 0, .008, (14, 0))), (3.7, w(.02, 2, 0, (0, 14))), (4.4, w(0, 36, .010)), (5.2, w(0, 34)), (6, w(0, 0))], .42, 1.6)
@clip('idle_kelly', True)
def _(rig):  # chin up, feet apart, arms folded, posing for the newspapers
    a = stand(rig, turn=(0, -2, 0), spine=(0, -5, 0), look=(0, -6, 0), foot_l=(.17, 0, rig.ankle), foot_r=(-.17, 0, rig.ankle), toes_l=(15, 0), toes_r=(-15, 0), **folded(rig)); b = dict(a, look=(-28, -8, 0), spine=(-5, -5, 0)); c = dict(a, look=(24, -5, 0), spine=(5, -5, 0)); return idle(rig, [(0, a), (2.0, a), (2.8, b), (4.4, b), (5.4, c), (7.0, c), (8.2, a)], .2, .6)
@clip('idle_ma_barker', True)
def _(rig):  # hands clasped before her, bent a little, missing nothing
    z = rig.hipz; cl = dict(hand_l=(.045, -.195, z + .035), hand_r=(-.045, -.200, z + .040), elbow_l=(.95, .4, -.3), elbow_r=(-.95, .4, -.3), point_l=(-.75, -.55, -.35), point_r=(.75, -.55, -.35), palm_l=(-.4, .8, -.2), palm_r=(.4, .8, -.2), curl_l=(40, 22), curl_r=(40, 22)); a = stand(rig, spine=(0, 13, 0), look=(0, 5, 0), foot_l=(.115, 0, rig.ankle), foot_r=(-.115, 0, rig.ankle), **cl); b = dict(a, look=(-30, 6, 0), spine=(-6, 13, 0)); c = dict(a, look=(20, 12, 7), spine=(4, 14, -2)); return idle(rig, [(0, a), (1.8, a), (2.8, b), (4.4, b), (5.6, c), (7.2, c), (8.6, a)], .3, 1.2)
@clip('idle_st_clair', True)
def _(rig):  # straight as a rule, one hand resting on the other wrist, a slow level look
    z = rig.hipz; h = dict(hand_l=(-.015, -0.240, z + .075), hand_r=(.030, -0.265, z + .090), elbow_l=(.95, .5, -.2), elbow_r=(-.95, .5, -.2), point_l=(-.9, -.4, -.12), point_r=(.9, -.35, -.12), palm_l=(-.2, .5, -.8), palm_r=(.2, .4, -.9), curl_l=(18, 10), curl_r=(26, 14)); a = stand(rig, spine=(0, -4, 0), look=(0, -4, 0), foot_l=(.06, .03, rig.ankle), foot_r=(-.075, -.07, rig.ankle), toes_l=(16, 0), toes_r=(-6, 0), **h); b = dict(a, look=(-36, -5, 0), spine=(-6, -4, 0)); c = dict(a, look=(28, -3, -4), spine=(4, -4, 0)); return idle(rig, [(0, a), (2.2, a), (3.6, b), (5.2, b), (6.8, c), (8.2, c), (9.6, a)], .2, .7)

def bake(name, rig):
    f, loop, info = CLIPS[name]; F = [rig.solve(g) for g in f(rig)]; Q = {n: np.array([q[n] for q, _ in F]) for n in rig.names}
    for n, q in Q.items():
        for i in range(1, len(q)):
            if q[i] @ q[i - 1] < 0: q[i] = -q[i]
        for _ in range(0 if loop else 5):  # joints have weight: no sudden flips
            m = (q[:-2] + 2 * q[1:-1] + q[2:]) / 4; q[1:-1] = m / np.linalg.norm(m, axis=1, keepdims=True)
    return Q, np.array([h for _, h in F]), loop

def action(arm, name, Q, H):
    import bpy
    a = bpy.data.actions.new(name); arm.animation_data_create(); arm.animation_data.action = a
    for n, q in Q.items():
        if n not in arm.pose.bones: continue
        b = arm.pose.bones[n]; b.rotation_mode = 'QUATERNION'
        for i in range(len(q)): b.rotation_quaternion = q[i]; b.keyframe_insert('rotation_quaternion', frame=i + 1)
    b = arm.pose.bones['hips']
    for i, h in enumerate(H): b.location = h; b.keyframe_insert('location', frame=i + 1)
    return a

if __name__ == '__main__':
    import bpy, kit
    todo = sys.argv[1] if len(sys.argv) > 1 else 'build'; s = kit.reset(); s.render.fps = FPS
    if todo == 'build':
        import finish; dst = os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'characters', 'anim'); os.makedirs(dst, exist_ok=True); p = base.person(dict(sex='male', age=30), {}, 1.75); rg = Rig(p); arm = finish.rig(p); arm.name = 'people'; info = {}
        o = kit.mesh('body', [(0, 0, .9), (.01, 0, .9), (0, 0, .91)], [(0, 1, 2)], kit.material('none')); g = o.vertex_groups.new(name='hips'); g.add([0, 1, 2], 1, 'REPLACE'); o.parent = arm; m = o.modifiers.new('a', 'ARMATURE'); m.object = arm  # one tiny triangle: importers want a mesh with a skeleton
        for n in (sys.argv[2].split(',') if len(sys.argv) > 2 else CLIPS):
            Q, H, loop = bake(n, rg); a = action(arm, n, Q, H); s.frame_start, s.frame_end = 1, len(H); kit.select([arm, o]); f = os.path.join(dst, n + '.glb')
            bpy.ops.export_scene.gltf(filepath=f, export_format='GLB', use_selection=True, export_yup=True, export_animations=True, export_animation_mode='ACTIVE_ACTIONS', export_nla_strips_merged_animation_name=n, export_frame_range=True, export_force_sampling=True, export_def_bones=False, export_skins=True, export_optimize_animation_size=False); arm.animation_data.action = None; bpy.data.actions.remove(a); print('CLIP', n, len(H), 'frames', 'loop' if loop else '', os.path.getsize(f) // 1024, 'KB')
    else:
        import check, studio; n = sys.argv[2]; who = sys.argv[3]; k = int(sys.argv[4]) if len(sys.argv) > 4 else 6; az = float(os.environ.get('AZ', 35)); studio.setup(s); rg = Rig(); Q, H, loop = bake(n, rg); fr = np.linspace(0, len(H) - 1, k).round().astype(int); car = 'car' in n
        for i, f in enumerate(fr):
            a = check.Actor(who, 'rest'); sc = a.H['hips'].z / rg.hipz
            for b, q in Q.items(): pb = a.arm.pose.bones[b]; pb.rotation_mode = 'QUATERNION'; pb.rotation_quaternion = q[f]
            a.arm.pose.bones['hips'].location = H[f] * sc; a.arm.rotation_mode = 'XYZ'; a.arm.rotation_euler.z += math.radians(az); a.arm.location.x += (i - (k - 1) / 2) * float(os.environ.get('GAP', 1.0)); bpy.context.view_layer.update()
            if hasattr(a, 'hat'): a.hat.matrix_world = a.arm.matrix_world @ a.arm.pose.bones['hat'].matrix @ check.Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))
        check.skins(); W = k * float(os.environ.get('GAP', 1.0)) + .6
        for l, e in (('key', 330), ('fill', 110), ('rim', 260)): q = bpy.data.objects[l]; q.location = q.location * 1.9; q.data.energy = e; q.data.size = 3; q.rotation_euler = (check.Vector((0, 0, .9)) - q.location).to_track_quat('-Z', 'Y').to_euler()
        c = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); s.collection.objects.link(c); s.camera = c; c.data.type = 'ORTHO'; c.data.ortho_scale = W; c.location = (0, -6.3, 2.0); c.rotation_euler = (check.Vector((0, -.4, .85)) - c.location).to_track_quat('-Z', 'Y').to_euler(); s.render.resolution_x = 1500; s.render.resolution_y = int(1500 * 2.25 / W); s.cycles.samples = int(os.environ.get('SAMPLES', 10)); f = os.path.join(kit.ROOT, 'shots', 'blender', 'clip_' + n + '.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); studio.sheet([f], f.replace('.png', '.jpg')); print(f, len(H), 'frames')
