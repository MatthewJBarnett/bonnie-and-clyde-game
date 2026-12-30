"""tools/blender.sh assets-src/rail/build.py <name>... [--noshot] [--noexport]"""
import sys, os; sys.path.insert(0, os.path.dirname(__file__))
from rk import *
import freight
SV = lambda r, z=2.: [((-r * .8, -r * 1.05, z + r * .16), (0, 0, z), 50)]
ITEMS = {
 'boxcar': (freight.boxcar, dict(views=[((-9, -13, 4.2), (0, -.3, 2.1), 40), ((5.5, -5.5, 5.8), (.6, -2.5, 2.3), 35), ((-4.6, -8.2, 1.4), (-.5, -4.3, 1.3), 35)], tags=['rolling_stock', 'freight'], notes='Origin at top of rail. Sliding doors door_l/door_r: move +1.95 m along Blender +Y (game -Z). Trucks swivel about their origin.', lodshot=True)),
}
if __name__ == '__main__':
    for n in [a for a in sys.argv[1:] if not a.startswith('--')] or ITEMS: fn, kw = ITEMS[n]; make(n, fn, **kw)
