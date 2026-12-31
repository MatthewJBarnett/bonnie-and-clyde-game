"""Clips made by rule: 30 frames a second, on the spot, first and last frame alike in loops. The hooves are led: on the ground they go back exactly at the speed of the clip, and the leg bones follow.
All turns happen about the sideways axis unless said otherwise; a turn is given in degrees, positive = nose or toe up. numpy only."""
import math
from field import *
import rig
N = rig.NAMES; I = {n: i for i, n in enumerate(N)}; PAR = [-1 if rig.PARENT[n] is None else I[rig.PARENT[n]] for n in N]; FPS = 30
def ry(d): a = np.radians(d); c, s = np.cos(a), np.sin(a); return A([[c, 0, -s], [0, 1, 0], [s, 0, c]])            # f towards z
def rz(d): a = np.radians(d); c, s = np.cos(a), np.sin(a); return A([[c, -s, 0], [s, c, 0], [0, 0, 1]])            # f towards x (to the left)
def rx(d): a = np.radians(d); c, s = np.cos(a), np.sin(a); return A([[1, 0, 0], [0, c, -s], [0, s, c]])            # roll
class Pose:
    """turns {bone: 3x3 in the axes of the body}, relative to the parent; moves {bone: offset}"""
    def __init__(s, J): s.J = J; s.R = {}; s.t = {}
    def turn(s, b, m): s.R[b] = s.R[b] @ m if b in s.R else m
    def world(s):
        W, T = [None] * len(N), [None] * len(N)
        for i, n in enumerate(N):
            r = s.R.get(n, np.eye(3)); d = s.t.get(n, 0)
            if PAR[i] < 0: W[i], T[i] = r, s.J[n] + d
            else: q = PAR[i]; W[i] = W[q] @ r; T[i] = T[q] + W[q] @ (s.J[n] - s.J[N[q]] + d)
        return A(W), A(T)
LEGS = {('fore', s): ['upper_arm' + s, 'forearm' + s, 'fore_cannon' + s, 'fore_pastern' + s, 'fore_hoof' + s] for s in ('_l', '_r')} | {('hind', s): ['thigh' + s, 'gaskin' + s, 'hind_cannon' + s, 'hind_pastern' + s, 'hind_hoof' + s] for s in ('_l', '_r')}
def solve(P, kind, s, foot, pitch, flex, miss=None):
    """leg to a hoof: foot = place of the hoof joint, pitch = turn of the hoof against the ground (toe down negative), flex 0..1 = how much the lower joints fold in the air"""
    J = P.J; b = LEGS[kind, s]; W, T = P.world(); a0 = I[b[0]]; top, Wp = T[a0], W[PAR[a0]]; pas = J[b[4]] - J[b[3]]; can = J[b[3]] - J[b[2]]
    # pastern and cannon first: from the hoof upwards their directions are chosen, then two bones reach for the rest
    lean = foot[0] - (J[b[4]][0] + top[0] - J[b[0]][0]); L3 = np.linalg.norm(can)
    if kind == 'fore': # elbow, knee: upper arm turns a little by itself, then forearm and cannon reach the fetlock
        ap = 26 * flex + 7 * np.clip(-lean / .35, -1, 1) * (1 - flex) - 4 * (1 - flex); fet = foot - ry(pitch * .55 - 55 * flex - ap * (1 - flex) * .5) @ pas; ua = np.clip(lean * 34 + 14 * flex, -16, 26); Wu = Wp @ ry(ua); el = top + Wu @ (J[b[1]] - J[b[0]]); p1, p2, sign = J[b[2]] - J[b[1]], can, -1
    else: ap = 0; fet = None
    if kind == 'fore':
        d = (fet - el); d2 = np.hypot(d[0], d[2]); l1, l2 = np.hypot(p1[0], p1[2]), np.hypot(p2[0], p2[2]); D = np.clip(d2, abs(l1 - l2) + .01, l1 + l2 - 1e-5); short = d2 - D; c = np.arccos(np.clip((l1 * l1 + D * D - l2 * l2) / (2 * l1 * D), -1, 1)); base = np.arctan2(d[2], d[0]); g1 = base - sign * c; kn = el + A([np.cos(g1) * l1, 0, np.sin(g1) * l1]); g2 = np.arctan2(fet[2] - kn[2], fet[0] - kn[0]); W1 = ry(np.degrees(g1 - np.arctan2(p1[2], p1[0]))); W2 = ry(np.degrees(g2 - np.arctan2(p2[2], p2[0]))); fr = kn + W2 @ p2
        P.R[b[0]] = Wp.T @ Wu; P.R[b[1]] = Wu.T @ W1; P.R[b[2]] = W1.T @ W2; last, Wl = fr, W2
    else: # stifle and hock are coupled: both bend together. One number, found by halving
        fet = foot - ry(pitch * .55 - 45 * flex - 5 * np.clip(-lean / .35, -1, 1) * (1 - flex)) @ pas; p0, p1 = J[b[1]] - J[b[0]], J[b[2]] - J[b[1]]; d = fet - top; want = np.hypot(d[0], d[2])
        def shape_(k): R1 = ry(-k); R2 = R1 @ ry(k * 1.02); return R1, R2 # stifle folds by k, hock opens back the same: cannon stays parallel to the thigh's own turn
        def reach(k): v = p0 + ry(-k) @ p1 + ry(-k) @ ry(k * 1.02) @ can; return np.hypot(v[0], v[2]), v
        lo, hi = -38., 75.
        for _ in range(26):
            m = (lo + hi) / 2
            if reach(m)[0] > want: lo = m
            else: hi = m
        k = (lo + hi) / 2; r, v = reach(k); short = want - r; g = np.degrees(np.arctan2(d[2], d[0]) - np.arctan2(v[2], v[0])); g = (g + 180) % 360 - 180; Wt = ry(g); W1 = Wt @ ry(-k); W2 = W1 @ ry(k * 1.02); P.R[b[0]] = Wp.T @ Wt; P.R[b[1]] = Wt.T @ W1; P.R[b[2]] = W1.T @ W2; last, Wl = top + Wt @ v, W2
    if miss is not None: miss.append((abs(short), kind + s, float(np.sign(short))))
    v = foot - last; g = np.degrees(np.arctan2(v[2], v[0]) - np.arctan2(pas[2], pas[0])); Wq = ry((g + 180) % 360 - 180); P.R[b[3]] = Wl.T @ Wq; P.R[b[4]] = Wq.T @ ry(pitch)
