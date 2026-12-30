"""Several people side by side. python lineup.py <name> <id,id,..> [size]   quick look without Blender (shots/blender/characters/<name>.png)"""
import sys; from build import *
if __name__ == '__main__':
    n, who = sys.argv[1], sys.argv[2].split(','); size = int(sys.argv[3]) if len(sys.argv) > 3 else 512; full = '-f' in sys.argv; parts = []; vs = []
    for k, i in enumerate(who):
        D = describe(i); ps = outfit(D, size); h = D['person'].height
        for q in ps: q['P'] = q['P'] + A(k * 2., 0, 0)
        parts += ps; vs.append((22, 3, A(k * 2., -.03, h * .915), .165) if not full else (22, 3, A(k * 2., 0, h * .5), .97)); print(i, D['preset'], D['origin'], D['age'], flush=True)
    glance(n, parts, vs, (0, 0, 0), 1, size=(330, 420) if not full else (420, 800), spp=6)
