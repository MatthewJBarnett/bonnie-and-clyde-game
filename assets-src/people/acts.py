"""Short acts on the shared skeleton, posed with the functions of assets-src/cast/anim.py (which stays contributor 2's file).
tools/blender.sh assets-src/people/acts.py build [clip,clip]   to SourceArt/people/anim/<clip>.glb and clips.json; BC_ART_ROOT when SourceArt is in another checkout
tools/blender.sh assets-src/people/acts.py props                things for the hands, to SourceArt/people/act_*.glb
help_up and helped_up are one scene: the two stand 0.95 m apart, face each other and start in the same moment; their right hands meet half way."""
import sys, os, json, math
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [os.path.join(HERE, '..', 'cast'), os.path.join(HERE, '..', 'lib')]
import numpy as np
import anim
from anim import A, stand, play

CLIPS = {}
MEET = -.475  # half of 0.95 m
def clip(name, loop=False): return lambda f: CLIPS.__setitem__(name, (f, loop, {})) or f
def grip(z): return dict(hand_r=(-.012, MEET + .075, z - .01), elbow_r=(-.5, .3, -1), point_r=(.10, -1, .12), palm_r=(1, .08, 0), curl_r=(48, 30))

@clip('light_cigarette')
def _(rig):  # out of the breast pocket, a match on the box, both hands round the flame, the match shaken out. Burns from 2.2 s to 3.7 s
    m = rig.pos['eye_l'][2] - .075; z = rig.hipz; S = lambda **k: stand(rig, **k); box = dict(hand_l=(.075, -.235, 1.165), elbow_l=(.8, .1, -.9), point_l=(-.75, -.65, .1), palm_l=(-.3, .3, .9), curl_l=(58, 34)); lit = dict(spine=(0, 9, 0), look=(0, 21, 0), hand_l=(.080, -.195, m - .135), elbow_l=(.75, -.1, -1), point_l=(-.45, -.25, .85), palm_l=(-.75, .60, -.1), curl_l=(44, 26), hand_r=(-.080, -.200, m - .140), elbow_r=(-.75, -.1, -1), point_r=(.45, -.25, .85), palm_r=(.75, .60, -.1), curl_r=(50, 40))
    to_mouth = dict(hand_r=(-.075, -.165, m - .125), elbow_r=(-.7, -.1, -1), point_r=(.40, .05, .9), palm_r=(.5, .8, 0), curl_r=(42, 34))
    return play([(0., S()), (.55, S(look=(6, 16, 0), hand_r=(-.01, -.185, 1.235), elbow_r=(-.8, .1, -.8), point_r=(.8, .15, .45), palm_r=(.2, 1, .1), curl_r=(38, 30))), (1.05, S(look=(0, 6, 0), **to_mouth)), (1.2, S(look=(0, 5, 0), **to_mouth)),
     (1.75, S(look=(4, 20, 0), hand_r=(-.095, -.255, 1.150), elbow_r=(-.8, .1, -.9), point_r=(.7, -.6, .1), palm_r=(.3, .3, -.9), curl_r=(56, 40), **box)), (2.05, S(look=(4, 22, 0), hand_r=(-.055, -.265, 1.175), elbow_r=(-.8, .1, -.9), point_r=(.7, -.6, .1), palm_r=(.3, .3, -.9), curl_r=(56, 40), **box)),
     (2.2, S(look=(2, 20, 0), hand_r=(-.165, -.290, 1.215), elbow_r=(-.8, .1, -.8), point_r=(.45, -.6, .5), palm_r=(.6, .2, -.6), curl_r=(56, 40), **box)), (2.65, S(**lit)), (3.2, S(**dict(lit, look=(0, 23, 0)))), (3.42, S(**dict(lit, spine=(0, 3, 0), look=(0, 6, 0)))),
     (3.65, S(look=(-6, 2, 0), hand_l=(.10, -.20, m - .16), elbow_l=(.75, 0, -1), point_l=(-.35, -.2, .9), palm_l=(-.8, .5, 0), curl_l=(40, 24), hand_r=(-.245, -.255, 1.205), elbow_r=(-.6, .5, -.8), point_r=(-.1, -.9, .3), palm_r=(1, .1, -.2), curl_r=(54, 40))),
     (3.75, S(look=(-6, 3, 0), hand_l=(.16, -.17, 1.22), elbow_l=(.5, .5, -1), point_l=(-.1, -.6, .4), curl_l=(34, 22), hand_r=(-.255, -.235, 1.115), elbow_r=(-.5, .7, -.8), point_r=(-.1, -.95, -.2), palm_r=(1, .1, -.2), curl_r=(54, 40))), (3.86, S(hand_l=(.21, -.11, 1.06), hand_r=(-.255, -.250, 1.175), elbow_r=(-.5, .7, -.8), point_r=(-.1, -.95, .2), palm_r=(1, .1, -.2), curl_r=(54, 40))), (4.4, S(look=(5, -3, 0)))])

