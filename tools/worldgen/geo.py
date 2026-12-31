"""Hand-authored geography for the 4.4 km map. Data metres: x east, z SOUTH, y up. Everything procedural starts here."""
import json, os

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
DATA = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'Content', 'Data')
OUT = os.path.abspath(os.environ.get('BC_WORLD_OUT') or os.path.join(DATA, 'World'))     # BC_WORLD_OUT: write somewhere else, to compare
N, HALF = 5041, 2520                      # 1 m samples, 40 landscape components of 126 quads
PLAY = 2200                               # playfield half size
LOC = {l['id']: l for l in json.load(open(os.path.join(DATA, 'locations.json')))}
WORLD = json.load(open(os.path.join(DATA, 'world.json')))[0]

# [x, z, elevation]: the lie of the land before rivers and erosion.
ANCHORS = [
    (-2500, -2500, 128), (-1600, -2500, 122), (-700, -2500, 116), (200, -2500, 112), (1000, -2500, 148), (1800, -2500, 172), (2500, -2500, 180),
    (-2500, -1700, 118), (-1900, -1350, 109), (-1581, -1031, 103), (-1320, -1210, 104), (-1050, -1350, 114), (-770, -1182, 99), (-82, -1732, 104), (151, -1884, 98), (600, -1680, 112),
    (900, -1750, 132), (1169, -1306, 112), (1554, -1595, 142), (2100, -1700, 176), (1920, -1250, 158), (1774, -770, 146), (2500, -900, 172), (1911, -550, 138), (2300, -300, 150), (1375, -330, 88), (1623, 83, 74), (2200, 250, 112),
    (825, -1017, 92), (160, -1130, 86), (-1430, -880, 98), (-1045, -646, 88), (-1279, -495, 84), (-2100, -700, 96), (-2500, -500, 92), (83, -467, 64), (330, -240, 57), (700, -500, 70), (-600, -600, 78),
    (-2500, 100, 88), (-1700, 420, 82), (-1350, 40, 74), (-839, -41, 67), (-660, 28, 62), (-150, 60, 55), (300, 20, 56), (760, 330, 50), (-1900, 900, 72), (-1300, 1300, 62), (-2500, 1600, 78), (-2300, 2400, 72),
    (-1130, 860, 52), (-825, 660, 45), (-1050, 480, 52), (138, 688, 46), (-100, 420, 48), (560, 400, 50), (563, 1000, 43), (-852, 1458, 54), (-577, 1320, 50), (-240, 1720, 42), (-900, 2300, 56), (83, 1471, 37), (275, 1856, 40), (300, 2450, 38), (-500, 2450, 48),
    (1045, 935, 43), (1000, 500, 46), (620, 1560, 42), (900, 1750, 40), (1130, 1880, 34), (900, 2450, 36), (1279, 1293, 31), (1581, 1444, 35), (1458, 1705, 31), (1843, 1705, 32), (1900, 820, 50), (1500, 700, 56), (2500, 700, 72), (1719, 1925, 36), (2050, 1250, 25), (2500, 1500, 34), (2400, 2400, 30), (1700, 2450, 26),
]

