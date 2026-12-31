"""What every building in the world is. Hand-written designs for the named places, a grammar for the rest. Pure Python, data only.

A design is a dict: w, d (metres on the 1.25 m grid), floors [(storey height, layout)], cellar, entry, doors, arches, plus
  wall   brick | stone | stucco | clap | shack | corr      brick  which brick      tint / trim  paint colours (palette names)
  roof   flat | gable | hip | shed                          sign   (kind, text)     look  extra exterior pieces
  use, owner, hours, name, power, wear (0 new .. 1 falling down), lamps (schedule), enter (False: shell with fake rooms)
A site is {parts: [(id, x, y, yaw, design)], yard: [(prop, x, y, yaw)]}; x towards the road, y to the right looking at the road.
"""
try:
    from .world_buildings_plan import STEP, X, Y
    from .world_buildings_lots import seeded, OPENED
except ImportError:  # run outside the package
    from world_buildings_plan import STEP, X, Y
    from world_buildings_lots import seeded, OPENED

G, U, H = 4.4, 3.6, 3.0  # storey heights of the kit: shop ground floor, upper floor, house


def fit(size, most):
    return max(2, int(min(size, most) / STEP + 0.02)) * STEP


def B(w, d, floors, **more):
    return dict(w=w, d=d, floors=floors, **more)


def rear(rest, stair='stairf'):
    """The strip at the back that holds the stair: always the same place on every floor."""
    return (5, Y((2.5, stair), (-1, rest)))


# --- ordinary buildings ---------------------------------------------------------------------------------------------------------
def flat(w, rnd):
    """A flat above a shop."""
    if w < 7.5:
        return X((-1, 'living'), (2.5, 'kitchen'), (1.25, 'hall'), rear('bed'))
    if w < 12.5:
        return X((-1, Y((-1.2, 'living'), (-1, 'kitchen'))), (1.25, 'hall'), rear(Y((-1, 'bed'), (2.5, 'bath'))))
    return X((-1, Y((-1, 'living'), (-1, 'bed'), (-1, 'living'))), (1.25, 'hall'), rear(Y((-1, 'kitchen'), (-1, 'bed'), (2.5, 'bath'))))


def offices(w, rnd):
    if w < 7.5:
        return X((-1, 'office'), (1.25, 'hall'), rear('office'))
    if w < 12.5:
        return X((-1, Y((-1, 'office'), (-1, 'office'))), (1.25, 'hall'), rear(Y((-1, 'records'), (2.5, 'wc'))))
    return X((-1, Y((-1, 'office'), (-1, 'waiting'), (-1, 'office'))), (1.25, 'hall'), rear(Y((-1, 'office'), (-1, 'records'), (2.5, 'wc'))))