def step(ph, duty, stride, lift, reach_):
    """one hoof through a stride, ph 0..1 with contact at 0: (forward, up, pitch, flex)"""
    x0 = reach_
    if ph < duty: u = ph / duty; f = x0 - stride * duty * u; heel = smoothstep(.62, 1.05, u); return f, 0., -46 * heel, 0., heel
    u = (ph - duty) / (1 - duty); a, b = x0 - stride * duty, x0; v = stride * (1 - duty) # leaves and lands with the speed of the ground
    h00, h10, h01, h11 = 2 * u ** 3 - 3 * u * u + 1, u ** 3 - 2 * u * u + u, -2 * u ** 3 + 3 * u * u, u ** 3 - u * u; f = h00 * a + h10 * -v * .9 + h01 * b + h11 * -v * .55; z = lift * (np.sin(np.pi * u ** .82)) ** 1.15; pitch = -46 * smoothstep(.62, 1.05, 1.) * (1 - smoothstep(0, .30, u)) - 58 * np.sin(np.pi * np.clip(u * 1.25, 0, 1)) ** 1.0 * (1 - smoothstep(.55, 1, u)) + 9 * smoothstep(.70, .92, u) * (1 - smoothstep(.95, 1., u)); return f, z, pitch, np.sin(np.pi * np.clip(u * 1.08, 0, 1)) ** 1.2, smoothstep(.62, 1.05, 1.) * (1 - smoothstep(0, .15, u))
def hoofpoint(J, kind, s, f, z, pitch, heel):
    """place of the hoof joint; when the heel lifts the hoof rolls over the toe"""
    j = J[f'{kind}_hoof{s}']; toe = A([.113 if kind == "fore" else .122, 0, -j[2]]) * A([j[2] / .07, 0, 1]); o = toe - ry(pitch) @ toe if pitch < 0 else 0 * toe
    return j + A([f, 0, z]) + o
def bow(P, neck=0., head=0., side=0., share=(.42, .33, .25)):
    """neck: whole turn of the neck spread over its bones; head: turn of the head on its own"""
    for b, w in zip(('neck1', 'neck2', 'neck3'), share): P.turn(b, ry(neck * w) @ rz(side * w))
    P.turn('head', ry(head))
def tail(P, swing=0., lift=0., lag=0.):
    for i, b in enumerate(('tail1', 'tail2', 'tail3', 'tail4')): P.turn(b, rx(swing * (.5 + .35 * i)) @ ry(-lift * (1 - .22 * i)))
