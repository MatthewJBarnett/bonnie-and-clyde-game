"""Animation by rule: feet that stay where they stand, two-bone reaching for arms and legs, weight that moves. Everything is ours; nothing is captured or borrowed.
    python assets-src/characters/clips.py            writes SourceArt/characters/anim/<clip>.glb and clips.json
    python assets-src/characters/clips.py sheet walk run ..   a strip of frames of each, shots/blender/characters/clip_<name>.png
Frame of thought: metres, x = the person's left, front = -y, z up. Turns are world turns on top of the rest pose, in degrees."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rig import *; from rig import rot
FPS = 30; X_, Y_, Z_ = np.eye(3); FWD = -Y_
def rx(a): return rot(X_, a)
def ry(a): return rot(Y_, a)
def rz(a): return rot(Z_, a)
def sm(x): x = np.clip(x, 0, 1); return x * x * (3 - 2 * x)
def key(t, *ks):
    """smooth curve through (time, value) points; values may be vectors"""
    T = [k[0] for k in ks]; V = np.array([np.ravel(k[1]) for k in ks], 'f8'); i = int(np.clip(np.searchsorted(T, t, 'right') - 1, 0, len(T) - 2)); f = sm((t - T[i]) / max(T[i + 1] - T[i], 1e-6)); v = V[i] + (V[i + 1] - V[i]) * f; return v if len(v) > 1 else float(v[0])
@once
def body(): p = base.person(dict(sex='male', age=30), {}, 1.75); return Ref(p)
class Ref:
    def __init__(s, p): s.p = p; s.o = places(p); s.X = axes(); s.ball = {k: s.o['toe' + k] * A(1, 1, 0) for k in ('_l', '_r')}; s.heel = {k: A(s.o['foot' + k][0], s.o['foot' + k][1] + .045, 0) for k in ('_l', '_r')}; s.sole = s.o['foot_l'][2]
class Pose:
    def __init__(s, hips=(0, 0, 0), D=None):
        """hips: move of the hips from standing; D: their turn"""
        s.r = body(); s.D = {}; s.P = {}; s.h = A(hips); s.D['hips'] = np.eye(3) if D is None else D; s.fing = {'_l': (18, 22, 12), '_r': (18, 22, 12)}; s.extra = {}; s.trunk()
    def _pos(s, n): q = parents()[n]; o = s.r.o; s.P[n] = o[n] + s.h if q is None else s.P[q] + s.D[q] @ (o[n] - o[q]); return s.P[n]
    def set(s, n, D): s.D[n] = D; s._pos(n); return s
    def trunk(s, spine=np.eye(3), chest=np.eye(3), neck=np.eye(3), head=np.eye(3), look=None):
        """each turn is on top of the part below; look = turn of the head in the world"""
        s._pos('hips'); s.set('spine', s.D['hips'] @ spine); s.set('chest', s.D['spine'] @ chest); hd = s.D['chest'] @ neck @ head if look is None else look; s.set('neck', _half(s.D['chest'], hd) if look is not None else s.D['chest'] @ neck); s.set('head', hd); s.set('jaw', hd); [s.set('eye' + k, hd) for k in ('_l', '_r')]; [s.set('shoulder' + k, s.D['chest']) for k in ('_l', '_r')]; [s._pos('upper_arm' + k) for k in ('_l', '_r')]; [s._pos('upper_leg' + k) for k in ('_l', '_r')]; return s
    def collarbone(s, side, up=0., fwd=0.): m = 1 if side == '_l' else -1; s.set('shoulder' + side, s.D['chest'] @ ry(-up * m) @ rz(-fwd * m)); return s
    def _ik(s, a, b, c, target, pole):
        o = s.r.o; X = s.r.X; A0 = s._pos(a); L1, L2 = np.linalg.norm(o[b] - o[a]), np.linalg.norm(o[c] - o[b]); d = A(target) - A0; l = np.linalg.norm(d); l2 = min(l, (L1 + L2) * .9985); ax = d / max(l, 1e-9); ca = np.clip((L1 ** 2 + l2 ** 2 - L2 ** 2) / (2 * L1 * l2), -1, 1); h = np.cross(A(pole), ax); h = nrm(h) if np.linalg.norm(h) > 1e-6 else nrm(np.cross(A(.1, 1, .1), ax)); bul = np.cross(ax, h); an = math.acos(ca); u1 = ax * math.cos(an) + bul * math.sin(an); K = A0 + u1 * L1; u2 = nrm(A0 + ax * l2 - K); s.D[a] = _frame(u1, h) @ _frame(o[b] - o[a], X[a][:, 0]).T; s.P[b] = K; s.D[b] = _frame(u2, h) @ _frame(o[c] - o[b], X[b][:, 0]).T; s.P[c] = A0 + ax * l2; return u1, u2, h
    def leg(s, side, ankle, D=np.eye(3), pole=None, toe=0.):
        """ankle place, turn of the foot, where the knee points, toes bent up by degrees"""
        k = side; s._ik('upper_leg' + k, 'lower_leg' + k, 'foot' + k, ankle, D @ FWD if pole is None else pole); s.set('foot' + k, D); s.set('toe' + k, D @ rx(toe)); return s
    def foot(s, side, at, pitch=0., yaw=0., lift=0., pole=None, roll=0.):
        """at = where the foot stands (x, y of its ball). pitch > 0 heel up, < 0 toes up: it rolls over ball or heel like a real one"""
        b, e, an = s.r.ball[side], s.r.heel[side], s.r.o['foot' + side]; Y = rz(yaw); D = Y @ rx(pitch) @ ry(roll); base_ = A(at[0], at[1], lift)
        q = base_ + D @ (an - b) if pitch >= 0 else base_ + Y @ (e - b) + D @ (an - e); return s.leg(side, q, D, pole, -pitch if pitch > 0 else 0)
    def hand(s, side, at, pole=None, D=None, twist=0., curl=None):
        """reaches for a place with the wrist. D: turn of the hand in the world; twist: turns the palm (degrees), shared with the forearm"""
        m = 1 if side == '_l' else -1; pole = A(.35 * m, 1., -.4) if pole is None else A(pole); up = (nrm(s.D['chest'].T @ (A(at) - s.P['upper_arm' + side]))[2]); s.collarbone(side, float(np.interp(up, [-1, -.3, 0, .8], [-11, -6, -3, 15]))) # collarbones sink when the arms hang, rise when they reach up
        u1, u2, h = s._ik('upper_arm' + side, 'lower_arm' + side, 'hand' + side, at, pole); R = rot(u2, twist * m * .5); s.D['lower_arm' + side] = R @ s.D['lower_arm' + side]; s.set('hand' + side, R @ s.D['lower_arm' + side] if D is None else D)
        if curl is not None: s.fing[side] = curl if np.ndim(curl) else (curl, curl * 1.15, curl * .7)
        return s
    def done(s):
        """local turns of all bones; fingers and thumbs from their curl"""
        X = s.r.X
        for k in ('_l', '_r'):
            c = s.fing[k]
            for q in range(1, 5):
                par = 'hand' + k; f = 1 + .06 * (q - 1)
                for j in range(3): n = (f'finger{q}' if j == 0 else f'finger{q}_{j + 1}') + k; rel = X[par].T @ X[n]; s.D[n] = s.D[par] @ X[par] @ rel @ rx(c[j] * f + s.extra.get(n, 0)) @ X[n].T; par = n
            par = 'hand' + k; t = min(c[0], 60) * .55
            for j in (1, 2, 3): n = f'thumb{j}{k}'; rel = X[par].T @ X[n]; s.D[n] = s.D[par] @ X[par] @ rel @ rx(t * (.5 if j == 1 else .8) + s.extra.get(n, 0)) @ X[n].T; par = n
        for n, q in table():
            if n not in s.D: s.D[n] = s.D[q]
        o = {}
        for n, q in table(): R = s.D[n] @ X[n]; o[n] = R if q is None else (s.D[q] @ X[q]).T @ R
        return o, s.r.o['hips'] + s.h
    def local(s): # turns relative to the rest, for rig.world
        o, h = s.done(); return {n: (s.r.X[n] if q is None else s.r.X[q].T @ s.r.X[n]).T @ o[n] for n, q in table()}, s.h
def _frame(y, x): y = nrm(A(y)); x = A(x); x = nrm(x - y * (x @ y)); return np.stack([y, x, np.cross(y, x)], 1)
def _half(a, b):
    q = a.T @ b; an = math.acos(np.clip((np.trace(q) - 1) / 2, -1, 1)); 
    if an < 1e-5: return a
    v = A(q[2, 1] - q[1, 2], q[0, 2] - q[2, 0], q[1, 0] - q[0, 1]); return a @ rot(v, math.degrees(an) / 2)
def grip(side, point, up): # turn of a hand whose fingers point along `point` with the thumb side `up`
    X = body().X['hand' + side]; m = 1 if side == '_l' else -1; o = body().o; h, k1, k4 = o['hand' + side], o['finger1' + side], o['finger4' + side]; f0 = o['finger2' + side] - h; return _frame(point, up) @ _frame(f0, k1 - k4).T
S2 = (('_l', 1), ('_r', -1)); STAND = {'_l': (.115, -.015), '_r': (-.115, .010)}
CLIPS = {}
def clip(sec, loop=True, speed=0, cycles=1, root=False):
    def f(fn): CLIPS[fn.__name__] = dict(fn=fn, sec=sec, loop=loop, speed=speed, cycles=cycles, root=root); return fn
    return f
def feet(p, w=0., yaw=(8, -8)): [p.foot(k, STAND[k], 0, yaw[i], pole=rz(yaw[i]) @ FWD) for i, (k, m) in enumerate(S2)]; return p
def hang(p, side, fwd=0., out=0., bend=.12, tw=10, curl=None):
    """an arm hanging from the shoulder, clear of the coat of a broad person: fwd and out in metres at the wrist"""
    m = 1 if side == '_l' else -1; C = p.D['chest']; sh = p._pos('upper_arm' + side); return p.hand(side, sh + rz(math.degrees(math.atan2(C[1, 0], C[0, 0]))) @ A((.097 + out) * m, -.03 - fwd - bend * .5, -.555 + bend * .35 + abs(fwd) * .22), (.45 * m, 1, -.1), twist=tw, curl=curl)
def breathe(t, T, n=1): return math.sin(2 * math.pi * n * t / T)
# ---- standing about
def _idle(t, T, lean=0., side=1, look=0., arms=None, bow=2.):
    b = breathe(t, T, 2); w = math.sin(2 * math.pi * t / T); p = Pose((.022 * side + .008 * w, .004, -.012 - .002 * b), rz(2 * side) @ ry(1.6 * side + .6 * w)); p.trunk(rx(bow * .5) @ ry(-1.2 * side), rx(bow + .7 * b) @ ry(-1. * side), look=rz(look + 2.5 * math.sin(2 * math.pi * t / T + 1)) @ rx(1.5 + .6 * b)); feet(p); [hang(p, k, .015 * b * .3, .012 * b * .3 + .01) for k, m in S2] if arms is None else arms(p, t, b); return p
@clip(6.)
def idle(t, T):
    """the weight on the left leg: that hip high and out, the shoulder over it low, the other knee loose, the arms not alike"""
    b = breathe(t, T, 2); w = math.sin(2 * math.pi * t / T); v = math.sin(2 * math.pi * t / T + 1.9); p = Pose((.046 + .008 * w, .006, -.020 - .002 * b), rz(-7 + v) @ ry(-4.2 - .6 * w)); p.trunk(rx(2) @ ry(3.4 + .3 * w), rx(3 + .8 * b) @ ry(4.0 + .3 * w) @ rz(4 - v), look=rz(-3 + 4 * v) @ rx(2 + .6 * b) @ ry(-1.5))
    p.foot('_l', (.100, .015), 0, 9, pole=(.15, -1, 0)); p.foot('_r', (-.150, -.050), 3, -24, pole=(-.42, -1, 0)); hang(p, '_l', -.005 + .004 * b, .012, .10, tw=6, curl=(22, 28, 14)); return hang(p, '_r', .045 + .006 * v, .030 + .004 * b, .20, tw=20, curl=(30, 38, 20))
@clip(8.)
def idle_2(t, T):
    def arms(p, t, b): hang(p, '_r', 0, .01); c = p.P['hips']; p.hand('_l', p.P['hips'] + p.D['hips'] @ A(.232, -.045, .120), (1, .55, -.1), D=p.D['hips'] @ grip('_l', (-.20, -.80, -.55), (.1, -.5, .85)), curl=(35, 45, 20))
    return _idle(t, T, side=-1, arms=arms, look=key(t, (0, 0), (2, 0), (3, 28), (5, 24), (6, -8), (8, 0)))
@clip(8.)
def idle_3(t, T): # arms folded
    def arms(p, t, b): c = p.P['chest']; C = p.D['chest']; p.hand('_l', c + C @ A(-.075, -.215, .055), (.9, -.2, -.6), D=C @ grip('_l', (-1, .05, .10), (0, .2, 1)), curl=14); p.hand('_r', c + C @ A(.090, -.180, .100), (-.9, -.2, -.6), D=C @ grip('_r', (1, .15, -.05), (0, .3, 1)), curl=20)
    return _idle(t, T, side=1, arms=arms, look=key(t, (0, -5), (3, -5), (4, 14), (6.5, 10), (8, -5)))
@clip(6.)
def look(t, T): return _idle(t, T, side=1, look=key(t, (0, 0), (1.2, 48), (2.4, 42), (3.6, -45), (4.9, -50), (6, 0)))
# ---- walking
def _path(ph, duty, travel):
    """place along the way, height and pitch of one foot over a cycle; on the ground it moves with exactly the speed of the ground"""
    if ph < duty: u = ph / duty; return (.5 - u) * travel, 0., None, u
    u = (ph - duty) / (1 - duty); v = travel / duty * (1 - duty); a, b = -.5 * travel, .5 * travel; m = -travel / duty * (1 - duty); h00 = 2 * u ** 3 - 3 * u ** 2 + 1; h10 = u ** 3 - 2 * u ** 2 + u; h01 = 1 - h00; h11 = u ** 3 - u ** 2; return h00 * a + h10 * m + h01 * b + h11 * m, 1., u, None
HEEL = (.36, 3.4) # when the heel comes up, as a share of the stand, and how late most of it
def _gait(t, T, speed, duty, lift, yaw=0., low=0., bob=.018, sway=.022, lean=3., arm=.24, elbow=.16, off=.40, strike=18, twist=6, width=.085, back=False, hold=None, turn=0., bent=False, easy=False, who={}):
    """easy: the shoulders come after the hips and lean against them, the arms swing like pendulums, bent in front and straight behind
    who: what differs from person to person: stoop, roll of the hips, sag of the knees, toes out, out / mid / fold of the arms"""
    w_ = dict(stoop=0., roll=1., sag=0., toe=5., out=.17, mid=-5., fold=20., lead=.035, nod=1.); w_.update(who)
    ph = (t / T) % 1; tr = speed * T * duty; d = rz(yaw) @ FWD; q = {}; 
    for (k, m), o in zip(S2, (0., .5)):
        a, air, u, g = _path((ph + o) % 1, duty, tr); x = A(width * m, -.01, 0) + d * a
        if not air: pit = key(g, (0, -strike), (.14, 0), (.45 if low > .2 else .55, 9 if low > .2 else 0), (1., off * 90)) if not back else key(g, (0, off * (50 if low > .2 else 70)), (.25, 17 if low > .2 else 0), (.8, 17 if low > .2 else 0), (1, -strike * .5)); z = 0; pit = off * 90 * ((g - HEEL[0]) / (1 - HEEL[0])) ** HEEL[1] if easy and g > HEEL[0] else pit
        else: e0, e1 = (off * 90, -strike) if not back else (-strike * .5, off * (50 if low > .2 else 70)); pit = key(u, (0, e0), (.30, e0 * (.9 if duty > .5 else 1.35)), (.75, 24 if low > .2 else -6), (1, e1)); z = lift * math.sin(math.pi * u) ** 1.15 * (1 + (.9 if duty < .5 else 0) * (1 - u) * u * 2) * (1.0 if duty > .5 else 1.)
        q[k] = (x, pit, z)
    c1, s1 = math.cos(2 * math.pi * ph), math.sin(2 * math.pi * ph); st = duty * .5; b2 = math.cos(4 * math.pi * (ph - (duty * .5 if duty > .5 else duty * .5))); hz = bob * b2 * (1 if duty > .5 else -1) - low - (.018 if duty > .5 else .035); sw = sway * math.cos(2 * math.pi * (ph - st)); hz -= w_['sag']; L = rz(turn) ; p = Pose((sw, 0, hz), L @ rz(twist * c1 * (-1 if not back else 1)) @ rx(lean * .45) @ ry(-2.6 * w_['roll'] * math.cos(2 * math.pi * (ph - st)))); sp = twist * 1.0 * c1 * (1 if not back else -1); p.trunk(rx(lean * .35 + (low * 40)) @ rz(sp), rx(lean * .3 + low * 45) @ rz(sp), look=rz(turn * .3) @ rx(1.5 + (lean * .2)))
    if easy: c2, r2, st_ = math.cos(2 * math.pi * (ph - w_['lead'])), math.cos(2 * math.pi * (ph - st)) * w_['roll'], w_['stoop']; p.trunk(rx(lean * .35 + st_ * .45) @ rz(twist * .8 * c2) @ ry(2.3 * r2), rx(lean * .3 + st_ * .55) @ rz(twist * .9 * c2) @ ry(2.1 * r2), look=rz(1.2 * c2) @ rx(1.5 + st_ * .3 + 1.1 * w_['nod'] * b2) @ ry(-.8 * r2))
    for (k, m) in S2: x, pit, z = q[k]; p.foot(k, x, pit, w_['toe'] * m + turn * .6, z, pole=rz(4 * m + turn * .6) @ A(0, -1, .1))
    for k, m in S2:
        w = c1 * m * -1 * (1 if not back else -.6)
        if hold: hold(p, k, m, w, ph); continue
        if easy: # degrees of the upper arm ahead of straight down, and of the elbow a little later
            u = lambda late: -math.cos(2 * math.pi * (ph - late)) * m; a = math.radians(w_['mid'] + arm * u(.045)); e = math.radians(w_['fold'] + elbow * u(.085)); o = p.r.o; l1, l2 = np.linalg.norm(o['lower_arm' + k] - o['upper_arm' + k]), np.linalg.norm(o['hand' + k] - o['lower_arm' + k]); C = _half(np.eye(3), p.D['chest']); p.hand(k, p.P['upper_arm' + k] + A(.09 * m, 0, -.5)); sh = p.P['upper_arm' + k]; out = w_['out'] + .02 * u(.05)
            p.hand(k, sh + C @ (A(out * m, -math.sin(a), -math.cos(a)) / math.hypot(1, out) * l1 + A((out - .10 - .06 * max(u(.05), 0)) * m, -math.sin(a + e), -math.cos(a + e)) * l2), (.45 * m, 1, -.1), twist=12 + 5 * u(.1), curl=(24, 30, 18)); continue
        if duty > .5: f = arm * w; hang(p, k, f + .02, .005 + .012 * abs(w), elbow + .10 * max(w, 0), tw=12, curl=24)
        else: C = p.D['chest']; sh = p._pos('upper_arm' + k); p.hand(k, sh + C @ A(m * (.065 - .085 * max(w, 0)), -.14 - arm * w, -.31 + .17 * max(w, 0) + .02 * w), C @ A(.50 * m, 1, -.25), twist=18, curl=62)
    return p
# All walks cover the same ground in a second as `walk`, so that the game can give each kind of person their own without other numbers. Their cycles have different lengths: two of different kinds never stay in step.
WALKS = dict(
    walk=(.96, dict(duty=.62, lift=.035, arm=17, elbow=10, off=.74, twist=5, bob=.016)),
    walk_young=(.90, dict(duty=.60, lift=.042, arm=21, elbow=14, off=.74, twist=6.5, bob=.020, lean=2., strike=20, who=dict(stoop=-2, roll=.9, mid=-4, fold=24, out=.15, lead=.05, nod=1.4))),
    walk_woman=(.86, dict(duty=.61, lift=.032, arm=14, elbow=8, off=.70, twist=6.5, bob=.013, sway=.020, width=.052, lean=1.5, strike=15, who=dict(roll=1.9, toe=3, mid=-6, fold=17, out=.13, lead=.03, nod=.7))),
    walk_stout=(.94, dict(duty=.64, lift=.030, arm=13, elbow=7, off=.58, twist=7, bob=.012, sway=.038, width=.112, lean=-2.5, strike=13, who=dict(roll=1.3, toe=15, mid=-9, fold=24, out=.27, lead=.02, nod=.6))),
    walk_old=(.80, dict(duty=.66, lift=.022, arm=8, elbow=5, off=.42, twist=3.5, bob=.009, sway=.026, width=.092, lean=3., strike=7, who=dict(stoop=13, roll=.7, sag=.030, toe=10, mid=-3, fold=36, out=.19, lead=.01, nod=.5))))
def _walk(name): return lambda t, T: _gait(t, T, 1.50, easy=True, **WALKS[name][1])
def _step(name): # the first and the last step: half as long, with half the swing, in the same time, so that the crowd can change between the two at any moment
    w = dict(WALKS[name][1]); w.update(lift=w['lift'] * .7, arm=w['arm'] * .5, bob=w['bob'] * .35, sway=w.get('sway', .022) * .8, off=w['off'] * .55, strike=w.get('strike', 18) * .5, twist=w['twist'] * .5); return lambda t, T: _gait(t, T, .75, easy=True, **w)
for n, (sec, _) in WALKS.items(): CLIPS[n] = dict(fn=_walk(n), sec=sec, loop=True, speed=1.50, cycles=1, root=False); CLIPS['ease' + n[4:]] = dict(fn=_step(n), sec=sec, loop=True, speed=.75, cycles=1, root=False)
@clip(1.10, speed=1.20)
def walk_b(t, T): return _gait(t, T, 1.20, .62, .05, yaw=180, lean=-1, back=True, arm=.12, strike=8, off=.3)
@clip(.94, speed=1.25)
def walk_l(t, T): return _gait(t, T, 1.25, .60, .05, yaw=90, lean=1, arm=.06, strike=2, off=.18, turn=28, twist=3, width=.12)
@clip(.94, speed=1.25)
def walk_r(t, T): return _gait(t, T, 1.25, .60, .05, yaw=-90, lean=1, arm=.06, strike=2, off=.18, turn=-28, twist=3, width=.12)
@clip(.72, speed=3.90)
def run(t, T): return _gait(t, T, 3.90, .36, .17, bob=.030, sway=.014, lean=8, arm=.115, off=.55, strike=8, twist=10, width=.055)
@clip(.72, speed=2.60)
def run_b(t, T): return _gait(t, T, 2.60, .42, .10, yaw=180, bob=.022, lean=2, arm=.09, off=.40, strike=4, twist=6, back=True)
@clip(.68, speed=3.10)
def run_l(t, T): return _gait(t, T, 3.10, .38, .12, yaw=90, bob=.024, lean=5, arm=.09, off=.30, strike=2, turn=42, twist=5, width=.10)
@clip(.68, speed=3.10)
def run_r(t, T): return _gait(t, T, 3.10, .38, .12, yaw=-90, bob=.024, lean=5, arm=.09, off=.30, strike=2, turn=-42, twist=5, width=.10)
@clip(.58, speed=6.00)
def sprint(t, T): return _gait(t, T, 6.00, .27, .24, bob=.034, sway=.010, lean=17, arm=.24, off=.62, strike=0, twist=13, width=.045)
LOW = dict(low=.30, bob=.010, sway=.02, lean=11, elbow=.62, off=.34, strike=6, twist=4, width=.13)
@clip(1.10, speed=1.50)
def crouch_walk(t, T): return _gait(t, T, 1.50, .62, .055, arm=.10, **LOW)
@clip(1.10, speed=1.20)
def crouch_walk_b(t, T): return _gait(t, T, 1.20, .62, .055, yaw=180, back=True, arm=.06, **LOW)
@clip(1.0, speed=1.20)
def crouch_walk_l(t, T): return _gait(t, T, 1.20, .60, .055, yaw=90, arm=.05, turn=20, **{**LOW, 'off': .15})
@clip(1.0, speed=1.20)
def crouch_walk_r(t, T): return _gait(t, T, 1.20, .60, .055, yaw=-90, arm=.05, turn=-20, **{**LOW, 'off': .15})
def _crouch(t, T, z=-.36, arms=None, look_=0.):
    b = breathe(t, T, 2); p = Pose((0, .06, z - .003 * b), rx(16)); p.trunk(rx(14), rx(12 + b), look=rz(look_) @ rx(2 + .5 * b)); p.foot('_l', (.14, -.16), 0, 12, pole=(.35, -1, .1)); p.foot('_r', (-.13, .16), 38, -8, pole=(-.3, -1, .0)); arms(p, b) if arms else [hang(p, k, .16, .02, .40, curl=30) for k, m in S2]; return p
@clip(5.)
def crouch_idle(t, T): return _crouch(t, T)
@clip(3.)
def cover_low(t, T): return _crouch(t, T, -.44, look_=18 * breathe(t, T))
@clip(5.)
def cover_high(t, T): p = _idle(t, T, side=-1, look=key(t, (0, 40), (2, 46), (3.2, 10), (5, 40)), bow=-2); return p
# ---- guns. the barrel lies where the hands of the weapon models are
def _aim(p, pistol, kick=0., up=0., sway=0., low=0.):
    C = rz(0); e = p.P['head'] + p.D['head'] @ A(0, -.10, .055)
    if pistol: g = e + A(-.035, -.47 + .05 * kick, -.045 + .05 * kick + low) + A(sway, 0, sway * .6); D = grip('_r', rx(-14 * kick + up) @ FWD, Z_); p.hand('_r', g + D @ A(0, 0, 0), (-.75, .5, -.8), D=D, curl=(58, 70, 40)); p.extra.update({'finger1_r': -34, 'finger1_2_r': -30}); p.hand('_l', g + A(.055, .028, -.035), (.8, .5, -.8), D=grip('_l', rz(24) @ rx(-14 * kick + 6) @ A(-.35, -1, .10), A(.15, 0, 1)), curl=(48, 62, 35))
    else: g = e + A(-.045 + .01, -.20 + .035 * kick, -.10 + .010 * kick + low) + A(sway, 0, sway); D = grip('_r', rx(-4 * kick + up) @ A(.10, -1, -.25), A(0, -.25, 1)); p.hand('_r', g, (-1, .35, -.35), D=D, curl=(55, 65, 40)); p.extra.update({'finger1_r': -30, 'finger1_2_r': -25}); p.hand('_l', g + rx(-4 * kick + up) @ A(.045, -.34, -.030), (.55, .15, -1), D=grip('_l', A(-.55, -.75, .20), A(-.2, .1, 1)) , curl=(40, 55, 30))
    return p
def _stance(t, T, pistol, kick=0., **k):
    b = breathe(t, T, 1); p = Pose((0, .015 - .01 * kick, -.055 - .002 * b), rz(-16 if pistol else -34) @ rx(2)); p.trunk(rx(4) @ rz(6 if pistol else 8), rx(4 - 2.5 * kick) @ rz(4 if pistol else 6), look=rx(3) @ ry(0 if pistol else -7)); p.foot('_l', (.13, -.13), 0, 6); p.foot('_r', (-.13, .15), 6, -38, pole=(-.45, -1, 0)); return _aim(p, pistol, kick, sway=.0018 * b, **k)
@clip(4.)
def aim_pistol(t, T): return _stance(t, T, True)
@clip(4.)
def aim_rifle(t, T): return _stance(t, T, False)
def _kick(t, a=.05, b=.30): return key(t, (0, 0), (a, 1), (b, .12), (b + .2, 0)) if t < b + .2 else 0.
@clip(.5, False)
def fire_pistol(t, T): return _stance(0, 4, True, _kick(t))
@clip(.6, False)
def fire_rifle(t, T): return _stance(0, 4, False, _kick(t, .06, .4) * 1.2)
@clip(.12)
def fire_auto(t, T): return _stance(0, 4, False, .35 + .30 * math.sin(2 * math.pi * t / T))
@clip(2.2, False)
def reload(t, T):
    p = _stance(0, 4, True, 0, low=0); q = key(t, (0, 0), (.3, 1), (1.85, 1), (2.2, 0)); c = p.P['chest']; g0 = p.P['hand_r'].copy(); g = g0 * (1 - q) + (c + A(-.07, -.39, .06)) * q; p.trunk(rx(4) @ rz(6), rx(4 + 5 * q) @ rz(4), look=rx(3 + 24 * q) @ rz(-4 * q)); p.hand('_r', g, (-.8, .5, -.8), D=grip('_r', rz(25 * q) @ rx(-22 * q) @ FWD, rot(FWD, 35 * q) @ Z_), curl=(58, 70, 40)); pouch = p.P['hips'] + A(.20, -.205, .05); at = g + A(.045, .02, -.10); r = key(t, (0, g0 + A(.055, .028, -.035)), (.3, at), (.55, at + A(.02, 0, -.08)), (.95, pouch), (1.35, at + A(0, 0, -.05)), (1.5, at), (1.85, at), (2.2, g0 + A(.055, .028, -.035))); return p.hand('_l', r, (1.4, .2, -.6), D=grip('_l', key(t, (0, (-.35, -1, .1)), (.4, (-.5, -.6, .6)), (.95, (-.2, -.1, -1)), (1.35, (-.5, -.6, .6)), (1.85, (-.5, -.6, .6)), (2.2, (-.35, -1, .1))), A(.4, .1, 1)), curl=44)
@clip(3.0, False)
def reload_rifle(t, T): return _long_reload(t, T, 1)
@clip(3.2, False)
def reload_shotgun(t, T): return _long_reload(t, T, 3)
def _long_reload(t, T, n):
    p = _stance(0, 4, False, 0); q = key(t, (0, 0), (.4, 1), (T - .4, 1), (T, 0)); g0 = p.P['hand_r'].copy(); l0 = p.P['hand_l'].copy(); g = g0 * (1 - q) + (p.P['chest'] + A(-.15, -.275, -.05)) * q; p.trunk(rx(4) @ rz(8), rx(4 + 5 * q) @ rz(6), look=rx(3 + 22 * q) @ ry(-7 * (1 - q))); d = nrm(A(.35 * q, -1, .25 * q)); p.hand('_r', g, (-1, .35, -.35), D=grip('_r', d + A(.1, 0, -.25), A(0, -.25, 1)), curl=(55, 65, 40)); port = g + d * .20 + A(.02, 0, -.03); pk = p.P['hips'] + A(.25, -.17, .07); u = np.clip((t - .4) / (T - .8), 0, 1) * n; f = u % 1 if u < n else 1.; w = key(f, (0, 0), (.45, 1), (1, 0)); at = port * (1 - w) + pk * w; at = l0 * (1 - q) + at * q; return p.hand('_l', at, (.6, .3, -1), D=grip('_l', A(-.5, -.6 + .5 * w, .3 - 1.2 * w), A(.1, .1, 1)), curl=46)
def _draw(t, T, long): # to the holster, out, and low before the body: whoever wants to aim does that afterwards. A long gun hangs on the back, its butt beside the right hip
    q = key(t, (0, 0), (.3, 1), (.8, 2)); w = sm(q - 1); p = Pose((0, .008 * w, -.012 - .012 * w), rz(-8 * w)); p.trunk(rx(2) @ rz(3 * w), rx(3) @ rz(3 * w), look=rx(6 * math.sin(math.pi * min(q, 2) / 2)) @ rz(-6 * math.sin(math.pi * min(q, 2) / 2))); feet(p); hung = p.P['upper_arm_r'] + A(-.08, -.08, -.52); hp = p.P['hips'] + (A(-.30, -.07, .09) if long else A(-.235, .0, .03)); c = p.P['chest']; g1 = c + A(-.13, -.24, -.17) if long else p.P['upper_arm_r'] + A(-.03, -.25, -.40)
    at = hung + (hp - hung) * sm(q) + A(-.05, .02, .04) * math.sin(math.pi * min(q, 1)) if q < 1 else hp + (g1 - hp) * w + A(-.06, -.03, .02) * math.sin(math.pi * w); d1 = nrm(A(.62, -.75, -.12)) if long else nrm(A(.05, -.75, -.65)); p.hand('_r', at, (-.8, .8, -.3), D=_mixD(p.D['chest'], _mixD(grip('_r', nrm(A(.12, -.80, -.55)), A(0, -.5, .8)) if long else grip('_r', A(0, -.12, -1), A(0, -1, .1)), grip('_r', d1, A(0, -.2, 1)), w), sm(q)), curl=(20 + 38 * min(q, 1), 24 + 46 * min(q, 1), 14 + 26 * min(q, 1))); hang(p, '_l', .05, .02, .2)
    if long: k = sm((q - 1.1) / .8); l0, D0 = p.P['hand_l'].copy(), p.D['hand_l'].copy(); p.hand('_l', l0 * (1 - k) + (g1 + d1 * .34 + A(.02, 0, -.03)) * k + A(.03, -.06, 0) * math.sin(math.pi * k), (.8, .4, -.8), D=_mixD(D0, grip('_l', A(-.55, -.75, .2), A(-.2, .1, 1)), k), curl=(18 + 24 * k, 22 + 34 * k, 12 + 20 * k))
    return p
@clip(.8, False)
def equip(t, T): return _draw(t, T, False)
@clip(.8, False)
def holster(t, T): return _draw(T - t, T, False)
@clip(.8, False)
def equip_long(t, T): return _draw(t, T, True)
@clip(.8, False)
def holster_long(t, T): return _draw(T - t, T, True)
# ---- fists and blows
def _guard(p, t=0., l=0., r=0., hook=0.):
    c = p.P['chest']; C = p.D['chest']; p.hand('_l', c + C @ (A(.13, -.33, .23) + A(-.08, -.24, .0) * l), C @ A(.7, .4, -1), D=C @ grip('_l', A(-.3 * (1 - l), -1, .35 * (1 - l)), A(-.5 - .5 * l, 0, 1 - l)), curl=78); p.hand('_r', c + C @ (A(-.12, -.24, .22) + A(.12, -.36, .02) * r + A(-.22, .06, -.02) * hook), C @ A(-.8 - hook, .4, -1 + hook), D=C @ grip('_r', A(.3 * (1 - r) + .5 * hook, -1, .35 * (1 - r)), A(.5 + .5 * r, 0, 1 - r)), curl=78); return p
def _box(t, T, l=0., r=0., back=0., hook=0., dip=0.):
    b = breathe(t, max(T, 1), 1); p = Pose((0, -.05 * (l + r) + .06 * back, -.075 - .06 * dip), rz(-22 + 34 * r - 8 * l - 20 * hook) @ rx(4)); p.trunk(rx(7 + 10 * dip) @ rz(12 * r - 8 * l - 14 * hook), rx(7 + 6 * dip) @ rz(14 * r - 8 * l - 14 * hook), look=rx(5) @ rz(-3)); p.foot('_l', (.12, -.17), 0, -4); p.foot('_r', (-.14, .17), 18 + 20 * r, -30 + 18 * r, pole=(-.4, -1, 0)); return _guard(p, t, l, r, hook)
@clip(.62, False)
def melee(t, T): return _box(t, T, l=key(t, (0, 0), (.08, -.15), (.2, 1), (.28, 1), (.62, 0)))
@clip(.70, False)
def melee_2(t, T): return _box(t, T, r=key(t, (0, 0), (.12, -.2), (.27, 1), (.35, 1), (.70, 0)))
@clip(1.05, False)
def melee_heavy(t, T): return _box(t, T, r=key(t, (0, 0), (.36, -.1), (.55, 1.05), (.66, 1), (1.05, 0)), hook=key(t, (0, 0), (.34, 1), (.50, .1), (1.05, 0)), dip=key(t, (0, 0), (.34, .9), (.55, .3), (1.05, 0)))
@clip(1.2)
def block(t, T): p = _box(t, T, back=.5); c = p.P['chest']; [p.hand(k, c + A(.085 * m, -.22, .33), (.6 * m, -.2, -1), curl=78) for k, m in S2]; return p
_struck = lambda p, h, out: (p.hand('_r', (p.P['upper_arm_r'] + A(-.107, -.05, -.53)) * (1 - h) + (p.P['spine'] + p.D['chest'] @ A(-.055, -.205, .075)) * h + A(-.06, -.05, 0) * math.sin(math.pi * h), (-1, .35, -.6), D=_mixD(p.D['chest'], p.D['chest'] @ grip('_r', A(.92, -.30, -.12), A(.1, -.25, 1)), h), curl=18 + 22 * h), hang(p, '_l', -.06 * out, .30 * out, .12 + .42 * out, curl=18 + 16 * out)) # one hand on the wound, the other arm keeps the balance
@clip(.55, False)
def hit(t, T):
    q = key(t, (0, 0), (.09, 1), (.25, .5), (.55, 0)); h = key(t, (0, 0), (.20, 1), (.32, 1), (.55, 0)); p = Pose((.018 * q, .055 * q, -.03 * q - .012), rz(12 * q) @ rx(-4 * q)); p.trunk(rx(-3 * q + 1) @ rz(9 * q) @ ry(4 * q), rx(13 * q + 2) @ rz(11 * q) @ ry(5 * q), look=rx(16 * q) @ rz(-12 * q)); p.foot('_l', (.115, -.015), -7 * q, 8); p.foot('_r', (-.115, .010 + .05 * q), 0, -8); _struck(p, h, q); return p
@clip(1.1, False)
def stagger(t, T): q = key(t, (0, 0), (.2, 1), (.6, .7), (1.1, 0)); st = key(t, (0, 0), (.3, 1), (.75, 1), (1.1, 0)); p = Pose((.04 * q, .16 * q, -.07 * q - .012), rz(14 * q) @ rx(-8 * q)); p.trunk(rx(-2 * q) @ rz(10 * q) @ ry(5 * q), rx(16 * q) @ rz(12 * q) @ ry(6 * q), look=rx(20 * q) @ rz(-16 * q)); p.foot('_l', (.115, -.015), -12 * q, 8); p.foot('_r', (-.14, .010 + .36 * st), 14 * st, -20 * st - 8, .07 * math.sin(math.pi * np.clip(t / .3, 0, 1)) + .07 * math.sin(math.pi * np.clip((t - .75) / .35, 0, 1)), pole=(-.3, -1, 0)); _struck(p, key(t, (0, 0), (.22, 1), (.75, 1), (1.1, 0)), q); return p
@clip(1.1, False)
def throw(t, T): w = key(t, (0, 0), (.42, 1), (.60, 0), (1.1, 0)); r = key(t, (0, 0), (.42, 0), (.62, 1), (1.1, 0)); p = Pose((0, .07 * w - .09 * r, -.05 - .03 * w), rz(-38 * w + 24 * r) @ rx(-4 * w + 8 * r)); p.trunk(rx(-5 * w + 9 * r) @ rz(-14 * w + 10 * r), rx(-6 * w + 10 * r) @ rz(-14 * w + 12 * r), look=rx(2 - 4 * w)); p.foot('_l', (.12, -.10 - .10 * max(r, .0)), 0, 4); p.foot('_r', (-.13, .16), 10 + 26 * r, -30, pole=(-.35, -1, 0)); c = p.P['upper_arm_r']; idle_ = c + A(-.08, -.08, -.52); at = key(t, (0, idle_), (.42, c + p.D['chest'] @ A(-.27, .20, .17)), (.56, c + p.D['chest'] @ A(-.12, -.30, .36)), (.72, c + p.D['chest'] @ A(.12, -.40, -.18)), (1.1, idle_)); p.hand('_r', at, p.D['chest'] @ A(-1, .4, -.2), curl=key(t, (0, 45), (.55, 50), (.62, 6), (1.1, 22))); return hang(p, '_l', .22 * w - .10 * r + .03, .06, .2)
# ---- fear, falling, dying
@clip(4.)
def hands_up(t, T): b = breathe(t, T, 2); p = Pose((0, .01, -.014), rx(-1)); p.trunk(rx(-1), rx(-2 + b), look=rx(3) @ rz(4 * breathe(t, T))); feet(p); [p.hand(k, p.P['upper_arm' + k] + A(.135 * m, -.075, .335 + .006 * b), (m, .25, -.55), D=rot(Z_, 6 * m) @ grip(k, A(.06 * m, -.06, 1), A(-m, .1, .1)), curl=(5, 6, 3)) for k, m in S2]; return p
@clip(2.4)
def cower(t, T): s = .003 * math.sin(2 * math.pi * 14 * t / T); b = breathe(t, T, 3); p = Pose((s, .10, -.50 - .004 * b), rx(26)); p.trunk(rx(24), rx(22 + b), look=rx(42)); p.foot('_l', (.13, -.10), 24, 14, pole=(.4, -1, .3)); p.foot('_r', (-.13, .04), 40, -12, pole=(-.4, -1, .3)); H = p.P['head']; [p.hand(k, H + A(.085 * m + s, -.05, .115), (.75 * m, -.9, -.4), D=grip(k, A(-.45 * m, .75, .35), A(-.2 * m, .5, .8)), curl=28) for k, m in S2]; return p
def _lie(face, s=0., b=0.):
    """on the ground: face 1 = on the back, -1 = on the front"""
    if face > 0: p = Pose((.02, .10, -.838), rz(6) @ rx(-88)); p.trunk(rx(-3) @ ry(4), rx(-3 + b) @ ry(3), look=rz(24) @ rx(-97) @ rz(18))
    else: p = Pose((.0, -.10, -.80), rz(-7) @ rx(86)); p.trunk(rx(2) @ ry(-4), rx(2 + b), look=rz(-14) @ rx(76) @ rz(52))
    return p
def _corpse(p, face, arms=True):
    h = p.P['hips']; z = .075
    if face > 0: p.leg('_l', h + A(.16, -.80, -h[2] + .07), rz(24) @ rx(-52), pole=(.5, 0, 1)); p.leg('_r', h + A(-.24, -.62, -h[2] + .07), rz(-36) @ rx(-44), pole=(-.9, 0, .7)); p.hand('_l', A(.46, p.P['chest'][1] + .02, .045), (.3, -.6, .4), D=grip('_l', A(.9, .2, -.05), A(.1, .8, .2)), curl=30); p.hand('_r', A(-.30, h[1] - .02, .05), (-1, .4, .4), D=grip('_r', A(-.2, -1, 0), A(1, 0, .3)), curl=34)
    else: p.leg('_l', h + A(.13, .82, -h[2] + .085), rz(14) @ rx(146), pole=(1, 0, -.12)); p.leg('_r', h + A(-.26, .66, -h[2] + .085), rz(-24) @ rx(146), pole=(-1, 0, -.08)); p.hand('_l', A(.34, p.P['head'][1] - .10, .04), (1, .3, .2), D=grip('_l', A(-.3, -1, 0), A(-1, .2, 0)), curl=26); p.hand('_r', A(-.33, h[1] - .10, .05), (-1, -.3, .3), D=grip('_r', A(-.1, 1, 0), A(-1, 0, .2)), curl=32)
    return p
def _blend(a, b, w):
    """between two poses: the hips' way, turns the short way round"""
    from rig import rot as _r
    w = float(np.clip(w, 0, 1)); la, ha = a.done(); lb, hb = b.done(); o = {}
    for n in la: q = la[n].T @ lb[n]; an = math.acos(np.clip((np.trace(q) - 1) / 2, -1, 1)); v = A(q[2, 1] - q[1, 2], q[0, 2] - q[2, 0], q[1, 0] - q[0, 1]); o[n] = la[n] if an < 1e-5 or np.linalg.norm(v) < 1e-9 else la[n] @ _r(v, math.degrees(an) * w)
    return Baked(o, ha + (hb - ha) * w)
