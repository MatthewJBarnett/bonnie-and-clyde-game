#!/usr/bin/env python3
"""The short import of Grapevine (BC_PART=town) brings the body of everybody who gives a job of the small game or speaks in it.
Runs the real functions of bc/characters.py without Unreal."""
import ast, json, os, re, sys, types
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(ROOT, 'unreal', 'BonnieClyde')
tree = ast.parse(open(os.path.join(GAME, 'Content/Python/bc/characters.py'), encoding='utf-8').read())
want = [n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name == 'first_words' or isinstance(n, ast.Assign) and getattr(n.targets[0], 'id', '') == 'FIRST_MISSIONS']
paths = types.SimpleNamespace(convert_relative_path_to_full=lambda p: p, project_content_dir=lambda: os.path.join(GAME, 'Content'), project_dir=lambda: GAME)
space = dict(os=os, re=re, json=json, unreal=types.SimpleNamespace(Paths=paths))
exec(compile(ast.Module(want, []), 'characters.py', 'exec'), space)
words = space['first_words']()
data = lambda n: json.load(open(os.path.join(GAME, 'Content/Data', n), encoding='utf-8'))
people = {r['id'] for r in data('residents.json')}
offers = re.findall(r'^\+Offers=(\w+)', open(os.path.join(GAME, 'Config/DefaultGame.ini'), encoding='utf-8').read(), re.M)
jobs = [m for m in data('missions.json') if m['id'] in offers or m['id'] in space['FIRST_MISSIONS']]
wrong = 0
for m in jobs:
    part = m.get('town') or m
    need = (set(re.findall(r'"([a-z_]+)"', json.dumps(part))) | {m.get('giver') if isinstance(m.get('giver'), str) else ''}) & people
    lost = sorted(need - words)
    print('%s %s: %s%s' % ('NO ' if lost else 'yes', m['id'], ', '.join(sorted(need)) or 'nobody by name', '; without a body: ' + ', '.join(lost) if lost else ''))
    wrong += len(lost)
print('%d wrong' % wrong)
sys.exit(bool(wrong))
