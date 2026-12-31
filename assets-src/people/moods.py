"""What each spoken line says in the face and hands, for the game: python3 assets-src/people/moods.py [list <mood> | read <number>]
Writes unreal/BonnieClyde/Content/Data/faces.json: the faces themselves (edit them HERE: weights of the shapes in the models, 0 to 1, chin up and head aside in degrees)
and the lines by the hash in the name of their recording (vo_<hash>), ten signs each: the hash, the stress from 0 (tired, soft) over 4 (as always) to 9 (shouted), and what the words ask of the hands (CUES). Calm lines without stress are left out.
Words and sound decide together: the words from the three lists in assets-src/audio/recordings, the sound from voice_numbers.json (voice_numbers.py: pitch, effort, pace, tone of each recording),
always against the usual way of the same speaker. Street lines have their mood from the voice sheet. OWN wins over all."""
import collections, json, os, random, re, sys
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'); REC = os.path.join(ROOT, 'assets-src', 'audio', 'recordings')
# What hands and body do while somebody speaks (BCTalk.cpp). clip; how often in each mood; stress from, to; seconds; hold: goes on with the line; head: also close to a door; cue: comes when the words ask for it
GESTURES = [
    dict(clip='say_open', wry=1.6, wary=.6, calm=3, tense=1, sad=.8, amused=2, afraid=.8, angry=.6, seconds=1.7),
    dict(clip='say_left', wry=1.6, wary=.6, calm=2.2, tense=1, sad=1, amused=1.6, afraid=.8, angry=.5, seconds=1.9),
    dict(clip='say_both', wary=.4, calm=.8, tense=1.6, angry=1.6, amused=1.4, afraid=2, stress=[4, 9], seconds=2.0),
    dict(clip='say_down', wary=.8, tense=2, angry=3, calm=.5, stress=[4, 9], seconds=1.6),
    dict(clip='point', wary=.6, angry=1.4, tense=.3, stress=[6, 9], seconds=1.8, cue='p'),
    dict(clip='shrug', wry=1.4, wary=.4, calm=.4, sad=.7, amused=.6, stress=[0, 6], seconds=1.8, cue='s'),
    dict(clip='say_near', wary=1.2, tense=1.4, angry=.8, calm=.3, seconds=2.4, cue='l'),
    dict(clip='say_away', sad=2, afraid=.5, angry=.4, stress=[0, 5], seconds=3.0, cue='a'),
    dict(clip='idle_2', wry=1.6, wary=.6, calm=1, amused=1.2, angry=.6, tense=.4, stress=[0, 6], hold=1),
    dict(clip='idle_3', wry=1, wary=2.2, calm=.8, tense=1.1, angry=1, stress=[0, 6], hold=1),
    dict(clip='laugh', amused=.9, stress=[5, 9], seconds=2.3),
    dict(clip='nod', wry=.4, calm=.7, amused=.5, sad=.5, seconds=1.4, head=1, cue='y'),
    dict(clip='refuse', wary=.4, angry=.7, sad=.6, afraid=.6, seconds=1.8, head=1, cue='n'),
]
CUES = (
    ('l', r"(\((whispers|quietly)|between (us|you and me)|don't tell|nobody (must|else) know|listen,|keep your voice)"),
    ('s', r"(i don't know|who knows|what can (i|we|you) do|it doesn't matter|i have no idea|^maybe\b|how should i)"),
    ('p', r"(over there\b|look at (that|the|him|her|this)|^(get|go|put|stay|you there|there's a|there he|there she|that's (him|her|the))\b|that way\b|behind (you|the)|(that|this) (car|man|house|door|window|bridge|truck)\b)"),
    ('n', r"^(no\b|never\b|not\b|nobody\b|i (don't|won't|can't|didn't)|we (can't|don't|won't)|it isn't|that isn't)"),
    ('y', r"^(yes|all right|of course|sure\b|right\b|good[.,]|i know\b|i will\b|thank you|you're right|then )"),
)
HERE = os.path.dirname(os.path.abspath(__file__)); DATA = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'Content', 'Data')
# brow_sad lifts the inner ends of the brows, lids_narrow the lower lids, mouth_corner_l and _r one corner each. Only the ten have these four; for everybody else, and for the ten
# with their older files, BCMood.cpp puts frown, blink and smile in their place. brow_up lifts the outer end most: alone it looks haughty.
FACES = {
    'calm': {},
    'tense': dict(brow_down=.42, frown=.16, lids_narrow=.25, nod=-2),
    'angry': dict(brow_down=.9, frown=.45, lids_narrow=.3, lips_wide=.16, nod=-5),
    'afraid': dict(brow_sad=.75, brow_up=.35, frown=.08, eyes_wide=.75, lips_wide=.2, jaw_open=.1, nod=3, tilt=-2),
    'sad': dict(brow_sad=.9, frown=.5, brow_up=.05, blink=.2, nod=-8, tilt=4),
    'amused': dict(smile=.72, lids_narrow=.5, brow_up=.12, nod=3, tilt=3),
    'hurt': dict(brow_down=.7, brow_sad=.25, lids_narrow=.6, blink=.3, lips_wide=.6, jaw_open=.2, nod=-4, tilt=4),
    'wry': dict(mouth_corner_l=.8, lids_narrow=.3, brow_up=.12, nod=2, tilt=4),
    'wary': dict(lids_narrow=.65, brow_down=.3, frown=.12, nod=-3, tilt=-3),
}
# Who smiles with one corner of the mouth, and with which: every quiet joke of theirs, and those they hear
WRY = dict(clyde='l', nelson='r', dillinger='r')
# distrust, when it is not shouted
DISTRUST = r"(who are you\b|who sent you|do i know you|how do (you|i) know|i don't (believe|trust)|you expect me|are you (sure|from the (police|bank)|with the police|telling)|what do you want|why (should|would) (i|we|you)|why are you (asking|here|telling)|what are you (doing|looking)|i know a false|is that true|too good to be true|you're lying|did you tell|how much do you want|what's in (it|that|there))"
STREET = {'afraid': 'afraid|screamed, running|whispered, crying|shaken|alarmed', 'tense': 'coughing, hurried|shivering|low, careful|firm|surprised', 'angry': 'annoyed|shocked, shouted|shouted', 'sad': 'ashamed, low'}
# the first that fits. Rather calm than wrong: only what is said about oneself, now
WORDS = (
    ('afraid', r"\b(my (hands?|knees|legs) (are|is|won't|still)[^.]*shak\w*|(i'm|you're) (still )?(shaking|trembling)|my heart is|i can't breathe)"),
    ('sad', r"(i'm (so |very )?sorry (about|for your)|i('ll)? miss (him|her|you|buck|my)|(he|she|buck|a man|they)('s|'re| is| are) (both )?dead\b|^goodbye, (bonnie|clyde|mama|buck|son)|i'm ashamed|can hardly walk|never see (him|her|you|them) again|i lost (my \w+|everything)|i have nothing left)"),
    ('afraid', r"(don't (shoot|hit|hurt|kill) |don't shoot!|help me!|help!|they're coming|they'll (kill|shoot|hang) (me|us|him)|he'll (kill|shoot) (me|us)|god help|frightens? me|i'm (scared|afraid of|frightened)|(hear|heard) the dogs|we're alive!|too fast!|please let me go|can't get out|(we're|i'm) trapped|have mercy|don't want to die|don't leave me)"),
    ('angry', r"(how dare|you're a liar|you lied|that's a lie|get out!|get out of it!|you('re a)? thief|stole my|that's (my|our) money|you cheat|shut up|damn|leave (him|her|us|me|them|my \w+) alone!|coward|i'll (kill|shoot) you|like to shoot you|traitor|fraud!|be quiet!|you'll never hold)"),
    ('amused', r"(\bha,? ha\b|a joke\b|funny|birthday!|wonderful!|congratulations|hooray|first prize|having a dance!|a good day\b|oh, good!|you beat (me|us)|a very good picture|fish are sliding|curtains!|i don't mind at all!)"),
    ('tense', r"(police(men|man)?\b|sheriff\b|deputies|hamer\b|ambush|shoot|quick|hurry|\brun!|get down|be careful|don't move|don't turn round|listen,|wait!|stop!|\(quietly\)|\(whispers\)|this is a robbery|hold on|dynamite|we have to (go|leave)|right now|behind us)"),
)
# start of the line -> mood; the words would say something else
OWN = {
    # The Man at His Own Funeral: nobody there is really sad except the ones who do not know
    "This is Ennis. Everybody thinks he is dead": 'amused', "Then we need something that weighs": 'amused', "You want to bury catfish": 'afraid', "I'm wanted for bank robbery, and now": 'amused',
    "A hundred and sixty pounds. There are a lot": 'amused', "Then I'm sorry for your loss": 'sad', "Yes. We were talking to him not long ago": 'amused', "Put the lid on tight": 'amused', "Do I look like a woman": 'tense', "You look like my Aunt Clothilde": 'amused',
    "Oh, dear Lord! That smell!": 'hurt', "He's been dead for four days": 'calm', "Close it, please": 'hurt', "He was a slow worker": 'calm', "(whispers) He's proposing": 'angry', "I'm not dead, Mr. Tuttle": 'angry', "Fontenot? But you drowned": 'afraid', "He's alive! Thank the Lord": 'amused',
    "The mill said he was dead": 'amused', "I know a lady at the Dallas Dispatch": 'amused', "No newspapers, please": 'afraid', "I waited for you to come and tell me": 'angry', "Then you'll have to come back from the dead": 'amused', "All that work, for a coffin": 'amused', "He's alive, and they've got the money": 'amused',
    # others the words get wrong
    "If they don't come, they're dead": 'calm', "It's good that they're dead": 'angry', "I lost my way, sir": 'calm', "I crashed because I lost": 'calm', "Did you think they'd come here": 'calm', "Let's go and look! Come on!": 'calm', "All right, there are no brushes": 'tense', "Clyde, you have to help me! You play": 'amused',
    "Don't stop! Keep running!": 'tense', "Somebody should call the police": 'tense', "I'm all right. I just need": 'calm', "All right! I'm moving!": 'afraid', "Leave them alone! Their pistols": 'afraid', "Look out!": 'afraid', "I don't even smoke cigars": 'angry', "I'm sorry! I only meant it as a joke": 'sad',
    "I saw them, Bonnie. I saw two": 'sad', "I was in the car, Mama": 'sad', "Now! Shoot them": 'angry', "Then let's be quick": 'calm', "Hamer did that once": 'calm', "How do you know there are no police": 'calm',
    "And if Celeste says yes": 'afraid', "Does anybody want to say something about our brother": 'sad', "They're both dead, Clyde": 'sad', "Goodbye, Bonnie Parker": 'sad',
}
def key(text):
    h = 2166136261
    for b in text.strip().encode(): h = ((h ^ b) * 16777619) & 0xffffffff
    return '%08x' % h
