"""In and out of cars with the door in the hand, and a driver pulled out. Posed with the functions of assets-src/cast/anim.py (contributor 2's file); the seat, the mirror and the places are those of enter_car and exit_car.
  tools/blender.sh assets-src/people/cars.py [clip,clip]     to SourceArt/people/anim/<clip>.glb and clips.json; BC_ART_ROOT when SourceArt is in another checkout
Left door, seen from the door point 62 cm beside the car. The hinge is at the front edge of the door, 90 cm from the handle; the door stands open at 65 degrees.
  get_in    2.1 s   hand on the handle .35, door opens .45 to .85, seated 1.55, door shuts 1.75 to 2.05. With the door open already: from .90
  get_out   1.9 s   hand .20, door opens .30 to .70, stands 1.30, door shuts 1.50 to 1.80
  drag_out  2.0 s   handle .25, door opens .35 to .65, hold of the collar .80, out 1.25, lets go 1.50: with dragged_out in the frame of exit_car, back to back with drag_out"""
import sys, os, json, math
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [os.path.join(HERE, '..', 'cast'), os.path.join(HERE, '..', 'lib')]
import anim
from anim import A, UP, stand, seated, play, mirror, getting_in, getting_out, SEAT, CAR
CLIPS = {}
def both(name):
    def f(fn): CLIPS[name + '_l'] = lambda rig: play(fn(rig)); CLIPS[name + '_r'] = lambda rig: play([(t, mirror(g)) for t, g in fn(rig)]); return fn
    return f
def edge(deg, inside=False): # where the free edge of the door is, seen by somebody who faces the car (inside: who has the car behind them)
    a = math.radians(deg); x, y = .55 - .90 * math.cos(a), -.62 + .90 * math.sin(a); return (-x, -y) if inside else (x, y)
def at(deg, z=.98, dx=0., dy=.06, inside=False): x, y = edge(deg, inside); return (x + dx, y + dy, z)
def opening(rig, t0, t1, t2):
    """hand to the handle, the door past the body, a step aside for it"""
    a = rig.ankle; z = rig.hipz; S = lambda **k: stand(rig, **k); h = dict(elbow_r=(-.9, .5, -.5), palm_r=(.3, 0, -1), curl_r=(62, 44)); m = (t1 + t2) / 2
    return [(0., S()),
     (t0, S(hips=(-.02, -.07, z - .02), turn=(-8, 4, 0), spine=(-6, 13, 0), look=(-12, 16, 0), foot_r=(-.13, -.14, a), toes_r=(-8, 0), hand_r=at(0, dy=.13), point_r=(.1, -1, 0), **h)),
     (t1, S(hips=(-.03, -.04, z - .025), turn=(-8, 3, 0), spine=(-6, 11, 0), look=(-10, 16, 0), foot_r=(-.13, -.14, a), toes_r=(-8, 0), hand_r=at(3, dy=.12), point_r=(.15, -1, 0), **h)),
     (m, S(hips=(-.13, .15, z - .030), turn=(6, 0, 0), spine=(4, 2, 0), look=(4, 12, 0), foot_l=(.06, .06, a + .03), foot_r=(-.24, .08, a), toes_r=(-10, 0), hand_r=at(30, dx=-.05, dy=.10), point_r=(.5, -.8, 0), hand_l=(.18, -.10, .98), **h)),
     (t2, S(hips=(-.17, .16, z - .020), turn=(14, 0, 0), spine=(6, 2, 0), look=(18, 10, 0), foot_l=(.00, .10, a), foot_r=(-.28, .17, a), toes_r=(-10, 0), hand_r=at(52, dx=-.10, dy=.06), point_r=(.8, -.5, 0), hand_l=(.20, -.22, 1.06), point_l=(.1, -1, .2), **h))]