# Rivers run downstream. pts: x, z, water level, half width.
RIVERS = [
    dict(id='red', name='Red River', color='red', depth=2.6, valley=130, speed=1.1, sand=1, pts=[(-2620, -330, 63, 24), (-2300, -230, 61, 26), (-1900, -190, 58.5, 24), (-1500, -270, 56, 28), (-1200, -275, 54, 24), (-962, -220, 52.4, 23), (-700, -275, 51, 26), (-420, -240, 49, 27), (-150, -190, 47, 25), (120, -165, 45.4, 24), (420, -190, 43.8, 27), (720, -190, 42, 26), (920, -90, 40.5, 27), (1035, 90, 39, 27), (1055, 290, 37.6, 26), (1075, 470, 36, 28), (1195, 640, 34, 29), (1205, 840, 31.5, 28), (1255, 1040, 29, 30), (1345, 1200, 27, 32), (1362, 1380, 25, 33), (1330, 1560, 23.4, 32), (1300, 1740, 22, 34), (1335, 1930, 20.6, 34), (1290, 2150, 19, 36), (1330, 2380, 17.6, 38), (1380, 2640, 16, 40)]),
    dict(id='trinity', name='Trinity River', color='brown', depth=2.6, valley=95, speed=.7, pts=[(-1330, 330, 56, 4), (-1120, 330, 50, 5), (-900, 260, 46, 7), (-700, 330, 42.5, 9), (-560, 450, 39.6, 12), (-508, 620, 38, 14), (-520, 800, 36.6, 15), (-572, 945, 35.6, 17), (-535, 1100, 34.6, 18), (-430, 1180, 33.9, 18), (-330, 1240, 33.4, 18), (-160, 1360, 32, 19), (-70, 1520, 30.8, 20), (-50, 1700, 29.6, 20), (-20, 1900, 28.2, 21), (60, 2090, 27, 22), (40, 2300, 25.6, 23), (110, 2640, 24, 25)]),
    dict(id='westfork', name='West Fork', color='brown', depth=1.9, valley=65, speed=.6, mouth='trinity', pts=[(-2620, 820, 68, 5), (-2250, 700, 62.5, 6), (-1850, 760, 56.5, 7), (-1500, 720, 51, 7), (-1260, 790, 47, 8), (-1130, 960, 43.6, 9), (-980, 850, 41, 10), (-820, 900, 39, 11), (-680, 960, 37.2, 12), (-576, 965, 35.5, 13)]),
    dict(id='boggy', name='Clear Boggy Creek', color='green', depth=1.3, valley=70, speed=.9, mouth='red', pts=[(330, -2640, 106, 3), (260, -2300, 100, 4), (290, -2050, 95, 4.5), (230, -1860, 91.6, 5.5), (60, -1640, 88, 6), (-160, -1500, 84.6, 6), (-330, -1290, 80, 6.5), (-300, -1050, 75, 7), (-420, -830, 70, 7.5), (-330, -620, 63.5, 8), (-190, -470, 57, 8.5), (-230, -330, 51, 9), (-150, -190, 47, 10)]),
    dict(id='saltfork', name='Salt Fork', color='red', depth=.6, valley=60, speed=.5, dry=1, mouth='red', pts=[(-2620, -1080, 101, 7), (-2300, -960, 96, 8), (-2050, -760, 89, 9), (-1850, -600, 81, 9), (-1700, -430, 69, 10), (-1500, -270, 56.2, 12)]),
    dict(id='spring', name='Spring River', color='green', depth=1.8, valley=90, speed=1.3, mouth='red', pts=[(2640, -1060, 136, 7), (2330, -980, 128, 8), (2060, -1010, 121, 9), (1840, -930, 114, 9), (1600, -905, 105, 10), (1500, -740, 97, 11), (1590, -560, 88, 12), (1500, -390, 79, 12), (1330, -200, 68, 13), (1270, -40, 57, 13), (1150, 60, 46, 14), (1038, 112, 39, 15)]),
    dict(id='shoal', name='Shoal Creek', color='green', depth=1.1, valley=70, speed=1.4, mouth='spring', pts=[(1880, -2640, 156, 4), (1760, -2200, 146, 5), (1640, -1880, 134, 5.5), (1470, -1720, 123, 6), (1440, -1500, 113.5, 7), (1500, -1290, 109, 7), (1560, -1100, 106.8, 8), (1600, -905, 105, 9)]),
    dict(id='mulberry', name='Mulberry Creek', color='green', depth=1, valley=80, speed=1.3, mouth='spring', pts=[(2640, -500, 142, 3), (2300, -590, 128, 4), (2080, -480, 116, 4.5), (1830, -440, 98, 5), (1640, -420, 85, 6), (1500, -390, 79, 7)]),
    dict(id='walnut', name='Walnut Creek', color='brown', depth=.9, valley=42, speed=.6, mouth='trinity', pts=[(860, 60, 48.5, 3), (850, 220, 46.8, 3.5), (790, 440, 43, 4), (800, 640, 41, 4), (850, 860, 39, 4.5), (800, 1100, 37, 5), (650, 1300, 35.4, 5), (420, 1510, 33.6, 5.5), (151, 1662, 31, 6), (-48, 1735, 29.3, 7)]),
    dict(id='bayou', name='Black Lake Bayou', color='bayou', depth=1.7, valley=110, speed=.2, mouth='red', pts=[(2640, 640, 36, 6), (2330, 820, 31, 8), (2130, 1010, 26.6, 12), (2060, 1230, 24.4, 18), (2010, 1430, 24, 14), (1950, 1590, 23.6, 13), (2050, 1790, 23, 14), (1980, 2010, 22.4, 15), (1780, 2190, 21.4, 16), (1540, 2280, 19.8, 17), (1310, 2300, 18, 18)]),
]
LAKES = [  # standing water: ellipse, water level
    dict(id='white_rock', name='White Rock Lake', x=856, z=276, rx=94, rz=80, rot=.35, level=46.6, depth=4, color='brown'),
    dict(id='bayou_swamp', name='Trapper Slough', x=2090, z=1250, rx=175, rz=135, rot=.5, level=24.3, depth=1.1, color='bayou', swamp=1),
    dict(id='methvin_slough', name='Methvin Slough', x=2060, z=1900, rx=120, rz=95, rot=-.3, level=22.7, depth=1, color='bayou', swamp=1),
    dict(id='feller_pond', name='Kettler Pond', x=-185, z=-1800, rx=34, rz=24, rot=.4, level=100.5, depth=2.4, color='green'),
    dict(id='ranch_tank', name='Double R Stock Tank', x=-1475, z=135, rx=36, rz=26, rot=0, level=73, depth=2, color='red'),
    dict(id='quarry_pool', name='Quarry Pool', x=1590, z=-1622, rx=26, rz=17, rot=.6, level=112.5, depth=7, color='green', quarry=1),
    dict(id='beaver_pool', name='Beaver Pool', x=2090, z=-1015, rx=60, rz=34, rot=.2, level=121.4, depth=3, color='green'),
    dict(id='mill_pond', name='Mill Pond', x=1990, z=885, rx=48, rz=36, rot=-.6, level=45.5, depth=2.6, color='bayou'),
    dict(id='oxbow', name='Horseshoe Slough', x=-250, z=1470, rx=52, rz=20, rot=-.8, level=32.4, depth=1.3, color='green'),
]
CHAT_PILES = [(915, -935, 44, 25), (955, -1005, 34, 18), (765, -905, 32, 16), (890, -1100, 28, 13), (1390, -1080, 40, 21)]   # lead and zinc waste
MESAS = [(-1960, 330, 120, 24), (-2230, 500, 90, 20), (-1830, 590, 70, 15), (-2000, 90, 60, 13), (-2350, 130, 75, 17)]     # x, z, radius, height
LEVEES = [('trinity_west', 'trinity', .22, .70, 48, 5.2, 1), ('trinity_east', 'trinity', .24, .70, 48, 5.2, -1)]              # id, river, from, to (0..1), offset, height, side

