"""Numeric kernels. Grids are [iz, ix]; x east, z south; cell centre i sits at -HALF + i * cell metres."""
import math
import numpy as np
from numba import njit, prange

def ss(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)

@njit(cache=True, inline='always')
def _h(ix, iz, seed):
    n = (ix * 374761393 + iz * 668265263 + seed * 974634777) & 0xffffffff
    n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff
    n = ((n ^ (n >> 16)) * 2246822519) & 0xffffffff
    return n ^ (n >> 15)

@njit(cache=True)
def hash01(ix, iz, seed): return _h(ix, iz, seed) / 4294967296.0

@njit(cache=True, inline='always')
def _g(ix, iz, seed, fx, fz):
    a = _h(ix, iz, seed) / 4294967296.0 * 6.283185307
    return math.cos(a) * fx + math.sin(a) * fz

@njit(cache=True)
def perlin(x, z, seed):
    ix = int(math.floor(x)); iz = int(math.floor(z)); fx = x - ix; fz = z - iz
    u = fx * fx * fx * (fx * (fx * 6 - 15) + 10); v = fz * fz * fz * (fz * (fz * 6 - 15) + 10)
    a = _g(ix, iz, seed, fx, fz); b = _g(ix + 1, iz, seed, fx - 1, fz); c = _g(ix, iz + 1, seed, fx, fz - 1); d = _g(ix + 1, iz + 1, seed, fx - 1, fz - 1)
    return 1.5 * ((a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v)

@njit(parallel=True, cache=True)
def fbm(n, cell, half, wave, seed, octaves=5, gain=.5, ridged=False, sx=1., sz=1., rot=0.):
    """Fractal noise about -1..1 (ridged: 0..1). wave is the largest feature in metres; sx, sz stretch it."""
    out = np.empty((n, n), np.float32); cr = math.cos(rot); sr = math.sin(rot)
    for i in prange(n):
        for j in range(n):
            X = -half + j * cell; Z = -half + i * cell
            x = (X * cr + Z * sr) / wave / sx; z = (-X * sr + Z * cr) / wave / sz; a = 1.; s = 0.; t = 0.
            for o in range(octaves):
                v = perlin(x + o * 17.3, z - o * 9.1, seed + o)
                if ridged: v = 1 - min(1., abs(v) * 1.6); v = v * v
                s += v * a; t += a; a *= gain; x *= 2.03; z *= 2.03
            out[i, j] = s / t
    return out

@njit(parallel=True, cache=True)
def perlins(x, z, seed):
    out = np.empty(len(x), np.float32)
    for i in prange(len(x)): out[i] = perlin(x[i], z[i], seed)
    return out

@njit(cache=True)
def stamp(D, T, pts, vals, half, cell, R):
    """For cells within R of the polyline: distance D and interpolated value columns T[k]. pts (n,2) x,z."""
    n = D.shape[0]; m = vals.shape[1]
    for s in range(len(pts) - 1):
        x0, z0 = pts[s]; x1, z1 = pts[s + 1]; dx = x1 - x0; dz = z1 - z0; L2 = dx * dx + dz * dz
        if L2 < 1e-9: continue
        j0 = max(0, int((min(x0, x1) - R + half) / cell)); j1 = min(n - 1, int((max(x0, x1) + R + half) / cell) + 1)
        i0 = max(0, int((min(z0, z1) - R + half) / cell)); i1 = min(n - 1, int((max(z0, z1) + R + half) / cell) + 1)
        for i in range(i0, i1 + 1):
            z = -half + i * cell
            for j in range(j0, j1 + 1):
                x = -half + j * cell; t = ((x - x0) * dx + (z - z0) * dz) / L2; t = 0. if t < 0 else (1. if t > 1 else t)
                ex = x - x0 - dx * t; ez = z - z0 - dz * t; d = math.sqrt(ex * ex + ez * ez)
                if d < D[i, j]:
                    D[i, j] = d
                    for k in range(m): T[k, i, j] = vals[s, k] + (vals[s + 1, k] - vals[s, k]) * t

@njit(cache=True)
def _fill_order(h, fixed):
    """Priority flood from fixed cells: drainage receiver for every cell and a bottom-up order."""
    n = h.shape[0]; m = n * n; heap_k = np.empty(m, np.float64); heap_i = np.empty(m, np.int32); size = 0
    seen = np.zeros(m, np.uint8); rec = np.arange(m).astype(np.int32); order = np.empty(m, np.int32); cnt = 0; hf = h.copy().reshape(-1)
    hr = h.reshape(-1); fr = fixed.reshape(-1)
    for c in range(m):
        if fr[c]:
            seen[c] = 1; k = size; size += 1; key = hr[c]
            while k > 0:
                p = (k - 1) >> 1
                if heap_k[p] <= key: break
                heap_k[k] = heap_k[p]; heap_i[k] = heap_i[p]; k = p
            heap_k[k] = key; heap_i[k] = c
    while size > 0:
        c = heap_i[0]; ck = heap_k[0]; size -= 1; key = heap_k[size]; idx = heap_i[size]; k = 0
        while True:
            a = 2 * k + 1
            if a >= size: break
            if a + 1 < size and heap_k[a + 1] < heap_k[a]: a += 1
            if heap_k[a] >= key: break
            heap_k[k] = heap_k[a]; heap_i[k] = heap_i[a]; k = a
        heap_k[k] = key; heap_i[k] = idx
        order[cnt] = c; cnt += 1; i = c // n; j = c % n
        for di in range(-1, 2):
            for dj in range(-1, 2):
                a = i + di; b = j + dj
                if (di or dj) and 0 <= a < n and 0 <= b < n:
                    q = a * n + b
                    if not seen[q]:
                        seen[q] = 1; rec[q] = c; key = max(hr[q], ck + 1e-4 * (1.414 if di and dj else 1.)); hf[q] = key; k = size; size += 1
                        while k > 0:
                            p = (k - 1) >> 1
                            if heap_k[p] <= key: break
                            heap_k[k] = heap_k[p]; heap_i[k] = heap_i[p]; k = p
                        heap_k[k] = key; heap_i[k] = q
    return rec, order[:cnt], hf

@njit(cache=True)
def _steepest(hf, rec, fixed, n, seed):
    f = fixed.reshape(-1)
    for i in range(n):
        for j in range(n):
            c = i * n + j
            if f[c]: continue
            best = 0.
            for di in range(-1, 2):
                for dj in range(-1, 2):
                    a = i + di; b = j + dj
                    if (di or dj) and 0 <= a < n and 0 <= b < n:
                        s = (hf[c] - hf[a * n + b]) / (1.41421 if di and dj else 1.) * (.55 + .9 * hash01(c, a * n + b, seed))
                        if s > best: best = s; rec[c] = a * n + b

@njit(cache=True)
def stream_power(h, fixed, uplift, K, cell, steps, dt):
    """Implicit stream-power erosion (Braun and Willett): real drainage networks, gullies and ridges."""
    n = h.shape[0]; area = np.empty(n * n, np.float64)
    for s in range(steps):
        rec, order, hf = _fill_order(h, fixed); _steepest(hf, rec, fixed, n, s); area[:] = cell * cell
        for k in range(len(order) - 1, -1, -1):
            c = order[k]
            if rec[c] != c: area[rec[c]] += area[c]
        r = h.reshape(-1); u = uplift.reshape(-1); kk = K.reshape(-1)
        for k in range(len(order)):
            c = order[k]; p = rec[c]
            if p == c: continue
            d = cell * (1.41421 if (c // n != p // n and c % n != p % n) else 1.); f = kk[c] * dt * math.sqrt(area[c]) / d
            v = (r[c] + u[c] * dt + f * r[p]) / (1 + f); r[c] = max(v, r[p]) if r[c] >= r[p] else r[c]
    return area.reshape(n, n)

@njit(cache=True)
def droplets(h, strength, count, seed, cell, inertia=.08, cap=5., ero=.25, dep=.25, evap=.012, steps=70):
    """Particle erosion: rills, fans and sediment in the hollows. strength scales erosion per cell."""
    n = h.shape[0]; np.random.seed(seed)
    for _ in range(count):
        x = np.random.random() * (n - 3) + 1; z = np.random.random() * (n - 3) + 1; dx = 0.; dz = 0.; v = 1.; w = 1.; sed = 0.
        for _s in range(steps):
            j = int(x); i = int(z); u = x - j; t = z - i
            a = h[i, j]; b = h[i, j + 1]; c = h[i + 1, j]; d = h[i + 1, j + 1]
            gx = (b - a) * (1 - t) + (d - c) * t; gz = (c - a) * (1 - u) + (d - b) * u; H = a * (1 - u) * (1 - t) + b * u * (1 - t) + c * (1 - u) * t + d * u * t
            dx = dx * inertia - gx * (1 - inertia); dz = dz * inertia - gz * (1 - inertia); L = math.sqrt(dx * dx + dz * dz)
            if L < 1e-7: break
            dx /= L; dz /= L; x += dx; z += dz
            if x < 1 or z < 1 or x >= n - 2 or z >= n - 2: break
            j2 = int(x); i2 = int(z); u2 = x - j2; t2 = z - i2
            H2 = h[i2, j2] * (1 - u2) * (1 - t2) + h[i2, j2 + 1] * u2 * (1 - t2) + h[i2 + 1, j2] * (1 - u2) * t2 + h[i2 + 1, j2 + 1] * u2 * t2
            dh = H2 - H; C = max(-dh / cell, .004) * v * w * cap; st = strength[i, j]
            if sed > C or dh > 0:
                q = min(dh, sed) if dh > 0 else (sed - C) * dep; sed -= q
                h[i, j] += q * (1 - u) * (1 - t); h[i, j + 1] += q * u * (1 - t); h[i + 1, j] += q * (1 - u) * t; h[i + 1, j + 1] += q * u * t
            else:
                q = min((C - sed) * ero, -dh) * st; sed += q
                for ii in range(max(0, i - 1), min(n, i + 3)):
                    for jj in range(max(0, j - 1), min(n, j + 3)):
                        k = max(0., 1.9 - math.sqrt((ii - z + dz) ** 2 + (jj - x + dx) ** 2)); h[ii, jj] -= q * k * .19
            v = math.sqrt(max(.01, v * v - dh / cell * 2.)); v = min(v, 4.); w *= 1 - evap

@njit(parallel=True, cache=True)
def paint(W, layer, a):
    """Paints one layer over the others. W holds shares of 1 as 16-bit numbers, a is the opacity."""
    m, n, k = W.shape
    for i in prange(n):
        for j in range(k):
            t = min(1., max(0., a[i, j]))
            if t <= 0.: continue
            for q in range(m):
                v = W[q, i, j]
                if v: W[q, i, j] = np.uint16(v * (1. - t) + .5)
            W[layer, i, j] = np.uint16(min(65535., W[layer, i, j] + t * 65535.))

@njit(parallel=True, cache=True)
def thermal(h, talus, iters, cell):
    """Loose ground slides until it reaches its angle of rest (talus is a slope, per cell)."""
    n = h.shape[0]
    for _ in range(iters):
        g = h.copy()
        for i in prange(1, n - 1):
            for j in range(1, n - 1):
                s = 0.; T = talus[i, j] * cell
                for di, dj, l in ((0, 1, 1.), (0, -1, 1.), (1, 0, 1.), (-1, 0, 1.), (1, 1, 1.414), (1, -1, 1.414), (-1, 1, 1.414), (-1, -1, 1.414)):
                    d = g[i + di, j + dj] - g[i, j]; e = T * l
                    if d > e: s += (d - e) * .09
                    elif d < -e: s += (d + e) * .09
                h[i, j] = g[i, j] + s

@njit(cache=True)
def astar(cost, slope_h, cell, sx, sz, gx, gz, wslope, maxgrade, turn):
    """Cheapest road between two cells. State is a cell plus the heading it was entered with."""
    n = cost.shape[0]; D8 = np.array([[0, 1], [1, 1], [1, 0], [1, -1], [0, -1], [-1, -1], [-1, 0], [-1, 1]])
    INF = 1e30; best = np.full(n * n * 8, INF, np.float64); came = np.full(n * n * 8, -1, np.int32); cap = 4000000; hk = np.empty(cap, np.float64); hi = np.empty(cap, np.int32); size = 0
    for d in range(8):
        s = (sz * n + sx) * 8 + d; best[s] = 0; hk[size] = 0; hi[size] = s; size += 1
    end = -1
    while size > 0:
        k0 = hk[0]; s = hi[0]; size -= 1; key = hk[size]; idx = hi[size]; k = 0
        while True:
            a = 2 * k + 1
            if a >= size: break
            if a + 1 < size and hk[a + 1] < hk[a]: a += 1
            if hk[a] >= key: break
            hk[k] = hk[a]; hi[k] = hi[a]; k = a
        hk[k] = key; hi[k] = idx
        c = s // 8; d = s % 8; i = c // n; j = c % n; g = best[s]
        if k0 > g + math.sqrt((i - gz) ** 2 + (j - gx) ** 2) * cell * .3 + 1e-6: continue
        if i == gz and j == gx: end = s; break
        for e in range(8):
            df = abs(e - d); df = min(df, 8 - df)
            if df > 2 and g > 0: continue
            a = i + D8[e, 0]; b = j + D8[e, 1]
            if a < 0 or b < 0 or a >= n or b >= n: continue
            L = cell * (1.41421 if e % 2 else 1.); gr = abs(slope_h[a, b] - slope_h[i, j]) / L
            q = L * (.5 * (cost[i, j] + cost[a, b]) + wslope * (gr / maxgrade) ** 2) + (turn * df * df if g > 0 else 0.)
            t = (a * n + b) * 8 + e; ng = g + q
            if ng < best[t] and size < cap - 1:
                best[t] = ng; came[t] = s; key = ng + math.sqrt((a - gz) ** 2 + (b - gx) ** 2) * cell * .3; k = size; size += 1
                while k > 0:
                    p = (k - 1) >> 1
                    if hk[p] <= key: break
                    hk[k] = hk[p]; hi[k] = hi[p]; k = p
                hk[k] = key; hi[k] = t
    path = []
    while end >= 0: path.append(end // 8); end = came[end]
    return path[::-1]

def sample(H, x, z, half, cell=1.):
    """Bilinear read at metres."""
    x = np.asarray(x, float); z = np.asarray(z, float); n = H.shape[0]; u = np.clip((x + half) / cell, 0, n - 1.001); v = np.clip((z + half) / cell, 0, n - 1.001); j = u.astype(int); i = v.astype(int); fu = u - j; fv = v - i
    return (H[i, j] * (1 - fu) + H[i, j + 1] * fu) * (1 - fv) + (H[i + 1, j] * (1 - fu) + H[i + 1, j + 1] * fu) * fv

def catmull(pts, step=4., closed=False):
    """Centripetal Catmull-Rom through pts (n, k; first two columns are x, z), resampled every `step` metres."""
    P = np.asarray(pts, float)
    if len(P) < 3 and not closed:
        n = max(2, int(np.hypot(*(P[-1, :2] - P[0, :2])) / step) + 1); return P[0] + (P[-1] - P[0]) * np.linspace(0, 1, n)[:, None]
    Q = np.vstack([P[-1], P, P[0], P[1]]) if closed else np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]]); out = []
    for i in range(1, len(Q) - 2):
        a, b, c, d = Q[i - 1:i + 3]; t0 = 0; t1 = t0 + max(1e-3, np.hypot(*(b - a)[:2])) ** .5; t2 = t1 + max(1e-3, np.hypot(*(c - b)[:2])) ** .5; t3 = t2 + max(1e-3, np.hypot(*(d - c)[:2])) ** .5
        t = np.linspace(t1, t2, 24, endpoint=False)[:, None]
        A1 = (t1 - t) / (t1 - t0) * a + (t - t0) / (t1 - t0) * b; A2 = (t2 - t) / (t2 - t1) * b + (t - t1) / (t2 - t1) * c; A3 = (t3 - t) / (t3 - t2) * c + (t - t2) / (t3 - t2) * d
        B1 = (t2 - t) / (t2 - t0) * A1 + (t - t0) / (t2 - t0) * A2; B2 = (t3 - t) / (t3 - t1) * A2 + (t - t1) / (t3 - t1) * A3
        C = (t2 - t) / (t2 - t1) * B1 + (t - t1) / (t2 - t1) * B2; C[:, 2:] = b[2:] + (c[2:] - b[2:]) * ((t - t1) / (t2 - t1)); out.append(C)
    if not closed: out.append(P[-1:])
    return resample(np.vstack(out + ([P[:1]] if closed else [])), step)

def arclen(p): return np.concatenate([[0], np.cumsum(np.hypot(np.diff(p[:, 0]), np.diff(p[:, 1])))])

def resample(p, step):
    s = arclen(p); keep = np.concatenate([[True], np.diff(s) > 1e-6]); p = p[keep]; s = s[keep]; n = max(2, int(round(s[-1] / step)) + 1); t = np.linspace(0, s[-1], n); return np.stack([np.interp(t, s, p[:, k]) for k in range(p.shape[1])], 1)

def normals(p):
    d = np.gradient(p[:, :2], axis=0); d /= np.maximum(np.hypot(d[:, 0], d[:, 1]), 1e-9)[:, None]; return np.stack([-d[:, 1], d[:, 0]], 1)      # to the right when z points south