def moved(keys, times): return [(t, g) for (_, g), t in zip(keys, times)]
def at_open(rig, t): return play(way_in(rig))[round(t * anim.FPS)] # the pose of get_in at a moment
def way_in(rig):
    k = getting_in(rig); F = lambda f, l, u: SEAT + CAR * f + A(0, 1, 0) * l + UP * u; k = moved(k[1:], (1.02, 1.21, 1.38, 1.55, 1.78, 1.97, 2.10)); g = k[4][1]; g['hand_l'] = F(.24, .62, .20); g['point_l'] = A(.4, .9, 0); k[5][1]['hand_l'] = F(.20, .36, .18); return opening(rig, .33, .45, .85) + k
@both('get_in')
def _(rig): return way_in(rig)
@both('get_out')
def _(rig):
    k = getting_out(rig); a = rig.ankle; z = rig.hipz; P0 = A(.12, 1.21, .82); N = A(-1., 0, 0); F = lambda f, l, u: P0 + N * f + A(0, -1, 0) * l + UP * u; S = lambda **q: stand(rig, **q); push = dict(k[1][1], hand_l=F(.34, .74, .18), spine=A(14, 12, 4))
    return moved(k[:2], (0., .20)) + [(.30, dict(k[1][1], hand_l=F(.35, .50, .16))), (.50, push)] + moved([(0, dict(k[2][1], foot_l=F(.26, .66, -.40)))] + k[3:5], (.68, .92, 1.12)) + [
     (1.30, S(hips=(.10, -.26, z - .012), turn=(-10, 2, 0), spine=(-8, 2, 0), look=(-26, 6, 0), foot_l=(.20, -.30, a), foot_r=(-.04, -.16, a + .02), hand_r=(-.24, -.30, .98), elbow_r=(-.8, .5, -.6))),
     (1.48, S(hips=(.12, -.34, z - .020), turn=(-32, 2, 0), spine=(-18, 4, 0), look=(-62, 8, 0), foot_l=(.22, -.36, a), foot_r=(-.02, -.30, a), toes_r=(-34, 0), hand_r=at(62, 1.02, .02, -.10, True), elbow_r=(-.8, .1, -.8), point_r=(-.2, .9, .3), palm_r=(.4, .9, 0), curl_r=(12, 8))),
     (1.66, S(hips=(.09, -.22, z - .025), turn=(-36, 4, 0), spine=(-20, 8, 0), look=(-60, 10, 0), foot_l=(.20, -.34, a), foot_r=(-.02, -.24, a), toes_r=(-34, 0), hand_r=at(34, 1.02, -.02, -.16, True), elbow_r=(-.8, -.1, -.8), point_r=(.1, .95, .2), palm_r=(.2, 1, 0), curl_r=(10, 6))),
     (1.90, S(foot_l=(.12, -.04, a), foot_r=(-.10, .02, a)))]
@both('drag_out')
def _(rig):
    a = rig.ankle; z = rig.hipz; S = lambda **k: stand(rig, **k); fist = dict(curl_l=(66, 50), curl_r=(66, 50)); feet = dict(foot_l=(.10, -.30, a), foot_r=(-.24, .12, a), toes_r=(-26, 14))
    return opening(rig, .24, .35, .62) + [
     (.80, S(hips=(-.10, -.20, z - .12), turn=(4, 22, 0), spine=(4, 26, 0), look=(4, 22, 0), hand_l=(.02, -.88, 1.24), hand_r=(-.24, -.86, 1.22), elbow_l=(.9, .2, -.4), elbow_r=(-.9, .2, -.4), point_l=(-.2, -1, .1), point_r=(.2, -1, .1), palm_l=(-.6, 0, -.7), palm_r=(.6, 0, -.7), **fist, **feet)),
     (1.04, S(hips=(-.10, .04, z - .15), turn=(-10, 6, 0), spine=(-10, 10, 0), look=(-8, 22, 0), hand_l=(-.10, -.52, 1.20), hand_r=(-.36, -.50, 1.18), elbow_l=(.8, .6, -.5), elbow_r=(-.8, .8, -.4), point_l=(-.3, -1, .1), point_r=(.1, -1, .1), palm_l=(-.6, 0, -.7), palm_r=(.6, 0, -.7), **fist, **feet)),
     (1.28, S(hips=(-.08, .12, z - .10), turn=(-46, 4, 0), spine=(-24, 8, 0), look=(-60, 20, 0), hand_l=(-.36, -.24, 1.08), hand_r=(-.58, -.02, 1.02), elbow_l=(.5, .2, -.9), elbow_r=(-.5, .9, -.6), point_l=(-1, -.4, -.1), point_r=(-.9, -.4, -.1), palm_l=(0, .4, -.9), palm_r=(0, -.4, -.9), curl_l=(60, 46), curl_r=(60, 46), foot_l=(.14, -.24, a), toes_l=(-24, 0), foot_r=(-.20, .20, a), toes_r=(-52, 0))),
     (1.50, S(hips=(-.05, .06, z - .05), turn=(-54, 2, 0), spine=(-26, 8, 0), look=(-76, 26, 0), hand_l=(-.50, -.02, .98), hand_r=(-.62, .22, .92), elbow_l=(.3, 0, -1), elbow_r=(-.3, .9, -.6), point_l=(-1, .1, -.3), point_r=(-.8, .4, -.3), palm_l=(0, 0, -1), palm_r=(0, 0, -1), curl_l=(14, 8), curl_r=(14, 8), foot_l=(.14, -.24, a), toes_l=(-24, 0), foot_r=(-.20, .20, a), toes_r=(-52, 0))),
     (2.00, at_open(rig, .90))] # get_in goes on from there
