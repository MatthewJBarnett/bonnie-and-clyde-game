"""Nothing goes through anything: how many cm of a person go through their own clothes, in the clips one sees, every fourth picture.
  python3 assets-src/people/through.py [--art <checkout with SourceArt>] [--cast <folder with <id>/body.glb>] [--who a,b] [--only clip,clip] [--worst 30] [--csv file]
Whole meshes with all their weights, as the game draws them. Needs numpy and scipy, no Blender and no Unreal.
  hand   a hand or a forearm is in the coat, the belt, the skirt, the trousers or the head
  layer  trousers, legs or shirt come out through the coat or the skirt that hangs over them
What already is so in the pose at rest is the fault of the model and is told once, as `rest`."""
import os, sys, glob, argparse, numpy as np
from scipy.spatial import cKDTree
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import check_clips as c
SEEN = ('idle idle_2 idle_3 look guard walk walk_b walk_l walk_r run run_b run_l run_r sprint crouch_idle crouch_walk aim_pistol aim_rifle reload reload_shotgun reload_rifle reload_round equip holster equip_long holster_long '
        'talk talk_2 nod shrug_ laugh point_ refuse beg_ wave tip_hat lean_wall smoke light_cigarette sit sit_talk sit_smoke doze_sit read_sit read write sweep wipe phone carry carry_walk pickup search use drive sit_car enter_car_l exit_car_l '
        'hands_up cower fear_start fear_low fear_head fear_counter fear_down sit_up sit_rise sit_drop sit_fear counter_alarm counter_drawer counter_bag hit stagger dive_aside get_up_front get_up_back down death vault jump fall held grapple hotwire').split()
OVER = ('jacket', 'coat', 'skirt', 'dress', 'cardigan', 'apron', 'overcoat', 'duster', 'robe', 'suit', 'top', 'vest', 'waistcoat')
UNDER = ('trousers', 'pants', 'overalls', 'stockings', 'shirt', 'skin_body', 'skin_hands', 'vest', 'waistcoat', 'blouse', 'breeches')
SKIP = ('hair', 'eye', 'lash', 'brow', 'teeth', 'tongue', 'gum', 'cornea')

