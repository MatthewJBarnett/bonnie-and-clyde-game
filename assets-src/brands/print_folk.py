"""People, hands, clothes, beasts, machines and scenery for the printed matter, as strong poster shapes. A head is 100 units tall, centred on 0,0."""
from print_kit import *
def head(c, x, y, k, skin='skin', hair='soot', style='slick', turn=0, brow=0, eyes='open', mouth='smile', nose=1, mou=None, beard=None, jowl=0, chin=0, hat=None, hatc='slate', hatb='soot', old=0, r=0, ear=True, neck=False, specs=False, lips=None, fx=False, cheek=.35, wide=1., teeth=None, hy=0):
    """turn -1..1 looks left..right; brow >0 raised, <0 stern; jowl, chin widen and lengthen."""
    S, H = dk(skin, .32), lt(skin, .45); I = dk(skin, .78); L = lips or dk(mix(skin, 'vermilion', .55), .15); t = turn * 9; J = 27 + jowl * 9; Q = 50 + chin * 12
    with c.at(x, y, k, r, fx) as c:
        with c.at(0, 0, 1) as c:
            c.c.scale(wide, 1)
            if neck: c.shape(f'-17,20 17,20 20,80! -20,80!', skin, S, d=(-9, -10), b=3)
            if style == 'bob': c.shape('-38,-40 0,-62 38,-40 45,0 42,34! 24,30 20,-20 -20,-20 -24,30 -42,34! -45,0', hair, None, lt(hair, .2), b=2)
            if style in ('wave', 'long'): c.shape('-36,-42 0,-62 37,-42 48,-6 44,30 52,52 30,56 22,20 -22,20 -30,56 -52,50 -42,28 -48,-6', hair, dk(hair), lt(hair, .28), b=2)
            if style == 'bun': c.shape(ell(0, -58, 17, 13), hair, dk(hair), lt(hair, .3)); c.shape('-36,-44 0,-58 36,-44 41,-8 36,8 -36,8 -41,-8', hair, None, lt(hair, .2), b=2)
            if ear and style not in ('bob', 'wave', 'long'):
                for g in (-1, 1): c.shape(ell(g * 36 + t * .5, 2, 6.5, 10.5, g * 8), skin, S, d=(-2, -2), b=.8)
            f = sp([(-33, -20), (-24, -46), (0, -52), (24, -46), (33, -20), (34, 4), (J + 2, 24), (15 + jowl * 9 + max(0, chin) * 4, Q - 6), (0, Q), (-15 - jowl * 9 - max(0, chin) * 4, Q - 6), (-J - 2, 24), (-34, 4)]); c.shape(f, skin, S, None, d=(-9 + t * .6, -4), b=3.4)
            c.clip(f); c.soft(ell(-20 + t, 14, 10, 8), 'vermilion', 6, cheek); c.soft(ell(21 + t, 15, 9, 8), 'vermilion', 6, cheek * .8); c.soft(ell(-8 + t * .7, -36, 16, 8), H, 6, .7)
            if jowl > .4: c.line(f'-{9 + 6 * jowl},{Q - 9} 0,{Q - 5} {9 + 6 * jowl},{Q - 9}', S, 2.4)
            if chin > .2: c.soft(ell(t * .6, Q - 9, 9, 6), H, 3, .8); c.line(f'{t * .6},{Q - 11} {t * .6 + .6},{Q - 4}', S, 1.6); c.line(f'{-8 + t * .6},{31} {t * .6},{28.5} {8 + t * .6},{31}', S, 1.5)
            for i in range(int(old * 3)): c.line(f'{-15 + t},{-34 + i * 5} {t},{-36 + i * 5} {15 + t},{-34 + i * 5}', S, 1.1)
            if old: [c.line(f'{g * 10 + t},{16} {g * 17 + t},{22} {g * 18 + t},{30}', S, 1.7) for g in (-1, 1)]; [c.line(f'{g * 10 + t},{3} {g * 16 + t},{5.5} {g * 21 + t},{3}', S, 1.2) for g in (-1, 1)]
            c.un()
            # eyes
            for g in (-1, 1):
                X = g * 14 + t; Y = -5; e = eyes; e = ('closed' if g > 0 else 'open') if e == 'wink' else e
                if e in ('closed', 'happy'): c.line(f'{X - 7},{Y + (2 if e == "happy" else -1)} {X},{Y + (-2 if e == "happy" else 2.5)} {X + 7},{Y + (2 if e == "happy" else -1)}', I, 2.4)
                else:
                    h = dict(open=4.4, wide=7, half=4.4, side=4.4, up=5, down=4.4, stern=3.6).get(e, 4.4); q = sp(f'{X - 7.5},{Y}! {X},{Y - h} {X + 7.5},{Y}! {X},{Y + h * .8}'); c.fill(q, 'white'); c.clip(q); dx, dy = dict(side=(3.4 * (1 if turn >= 0 else -1), 0), up=(0, -2.8), down=(0, 2), half=(0, 1)).get(e, (t * .12, 0)); c.fill(ell(X + dx, Y + dy, 3.5), I); c.fill(ell(X + dx - 1, Y + dy - 1.2, 1), 'white'); e == 'half' and c.fill(box(X - 9, Y - 8, 18, 8.2), S); c.un(); c.line(f'{X - 8},{Y} {X},{Y - h - .3 if e != "half" else Y} {X + 8},{Y}', I, 2)
                    if lips: c.line(f'{X + g * 6},{Y - 1} {X + g * 10},{Y - 4}', I, 1.8)
                a, b = (Y - 11 - max(0, brow) * 5 + (3 if brow < 0 else 0)), (Y - 11 - max(0, brow) * 3); hb = 'bone' if hair in ('white', 'bone', 'tin') else dk(hair, .25) if hair != 'soot' else 'soot'
                if style == 'bald' and hair == 'soot': hb = I
                c.fill(limb(f'{X - g * 7},{a + (4 if brow < 0 else 0)} {X},{b - 2.5} {X + g * 9},{b + (0 if brow < 0 else 2)}', [4.2 if not lips else 1.8, 3.6 if not lips else 2, 1.4]), hb)
                if specs: c.line(ell(X, Y, 10.5, 9.5), 'gilt', 1.8); c.fill(ell(X, Y, 10, 9), 'white', .18)
            if specs: c.line(f'{t - 4},-6 {t},-8 {t + 4},-6', 'gilt', 1.8)
            # nose
            n = nose; N = t * 1.5; c.shape(f'{t * .9 - 2.5},-8! {N - 3 * n},4 {N - 8 * n},{12 + 3 * n} {N},{15 + 4 * n} {N + 8 * n},{12 + 3 * n} {N + 3 * n},4 {t * .9 + 2.5},-8!', skin, None); c.line(f'{N + 3 * n},4 {N + 8 * n},{11 + 3 * n} {N + 4 * n},{14 + 4 * n} {N},{15 + 4 * n} {N - 5 * n},{13.5 + 4 * n}', S, 2); c.soft(ell(N - 1, 8 + 2 * n, 2.4 * n, 4 * n), H, 1.4)
            if n > 1.2: c.soft(ell(N, 11 + 3 * n, 6 * n, 4 * n), 'vermilion', 3, .35)
            # mouth
            m, M = mouth, 27; X = t
            if m in ('smile', 'flat', 'frown', 'smirk', 'worry'):
                a = dict(smile=-4, flat=0, frown=4, smirk=0, worry=2)[m]; q = f'{X - 11},{M + a} {X},{M - a * .4} {X + 11},{M + (a if m != "smirk" else -5)}'
                if lips: c.fill(f'{X - 10},{M + a * .6}! {X - 3},{M - 4} {X},{M - 2.4} {X + 3},{M - 4} {X + 10},{M + (a * .6 if m != "smirk" else -4)}! {X},{M + 5.5}', L); c.line(q, I, 1)
                else: c.line(q, I, 2.4); c.line(f'{X - 5},{M + 6 - a * .3} {X},{M + 7 - a * .3} {X + 5},{M + 6 - a * .3}', S, 1.8)
            elif m in ('grin', 'open', 'laugh'):
                u = dict(grin=9, open=14, laugh=16)[m]; q = sp(f'{X - 15},{M - 5}! {X},{M - 2} {X + 15},{M - 5}! {X + 9},{M + u * .6} {X},{M + u} {X - 9},{M + u * .6}'); c.fill(q, '#4a1512'); c.clip(q); c.fill(f'{X - 16},{M - 9}! {X},{M - 7} {X + 16},{M - 9}! {X + 15},{M + 1} {X},{M + 4} {X - 15},{M + 1}', teeth or 'white'); m != 'grin' and c.fill(ell(X, M + u, 8, 5), 'vermilion'); c.un(); c.line(q, L if lips else I, 2 if lips else 1.4)
            elif m in ('o', 'whistle'): z = 5 if m == 'o' else 2.4; c.fill(ell(X, M, z + 3, z + 4), L); c.fill(ell(X, M, z, z + 1), '#3a1210')
            # whiskers
            if beard: c.shape(f'-35,2! -26,14 -14,{19} 0,{18} 14,19 26,14 35,2! 31,34 18,{Q + 14 * beard} 0,{Q + 26 * beard} -18,{Q + 14 * beard} -31,34', hair, dk(hair, .3), lt(hair, .3), d=(-6, -4), b=2.5); c.line(f'{X - 7},{M} {X},{M + 1.5} {X + 7},{M}', I, 2.6)
            if mou:
                w, h, dr = dict(pencil=(11, 2.6, 0), tooth=(7, 7, 0), handle=(24, 7, -7), walrus=(20, 12, 7), huge=(80, 13, -7), brush=(14, 8, 2), droop=(19, 7, 13))[mou]; Y = 21; hh = hair if style != 'bald' or hair != 'soot' else 'soot'
                c.shape(f'{X},{Y - h * .45} {X + w * .4},{Y - h * .5} {X + w},{Y + dr}! {X + w * .45},{Y + h * .6} {X},{Y + h * .35}! {X - w * .45},{Y + h * .6} {X - w},{Y + dr}! {X - w * .4},{Y - h * .5}', hh, dk(hh, .3), lt(hh, .3), d=(-1.5, -1.5), b=.8)
            # hair
            hh = hair
            if hat and style not in ('bob', 'wave', 'bun', 'long'): style = 'under'
            if style == 'slick': c.shape(f'-35,-6! -37,-30 -26,-53 0,-60 27,-54 38,-30 35,-6! 31,-24 22,-37 {-6 + t},-41 -20,-36 -31,-24', hh, None, lt(hh, .35), d=(-4, 5), b=1.6); c.line(f'{-10 + t},-41 -4,-52 4,-58', lt(hh, .4), 1.2); c.soft('-24,-46 -8,-55 -10,-49 -22,-40', lt(hh, .75), 1.4, .8)
            elif style in ('bald', 'under'): [c.fill(f'{g * 36},8! {g * 39},-10 {g * 33},-26! {g * 30},-10', hh) for g in (-1, 1)]; style == 'bald' and c.soft(ell(-10 + t, -42, 9, 4), 'white', 2.5, .8)
            elif style == 'thin': [c.fill(f'{g * 36},8! {g * 41},-12 {g * 33},-30! {g * 30},-10', hh) for g in (-1, 1)]; [c.line(f'-28,{-38 - i * 2} 0,{-51 - i * 2} 28,{-40 - i * 2}', hh, 1.3) for i in range(4)]
            elif style == 'white': c.shape('-36,4! -46,-18 -42,-42 -24,-60 2,-64 28,-58 44,-38 46,-14 36,4! 33,-20 20,-36 -4,-40 -24,-34 -33,-18', hh, dk(hh, .2), None, d=(-5, -3), b=2.4)
            elif style == 'curl': [c.shape(ell(u, v, 9), hh, dk(hh), lt(hh, .2), b=1) for u, v in ((-34, -14), (-36, -28), (-27, -42), (-13, -50), (3, -53), (18, -49), (30, -39), (36, -25), (35, -12))]
            elif style == 'tuft': c.shape('-20,-44! -16,-62 -4,-58 4,-68 10,-58 20,-58 20,-44! 0,-48', hh, dk(hh))
            elif style == 'bob': c.shape(f'-37,2! -40,-30 -24,-56 4,-60 30,-52 40,-28 37,2! 31,-12 26,-26 {t},-30 -26,-24 -31,-10', hh, None, lt(hh, .35), d=(-3, 4), b=1.6)
            elif style in ('wave', 'long'): c.shape(f'-37,4! -42,-26 -26,-55 2,-61 30,-53 42,-26 37,4! 34,-16 {20 + t},-38 {-8 + t},-34 -24,-28 -32,-12', hh, None, lt(hh, .35), d=(-3, 4), b=1.8); [c.line(f'{-30 + i * 14},{-46 - 4 * (i in (1, 2, 3))} {-22 + i * 14},{-52 - 4 * (i in (1, 2, 3))} {-16 + i * 13},{-42}', lt(hh, .3), 1.4) for i in range(5)]
            elif style == 'bun': c.shape(f'-36,0! -39,-26 -24,-52 0,-57 24,-52 39,-26 36,0! 30,-20 14,-34 0,-40 -14,-34 -30,-20', hh, None, lt(hh, .3), d=(-3, 4), b=1.6)
            if hat: hats(c, hat, hatc, hatb, t, hy)