def ears(P, l=0., r=0.): P.turn('ear_l', rz(l) @ ry(-abs(l) * .25)); P.turn('ear_r', rz(-r) @ ry(-abs(r) * .25))
GAIT = dict(walk=dict(n=32, speed=1.6, duty=.60, lift=(.085, .075), order=dict(hind_l=0, fore_l=.25, hind_r=.5, fore_r=.75), reach=(.0, .01), bob=.012, nod=3.0, neck=-7, head=2),
            trot=dict(n=20, speed=3.6, duty=.35, lift=(.15, .125), order=dict(hind_l=0, fore_r=0, hind_r=.5, fore_l=.5), reach=(.03, .0), bob=.034, nod=1.2, neck=-1, head=2),
            pull=dict(n=40, speed=1.1, duty=.66, lift=(.075, .065), order=dict(hind_l=0, fore_l=.25, hind_r=.5, fore_r=.75), reach=(-.07, -.10), bob=.012, nod=4.5, neck=-31, head=4))
def gait(J, name, t, miss=None, blend=1.):
    """pose at t 0..1 of the stride"""
    g = GAIT[name]; T = g['n'] / FPS; L = g['speed'] * T; P = Pose(J); w = 2 * np.pi * t; k = 2 * w; trot = name == 'trot'; pull = name == 'pull'
    bob = g['bob'] * (np.cos(k - .5 + (1.9 if trot else 0))); P.t['pelvis'] = A([.0 + (.05 if pull else 0), .012 * np.sin(w + 1.), bob - (.034 if trot else .036) - (.045 if pull else 0)]); P.turn('pelvis', ry(-(1.2 if not trot else .6) * np.cos(k + .6) - (3.0 if pull else 0)) @ rx(2.0 * np.sin(w + .4)) @ rz(1.6 * np.cos(w)))
    P.turn('spine1', ry(.7 * np.cos(k + .9)) @ rz(-1.4 * np.cos(w))); P.turn('spine2', ry(.5 * np.cos(k + 1.4)) @ rx(-1.2 * np.sin(w + .4)) @ rz(-1.0 * np.cos(w))); P.turn('chest', rx(-1.6 * np.sin(w - .3)) @ rz(.8 * np.cos(w)) @ ry(.5 * np.cos(k + 2.) + (1.5 if pull else 0)))
    bow(P, g['neck'] + g['nod'] * np.cos(k - 1.0), g['head'] - .55 * g['nod'] * np.cos(k - 1.5) + (13 if pull else 4) * 1., 1.5 * np.sin(w)); tail(P, 7 * np.sin(w + .5), 5 if not trot else 9); ears(P, 6 + 4 * np.sin(w), -4 + 5 * np.sin(k)); P.turn('lip', ry(1.0 * np.sin(k)))
    for s in ('_l', '_r'):
        ph = (t - g['order']['fore' + s]) % 1; f, _, _, _, _ = step(ph, g['duty'], L, 0, 0); P.turn('shoulder' + s, ry(np.clip((f + L * g['duty'] / 2) / (L * g['duty']) * 24, -13, 13)))
    for i, kind in enumerate(('fore', 'hind')):
        for s in ('_l', '_r'): ph = (t - g['order'][kind + s]) % 1; st = L * g['duty']; f, z, pitch, flex, heel = step(ph, g['duty'], L, g['lift'][i], st / 2 + g['reach'][i]); solve(P, kind, s, hoofpoint(J, kind, s, f, z, pitch, heel), pitch, flex, miss)
    return P
def stand(J, P, shift=0., feet={}, miss=None):
    for kind in ('fore', 'hind'):
        for s in ('_l', '_r'): f, z, pitch, flex = feet.get(kind + s, (0, 0, 0, 0)); solve(P, kind, s, hoofpoint(J, kind, s, f, z, pitch, 0), pitch, flex, miss)
    return P