# words that say something only when the voice says it too
HINTS = dict(
    sad=r"\b(sorry|died|dead\b|killed|buried|funeral|widow|miss(ed)? |alone|lost |used to|never came|wish |mother|mama|home\b|goodbye|hurts?\b|tired|can't remember|too late|ashamed|son\b|brother|years ago|old man|cry|my fault|shouldn't have|i'll never (have|see))",
    afraid=r"\b(please|help|can't|don't let|bleeding|shot\b|dogs|find us|they'll (kill|shoot|find|hang)|hide|kill|die\b|dark|fire|hurt|god\b|gone\b|he knows|look out)",
    angry=r"\b(liar?s?\b|lied|cheat|stole|steal|thie(f|ves)|my (money|car|store|hat|name|bank|farm|dog)|your fault|you (never|always|told|said|promised|sold|took|moved|asked|killed|shot|left)|get out of my|get off my|don't you|that's enough|nobody (tells|asked)|arrest|owe|pay me|shame)",
    amused=r"\b(thank|good\b|wonderful|beautiful|love|happy|glad|pretty|dance|music|song|birthday|married|we did it|won\b|prize|pie\b|sing|famous|free\b|rich|cook|supper|beans|cake|alive|lucky|fun|show|circus|elephant|lion|soap|balloon|pig|chicken|fish|cigar|hat\b)",
)
# a report: somebody reads out or tells what happened to others. The words are terrible, the face of the one who reads is not
def report(low): return len(low) > 60 and not re.search(r"\b(i|i'm|i'll|i've|me|my|we|we're|us|our|you|you're|your)\b", low)
def words_of(text):
    low = text.lower();
    if report(low) and '!' not in low: return 'calm'
    found = next((m for m, words in WORDS if re.search(words, low)), 'calm')
    # who talks long and quietly, or tells what somebody else said, is calm
    return 'calm' if '!' not in text and len(text) > (110 if found == 'sad' else 70) or ' told this newspaper' in low else found