def dragged(rig):
    # hands off the wheel, by the collar over the running board, one foot catches the ground, down past the thief on their right
    a = rig.ankle; z = rig.hipz; P0 = A(.12, 1.21, .82); N = A(-1., 0, 0); sit = seated(rig, P0, N); F = lambda f, l, u: P0 + N * f + A(0, -1, 0) * l + UP * u; S = lambda **k: stand(rig, **k); up = dict(elbow_l=(.2, -.9, -.4), elbow_r=(.2, .9, -.4), palm_l=(-.4, -.9, 0), palm_r=(-.4, .9, 0), curl_l=(10, 6), curl_r=(10, 6))
    return [(0., sit), (.40, dict(sit, look=(-50, 4, 0), spine=(4, 4, 0))),
     (.74, dict(sit, look=(-22, 0, 0), turn=(-84, -10, -4), spine=(10, -6, -8), hand_l=F(.30, .20, .50), hand_r=F(.34, -.16, .48), point_l=(-.2, -.3, 1), point_r=(-.2, .2, 1), **up)),
     (1.02, dict(sit, hips=F(.04, .22, .04), turn=(-58, 16, 8), spine=(8, 24, 8), look=(-24, 22, 0), foot_l=F(.40, .62, -.36), toes_l=(-40, 0), knee_l=(-.4, -.7, .7), foot_r=F(.52, .10, -.18), hand_l=F(.26, .62, .34), hand_r=F(.20, -.30, .20), point_l=(-.2, -.8, .4), point_r=(-.4, .2, -.7), **up)),
     (1.26, S(hips=(.34, .46, .84), turn=(6, 34, 6), spine=(6, 24, 6), look=(8, 16, 0), foot_l=(.40, .16, a), toes_l=(8, 0), foot_r=(.02, .84, .46), toes_r=(-20, 30), knee_r=(-.4, -.8, .1), hand_l=(.62, -.22, .92), hand_r=(.12, -.10, .98), elbow_l=(.9, .4, -.2), elbow_r=(-.6, .8, .1), point_l=(.2, -1, -.2), point_r=(-.1, -1, -.2), palm_l=(0, -.3, -1), palm_r=(0, -.3, -1), curl_l=(8, 5), curl_r=(8, 5))),
     (1.50, S(hips=(.62, -.02, .72), turn=(20, 46, 4), spine=(6, 22, 4), look=(20, 10, 0), foot_l=(.56, .30, a + .05), toes_l=(14, 40), foot_r=(.40, -.14, a), toes_r=(4, 0), hand_l=(.96, -.62, .48), hand_r=(.58, -.66, .52), elbow_l=(.9, .4, -.1), elbow_r=(-.8, .5, .1), point_l=(.2, -.8, -.6), point_r=(-.1, -.8, -.6), palm_l=(0, -.4, -1), palm_r=(0, -.4, -1), curl_l=(8, 5), curl_r=(8, 5))),
     (1.76, S(hips=(.74, -.24, .46), turn=(24, 72, 2), spine=(4, 8, 2), look=(24, -20, 0), foot_l=(.72, .46, a + .06), toes_l=(16, 60), foot_r=(.52, .34, a + .06), toes_r=(8, 60), knee_l=(.1, -.9, -.6), knee_r=(-.1, -.9, -.6), hand_l=(1.02, -.80, .10), hand_r=(.66, -.86, .10), elbow_l=(.8, .6, .2), elbow_r=(-.7, .7, .2), point_l=(.2, -1, -.1), point_r=(-.1, -1, -.1), palm_l=(0, 0, -1), palm_r=(0, 0, -1), curl_l=(8, 5), curl_r=(8, 5))),
     (2.00, S(hips=(.76, -.28, .42), turn=(24, 76, 2), spine=(4, 4, 2), look=(34, -26, 0), foot_l=(.74, .48, a + .06), toes_l=(16, 60), foot_r=(.54, .36, a + .06), toes_r=(8, 60), knee_l=(.1, -.9, -.6), knee_r=(-.1, -.9, -.6), hand_l=(1.02, -.80, .10), hand_r=(.66, -.86, .10), elbow_l=(.8, .6, .2), elbow_r=(-.7, .7, .2), point_l=(.2, -1, -.1), point_r=(-.1, -1, -.1), palm_l=(0, 0, -1), palm_r=(0, 0, -1), curl_l=(8, 5), curl_r=(8, 5)))]