def hats(c, hat, col, band='soot', t=0, y=0):
    s, h = dk(col, .4), lt(col, .3)
    with c.at(0, y) as c:
        if hat in ('fedora', 'cowboy', 'straw', 'plain', 'ranger'):
            W, T = dict(fedora=(56, 78), cowboy=(74, 86), straw=(58, 62), plain=(58, 74), ranger=(70, 90))[hat]
            c.shape({'straw': f'-34,-28! -33,-{T}! 33,-{T}! 34,-28!', 'ranger': f'-31,-28! -26,-70 0,-{T} 26,-70 31,-28!'}.get(hat, f'-34,-28! -32,-60 -24,-{T} -8,-{T - 3} 2,-{T - 10} 12,-{T - 2} 25,-{T - 2} 33,-58 34,-28!'), col, s, h, d=(-6, -3), b=3); c.fill('-35,-30! -34,-44 0,-49 34,-44 35,-30! 0,-37', band)
            u = 14 if hat in ('cowboy',) else 3; c.shape(f'-{W},-{28 + u} -{W * .55},-34 0,-41 {W * .55},-34 {W},-{28 + u} {W * .7},-20 0,-24 -{W * .7},-20', col, s, h, d=(-3, -4), b=1.6)
        elif hat == 'derby': c.shape('-35,-30! -36,-58 -20,-78 0,-82 20,-78 36,-58 35,-30!', col, s, h, d=(-6, -4), b=3); c.fill('-36,-30! -36,-42 0,-47 36,-42 36,-30! 0,-35', band); c.shape('-50,-34 -30,-33 0,-38 30,-33 50,-34 40,-23 0,-28 -40,-23', col, s, h)
        elif hat == 'topper': c.shape('-34,-28! -37,-104! 37,-104! 34,-28!', col, s, h, d=(-8, 0), b=4); c.soft('-26,-98! -18,-98! -18,-46! -25,-46!', lt(col, .7), 3, .7); c.fill('-34,-28! -35,-46! 35,-46! 34,-28!', band); c.shape('-54,-36 -30,-32 0,-36 30,-32 54,-36 42,-22 0,-27 -42,-22', col, s, h)
        elif hat in ('cap', 'police', 'captain', 'station', 'chauffeur'): c.shape(f'-36,-34! -50,-62 -30,-74 0,-78 30,-74 50,-62 36,-34!', col, s, h, d=(-6, -3), b=3); c.shape('-37,-26! -37,-42! 0,-47 37,-42! 37,-26! 0,-31', band, None); c.fill('-36,-27! 0,-32 36,-27! 30,-14 0,-10 -30,-14', '#15120f'); c.line('-28,-18 0,-14 28,-18', '#5a5a5a', 1.4); hat != 'cap' and c.shape(star(0, -54, 9, 4.2, 5) if hat == 'police' else ell(0, -52, 7, 6), 'gilt', dk('gilt'), lt('gilt'))
        elif hat == 'flat': c.shape('-37,-26! -44,-46 -24,-64 6,-66 36,-56 46,-36! 37,-26! 0,-34', col, s, h, d=(-4, -4), b=2.5); c.shape('-32,-30! 0,-37 34,-30! 40,-20 0,-20 -38,-20', col, s)
        elif hat == 'chef': c.shape('-32,-30! -34,-56! 34,-56! 32,-30! 0,-37', 'white', dk('white', .2)); c.shape('-34,-54! -48,-72 -36,-90 -16,-86 0,-98 18,-87 38,-90 48,-72 34,-54! 0,-60', 'white', dk('white', .25), d=(-6, -5), b=3)
        elif hat == 'cloche': c.shape('-41,-8! -42,-40 -26,-64 0,-68 26,-64 42,-40 41,-8! 34,-20 0,-27 -34,-20', col, s, h, d=(-5, -4), b=3); c.fill('-41,-12! -42,-24 0,-36 42,-24 41,-12! 0,-24', band)
        elif hat == 'crown': c.shape('-34,-34! -42,-70! -20,-50! 0,-80! 20,-50! 42,-70! 34,-34! 0,-40', 'gilt', dk('gilt'), lt('gilt', .6)); [c.fill(ell(u, v, 3.4), 'vermilion') for u, v in ((-42, -71), (0, -81), (42, -71))]
        elif hat == 'beret': c.shape('-40,-30! -52,-46 -30,-64 4,-66 38,-56 40,-34! 0,-40', col, s, h, d=(-4, -4), b=2.5); c.line('2,-66 4,-72', col, 3)
        elif hat == 'helmet': c.shape('-40,6! -40,-40 -22,-62 0,-65 22,-62 40,-40 40,6! 32,-18 20,-34 -20,-34 -32,-18', col, s, h, d=(-5, -4), b=3); [c.shape(ell(g * 14, -46, 12, 9), 'sky', 'cobalt', 'white', b=2) and c.line(ell(g * 14, -46, 12, 9), 'gilt', 2.4) for g in (-1, 1)]
        elif hat == 'sheet': pass