def sounds(texts):
    """hash of the words -> (raised, low, breath): how far from the usual way of the speaker, in the spread of all; the mean where several people say it"""
    N = json.load(open(os.path.join(HERE, 'voice_numbers.json')))['files']; by = {v['id']: v.get('by') for v in json.load(open(os.path.join(DATA, 'voices.json')))}; rows = []
    for n, (sec, loud, reach, effort, pitch, wide, move, end, tone) in N.items():
        if n[3:11] in texts and pitch > 0: rows.append((n[3:11], by.get(n) or n[12:] or n, (loud, effort, pitch, wide, move, tone, len(re.sub(r'\W', '', texts[n[3:11]])) / max(.3, sec))))
    who = collections.defaultdict(list); [who[w].append(x) for _, w, x in rows]; mean = lambda v: [sum(c) / len(c) for c in zip(*v)]
    # somebody with three lines has no usual way yet: men or women in general count along
    sexes = {f: mean([mean(v) for v in who.values() if (mean(v)[2] > 18.5) == f]) for f in (True, False)}
    usual = {w: [(sum(c) + 2 * g) / (len(v) + 2) for c, g in zip(zip(*v), sexes[mean(v)[2] > 18.5])] for w, v in who.items()}
    off = [(k, [a - b for a, b in zip(x, usual[w])]) for k, w, x in rows]; spread = [(sum(x[i] ** 2 for _, x in off) / len(off)) ** .5 for i in range(7)]; out = collections.defaultdict(list)
    for k, x in off: l, e, f, wide, move, tone, pace = [a / b for a, b in zip(x, spread)]; out[k].append(((e + f) / 2 + .15 * l, -(f * .8 + move + .6 * wide + .8 * pace + .5 * e) / 3.7, -(tone + .5 * l) / 1.5, e - f))
    return {k: mean(v) for k, v in out.items()}