def rooming(w, rnd):
    n = max(1, int(w // 3.75))
    return X((-1, Y(*[(-1, 'bed')] * n)), (1.25, 'hall'), rear(Y(*([(-1, 'bed')] * max(1, n - 2) + [(2.5, 'bath')])) if w >= 7.5 else 'bed'))


UPPER = dict(flat=flat, offices=offices, rooming=rooming)


def shop(w, d, theme, floors=1, upper='flat', rnd=None, cellar=False, ground=None, **more):
    """A street-front building: the business in front, stores and stair behind, a use for every floor."""
    kind, _, label = theme.partition(':')
    front = theme if label or kind != 'shop' else 'shop:grocery'
    stairs = floors > 1 or cellar
    if ground is None:
        behind = Y((-1, 'kitchen:restaurant'), (2.5, 'wc')) if kind == 'cafe' and w >= 8.75 else 'kitchen:restaurant' if kind == 'cafe' else 'back' if w < 10 else Y((-1, 'back'), (-1, 'office'))
        if stairs:
            ground = X((-1, front), rear(behind))
        else:
            ground = X((-1, front), (3.75, behind))
    stack = [(more.pop('ground_height', G), ground)] + [(more.get('storey', U), UPPER[upper](w, rnd)) for _ in range(floors - 1)]
    more.setdefault('use', kind if kind != 'shop' else label or 'grocery')
    out = B(w, d, stack, **more)
    if cellar:
        out['cellar'] = (2.8, X((-1, 'cellar' if cellar is True else cellar), rear('store')))
    return out


def shell(w, d, floors, ground=G, storey=U, **more):
    """A building nobody can enter: real walls and windows with shallow furnished rooms behind the glass."""
    return B(w, d, [(ground, 'solid')] + [(storey, 'solid')] * (floors - 1), enter=False, **more)


def warehouse(w, d, floors=1, goods='', office=True, **more):
    main = 'warehouse:' + goods if goods else 'warehouse'
    ground = X((-1, main), (3.75, Y((-1, 'store'), (3.75, 'office')))) if office and w >= 7.5 else X((-1, main), (2.5, 'office'))
    return B(w, d, [(more.pop('ground_height', G), ground)], entry=[dict(kind='dock', at=0.2 if w >= 10 else 0.5), *([dict(kind='front', at=0.95)] if w >= 10 else [])], **{**dict(use='warehouse', shopfront=False, lamps='work'), **more})


def shack(w, d, rnd, **more):
    """One or two rooms, cardboard in the windows."""
    layout = 'shack' if d < 6.5 else X((-1.2, 'living'), (-1, 'bed')) if d < 8.5 else X((-1, 'living'), (-1, 'bed'), (-1, 'kitchen'))
    return B(w, d, [(H, layout)], **{**dict(wall='shack', roof='gable', power=False, wear=0.8, porch=1.25, use='home', lamps='home', plinth=0.35), **more})


def shotgun(d, **more):
    return B(3.75, d, [(H, X(*[(-1, k) for k in ('living', 'bed', 'bed', 'kitchen')[:max(3, int(d // 3.4))]]))], **{**dict(wall='clap', roof='gable', porch=2.5, power=False, wear=0.6, use='home', lamps='home', plinth=0.45), **more})


def bungalow(w, d, **more):
    a = X((-1, Y((-1.3, 'living'), (-1, 'bed'))), (1.25, Y((-1.3, 'hall'), (-1, 'closet'))), (-1, Y((-1.3, 'kitchen'), (-1, X((-1, 'bed'), (2.5, 'bath'))))))
    return B(w, d, [(H, a)], **{**dict(wall='clap', roof='gable', porch=2.5, wear=0.3, use='home', lamps='home', plinth=0.6), **more})


def foursquare(w, d, floors=2, **more):
    """Two storeys, four rooms each, with the stair in the middle hall."""
    side = -1
    left = max(1, int((w - 2.5) / 5 + 0.01)) * 2.5  # keeps the front door in the middle of a wall piece
    ground = X((-1, Y((left, 'living'), (2.5, 'hall:front hall'), (side, 'dining'))), (5, Y((left, 'office:study'), (2.5, 'stairf'), (side, 'kitchen'))))
    above = X((-1, Y((left, 'bed'), (2.5, 'landing'), (side, 'bed'))), (5, Y((left, 'bed'), (2.5, 'stairf'), (side, X((-1, 'bed'), (2.5, 'bath')) if w >= 10 else 'bath'))))
    return B(w, d, [(H, ground)] + [(H, above)] * (floors - 1), **{**dict(entry=dict(room='front hall'), doors=[('front hall', 'living', dict(kind='arch')), ('front hall', 'dining', dict(kind='arch'))], arches=[('living', 'hall'), ('dining', 'hall')],
                                                                         wall='clap', roof='hip', porch=2.5, wear=0.2, use='home', lamps='home', plinth=0.75), **more})


def farmhouse(**more):
    return foursquare(8.75, 10, **{**dict(roof='gable', wear=0.45, power=False, tint='white_old'), **more})


def barn(w=10, d=15, **more):
    return B(w, d, [(U, X((-1, 'barn'), (-1, 'stable')))], **{**dict(entry=dict(kind='barn'), back_kind='barn', wall='shack', roof='gable', tint='barn_red', power=False, wear=0.6, use='barn', lamps='off', doors=[('barn', 'stable', dict(kind='arch'))], plinth=0.05), **more})


def shed(w=3.75, d=5, room='store', **more):
    return B(w, d, [(H, room)], **{**dict(wall='shack', roof='shed', power=False, wear=0.7, use='shed', lamps='off', back=False, plinth=0.1), **more})


def privy(**more):
    return B(1.25, 1.25, [(2.4, 'wc')], **{**dict(prefab='outhouse', enter=False, use='privy', lamps='off', back=False, plinth=0.0), **more})


def church(w, d, cellar=None, **more):
    """cellar: the name of a room under the nave, with a ladder down from the vestry."""
    if cellar:
        more['cellar'] = (2.6, X((-1, 'store:Under the Nave'), (6.25, 'cellar:' + cellar), (3.75, Y((-1, 'store'), (2.5, 'ladder')))))
    return B(w, d, [(U, X((2.5, 'hall:vestibule'), (-1, 'nave'), (3.75, Y((-1, 'office:vestry'), (2.5, 'ladder') if cellar else (-1, 'store')))))], **{**dict(entry=dict(room='vestibule', kind='double'), wall='clap', roof='gable', tint='white', steeple=True, use='church', hours=(6, 21), lamps='church',
                                                                                                                              doors=[('vestibule', 'nave', dict(kind='wide', at=0.5))], shopfront=False, plinth=0.6), **more})


def cabin(**more):
    return B(6.25, 7.5, [(H, X((-1, 'living'), (-1, Y((-1.3, 'bed'), (-1, 'kitchen')))))], **{**dict(wall='shack', roof='gable', porch=2.5, power=False, wear=0.5, use='home', lamps='home', plinth=0.4, chimney=True), **more})


def filling_station(name, **more):
    return B(6.25, 7.5, [(H, X((-1, 'shop:parts'), (2.5, Y((-1, 'store'), (2.5, 'wc')))))], **{**dict(wall='stucco', roof='hip', canopy=True, use='store', name=name, hours=(6, 22), lamps='shop', sign=('board', name), window='w3', shopfront=True, plinth=0.15), **more})


PUMPS = [('fuel_pump_visible', 7.0, -1.2, 0), ('fuel_pump_visible', 7.0, 1.2, 0), ('oil_can_rack', 5.6, 3.4, 0), ('air_hose', 5.2, -4.2, 0)]


def bank(w, d, name, floors=1, **more):
    """A small-town bank: public room, cages, manager, a walk-in vault in the middle of the building, a door to the alley."""
    m = 3.75 if w >= 10 else 2.5
    ground = X((-1, 'banking'), (3.75, Y((m, 'manager'), (-1, 'teller'), (2.5 if w >= 10 else 1.25, 'hall:side hall'))), (5, Y((2.5, 'stairf') if floors > 1 or more.get('cellar') else (2.5, 'records'), (-1, 'vault'), (2.5 if w >= 10 else 1.25, 'back:rear passage'))))
    doors = [('banking', 'side hall', dict(at=0.5)), ('side hall', 'teller', {}), ('side hall', 'rear passage', {}), ('teller', 'vault', dict(kind='vault', at=0.5, locked=True)), ('banking', 'manager', {})]
    if floors > 1 or more.get('cellar'):
        doors.append(('manager', 'stair', {}))
    stack = [(G, ground)] + [(U, X((-1, Y((-1, 'office'), (-1, 'office'))), (1.25, 'hall'), rear('records')))] * (floors - 1)
    return B(w, d, stack, **{**dict(doors=doors, wall='stone', roof='flat', parapet='pediment', use='bank', name=name, hours=(9, 15), lamps='bank', sign=('carved', name.upper()), entry=dict(kind='double'), window='w1', shopfront=False, back_locked=True, phone_line=True), **more})


# --- Dallas ---------------------------------------------------------------------------------------------------------------------
def dallas_bank(lot):
    w, d = fit(lot['w'], 22.5), fit(lot['d'], 26.25)
    ground = X((-1, 'banking:Banking Hall'), (5, Y((5, 'manager:President'), (-1, 'teller'), (2.5, 'hall:side hall'))), (1.25, 'hall:guard passage'),
               (5, Y((2.5, 'stairf'), (3.75, 'guard'), (-1, 'vault'), (3.75, 'office:Examiner'), (2.5, 'back:rear passage'))))
    above = X((-1, Y((-1, 'office:Trust Department'), (2.5, 'landing:gallery'), (-1, 'office:Loans'))), (5, Y((5, 'manager:Vice President'), (-1, 'waiting:Boardroom'), (3.75, 'records'))), (1.25, 'hall'), (5, Y((2.5, 'stairf'), (-1, 'records'), (-1, 'office:Accounts'), (2.5, 'wc'))))
    below = X((-1, Y((-1, 'cellar:boiler room'), (-1, 'store:old ledgers'))), (6.25, 'hall:cellar passage'), (5, Y((2.5, 'stairf'), (5, 'vault:Safe Deposit'), (-1, 'tunnel:drain access'))))
    return B(w, d, [(G, ground), (U, above), (U, above)], cellar=(2.8, below), entry=[dict(room='Banking Hall', kind='double', at=0.5)],
             doors=[('Banking Hall', 'side hall', dict(at=0.5)), ('side hall', 'teller', {}), ('side hall', 'guard passage', {}), ('guard passage', 'vault', dict(kind='vault', locked=True)), ('Banking Hall', 'President', {}), ('guard passage', 'rear passage', {})],
             wall='stone', roof='flat', parapet='pediment', columns=True, grand=True, use='bank', hours=(9, 15), owner='harlan_whitlock', lamps='bank', sign=('carved', 'MERCHANTS & OPTIMISTS BANK'), window='w1', shopfront=False, back_locked=True, flag=True, phone_line=True)


def dallas_station(lot):
    w, d = fit(lot['w'], 50), fit(lot['d'], 25)
    ground = X((-1, Y((-1, X((-1, 'cafe:Depot Lunch Room'), (3.75, 'kitchen:restaurant'))), (-2, 'waiting:Great Hall'), (-1, Y((-1, 'shop:drugs'), (-1, 'office:Telegraph'))))), (1.25, 'hall:concourse'), (5, Y((2.5, 'stairf'), (-1, 'storage:Baggage Room'), (-1, 'office:Station Master'), (-1, 'waiting:Trainmen'), (3.75, 'bath:washroom'))))
    above = X((-1, Y((-1, 'office:Railway Police'), (-2, 'landing:gallery'), (-1, 'office:Dispatcher'))), (1.25, 'hall'), (5, Y((2.5, 'stairf'), (-1, 'records'), (-1, 'bunk:cots'), (3.75, 'store'))))
    return B(w, d, [(G, ground), (U, above)], entry=[dict(room='Great Hall', kind='double', at=0.5), dict(room='Great Hall', kind='double', at=0.2)], doors=[('Great Hall', 'concourse', dict(kind='arch', at=0.5)), ('Great Hall', 'Depot Lunch Room', dict(kind='wide'))], back_kind='double',
             wall='stone', roof='flat', parapet='pediment', columns=True, grand=True, use='train_station', hours=(5, 24), lamps='always', sign=('carved', 'UNION TERMINAL'), shopfront=False, flag=True, phone_line=True, clock=True)


def dallas_police(lot):
    w, d = fit(lot['w'], 20), fit(lot['d'], 17.5)
    ground = X((-1, Y((-1, 'office:Detectives'), (7.5, 'guard:Front Desk'), (-1, 'manager:Captain Teller'))), (1.25, 'hall'), (5, Y((2.5, 'stairf'), (-1, 'cellblock'), (2.5, 'armoury'), (3.75, 'back:sally port'))))
    above = X((-1, Y((-1, 'classroom:Squad Room'), (-1, 'office:Sgt. Dunning'), (-1, 'office:Records Bureau'))), (1.25, 'hall'), (5, Y((2.5, 'stairf'), (-1, 'records:Evidence Room'), (-1, 'dressing:Locker Room'), (2.5, 'wc'))))
    below = X((-1, Y((-1, 'cell'), (-1, 'cell'), (-1, 'cell'), (-1, 'cell'))), (1.25, 'hall:cell passage'), (5, Y((2.5, 'stairf'), (-1, 'cell:holding cell'), (-1, 'cellar'))))
    return B(w, d, [(G, ground), (U, above)], cellar=(2.8, below), entry=dict(room='Front Desk', kind='double'), doors=[('hall', 'cellblock', dict(kind='steel', locked=True)), ('hall', 'armoury', dict(kind='steel', locked=True))],
             wall='brick', brick='brick_brown', roof='flat', parapet='plain', use='police', lamps='always', sign=('board', 'POLICE HEADQUARTERS'), shopfront=False, blue_lamps=True, flag=True, phone_line=True, back_locked=True)


def dallas_hotel(lot):
    w, d = fit(lot['w'], 20), fit(lot['d'], 23.75)
    ground = X((-1, Y((-1.6, 'lobby'), (-1, 'cafe:Grill Room'))), (5, Y((-1, 'office:Manager'), (-1, 'kitchen:hotel'))), (1.25, 'hall:service hall'), (5, Y((2.5, 'stairf'), (-1, 'storage:Laundry'), (-1, 'back:Deliveries'))))
    above = X((-1, Y((-1, 'bed'), (-1, 'bed'), (1.25, 'landing'), (-1, 'bed'), (-1, 'bed'))), (5, Y((-1, 'bed'), (1.25, 'landing'), (-1, 'bed'))), (1.25, 'hall:corridor'), (5, Y((2.5, 'stairf'), (-1, 'bed'), (-1, 'bed'), (3.75, 'bath'))))
    return B(w, d, [(G, ground)] + [(U, above)] * 4, cellar=(2.8, X((-1, 'cellar'), (5, 'casino:Card Room'), (1.25, 'hall:cellar passage'), (5, Y((2.5, 'stairf'), (-1, 'hidden:Wine Store'), (-1, 'store'))))), entry=dict(room='lobby', kind='double'),
             doors=[('lobby', 'service hall', dict(optional=True)), ('cellar passage', 'Wine Store', dict(kind='hidden', locked=True)), ('lobby', 'Grill Room', dict(kind='arch'))],
             wall='brick', brick='brick_red', roof='flat', parapet='cornice_grand', use='hotel', lamps='always', dummy_floors=2, sign=('blade_neon', 'HOTEL ADOLPHUS ANNEX'), awning=True, fire_escape=True, water_tank=True, phone_line=True)


def dallas_cafe(lot):
    return shop(fit(lot['w'], 12.5), fit(lot['d'], 17.5), "cafe:Marco's", 2, 'flat', cellar=True, owner='marco_bellini', hours=(6, 23), lamps='bar', sign=('blade_neon', "MARCO'S CAFE"), wall='brick', brick='brick_red', awning=True, fire_escape=True)


def dallas_paper(lot):
    w, d = fit(lot['w'], 17.5), fit(lot['d'], 20)
    ground = X((3.75, Y((-1, 'lobby:Classified Desk'), (-1, 'office:Circulation'))), (-1, 'press:Press Room'), (5, Y((2.5, 'stairf'), (-1, 'storage:Paper Store'))))
    news = X((-1, 'newsroom:News Room'), (1.25, 'hall'), (5, Y((2.5, 'stairf'), (-1, 'manager:Editor'), (-1, 'store:Darkroom'), (2.5, 'wc'))))
    return B(w, d, [(G, ground), (U, news), (U, X((-1, Y((-1, 'office:Opal Reeves'), (-1, 'office'), (-1, 'office'))), (1.25, 'hall'), (5, Y((2.5, 'stairf'), (-1, 'records:Morgue File')))))], owner='opal_reeves', use='newspaper', hours=(6, 24), lamps='always', wall='brick', brick='brick_buff',
             roof='flat', parapet='cornice', sign=('painted', 'THE DALLAS DISPATCH'), roof_sign='DISPATCH', fire_escape=True, phone_line=True)


def dallas_theatre(lot):
    w, d = fit(lot['w'], 17.5), fit(lot['d'], 27.5)
    ground = X((5, Y((2.5, 'stairb'), (-1, 'lobby:Foyer'), (2.5, 'booth:tickets'))), (-1, 'auditorium:House'), (2.5, Y((-1, 'dressing:Dressing Room'), (-1, 'storage:Scene Store'))))
    above = X((5, Y((2.5, 'stairb'), (-1, 'booth:projection'), (3.75, 'office:Manager'))), (1.25, 'hall:gallery'), (-1, 'closet:roof void'))
    below = (2.8, X((5, Y((2.5, 'stairb'), (-1, 'store:Poster Store'))), (-1, 'cellar:Stage Cellar')))
    return B(w, d, [(G, ground), (U, above)], cellar=below, entry=dict(room='Foyer', kind='double'), doors=[('Foyer', 'House', dict(kind='wide', at=0.5)), ('House', 'stair', dict(optional=True))], wall='brick', brick='brick_buff', roof='flat', parapet='cornice_grand', use='theatre', hours=(12, 24), lamps='bar',
             marquee='PALACE', sign=('blade_neon', 'PALACE'), shopfront=False, blind=True, fire_escape=True)


def dallas_guns(lot):
    return shop(fit(lot['w'], 12.5), fit(lot['d'], 17.5), 'shop:guns', 2, 'offices', cellar=True, hours=(8, 18), sign=('painted', 'HARDWARE & GUNS'), wall='brick', brick='brick_brown', awning=True, back_locked=True)


def dallas_tailor(lot):
    return shop(fit(lot['w'], 12.5), fit(lot['d'], 17.5), 'shop:tailor', 3, 'offices', hours=(9, 18), sign=('board', 'WORSTED & SONS'), wall='brick', brick='brick_buff', awning=True, parapet='cornice_grand')


def dallas_garage(lot):
    w, d = fit(lot['w'], 20), fit(lot['d'], 17.5)
    g = X((-1, 'garage:Workshop'), (5, Y((2.5, 'stairf'), (-1, 'storage:Parts'), (-1, 'office'))))
    return B(w, d, [(G, g), (U, X((-1, 'warehouse:Car Storage'), rear(Y((-1, 'bed:night man'), (2.5, 'wc')))))], entry=[dict(kind='garage', at=0.25), dict(kind='garage', at=0.7), dict(kind='front', at=1.0)], use='garage', hours=(6, 21), lamps='work', wall='brick', brick='brick_white', sign=('painted', 'COMMERCE ST. GARAGE'),
             shopfront=False, window='w3', setback=2.2, yard=[('fuel_pump_visible', 1.3, 4.4, 0)])


def dallas_speakeasy(lot):
    w, d = fit(lot['w'], 15), fit(lot['d'], 18.75)
    ground = X((-1, 'shop:laundry'), (3.75, Y((-1, 'back:Folding Room'), (-1, 'office'))), (5, Y((2.5, 'stairf'), (-1, 'hidden:False Cupboard'), (-1, 'storage'))))
    below = X((2.5, Y((-1, 'stage'), (-1, 'store:Whisky Store'))), (-1, 'bar:The Blue Lantern'), (5, Y((2.5, 'stairf'), (-1, 'casino:Back Room'), (2.5, 'tunnel:escape tunnel'))))
    return B(w, d, [(G, ground), (U, rooming(w, None))], cellar=(3.4, below), doors=[('Folding Room', 'False Cupboard', {}), ('False Cupboard', 'stair', dict(kind='hidden', optional=True)), ('The Blue Lantern', 'stage', dict(kind='arch')), ('The Blue Lantern', 'Back Room', {})], use='speakeasy', hours=(18, 4), lamps='bar',
             wall='brick', brick='brick_brown', sign=('painted', 'WEST END LAUNDRY'), blue_lantern=True)


def dallas_pawn(lot):
    return shop(fit(lot['w'], 15), fit(lot['d'], 18.75), 'shop:pawn', 2, 'flat', cellar='hidden:Strong Cellar', owner='sol_adler', hours=(9, 20), sign=('blade_neon', 'LOANS'), wall='brick', brick='brick_red', bars=True, fire_escape=True)


def armoury(w, d, name, **more):
    ground = X((3.75, Y((-1, 'office:Orderly Room'), (3.75, 'guard:Guard Post'), (-1, 'classroom:Lecture Room'))), (-1, 'warehouse:Drill Hall'), (5, Y((2.5, 'stairf'), (-1, 'armoury'), (-1, 'storage:Quartermaster'), (3.75, 'back'))))
    above = X((3.75, Y((-1, 'manager:Commandant'), (3.75, 'landing'), (-1, 'office:Radio Room'))), (-1, 'bunk:Barracks'), (5, Y((2.5, 'stairf'), (-1, 'records'), (-1, 'bath'))))
    return B(w, d, [(G, ground), (U, above)], **{**dict(entry=dict(room='Guard Post', kind='double'), doors=[('Drill Hall', 'armoury', dict(kind='steel', locked=True)), ('Guard Post', 'Drill Hall', dict(kind='wide'))], back_kind='garage', back_locked=True, wall='brick', brick='brick_brown', roof='flat', parapet='crenel', use='armory',
                                                     name=name, lamps='always', sign=('carved', name.upper()), shopfront=False, flag=True, phone_line=True, bars=True), **more})


def dallas_hospital(lot):
    w, d = fit(lot['w'], 35), fit(lot['d'], 22.5)
    ground = X((-1, Y((-1, 'ward:Men'), (7.5, 'waiting:Reception'), (-1, 'office:Dr. Voss'))), (2.5, 'hall:corridor'), (5, Y((2.5, 'stairf'), (-1, 'surgery'), (-1, 'surgery:Emergency'), (-1, 'storage:Dispensary'), (3.75, 'back:Ambulance Bay'))))
    above = X((-1, Y((-1, 'ward:Women'), (7.5, 'waiting:Day Room'), (-1, 'ward:Isolation'))), (2.5, 'hall:corridor'), (5, Y((2.5, 'stairf'), (-1, 'bunk:Nurses'), (-1, 'bath'), (-1, 'office:Matron'))))
    return B(w, d, [(G, ground), (U, above)], cellar=(2.8, X((-1, Y((-1, 'cellar'), (-1, 'store:Mortuary'))), (2.5, 'hall:cellar passage'), (5, Y((2.5, 'stairf'), (-1, 'store'))))), entry=dict(room='Reception', kind='double'), owner='irene_voss', back_kind='double',
             doors=[('Reception', 'Men', dict(kind='wide')), ('Reception', 'corridor', dict(kind='arch'))], wall='brick', brick='brick_buff', roof='flat', parapet='cornice', grand=True, use='hospital', lamps='always', sign=('carved', 'PARKLAND HOSPITAL'), shopfront=False, flag=True, phone_line=True)


def dallas_court(lot):
    w, d = fit(lot['w'], 30), fit(lot['d'], 25)
    ground = X((-1, Y((-1, X((-1, 'office:County Clerk'), (-1, 'records:Deeds'))), (7.5, 'lobby:Rotunda'), (-1, X((-1, 'office:Sheriff'), (-1, 'office:Tax Collector'))))), (2.5, 'hall:corridor'), (5, Y((2.5, 'stairf'), (-1, 'guard:Bailiff'), (-1, 'cell:holding cell'), (-1, 'cell'), (3.75, 'bath'), (2.5, 'back'))))
    above = X((-1, Y((5, X((-1, 'manager:Judge'), (-1, 'office:Jury Room'))), (-1, 'court:Courtroom'), (5, X((-1, 'office:Prosecutor'), (-1, 'waiting:Witnesses'))))), (2.5, 'hall:corridor'), (5, Y((2.5, 'stairf'), (-1, 'records'), (-1, 'library:Law Library'), (3.75, 'wc'))))
    return B(w, d, [(G, ground), (G, above)], entry=dict(room='Rotunda', kind='double'), doors=[('corridor', 'Courtroom', dict(kind='wide', at=0.5)), ('Rotunda', 'corridor', dict(kind='arch')), ('Judge', 'Courtroom', {})], wall='stone', stone='c97a6c', roof='flat', parapet='plain', turrets=True, gable='court_gable', grand=True,
             use='courthouse', hours=(8, 18), lamps='always', sign=('carved', 'DALLAS COUNTY COURT HOUSE'), shopfront=False, flag=True, phone_line=True)


def magnolia(lot):
    """The foot of the Magnolia Building, 29 floors in all. The other twenty-six are one model (assets-src/places/models.py) that is always loaded: a landmark from the country."""
    return shell(fit(lot['w'], 36.25), fit(lot['d'], 20), 3, use='office', name='Magnolia Building', wall='stone', roof='flat', parapet='none', grand=True, shopfront=False, window='w2', lamps='always', hours=(8, 18), wear=0.1, entry=dict(kind='double', locked=True), phone_line=True,
                 landmark=('magnolia_foot', 'magnolia_tower'))


def county_courthouse(lot):
    """Cimarron County Courthouse, Boise City, 1926: red brick, two floors on a high basement, a flat roof and a flag."""
    w, d = 22.5, 17.5
    ground = X((-1, Y((-1, X((-1, 'office:County Clerk'), (-1, 'records:Land Records'))), (5, 'lobby:Hall'), (-1, X((-1, 'office:Sheriff'), (-1, 'office:Relief Office'))))), (2.5, 'hall:corridor'), (5, Y((2.5, 'stairf'), (-1, 'cell:county cell'), (3.75, 'bath'), (2.5, 'back'))))
    above = X((-1, Y((5, X((-1, 'manager:County Judge'), (-1, 'office:Jury Room'))), (-1, 'court:Courtroom'))), (2.5, 'hall:corridor'), (5, Y((2.5, 'stairf'), (-1, 'records'), (3.75, 'wc'))))
    return B(w, d, [(G, ground), (U, above)], entry=dict(room='Hall', kind='double'), doors=[('Hall', 'corridor', dict(kind='arch')), ('corridor', 'Courtroom', dict(kind='wide', at=0.5)), ('County Judge', 'Courtroom', {})], use='courthouse', name='Cimarron County Courthouse', hours=(9, 17), lamps='always',
             wall='brick', brick='brick_red', roof='flat', parapet='plain', plinth=0.9, shopfront=False, window='w2', flag=True, phone_line=True, wear=0.25, sign=('carved', 'COURT HOUSE'), setback=2.4, yard=[('bench_wood', 1.4, -6.4, 0), ('bench_wood', 1.4, 6.4, 0)])


def connor(lot):
    """The Connor Hotel, Joplin, 1908: eight floors of pale brick, a grand cornice and flags."""
    w, d = fit(lot['w'], 13.75), fit(lot['d'] - 1, 18.75)
    ground = X((-1, 'lobby:Marble Lobby'), rear(Y((-1, 'office:Manager'), (2.5, 'bath'))))
    return B(w, d, [(G, ground)] + [(U, rooming(w, None))] * 3, use='hotel', name='Connor Hotel', wall='brick', brick='brick_buff', roof='flat', parapet='cornice_grand', dummy_floors=4, shopfront=False, window='w2', lamps='always', hours=(0, 24), wear=0.15, flag=True, awning=True, fire_escape=True, phone_line=True,
             entry=dict(kind='double'), sign=('blade_neon', 'HOTEL'))


def small_depot(name):
    return depot(10, 12.5, name, wall='clap', tint='yellow_old', roof='gable', plinth=0.8, wear=0.45)


def cotton_belt(lot):
    """Grapevine: a wooden depot between Main Street and a siding, with one boxcar that nobody has fetched."""
    yard = [('track_open', -14.5, y, 90) for y in (-30, -20, -10, 0, 10, 20)] + [('bumper_post', -14.5, 26.2, 90), ('bumper_post', -14.5, -36.2, 270), ('boxcar', -14.5, 16, 90), ('baggage_cart', -9.4, 5.0, 80), ('cotton_bale', -9.2, -6.5, 0), ('cotton_bale', -9.2, -8.0, 0), ('switch_stand', -11.6, -27.0, 90)]
    return dict(parts=[('', 1.0, 0, 180, small_depot('Grapevine Depot'))], yard=yard)


def rail_crossing(lot):
    """Gibsland: two lines that cross on the level, and the depot in the corner between them. No train stops here on this map; they are overgrown spurs."""
    yard = [('track_open', 5 + 10 * i, 5, 0) for i in (-3, -2, 0, 1, 2)] + [('track_open', 5, 5 + 10 * i, 90) for i in (-3, -2, -1, 0, 1, 2)] + [('track_open', -5, 5, 0), ('crossbuck', 9.0, 9.4, 0), ('semaphore', 12.5, 1.6, 0), ('baggage_cart', 7.8, -6.0, 0)]
    return dict(parts=[('', 13.5, -9.5, 180, small_depot('Gibsland Depot'))], yard=yard)


def dallas_jazz(lot):
    w, d = fit(lot['w'], 25), fit(lot['d'], 26.25)
    ground = X((5, Y((-1, 'lobby:Foyer'), (3.75, 'booth:tickets'), (-1, 'bar:Long Bar'))), (-1, 'floor:Dance Floor'), (3.75, Y((-1, 'store'), (8.75, 'stage'), (-1, 'hall:backstage'))), (5, Y((2.5, 'stairf'), (-1, 'dressing:Lila Fontaine'), (-1, 'kitchen:restaurant'), (3.75, 'back'))))
    above = X((5, Y((-1, 'casino:Gentlemen'), (-1, 'office:Booking Office'))), (-1, 'landing:balcony'), (3.75, 'store:prop loft'), (5, Y((2.5, 'stairf'), (-1, 'manager'), (-1, 'bed'), (3.75, 'bath'))))
    return B(w, d, [(G, ground), (U, above)], entry=dict(room='Foyer', kind='double'), doors=[('Foyer', 'Dance Floor', dict(kind='arch')), ('Dance Floor', 'stage', dict(kind='arch', at=0.5)), ('Long Bar', 'Dance Floor', dict(kind='wide')), ('Dance Floor', 'backstage', {}), ('store', 'stair', {}), ('stage', 'store', {})],
             owner='lila_fontaine', use='dancehall', hours=(18, 4), lamps='bar', wall='brick', brick='brick_red', roof='flat', parapet='cornice', sign=('blade_neon', 'JAZZ HALL'), marquee='ELM STREET JAZZ HALL', fire_escape=True)


def dallas_barber(lot):
    return shop(fit(lot['w'], 10), fit(lot['d'], 13.75), 'barber', 2, 'flat', owner='moses_tate', hours=(8, 19), sign=('board', 'TATE  BARBER'), barber_pole=True, wall='brick', brick='brick_red', awning=True)


def dallas_market(lot):
    hall = B(22.5, 15, [(G, X((-1, 'warehouse:Produce Hall'), (3.75, Y((-1, 'office:Market Master'), (-1, 'store:Cold Room'), (2.5, 'wc')))))], entry=[dict(kind='barn', at=0.5), dict(kind='dock', at=0.1)], use='market', hours=(4, 19), lamps='work', wall='brick', brick='brick_white', roof='gable', shopfront=False, sign=('painted', 'FARMERS MARKET'), window='w3')
    yard = [('market_stall', 6.5 - 5 * r, -21 + 5.2 * i, 180 * r) for r in range(2) for i in range(9)]
    yard += [('crate_stack', 4.0, -23.6, 0), ('barrel', 8.8, 12.0, 0), ('sack_stack', 8.4, -11, 0), ('water_trough', 11.5, 21, 90), ('street_lamp', 12.5, 0, 0), ('hand_truck', 0.5, 9, 30)]
    return dict(parts=[('', -9.5, 0, 0, hall)], yard=yard)


def dallas_boxing(lot):
    w, d = fit(lot['w'], 17.5), fit(lot['d'], 21.25)
    ground = X((3.75, Y((-1, 'office:Knuckles Doyle'), (-1, 'lobby:Weigh-in'))), (-1, 'gym:Ring Floor'), (5, Y((2.5, 'stairf'), (-1, 'dressing:Lockers'), (-1, 'bath:Showers'), (2.5, 'back'))))
    return B(w, d, [(G, ground), (U, rooming(w, None))], entry=dict(room='Weigh-in', kind='double'), owner='knuckles_doyle', use='gym', hours=(7, 23), lamps='work', wall='brick', brick='brick_brown', sign=('painted', 'TRINITY BOXING GYM'), shopfront=False, window='w3', fire_escape=True,
             cellar=(2.8, X((-1, 'casino:Bookmaker'), rear('store'))))


def mansion(w, d, **more):
    ground = X((-1, Y((-1, 'living:Drawing Room'), (5, 'lobby:Entrance Hall'), (-1, 'dining:Dining Room'))), (5, Y((-1, 'library:Study'), (2.5, 'stairf'), (2.5, 'hall:back hall'), (-1, 'kitchen:hotel'))), *([(3.75, Y((-1, 'living:Morning Room'), (5, 'hall:garden hall'), (-1, 'pantry')))] if d > 15 else []))
    above = X((-1, Y((-1, 'bed:Master Bedroom'), (5, 'landing:gallery'), (-1, 'bed'))), (5, Y((-1, 'dressing'), (2.5, 'stairf'), (2.5, 'bath'), (-1, 'bed'))), *([(3.75, Y((-1, 'bath'), (5, 'closet:linen'), (-1, 'bed:Maid')))] if d > 15 else []))
    return B(w, d, [(U, ground), (U, above)], **{**dict(cellar=(2.8, X((-1, Y((-1, 'cellar'), (-1, 'store:Wine Cellar'))), (5, Y((-1, 'store'), (2.5, 'stairf'), (2.5, 'hall:cellar passage'), (-1, 'vault:Private Vault'))), *([(3.75, 'store')] if d > 15 else []))), entry=dict(room='Entrance Hall', kind='double'),
                                                     doors=[('Entrance Hall', 'Drawing Room', dict(kind='wide')), ('Entrance Hall', 'Dining Room', dict(kind='wide')), ('Entrance Hall', 'stair', {}), ('Entrance Hall', 'back hall', dict(optional=True)), ('Entrance Hall', 'Study', dict(optional=True))],
                                                     wall='brick', brick='brick_red', roof='hip', porch=2.5, columns=True, use='home', lamps='home', plinth=0.9, chimney=True, wear=0.05, phone_line=True), **more})


def dallas_mansion(lot):
    main = mansion(22.5, 17.5, owner='harlan_whitlock', name='Swiss Avenue Mansion', wall='stone', grand=True)
    coach = B(10, 7.5, [(H, X((-1, 'garage:Coach House'), (2.5, 'store')))], entry=dict(kind='garage', at=0.3), use='garage', wall='brick', brick='brick_red', roof='hip', lamps='home', name='Coach House', back=False)
    yard = [('iron_fence', 21.5, y, 0) for y in range(-15, -2, 3)] + [('iron_fence', 21.5, y, 0) for y in range(4, 17, 3)] + [('gate_post', 21.5, -2.2, 0), ('gate_post', 21.5, 2.2, 0), ('fountain', 17.4, 8, 0), ('garden_bench', 16.5, -9, 0), ('hedge', 6, -16.4, 90), ('hedge', 6, 16.4, 90), ('garden_lamp', 17, -2.6, 0), ('garden_lamp', 17, 2.6, 0)]
    return dict(parts=[('', 1.5, 0, 0, main), ('coach_house', -17, 11.5, 0, coach)], yard=yard)


# --- West Dallas ----------------------------------------------------------------------------------------------------------------
def barrow_station(lot):
    house = B(7.5, 10, [(H, X((3.75, 'shop:parts'), (-1, Y((-1, 'kitchen'), (-1, 'bed:Henry and Cumie'))), (2.5, Y((-1, 'back'), (-1, 'bed:Clyde')))))], owner='henry_barrow', use='safehouse', name='Barrow Star Service Station', wall='clap', tint='white_old', roof='gable', canopy=True, sign=('board', 'STAR SERVICE STATION'), hours=(6, 22), lamps='home',
              plinth=0.15, wear=0.5, doors=[('kitchen', 'back', dict(optional=True))])
    return dict(parts=[('', -3, 0, 0, house), ('shed', -7.5, 8.6, 0, shed(3.75, 5, 'garage', entry=dict(kind='barn'), wall='corr', use='garage')), ('privy', -10.5, -8.5, 0, privy())],
                yard=PUMPS[:2] + [('oil_drum', 1.0, 6.0, 0), ('tyre_stack', 1.0, 7.2, 0), ('washtub_yard', -9.6, -3, 0), ('laundry_line', -10.4, 1.5, 90), ('bench_wood', 3.2, -3.0, 0), ('chicken_coop', -6.5, -9.0, 0)])


def parker_house(lot):
    return dict(parts=[('', -1.5, 0, 0, bungalow(8.75, 10, owner='emma_parker', name='Emma Parker House', tint='cream', wear=0.4, use='home')), ('privy', -10, 5, 0, privy())],
                yard=[('picket_fence', 11.2, y, 0) for y in (-6.6, -4.1, 4.1, 6.6)] + [('laundry_line', -9.8, -3, 90), ('mailbox', 11.4, 1.4, 0), ('porch_swing', 4.6, 2.6, 0), ('washtub_yard', -8.4, 1.5, 0)])


def camp_tents(n, rows, gap=7.0, wild=2.0, seed='camp', fires=True, kinds=('tent_wall', 'tent_lean', 'jalopy_camp')):
    rnd = seeded('camp', seed)
    out = []
    for r in range(rows):
        for i in range(n):
            x, y = (r - (rows - 1) / 2) * (gap + 1.5), (i - (n - 1) / 2) * gap
            out.append((rnd.choice(kinds), round(x + rnd.uniform(-wild, wild) * 0.4, 2), round(y + rnd.uniform(-wild, wild) * 0.4, 2), rnd.choice([0, 180, 90 + rnd.randint(-20, 20)])))
            if fires and rnd.random() < 0.5:
                out.append(('campfire', round(x + (gap + 1.5) / 2, 2), round(y, 2), 0))
    return out


def wd_camp(lot):
    return dict(parts=[('', -12, -11, 20, shack(3.75, 5, None, name='Trinity River Camp', use='camp', back=False)), ('shanty2', -11, 11, -15, shack(5, 5, None, name='Barrow Family Wagon Camp', owner='wd_jones', back=False))],
                yard=camp_tents(4, 2, 7.5, 2, 'wd') + [('oil_drum', 9, 15, 0), ('washtub_yard', 11, -9, 0), ('laundry_line', 13, 3, 0), ('rowboat', -17, 0, 80), ('fishing_rack', -16.5, 5, 0)])


def scrapyard(name, owner):
    office = B(6.25, 7.5, [(H, X((-1, 'shop:parts'), (3.75, Y((-1, 'office'), (2.5, 'hidden:Strong Room')))))], use='fence', owner=owner, name=name, hours=(8, 20), wall='corr', roof='shed', wear=0.8, sign=('painted', name.upper()), lamps='work', plinth=0.1)
    cut = B(10, 10, [(U, X((-1, 'garage:Cutting Shed')))], entry=dict(kind='barn'), use='garage', wall='corr', roof='gable', wear=0.8, lamps='work', name='Cutting Shed', back_kind='barn')
    yard = [('car_wreck', 10.5, -9, 40), ('car_wreck', 5, -9.4, 95), ('car_wreck', 0.4, -9.2, 10), ('car_wreck_stack', -4.6, -9, 80), ('scrap_heap', -10.6, -9, 0), ('scrap_heap', 2.5, -2, 60), ('tyre_stack', 10, 1.5, 0), ('oil_drum', 2.8, 6, 0), ('oil_drum', 2.8, 7, 0), ('crane_hand', -7, -3.4, 0)]
    return dict(parts=[('', 8, 7.5, 0, office), ('cutting_shed', -7, 6.5, 0, cut)], yard=yard)


# --- Joplin ---------------------------------------------------------------------------------------------------------------------
def joplin_hideout(lot):
    """The garage apartment: two car bays below, five rooms above, stair inside behind the bays."""
    w, d = 10, 12.5
    ground = X((-1, Y((-1, 'garage:Bay One'), (-1, 'garage:Bay Two'))), (5, Y((2.5, 'stairf'), (-1, 'storage:Coal and Tools'))))
    above = X((-1, Y((-1.2, 'living'), (-1, 'bed:Clyde and Bonnie'))), (1.25, 'hall'), (5, Y((2.5, 'stairf'), (-1, X((-1, 'kitchen'), (2.5, 'bath'))), (-1, 'bed:Buck and Blanche'))))
    h = B(w, d, [(U, ground), (H, above)], entry=[dict(room='Bay One', kind='garage'), dict(room='Bay Two', kind='garage')], doors=[('Bay One', 'Bay Two', dict(kind='arch')), ('Bay One', 'stair', {})], owner='ada_pruitt', use='safehouse', name='Joplin Garage Apartment', wall='stone', roof='hip', lamps='home', shopfront=False, window='w4', plinth=0.05, chimney=True)
    return dict(parts=[('', -2, 0, 0, h)], yard=[('retaining_wall', -10.5, 0, 0), ('trash_can', 5.4, 5.8, 0), ('trash_can', 5.4, 6.6, 0), ('laundry_line', -9.3, -5, 90)])


def joplin_saloon(lot):
    w, d = fit(lot['w'], 15), fit(lot['d'], 20)
    ground = X((-1, 'bar:House of Lords'), (2.5, Y((-1, 'stage'), (-1, 'hall:back stairs'), (2.5, 'wc'))), rear(Y((-1, 'kitchen:restaurant'), (3.75, 'office:Ruby Lamar'))))
    above = X((-1, 'casino:Gaming Room'), (1.25, 'hall'), rear(Y((-1, 'office:Miners Union'), (-1, 'store'))))
    top = rooming(w, None)
    return B(w, d, [(G, ground), (U, above), (U, top)], cellar=(2.8, X((-1, 'cellar'), rear('hidden:Whisky Cellar'))), entry=dict(kind='double'), owner='ruby_lamar', use='speakeasy', hours=(15, 4), lamps='bar', wall='brick', brick='brick_red', parapet='cornice_grand', sign=('blade_neon', 'HOUSE OF LORDS'),
             doors=[('House of Lords', 'stage', dict(kind='arch'))], awning=True, fire_escape=True)


def depot(w, d, name, **more):
    ground = X((-1, Y((-1.4, 'waiting'), (-1, 'office:Agent'), (-1, 'storage:Freight Room'))), (3.75, Y((2.5, 'wc'), (-1, 'hall:platform hall'), (-1, 'back:Baggage'))))
    return B(w, d, [(U, ground)], **{**dict(entry=[dict(room='waiting', kind='double'), dict(room='Freight Room', kind='dock')], use='train_station', name=name, hours=(5, 23), lamps='always', wall='brick', brick='brick_red', roof='hip', eaves=True, sign=('board', name.upper()), shopfront=False, phone_line=True, back_kind='double',
                                       doors=[('waiting', 'platform hall', dict(optional=True))]), **more})


# --- places in the countryside ----------------------------------------------------------------------------------------------------
def police(w, d, name, cells=2, **more):
    ground = X((-1, Y((-1.4, 'guard:Front Desk'), (-1, 'office:Chief'))), (1.25, 'hall'), (5, Y((2.5, 'stairf'), *[(-1, 'cell')] * cells, (2.5, 'armoury'))))
    floors = [(U, ground), (U, X((-1, Y((-1, 'classroom:Muster Room'), (-1, 'office:Records'))), (1.25, 'hall'), rear(Y((-1, 'bunk:cots'), (2.5, 'bath')))))]
    return B(w, d, floors, **{**dict(entry=dict(room='Front Desk'), use='police', name=name, lamps='always', wall='brick', brick='brick_brown', roof='flat', parapet='plain', sign=('board', name.upper()), shopfront=False, bars=True, phone_line=True, back=False, doors=[('hall', 'armoury', dict(kind='steel', locked=True, optional=True))]), **more})


def farm(seed, owner=None, name='Farm', wear=0.4, dead=False, extra=(), lot=None, **house):
    """House, barn, windmill, coop and yard. The house looks at the road."""
    rnd = seeded('farm', seed)
    s = rnd.choice([-1, 1])
    if lot and (lot['w'] < 44 or lot['d'] < 40):
        # Everything close together, the barn behind the house.
        f, r, side = lot['d'] / 2, -lot['d'] / 2, lot['w'] / 2
        parts = [('', f - 0.6 - 2.5 - 5, 0, 0, farmhouse(owner=owner, name=name, wear=wear, lamps='off' if dead else 'home', **house)), ('barn', r + 4.5, -s * (side - 3.9), 0, barn(7.5, 8.75, wear=min(1, wear + 0.15), name=name + ' barn')), ('privy', r + 1, s * (side - 0.8), 0, privy())]
        yard = [('windmill', r + 7.4, s * (side - 1.6), 0), ('water_trough', r + 7.4, s * (side - 4.4), 0), ('chicken_coop', r + 3.4, s * (side - 3.2), 0), ('wood_pile', f - 8, s * (side - 2.6), 90), ('mailbox', f - 0.5, 1.8, 0)]
        if dead:
            yard += [('dust_drift_wall', f - 8, s * 4.5, 90), ('dust_drift_wall', r + 4.5, -s * (side - 0.2), 90), ('plough_buried', f - 1.5, -s * (side - 2), 0)]
        else:
            yard += [('picket_fence', f - 0.3, y, 0) for y in (-side + 1.4, -side + 3.9, side - 3.9, side - 1.4)]
        return dict(parts=parts, yard=yard + list(extra))
    parts = [('', 9, s * 8, 0, farmhouse(owner=owner, name=name, wear=wear, lamps='off' if dead else 'home', **house)), ('barn', -11, -s * 9, 0, barn(wear=min(1, wear + 0.15), name=name + ' barn')), ('smokehouse', -3, s * 16.5, 0, shed(3.75, 3.75, name='Smokehouse')), ('privy', -8, s * 14, 0, privy())]
    yard = [('windmill', -14, s * 6, 0), ('water_trough', -11, s * 6.5, 90), ('chicken_coop', -13.5, s * 13.5, 0), ('wagon_old', 6, -s * 9, 30), ('wood_pile', 1, s * 11.5, 0), ('mailbox', 21, 1.6, 0), ('laundry_line', 0.8, s * 5.5, 90)]
    if dead:
        yard = [y for y in yard if y[0] != 'laundry_line'] + [('dust_drift_wall', 14.7, s * 8, 0), ('dust_drift_wall', -11, -s * 14.8, 90), ('plough_buried', 4, -s * 12, 0), ('fence_buried', 18, -s * 10, 0), ('fence_buried', 18, -s * 14, 0)]
    else:
        yard += [('fence_rail', 18, -s * y, 0) for y in (5, 8, 11, 14, 17)]
    return dict(parts=parts, yard=yard + list(extra))


def court(name, n, **more):
    """Tourist cabins round a drive, with the office at the road."""
    parts = [('', 14, -14, 0, B(7.5, 7.5, [(H, X((-1, 'lobby:Office'), (3.75, Y((-1, 'bed:Manager'), (2.5, 'bath')))))], name=name, use='motel', wall='brick', brick='brick_red', roof='hip', sign=('neon', name.upper()), lamps='always', plinth=0.3, canopy=True))]
    for i in range(n):
        side = i % 2
        k = i // 2
        parts.append(('cabin%d' % (i + 1), 3 - k * 9.5, 15 if side else -15, -90 if side else 90, B(5, 7.5, [(H, X((-1, 'bed'), (2.5, Y((-1, 'kitchen'), (2.5, 'bath')))))], name='Cabin %d' % (i + 1), use='motel', wall='brick', brick='brick_red', roof='gable', lamps='home', plinth=0.3, back=False)))
    return dict(parts=parts, yard=[('neon_sign_post', 20, -5, 0), ('oil_drum', -2, -9.6, 0), ('garden_bench', 8, 9, 180), ('fuel_pump_visible', 19, -14, 0), ('fuel_pump_visible', 19, -16.4, 0)] + list(more.get('yard', ())))


def hangar(w, d, name, **more):
    return B(w, d, [(G, X((-1, 'garage:Hangar'), (3.75, Y((-1, 'work:Engine Shop'), (3.75, 'office')))))], **{**dict(entry=[dict(kind='barn', at=0.3), dict(kind='barn', at=0.7)], use='airfield', name=name, wall='corr', roof='gable', lamps='work', sign=('painted', name.upper()), shopfront=False, window='w3', plinth=0.05), **more})


def airfield(name, owner=None, town=''):
    office = B(8.75, 7.5, [(H, X((-1, Y((-1.4, 'waiting:Passengers'), (-1, 'office:Weather'))), (2.5, Y((-1, 'kitchen'), (2.5, 'wc')))))], owner=owner, name=name, use='airfield', wall='stucco', roof='flat', parapet='plain', sign=('board', name.upper()), lamps='always', plinth=0.2, phone_line=True)
    return dict(parts=[('', 18, -36, 0, office), ('hangar', 2, -8, 0, hangar(20, 17.5, (town or name) + ' Hangar', owner=owner)), ('hangar2', 2, 20, 0, hangar(15, 15, 'Hangar Two')), ('fuel_store', 2, -40, 0, shed(5, 5, 'store', wall='corr', name='Fuel Store'))],
                yard=[('biplane', 20, -8, 15), ('biplane', 18, 22, -25), ('windsock', 26, 40, 0), ('fuel_pump_visible', 14, -24, 0), ('oil_drum', 6, -34, 0), ('oil_drum', 6.8, -34.4, 0), ('beacon_tower', -20, 44, 0), ('bench_wood', 24, -36, 0)])


def eastham(lot):
    """The prison farm: gatehouse, the stone cell building, camp, warden's house, towers and wire."""
    block = X((3.75, Y((-1, 'guard:Turnkey'), (-1, 'office:Clerk'))), (-1, Y((-1, X(*[(-1, 'cell')] * 6)), (3.75, 'cellblock:Tier One'), (-1, X(*[(-1, 'cell')] * 6)))), (5, Y((2.5, 'stairf'), (-1, 'bath:Washroom'), (-1, 'armoury'))))
    block2 = X((3.75, Y((-1, 'ward:Infirmary'), (-1, 'store'))), (-1, Y((-1, X(*[(-1, 'cell')] * 6)), (3.75, 'cellblock:Tier Two'), (-1, X(*[(-1, 'cell')] * 6)))), (5, Y((2.5, 'stairf'), (-1, 'store'))))
    main = B(15, 25, [(U, block), (U, block2)], entry=dict(room='Turnkey', kind='double'), use='prison', name='Eastham Cell House', doors=[('Turnkey', 'Tier One', dict(kind='steel', locked=True, at=0.8)), ('Tier One', 'Washroom', dict(kind='steel')), ('Washroom', 'stair', {}), ('Tier One', 'armoury', dict(kind='steel', locked=True, optional=True))], wall='brick', brick='brick_brown', roof='flat',
             parapet='plain', lamps='always', shopfront=False, bars=True, window='bars', window_back='bars', back=False, sign=('carved', 'EASTHAM STATE FARM'), flag=True, phone_line=True)
    warden = bungalow(10, 11.25, owner='cole_sutter', name="Warden's House", tint='white')
    mess = B(10, 15, [(H, X((-1, 'dining:Mess Hall'), (3.75, Y((-1, 'kitchen:restaurant'), (-1, 'pantry')))))], name='Mess Hall', use='prison', wall='clap', roof='gable', lamps='always', plinth=0.3)
    guards = B(8.75, 12.5, [(H, X((-1, 'bunk:Guards'), (3.75, Y((-1, 'dressing'), (2.5, 'bath')))))], name='Guard Barracks', use='prison', wall='clap', roof='gable', lamps='always', plinth=0.3)
    stable = barn(10, 15, name='Mule Barn')
    wire = []
    for i in range(-8, 9):
        if abs(i) > 0:
            wire.append(('prison_fence', 38, i * 5.6, 0))
        wire.append(('prison_fence', -42, i * 5.6, 0))
    for i in range(-6, 8):
        wire += [('prison_fence', -2 + i * 5.6 - 2.0, -47.6, 90), ('prison_fence', -2 + i * 5.6 - 2.0, 47.6, 90)]
    return dict(parts=[('', 2, -12, 0, main), ('warden', 46, -30, 0, warden), ('mess', 6, 14, 0, mess), ('guards', 26, 34, 0, guards), ('mule_barn', -28, 28, 0, stable), ('tool_store', -28, -32, 0, warehouse(10, 12.5, goods='tools', wall='shack', roof='gable', name='Tool House'))],
                yard=wire + [('guard_tower', 36, -45, 0), ('guard_tower', 36, 45, 0), ('guard_tower', -40, -45, 0), ('guard_tower', -40, 45, 0), ('prison_gate', 38, 0, 0), ('bell_post', 20, 8, 0), ('water_tower_small', -20, 0, 0), ('wood_pile', -14, 36, 0), ('dog_pen', 28, -40, 0), ('wagon_old', -20, 14, 40)])


def grain(lot):
    elevator = B(12.5, 17.5, [(G, X((-1, Y((-1, 'work:Scale Floor'), (-1, 'barn:Drive-through'))), (5, Y((2.5, 'stairf'), (-1, 'store:Boot Pit'))))), (G, X((-1, 'warehouse:Distributing Floor'), (5, Y((2.5, 'stairf'), (-1, 'store'))))), (U, X((-1, 'warehouse:Head House'), (5, Y((2.5, 'stairf'), (-1, 'closet'), (2.5, 'ladder')))))],
                 entry=[dict(room='Drive-through', kind='barn'), dict(room='Scale Floor')], use='grain', name='Santa Fe Grain Elevator', wall='corr', roof='gable', lamps='work', shopfront=False, sign=('painted', 'SANTA FE GRAIN'), silos=6, plinth=0.1)
    office = B(6.25, 7.5, [(H, X((-1, 'office:Grain Buyer'), (2.5, 'store')))], name='Scale House', use='office', wall='clap', roof='gable', lamps='shop', plinth=0.3)
    return dict(parts=[('', -6, -2, 0, elevator), ('scale_house', 14, -14, 0, office), ('seed_store', -8, 21, 0, warehouse(10, 15, goods='grain', wall='corr', roof='gable', name='Seed Store'))], yard=[('truck_scale', 15, -3, 0), ('grain_heap', 8, 12, 0), ('wagon_old', 17, 8, 70), ('oil_drum', 9, -20, 0), ('silo_steel', -17, -14, 0), ('silo_steel', -17, -20, 0)])


def mine(lot):
    head = B(10, 12.5, [(G, X((-1, 'work:Hoist House'), (3.75, Y((-1, 'office:Mine Captain'), (2.5, 'ladder'))))), ], cellar=(3.0, X((-1, 'tunnel:Shaft Station'), (3.75, Y((-1, 'store:Powder Magazine'), (2.5, 'ladder'))))), entry=dict(kind='dock'), use='mine', name='Lead & Zinc Mine', wall='corr', roof='gable', lamps='work', shopfront=False,
             sign=('painted', 'COMMERCE LEAD & ZINC'), plinth=0.1)
    change = B(8.75, 12.5, [(H, X((-1, 'dressing:Change House'), (3.75, Y((-1, 'bath'), (-1, 'surgery:First Aid')))))], name='Change House', use='mine', wall='clap', roof='gable', lamps='always', plinth=0.3)
    mill = warehouse(15, 17.5, goods='cement', wall='corr', roof='gable', name='Ore Mill')
    return dict(parts=[('', 4, -6, 0, head), ('change_house', 16, 18, 0, change), ('mill', -18, 14, 0, mill), ('pay_office', 23, -22, 0, B(6.25, 7.5, [(H, X((-1, 'waiting:Pay Window'), (3.75, 'vault:Pay Office')))], doors=[('Pay Window', 'Pay Office', dict(kind='steel', locked=True))], name='Pay Office', use='mine', wall='brick', brick='brick_brown', roof='flat', parapet='plain', bars=True, lamps='shop', back=False))],
                yard=[('headframe', -8, -6, 0), ('chat_pile', -22, -18, 0), ('mine_cart', 14, 2, 90), ('mine_cart', 14, 5, 90), ('rail_narrow', 13.5, 3, 90), ('timber_stack', 24, 6, 0), ('oil_drum', 13, -13, 0), ('crate_stack', 24, 0, 0)])


def oilfield(lot):
    parts = [('', 34, -30, 0, B(8.75, 10, [(H, X((-1, Y((-1, 'office:Jack Rusk'), (-1, 'waiting:Lease Hounds'))), (3.75, Y((-1, 'bed'), (-1, 'records')))))], owner='jack_rusk', use='oilfield', name='Rusk Lease Office', wall='clap', roof='gable', sign=('board', 'RUSK OIL LEASES'), lamps='always', plinth=0.4, phone_line=True)),
             ('bunkhouse', 30, 6, 0, B(7.5, 15, [(H, X((-1, 'bunk:Roughnecks'), (3.75, 'kitchen')))], name='Bunkhouse', use='home', wall='shack', roof='gable', lamps='home', wear=0.6, plinth=0.3)), ('tool_house', 4, 38, 0, warehouse(10, 12.5, goods='tools', wall='corr', roof='gable', name='Tool House')),
             ('cook_tent', 30, 27, 0, B(7.5, 10, [(H, X((-1, 'cafe:Cook Shack'), (3.75, 'kitchen:restaurant')))], name='Cook Shack', use='cafe', wall='shack', roof='shed', hours=(4, 22), lamps='bar', wear=0.6, plinth=0.2))]
    yard = [('oil_derrick', x, y, 0) for x, y in ((8, -40), (-14, -32), (-34, -42), (-10, -6), (-36, -10), (-30, 18), (-12, 22), (-38, 42))]
    yard += [('pump_jack', 10, -8, 0), ('pump_jack', -20, 40, 90), ('oil_tank_wood', 16, 44, 0), ('oil_tank_wood', -2, 8, 0), ('pipe_stack', 18, -12, 0), ('pipe_stack', 18, -16, 0), ('mud_pit', -22, -18, 0), ('boiler_steam', 2, -24, 0), ('oil_drum', 24, -16, 0), ('gas_flare', -44, 26, 0)]
    return dict(parts=parts, yard=yard)


def docks(lot):
    shed_ = warehouse(15, 22.5, goods='cotton', wall='corr', roof='gable', name='Red River Docks', sign=('painted', 'RED RIVER FREIGHT'))
    return dict(parts=[('', 4, -8.5, 0, shed_), ('office', 11, 9.5, 0, B(6.25, 7.5, [(H, X((-1, 'office:Harbour Office'), (2.5, 'store')))], name='Harbour Office', use='office', wall='clap', roof='gable', lamps='always', plinth=0.4)), ('ice_house', 0, 11, 0, warehouse(7.5, 10, goods='ice', wall='brick', brick='brick_white', roof='flat', name='Ice House'))],
                yard=[('cotton_bale', -9.5, -13, 0), ('cotton_bale', -9.5, -11, 0), ('cotton_bale', -9.5, -9, 0), ('crate_stack', -10, 2, 0), ('barrel', -8.8, 5, 0), ('dock_pier', -17, 0, 0), ('crane_hand', -11, 9, 0), ('rowboat', -21, 12, 80), ('mooring_post', -12.6, -4, 0), ('mooring_post', -12.6, 6, 0), ('net_rack', -9, 15, 0)])


def tabernacle(lot):
    return dict(parts=[('', 0, 0, 0, church(12.5, 22.5, cellar='Storm Cellar', wall='shack', steeple=False, name='Prairie Tabernacle', owner='josiah_pike', roof='gable', wear=0.6, sign=('board', 'PRAIRIE TABERNACLE'), cross=True, power=False, entry=dict(room='vestibule', kind='barn')))], yard=[('dust_drift_wall', 3, 7.6, 90), ('bench_wood', 12.8, -5, 0), ('bell_post', 13, 6, 0)])


def ghost_town(lot):
    rnd = seeded('ghost')
    kw = dict(power=False, wear=1.0, lamps='off', roof='shed', false_front=True, wall='shack')
    row = [('', -30, 'bar:Silver Dollar', 10, 12.5, 'SALOON', 'Old Calico Saloon'), ('assay', -17, 'office:Assay Office', 7.5, 10, 'ASSAY', 'Assay Office'), ('store', -4, 'shop:general', 8.75, 12.5, 'DRY GOODS', 'Calico Store')]
    parts = [(i, 10, y, 0, B(w, d, [(U, X((-1, room), (3.75, 'back')))], name=n, use='ruin', sign=('painted', s), porch=2.5, plinth=0.3, **kw)) for i, y, room, w, d, s, n in row]
    parts += [('hotel', 12, 13, 0, {**foursquare(10, 11.25), **kw, 'roof': 'gable', 'name': 'Calico Hotel', 'use': 'ruin', 'sign': ('painted', 'HOTEL')}), ('church', -18, 26, 0, church(7.5, 15, wear=1.0, power=False, lamps='off', wall='shack', name='Roofless Church', broken_roof=True)), ('smithy', -16, -24, 0, B(7.5, 7.5, [(H, 'work:Smithy')], name='Smithy', use='ruin', entry=dict(kind='barn'), back=False, **kw)),
              ('jail', -18, 0, 0, B(6.25, 7.5, [(H, X((-1, 'guard:Marshal'), (3.75, Y((-1, 'cell'), (-1, 'cell')))))], name='Old Jail', use='ruin', wall='stone', roof='flat', parapet='plain', power=False, wear=0.9, lamps='off', bars=True, back=False)), ('livery', 12, 30, 0, barn(10, 12.5, name='Livery', wear=1.0))]
    yard = [('wagon_old', 25, -18, 20), ('water_trough', 21, -8, 90), ('hitching_rail', 20.5, -30, 0), ('hitching_rail', 20.5, 6, 0), ('grave_marker', -28, 22, 0), ('grave_marker', -28, 24, 5), ('grave_marker', -29.5, 23, -8), ('dust_drift_wall', 1.4, -30, 180), ('dead_tree', -6, -12, 0), ('well', -3, 10, 0), ('tumbleweed', 24, rnd.randint(-10, 10), 0)]
    return dict(parts=parts, yard=yard)


def ranch(lot):
    f = dict(name='Double R Ranch', use='ranch')
    main = B(17.5, 11.25, [(H, X((-1, Y((-1, 'living:Great Room'), (2.5, 'hall:front hall'), (-1, 'dining'))), (1.25, 'hall:long hall'), (-1, Y((-1, 'bed:Ranch Owner'), (2.5, 'bath'), (-1, 'bed'), (-1, 'kitchen')))))], entry=dict(room='front hall'), wall='stucco', roof='hip', porch=2.5, lamps='home', plinth=0.45, chimney=True, **f)
    return dict(parts=[('', 17.5, 18, 0, main), ('bunkhouse', 16, -14, 0, B(7.5, 15, [(H, X((-1, 'bunk:Ranch Hands'), (3.75, 'kitchen')))], name='Bunkhouse', use='home', wall='shack', roof='gable', lamps='home', power=False, plinth=0.3)), ('barn', -16, 24, 0, barn(12.5, 17.5, name='Horse Barn')), ('hay_barn', -18, -24, 0, barn(10, 15, name='Hay Barn')), ('smithy', -8, 4, 0, shed(5, 6.25, 'work:Smithy', name='Smithy', entry=dict(kind='barn', at=0.0)))],
                yard=[('ranch_gate', 29, 4, 0), ('windmill', -27, 2, 0), ('water_tank_stock', -24, 6, 0), ('corral_panel', -2, -26, 0), ('corral_panel', -2, -22, 0), ('corral_panel', 4, -29, 90), ('corral_panel', 4, -19, 90), ('cattle_chute', 5, -24.5, 0), ('hitching_rail', 24, 5.6, 0), ('fence_rail', 29, 9, 0), ('fence_rail', 29, 12, 0), ('fence_rail', 29, -2, 0), ('fence_rail', 29, -5, 0), ('wagon_old', 2, 14, 100)])


def lumber(lot):
    mill = B(15, 22.5, [(G, X((-1, 'warehouse:saw'), (3.75, Y((-1, 'work:Filing Room'), (-1, 'office')))))], entry=[dict(kind='barn', at=0.5)], back_kind='barn', use='mill', name='Piney Woods Lumber Mill', wall='shack', roof='gable', lamps='work', sign=('painted', 'PINEY WOODS LUMBER'), shopfront=False, wear=0.5, plinth=0.1)
    return dict(parts=[('', 0, -8, 0, mill), ('commissary', 15, 13, 0, shop(7.5, 10, 'shop:general', 1, name='Company Store', wall='clap', roof='gable', use='store', hours=(6, 20), sign=('board', 'COMMISSARY'), ground_height=U)), ('bunkhouse', -13, 15, 0, B(7.5, 12.5, [(H, X((-1, 'bunk'), (2.5, 'store')))], name='Loggers Bunkhouse', use='home', wall='shack', roof='gable', lamps='home', power=False, plinth=0.3))],
                yard=[('log_pile', 17, -8, 0), ('log_pile', 17, -14, 0), ('timber_stack', 3, 5, 0), ('timber_stack', -4, 5, 0), ('sawdust_heap', -16, -8, 0), ('boiler_steam', -9, -18.5, 0), ('burner_teepee', -20, 1, 0)])


def cement(lot):
    kiln = B(20, 15, [(G, X((-1, 'warehouse:cement'), (5, Y((2.5, 'stairf'), (-1, 'work:Kiln Control'), (3.75, 'office:Foreman'))))), (G, X((-1, 'warehouse:Conveyor Floor'), (5, Y((2.5, 'stairf'), (-1, 'store')))))], entry=[dict(kind='dock', at=0.15), dict(at=0.6)], use='mill', name='Trinity Cement Works', cellar=(3.0, X((-1, 'cellar:Kiln Cellar'), (5, Y((2.5, 'stairf'), (-1, 'store'))))), wall='corr', roof='gable', lamps='always', sign=('painted', 'TRINITY PORTLAND CEMENT'), shopfront=False, window='w3', plinth=0.1)
    return dict(parts=[('', 2, -10, 0, kiln), ('gate_office', 18, 14, 0, B(6.25, 7.5, [(H, X((-1, 'office:Pay Office'), (2.5, Y((-1, 'guard'), (2.5, 'wc')))))], name='Gate Office', use='office', wall='brick', brick='brick_white', roof='flat', parapet='plain', lamps='always', bars=True)), ('bag_store', -8, 14, 0, warehouse(10, 12.5, goods='cement', wall='corr', roof='gable', name='Bag Store'))],
                yard=[('kiln_rotary', -13, -8, 90), ('smokestack', -17, -18, 0), ('silo_concrete', -18, 2, 0), ('silo_concrete', -18, 9.5, 0), ('sack_stack', 4, 5.5, 0), ('rail_narrow', 13.5, -4, 0), ('mine_cart', 13.5, 1, 0)])


def quarry(lot):
    return dict(parts=[('', 8, -10, 0, B(6.25, 7.5, [(H, X((-1, 'office:Quarry Office'), (2.5, 'store')))], use='quarry', name='Reddings Mill Quarry', wall='shack', roof='shed', lamps='shop', sign=('painted', 'REDDINGS MILL STONE'), plinth=0.2)), ('powder_house', -10, 11, 0, B(3.75, 3.75, [(H, 'vault:Powder House')], use='quarry', name='Powder House', wall='stone', roof='flat', parapet='plain', lamps='off', back=False, entry=dict(kind='steel', locked=True), power=False)), ('crusher', -5.6, -8.2, 0, warehouse(10, 12.5, goods='stone', wall='corr', roof='shed', name='Crusher House'))],
                yard=[('crane_derrick', 0, 6, 0), ('stone_blocks', 6, 11, 0), ('stone_blocks', 9.5, 5, 40), ('stone_blocks', -5, 12, 0), ('mine_cart', 10, -2.5, 0), ('oil_drum', 3.2, -9, 0), ('timber_stack', -9, 3, 90)])


def bathhouse(lot):
    w, d = fit(lot['w'], 35), fit(lot['d'], 25)
    ground = X((6.25, Y((-1, 'living:Sun Porch'), (7.5, 'lobby'), (-1, 'cafe:Tea Room'))), (-1, Y((-1, 'bathhouse:Men'), (7.5, 'bathhouse:Plunge'), (-1, 'bathhouse:Women'))), (1.25, 'hall'), (5, Y((2.5, 'stairf'), (-1, 'dressing:Lockers'), (-1, 'kitchen:restaurant'), (3.75, 'back'))))
    above = X((6.25, Y((-1, 'bed'), (-1, 'bed'), (7.5, 'gym:Gymnasium'), (-1, 'bed'), (-1, 'bed'))), (-1, Y((-1, 'classroom:Lecture Hall'), (7.5, 'landing'), (-1, 'living:Smoking Room'))), (1.25, 'hall'), (5, Y((2.5, 'stairf'), (-1, 'bed'), (-1, 'bed'), (-1, 'bath'))))
    return B(w, d, [(G, ground), (U, above)], cellar=(2.8, X((-1, 'cellar:Spring Pipes'), (1.25, 'hall:cellar passage'), (5, Y((2.5, 'stairf'), (-1, 'casino:Back Room'), (3.75, 'store'))))), entry=dict(room='lobby', kind='double'), use='bathhouse', name='Hot Springs Bathhouse', wall='stucco', roof='flat', parapet='cornice', columns=True, grand=True, shopfront=False,
             lamps='always', sign=('carved', 'HOT SPRINGS BATHS'), awning=True, phone_line=True)


def racetrack(lot):
    stand = B(30, 10, [(U, X((-1, 'waiting:Under the Stand'), (3.75, Y((-1, 'booth:tickets'), (-1, 'office:Betting Office'), (-1, 'bar:Fair Bar'), (2.5, 'wc')))))], use='racetrack', name='County Fairground', wall='shack', roof='shed', lamps='shop', sign=('painted', 'COUNTY FAIR'), grandstand=True, shopfront=False, plinth=0.1, tint='white_old')
    hall = B(12.5, 17.5, [(U, X((-1, 'floor:Exhibition Hall'), (3.75, Y((-1, 'store'), (-1, 'kitchen')))))], use='racetrack', name='Exhibition Hall', wall='clap', roof='gable', entry=dict(kind='barn'), lamps='shop', shopfront=False, plinth=0.2)
    return dict(parts=[('', 14, 14, 0, stand), ('hall', 14, -22, 0, hall), ('stables', -24, -26, 0, B(10, 17.5, [(U, 'stable:Race Stables')], name='Race Stables', use='stable', wall='shack', roof='gable', entry=dict(kind='barn'), back_kind='barn', lamps='off', power=False, plinth=0.05))],
                yard=[('ferris_wheel', -20, 32, 0), ('carousel', -4, -40, 0), ('market_stall', 28, -8, 0), ('market_stall', 28, -3, 0), ('market_stall', 28, 2, 0), ('fence_rail', -2, 8, 0), ('fence_rail', -2, 12, 0), ('fence_rail', -2, 16, 0), ('fence_rail', -2, 20, 0), ('flag_pole', 32, 14, 0), ('ticket_booth', 34, -12, 0)])


def plantation(lot):
    m = mansion(20, 17.5, name='Belle Rive House', wall='clap', tint='white_old', wear=0.55, columns=True, porch=3.75, power=False, use='house')
    return dict(parts=[('', 4, 0, 0, m), ('kitchen_house', -16, 14, 0, cabin(name='Old Kitchen')), ('carriage_house', -18, -14, 0, barn(10, 12.5, name='Carriage House', tint='white_old'))] + [('quarters%d' % i, -25, -2 + i * 7.5 - 4, 0, shack(5, 6.25, None, name='Cabin', wear=0.95, lamps='off', back=False)) for i in range(2)],
                yard=[('gate_post', 27, -2.4, 0), ('gate_post', 27, 2.4, 0), ('iron_fence', 27, -5, 0), ('iron_fence', 27, -8, 0), ('iron_fence', 27, 5, 0), ('iron_fence', 27, 8, 0), ('fountain', 21, 0, 0), ('well', -10, 6, 0), ('grave_marker', -8, -24, 0), ('grave_marker', -8, -22.5, 6), ('garden_bench', 18, 9, 200)])


def radio_station(lot):
    w = B(12.5, 12.5, [(U, X((-1, Y((-1, 'lobby:Reception'), (-1, 'office:Doctor Bramley'))), (1.25, 'hall'), (5, Y((-1, 'radio:Studio A'), (-1, 'radio:Transmitter Room'), (2.5, 'wc')))))], use='radio', name='Border Radio Station', wall='stucco', roof='flat', parapet='plain', lamps='always', sign=('neon', 'BORDER RADIO'), roof_sign='ON THE AIR', shopfront=False, plinth=0.2, phone_line=True)
    return dict(parts=[('', 8, 0, 0, w), ('generator', -8, -12, 0, shed(5, 6.25, 'work:Generator', wall='corr', name='Generator House', lamps='always', power=True))], yard=[('radio_mast', -9, 6, 0), ('guy_anchor', -14, 14, 0), ('guy_anchor', -14, -2, 0), ('guy_anchor', 0.5, 14, 0), ('oil_drum', -3.6, -12, 0), ('bench_wood', 14.7, 3, 0)])


def hoover(lot):
    rnd = seeded('hoover')
    parts = []
    for i in range(12):
        r, c = i // 4, i % 4
        parts.append(('shanty%d' % (i + 1), 15 - r * 15 + rnd.uniform(-1, 1), -19 + c * 12.5 + rnd.uniform(-1.5, 1.5), rnd.choice([0, 0, 90, -90]) + rnd.randint(-6, 6), shack(rnd.choice([3.75, 5]), rnd.choice([5, 5, 6.25]), rnd, name='Shanty', back=False, wear=1.0, wall=rnd.choice(['shack', 'corr']))))
    parts[0] = ('', parts[0][1], parts[0][2], 0, {**parts[0][4], 'name': 'Riverbank Hooverville', 'use': 'camp'})
    return dict(parts=parts, yard=[('campfire', 8, -16, 0), ('campfire', -8, 0, 0), ('campfire', 8, 13, 0), ('campfire', -8, -22, 0), ('laundry_line', 8, 0, 90), ('laundry_line', -7, 14, 90), ('washtub_yard', 9, -8, 0), ('jalopy_camp', 8, 23, 90), ('jalopy_camp', -8, 23, 20), ('water_barrel', 19.6, -12, 0), ('oil_drum', 7, -20, 0), ('soup_table', 8.5, 8, 90)])


def relief(lot):
    office = B(10, 10, [(H, X((-1, Y((-1, 'waiting:Relief Desk'), (-1, 'surgery:June Hadley'))), (3.75, Y((-1, 'store:Relief Stores'), (-1, 'kitchen:restaurant')))))], owner='june_hadley', use='camp', name='Migrant Relief Camp', wall='clap', tint='white_old', roof='gable', lamps='always', sign=('board', 'RELIEF OFFICE'), plinth=0.4)
    tents = [(n, x - 9, y, r) for n, x, y, r in camp_tents(8, 3, 8.2, 1.5, 'relief', kinds=('tent_wall', 'tent_wall', 'jalopy_camp'))]
    return dict(parts=[('', 18.5, -20, 0, office), ('washhouse', 18.5, 6, 0, B(7.5, 7.5, [(H, X((-1, 'dressing:Laundry'), (-1, Y((-1, 'bath'), (-1, 'bath')))))], name='Wash House', use='camp', wall='shack', roof='shed', lamps='always', plinth=0.2))], yard=tents + [('soup_table', 20, 17, 0), ('water_barrel', 20, -3, 0), ('flag_pole', 23, -11, 0), ('laundry_line', 12.5, 28, 0)])


def revival(lot):
    return dict(parts=[('', 16, -16, 0, shack(5, 7.5, None, name='Revival Tent Ground', use='camp', back=False))], yard=[('tent_revival', -4, 0, 0), ('tent_wall', 14, 16, 0), ('tent_wall', 6, 20, 0), ('campfire', 18, 8, 0), ('wagon_old', 14, -5, 60), ('banner_post', 22, 0, 0), ('water_barrel', 10, 14, 0)] + [('bench_wood', 22, y, 180) for y in (-12, -8, 6)])


def dexfield(lot):
    return dict(parts=[('', 12, -8, 0, B(7.5, 7.5, [(H, X((-1, 'shop:general'), (2.5, 'store')))], name='Dexfield Park', use='camp', wall='shack', roof='gable', hours=(8, 20), lamps='shop', sign=('painted', 'DEXFIELD PARK'), porch=2.5, plinth=0.3, wear=0.7)), ('pavilion_store', -14, 12, 0, shed(5, 5, name='Boat Store'))],
                yard=camp_tents(3, 1, 9, 3, 'dex', kinds=('tent_wall', 'tent_lean')) + [('picnic_table', 6, 12, 20), ('picnic_table', 1, 16, -15), ('swing_frame', -7, -13, 0), ('merry_go_round', -15, -10, 0), ('log_bench', -4, 4, 0)])


def dance_platform(lot):
    return dict(parts=[('', -11, 0, 0, B(10, 7.5, [(H, X((2.5, 'stage:Bandstand'), (-1, Y((-1, 'bar:Lemonade Stand'), (-1, 'store')))))], entry=dict(kind='barn'), name='Stringtown Dance Platform', use='dancehall', wall='shack', roof='shed', hours=(18, 3), lamps='bar', plinth=0.6, wear=0.4))],
                yard=[('dance_platform', 1, 0, 0), ('string_lights', 1, -6, 90), ('string_lights', 1, 0, 90), ('string_lights', 1, 6, 90), ('bench_wood', 1, -8.4, 90), ('bench_wood', 1, 8.4, 270), ('barrel', -5.6, 9, 0), ('ticket_booth', 11.5, 5, 0), ('hitching_rail', 13, -8, 0)])


def lake(lot):
    return B(12.5, 12.5, [(H, X((-1, Y((-1, 'shop:general'), (-1, 'cafe:Lake Lunch'))), (3.75, Y((-1, 'garage:Boats'), (-1, 'kitchen:restaurant')))))], use='lake', name='White Rock Lake Boathouse', wall='clap', tint='white', roof='hip', porch=2.5, hours=(7, 22), lamps='bar', sign=('board', 'BOATS & BAIT'), back_kind='garage', plinth=0.4,
             yard=[('dock_pier', -17.4, 0, 0), ('rowboat', -15, 5, 80), ('rowboat', -15, -5, 100)])


def still(lot):
    return dict(parts=[('', -3, 3, 0, B(7.5, 7.5, [(H, X((-1, 'still:Still House'), (2.5, 'hidden:Whisky Cache')))], name='Ozark Moonshine Still', owner='granny_fitch', use='still', wall='shack', roof='shed', wear=0.9, lamps='home', power=False, entry=dict(kind='barn'), plinth=0.1)), ('cabin', 4, -6.7, 0, cabin(name="Granny Fitch's Cabin", owner='granny_fitch', wear=0.8))],
                yard=[('wood_pile', 3, 9.5, 0), ('barrel', 3.5, 5.5, 0), ('mash_barrels', 2.6, 1.0, 0), ('jug_row', 2.6, 2.8, 0), ('dog_house', 10.5, 3, 0), ('laundry_line', -4, -8, 0)])


def sharecroppers(lot):
    parts = []
    for i in range(6):
        parts.append(('' if i == 0 else 'cabin%d' % i, 9, -37.5 + i * 15, 0, {**(shotgun(10) if i % 2 else shack(5, 8.75, None)), 'wear': 0.85, 'name': 'Sharecropper Row' if i == 0 else 'Sharecropper Cabin %d' % (i + 1)}))
        parts.append(('privy%d' % i, -4, -35.4 + i * 15, 0, privy()))
    yard = []
    for i in range(6):
        y = -37.5 + i * 15
        yard += [(('washtub_yard', 'wood_pile', 'chicken_coop')[i % 3], 0.5, y + 1.0, 0), ('laundry_line', 2.0, y - 5, 90)]
    return dict(parts=parts, yard=yard + [('well', -9, 0, 0), ('cotton_wagon', -12, 14, 20), ('mule_post', -11, -14, 0)])


def cotton_gin(lot):
    g = B(15, 20, [(G, X((-1, 'warehouse:gin'), (5, Y((2.5, 'stairf'), (-1, 'work:Engine Room'), (3.75, 'office:Caldwell'))))), (U, X((-1, 'warehouse:Lint Room'), (5, Y((2.5, 'stairf'), (-1, 'store')))))], entry=dict(kind='barn', at=0.3), use='mill', name='Caldwell Cotton Gin', wall='corr', roof='gable', lamps='work', shopfront=False, sign=('painted', 'CALDWELL GIN CO.'), plinth=0.1)
    return dict(parts=[('', 2, -8, 0, g), ('seed_house', -8, 13, 0, warehouse(10, 12.5, goods='cotton', wall='corr', roof='gable', name='Seed House')), ('scale_house', 16, 8, 0, B(5, 6.25, [(H, 'office:Weigher')], name='Scale House', use='office', wall='clap', roof='gable', lamps='shop', back=False, plinth=0.3))], yard=[('cotton_wagon', 16, -2, 90), ('cotton_wagon', 17, -8, 80), ('cotton_bale', 0, 5, 0), ('cotton_bale', 0, 7, 0), ('truck_scale', 20, 8, 0), ('suction_pipe', 13.5, -14, 0)])


def trappers(lot):
    return dict(parts=[('', 0, 0, 0, cabin(name='Trapper Camp', owner='remy_thibodeaux', stilts=1.2, plinth=1.2, wear=0.7, use='camp')), ('smokehouse', -9, 9, 0, shed(3.75, 3.75, 'store:Hides', name='Skinning Shed'))], yard=[('dock_pier', -14, -5, 0), ('pirogue', -14, -1, 80), ('hide_frame', 6.5, 6, 0), ('hide_frame', 6.5, 8, 0), ('trap_rack', -4.5, 6.5, 0), ('campfire', 9, -4, 0), ('net_rack', -7, -8, 0)])


def crossing_store(name, owner=None, canopy=True, extra=(), **more):
    b = filling_station(name, owner=owner, canopy=canopy, **more)
    return dict(parts=[('', -1, 0, 0, b), ('privy', -9, 6.5, 0, privy())], yard=PUMPS + [('oil_drum', -1, 4.4, 0), ('bench_wood', 3.6, -2.4, 0)] + list(extra))


def slims_castle(lot):
    ground = X((-1, Y((-1.6, 'shop:general'), (-1, 'cafe:Lunch Counter'))), rear(Y((-1, 'kitchen:restaurant'), (2.5, 'wc'))))
    b = B(12.5, 12.5, [(U, ground), (H, X((-1, Y((-1, 'bed:Slim'), (-1, 'living'))), (1.25, 'hall'), rear(Y((-1, 'hidden:Bootleg Store'), (2.5, 'bath')))))], owner='slim_dawkins', use='store', name="Slim's Castle", wall='brick', brick='brick_red', roof='flat', parapet='crenel', canopy=True, hours=(6, 24), lamps='bar', sign=('neon', "SLIM'S CASTLE"), plinth=0.15, phone_line=True)
    return dict(parts=[('', -4, 0, 0, b)], yard=[(n, x + 1.0, y, r) for n, x, y, r in PUMPS[:2]] + [('oil_can_rack', 5.0, 5.6, 0), ('bench_wood', 3.2, -5.0, 0), ('icebox_yard', 3.2, 2.9, 0)])


def cave(lot):
    return dict(parts=[('', 2, 0, 0, shack(3.75, 5, None, name='Bluff Dweller Cave', use='cave', wear=1.0, lamps='off', back=False))], yard=[('campfire', -5, -3, 0), ('crate_stack', -6, 4, 0), ('log_bench', -6, -5.5, 0), ('lantern_post', 7, 3.5, 0)])


def jail(lot):
    return police(12.5, 13.75, 'Atoka County Jail', 2, wall='stone', brick='brick_brown')


NAMED = dict(
    dallas_bank=dallas_bank, dallas_station=dallas_station, dallas_police=dallas_police, dallas_hotel=dallas_hotel, dallas_cafe=dallas_cafe, dallas_paper=dallas_paper, dallas_theatre=dallas_theatre, dallas_guns=dallas_guns, dallas_tailor=dallas_tailor,
    dallas_garage=dallas_garage, dallas_speakeasy=dallas_speakeasy, dallas_pawn=dallas_pawn, dallas_armory=lambda l: armoury(fit(l['w'], 32.5), fit(l['d'], 28.75), 'State Guard Armory'), dallas_hospital=dallas_hospital, dallas_court=dallas_court, dallas_jazz=dallas_jazz,
    dallas_barber=dallas_barber, dallas_market=dallas_market, dallas_boxing=dallas_boxing, dallas_mansion=dallas_mansion,
    barrow_station=barrow_station, parker_house=parker_house, wd_camp=wd_camp,
    west_dallas_store=lambda l: shop(fit(l['w'] - 2, 10), fit(l['d'] - 4, 13.75), 'shop:grocery', 2, 'flat', cellar='cellar:Flour Cellar', owner='nell_ortega', hours=(6, 21), wall='clap', tint='green_old', roof='flat', false_front=True, sign=('painted', 'EAGLE FORD GROCERY'), porch=2.5, storey=H, ground_height=U, plinth=0.3, wear=0.5),
    west_dallas_church=lambda l: church(8.75, 20, name='Eagle Ford Chapel', owner='eli_greer', wear=0.4, sign=('board', 'EAGLE FORD CHAPEL')), west_dallas_scrap=lambda l: scrapyard('Cement City Scrapyard', 'tully_banks'),
    grapevine_store=lambda l: shop(fit(l['w'] - 2, 10), 15, 'shop:general', 2, 'flat', hours=(7, 19), wall='clap', tint='white_old', roof='gable', porch=2.5, storey=H, ground_height=U, plinth=0.4, sign=('painted', 'GENERAL STORE'), wear=0.4),
    grapevine_bank=lambda l: bank(12.5, 15, 'Home Bank of Grapevine', wall='brick', brick='brick_red'),
    eastham_farm=eastham, cotton_gin=cotton_gin, sharecropper_row=sharecroppers, kilgore_field=oilfield,
    huntsville_diner=lambda l: dict(parts=[('', 0, 0, 0, B(12.5, 10, [(H, X((-1, 'cafe:Trinity Bottoms'), (3.75, Y((-1, 'kitchen:restaurant'), (-1, 'store'), (2.5, 'wc')))))], use='cafe', name='Trinity Bottoms Diner', hours=(5, 24), wall='clap', tint='red', roof='gable', sign=('neon', 'EATS'), lamps='bar', plinth=0.4, porch=1.25)), ('privy', -9, 7, 0, privy())], yard=[('fuel_pump_visible', 9.4, 5, 0), ('trash_can', -6, -3, 0), ('oil_drum', -6, 0, 0)]),
    kilgore_saloon=lambda l: B(fit(l['w'], 20), fit(l['d'], 23.75), [(G, X((3.75, Y((-1, 'lobby:Hat Check'), (-1, 'bar:Front Bar'))), (-1, 'floor:Dance Hall'), (3.75, Y((-1, 'store'), (7.5, 'stage'), (-1, 'hall:backstage'))), (5, Y((2.5, 'stairf'), (-1, 'kitchen:restaurant'), (3.75, 'back'))))), (U, X((-1, Y((-1, 'casino'), (-1, 'casino:High Stakes'))), (1.25, 'hall'), rear(Y((-1, 'manager'), (2.5, 'bath')))))],
                              entry=dict(room='Hat Check', kind='double'), doors=[('Dance Hall', 'stage', dict(kind='arch', at=0.5)), ('Dance Hall', 'backstage', {}), ('store', 'stair', {}), ('stage', 'store', {}), ('Hat Check', 'Dance Hall', dict(kind='wide'))], use='speakeasy', name='Boomtown Dance Hall', hours=(16, 5), lamps='bar', wall='clap', tint='yellow_old', roof='flat', false_front=True, sign=('blade_neon', 'DANCE'), plinth=0.3, wear=0.5, shopfront=False),
    kilgore_bank=lambda l: bank(12.5, 16.25, 'Kilgore Drillers Bank', 2, wall='brick', brick='brick_buff'),
    gibsland_cafe=lambda l: shop(fit(l['w'] - 2, 10), 15, 'cafe', 1, owner='rosa_canfield', hours=(6, 21), lamps='bar', wall='clap', tint='cream', roof='gable', porch=2.5, sign=('board', "ROSA'S CAFE"), ground_height=U, plinth=0.4, wear=0.35),
    gibsland_bank=lambda l: bank(10, 13.75, 'Bienville Parish Bank', wall='brick', brick='brick_red'),
    gibsland_store=lambda l: shop(fit(l['w'], 12.5), 17.5, 'shop:feed', 2, 'rooming', hours=(6, 19), wall='clap', tint='green_old', roof='gable', porch=2.5, sign=('painted', 'FEED & MERCANTILE'), storey=H, ground_height=U, plinth=0.6, wear=0.5, cellar=True),
    gibsland_church=lambda l: church(10, 21.25, cellar='Church Cellar', name='Mount Zion Church', owner='sister_odessa', sign=('board', 'MOUNT ZION CHURCH')),
    cole_house=lambda l: dict(parts=[('', 2, 0, 0, bungalow(8.75, 11.25, name='John Averill House', owner='john_cole', tint='white_old', wear=0.6, power=False, use='safehouse')), ('shed', -8.6, 7, 0, shed(5, 6.25, 'barn', name='Wagon Shed', entry=dict(kind='barn'))), ('privy', -11, -6, 0, privy())], yard=[('well', -7, -2, 0), ('wood_pile', -5.6, -7, 0), ('porch_swing', 9, 2.5, 0), ('fence_rail', 11.6, 5, 0), ('fence_rail', 11.6, 8, 0), ('fence_rail', 11.6, -5, 0), ('fence_rail', 11.6, -8, 0)]),
    methvin_farm=lambda l: farm('methvin', 'ivy_methvin', 'Methvin Farm', 0.6, lot=l), shreveport_docks=docks, shreveport_fence=lambda l: scrapyard('Bayou Salvage', None), bayou_camp=trappers,
    pritchard_farm=lambda l: farm('pritchard', None, 'Salt Fork Farm', 0.4, lot=l), stringtown_dance=dance_platform, stringtown_jail=jail, hot_springs=bathhouse,
    fayetteville_store=lambda l: shop(10, 15, 'shop:grocery', 2, 'flat', hours=(7, 19), wall='brick', brick='brick_red', sign=('painted', "BROWN'S GROCERY"), awning=True, cellar=True), ozark_still=still,
    ozark_cabin=lambda l: dict(parts=[('', 1, 0, 0, cabin(name='Ozark Cabin', use='safehouse', cellar=None)), ('woodshed', -8, 7, 0, shed(3.75, 3.75, name='Woodshed'))], yard=[('wood_pile', -3.5, 6.5, 0), ('well', 7, -7, 0), ('log_bench', 8, 4, 0), ('campfire', 9.5, 1, 0)]),
    boise_store=lambda l: shop(fit(l['w'], 12.5), 17.5, 'shop:general', 2, 'flat', owner='clem_yoder', hours=(8, 18), wall='clap', tint='white_old', roof='flat', false_front=True, sign=('painted', 'CIMARRON MERCANTILE'), porch=2.5, storey=H, ground_height=U, wear=0.7, plinth=0.3, cellar=True),
    boise_bank=lambda l: bank(12.5, 17.5, 'Cimarron State Bank', 2, owner='silas_crane', wall='stone'),
    boise_hotel=lambda l: B(fit(l['w'], 17.5), fit(l['d'], 21.25), [(G, X((-1, Y((-1.4, 'lobby'), (-1, 'dining:Dining Room'))), (3.75, Y((-1, 'office:Desk Clerk'), (-1, 'kitchen:hotel'))), (1.25, 'hall:back hall'), rear(Y((-1, 'storage'), (3.75, 'bath'))))), (U, X((-1, Y((-1, 'bed'), (-1, 'bed'), (1.25, 'landing'), (-1, 'bed'))), (3.75, Y((-1, 'bed'), (1.25, 'landing'), (-1, 'bed'))), (1.25, 'hall:corridor'), rear(Y((-1, 'bed'), (3.75, 'bath')))))],
                               entry=dict(room='lobby', kind='double'), doors=[('lobby', 'back hall', dict(optional=True))], cellar=(2.8, X((-1, 'cellar:Coal Cellar'), rear('store'))), use='hotel', name='Crystal Hotel', lamps='always', wall='brick', brick='brick_buff', sign=('painted', 'CRYSTAL HOTEL'), wear=0.6, fire_escape=True, awning=True, phone_line=True),
    boise_church=tabernacle, dust_farm=lambda l: farm('dust', None, 'Abandoned Dust Farm', 0.95, dead=True, lot=l, cellar=(2.6, X((-1, 'cellar:Root Cellar'), (5, Y((2.5, 'store:Shelves'), (2.5, 'stairf'), (-1, 'store:Coal')))))), relief_camp=relief, enid_armory=lambda l: armoury(32.5, 26.25, 'National Guard Armory'), enid_airfield=lambda l: airfield('Enid Airfield', 'wes_tolliver', 'Tolliver'),
    kansas_grain=grain, kansas_racetrack=racetrack, joplin_hideout=joplin_hideout, joplin_bank=lambda l: bank(fit(l['w'], 15), fit(l['d'], 18.75), 'Miners State Bank', 3, wall='stone', cellar=(2.8, X((-1, 'cellar'), (3.75, 'hall:cellar passage'), rear('vault:Ore Vault')))),
    joplin_jeweler=lambda l: shop(fit(l['w'], 10), fit(l['d'], 17.5), 'shop:jeweler', 2, 'offices', hours=(9, 18), wall='brick', brick='brick_buff', sign=('blade_neon', 'JEWELERS'), bars=True, cellar='hidden:Strong Room'),
    joplin_police=lambda l: police(fit(l['w'], 15), 16.25, 'Joplin Police Station', 3, owner='orrin_maddox'), joplin_station=lambda l: depot(35, 15, 'Joplin Depot'), joplin_saloon=joplin_saloon,
    commerce_garage=lambda l: B(fit(l['w'], 20), fit(l['d'], 17.5), [(G, X((-1, Y((-1, 'shop:Showroom'), (-1.4, 'garage:Workshop'))), (5, Y((-1, 'office'), (-1, 'storage:Parts'), (2.5, 'wc')))))], entry=[dict(room='Showroom', kind='double'), dict(room='Workshop', kind='garage')], use='garage', name='Commerce Motor Co.', hours=(7, 19), wall='brick', brick='brick_red', sign=('painted', 'COMMERCE MOTOR CO.'), lamps='shop'),
    platte_doctor=lambda l: shop(fit(l['w'], 12.5), fit(l['d'], 17.5), 'shop:drugs', 2, 'offices', owner='hollis_finch', hours=(8, 21), wall='brick', brick='brick_red', sign=('blade_neon', 'DRUGS'), awning=True, ground=X((-1, 'shop:drugs'), rear(Y((-1, 'surgery:Doc Finch'), (2.5, 'wc'))))),
    joplin_quarry=quarry, commerce_mine=mine, red_crown=lambda l: court('Red Crown Cabins', 4), platte_store=slims_castle, dexfield_park=dexfield, iowa_farm=lambda l: farm('iowa', 'walter_feller', 'Kettler Farm', 0.25, power=True, lot=l), love_field=lambda l: airfield('Love Field', None, 'Love Field'),
    white_rock=lake, cement_works=cement, juke_joint=lambda l: dict(parts=[('', 0, 0, 0, B(10, 15, [(H, X((-1, 'bar:Pearl'), (2.5, 'stage'), (3.75, Y((-1, 'kitchen:restaurant'), (-1, 'bed:Pearl Washington')))))], use='speakeasy', name="Pearl's Juke Joint", hours=(17, 5), lamps='bar', wall='shack', tint='blue_old', roof='gable', porch=2.5, sign=('painted', "PEARL'S"), wear=0.7, plinth=0.5, doors=[('bar', 'stage', dict(kind='arch', at=0.5)), ('stage', 'kitchen', {})])), ('privy', -11, 7, 0, privy())],
                                                                yard=[('string_lights', 9.8, 0, 0), ('barrel', 8.6, 6.5, 0), ('jalopy_camp', 9.5, -10, 10), ('barbecue_pit', -4, 8.5, 0), ('wood_pile', -7, 8.5, 0)]),
    ghost_town=ghost_town, cattle_ranch=ranch, lumber_mill=lumber, plantation_house=plantation,
    drive_diner=lambda l: B(fit(l['w'], 17.5), 10, [(H, X((-1, 'cafe:Sixty-Six'), (3.75, Y((-1, 'kitchen:restaurant'), (-1, 'store'), (2.5, 'wc'), (2.5, 'wc')))))], use='cafe', name='Sixty-Six Diner', hours=(5, 24), lamps='always', wall='stucco', tint='cream', roof='flat', parapet='plain', sign=('neon', 'SIXTY-SIX DINER'), plinth=0.2, setback=4.5, yard=[('fuel_pump_visible', 3.0, -5, 0), ('neon_sign_post', 3.2, 5.6, 0), ('trash_can', -10.8, 3, 0)]),
    radio_mast=radio_station, ozark_mine_cave=cave, revival_tent=revival, hoover_camp=hoover, state_line_store=lambda l: crossing_store('State Line Filling Station', None, extra=[('state_line_sign', 10.5, -7, 0), ('tyre_stack', 2.0, 5.2, 0)]),
)
# Places without a building of their own.
OPEN = {'grapevine_road', 'eastham_culvert', 'ambush_site', 'red_river_bridge'}

SHOP_NAMES = {
    'grocery': ['PALMER GROCERY', 'CASH & CARRY', 'HOLLIS BROS. GROCERS', 'LONE STAR MARKET', 'CITY GROCERY', 'WEBB & SON'], 'hardware': ['PIERCE HARDWARE', 'TRINITY TOOL CO.', 'KESSLER HARDWARE'], 'drugs': ['CITY DRUG', 'SPENCER DRUGS', 'PEOPLES PHARMACY', 'CORNER DRUG STORE'],
    'dry': ['MODEL DRY GOODS', 'THE FAIR STORE', 'KAHN DRY GOODS', 'LADIES EMPORIUM'], 'tailor': ['ROSEN TAILOR', 'SUITS PRESSED 35c', 'EUREKA CLEANERS'], 'shoes': ['VOGEL SHOES', 'SHOE HOSPITAL', 'RED BALL SHOES'], 'jeweler': ['ELLIS JEWELER', 'WATCH REPAIR'], 'pawn': ['EASY LOANS', "UNCLE JAKE'S PAWN"],
    'butcher': ['CITY MEAT MARKET', 'FISCHER MEATS'], 'bakery': ['VIENNA BAKERY', 'BUTTER KRISP BREAD'], 'radio': ['RADIO SALES', 'MUSIC & RADIO CO.'], 'laundry': ['SNOW WHITE LAUNDRY', 'STEAM LAUNDRY'], 'parts': ['AUTO PARTS', 'TIRES & TUBES'], 'undertaker': ['MCKEE FUNERAL HOME'], 'feed': ['FEED & SEED'], 'general': ['GENERAL STORE'],
    'cafe': ['ELITE CAFE', 'BLUE PLATE LUNCH', 'COFFEE SHOP', 'CHILI PARLOR', 'WAFFLES & COFFEE', 'LUNCH 15c'], 'bar': ['RECREATION CLUB', 'DOMINO PARLOR', 'SOFT DRINKS'], 'pool': ['BILLIARDS', 'PALACE POOL HALL'], 'barber': ['UNION BARBER SHOP', 'SHAVE 15c'], 'office': ['TITLE & ABSTRACT CO.', 'COTTON BROKERS', 'NOTARY PUBLIC'], 'waiting': ['EMPLOYMENT OFFICE'], 'lobby': ['HOTEL MILAM', 'ROOMS 50c', 'COMMERCE HOTEL', 'RAILROAD HOTEL'],
}
ELLUM_NAMES = {'barber': ['ELLUM BARBER', 'STAR BARBER SHOP'], 'cafe': ["MAE'S KITCHEN", 'GREEN PARROT CAFE', 'HOT LINKS'], 'bar': ['THE BLUEBIRD CLUB', 'THE HARLEM GRILL', 'PARADISE TEA ROOM'], 'tailor': ['ACE TAILORS', 'ROYAL CLEANERS'], 'radio': ['RECORDS & PHONOGRAPHS', 'ELM MUSIC SHOP'], 'drugs': ['PENN DRUG CO.'], 'shoes': ['DAY & NIGHT SHOE SHINE'], 'grocery': ['ELLUM GROCERY'], 'office': ['ELLUM WEEKLY NEWS', 'ATTORNEY AT LAW'], 'lobby': ['BOYD HOTEL'], 'pawn': ["HONEST JOE'S LOANS"]}

# Shares of uses, wall materials and heights per district.
DISTRICTS = {
    'downtown': dict(uses=dict(dry=3, drugs=2, cafe=3, tailor=2, jeweler=2, shoes=2, office=4, lobby=2, grocery=1, radio=1, bakery=1), walls=[('brick', 'brick_buff'), ('brick', 'brick_red'), ('stone', None), ('stone', None), ('stucco', None), ('brick', 'brick_brown')], floors=(3, 9), upper=['offices', 'offices', 'rooming'], enter=0.2, awning=0.55, neon=0.5, wear=0.15),
    'deep_ellum': dict(uses=dict(cafe=3, bar=3, barber=2, pawn=2, tailor=2, radio=2, drugs=1, shoes=2, lobby=2, pool=2, grocery=1, office=1, undertaker=1), walls=[('brick', 'brick_red'), ('brick', 'brick_red'), ('brick', 'brick_brown'), ('brick', 'brick_white')], floors=(1, 3), upper=['flat', 'rooming', 'flat'], enter=0.5, awning=0.6, neon=0.45, wear=0.45),
    'railyards': dict(uses=dict(warehouse=6, lobby=2, cafe=2, bar=2, parts=2, office=1, pool=1), walls=[('brick', 'brick_brown'), ('brick', 'brick_brown'), ('brick', 'brick_red'), ('corr', None)], floors=(1, 4), upper=['rooming', 'offices'], enter=0.3, awning=0.15, neon=0.15, wear=0.6),
    'west_end': dict(uses=dict(warehouse=5, parts=2, cafe=1, hardware=2, laundry=1, office=2), walls=[('brick', 'brick_red'), ('brick', 'brick_brown')], floors=(2, 5), upper=['offices', 'rooming'], enter=0.28, awning=0.2, neon=0.1, wear=0.5),
    'market': dict(uses=dict(warehouse=4, grocery=3, butcher=2, feed=2, cafe=2, bakery=1, hardware=1), walls=[('brick', 'brick_white'), ('brick', 'brick_red'), ('stucco', None)], floors=(1, 2), upper=['flat', 'offices'], enter=0.35, awning=0.8, neon=0.1, wear=0.45),
    'residential': dict(uses=dict(grocery=2, drugs=1, cafe=1, barber=1, laundry=1), walls=[('brick', 'brick_red'), ('clap', None)], floors=(1, 2), upper=['flat'], enter=0.35, awning=0.4, neon=0.1, wear=0.35),
    'joplin': dict(uses=dict(bar=4, cafe=3, grocery=2, hardware=2, dry=2, barber=1, pool=2, shoes=1, lobby=2, office=2, butcher=1, tailor=1), walls=[('brick', 'brick_red'), ('brick', 'brick_red'), ('brick', 'brick_brown'), ('stone', None)], floors=(1, 3), upper=['flat', 'rooming', 'offices'], enter=1.0, awning=0.5, neon=0.25, wear=0.45),
    'gibsland': dict(uses=dict(grocery=2, barber=1, cafe=1, feed=1, dry=1, drugs=1, office=1, parts=1), walls=[('clap', None), ('brick', 'brick_red')], floors=(1, 1), upper=['flat'], enter=1.0, awning=0.3, neon=0.0, wear=0.5),
    'boise_city': dict(uses=dict(grocery=1, cafe=1, hardware=1, dry=1, office=2, barber=1, parts=1, feed=1, pool=1), walls=[('clap', None), ('stucco', None), ('brick', 'brick_buff')], floors=(1, 2), upper=['flat', 'offices'], enter=1.0, awning=0.15, neon=0.0, wear=0.8, closed=0.45),
}
DISTRICTS['kilgore'] = dict(DISTRICTS['joplin'], walls=[('clap', None), ('corr', None), ('brick', 'brick_red')], floors=(1, 2), neon=0.4, wear=0.5)
DISTRICTS['west_dallas'] = dict(DISTRICTS['residential'], walls=[('clap', None), ('clap', None), ('corr', None), ('brick', 'brick_red')], floors=(1, 1), enter=1.0, awning=0.3, neon=0.0, wear=0.8)
DISTRICTS['grapevine'] = DISTRICTS['stringtown'] = dict(DISTRICTS['gibsland'])
HOUSE_TINTS = dict(gibsland=['white_old', 'cream', 'blue_old', 'green_old'], boise_city=['white_old', 'grey_bare', 'grey_bare', 'cream'], joplin=['white_old', 'cream', 'green_old', 'yellow_old', 'brown'], residential=['white', 'cream', 'green_old', 'yellow_old', 'blue_old'], west_dallas=['grey_bare', 'white_old', 'green_old', 'cream'])


# What the terrain generator calls a lot -> what is done there. A list is chosen from by seed.
KINDS = {
    'shop': None, 'office': ['office'], 'cafe': ['cafe'], 'tailor_shop': ['tailor'], 'drugstore': ['drugs'], 'bank_office': ['office'], 'hotel': ['lobby'], 'newsstand_hall': ['radio', 'cafe', 'pool'], 'shoe_shop': ['shoes'], 'department_store': ['dry'], 'pawnshop': ['pawn'], 'barber': ['barber'],
    'doctor_office': ['office'], 'sawmill_office': ['office'], 'livery': ['parts'], 'cotton_house': ['warehouse'],
    'tenement': ['lobby'], 'pool_hall': ['pool'], 'music_shop': ['radio'], 'laundry': ['laundry'], 'shoeshine': ['shoes'], 'flat': None, 'warehouse': ['warehouse'], 'workshop': ['parts', 'warehouse', 'hardware'], 'cold_store': ['warehouse', 'butcher'], 'garage': ['parts'], 'flophouse': ['lobby'],
    'wholesaler': ['warehouse', 'feed', 'grocery'], 'feed_store': ['feed'], 'produce_house': ['warehouse', 'grocery'], 'saloon': ['bar'], 'miners_hall': ['bar', 'pool'], 'drygoods': ['dry'], 'hardware': ['hardware'], 'shop_closed': None, 'blacksmith': ['parts'], 'supply_store': ['hardware'], 'butcher': ['butcher'], 'bakery': ['bakery'], 'grocer': ['grocery'], 'watchmaker': ['jeweler'],
}
# Single houses that have no name in the story but one in history.
SPECIAL = dict(connor=connor, magnolia=magnolia, county_courthouse=county_courthouse)
HOUSES = {'house', 'duplex', 'boarding_house', 'shack', 'shed_house', 'tent_house', 'miners_cottage', 'house_abandoned', 'large_house'}


def lone(name, use, layout, w, d, x=0, yard=(), h=H, **more):
    """A small building by itself at the roadside."""
    return dict(parts=[('', x, 0, 0, B(w, d, [(h, layout)], name=name, use=use, **{**dict(wall='shack', roof='gable', power=False, wear=0.7, lamps='home', plinth=0.3), **more}))], yard=list(yard))


def kilgore_well(lot):
    """A well in somebody's back yard. Three kinds by the last figure of its id; the mud lies under everything."""
    n = int(lot['id'][-2:])
    about = [
        [('pump_jack', -1.0, 6.0, 0), ('oil_drum', 5.4, -4.6, 0), ('oil_drum', 5.4, -5.4, 0), ('pipe_line', 2.0, -4.6, 0)],
        [('boiler_steam', -2.6, 6.2, 0), ('mud_pit', 2.8, 6.8, 0), ('pipe_line', -5.0, -5.2, 90)],
        [('pipe_stack', 0.5, 5.6, 0), ('crate_stack', 5.2, -4.8, 0), ('pipe_line', 4.6, 5.0, 0)],
    ][n % 3]
    return dict(parts=[], yard=[('oil_derrick', 0, 0, 0)] + about + [('mud_ground', 0, 0, 0), ('mud_ruts', 11.5, 0, 0), ('mud_ruts', 7.5, 9.0, 70), ('mud_ruts', 7.5, -9.0, -70)])


def tent_camp(lot):
    """Thousands slept in tents in Kilgore, between the wells."""
    s = 1 if int(lot['id'][-2:]) % 2 else -1
    return dict(parts=[], yard=[('tent_wall', -1.6, s * 2.6, 8), ('tent_pup', -1.8, s * -3.0, -12), ('campfire', 3.0, s * 0.4, 0), ('washtub_yard', 3.4, s * -2.6, 0), ('log_bench', 4.3, s * 1.7, 90), ('crate', 2.0, s * 5.2, 20), ('laundry_line', 5.4, s * -4.6, 0), ('mud_ground', 0, 0, 90)])


# Sights on long empty stretches of road (tools/worldgen/drive.py): each of them stands once. x towards the road, y to the right of who looks out from there.
SIGHTS = {
    # Grapevine Road: melons, by which the town lived in summer, and a farm that is being sold up.
    'melon_stand': [('market_stall_b', 5.0, -3.4, 0), ('market_stall_b', 5.0, 0.2, 0), ('sign_produce', 6.4, 3.6, 0), ('farm_wagon', 0.2, -1.4, 80), ('sack_stack', 3.0, 3.0, 20), ('wheelbarrow', 2.4, -5.4, 40), ('scarecrow', -6.0, 3.0, 10), ('jalopy_camp', 1.0, 6.2, 15)],
    'farm_sale': [('sign_foreclosure', 7.0, 0.0, 0), ('farm_wagon', 2.0, -6.0, 25), ('walking_plow', 4.6, -2.2, 60), ('walking_plow', 4.4, -0.6, 65), ('milk_can', 5.4, 2.0, 0), ('milk_can', 5.4, 2.7, 0), ('milk_can', 4.9, 2.4, 0), ('bed_iron', 2.6, 3.4, 90), ('chair_ladder', 4.0, 4.6, 200), ('chair_ladder', 4.1, 5.5, 170), ('stock_tank', -2.0, 5.0, 0),
                  ('feed_trough', -1.4, 1.0, 10), ('hay_bale', -3.4, -2.0, 0), ('hay_bale', -3.4, -0.7, 5), ('chicken_coop', -4.4, 1.8, 0)],
    'camp_meeting': [('brush_arbor', -0.5, 0.0, 180), ('bell_post', 6.4, -5.6, 0), ('water_barrel', 5.6, 4.6, 0), ('hitching_rail', 4.0, 8.2, 0), ('farm_wagon', -1.0, 7.6, 10)],
    # Caldwell Cotton Gin: what is left of a farm, pens for a cattle train, wagons in line.
    'burnt_farm': [('burnt_house', 0.0, 0.0, 0), ('well', 5.4, -6.6, 0), ('tree_dead_oak', -6.0, 6.4, 0), ('water_barrel', 2.0, 7.0, 0)],
    'loading_pens': [*[('corral_panel', 6.0, y, 0) for y in (-9.0, -5.4, 5.4, 9.0)], *[('corral_panel', -5.0, y, 0) for y in (-9.0, -5.4, -1.8, 1.8, 5.4, 9.0)], *[('corral_panel', x, y, 90) for x in (-3.1, 0.5, 4.1) for y in (-10.9, 0.0, 10.9)], ('ranch_gate', 6.4, 0.0, 0), ('water_trough', -3.4, -5.0, 90), ('water_trough', -3.4, 6.0, 90), ('hay_bale', 2.0, -8.0, 30)],
    'cotton_queue': [('cotton_wagon', 3.0, -9.0, 92), ('cotton_wagon', 3.2, 0.4, 88), ('cotton_wagon', 2.8, 9.6, 91), ('water_barrel', 0.2, 4.4, 0), ('sack_stack', 0.4, -4.6, 0), ('log_bench', -0.6, 0.4, 0)],
    # West Dallas Highway: an aeroplane for a dollar a ride, and a family on its way to California.
    'barnstormer': [('biplane', -3.0, 1.5, 35), ('windsock', 6.0, -9.0, 0), ('sandwich_board', 9.0, 3.0, 0), ('tent_wall', -4.0, -9.0, 10), ('oil_drum', 1.4, -6.6, 0), ('oil_drum', 0.8, -6.0, 0), ('log_bench', 6.4, 5.4, 0)],
    'going_west': [('jalopy_camp', 1.8, -3.6, 60), ('tent_leanto', -1.0, 1.4, 0), ('campfire', 3.2, 1.6, 0), ('washtub_yard', 1.0, 5.4, 0), ('laundry_line', -3.6, 3.0, 15), ('trunk', 3.6, -0.6, 10), ('crate', 4.4, 0.6, 40), ('water_barrel', -0.4, -6.4, 0)],
    # Highway 73, where Oklahoma turns into the Ozarks: a caboose somebody lives in.
    'caboose_home': [('caboose', -0.6, 0.0, 90), ('garden_bench', 3.0, -2.6, 0), ('water_barrel', 1.8, 6.2, 0), ('laundry_line', 0.6, 9.4, 80), ('chicken_coop', -2.0, -8.6, 0), ('log_firewood', 1.8, -6.4, 0), ('mailbox', 6.0, 2.0, 0)],
    # Eastham: a watch tower nobody mans any more, and the graves with numbers.
    'old_watch': [('prison_tower', -1.0, 0.0, 0), *[('prison_fence', 4.0, y, 0) for y in (-11.0, -5.8, 5.8, 11.0)], ('water_barrel', 5.4, 2.0, 0), ('farm_wagon', 0.0, 8.6, 80), ('wheelbarrow', 1.6, -6.4, 30)],
    'prison_graves': [*[('grave_wood', -4.4 + 3.4 * r, -6.0 + 2.0 * c, 90 + (r * 5 + c * 3) % 7 - 3) for r in range(3) for c in range(7) if (r, c) not in ((2, 5), (2, 6), (0, 3))], ('grave_cross', 5.6, 0.0, 90), ('wheelbarrow', 2.6, 5.4, 60)],
    # Oklahoma, on the way to the fairground: sand up to the axles.
    'sand_wagon': [('farm_wagon', 0.0, -1.0, 65), ('dust_drift_wall', -0.6, 0.8, 70), ('dust_drift_wall', 2.0, 5.4, 100), ('fence_buried', 4.4, -5.0, 90), ('fence_buried', 4.8, 1.4, 88), ('tree_dead_oak', -5.0, -5.4, 0), ('plough_buried', 3.0, 3.6, 30)],
    # Gibsland Road: the men who lay the line from Kilgore to the refinery.
    'pipeline_crew': [('pipe_line', 5.4, -9.0, 90), ('pipe_line', 5.4, 1.0, 90), ('pipe_stack', 1.6, 1.0, 90), ('tent_wall', -3.8, -6.0, 0), ('tent_pup', -3.4, 0.4, 0), ('campfire', 0.6, -7.0, 0), ('oil_drum', 2.6, 6.6, 0), ('crate_stack', 1.0, 7.0, 0), ('mud_ruts', 3.4, -2.0, 90), ('timber_stack', -3.6, 6.0, 0)],
}


def roadside(kind, lot, rnd):
    """The things between the towns. None when the kind is not one of them."""
    w, d = lot['w'], lot['d']
    graves = [('grave_marker', -d / 4 + r * 2.4, -w / 4 + c * 2.2, rnd.randint(-8, 8)) for r in range(max(2, int(d / 6))) for c in range(max(2, int(w / 5)))]
    drums = [('oil_drum', 0, 0, 0)]
    table = {
        'windmill': lambda: dict(parts=[], yard=[('windmill', 0, 0, 0), ('water_trough', 2.8, 0, 0)]),
        'kilgore_well': lambda: kilgore_well(lot),
        'cotton_belt': lambda: cotton_belt(lot),
        'rail_crossing': lambda: rail_crossing(lot),
        'calaboose': lambda: dict(parts=[('', 0, 0, 0, B(2.5, 3.75, [(H, 'cell')], entry=dict(kind='cell'), use='jail', name='The Calaboose', wall='stucco', tint='grey_bare', roof='flat', parapet='plain', plinth=0.1, back=False, power=False, lamps='off', wear=0.8, shopfront=False, window='w4', bars=True))], yard=[]),
        'oil_yard': lambda: dict(parts=[], yard=[('oil_tank_wood', -2.0, -3.4, 0), ('oil_tank_wood', -2.0, 3.4, 0), ('truck_oil', 4.4, 0.6, 90), ('mud_ruts', 4.4, 1.0, 90)]),
        'tent_camp': lambda: tent_camp(lot),
        'gas_flare': lambda: dict(parts=[], yard=[('gas_flare', 0, 0, 0)]),
        'billboard': lambda: dict(parts=[], yard=[('billboard', 0, 0, 0)]),
        'oil_derrick': lambda: dict(parts=[], yard=[('oil_derrick', 0, 0, 0), ('pump_jack', 0, 5.6, 0), *[(n, 5.2, -4, r) for n, _, _, r in drums]]),
        'barn': lambda: dict(parts=[('', -1, 0, 0, barn(fit(w - 8, 10), fit(d - 6, 15), name='Barn'))], yard=[('wagon_old', d / 2 - 3, -w / 2 + 2, 20), ('fence_rail', d / 2 - 0.5, -5, 0), ('fence_rail', d / 2 - 0.5, 5, 0)]),
        'cotton_shed': lambda: lone('Cotton Shed', 'warehouse', X((-1, 'warehouse:cotton'), (2.5, 'store')), 8.75, 12.5, h=U, wall='corr', entry=dict(kind='barn'), lamps='off', yard=[('cotton_wagon', 0, 7.5, 0), ('cotton_bale', 8, -3, 0)]),
        'tobacco_shed': lambda: lone('Tobacco Shed', 'barn', 'barn', 7.5, 12.5, h=U, entry=dict(kind='barn'), lamps='off', yard=[('wood_pile', 0, 6, 90)]),
        'sharecropper_cabin': lambda: lone('Sharecropper Cabin', 'home', X((-1, 'living'), (-1, 'bed')), 5, 7.5, porch=1.25, wear=0.9, yard=[('washtub_yard', 1, 5, 0), ('laundry_line', -5.5, 0, 90), ('wood_pile', -1, -5, 90), ('mailbox', d / 2 - 1, 1.5, 0)]),
        'shotgun_house': lambda: dict(parts=[('', 0, 0, 0, shotgun(10, name='Shotgun House', wear=0.7))], yard=[('laundry_line', -1, 5, 0), ('washtub_yard', -6.5, -1, 0), ('mailbox', d / 2 - 1, 1.5, 0)]),
        'cabin': lambda: dict(parts=[('', 0, 0, 0, cabin(name='Cabin', wear=0.7))], yard=[('wood_pile', -1, 5, 90), ('well', 5.5, -5.5, 0), ('log_bench', -1.5, -4.6, 90)]),
        'river_shack': lambda: lone('River Shack', 'home', X((-1, 'living'), (-1, 'bed')), 5, 7.5, porch=2.5, wear=0.9, stilts=1.0, plinth=1.0, yard=[('rowboat', -7, 2, 80), ('net_rack', -1, 5.2, 90), ('fishing_rack', 2, -5, 90)]),
        'trapper_hut': lambda: lone('Trapper Hut', 'home', 'shack', 5, 6.25, wear=0.9, yard=[('hide_frame', 1, 4.6, 90), ('trap_rack', -1.5, -4.2, 90), ('campfire', 6, -2.5, 0)]),
        'dugout': lambda: lone('Prairie Dugout', 'home', 'shack', 5, 5, sunk=True, roof='shed', wear=1.0, plinth=0.05, yard=[('water_barrel', 3.2, 3, 0), ('dust_drift_wall', -2.6, 0, 180)]),
        'sod_house': lambda: lone('Sod House', 'home', X((-1, 'living'), (-1, 'bed')), 6.25, 7.5, wall='sod', roof='gable', wear=0.9, window='w4', plinth=0.05, yard=[('windmill', -7, 6, 0), ('chicken_coop', 0, -7, 0), ('dust_drift_wall', 0, 3.2, 90)]),
        'springhouse': lambda: lone('Springhouse', 'shed', 'store:Milk and Butter', 3.75, 3.75, wall='stone', lamps='off', back=False, plinth=0.05, yard=[('water_trough', 3.4, 0, 0), ('log_bench', 0, 4, 90)]),
        'chapel': lambda: dict(parts=[('', 1.5, 0, 0, church(7.5, 13.75, name='Country Chapel', wear=0.5, power=False))], yard=[('grave_marker', -9, y, 0) for y in (-5, -2.5, 0, 2.5, 5)] + [('bell_post', 9.5, 5.5, 0)]),
        'bait_shop': lambda: lone('Bait & Tackle', 'store', X((-1, 'shop:general'), (2.5, 'store')), 6.25, 8.75, porch=2.5, hours=(5, 20), lamps='shop', sign=('painted', 'LIVE BAIT'), yard=[('rowboat', -2, 6, 0), ('barrel', 5.5, -4, 0), ('net_rack', -1, -5.5, 90)]),
        'farmhouse_abandoned': lambda: dict(parts=[('', 2, 0, 0, farmhouse(name='Abandoned Farm', wear=1.0, lamps='off', boarded=True)), ('shed', -8, 9, 0, shed(3.75, 5, name='Tool Shed', wear=1.0))], yard=[('windmill', -8, -8, 0), ('dust_drift_wall', 2, 4.6, 90), ('plough_buried', 9, -8, 0), ('fence_buried', 12, 5, 0), ('dead_tree', 8, 9, 0)]),
        'roadside_stand': lambda: dict(parts=[], yard=[('market_stall', 0, 0, 0), ('crate', 1.5, 2.3, 0), ('barrel', 1.4, -2.2, 0)]),
        'orchard_stand': lambda: dict(parts=[], yard=[('market_stall', 3, -2, 0), ('market_stall', 3, 2, 0), ('crate_stack', 0, 0, 0), ('wagon_old', -3, 5, 40)]),
        'picnic_ground': lambda: dict(parts=[], yard=[('picnic_table', 0, -5, 15), ('picnic_table', -3, 4, -20), ('swing_frame', -5, -8, 0), ('campfire', 3, 1, 0), ('well', 5, 8, 0)]),
        'family_cemetery': lambda: dict(parts=[], yard=graves + [('gate_post', d / 2 - 0.5, -1.2, 0), ('gate_post', d / 2 - 0.5, 1.2, 0), ('fence_rail', d / 2 - 0.5, -3, 0), ('fence_rail', d / 2 - 0.5, 3, 0)]),
        'cemetery': lambda: dict(parts=[], yard=graves + [('iron_fence', d / 2 - 0.5, s * y, 0) for s in (-1, 1) for y in (3.4, 6.5, 9.6)] + [('gate_post', d / 2 - 0.5, -1.5, 0), ('gate_post', d / 2 - 0.5, 1.5, 0)]),
        'dead_orchard': lambda: dict(parts=[], yard=[('dead_tree', -12 + 6 * r, -15 + 6 * c, 0) for r in range(5) for c in range(6) if (r * 7 + c * 3) % 5]),
        'stranded_truck': lambda: dict(parts=[], yard=[('jalopy_camp', 0, 0, rnd.choice([80, 100, 70])), ('trunk', 0, 3.4, 0)]),
        'relief_board': lambda: dict(parts=[], yard=[('notice_board', 0, 0, 0), ('bench_wood', -0.4, 2.0, 0)]),
        'lookout': lambda: dict(parts=[], yard=[('garden_bench', 2, 0, 0), ('picnic_table', -2, 3, 10), ('fence_rail', 4.5, -1.3, 0), ('fence_rail', 4.5, 1.3, 0)]),
        'sawpit': lambda: dict(parts=[], yard=[('log_pile', -3, 4, 0), ('saw_table', 1, -3, 0), ('timber_stack', 4, 3, 0), ('sawdust_heap', -4, -5, 0)]),
        'mine_shaft': lambda: dict(parts=[('', -4, -4.5, 0, shed(5, 6.25, 'work:Winch House', name='Old Winch House', wall='corr', entry=dict(kind='barn', at=0.0)))], yard=[('mine_cart', 3, -2, 90), ('timber_stack', 4, 4, 0), ('mine_shaft_collar', -2, 3.5, 0)]),
    }
    if kind in SIGHTS:
        return dict(parts=[], yard=list(SIGHTS[kind]))
    return table[kind]() if kind in table else None


def pick(rnd, table):
    keys = sorted(table)
    at = rnd.random() * sum(table.values())
    for k in keys:
        at -= table[k]
        if at <= 0:
            return k
    return keys[-1]


def business(use, w, d, floors, upper, rnd, **style):
    """One of the ordinary walk-in businesses."""
    if use == 'warehouse':
        return warehouse(w, d, 1, **style)
    if use == 'lobby':
        g = X((-1, 'lobby'), rear(Y((-1, 'office'), (2.5, 'bath')) if w >= 8.75 else 'office'))
        return B(w, d, [(G, g)] + [(U, rooming(w, rnd))] * (max(2, floors) - 1), use='hotel', **{**style, 'lamps': 'always'})
    if use in ('office', 'waiting'):
        g = X((-1, 'waiting' if w >= 7.5 else 'office'), rear('manager') if floors > 1 else (3.75, 'manager'))
        return B(w, d, [(G, g)] + [(U, offices(w, rnd))] * (floors - 1), **{**style, 'use': 'office', 'shopfront': True, 'window': 'w3'})
    kind = use if use in ('cafe', 'bar', 'barber', 'pool') else 'shop:' + use
    ground = None
    if use == 'bar':
        ground = X((-1, 'bar'), rear(Y((-1, 'storage'), (2.5, 'wc')) if w >= 8.75 else 'storage')) if floors > 1 else X((-1, 'bar'), (3.75, Y((-1, 'casino'), (2.5, 'wc')) if w >= 7.5 else 'storage'))
    return shop(w, d, kind, floors, upper, rnd, cellar=((use in ('grocery', 'drugs') or (use == 'bar' and floors > 1)) and rnd.random() < 0.35), ground=ground, **style)


HOURS = dict(cafe=(6, 22), bar=(16, 3), pool=(11, 1), barber=(8, 19), grocery=(7, 20), drugs=(8, 22), warehouse=(7, 18), lobby=None, office=(8, 18), bakery=(5, 18), laundry=(7, 19), butcher=(7, 18), feed=(6, 18))


def ordinary(lot, enter):
    """Any lot without a name. Returns a design or a site; None leaves the ground empty."""
    rnd = seeded('build', lot['id'])
    dist = lot['district'] or 'residential'
    zone = lot['zone']
    style = DISTRICTS.get(dist, DISTRICTS['residential'])
    w, d = lot['w'], lot['d']
    if (zone == 'mansion' or dist == 'swiss_avenue') and lot.get('kind') not in KINDS:
        if w < 20 or d < 22:
            return bungalow_lot(lot, rnd, 'residential', enter)
        big = w >= 28
        m = mansion(17.5 if big else 13.75, 13.75, brick=rnd.choice(['brick_red', 'brick_buff']), wall=rnd.choice(['brick', 'brick', 'stucco', 'clap']), tint='white', enter=enter, name='Swiss Avenue House')
        yard = [('hedge', -1, w / 2 - 0.9, 90), ('garden_lamp', d / 2 - 1.5, 1.5, 0), ('gate_post', d / 2 - 0.5, -1.6, 0), ('gate_post', d / 2 - 0.5, 1.6, 0)] + [('iron_fence', d / 2 - 0.5, s * y, 0) for s in (-1, 1) for y in range(4, int(w / 2) - 1, 3)]
        return dict(parts=[('', 0, 0, 0, m)], yard=yard)
    out = roadside(lot.get('kind'), lot, rnd) if zone in ('site', 'farm') else None
    if out:
        return out
    if zone in ('residential', 'shack') and lot.get('kind') not in KINDS or lot.get('kind') in HOUSES:
        return bungalow_lot(lot, rnd, dist, enter)
    if zone == 'farm' or lot.get('kind') in ('farmhouse', 'farm', 'barn'):
        if w >= 17 and d >= 23:
            return farm(lot['id'], None, 'Farm', rnd.uniform(0.3, 0.8), lot=lot)
        if w >= 12 and d >= 16:
            return dict(parts=[('', 1, 0, 0, farmhouse(name='Farm', wear=rnd.uniform(0.3, 0.8)))], yard=[('mailbox', d / 2 - 0.8, 1.6, 0), ('wood_pile', -6, 0, 0)])
        return None

    if lot.get('kind') in SPECIAL:
        return SPECIAL[lot['kind']](lot)
    use = pick(rnd, style['uses'])
    named = KINDS.get(lot.get('kind'))
    if named:
        use = rnd.choice(named)
    elif zone in ('industrial', 'warehouse') and rnd.random() < 0.75:
        use = 'warehouse'
    elif zone == 'commercial' and use == 'warehouse' and rnd.random() < 0.5:
        use = 'cafe'
    if (lot.get('kind') == 'vacant' or rnd.random() < 0.025) and not enter:
        return dict(parts=[], yard=[('billboard', d / 2 - 1.2, 0, 0), ('trash_can', 0, -2, 0), ('crate', -2, 1, 0)] if w >= 8 else [('crate', 0, 0, 0)])
    bw, bd = fit(w, 60), fit(d - 3.0, 23.75)
    if bd < 8.75 and d >= 10.3:
        # Shallow ground at a street corner: a small shop with a narrow yard instead of a gap in the row.
        bd = 8.75
    if bw < 5 or bd < 8.75:
        return dict(parts=[], yard=[('trash_can', 0, 0, 0)])
    lo, hi = style['floors']
    floors = lot.get('floors') or rnd.randint(lo, hi)
    floors = max(lo, min(hi + 4, floors))
    wall, brick = style['walls'][int(rnd.random() * len(style['walls']))]
    if use == 'warehouse':
        wall, brick = (wall, brick) if wall in ('brick', 'corr') else ('brick', 'brick_brown')
    if wall in ('clap', 'corr'):
        floors = min(floors, 2)
    names = (ELLUM_NAMES if dist == 'deep_ellum' else {}).get(use) or SHOP_NAMES.get(use) or [use.upper()]
    text = rnd.choice(names)
    neon = rnd.random() < style['neon'] and use in ('cafe', 'bar', 'drugs', 'lobby', 'jeweler', 'pool', 'pawn', 'radio')
    look = dict(wall=wall, brick=brick or 'brick_red', wear=min(1, max(0, style['wear'] + rnd.uniform(-0.15, 0.2))), sign=('blade_neon' if neon else 'painted' if use == 'warehouse' or rnd.random() < 0.3 else 'board', text), name=text.title(), hours=HOURS.get(use, (9, 18)),
                lamps='bar' if use in ('bar', 'cafe', 'pool') else 'always' if use == 'lobby' else 'work' if use == 'warehouse' else 'shop', awning=rnd.random() < style['awning'] and use != 'warehouse', parapet=rnd.choice(['cornice', 'cornice', 'cornice_grand', 'plain', 'corbel']), roof='flat', tint=rnd.choice(HOUSE_TINTS.get(dist, HOUSE_TINTS['residential'])))
    if use == 'warehouse' and wall == 'corr':
        look.update(roof='gable')
    if wall == 'clap':
        look.update(false_front=True, storey=H, ground_height=U, roof='flat', porch=2.5 if dist in ('gibsland', 'boise_city') and d - bd > 2.6 else None, plinth=0.3)
        if look['porch'] is None:
            look.pop('porch')
    closed = rnd.random() < style.get('closed', 0.06) if lot.get('kind') != 'shop_closed' else True
    if closed and lot['id'] not in OPENED and dist != 'downtown' and floors < 4:
        # A small shop may have failed. The middle of the city is at work, and nobody nails up a tall house.
        look.update(lamps='off', boarded=True, hours=(0, 0), wear=min(1, look['wear'] + 0.2))
    look['window'] = rnd.choice(['w1', 'w1', 'w2', 'w3'])
    look['fire_escape'] = floors >= 3 or (floors == 2 and rnd.random() < 0.25)
    look['water_tank'] = floors >= 4 and rnd.random() < 0.5
    if enter:
        many = min(floors, 4)
        if use in ('lobby', 'office', 'waiting', 'warehouse'):
            look.pop('storey', None)
            if use != 'warehouse':
                look.pop('ground_height', None)
        try_floors = 1 if use == 'warehouse' or bd < 11.25 else many
        out = business(use, bw, bd, try_floors, rnd.choice(style['upper']), rnd, **look)
        if use == 'warehouse' and floors > 1 and wall == 'brick':
            out['dummy_floors'] = min(floors, 3) - 1
        elif floors > try_floors and wall not in ('clap', 'corr'):
            out['dummy_floors'] = floors - try_floors
        return out
    look.pop('storey', None)
    look.pop('ground_height', None)
    if use == 'warehouse':
        look.update(shopfront=False, window='w3', entry=dict(kind='dock', locked=True))
    return shell(bw, bd, floors, ground=U if wall == 'clap' else G, storey=H if wall == 'clap' else U, use=use, **{**look, 'entry': look.get('entry', dict(locked=True))})


def bungalow_lot(lot, rnd, dist, enter):
    """A house in its yard, with what such yards have at the back."""
    w, d = lot['w'], lot['d']
    tint = rnd.choice(HOUSE_TINTS.get(dist, HOUSE_TINTS['residential']))
    wear = {'west_dallas': 0.8, 'boise_city': 0.8, 'gibsland': 0.5, 'joplin': 0.4}.get(dist, 0.25) + rnd.uniform(-0.15, 0.2)
    rooms_w, rooms_d = w - 2.4, d - (6.5 if d >= 11.5 else 5.0)
    base = dict(tint=tint, wear=min(1, wear), enter=enter, name='House')
    if lot.get('kind') == 'house_abandoned' or (dist == 'boise_city' and not lot.get('kind') and rnd.random() < 0.35):
        base.update(lamps='off', boarded=True, hours=(0, 0), wear=1.0)
    poor = dist == 'west_dallas' or lot['zone'] == 'shack'
    roll = rnd.random()
    if poor or rooms_w < 7.5 or rooms_d < 8.75:
        if rooms_w < 3.75 or rooms_d < 5:
            return dict(parts=[], yard=[('trash_can', 0, 0, 0)])
        if roll < 0.35 and rooms_d >= 10:
            h = shotgun(fit(rooms_d, 12.5), **base)
        elif roll < 0.55 and rooms_w >= 7.5 and rooms_d >= 8.75:
            h = bungalow(7.5, 8.75 if rooms_d < 10 else 10, **{**base, 'power': rnd.random() < 0.5})
        else:
            h = shack(fit(rooms_w, rnd.choice([3.75, 5, 6.25])), fit(rooms_d, rnd.choice([5, 6.25, 7.5, 8.75])), rnd, **{**base, 'wall': rnd.choice(['shack', 'shack', 'shack', 'corr']), 'roof': rnd.choice(['gable', 'gable', 'shed'])})
    elif roll < 0.4 and rooms_w >= 8.75 and rooms_d >= 10:
        h = foursquare(fit(rooms_w, 10), 10, **{**base, 'roof': rnd.choice(['hip', 'gable'])})
    else:
        h = bungalow(fit(rooms_w, rnd.choice([7.5, 8.75, 10])), fit(rooms_d, rnd.choice([8.75, 10, 11.25])), **{**base, 'wall': 'clap' if rnd.random() < 0.8 else 'brick', 'roof': rnd.choice(['gable', 'gable', 'hip'])})
    porch = h.get('porch') or 0
    x = d / 2 - 1.6 - porch - h['d'] / 2
    parts = [('', x, 0, 0, h)]
    back = x - h['d'] / 2
    room = back + d / 2
    yard = []
    s = rnd.choice([-1, 1])
    if room > 3.4 and (poor or dist in ('gibsland', 'boise_city')):
        parts.append(('privy', -d / 2 + 1.0, s * (w / 2 - 1.2), 0, privy()))
        if rnd.random() < 0.6:
            yard.append(('washtub_yard', back - 1.2, -s * 1.8, 0))
    if room > 7.2 and w > 12 and not poor and rnd.random() < 0.6:
        parts.append(('garage', -d / 2 + 2.8, -s * (w / 2 - 2.4), 0, shed(3.75, 5, 'garage', wall='clap', tint=tint, roof='gable', name='Garage', entry=dict(kind='barn'), enter=enter)))
    if room > 3.0 and rnd.random() < 0.55:
        yard.append(('laundry_line', back - 2.4, 0, 90))
    if rnd.random() < 0.5:
        yard += [('fence_rail' if poor else 'picket_fence', d / 2 - 0.3, side * y, 0) for side in (-1, 1) for y in [2.4 + 2.5 * i for i in range(int((w / 2 - 2.4) // 2.5) + 1)] if y + 1.25 <= w / 2]
    if rnd.random() < 0.4:
        yard.append(('mailbox', d / 2 - 0.8, 1.5, 0))
    if poor and rnd.random() < 0.5 and w / 2 - h['w'] / 2 > 1.6:
        yard.append((rnd.choice(['oil_drum', 'crate', 'tyre_stack', 'barrel']), back + 1.0, -s * (h['w'] / 2 + 0.8), 0))
    if dist == 'boise_city':
        yard.append(('dust_drift_wall', x, s * (h['w'] / 2 + 0.1), 90))
    if not poor and rnd.random() < 0.35:
        yard.append(('porch_swing', x + h['d'] / 2 + 1.2, s * (h['w'] / 2 - 1.4), 0))
    return dict(parts=parts, yard=yard)


# --- names from the brand bible (docs/BRANDS.md) ----------------------------------------------------------------------------------
_names = None
# The word in neon over a trade whose name hangs there as a painted board. The kit has these.
NEON_WORD = dict(cafe=('EATS', 'CAFE', 'COFFEE SHOP'), drugs=('DRUGS',), hotel=('HOTEL',), pool=('BILLIARDS',), bar=('RECREATION CLUB', 'DANCE'), pawn=('LOANS', 'EASY LOANS'), jeweler=('JEWELERS',), barber=('BARBER SHOP',), shoes=('SHOE SHINE',), parts=('GARAGE',))


def given_names():
    """Content/Data/building_names.json by building id; empty when the file is not there, and then SHOP_NAMES are used as before."""
    global _names
    if _names is None:
        try:
            from .world_buildings_lots import read
        except ImportError:
            from world_buildings_lots import read
        _names = {n['id']: n for n in read('building_names.json') or ()}
    return _names


def in_words(text):
    """OTT'S HAMBURGERS -> Ott's Hamburgers."""
    return ' '.join(w[:1] + w[1:].lower() if w[:1] not in '("' else w[:2] + w[2:].lower() for w in text.split())


def christen(bid, spec):
    """The name and the sign of the bible instead of those of the grammar. Nothing else of the building changes. `plain` keeps the old name for _assign.mjs."""
    row = given_names().get(bid)
    if not row or row['surface'] != 'sign':
        return
    old = spec.get('sign') or ('board', '')
    use = spec.get('use')
    words = NEON_WORD.get('hotel' if use == 'lobby' else use)
    if 'neon' in old[0] and words:
        spec['neon_word'] = words[sum(map(ord, bid)) % len(words)]
    spec.update(plain=spec.get('name') or bid, name=in_words(row['text']), plain_sign=spec.get('sign'), sign=('painted' if old[0] == 'painted' else 'board', row['text']), brand_sign=row['text'] + ('|' + row['sub'] if row.get('sub') else ''))
    if row.get('brand'):
        spec['brand'] = row['brand']


def design(lot, enter=True):
    """Design for a lot: always a site {parts, yard}, or None."""
    if lot['loc'] in OPEN:
        return None
    if lot['loc']:
        maker = NAMED.get(lot['loc'])
        out = maker(lot) if maker else business('grocery', 10, 12.5, 1, 'flat', seeded(lot['id']), name=lot['loc'], sign=('board', lot['loc'].upper()))
    else:
        out = ordinary(lot, enter)
    if out is None:
        return None
    if 'parts' not in out:
        # A single building stands at the front line of its lot, behind its own porch.
        front = lot['d'] / 2 - (out.get('porch') or 0) - (1.2 if out.get('grand') else 0.0) - out.pop('setback', 0.0)
        # Its yard is measured from the middle of its front wall.
        out = dict(parts=[('', front - out['d'] / 2, 0, 0, out)], yard=[(n, front + x, y, r) for n, x, y, r in out.pop('yard', ())])
    if not lot['loc']:
        for part in out['parts']:
            christen(lot['id'] + ('.' + part[0] if part[0] else ''), part[4])
    return out