@clip('help_up')
def _(rig):  # the one who stands: a lunge, the hand down, weight back, the other hand under the arm
    z = rig.hipz; a = rig.ankle; low = dict(foot_l=(.13, -.20, a), foot_r=(-.14, .24, a), toes_l=(8, 0), toes_r=(-22, 0))
    return play([(0., stand(rig, foot_l=(.12, -.06, a), foot_r=(-.12, .10, a))), (.3, stand(rig, hips=(-.01, .10, z - .135), turn=(0, 28, 0), spine=(4, 20, 0), look=(0, 34, 0), hand_l=(.20, -.24, .62), elbow_l=(.8, .3, .2), point_l=(-.1, -.5, -.8), palm_l=(-.3, .6, -.6), **low, **grip(.76))),
     (.5, stand(rig, hips=(-.01, .11, z - .145), turn=(0, 27, 0), spine=(4, 20, 0), look=(0, 33, 0), hand_l=(.20, -.24, .62), elbow_l=(.8, .3, .2), point_l=(-.1, -.5, -.8), palm_l=(-.3, .6, -.6), **low, **grip(.80))), (.95, stand(rig, hips=(-.01, .15, z - .125), turn=(0, 9, 0), spine=(2, 8, 0), look=(0, 20, 0), hand_l=(.31, -.30, .98), elbow_l=(.8, .3, -.5), point_l=(-.2, -1, 0), palm_l=(-.7, 0, .7), curl_l=(30, 18), **low, **grip(.90))),
     (1.35, stand(rig, hips=(0, .07, z - .04), turn=(0, 4, 0), spine=(0, 4, 0), look=(0, 6, 0), hand_l=(.30, -.44, 1.18), elbow_l=(.8, .2, -.6), point_l=(-.35, -1, .1), palm_l=(-.8, .1, .2), curl_l=(34, 20), **low, **grip(1.07))), (1.6, stand(rig, hips=(0, .03, z - .025), spine=(0, 3, 0), look=(0, 3, 0), hand_l=(.30, -.43, 1.22), elbow_l=(.8, .2, -.6), point_l=(-.35, -1, .1), palm_l=(-.8, .1, .2), curl_l=(34, 20), foot_l=(.12, -.10, a), foot_r=(-.13, .14, a), toes_l=(8, 0), toes_r=(-14, 0), **grip(1.09))), (2.0, stand(rig, foot_l=(.12, -.06, a), foot_r=(-.12, .10, a)))])

@clip('helped_up')
def _(rig):  # the one on the ground: sits up on the left hand, is pulled over the feet, sways once
    z = rig.hipz; a = rig.ankle; feet = dict(foot_l=(.13, -.24, a + .02), foot_r=(-.13, -.18, a + .02), toes_l=(10, 0), toes_r=(-10, 0), knee_l=(.25, -1, .5), knee_r=(-.25, -1, .5))
    return play([(0., stand(rig, hips=(.02, .32, .125), turn=(4, -30, 0), spine=(0, 14, 0), look=(0, -4, 0), hand_l=(.32, .52, .06), elbow_l=(.5, 1, .2), point_l=(.3, .8, -.1), palm_l=(0, .1, -1), curl_l=(10, 6), **feet, **dict(grip(.70), hand_r=(-.10, -.22, .60)))), (.3, stand(rig, hips=(.01, .25, .135), turn=(2, -8, 0), spine=(0, 24, 0), look=(0, -16, 0), hand_l=(.32, .46, .06), elbow_l=(.5, 1, .2), point_l=(.3, .8, -.1), palm_l=(0, .1, -1), curl_l=(10, 6), **feet, **dict(grip(.76), hand_r=(-.012, MEET + .10, .72)))),
     (.5, stand(rig, hips=(.01, .20, .165), turn=(0, 8, 0), spine=(0, 28, 0), look=(0, -8, 0), hand_l=(.32, .40, .09), elbow_l=(.5, 1, .2), point_l=(.3, .8, -.2), palm_l=(0, .1, -1), curl_l=(10, 6), **feet, **grip(.80))), (.95, stand(rig, hips=(0, .13, .47), turn=(0, 22, 0), spine=(0, 14, 0), look=(0, -6, 0), hand_l=(.30, -.02, .46), elbow_l=(.7, .7, 0), point_l=(0, -.6, -.7), palm_l=(-.6, .2, -.6), **feet, **grip(.90))),
     (1.35, stand(rig, hips=(.01, .00, z - .115), turn=(0, 15, -3), spine=(0, 14, 0), look=(0, 12, 0), hand_l=(.30, -.16, .86), elbow_l=(.6, .8, 0), **feet, **grip(1.07))), (1.6, stand(rig, hips=(-.02, -.05, z - .03), turn=(0, 4, 3), spine=(0, 5, 0), look=(0, 3, 0), hand_l=(.28, -.09, .84), **dict(feet, foot_l=(.12, -.08, a + .02), foot_r=(-.12, -.10, a)), **grip(1.09))), (2.0, stand(rig, hips=(.005, .0, z - .015), foot_l=(.105, .01, a), foot_r=(-.105, -.01, a)))])

# ---------------------------------------------------------------- the street: trades and pastimes
# Seated ones sit exactly where the clip "sit" does (hips .55 above the floor), so that a person changes between them without a jump.
SW = lambda t, hz, ph=0.: math.sin(2 * math.pi * (hz * t + ph))
def sat(rig, **k):
    g = dict(hips=(0, -.01, .55), turn=(0, -6, 0), spine=(0, 5, 0), look=(0, 4, 0), foot_l=(.11, -.33, rig.ankle), foot_r=(-.12, -.38, rig.ankle), knee_l=(.12, -1, .7), knee_r=(-.12, -1, .7), hand_l=(.13, -.17, .665), hand_r=(-.13, -.17, .665), elbow_l=(.9, .5, -.4), elbow_r=(-.9, .5, -.4), point_l=(-.18, -.95, -.2), point_r=(.18, -.95, -.2), palm_l=(0, .1, -1), palm_r=(0, .1, -1), curl_l=(24, 14), curl_r=(24, 14)); g.update(k); return stand(rig, **g)