def bust(c, x, y, k, coat='slate', shirt='white', tie='vermilion', kind='suit', w=1., r=0, lapel=None, skin='skin'):
    """Shoulders under a head of the same x, y, k."""
    s, h = dk(coat, .38), lt(coat, .18); W = 78 * w
    with c.at(x, y, k, r) as c:
        c.shape('-17,14! 17,14! 18,60 22,84! -22,84! -18,60', skin, dk(skin, .34), d=(-9, -9), b=3)
        if kind == 'gown': c.shape('-20,62 20,62 40,72 62,92 66,190! -66,190! -62,92 -40,72', skin, dk(skin, .3), d=(-8, -4), b=5); c.shape('-62,118! -30,122 0,132 30,122 62,118! 74,190! -74,190!', coat, s, h, d=(-9, -4), b=5); c.line('-52,116! -34,76', coat, 5); c.line('52,116! 34,76', coat, 5); return
        c.shape(f'-24,60! 24,60! {W * .72},76 {W},104 {W * 1.07},190! {-W * 1.07},190! {-W},104 {-W * .72},76', coat, s, h, d=(-10, -5), b=5)
        if kind in ('suit', 'tux', 'white', 'uniform', 'ermine'):
            c.fill('-20,58! 20,58! 13,82! 0,132! -13,82!', shirt); c.soft('4,60! 20,58! 13,82! 3,126!', dk(shirt, .25), 2)
            if kind != 'tux': c.shape('-5,68! 5,68! 4,77! 8,112! 0,126! -8,112! -4,77!', tie, dk(tie), lt(tie), d=(-3, 0), b=1)
            lc = lapel or lt(coat, .08)
            for g in (-1, 1): q = f'{g * 21},56! {g * 31},72! {g * 38},92! {g * 27},95! {g * 32},103! 0,150!  {g * 13},84!'; c.shape(q, lc, dk(lc, .3), d=(-3, -2), b=1.5, ln=s, lw=1); c.shape(f'{g * 20},55! {g * 23},64! {g * 11},80! 0,68!', shirt, dk(shirt, .2), d=(-1, -1), b=.6, ln=dk(shirt, .35), lw=.8)
            if kind == 'tux': [c.shape(f'0,74! {g * 17},66! {g * 17},83!', '#15120f', None, 'slate') for g in (-1, 1)]; c.fill(ell(0, 74.5, 3.4, 4), '#2a2624')
            c.fill(ell(0, 158, 3), s)
        elif kind == 'apron': c.fill('-20,58! 20,58! 13,80! -13,80!', dk(coat, .15)); c.shape('-34,96! 34,96! 54,190! -54,190!', shirt, dk(shirt, .25), b=3); [c.line(f'{g * 33},97 {g * 24},64', shirt, 6) for g in (-1, 1)]
        elif kind == 'overall': c.shape('-34,104! 34,104! 48,190! -48,190!', tie, dk(tie), lt(tie), b=3); [c.line(f'{g * 30},108 {g * 32},70', tie, 8) for g in (-1, 1)]; [c.shape(ell(g * 29, 110, 4), 'gilt', dk('gilt')) for g in (-1, 1)]; [c.shape(f'{g * 19},57! {g * 26},66! {g * 11},82! 0,68!', dk(coat, .12), s) for g in (-1, 1)]
        elif kind == 'dress': c.shape('-22,60! 22,60! 0,98!', skin, dk(skin, .3), d=(-5, -4), b=2); [c.shape(f'{g * 21},56! {g * 34},72! {g * 24},92! 0,104!', shirt, dk(shirt, .2), b=1.5) for g in (-1, 1)]
