"""Quick look at patches without Blender: point splats with a depth buffer. Development aid only."""
import numpy as np
from PIL import Image
from geo import *
import os
OUT = os.path.join(os.path.dirname(__file__), '..', '..', 'shots', 'characters'); os.makedirs(OUT, exist_ok=True)
def dense(G, k):
    """bilinear upsample of a grid (h,w,3)."""
    h, w, _ = G.shape; return bilinear(G, np.linspace(0, w - 1, (w - 1) * k + 1), np.linspace(0, h - 1, (h - 1) * k + 1))
def render(clouds, views, size=(500, 500), scale=2000, center=(0, 0, 0), name='x', light=(-.45, .6, .75)):
    """clouds: [(P(N,3),N(N,3),rgb(N,3) or tuple)]; views: yaw (deg, 0 = from the front) or (yaw,pitch)."""
    P = np.concatenate([c[0] for c in clouds]); N = np.concatenate([c[1] for c in clouds]); C = np.concatenate([np.broadcast_to(A(c[2], 'f8'), c[0].shape) for c in clouds]); W, H = size; out = []
    for vw in views:
        y, p = (vw if isinstance(vw, tuple) else (vw, 0)); a = np.radians(y); b = np.radians(p); f = A([np.sin(a) * np.cos(b), np.sin(b), np.cos(a) * np.cos(b)]); r = A([np.cos(a), 0, -np.sin(a)]); u = np.cross(f, r); q = P - A(center)
        X = np.round(W / 2 + q @ r * scale).astype(int); Y = np.round(H / 2 - q @ u * scale).astype(int); Z = q @ f; ok = (X >= 0) & (X < W) & (Y >= 0) & (Y < H); nz = N @ f; ok &= True
        X, Y, Z, n, c = X[ok], Y[ok], Z[ok], N[ok], C[ok]; o = np.argsort(Z); L = norm(A([light])); L = L[0][0] * r + L[0][1] * u + L[0][2] * f; n = np.where((n @ f)[:, None] < 0, -n, n)
        lam = np.maximum(n @ L, 0) * .85 + .28 + .12 * n[:, 1]; hv = norm(A([L + f]))[0]; sp = np.maximum(n @ hv, 0) ** 30 * .12; img = np.full((H, W, 3), .75); img[Y[o], X[o]] = (c * lam[:, None] + sp[:, None])[o]
        out.append(img)
    I = np.concatenate(out, 1); Image.fromarray((np.clip(I, 0, 1) ** (1 / 2.2) * 255).astype('u1')).save(os.path.join(OUT, name + '.png'))
def cloud(f, nu, nv, B=None, up=1, col=(.62, .40, .29), wrap=True, mirror=False, flip=False):
    v, u = np.meshgrid(np.linspace(0, 1, nv + 1), np.linspace(0, 1, nu + 1), indexing='ij'); G = f(u.ravel(), v.ravel(), B).reshape(nv + 1, nu + 1, 3); N = grid_normals(G, wrap, flip)
    if up > 1: G = dense(G, up); N = norm(dense(N, up))
    P = G.reshape(-1, 3); N = N.reshape(-1, 3); r = [(P, N, col)]
    if mirror: m = A([-1, 1, 1]); r.append((P * m, N * m, col))
    return r
