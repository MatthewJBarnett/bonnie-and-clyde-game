"""Contact sheet of textures: sheet.py <out> <pattern> ..."""
import sys, glob, os
from PIL import Image, ImageDraw
R = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); T = R + '/unreal/BonnieClyde/SourceArt/nature/textures/'
L = sorted(sum((glob.glob(T + p) for p in sys.argv[2:]), [])); im = Image.new('RGB', (5 * 400, ((len(L) + 4) // 5) * 400))
for i, f in enumerate(L): im.paste(Image.open(f).convert('RGB').resize((400, 400), 3), (i % 5 * 400, i // 5 * 400)); ImageDraw.Draw(im).text((i % 5 * 400 + 5, i // 5 * 400 + 5), os.path.basename(f), fill='red')
im.save(R + f'/shots/blender/nature_{sys.argv[1]}.png')