RAILS = [
    dict(id='main', name='Katy main line', stations=['dallas_station', 'stringtown_dance', 'joplin_station'], pts=[(450, 2640), (478, 2300), (490, 2000), (455, 1720), (330, 1470), (130, 1310), (-60, 1170), (-122, 1020), (-125, 930), (-125, 850), (-136, 780), (-168, 715), (-176, 660), (-188, 560), (-245, 380), (-335, 200), (-362, 40), (-330, -100), (-245, -215), (-120, -330), (-45, -440), (-20, -570), (60, -740), (240, -900), (470, -1040), (690, -1120), (850, -1160), (950, -1165), (995, -1195), (1005, -1240), (1000, -1320), (965, -1430), (930, -1580), (960, -1780), (1000, -2000), (980, -2250), (1000, -2640)]),
    dict(id='kilgore', name='Oil field spur', stations=['dallas_station', 'kilgore_field'], joins='main', pts=[(-122, 1020), (-85, 1090), (40, 1112), (250, 1112), (480, 1118), (700, 1090), (900, 1035), (1010, 1018), (1130, 1016)]),
    dict(id='grain', name='Santa Fe grain branch', stations=['stringtown_dance', 'kansas_grain'], joins='main', pts=[(-20, -570), (-60, -690), (-200, -790), (-420, -850), (-700, -890), (-1000, -880), (-1250, -850), (-1400, -838), (-1520, -838)]),
]
STATION_SIDE = {'stringtown_dance': 'Stringtown halt'}

