"""Builds every piece (or those that match the arguments) without writing files, to find errors. t2.py [words]"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bk import *; import allpieces, traceback, time
bad = {}; n_ = 0; t0 = time.time(); big = []
for n in REG:
    if sys.argv[1:] and not any(w in n for w in sys.argv[1:]): continue
    try: p = get(n); n_ += 1; big.append((p.tris(), n)); assert np.isfinite(p.bounds()[0]).all(); [p.mesh_arrays(k) for k in list(p.nodes)[:1]]
    except Exception: e = traceback.format_exc(limit=-3); k = e.splitlines()[-1] + e.splitlines()[-4]; bad.setdefault(k, [e, []])[1].append(n)
for e, l in bad.values(): print(e, l[:6], len(l))
big.sort(); print(n_, 'pieces', sum(b[0] for b in big), 'tris', round(time.time() - t0, 1), 's; largest', big[-6:])
