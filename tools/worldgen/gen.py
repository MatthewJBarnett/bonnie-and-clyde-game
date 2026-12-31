"""Builds the whole map. About eight minutes on four cores, 3.5 GB of memory.
    python3.13 -m venv .venv && .venv/bin/pip install -r tools/worldgen/requirements.txt
    .venv/bin/python tools/worldgen/gen.py [--fast] [--shots DIR]
WARNING. The streets were renamed on 31 December 2026 (docs/HISTORY.md, "Places"). Lots are dealt street by street in the order of the names, so a new run deals part of West Dallas and
Stringtown differently from the data in Content/Data/World, by which missions, houses and maps already built were made. Do not run it for small changes: a house, a trade or a thing
in a yard goes into CHANGED, KIND_OF and SITES of Content/Python/bc/world_buildings_lots.py. After a real change of the land, rebuild everything named in docs/unreal/build-the-world.md, "The data".
--fast reuses the eroded ground from the last run (kept in .tmp/worldgen). --shots draws preview maps."""
import hashlib, os, pickle, resource, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); TMP = os.path.abspath(os.environ.get('BC_WORLD_TMP') or os.path.join(os.path.dirname(__file__), '..', '..', '.tmp', 'worldgen')); os.makedirs(TMP, exist_ok=True); os.environ.setdefault('NUMBA_CACHE_DIR', os.path.join(TMP, 'numba')); sys.dont_write_bytecode = True
import numpy as np
import geo, terrain, network, towns, cover, under, export, scatter, houses, check

def sources():
    """What the ground is made from. The kept ground may be older: harmless after a change to streets or lots, wrong after one to rivers, heights or towns."""
    h = hashlib.sha1(); [h.update(open(p, 'rb').read()) for p in (geo.__file__, terrain.__file__, sys.modules['num'].__file__, os.path.join(geo.DATA, 'locations.json'))]; return h.hexdigest()

def main():
    t0 = time.time(); log = lambda s: print('%6.1f s %4.1f GB  %s' % (time.time() - t0, resource.getrusage(resource.RUSAGE_SELF).ru_maxrss / 1e6, s), flush=True); cache = os.path.join(TMP, 'ground.pkl')
    if '--fast' in sys.argv and os.path.exists(cache): H, rv, extra = pickle.load(open(cache, 'rb')); X, Z = terrain.grid(geo.N, 1.); m = terrain.masks(X, Z); del X, Z
    else: H, rv, m, extra, _ = terrain.make(log); extra = dict(dune=extra['dune']); pickle.dump((H, rv, extra), open(cache, 'wb'), protocol=4); open(cache + '.txt', 'w').write(sources())
    if not os.path.exists(cache + '.txt') or open(cache + '.txt').read() != sources(): log('NOTE: the kept ground is older than geo.py, terrain.py, num.py or locations.json. The final map needs a run without --fast')
    H = H.astype(np.float32); net, rail, cost, low, acc = network.build(H, rv, log); bridges, cross = network.elevate(H, net, rail, rv, log); levees = network.levee_lines(rv); L = towns.build(H, net, rail, rv, levees, log); pad_d, pad_i = towns.pads(H, L, log)
    levees, D, T, rail_d = network.grade(H, net, rail, bridges, rv, levees, log); towns.surface(H, net, rail, rv, levees, L, log); towns.level(H, net, rail, L, log); road = D - T[1]; ditch = T[2].copy(); del D, T; tunnels, hole = under.build(H, rv, road, log); paths = network.paths(H, cost, low, acc, net, tunnels, log); walls, feet = houses.ask(net, L, log); cov = cover.make(H, net, rail, rv, L, walls, feet, pad_d, pad_i, road, ditch, rail_d, paths, bridges, m, extra, log); cov['hole'] = hole; del pad_d, pad_i, road, ditch, rail_d, m, extra
    export.write(H, net, rail, rv, L, bridges, cross, levees, paths, tunnels, cov, under.horizon(H), log); export.dump('scatter', scatter.data()); log('written to ' + geo.OUT)
    if '--shots' in sys.argv: import shots; shots.draw(sys.argv[sys.argv.index('--shots') + 1], log)
    return check.run()
if __name__ == '__main__': sys.exit(1 if main() else 0)