def hand(c, x, y, k=1, r=0, pose='point', skin='skin', cuff=None, sleeve=None, fx=False, ln=True):
    """A right hand, wrist at 0,0, reaching to +x, about 100 long. cuff/sleeve colours draw an arm back to -x."""
    S, H, I = dk(skin, .3), lt(skin, .4), dk(skin, .62)
    F = dict( # each: points, widths; drawn back to front
        point=(['50,20 66,24 58,33 44,31', '50,9 74,12 66,24 48,22', '48,-3 76,0 70,13 50,12', '44,-15 74,-17 108,-19'], [15, 13], 'th:18,-20 42,-30 62,-22'),
        open=(['40,20 64,34 78,44', '46,9 76,17 96,22', '46,-4 80,-4 104,-3', '42,-16 72,-26 94,-30'], [14, 10], 'th:12,-20 26,-44 44,-58'),
        flat=(['40,17 70,20 90,20', '44,8 80,10 104,9', '46,-2 84,-2 110,-3', '44,-12 78,-13 102,-14'], [13, 10], 'th:14,-16 40,-28 62,-26'),
        fist=(['36,24 58,24 56,34 34,33', '40,12 66,13 62,24 40,23', '41,-1 70,0 66,12 42,11', '39,-14 68,-14 65,-1 42,-1'], [16, 15], 'th:14,-18 38,-26 58,-8 54,8'),
        hold=(['36,24 62,28 60,40 42,40', '40,12 72,16 72,29 50,30', '42,0 76,2 78,16 56,18', '40,-13 74,-14 80,0 62,6'], [15, 12], 'th:14,-20 40,-36 64,-26'),
        pinch=(['36,24 60,30 74,28', '42,12 70,18 84,12', '44,0 76,0 88,-8', '42,-13 72,-20 88,-16'], [14, 10], 'th:14,-18 40,-24 64,-10 84,-14'),
        down=(['34,20 58,28 72,42', '42,10 72,16 88,34', '44,-2 80,0 98,18', '40,-13 74,-14 94,0'], [14, 10], 'th:12,-16 34,-12 50,0'))[pose]
    with c.at(x, y, k, r, fx) as c:
        if sleeve: c.shape('-240,-34! -30,-29! -26,29! -240,40!', sleeve, dk(sleeve), lt(sleeve, .15), d=(0, -9), b=3)
        if cuff: c.shape('-42,-25! -10,-22! -10,23! -40,26!', cuff, dk(cuff, .25), d=(0, -6), b=2, ln=dk(cuff, .4), lw=1)
        th = limb(F[2][3:], [22, 15, 11]) if pose != 'fist' else limb(F[2][3:], [22, 16, 13]); fr = pose in ('fist', 'point', 'down')
        def T(): c.shape(th, skin, S, H, d=(-2, -4), b=1.4, ln=I if ln else None, lw=1.6)
        palm = sp('-12,-17 14,-24 40,-22 50,-4 46,20 32,32 10,28 -12,17')
        if not fr: T()
        ps = [limb(f, F[1]) for f in F[0]]
        if ln: [c.line(p, I, 3.2) for p in ps]; c.line(palm, I, 3.2)
        c.shape(palm, skin, S, H, d=(-4, -6), b=3)
        for p in ps: c.shape(p, skin, S, H, d=(-1, -4), b=1.2, ln=I if ln and pose != 'open' else None, lw=1.1)
        c.fill(palm if pose in ('open', 'flat') else ell(26, 2, 18, 17), skin); c.soft('6,24 34,26 30,33 8,30', S, 3); c.soft(ell(22, -8, 14, 8), H, 6, .5)
        if fr: T(); c.soft(ell(8, -14, 10, 9), skin, 3)
        for f in F[0]:
            if pose in ('open', 'flat'): pass
def arm(c, pts, w=(26, 22, 17), col='slate', hx_=None, k=.34, pose='fist', skin='skin', r=None, cuff='white', fx=False):
    """A sleeve along pts and a hand at its end. The hand points on along the arm unless r is given."""
    p = limb(pts, list(w)); c.shape(p, col, dk(col), lt(col, .2), d=(-2, -3), b=2, ln=dk(col, .5), lw=.7); m = skia.PathMeasure(sp(pts, False), False, 20); q, t = m.getPosTan(m.getLength()); a = math.degrees(math.atan2(t.y(), t.x())) if r is None else r
    hand(c, q.x(), q.y(), k, a, pose, skin, cuff, fx=fx) if not fx else hand(c, q.x(), q.y(), k, a + 180, pose, skin, cuff, fx=True)
def legs(c, x, y, L=90, col='soot', shoe='soot', gap=16, a=(0, 0), w=26, bare=False, r=(0, 0)):
    """Two trousered legs from a hip at x, y; a = how far each foot is swung out."""
    for g, q in ((1, a[1]), (-1, a[0])):
        X, Y = x + g * gap / 2 + q, y + L; c.shape(limb([(x + g * gap / 2, y), (x + g * gap / 2 + q * .55 + g, y + L * .5), (X, Y)], [w, w * .82, w * .74]), col, dk(col), lt(col, .18), d=(-3, 0), b=2)
        with c.at(X, Y + 3, 1, 0, g < 0) as c: c.shape('-9,-6! 8,-6! 24,3 25,8! -10,8!', shoe, None, lt(shoe, .5), d=(-2, 2), b=.8)