def breathe(rate=.25, k=1.): return lambda t, g: anim.breath(t, g, rate, k)

@clip('fan_sit', True)
def _(rig):  # a church fan before the face, the other hand in the lap; now and then a look down the street
    f = lambda look, x=0.: sat(rig, turn=(0, -9, 0), look=(look, -2, 0), hand_r=(-.13 + x, -.33, .985), elbow_r=(-.8, .1, -.9), point_r=(.25, -.2, 1), palm_r=(.35, .95, 0), curl_r=(50, 34))
    def life(t, g): anim.breath(t, g); w = SW(t, 1.75); g['hand_r'][0] += .045 * w; g['hand_r'][1] += .012 * w; g['point_r'][0] += .34 * w; g['spine'][2] += .5 * w
    return play([(0, f(0)), (2.2, f(-4)), (3.4, f(-32)), (5.4, f(-30, .01)), (6.6, f(6)), (8, f(0))], True, life)

@clip('read_sit', True)
def _(rig):  # a newspaper held wide; line after line, then the page is turned
    P = dict(hand_l=(.215, -.315, .925), hand_r=(-.215, -.315, .925), elbow_l=(.8, .3, -.8), elbow_r=(-.8, .3, -.8), point_l=(-.25, -.75, .55), point_r=(.25, -.75, .55), palm_l=(-.9, .1, -.1), palm_r=(.9, .1, -.1), curl_l=(46, 30), curl_r=(46, 30)); f = lambda x, y, **k: sat(rig, turn=(0, -11, 0), spine=(0, 9, 0), look=(x, y, 0), **dict(P, **k))
    return play([(0, f(-9, 20)), (1.6, f(8, 21)), (2.0, f(-9, 23)), (3.7, f(8, 24)), (4.1, f(-9, 26)), (5.6, f(7, 27)), (6.1, f(0, 24)), (6.7, f(4, 24, hand_r=(.03, -.385, .985), point_r=(.6, -.6, .5))), (7.3, f(6, 22, hand_r=(.165, -.345, .945), point_r=(.6, -.6, .4))), (8.1, f(-4, 20, hand_r=(-.19, -.33, .93))), (9, f(-9, 20))], True, breathe())

@clip('doze_sit', True)
def _(rig):  # asleep on the bench: chin on the chest, the head sinks, comes up half way, sinks again
    f = lambda chin, side, bow=0: sat(rig, hips=(0, -.05, .54), turn=(0, -17, 0), spine=(0, 11 + bow, side * .3), look=(side * .5, chin, side), drop=(15, 15), foot_l=(.16, -.47, rig.ankle + .005), foot_r=(-.15, -.55, rig.ankle + .01), toes_l=(16, -6), toes_r=(-18, -10), knee_l=(.3, -1, .6), knee_r=(-.3, -1, .6), hand_l=(.02, -.205, .665), hand_r=(-.045, -.215, .695), elbow_l=(1, .3, -.3), elbow_r=(-1, .3, -.3), point_l=(-.9, -.4, -.1), point_r=(.9, -.4, -.1), curl_l=(34, 20), curl_r=(38, 22))
    return play([(0, f(32, 6)), (3.2, f(38, 8, 2)), (3.55, f(27, 6)), (4.4, f(29, 5)), (8, f(32, 6))], True, breathe(.19, 1.8))

@clip('play_sit', True)
def _(rig):  # dominoes: chin in the hand, a long think, the tile comes down hard, a grin across the table
    think = dict(turn=(0, 10, 0), spine=(4, 17, 4), look=(-4, 25, 0), hand_l=(.085, -.255, .985), elbow_l=(.5, -.6, -1), point_l=(-.3, .25, .9), palm_l=(-.6, .75, .2), curl_l=(62, 34)); tile = dict(hand_r=(-.19, -.42, .795), elbow_r=(-.9, .3, -.2), point_r=(.1, -1, -.05), palm_r=(.5, 0, -.9), curl_r=(46, 34)); f = lambda **k: sat(rig, **dict(dict(think, **tile), **k))
    return play([(0, f()), (2.6, f(look=(8, 27, 0))), (4.2, f(look=(-6, 26, 0))), (4.7, f(look=(-2, 26, 0), hand_r=(-.13, -.45, .93), point_r=(.1, -.9, .3))), (4.88, f(look=(0, 28, 0), hand_r=(-.03, -.54, .785), point_r=(.1, -1, -.15), curl_r=(30, 26))), (5.5, f(look=(0, 22, 0), hand_r=(-.03, -.54, .785), curl_r=(18, 14))), (6.4, f(turn=(0, 2, 0), spine=(0, 9, 0), look=(4, 2, 0), hand_r=(-.17, -.40, .80), hand_l=(.17, -.38, .79), elbow_l=(.9, .3, -.2), point_l=(-.1, -1, 0), palm_l=(0, 0, -1), curl_l=(24, 14))), (7.6, f(turn=(0, 2, 0), spine=(0, 10, 0), look=(-6, 6, 0), hand_l=(.17, -.38, .79), elbow_l=(.9, .3, -.2), point_l=(-.1, -1, 0), palm_l=(0, 0, -1), curl_l=(24, 14))), (9, f())], True, breathe())

