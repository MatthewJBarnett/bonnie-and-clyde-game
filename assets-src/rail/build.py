"""tools/blender.sh assets-src/rail/build.py <name>... [--noshot] [--noexport]"""
import sys, os; sys.path.insert(0, os.path.dirname(__file__))
from rk import *
import freight, loco, passenger as pas, freight as fr, line, structures as st
SV = lambda r, z=2.: [((-r * .8, -r * 1.05, z + r * .16), (0, 0, z), 50)]
ITEMS = {
 'boxcar': (freight.boxcar, dict(views=[((-9, -13, 4.2), (0, -.3, 2.1), 40), ((5.5, -5.5, 5.8), (.6, -2.5, 2.3), 35), ((-4.6, -8.2, 1.4), (-.5, -4.3, 1.3), 35)], tags=['rolling_stock', 'freight'], notes='Origin at top of rail. Sliding doors door_l/door_r: move +1.95 m along Blender +Y (game -Z). Trucks swivel about their origin.')),
 'locomotive': (loco.loco, dict(views=[((-7.5, -13, 2.3), (.2, -1.6, 2.0), 40), ((5.6, -3.2, 1.7), (.7, -1.2, 1.35), 32), ((-3.4, -9.6, 2.9), (0, -5.6, 2.3), 45), ((.2, 8.2, 3.2), (0, 4.3, 2.75), 24), ((13, 1, 2.4), (0, -.4, 2.1), 38)], target=350000, dust=.55, mud=1.0, tags=['rolling_stock', 'locomotive'], notes='4-6-2. Origin top of rail. Motion, th = distance/0.93: driver_* rotate about X by th; phase right 0, left +90 deg. pin offset from axle: y=-cos(th+phase)*0.33, z=sin(th+phase)*0.33 (Blender axes). side_rod_* and main_rod_* origins ride on the driver_2 pin; side_rod never rotates; main_rod points at crosshead; crosshead_* slides on Y: y=0.23+pin.y-sqrt(3.18^2-pin.z^2), z 0.93. ecc_rod_* origin rides at 0.15 m, 90 deg behind the pin, and points at the foot of link_*; link rocks +-12 deg; comb_lever follows crosshead. Sockets headlight, smoke, whistle, steam_l/r, fire, seat_0 engineer.')),
 'tender': (loco.tender, dict(views=[((-7, -9.5, 4.2), (0, 0, 1.9), 40), ((6, 9, 2.4), (0, .5, 1.8), 40)], target=200000, dust=.6, tags=['rolling_stock', 'tender'], notes='Couples to locomotive drawbar.')),
 'flatcar': (fr.flatcar, dict(views=SV(9, 1.), tags=['rolling_stock', 'freight'], notes='Load on anchor_deck.')),
 'tankcar': (fr.tankcar, dict(views=SV(9), tags=['rolling_stock', 'freight', 'explosive'], notes='Oil tank car, bottom outlet at socket valve.')),
 'gondola': (fr.gondola, dict(views=SV(9), tags=['rolling_stock', 'freight'], notes='Open top; loads on anchor_load.')),
 'caboose': (fr.caboose, dict(views=SV(8), tags=['rolling_stock', 'freight', 'interior'], notes='Cupola caboose, end doors door_f, door_r.')),
 'passenger_car': (pas.coach, dict(views=[((-8.5, -13.5, 3.), (0, -2.2, 2.2), 38), ((0, 8.6, 2.95), (0, -3, 2.2), 20), ((5.5, -12.6, 2.2), (.6, -8.6, 1.7), 35)], target=320000, tags=['rolling_stock', 'passenger', 'interior'], notes='70 ft heavyweight coach, 26 walkover seats seat_0..25 (even right), light_* at ceiling lamps, doors hinge about Z.')),
 'mail_car': (pas.rpo, dict(views=[((-8.5, -12.5, 3.), (0, -1.2, 2.2), 38), ((.0, .9, 2.95), (0, -8, 2.1), 20), ((-.6, 1.9, 2.95), (.5, 7, 2.0), 20)], target=320000, tags=['rolling_stock', 'mail', 'interior', 'robbery'], notes='Railway post office and baggage. door_mail_*, door_bag_* slide +Y by their width; door_safe hinge about Z; anchor_safe for the player.')),
 'track': (line.track, dict(views=[((-3.2, -7.5, 1.7), (0, -.5, -.3), 40), ((-1.9, -4.6, .5), (-.6, -2.3, -.15), 45)], ground=-1., target=260000, mud=.05, dust=.5, tags=['track', 'modular'], notes='10 m straight, tiles along Y, z=0 is top of rail, ground at -0.9. Bend with a spline mesh for curves.')),
 'track_open': (line.track_open, dict(views=SV(8, 0), ground=None, tags=['track', 'modular'], notes='10 m of bridge deck track without ballast, underside of ties at -0.35.')),
 'track_crossing': (line.crossing, dict(views=SV(7, 0), ground=-1., tags=['track', 'modular'], notes='7.2 m planked road crossing.')),
 'crossbuck': (line.crossbuck, dict(views=SV(4.6, 1.8), mud=.7, target=30000, tags=['sign', 'railway'])),
 'semaphore': (line.semaphore, dict(views=[((-3.4, -4.2, 7.2), (0, 0, 6.8), 45), ((-6, -12, 3.2), (0, 0, 3.9), 45)], target=60000, tags=['signal', 'railway'], notes='arm rotates about Y at its origin: 0 stop, +50 deg caution, +90 deg clear. Put a light at socket lamp and switch lamp_red, lamp, lamp_green by angle.')),
 'wigwag': (line.signal_wig, dict(views=SV(4.6, 1.9), target=40000, tags=['signal', 'railway', 'road'], notes='banner swings +-30 deg about Y, 1 Hz, when a train is near.')),
 'switch_stand': (line.switch_stand, dict(views=SV(2.6, .9), target=40000, tags=['signal', 'railway'], notes='target turns 90 deg about Z.')),
 'water_crane': (line.water_crane, dict(views=SV(5, 2.), target=50000, tags=['railway', 'water'], notes='spout turns about Z.')),
 'baggage_cart': (line.baggage_cart, dict(views=SV(2.7, .7), target=90000, tags=['railway', 'station'])),
 'bumper_post': (line.bumper, dict(views=SV(3.6, .5), target=30000, tags=['track', 'railway'])),
 'rail_water_tank': (st.rail_tank, dict(views=[((-12, -15, 3.5), (0, 0, 5.4), 38)], target=160000, mud=1., area='rail', tags=['railway', 'structure', 'water'], notes='Stave tank; spout hinges about X at its origin, down by 60 deg.')),
 'windmill': (st.windmill, dict(views=[((-8.5, -12, 2.4), (0, 0, 6.4), 38), ((-2.6, -4.2, 11.4), (0, -.1, 10.5), 45)], target=120000, area='props', tags=['farm', 'structure', 'moving'], notes='head yaws about Z, wheel spins about Y (child of nothing: move it with head), 18 blades.')),
 'stock_tank': (st.stock_tank, dict(views=SV(4, .2), target=40000, mud=.4, area='props', tags=['farm', 'water'])),
 'water_tower': (st.water_tower, dict(views=[((-20, -27, 3.5), (0, 0, 13.6), 35), ((-8, -9, 19.5), (0, 0, 19.5), 35)], target=260000, area='props', tags=['town', 'structure', 'landmark'], notes='27 m riveted tank, balcony walkable, letter the town name on a decal at anchor_sign.')),
 'oil_derrick': (st.derrick, dict(views=[((-14, -17, 3), (0, 1.5, 9.6), 32), ((-7, -4.5, 3.4), (0, 1.8, 2.1), 30)], target=220000, area='props', tags=['oil', 'structure', 'landmark', 'moving'], notes='walking_beam rocks +-12 deg about X; band_wheel and bull_wheel turn about X; pitman follows the crank; crown_sheave about X; gusher socket.')),
 'pump_jack': (st.pumpjack, dict(views=SV(6.4, 1.6), target=90000, area='props', tags=['oil', 'moving'], notes='walking_beam +-14 deg about X, crank turns about X, polished_rod moves in Z.')),
 'headframe': (st.headframe, dict(views=[((-15, -17, 3), (-.6, 2.0, 7.6), 32), ((-7, -8, 4.5), (-1.5, 0, 3.4), 32)], target=240000, area='props', tags=['mine', 'structure', 'landmark', 'moving'], notes='sheave_0/1 about X, cage slides in Z, winding ropes run to (0,26,2).')),
}
if __name__ == '__main__':
    for n in [a for a in sys.argv[1:] if not a.startswith('--')] or ITEMS: fn, kw = ITEMS[n]; make(n, fn, **kw)
