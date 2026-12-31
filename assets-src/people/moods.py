"""What each spoken line says in the face, for the game: python3 assets-src/people/moods.py [list <mood>]
Writes unreal/BonnieClyde/Content/Data/faces.json: the faces themselves (edit them HERE: weights of the shapes in the models, 0 to 1, chin up and head aside in degrees)
and the lines that are not calm, by the hash in the name of their recording (vo_<hash>). Reads the three lists in assets-src/audio/recordings.
Lines of the street have their mood from the voice sheet (street_lines.json). The story has none written down: words decide, and OWN below where they decide wrongly."""
import json, os, re, sys
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'); REC = os.path.join(ROOT, 'assets-src', 'audio', 'recordings')
# brow_up lifts the whole brow and most the outer end: alone it looks haughty. Only frown lifts the inner ends (figure.py, MORPHS), so grief and fear need it.
FACES = {
    'calm': {},
    'tense': dict(brow_down=.42, frown=.16, blink=.07, nod=-2),
    'angry': dict(brow_down=.9, frown=.45, eyes_wide=.12, lips_wide=.16, nod=-5),
    'afraid': dict(brow_up=.4, frown=.35, eyes_wide=.75, lips_wide=.2, jaw_open=.1, nod=3, tilt=-2),
    'sad': dict(frown=.85, brow_up=.1, blink=.22, nod=-8, tilt=4),
    'amused': dict(smile=.72, blink=.16, brow_up=.16, nod=3, tilt=3),
    'hurt': dict(brow_down=.8, blink=.5, lips_wide=.6, jaw_open=.2, nod=-4, tilt=4),
}
STREET = {'afraid': 'afraid|screamed, running|whispered, crying|shaken|alarmed', 'tense': 'coughing, hurried|shivering|low, careful|firm|surprised', 'angry': 'annoyed|shocked, shouted', 'sad': 'ashamed, low'}
# the first that fits. Rather calm than wrong: only what is said about oneself, now
WORDS = (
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
def mood(text):
    for start, m in OWN.items():
        if text.startswith(start): return m
    low = text.lower(); found = next((m for m, words in WORDS if re.search(words, low)), 'calm')
    # who talks long and quietly, or tells what somebody else said, is calm
    return 'calm' if '!' not in text and len(text) > (110 if found == 'sad' else 70) or ' told this newspaper' in low else found
def lines():
    street = {s: m for m, list_ in STREET.items() for s in list_.split('|')}; out = {}
    for n in ('story', 'side'):
        for mission in json.load(open(os.path.join(REC, n + '_lines.json')))['missions']:
            for l in mission['lines']: out[key(l['text'])] = (mood(l['text']), l['text'])
    for l in json.load(open(os.path.join(REC, 'street_lines.json')))['lines']: out[key(l['text'])] = (street.get(l['mood'], 'calm'), l['text'])
    return out
if __name__ == '__main__':
    L = lines()
    if sys.argv[1:2] == ['list']: print('\n'.join(sorted(t for m, t in L.values() if m == sys.argv[2]))); sys.exit()
    unused = [s for s in OWN if not any(t.startswith(s) for _, t in L.values())]
    if unused: print('no such line any more:', unused)
    by = {m: ' '.join(sorted(k for k, (v, _) in L.items() if v == m)) for m in FACES if m != 'calm'}
    path = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'Content', 'Data', 'faces.json')
    with open(path, 'w', newline='\n') as f: json.dump(dict(note='written by assets-src/people/moods.py', faces=FACES, lines=by), f, indent=1); f.write('\n')
    print({m: sum(v == m for v, _ in L.values()) for m in FACES}, os.path.getsize(path) // 1024, 'KB')