@clip('sew_sit', True)
def _(rig):  # cloth on the knee, the needle in, drawn out wide, in again
    f = lambda x, y, z, look=26, tilt=0: sat(rig, turn=(0, -3, 0), spine=(3, 17, 0), look=(4 + tilt, look, tilt), hand_l=(.065, -.225, .790), elbow_l=(.9, .2, -.6), point_l=(-.75, -.55, .2), palm_l=(-.2, .5, .8), curl_l=(40, 26), hand_r=(x, y, z), elbow_r=(-.9, .3, -.4), point_r=(.65, -.6, -.1), palm_r=(.4, .2, -.9), curl_r=(52, 40))
    return play([(0, f(-.045, -.235, .805)), (.35, f(-.02, -.245, .775)), (.75, f(-.09, -.245, .84)), (1.25, f(-.27, -.27, .99, 20, -5)), (1.6, f(-.26, -.27, .97, 21, -4)), (2.1, f(-.09, -.24, .84)), (2.6, f(-.045, -.235, .805))], True, breathe())

@clip('wipe_brow')
def _(rig):  # the heat: the back of the hand from one temple to the other, the hand shaken out, a look at the sky
    e = rig.pos['eye_l'][2] + .045; w = lambda x: dict(hand_r=(x, -.165, e), elbow_r=(-.9, -.2, .1), point_r=(1, -.05, .12), palm_r=(0, -1, .1), curl_r=(26, 16))
    return play([(0, stand(rig)), (.45, stand(rig, look=(4, 6, 0), hand_r=(-.28, -.30, 1.30), elbow_r=(-1, 0, -.5), point_r=(.7, -.2, .6), palm_r=(-.2, -.6, .7), curl_r=(22, 14))), (.8, stand(rig, spine=(0, 3, 0), look=(6, 10, 0), **w(-.02))), (1.2, stand(rig, spine=(0, 2, 0), look=(-10, 7, 0), **w(-.155))), (1.5, stand(rig, look=(-6, 0, 0), hand_r=(-.33, -.22, 1.12), elbow_r=(-.6, .6, -.6), point_r=(-.2, -.9, -.2), palm_r=(.6, 0, -.8), curl_r=(14, 8))), (1.62, stand(rig, look=(-4, -6, 0), hand_r=(-.33, -.22, 1.05), elbow_r=(-.6, .6, -.6), point_r=(-.2, -.7, -.7), palm_r=(.6, 0, -.8), curl_r=(10, 6))), (2.2, stand(rig, spine=(0, -4, 0), look=(8, -20, 0))), (3.0, stand(rig))])

@clip('tip_hat')
def _(rig):  # two fingers to the brim, a nod, and that is all
    e = rig.pos['eye_l'][2] + .055; b = dict(hand_r=(-.125, -.175, e - .075), elbow_r=(-.9, .1, -.4), point_r=(.45, -.05, .85), palm_r=(.6, .75, -.1), curl_r=(30, 20))
    return play([(0, stand(rig)), (.45, stand(rig, look=(0, -1, 0), **b)), (.75, stand(rig, spine=(0, 5, 0), look=(0, 15, 0), **dict(b, hand_r=(-.125, -.19, e - .10)))), (1.0, stand(rig, spine=(0, 3, 0), look=(0, 6, 0), **b)), (1.6, stand(rig))])

@clip('lean_wall', True)
def _(rig):  # shoulders at the wall 25 cm behind, ankles crossed, arms folded; the eyes follow whoever comes by
    z = rig.hipz; f = lambda look, tip=2, lean=0., **k: stand(rig, **dict(dict(hips=(lean, .055, z - .055), turn=(0, -8, 0), spine=(0, 1, 0), look=(look, tip, 0), foot_l=(.075, -.165, rig.ankle), foot_r=(-.015, -.315, rig.ankle + .012), toes_l=(14, 0), toes_r=(-4, -8), knee_l=(.1, -1, 0), knee_r=(.05, -1, .1)), **dict(anim.folded(rig), **k)))
    fold = {n: (v[0] * (.45 if n == 'hand_l' else .8), v[1] + (.045 if n == 'hand_l' else .055), v[2] - .055) if n[:4] == 'hand' else v for n, v in anim.folded(rig).items()}; fold.update(hand_r=(.045, -.150, rig.hipz + .185), curl_l=(62, 40), point_l=(-1, .12, .15), curl_r=(46, 30), point_r=(.92, .30, .10))
    return play([(0, f(0, **fold)), (2.4, f(34, 3, **fold)), (4.6, f(30, 5, .008, **fold)), (6.2, f(-26, 2, -.006, **fold)), (8.4, f(-30, 4, -.006, **fold)), (10, f(0, **fold))], True, breathe())

@clip('wash_board', True)
def _(rig):  # shirts on the board in the tub: down hard, up light, the back does the work
    z = rig.hipz; f = lambda h, bow: stand(rig, hips=(0, .10, z - .075), turn=(0, 16, 0), spine=(0, bow, 0), look=(0, 38, 0), foot_l=(.15, -.04, rig.ankle), foot_r=(-.15, .10, rig.ankle), toes_l=(14, 0), toes_r=(-18, 0), hand_l=(.075, -.475, h), hand_r=(-.075, -.475, h), elbow_l=(.8, .5, .3), elbow_r=(-.8, .5, .3), point_l=(-.12, -.75, -.65), point_r=(.12, -.75, -.65), palm_l=(0, -.6, -.8), palm_r=(0, -.6, -.8), curl_l=(56, 36), curl_r=(56, 36))
    return play([(0, f(.80, 20)), (.38, f(.615, 27)), (.62, f(.64, 26)), (1.1, f(.80, 20)), (1.48, f(.61, 27)), (1.72, f(.64, 26)), (2.2, f(.80, 20))], True)

