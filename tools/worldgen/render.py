"""Preview pictures of the generated map, for checking by eye."""
import os
import numpy as np
from PIL import Image, ImageDraw
import geo
def shade(H, cell=1., ex=2.2, az=5.5, alt=.75):
    gz, gx = np.gradient(H, cell); gx = gx * ex; gz = gz * ex; n = 1 / np.sqrt(gx * gx + gz * gz + 1); return np.clip((-gx * np.cos(az) * -1 * np.cos(alt) - gz * np.sin(az) * np.cos(alt) + np.sin(alt)) * n, 0, 1)
STOPS = np.array([[14, 88, 110, 74], [35, 124, 140, 88], [55, 160, 160, 104], [80, 186, 166, 116], [105, 190, 158, 112], [135, 128, 134, 92], [165, 104, 118, 86], [200, 150, 146, 134]], float)
def relief(H): return np.stack([np.interp(H, STOPS[:, 0], STOPS[:, k]) for k in (1, 2, 3)], -1) * (.35 + .85 * shade(H)[..., None])
def save(img, path, size=None): 
    os.makedirs(os.path.dirname(path), exist_ok=True); im = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)); im = im.resize(size, Image.LANCZOS) if size else im; im.save(path); return im
