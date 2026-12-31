#!/usr/bin/env python3
"""Every word that a player of the Grapevine game can see or hear, counted by place (docs/unreal/WORDS.md).
  python3 tools/words.py            the table and the first ten minutes; exit 1 if a place is over its limit
  python3 tools/words.py --rev REV  the same for an older state of the repository, without limits
  python3 tools/words.py --long     also the texts that are over
What people say in the street is counted as the game chooses it: BCBarks, BCMindTalk and BCLifeTalk leave out what is longer than ten words."""
import json, re, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REV = sys.argv[sys.argv.index('--rev') + 1] if '--rev' in sys.argv else None
DATA, SOURCE = 'unreal/BonnieClyde/Content/Data/', 'unreal/BonnieClyde/Source/'
MINUTES_LIMIT = 600  # words in the first ten minutes


def read(path):
    if REV:
        got = subprocess.run(['git', 'show', f'{REV}:{path}'], cwd=ROOT, capture_output=True, text=True)
        return got.stdout
    return (ROOT / path).read_text() if (ROOT / path).exists() else ''


def bucket(name):
    got = json.loads(read(DATA + name + '.json'))
    return got if isinstance(got, list) else list(got.values())


def words(text):
    return len(re.sub(r'\*', '', text).split())


def literals(text):
    return [t.replace('\\"', '"') for t in re.findall(r'TEXT\("((?:[^"\\]|\\.)*)"\)', text) if re.search(r'[a-z] |^[A-Z][a-z]+$', t)]


ini = read('unreal/BonnieClyde/Config/DefaultGame.ini')
OFFERS = re.findall(r'^\+Offers=(\w+)', ini, re.M)
PLACES = set(re.findall(r'^\+Places=(\w+)', ini, re.M))
MISSIONS = {m['id']: m for b in ('missions', 'encounters') for m in bucket(b)}
MONTH = '1933-05'
SHORT = 'MostWords' in read(SOURCE + 'BCAI/Private/BCBarks.cpp')  # does the game leave out long lines?


def town(stage, key):
    return (stage.get('town') or {}).get(key) or stage.get(key)


def said(stage):
    lines = town(stage, 'lines') or stage.get('say') or []
    return [l[1] for l in lines] + [l[1] for shot in stage.get('shots', []) for l in shot.get('lines', [])]


def job(name):
    found = MISSIONS.get(name, {'stages': []})
    return {**found, 'stages': (found.get('town') or {}).get('stages') or found['stages']}


def in_season(when):
    return (not when.get('from') or when['from'] <= MONTH) and (not when.get('before') or when['before'] > MONTH) and when.get('town') in (None, 'grapevine', 'dallas', 'west_dallas') and not when.get('after')


barks = [t for e in bucket('dialogue_barks') if in_season(e.get('when') or {}) for t in e['lines']]
residents = [r for r in bucket('residents') if (r['work'] in PLACES or r['home'] in PLACES or r['id'] == 'leland_frye') and not r.get('from')]
PLAIN = {'greet', 'cold', 'morning', 'night', 'rain', 'heat', 'duststorm', 'robbed', 'killed'}
people = [t for r in residents for k, v in r['barks'].items() if k in PLAIN for t in v] + [x['text'] for r in residents for x in r.get('rumours', []) if not x.get('from')]
if SHORT:
    barks, people = [t for t in barks if words(t) <= 10], [t for t in people if words(t) <= 10]


def sentences(text, most):
    parts = re.split(r'(?<!Mr)(?<!Mrs)(?<!Dr)(?<!St)(?<![A-Z])(?<=[.!?]) ', text)
    return ' '.join(parts[:most])


press = 'A headline and two sentences' in read(SOURCE + 'BCLife/Private/BCLifePress.cpp')
news = [n['headline'] + ' ' + (sentences(n['body'], 2) if press else n['body']) for n in bucket('news') if n.get('kind') == 'story' and n.get('paper') == 'dallas_dispatch' and in_season(n.get('when') or {})]
steps = read(SOURCE + 'BCUI/Private/BCUIFirstSteps.cpp')
hints = {}
for match in re.finditer(r'(?:Teach|Tell|PutHint)\(TEXT\("(\w+)"\), (.*)', steps):
    follow = steps[match.start():match.start() + len(match.group(0)) + 400].split(')))')[0] + ')'
    found = [t for t in literals(follow) if ' ' in t]
    if found:
        hints[match.group(1)] = found[-1]
front, game, settings = (read(SOURCE + 'BCUI/Private/' + f) for f in ('BCPagesFront.cpp', 'BCPagesGame.cpp', 'BCUISettings.cpp'))
toasts = re.search(r'bool ShortenForTown.*?\n\t}\n', read(SOURCE + 'BCUI/Private/BCUISubsystem.cpp'), re.S)
if toasts:
    messages = ['Wanted: you ran over somebody', 'Sam joined'] + re.findall(r'[({] ?TEXT\("[^"]*"\), TEXT\("([^"]*)"\) ?[)}]', toasts.group(0).split('};')[0])
else:
    every = ''.join(read(SOURCE + f) for f in ('BCLaw/Private/BCLawSubsystem.cpp', 'BCLaw/Private/BCLawCustody.cpp', 'BCLaw/Private/BCLawDirector.cpp', 'BCEconomy/Private/BCEconomySubsystem.cpp', 'BCEconomy/Private/BCRobberySubsystem.cpp', 'BCUI/Private/BCNotes.cpp'))
    messages = [t for line in every.split('\n') if re.search(r'Say\(FString\(\)|Notify\(|SendReceipt\(|ShowToast\(', line) for t in literals(line) if ' ' in t]