@clip('hang_line', True)
def _(rig):  # out of the basket, up to the line, a peg on the left, a peg on the right, smoothed down
    z = rig.hipz; H = 1.765; up = lambda **k: dict(dict(hand_l=(.225, -.235, H), hand_r=(-.225, -.235, H), elbow_l=(.8, -.2, -.5), elbow_r=(-.8, -.2, -.5), point_l=(-.2, -.3, .9), point_r=(.2, -.3, .9), palm_l=(-.4, -.9, 0), palm_r=(.4, -.9, 0), curl_l=(48, 36), curl_r=(48, 36)), **k); low = dict(hand_l=(.16, -.42, .50), hand_r=(-.16, -.42, .50), elbow_l=(.8, .4, .2), elbow_r=(-.8, .4, .2), point_l=(-.1, -.5, -.9), point_r=(.1, -.5, -.9), palm_l=(-.8, 0, .1), palm_r=(.8, 0, .1), curl_l=(40, 24), curl_r=(40, 24))
    return play([(0, stand(rig, hips=(0, .13, z - .20), turn=(0, 38, 0), spine=(0, 22, 0), look=(0, 48, 0), knee_l=(.2, -1, .2), knee_r=(-.2, -1, .2), **low)), (.35, stand(rig, hips=(0, .13, z - .20), turn=(0, 38, 0), spine=(0, 22, 0), look=(0, 46, 0), knee_l=(.2, -1, .2), knee_r=(-.2, -1, .2), **low)), (1.2, stand(rig, spine=(0, -5, 0), look=(0, -22, 0), **up())), (1.6, stand(rig, spine=(8, -5, 0), look=(16, -24, 0), **up(hand_r=(.13, -.24, H - .01)))), (2.1, stand(rig, spine=(8, -5, 0), look=(16, -24, 0), **up(hand_r=(.16, -.24, H + .015)))), (2.7, stand(rig, spine=(-8, -5, 0), look=(-14, -24, 0), **up(hand_l=(-.13, -.24, H - .01)))), (3.2, stand(rig, spine=(-8, -5, 0), look=(-14, -24, 0), **up(hand_l=(-.16, -.24, H + .015)))),
     (3.9, stand(rig, look=(0, 2, 0), **up(hand_l=(.16, -.33, 1.32), hand_r=(-.16, -.33, 1.32), point_l=(-.1, -.4, .9), point_r=(.1, -.4, .9), curl_l=(12, 8), curl_r=(12, 8)))), (4.4, stand(rig, spine=(0, 4, 0), look=(0, 14, 0), **up(hand_l=(.17, -.35, 1.02), hand_r=(-.17, -.35, 1.02), point_l=(-.1, -.7, .5), point_r=(.1, -.7, .5), curl_l=(12, 8), curl_r=(12, 8)))), (5.4, stand(rig, hips=(0, .13, z - .20), turn=(0, 38, 0), spine=(0, 22, 0), look=(0, 48, 0), knee_l=(.2, -1, .2), knee_r=(-.2, -1, .2), **low))], True)

@clip('fix_wheel', True)
def _(rig):  # on one knee before the wheel: the spanner round, back, round, a hand over the brow of the tyre
    f = lambda hx, hz, look=4, tip=16, tw=0, **k: stand(rig, **dict(dict(hips=(-.015, .07, .515), turn=(tw * .4, 7, 0), spine=(tw * .6, 13, 0), look=(look, tip, 0), foot_l=(.135, -.235, rig.ankle), foot_r=(-.115, .455, .190), toes_l=(10, 0), toes_r=(-6, 60), knee_l=(.15, -1, .5), knee_r=(-.1, -.4, -1), hand_l=(.245, -.475, .700), elbow_l=(.9, .3, -.3), point_l=(-.35, -.85, .1), palm_l=(-.35, -.3, -.8), curl_l=(34, 20), hand_r=(hx, -.44, hz), elbow_r=(-.9, .4, -.2), point_r=(.25, -.9, .1), palm_r=(.5, 0, -.85), curl_r=(66, 44)), **k))
    return play([(0, f(-.245, .62)), (.45, f(-.205, .465, tw=5)), (.85, f(-.245, .62)), (1.3, f(-.205, .465, tw=5)), (1.75, f(-.245, .62)), (2.25, f(-.20, .45, tw=6, tip=20)), (2.9, f(-.22, .54, look=14, tip=12)), (3.7, f(-.235, .58, look=16, tip=6, hand_l=(.16, -.47, .800))), (4.6, f(-.245, .62))], True, breathe(.33, 1.3))

