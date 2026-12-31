"""Short acts on the shared skeleton, posed with the functions of assets-src/cast/anim.py (which stays contributor 2's file).
tools/blender.sh assets-src/people/acts.py build [clip,clip]   to SourceArt/people/anim/<clip>.glb and clips.json; BC_ART_ROOT when SourceArt is in another checkout
python3 assets-src/people/acts.py check                          without Blender: do the two hands meet, do the feet stay
help_up and helped_up are one scene: the two stand 0.95 m apart, face each other and start in the same moment; their right hands meet half way."""
import sys, os, json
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
    m = rig.pos['eye_l'][2] - .075; z = rig.hipz; S = lambda **k: stand(rig, **k); box = dict(hand_l=(.075, -.235, 1.165), elbow_l=(.8, .1, -.9), point_l=(-.75, -.65, .1), palm_l=(-.3, .3, .9), curl_l=(58, 34)); lit = dict(spine=(0, 9, 0), look=(0, 21, 0), hand_l=(.085, -.185, m - .055), elbow_l=(.75, -.1, -1), point_l=(-.45, -.25, .85), palm_l=(-.75, .60, -.1), curl_l=(44, 26), hand_r=(-.085, -.190, m - .060), elbow_r=(-.75, -.1, -1), point_r=(.45, -.25, .85), palm_r=(.75, .60, -.1), curl_r=(50, 40))
    to_mouth = dict(hand_r=(-.075, -.155, m - .085), elbow_r=(-.7, -.1, -1), point_r=(.40, .05, .9), palm_r=(.5, .8, 0), curl_r=(42, 34))
    return play([(0., S()), (.55, S(look=(6, 16, 0), hand_r=(-.01, -.185, 1.235), elbow_r=(-.8, .1, -.8), point_r=(.8, .15, .45), palm_r=(.2, 1, .1), curl_r=(38, 30))), (1.05, S(look=(0, 6, 0), **to_mouth)), (1.2, S(look=(0, 5, 0), **to_mouth)),
     (1.75, S(look=(4, 20, 0), hand_r=(-.095, -.255, 1.150), elbow_r=(-.8, .1, -.9), point_r=(.7, -.6, .1), palm_r=(.3, .3, -.9), curl_r=(56, 40), **box)), (2.05, S(look=(4, 22, 0), hand_r=(-.055, -.265, 1.175), elbow_r=(-.8, .1, -.9), point_r=(.7, -.6, .1), palm_r=(.3, .3, -.9), curl_r=(56, 40), **box)),
     (2.2, S(look=(2, 20, 0), hand_r=(-.165, -.290, 1.215), elbow_r=(-.8, .1, -.8), point_r=(.45, -.6, .5), palm_r=(.6, .2, -.6), curl_r=(56, 40), **box)), (2.65, S(**lit)), (3.2, S(**dict(lit, look=(0, 23, 0)))), (3.42, S(**dict(lit, spine=(0, 3, 0), look=(0, 6, 0)))),
     (3.65, S(look=(-6, 2, 0), hand_l=(.10, -.20, m - .16), elbow_l=(.75, 0, -1), point_l=(-.35, -.2, .9), palm_l=(-.8, .5, 0), curl_l=(40, 24), hand_r=(-.245, -.255, 1.205), elbow_r=(-.6, .5, -.8), point_r=(-.1, -.9, .3), palm_r=(1, .1, -.2), curl_r=(54, 40))),
     (3.75, S(look=(-6, 3, 0), hand_l=(.16, -.17, 1.22), elbow_l=(.5, .5, -1), point_l=(-.1, -.6, .4), curl_l=(34, 22), hand_r=(-.255, -.235, 1.115), elbow_r=(-.5, .7, -.8), point_r=(-.1, -.95, -.2), palm_r=(1, .1, -.2), curl_r=(54, 40))), (3.86, S(hand_l=(.21, -.11, 1.06), hand_r=(-.255, -.250, 1.175), elbow_r=(-.5, .7, -.8), point_r=(-.1, -.95, .2), palm_r=(1, .1, -.2), curl_r=(54, 40))), (4.4, S(look=(5, -3, 0)))])