@both('dragged_out')
def _(rig): return dragged(rig)

# ---- Doors with the hinge at the back (Ford V-8 sedan, Packard): <clip>_rear_l and _r, with the same times. The door point is farther ahead: the seat is .50 to the right of it instead of .12, the hinge
# .49 to the right, the handle .15 to the left, and the person steps to the left, out of the way of the door. GetDoorTransform puts them there, BCCarClips::SeatInClip knows the seat.
DX = .38
def swung(deg, r=.64, z=.98, dx=0., dy=0., inside=False): a = math.radians(deg); x, y = -.49 + r * math.cos(a), -.62 + r * math.sin(a); return (-x + dx, -y + dy, z) if inside else (x + dx, y + dy, z)
PLACES = ('hips', 'foot_l', 'foot_r', 'hand_l', 'hand_r')
def shifted(g, x, y=0., **k): return dict(g, **{n: A(g[n]) + A(x, y, 0) for n in PLACES}, **k) if not k else dict(shifted(g, x, y), **k)
def between(keys, t, **k): # one more key on the way, with something changed: a foot that is lifted
    T = [q for q, _ in keys]; return (t, dict({n: anim.curve(T, [A(g[n]) for _, g in keys], A(t, t))[0] for n in keys[0][1]}, **{n: A(v) for n, v in k.items()}))