# Streets: v = [name, x, z0, z1, class], h = [name, z, x0, x1, class]. class: main, street, alley. Curved ones: c = [name, pts, class].
STREETS = {
    'dallas': dict(surface='brick', half=5.5, walk=3.5, main_half=7, wobble=0,
        v=[('Record Street', -237, 663, 875, 'street'), ('Lamar Avenue', -112, 538, 750, 'street'), ('Houston Street', -62, 390, 960, 'main'), ('Griffin Street', 25, 300, 1050, 'street'), ('Akard Street', 125, 300, 1050, 'main'), ('Ervay Street', 213, 300, 960, 'street'), ('Harwood Street', 313, 300, 1050, 'main'), ('Pearl Street', 388, 538, 960, 'street'), ('Good Street', 450, 390, 1050, 'street'), ('Crowdus Street', 513, 538, 875, 'street'), ('Malcolm Street', 600, 390, 875, 'street'), ('Griffin Alley', 77, 450, 960, 'alley'), ('Bankers Alley', 168, 538, 663, 'alley'), ('Hotel Alley', 268, 538, 750, 'alley'), ('Produce Alley', 263, 875, 960, 'alley'), ('Crowdus Alley', 557, 538, 663, 'alley'), ('Blue Alley', 557, 750, 875, 'alley')],
        h=[('Hall Street', 300, 25, 313, 'street'), ('Swiss Avenue', 390, -62, 600, 'street'), ('Ross Avenue', 450, -112, 600, 'street'), ('Pacific Avenue', 538, -112, 600, 'street'), ('Elm Street', 663, -112, 640, 'main'), ('Commerce Street', 750, -330, 640, 'main'), ('Young Street', 875, -237, 600, 'street'), ('Cadiz Street', 960, -62, 450, 'street'), ('Corinth Street', 1050, 25, 450, 'street')]),
    'west_dallas': dict(surface='dirt', half=3.6, walk=0, main_half=4.4, wobble=2.5,
        v=[('Fish Trap Road', -660, 530, 700, 'street'), ('Muncie Street', -740, 470, 770, 'street'), ('Bayonne Street', -815, 470, 770, 'street'), ('Winnetka Road', -885, 530, 770, 'street'), ('Cement City Lane', -955, 530, 740, 'street')],
        h=[('Eagle Ford Road', 600, -1010, -610, 'main'), ('Chapel Street', 530, -955, -660, 'street'), ('Herbert Street', 700, -955, -660, 'street'), ('River Street', 770, -885, -740, 'street')]),
    'joplin': dict(surface='brick', half=5, walk=2.8, main_half=6.5, wobble=0,
        v=[('Depot Street', 1060, -1480, -1130, 'street'), ('Main Street', 1205, -1530, -1080, 'main'), ('Joplin Avenue', 1135, -1205, -1130, 'street'), ('Virginia Avenue', 1290, -1480, -1130, 'street'), ('Kentucky Avenue', 1375, -1390, -1205, 'street'), ('Miners Alley', 1145, -1325, -1205, 'alley'), ('Hideout Alley', 1118, -1480, -1390, 'alley')],
        h=[('Broadway', -1130, 1060, 1290, 'street'), ('Second Street', -1205, 1060, 1375, 'main'), ('Fourth Street', -1325, 1060, 1375, 'street'), ('Main Cross', -1390, 1060, 1375, 'street'), ('Seventh Street', -1480, 1060, 1290, 'street')]),
    'gibsland': dict(surface='dirt', half=4.2, walk=1.8, main_half=5, wobble=2,
        v=[('Church Street', 1545, 1345, 1550, 'street'), ('Depot Lane', 1650, 1390, 1540, 'street')],
        h=[('Main Street', 1450, 1440, 1720, 'main'), ('Pine Street', 1390, 1545, 1650, 'street'), ('Bayou Street', 1535, 1545, 1650, 'street')]),
    'boise_city': dict(surface='dirt', half=5, walk=2, main_half=7, wobble=0,
        v=[('Main Street', -1592, -1160, -900, 'main'), ('Cimarron Avenue', -1500, -1110, -985, 'street'), ('Dust Street', -1690, -1110, -930, 'street')],
        h=[('Railroad Avenue', -1050, -1740, -1450, 'main'), ('Tabernacle Street', -985, -1690, -1500, 'street'), ('North Street', -1110, -1690, -1500, 'street')]),
    'grapevine': dict(surface='dirt', half=4.2, walk=1.8, main_half=4.8, wobble=1.5,
        v=[('Dooley Street', -690, 20, 120, 'street')], h=[('Main Street', 66, -780, -590, 'main')]),
    'kilgore': dict(surface='dirt', half=4.5, walk=2, main_half=5.5, wobble=1,
        v=[('Main Street', 962, 730, 930, 'main')], h=[('Drillers Row', 850, 900, 1040, 'street'), ('Derrick Street', 775, 962, 1040, 'street')]),
    'stringtown': dict(surface='gravel', half=4.6, walk=0, main_half=4.8, wobble=0,
        v=[('Highway 73', 40, -520, -340, 'main')], h=[('Atoka Street', -430, -20, 110, 'street')]),
}
TOWN_NAMES = dict(dallas='Dallas', west_dallas='West Dallas', joplin='Joplin', gibsland='Gibsland', boise_city='Boise City', grapevine='Grapevine', kilgore='Kilgore', stringtown='Stringtown')
# Places that stand in a town but are not one of its five official ids.
IN_TOWN = dict(grapevine_store='grapevine', grapevine_bank='grapevine', kilgore_saloon='kilgore', kilgore_bank='kilgore', stringtown_dance='stringtown', stringtown_jail='stringtown')

