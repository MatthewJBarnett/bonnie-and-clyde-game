"""The bones under the face, for men and women: a full skull instead of a cone, and the planes that catch the light. Works on the base body before scaling (decimetres, Y up, Z forward), called from big_head in cast.py.
Strength per person in looks.py: bones=dict(dome=1., wide=1., temple=1.). dome: how far the skull is filled out; wide: its greatest width against the measured one.
cheek, hollow, jaw, brow: how strongly cheekbone, hollow, corner of the jaw and ridge of the brow stand out; taper: how much narrower the face gets towards the chin (.1 is a tenth, below 0 wider); eye: how deep the eyes lie; crown: above 1 the skull stays wide further up."""
import json, os, numpy as np, base
from figure import ss
A = np.array
WOMAN = dict(cheek=.6, hollow=.35, jaw=.0, brow=.0, eye=.5)  # the ordinary measure for women, softer than 1
_ear = None
def frame(co):
    """where eye, ear, mouth and the top of the skull are"""
    global _ear
    if _ear is None: e = np.linalg.norm(base.target('ears/l-ear-wing-incr'), axis=1); _ear = np.where(e > e.max() * .08)[0]
    rig = json.load(open(os.path.join(base.data_dir(), 'rigs', 'default.mhskel'))); J = lambda b, e='head': co[rig['joints'][rig['bones'][b][e]]].mean(0)
    f = lambda: 0; f.eye = J('eye.L'); q = co[_ear]; f.ear = (q.max(0) + q.min(0)) / 2; f.eartop = q[:, 1].max(); f.mouth = J('oris05', 'tail')[1]
    f.body = np.unique([i for t in base.base()[2]['body'][0] for i in t]); f.body = f.body[co[f.body, 1] > f.mouth]; f.top = co[f.body, 1].max(); f.k = (f.top - f.eye[1]) / 1.16; return f  # k: 1 for a head whose crown is 116 mm above the eyes

def skull(co, B):
    """a skull is widest above and a little behind the ears and has a round dome; the forehead is a broad plane that turns at the temples"""
    f = frame(co); c = co.copy(); k = f.k; h = c[:, 1] - f.eye[1]; H = f.top - f.eye[1]; s = B.get('dome', 1.)
    v = c[np.setdiff1d(f.body, _ear)]; v = v[np.abs(v[:, 0]) < .95 * k]; z = np.linspace(.0, H, 60); wide = A([np.abs(v[np.abs(v[:, 1] - f.eye[1] - q) < .07 * k, 0]).max() for q in z]); wide = np.convolve(np.pad(wide, 3, 'edge'), np.ones(7) / 7, 'valid')
    low = (f.eartop - f.eye[1]) + .02 * k; W = np.interp(low + .10 * k, z, wide) * 1.02 * B.get('wide', 1.); mid = low + .20 * k; full = W * np.clip(1 - np.clip((z - mid) / (H * 1.012 - mid), 0, 1) ** (2.35 * B.get('crown', 1.)), 0, 1) ** (1 / 2.1); grow = np.clip(full / np.maximum(wide, .05), 1., 1.42); grow = np.convolve(np.pad(grow, 3, 'edge'), np.ones(7) / 7, 'valid')
    back = ss(f.ear[2] + .75 * k, f.ear[2] - .15 * k, c[:, 2]); g = 1 + (np.interp(h, z, grow) - 1) * s * ss(low - .16 * k, low + .16 * k, h) * (.62 + .38 * back); near = np.abs(c[:, 0]) < 1.6; c[:, 0] = np.where(near, c[:, 0] * g, c[:, 0])
    u = np.abs(c[:, 0]) / k; c[:, 1] += (.010 * np.exp(-((u - .36) / .16) ** 2) - .014 * np.exp(-(u / .15) ** 2)) * s * k * ss(H * .80, H * .98, h) * near  # no ridge along the crown
    x = np.abs(c[:, 0]) / k; hh = h / k; t = B.get('temple', 1.); front = ss(f.ear[2] + .30 * k, f.ear[2] + .60 * k, c[:, 2]) * near
    plane = np.exp(-((x - .33) / .15) ** 2) * ss(.16, .36, hh) * ss(.86, .56, hh); hollow = np.exp(-((x - .61) / .12) ** 2 - ((hh - .24) / .20) ** 2)
    c[:, 2] += (.026 * plane) * t * k * front; c[:, 0] -= np.sign(c[:, 0]) * .030 * hollow * t * k * ss(f.ear[2] + .20 * k, f.ear[2] + .45 * k, c[:, 2]) * near
    return c

def planes(co, B):
    """cheekbone, hollow and corner of the jaw as three planes, and the ridge of the brow. Placed by the angle round the head (0 in front, 90 at the ear) and the height between eye and mouth"""
    f = frame(co); c = co.copy(); k = f.k; w = lambda n, d=1.: B.get(n, d); m = (f.eye[1] - f.mouth) / k; h = (c[:, 1] - f.eye[1]) / k; x = np.abs(c[:, 0]) / k; dz = (c[:, 2] - f.ear[2]) / k; near = (np.abs(c[:, 0]) < 1.3) & (c[:, 1] > f.mouth - 1.2 * k); a = np.degrees(np.arctan2(x, dz)); R = .78; q = np.stack([np.radians(a) * R, h], 1)
    def line(pts, wide):  # soft band along a line through (angle, height in parts of eye to mouth)
        P = A([(np.radians(u) * R, v * m) for u, v in pts]); d = np.full(len(q), 9.)
        for i in range(len(P) - 1): e = P[i + 1] - P[i]; t = np.clip((q - P[i]) @ e / (e @ e), 0, 1); d = np.minimum(d, np.linalg.norm(q - P[i] - t[:, None] * e, axis=1))
        return np.exp(-(d / wide) ** 2)
    out = .034 * w('cheek') * line([(37, -.44), (54, -.40), (76, -.22)], .088) - .040 * w('hollow') * line([(40, -.98), (54, -.88), (68, -.74)], .125) + .040 * w('jaw') * line([(80, -1.02), (74, -1.26)], .115) + .014 * w('jaw') * line([(74, -1.26), (46, -1.58), (28, -1.72)], .075)
    out *= ss(100, 88, a) * near; r = np.maximum(np.hypot(x, dz), .1); c[:, 0] += np.sign(c[:, 0]) * out * k * x / r; c[:, 2] += out * k * dz / r
    front = near * ss(.30, .55, dz); top = .185 + .02 * np.sin(np.clip(x / .5, 0, 1) * np.pi); ridge = np.exp(-((h - top) / .062) ** 2) * ss(.60, .44, x) * (1 - .45 * np.exp(-(x / .07) ** 2)); dip = np.exp(-((h - .36) / .09) ** 2) * ss(.55, .40, x); c[:, 2] += (.026 * ridge - .012 * dip) * w('brow') * k * front
    e = np.hypot((x - abs(f.eye[0]) / k) / 1.15, h); c[:, 2] -= .026 * w('eye') * k * ss(.36, .15, e) * near * ss(.0, .30, dz)  # the eye with its lids lies deeper in its socket
    t = w('taper', 0.); g = 1 - t * ss(-.45 * m, -1.45 * m, h) * ss(.20, .48, x) * ss(-.12, .10, dz); c[:, 0] = np.where(near, c[:, 0] * g, c[:, 0])  # from the cheekbones to the chin
    return c

def shape(co, B=None):
    """all of it. B: 'bones' of the person in looks.py; None is the ordinary measure"""
    B = B or {}; return planes(skull(co, B), B)
