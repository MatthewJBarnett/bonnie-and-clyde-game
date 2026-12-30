"""Contact sheet of previews: sheet.py out.png name name ..."""
import sys, os
from PIL import Image, ImageDraw
R = os.path.join(os.path.dirname(__file__), '..', '..', 'shots', 'blender'); n = sys.argv[2:]; c = min(3, len(n)); im = Image.new('RGB', (640 * c, 520 * ((len(n) + c - 1) // c)))
for i, x in enumerate(n):
    f = f'{R}/prop_{x}.png' if os.path.exists(f'{R}/prop_{x}.png') else f'{R}/prop_{x}_0.png'
    if os.path.exists(f): im.paste(Image.open(f).convert('RGB').resize((640, 520)), (640 * (i % c), 520 * (i // c)))
    ImageDraw.Draw(im).text((640 * (i % c) + 8, 520 * (i // c) + 6), x, fill=(255, 0, 0))
im.save(sys.argv[1])
