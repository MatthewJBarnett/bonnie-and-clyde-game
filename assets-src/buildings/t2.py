import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bscene import *; from bk import *; import allpieces
bad = []
import traceback, time
for n in REG:
    t = time.time()
    try: p = get(n); print(f'{n} {p.tris()} {time.time() - t:.1f}s', end='; ', flush=True)
    except Exception: bad.append(n); print('\nFAIL', n); traceback.print_exc(limit=-3)
print('\nbad', bad)
