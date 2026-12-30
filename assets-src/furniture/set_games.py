from set_goods import *; from set_bar import bentwood
def chips(n, m, x, y, z=0): 
    for i in range(n): cyl(m, .0195, .0032, (x + rnd(-.0012, .0012), y + rnd(-.0012, .0012), z + i * .0033), 28, .0006, bottom=False)
def card(i, x, y, z, rz, face=True): 
    s, k = divmod(i, 13); (flatpic('cards', .063, .089, (x, y, z), rz, .0003, (k / 13, 1 - (s + 1) / 4, (k + 1) / 13, 1 - s / 4)) if face else flatpic('cardback', .063, .089, (x, y, z), rz, .0003))
def pokerclutter():
    r = np.random.default_rng(8); C = ['enam_red', 'button_white', 'pm_blue', 'enam_red']
    for p in range(4):
        a = p * pi / 2; c, s = cos(a), sin(a)
        with at(.33 * c, .33 * s, 0, rz=degrees(a) + 90):
            for i in range(5): t = (i - 2) * 11; card(int(r.integers(52)), (i - 2) * .026, .012 * -((i - 2) ** 2) * .2, .0004 * i, -t, p == 0 or p == 2)
            for j in range(3): chips(int(r.integers(3, 14)), C[j], .10 + j * .044, .02 + r.uniform(-.01, .01))
        if p % 2: 
            with at(.38 * cos(a + .7), .38 * sin(a + .7)): tumbler(.034, .075); lathe('g_amber', [(0, .009), (.0285, .009), (.030, .034), (0, .034)], segs=24, gv=False)
    for i in range(16): chips(1, C[i % 3], r.normal(0, .06), r.normal(0, .06), .0033 * (i % 2)); 
    for i in range(3): 
        with at(r.normal(0, .06), r.normal(0, .06), .007 + i * .0006, rz=r.uniform(0, 360)): flatpic(f'bill_{[1, 5, 10][i]}', .155, .0655, curl=.006)
    for i in range(20): card(0, .16, -.05, i * .0006, 12 + r.normal(0, 1.5), False)
    lathe('g_amber', fil([(0, 0), (.05, 0), (.058, .012), (.058, .022), (.05, .024), (.044, .008), (0, .006)], .004, 3), (-.15, .12, 0), 36, 60); [tube('paper_white', [(-.15 + .02 * i, .12, .01), (-.13 + .03 * i, .135 + .01 * i, .022)], .0035, 8) for i in range(2)]
asset('clutter_poker', 'clutter poker gambling', 'Four hands of poker, chips, money and whisky; put it on a round table top.', floor=False, col=False)(pokerclutter)
@asset('table_poker', 'table poker gambling bar', 'Round felt poker table with a game in progress; top at 0.76 m.', views=((-.6, -1.3, .9), (0, -1, .9, 2.4, 0, -.1, .78)))
def _():
    M = 'mahogany'; lathe(M, fil([(.0, .72), (.57, .72), (.60, .735), (.605, .755), (.60, .775), (.585, .785), (.51, .785), (.50, .775), (.498, .764)], .006, 4), segs=96, gv=False); lathe('felt_green', [(.50, .764), (.49, .7655), (0, .7655)], segs=96, gv=False)
    lathe('leather_black', catmull([(.605, .765), (.612, .785), (.585, .803), (.54, .803), (.512, .787), (.515, .775)], 5), segs=96, crease=70, gv=False)
    turned(M, [(.09, .16), (.11, .20), (.07, .25), (.075, .32), (.11, .42), (.10, .52), (.06, .58), (.09, .63), (.16, .72)], segs=48)
    for i in range(4):
        with at(rz=45 + i * 90): extrude(M, fil([(.05, .10), (.05, .26), (.14, .25), (.28, .12), (.40, .07), (.42, .0), (.34, .0), (.24, .06)], .03, 6, True), .06, 'y', cb=.006, gl=False)
    with at(0, 0, .766): pokerclutter()
    col(1.2, 1.2, .06, 0, 0, .74); col(.3, .3, .74); [anchor(f'seat_{i}', .85 * cos(i * pi / 2), .85 * sin(i * pi / 2), 0) for i in range(4)]