# Ground reserved for each kind of place: width along the street, depth, storeys.
SIZE = dict(bank=(18, 26, 2), train_station=(56, 24, 2), police=(24, 26, 2), hotel=(26, 44, 7), cafe=(14, 26, 1), newspaper=(20, 28, 4), theatre=(20, 34, 2), gunsmith=(12, 26, 2), clothing=(16, 34, 3), garage=(24, 26, 1), speakeasy=(16, 26, 2), fence=(16, 26, 2), armory=(38, 32, 2),
    hospital=(40, 30, 3), courthouse=(34, 28, 4), safehouse=(20, 24, 1), house=(18, 24, 1), camp=(44, 40, 0), store=(14, 24, 1), church=(16, 30, 1), docks=(50, 30, 1), dancehall=(28, 32, 1), motel=(50, 44, 1), jewelry=(12, 26, 2), doctor=(14, 26, 2), prison=(150, 120, 2), oilfield=(120, 100, 0), mine=(70, 56, 1),
    airfield=(250, 110, 1), bathhouse=(44, 34, 2), still=(22, 22, 1), quarry=(30, 26, 0), grain=(50, 40, 0), racetrack=(230, 140, 1), mill=(60, 46, 1), barber=(10, 24, 2), market=(58, 50, 1), gym=(18, 26, 2), lake=(18, 16, 1), ruin=(90, 60, 1), ranch=(70, 60, 1), radio=(34, 30, 1), cave=(16, 16, 0))
