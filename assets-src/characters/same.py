"""Is everybody still the same person? Height, build, face, hair, beard and clothes as described, for all kinds, their variations and all residents.
python same.py          names everybody who would come out different from looks_seal.json, and ends with 1
python same.py seal [catalog.json]     writes the seal anew: only after somebody was changed on purpose; with a catalog for everybody in it
It compares the descriptions, not the finished files: how cloth hangs or skin is painted may get better without a word here."""
import sys, json, hashlib; from build import *
SEAL = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'looks_seal.json')
def st(v):
    if isinstance(v, np.ndarray): return [round(float(x), 3) + 0. for x in v.ravel()] if v.dtype.kind in 'fiub' else [st(x) for x in v]
    if isinstance(v, dict): return {str(k): st(x) for k, x in sorted(v.items(), key=lambda z: str(z[0]))}
    if isinstance(v, (list, tuple)): return [st(x) for x in v]
    if isinstance(v, (float, np.floating)): return round(float(v), 3) + 0.
    if isinstance(v, np.integer): return int(v)
    return v if isinstance(v, (int, str, bool, type(None))) else type(v).__name__
def seal(i): D = describe(i); D.pop('name', None); return {k: hashlib.md5(json.dumps(st(v), sort_keys=True).encode()).hexdigest()[:8] for k, v in D.items()}
if __name__ == '__main__':
    cat = sys.argv[2] if len(sys.argv) > 2 else None; ids = [r['id'] for r in json.load(open(cat))['people']] if cat else list(json.load(open(SEAL))); now = {i: seal(i) for i in ids}
    if sys.argv[1:2] == ['seal']: json.dump(now, open(SEAL, 'w'), indent=0); print('sealed', len(now)); sys.exit()
    was = json.load(open(SEAL)); bad = {i: sorted(k for k in set(now[i]) | set(was[i]) if now[i].get(k) != was[i].get(k)) for i in ids if i in was and now[i] != was[i]}
    for i, k in bad.items(): print(i, 'differs in', ' '.join(k))
    print(len(ids), 'people,', len(bad), 'different,', len([i for i in ids if i not in was]), 'not sealed yet'); sys.exit(1 if bad else 0)