def pulse(t, a, b): return smoothstep(a, a + (b - a) * .35, t) * (1 - smoothstep(a + (b - a) * .55, b, t))
def breath(P, t, n, amount=.010): P.t['belly'] = A([0, 0, -amount * (.5 - .5 * np.cos(2 * np.pi * n * t))]) + P.t.get('belly', 0)
def rest(J): return -14. if J['pelvis'][2] > 1.32 else -7. # how low the neck is carried at rest: the bridle hangs about 1.24 m up, where the clips of the people reach for it
def people(J):
    """the marks for people, measured from the idle clip: somebody who holds the bridle stands 27 cm behind and 37 cm beside it"""
    J = dict(J); b = np.mean([idle(J, t).world()[1][I['bridle']] for t in np.linspace(0, 1, 16, endpoint=False)], 0); J['stand_hold'] = A([b[0] - .27, b[1] + .37, 0]); J['stand_pet'] = A([.80, .64 if J['pelvis'][2] > 1.32 else .59, 0]); return J, b
def idle(J, t, miss=None):
    """8 s: the weight goes from one hind leg to the other, one hind hoof rests on its toe; ears, tail, breath"""
    P = Pose(J); sh = pulse(t, .18, .86); w = 2 * np.pi * t; breath(P, t, 2, .012); P.t['pelvis'] = A([-.004 * np.sin(w), -.030 * sh, -.014 - .010 * sh]); P.turn('pelvis', rx(4.0 * sh) @ ry(-.4 * np.sin(w))); P.turn('spine1', rx(-1.8 * sh)); P.turn('spine2', rx(-1.4 * sh)); P.turn('chest', rx(-.8 * sh) @ ry(.3 * np.sin(2 * w)))
    bow(P, rest(J) - 4 * sh + 1.4 * np.sin(w) + 1.0 * np.sin(2 * w + 1), 5 + 3 * sh - 1.2 * np.sin(w + .8), 9 * pulse(t, .42, .70) - 3 * pulse(t, .02, .20)); flick = lambda a: pulse(t, a, a + .045); ears(P, 8 + 48 * flick(.10) + 40 * flick(.155) + 30 * pulse(t, .42, .72), 6 + 45 * flick(.33) + 35 * flick(.80) + 12 * pulse(t, .5, .75)); tail(P, 26 * (pulse(t, .24, .31) - pulse(t, .30, .38)) - 22 * (pulse(t, .74, .81) - .8 * pulse(t, .80, .88)) + 1.5 * np.sin(w), 2 + 5 * (pulse(t, .24, .36) + pulse(t, .74, .86))); P.turn('lip', ry(3 * pulse(t, .60, .66) - 2 * pulse(t, .64, .70))); P.turn('jaw', ry(-1.5 * pulse(t, .60, .70)))
    r = pulse(t, .20, .84); return stand(J, P, feet=dict(hind_l=(.05 * r, .004 * r, -24 * r, .22 * r)), miss=miss)
def headtoss(J, t, miss=None):
    P = Pose(J); env = np.sin(np.pi * t) ** 1.2; w = 2 * np.pi * t; a = 15 * env * np.sin(2.5 * w - .5) - 1 * env; breath(P, t, 1, .008); P.t['pelvis'] = A([-.02 * env, 0, -.014 - .008 * env]); P.turn('chest', ry(1.2 * env * np.sin(2.5 * w - .8))); bow(P, rest(J) + 1.0 * a, 5 + .8 * 18 * env * np.sin(2.5 * w - 1.5), 5 * env * np.sin(w * 1.5)); ears(P, 8 + 30 * env, 6 + 34 * env); tail(P, 14 * env * np.sin(2 * w), 2 + 9 * env); P.turn('jaw', ry(-4 * env * (.5 + .5 * np.sin(2.5 * w)))); return stand(J, P, miss=miss)
def shy(J, t, miss=None):
    """1.6 s, a start at a shot or a horn: head up, weight thrown back on the hind legs, one fore hoof snatched up and put down again, then a slow settling. Stays on its place"""
    P = Pose(J); hit = smoothstep(.02, .14, t) * (1 - smoothstep(.45, .97, t)); jolt = pulse(t, .02, .30); tremble = np.sin(t * 90) * pulse(t, .12, .60); P.t['pelvis'] = A([-.095 * hit, .012 * tremble, -.014 - .095 * hit]); P.turn('pelvis', ry(5.0 * hit)); P.turn('spine1', ry(1.5 * hit)); P.turn('chest', ry(2.5 * hit + 2 * jolt)); P.t['belly'] = A([0, 0, -.008 * np.sin(2 * np.pi * 4 * t) * smoothstep(.1, .3, t) * smoothstep(1., .8, t)])
    bow(P, rest(J) + 30 * hit + 5 * jolt + .5 * tremble, 5 - 1 * hit - 9 * jolt, 10 * hit); back = pulse(t, .04, .40); ears(P, 8 - 22 * hit + 40 * back, 6 - 20 * hit + 40 * back); tail(P, 6 * tremble, 2 + 22 * hit); P.turn('jaw', ry(-3 * jolt)); u = pulse(t, .03, .36); v = pulse(t, .30, .52)
    P0 = idle(J, 0.); e = smoothstep(0., .04, t) * (1 - smoothstep(.90, 1., t))
    if e < 1: # begins and ends exactly on frame 0 of idle
        for b in N:
            U, _, V = np.linalg.svd(P0.R.get(b, np.eye(3)) * (1 - e) + P.R.get(b, np.eye(3)) * e); P.R[b] = U @ V; P.t[b] = P0.t.get(b, 0) * (1 - e) + P.t.get(b, 0) * e
    return stand(J, P, feet=dict(fore_l=(.02 * u, .16 * u, -34 * u, .75 * u), fore_r=(-.03 * v, .05 * v, -14 * v, .3 * v)), miss=miss)