def lifted(keys, *more): return sorted(keys + [between(keys, t, **k) for t, k in more], key=lambda q: q[0])
def opening_rear(rig, t0, t1, t2):
    a = rig.ankle; z = rig.hipz; S = lambda **k: stand(rig, **k); h = dict(elbow_l=(.9, .5, -.5), palm_l=(-.3, 0, -1), curl_l=(62, 44)); u = t2 - t1
    return lifted([(0., S()),
     (t0, S(hips=(.00, -.07, z - .02), turn=(4, 4, 0), spine=(2, 13, 0), look=(8, 16, 0), hand_l=swung(0, dy=.12), point_l=(-.1, -1, 0), **h)),
     (t1, S(hips=(.03, -.04, z - .025), turn=(4, 3, 0), spine=(2, 11, 0), look=(6, 16, 0), hand_l=swung(3, dy=.12), point_l=(-.15, -1, 0), **h)),
     (t1 + u * .5, S(hips=(.15, .16, z - .030), turn=(-6, 0, 0), spine=(-4, 2, 0), look=(-4, 12, 0), foot_l=(.27, .02, a), toes_l=(10, 0), hand_l=swung(31, dx=.05, dy=.10), point_l=(-.5, -.8, 0), hand_r=(-.16, -.10, .98), **h)),
     (t2, S(hips=(.21, .17, z - .020), turn=(-10, 0, 0), spine=(-6, 2, 0), look=(-12, 10, 0), foot_l=(.27, .02, a), toes_l=(10, 0), foot_r=(.05, .08, a), toes_r=(-6, 0), hand_l=swung(52, dx=.12, dy=.02), point_l=(-.8, -.5, 0), hand_r=(-.06, -.24, 1.06), point_r=(-.1, -1, .2), **h))],
     (t1 + u * .25, dict(foot_l=(.19, .0, a + .045))), (t1 + u * .75, dict(foot_r=(-.03, .04, a + .045))))
def way_in_rear(rig):
    a = rig.ankle; z = rig.hipz; S = lambda **k: stand(rig, **k); q = getting_in(rig)[1:]; F = lambda f, l, u: SEAT + A(-DX, 0, 0) + CAR * f + A(0, 1, 0) * l + UP * u; L = dict(foot_l=(.27, .02, a), toes_l=(14, 0)); k = [shifted(g, -DX) for _, g in q]
    k[0] = dict(q[0][1], hips=A(.15, -.10, z - .02), foot_r=A(.02, -.14, a + .09), hand_l=A(.24, -.50, 1.12), hand_r=A(-.20, -.30, 1.0), look=(-6, 14, 0), **L)
    k[1] = dict(q[1][1], hips=A(.06, -.40, z + .01), foot_r=A(-.14, -.82, .50), hand_l=A(.27, -.60, 1.14), hand_r=A(-.34, -.74, 1.12), look=(16, 26, 0), **L)
    k[2] = dict(q[2][1], hips=A(-.32, -.87, .93), foot_l=A(.14, -.16, a + .18), foot_r=A(-.12, -1.18, .51), hand_l=A(.18, -.74, 1.13), hand_r=A(-.54, -1.32, .93))
    k[4] = dict(k[4], hand_l=F(.16, .78, .20), point_l=A(.6, .8, 0), spine=A(12, 8, -8)); k[5] = dict(k[5], hand_l=F(.28, .48, .18))
    return opening_rear(rig, .33, .45, .85) + list(zip((1.02, 1.21, 1.38, 1.55, 1.78, 1.97, 2.10), k))
