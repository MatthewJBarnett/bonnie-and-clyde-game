"""Compares BCAlmanac.cpp with PyEphem. Needs: pip install ephem, a C++ compiler, and the small stand-in for CoreMinimal in shim/.
    python assets-src/environment/check_almanac.py"""
import ephem, math, os, random, subprocess, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); SRC = os.path.join(HERE, '..', '..', 'unreal', 'BonnieClyde', 'Source', 'BCEnvironment')
exe = os.path.join(tempfile.mkdtemp(), 'almanac')
subprocess.run(['g++', '-std=c++20', '-I' + os.path.join(HERE, 'shim'), '-I' + SRC + '/Public', '-I' + SRC + '/Private', '-o', exe, os.path.join(HERE, 'shim', 'almanac_main.cpp')], check=True)
r = random.Random(1); T = [(r.choice([1932, 1933, 1934]), r.randint(1, 12), r.randint(1, 28), r.randint(0, 23), r.randint(0, 59)) for _ in range(600)]
rows = subprocess.run([exe], input='\n'.join(' '.join(map(str, t)) for t in T), capture_output=True, text=True).stdout.strip().split('\n')
deg = math.degrees; worst = {}
def note(k, v, t):
    if v > worst.get(k, (-1,))[0]: worst[k] = (round(v, 3), t)
def sep(a, z, o): a1, z1, a2, z2 = math.radians(a), math.radians(z), float(o.alt), float(o.az); return deg(math.acos(max(-1, min(1, math.sin(a1) * math.sin(a2) + math.cos(a1) * math.cos(a2) * math.cos(z1 - z2)))))
for t, row in zip(T, rows):
    v = list(map(float, row.split())); ob = ephem.Observer(); ob.lat, ob.lon, ob.elevation = '32.78', '-96.80', 0; ob.date = ephem.Date(t) + 6 / 24
    sun, moon = ephem.Sun(ob), ephem.Moon(ob)
    if v[0] > 0: note('sun above horizon, degrees', sep(v[0], v[1], sun), t)
    note('sun at any time, degrees', sep(v[0], v[1], sun), t)
    if v[2] > 0: note('moon above horizon, degrees', sep(v[2], v[3], moon), t)
    note('moon lit share', abs(v[4] - moon.phase / 100), t); note('sun distance, au', abs(v[7] - sun.earth_distance), t)
    d = ephem.Observer(); d.lat, d.lon, d.elevation = '32.78', '-96.80', 0; d.date = ephem.Date(t[:3]) + 6 / 24
    note('sunrise, minutes', abs((d.next_rising(ephem.Sun()) - d.date) * 24 - v[5]) * 60, t); note('sunset, minutes', abs((d.next_setting(ephem.Sun()) - d.date) * 24 - v[6]) * 60, t)
    note('sidereal time, degrees', abs((deg(float(ob.sidereal_time())) - v[8] + 180) % 360 - 180), t); note('mirrored star field', abs(v[9] - 1), t)
    s = ephem.FixedBody(); s._ra, s._dec, s._epoch = math.radians(101.3), math.radians(-16.7), ob.date; ob.pressure = 0; s.compute(ob)
    if v[10] > 5: note('star at a known place, degrees', sep(v[10], v[11], s), t)
for k, v in worst.items(): print(f'{k:34} worst {v[0]:<8} at {v[1]}')
