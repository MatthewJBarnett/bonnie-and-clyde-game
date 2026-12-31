"""Two surfaces for rooms out of the finished ones of SourceArt/materials: beadboard (wainscot of banks, courts and bars) and the marble floor of a bank with its joints.
Until now panelling wore the picture of the oak FLOOR, with the bald patches that feet leave, and marble had no joints. /opt/blender/bin/python room_tex.py"""
import os, sys
import numpy as np
from PIL import Image, ImageFilter
Image.MAX_IMAGE_PIXELS = None
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')); ART = os.path.join(ROOT, 'unreal/BonnieClyde/SourceArt'); OUT = ART + '/buildings/textures'; N = 2048
def pic(n, k, s=N): return np.asarray(Image.open(f'{ART}/materials/{n}/{n}_{k}.jpg').convert('RGB').resize((s, s), Image.LANCZOS), 'f4') / 255
def blur(a, r): f = np.fft.fft2(a); y, x = np.meshgrid(np.fft.fftfreq(a.shape[0]), np.fft.fftfreq(a.shape[1]), indexing='ij'); return np.real(np.fft.ifft2(f * np.exp(-2 * (np.pi * r) ** 2 * (x * x + y * y))))
def noise(r, seed): a = blur(np.random.default_rng(seed).standard_normal((N, N)), r); return (a / a.std()).astype('f4')
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def save(name, col, h, rough, tile, n0=None):
    px = tile / N; dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / (2 * px); dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / (2 * px); n = np.stack([-dx, -dy, np.ones_like(h)], -1)
    if n0 is not None: n[..., :2] += (n0[..., :2] * 2 - 1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True); ao = np.clip(1 - np.clip(blur(h, 6) - h, 0, 1) * 260, .35, 1); put = lambda a, k: Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype('u1')).save(f'{OUT}/T_{name}_{k}.jpg', quality=92)
    put(col, 'BC'); put(n * .5 + .5, 'N'); put(np.stack([ao, rough, 0 * ao], -1), 'ORM')
def beadboard(tile=1.28, boards=16):
    """Tongue and groove, 8 cm wide, with a bead beside every joint. Shellac, rubbed dull where hands and shoulders pass, darker in the grooves."""
    a, r = np.rot90(pic('wood_varnished', 'basecolor')).copy(), np.rot90(pic('wood_varnished', 'orm'))[..., 1].copy(); w = N // boards; q = np.random.default_rng(3); X = (np.arange(N) % w) / w * tile / boards; prof = np.zeros(N, 'f4')
    prof -= .0035 * np.exp(-((X - .001) / .0016) ** 2); prof -= .0020 * np.exp(-((X - .0115) / .0012) ** 2); prof += .0012 * np.exp(-((X - .0062) / .0030) ** 2)
    for i in range(boards): s = np.s_[:, i * w:(i + 1) * w]; k = int(q.integers(0, N)); j = int(q.integers(0, N - w)); t = np.rot90(np.zeros((1, 1))); a[s] = np.roll(np.rot90(pic_cache()), k, 0)[:, j:j + w] * q.uniform(.80, 1.12); r[s] = np.roll(rough_cache(), k, 0)[:, j:j + w]
    h = np.broadcast_to(prof, (N, N)).astype('f4'); deep = ss(.0004, .003, -h)[..., None]; rub = noise(150, 5) * .5; a = a * np.array([.86, .70, .60]) * (1 - .72 * deep) * (1 + .05 * noise(260, 6)[..., None]); save('beadboard', a, h, np.clip(.30 + .35 * r * .4 + .05 * rub + .35 * deep[..., 0], .22, .85), tile)
_c = {}
def pic_cache(): return _c.setdefault('p', pic('wood_varnished', 'basecolor'))
def rough_cache(): return _c.setdefault('r', np.rot90(pic('wood_varnished', 'orm'))[..., 1])
def marblefloor(tile=2.4):
    """Slabs of 60 cm, no two alike; dirt in the joints; the polish gone where people walk, so that it does not shine like plastic."""
    src = pic('marble_floor', 'basecolor'); m = N // 2; q = np.random.default_rng(8); out = np.zeros((N, N, 3), 'f4'); s = N // 4; k = m // 2; big = np.asarray(Image.fromarray((src * 255).astype('u1')).resize((m, m), Image.LANCZOS), 'f4') / 255
    for i in range(4):
        for j in range(4):
            a, b = q.integers(0, 2, 2); t = big[a * k:(a + 1) * k, b * k:(b + 1) * k]; t = np.rot90(t, int(q.integers(0, 4))); t = t[::-1] if q.random() < .5 else t; out[i * s:(i + 1) * s, j * s:(j + 1) * s] = t * q.uniform(.86, 1.06) * np.array([1, q.uniform(.985, 1.), q.uniform(.95, 1.)])
    x = np.arange(N) % s; d = np.minimum(x, s - x) * tile / N; D = np.minimum(d[None], d[:, None]); joint = 1 - ss(.0010, .0026, D); h = (-.0014 * joint).astype('f4'); lip = np.random.default_rng(2).uniform(-.0004, .0004, (4, 4)).repeat(s, 0).repeat(s, 1); h += lip
    walked = ss(-.6, 1.4, noise(170, 9)); scratch = np.abs(blur(np.random.default_rng(4).standard_normal((N, N)), 1.2)); scratch = ss(2.4, 4., scratch / scratch.std()); grime = (1 - ss(.0, .022, D)) * .30 + .10 * ss(.2, 1.6, noise(60, 11))
    out = out * (1 - grime[..., None] * np.array([.75, .85, 1.])) * (1 - .82 * joint[..., None]); save('marblefloor', out, h, np.clip(.24 + .24 * walked + .10 * scratch + .5 * joint + .18 * grime, .18, .9), tile)
if __name__ == '__main__': beadboard(); marblefloor(); print('T_beadboard, T_marblefloor in', OUT)