@clip('help_up')
def _(rig):  # the one who stands: a lunge, the hand down, weight back, the other hand under the arm
    z = rig.hipz; a = rig.ankle; low = dict(foot_l=(.13, -.20, a), foot_r=(-.14, .24, a), toes_l=(8, 0), toes_r=(-22, 0))
    return play([(0., stand(rig, foot_l=(.12, -.06, a), foot_r=(-.12, .10, a))), (.3, stand(rig, hips=(-.01, .10, z - .135), turn=(0, 28, 0), spine=(4, 20, 0), look=(0, 34, 0), hand_l=(.20, -.24, .62), elbow_l=(.8, .3, .2), point_l=(-.1, -.5, -.8), palm_l=(-.3, .6, -.6), **low, **grip(.76))),
     (.5, stand(rig, hips=(-.01, .11, z - .145), turn=(0, 27, 0), spine=(4, 20, 0), look=(0, 33, 0), hand_l=(.20, -.24, .62), elbow_l=(.8, .3, .2), point_l=(-.1, -.5, -.8), palm_l=(-.3, .6, -.6), **low, **grip(.80))), (.95, stand(rig, hips=(-.01, .25, z - .125), turn=(0, 9, 0), spine=(2, 8, 0), look=(0, 20, 0), hand_l=(.24, -.36, .98), elbow_l=(.8, .3, -.5), point_l=(-.2, -1, 0), palm_l=(-.7, 0, .7), curl_l=(30, 18), **low, **grip(.94))),
     (1.35, stand(rig, hips=(0, .13, z - .04), turn=(0, 4, 0), spine=(0, 4, 0), look=(0, 6, 0), hand_l=(.22, -.50, 1.20), elbow_l=(.8, .2, -.6), point_l=(-.35, -1, .1), palm_l=(-.8, .1, .2), curl_l=(34, 20), **low, **grip(1.07))), (1.6, stand(rig, hips=(0, .06, z - .025), spine=(0, 3, 0), look=(0, 3, 0), hand_l=(.22, -.48, 1.24), elbow_l=(.8, .2, -.6), point_l=(-.35, -1, .1), palm_l=(-.8, .1, .2), curl_l=(34, 20), foot_l=(.12, -.10, a), foot_r=(-.13, .14, a), toes_l=(8, 0), toes_r=(-14, 0), **grip(1.09))), (2.0, stand(rig, foot_l=(.12, -.06, a), foot_r=(-.12, .10, a)))])

@clip('helped_up')
def _(rig):  # the one on the ground: sits up on the left hand, is pulled over the feet, sways once
    z = rig.hipz; a = rig.ankle; feet = dict(foot_l=(.13, -.17, a), foot_r=(-.13, -.10, a), toes_l=(10, 0), toes_r=(-10, 0), knee_l=(.25, -1, .5), knee_r=(-.25, -1, .5))
    return play([(0., stand(rig, hips=(.02, .46, .125), turn=(4, -30, 0), spine=(0, 14, 0), look=(0, -4, 0), hand_l=(.32, .66, .06), elbow_l=(.5, 1, .2), point_l=(.3, .8, -.1), palm_l=(0, .1, -1), curl_l=(10, 6), **feet, **dict(grip(.70), hand_r=(-.10, -.12, .60)))), (.3, stand(rig, hips=(.01, .43, .135), turn=(2, -14, 0), spine=(0, 22, 0), look=(0, -16, 0), hand_l=(.32, .62, .06), elbow_l=(.5, 1, .2), point_l=(.3, .8, -.1), palm_l=(0, .1, -1), curl_l=(10, 6), **feet, **dict(grip(.76), hand_r=(.012, MEET + .10, .72)))),
     (.5, stand(rig, hips=(.01, .40, .165), turn=(0, 2, 0), spine=(0, 26, 0), look=(0, -8, 0), hand_l=(.32, .56, .09), elbow_l=(.5, 1, .2), point_l=(.3, .8, -.2), palm_l=(0, .1, -1), curl_l=(10, 6), **feet, **grip(.80))), (.95, stand(rig, hips=(0, .19, .46), turn=(0, 34, 0), spine=(0, 24, 0), look=(0, 6, 0), hand_l=(.30, -.02, .46), elbow_l=(.7, .7, 0), point_l=(0, -.6, -.7), palm_l=(-.6, .2, -.6), **feet, **grip(.94))),
     (1.35, stand(rig, hips=(.01, .00, z - .115), turn=(0, 15, -3), spine=(0, 14, 0), look=(0, 12, 0), hand_l=(.30, -.16, .86), elbow_l=(.6, .8, 0), **feet, **grip(1.07))), (1.6, stand(rig, hips=(-.02, -.05, z - .03), turn=(0, 4, 3), spine=(0, 5, 0), look=(0, 3, 0), hand_l=(.28, -.09, .84), **dict(feet, foot_l=(.12, -.08, a + .02), foot_r=(-.12, -.10, a)), **grip(1.09))), (2.0, stand(rig, hips=(.005, .0, z - .015), foot_l=(.105, .01, a), foot_r=(-.105, -.01, a)))])

def bake(name, rig): anim.CLIPS[name] = CLIPS[name]; return anim.bake(name, rig)

if __name__ == '__main__':
    names = sys.argv[2].split(',') if len(sys.argv) > 2 else list(CLIPS)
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