class Baked:
    def __init__(s, o, h): s.o, s.at = o, h
    def done(s): return s.o, s.at
    def local(s): X = axes(); return {n: (X[n] if q is None else X[q].T @ X[n]).T @ s.o[n] for n, q in table()}, s.at - body().o['hips']
def chain(t, *ks):
    """poses at times, eased; ks = (time, pose, power)"""
    for a, b in zip(ks[:-1], ks[1:]):
        if t <= b[0]: u = np.clip((t - a[0]) / (b[0] - a[0]), 0, 1); return _blend(a[1], b[1], u ** b[2] if len(b) > 2 else sm(u))
    return ks[-1][1]
def _knees(): p = Pose((0, -.02, -.44), rx(6)); p.trunk(rx(10), rx(16), look=rx(38)); [p.leg(k, A(.12 * m, .36, .085), rx(148), pole=(.1 * m, -1, -.4)) for k, m in S2]; [hang(p, k, .06, .10, .2, curl=25) for k, m in S2]; return p
def _seat(): p = Pose((.03, .34, -.62), rz(8) @ rx(-32)); p.trunk(rx(4), rx(10), look=rx(8) @ rz(10)); p.foot('_l', (.15, -.10), -14, 14, pole=(.4, -1, .8)); p.foot('_r', (-.17, .02), -6, -22, pole=(-.5, -1, .7)); [p.hand(k, p.P['upper_arm' + k] + A(.30 * m, .06, -.34), (.4 * m, .9, -.3), curl=18) for k, m in S2]; return p
@clip(1.9, False)
def death_front(t, T): return chain(t, (0, _idle(0, 6)), (.14, hit(.09, .55)), (.62, _knees(), 1.6), (1.12, _corpse(_lie(-1), -1), 1.5), (1.24, _corpse(_lie(-1, b=-3), -1)), (1.9, _corpse(_lie(-1), -1)))
@clip(1.9, False)
def death_back(t, T): p = chain(t, (0, _idle(0, 6)), (.16, stagger(.2, 1.1)), (.60, _seat(), 1.5), (1.05, _corpse(_lie(1), 1), 2.), (1.18, _corpse(_lie(1, b=4), 1)), (1.9, _corpse(_lie(1), 1))); p.lift = .016 * key(t, (0, 0), (.42, 0), (.6, 1), (.95, 1), (1.3, 0), (1.9, 0)); return p
@clip(4.)
def down(t, T): b = breathe(t, T, 2) * 2.2; p = _corpse(_lie(1, b=b), 1); p.hand('_r', p.P['spine'] + A(-.02, -.10, .155 + .004 * b), (-1, .2, .5), D=grip('_r', A(1, .3, -.1), A(0, .3, 1)), curl=22); return p
@clip(6.)
def sleep(t, T): b = breathe(t, T, 1) * 2.4; p = Pose((0, .0, -.80), rx(-88)); p.trunk(rx(1), rx(2 + b), look=rx(-80) @ rz(16)); h = p.P['hips']; p.leg('_l', h + A(.10, -.83, -h[2] + .092), rz(12) @ rx(-58), pole=(.2, 0, 1)); p.leg('_r', h + A(-.12, -.80, -h[2] + .092), rz(-20) @ rx(-52), pole=(-.4, 0, 1)); c = p.P['spine']; p.hand('_l', c + A(.02, .02, .150 + .0035 * b), (1, .1, .35), D=grip('_l', A(-1, .1, -.12), A(0, .3, 1)), curl=16); p.hand('_r', A(-.27, h[1] - .05, .05), (-1, .3, .4), D=grip('_r', A(-.05, -1, 0), A(1, 0, .4)), curl=24); return p
@clip(1.6, speed=.45)
def crawl(t, T):
    ph = 2 * math.pi * t / T; p = Pose((.02 * math.sin(ph), -.10, -.775 + .01 * abs(math.sin(ph))), rz(5 * math.sin(ph)) @ rx(84)); p.trunk(rx(-8) @ rz(0), rx(-14), look=rx(38)); h = p.P['hips']
    for i, (k, m) in enumerate(S2): u = ((t / T) + .5 * i) % 1; f = (.5 - u / .6) * .27 if u < .6 else -.135 + .27 * sm((u - .6) / .4); g = -f; p.hand(k, A(.20 * m, p.P['chest'][1] - .42 - f, .035 + (.05 * math.sin(math.pi * (u - .6) / .4) if u > .6 else 0)), (m, .5, .0), D=grip(k, A(-.1 * m, -1, 0), A(-m, 0, .1)), curl=30); p.leg(k, h + A(.17 * m, .74 + g * .8, -h[2] + .085), rz(12 * m) @ rx(140), pole=(m, -.4, -.3))
    return p
