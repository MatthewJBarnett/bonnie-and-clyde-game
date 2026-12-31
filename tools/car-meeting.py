#!/usr/bin/env python3
"""How many people are hit by a player's car, with the numbers of UBCAISettings: 40,000 meetings per speed. Tells an error when it is too few or everybody.
The person stands in the way (within 120 cm of the middle), half of them turned away. See UpdateCars, SeeCar and TickPeople."""
import os, re, random, sys
H = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'unreal/BonnieClyde/Source/BCAI/Public/BCAISettings.h')).read()
def num(n): return float(re.search(r'float %s = ([\d.]+)f' % n, H).group(1))
def two(n): return [float(x) for x in re.search(r'%s = FVector2D\(([\d.]+), ([\d.]+)\)' % n, H).groups()]
NOTICE, EXTRA, MOST, LONG, ROOTED = map(num, ('CarNotice', 'CarNoticeExtra', 'CarNoticeMost', 'CarEscapeSeconds', 'CarRooted'))
SEEN, UNSEEN, FAST = two('CarStartSeen'), two('CarStartUnseen'), two('CarEscape')
FRONT, WIDE, PUSH = 200., 118., 1100.  # bumper before the middle; half the car and half a person; how quickly legs speed up, cm/s2
def hit(speed, rnd):
    if rnd.random() < ROOTED: return True
    here = (min(speed * NOTICE + EXTRA, MOST) - rnd.random() * speed * .1 - FRONT) / speed  # looked at ten times a second
    t = min(max(0., here - rnd.uniform(*(SEEN if rnd.random() < .5 else UNSEEN))), LONG); v = rnd.uniform(*FAST); up = min(t, v / PUSH)
    return abs(rnd.uniform(-WIDE, WIDE)) + PUSH * up * up / 2 + v * (t - up) < WIDE
rnd = random.Random(1); bad = 0
for mph in (10, 20, 30, 40, 50, 60):
    share = sum(hit(mph * 44.704, rnd) for _ in range(40000)) / 400.; low, high = (25, 65) if mph <= 30 else (50, 100); ok = low <= share <= high; bad += not ok
    print('%2d mph: %3.0f %% are hit%s' % (mph, share, '' if ok else '   WRONG, wanted %d to %d' % (low, high)))
sys.exit(bad > 0)
