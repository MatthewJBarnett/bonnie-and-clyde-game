"""sheet.py <image> <cols> <dx> <dz> <lens> name name ... : pieces side by side on a rack, seen from the street. A name may carry /slot=slot2 or /slot=#tint."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bscene import *; from bk import *; import allpieces
out, cols, dx, dz, view = sys.argv[1], int(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4]), sys.argv[5]; names = sys.argv[6:]
S = Scene(night=view.endswith('n')); rows = math.ceil(len(names) / cols)
for i, q in enumerate(names):
    n, *o = q.split('/'); sw = {}; ti = {}; r = 0
    for e in o: a, b = e.split('='); (ti.__setitem__(a, b[1:]) if b[0] == '#' else sw.__setitem__(a, b)) if a != 'rot' else None; r = float(b) if a == 'rot' else r
    S.put(get(n), (i % cols - (cols - 1) / 2) * dx, 0, (rows - 1 - i // cols) * dz, r, sw, ti)
S.light((48, 228)); H = rows * dz; W = cols * dx; S.ground('concrete', -.02)
v = float(view.rstrip('n')); d = max(W, H * 1.45) * 1.02 * v; S.shot(out, (-W * .22, -d, H * .5 + .6), (0, 0, H * .5 - .15), 36, (1200, int(1200 * min(1., max(.5, H / W * 1.02)))), 20)