# ---- sitting, talking, small life
SEAT = .46
def _sit(t, T, bow=6., look_=0., z=SEAT, fwd=.44, wide=.13, b=None, nod=0.): b = breathe(t, T, 2) if b is None else b; p = Pose((0, .0, z + .085 - body().o['hips'][2]), rx(-8)); p.trunk(rx(4 + bow * .4), rx(bow * .6 + b), look=rz(look_) @ rx(3 + nod)); [p.foot(k, (wide * m, -fwd - .05 + .03 * m), 0, 9 * m, pole=(.18 * m, -.3, 1)) for k, m in S2]; return p
def _laps(p): [p.hand(k, p.P['lower_leg' + k] * .42 + p.P['upper_leg' + k] * .58 + A(-.01 * m, .01, .145), (m, .6, -.2), D=grip(k, A(-.25 * m, -1, -.02), A(-m, 0, .25)), curl=(8, 12, 8)) for k, m in S2]; return p
@clip(6.)
def sit(t, T): return _laps(_sit(t, T, look_=6 * breathe(t, T)))
@clip(5.)
def sit_talk(t, T): p = _laps(_sit(t, T, look_=10, nod=4 * math.sin(6.28 * 3 * t / T))); g = .5 - .5 * math.cos(6.28 * 2 * t / T); return p.hand('_r', p.P['chest'] + A(-.17, -.30 - .05 * g, -.03 + .09 * g), (-.8, .5, -.8), D=grip('_r', A(.15, -1, .25), A(.6 - g, 0, .8)), curl=16)
@clip(5.)
def talk(t, T):
    w = 2 * math.pi * t / T; g = .5 - .5 * math.cos(2 * w); h = .5 - .5 * math.cos(3 * w + 1)
    def arms(p, t, b): C = p.P['chest']; p.hand('_r', C + A(-.19 - .05 * h, -.26 - .07 * g, -.09 + .11 * g), (-.7, .7, -.8), D=grip('_r', nrm(A(.1 - .3 * h, -1, .18 + .2 * g)), A(.7 - .5 * g, 0, .8)), curl=(14 + 14 * h, 18, 10)); hang(p, '_l', .03 + .03 * h, .02, .16 + .10 * h)
    return _idle(t, T, look=6 * math.sin(w) + 3 * math.sin(3 * w), arms=arms, bow=3 + 2 * g)
@clip(2.4)
def wave(t, T):
    u = key(t, (0, 0), (.45, 1), (1.85, 1), (2.4, 0)); s = math.sin(2 * math.pi * 2.6 * (t - .45)) * (1 if .45 < t < 1.85 else 0)
    def arms(p, t, b): hang(p, '_l', 0, .01); sh = p.P['upper_arm_r']; a, c = sh + A(-.107, -.05, -.53), sh + A(-.19 - .05 * s, -.10, .30); m = sh + A(-.27, -.27, -.08); q = a * (1 - u) ** 2 + 2 * m * u * (1 - u) + c * u ** 2; p.hand('_r', q, (-1, .4, -.5), D=_mixD(p.D['chest'], ry(9 * s) @ grip('_r', A(-.12, -.05, 1), A(1, .15, 0)), u) if u > .02 else None, curl=20 * (1 - u) + 6)
    return _idle(t, 2.4, arms=arms, look=-6 * u)
def _mixD(a, b, u): q = a.T @ b; an = math.acos(np.clip((np.trace(q) - 1) / 2, -1, 1)); v = A(q[2, 1] - q[1, 2], q[0, 2] - q[2, 0], q[1, 0] - q[0, 1]); return a if an < 1e-5 else a @ rot(v, math.degrees(an) * u)
def _mouthward(t, T, prop, times):
    u = key(t, *times)
    def arms(p, t, b):
        H = p.D['head']; m = p.P['head'] + H @ A(0, -.115, -.015); C = p.P['chest']; low = C + A(-.15, -.26, -.10)
        if prop == 'cup': at = m + A(-.055, -.035, -.045); D1 = grip('_r', A(1, -.35, .15), A(0, -.45, 1)); D0 = grip('_r', A(.75, -.8, 0), A(0, 0, 1)); c = (46, 56, 30)
        else: at = m + A(-.045, -.05, -.030); D1 = grip('_r', A(.55, .55, .75), A(.6, -.5, .1)); D0 = grip('_r', A(.2, -1, -.2), A(1, 0, .5)); c = (12, 26, 20); low = p.P['upper_arm_r'] + A(-.10, -.16, -.46)
        p.hand('_r', low + (at - low) * u + A(-.03, -.05, 0) * math.sin(math.pi * u), (-.75, .35, -1), D=_mixD(D0, D1, u), curl=c); hang(p, '_l', 0, .01)
    p = _idle(t, T, arms=arms); return p
@clip(6.)
def drink(t, T): return _mouthward(t, T, 'cup', ((0, 0), (1.2, 0), (2.1, 1), (3.2, 1), (4.1, 0), (6, 0)))
@clip(7.)
def smoke(t, T): return _mouthward(t, T, 'cig', ((0, 0), (1.4, 0), (2.2, 1), (3.3, 1), (4.1, 0), (7, 0)))
@clip(4.)
def carry(t, T): b = breathe(t, T, 2); p = _idle(t, T, bow=-2, arms=lambda p, t, b: _box_arms(p)); return p
def _box_arms(p): c = p.P['chest']; C = p.D['chest']; [p.hand(k, c + C @ A(.185 * m, -.30, -.125), (.7 * m, .9, -.5), D=C @ grip(k, A(-.35 * m, -1, .05), A(-.45 * m, 0, 1)), curl=(30, 40, 24)) for k, m in S2]; return p
@clip(1.12, speed=1.25)
def carry_walk(t, T): return _gait(t, T, 1.25, .63, .04, lean=-1, hold=lambda p, k, m, w, ph: _box_arms(p) if m < 0 else None, twist=3)
@clip(5.)
def write(t, T):
    def arms(p, t, b): c = p.P['chest']; p.hand('_l', c + A(.06, -.33, -.03), (1.4, .2, -.6), D=grip('_l', A(-.75, -.7, .1), A(-.3, .5, .6)), curl=24); s = (t / T * 4) % 1; p.hand('_r', c + A(-.045 + .05 * s, -.345 + .006 * math.sin(60 * t / T * 6.28), .015), (-1.4, .2, -.6), D=grip('_r', A(.55, -.75, -.25), A(.4, -.2, .8)), curl=(42, 48, 26))
    p = _idle(t, T, arms=arms); p.trunk(rx(1), rx(5), look=rx(28) @ rz(-3)); arms(p, t, 0); return p
@clip(5.)
def phone(t, T): 
    def arms(p, t, b): h = p.P['head']; p.hand('_r', h + A(-.095, -.045, -.030), (-.8, .2, -1), D=grip('_r', A(.15, .10, 1), A(.2, -1, .1)), curl=(48, 58, 30)); hang(p, '_l', .02, .01)
    return _idle(t, T, arms=arms, look=8 + 4 * breathe(t, T))
@clip(1.6)
def crank(t, T):
    w = 2 * math.pi * t / T; p = Pose((0, -.02 + .015 * math.sin(w), -.13 - .02 * math.cos(w)), rx(24 + 3 * math.sin(w))); p.trunk(rx(12), rx(10 + 3 * math.sin(w)), look=rx(26)); p.foot('_l', (.17, -.18), 0, 12); p.foot('_r', (-.17, .16), 8, -20, pole=(-.35, -1, 0)); c = A(-.04, -.52, .74); at = c + A(0, .13 * math.sin(w), .13 * math.cos(w)); p.hand('_r', at, (-1, .5, .1), D=grip('_r', A(.22, -1, -.58), A(1, 0, 0)), curl=(62, 72, 40)); kn = p.P['lower_leg_l']; return p.hand('_l', kn + A(-.01, .02, .10), (1, .4, .2), D=grip('_l', A(-.2, -.9, -.4), A(-1, .1, .1)), curl=26)
