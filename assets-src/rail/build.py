"""tools/blender.sh assets-src/rail/build.py <name>... [--noshot] [--noexport]"""
import sys, os; sys.path.insert(0, os.path.dirname(__file__))
from rk import *
import freight, loco
SV = lambda r, z=2.: [((-r * .8, -r * 1.05, z + r * .16), (0, 0, z), 50)]
ITEMS = {
 'boxcar': (freight.boxcar, dict(views=[((-9, -13, 4.2), (0, -.3, 2.1), 40), ((5.5, -5.5, 5.8), (.6, -2.5, 2.3), 35), ((-4.6, -8.2, 1.4), (-.5, -4.3, 1.3), 35)], tags=['rolling_stock', 'freight'], notes='Origin at top of rail. Sliding doors door_l/door_r: move +1.95 m along Blender +Y (game -Z). Trucks swivel about their origin.')),
 'locomotive': (loco.loco, dict(views=[((-7.5, -13, 2.3), (.2, -1.6, 2.0), 40), ((5.6, -3.2, 1.7), (.7, -1.2, 1.35), 32), ((-3.4, -9.6, 2.9), (0, -5.6, 2.3), 45), ((.2, 8.2, 3.2), (0, 4.3, 2.75), 24), ((13, 1, 2.4), (0, -.4, 2.1), 38)], target=350000, dust=.55, mud=1.0, tags=['rolling_stock', 'locomotive'], notes='4-6-2. Origin top of rail. Motion, th = distance/0.93: driver_* rotate about X by th; phase right 0, left +90 deg. pin offset from axle: y=-cos(th+phase)*0.33, z=sin(th+phase)*0.33 (Blender axes). side_rod_* and main_rod_* origins ride on the driver_2 pin; side_rod never rotates; main_rod points at crosshead; crosshead_* slides on Y: y=0.23+pin.y-sqrt(3.18^2-pin.z^2), z 0.93. ecc_rod_* origin rides at 0.15 m, 90 deg behind the pin, and points at the foot of link_*; link rocks +-12 deg; comb_lever follows crosshead. Sockets headlight, smoke, whistle, steam_l/r, fire, seat_0 engineer.')),
 'tender': (loco.tender, dict(views=[((-7, -9.5, 4.2), (0, 0, 1.9), 40), ((6, 9, 2.4), (0, .5, 1.8), 40)], target=200000, dust=.6, tags=['rolling_stock', 'tender'], notes='Couples to locomotive drawbar.')),
}
if __name__ == '__main__':
    for n in [a for a in sys.argv[1:] if not a.startswith('--')] or ITEMS: fn, kw = ITEMS[n]; make(n, fn, **kw)