def skirt(c, x, y, L=85, col='plum', w=22, sway=0, shoe='soot', skin='skin'):
    for g in (-1, 1): c.shape(limb([(x + g * 7 + sway, y + L - 4), (x + g * 7 + sway + g, y + L + 22)], [10, 6]), skin, dk(skin)); c.shape(f'{x + g * 7 + sway - 5},{y + L + 21}! {x + g * 7 + sway + 6},{y + L + 20}! {x + g * 7 + sway + 14 * g},{y + L + 30} {x + g * 7 + sway - 5 * g},{y + L + 30}!', shoe)
    c.shape(f'{x - w * .62},{y}! {x + w * .62},{y}! {x + w * .9},{y + L * .4} {x + w * 1.15 + sway},{y + L}! {x - w * 1.05 + sway},{y + L}! {x - w * .95},{y + L * .4}', col, dk(col), lt(col, .22), d=(-5, 0), b=4)
def torso(c, x, y, h=70, col='slate', w=27, waist=.8): c.shape(f'{x - w * .5},{y} {x + w * .5},{y} {x + w},{y + h * .12} {x + w * waist},{y + h * .6} {x + w * .86},{y + h}! {x - w * .86},{y + h}! {x - w * waist},{y + h * .6} {x - w},{y + h * .12}', col, dk(col), lt(col, .2), d=(-5, -2), b=4)
# ------------------------------------------------------------------ beasts (about 100 units, centred)
def pig(c, col='salmon', face=True): # front three-quarter bust
    c.shape('-46,-10 -40,-38 -14,-50 14,-50 40,-38 46,-10 44,18 26,42 0,48 -26,42 -44,18', col, dk(col, .3), lt(col, .4), d=(-9, -5), b=5)
    for g in (-1, 1): c.shape(f'{g * 18},-46! {g * 44},-66! {g * 52},-22! {g * 38},-24', col, dk(col, .35), lt(col, .2), d=(-4, -4), b=2.5); c.line(f'{g * 13 - 6},-12 {g * 13},-9 {g * 13 + 6},-12', dk(col, .75), 2.6); c.line(f'{g * 13 - 9},-20 {g * 13},-23 {g * 13 + 8},-21', dk(col, .5), 2)
    c.shape(ell(0, 12, 21, 15), lt(col, .12), dk(col, .3), lt(col, .5), d=(-3, -3), b=2.5, ln=dk(col, .4), lw=1); [c.fill(ell(g * 7, 12, 3.4, 5.4), dk(col, .75)) for g in (-1, 1)]; c.line('-14,33 0,36 14,31', dk(col, .7), 2)
def goose(c, sleep=True):
    c.shape('-52,14 -34,-14 -4,-20 26,-14 58,-24! 48,6 28,24 -8,30 -38,26', 'white', '#a9b3bd', None, d=(-4, -7), b=5); c.shape('-22,-2 6,-14 34,-10 50,-16! 34,8 6,14 -16,10', '#e9e8e2', '#9aa5b0', 'white', d=(-3, -4), b=3)
    for i in range(4): c.line(f'{-8 + i * 11},{7 - i} {4 + i * 11},{4 - i * 2} {12 + i * 10},{-6 - i * 2}', '#8b97a3', 1.2)
    c.shape(limb('-36,8 -50,-6 -44,-24 -30,-28 -18,-24', [28, 20, 17, 18, 17]), 'white', '#a9b3bd', None, d=(-3, -4), b=3); c.shape('-18,-32! 2,-20 2,-13 -18,-17!', 'orange', dk('orange')); c.line('-27,-27 -22,-25 -18,-27', 'soot', 1.8)
def hen(c, col='vermilion', look='down'):
    c.shape('-60,-40! -42,-20 -24,-14 0,-20 16,-40 34,-46 42,-30 40,0 26,26 -4,36 -32,26 -48,2', col, dk(col, .4), lt(col, .3), d=(-6, -6), b=5); [c.shape(f'{-56 + i * 5},{-38 - i * 9}! {-30 + i * 3},{-22 - i * 3} {-26 + i * 5},{-6} {-46 + i * 4},{-14 - i * 3}', dk(col, .12 + .1 * i), dk(col, .5), b=2) for i in range(3)]
    c.shape('-26,-6 2,-12 20,0 6,18 -16,16! -30,8', dk(col, .15), dk(col, .55), lt(col, .3), d=(-3, -4), b=3)
    with c.at(38, -44, 1, 38 if look == 'down' else 0) as c:
        c.shape(ell(0, 0, 15, 13), col, dk(col), lt(col)); c.shape('-8,-10! -12,-26 -4,-20 0,-30 5,-20 12,-24 9,-8!', '#a3150f', None, 'vermilion'); c.shape('13,-3! 27,2! 13,6!', 'lemon', dk('lemon')); c.shape('8,8 14,18 8,24 4,14', '#a3150f'); c.fill(ell(4, -3, 5.4), 'white'); c.fill(ell(6, -2, 2.4), 'soot')
    [c.line(f'{g * 9 - 4},34 {g * 9 - 4},50', 'mustard', 3) and c.line(f'{g * 9 - 13},53! {g * 9 - 4},49! {g * 9 + 6},53!', 'mustard', 2.6) for g in (-1, 1)]
def mule_rear(c, col='tobacco'):
    for g in (-1, 1): c.shape(limb(f'{g * 24},10 {g * 26},50 {g * 23},76 {g * 25},108', [34, 22, 12, 15]), col, dk(col, .5), lt(col, .25), d=(-4, 0), b=3); c.shape(f'{g * 25 - 9},106! {g * 25 + 9},106! {g * 25 + 12},122! {g * 25 - 12},122!', 'soot', None, 'slate')
    c.shape('0,-52 34,-44 48,-14 44,22 24,38 0,30 -24,38 -44,22 -48,-14 -34,-44', col, dk(col, .5), lt(col, .35), d=(-8, -6), b=6); c.soft('-2,-30! 2,-30! 5,34! -5,34!', dk(col, .6), 3); c.shape(limb('0,-44 -3,0 4,38 -8,78', [10, 9, 12, 16]), dk(col, .35), dk(col, .7), lt(col, .1), b=2); c.shape(limb('-6,56 -9,80 -3,100', [16, 20, 4]), 'soot', None, 'slate')
    with c.at(30, -62, .9, 8) as c: # looking back over its hip
        for g in (-1, 1): c.shape(f'{g * 8},-20! {g * 12},-50 {g * 22},-72! {g * 27},-48 {g * 18},-16!', col, dk(col, .5), lt(col, .2)); c.fill(f'{g * 13},-24 {g * 18},-46 {g * 21},-60 {g * 21},-40', dk(col, .45))
        c.shape('-20,-20 0,-28 20,-20 20,0 13,28 0,38 -13,28 -20,0', col, dk(col, .5), lt(col, .3), d=(-5, -4), b=4); c.shape('-13,20 0,16 13,20 14,34 0,42 -14,34', '#d8c4a0', dk('#d8c4a0')); [c.fill(ell(g * 6, 29, 2.4, 3), 'soot') for g in (-1, 1)]; [c.fill(ell(g * 13, -4, 4, 3), 'white') and c.fill(ell(g * 13 - 2, -4, 2.3), 'soot') and c.line(f'{g * 13 - 6},-7 {g * 13 + 6},-7', 'soot', 2) for g in (-1, 1)]