@clip(4.)
def beg_(t, T): b = breathe(t, T, 2); return _idle(t, T, bow=9, look=5, arms=lambda p, t, b: (p.hand('_r', p.P['chest'] + A(-.10, -.40, -.02 + .01 * b), (-.8, .8, -.8), D=grip('_r', A(.1, -1, .12), A(-1, 0, .1)), curl=22), hang(p, '_l', .03, .02)))
@clip(3.4)
def sax(t, T):
    w = 2 * math.pi * t / T; p = Pose((.018 * math.sin(w), .01, -.03 - .012 * math.sin(2 * w)), rz(5 * math.sin(w)) @ ry(2 * math.sin(w))); p.trunk(rx(-2 + 2 * math.sin(2 * w)), rx(-1 + 3 * math.sin(2 * w)), look=rx(9 + 3 * math.sin(2 * w)) @ rz(5 * math.sin(w))); feet(p); c = p.P['chest']; C = p.D['chest']
    p.hand('_l', c + C @ A(.045, -.225, .010), (.9, .3, -.8), D=C @ grip('_l', A(-.85, -.35, -.15), A(-.2, -.3, 1)), curl=(34, 44, 24)); p.hand('_r', c + C @ A(-.075, -.150, -.235), (-1, .5, -.5), D=C @ grip('_r', A(.80, -.55, -.10), A(.1, -.5, 1)), curl=(34, 44, 24)); [p.extra.__setitem__(f'finger{q}{k}', 14 * max(0, math.sin(w * (3 + q % 3) * 2 + q * 1.7 + (k == '_r')))) for q in range(1, 5) for k in ('_l', '_r')]; return p
@clip(3.2)
def piano(t, T):
    w = 2 * math.pi * t / T; p = _sit(t, T, bow=12, look_=8 * math.sin(w), nod=8 + 3 * math.sin(4 * w), z=.50, fwd=.38); p.trunk(rx(10) @ rz(2 * math.sin(w)), rx(6 + 1.5 * math.sin(4 * w)), look=rx(16 + 3 * math.sin(4 * w)) @ rz(8 * math.sin(w)))
    for k, m, n in (('_l', 1, 2), ('_r', -1, 4)): h = max(0, math.sin(n * 2 * w + m)); p.hand(k, A(.20 * m + .075 * math.sin(w * (1 if m > 0 else 2) + m), -.46, .765 + .018 * h), (.55 * m, 1, -.3), D=grip(k, A(-.05 * m, -1, -.12 - .15 * (1 - h)), A(-m, 0, .1)), curl=(20, 32, 18)); [p.extra.__setitem__(f'finger{q}{k}', 16 * max(0, math.sin(w * 8 + q * 1.6 + m))) for q in range(1, 5)]
    return p
# ---- ladders, walls. Everything round cars (enter, leave, drive, lean_out) is contributor 2's: assets-src/cast
@clip(1.0, speed=1.50)
def ladder(t, T):
    ph = t / T; st = .30; p = Pose((.018 * math.sin(2 * math.pi * ph), .03, -.03 + .0 * ph), rx(3)); p.trunk(rx(2) @ rz(4 * math.sin(2 * math.pi * ph)), rx(1) @ rz(4 * math.sin(2 * math.pi * ph)), look=rx(-14)); half = 1.5 * T / 2
    for i, (k, m) in enumerate(S2):
        def y(o, z0): u = (ph + o) % 1; return z0 + .375 - .75 * u / .55 * .55 * (1 / .55) * .5 * 1.0 if u < .55 else z0 - .375 + .75 * sm((u - .55) / .45)
        a, h = y(.5 * i, .42), y(.5 * (1 - i), 1.52); p.foot(k, (.12 * m, -.20), 0, 4 * m, max(a - .10, .02), pole=(.35 * m, -1, .3)); p.hand(k, A(.17 * m, -.30, h), (.8 * m, .6, -.8), D=grip(k, A(-.1 * m, -1, .35), A(-m, 0, .1)), curl=(62, 74, 44))
    return p
@clip(1.3, False, root=True)
def climb(t, T):
    """up a wall of 2 m: hang, pull, one knee over, stand"""
    u = t / T; z = key(u, (0, 0), (.15, .22), (.55, 1.10), (.80, 1.55), (1, 1.988)); y = key(u, (0, 0), (.15, .02), (.55, -.12), (.80, -.42), (1, -.55)); b = key(u, (0, 0), (.3, 8), (.6, 42), (.8, 34), (1, 2)); p = Pose((0, y, z), rx(b)); p.trunk(rx(b * .35), rx(b * .2), look=rx(key(u, (0, -28), (.5, 5), (.8, 18), (1, 2)))); w = key(u, (0, 0), (.12, 1), (.80, 1), (.96, 0), (1, 0)); o_ = key(u, (0, 0), (.42, 0), (.62, 1), (1, 1)) # over the hands: they press with the heel on the edge
    for k, m in S2: e = A(.32 * m, -.40, 2.03 + .05 * o_); sh = p._pos('upper_arm' + k); r = sh + A(.08 * m, -.10, -.52); p.hand(k, r + (e - r) * w, (.8 * m, .9, .35 * b / 40), D=_mixD(p.D['chest'], grip(k, nrm(A(-.35 * m * o_, -1, -.05 - 1.02 * o_)), A(-m, 0, .1)), w), curl=20 + 20 * w)
    a = key(u, (0, 0), (.50, 0), (.72, 1), (1, 1)); c = key(u, (0, 0), (.70, 0), (.96, 1), (1, 1)); h = p.P['hips']; f0 = h + A(.12, .05, -.80); f1 = A(.115, -.50, 2.0 + .095); p.leg('_l', f0 + (f1 - f0) * a + A(0, .10, .10) * math.sin(math.pi * a), rx(24 * (1 - a)), pole=(.3, -1, .6)); f0 = h + A(-.12, .10, -.78); f1 = A(-.115, -.48, 2.0 + .095); return p.leg('_r', f0 + (f1 - f0) * c + A(0, .12, .12) * math.sin(math.pi * c), rx(30 * (1 - c)), pole=(-.3, -1, .4))
@clip(.9, False, root=True)
def vault(t, T): u = t / T; z = key(u, (0, -.01), (.2, -.10), (.45, .52), (.62, .50), (.88, -.08), (1, -.012)); y = -1.7 * u; p = Pose((-.10 * math.sin(math.pi * u), y, z), ry(-24 * math.sin(math.pi * u)) @ rx(16 * math.sin(math.pi * u))); p.trunk(rx(6), rx(6), look=rx(8)); h = p.P['hips']; pl = A(.32, -.80, 1.02); w = key(u, (0, 0), (.25, 1), (.62, 1), (.8, 0), (1, 0)); s = p._pos('upper_arm_l'); r = s + A(.22, -.14, -.44); p.hand('_l', r + (pl - r) * w, (1, .6, -.1), curl=16); hang(p, '_r', -.10, .16, .3); g = lambda v: max(v, .095); lift = math.sin(math.pi * np.clip(u * 1.15, 0, 1)); p.leg('_l', A(h[0] + .12 - .25 * lift, h[1] - .10 - .25 * lift, g(h[2] - .80 + .42 * lift)), rx(-6), pole=(.3, -1, .3)); return p.leg('_r', A(h[0] - .12 - .22 * lift, h[1] + .06 - .10 * lift, g(h[2] - .78 + .48 * lift)), rx(14 * lift), pole=(-.3, -1, .3))
@clip(.6, False)
def jump(t, T): q = key(t, (0, 0), (.13, 1), (.26, 0), (.6, 0)); a = key(t, (0, 0), (.13, 0), (.30, 1), (.6, 1)); p = Pose((0, .03 * q, -.16 * q - .01), rx(14 * q + 3 * a)); p.trunk(rx(8 * q), rx(8 * q), look=rx(2 - 6 * a)); [p.foot(k, (.10 * m, -.02 - .10 * a * (m > 0) + .16 * a * (m < 0)), 42 * key(t, (0, 0), (.13, .3), (.24, 1), (.6, .6)), 5 * m, .16 * a * (1 if m > 0 else .6)) for k, m in S2]; [hang(p, k, -.24 * q + .30 * a, .06 + .10 * a, .15 + .45 * a, curl=35) for k, m in S2]; return p
@clip(1.2)
def fall(t, T): w = 2 * math.pi * t / T; p = Pose((0, 0, .02), rx(8)); p.trunk(rx(4), rx(5 + 2 * math.sin(w)), look=rx(16)); [p.foot(k, (.13 * m, (-.10 if m > 0 else .16) + .03 * math.sin(w + m)), 26, 6 * m, .13 if m > 0 else .06, pole=(.2 * m, -1, .1)) for k, m in S2]; [p.hand(k, p.P['upper_arm' + k] + A(.36 * m, -.10 + .04 * math.sin(w + m), -.16 + .05 * math.cos(w + m)), (.2 * m, .8, -.7), curl=12) for k, m in S2]; return p
@clip(1.5, speed=0)
def swim(t, T):
    w = 2 * math.pi * t / T; p = Pose((0, 0, -.10 + .012 * math.sin(2 * w)), rz(0) @ ry(22 * math.sin(w)) @ rx(80)); p.trunk(rx(-3) @ ry(10 * math.sin(w)), rx(-5) @ ry(8 * math.sin(w)), look=rx(52)); h = p.P['hips']; [p.leg(k, h + A(.10 * m, .80, .06 + .10 * math.sin(3 * w + (m > 0) * math.pi)), rx(118), pole=(0, -.05, -1)) for k, m in S2]
    for k, m in S2: a = w + (m > 0) * math.pi; s = p._pos('upper_arm' + k); p.hand(k, s + A(.10 * m, -.36 * math.cos(a) - .10, .28 * math.sin(a) - .10), (m, .1, .6), curl=8)
    return p
@clip(2.4)
def swim_idle(t, T): w = 2 * math.pi * t / T; p = Pose((0, 0, -.06 + .02 * math.sin(2 * w)), rx(10)); p.trunk(rx(4), rx(3), look=rx(-6)); h = p.P['hips']; [p.leg(k, h + A(.17 * m, .10 * math.sin(w * 2 + m), -.74 + .07 * math.cos(w * 2 + m)), rx(34), pole=(.5 * m, -1, 0)) for k, m in S2]; [p.hand(k, p.P['upper_arm' + k] + A((.30 + .09 * math.sin(2 * w)) * m, -.27, -.16), (.6 * m, .7, -.6), D=grip(k, A(-.3 * m + .5 * m * math.sin(2 * w), -1, 0), A(-m, -.1, .5 * math.sin(2 * w))), curl=8) for k, m in S2]; return p
@clip(3.)
def revive(t, T): b = math.sin(2 * math.pi * 3 * t / T); p = Pose((0, .10, -.52 - .012 * b), rx(26 + 2 * b)); p.trunk(rx(16), rx(16 + 2 * b), look=rx(38)); p.leg('_r', A(-.13, .34, .205), rx(62), pole=(-.1, -1, -.5)); p.foot('_l', (.16, -.22), 0, 12, pole=(.4, -1, .3)); [p.hand(k, A(.035 * m, -.46, .24 + .022 * b), (.8 * m, .4, .1), D=grip(k, A(-.4 * m, -.9, -.45), A(-m, .1, .2)), curl=12) for k, m in S2]; return p
# ---- robbed, and arrested
def _up_hand(p, k, m, b=0.): C = p.D['chest']; return p.P['upper_arm' + k] + C @ A(.135 * m, -.075, .335 + .006 * b)
def _up_turn(k, m): return rot(Z_, 6 * m) @ grip(k, A(.06 * m, -.06, 1), A(-m, .1, .1))
def _bez(a, m, c, w): return a * (1 - w) ** 2 + 2 * m * w * (1 - w) + c * w ** 2
def _give(t, take, turn, look, bow):
    """one hand stays up, the other takes something out and throws it before the feet of who stands there. In the hand from .55 s, out of it at .92 s"""
    q = key(t, (0, 0), (.40, 1), (.60, 1), (1.05, 0)); th = key(t, (0, 0), (.60, 0), (.90, 1), (1.05, .8), (1.5, 0)); p = Pose((0, .01 - .02 * th, -.014 - .02 * th), rx(-1 + 3 * th)); p.trunk(rx(-1 + bow * q + 6 * th), rx(-2 + bow * q + 7 * th) @ rz(8 * q - 8 * th), look=rx(3 + look * q + 14 * th) @ rz(10 * q)); feet(p); p.hand('_l', _up_hand(p, '_l', 1), (1, .25, -.55), D=_up_turn('_l', 1), curl=(5, 6, 3))
    C = p.D['chest']; u = _up_hand(p, '_r', -1); g = p.P['chest'] + C @ A(take); f = p.P['chest'] + C @ A(-.15, -.47, -.12); back = p.P['chest'] + C @ A(-.27, -.26, -.14); at = _bez(u, (u + g) / 2 + C @ A(-.06, -.14, -.02), g, sm(t / .40)) if t < .60 else _bez(g, back, f, sm((t - .60) / .30)) if t < .90 else _bez(f, (u + f) / 2 + C @ A(-.10, -.06, 0), u, sm((t - .98) / .50))
    w1, w2, w3 = sm((t - .13) / .28), sm((t - .60) / .28), sm((t - 1.0) / .45); pole = A(-1, .25, -.55) * (1 - w1) + A(-.8, .5, -.9) * w1 if t < .9 else A(-.8, .5, -.9) * (1 - w3) + A(-1, .25, -.55) * w3; p.hand('_r', at, pole); easy = p.D['hand_r'] # on the way the hand simply follows the forearm
    D = _mixD(_mixD(_mixD(_mixD(_up_turn('_r', -1), easy, sm(t / .16)), C @ grip('_r', *turn), sm((t - .22) / .18)), C @ grip('_r', A(.1, -1, -.05), A(.9, 0, .45)), w2), easy, sm((t - .98) / .16)); D = _mixD(D, _up_turn('_r', -1), sm((t - 1.26) / .22))
    return p.hand('_r', at, pole, D=D, curl=key(t, (0, 5), (.38, 22), (.55, 52), (.88, 52), (.96, 8), (1.5, 5)))
@clip(1.5, False)
def throw_wallet(t, T): return _give(t, (-.288, -.140, -.225), (A(.22, .06, -1), A(.35, -1, 0)), 28, 4) # the pocket of the coat or of the trousers, at the hip: a closed coat lets no hand in at the breast
@clip(1.5, False)
def throw_purse(t, T): return _give(t, (-.262, -.100, -.205), (A(.15, .0, -1), A(.2, -1, 0)), 30, 5)
APART = .75 # m between the two of an arrest; both start in the same moment, face to face. The handcuffs click at 2.35 s
def _taken(t):
    """who is arrested: hands up, turned round to the left by one arm, both hands behind the back"""
    a = key(t, (0, 0), (.62, 0), (1.55, 180), (3., 180)); fy = {'_l': key(t, (0, 8), (.70, 8), (.98, 100), (1.22, 100), (1.50, 188), (3, 188)), '_r': key(t, (0, -8), (.92, -8), (1.24, 120), (1.46, 120), (1.72, 172), (3, 172))}; up = {'_l': [(.70, .98), (1.22, 1.50)], '_r': [(.92, 1.24), (1.46, 1.72)]}; jolt = key(t, (0, 0), (.5, 0), (.62, 1), (.9, 0)) + .6 * key(t, (0, 0), (2.2, 0), (2.35, 1), (2.7, 0))
    p = Pose((.01 * jolt, -.02 * jolt, -.02 - .02 * math.sin(math.pi * np.clip((t - .6) / 1.0, 0, 1))), rz(a) @ rx(-1 + 3 * jolt)); w = sm((t - .66) / .80); v = sm((t - 1.62) / .55); p.trunk(rx(1 + 3 * w) @ rz(6 * jolt), rx(1 + 5 * v), look=rz(a + key(t, (0, 0), (.7, 0), (1.0, 26), (1.7, 0), (3, -8))) @ rx(3 + 10 * v))
    for k, m in S2: s_ = A(STAND[k][0], STAND[k][1], 0); q = rz(fy[k] - 8 * m) @ s_; p.foot(k, (q[0], q[1]), 0, fy[k], sum(.05 * math.sin(math.pi * np.clip((t - x0) / (x1 - x0), 0, 1)) for x0, x1 in up[k]))
    C, H = p.D['chest'], p.D['hips']
    for k, m, z in (('_l', 1, v), ('_r', -1, w)): u = _up_hand(p, k, m); b = p.P['hips'] + H @ A(.050 * m, .175, .03); p.hand(k, _bez(u, p.P['upper_arm' + k] + C @ A(.34 * m, .10, -.24), b, z), C @ (A(m, .25, -.55) * (1 - z) + A(m, .6, -.1) * z), D=_mixD(C @ _up_turn(k, m), H @ grip(k, A(-.2 * m, .1, -1), A(0, .9, .1)), z), curl=6 + 20 * z)
    return p
def _across(q): return A(-q[0], -q[1] - APART, q[2]) # from the frame of the one into that of the other
@clip(3., False)
def arrested(t, T): return _taken(t)
@clip(3., False)
def arrest(t, T):
    s = _taken(t); arm = lambda e, f: _across(s.P['hand' + e] * (1 - f) + s.P['lower_arm' + e] * f); r, l = arm('_r', .22), arm('_l', .22); sh = _across(s.P['upper_arm_r'] + A(0, 0, -.05)); near = key(t, (0, 0), (.45, 1), (2.6, 1), (3., .9)); low = key(t, (0, 0), (1.5, 0), (2.2, 1), (3, 1))
    back = .45 * (1 - sm(t / .42)) # the last step: the officer comes from half a metre further back, where the game had them
    p = Pose((0, back - .05 * near, -.035 - .03 * low), rx(3 * near + 8 * back)); p.trunk(rx(3 + 4 * low), rx(4 + 5 * low) @ rz(key(t, (0, 0), (.45, 8), (1.3, -4), (3, 0))), look=rx(4 + 16 * low)); f1, f2 = np.clip(t / .24, 0, 1), np.clip((t - .16) / .28, 0, 1); p.foot('_l', (.125, .26 - .405 * sm(f1)), 0, 6, .07 * math.sin(math.pi * f1)); p.foot('_r', (-.13, .62 - .56 * sm(f2)), 24 * (1 - f2) + 10 * near * f2, -16, .07 * math.sin(math.pi * f2))
    def on(k, m, at, w, idle, deep=0.): # the palm lies round the arm: the wrist a hand's breadth before it
        d = nrm(at - p.P['upper_arm' + k]); g = at - d * (.055 + deep); p.hand(k, idle * (1 - w) + g * w, (.8 * m, .7, -.8), D=_mixD(p.D['chest'], grip(k, d, A(-.35 * m, 0, 1)), w), curl=20 + 26 * w)
    rest_ = {k: p.P['upper_arm' + k] + A(.107 * m, -.05, -.53) for k, m in S2}; on('_r', -1, r, .25 + .75 * sm(t / .42), rest_['_r']); x = sm((t - 1.18) / .42); on('_l', 1, sh * (1 - x) + l * x + A(.03, .16, 0) * math.sin(math.pi * x), sm((t - .28) / .34), rest_['_l'], .14 * (1 - x)); return p