SIZE_ID = dict(dallas_mansion=(34, 44, 3), plantation_house=(60, 56, 2), cement_works=(110, 80, 3), revival_tent=(44, 44, 0), sharecropper_row=(80, 30, 1), hoover_camp=(50, 40, 0), relief_camp=(64, 50, 0), bayou_camp=(24, 24, 1), wd_camp=(46, 36, 0), stringtown_dance=(30, 34, 0), kilgore_field=(110, 100, 0),
    west_dallas_scrap=(44, 34, 1), boise_hotel=(20, 26, 2), kansas_grain=(56, 40, 0), dallas_garage=(26, 28, 1), dallas_cafe=(14, 30, 2), white_rock=(20, 16, 1), shreveport_fence=(24, 30, 1), parker_house=(16, 26, 1), barrow_station=(24, 28, 1), joplin_hideout=(18, 40, 2), dexfield_park=(60, 50, 0), joplin_police=(22, 34, 2), west_dallas_church=(16, 26, 1), gibsland_church=(16, 30, 1), boise_church=(20, 28, 1))
NO_LOT = {'red_river_bridge', 'grapevine_road', 'eastham_culvert', 'ambush_site'}
# A street each town place faces, where the nearest one is not the right one.
FACE = dict(dallas_station='Houston Street', dallas_speakeasy='Lamar Avenue', dallas_garage='Commerce Street', dallas_guns='Elm Street', dallas_bank='Elm Street', dallas_pawn='Elm Street', dallas_jazz='Elm Street', dallas_theatre='Harwood Street', dallas_paper='Akard Street', dallas_hotel='Ervay Street', dallas_cafe='Griffin Street', dallas_barber='Crowdus Street',
    dallas_tailor='Young Street', dallas_market='Corinth Street', dallas_boxing='Record Street', dallas_court='Pacific Avenue', dallas_police='Pacific Avenue', dallas_mansion='Swiss Avenue', dallas_hospital='Ross Avenue', dallas_armory='Young Street', barrow_station='Eagle Ford Road', west_dallas_store='Eagle Ford Road', west_dallas_church='Chapel Street', parker_house='Herbert Street',
    west_dallas_scrap='Cement City Lane', wd_camp='Cement City Lane', joplin_hideout='Main Cross', joplin_bank='Main Street', joplin_jeweler='Fourth Street', joplin_police='Main Street', joplin_station='Depot Street', joplin_saloon='Main Cross', commerce_garage='Second Street', platte_doctor='Main Cross', gibsland_cafe='Main Street', gibsland_bank='Main Street', gibsland_store='Main Street',
    gibsland_church='Church Street', boise_store='Main Street', boise_bank='Main Street', boise_hotel='Railroad Avenue', boise_church='Tabernacle Street', grapevine_store='Main Street', grapevine_bank='Main Street', kilgore_saloon='Main Street', kilgore_bank='Main Street', stringtown_dance='Highway 73', stringtown_jail='Highway 73')

# Where long roads leave each town: end points of streets.
GATES = dict(dallas=[(-330, 750), (125, 300), (640, 663), (640, 750), (125, 1050), (600, 390), (25, 300), (-62, 390), (450, 1050)], west_dallas=[(-610, 600), (-1010, 600), (-740, 470), (-815, 470), (-885, 770), (-660, 700), (-740, 770)],
    joplin=[(1205, -1080), (1375, -1205), (1205, -1530), (1375, -1390), (1060, -1480), (1290, -1480), (1060, -1130)], gibsland=[(1440, 1450), (1720, 1450), (1545, 1550), (1545, 1345)], boise_city=[(-1450, -1050), (-1592, -900), (-1592, -1160), (-1740, -1050)],
    grapevine=[(-780, 66), (-590, 66), (-690, 20)], kilgore=[(962, 730), (900, 850), (962, 930), (1040, 850)], stringtown=[(40, -520), (40, -340), (-20, -430), (110, -430)])