stills = [s['caption'] + ' ' + s.get('help', '') for s in json.loads(read(DATA + 'UI/stills.json') or '{"stills":[]}')['stills'] if re.search('grapevine|dallas', s['picture'])]
bank, side = job('bk_grapevine'), [job(i) for i in OFFERS]
choices = [o['text'] for m in [bank] + side for s in m['stages'] for o in s.get('options', [])]
goals = [g for m in [bank] + side for s in m['stages'] for g in [town(s, 'objective')] if g]
prompts = [s['prompt'] for m in [bank] + side for s in m['stages'] if s.get('prompt') and s['type'] != 'choice']
questions = [s['prompt'] for m in [bank] + side for s in m['stages'] if s.get('prompt') and s['type'] == 'choice']
fails = [s['failMessage'] for m in [bank] + side for s in m['stages'] if s.get('failMessage')]
seconds = [t for m in [bank] + side for s in m['stages'] for t in [town(s, 'help')] if t]

# place: (texts, most words in one text)
TABLE = {
    'First scene, spoken': ([t for s in job('gv_opening')['stages'] for t in said(s)], 25),
    'Talks of the bank job, spoken': ([t for s in bank['stages'] for t in said(s)], 28),
    'Talks of the other jobs, spoken': ([t for m in side for s in m['stages'] for t in said(s)], 40),
    'Townspeople with a name, spoken': (people, 10),
    'Said by chance in the street': (barks, 10),
    'Goals': (goals, 6),
    'Second sentences of goals': (seconds, 0),
    'Buttons of jobs': (prompts, 3),
    'Questions of jobs': (questions, 8),
    'Answers': (choices, 4),
    'Reasons for failing': (fails, 6),
    'Hints': (list(hints.values()), 10),
    'Messages': (messages, 5),
    'Newspaper, if one opens it': (news, 40),
    'Description of a job': ([m.get('blurb') or '' for m in [bank] + side], 8),
    'Things in the shops, description': ([i['desc'] for i in bucket('items') if i.get('desc')], 25),
    'Loading': (stills, 15),
    'First pages, all lines': ([t for t in literals(front)], 40),
    'Esc, jobs, shop, friends, all lines': ([t for t in literals(game)], 75),
    'Settings, names and help': ([t for t in literals(settings) if '|' not in t], 40),
}


def average(texts):
    return sum(map(words, texts)) / max(1, len(texts))


# The first ten minutes: somebody alone who takes the bank job at once, cuts the wire and goes in with guns. Rough: how many people one hears is assumed, not measured.
def first_minutes():
    stages, out = bank['stages'], {}
    names = {s['name']: i for i, s in enumerate(stages) if s['type'] == 'label'}
    way = list(range(0, names.get('p_wire', 0) + 3)) + list(range(names.get('plan', 0), names.get('door', 0) + 1)) + list(range(names.get('door', 0) + 1, names.get('door_safe', 0) + 2))
    if 'p_wire' not in names:  # the small game has a job of its own: with guns, the safe too, the police, the share
        ends = [names.get('_b2_0', 0), names.get('_b2_end', 0)]
        way = [i for i in range(len(stages)) if (i < names.get('con', 0) or i >= names.get('out', 0)) and not ends[0] <= i < ends[1]]
    way = [stages[i] for i in dict.fromkeys(way) if i < len(stages)]
    out['first scene'] = sum(map(words, TABLE['First scene, spoken'][0]))
    out['talks of the bank job'] = sum(words(t) for s in way for t in said(s))
    out['goals, buttons, questions, answers'] = sum(words(t) for s in way for t in [town(s, 'objective') or '', s.get('prompt') or ''] + [o['text'] for o in s.get('options', [])])
    out['second sentences (one in three)'] = round(sum(words(town(s, 'help') or '') for s in way) / 3)
    out['hints'] = sum(words(hints.get(i, '')) for i in ('gun', 'walk', 'use', 'map', 'town_work', 'town_car', 'crime', 'word_wanted'))
    out['six messages'] = round(6 * average(messages))
    out['six talks with townspeople'] = round(6 * average(people))
    # The most that the budget of the voices lets one player hear: a line of two seconds, then its pause (BCVoiceBudget). Fails when the number is not there any more.
    chance = int(600 / (2 + float(re.search(r'constexpr double Pause = ([\d.]+);', read(SOURCE + 'BCAI/Private/BCPerceptionSubsystem.cpp')).group(1))))
    out[f'{chance} lines by chance'] = round(chance * average(barks))
    out['two loading pictures'] = round(2 * average(stills))
    return out


def main():
    bad = 0
    print('| Where | Texts | Longest | Average | Limit |\n|---|---|---|---|---|')
    for place, (texts, most) in TABLE.items():
        texts = [t for t in texts if t]
        over = [t for t in texts if words(t) > most]
        print(f'| {place} | {len(texts)} | {max(map(words, texts), default=0)} | {average(texts):.1f} | {most} |')
        if over and not REV:
            bad += len(over)
            print(f'NO: {place}: {len(over)} of {len(texts)} have more than {most} words', file=sys.stderr)
        if '--long' in sys.argv:
            for t in sorted(over, key=words, reverse=True):
                print(f'    {words(t)}  {t}')
    parts = first_minutes()
    total = sum(parts.values())
    print('\nFirst ten minutes, about: ' + ', '.join(f'{k} {v}' for k, v in parts.items()) + f'. Together {total} words.')
    if total > MINUTES_LIMIT and not REV:
        bad += 1
        print(f'NO: the first ten minutes have more than {MINUTES_LIMIT} words', file=sys.stderr)
    return 1 if bad else 0


sys.exit(main())