@clip(4.)
def cuffed(t, T): return _idle(t, T, bow=7, look=-6, arms=lambda p, t, b: [p.hand(k, p.P['hips'] + A(.045 * m, .165, .02), (m, .6, -.1), D=grip(k, A(-.2 * m, .1, -1), A(0, .9, .1)), curl=26) for k, m in S2])
@clip(3.6)
def dance(t, T): w = 2 * math.pi * t / T; b = abs(math.sin(4 * w)); p = Pose((.05 * math.sin(2 * w), .01 * math.sin(4 * w), -.05 - .03 * b), rz(10 * math.sin(2 * w)) @ ry(4 * math.sin(2 * w))); p.trunk(ry(-5 * math.sin(2 * w)), rz(-10 * math.sin(2 * w)) @ rx(3), look=rz(8 * math.sin(w)) @ rx(2)); [p.foot(k, (.13 * m + .05 * max(0, math.sin(2 * w) * m), -.02 - .07 * max(0, math.sin(4 * w + (m > 0) * math.pi))), 20 * max(0, -m * math.sin(2 * w)), 10 * m, .05 * max(0, -m * math.sin(2 * w)) * b) for k, m in S2]; c = p.P['chest']; [p.hand(k, c + p.D['chest'] @ A(.24 * m, -.24 - .07 * math.sin(4 * w + m), .02 + .07 * math.sin(4 * w + 2 * m)), (.8 * m, .6, -.8), curl=26) for k, m in S2]; return p
# ---- work and gestures
@clip(2.0)
def sweep(t, T):
    w = 2 * math.pi * t / T; q = math.sin(w); p = Pose((.03 * q, 0, -.05), rz(-14 + 12 * q) @ rx(7)); p.trunk(rx(7) @ rz(6 * q), rx(9) @ rz(8 * q), look=rx(24) @ rz(8 * q)); p.foot('_l', (.14, -.12), 0, 10); p.foot('_r', (-.14, .10), 4, -20); c = p.P['chest']; top_ = c + A(.11 + .03 * q, -.30, .04); low_ = c + A(-.12 + .17 * q, -.40, -.27); d = nrm(top_ - low_); p.hand('_l', top_, (.9, .3, -.6), D=grip('_l', A(-.8, -.6, 0) - d * (A(-.8, -.6, 0) @ d), d), curl=(56, 68, 40)); return p.hand('_r', low_, (-.9, .5, -.5), D=grip('_r', A(.6, -.8, 0) - d * (A(.6, -.8, 0) @ d), d), curl=(56, 68, 40))
@clip(2.8)
def dig(t, T):
    u = key(t, (0, 0), (.7, 1), (1.0, 1), (1.7, 2), (2.1, 2.2), (2.8, 3)); dn = key(t, (0, 0), (.6, 1), (1.0, 1), (1.6, .25), (2.8, 0)); th = key(t, (0, 0), (1.1, 0), (1.75, 1), (2.1, 1), (2.8, 0)); p = Pose((0, -.05 * dn, -.08 - .12 * dn), rz(-16 + 46 * th) @ rx(12 + 16 * dn)); p.trunk(rx(8 + 8 * dn) @ rz(8 * th), rx(8 + 8 * dn) @ rz(10 * th), look=rx(28) @ rz(14 * th)); p.foot('_l', (.15, -.22), 0, 8); p.foot('_r', (-.14, .16), 14, -24, pole=(-.3, -1, 0)); c = p.P['chest']; C = p.D['hips']; a = c + C @ A(-.13, -.20, -.10 - .05 * dn); b = c + C @ A(.12, -.60, -.34 - .20 * dn + .24 * th); d = nrm(b - a); p.hand('_r', a, C @ A(-1, .7, -.1), D=grip('_r', d * .15 + C @ A(.78, -.22, -.58), nrm(np.cross(d, C @ A(0, 0, 1)) * .2 - d * .9)), curl=(56, 68, 40)); return p.hand('_l', b, C @ A(.9, .2, -.7), D=grip('_l', C @ A(-.75, -.45, -.2 * dn), d), curl=(56, 68, 40))
@clip(1.1)
def hammer(t, T):
    q = key(t, (0, 0), (.45, 1), (.62, 0), (.72, .10), (1.1, 0)); p = Pose((0, 0, -.05), rz(-10 - 10 * q) @ rx(8)); p.trunk(rx(6), rx(9 - 6 * q) @ rz(-8 * q), look=rx(26)); p.foot('_l', (.14, -.16), 0, 6); p.foot('_r', (-.14, .10), 5, -22); c = p.P['chest']; h = c + A(-.10, -.40, -.20) * (1 - q) + c * 0 + A(0, 0, 0) + (c * 0 + c + A(-.25, -.19, .24)) * q - c * q; p.hand('_r', h, (-1, .5, -.4), D=grip('_r', nrm(A(.05, -1 + .3 * q, -.25 + 1.0 * q)), nrm(A(0, -.3 - .6 * (1 - q) * 0 + .5 * q, 1))), curl=(60, 72, 42)); return p.hand('_l', c + A(.06, -.42, -.24), (.8, .6, -.8), D=grip('_l', A(-.45, -.85, -.1), A(-.5, .2, .8)), curl=34)
@clip(2.4)
def wipe(t, T): # a counter, a bar, a windscreen low down
    w = 2 * math.pi * t / T; p = Pose((0, -.02, -.05), rx(12)); p.trunk(rx(8), rx(10) @ rz(5 * math.sin(w)), look=rx(28) @ rz(8 * math.sin(w))); feet(p); p.hand('_r', A(-.08 + .17 * math.sin(w), -.50 - .07 * math.cos(w), 1.02), (-.9, .5, -.2), D=grip('_r', A(.35, -1, -.05), A(1, .3, .1)), curl=8); return p.hand('_l', A(.26, -.36, 1.02), (.9, .7, .2), D=grip('_l', A(-.35, -1, -.05), A(-1, .3, .1)), curl=8)
@clip(6.)
def serve(t, T):
    """a tray at the shoulder"""
    return _idle(t, T, side=-1, look=8 * breathe(t, T), arms=lambda p, t, b: (p.hand('_l', p.P['upper_arm_l'] + A(.09, -.16, .06 + .003 * b), (.4, .3, -1), D=grip('_l', A(.62, .45, .45), A(.6, -.7, .1)), curl=10), hang(p, '_r', .06, .02, .2)))
@clip(6.)
def guard(t, T): # at ease, hands behind
    return _idle(t, T, bow=-1, look=key(t, (0, 0), (1.5, 26), (3, 20), (4.5, -26), (6, 0)), arms=lambda p, t, b: [p.hand(k, p.P['hips'] + A(.04 * m, .175, .06), (m, .55, -.1), D=grip(k, A(-.55 * m, .1, -.8), A(0, .9, .1)), curl=22) for k, m in S2])
@clip(1.8, False)
def point_(t, T): u = key(t, (0, 0), (.4, 1), (1.3, 1), (1.8, 0)); return _reach(t, T, u, lambda sh: sh + A(-.06, -.55, .02), grip('_r', A(-.05, -1, .03), A(.2, 0, 1)), fing=(62, 74, 44), index=-58, look=-6 * u)
def _reach(t, T, u, at, D1, fing=14, index=0, look=0., bow=2.):
    def arms(p, t, b):
        hang(p, '_l', 0, .01); sh = p.P['upper_arm_r']; a = sh + A(-.107, -.05, -.53); c = at(sh); m = (a + c) / 2 + A(-.05, -.16, -.10); q = a * (1 - u) ** 2 + 2 * m * u * (1 - u) + c * u ** 2; f = np.array(fing if np.ndim(fing) else (fing, fing * 1.1, fing * .7), 'f8'); p.hand('_r', q, (-.8, .5, -.9), D=_mixD(p.D['chest'], D1, u) if u > .02 else None, curl=tuple(f * u + np.array((18, 22, 12)) * (1 - u))); p.extra.update({'finger1_r': index * u, 'finger1_2_r': index * u, 'finger1_3_r': index * .6 * u})
    return _idle(t, T, arms=arms, look=look, bow=bow)
@clip(1.6, False)
def nod(t, T): q = math.sin(2 * math.pi * 2 * t / T) * sm(min(t, T - t) / .3); p = _idle(t, T); L = p.D['head'] @ rx(7 * q + 3 * abs(q)); C = p.D['chest']; p.set('neck', _half(C, L)); p.set('head', L); p.set('jaw', L); [p.set('eye' + k, L) for k in ('_l', '_r')]; return p
@clip(1.8, False)
def refuse(t, T): return _idle(t, T, look=20 * math.sin(2 * math.pi * 2.5 * t / T) * sm(min(t, T - t) / .35))
@clip(1.8, False)
def shrug(t, T):
    u = key(t, (0, 0), (.45, 1), (1.0, 1), (1.8, 0))
    def arms(p, t, b): [p.hand(k, (p.P['upper_arm' + k] + A(.107 * m, -.05, -.53)) * (1 - u) + (p.P['chest'] + A(.27 * m, -.27, .0)) * u, (.5 * m, .6, -1), D=_mixD(p.D['chest'], grip(k, A(.45 * m, -1, .1), A(.9 * m, .3, .15)), u) if u > .02 else None, curl=16) for k, m in S2]
    return _idle(t, T, arms=arms, look=8 * u)
# ---- fear: a gun in the room, a shot in the street, a face from the newspaper
def _shiver(t, T, n=11): return .0028 * math.sin(2 * math.pi * n * t / T * round(T)) * (.6 + .4 * math.sin(2 * math.pi * t / T))
def _back(p): p.foot('_l', (.125, -.05), 0, 12); return p.foot('_r', (-.12, .13), 7, -16, pole=(-.25, -1, 0))
def _low(t, T, b, s, w=1., p=None):
    """hands before the shoulders, palms out, elbows close, away from the gun"""
    p = p or Pose((-.01 + s, .055 * w, -.012 - .035 * w), rz(-5 * w) @ rx(-3 * w)); p.trunk(rx(3 * w), rx(5 * w + b), look=rx(6 * w) @ rz(7 * w)); _back(p) if w > .5 else feet(p); return p
@clip(4.)
def fear_low(t, T):
    b, s = 1.4 * breathe(t, T, 4), _shiver(t, T); p = _low(t, T, b, s); C = p.P['chest']
    for k, m in S2: p.hand(k, C + A(.205 * m + s, -.235 - .012 * m, .075 + .025 * m + .008 * b), (.65 * m, .5, -1), D=grip(k, A(-.05 * m, -.30, 1), A(-m, .15, .1)), curl=(16, 20, 12))
    return p
@clip(4.)
def fear_head(t, T): # hands behind the head, elbows wide, eyes on the floor
    b, s = 1.2 * breathe(t, T, 3), _shiver(t, T, 9); p = Pose((.012 + s, .02, -.014), rz(3) @ ry(1.2)); p.trunk(rx(3), rx(4 + b), look=rx(17) @ rz(-6 + 3 * breathe(t, T))); feet(p); H = p.P['head']; q = p.D['head']
    for k, m in S2: p.hand(k, H + q @ A(.095 * m, .100, .050), (1 * m, -.10, -.15), D=q @ grip(k, A(-.85 * m, .30, .30), A(-.15 * m, -.2, 1)), curl=24)
    return p
@clip(1.1, False)
def fear_start(t, T): # the start: shoulders up, half a step back, the hands fly up and stop half way
    j = key(t, (0, 0), (.13, 1), (.34, .55), (1.1, 0)); w = key(t, (0, 0), (.10, 0), (.62, 1), (1.1, 1)); st = key(t, (0, 0), (.14, 0), (.46, 1), (1.1, 1))
    p = Pose((-.01 * w, .055 * st, -.012 - .035 * w - .035 * j), rz(-5 * w) @ rx(-3 * w - 5 * j)); p.trunk(rx(3 * w + 6 * j), rx(5 * w + 8 * j), look=rx(6 * w - 4 * j) @ rz(7 * w)); p.foot('_l', (.115 + .01 * st, -.015 - .035 * st), 0, 8 + 4 * st); p.foot('_r', (-.115 - .005 * st, .010 + .12 * st), 7 * st + 16 * math.sin(math.pi * st), -8 - 8 * st, .035 * math.sin(math.pi * st), pole=(-.2, -1, 0)); C = p.P['chest']
    for k, m in S2:
        v = key(t, (0, 0), (.07 if m < 0 else .12, 0), (.40 if m < 0 else .52, 1.10), (.75, 1), (1.1, 1)); r = p.P['upper_arm' + k] + A(.107 * m, -.05, -.53); e = C + A(.205 * m, -.235 - .012 * m, .075 + .025 * m); mid = (r + e) / 2 + A(.05 * m, -.10, -.02); q = r * (1 - v) ** 2 + 2 * mid * v * (1 - v) + e * v ** 2; p.hand(k, q, (.65 * m, .5, -1), D=_mixD(p.D['chest'], grip(k, A(-.05 * m, -.30, 1), A(-m, .15, .1)), min(v, 1.)) if v > .02 else None, curl=20)
    return p
def _prone(b=0., s=0., face=1):
    """flat on the floor, hands on the back of the head, one cheek down"""
    p = Pose((s, -.10, -.815), rz(-4) @ rx(87)); p.trunk(rx(1), rx(-1 + b), look=rz(-8) @ rx(80) @ rz(46)); h = p.P['hips']; p.leg('_l', h + A(.12, .84, -h[2] + .085), rz(10) @ rx(146), pole=(.7, 0, -.7)); p.leg('_r', h + A(-.13, .82, -h[2] + .085), rz(-14) @ rx(146), pole=(-.7, 0, -.7)); H = p.P['head']
    for k, m in S2: p.hand(k, H + A(.075 * m + s, .015, .125 + .0008 * b), (1 * m, -.25, -.15), D=grip(k, A(-.9 * m, .25, -.15), A(0, -1, .2)), curl=26)
    return p
@clip(4.)
def fear_floor(t, T): return _prone(1.6 * breathe(t, T, 4), _shiver(t, T))
def _dip(): p = Pose((0, .02, -.20), rx(12)); p.trunk(rx(9), rx(12), look=rx(26)); p.foot('_l', (.12, -.02), 14, 8); p.foot('_r', (-.12, .06), 30, -8); [hang(p, k, .10, .10, .24, curl=22) for k, m in S2]; return p
@clip(1.7, False)
def fear_down(t, T): # to the knees, on the hands, flat
    def fours(): p = Pose((0, .06, -.40), rx(66)); p.trunk(rx(8), rx(6), look=rx(48)); [p.leg(k, A(.12 * m, .52, .085), rx(146), pole=(.1 * m, -1, -.3)) for k, m in S2]; [p.hand(k, A(.19 * m, p.P['chest'][1] - .16, .055), (.5 * m, .9, .1), D=grip(k, A(-.45 * m, -1, -.45), A(-m, .3, .1)), curl=30) for k, m in S2]; return p
    return chain(t, (0, _idle(0, 6)), (.24, _dip()), (.52, _knees()), (.98, fours()), (1.40, _prone()), (1.7, _prone()))
@clip(4.)
def fear_shock(t, T): # has seen it: a hand before the mouth, the other arm across the body
    b, s = 1.8 * breathe(t, T, 3), _shiver(t, T, 8); p = Pose((-.012 + s, .035, -.022), rz(4) @ rx(-3)); p.trunk(rx(4), rx(7 + b), look=rx(3 + 2 * breathe(t, T)) @ rz(-4)); _back(p); H = p.P['head']; q = p.D['head']; p.hand('_r', H + q @ A(-.055 + s, -.165, -.075), (-.7, .1, -1), D=q @ grip('_r', A(.80, -.02, .58), A(-.45, -.50, .65)), curl=(14, 18, 10)); C = p.P['chest']; return p.hand('_l', C + A(-.045, -.215, -.115 + .001 * b), (.9, .1, -.7), D=grip('_l', A(-1, -.08, .06), A(0, .15, 1)), curl=22)
@clip(6.)
def fear_hide(t, T): # knows the face and does not want it to show: eyes on the ground, one look, the collar needs a hand
    u = key(t, (0, 0), (1.2, 0), (1.6, 1), (3.7, 1), (4.5, 0), (6, 0)); lk = key(t, (0, -26), (1.6, -30), (2.2, -30), (2.5, 4), (2.9, 2), (3.25, -34), (6, -26)); dn = key(t, (0, 15), (2.2, 17), (2.5, 3), (2.9, 4), (3.3, 19), (6, 15)); w = u
    def arms(p, t, b): C = p.D['chest']; hang(p, '_l', .03, .0, .13); r = p.P['upper_arm_r'] + A(-.107, -.05, -.53); e = p.P['chest'] + C @ A(-.035, -.150 - .006 * math.sin(9 * t) * u, .125); mid = (r + e) / 2 + A(-.08, -.16, -.06); q = r * (1 - w) ** 2 + 2 * mid * w * (1 - w) + e * w ** 2; p.hand('_r', q, (-.7, .2, -1), D=_mixD(C, C @ grip('_r', A(.55, .15, .8), A(-.3, -.75, .5)), w) if w > .02 else None, curl=20 + 22 * w)
    p = _idle(t, T, side=-1, arms=arms, look=lk, bow=4); L = rz(lk) @ rx(dn); p.set('neck', _half(p.D['chest'], L)); p.set('head', L); p.set('jaw', L); [p.set('eye' + k, L) for k in ('_l', '_r')]; return p
# ---- out of the way of a car, thrown by one, and up again
def _fours(): p = Pose((0, .06, -.40), rx(66)); p.trunk(rx(8), rx(6), look=rx(48)); [p.leg(k, A(.12 * m, .52, .085), rx(146), pole=(.1 * m, -1, -.3)) for k, m in S2]; [p.hand(k, A(.19 * m, p.P['chest'][1] - .16, .055), (.5 * m, .9, .1), D=grip(k, A(-.45 * m, -1, -.45), A(-m, .3, .1)), curl=30) for k, m in S2]; return p
def _half_up(): p = Pose((0, .06, -.38), rx(44)); p.trunk(rx(10), rx(8), look=rx(34)); p.foot('_l', (.17, -.16), 10, 8, pole=(.3, -1, .4)); p.leg('_r', A(-.13, .42, .10), rx(132), pole=(-.1, -1, -.3)); [p.hand(k, A(.30 * m, p.P['chest'][1] - .20, .30), (.9 * m, .4, .1), curl=24) for k, m in S2]; return p
def _one_knee(): p = Pose((0, .02, -.36), rx(20)); p.trunk(rx(14), rx(12), look=rx(20)); p.foot('_l', (.13, -.30), 0, 6, pole=(.15, -1, .5)); p.leg('_r', A(-.12, .34, .10), rx(128), pole=(-.1, -1, -.3)); hang(p, '_r', .17, .02, .2); return p.hand('_l', p.P['lower_leg_l'] + A(.02, .02, .10), (1, .6, 0), D=grip('_l', A(0, -.9, -.4), A(-1, 0, .1)), curl=24)
@clip(1.1, False)
def dive_aside(t, T): # two steps' worth of push, flat through the air, on hands and chest. The game moves them on meanwhile
    def push(): p = Pose((0, -.04, -.24), rx(34)); p.trunk(rx(12), rx(10), look=rx(4)); p.foot('_l', (.12, -.12), 8, 6, pole=(.1, -1, .3)); p.foot('_r', (-.12, .30), 38, -6, pole=(-.1, -1, .2)); [p.hand(k, p.P['chest'] + A(.20 * m, -.40, .02), (.8 * m, .4, -.9), curl=14) for k, m in S2]; return p
    def air(): p = Pose((0, -.05, -.20), rx(74)); p.trunk(rx(-2), rx(-6), look=rx(40)); h = p.P['hips']; p.leg('_l', h + A(.12, .74, .02), rx(120), pole=(.2, -.6, -1)); p.leg('_r', h + A(-.12, .80, .14), rx(128), pole=(-.2, -.6, -1)); [p.hand(k, p.P['upper_arm' + k] + A(.07 * m, -.46, -.12), (.7 * m, .3, -.6), curl=10) for k, m in S2]; return p
    return chain(t, (0, _idle(0, 6, 10)), (.20, push()), (.44, air()), (.72, _corpse(_lie(-1), -1), 1.3), (1.1, _corpse(_lie(-1), -1)))