@clip('skip_rope', True)
def _(rig):  # one turn of the rope in .56 s; the rope itself is turned by the game (Phase 0: under the feet at .28 s)
    z = rig.hipz; n = 18; T = 1.1333333
    def at(t):
        p = t / T * 2; h = 1.15 * max(0., math.sin(math.pi * (p % 1.))) ** 1.3; w = 2 * math.pi * p; q = lambda sg: (sg * .355, -.075 + .028 * math.cos(w), z + .015 - .028 * math.sin(w)); knee = .05 * (1 - h)
        return stand(rig, hips=(0, .005, z - .02 - knee + .075 * h), spine=(0, 3, 0), look=(0, 3, 0), foot_l=(.07, .0, rig.ankle + .085 * h), foot_r=(-.07, .0, rig.ankle + .085 * h), toes_l=(5, 26 * h), toes_r=(-5, 26 * h), hand_l=q(1), hand_r=q(-1), elbow_l=(.5, 1, -.4), elbow_r=(-.5, 1, -.4), point_l=(.75, -.65, -.05), point_r=(-.75, -.65, -.05), palm_l=(-.4, -.4, -.8), palm_r=(.4, -.4, -.8), curl_l=(58, 38), curl_r=(58, 38))
    return play([(T * i / n, at(T * i / n)) for i in range(n + 1)], True)

@clip('stir', True)
def _(rig):  # a spoon in the pot at stove height, the left hand on the handle, a taste of the air above it
    def g(t, look=20, tip=0): w = 2 * math.pi * t / 1.2; return stand(rig, turn=(-4, 3, 0), spine=(0, 7, 0), look=(-6, look, tip), hand_r=(-.115 + .05 * math.cos(w), -.375 + .042 * math.sin(w), 1.095), elbow_r=(-.8, .3, -.6), point_r=(.25, -.6, -.7), palm_r=(.8, -.3, -.2), curl_r=(54, 38), hand_l=(.165, -.33, 1.0), elbow_l=(.8, .4, -.6), point_l=(-.35, -.9, 0), palm_l=(-.2, .1, -1), curl_l=(56, 34))
    return play([(i * .15, g(i * .15, 20 - 14 * max(0, math.sin(math.pi * (i * .15 - 2.4) / 1.2)) * (2.4 <= i * .15 <= 3.6))) for i in range(33)], True, breathe())

@clip('unlock')
def _(rig):  # the key out of the pocket, into the lock at knob height, half a turn, the door pushed with the palm
    z = rig.hipz; f = lambda **k: stand(rig, **k); lock = lambda y, roll: dict(hand_r=(-.125, -.375 - y, 1.0), elbow_r=(-.7, .5, -.7), point_r=(.1, -1, 0), palm_r=(1 - roll, 0, -roll), curl_r=(58, 44))
    return play([(0, f()), (.45, f(look=(-8, 16, 0), hand_r=(-.205, -.075, z - .03), elbow_r=(-.6, 1, 0), point_r=(.1, -.45, -.9), palm_r=(1, 0, 0), curl_r=(30, 20))), (.75, f(look=(-8, 16, 0), hand_r=(-.205, -.09, z - .06), elbow_r=(-.6, 1, 0), point_r=(.1, -.45, -.9), palm_r=(1, 0, 0), curl_r=(44, 34))), (1.25, f(spine=(0, 5, 0), look=(-6, 22, 0), **lock(0, .1))), (1.5, f(spine=(0, 6, 0), look=(-6, 23, 0), **lock(.045, .1))), (1.95, f(spine=(0, 6, 0), look=(-6, 22, 0), **lock(.045, .85))), (2.4, f(spine=(0, 4, 0), look=(0, 6, 0), hand_r=(-.13, -.47, 1.14), elbow_r=(-.8, .3, -.6), point_r=(.1, -.62, .78), palm_r=(0, -.75, -.6), curl_r=(12, 8))), (3.1, f())])

@clip('cuffed_sit', True)
def _(rig):  # hands behind the back, bent forward because the chair back is in the way, a look at whoever guards the door
    f = lambda look, tip=12, bow=0: sat(rig, turn=(0, 8, 0), spine=(0, 13 + bow, 0), look=(look, tip, 0), drop=(4, 4), shrug=(-12, -12), hand_l=(.045, .205, .66), hand_r=(-.045, .215, .69), elbow_l=(1, .5, .2), elbow_r=(-1, .5, .2), point_l=(-.35, .3, -.9), point_r=(.35, .3, -.9), palm_l=(.2, .9, .2), palm_r=(-.2, .9, .2), curl_l=(34, 20), curl_r=(34, 20))
    return play([(0, f(0)), (2.4, f(-3, 20, 3)), (3.6, f(26, 4)), (5.2, f(24, 5)), (6.4, f(-4, 18, 2)), (8, f(0))], True, breathe(.27, 1.2))

@clip('count', True)
def _(rig):  # bills from the left hand on to the counter, one by one, a thumb wetted now and then
    e = rig.pos['eye_l'][2] - .125; f = lambda **k: stand(rig, **dict(dict(spine=(0, 9, 0), look=(4, 25, 0), hand_l=(.10, -.30, 1.10), elbow_l=(.8, .3, -.8), point_l=(-.5, -.75, .15), palm_l=(-.1, .3, .95), curl_l=(40, 18), curl_r=(44, 34), elbow_r=(-.8, .3, -.7), palm_r=(.5, .1, -.85), point_r=(.5, -.8, -.05)), **k)); take = dict(hand_r=(-.035, -.315, 1.145)); down = dict(hand_r=(-.135, -.40, 1.045)); K = []
    for i in range(5): K += [(i * .62, f(**take)), (i * .62 + .33, f(**down))]
    return play(K + [(3.1, f(**take)), (3.55, f(look=(0, 14, 0), hand_r=(-.085, -.215, e), elbow_r=(-.8, -.1, -.9), point_r=(.45, -.05, .85), palm_r=(.5, .8, 0))), (4.0, f(**take))], True, breathe())

