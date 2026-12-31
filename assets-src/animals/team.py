"""tools/blender.sh assets-src/animals/team.py walk 9 horse_bay,horse_grey view,view name : opens the finished files as another program does, hitches two animals to the wagon and renders them.
Needs SourceArt/animals (build.py) and SourceArt/vehicles/wagon.glb (assets-src/vehicles/trucks.py wagon). Prints how far the ends of traces and reins are from their places."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, kit, clay, mathutils, numpy as np
V = mathutils.Vector; SA = os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt'); FIX = []; FORWARD = 1.22
VIEWS = {'behind': (118, 12, 7.0, (.3, -2.6, 1.15), 1.6), 'left': (68, 7, 9.5, (0, -2.0, 1.05), 1.9), 'frontleft': (32, 9, 9.5, (0, -2.2, 1.05), 1.6), 'driver': (192, 24, 7.0, (0, -2.4, 1.2), 1.5), 'above': (90, 60, 10.5, (0, -1.6, .8), 1.7), 'close': (50, 8, 5.0, (0, -3.3, 1.25), 1.6)}
def load(f):
    old = set(bpy.data.objects); acts = set(bpy.data.actions); bpy.ops.import_scene.gltf(filepath=f); new = [o for o in bpy.data.objects if o not in old]; return new, [a for a in bpy.data.actions if a not in acts]
def place(name, at, clip, frame):
    new, acts = load(os.path.join(SA, 'animals', name + '.glb')); arm = next(o for o in new if o.type == 'ARMATURE'); print('FILE', name, len(arm.data.bones), 'bones', sorted(a.name for a in acts)); act = next(a for a in acts if a.name.split('.')[0] == clip or a.name.startswith(clip + '_')); arm.animation_data_create()
    for t in list(arm.animation_data.nla_tracks): arm.animation_data.nla_tracks.remove(t)
    arm.animation_data.action = act; arm.animation_data.action_slot = act.slots[0]; arm.location = V(at); return arm
if __name__ == '__main__':
    clip, frame, names, views, out = sys.argv[1], int(sys.argv[2]), sys.argv[3].split(','), sys.argv[4].split(','), sys.argv[5]; s = clay.scene(day=True); s.render.fps = 30; w, _ = load(os.path.join(SA, 'vehicles', 'wagon.glb')); by = {o.name: o for o in w}; bpy.context.view_layer.update(); arms = []
    for o in w: o.hide_render = o.name.startswith(('UCX', 'chains'))
    for n, h in zip(names, ('hitch_l', 'hitch_r')): p = by[h].matrix_world.translation; arms.append((h, p.copy(), place(n, (p.x, p.y - FORWARD, 0), clip, frame)))
    y, _ = load(os.path.join(SA, 'animals', 'neck_yoke.glb')); y[0].location = V((0, -4.12, .725))
    seat = by['seat_0'].matrix_world.translation; s.frame_set(frame + 1 if False else frame); bpy.context.view_layer.update()
    for h, p, a in arms: # as the game has to do it: rein ends into the hands of the driver, the middle halfway to the hames
        for sd, m in (('_l', 1), ('_r', -1)):
            hand = seat + V((m * .09, -.42, .30)); hame = a.matrix_world @ a.pose.bones['neck1'].head + V((m * .20, .05, .12)); mid = (hand + hame) / 2 - V((0, 0, .06))
            for b, q in (('rein_hand' + sd, hand), ('rein_mid' + sd, mid)): pb = a.pose.bones[b]; M = pb.matrix.copy(); M.translation = a.matrix_world.inverted() @ q; FIX.append((a, b, M))
    for a, b, M in FIX: # the clip would move them again, so they get their own small constraint
        e = bpy.data.objects.new('hold_' + b, None); s.collection.objects.link(e); e.matrix_world = a.matrix_world @ M; c = a.pose.bones[b].constraints.new('COPY_LOCATION'); c.target = e
    bpy.context.view_layer.update()
    for h, p, a in arms:
        for sd, m in (('_l', 1), ('_r', -1)): t = a.matrix_world @ a.pose.bones['trace' + sd].head; r = a.matrix_world @ a.pose.bones['rein_hand' + sd].head; print(h, 'trace' + sd, [round(v, 2) for v in t], 'wanted', [round(p.x + m * .39, 2), round(p.y, 2), round(p.z, 2)], '| rein end to seat', [round(v, 2) for v in r - seat])
    clay.shoot(views, os.path.join(kit.ROOT, 'shots', 'blender', out), int(os.environ.get('W', 560)), 24, table=VIEWS)
