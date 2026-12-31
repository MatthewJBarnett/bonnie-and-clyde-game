"""Small things that lie in a street: what horses leave, fresh and trodden flat, and the grate of a drain. Placed by gutters() in bc/world_buildings_town.py. Origin on the ground."""
from bk import *
mat('dung', None, 1., color='3d2f1c', rough=.95, var=.3); mat('dung_dry', None, 1., color='75603d', rough=1., var=.3)
def lump(p, x, y, z, r, slot, rng, flat=.8, n=12, m=8):
    """One apple: a rounded, slightly squeezed ball with a rough skin."""
    a = np.linspace(0, 2 * np.pi, n + 1); b = np.linspace(-np.pi / 2, np.pi / 2, m); B, C_ = np.meshgrid(b, a, indexing='ij'); q, w = rng.uniform(0, 6.28, 2); k = 1 + .10 * np.sin(3 * C_ + q) * np.cos(2 * B + w) + .05 * np.sin(7 * C_ + 5 * B + q); t = rng.uniform(0, np.pi); s = rng.uniform(1., 1.25)
    X, Y = r * k * np.cos(B) * np.cos(C_) * s, r * k * np.cos(B) * np.sin(C_); p.grid(np.stack([x + X * np.cos(t) - Y * np.sin(t), y + X * np.sin(t) + Y * np.cos(t), np.maximum(z + r * flat * k * np.sin(B), -.004)], -1), slot)
def fresh(p):
    rng = np.random.default_rng(4)
    for i in range(24): d, a = (0, .055, .09, .14)[min(3, i // 4)] * rng.uniform(.6, 1.15), rng.uniform(0, 6.28) + i * 2.4; r = rng.uniform(.024, .034); lump(p, d * math.cos(a), d * math.sin(a), max(r * .6, .075 - d * .62 + rng.uniform(-.008, .008)), r, 'dung', rng)
def trodden(p):
    rng = np.random.default_rng(9)
    for x, y, r in ((0, 0, .13), (.12, .05, .09), (-.10, .08, .08), (.02, -.12, .07)): lump(p, x, y, 0, r, 'dung_dry', rng, flat=.13, n=24, m=9)
    for i in range(34): d, a = .11 + .30 * rng.random() ** 2, rng.uniform(0, 6.28); r = .006 + .020 * rng.random() ** 2; lump(p, d * math.cos(a), d * math.sin(a), .002, r, 'dung_dry', rng, flat=rng.uniform(.35, .7), n=7, m=5)
def drain(p, w=.62, d=.42):
    """Cast-iron grate in its frame, a hand's breadth of dark below. +Y is the kerb."""
    p.box(-w / 2 - .04, w / 2 + .04, -d / 2 - .04, -d / 2, -.05, .012, 'iron', .004); p.box(-w / 2 - .04, w / 2 + .04, d / 2, d / 2 + .04, -.05, .012, 'iron', .004)
    for s in (-1, 1): p.box(s * (w / 2 + .02) - .02, s * (w / 2 + .02) + .02, -d / 2, d / 2, -.05, .012, 'iron', .004)
    for x in np.linspace(-w / 2 + .03, w / 2 - .03, 11): p.box(x - .011, x + .011, -d / 2, d / 2, -.03, .008, 'iron', .003)
    p.box(-w / 2, w / 2, -.012, .012, -.03, .006, 'iron', .003); p.box(-w / 2, w / 2, -d / 2, d / 2, -.012, -.010, 'dung', 0)
piece('horse_dung', 'street', notes='30 cm')(fresh); piece('horse_dung_old', 'street', notes='70 cm, dry and trodden')(trodden); piece('street_drain', 'street', notes='70 x 50 cm; +Y is the kerb')(drain)