@clip('sketch', True)
def _(rig):  # a pad on the left forearm, quick strokes, a long look at what is drawn
    f = lambda x, z, look=(6, 27, 0), **k: stand(rig, **dict(dict(spine=(0, 6, 0), look=look, hand_l=(.02, -.315, 1.165), elbow_l=(.9, .2, -.6), point_l=(-.85, -.45, .1), palm_l=(-.1, .2, .95), curl_l=(34, 16), hand_r=(x, -.335, z), elbow_r=(-.8, .2, -.7), point_r=(.6, -.65, -.1), palm_r=(.4, .3, -.85), curl_r=(54, 42)), **k))
    return play([(0, f(-.055, 1.235)), (.3, f(-.02, 1.245)), (.55, f(-.06, 1.225)), (.85, f(-.015, 1.235)), (1.15, f(-.05, 1.215)), (1.5, f(-.09, 1.20, (-16, -2, 0))), (3.1, f(-.09, 1.20, (-13, -1, 2))), (3.5, f(-.04, 1.24)), (3.8, f(-.015, 1.225)), (4.2, f(-.06, 1.23)), (4.6, f(-.055, 1.235))], True, breathe())

def props(kit, dst):
    """What goes into the hands: plain, small, one origin rule. Z runs along what the fist holds, to the side of the thumb; X is ahead of the knuckles. Two-handed things lie between the two palms, X from the right one to the left."""
    import bpy
    M = kit.material; wood = M('acts_wood', (.36, .22, .11), .72); straw = M('acts_straw', (.52, .38, .16), .9); paper = M('acts_paper', (.62, .59, .50), .9); ink = M('acts_ink', (.10, .10, .10), .9); steel = M('acts_steel', (.35, .35, .36), .42, 1.); cloth = M('acts_cloth', (.62, .62, .64), .95); rope = M('acts_rope', (.40, .31, .19), .95); bone = M('acts_bone', (.70, .66, .55), .45)
    def rod(p, q, r, mat, n=10, r2=None):
        p, q = A(p), A(q); d = anim.nrm(q - p); u = anim.nrm(np.cross(d, (0, 1, 0) if abs(d[1]) < .9 else (1, 0, 0))); v = np.cross(d, u); c = [(math.cos(2 * math.pi * i / n), math.sin(2 * math.pi * i / n)) for i in range(n)]; R = r if r2 is None else r2
        V = [tuple(p + (u * a + v * b) * r) for a, b in c] + [tuple(q + (u * a + v * b) * R) for a, b in c]; return kit.mesh('r', V, [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)] + [tuple(range(n))[::-1], tuple(range(n, 2 * n))], mat)
    def box(c, s, mat): x, y, z = c; a, b, h = (q / 2 for q in s); V = [(x + i * a, y + j * b, z + k * h) for i in (-1, 1) for j in (-1, 1) for k in (-1, 1)]; return kit.mesh('b', V, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], mat, False)
    def save(name, objs): f = os.path.join(dst, name + '.glb'); kit.select(objs); bpy.ops.export_scene.gltf(filepath=f, export_format='GLB', use_selection=True, export_yup=True, export_apply=True); print('PROP', name, os.path.getsize(f) // 1024, 'KB'); [bpy.data.objects.remove(o) for o in objs]
    # broom: origin at the upper hand, the stick runs down along -Z, straw from 1.02 to 1.32 m below
    fan = [rod((x * .25, .012 * ((i * 7) % 3 - 1), -1.0), (x, .035 * ((i * 5) % 3 - 1), -1.30 - .02 * ((i * 3) % 4)), .0045, straw, 4) for i, x in enumerate(np.linspace(-.115, .115, 34))]; save('act_broom', [rod((0, 0, .10), (0, 0, -1.02), .0125, wood), rod((0, 0, -.96), (0, 0, -1.10), .022, straw, 10, .045)] + fan)
    # an open newspaper, X from hand to hand .43 m, Z up the page, print on both sides
    P = []
    for sx in (-1, 1):
        n = 5; X = [sx * .215 * i / n for i in range(n + 1)]; Y = [-.030 * (1 - abs(x) / .215) ** 2 for x in X]; V = [(x, y, z) for x, y in zip(X, Y) for z in (-.24, .24)]; P.append(kit.mesh('p', V, [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(n)], paper))
        for side in (-1, 1): P += [box((sx * (.035 + .045 * c), -.030 * (1 - (.035 + .045 * c) / .215) ** 2 + side * .0016, .02 - .012 * (c % 2)), (.036, .0006, .37), M('acts_print', (.33, .32, .29), .9)) for c in range(4)] + [box((sx * .105, -.0085 + side * .0022, .222), (.17, .0006, .020), ink)]
    save('act_paper', P)
    save('act_fan', [rod((0, 0, -.06), (0, 0, .10), .006, wood, 6), kit.mesh('f', [(0, .002, .08)] + [(.115 * math.sin(a), .002, .19 + .105 * -math.cos(a)) for a in np.linspace(0, 2 * math.pi, 21)[:-1]], [tuple(range(1, 21))], paper), kit.mesh('g', [(.115 * math.sin(a), -.002, .19 + .105 * -math.cos(a)) for a in np.linspace(0, 2 * math.pi, 21)[:-1]], [tuple(range(20))[::-1]], paper)])
    save('act_spanner', [rod((0, 0, -.05), (0, 0, .19), .007, steel, 6), box((0, 0, .205), (.040, .012, .034), steel), box((.013, 0, .228), (.012, .012, .022), steel), box((-.013, 0, .228), (.012, .012, .022), steel)])
    save('act_tile', [box((.02, 0, .01), (.024, .009, .048), bone)])
    save('act_spoon', [rod((0, 0, .08), (0, 0, -.20), .006, wood, 6), box((0, 0, -.225), (.045, .012, .06), wood)])
    save('act_needlework', [kit.mesh('c', [(.065 * i - .10, .022 * math.sin(i * 1.9 + j * 1.3) - .02 * j, -.055 * j) for i in range(4) for j in range(4)], [(4 * i + j, 4 * i + j + 1, 4 * i + j + 5, 4 * i + j + 4) for i in range(3) for j in range(3)], M('acts_mending', (.30, .34, .42), .95))])
    # a washing line of its own: two posts 3 m apart, the line at 1.80 m, sheets on both sides, a towel in the middle whose corners are where hang_line pins them
    hung = lambda x0, x1, l, mat, n=6: kit.mesh('h', [(x0 + (x1 - x0) * i / n, .018 * math.sin(i * 1.9) * (j > 0) + .010 * j * math.sin(i * .9 + 1), 1.79 - .02 * math.cos(x0 + i) * 0 - l * j / 4) for i in range(n + 1) for j in range(5)], [(5 * i + j, 5 * i + j + 1, 5 * i + j + 6, 5 * i + j + 5) for i in range(n) for j in range(4)], mat)
    save('act_line', [rod((x, 0, 0), (x, 0, 1.90), .034, wood, 8) for x in (-1.5, 1.5)] + [rod((-1.5, 0, 1.80), (1.5, 0, 1.80), .004, rope, 5), hung(-1.32, -.42, .92, cloth), hung(.40, 1.02, .58, M('acts_mending', (.30, .34, .42), .95)), hung(1.10, 1.36, .40, cloth), hung(-.225, .225, .52, cloth)])
    # the rope hangs in an arc from hand to hand: X from hand to hand .80 m, the belly .96 m along -Z; the game turns it round X
    n = 22; C = [(.40 * math.cos(math.pi * (1 - i / n)) * (1 + .18 * math.sin(math.pi * i / n)), 0, -.99 * math.sin(math.pi * i / n) ** .8) for i in range(n + 1)]; save('act_rope', [rod(C[i], C[i + 1], .0045, rope, 5) for i in range(n)])
    tub = [rod((0, 0, 0), (0, 0, .30), .27, steel, 20, .31), rod((0, 0, .27), (0, 0, .275), .285, M('acts_suds', (.75, .76, .78), .35), 20)]; board = box((0, -.06, .43), (.32, .02, .56), wood); board.rotation_euler = (.38, 0, 0); save('act_tub', tub + [board] + [box((x, .0, -.05), (.05, .5, .10), wood) for x in (-.2, .2)])

def bake(name, rig): anim.CLIPS[name] = CLIPS[name]; return anim.bake(name, rig)

if __name__ == '__main__':
    names = sys.argv[2].split(',') if len(sys.argv) > 2 else list(CLIPS)
    if sys.argv[1:2] == ['props']:
        import kit; kit.reset(); dst = os.path.join(os.environ.get('BC_ART_ROOT', kit.ROOT), 'unreal', 'BonnieClyde', 'SourceArt', 'people'); os.makedirs(dst, exist_ok=True); props(kit, dst)
    if sys.argv[1:2] == ['build']:
        import bpy, kit, base, finish
        dst = os.path.join(os.environ.get('BC_ART_ROOT', kit.ROOT), 'unreal', 'BonnieClyde', 'SourceArt', 'people', 'anim'); os.makedirs(dst, exist_ok=True)
        s = kit.reset(); s.render.fps = anim.FPS; p = base.person(dict(sex='male', age=30), {}, 1.75); rg = anim.Rig(p); arm = finish.rig(p); arm.name = 'people'
        o = kit.mesh('body', [(0, 0, .9), (.01, 0, .9), (0, 0, .91)], [(0, 1, 2)], kit.material('none')); g = o.vertex_groups.new(name='hips'); g.add([0, 1, 2], 1, 'REPLACE'); o.parent = arm; m = o.modifiers.new('a', 'ARMATURE'); m.object = arm
        path = os.path.join(dst, 'clips.json'); info = json.load(open(path)) if os.path.exists(path) else {}
        for n in names:
            Q, H, loop = bake(n, rg); a = anim.action(arm, n, Q, H); s.frame_start, s.frame_end = 1, len(H); kit.select([arm, o]); f = os.path.join(dst, n + '.glb')
            bpy.ops.export_scene.gltf(filepath=f, export_format='GLB', use_selection=True, export_yup=True, export_animations=True, export_animation_mode='ACTIVE_ACTIONS', export_nla_strips_merged_animation_name=n, export_frame_range=True, export_force_sampling=True, export_def_bones=False, export_skins=True, export_optimize_animation_size=False)
            arm.animation_data.action = None; bpy.data.actions.remove(a); info[n] = dict(speed=0, cycles=1, seconds=round((len(H) - 1) / anim.FPS, 3), loop=loop, hips=94.1); print('CLIP', n, len(H), 'frames', os.path.getsize(f) // 1024, 'KB')
        json.dump(info, open(path, 'w'), indent=1)