def mood(text, sound=None):
    """(mood, stress 0 to 9)"""
    own = next((m for start, m in OWN.items() if text.startswith(start)), None); found = words_of(text); low = text.lower(); near = re.search(r"\b(i|i'm|i'll|i've|me|my|we|we're|we'll|us|our|you|you're|you'll|your)\b", low); hint = lambda m: re.search(HINTS[m], low) and (m == 'amused' or near)
    if sound is None: return own or found, 6 if '!' in text else 4
    up, down, breath, rough = sound; stress = max(0, min(9, round(4 + 2.4 * up - (.8 * down if down > 0 else 0))))
    if own: return own, stress
    if report(low) and '!' not in low: return 'calm', stress
    if up > .85:  # raised
        if found in ('angry', 'afraid', 'amused'): return found, stress
        if found == 'sad': return 'afraid', stress
        if hint('amused') and not hint('afraid') and not hint('angry'): return 'amused', stress
        if hint('angry') and not (hint('afraid') and rough < 0): return 'angry', stress
        if hint('afraid'): return 'afraid', stress
        return 'tense', stress
    if found in ('angry', 'afraid') and up < -.35 and breath < .4: return ('tense' if down < .5 else 'sad'), stress
    if found == 'tense' and up < -.3 and breath < .3 and down < .4: return 'calm', stress
    if found == 'amused' and up < -.7: return 'calm', stress
    if found != 'calm': return found, stress
    if up > .55:
        for m in ('angry', 'afraid', 'amused'):
            if hint(m) and (m != 'angry' or rough > -.2): return m, stress
        return ('tense' if '?' not in text else 'calm'), stress
    if down > .75 and up < .1: return ('sad' if hint('sad') or down > 1.25 else 'calm'), stress
    if down > .4 and up < 0 and hint('sad'): return 'sad', stress
    if breath > 1.1: return 'tense', stress  # half whispered
    if down < -.55 and up > -.4 and hint('amused') and '?' not in text: return 'amused', stress  # quick and lively
    return 'calm', stress
