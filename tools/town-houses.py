#!/usr/bin/env python3
"""Which houses belong to each of the small maps: Content/Data/town_houses.json, from buildings.json and the plan of bc/slice.py.
The game counts them when a map begins (UBCBuildingSubsystem::CountHouses) and names those that were never built.
  python3 tools/town-houses.py           writes the file
  python3 tools/town-houses.py --check   only says whether it is right; exit code 1 when not"""
import json
import os
import sys

sys.dont_write_bytecode = True
GAME = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'unreal', 'BonnieClyde', 'Content')
sys.path.insert(0, os.path.join(GAME, 'Python'))
from bc import slice as small  # noqa: E402

with open(os.path.join(GAME, 'Data', 'buildings.json'), encoding='utf-8') as f:
    buildings = json.load(f)
towns = {}
for name in small.STAGES:
    lots = tuple(small.Plan(name).lots)
    towns[name] = sorted(b['id'] for b in buildings if b['lot'].startswith(lots))
text = json.dumps(towns, indent=1) + '\n'
path = os.path.join(GAME, 'Data', 'town_houses.json')
if '--check' in sys.argv:
    try:
        with open(path, encoding='utf-8') as f:
            same = f.read() == text
    except FileNotFoundError:
        same = False
    print(', '.join(f'{k}: {len(v)} houses' for k, v in towns.items()) if same else 'town_houses.json does not fit buildings.json and bc/slice.py: python3 tools/town-houses.py')
    sys.exit(0 if same else 1)
with open(path, 'w', encoding='utf-8') as f:
    f.write(text)
print(path)