# Links from src/data/locations.js use place ids; these places are reached through their town.
VIA_TOWN = dict(grapevine_store='grapevine', kilgore_field='kilgore_field', stringtown_dance='stringtown')
VIA = {('dallas', 'west_dallas'): [(-420, 738), (-560, 660)], ('west_dallas', 'grapevine_store'): [(-780, 330)], ('dallas', 'stringtown_dance'): [(110, 180), (70, 30), (105, -165)], ('red_river_bridge', 'enid_armory'): [(-962, -300)], ('grapevine_store', 'red_river_bridge'): [(-930, -140)],
    ('dallas', 'huntsville_diner'): [(125, 1150), (190, 1260)], ('commerce_mine', 'joplin'): [(940, -1070)], ('kilgore_field', 'shreveport_docks'): [(1110, 1090)], ('dallas', 'white_rock'): [(680, 370)]}
EXTRA_LINKS = [('kilgore_field', 'kilgore', 'road'), ('kilgore', 'white_rock', 'dirt'), ('ghost_town', 'cement_works', 'dirt'), ('dust_farm', 'boise_city', 'dirt'), ('relief_camp', 'radio_mast', 'dirt'), ('kansas_grain', 'boise_city', 'dirt'), ('kansas_grain', 'enid_airfield', 'dirt'), ('enid_airfield', 'enid_armory', 'dirt'), ('ozark_still', 'ozark_cabin', 'dirt'), ('ozark_still', 'ozark_mine_cave', 'dirt'), ('joplin', 'joplin_quarry', 'dirt'),
    ('gibsland', 'bayou_camp', 'dirt'), ('gibsland', 'methvin_farm', 'dirt'), ('methvin_farm', 'ambush_site', 'dirt'), ('gibsland', 'cole_house', 'dirt'), ('shreveport_docks', 'shreveport_fence', 'dirt'), ('shreveport_fence', 'juke_joint', 'dirt'), ('red_crown', 'platte_store', 'highway'), ('kilgore_field', 'juke_joint', 'dirt'), ('red_river_bridge', 'pritchard_farm', 'dirt'),
    ('grapevine_store', 'love_field', 'dirt'), ('stringtown_dance', 'state_line_store', 'road'), ('state_line_store', 'fayetteville_store', 'dirt'), ('love_field', 'dallas', 'dirt'), ('grapevine_road', 'grapevine_store', 'dirt'), ('hoover_camp', 'cotton_gin', 'dirt'), ('plantation_house', 'eastham_farm', 'dirt'), ('ambush_site', (1560, 2180), 'dirt'),
    ('iowa_farm', 'drive_diner', 'dirt'), ('eastham_culvert', 'eastham_farm', 'dirt')]
# Links that other roads already serve: by the highway bridge and Gibsland.
COVERED_LINKS = {('juke_joint', 'cole_house'), ('cole_house', 'plantation_house')}
# Highways and tracks that leave the map.
EXITS = [('joplin', (1330, -2519), 'highway'), ('boise_city', (-2519, -1190), 'road'), ('gibsland', (2519, 1560), 'road'), ('eastham_farm', (560, 2519), 'road'), ('west_dallas', (-2519, 1080), 'highway'), ('cotton_gin', (-1150, 2519), 'dirt'), ('hot_springs', (2519, 60), 'road'), ('dexfield_park', (-300, -2519), 'dirt')]
KINDS = dict(highway=(4.2, 'asphalt', 45), road=(3.5, 'gravel', 35), dirt=(2.6, 'dirt', 25), street=(5.5, 'brick', 25), alley=(2.0, 'dirt', 10))
PAVED = [('dallas',)]