@clip(2.0, False)
def get_up_front(t, T): return chain(t, (0, _corpse(_lie(-1), -1)), (.25, _corpse(_lie(-1, b=-6), -1)), (.80, _fours()), (1.08, _half_up()), (1.36, _one_knee()), (1.90, _idle(0, 6, 4)), (2.0, _idle(0, 6)))
@clip(2.2, False)
def get_up_back(t, T): return chain(t, (0, _corpse(_lie(1), 1)), (.25, _corpse(_lie(1, b=6), 1)), (.85, _seat()), (1.45, _one_knee()), (2.10, _idle(0, 6, 4)), (2.2, _idle(0, 6)))
# ---- up from a chair. The game moves the body 55 cm ahead meanwhile (BCBrainComponent.cpp, RiseShare); the feet stay where they are on the floor
def _rise(t, end, hands, low=0.):
    """end: seconds until they stand; low: 1 = ends in the pose of cower before the chair"""
    f = lambda x: float(np.clip(x, 0, 1)); go = .55 * sm(f((t - .30) / .75)); up = sm(f((t - .28) / (end - .28))); ln = key(t, (0, 0), (.42, 1), (end, 0), (9, 0)); sit = SEAT + .085 - body().o['hips'][2]
    z = sit + (-.012 - .50 * low - sit) * up - (.02 * math.sin(math.pi * up) if low else 0); p = Pose((0, .10 * low * up, z), rx(-8 + 8 * up + 30 * ln + 26 * low * up)); p.trunk(rx(6 * (1 - up) + 9 * ln + 24 * low * up), rx(4 + 9 * ln + 20 * low * up), look=rx(3 + 8 * ln + 38 * low * up))
    for k, m in S2: a = A(.13 * m + (.115 * m - .13 * m) * up, -.49 + .03 * m + go, 0) if not low else A(.13 * m, (-.49 + .03 * m + go) * (1 - up) + (-.10 if m > 0 else .04) * up, 0); p.foot(k, (a[0], a[1]), (24 if m > 0 else 40) * low * up + 6 * ln, 9 * m + 5 * m * low * up, pole=(.2 * m, -1 if up > .3 else -.3 - 2 * up, 1 - up + .3 * low))
    hands(p, up); return p
def _knee_hands(p, w=0., curl=20): return [(p.P['lower_leg' + k] * .42 + p.P['upper_leg' + k] * .58 + A(0, 0, .142)) for k, m in S2]
@clip(1.3, False)
def sit_down(t, T): # onto a bench: they stand before it, the feet stay where they are, the hips go back and down. Played backwards they get up. Begins 44 cm before the place on which `sit` sits
    v = sm(np.clip((t - .08) / 1.1, 0, 1)); ln = math.sin(math.pi * np.clip((t - .08) / 1.05, 0, 1)); sit_ = SEAT + .085 - body().o['hips'][2]; p = Pose((0, -.44 * (1 - v ** .8), -.012 + (sit_ + .012) * v ** 1.35), rx(-8 * v + 24 * ln)); p.trunk(rx(6 * v + 8 * ln), rx(4 * v + 10 * ln + 2 * (1 - v)), look=rx(3 + 12 * ln) @ rz(-8 * ln))
    for k, m in S2: p.foot(k, (.115 * m + .015 * m * v, -.49 + .03 * m + .02 * (1 - v) * m), 0, 9 * m, pole=(.2 * m, -1, .2 + v))
    for (k, m), kn in zip(S2, _knee_hands(p)): r = p.P['upper_arm' + k] + A(.107 * m, -.05, -.53); w = sm(np.clip((v - .25) / .6, 0, 1)); p.hand(k, r * (1 - w) + kn * w + A(.05 * m, -.05, 0) * math.sin(math.pi * w), (m, .6, -.2), D=_mixD(p.D['chest'], grip(k, A(-.25 * m, -1, -.06), A(-m, 0, .25)), w), curl=16)
    return p
for n in (1, 2, 3, 4): CLIPS['sit_down_%d' % n] = dict(fn=(lambda at: lambda t, T: sit_down(at, 1.3))((n - .5) / 4 * 1.3), sec=.5, loop=True, speed=0, cycles=1, root=False) # four pictures of it that stand still, for the crowd, which cannot play a clip once
@clip(1.35, False)
def sit_up(t, T): # no hurry: hands push on the thighs, and hang
    def hands(p, u):
        for (k, m), kn in zip(S2, _knee_hands(p)): w = sm(np.clip((u - .35) / .5, 0, 1)); r = p.P['upper_arm' + k] + A(.107 * m, -.05, -.53); q = kn * (1 - w) + r * w + A(.05 * m, -.05, 0) * math.sin(math.pi * w); p.hand(k, q, (m, .6, -.2), D=_mixD(grip(k, A(-.25 * m, -1, -.12), A(-m, 0, .25)), p.D['chest'], w), curl=20)
    return _rise(t, 1.25, hands)
def _to_front(p, k, m, kn, v):
    C = p.P['chest']; e = C + A(.205 * m, -.235 - .012 * m, .075 + .025 * m); q = kn * (1 - v) ** 2 + 2 * ((kn + e) / 2 + A(.06 * m, -.08, 0)) * v * (1 - v) + e * v ** 2; p.hand(k, q, (.7 * m, .5, -1), D=_mixD(grip(k, A(-.25 * m, -1, -.12), A(-m, 0, .25)), grip(k, A(-.05 * m, -.30, 1), A(-m, .15, .1)), v), curl=18)
@clip(1.35, False)
def sit_rise(t, T): # somebody has a gun: the hands are up before the knees are straight
    return _rise(t, 1.10, lambda p, u: [_to_front(p, k, m, kn, sm(np.clip((t - (.10 if m < 0 else .18)) / .55, 0, 1))) for (k, m), kn in zip(S2, _knee_hands(p))])
@clip(1.35, False)
def sit_drop(t, T): # off the chair and down before it
    def hands(p, u):
        H = p.P['head']
        for (k, m), kn in zip(S2, _knee_hands(p)): v = sm(np.clip((t - .12) / .7, 0, 1)); e = H + A(.085 * m, -.05, .115); p.hand(k, kn * (1 - v) + e * v + A(.10 * m, -.10, 0) * math.sin(math.pi * v), (.75 * m, -.9 * v + .6 * (1 - v), -.4), D=_mixD(grip(k, A(-.25 * m, -1, -.12), A(-m, 0, .25)), grip(k, A(-.45 * m, .75, .35), A(-.2 * m, .5, .8)), v), curl=26)
    return _rise(t, 1.20, hands, 1.)
@clip(4.)
def sit_fear(t, T): # stays: back into the chair, feet drawn in, hands before the shoulders
    b, s = 1.4 * breathe(t, T, 4), _shiver(t, T); p = Pose((s, .035, SEAT + .085 - body().o['hips'][2]), rx(-13)); p.trunk(rx(2), rx(8 + b), look=rx(6) @ rz(5 * breathe(t, T))); [p.foot(k, (.10 * m, -.36 + .04 * m), 12 if m < 0 else 5, 5 * m, pole=(.12 * m, -.4, 1)) for k, m in S2]; C = p.P['chest']
    for k, m in S2: p.hand(k, C + A(.225 * m + s, -.225, .10 + .03 * m + .008 * b), (.75 * m, .5, -1), D=grip(k, A(-.05 * m, -.25, 1), A(-m, .15, .1)), curl=(14, 18, 10))
    return p
# ---- behind a counter 93 cm high. Its rear edge is 40 to 50 cm before the middle of the body: they lean over to reach the top
TOP = .97
def _flat(p, k, m, at, curl=8): return p.hand(k, at, (.8 * m, .8, -.2), D=grip(k, A(-.18 * m, -1, -.12), A(-m, .1, .05)), curl=curl)
def _over(s=0., b=0., more=0., tip=0., y=-.03): p = Pose((-.045 * tip + s, y, -.028 - .03 * tip), rx(12 + 5 * more) @ ry(3.5 * tip)); p.trunk(rx(9 + 5 * more) @ ry(5 * tip), rx(9 + b + 4 * more) @ ry(6 * tip), look=rx(4)); p.foot('_l', (.12, -.05), 0, 9); p.foot('_r', (-.12, .07), 6, -10); return p
def _face(p, L): p.set('neck', _half(p.D['chest'], L)); p.set('head', L); p.set('jaw', L); [p.set('eye' + k, L) for k in ('_l', '_r')]; return p
@clip(4.)
def fear_counter(t, T): # hands where everybody can see them
    b, s = 1.3 * breathe(t, T, 4), _shiver(t, T); p = _face(_over(s, b), rx(4) @ rz(6 * breathe(t, T))); [_flat(p, k, m, A(.25 * m + s, -.565 - .015 * m, TOP)) for k, m in S2]; return p
@clip(3.2, False)
def counter_alarm(t, T): # slowly, and the eyes stay on the gun: whoever watches the hands sees it
    b, s = 1.2 * breathe(t, T, 3), _shiver(t, T); q = key(t, (0, 0), (1.3, .25), (2.7, 1), (3.2, 1)); p = _face(_over(s, b, .3 * q, q), rx(3 + 13 * key(t, (0, 0), (1.45, 0), (1.65, 1), (1.95, 1), (2.15, 0), (3.2, 0))) @ rz(5)); _flat(p, '_l', 1, A(.25 + s, -.565, TOP)); w = key(t, (0, 0), (1.5, 0), (2.4, 1), (3.2, 1))
    return p.hand('_r', key(t, (0, A(-.25, -.55, TOP)), (.45, A(-.25, -.55, TOP)), (1.35, A(-.315, -.455, TOP)), (1.95, A(-.335, -.345, .90)), (2.45, A(-.32, -.36, .77)), (3.0, A(-.29, -.455, .735)), (3.2, A(-.29, -.465, .745))) + A(s, 0, 0), (-1, .7, .1), D=_mixD(grip('_r', A(.18, -1, -.12), A(1, .1, .05)), grip('_r', A(.25, -.85, -.55), A(1, .2, 0)), w), curl=8 + 14 * w)
@clip(1.6, False)
def counter_drawer(t, T): # looks up at the gun and pulls it out toward the belly
    q = key(t, (0, 0), (.45, 0), (1.15, 1), (1.6, 1)); r = key(t, (0, 0), (.42, 1), (1.6, 1)); p = _face(_over(0, 0, .2, 0, -.03 + .06 * q), rx(14 + 10 * q)); _flat(p, '_l', 1, A(.25, -.55, TOP)); a = A(-.24, -.55, TOP); e = A(-.05, -.405 + .17 * q, .80); return p.hand('_r', a * (1 - r) + e * r + A(-.08, .10, 0) * math.sin(math.pi * r), (-.8, .8, -.1), D=_mixD(grip('_r', A(.18, -1, -.12), A(1, .1, .05)), grip('_r', A(.1, -1, -.35), A(1, 0, .1)), r), curl=(8 + 50 * r, 10 + 60 * r, 6 + 34 * r))
@clip(2.4)
def counter_notes(t, T): # out of the drawer, onto the counter, again
    u = .5 - .5 * math.cos(2 * math.pi * t / T); s = _shiver(t, T); p = _face(_over(0, 0, .3 * u, 0, .02), rx(24 - 14 * key(t, (0, 0), (1.0, 0), (1.25, 1), (1.6, 1), (1.85, 0), (2.4, 0)))); _flat(p, '_l', 1, A(.16, -.54, TOP + .012)); return p.hand('_r', A(-.06 + .08 * u + s, -.30 - .25 * u, .835 + .15 * u + .06 * math.sin(math.pi * u)), (-.8, .8, -.2), D=grip('_r', A(.25, -1, -.5 + .4 * u), A(.9, .1, .3)), curl=(34, 40, 30))
@clip(1.8, False)
def counter_bag(t, T): # pushes it across and lets go of it
    q = key(t, (0, 0), (.25, 0), (1.05, 1), (1.25, 1), (1.8, .35)); o = key(t, (0, 0), (1.05, 0), (1.35, 1), (1.8, 1)); p = _face(_over(0, 0, .2 + 1.3 * q, 0, -.03 - .04 * q), rx(4 - 2 * q))
    for k, m in S2: p.hand(k, A((.155 + .10 * o) * m, -.50 - .20 * q, 1.06 - .10 * o), (.9 * m, .7, -.2), D=_mixD(grip(k, A(-.25 * m, -1, 0), A(0, -.1, 1)), grip(k, A(-.18 * m, -1, -.12), A(-m, .1, .05)), o), curl=16)
    return p
# ---- horses: the bench of a farm wagon with the reins, the bridle, the neck, the rail
def _bench(t, T, pull=0., flick=0., look=0., rest=False):
    """on a high bench, feet apart on the footboard; the hips where they are when standing, as in all clips for seats. pull 0..1: reins to the belly, back straight. flick: hands up, and down with a snap"""
    b = breathe(t, T, 1); p = Pose((0, 0, 0), rx(-6 - 12 * pull)); p.trunk(rx(7 - 6 * pull), rx(9 + b - 5 * pull), look=rz(look) @ rx(4 + 3 * pull)); h = p.P['hips']; [p.leg(k, h + A(.17 * m, -.40 - .05 * pull, -.46), rz(9 * m) @ rx(-6 * pull), pole=(.25 * m, -.3, 1)) for k, m in S2]
    if rest: return _laps(p)
    for k, m in S2: p.hand(k, h + A((.105 - .02 * pull) * m, -.40 + .19 * pull - .06 * flick, .20 + .06 * pull + .15 * flick + .006 * b * m), (.8 * m, .55, -.7), D=grip(k, A(-.28 * m, -1, .10 + .25 * pull + .45 * flick), A(-.15 * m, .15 + .1 * pull, 1)), curl=(60, 74, 44))
    return p
@clip(6.)
def wagon_drive(t, T): return _bench(t, T, .05 + .05 * math.sin(2 * math.pi * t / T), look=key(t, (0, 0), (1.6, 3), (2.3, 26), (3.1, 24), (3.8, -4), (4.6, -14), (6, 0)))
@clip(6.)
def wagon_sit(t, T): return _bench(t, T, look=key(t, (0, 0), (1.2, -20), (2.6, -28), (3.6, 6), (5, 12), (6, 0)), rest=True)
@clip(1.0, False)
def wagon_go(t, T): return _bench(t, 6., .05, key(t, (0, 0), (.24, 1), (.36, -.45), (.52, .55), (.64, -.35), (1.0, 0)))
@clip(3.)
def wagon_stop(t, T): return _bench(t, T, .92 + .08 * math.sin(2 * math.pi * t / T))
def _climb_down(t, s): # from the bench, the wagon behind: over the wheel's hub to the ground. s 1: out of the left side, the horses are on the right hand
    A_, B_ = ('_l', '_r') if s > 0 else ('_r', '_l') # the outer foot goes first
    def sit():
        p = Pose((0, 1.25, 1.79 - body().o['hips'][2]), rz(-86 * s) @ rx(-4)); p.trunk(rz(-80 * s) @ rx(5) @ rz(80 * s), rz(-80 * s) @ rx(6) @ rz(80 * s), look=rz(-40 * s) @ rx(8)); h = p.P['hips']; R = rz(-86 * s)
        for k, m in S2: p.leg(k, h + R @ A(.14 * m, -.42, -.38), R, pole=R @ A(.2 * m, -.4, 1)); p.hand(k, h + R @ A(.22 * m, -.38, .22), R @ A(.6 * m, .6, -.6), curl=40)
        return p
    def edge():
        p = Pose((0, .86, 1.60 - body().o['hips'][2]), rz(-14 * s) @ rx(26)); p.trunk(rx(16), rx(14), look=rx(34)); h = p.P['hips']; m = 1 if s > 0 else -1
        p.leg(A_, A(.10 * m, .55, 1.02), rx(14), pole=(.3 * m, -1, .5)); p.leg(B_, A(-.13 * m, .92, 1.10), rx(24), pole=(-.3 * m, -1, .4)); p.hand(B_, A(-.24 * m, 1.08, 1.58), (-.6 * m, .8, .2), curl=44); return p.hand(A_, h + A(.26 * m, -.22, .10), (.8 * m, .6, -.4), curl=20)
    def hub():
        p = Pose((0, .47, 1.24 - body().o['hips'][2]), rx(20)); p.trunk(rx(12), rx(12), look=rx(30)); h = p.P['hips']; m = 1 if s > 0 else -1
        p.leg(A_, A(.11 * m, .12, .46), rx(26), pole=(.2 * m, -1, .3)); p.leg(B_, A(-.12 * m, .42, .66), rx(22), pole=(-.3 * m, -1, .4)); p.hand(B_, A(-.28 * m, .86, 1.44), (-.7 * m, .7, .1), curl=40); return p.hand(A_, h + A(.32 * m, -.16, .12), (.8 * m, .6, -.4), curl=18)
    def land(q=1.):
        p = Pose((0, .10 * q, -.012 - .19 * q), rx(17 * q)); p.trunk(rx(12 * q), rx(2 + 8 * q), look=rx(2 + 12 * q)); p.foot('_l', (.115, -.015 - .045 * q), 6 * q, 9, pole=(.25, -1, .1)); p.foot('_r', (-.115, .01), 10 * q, -9, pole=(-.25, -1, .1)); [hang(p, k, .14 * q, .01 + .12 * q, .12 + .18 * q, curl=26) for k, m in S2]; return p
    return land(1 - sm((t - .96) / .40)) if t > .96 else chain(t, (0, sit()), (.36, edge()), (.70, hub()), (.96, land(), 1.4))
