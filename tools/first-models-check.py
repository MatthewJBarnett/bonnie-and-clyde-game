#!/usr/bin/env python3
"""Does the short import of Grapevine (BC_PART=town) bring what stands in no plan of the town: things one picks up, the cars of the train, cars and guns, the names on vans?
Runs the real bc/import_art.py, bc/interaction.py and bc/slice.py with a hollow "unreal"; the art itself is not needed. People: first-people-check.py"""
import os
import re
import sys
from unittest.mock import MagicMock

GAME = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'unreal', 'BonnieClyde')
sys.dont_write_bytecode = True
u = sys.modules['unreal'] = MagicMock(name='unreal')
u.Paths.project_dir.return_value, u.Paths.project_content_dir.return_value, u.Paths.project_saved_dir.return_value = GAME + '/', GAME + '/Content/', GAME + '/Saved/'
u.Paths.convert_relative_path_to_full.side_effect = lambda p: p
sys.path.insert(0, os.path.join(GAME, 'Content', 'Python'))
from bc import brands, import_art, interaction, slice as cut  # noqa: E402

asked, pages = [], []
# A plan with nothing in it: whatever comes now comes for its own sake.
cut.models = lambda stage: set()
import_art.keep.say = import_art.log = lambda text: None
import_art.build = lambda only=None, first=None: asked.append(first)
import_art.first()
first = lambda area, name: import_art.is_first(area, dict(name=name), asked[0])

with open(os.path.join(GAME, 'Source', 'BCVehicles', 'Private', 'BCTrain.cpp'), encoding='utf-8') as file:
    source = file.read()
train = set(re.findall(r'"(locomotive|tender|caboose|coach|passenger_car|\w+car|gondola|hopper)"', source))
goods = {name for names in [*interaction.FIXED.values(), *(row[0] for row in interaction.SHAPES.values())] for name in names}

# The town itself, with everything hollow but the names on cars.
brands.fleet_pages, brands.material = lambda: {'door_0'}, lambda page: pages.append(page) or 'made'
for name in ('Plan', 'check', 'spawner', 'lay_ground', 'net_below', 'raise_houses', 'stand_ins', 'navigation', 'materials'):
    setattr(cut, name, MagicMock(name=name))
cut.Heights = type('Heights', (), dict(pave=lambda self, plan: None, near=lambda self, x, y: 0.0))
cut.Plan.return_value.start = (0, 0, 0)
cut.check.return_value = []
cut.warn = cut.log = lambda text: None
sys.modules['bc.stage'] = MagicMock()
try:
    cut.build_stage('L_Grapevine')
except RuntimeError:
    pass  # the hollow parts are not on trial

rows = [('things one picks up', sorted(n for n in goods if not first('furniture', n)), len(goods)), ('the train', sorted(n for n in train if not first('rail', n)), len(train)),
        ('cars and guns', [a for a in ('vehicles', 'weapons', 'nature', 'life') if not first(a, 'anything')], 4), ('the names on vans', [] if pages == ['door_0'] else ['door_0'], 1)]
for what, lost, count in rows:
    print('%s %s (%d)%s' % ('NO ' if lost or not count else 'yes', what, count, ': left out ' + ', '.join(lost) if lost else ''))
wrong = sum(bool(lost) or not count for _, lost, count in rows)
print('%d wrong' % wrong)
sys.exit(bool(wrong))
