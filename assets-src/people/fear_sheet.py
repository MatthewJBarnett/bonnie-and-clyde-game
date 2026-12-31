"""Everybody who is afraid, on one picture: docs/unreal/shots/art/fear_and_counter.jpg
BC_ART_ROOT=<checkout with SourceArt> tools/blender.sh assets-src/people/fear_sheet.py <out.jpg> [row]"""
import sys, os, math
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.join(HERE, '..', 'cast'), os.path.join(HERE, '..', 'lib')]
import bpy, kit, studio, check, pose_file, numpy as np
from mathutils import Vector as V, Matrix
from PIL import Image, ImageDraw, ImageFont
check.ART = os.path.join(pose_file.ART, 'characters')
ROWS = [
    ('A gun in the room', None, [('the start', 'fear_start', .36, 'clerk'), ('hands up', 'hands_up', 1, 'ada_pruitt'), ('half high', 'fear_low', 1, 'dell_harker'), ('behind the head', 'fear_head', 1, 'gus_halloran'), ('has seen a shooting', 'fear_shock', 1, 'hazel_quinn'), ('knows you, hopes it does not show', 'fear_hide', 2.6, 'farmer_2')]),
    ('From the chair, and down', 'chair', [('stays seated', 'sit_fear', 1, 'effie_maddox'), ('up, 1', 'sit_rise', .45, 'eli_greer'), ('up, 2', 'sit_rise', .72, 'eli_greer'), ('down before it', 'sit_drop', .80, 'dot_kimball'), ('down', 'cower', 1, 'farmer'), ('on the floor', 'fear_floor', 1, 'drifter')]),
    ('Behind the counter', 'counter', [('hands on the counter', 'fear_counter', 1, 'clerk_2'), ('toward the alarm, 1.4 s', 'counter_alarm', 1.4, 'clerk'), ('2.6 s: there', 'counter_alarm', 2.6, 'clerk'), ('the drawer', 'counter_drawer', 1.2, 'banker_2'), ('notes', 'counter_notes', 1.2, 'banker_2'), ('across with the bag', 'counter_bag', 1.0, 'dell_harker')]),
]
GAP = 1.3
def thing(name, at, turn):
    old = set(bpy.context.scene.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(pose_file.ART, name + '.glb')); m = Matrix.Translation(at) @ Matrix.Rotation(math.radians(turn), 4, 'Z')
    for o in [o for o in bpy.context.scene.objects if o not in old]:
        if o.name.startswith('UCX') or '_lod' in o.name.lower(): o.hide_render = True
        if o.parent is None: o.matrix_world = m @ o.matrix_world
def row(what, jobs, out):
    s = kit.reset(); studio.setup(s); turn = 0 if what == 'counter' else 32
    for i, (_, n, t, who) in enumerate(jobs):
        a = check.Actor(who, 'rest'); pose_file.from_file(a, who, n, t); x = (i - (len(jobs) - 1) / 2) * GAP; go = 0.
        if n.startswith('sit_'):
            thing('furniture/chair_kitchen', V((x, 0, 0)), turn); q = min(1, max(0, (t - .30) / .75)); go = .55 * q * q * (3 - 2 * q) if n != 'sit_fear' else 0.
        r = math.radians(turn); a.arm.rotation_mode = 'XYZ'; a.arm.rotation_euler.z += r; a.arm.location += V((x + math.sin(r) * go, -math.cos(r) * go, 0)); bpy.context.view_layer.update()
        if hasattr(a, 'hat'): a.hat.matrix_world = a.arm.matrix_world @ a.arm.pose.bones['hat'].matrix @ Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, -1, 0, 0), (0, 0, 0, 1)))
    W = len(jobs) * GAP + .2
    if what == 'counter': [thing('furniture/counter_shop', V((-W / 2 + .9 + k * 1.86, -.825, 0)), 0) for k in range(int(W / 1.86) + 1)]
    check.skins()
    for o in list(bpy.data.objects): # the little stage of the portraits is too narrow
        if o.type == 'MESH' and any(w in o.name.lower() for w in ('stage', 'floor', 'back', 'cyc')) and o.parent is None: o.scale.x *= 4; o.scale.y *= 2.5
    for l, e in (('key', 420), ('fill', 150), ('rim', 300)): q = bpy.data.objects[l]; q.location = q.location * 2.; q.data.energy = e; q.data.size = 4; q.rotation_euler = (V((0, 0, .9)) - q.location).to_track_quat('-Z', 'Y').to_euler()
    c = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); s.collection.objects.link(c); s.camera = c; c.data.type = 'ORTHO'; c.data.ortho_scale = W; c.location = (0, -6.3, 3.4 if what == 'counter' else 2.1); c.rotation_euler = (V((0, -.2, .98)) - c.location).to_track_quat('-Z', 'Y').to_euler()
    s.render.resolution_x = 1920; s.render.resolution_y = int(1920 * 2.35 / W); s.cycles.samples = int(os.environ.get('SAMPLES', 20)); s.render.filepath = out; bpy.ops.render.render(write_still=True)
out = os.path.abspath(sys.argv[1]); rows = [ROWS[int(sys.argv[2])]] if len(sys.argv) > 2 else ROWS; parts = []
F = next((p for p in ('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', '/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf') if os.path.exists(p)), None); font = lambda z: ImageFont.truetype(F, z) if F else ImageFont.load_default()
for title, what, jobs in rows:
    f = out.rsplit('.', 1)[0] + '_part.png'; row(what, jobs, f); im = Image.open(f).convert('RGB'); os.remove(f); w, h = im.size; t = Image.new('RGB', (w, h + 74), (28, 26, 24)); t.paste(im, (0, 40)); d = ImageDraw.Draw(t); d.text((16, 8), title, (236, 224, 200), font(22))
    for i, j in enumerate(jobs): d.text(((i + .5) * w / len(jobs), h + 47), j[0], (206, 196, 178), font(16), anchor='ma')
    parts.append(t)
sheet = Image.new('RGB', (parts[0].width, sum(p.height for p in parts))); y = 0
for p in parts: sheet.paste(p, (0, y)); y += p.height
sheet.save(out, quality=88); print('SHEET', out, sheet.size)
