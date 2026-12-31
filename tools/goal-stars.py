#!/usr/bin/env python3
"""The word of a goal that is painted yellow stands between two stars: "Go to the *bank*". Only SBCInstruments::PaintMarked reads them.
Every other place that shows a goal has to take them out with BCStyle::Plain or ABCMissionRun::NoStars, or the player sees the stars.   python3 tools/goal-stars.py"""
import glob, json, re, sys
bad = 0
GOAL = re.compile(r'GetObjectiveText\(\)|\bStage(?:\.|->)Objective\b|\bObjective\.Text\b|\bHud\.(?:Line|Now)\b|\bJob\.Objective\b')
SHOWS = re.compile(r'\b(?:Live)?Words\([^;]*EFace|\bP\.(?:Text|Paragraph)\(|\b(?:AddSubtitle|ShowToast|ShowHint|PutHint|ShowTitleCard|OfferUse|OpenBallot|SetStringField)\(|\b(?:Label|Detail|Question)\s*=(?!=)|\b(?:Prompt|Option|View|Entry|Out)\.\w+\s*=(?!=)|SaveStringToFile')
READS = re.compile(r'\b(?:Plain|NoStars|PaintMarked)\(')
for name in sorted(glob.glob('unreal/BonnieClyde/Source/**/*.cpp', recursive=True)):
    if re.search(r'Test\.cpp$|NextCheck', name):
        continue
    text = re.sub(r'//[^\n]*', '', open(name, encoding='utf-8').read())
    for one in re.finditer(r'[^;{}]+;', text):
        s = one[0]
        # FBCMissionView is cleaned where it is filled (GetMissionView), so whoever shows Job.Objective has it clean already.
        if GOAL.search(s.replace('Job.Objective', '')) and SHOWS.search(s) and not READS.search(s):
            bad += 1
            print('%s:%d shows a goal with its stars: %s' % (name, text.count('\n', 0, one.start() + len(s) - len(s.lstrip())) + 1, ' '.join(s.split())[:140]))


def walk(o, key, where):
    global bad
    if isinstance(o, dict):
        for k, v in o.items():
            walk(v, k, o.get('id', where) if isinstance(o.get('id'), str) else where)
    elif isinstance(o, list):
        for v in o:
            walk(v, key, where)
    elif isinstance(o, str) and '*' in o and (key != 'objective' or o.count('*') != 2):
        bad += 1
        print('%s: %s: only a goal has stars, and two of them: "%s"' % (where, key, o[:90]))


for name in ('missions', 'encounters'):
    walk(json.load(open('unreal/BonnieClyde/Content/Data/%s.json' % name, encoding='utf-8')), '', name)
print('%d places would show stars' % bad if bad else 'every goal is shown without its stars')
sys.exit(bool(bad))
