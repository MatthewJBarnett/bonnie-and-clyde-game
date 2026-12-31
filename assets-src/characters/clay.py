"""Shape before skin: heads in grey clay without hair, side by side, and who looks like whom.
    python clay.py <name> <id,id,..>     shots/blender/characters/<name>_1.png .. (front above, side below), and a list of the nearest pairs in millimetres"""
import sys; from build import *; import forms
def bones(i):
    """the finished head of a person: points in mm, middle of the eyes at zero, all heads the same height, so that only shape counts"""
    D = describe(i); M = head(); p = base.person(D['build'], D.get('shape', {}), D.get('tall'), D.get('edit')); D['person'] = p; L = dict(L0); L.update(D['look']); R, _ = forms.apply(M.S @ p.co[M.ids], D, L); return D, R
def compare_(H, raw=False):
    M = head(); N = to_cm(M.S @ M.P0)[::3]; f = (N[:, 1] > 1.5) & (N[:, 2] > -12) & (N[:, 2] < 6); X = []
    for R in H: q = R[f]; q = q - q.mean(0); X.append((q / np.sqrt((q ** 2).sum(1).mean()) * 72).astype('f4'))
    X = np.array(X)
    if raw: return X
    o = np.zeros((len(X), len(X)))
    for a in range(len(X)): o[a] = np.sqrt(((X - X[a]) ** 2).sum(2)).mean(1)
    return o
def compare(H):
    """mean distance of the skin of the face between two people, mm; mesh points correspond"""
    M = head(); N = to_cm(M.S @ M.P0); face_ = (M.S @ (np.isin(np.arange(M.n), np.unique(M.F[M.part == 0]))).astype(float) > .99) & (N[:, 1] > 1.5) & (N[:, 2] > -12) & (N[:, 2] < 6); X = []
    for R in H: q = R[face_]; q = q - q.mean(0); X.append(q / np.sqrt((q ** 2).sum(1).mean()) * 72)
    X = np.array(X); return np.array([[np.linalg.norm(a - b, axis=1).mean() for b in X] for a in X])
if __name__ == '__main__':
    if sys.argv[1] == 'apart': # everybody, men and women by themselves: whoever is nearer than so many mm to somebody gets other bones, until all are apart
        import faces; faces.BONES.clear(); least = float(sys.argv[2]); everyone = [i for i in ids() if i.rsplit('_', 1)[0] not in ('boy', 'girl') and i not in ('boy', 'girl')]; sx = {}; R_ = {}
        for i in everyone: D, R = bones(i); sx[i] = D['build']['sex']; R_[i] = R[::3]
        for s_ in ('male', 'female'):
            w = [i for i in everyone if sx[i] == s_]
            X = compare_([R_[i] for i in w], True); far = lambda x: np.sqrt(((X - x) ** 2).sum(2)).mean(1); d = np.array([far(x) for x in X]) + np.eye(len(w)) * 99
            for turn in range(900):
                a, b = np.unravel_index(d.argmin(), d.shape)
                if d[a, b] >= least: break
                k = max(a, b); i = w[k]; faces.BONES[i] = faces.BONES.get(i, 0) + 1; X[k] = compare_([bones(i)[1][::3]], True)[0]; r = far(X[k]); r[k] = 99; d[k] = r; d[:, k] = r
            print(s_, len(w), 'turns', turn, 'nearest now %.2f mm' % d.min(), 'mean of nearest %.2f' % d.min(1).mean(), flush=True)
        json.dump(faces.BONES, open(faces.BONESF, 'w'), indent=0, sort_keys=True); print(len(faces.BONES), 'people with other bones'); sys.exit()
    n, who = sys.argv[1], sys.argv[2].split(','); H = []; clay = dict(name='clay', col=(.42, .39, .35), r=.62, spec=.4)
    for i in who: D, R = bones(i); H.append(R)
    d = compare(H) + np.eye(len(H)) * 99; near = sorted((d[a].min(), who[a], who[d[a].argmin()]) for a in range(len(who))); print('mean of nearest %.2f mm' % np.mean([q[0] for q in near])); [print('%.2f %s ~ %s' % q) for q in near[:16]]
    if '-n' in sys.argv: sys.exit()
    Fl = light()[0]; M = head(); per = 12
    for k in range(0, len(who), per):
        ps, vf, vs = [], [], []
        for j, R in enumerate(H[k:k + per]): R = R.copy(); fx = light()[2]; N = vnormals(R, M.F2); R[fx[:, 0]] = (R[fx[:, 1]] + R[fx[:, 2]]) / 2; e = R[:, 2].max() - .115; ps.append(part('h', R + A(j * 2., 0, 0), Fl, clay, None, N)); vf.append((14, 2, A(j * 2., -.04, e), .155)); vs.append((90, 2, A(j * 2., -.085, e), .165))
        for nm, v in (('f', vf), ('s', vs)): glance(f'{n}_{nm}{k // per + 1}', ps, v, (0, 0, 0), 1, size=(200, 250), spp=9, lens=85, sky=.30, key=1.15, bg=(.06, .058, .054), keydir=(-1.2, 1.1, 1.6))
    from PIL import Image
    d_ = os.path.join(ROOT, 'shots', 'blender', 'characters'); ims = [Image.open(os.path.join(d_, f'{n}_{s}{k // per + 1}.png')).convert('RGB') for k in range(0, len(who), per) for s in 'fs']; o = Image.new('RGB', (max(i.width for i in ims), sum(i.height for i in ims))); y = 0
    for im in ims: o.paste(im, (0, y)); y += im.height
    o.save(os.path.join(d_, n + '.png')); print(o.size)
