"""Whole buildings as piece lists: SourceArt/buildings/assemblies/<name>.json. Also the reference for how the joints work.
assemble.py                     writes all JSON files
assemble.py shot <scene> [n]    renders a scene: dallas, joplin, heroes, night"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bk import *; import allpieces
OUTD = ART + '/assemblies'
class Asm:
    """Placed pieces. Same axes as the files: front to -Y, metres, degrees counter-clockwise from above."""
    def __init__(s, name, swap=None, tint=None, seed=0): s.name, s.swap, s.tint, s.rows, s.r = name, dict(swap or {}), dict(tint or {}), [], np.random.default_rng(seed + zlib.crc32(name.encode()) % 1000)
    def put(s, piece, x=0., y=0., z=0., rot=0., swap=None, tint=None): assert piece in REG, piece; s.rows.append(dict(piece=piece, x=round(float(x), 4), y=round(float(y), 4), z=round(float(z), 4), rot=float(rot) % 360, swap={**s.swap, **(swap or {})}, tint={**s.tint, **(tint or {})})); return s.rows[-1]
    def at_socket(s, row, sock, piece, **k):
        """Puts a piece on a socket of another one."""
        x, y, z, a = get(row['piece']).sockets[sock]; c, n = math.cos(math.radians(row['rot'])), math.sin(math.radians(row['rot'])); return s.put(piece, row['x'] + c * x - n * y, row['y'] + n * x + c * y, row['z'] + z, row['rot'] + a, **k)
    def add(s, o, x=0, y=0, z=0, rot=0):
        c, n = math.cos(math.radians(rot)), math.sin(math.radians(rot)); s.rows += [{**r, 'x': x + c * r['x'] - n * r['y'], 'y': y + n * r['x'] + c * r['y'], 'z': z + r['z'], 'rot': (r['rot'] + rot) % 360} for r in o.rows]; return s
    def rooms(s):
        """Two full rooms cannot share a corner: the one on the side becomes a nook."""
        F = [r for r in s.rows if r['piece'].startswith('room') and r['rot'] in (0, 180) and not r['piece'].startswith('roof')]
        for r in s.rows:
            if r['piece'].startswith(('room_', 'room30_', 'room44_')) and r['rot'] in (90, 270) and any(abs(q['z'] - r['z']) < .1 and math.hypot(q['x'] - r['x'], q['y'] - r['y']) < 2.3 for q in F): r['piece'] = 'nook' + r['piece'].split('_')[0][4:]
        return s
    def save(s, notes=''): s.rooms(); os.makedirs(OUTD, exist_ok=True); json.dump(dict(name=s.name, notes=notes, pieces=[{k: v for k, v in r.items() if v or k in ('piece', 'x', 'y', 'z', 'rot')} for r in s.rows]), open(f'{OUTD}/{s.name}.json', 'w'), separators=(',', ':'))
def ring(W, D):
    """(side, bay centres, joints, corner) of a W x D footprint."""
    out = {}
    for k, L, ox, oy, rot in (('f', W, 0, -D / 2, 0), ('r', D, W / 2, 0, 90), ('b', W, 0, D / 2, 180), ('l', D, -W / 2, 0, 270)):
        c, n = math.cos(math.radians(rot)), math.sin(math.radians(rot)); N = round(L / 2.5); P = lambda u: (ox + c * u, oy + n * u); out[k] = ([(*P(-L / 2 + 1.25 + 2.5 * i), rot) for i in range(N)], [(*P(-L / 2 + 2.5 * i), rot) for i in range(1, N)], (*P(-L / 2), rot))
    return out
def fit_window(a, row, win, dress=None, extra=None, tint=None):
    for sk in [k for k in get(row['piece']).sockets if k.startswith('win')]:
        w = a.at_socket(row, sk, win, tint=tint)
        if dress and a.r.random() < .85: d = dress[a.r.integers(len(dress))]; a.at_socket(w, 'dress', d, tint=dict(curtain=['cbbd9c', 'b7b09a', 'a98f5f', 'd8cfb8'][a.r.integers(4)]))
        if extra: a.at_socket(row, sk, extra)
DR = lambda c: [f'dress_{c}_{k}' for k in ('shade_half', 'shade_low', 'shade_high', 'lace', 'drapes', 'shade_half')]
def row_building(name, N, M, floors, wall='brick_win_seg_{ab}', win='win_w1_seg', brick='brick_red', tint=None, ground=None, parapet='corbel', cornice=None, coping='clay', left=None, right=None, sides='', sign=None, awn=None, room='room_flat', dress='w1', belt=None, back=True, columns=True, stone=False, seed=0, dressing=True, gdoor=None):
    """Street-front commercial block. ground: list of pieces, one per bay. sides: which of 'l','r' are open (others are party walls)."""
    a = Asm(name, {'brick': brick} if not stone else None, tint, seed); W, D = N * 2.5, M * 2.5; R = ring(W, D); fam = 'ashlar' if stone else 'brick'; z = 0.; V = lambda n: n.replace('{ab}', 'ab'[a.r.integers(2)]).replace('{abc}', 'abc'[a.r.integers(3)])
    for lv in range(floors):
        h = 4.4 if lv == 0 else 3.6; g = '_g' if lv == 0 else ''
        for k, (bays, joints, corner) in R.items():
            if k == 'b' and not back: continue
            for i, (x, y, rot) in enumerate(bays):
                if k == 'f':
                    if lv == 0: r = a.put(ground[i], x, y, z, rot); nm = ground[i]; ('win' in nm) and a.put('room44_store', x, y, z, rot)
                    else:
                        w_ = wall[i % len(wall)] if isinstance(wall, list) else wall; wi = win[i % len(win)] if isinstance(win, list) else win; r = a.put(V(w_), x, y, z, rot)
                        if wi and any(q.startswith('win') for q in get(r['piece']).sockets): fit_window(a, r, wi, DR(dress) if dressing else None); a.put(room, x, y, z, rot)
                elif k in sides or k == 'b':
                    if stone: r = a.put('ashlar_win' + g if i % 2 else 'ashlar_wall' + g, x, y, z, rot); (i % 2) and (fit_window(a, r, 'win_w1_11', DR('w1')), a.put('room_office' if lv else 'room44_office', x, y, z, rot))
                    elif lv and i % 2 == 1 or (k in sides and lv == 0 and i == len(bays) - 2): r = a.put('brick_side_win' + g, x, y, z, rot); fit_window(a, r, 'win_w4_seg', DR('w4')); a.put('room_flat' if lv else 'room44_store', x, y, z, rot)
                    elif k == 'b' and lv == 0 and i == N // 2: r = a.put('brick_side_door_g', x, y, z, rot); a.at_socket(r, 'door', 'door_d1_steel')
                    else: a.put(('brick_side_g' if lv == 0 else 'brick_side_' + 'ab'[a.r.integers(2)]), x, y, z, rot)
                else: a.put('ashlar_wall' + g if stone else 'brick_side_g' if lv == 0 else 'brick_side_a', x, y, z, rot)
            for x, y, rot in joints:
                if not (k == 'f' and lv == 0 and ground[0].startswith('shop')): a.put(f'{fam}_seam{g}', x, y, z, rot)
        for k, rot in (('f', 0), ('r', 90), ('b', 180), ('l', 270)): x, y, _ = R[k][2]; a.put(f'{fam}_corner{g}', x, y, z, rot)
        if lv == 0 and ground[0].startswith('shop') and columns:
            for x in (-W / 2 + .3125, W / 2 - .3125) if columns == 'pier' else (): a.put('pier_brick_g', x, -D / 2, 0)
            if columns != 'pier': [a.put('shopfront_column', x, -D / 2, 0) for x in [-W / 2 + .13, W / 2 - .13] + [q[0] for q in R['f'][1]]]
        z += h
        if belt and lv < floors - 1: [a.put(belt, x, y, z - (.08 if lv else .02), rot) for x, y, rot in R['f'][0]]
    top = z
    for k, (bays, joints, corner) in R.items():
        st = parapet if k == 'f' else 'plain'
        for i, (x, y, rot) in enumerate(bays):
            nm = ('ashlar_parapet' if stone else f'brick_parapet_{st}') if not (k == 'f' and parapet == 'corbel_date') else ('brick_parapet_date' if i == N // 2 else 'brick_parapet_corbel'); a.put(nm, x, y, top, rot); (not stone and nm != 'brick_parapet_date') and a.put(f'coping_{coping if k == "f" else "clay"}', x, y, top + 1.2, rot); a.put('roof_flashing', x + math.sin(math.radians(rot)) * -.29, y + math.cos(math.radians(rot)) * .29, top + .12, rot + 180)
        if not stone: [a.put('brick_seam_p', x, y, top, rot) for x, y, rot in joints]; a.put('brick_corner_p', *corner[:2], top, dict(f=0, r=90, b=180, l=270)[k])
    for i in range(N):
        for j in range(M): a.put('roof_flat_' + 'aab'[a.r.integers(3)], -W / 2 + 1.25 + 2.5 * i, -D / 2 + 1.25 + 2.5 * j, top + .12, 90 * (a.r.integers(2) * 2))
    if cornice:
        ch = META[f'cornice_{cornice}']['height']; [a.put(f'cornice_{cornice}', x, y, top + 1.2 - ch, rot) for x, y, rot in R['f'][0]]; [a.put(f'zcornice_{cornice}_end', s * (W / 2 - .1), -D / 2, top + 1.2 - ch) for s in (-1, 1)]
    for i, s_ in enumerate(awn or []): (s_) and a.put(s_, R['f'][0][i][0], -D / 2 - .06, 3.35)
    if sign: a.put(sign[0], sign[1] if len(sign) > 1 else 0, -D / 2 - .035, sign[2] if len(sign) > 2 else 3.80)
    a.top, a.W, a.D = top, W, D; return a
def dirt(a, n=4, front=True):
    """Streaks under sills, soot, handbills."""
    fr = [r for r in a.rows if r['rot'] == 0 and 'win' in r['piece'] and r['piece'].startswith(('brick', 'ashlar'))]
    for r in fr[:: max(1, len(fr) // n)]: a.put(f'decal_streak_{a.r.integers(4)}', r['x'] + a.r.uniform(-.3, .3), r['y'], r['z'] + .05)
    return a
def fire_escape(a, x, levels, y=None):
    y = -a.D / 2 if y is None else y; z = 4.4 + .75
    for i in range(levels): last = i == levels - 1; r = a.put('fire_escape_top' if last else 'fire_escape_' + 'ab'[i % 2], x, y, z); (i == 0) and a.at_socket(r, 'ladder', 'fire_escape_ladder'); z += 3.6
    a.put('ladder_roof', x + 1.9, y, z - 3.6 + .1)
def gable_house(name, NW, ND, wall='clap', roof='comp', tint=None, front=('w', 'd', 'w'), porch=True, base=.6, seed=0, win='win_w4_21', chimney='chimney_brick', corner='clap_corner', found='field_base'):
    """House with its gable to the street. NW must be 2, 3 or 4 bays; the roof covers it with 1.25 m and 2.5 m panels."""
    a = Asm(name, None, tint, seed); W, D = NW * 2.5, ND * 2.5; R = ring(W, D); z = base
    for k, (bays, joints, corner_) in R.items():
        for i, (x, y, rot) in enumerate(bays):
            a.put(found, x, y, 0, rot); q = front[i] if k == 'f' else ('w' if i % 2 == 0 else '.') if k in 'lr' else ('w' if i != NW // 2 else 'd'); v = 'ab'[a.r.integers(2)]
            if q == 'w': r = a.put({'clap': f'clap_win_{v}', 'shack': 'shack_win', 'field': 'field_win', 'stucco': 'stucco_win_small_house'}[wall], x, y, z, rot); fit_window(a, r, win if a.r.random() < .8 else win + '', DR('w4')); a.put('room30_flat', x, y, z, rot)
            elif q == 'd': r = a.put({'clap': 'clap_door', 'shack': 'shack_door', 'field': 'field_door', 'stucco': 'stucco_door_house'}[wall], x, y, z, rot); a.at_socket(r, 'door', 'door_d1_half' if k == 'f' else 'door_d1_four'); a.at_socket(r, 'door', 'door_d1_screen'); (k != 'f') and a.put('steps_wood_3', x, y + .02, z, rot)
            else: a.put({'clap': f'clap_wall_{v}', 'shack': f'shack_wall_{v}', 'field': 'field_wall', 'stucco': 'stucco_wall_house'}[wall], x, y, z, rot)
        if corner: a.put(corner, *corner_[:2], z, dict(f=0, r=90, b=180, l=270)[k])
    e = z + 3.0; half = W / 2; runs = [2.5] * int(half // 2.5) + ([1.25] if half % 2.5 > .1 else [])
    a.put(f'clap_gable_{int(W * 10):03d}', 0, -D / 2, e); a.put(f'clap_gable_{int(W * 10):03d}', 0, D / 2, e, 180); L = D
    for s, rot in ((1, 90), (-1, 270)):                                    # the eave runs along y; panels climb towards the ridge
        X = s * half
        for j in range(ND):
            y = -D / 2 + 1.25 + 2.5 * j; a.put('eave_open', X, y, e + .10, rot); a.put(f'roof_{roof}_eave', X, y, e + .10, rot); u = 0
            for q in runs: a.put(f'roof_{roof}' + ('' if q == 2.5 else '_run125'), X - s * u, y, e + .10 + u * 2 / 3, rot); u += q
        for yy in (-D / 2 - .15, D / 2 + .15):
            u = 0
            for q in runs: a.put(f'roof_{roof}_verge' + ('' if q == 2.5 else '_run125'), X - s * u, yy, e + .10 + u * 2 / 3, rot); a.put('verge_board' + ('' if q == 2.5 else '_run125'), X - s * u, yy + math.copysign(.15, yy), e + .10 + u * 2 / 3, rot); u += q
    for j in range(ND): a.put(f'ridge_{roof}', 0, -D / 2 + 1.25 + 2.5 * j, e + .10 + half * 2 / 3, 90)
    if chimney: a.put(chimney, W * .18, D * .18, e + .1 + (half - W * .18) * 2 / 3)
    if porch:
        for i, (x, y, rot) in enumerate(R['f'][0]):
            a.put('porch_deck', x, y, z); a.put('roof_tin_low', x, y - 2.5, z + 2.62 - .0, 0); a.put('porch_beam', x, y - 2.38, z + 2.36); (front[i] != 'd') and a.put('porch_rail', x, y - 2.38, z)
            a.put('porch_lattice', x, y - 2.46, z - .02) if front[i] != 'd' else a.put('steps_wood_3', x, y - 2.5, z)
        [a.put('porch_post_turned', -half + .1 + (W - .2) * i / NW, -D / 2 - 2.38, z) for i in range(NW + 1)]
    return a
# ------------------------------------------------------------------ the named buildings
def dallas_hardware(): a = row_building('dallas_hardware', 3, 4, 3, ground=['shopfront_win_wood', 'shopfront_recess_wood', 'shopfront_win_wood'], parapet='plain', cornice='bracket', sign=('sign_text_kessler_hardware',), awn=['awning_stripe'] * 3, wall='brick_win_hood', win='win_w1_seg', tint=dict(trim='d9d0b8', door_paint='3d4a3a', metal_trim='6f7a68', canvas='5b6b4a'), sides=''); a.put('wire_service', 3.4, -a.D / 2, 4.6); a.put('chimney_brick', 2.2, 2.5, a.top); a.put('decal_gold_hardware', -2.5, -a.D / 2 + .02, 1.75); a.put('decal_gold_hardware', 2.5, -a.D / 2 + .02, 1.75); return dirt(a)
def dallas_drugs():
    a = row_building('dallas_drugs', 5, 5, 4, brick='brick_buff', wall='brick_win_wide', win='win_w3_three', dress='w1', dressing=False, ground=['shopfront_win_prism', 'shopfront_recess_tile', 'shopfront_win_prism', 'shopfront_entry', 'shopfront_win_prism'], parapet='dentil', cornice='grand', belt='belt_terracotta', sign=('sign_text_corner_drug_store', -2.5), tint=dict(trim='cfc6ae', door_paint='5a2f22', metal_trim='a9a08a', canvas='7a3a2c'), room='room_office', awn=[None, None, None, 'awning_stripe', 'awning_stripe'], sides='r'); a.put('blade_drugs', -5.6, -a.D / 2, 7.0); a.put('water_tank', 2.4, 2.0, a.top + .12); a.put('roof_stairhead', -3.0, 3.0, a.top + .12); fire_escape(a, 2.5, 3); a.put('decal_gold_drugs', -5, -a.D / 2 + .02, 1.75); a.put('shingle_notary_public', 4.9, -a.D / 2 - .06, 3.05); return dirt(a, 6)
def dallas_palace():
    """Movie house: blind buff brick front, terracotta piers, marquee and great blade."""
    a = Asm('dallas_palace', {'brick': 'brick_buff'}, dict(metal_trim='7a2a20', trim='d9d0b8', door_paint='5a2420'), 3); N, M = 5, 6; W, D = N * 2.5, M * 2.5; a.W, a.D = W, D; R = ring(W, D); z = 0
    for lv, h, g in ((0, 4.4, '_g'), (1, 3.6, ''), (2, 3.6, '')):
        for k, (bays, joints, corner) in R.items():
            for i, (x, y, rot) in enumerate(bays):
                if k == 'f' and lv == 0: nm = ['shopfront_win_tile', 'brick_door_d2_g', 'brick_wall_g_a', 'brick_door_d2_g', 'shopfront_win_tile'][i]; r = a.put(nm, x, y, z, rot); ('door' in nm) and a.at_socket(r, 'door', 'door_d2_shop')
                elif k == 'f' and lv == 1 and i in (1, 2, 3): r = a.put('brick_win_round', x, y, z, rot); fit_window(a, r, 'win_w1_round', ['dress_w1_drapes']); a.put('room_office', x, y, z, rot)
                else: a.put('brick_wall' + g + '_a' if k == 'f' else 'brick_side_g' if lv == 0 else 'brick_side_a', x, y, z, rot)
            [a.put('brick_seam' + g, *q[:2], z, q[2]) for q in joints]; a.put('brick_corner' + g, *corner[:2], z, dict(f=0, r=90, b=180, l=270)[k])
        z += h
    for k, (bays, joints, corner) in R.items(): [(a.put('brick_parapet_panel' if k == 'f' else 'brick_parapet_plain', x, y, z, rot), a.put('coping_stone', x, y, z + 1.2, rot)) for x, y, rot in bays]; [a.put('brick_seam_p', *q[:2], z, q[2]) for q in joints]; a.put('brick_corner_p', *corner[:2], z, dict(f=0, r=90, b=180, l=270)[k])
    [a.put('roof_flat_a', -W / 2 + 1.25 + 2.5 * i, -D / 2 + 1.25 + 2.5 * j, z + .12) for i in range(N) for j in range(M)]; a.top = z
    for x in (-5.8, 5.8): a.put('theatre_pier_120', x, -D / 2, 0)
    a.put('theatre_marquee_palace', 0, -D / 2, 3.35); a.put('theatre_blade_palace', -4.4, -D / 2, 4.9); a.put('theatre_ticket_booth', 0, -D / 2 - 1.0, .0); [a.put('poster_case', x, -D / 2, 1.6) for x in (-.95 - .3, .95 + .3)]; [a.put('belt_terracotta', x, y, 4.75 + 3.2, rot) for x, y, rot in R['f'][0]]; a.put('roof_vents', 2, 0, z + .12); return a
def dallas_dry_goods(): a = row_building('dallas_dry_goods', 4, 4, 2, brick='brick_brown', wall='brick_win_pair', win='win_w2_31', dress='w2', ground=['shopfront_win_wood', 'shopfront_entry', 'shopfront_win_wood', 'shopfront_recess_wood'], parapet='corbel_date', coping='stone', sign=('sign_text_model_dry_goods', -2.5), tint=dict(trim='4a5a46', door_paint='2f3b45', metal_trim='8d8a7c'), awn=[None] * 4); [a.put('canopy_metal', x, -a.D / 2, 3.32) for x in (-3.75, -1.25)]; a.put('sign_text_vogel_shoes', 3.0, -a.D / 2 - .035, 3.8); a.put('roof_skylight', 0, 1.0, a.top + .12); a.put('blade_billiards', 4.6, -a.D / 2, 6.6); return dirt(a)
def dallas_bank():
    """First Republic Bank: rusticated base bays, giant Ionic order, entablature, pediment."""
    a = Asm('dallas_bank', None, dict(metal_trim='5b4636', trim='8d8a7c'), 5); N, M = 7, 6; W, D = N * 2.5, M * 2.5; a.W, a.D = W, D; R = ring(W, D); b = .99
    for k, (bays, joints, corner) in R.items():
        for x, y, rot in bays: a.put('ashlar_plinth', x, y, -.21, rot)
        [a.put('ashlar_plinth_seam', x, y, -.21, rot) for x, y, rot in joints]; a.put('ashlar_plinth_corner', *corner[:2], -.21, dict(f=0, r=90, b=180, l=270)[k])
    for lv, z, g in ((0, b, '_g'), (1, b + 4.4, '')):
        for k, (bays, joints, corner) in R.items():
            for i, (x, y, rot) in enumerate(bays):
                door = k == 'f' and lv == 0 and i == N // 2; nm = 'ashlar_door_d2_g' if door else ('ashlar_win_g_key' if lv == 0 else 'ashlar_win_key') if (k != 'b') else 'ashlar_wall' + g; r = a.put(nm, x, y, z, rot)
                if door: a.at_socket(r, 'door', 'door_d2_bronze')
                elif 'win' in nm: fit_window(a, r, 'win_w1_31', DR('w1'), 'bars_w1' if lv == 0 else None, tint=dict(trim='5b4636')); a.put('room44_office' if lv == 0 else 'room_office', x, y, z, rot)
            [a.put('ashlar_seam' + g, x, y, z, rot) for x, y, rot in joints]; a.put('ashlar_corner' + g, *corner[:2], z, dict(f=0, r=90, b=180, l=270)[k])
    z = b + 8.0
    for k, (bays, joints, corner) in R.items():
        for i, (x, y, rot) in enumerate(bays): a.put('entablature_stone', x, y, z, rot); a.put('ashlar_balustrade' if k == 'f' else 'ashlar_parapet', x, y, z + 1.4, rot)
        a.put('entablature_stone_corner', *corner[:2], z, dict(f=0, r=90, b=180, l=270)[k])
    [a.put('roof_flat_a', -W / 2 + 1.25 + 2.5 * i, -D / 2 + 1.25 + 2.5 * j, z + 1.4) for i in range(N) for j in range(M)]
    y = -D / 2 - 2.5; n = 4
    for i in range(n): x = -5 + (i + 0) * 10 / 3; a.put('column_ionic_80', x, y + .45, b); a.put('pilaster_stone_80', x, -D / 2, b)
    for x in (-3.75, -1.25, 1.25, 3.75): a.put('entablature_stone', x, y, z); a.put('steps_wide', x, y - .15, b); a.put('floor_marble', x, y + 1.10, b); a.put('ceiling_coffer', x, y + 1.25, z)
    for x in (-5.0 - .3, 5.3): a.put('entablature_stone_h', x - math.copysign(.35, x), y, z)
    for s, rot in ((-1, 270), (1, 90)): a.put('entablature_stone', s * 5.58, y + 1.25, z, rot); a.put('lamp_standard_bronze', s * 5.75, y - .1, b)
    a.put('entablature_stone_corner', -5.58, y, z, 0); a.put('entablature_stone_corner', 5.58, y, z, 90); a.put('pediment_stone_100', 0, y, z + 1.4); a.put('carved_first_republic_bank', 0, y - .035, z + .62); a.put('stone_eagle', 0, -D / 2 + .1, z + 2.43); a.top = z + 1.4; a.put('flag_pole_roof', 0, 2, z + 1.4); return a
def dallas_hotel():
    a = row_building('dallas_hotel', 4, 5, 5, wall=['brick_win_key', 'brick_win_pair', 'brick_win_pair', 'brick_win_key'], win=['win_w1_31', 'win_w2_11', 'win_w2_11', 'win_w1_31'], ground=['shopfront_win_prism', 'shopfront_entry_pair', 'shopfront_win_prism', 'shopfront_win_prism'], parapet='plain', cornice='grand', belt='belt_stone', tint=dict(trim='e4dcc8', door_paint='4a4038', metal_trim='b9ae94'), dress='w2', sides='r'); a.put('canopy_metal', -1.25, -a.D / 2, 3.32); a.put('blade_hotel', 4.3, -a.D / 2, 9.5); a.put('roofletters_hotel', 0, -a.D / 2 + 1.2, a.top + .15); fire_escape(a, 0, 4); return dirt(a, 6)
def joplin_saloon(): a = row_building('joplin_saloon', 4, 4, 3, wall='brick_win_round', win='win_w1_round', ground=['shopfront_win_wood', 'shopfront_entry_pair', 'shopfront_win_wood', 'shopfront_win_wood'], parapet='plain', cornice='bracket', sign=('sign_text_house_of_lords', 0), tint=dict(trim='5a3a2c', door_paint='7a2a20', metal_trim='5b4636', canvas='7a3a2c'), awn=['awning_plain'] * 4, sides='l'); a.put('blade_house_of_lords', 4.7, -a.D / 2, 8.0); a.put('pediment_metal', 0, -a.D / 2, a.top + 1.2); a.put('decal_ad_tobacco', -a.W / 2 - .0, 0, 7.4, 270); return dirt(a)
def joplin_drugs(): a = row_building('joplin_drugs', 3, 4, 2, wall='brick_win_seg_{ab}', win='win_w1_seg_22', ground=['shopfront_win_wood', 'shopfront_recess_wood', 'shopfront_win_wood'], parapet='corbel', cornice=None, sign=('sign_text_main_street_drugs',), tint=dict(trim='e4dcc8', door_paint='3d4a3a', metal_trim='e0d9c6', canvas='3f5566'), awn=['awning_stripe', None, 'awning_stripe']); a.put('blade_drugs', -3.4, -a.D / 2, 6.6); a.put('chimney_brick_wide', 2, 1, a.top); return dirt(a)
def joplin_white(): a = row_building('joplin_white', 3, 4, 2, brick='brick_white', wall='brick_win_lintel_{ab}', win='win_w1_22', ground=['shopfront_win_wood', 'shopfront_entry', 'shopfront_win_wood'], parapet='plain', cornice='small', sign=('sign_text_vienna_bakery',), tint=dict(trim='4a5a46', door_paint='6b4a2e', metal_trim='4a5a46', canvas='8a6a3a'), awn=['awning_torn', None, 'awning_stripe'], sides='r'); a.put('decal_ad_flour', a.W / 2, -1.5, 6.6, 90); a.put('shingle_rooms', -3.2, -a.D / 2, 5.0); return dirt(a)
def joplin_bank(): 
    a = row_building('joplin_bank', 4, 4, 2, stone=True, wall='ashlar_win_key', win='win_w1_31', ground=['ashlar_rust_win_g_round', 'ashlar_door_d2_g', 'ashlar_rust_win_g_round', 'ashlar_rust_win_g_round'], tint=dict(trim='4a4038', metal_trim='5b4636'), columns=False, belt='belt_stone', sides='r', room='room_office')
    for r in [r for r in a.rows if r['piece'] == 'ashlar_rust_win_g_round']: fit_window(a, r, 'win_w1_round', ['dress_w1_shade_high']); a.put('room44_office', r['x'], r['y'], 0)
    d = next(r for r in a.rows if r['piece'] == 'ashlar_door_d2_g'); a.at_socket(d, 'door', 'door_d2_bronze'); a.put('carved_miners_state_bank', 0, -a.D / 2 - .001, 4.1 + .1); a.put('lamp_globe_wall', -2.4, -a.D / 2, 2.6); a.put('lamp_globe_wall', -.1, -a.D / 2, 2.6); a.put('clock_face', 5.0 - .9, -a.D / 2 - .02, 5.0 - .1); return a
def joplin_hideout():
    """The garage apartment: fieldstone two-car garage below, two stuccoed rooms above, hipped roof, stair at the side."""
    a = Asm('joplin_hideout', None, dict(stucco='c9b393', trim='e4dcc8', door_paint='4a5a46'), 9); N, M = 4, 3; W, D = N * 2.5, M * 2.5; R = ring(W, D); a.W, a.D = W, D
    for k, (bays, joints, corner) in R.items():
        for i, (x, y, rot) in enumerate(bays):
            nm = {('f', 0): 'field_garage', ('f', 3): 'field_garage', ('f', 1): 'field_door', ('f', 2): 'field_win'}.get((k, i), 'field_win' if k != 'f' and i == 1 else 'field_wall'); r = a.put(nm, x, y, 0, rot)
            if nm == 'field_garage': a.at_socket(r, 'door', 'door_g1_carriage')
            elif nm == 'field_door': a.at_socket(r, 'door', 'door_d1_half')
            elif nm == 'field_win': fit_window(a, r, 'win_w4_31', DR('w4')); a.put('room30_store', x, y, 0, rot)
            up = 'stucco_door_house' if (k, i) == ('l', 1) else 'stucco_win_house' if k == 'f' and i in (0, 3) else 'stucco_win_small_house' if (k == 'f' or i % 2 == 0) else 'stucco_wall_house'; r = a.put(up, x, y, 3.0, rot)
            if 'door' in up: a.at_socket(r, 'door', 'door_d1_half')
            elif 'win' in up: c = 'w1' if up == 'stucco_win_house' else 'w4'; fit_window(a, r, f'win_{c}_31', DR(c)); a.put('room30_flat', x, y, 3.0, rot)
            a.put('eave_box', x, y, 6.05, rot); a.put('roof_comp_eave', x, y, 6.05, rot)
        a.put('quoin_house', *corner[:2], 0, dict(f=0, r=90, b=180, l=270)[k]); a.put('stucco_corner_house', *corner[:2], 3.0, dict(f=0, r=90, b=180, l=270)[k])
    e = 6.05                                                              # hipped roof 10 x 7.5: runs 2.5 + 1.25
    for rot, L, S in ((0, W, D), (180, W, D), (90, D, W), (270, D, W)):
        c, n = math.cos(math.radians(rot)), math.sin(math.radians(rot)); P = lambda u, v: (c * u - n * (-S / 2 + v), n * u + c * (-S / 2 + v))
        a.put('roof_comp_hip_l', *P(-L / 2 + 1.25, 0), e, rot); a.put('roof_comp_hip_r', *P(L / 2 - 1.25, 0), e, rot); [a.put('roof_comp', *P(-L / 2 + 3.75 + 2.5 * i, 0), e, rot) for i in range(round(L / 2.5) - 2)]; z2 = e + 2.5 * 2 / 3; a.put('roof_comp_hip_l_125', *P(-L / 2 + 2.5 + .625, 2.5), z2, rot); a.put('roof_comp_hip_r_125', *P(L / 2 - 2.5 - .625, 2.5), z2, rot); m = round((L - 7.5) / 1.25)
        [a.put('roof_comp_h_run125', *P(-L / 2 + 3.75 + .625 + 1.25 * i, 2.5), z2, rot) for i in range(m)]
        a.put('hipcap_comp', *P(-L / 2 + 1.25, 0), e, rot); a.put('roof_comp_eave_corner', *P(-L / 2, 0), e, rot)
    a.put('ridge_comp', 0, 0, e + 3.75 * 2 / 3); a.put('chimney_brick', 2.0, 1.5, e + 1.6)
    x = -W / 2 - .75; a.put('stair_outside_30', x, 0 - 3.45 + 0, 0, 0); a.put('stair_landing', x, 0.0 + .60, 3.0); a.put('downspout', W / 2 - .3, -D / 2, 2.35); a.put('lamp_wall_gooseneck', -1.25, -D / 2, 2.62); a.put('hatch_cellar', 1.25, D / 2, 0, 180); return a
def tourist_court():
    """Two brick cabins with carports between them, after the roadside courts of 1933."""
    a = Asm('tourist_court', None, dict(trim='e6e1d2', door_paint='7a2a20'), 4); W = 5.0
    for c in range(2):
        x0 = c * 8.75; b = Asm('c', None, a.tint, c); D = 5.0; R = ring(W, D)
        for k, (bays, joints, corner) in R.items():
            for i, (x, y, rot) in enumerate(bays):
                nm = {('f', 0): 'brick_door_d1_30', ('f', 1): 'brick_win_small_30'}.get((k, i), 'brick_side_win_30' if (k, i) in (('b', 0), ('l', 1), ('r', 0)) else 'brick_side_30_a'); r = b.put(nm, x, y, 0, rot)
                if 'door' in nm: b.at_socket(r, 'door', 'door_d1_half'); b.at_socket(r, 'door', 'door_d1_screen')
                elif 'win' in nm: fit_window(b, r, 'win_w4_31' if k == 'f' else 'win_w4_seg', ['dress_w4_shade_half', 'dress_w4_shade_low', 'dress_w4_lace']); b.put('room30_flat', x, y, 0, rot)
                b.put('eave_box', x, y, 3.05, rot); b.put('roof_green_eave', x, y, 3.05, rot); s = {0: 'roof_green_hip_l', 1: 'roof_green_hip_r'}[i]; b.put(s, x, y, 3.05, rot)
            [b.put('brick_seam_30', *q[:2], 0, q[2]) for q in joints]; b.put('brick_corner_30', *corner[:2], 0, dict(f=0, r=90, b=180, l=270)[k]); b.put('hipcap_green', *R[k][0][0][:2], 3.05, R[k][0][0][2]); b.put('roof_green_eave_corner', *corner[:2], 3.05, dict(f=0, r=90, b=180, l=270)[k])
        b.put('lamp_wall_gooseneck', -1.25, -2.5, 2.55); b.put('chimney_pipe', .8, .8, 3.9); a.add(b, x0, 0)
    a.put('court_carport', 4.375, -2.5, 0); a.put('neon_red_crown_tourist_court', 4.375, -2.66, 3.4); return a
def church():
    """White clapboard chapel: round-headed leaded windows, belfry and shingled spire over the door."""
    a = gable_house('church', 3, 6, front=('.', 'd', '.'), porch=False, tint=dict(siding='e6e1d2', trim='f0ebdc', door_paint='7a2a20'), roof='cedar', chimney=None); rows = a.rows; a.rows = []
    for r in rows:
        side = r['rot'] in (90, 270); q = r['piece']
        if (r['rot'] == 0 and q.startswith(('clap_door', 'door_d1'))) or (side and q.startswith(('win_w4', 'dress_', 'room30'))): continue
        a.rows.append(r)
        if side and q.startswith('clap_win'): r['piece'] = 'clap_win_church'; a.at_socket(r, 'win', 'win_church_w2')
    r = a.put('clap_door_d2', 0, -7.5, .6); a.at_socket(r, 'door', 'door_d2_plank'); a.put('steps_stone_3', 0, -7.5, .6); a.put('church_rose', 0, -7.52, 4.9); a.put('steeple', 0, -6.0, 5.2); return a
def depot():
    """Brick depot with a telegraph bay, hipped tile roof on great brackets."""
    a = Asm('depot', {'brick': 'brick_red'}, dict(trim='4a5a46', door_paint='4a5a46', metal_trim='4a5a46'), 6); N, M = 8, 3; W, D = N * 2.5, M * 2.5; R = ring(W, D)
    for k, (bays, joints, corner) in R.items():
        for i, (x, y, rot) in enumerate(bays):
            nm = {('f', 3): 'depot_bay', ('f', 1): 'brick_door_d2', ('f', 5): 'brick_door_d1', ('f', 7): 'brick_door_garage', ('b', 4): 'brick_door_d2'}.get((k, i), 'brick_win_seg_a' if k in 'fb' else 'brick_win_pair_seg' if i == 1 else 'brick_wall_a'); r = a.put(nm, x, y, 0, rot)
            if nm == 'brick_door_d2': a.at_socket(r, 'door', 'door_d2_half')
            elif nm == 'brick_door_d1': a.at_socket(r, 'door', 'door_d1_half')
            elif nm == 'brick_door_garage': a.at_socket(r, 'door', 'door_g1_slide_paint')
            elif 'win' in nm: fit_window(a, r, 'win_w1_seg_22' if 'pair' not in nm else 'win_w2_seg', ['dress_w1_shade_high'] if 'pair' not in nm else None); a.put('room_office', x, y, 0, rot)
        [a.put('brick_seam', *q[:2], 0, q[2]) for q in joints]; a.put('brick_corner', *corner[:2], 0, dict(f=0, r=90, b=180, l=270)[k]); [a.put('depot_bracket', *q[:2], 2.92, q[2]) for q in joints[::1] if not (k == 'f' and abs(q[0] + 1.25) < 1.3)]
    o = 1.25; W2, D2 = W + 2 * o, D + 2 * o; e = 3.62 - o * 2 / 3 + .55            # the roof starts 1.25 m outside the walls
    for rot, L, S in ((0, W2, D2), (180, W2, D2), (90, D2, W2), (270, D2, W2)):
        c, n = math.cos(math.radians(rot)), math.sin(math.radians(rot)); P = lambda u, v: (c * u - n * (-S / 2 + v), n * u + c * (-S / 2 + v))
        for t in range(2):
            v = 2.5 * t; Lt = L - 2 * v; z = e + v * 2 / 3
            if Lt < 4.9: continue
            a.put('roof_clay_hip_l', *P(-Lt / 2 + 1.25, v), z, rot); a.put('roof_clay_hip_r', *P(Lt / 2 - 1.25, v), z, rot); [a.put('roof_clay', *P(-Lt / 2 + 3.75 + 2.5 * i, v), z, rot) for i in range(round(Lt / 2.5) - 2)]; a.put('hipcap_clay', *P(-Lt / 2 + 1.25, v), z, rot)
            if t == 0: a.put('roof_clay_eave_corner', *P(-Lt / 2, 0), e, rot); [(a.put('eave_box', *P(-Lt / 2 + 1.25 + 2.5 * i, v), z, rot), a.put('roof_clay_eave', *P(-Lt / 2 + 1.25 + 2.5 * i, v), z, rot)) for i in range(round(Lt / 2.5))]
    [a.put('ridge_clay', -W2 / 2 + 5 + 1.25 + 2.5 * i, 0, e + 5 * 2 / 3) for i in range(round((W2 - 10) / 2.5))]; a.put('sign_text_joplin', 1.25, -D / 2 - 1.62, 2.62); a.put('chimney_brick_wide', 5, 1.0, e + 2.6); return a
def courthouse():
    a = Asm('courthouse', None, dict(trim='cfc6ae', metal_trim='8d8a7c'), 8); N, M = 9, 6; W, D = N * 2.5, M * 2.5; R = ring(W, D); b = .99
    for k, (bays, joints, corner) in R.items():
        [a.put('ashlar_plinth', x, y, -.21, rot) for x, y, rot in bays]; [a.put('ashlar_plinth_seam', x, y, -.21, rot) for x, y, rot in joints]; a.put('ashlar_plinth_corner', *corner[:2], -.21, dict(f=0, r=90, b=180, l=270)[k])
        for lv, z, g, fam in ((0, b, '_g', 'ashlar_rust'), (1, b + 4.4, '', 'ashlar'), (2, b + 8.0, '', 'ashlar')):
            for i, (x, y, rot) in enumerate(bays):
                door = k == 'f' and lv == 0 and i in (3, 4, 5); nm = f'{fam}_door_d2_g' if door else f'{fam}_win{g}_round' if lv == 0 else 'ashlar_win_key' if lv == 1 else 'ashlar_win'; r = a.put(nm, x, y, z, rot)
                if door: a.at_socket(r, 'door', 'door_d2_oak')
                else: fit_window(a, r, 'win_w1_round' if lv == 0 else 'win_w1_31', DR('w1')); a.put('room_office' if lv else 'room44_office', x, y, z, rot)
            [a.put(f'{fam}_seam{g}', x, y, z, rot) for x, y, rot in joints]; a.put(f'{fam}_corner{g}', *corner[:2], z, dict(f=0, r=90, b=180, l=270)[k])
        [a.put('belt_stone', x, y, b + 4.36, rot) for x, y, rot in bays]; z = b + 11.6; [(a.put('entablature_stone', x, y, z, rot), a.put('ashlar_balustrade', x, y, z + 1.4, rot)) for x, y, rot in bays]; a.put('entablature_stone_corner', *corner[:2], z, dict(f=0, r=90, b=180, l=270)[k]); a.put('stone_urn', *corner[:2], z + 2.4)
    [a.put('roof_flat_a', -W / 2 + 1.25 + 2.5 * i, -D / 2 + 1.25 + 2.5 * j, z + 1.3) for i in range(N) for j in range(M)]
    for i in range(4): x = -3.75 + 2.5 * i; a.put('column_ionic_68', x, -D / 2 - .95, b + 4.4)
    for x in (-2.5, 0, 2.5): a.put('entablature_stone', x, -D / 2 - 1.35, b + 11.2 + .4); a.put('steps_wide', x, -D / 2 - 1.8, b); a.put('floor_marble', x, -D / 2 - .7, b); a.put('floor_marble', x, -D / 2 - .7, b + 4.4)
    for x in (-3.75, 3.75): a.put('entablature_stone_h', x + math.copysign(.35, x) - math.copysign(.0, x), -D / 2 - 1.35, b + 11.6)
    for i in range(4): x = -3.75 + 2.5 * i; a.put('column_doric_44', x, -D / 2 - .95, b)
    for s, rot in ((-1, 270), (1, 90)): a.put('entablature_stone_h', s * 4.72, -D / 2 - .72, b + 11.6, rot)
    a.put('entablature_stone_corner', -4.72, -D / 2 - 1.35, b + 11.6, 0); a.put('entablature_stone_corner', 4.72, -D / 2 - 1.35, b + 11.6, 90); [a.put('beam_stone', x, -D / 2 - .95, b + 4.4) for x in (-2.5, 0, 2.5)]; a.put('pediment_stone_075', 0, -D / 2 - 1.35, z + 1.4); a.put('clock_tower_courthouse', 0, 0, z + 1.3); a.put('carved_dallas_county_court_house', 0, -D / 2 - 1.39, b + 11.6 + .62); return a
def farm_house(): return gable_house('farm_house', 3, 4, tint=dict(siding='e6e1d2', trim='d9d0b8', door_paint='3d4a3a'), roof='cedar')
def shotgun_house(): return gable_house('shotgun_house', 2, 4, front=('w', 'd'), tint=dict(siding='8a9aa3', trim='e4dcc8', door_paint='7a2a20'), roof='rust', chimney='chimney_pipe', seed=2)
def shack_house(): a = gable_house('shack_house', 2, 3, wall='shack', front=('w', 'd'), roof='roll', chimney='chimney_pipe', corner='shack_corner', win='win_w4_broken', tint=dict(siding='8d8577', trim='a59a84'), seed=3); return a
def street(name, B):
    a = Asm(name); x = 0
    for f, dz in B: b = f(); a.add(b, x + b.W / 2, b.D / 2, dz); x += b.W
    a.W = x; return a
def street_dallas():
    """One side of a Dallas block."""
    return street('street_dallas', [(dallas_dry_goods, 0), (dallas_hardware, 0), (dallas_drugs, 0), (dallas_palace, 0), (dallas_hotel, 0)])
def street_joplin():
    """Joplin main street, stepping up the hill."""
    return street('street_joplin', [(joplin_white, 0), (joplin_drugs, .5), (joplin_saloon, 1.0), (joplin_bank, 1.6)])
ALL = [street_dallas, street_joplin, dallas_hardware, dallas_drugs, dallas_palace, dallas_dry_goods, dallas_bank, dallas_hotel, joplin_saloon, joplin_drugs, joplin_white, joplin_bank, joplin_hideout, tourist_court, church, depot, courthouse, farm_house, shotgun_house, shack_house]
def scene(which, night=False):
    from bscene import Scene
    S = Scene(night=night); T = lambda a, x=0, y=0, z=0, rot=0: [S.put(get(r['piece']), r['x'], r['y'], r['z'], r['rot'], r['swap'], r['tint']) for r in Asm('t').add(a.rooms(), x, y, z, rot).rows]
    def street(L, z=0): walk(S, L)
    return S, T
def walk(S, x0, x1, y0=-4.2, z=0., road='tar', slot='concrete'):
    """Sidewalk slabs, granite kerb and roadway for test pictures."""
    p = Piece(f'walk{x0}{x1}{y0}{z}'); n = round((x1 - x0) / 1.5); r = p.r; p.boxes([(x0 + (i + .5) * 1.5, y0 + .3 + (j + .5) * (-y0 - .3) / 3, z - .1 + r.normal(0, .003)) for i in range(n) for j in range(3)], [[1.492, (-y0 - .3) / 3 - .008, .2]], slot, .008, grime=.4 * r.random(n * 3)); m = round((x1 - x0) / 1.8); p.boxes([(x0 + (i + .5) * (x1 - x0) / m, y0 + .15, z - .1) for i in range(m)], [[(x1 - x0) / m - .008, .29, .2 + .01]], 'stone_dark', .015); u = M[road]['tile']; p.add([(x0 - 40, y0 - 16, z - .15), (x1 + 40, y0 - 16, z - .15), (x1 + 40, y0, z - .15), (x0 - 40, y0, z - .15)], [[0, 1, 2, 3]], [[((x0 - 40) / u, (y0 - 16) / u), ((x1 + 40) / u, (y0 - 16) / u), ((x1 + 40) / u, y0 / u), ((x0 - 40) / u, y0 / u)]], road); S.put(p)
def shots(which, views):
    n = which.endswith('_night'); w = which.removesuffix('_night'); S, T = scene(w, n)
    def V(name, *a, **k): (not views or name in views) and S.shot(f'{which}_{name}', *a, **k)
    if w == 'dallas':
        x = 0; B = [dallas_dry_goods(), dallas_hardware(), dallas_drugs(), dallas_palace(), dallas_hotel()]
        for a in B: T(a, x + a.W / 2, a.D / 2); x += a.W
        walk(S, -3, x + 3); S.light((46, 212)); V('wide', (3, -17.5, 1.75), (26, 0, 7.2), 24, (1300, 780), 26); V('street', (10.5, -3.1, 1.65), (26, -.5, 4.6), 26, (1200, 800), 26); V('shop', (13.8, -5.6, 1.6), (13.6, 0, 2.1), 30, (1100, 740), 26); V('roof', (6, -22, 24), (30, 4, 9), 32, (1200, 760), 20)
    if w == 'bank': a = dallas_bank(); T(a); walk(S, -18, 18, -15.5); S.light((44, 222)); V('front', (-9, -27, 1.7), (.5, 0, 6.2), 30, (1200, 800), 24); V('door', (-4.5, -16, 2.6), (0, -8, 4.6), 30, (1000, 760), 22)
    if w == 'joplin':
        x, z = 0, 0; B = [(joplin_white(), 0), (joplin_drugs(), .5), (joplin_saloon(), 1.0), (joplin_bank(), 1.6)]
        for a, dz in B: T(a, x + a.W / 2, a.D / 2, dz); walk(S, x, x + a.W, z=dz, road='brick_road'); x += a.W
        S.light((40, 238)); V('wide', (-7, -13.5, 1.9), (17, 0, 5.2), 25, (1300, 780), 26); V('street', (6.2, -3.0, 2.3), (19, -.3, 4.0), 27, (1200, 800), 24)
    if w == 'hideout': a = joplin_hideout(); T(a); S.ground('dirt', 0, 60); S.light((42, 215)); V('front', (-9.5, -14, 1.7), (0, 0, 3.4), 32, (1200, 800), 24)
    if w == 'court': a = tourist_court(); T(a, -4.4); S.ground('dirt', 0, 60); S.light((42, 215)); V('front', (-9, -13, 1.7), (0, 0, 2.1), 30, (1200, 740), 22)
    if w == 'church': T(church()); T(farm_house(), 16, 2); T(shotgun_house(), -13, 0); T(shack_house(), -24, 3); S.ground('dirt', 0, 80); S.light((42, 215)); V('front', (-9, -24, 1.7), (-1, 0, 5.6), 27, (1300, 780), 24); V('house', (10.5, -13, 1.7), (16, -4, 2.6), 32, (1000, 740), 22); V('shack', (-28, -12, 1.7), (-20, 0, 2.2), 28, (1100, 740), 22)
    if w == 'depot': T(depot()); T(Asm('p').add(_canopies()), 0, -9.5); S.ground('concrete', 0, 60); S.light((42, 215)); V('front', (-13, -14, 1.8), (0, 0, 3.0), 28, (1300, 760), 24)
    if w == 'courthouse': T(courthouse()); S.ground('concrete', 0, 80); S.light((44, 222)); V('front', (-20, -36, 1.8), (0, 0, 13), 28, (1000, 1100), 24)
def _canopies(): a = Asm('pc'); [a.put('depot_platform_canopy', x, 0, 0) for x in (-7.5, -2.5, 2.5, 7.5)]; return a
mat('dirt', 'mortar', .8, tint_all='a08258', var=0.); mat('brick_road', 'brick', .8, color='7a4a3c', tint_all='8a5a4a', var=0.)
if __name__ == '__main__':
    if sys.argv[1:2] == ['shot']: [shots(q.split(':')[0], q.split(':')[1].split(',') if ':' in q else None) for q in sys.argv[2:]]
    else:
        for f in ALL: a = f(); a.save((f.__doc__ or '').strip()); print(a.name, len(a.rows), 'pieces', sum(get(r['piece']).tris() for r in a.rows), 'tris')