GRAZE = (-90, 62)
def graze(J, t, miss=None):
    """head down at the grass, 6 s loop: tears, chews, moves the head a little to the side"""
    P = Pose(J); w = 2 * np.pi * t; rip = np.maximum(0, np.sin(4 * w)) ** 3; breath(P, t, 2, .010); P.t['pelvis'] = A([.03, .006 * np.sin(w), -.035]); P.turn('pelvis', ry(-3)); P.turn('chest', ry(-9)); P.turn('spine2', ry(-4)); bow(P, GRAZE[0] + 1.0 * np.sin(w), GRAZE[1] + 4 * rip, 7 * np.sin(w), (.60, .30, .10)); ears(P, 14 + 10 * np.sin(w), 12 - 14 * np.sin(2 * w)); tail(P, 18 * np.sin(2 * w) * pulse(t, .3, .8), 3); P.turn('jaw', ry(-5 * (.5 + .5 * np.sin(8 * w)))); P.turn('lip', ry(5 * np.sin(8 * w + 1)))
    return stand(J, P, feet=dict(fore_l=(.30, 0, 0, 0), fore_r=(-.16, 0, 0, 0)), miss=miss)
def stop(J, t, miss=None):
    """from the walk to standing, 1.6 s: starts on frame 0 of walk, ends on frame 0 of idle; the ground slows down to nothing"""
    g = GAIT['walk']; n = STOP; T = n / FPS; u = t * T; tw = g['n'] / FPS; P1 = gait(J, 'walk', 0.); P0 = idle(J, 0.); e = smoothstep(0, .85, t); P = Pose(J)
    for b in N:
        a, c = P1.R.get(b, np.eye(3)), P0.R.get(b, np.eye(3)); m = a * (1 - e) + c * e; U, _, V = np.linalg.svd(m); P.R[b] = U @ V; P.t[b] = P1.t.get(b, 0) * (1 - e) + P0.t.get(b, 0) * e
    bow(P, 5 * pulse(t, .1, .7), -6 * pulse(t, .15, .75)); feet = {}; d = stopped(t); L = g['speed'] * tw
    for i, kind in enumerate(('fore', 'hind')):
        for s in ('_l', '_r'):
            ph = (0 - g['order'][kind + s]) % 1; f, z, pitch, flex, heel = step(ph, g['duty'], L, g['lift'][i], L * g['duty'] / 2 + g['reach'][i]); k = dict(hind_l=(.62, .95), fore_l=(.28, .62), hind_r=(.12, .50), fore_r=(.0, .30))[kind + s]
            if z > .002: q = smoothstep(0, .30, t); f, z, pitch, flex = f * (1 - q), z * (1 - q) ** 1.0 + .03 * np.sin(np.pi * np.clip(t / .3, 0, 1)), pitch * (1 - q), flex * (1 - q) # was in the air: comes down in its place
            else: q = smoothstep(*k, t); a = np.sin(np.pi * np.clip((t - k[0]) / (k[1] - k[0]), 0, 1)); f0 = f - min(d, stopped(k[0])); f, z, pitch, flex = f0 * (1 - q), .05 * a, pitch * (1 - q) - 22 * a * (1 - q), .5 * a
            solve(P, kind, s, hoofpoint(J, kind, s, f, z, pitch, 0), pitch, flex, miss)
    return P
