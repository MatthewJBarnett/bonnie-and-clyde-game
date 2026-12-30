"""Shared detail textures for the master materials (Content/Python/bc/materials.py). Original, numpy only, all of them repeat.
/opt/blender/bin/python assets-src/core/detail_textures.py      writes unreal/BonnieClyde/SourceArt/core/*.png
Masks are linear data, one meaning per channel. Normals are DirectX (green points down the picture)."""
import os
import numpy as np
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'core')
N = 1024
Y, X = np.mgrid[0:N, 0:N].astype(np.float32) / N
rng = np.random.default_rng(1934)


def noise(beta, low=1, high=N // 2, stretch_x=1., stretch_y=1.):
    """Repeating noise with mean 0 and deviation 1. low, high: repeats across the picture. A stretch above 1 draws it out along that axis."""
    fx = np.fft.rfftfreq(N, 1 / N)[None] * stretch_x
    fy = np.fft.fftfreq(N, 1 / N)[:, None] * stretch_y
    f = np.hypot(fx, fy)
    amplitude = np.where((f >= low) & (f <= high), np.maximum(f, .5) ** -beta, 0)
    out = np.fft.irfft2(np.fft.rfft2(rng.standard_normal((N, N))) * amplitude, (N, N))
    return ((out - out.mean()) / out.std()).astype(np.float32)


def flat(a):
    """Spreads the values evenly over 0..1, so that a threshold in a material always covers the share it says."""
    order = np.empty(a.size, np.float32)
    order[np.argsort(a, axis=None)] = np.linspace(0, 1, a.size, dtype=np.float32)
    return order.reshape(a.shape)


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def save(name, *channels):
    a = np.stack([np.broadcast_to(c, (N, N)) for c in channels], -1)
    Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(os.path.join(OUT, name + '.png'), optimize=True)
    print(name, os.path.getsize(os.path.join(OUT, name + '.png')) // 1024, 'KB')


def save_normal(name, height, strength):
    """height is in texels."""
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * .5 * strength
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * .5 * strength
    n = np.stack([-dx, -dy, np.ones_like(dx)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    save(name, *(n[..., i] * .5 + .5 for i in range(3)))


def lines(count, length, width, bend, angle=None):
    """Thin strokes, drawn point by point on a wrapped canvas."""
    a = np.zeros((N, N), np.float32)
    for _ in range(count):
        size = length * rng.lognormal(0, .7)
        steps = int(max(8, size * N))
        turn = np.cumsum(rng.normal(0, bend / steps ** .5, steps))
        direction = (rng.uniform(0, 2 * np.pi) if angle is None else rng.normal(*angle)) + turn
        x = (rng.random() + np.cumsum(np.cos(direction)) / N) % 1 * N
        y = (rng.random() + np.cumsum(np.sin(direction)) / N) % 1 * N
        depth = rng.uniform(.25, 1) * np.sin(np.linspace(0, np.pi, steps)) ** .4
        radius = max(0, int(rng.exponential(width)))
        for ox in range(-radius, radius + 1):
            np.maximum.at(a, (y.astype(int) % N, (x.astype(int) + ox) % N), depth)
    return a


def splashes(count):
    """Drops of mud with a few satellites each."""
    a = np.zeros((N, N), np.float32)
    for _ in range(count):
        cx, cy, r = rng.random(), rng.random(), rng.lognormal(-5.7, .55)
        for k in range(1 + rng.poisson(2)):
            if k:
                direction, distance = rng.uniform(0, 2 * np.pi), r * rng.uniform(1.3, 4)
                px, py, pr = cx + np.cos(direction) * distance, cy + np.sin(direction) * distance, r * rng.uniform(.15, .45)
            else:
                px, py, pr = cx, cy, r
            reach = int(pr * N * 1.5) + 2
            iy, ix = np.mgrid[-reach:reach + 1, -reach:reach + 1]
            row, column = (int(py * N) + iy) % N, (int(px * N) + ix) % N
            d = np.hypot(ix * rng.uniform(.8, 1.2), iy) / max(pr * N, .7)
            np.maximum.at(a, (row, column), smooth(1.1, .7, d) * rng.uniform(.6, 1))
    return a


def main():
    os.makedirs(OUT, exist_ok=True)
    large, middle, fine = noise(1.9, 1, 24), noise(1.3, 4), noise(.5, 48)

    # Masks1: R large soft patches, G blotches of grime, B fine grain that breaks up edges
    save('T_BC_Masks1', flat(large), flat(middle + .35 * noise(1.6, 2, 30)), flat(fine + .5 * middle))

    # Masks2: R scratches, G runs of water down a wall (v is down), B mud drops
    runs = noise(1.1, 6, 300, stretch_x=1., stretch_y=14.)
    save('T_BC_Masks2', np.clip(lines(900, .08, .25, .25) + .6 * lines(1400, .025, .15, .1), 0, 1),
         smooth(.45, 1., flat(runs)) * (.55 + .45 * flat(noise(1.5, 2, 20))), splashes(2600))

    # Weave: a plain weave, 64 threads across. R height, G a value per thread, B dirt that sits between threads
    threads = 64
    u, v = X * threads + .04 * noise(1.5, 2, 60), Y * threads + .04 * noise(1.5, 2, 60)
    over = (np.floor(u) + np.floor(v)) % 2
    warp = np.sqrt(np.clip(1 - (2 * (u % 1) - 1) ** 2, 0, 1)) * (.62 + .38 * np.cos(2 * np.pi * (v / 2 + .25 + .5 * (np.floor(u) % 2))) * 1.)
    weft = np.sqrt(np.clip(1 - (2 * (v % 1) - 1) ** 2, 0, 1)) * (.62 + .38 * np.cos(2 * np.pi * (u / 2 + .25 + .5 * (np.floor(v) % 2))) * 1.)
    height = np.maximum(warp, weft)
    shade_u, shade_v = rng.random(threads), rng.random(threads)
    shade = np.where(warp > weft, shade_u[np.floor(u).astype(int) % threads], shade_v[np.floor(v).astype(int) % threads])
    fibre = noise(.4, 100)
    save('T_BC_Weave', height * (.94 + .06 * flat(fibre)), shade * .7 + .3 * flat(noise(1.2, 8, 80)), 1 - smooth(.25, .8, height))
    save_normal('T_BC_WeaveN', height * 5 + .12 * fibre, 1.)

    # Fine relief that keeps a close-up from looking like plastic
    save_normal('T_BC_GrainN', noise(1.1, 24), .42)

    # Orange peel: brushed or sprayed enamel
    save_normal('T_BC_PeelN', noise(.2, 18, 70), .16)

    # Skin: pores between fine creases
    cells = rng.random((7000, 2)).astype(np.float32)
    from scipy.spatial import cKDTree
    distance, nearest = cKDTree(cells, boxsize=1.).query(np.stack([X, Y], -1).reshape(-1, 2) % 1, 2, workers=2)
    ridge = (distance[:, 1] - distance[:, 0]).reshape(N, N) * N
    plate = smooth(0, 5, ridge)
    pores = np.zeros((N, N), np.float32)
    for x, y in rng.random((2600, 2)):
        iy, ix = np.mgrid[-5:6, -5:6]
        np.maximum.at(pores, ((int(y * N) + iy) % N, (int(x * N) + ix) % N), np.exp(-(ix ** 2 + iy ** 2) / rng.uniform(2, 8)))
    save_normal('T_BC_SkinN', plate * 1.1 - pores * 1.6 + .15 * noise(.8, 60), .8)

    for name, colour in dict(T_BC_White=(255, 255, 255), T_BC_Black=(0, 0, 0), T_BC_FlatN=(128, 128, 255), T_BC_DefaultORM=(255, 178, 0), T_BC_UnitORM=(255, 255, 255)).items():
        Image.new('RGB', (16, 16), colour).save(os.path.join(OUT, name + '.png'))


if __name__ == '__main__':
    main()
