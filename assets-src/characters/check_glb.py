"""Opens finished files the way another program does and looks at them: tools/blender.sh assets-src/characters/check_glb.py <id> [clip] [second] [morph]
Loads SourceArt/characters/<id>/body.glb and one clip into empty Blender, puts the clip on the person, renders shots/blender/characters/check_<id>.png"""
import sys, os; sys.path[:0] = [os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', d) for d in ('lib', 'cast')]
import bpy, kit, studio
S = os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'characters'); who = sys.argv[1]; clip = sys.argv[2] if len(sys.argv) > 2 else 'walk'; sec = float(sys.argv[3]) if len(sys.argv) > 3 else .2; morph = sys.argv[4] if len(sys.argv) > 4 else 'smile'
s = kit.reset(); studio.setup(s); bpy.ops.import_scene.gltf(filepath=os.path.join(S, 'anim', clip + '.glb')); act = bpy.data.actions[0]; print('ACTION', act.name, tuple(act.frame_range)); [bpy.data.objects.remove(o) for o in list(bpy.context.scene.objects) if o.type in ('MESH', 'ARMATURE', 'EMPTY')]
bpy.ops.import_scene.gltf(filepath=os.path.join(S, who, 'body.glb')); arm = next(o for o in s.objects if o.type == 'ARMATURE'); print('BONES', len(arm.data.bones), [b.name for b in arm.data.bones][:3]); arm.animation_data_create().action = act
try: arm.animation_data.action_slot = act.slots[0]
except Exception as e: print('slot', e)
s.render.fps = 30; s.frame_set(int(sec * 24 if False else sec * s.render.fps))
for o in s.objects:
    if o.type == 'MESH' and o.data.shape_keys:
        k = o.data.shape_keys.key_blocks; print('MORPHS', o.name, [x.name for x in k][1:])
        if morph in k: k[morph].value = 1
dg = bpy.context.evaluated_depsgraph_get(); lo = min((o.evaluated_get(dg).matrix_world @ v.co).z for o in s.objects if o.type == 'MESH' and o.name.startswith('outfit') for v in list(o.evaluated_get(dg).data.vertices)[::7]); print('LOWEST', round(lo, 3)); h = arm.data.bones['head'].head_local.z * 1.09
fs = studio.shoot('check_' + who, h, ['full', 'three'], (460, 640), 24, out=os.path.join(kit.ROOT, '.tmp', 'people')); studio.sheet(fs, os.path.join(kit.ROOT, 'shots', 'blender', 'characters', f'check_{who}.png'))