@both('get_in_rear')
def _(rig): return way_in_rear(rig)
@both('get_out_rear')
def _(rig):
    a = rig.ankle; z = rig.hipz; q = getting_out(rig); P0 = A(.12 + DX, 1.21, .82); F = lambda f, l, u: P0 + A(-1., 0, 0) * f + A(0, -1, 0) * l + UP * u; S = lambda **k: stand(rig, **k); k = [shifted(g, DX) for _, g in q]; L = dict(foot_l=(-.04, .12, a), toes_l=(-6, 0)); R = dict(foot_r=(-.20, -.28, a), toes_r=(0, 0))
    grip = dict(elbow_l=(.8, .1, -.8), palm_l=(-.4, .9, 0), curl_l=(12, 8))
    return lifted([(0., k[0]), (.20, dict(k[1], hand_l=F(.45, .44, .20))), (.30, dict(k[1], hand_l=F(.45, .49, .20), spine=(10, 12, 2))), (.50, dict(k[1], hand_l=F(.38, .78, .20), spine=(14, 14, 6), look=(-60, 10, 0))),
     (.68, dict(k[2], hips=F(.09, .10, .03), foot_l=F(.56, .72, -.40), hand_l=F(.28, .80, .28))),
     (.92, dict(q[3][1], hips=A(-.01, .60, .90), foot_r=A(-.10, .76, .52), hand_l=A(.34, .34, 1.02), hand_r=A(-.25, .66, 1.04), **L)),
     (1.12, dict(q[4][1], hips=A(-.10, .16, z - .015), turn=A(4, 8, 0), foot_r=A(-.22, .16, a + .14), hand_l=A(.18, .06, .98), hand_r=A(-.38, .04, .90), **L)),
     (1.30, S(hips=(-.12, -.18, z - .012), turn=(10, 2, 0), spine=(8, 2, 0), look=(26, 6, 0), hand_l=(.20, -.20, .98), elbow_l=(.8, .5, -.6), **R, **L)),
     (1.48, S(hips=(-.13, -.32, z - .020), turn=(32, 2, 0), spine=(18, 4, 0), look=(62, 8, 0), hand_l=swung(62, .73, 1.02, -.02, -.10, True), point_l=(.2, .9, .3), foot_l=(.02, -.30, a), toes_l=(34, 0), **grip, **R)),
     (1.66, S(hips=(-.09, -.22, z - .025), turn=(36, 4, 0), spine=(20, 8, 0), look=(60, 10, 0), hand_l=swung(34, .73, 1.02, .02, -.16, True), point_l=(-.1, .95, .2), foot_l=(.02, -.30, a), toes_l=(34, 0), **dict(grip, palm_l=(-.2, 1, 0)), **R)),
     (1.90, S(foot_r=(-.12, -.04, a), foot_l=(.10, .02, a)))], (1.39, dict(foot_l=(-.01, -.10, a + .05))))
@both('drag_out_rear')
def _(rig): # the driver comes out between the thief and the door, so the thief gives way to the front of the car
    a = rig.ankle; z = rig.hipz; S = lambda **k: stand(rig, **k); fist = dict(curl_l=(66, 50), curl_r=(66, 50)); end = play(way_in_rear(rig))[round(.90 * anim.FPS)]; L = dict(foot_l=(.27, .02, a), toes_l=(10, 0)); R = dict(foot_r=(-.02, -.28, a), toes_r=(16, 0)); L2 = dict(foot_l=(.52, -.06, a), toes_l=(-20, 0)); R2 = dict(foot_r=(.34, .22, a), toes_r=(-50, 0))
    return lifted(opening_rear(rig, .24, .35, .62) + [
     (.80, S(hips=(.10, -.22, z - .12), turn=(22, 22, 0), spine=(6, 26, 0), look=(26, 22, 0), hand_l=(-.24, -.92, 1.24), hand_r=(-.44, -.80, 1.22), elbow_l=(.9, .2, -.4), elbow_r=(-.9, .2, -.4), point_l=(-.5, -1, .1), point_r=(-.2, -1, .1), palm_l=(-.6, 0, -.7), palm_r=(.6, 0, -.7), **fist, **L, **R)),
     (1.04, S(hips=(.26, -.04, z - .15), turn=(6, 8, 0), spine=(4, 12, 0), look=(10, 22, 0), hand_l=(-.05, -.52, 1.20), hand_r=(-.26, -.46, 1.18), elbow_l=(.8, .6, -.5), elbow_r=(-.8, .8, -.4), point_l=(-.5, -1, .1), point_r=(-.2, -1, .1), palm_l=(-.6, 0, -.7), palm_r=(.6, 0, -.7), **fist, **L, **R)),
     (1.28, S(hips=(.46, .04, z - .10), turn=(-46, 4, 0), spine=(-20, 8, 0), look=(-60, 20, 0), hand_l=(.10, -.24, 1.08), hand_r=(.02, .04, 1.02), elbow_l=(.5, .2, -.9), elbow_r=(-.3, .9, -.6), point_l=(-1, -.3, -.1), point_r=(-.9, -.3, -.1), palm_l=(0, .4, -.9), palm_r=(0, -.4, -.9), curl_l=(60, 46), curl_r=(60, 46), **L2, **R2)),
     (1.50, S(hips=(.48, .04, z - .05), turn=(-66, 2, 0), spine=(-26, 8, 0), look=(-96, 26, 0), hand_l=(.06, .06, .98), hand_r=(.14, .38, .92), elbow_l=(.3, 0, -1), elbow_r=(-.1, .9, -.6), point_l=(-1, .3, -.3), point_r=(-.7, .6, -.3), palm_l=(0, 0, -1), palm_r=(0, 0, -1), curl_l=(14, 8), curl_r=(14, 8), **L2, **R2)),
     (1.76, S(hips=(.30, .10, z - .03), turn=(-34, 1, 0), spine=(-14, 4, 0), look=(-40, 16, 0), hand_l=(.24, -.22, .98), hand_r=(-.02, -.02, .98), **dict(L2, foot_l=(.50, -.02, a)), **dict(foot_r=(.05, .08, a), toes_r=(-20, 0)))),
     (2.00, end)], (.71, dict(foot_r=(.02, -.10, a + .05))), (1.15, dict(foot_l=(.40, -.02, a + .05))), (1.22, dict(foot_r=(.18, -.02, a + .06))), (1.63, dict(foot_r=(.20, .15, a + .05))), (1.88, dict(foot_l=(.38, .0, a + .05))))