TUNNELS = [
    dict(id='storm_drain', kind='storm_drain', name='Pacific Avenue storm drain', half=1.35, height=2.1,
        pts=[(-500, 818), (-440, 815), (-370, 800), (-290, 765), (-215, 700), (-150, 610), (-90, 562), (25, 551), (125, 551), (200, 575), (201, 640)],
        portals=[(0, 'outfall'), (-1, 'cellar')], ladders=[(4, 'Record Street manhole'), (7, 'Griffin Street manhole'), (8, 'Akard Street manhole')], chambers=[(4, 4.5, 'Junction chamber'), (7, 3.5, 'Overflow vault')]),
    dict(id='elm_branch', kind='storm_drain', name='Elm Street branch', half=1.0, height=1.9, joins='storm_drain', pts=[(125, 551), (225, 552), (338, 600), (430, 640), (500, 650)], portals=[(-1, 'manhole')], ladders=[(2, 'Harwood Street manhole')], chambers=[]),
    dict(id='lead_mine', kind='mine', name='Lead and zinc workings', half=1.6, height=2.4, pts=[(864, -1000), (908, -962), (975, -1000), (1030, -1062), (1085, -1100), (1150, -1160), (1165, -1262), (1100, -1330), (1105, -1405)],
        portals=[(0, 'adit'), (-1, 'cellar')], ladders=[(3, 'Air shaft')], chambers=[(2, 9, 'Stope'), (4, 7, 'Pillar room'), (6, 4, 'Powder magazine')]),
    dict(id='mine_quarry', kind='mine', name='Quarry drift', half=1.4, height=2.2, joins='lead_mine', pts=[(1150, -1160), (1250, -1240), (1370, -1370), (1440, -1560), (1515, -1610)], portals=[(-1, 'adit')], ladders=[], chambers=[(2, 6, 'Flooded stope')]),
    dict(id='bluff_cave', kind='cave', name='Bluff Dweller Cave', half=2.2, height=3.2, pts=[(1920, -1250), (1945, -1275), (1950, -1320), (1985, -1350), (2035, -1345)], portals=[(0, 'cave_mouth')], ladders=[], chambers=[(2, 8, 'Council chamber'), (4, 11, 'Drip hall')]),
]

def region(x, z):
    if x >= 1130 and z >= 480: return 'louisiana'
    if x >= 960 and -480 <= z < 480: return 'arkansas'
    if z >= -205: return 'texas'
    return 'missouri' if x >= 345 else 'oklahoma'

def district(town, x, z):
    if town != 'dallas': return town
    if z < 480: return 'swiss_avenue' if x > 230 else 'residential'
    if x < -75: return 'railyards'
    if z > 905: return 'market'
    return 'deep_ellum' if x > 420 else 'downtown'

# Footpaths: people on foot, hunters, fishermen, bootleggers.
PATHS = [('hoover_camp', 'dallas_boxing', 'foot'), ('hoover_camp', 'storm_drain', 'foot'), ('barrow_station', 'wd_camp', 'foot'), ('wd_camp', 'cement_works', 'foot'), ('parker_house', 'hoover_camp', 'foot'), ('ozark_cabin', 'ozark_mine_cave', 'foot'), ('ozark_still', 'fayetteville_store', 'foot'), ('commerce_mine', 'joplin_station', 'foot'), ('joplin_quarry', 'joplin_jeweler', 'foot'),
    ('methvin_farm', 'cole_house', 'foot'), ('bayou_camp', 'lumber_mill', 'foot'), ('bayou_camp', 'gibsland_church', 'foot'), ('sharecropper_row', 'revival_tent', 'foot'), ('juke_joint', 'eastham_farm', 'foot'), ('juke_joint', 'huntsville_diner', 'foot'), ('dexfield_park', 'drive_diner', 'foot'), ('dexfield_park', 'red_crown', 'foot'), ('cattle_ranch', 'pritchard_farm', 'farm_track'),
    ('ghost_town', (-1960, 330), 'foot'), ('stringtown_jail', 'stringtown_dance', 'foot'), ('kansas_grain', 'boise_store', 'foot'), ('dust_farm', 'relief_camp', 'farm_track'), ('state_line_store', 'stringtown_dance', 'foot'), ('white_rock', 'dallas_mansion', 'foot'), ('white_rock', 'kilgore_bank', 'river_trail'), ('plantation_house', 'shreveport_fence', 'river_trail'), ('huntsville_diner', 'revival_tent', 'river_trail'),
    ('grapevine_store', 'cattle_ranch', 'farm_track'), ('love_field', 'dallas_hospital', 'foot'), ('hot_springs', 'fayetteville_store', 'river_trail'), ('enid_airfield', 'enid_armory', 'farm_track'), ('cotton_gin', 'hoover_camp', 'river_trail'), ('ambush_site', 'plantation_house', 'foot')]
