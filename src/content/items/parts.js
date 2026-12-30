import {items} from './_kit.js';
// fuel: share of a tank. repair: share of body and engine damage. slot: what it is bolted to. Fitted by hand it takes `time` seconds; a garage does it for the price of the part plus labour.
export default items('part',`
jerrycan|Can of gasoline|.90|.30|7.5|2|fuel=.35|fuel shape=can|Two gallons and the can. Walks a dry car to the next pump.
motor_oil|Quart of motor oil|.25|.06|1|4|repair=.05 oil=1|garage shape=can|She burns it, you buy it. A V8 burns a little more and forgives a little less.
radiator_water|Jug for the radiator|.15|.02|4|1|cool=1|garage shape=jar|Filled free at any trough by anyone polite.
antifreeze|Gallon of alcohol|.75|.20|3.3|1|cool=1 winter=1|garage shape=can|For the block in January. It has been drunk. It should not be.
tyre_kit|Tyre patch kit|.65|.20|.3|4|tyres=1 time=9|garage shape=small_box|Rubber, glue and patience. The glue lasts longest.
inner_tube|Inner tube|1.10|.35|1.2|4|tyres=1 time=6|garage shape=coil|Quicker than a patch. Also floats two rifles down a prison ditch, or did once.
tyre_new|New tyre|5.60|2.20|10|2|tyres=1 grip=1 time=14|garage hot shape=drum|Six-ply, white wall for a dollar more. A dollar a wheel for vanity.
tyre_retread|Retread|2.10|.70|10|2|tyres=1 grip=.85 time=14|garage shape=drum|Somebody else's bad luck, vulcanized.
tyre_mud|Mud tyre|7.40|2.90|13|2|tyres=1 grip=.95 mud=1.5 time=14|garage shape=drum|Knobs like a waffle iron. Howls on a paved road and laughs at a bottom one.
tyre_pump|Tyre pump|1.35|.45|1.8|1|tool=pump|garage shape=machine|Sixty strokes to the wheel. You will count them.
car_jack|Bumper jack|1.95|.65|6|1|tool=jack|garage shape=machine|Goes under the axle, not under Buck.
wrench_set|Set of wrenches|3.40|1.30|3.2|1|tool=wrench power=1|garage hardware shape=roll|Drop-forged, open end. Otto Brandt missed his more than he missed the money.
spark_plugs|Set of spark plugs|2.20|.70|.5|2|repair=.1 power=1.02|garage shape=small_box|Eight. Clyde can tell which one is lying by the sound of it.
fan_belt|Fan belt|.65|.20|.2|2|repair=.08 cool=1|garage shape=coil|In a pinch, a stocking. In a real pinch, whose.
battery|Six-volt battery|6.20|2.20|17|1|repair=.1 start=1|garage hot shape=box|Turns the engine, the siren and the radio, one at a time.
distributor|Distributor head|3.80|1.40|.8|1|repair=.2|garage hot shape=machine|Take it with you and nobody else is taking the car.
carburettor|Downdraft carburettor|8.50|3.40|2.2|1|power=1.05 repair=.15|garage hot shape=machine|Off a '34, on to a '32. A quarter-turn. Not a third.
heads_aluminium|Aluminium cylinder heads|24.00|9.50|14|1|power=1.09 from_level=2|garage hot shape=machine|Higher squeeze, better gas. A Ford that has these is not interested in Hudsons.
overload_springs|Overload springs|9.50|3.50|18|1|load=1.4|garage shape=machine|A runner's springs. Loaded, the car sits level. Empty, it stands up like a cat, and revenue men know that.
fuel_tank_extra|Second fuel tank|11.00|4.00|13|1|range=1.8|garage quiet shape=drum|Under the rear seat. Six hundred miles without a pump boy seeing your face.
steel_plate_door|Door plates|14.50|5.00|32|1|armor=.35 speed=.97|garage quiet shape=machine|Boiler plate behind the panels. Tully cuts it, and asks which side of you is the good one.
steel_plate_seat|Seat-back plate|9.00|3.00|24|1|armor_back=.6 speed=.98|garage quiet shape=machine|Goes behind the driver. The people behind you decide whether it was worth it.
gun_scabbard|Door scabbard|3.20|1.00|.9|2|draw=.6|garage quiet shape=cloth|Leather, riveted under the window. Clyde had his sewn to the seat.
car_curtains|Side curtains|2.40|.60|2|1|cover=.4 rain=1|garage shape=cloth|Keeps out rain, dust and most of the curious.
spotlight|Cowl spotlight|7.20|2.80|2|1|light=1.6|garage shape=machine|Finds house numbers. So the ad says.
siren|Hand-crank siren|11.50|4.00|3|1|siren=1 disguise=police|quiet hot shape=machine|People pull over to let you go. It is the politest anyone has ever been to you.
car_horn_musical|Three-note horn|3.90|1.30|1.2|1|horn=1|garage shape=machine|Plays the start of a song and leaves town before the end.
headlamp|Headlamp|2.60|.80|1.6|2|repair=.05 light=1|garage shape=machine|One eye is a motorcycle. No eyes is a decision.
windscreen|Pane of windscreen glass|4.40|1.20|7|1|repair=.08 glass=1|garage shape=plate|Shatterproof, they say, about the last one too.
door_ford|Ford door|6.50|2.40|16|1|repair=.12|garage hot shape=machine|Off a wreck. Wrong colour, right hinges. Tully shot the holes in it himself, and charged for them.
spare_plates|Stolen licence plates|2.50|1.00|.4|6|plate=1|quiet hot shape=plate|One swap. The law looks for the old number. Ada counted five sorts in one week and thought they were a collection.
plates_official|State-exempt plates|14.00|5.00|.4|1|plate=1 official=1|illegal hot shape=plate|Off a highway department truck. Roadblocks wave. Until they telephone.
paint_can|Gallon of motor enamel|2.90|.80|4.5|1|paint=1|garage shape=can|Black, or a colour you will have to explain. Needs a roof, an afternoon and no wind out of Kansas.
seat_covers|Straw seat covers|3.10|.80|2.4|1|comfort=.1 gift=6|garage shape=cloth|Hides the stains, and in August, nothing else will do.
tow_chain|Tow chain|1.80|.55|9|1|tool=tow|garage hardware shape=coil|Twenty feet. For mud, sand and brotherly love.
snow_chains|Pair of tyre chains|2.70|.90|8|1|mud=1.3 snow=1.8|garage shape=coil|Clank all the way to Missouri and are worth it on one hill.
ignition_jumper|Jumper wire|.10|0|.03|3|hotwire=1.5|garage quiet shape=coil|Foil off a cigarette packet does as well, W.D. says. W.D. was eleven when he found out.
`);