@clip(1.4, False)
def climb_down_l(t, T): return _climb_down(t, 1)
@clip(1.4, False)
def climb_down_r(t, T): return _climb_down(t, -1)
@clip(6.)
def hold_horse(t, T): # at its head, on its left side: the right hand on the bridle, which now and then goes up
    n = key(t, (0, 0), (2.2, 0), (2.5, 1), (3.0, .2), (3.3, .7), (4.0, 0), (6, 0))
    def arms(p, t, b): hang(p, '_l', .01, .01); p.hand('_r', A(-.37, -.27 - .02 * n, 1.24 + .07 * n), (-.7, .7, -.7), D=grip('_r', A(-.55, -.8, .15), A(.2, -.1, 1)), curl=(62, 76, 44))
    return _idle(t, T, side=1, arms=arms, look=key(t, (0, -8), (1.5, 12), (2.4, -48), (4.0, -44), (5, -6), (6, -8)))
@clip(4.)
def pet_horse(t, T): # facing its neck: long strokes, along the hair and back through the air
    u = (t / T * 2) % 1; on = sm(u / .62) if u < .62 else 1 - sm((u - .62) / .38); off = math.sin(math.pi * (u - .62) / .38) if u > .62 else 0.
    def arms(p, t, b): p.hand('_r', A(.08 - .36 * on, -.47 + .07 * off, 1.36 - .10 * on), (-.8, .5, -.8), D=grip('_r', A(.35, -.62, .72), A(.75, -.1, .6)), curl=8); p.hand('_l', A(.25, -.43, 1.16), (.8, .5, -.8), D=grip('_l', A(-.2, -.8, .6), A(-.9, 0, .4)), curl=16)
    return _idle(t, T, side=-1, arms=arms, look=-7 + 5 * on, bow=5)
@clip(5.)
def hitch_horse(t, T): # the rope twice round the rail and through
    w = 2 * math.pi * t / T; c, q = math.cos(2 * w), math.sin(2 * w); p = Pose((0, -.02, -.035), rx(8)); p.trunk(rx(7), rx(10), look=rx(30)); feet(p); p.hand('_r', A(-.09, -.47 - .055 * c, 1.03 + .07 * q), (-.8, .6, -.7), D=grip('_r', A(.35, -1, -.15 + .25 * q), A(.5, .1, .85)), curl=(46, 56, 34)); return p.hand('_l', A(.11 + .015 * c, -.45, 1.00), (.8, .6, -.7), D=grip('_l', A(-.45, -1, -.1), A(-.4, .1, .9)), curl=(54, 66, 40))
# ---- the hands of somebody who speaks: they come up on the word that counts and go down again; the game chooses by mood, see faces.json
def _say(t, T, u, sides, at, point, up, curl, bow=2., look=0., nod=0., pole=.6):
    """u: 0 hanging, 1 there. sides: how far each hand goes, 0 to 1"""
    def arms(p, t, b):
        for k, m in S2:
            w = u * sides[0 if m > 0 else 1]; sh = p.P['upper_arm' + k]; a = sh + A(.107 * m, -.05, -.53); C = p.D['chest']; c = p.P['chest'] + C @ (A(at) * A(m, 1, 1)); mid = (a + c) / 2 + A(.06 * m, -.07, -.05); q = a * (1 - w) ** 2 + 2 * mid * w * (1 - w) + c * w ** 2
            f = np.array(curl, 'f8'); p.hand(k, q, (pole * m, .8, -.9), D=_mixD(C, C @ grip(k, A(point) * A(m, 1, 1), A(up) * A(m, 1, 1)), w) if w > .02 else None, curl=tuple(f * w + np.array((18, 22, 12)) * (1 - w)))
    return _idle(t, T, arms=arms, look=look, bow=bow + nod)
_up = lambda t, T, rise=.38, fall=.55: key(t, (0, 0), (rise, 1), (T - fall, 1), (T, 0))
@clip(1.7, False)
def say_open(t, T): u = _up(t, T); g = key(t, (0, 0), (.38, 0), (.55, 1), (.9, .4), (1.7, 0)); return _say(t, T, u, (0, 1), (.20 + .03 * g, -.31 - .05 * g, -.13 - .04 * g), (.25, -1, .02), (.75, .1, .65), (14, 20, 10), nod=2.5 * g, look=-3 * g)
@clip(1.9, False)
def say_left(t, T): u = _up(t, T, .45, .6); g = key(t, (0, 0), (.45, 0), (.66, 1), (1.1, .3), (1.9, 0)); return _say(t, T, u, (1, .12), (.23 + .04 * g, -.28 - .04 * g, -.16 + .02 * g), (.35, -1, .1), (.8, .15, .5), (18, 26, 12), nod=2 * g, look=4 * g)
@clip(2.0, False)
def say_both(t, T): u = _up(t, T, .42, .62); g = key(t, (0, 0), (.42, 0), (.6, 1), (.85, .2), (1.05, .8), (2.0, 0)); return _say(t, T, u, (.92, 1), (.19 + .05 * g, -.30 - .05 * g, -.12 - .03 * g), (.2, -1, .05), (.85, .1, .5), (12, 18, 9), nod=3 * g)
@clip(1.6, False)
def say_down(t, T): u = _up(t, T, .34, .5); g = key(t, (0, 0), (.34, 0), (.48, 1), (.68, .1), (.84, 1), (1.6, 0)); return _say(t, T, u, (0, 1), (.13, -.36, .02 - .13 * g), (.05, -1, .02), (-1, .1, .12), (10, 14, 8), nod=4 * g)
@clip(2.4, False)
def say_near(t, T): # leans in, for what the others need not hear
    q = key(t, (0, 0), (.6, 1), (1.7, 1), (2.4, 0)); p = Pose((.01, -.03 * q, -.012), rx(3 + 3 * q)); p.trunk(rx(2 + 6 * q), rx(3 + 7 * q), look=rx(2 + 3 * q) @ rz(5 * q)); feet(p); hang(p, '_l', .02 + .03 * q, .01, .14); return hang(p, '_r', .03 + .07 * q, .02, .16 + .12 * q)
@clip(3.0, False)
def say_away(t, T): # the shoulders and then the head turn aside, and come back later
    q, h = key(t, (0, 0), (.8, 1), (2.1, 1), (3.0, 0)), key(t, (0, 0), (.55, 1), (2.0, 1), (2.7, 0)); p = Pose((.02, .004, -.014), rz(4 * q)); p.trunk(rx(2 + 2 * q) @ rz(9 * q), rx(3 + 3 * q) @ rz(12 * q), look=rx(2 + 11 * h) @ rz(48 * h)); feet(p); [hang(p, k, -.02 * q * m, .01, .12 + .06 * q) for k, m in S2]; return p
@clip(2.4)
def laugh(t, T): q = abs(math.sin(2 * math.pi * 3 * t / T)); p = Pose((0, .01, -.03 - .008 * q), rx(-3)); p.trunk(rx(-3 + 3 * q), rx(-4 + 5 * q), look=rx(-13 + 7 * q) @ rz(5 * breathe(t, T))); feet(p); hang(p, '_l', .02, .03, .2); return p.hand('_r', p.P['spine'] + A(-.03, -.17, .05), (-1, .6, -.2), D=grip('_r', A(1, -.25, -.05), A(0, .2, 1)), curl=18)
@clip(1.0)
def clap(t, T): q = abs(math.sin(2 * math.pi * t / T)); return _idle(t, T, side=1, arms=lambda p, t, b: [p.hand(k, p.P['chest'] + A((.045 + .085 * q) * m, -.30, .06), (.7 * m, .6, -.9), D=grip(k, A(-.35 * m, -.75, .75), A(-.1 * m, .5, .7)), curl=8) for k, m in S2])
@clip(6.)
def pray(t, T): p = _idle(t, T, bow=6, arms=lambda p, t, b: [p.hand(k, p.P['chest'] + A(.035 * m, -.25, .02), (.8 * m, .5, -.9), D=grip(k, A(-.18 * m, -.45, 1), A(-.1 * m, .9, .4)), curl=6) for k, m in S2]); L = rx(32); p.set('neck', _half(p.D['chest'], L)); p.set('head', L); p.set('jaw', L); [p.set('eye' + k, L) for k in ('_l', '_r')]; return p
@clip(6.)
def read(t, T): p = _idle(t, T, arms=lambda p, t, b: [p.hand(k, p.P['chest'] + A(.13 * m, -.33, .06 + .002 * b), (.7 * m, .6, -.9), D=grip(k, A(-.25 * m, -.7, .65), A(-.5 * m, .4, .8)), curl=26) for k, m in S2]); L = rx(22) @ rz(7 * math.sin(2 * math.pi * 3 * t / T)); p.set('neck', _half(p.D['chest'], L)); p.set('head', L); p.set('jaw', L); [p.set('eye' + k, L) for k in ('_l', '_r')]; return p
@clip(5.)
def eat(t, T):
    u = .5 - .5 * math.cos(2 * math.pi * 2 * t / T); p = _sit(t, T, bow=11, nod=10); m = p.P['head'] + p.D['head'] @ A(-.02, -.135, -.03); low_ = p.P['chest'] + A(-.08, -.36, -.17); p.hand('_l', p.P['chest'] + A(.15, -.34, -.20), (.8, .6, -.3), D=grip('_l', A(-.7, -.7, 0), A(-.2, 0, 1)), curl=28); return p.hand('_r', low_ + (m + A(-.02, -.10, -.02) - low_) * u, (-1, .3, -.6), D=_mixD(grip('_r', A(.5, -1, -.2), A(-.2, 0, 1)), grip('_r', A(.35, .35, .5), A(.4, -.6, .5)), u), curl=(44, 52, 30))
@clip(5.)
def kneel(t, T): b = breathe(t, T, 2); p = Pose((0, .05, -.47), rx(8)); p.trunk(rx(5), rx(6 + b), look=rx(18)); p.leg('_r', A(-.12, .36, .205), rx(62), pole=(-.1, -1, -.5)); p.foot('_l', (.14, -.24), 0, 8, pole=(.2, -1, .3)); p.hand('_l', p.P['lower_leg_l'] + A(0, .02, .07), (1, .4, -.2), D=grip('_l', A(-.3, -.9, -.2), A(-1, 0, .3)), curl=22); return hang(p, '_r', .05, .03, .2)
@clip(4.)
def sit_smoke(t, T): p = _laps(_sit(t, T, look_=-8)); u = key(t, (0, 0), (1.0, 1), (1.9, 1), (2.8, 0), (4, 0)); r0 = p.P['hand_r'].copy(); m = p.P['head'] + p.D['head'] @ A(-.045, -.165, -.045); return p.hand('_r', r0 + (m - r0) * u + A(-.05, -.05, 0) * math.sin(math.pi * u), (-.8, .4, -1), D=_mixD(p.D['hand_r'], grip('_r', A(.55, .55, .75), A(.6, -.5, .1)), u), curl=(14, 28, 20))
# ---- more ways to fight
@clip(.75, False)
def melee_3(t, T): r = key(t, (0, 0), (.18, 0), (.36, 1), (.46, 1), (.75, 0)); d = key(t, (0, 0), (.18, 1), (.36, 0), (.75, 0)); p = _box(t, T, dip=1.3 * d, r=.25 * r); c = p.P['chest']; at = p.P['hand_r'] * (1 - r) + (c + A(.02, -.40, .30)) * r - A(0, 0, .16) * d; return p.hand('_r', at, (-.6, .5, -1), D=_mixD(p.D['hand_r'], grip('_r', A(.1, -.4, 1), A(1, .2, 0)), max(r, .6 * d)), curl=78)
@clip(.85, False)
def kick(t, T): w = key(t, (0, 0), (.20, 1), (.38, 0), (.85, 0)); q = key(t, (0, 0), (.20, 0), (.38, 1), (.48, 1), (.85, 0)); p = Pose((.04 * (w + q), -.03 * q, -.05), rz(-12 + 22 * q) @ rx(-10 * q)); p.trunk(rx(4), rx(6 + 8 * q), look=rx(6)); p.foot('_l', (.09, -.05), 0, 14); a = p.P['hips']; st = A(-.13, .20, .10); at = st * (1 - max(w, q)) + (a + A(-.09, -.10, -.42)) * w * (1 - q) + (a + A(-.03, -.74, -.12)) * q; at = st + (at - st) if max(w, q) < 1 else at; p.leg('_r', at, rx(18 * (1 - q) - 24 * q), pole=(-.2, -1, .5)); return _guard(p)
@clip(.6, False)
def parry(t, T): q = key(t, (0, 0), (.14, 1), (.30, 1), (.6, 0)); p = _box(t, T, back=.4 * q); c = p.P['chest']; return p.hand('_l', p.P['hand_l'] * (1 - q) + (c + A(.02, -.36, .30)) * q, (.8, .1, -1), curl=60)
@clip(.8, False)
def shove(t, T): q = key(t, (0, 0), (.18, -.25), (.36, 1), (.48, 1), (.8, 0)); p = Pose((0, -.10 * max(q, 0), -.07), rx(6 + 8 * q)); p.trunk(rx(4 + 4 * q), rx(4 + 5 * q), look=rx(4)); p.foot('_l', (.12, -.18), 0, 4); p.foot('_r', (-.13, .16), 20, -20); c = p.P['chest']; [p.hand(k, c + A(.12 * m, -.30 - .28 * q, .12), (.7 * m, .5, -.8), D=grip(k, A(-.05 * m, -.45, 1), A(-m, 0, 0)), curl=8) for k, m in S2]; return p
@clip(3.)
def grapple(t, T): b = breathe(t, T, 3); p = Pose((.01 * b, -.02, -.09), rx(9 + b)); p.trunk(rx(6), rx(7 + b), look=rx(8)); p.foot('_l', (.14, -.20), 0, 6); p.foot('_r', (-.14, .17), 18, -22, pole=(-.3, -1, 0)); c = p.P['chest']; p.hand('_l', c + A(.10, -.42 + .01 * b, .16), (.8, .3, -.8), D=grip('_l', A(-.45, -.9, .1), A(-.3, 0, 1)), curl=56); return p.hand('_r', c + A(-.13, -.40, .10 + .01 * b), (-.8, .3, -.8), D=grip('_r', A(.45, -.9, .1), A(.3, 0, 1)), curl=56)
@clip(3.)
def choke(t, T): b = breathe(t, T, 5); p = Pose((0, .03, -.07), rx(-4 + b)); p.trunk(rx(-2), rx(3 + b), look=rx(6) @ rz(12)); p.foot('_l', (.14, -.14), 0, 6); p.foot('_r', (-.14, .17), 6, -24); c = p.P['chest']; p.hand('_r', c + A(.13, -.24, .24), (-.75, -.65, -.1), D=grip('_r', A(1, .15, .1), A(0, -.25, 1)), curl=36); return p.hand('_l', c + A(.03, -.27, .29), (.9, .2, -.7), D=grip('_l', A(-.8, -.1, .55), A(0, .4, .8)), curl=52)
@clip(2.)
def held(t, T): b = breathe(t, T, 4); p = Pose((.012 * b, .04, -.05), rx(-5)); p.trunk(rx(-4), rx(-5 + 2 * b) @ rz(4 * b), look=rx(-10) @ rz(-10 + 5 * b)); p.foot('_l', (.13, -.06), 0, 10); p.foot('_r', (-.12, .06), 14, -10); [p.hand(k, p.P['head'] + A((.035 if m > 0 else .06) * m, -.13, -.13), (.9 * m, -.1, -.9), D=grip(k, A(-.7 * m, .3, .55), A(0, .5, .8)), curl=54) for k, m in S2]; return p
@clip(1.8, False)
def takedown(t, T): q = key(t, (0, 0), (.35, 1), (1.2, 1), (1.8, 0)); d = key(t, (0, 0), (.55, 0), (1.0, 1), (1.3, 1), (1.8, 0)); a = choke(0, 3.); p = Pose((0, .03 - .05 * d, -.07 - .20 * d), rz(10 * d) @ rx(14 * d)); p.trunk(rx(8 * d), rx(3 + 10 * d) @ rz(12 * d), look=rx(6 + 20 * d)); p.foot('_l', (.14, -.14), 0, 6); p.foot('_r', (-.14, .17), 6 + 14 * d, -24, pole=(-.3, -1, 0)); c = p.P['chest']; h = p.P['upper_arm_r'] + A(-.08, -.10, -.50); p.hand('_r', h * (1 - q) + (c + A(.13, -.24, .24 - .16 * d)) * q, (-.75, -.65 * q, -.2), D=_mixD(p.D['chest'], grip('_r', A(1, .15, .1), A(0, -.25, 1)), q), curl=20 + 24 * q); h = p.P['upper_arm_l'] + A(.08, -.10, -.50); return p.hand('_l', h * (1 - q) + (c + A(.03, -.27, .29 - .16 * d)) * q, (.9, .2, -.7), D=_mixD(p.D['chest'], grip('_l', A(-.8, -.1, .55), A(0, .4, .8)), q), curl=20 + 30 * q)
# ---- the rest of what the game asks for
@clip(2.2, False)
def pickup(t, T): q = key(t, (0, 0), (.8, 1), (1.2, 1), (2.2, 0)); p = Pose((0, .10 * q, -.46 * q - .012), rx(26 * q)); p.trunk(rx(14 * q), rx(14 * q), look=rx(34 * q)); p.foot('_l', (.125, -.12 * q), 12 * q, 10); p.foot('_r', (-.12, .02 + .10 * q), 34 * q, -10); g = key(t, (0, 0), (.85, 1), (2.2, 1)); s = p.P['upper_arm_r'] + A(-.107, -.08, -.53); p.hand('_r', s * (1 - q) + A(-.17, -.55, .10) * q, (-.8, .6, -.2), curl=18 + 30 * g * (q > .02 or t > 1)); return hang(p, '_l', .10 * q, .03 + .11 * q, .14 + .25 * q)
@clip(1.8)
def use(t, T): w = 2 * math.pi * t / T; return _idle(t, T, bow=6, look=0, arms=lambda p, t, b: (p.hand('_r', p.P['chest'] + A(-.09 + .02 * math.sin(w), -.44 - .015 * math.cos(2 * w), -.04), (-.8, .5, -1), D=rot(FWD, 24 * math.sin(w)) @ grip('_r', A(.12, -1, .02), A(.5, 0, 1)), curl=(38, 46, 28)), p.hand('_l', p.P['chest'] + A(.09, -.42, -.05), (.8, .5, -1), D=grip('_l', A(-.25, -1, .05), A(-.5, 0, 1)), curl=30)))
@clip(3.)
def search(t, T): # a drawer, a till, a coat
    w = 2 * math.pi * t / T; p = Pose((.02 * math.sin(w), 0, -.07), rx(14)); p.trunk(rx(11), rx(12) @ rz(6 * math.sin(w)), look=rx(34) @ rz(12 * math.sin(w))); feet(p); c = p.P['chest']; [p.hand(k, c + A(.13 * m + .05 * math.sin(2 * w + m), -.40 - .05 * math.cos(3 * w + 2 * m), -.24 + .04 * math.sin(4 * w + m)), (.8 * m, .5, -.8), D=grip(k, A(-.2 * m, -1, -.45), A(-.5 * m, 0, 1)), curl=26 + 14 * math.sin(3 * w + m)) for k, m in S2]; return p