STOP = 48
def stopped(t): T = STOP / FPS; u = min(t / .62, 1.); return 1.6 * T * .62 * (u - u * u / 2) # metres the wagon still rolls
CLIPS = dict(idle=(240, idle, 0., True), walk=(GAIT['walk']['n'], lambda J, t, m=None: gait(J, 'walk', t, m), 1.6, True), trot=(GAIT['trot']['n'], lambda J, t, m=None: gait(J, 'trot', t, m), 3.6, True), pull=(GAIT['pull']['n'], lambda J, t, m=None: gait(J, 'pull', t, m), 1.1, True), stop=(STOP, stop, 1.6, False), head_toss=(54, headtoss, 0., False), graze=(180, graze, 0., True), shy=(48, shy, 0., False))
def wagon(P, J, name, t):
    """rein, trace and yoke bones breathe a little with the step; the game overrules them"""
    if name in GAIT: P.t['rein_mid_l'] = P.t['rein_mid_r'] = A([0, 0, .015 * np.sin(4 * np.pi * t)]); P.t['yoke'] = A([0, 0, .008 * np.sin(4 * np.pi * t + 1)])
    return P
def bake(J):
    """{clip: (local turns (frames, bones, 3, 3), local places (frames, bones, 3), speed, loop)} and what was wrong"""
    out, report = {}, []
    for n, (fr, fn, speed, loop) in CLIPS.items():
        R = np.tile(np.eye(3), (fr + 1, len(N), 1, 1)); T = np.zeros((fr + 1, len(N), 3)); miss = []
        for k in range(fr + 1):
            P = wagon(fn(J, (k / fr) % 1 if loop else k / fr, miss), J, n, k / fr)
            for i, b in enumerate(N): R[k, i] = P.R.get(b, np.eye(3)); T[k, i] = J[b] - (J[N[PAR[i]]] if PAR[i] >= 0 else 0) + P.t.get(b, 0)
        d = np.degrees(np.arccos(np.clip((np.einsum('fbij,fbij->fb', R[1:], R[:-1]) - 1) / 2, -1, 1))); w = np.unravel_index(d.argmax(), d.shape); report.append(f'{n}: {fr} frames, leg too short by at most {max(miss)[0] * 1000:.0f} mm ({max(miss)[1]} {max(miss)[2]:+.0f} frame {miss.index(max(miss)) // 4}), fastest turn {d.max():.0f} deg a frame ({N[w[1]]} at {w[0]}), loop gap {np.abs(R[-1] - R[0]).max() if loop else 0:.4f}'); out[n] = (R, T, speed, loop)
    return out, report
def world(R, T):
    W = [None] * len(N); X = [None] * len(N)
    for i in range(len(N)): q = PAR[i]; W[i], X[i] = (R[i], T[i]) if q < 0 else (W[q] @ R[i], X[q] + W[q] @ T[i])
    return A(W), A(X)
def bend(P, Wt, J, R, T):
    W, X = world(R, T); o = np.zeros_like(P)
    for i in np.where(Wt.any(0))[0]: o += Wt[:, i, None] * ((P - J[N[i]]) @ W[i].T + X[i])
    return o
def slide(J, clip, speed, P, Wt):
    """how far soles on the ground differ from the speed of the ground, mm a frame (85 of 100 points: a single hoof that is just landing or lifting does not count), and how deep they go under it"""
    R, T = clip[:2]; worst = deep = 0; prev = None
    for k in range(len(R)):
        o = bend(P, Wt, J, R[k], T[k]); deep = min(deep, o[:, 2].min())
        if prev is not None: m = (o[:, 2] < .004) & (prev[:, 2] < .004); v = np.linalg.norm((o - prev)[m][:, :2] + A([speed / FPS, 0]), axis=1) if m.any() else A([0]); worst = max(worst, np.percentile(v, 85))
        prev = o
    return worst * 1000, deep * 1000
if __name__ == '__main__':
    import coat
    P, F, W = coat.high(); s = (P[:, 2] < .03); s[np.where(s)[0][::1]] = True; idx = np.where(s)[0][::7]; bones = {n: J for n, J in rig.JOINT.items()}; q, Jm = coat.kept('mulehigh', lambda: rig.reshape(P, W))
    for who, J, X in (('horse', bones, P), ('mule', Jm, q)):
        o, rep = bake(J); print(who); [print('  ', r) for r in rep]
        for n in ('walk', 'trot', 'pull', 'idle', 'graze'): print('  ', n, 'slide %.1f mm a frame, deepest %.1f mm' % slide(J, o[n], o[n][2], X[idx], W[idx]))
