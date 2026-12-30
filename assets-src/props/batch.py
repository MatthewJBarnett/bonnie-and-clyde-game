"""Runs a job list so a machine slot is used well: tools/blender.sh assets-src/props/batch.py list.txt [minutes]
Lines: 'rail <name> [--draft --view=0 ...]' (Cycles from the modelling scripts) or 'view props/<name>:0,1' (Cycles from the finished GLB). Finished lines are removed, new ones may be added while it runs."""
import sys, os, time, runpy, traceback, importlib
H = os.path.dirname(os.path.abspath(__file__)); f = sys.argv[1]; end = time.time() + 60 * float(sys.argv[2] if len(sys.argv) > 2 else 15)
sys.path[:0] = [H, os.path.join(H, '..', 'rail')]
while time.time() < end:
    L = [l.strip() for l in open(f) if l.strip()]
    if not L: break
    open(f, 'w').write('\n'.join(L[1:]) + '\n'); a = L[0].split(); t = time.time(); print('>>', L[0], flush=True)
    try:
        if a[0] == 'rail':
            for m in ('tex', 'rk', 'parts', 'freight', 'line', 'loco', 'passenger', 'structures', 'big', 'build', 'stage'): sys.modules.pop(m, None)
            sys.argv = ['build.py'] + a[1:]; import build; build.main()
        else:
            for m in ('stage', 'rk', 'build'): sys.modules.pop(m, None)
            sys.argv = [a[0] + '.py'] + a[1:]; runpy.run_path(os.path.join(H, a[0] + '.py'), run_name='__main__')
    except SystemExit as e: print('exit', e.code) if e.code else None
    except BaseException: traceback.print_exc()
    print('<<', L[0], f'{time.time() - t:.0f}s', flush=True)
