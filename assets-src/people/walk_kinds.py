"""Which walk each townsperson has, by age, girth and sex, into Content/Data/walks.json: python3 assets-src/people/walk_kinds.py <SourceArt/characters>"""
import sys, glob, json, os; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); import check_clips as c, numpy as np
R = os.path.join(sys.argv[1], ''); J={x['id']:x for x in json.load(open(R+'catalog.json'))['people']}; o={}
for p in sorted(glob.glob(R+'*/body.glb')):
    i=p.split('/')[-2]
    j,d=c.load(p);
    N=j['nodes']; q=j['skins'][0]; a=j['accessors'][q['inverseBindMatrices']]; v=j['bufferViews'][a['bufferView']]; M=np.frombuffer(d,'f4',a['count']*16,v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,4,4).transpose(0,2,1); O=np.linalg.inv(M.astype(float))[:,:3,3]; ix={N[k]['name']:n for n,k in enumerate(q['joints'])}
    lo,hi=O[ix['spine']][1]-.02,O[ix['chest']][1]; arm=[ix[k+e] for k in('upper_arm','lower_arm','hand') for e in('_l','_r')]; X=[]
    for n in N:
        if 'mesh' not in n or 'skin' not in n: continue
        for pr in j['meshes'][n['mesh']]['primitives']:
            m=j['materials'][pr['material']]['name']
            if not (m.startswith('cloth') or m.startswith('skin_body')): continue
            at=pr['attributes']; V=c.read(j,d,at['POSITION']); q0=c.read(j,d,at['JOINTS_0']).astype(int); w=c.read(j,d,at['WEIGHTS_0']); k=q0[np.arange(len(q0)),w.argmax(1)]; g=(V[:,1]>lo)&(V[:,1]<hi)&~np.isin(k,arm)&(np.abs(V[:,0])<.3); X.append(V[g])
    X=np.concatenate(X); wd=np.percentile(X[:,0],97)-np.percentile(X[:,0],3); dp=np.percentile(X[:,2],97)-np.percentile(X[:,2],3); o[i]=(wd+dp)/2/J.get(i,{}).get('tall',1.7) if i in J else 0
def kind(x, girth):
    """girth: half of width and depth of the waist, against the height"""
    if x['age'] < 14: return 'walk_young'
    if x['age'] >= 63: return 'walk_old'
    if girth >= .188: return 'walk_stout'
    return 'walk_woman' if x['sex'] == 'female' else 'walk_young' if x['age'] <= 33 else 'walk'
K = {i: kind(J[i], g) for i, g in sorted(o.items()) if i in J}
json.dump(K, open(os.path.join(HERE, '..', '..', 'unreal', 'BonnieClyde', 'Content', 'Data', 'walks.json'), 'w'), indent=1); print({k: list(K.values()).count(k) for k in sorted(set(K.values()))})