@both('dragged_out_rear')
def _(rig): # out past the end of the door, on the left of the thief's back
    k = dragged(rig); hips = {3: (.24, .98), 4: (-.02, .44), 5: (-.09, -.22), 6: (-.09, -.58), 7: (-.09, -.64)}; o = []
    for i, (t, g) in enumerate(k):
        if i < 3: o.append((t, shifted(g, DX))); continue
        x, y = hips[i]; h = A(g['hips']); g = shifted(g, x - h[0], y - h[1]); g['turn'] = A(g['turn']) - A(14, 0, 0); g['look'] = A(g['look']) - A(14, 0, 0); o.append((t, g))
    o[4][1].update(foot_l=A(.04, .06, rig.ankle), foot_r=A(-.06, .86, .46), toes_l=(4, 0)); o[5][1].update(foot_l=A(.04, .06, rig.ankle + .03)); return o

if __name__ == '__main__':
    import bpy, kit, base, finish
    dst = os.path.join(os.environ.get('BC_ART_ROOT', kit.ROOT), 'unreal', 'BonnieClyde', 'SourceArt', 'people', 'anim'); os.makedirs(dst, exist_ok=True); s = kit.reset(); s.render.fps = anim.FPS; p = base.person(dict(sex='male', age=30), {}, 1.75); rg = anim.Rig(p); arm = finish.rig(p); arm.name = 'people'
    o = kit.mesh('body', [(0, 0, .9), (.01, 0, .9), (0, 0, .91)], [(0, 1, 2)], kit.material('none')); g = o.vertex_groups.new(name='hips'); g.add([0, 1, 2], 1, 'REPLACE'); o.parent = arm; m = o.modifiers.new('a', 'ARMATURE'); m.object = arm
    path = os.path.join(dst, 'clips.json'); info = json.load(open(path)) if os.path.exists(path) else {}
    for n in (sys.argv[1].split(',') if len(sys.argv) > 1 else CLIPS):
        anim.CLIPS[n] = (CLIPS[n], False, {}); Q, H, _ = anim.bake(n, rg); a = anim.action(arm, n, Q, H); s.frame_start, s.frame_end = 1, len(H); kit.select([arm, o]); f = os.path.join(dst, n + '.glb')
        bpy.ops.export_scene.gltf(filepath=f, export_format='GLB', use_selection=True, export_yup=True, export_animations=True, export_animation_mode='ACTIVE_ACTIONS', export_nla_strips_merged_animation_name=n, export_frame_range=True, export_force_sampling=True, export_def_bones=False, export_skins=True, export_optimize_animation_size=False)
        arm.animation_data.action = None; bpy.data.actions.remove(a); info[n] = dict(speed=0, cycles=1, seconds=round((len(H) - 1) / anim.FPS, 3), loop=False, hips=94.1); print('CLIP', n, len(H), 'frames')
    json.dump(info, open(path, 'w'), indent=1); print('ALLDONE')
