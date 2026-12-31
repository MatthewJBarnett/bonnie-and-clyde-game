"""tools/blender.sh assets-src/animals/film.py bay walk 8 side name : frames of a clip side by side, in clay (or COLOR=1) -> shots/blender/<name>.jpg"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, bpy, kit, clay, coat, rig, clips, build, look
def film(kind, clip, frames, view, out, w=360, color=False, level=0, cols=4):
    from PIL import Image
    parts = build.assemble(kind, level); J = build.joints(kind); R, T, sp, loop = clips.bake(J)[0][clip]; ims = []; px = build.pictures(kind, level) if color else None
    for k in frames:
        clay.scene(day=color); q = os.path.join(kit.ROOT, 'shots', 'blender', 'film_tmp'); mats = {}
        for n, P, N, F, uv, W, m in parts:
            if m == 'hair' and not color and n == 'feather': continue
            if m not in mats: mats[m] = look.material(f'{kind}_{m}', px[m]) if color else kit.material(m, dict(hide=(.42, .41, .39), hair=(.10, .09, .08), eye=(.02, .02, .02), harness=(.09, .05, .03))[m], .6)
            o = clay.show(n, clips.bend(P, W, J, R[k], T[k]), F, mats[m]); look.lay(o, uv)
        clay.shoot([view], q, w, 12); ims.append(Image.open(q + '.jpg').copy())
    r = -(-len(ims) // cols); S = Image.new('RGB', (ims[0].width * cols, ims[0].height * r)); [S.paste(i, (j % cols * i.width, j // cols * i.height)) for j, i in enumerate(ims)]; S.save(os.path.join(kit.ROOT, 'shots', 'blender', out + '.jpg'), quality=90)
if __name__ == '__main__':
    kind, clip, n, view, out = sys.argv[1:6]; coat.low(22000); fr = clips.CLIPS[clip][0]; frames = [int(x) for x in n.split('-')] if '-' in n else [int(round(i * (fr if clips.CLIPS[clip][3] else fr) / int(n))) for i in range(int(n))]; film(kind, clip, frames, view, out, int(os.environ.get('W', 360)), bool(os.environ.get('COLOR')))