def dog(c, col='tobacco', hat=None, paw=False, star_=False):
    """A patient dog, seated, from the front; head at about 0,-40."""
    w = 'cream'
    c.shape('-24,-10 24,-10 34,30 40,74 30,92! -30,92! -40,74 -34,30', col, dk(col, .45), lt(col, .2), d=(-7, -3), b=5); c.shape('-12,-6 12,-6 14,30 0,52 -14,30', w, dk(w, .3), b=3)
    c.shape(limb('-14,30 -16,64 -15,88', [18, 13, 15]), col, dk(col), lt(col, .2)); c.shape(ell(-16, 92, 11, 6), w, dk(w, .3))
    if paw: c.shape(limb('16,24 34,8 40,-18', [18, 14, 12]), col, dk(col), lt(col, .2)); c.shape(ell(40, -24, 9, 10), w, dk(w, .3)); [c.line(f'{37 + i * 4},-32 {37 + i * 4},-26', dk(w, .5), 1.2) for i in range(3)]
    else: c.shape(limb('14,30 16,64 15,88', [18, 13, 15]), col, dk(col), lt(col, .2)); c.shape(ell(16, 92, 11, 6), w, dk(w, .3))
    for g in (-1, 1): c.shape(f'{g * 16},-68! {g * 34},-66 {g * 38},-40 {g * 32},-22 {g * 22},-36', dk(col, .3), dk(col, .6), lt(col, .05), b=2)
    c.shape('-24,-60 0,-72 24,-60 26,-40 16,-22 13,-8 0,-3 -13,-8 -16,-22 -26,-40', col, dk(col, .4), lt(col, .25), d=(-5, -4), b=4); c.shape('0,-68 5,-44 13,-24 12,-8 0,-3 -12,-8 -13,-24 -5,-44', w, dk(w, .25), d=(-4, -3), b=3); c.shape('-7,-24 0,-27 7,-24 5,-17 0,-14 -5,-17', 'soot', None, 'slate'); c.line('-9,-8 -4,-7 0,-11 4,-7 9,-8', dk(col, .7), 1.4); c.line('0,-14 0,-11', dk(col, .7), 1.4)
    for g in (-1, 1): c.fill(ell(g * 12, -42, 5, 4.6), '#2a1a10'); c.fill(ell(g * 12 - 1.6, -43.6, 1.5), 'white'); c.line(f'{g * 6},-51 {g * 12},-53 {g * 18},-49', dk(col, .55), 2)
    if hat:
        with c.at(0, -32, .62) as c: hats(c, hat, 'bone', 'brick')
    if star_: c.shape(star(0, 14, 10, 4.4, 5), 'gilt', dk('gilt'), lt('gilt'))
def cow(c, col='white', patch='soot', eyes='closed'):
    for g in (-1, 1): c.shape(f'{g * 24},-30! {g * 52},-40 {g * 58},-26 {g * 40},-14 {g * 26},-14', col, dk(col, .35), b=2.5); c.shape(limb(f'{g * 18},-42 {g * 30},-56 {g * 26},-72', [9, 7, 3]), 'bone', dk('bone'))
    q = c.shape('-26,-38 0,-48 26,-38 28,-8 20,28 0,42 -20,28 -28,-8', col, dk(col, .3), None, d=(-7, -3), b=4); c.clip(q); c.fill('-30,-50 -4,-52 -4,-20 -12,4 -32,2', patch); c.un(); c.shape('-20,20 0,12 20,20 22,36 0,48 -22,36', 'salmon', dk('salmon'), lt('salmon')); [c.fill(ell(g * 9, 27, 3, 4), dk('salmon', .7)) for g in (-1, 1)]; c.line('-12,40 0,43 12,39', dk('salmon', .7), 1.8)
    for g in (-1, 1): (c.line(f'{g * 15 - 6},-8 {g * 15},-4 {g * 15 + 6},-8', 'tin' if g < 0 else 'soot', 2.4) if eyes == 'closed' else (c.fill(ell(g * 15, -8, 5, 4), 'white'), c.fill(ell(g * 15 + 2, -8, 2.6), 'soot')))
def horse(c, col='chocolate'):
    for g in (-1, 1): c.shape(f'{g * 6},-52! {g * 14},-76 {g * 20},-50!', col, dk(col))
    c.shape('-20,-52 0,-58 20,-52 22,-28 14,20 16,36 0,46 -16,36 -14,20 -22,-28', col, dk(col, .5), lt(col, .3), d=(-6, -2), b=4); c.fill('0,-46 5,-30 3,10 0,18 -3,10 -5,-30', 'cream'); [c.fill(ell(g * 14, -26, 3.6, 4), 'soot') and c.fill(ell(g * 14 - 1, -27, 1), 'white') and c.fill(ell(g * 8, 32, 2.6, 3.6), 'soot') for g in (-1, 1)]; c.shape('-9,-60 0,-66 9,-60 6,-40 0,-30 -7,-42', 'soot')
def lizard(c, col='sage', up=False):
    if up:
        c.shape(limb('4,40 26,46 46,34 58,40', [16, 12, 7, 2]), col, dk(col), lt(col)); c.shape(limb('0,42 -4,14 2,-14', [28, 26, 18]), col, dk(col, .5), lt(col, .3), b=3); c.fill('-9,40 -10,14 -4,-8 2,12 0,38', 'cream', .8); c.shape('-6,-16 -14,-30 0,-42 16,-38 34,-26 30,-18 10,-14', col, dk(col, .5), lt(col, .3), b=2.5); c.line('8,-20 20,-20 31,-24', 'soot', 1.4); c.fill(ell(8, -34, 5), 'lemon'); c.fill(ell(9, -34, 1.4, 4), 'soot')
        for g in (-1, 1): c.shape(limb(f'{g * 8},36 {g * 22},40 {g * 20},52 {g * 32},54', [10, 8, 6, 5]), col, dk(col), lt(col))
        c.shape(limb('-6,4 -20,12 -28,-2', [8, 7, 6]), col, dk(col)); c.shape(limb('6,0 22,4 32,-6', [8, 7, 6]), col, dk(col))
    else:
        c.shape(limb('30,14 52,10 72,16 84,8', [14, 9, 5, 2]), col, dk(col), lt(col)); c.shape(limb('-34,12 0,8 34,14', [18, 28, 16]), col, dk(col, .5), None, b=3); c.fill('-32,5 0,-5 30,8 0,12', 'cream', .85); c.shape('-30,2 -48,2 -66,14 -60,22 -36,22', col, dk(col), lt(col), b=2); c.line('-50,8! -44,14!', 'soot', 1.8); c.line('-44,8! -50,14!', 'soot', 1.8); c.shape(limb('-62,17 -72,22 -70,28', [4, 3, 2]), 'vermilion')
        for x in (-18, 20): [c.shape(limb(f'{x + g * 4},2 {x + g * 10},-12 {x + g * 4},-22', [8, 6, 5]), col, dk(col), lt(col)) and [c.line(f'{x + g * 4},-22 {x + g * 4 + i * 5},-30', col, 2) for i in (-1, 0, 1)] for g in (-1, 1)]
