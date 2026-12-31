"""python3 make_later.py <name>... | all [--look]: builds rare.py into this folder, with catalog_places_2.json. PLACES: the folder assets-src/places of the checkout to use."""
import importlib.util as u, os, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); P = os.environ.get('PLACES') or os.path.normpath(os.path.join(HERE, '../../../../../assets-src/places')); sys.path[:0] = [P, HERE]
T = tempfile.mkdtemp(); os.makedirs(T + '/props'); os.environ['BC_SOURCEART'] = T          # built aside first: make.py writes to props/ and catalog_places.json
import make, json, shutil
make.OTHER['neon_red_tube'] = ((1., .10, .06), 1., .3); make.rk.DEFS['neon_red_tube'] = ('const', dict(color=(1., .10, .06), rough=.3, emit=(1., .10, .06, 6.)), 1., 'neon_red_tube', None, 1.)
s = u.spec_from_file_location('rare', os.path.join(HERE, 'rare.py')); rare = u.module_from_spec(s); s.loader.exec_module(rare); make.define(); make.rk.DEFS['neon_red_tube'] = ('const', dict(color=(1., .10, .06), rough=.3, emit=(1., .10, .06, 6.)), 1., 'neon_red_tube', None, 1.); make.models.ITEMS = rare.ITEMS
a = sys.argv[1:]; names = [x for x in a if x[0] != '-']; names = list(rare.ITEMS) if names == ['all'] else names; t = os.path.join(HERE, 'catalog_places_2.json')
for n in names:
    try: make.one(n, a)
    except Exception as e: import traceback; print('FAILED', n, e); traceback.print_exc(limit=-3); continue
    rows = json.load(open(t)) if os.path.exists(t) else []; new = json.load(open(T + '/props/catalog_places.json')); row = next(r for r in new if r['name'] == n); row['build'] = 'make_later.py ' + n
    shutil.move(f'{T}/props/{n}.glb', f'{HERE}/{n}.glb'); json.dump(sorted([r for r in rows if r['name'] != n] + [row], key=lambda r: r['name']), open(t, 'w'), indent=1)
shutil.rmtree(T)
