"""Makes a newspaper photograph of a portrait: python3 assets-src/postcards/newsphoto.py <picture> <id> [left top right bottom]   (the crop in pixels, four wide to five high)
Writes Content/Data/UI/p_<id>.png with the screen and the ink of assets-src/ui/pictures.py, which draws these portraits by hand until the ten people are finished. [out=<file>] to try."""
import math, os, sys
import numpy as np
from PIL import Image, ImageFilter
W, H, K = 384, 480, 3
a = [q for q in sys.argv[1:] if not q.startswith('out=')]; out = next((q[4:] for q in sys.argv if q.startswith('out=')), os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'unreal', 'BonnieClyde', 'Content', 'Data', 'UI', 'p_%s.png' % a[1]))
im = Image.open(a[0]).convert('RGB'); im = im.crop([int(v) for v in a[2:6]]) if len(a) > 5 else im
if abs(im.width / im.height - .8) > .02: sys.exit('The crop must be four wide to five high, for example 400 x 500.')
g = np.asarray(im.resize((W * K, H * K), Image.LANCZOS), float) / 255; g = np.where(g > .04045, ((g + .055) / 1.055) ** 2.4, g / 12.92) @ [.06, .52, .42]   # film of those years hardly saw red
lo, hi = np.percentile(g, 1), np.percentile(g, 99); g = np.clip((g - lo) / (hi - lo), 0, 1) ** (1 / 1.75); f = Image.fromarray((g * 255).astype('u1')); b = np.asarray(f.filter(ImageFilter.GaussianBlur(9 * K / 2)), float) / 255
g = np.clip(g + .45 * (g - b), 0, 1); g = .10 + .84 * g; y, x = np.mgrid[:H * K, :W * K]; c = math.cos(math.radians(45)); p = 2.6 * K
s = (np.cos(2 * np.pi * (x + y) * c / p) + np.cos(2 * np.pi * (x - y) * c / p)) / 4 + .5; t = np.clip((g * 1.08 - s * .92 + .10) / .24, 0, 1); t = t * t * (3 - 2 * t)
t = np.asarray(Image.fromarray((t * 255).astype('u1')).resize((W, H), Image.LANCZOS), float)[..., None] / 255; ink, paper = np.array([34., 29, 25]), np.array([216., 205, 178])
Image.fromarray((ink + (paper - ink) * t).astype('u1')).quantize(48).save(out, optimize=True); print(out)