def steer(c, col='rust'):
    c.shape('-60,-20 -30,-34 20,-30 52,-26 60,-4 54,18 20,22 -30,20 -58,10', col, dk(col, .5), lt(col, .3), d=(-5, -6), b=5)
    for x, a in ((-50, -14), (-34, -2), (38, 6), (50, 18)): c.shape(limb(f'{x},10 {x + a * .4},34 {x + a},56', [18, 11, 8]), col, dk(col, .5), lt(col, .2)); c.fill(box(x + a - 5, 54, 11, 7, 2), 'soot')
    with c.at(-72, -18, .62, -18) as c: cow(c, col, 'cream', 'open')
    c.shape(limb('58,-14 76,-26 82,-6 76,14', [6, 4, 4, 7]), col, dk(col))
def gopher(c):
    col = 'tobacco'; c.shape('-24,60! -28,10 -22,-20 0,-34 22,-20 28,10 24,60!', col, dk(col, .45), lt(col, .3), d=(-6, -4), b=5); c.fill('-13,56 -15,18 0,2 15,18 13,56', 'cream'); [c.shape(ell(g * 17, -32, 6), col, dk(col)) for g in (-1, 1)]; c.soft(ell(0, -4, 18, 8), 'cream', 4); [c.fill(ell(g * 9, -16, 3.6, 4.4), 'soot') and c.fill(ell(g * 9 - 1, -17.5, 1.2), 'white') for g in (-1, 1)]; c.shape(ell(0, -7, 4.5, 3.4), 'soot'); c.fill(box(-5, 0, 4.6, 9, 1), 'white'); c.fill(box(.4, 0, 4.6, 9, 1), 'white'); c.line('-10,-1 0,1 10,-1', dk(col, .6), 1.4)
# ------------------------------------------------------------------ machines and things
def wheel(c, x, y, r, col='cream', spokes=12, tyre='#191614'):
    c.fill(ell(x, y, r), tyre); c.line(ell(x, y, r * .92), '#4a453f', r * .04); c.fill(ell(x, y, r * .66), dk(col, .55)); [c.line(poly([(x, y), (x + r * .64 * math.cos(6.283 * i / spokes), y + r * .64 * math.sin(6.283 * i / spokes))]), col, r * .07) for i in range(spokes)]; c.line(ell(x, y, r * .64), col, r * .09); c.shape(ell(x, y, r * .2), col, dk(col), lt(col), d=(-r * .05, -r * .05), b=r * .04)
def car(c, col='bottle', kind='sedan', wcol='cream', people=None, glass='sky'):
    """A 1932 sort of car from the side, 200 long, wheels on y=0, facing right."""
    s, h = dk(col, .45), lt(col, .4); c.soft(ell(0, 2, 104, 5), 'soot', 3, .45)
    for x in (-62, 66): c.fill(ell(x, -17, 20, 19), '#120f0d')
    if kind == 'sedan': q = '-86,-22! -88,-44 -80,-72 -66,-79 10,-80 18,-76 26,-52! 94,-48 97,-22!'
    else: q = '-96,-22! -98,-38 -84,-50 -60,-52! 20,-52! 94,-48 97,-22!'
    c.shape(q, col, s, h, d=(-3, -7), b=4); c.line('-84,-50 20,-50 95,-45', lt(col, .55), 1.1)
    if kind == 'sedan':
        for a in ('-76,-52! -74,-68 -66,-74 -48,-74! -48,-52!', '-43,-52! -43,-74! -15,-74! -15,-52!', '-10,-52! -10,-74! 8,-74 12,-71 18,-52!'): c.grad(a, [lt(glass, .5), glass, dk(glass, .3)]); c.line(poly(a.replace('!', '')) if 0 else sp(a), s, 1.4)
        [c.line(f'{x},-50! {x},-24!', s, 1) for x in (-46, -12, 20)]; [c.fill(box(x, -44, 7, 1.8, .9), 'tin') for x in (-24, 9)]
    else:
        c.line('20,-52! 10,-77!', 'tin', 2); c.line('12,-76! 22,-53!', lt(glass, .4), 1); c.shape('-70,-52! -88,-60 -78,-68 -40,-62 -34,-52!', dk('tobacco'), None, 'tobacco'); c.line('-8,-52! -12,-60 -4,-62', '#191614', 2); [c.line(f'{x},-50! {x},-24!', s, 1) for x in (-34, 14)]
    [c.line(f'{x},-42 {x + 1},-30', s, 1.3) for x in range(34, 84, 5)]; c.shape('90,-24! 91,-50 97,-52 101,-48 101,-24!', 'tin', dk('tin'), 'white', b=1); c.shape(ell(98, -40, 5, 7), 'lemon', dk('lemon'), 'white', b=1.2); c.line('92,-36 98,-33', 'tin', 2)
    c.shape(sp('34,-20! 40,-32 58,-42 78,-40 92,-28 100,-14! 92,-16 84,-26 66,-31 50,-26 42,-14! -34,-10! -38,-18 -46,-31 -62,-35 -80,-28 -92,-14! -98,-14! -92,-30 -78,-42 -58,-43 -42,-34 -32,-16!'), '#171310', None, '#6b6258', d=(-2, 4), b=1.6); [wheel(c, x, -17, 17, wcol) for x in (-62, 66)]; c.fill(box(98, -20, 8, 4, 2), 'tin'); c.fill(box(-106, -22, 9, 4, 2), 'tin')
    if kind == 'sedan': wheel(c, -96, -34, 11, wcol)
