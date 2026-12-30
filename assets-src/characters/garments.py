"""The wardrobe: each function cuts one garment for the average man or woman. Heights in metres on that body; B.k scales them."""
from cloth import *
Z = A(0, 0, 1.)
def neckline(B, drop=0., open_=0.):
    """positive below the edge at the neck: a plane tilted forward, lower in front"""
    n = B.neck; k = B.k; return lambda P: (n[2] + (.018 - drop) * k) + .62 * (P[:, 1] - n[1] - .035 * k) - P[:, 2] - open_ * ss(.09, .0, np.abs(P[:, 0])) * (P[:, 1] < n[1])
def above_z(z): return lambda P: P[:, 2] - z
def below_z(z): return lambda P: z - P[:, 2]
def sleeve_to(B, t0): return lambda P: np.where(np.abs(P[:, 0]) > .20 * B.k, (t0 - arm(B, P)[0]) * .5, .1)
def is_arm(B, W): return W[:, [rig.names().index(n) for n in rig.names() if n[:9] in ('upper_arm', 'lower_arm') or n[:4] == 'hand']].sum(1)
def top(sex, sleeve=.98, hem=.0, body=.018, arm_ease=.018, neck=0., drop_neck=0., stretch=1.05, cuffpin=True, steps=110, gap=.004, belt=None, blouse=.0, smooth=14, scoop=0., K=(.95, .35, .10)):
    """anything with sleeves: shirt, dress top, jacket. hem = metres above the crotch line of the torso where it ends; belt = height where it is held in"""
    B = ref(sex); k = B.k; z0 = B.hip + hem * k
    def ease(P): t, a, r, L = arm(B, P); f = ss(.02, .22, t) * (np.abs(P[:, 0]) > .15 * k); w = np.exp(-((P[:, 2] - B.waist) / (.10 * k)) ** 2); nk = ss(B.neck[2] - .07 * k, B.neck[2] + .01 * k, P[:, 2]); e = mix(body * (1 + .5 * w), arm_ease * (1 + .4 * ss(.3, .7, t) - .35 * ss(.86, 1, t)), f); return mix(e, .006, nk) + .0
    G = shell(B, [neckline(B, drop_neck, scoop), above_z(z0), sleeve_to(B, sleeve)], ease, smooth); G.sleeve = sleeve; return B, G
def long_on_arms(B, G, f, side=1.): 
    def along(M, d):
        t, a, r, L = arm(B, M); on_ = (np.abs(M[:, 0]) > .21 * B.k) & (t > .05); ax = nrm(B.pl['hand_l'] - B.pl['upper_arm_l']); q = np.abs(np.where(M[:, 0] > 0, 1, -1) * d[:, 0] * ax[0] + d[:, 1] * ax[1] + d[:, 2] * ax[2]) / np.maximum(np.linalg.norm(d, axis=1), 1e-9); return np.where(on_, 1 + (f - 1) * q ** 2, 1 + (side - 1) * (np.abs(d[:, 2]) / np.maximum(np.linalg.norm(d, axis=1), 1e-9)) ** 2)
    return along
def pins(B, G, neck=True, hem=False, cuff=True, belt=None):
    P = G.P; w = np.zeros(len(P)); b = np.unique(bound(G.F, 0)); t = arm(B, P)[0]; armm = np.abs(P[:, 0]) > .22 * B.k
    if neck: w[b[(P[b, 2] > B.neck[2] - .12 * B.k) & ~armm[b]]] = 1
    if cuff: w[b[armm[b]]] = 1
    if hem: w[b[~armm[b] & (P[b, 2] < B.waist + .02)]] = 1
    if belt is not None: w[np.abs(P[:, 2] - belt) < .012] = 1
    return w
def shirt_body(sex, sleeve=.985, full=.026, long_=1.06):
    B, G = top(sex, sleeve, .0, body=full, arm_ease=.024); G = settle(B, G, pins(B, G, hem=True), long_on_arms(B, G, long_, 1.03)); return B, grain(B, G, 'top')
def trouser_body(sex='male', wide=.030, long_=1.035, rise=.055, hem=.045):
    B = ref(sex); k = B.k; z1 = B.waist + rise * k
    def ease(P): z = P[:, 2]; h = ss(z1, z1 - .06 * k, z); return .006 + h * (.016 + (wide - .016) * ss(B.crotch + .05 * k, B.crotch - .22 * k, z)) + .016 * ss(.45, .15, z)
    G = shell(B, [below_z(z1), above_z(hem * k)], ease, 40, parts=(2, 5, 8)) if False else shell(B, [below_z(z1), above_z(hem * k + .0)], ease, 40); m = G.P[:, 2]; w = np.zeros(len(G.P)); w[m > z1 - .02 * k] = 1; b = np.unique(bound(G.F, 0)); low = b[G.P[b, 2] < .3]; w[low] = .85
    G = settle(B, G, w, lambda M, d: 1 + (long_ - 1) * ss(B.crotch, B.crotch - .1, M[:, 2]) * (np.abs(d[:, 2]) / np.maximum(np.linalg.norm(d, axis=1), 1e-9)) ** 2, gap=.006); return B, grain(B, G, 'leg')