@asset('roulette_table', 'gambling roulette hero', 'Roulette table with felt layout; node wheel spins, ball is separate.', views=((-.6, -1.3, .8), (-.6, -1, .9, 2.8, -.78, 0, .9)))
def _():
    M = 'mahogany'; L, W, z = 2.5, 1.15, .80; box(M, (L, W, .05), (0, 0, z - .05), .004, 'x'); mould(M, fil([(-.03, 0), (.025, 0), (.03, .03), (.03, .075), (.015, .09), (-.05, .09), (-.06, .08), (-.06, .055)], .006, 4), [(-L / 2, -W / 2), (L / 2, -W / 2), (L / 2, W / 2), (-L / 2, W / 2)], True, pos=(0, 0, z - .05)); box(M, (L - .16, W - .16, .14), (0, 0, z - .19), .003, 'x'); box('felt_green', (L - .10, W - .10, .003), (0, 0, z), .001, 'x', step=.1); flatpic('layout_roulette', 1.45, 1.45 / PRN['layout_roulette']['aspect'], (.42, -.10, z + .0032), back=0)
    for x in (-L / 2 + .14, L / 2 - .14):
        for y in (-W / 2 + .14, W / 2 - .14): turned(M, [(.035, 0), (.05, .03), (.03, .07), (.045, .12), (.062, .35), (.05, .45), (.035, .49), (.06, .53), (.06, .62)], (x, y, 0), 36)
    X = -.78
    with at(X, 0, z + .003):
        lathe(M, fil([(.39, 0), (.41, .01), (.415, .10), (.405, .125), (.385, .130), (.37, .12), (.345, .10), (.285, .062)], .008, 4), segs=112, crease=40, gv=False); lathe('nickel', [(.4155, .098), (.417, .102), (.4155, .106)], segs=96)
        for x, y, a in ring(8, .325): 
            with at(x, y, .092, rz=a, ry=-24): extrude('brass', fil([(-.018, 0), (0, .007), (.018, 0), (0, -.007)] if int(a / 45) % 2 else [(-.006, .018), (.006, .018), (.006, -.018), (-.006, -.018)], .002, 2, True), .005, 'z', cb=.0015)
        with node('wheel', (X, 0, z)):
            surf('x', lambda u, v: ((.283 - .053 * v) * np.cos(2 * pi * u), (.283 - .053 * v) * np.sin(2 * pi * u), .055 - .012 * v), 152, 2, 1, 1, print_=('print', 'roulette'), wrapu=True) if 0 else disc_ring()
            for x, y, a in ring(38, .213): box('nickel', (.036, .0016, .014), (x, y, .028), .0005, rot=(0, 0, a))
            lathe('brass', [(.231, .040), (.231, .046), (.229, .046)], segs=96); lathe(M, catmull([(.195, .028), (.185, .040), (.14, .055), (.07, .080), (.03, .088)], 6), segs=96, crease=60, gv=False); lathe('nickel', catmull([(.032, .084), (.035, .095), (.018, .108), (.014, .135), (.022, .15), (.014, .162), (.018, .178), (.010, .19), (.0005, .194)], 5), segs=48, crease=60)
            for i in range(4):
                with at(0, 0, .143, rz=i * 90 + 20): tube('nickel', [(.01, 0, 0), (.085, 0, -.018)], [.006, .004], 10); ball('nickel', .010, (.09, 0, -.019), 16)
        with node('ball', (X + .213 * cos(1.2), .213 * sin(1.2), z + .042)): ball('ivory', .009, (.213 * cos(1.2), .213 * sin(1.2), .036), 20)
    r = np.random.default_rng(1)
    for i in range(16): chips(int(r.integers(1, 9)), ['enam_red', 'button_white', 'pm_blue', 'gold'][i % 4], r.uniform(-.2, 1.0), r.uniform(-.38, .12), z + .0035)
    for i in range(18): chips(20, ['enam_red', 'button_white', 'pm_blue'][i % 3], -.25 + (i % 9) * .043, .36 + i // 9 * .044, z + .0035)
    anchor('croupier', -.1, .95, 0); anchor('player', .3, -.95, 0); col(L, W, .9)
def disc_ring():
    n = 152; a = np.linspace(0, 2 * pi, n + 1); V = []; UV = []; N = []
    for q, z in ((.283, .058), (.231, .046)): V.append(np.stack([q * np.cos(a), q * np.sin(a), 0 * a + z], 1)); k = q / .286 * .5; UV.append(prect('roulette', .5 + k * np.cos(a), .5 + k * np.sin(a))); N.append(np.stack([-.2 * np.cos(a), -.2 * np.sin(a), 0 * a + 1], 1))
    emit('print', np.concatenate(V), np.concatenate(N), np.concatenate(UV), gridfaces(2, n + 1), raw=True); lathe('black', [(.229, .045), (.228, .026), (.196, .026)], segs=76, gv=False)
@asset('slot_machine', 'gambling slot bar', 'One-armed bandit; node lever pulls down, reels are printed.', floor=False, views=((-.6, -1.4, .4),))
def _():
    G_ = 'silver'; box('oak', (.40, .38, .05), (0, 0, 0), .006, 'x'); box('oak', (.38, .36, .55), (0, .005, .05), .004, 'z'); extrude(G_, fil([(-.185, .05), (.185, .05), (.185, .50), (.13, .62), (.06, .66), (-.06, .66), (-.13, .62), (-.185, .50)], .03, 6, True), .035, 'y', (0, -.185, 0), cb=.006)
    box('black', (.24, .004, .10), (0, -.204, .40), .001); surf('x', lambda u, v: ((u - .5) * .222, -.2055 - .012 * np.sin(v * pi), .405 + v * .09), 4, 10, 1, 1, print_=('print', ('reels', 0, .31, 1, .71))); frame('brass', .26, .125, [(0, 0), (0, .008), (.006, .014), (.014, .010), (.018, .001)], (0, -.2025, .388), r=.002)
    frame('gold', .20, .09, [(0, 0), (0, .006), (.006, .009), (.012, 0)], (0, -.2025, .53)); pic('price_5', .17, .068, (0, -.206, .541)); 
    for s in (-1, 1): [tube(G_, [(s * (.15 + .012 * cos(t * .5) * (1 - t / 30)), -.204, z + .02 * sin(t * .5) * (1 - t / 30)) for t in range(28)], .003, 6) for z in (.12, .25, .36)]; [tube('gold', [(s * x, -.205, .09), (s * x * 1.3, -.205, .36)], .005, 8) for x in (.09, .105)]
    lathe('brass', [(.028, 0), (.028, .006), (.02, .010), (.006, .012)], (.10, -.2025, .60 - .02), 28, rot=(90, 0, 0)); surf(G_, lambda u, v: ((u - .5) * .20, -.2 - .07 * np.sin(v * pi / 2) * np.sin(u * pi) ** .4, .10 + .03 * v ** 2 - .03 * np.sin(u * pi) ** .4 * (1 - v)), 24, 10, .2, .1, two=.002); [cyl('nickel', .0105, .002, (rnd(-.06, .06), -.225 + rnd(-.015, .015), .088 + i * .001), 18, .0003, rot=(rnd(-20, 20), rnd(-20, 20), 0)) for i in range(12)]
    with node('lever', (.21, .02, .30)): lathe('nickel', [(.035, 0), (.035, .012), (.022, .022), (0, .024)], (.19, .02, .30), 32, rot=(0, 90, 0)); tube('nickel', [(.215, .02, .30), (.235, .02, .40), (.235, .0, .58), (.235, -.01, .63)], [.013, .010, .008, .007], 14, smooth=6); ball('enam_red', .024, (.235, -.013, .652), 28)
@asset('pool_table', 'gambling pool billiards bar', 'Pool table with balls and two cues.', views=((-.6, -1.3, .7), (-.4, -1, .6, 2.4, -.7, -.2, .8)))
def _():
    M = 'mahogany'; L, W, z = 2.55, 1.42, .80; box('felt_green', (L - .20, W - .20, .03), (0, 0, z - .03), .001, 'x', step=.08); mould(M, fil([(-.14, .0), (.0, -.13), (.012, -.12), (.012, .012), (.0, .035), (-.02, .042), (-.125, .042)], .006, 4), [(-L / 2, -W / 2), (L / 2, -W / 2), (L / 2, W / 2), (-L / 2, W / 2)], True, pos=(0, 0, z)); mould('felt_green', fil([(-.125, .042), (-.150, .040), (-.175, .030), (-.170, .018), (-.150, .0)], .003, 3), [(-L / 2, -W / 2), (L / 2, -W / 2), (L / 2, W / 2), (-L / 2, W / 2)], True, pos=(0, 0, z), crease=50)
    for sx in (-1, 0, 1):
        for sy in (-1, 1):
            with at(sx * (L / 2 - .115), sy * (W / 2 - .115 + (.03 if sx == 0 else 0)), z): cyl('black', .062, .003, (0, 0, .040), 36, .001); tube('leather_brown', [(.064 * cos(a), .064 * sin(a), .043) for a in np.linspace(0, 2 * pi, 40, endpoint=False)], .009, 12, closed=True); [tube('rope', [(.062 * cos(a), .062 * sin(a), .035), (.05 * cos(a + .3), .05 * sin(a + .3), -.08), (.012 * cos(a), .012 * sin(a), -.16)], .002, 6) for a in np.linspace(0, 2 * pi, 10, endpoint=False)]
    for i in range(18): 
        if i % 6 != 5: ball('ivory', .0055, (-L / 2 + .28 + i * (L - .5) / 17, -W / 2 + .06, z + .0405), 12, .3, 6); ball('ivory', .0055, (-L / 2 + .28 + i * (L - .5) / 17, W / 2 - .06, z + .0405), 12, .3, 6)
    box(M, (L - .3, W - .3, .12), (0, 0, z - .16), .004, 'x')
    for x in (-L / 2 + .24, L / 2 - .24):
        for y in (-W / 2 + .24, W / 2 - .24): box(M, (.16, .16, .10), (x, y, z - .22), .006); turned(M, [(.06, 0), (.075, .03), (.045, .07), (.055, .12), (.092, .32), (.08, .46), (.05, .50), (.08, .54), (.08, .58)], (x, y, 0), 40)
    P = [(.6 + i * .051, (j - i / 2) * .0585) for i in range(5) for j in range(i + 1)]; K = ['gold', 'pm_blue', 'enam_red', 'pm_maroon', 'g_amber', 'pm_green', 'pm_maroon', 'black', 'gold', 'pm_blue', 'enam_red', 'pm_maroon', 'g_amber', 'pm_green', 'enam_red']; [ball(k, .0285, (x, y, z + .0285), 28) for (x, y), k in zip(P, K)]; ball('ivory', .0285, (-.62, .08, z + .0285), 28)
    for a, b in (((-1.22, -.30, z + .062), (.15, -.62, z + .055)), ((-.35, .72, z + .055), (.98, .655, z + .058))): a, b = np.array(a), np.array(b); tube('maple', [a, a + (b - a) * .3, b], [.015, .012, .0065], 14); tube('ebony', [a - (b - a) * .0, a + (b - a) * .22], .0153, 14)
    col(L, W, .85)