@clip(2.4)
def repair(t, T): # under a bonnet
    w = 2 * math.pi * t / T; q = math.sin(2 * w); p = Pose((0, .04, -.05), rx(30)); p.trunk(rx(13), rx(11), look=rx(40)); p.foot('_l', (.15, -.08), 0, 10); p.foot('_r', (-.15, .12), 10, -14); c = p.P['chest']; p.hand('_r', c + A(-.03 + .06 * q, -.40 + .03 * q, -.22), (-.9, .4, -.2), D=rot(Z_, 26 * q) @ grip('_r', A(.35, -1, -.35), A(.7, 0, .7)), curl=(56, 66, 40)); return p.hand('_l', c + A(.17, -.36, -.27), (.9, .5, 0), D=grip('_l', A(-.45, -.9, -.4), A(-.5, 0, .8)), curl=40)
@clip(2.6)
def bandage(t, T): w = 2 * math.pi * 2 * t / T; p = _crouch(t, T, -.42, arms=lambda p, b: None, look_=10); p.trunk(rx(16), rx(18), look=rx(38) @ rz(12)); kn = p.P['lower_leg_l'] * .55 + p.P['upper_leg_l'] * .45; p.hand('_l', kn + A(.05, -.05, .10), (1, .4, .2), D=grip('_l', A(-.4, -.8, -.3), A(-1, .1, .2)), curl=26); return p.hand('_r', kn + A(-.03 + .07 * math.cos(w), -.02 + .03 * math.sin(w), .13 + .07 * math.sin(w)), (-.8, .5, -.3), D=grip('_r', A(.5, -.8, -.4 * math.sin(w)), A(.4, .2, 1)), curl=34)
@clip(1.3, False)
def mask(t, T):
    """a kerchief up over the nose"""
    q = key(t, (0, 0), (.42, 1), (.85, 1), (1.3, 0)); u = key(t, (0, 0), (.45, 0), (.75, 1), (1.3, 1)); p = _idle(0, 6); L = rx(10 * q); p.set('neck', _half(p.D['chest'], L)); p.set('head', L); p.set('jaw', L); [p.set('eye' + k, L) for k in ('_l', '_r')]; h = p.P['head'] + p.D['head'] @ A(0, -.10, -.075 + .075 * u); [p.hand(k, (p.P['upper_arm' + k] + A(.107 * m, -.05, -.53)) * (1 - q) + (h + A(.075 * m, .0, 0)) * q + A(.05 * m, -.08, 0) * math.sin(math.pi * q), (.9 * m, .3, -.8), D=_mixD(p.D['chest'], grip(k, A(-.75 * m, .1, .65), A(-.2 * m, .6, .7)), q) if q > .02 else None, curl=18 + 26 * q) for k, m in S2]; return p
@clip(.75, False)
def reload_round(t, T):
    """one cartridge into a long gun, held low; plays once for each"""
    p = _long_reload(1.6, 3.2, 1); g = p.P['hand_r']; d = nrm(A(.35, -1, .25)); port = g + d * .20 + A(.02, 0, -.03); w = key(t, (0, 0), (.32, 1), (.75, 0)); pk = p.P['hips'] + A(.25, -.17, .07); return p.hand('_l', port * (1 - w) + pk * w, (.6, .3, -1), D=grip('_l', A(-.5, -.6 + .5 * w, .3 - 1.2 * w), A(.1, .1, 1)), curl=46)
@clip(.6, False, root=True)
def step(t, T):
    """over something 45 cm high"""
    u = t / T; y = -.95 * u; p = Pose((0, y, -.02 - .03 * math.sin(math.pi * u) + .07 * math.sin(math.pi * u) ** 2), rx(9)); p.trunk(rx(4), rx(5), look=rx(12)); a = key(u, (0, 0), (.55, 1), (1, 1)); b = key(u, (0, 0), (.42, 0), (1, 1)); p.foot('_l', (.11, -.01 - .95 * a), 30 * math.sin(math.pi * a), 4, .52 * math.sin(math.pi * a), pole=(.2, -1, .2)); p.foot('_r', (-.11, .01 - .95 * b), 46 * math.sin(math.pi * b), -4, .52 * math.sin(math.pi * b), pole=(-.2, -1, .2)); [hang(p, k, .14 * math.cos(math.pi * u) * -m, .08, .28, curl=28) for k, m in S2]; return p
@clip(.8)
def slide(t, T): # feet first, on one hip
    b = .006 * math.sin(2 * math.pi * 3 * t / T); p = Pose((0, .10, -.79 + b), rz(18) @ rx(-46)); p.trunk(rx(10), rx(14), look=rx(-4)); p.foot('_l', (.10, -.72), -34, 6, .0, pole=(.3, -.4, 1)); h = p.P['hips']; p.leg('_r', A(-.12, -.34, .10), rz(-60) @ rx(10), pole=(-.8, -.8, .35)); p.hand('_r', A(-.40, .34, .05), (-.6, 1, .2), D=grip('_r', A(-.5, .8, -.16), A(1, .3, 0)), curl=8); return p.hand('_l', p.P['upper_arm_l'] + A(.24, -.22, -.10), (.6, .6, -.6), curl=22)
def _astride(t, T, z, bow, foot, knee, hands, curl=54, bob=0., look_=0.):
    b = math.sin(2 * math.pi * t / T); p = Pose((0, .0 + .01 * bob * b, z - body().o['hips'][2] + .012 * bob * abs(b)), rx(bow * .35)); p.trunk(rx(bow * .3 - 2 * bob * b), rx(bow * .35 - 2 * bob * b), look=rx(3) @ rz(look_ * b))
    for k, m in S2: p.leg(k, A(foot[0] * m, foot[1], foot[2]), rz(foot[4] * m) @ rx(foot[3]), pole=A(knee[0] * m, knee[1], knee[2])); p.hand(k, A(hands[0] * m, hands[1], hands[2] + .008 * bob * b), (.8 * m, .6, -.7), D=grip(k, A(-.1 * m, -1, .1), A(-.8 * m, .1, .5)), curl=(curl, curl * 1.2, curl * .7))
    return p
@clip(4.)
def ride_motorcycle(t, T): return _astride(t, T, .84, 26, (.20, -.18, .33, 0, 6), (.35, -1, .25), (.34, -.52, 1.02), look_=6)
@clip(.72)
def ride_horse(t, T): return _astride(t, T, 1.02, 10, (.33, -.13, .46, -8, 14), (.75, -1, .2), (.07, -.36, 1.20), 48, 1.6)
@clip(4.)
def lean_out(t, T):
    """from a car seat, out of the window on the left, with a pistol. Seat 36 cm high"""
    b = breathe(t, T, 2); p = _sit(t, T, bow=0, z=.36, fwd=.55); p.trunk(rx(3) @ ry(16) @ rz(20), rx(3 + b) @ ry(14) @ rz(18), look=rz(58) @ rx(2)); g = p.P['head'] + rz(58) @ A(-.03, -.45, -.03); p.hand('_r', g, (-.6, .6, -.8), D=grip('_r', rz(58) @ FWD, Z_), curl=(58, 70, 40)); return p.hand('_l', p.P['chest'] + A(.20, -.26, -.20), (.8, .6, -.6), curl=50)
# ---- loud noise (docs/unreal/film-and-hearing.md)
def _ears(p, q=1., k=('_l', '_r'), press=0.):
    """hands over the ears by q"""
    H = p.D['head']
    for s, m in S2:
        if s in k: e = p.P['head'] + H @ A((.106 - .004 * press) * m, -.040, -.036); a = p.P['hand' + s].copy() if 'hand' + s in p.P else p.P['upper_arm' + s] + A(.08 * m, -.06, -.52); D0 = p.D.get('hand' + s, p.D['chest']); p.hand(s, a * (1 - q) + e * q + A(.05 * m, -.14, 0) * math.sin(math.pi * q), (.9 * m, -.25, -.55), D=_mixD(D0, H @ grip(s, A(-.10 * m, .55, .85), A(0, -.85, .5)), q), curl=(18 - 8 * q, 22 - 8 * q, 12 - 4 * q))
    return p
@clip(2.4)
def cover_ears(t, T): # the chest and arms carry it, so it works over crouching legs too
    b = breathe(t, T, 1); p = Pose((0, .015, -.05), rx(5)); p.trunk(rx(6), rx(13 + b), look=rx(24) @ rz(3 * b)); feet(p); [hang(p, k) for k, m in S2]; return _ears(p, 1., press=.5 + .5 * b)
@clip(2.0, False)
def ears_ring(t, T):
    f = key(t, (0, 0), (.10, 1), (.35, .7), (.8, .35), (2.0, 0)); q = key(t, (0, 0), (.12, 0), (.45, 1), (1.05, 1), (1.6, 0), (2.0, 0)); sh_ = 15 * math.sin(2 * math.pi * 3.2 * (t - 1.05)) * sm((t - 1.05) / .12) * sm((1.85 - t) / .35) if 1.05 < t < 1.85 else 0.
    p = _idle(0, 6); L = rz(-14 * f + sh_) @ rx(4 + 20 * f) @ ry(9 * q); p.trunk(rx(1 + 3 * f), rx(2 + 11 * f), look=L); [hang(p, k, .04 * f, .02 * f, .12 + .22 * f, curl=20 + 14 * f) for k, m in S2]; return _ears(p, q, ('_r',))
ALIAS = dict(die_back='death_back', die_front='death_front', death='death_back', point='point_', aim='aim_pistol', shrug_='shrug', talk_2='shrug') # the same clip under the other names the code uses
for a_, b_ in ALIAS.items(): CLIPS.setdefault(a_, CLIPS[b_])
OUT = os.path.join(os.environ.get('BC_ART_ROOT', ROOT), 'unreal', 'BonnieClyde', 'SourceArt', 'characters', 'anim')
def frames(n):
    c = CLIPS[n]; N = max(2, int(round(c['sec'] * FPS))); g = grounded if ALIAS.get(n, n) in ONGROUND else (lambda p: p); return [(i / N * c['sec'], g(c['fn'](i / N * c['sec'] if not (c['loop'] and i == N) else 0., c['sec']))) for i in range(N + 1)]
ONGROUND = ('get_up_front', 'get_up_back', 'fear_down', 'fear_floor', 'death_front', 'death_back', 'down', 'sleep')
def _parts():
    """skin points by what they hang on"""
    r = body(); W = weights(r.p)[r.p.bodyv]; k = np.array(names())[W.argmax(1)]; g = lambda *w: np.isin(k, w) ; o = dict(trunk=g('hips', 'spine', 'chest', 'neck', 'head', 'shoulder_l', 'shoulder_r'))
    for s_ in ('_l', '_r'): o['foot' + s_] = g('foot' + s_, 'toe' + s_); o['shin' + s_] = g('lower_leg' + s_, 'upper_leg' + s_); o['hand' + s_] = np.array([(x.startswith(('hand', 'finger', 'thumb')) and x.endswith(s_)) for x in k])
    return W, r.p.co[r.p.bodyv], o
_PARTS = []
def grounded(p, gap=.008):
    """nothing goes under the ground: hips rise for the trunk only, feet, knees and hands are lifted one by one through their joints"""
    if not _PARTS: _PARTS.append(_parts())
    W, P, G = _PARTS[0]; r = body(); X = r.X; o, at = p.done(); o = dict(o); at = np.array(at, float); R = {}
    def spread(): 
        for n, q in table(): R[n] = o[n] if q is None else R[q] @ o[n]
    def low(m): l = {n: (X[n] if q is None else X[q].T @ X[n]).T @ o[n] for n, q in table()}; return bend(P[m], W[m], r.o, world(r.o, l, at - r.o['hips']))[:, 2].min()
    def chain_(a, b, c, dz, turn=0.):
        """moves the end of a limb up by dz, or turns its middle joint round the line from end to end"""
        spread(); q = Pose(at - r.o['hips'], R['hips'] @ X['hips'].T)
        for n, par in table(): q.D[n] = R[n] @ X[n].T; q._pos(n)
        e = q.P[c] + A(0, 0, dz); ax = nrm(e - q.P[a]); mid = q.P[b] - (q.P[a] + q.P[c]) / 2; pole = mid - ax * (mid @ ax); pole = pole if np.linalg.norm(pole) > .004 else q.D[a] @ FWD
        pole = rot(ax, turn) @ nrm(pole); q._ik(a, b, c, e, pole); par = dict(table()); nx = {n: q.D[n] @ X[n] for n in (a, b)}; nx[c] = R[c]
        o[a] = R[par[a]].T @ nx[a]; o[b] = nx[a].T @ nx[b]; o[c] = nx[b].T @ nx[c]
    at[2] += max(gap - low(G['trunk']), 0)
    for s_, m in S2:
        for _ in range(3):
            d = gap + getattr(p, 'lift', 0.) - low(G['foot' + s_]) # lift: heels on the way down, for people with longer legs than ours
            if d > .001: chain_('upper_leg' + s_, 'lower_leg' + s_, 'foot' + s_, d)
        if low(G['shin' + s_]) < gap - .004:
            keep = dict(o); best = None
            for t in range(4, 124, 4):
                for sg in (1, -1):
                    o.clear(); o.update(keep); chain_('upper_leg' + s_, 'lower_leg' + s_, 'foot' + s_, 0., t * sg); v = low(G['shin' + s_])
                    if best is None or v > best[0] + .001: best = (v, dict(o))
                    if v >= gap - .004: break
                else: continue
                break
            o.clear(); o.update(best[1])
        for _ in range(3):
            d = gap - low(G['hand' + s_])
            if d > .001: chain_('upper_arm' + s_, 'lower_arm' + s_, 'hand' + s_, d)
    return Baked(o, at)
FAST = 'run run_b run_l run_r sprint melee melee_2 melee_3 melee_heavy throw kick hit stagger equip vault climb jump shove takedown parry'.split()
def calm(q, most, loop):
    """joints have weight: where a turn from frame to frame is larger than `most` degrees it is spread over its neighbours"""
    n = len(q); q = q[:-1].copy() if loop else q.copy(); m = len(q)
    for _ in range(400):
        nx = np.roll(q, -1, 0) if loop else np.r_[q[1:], q[-1:]]; a = np.degrees(2 * np.arccos(np.clip(abs((q * nx).sum(1)), 0, 1))); bad = np.where(a > most)[0]
        if not len(bad): break
        for i in {(b + d) % m if loop else b + d for b in bad for d in (0, 1)}:
            if loop or 0 < i < m - 1: u, v = q[i - 1], q[(i + 1) % m]; u = u * np.sign(u @ q[i] or 1); v = v * np.sign(v @ q[i] or 1); w = u + 2 * q[i] + v; q[i] = w / np.linalg.norm(w)
    q = np.r_[q, q[:1]] if loop else q
    for i in range(1, n):
        if q[i] @ q[i - 1] < 0: q[i] = -q[i]
    return q
def main(which=None):
    from glb import Glb, quat, C
    os.makedirs(OUT, exist_ok=True); info = {}; pl = body().o; p = body().p; f = np.array(p.G['body'][0])
    for n in which or CLIPS:
        c = CLIPS[n]; G = Glb(); sk = G.skeleton(pl); fr = frames(n); T = [t for t, _ in fr]; qs = {}; hips = []; X = axes()
        for t, ps in fr:
            o, h = ps.done(); hips.append(C @ h)
            for b, q in table(): qs.setdefault(b, []).append(quat(C @ o[b] if q is None else o[b]))
        for b in qs:
            q = np.array(qs[b])
            for i in range(1, len(q)):
                if q[i] @ q[i - 1] < 0: q[i] = -q[i]
            qs[b] = q if b[:6] in ('finger', 'thumb1', 'thumb2', 'thumb3') else calm(q, 46 if n in FAST else 27, c['loop'])
        qs = {b: q for b, q in qs.items() if b not in ('weapon', 'hat')}; ids_ = np.unique(f[:400]); mp = np.full(len(p.co), 0); mp[ids_] = np.arange(len(ids_)); F0 = mp[f[:400]]; G.mesh('rig_marker', [(p.co[ids_], np.tile(A(0, 0, 1.), (len(ids_), 1)), F0, None, dict(name='marker'), weights(p)[ids_], {})], skin=sk); G.clip(n, T, qs, np.array(hips)); G.save(os.path.join(OUT, n + '.glb')); info[n] = dict(speed=round(c['speed'] * 100), cycles=c['cycles'], seconds=round(c['sec'], 3), loop=c['loop'], hips=round(float(pl['hips'][2]) * 100, 1), **({'root': True} if c['root'] else {}))
    if which is None: json.dump(info, open(os.path.join(OUT, 'clips.json'), 'w'), indent=0); print(len(info), 'clips in', os.path.relpath(OUT, ROOT))
def slide(n):
    """how far a planted foot slips over the ground, cm; the lowest point of the feet, cm"""
    c = CLIPS[n]; fr = frames(n); pts = []; r = body()
    for t, p in fr:
        l, mv = p.local(); w = world(r.o, l, mv); q = []
        for k in ('_l', '_r'):
            for b, x in (('foot' + k, r.heel[k]), ('toe' + k, r.ball[k])): R, at = w[b]; q.append(at + R @ (r.X[b].T @ (x - r.o[b])))
        pts.append(q)
    P = np.array(pts); return P
def sheet(n, k=8):
    import quick
    fr = frames(n); r = body(); W = weights(r.p); f = np.array(r.p.G['body'][0]); L = quick.Look(); m = L.mat((.55, .47, .42), .6); ix = np.linspace(0, len(fr) - 1, k + (1 if CLIPS[n]['loop'] else 0)).astype(int)[:k]
    for j, i in enumerate(ix): l, mv = fr[i][1].local(); P = bend(r.p.co, W, r.o, world(r.o, l, mv)); N = vnormals(P, f); L.add(P * A(100, -100, 100) + A(j * 105, 0, 0), f, m, N=N * A(1, -1, 1))
    g = L.mat((.3, .3, .3), .9); L.add(A([[-200, -300, 0], [k * 120, -300, 0], [k * 120, 300, 0], [-200, 300, 0]]), [[0, 1, 2, 3]], g, N=np.tile(A(0, 0, 1.), (4, 1))); L.shoot('clip_' + n, [(a, 6, A((k - 1) * 52, 0, 92), k * 54 * .46) for a in ((38,) if '-1' in sys.argv else (30,))], (0, 0, 0), 1, size=(int(260 * k), 560), spp=1, lens=200)
if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if x != '-1']
    if a[:1] == ['sheet']: [sheet(n) for n in a[1:]]
    elif a[:1] == ['check']:
        for n, c in CLIPS.items():
            P = slide(n); low = P[..., 2].min() * 100
            if c['speed'] and c['loop'] and n not in ('crawl', 'ladder', 'swim'): print(n, 'lowest', round(low, 1), 'cm')
    else: main(a or None)
