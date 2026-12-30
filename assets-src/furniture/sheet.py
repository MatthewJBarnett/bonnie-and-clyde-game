"""Contact sheet of previews: python sheet.py out.png pattern ... [--w 750]"""
import sys, glob, os
from PIL import Image, ImageDraw
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'shots', 'blender'); a = sys.argv[1:]; w = 750
if '--w' in a: i = a.index('--w'); w = int(a[i + 1]); del a[i:i + 2]
f = [p for q in a[1:] for p in sorted(glob.glob(os.path.join(R, f'furn_{q}.png')))]; im = [Image.open(p).convert('RGB') for p in f]; n = max(1, 1500 // w); h = int(w * im[0].height / im[0].width); W = Image.new('RGB', (w * n, h * -(-len(im) // n)))
for i, p in enumerate(im): p = p.resize((w, h)); ImageDraw.Draw(p).text((6, 4), os.path.basename(f[i])[5:-4], fill=(255, 255, 0)); W.paste(p, (i % n * w, i // n * h))
W.save(a[0])