class Whole:
    """every skinned piece of a person: points, normals, four bones each"""
    def __init__(s, path):
        s.b = c.Body(path); j, d = c.load(path); s.pieces = []
        for n in j['nodes']:
            if 'mesh' not in n or 'skin' not in n: continue
            for p in j['meshes'][n['mesh']]['primitives']:
                a = p['attributes']; m = (j['materials'][p['material']]['name'] if 'material' in p else '').lower()
                if 'JOINTS_0' not in a or any(w in m for w in SKIP): continue
                v, nr, jo, we = (c.read(j, d, a[k]) for k in ('POSITION', 'NORMAL', 'JOINTS_0', 'WEIGHTS_0')); live = np.unique(c.read(j, d, p['indices']).astype(int)) if 'indices' in p else np.arange(len(v)); v, nr, jo, we = v[live], nr[live], jo[live], we[live]; s.pieces.append((m, v, nr, jo.astype(int), we / np.maximum(we.sum(1, keepdims=True), 1e-6)))
        s.G = np.stack([np.eye(3)] * len(s.b.names)); s.r = np.random.default_rng(3); I = s.b.ix
        arm = [I[k + e] for k in ('hand', 'lower_arm') for e in ('_l', '_r') if k + e in I] + [k for n, k in I.items() if n.startswith(('finger', 'thumb'))]; full = arm + [I[k + e] for k in ('upper_arm', 'shoulder') for e in ('_l', '_r') if k + e in I]
        def cut(piece, keep, most):
            m, v, nr, jo, we = piece; k = np.flatnonzero(keep(jo[np.arange(len(jo)), we.argmax(1)])); k = s.r.permutation(k)[:most]; return v[k], nr[k], jo[k], we[k]
        add = lambda L: tuple(np.concatenate(x) for x in zip(*L)) if L else None
        s.arm = add([cut(q, lambda b: np.isin(b, arm), 900) for q in s.pieces]); pick = s.r.permutation(len(s.arm[0]))[:1500]; s.arm = tuple(x[pick] for x in s.arm)
        s.trunk = s.outward(add([cut(q, lambda b: ~np.isin(b, full), 5000) for q in s.pieces]))
        def over(m): return any(w in m for w in OVER) and not any(w in m for w in ('trousers', 'shirt'))
        s.over = [(q[0], s.outward(cut(q, lambda b: ~np.isin(b, full), 6000))) for q in s.pieces if over(q[0])]
        s.full = [(q[0], s.outward(cut(q, lambda b: np.ones(len(b), bool), 10 ** 7))) for q in s.pieces if over(q[0])]
        s.under = [(q[0], cut(q, lambda b: ~np.isin(b, full), 2500)) for q in s.pieces if any(w in q[0] for w in UNDER)]
        s.rest = s.layers(s.b.rest[None], s.b.restM[None])[0]
    def outward(s, q):
        """without the lining, which looks at the body"""
        v, nr, jo, we = q; k = jo[np.arange(len(jo)), we.argmax(1)]; mid = s.b.rest[k].copy(); mid[:, 1] = v[:, 1]; low = np.isin(k, [s.b.ix[n + e] for n in ('upper_leg', 'lower_leg') for e in ('_l', '_r')]); mid[low, 0] *= .35; f = ((v - mid) * nr * np.array([1, 0, 1])).sum(1) > 0; return tuple(x[f] for x in q)
    def place(s, q, P, M):
        v, nr, jo, we = q; R = M @ np.transpose(s.b.restM, (0, 2, 1)); t = P - np.einsum('kij,kj->ki', R, s.b.rest); X = np.einsum('vq,vqij->vij', we, R[jo]); return np.einsum('vij,vj->vi', X, v) + np.einsum('vq,vqi->vi', we, t[jo]), np.einsum('vij,vj->vi', X, nr)
    @staticmethod
    def depth(pts, V, N, reach, over=False):
        """cm that points are below a surface (above: negative); far from it: nan. over: only what is straight above or below it, not beside its edge"""
        d, i = cKDTree(V).query(pts, k=6, distance_upper_bound=reach); g = np.isfinite(d); i = np.where(g, i, 0); u = N[i] / np.maximum(np.linalg.norm(N[i], axis=2, keepdims=True), 1e-6); h = -((pts[:, None] - V[i]) * u).sum(2); h[~g] = np.nan; ok = g.sum(1) >= 5; out = np.full(len(pts), np.nan); out[ok] = np.nanmedian(h[ok], 1) * 100
        if over: side = np.sqrt(np.maximum(d[:, 0] ** 2 - np.nan_to_num(h[:, 0]) ** 2, 0)); out[~(side < .012)] = np.nan
        return out
    def layers(s, P, M):
        out = np.zeros(len(P)); s.what = [''] * len(P)
        for f in range(len(P)):
            for io, (mo, q) in enumerate(s.over):
                V, N = s.place(q, P[f], M[f])
                for iu, (mu, w) in enumerate(s.under):
                    if mu == mo or ('vest' in mo and 'vest' in mu): continue
                    p, _ = s.place(w, P[f], M[f]); d = -s.depth(p, V, N, .05, True); base = s.base.get((io, iu)) if hasattr(s, 'base') else None
                    if base is None: s.first = getattr(s, 'first', {}); s.first[(io, iu)] = d; x = np.nan_to_num(d, nan=-9); x = x[x < 4]
                    else: x = np.where(np.nan_to_num(base, nan=9) < .3, np.nan_to_num(d, nan=-9), -9)
                    v = float(np.sort(x)[-max(3, len(x) // 400)]) if len(x) > 3 else 0
                    if v > out[f]: out[f] = v; s.what[f] = mu.split('_')[1 if '_' in mu else 0] + ' through ' + mo.split('_')[1 if '_' in mo else 0]
        if not hasattr(s, 'base'): s.base = getattr(s, 'first', {})
        return out
    def hands(s, P, M):
        out = np.zeros(len(P))
        for f in range(len(P)): p, _ = s.place(s.arm, P[f], M[f]); V, N = s.place(s.trunk, P[f], M[f]); x = np.nan_to_num(s.depth(p, V, N, .09), nan=0); out[f] = float(np.sort(x)[-6])
        return out

if __name__ == '__main__':
    q = argparse.ArgumentParser(); q.add_argument('--art', default=os.environ.get('BC_ART_ROOT', os.path.join(HERE, '..', '..'))); q.add_argument('--cast'); q.add_argument('--who'); q.add_argument('--only'); q.add_argument('--worst', type=int, default=30); q.add_argument('--csv'); o = q.parse_args()
    root = os.path.join(o.art, 'unreal', 'BonnieClyde', 'SourceArt'); C = {}
    for area in ('characters', 'cast', 'people'): C.update({os.path.basename(p)[:-4]: p for p in glob.glob(os.path.join(root, area, 'anim', '*.glb'))})
    folk = o.cast or os.path.join(root, 'characters'); who = o.who.split(',') if o.who else sorted(os.path.basename(os.path.dirname(p)) for p in glob.glob(os.path.join(folk, '*', 'body.glb'))); rows = []
    for w in who:
        W = Whole(os.path.join(folk, w, 'body.glb')); clips = o.only.split(',') if o.only else SEEN + ['idle_' + w]; print(f'{w}: at rest {W.rest:.1f} cm', file=sys.stderr, flush=True); rows.append((float(W.rest), w, 'rest', 'layer', 0., ''))
        for n in clips:
            if n not in C: continue
            P, M, T = c.clip(C[n], W.b); F = len(P); g = np.arange(0, F, 4); a = W.layers(P[g], M[g]); i = int(a.argmax()); rows.append((float(a[i]), w, n, 'layer', g[i] * T / max(1, F - 1), W.what[i]))
            a = W.hands(P[g], M[g]); i = int(a.argmax()); rows.append((float(a[i]) - c.TOUCH.get(n, 0), w, n, 'hand', g[i] * T / max(1, F - 1), ''))
    rows.sort(key=lambda r: -r[0]); bad = [r for r in rows if r[0] > 1]; print(f'{len(who)} people, {len(rows)} measures, {len(bad)} over 1 cm, {sum(r[0] > 3 for r in rows)} over 3 cm\n\n| cm | Who | Clip | What | Second |\n|---|---|---|---|---|')
    for r in bad[:o.worst]: print(f'| {r[0]:.1f} | {r[1]} | {r[2]} | {r[3]} {r[5]} | {r[4]:.2f} |')
    if o.csv: open(o.csv, 'w').write('cm,who,clip,kind,second,what\n' + ''.join(f'{r[0]:.2f},{r[1]},{r[2]},{r[3]},{r[4]:.2f},{r[5]}\n' for r in rows))
