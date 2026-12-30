"""Builds several assets in one Blender session: tools/blender.sh assets-src/weapons/batch.py handguns:revolver longguns:bar
Environment: SIZE=1024 for drafts, NOVIEW=1 to skip pictures, VIEWS=n to limit them. No names: everything.
Lines added to .tmp/weapons/jobs.txt ("module:name [size]") while it runs are done too, with the scripts read afresh."""
import sys, os, traceback, importlib, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); args = sys.argv[1:]; sys.argv = [sys.argv[0], '-']
FILES = ['handguns', 'longguns', 'thrown', 'loot', 'machines']; JOBS = os.path.join(HERE, '..', '..', '.tmp', 'weapons', 'jobs.txt'); SIZE = os.environ.get('SIZE')
def fresh(f):
    for m in ('art', 'wkit', f):
        if m in sys.modules: importlib.reload(sys.modules[m])
    return importlib.import_module(f)
if not args: args = [f'{f}:{n}' for f in FILES for n in fresh(f).ALL]
def take():
    global args
    if os.path.exists(JOBS):
        q = [l.strip() for l in open(JOBS) if l.strip()]
        if q: open(JOBS, 'w').write('\n'.join(q[1:])); return q[0]          # late requests go first
    if args: a = args[0]; args = args[1:]; return a
while a := take():
    if a == 'stop': break
    p = a.split(); f, n = p[0].split(':'); t = time.time(); print('==', a, flush=True)
    if len(p) > 1: os.environ['SIZE'] = p[1]
    elif SIZE: os.environ['SIZE'] = SIZE
    else: os.environ.pop('SIZE', None)
    try: fresh(f).ALL[n]()
    except Exception: print('FAILED', a); traceback.print_exc(file=sys.stdout)
    print('SECONDS', a, round(time.time() - t), flush=True)