def feeling(text, sound):
    m, stress = mood(text, sound)
    own = any(text.startswith(start) for start in OWN)
    return ('wary' if m in ('calm', 'tense') and not own and stress < 7 and len(text) < 110 and re.search(DISTRUST, text.lower()) else m), stress
def cue(text, mood, sound):
    low = text.lower(); found = next((c for c, words in CUES if re.search(words, low)), '.')
    if found == '.' and sound and sound[2] > 1.2: return 'l'
    return 'a' if found == '.' and mood == 'sad' and sound and sound[1] > .7 else found
def lines():
    street = {s: m for m, list_ in STREET.items() for s in list_.split('|')}; texts, sheet = {}, {}
    for n in ('story', 'side'):
        for mission in json.load(open(os.path.join(REC, n + '_lines.json')))['missions']:
            for l in mission['lines']: texts[key(l['text'])] = l['text']
    for l in json.load(open(os.path.join(REC, 'street_lines.json')))['lines']: texts[key(l['text'])] = l['text']; sheet[key(l['text'])] = street.get(l['mood'], 'calm')
    heard = sounds(texts); out = {}
    for k, t in texts.items(): m, stress = feeling(t, heard.get(k)); out[k] = (sheet[k] if sheet.get(k, 'calm') != 'calm' or k in sheet and stress < 6 else m, stress, t)
    return out, heard
if __name__ == '__main__':
    L, heard = lines()
    if sys.argv[1:2] == ['list']: print('\n'.join(sorted('%d %s' % (q, t) for m, q, t in L.values() if m == sys.argv[2]))); sys.exit()
    if sys.argv[1:2] == ['read']:
        random.seed(int(sys.argv[3]) if len(sys.argv) > 3 else 1); [print('%-6s %d  %5.1f %5.1f %5.1f  %s' % (*L[k][:2], *heard[k][:3], L[k][2][:150])) for k in random.sample(sorted(heard), int(sys.argv[2]))]; sys.exit()
    unused = [s for s in OWN if not any(t.startswith(s) for _, _, t in L.values())]
    if unused: print('no such line any more:', unused)
    by = {m: ' '.join(sorted(k + str(q) + cue(L[k][2], v, heard.get(k)) for k, (v, q, _) in L.items() if v == m and (m != 'calm' or q not in (3, 4, 5) or cue(L[k][2], v, heard.get(k)) != '.'))) for m in FACES}
    path = os.path.join(DATA, 'faces.json')
    with open(path, 'w', newline='\n') as f: json.dump(dict(note='written by assets-src/people/moods.py', faces=FACES, wry=WRY, gestures=GESTURES, lines=by), f, indent=1); f.write('\n')
    n = len(heard); print({m: sum(v == m for v, _, _ in L.values()) for m in FACES}, 'of the recorded:', {m: '%d%%' % round(100 * sum(L[k][0] == m for k in heard) / n) for m in FACES}, os.path.getsize(path) // 1024, 'KB')
