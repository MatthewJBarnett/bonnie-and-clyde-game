"""sheet.py <jobs.txt>: each line `<image> <cols> <dx> <dz> <view> name name ...` draws pieces side by side on a rack, seen from the street.
A name may carry /slot=slot2, /slot=#tint, /rot=90. view: distance factor (1 = all in view), n at the end = night, @x,y,z>x,y,z>lens = own camera."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bscene import *; from bk import *; import allpieces
def sheet(out, cols, dx, dz, view, *names):
    cols, dx, dz = int(cols), float(dx), float(dz); S = Scene(night=view.endswith('n')); view = view.rstrip('n'); rows = math.ceil(len(names) / cols)
    for i, q in enumerate(names):
        n, *o = q.split('/'); sw = {}; ti = {}; r = 0
        if n == '-': continue
        for e in o:
            a, b = e.split('=')
            if a == 'rot': r = float(b)
            elif b[0] == '#': ti[a] = b[1:]
            else: sw[a] = b
        S.put(get(n), (i % cols - (cols - 1) / 2) * dx, 0, (rows - 1 - i // cols) * dz, r, sw, ti)
    S.light((48, 228)); H = rows * dz; W = cols * dx; S.ground('concrete', -.02)
    if '@' in view: a, b, c = view[1:].split('>'); S.shot(out, [float(t) for t in a.split(',')], [float(t) for t in b.split(',')], float(c), (1100, 740), 20); return
    v = float(view); d = max(W, H * 1.45) * 1.02 * v; S.shot(out, (-W * .22, -d, H * .5 + .6), (0, 0, H * .5 - .15), 36, (1200, int(1200 * min(1., max(.5, H / W * 1.02)))), 18)
for l in open(sys.argv[1]):
    if l.startswith('scene '):
        import assemble; q = l.split()[1]; assemble.shots(q.split(':')[0], q.split(':')[1].split(',') if ':' in q else None)
    elif l.strip() and l[0] != '#': sheet(*l.split())