def car_front(c, col='navy', gap=False, tired=False):
    """The face of a car: about 120 wide, 100 tall, centred."""
    s, h = dk(col, .45), lt(col, .4); c.soft(ell(0, 50, 64, 6), 'soot', 4, .5); [c.fill(box(g * 48 - 8, 14, 16, 36, 4), '#171310') for g in (-1, 1)]; c.shape('-38,-6! -34,-46 -24,-56 24,-56 34,-46 38,-6!', col, s, h, d=(-5, -4), b=3); c.grad('-30,-12! -27,-42 -20,-47 20,-47 27,-42 30,-12!', ['white', 'sky', 'slate']); c.line('-12,-14 0,-30', s, 1.6); c.shape('-30,-10 0,-16 30,-10 32,28! -32,28!', col, s, h, d=(-5, -4), b=3)
    for g in (-1, 1): c.shape(f'{g * 28},24! {g * 32},4 {g * 46},-4 {g * 60},4 {g * 64},30! {g * 56},24 {g * 46},16 {g * 36},24 {g * 32},40!', '#171310', None, '#7a7166', d=(-2, 3), b=2); c.shape(ell(g * 38, -4, 11), 'tin', dk('tin'), 'white', b=2); c.grad(ell(g * 38, -4, 8.6), ['white', 'lemon', 'ochre']); tired and c.fill(meet(box(g * 38 - 12, -16, 24, 10), ell(g * 38, -4, 11)), dk(col, .2))
    q = c.shape('-24,-14 0,-20 24,-14 25,8 18,30 0,35 -18,30 -25,8', 'tin', dk('tin'), 'white', d=(-3, -3), b=2); m = sp('-20,2! 0,6 20,2! 17,22 0,29 -17,22'); c.fill(m, '#1a1210'); c.clip(m); n = 9
    for i in range(n):
        if gap and i in (3, 5): continue
        c.shape(box(-20 + i * 40 / n + .5, 0, 40 / n - 1, 30, 1), 'white', '#b7b2a4', d=(-1, 0), b=.6)
    c.un(); c.line(m, dk('tin', .5), 1.4); c.shape(ell(0, -21, 4, 5), 'gilt', dk('gilt'), lt('gilt')); c.shape(box(-56, 38, 112, 6, 3), 'tin', dk('tin'), 'white', d=(0, -2), b=1)
def tyre(c, r=48, w=16, hub=True):
    c.shape(cut(ell(0, 0, r), ell(0, 0, r - w)), '#24201d', '#0c0a09', '#77706a', d=(-5, -5), b=4); n = 44; [c.line(poly([(math.cos(a) * r, math.sin(a) * r), (math.cos(a + .06) * (r - w * .32), math.sin(a + .06) * (r - w * .32))]), '#0c0a09', 1.5) for a in [6.2832 * i / n for i in range(n)]]; c.line(ell(0, 0, r - w * .5), '#4c4640', 1.4); c.line(ell(0, 0, r - w + .6), '#5a534c', 1.2)
def bottle(c, col='bottle', label=None, lc='cream', ltxt='', font='script', tc='vermilion', liquid=None, h=100, kind='soda', cap='tin'):
    """Stands on y=0, h tall."""
    k = h / 100; s, i = dk(col, .5), lt(col, .5)
    with c.at(0, 0, k) as c:
        q = {'soda': '-15,0! -16,-3 -16,-30 -13,-40 -16,-52 -7,-74 -6,-94! 6,-94! 7,-74 16,-52 13,-40 16,-30 16,-3 15,0!', 'tonic': '-19,0! -20,-3 -20,-56 -14,-66! -7,-70! -7,-92! 7,-92! 7,-70! 14,-66! 20,-56 20,-3 19,0!', 'flask': '-22,0! -23,-3 -24,-48 -16,-66 -6,-72 -6,-90! 6,-90! 6,-72 16,-66 24,-48 23,-3 22,0!', 'jar': '-22,0! -24,-4 -24,-62 -18,-72! 18,-72! 24,-62 24,-4 22,0!'}[kind]
        p = c.shape(q, col, s, i, d=(-6, -1), b=3); c.clip(p)
        if liquid: c.fill(box(-30, -58, 60, 60), liquid, .55)
        c.soft('-11,-6! -9,-6! -9,-50! -12,-50!', 'white', 1, .75); c.soft('-4,-74! -2.6,-74! -2.6,-92! -4,-92!', 'white', .6, .7); c.un(); c.shape(box(-8 if kind != 'jar' else -20, -99 if kind != 'jar' else -81, 16 if kind != 'jar' else 40, 7 if kind != 'jar' else 10, 1.5), cap, dk(cap), lt(cap, .7), d=(-2, -1), b=1)
        if label: Q = meet(p, box(-30, label[0], 60, label[1])); c.shape(Q, lc, dk(lc, .25), d=(-4, 0), b=3); ltxt and c.txt(ltxt, 0, label[0] + label[1] / 2, 28, label[1] * .5, font, tc)
def cloud(c, x, y, k, col='white', sh='#9fb3c0'):
    with c.at(x, y, k) as c: q = uni(ell(-26, 0, 18, 13), ell(-8, -10, 20, 18), ell(16, -5, 19, 16), ell(34, 3, 15, 10), box(-40, 0, 88, 12, 6)); c.shape(q, col, sh, None, d=(-4, -7), b=5)
def sun_sky(c, cs, y0=0, y1=None): c.grad(box(0, y0, c.w, (y1 or c.h) - y0), cs)
def wheat(c, x0, x1, y, h, n=60, col='mustard', s=1, dead=False):
    r = np.random.default_rng(s)
    for i in range(n):
        x = r.uniform(x0, x1); H = h * r.uniform(.8, 1.1); b = r.uniform(-.12, .16) * H; k = mix(col, r.choice(['ochre', 'lemon', 'tobacco']), r.uniform(0, .5)); c.line(f'{x},{y} {x + b * .3},{y - H * .5} {x + b},{y - H}', dk(k, .15), h * .025)
        for j in range(6): X, Y = x + b * (1 - .3 * j / 6), y - H + j * h * .055; [c.fill(ell(X + g * h * .022, Y, h * .016, h * .035, g * 24), k) for g in (-1, 1)]
def derrick(c, x, y, h, col='soot', lean=0):
    w = h * .16; T = (x + lean, y - h); f = lambda u, g: (x + g * w * (1 - .78 * u) + lean * u, y - h * u); lw = h * .012
    for g in (-1, 1): c.line(poly([f(0, g), f(1, g)]), col, lw * 1.6)
    n = 7
    for i in range(n): a, b = i / n, (i + 1) / n; c.line(poly([f(a, -1), f(b, 1)]), col, lw * .8); c.line(poly([f(a, 1), f(b, -1)]), col, lw * .8); c.line(poly([f(b, -1), f(b, 1)]), col, lw)
    c.fill(box(T[0] - w * .4, T[1] - h * .03, w * .8, h * .035), col)
def rock(c, k=1, fx=False, dress=None):
    """THE rock. Always this one."""
    with c.at(0, 0, k, 0, fx) as c:
        c.shape('-62,40! -58,4 -44,-16! -30,-44 -4,-52! 14,-40 20,-22! 44,-14 60,14 66,40!', '#b98a5e', '#5d3a2c', '#e8c08a', d=(-10, -8), b=3); [c.line(q, '#5d3a2c', 1.4) for q in ('-44,-16 -30,-6 -34,14', '-4,-52 -2,-28 -14,-4 -8,20', '20,-22 16,0 30,18', '-52,22 -30,26 -14,40')]; c.fill('20,-22! 44,-14 60,14 66,40! 40,40! 34,10', '#8a5a40', .6)
