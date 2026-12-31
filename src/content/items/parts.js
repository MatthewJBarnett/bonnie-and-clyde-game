import {items} from './_kit.js';
// fuel: share of a tank. repair: share of body and engine damage. slot: what it is bolted to. Fitted by hand it takes `time` seconds; a garage does it for the price of the part plus labour.
export default items('part',`
jerrycan|Can of gasoline|.90|.30|7.5|2|fuel=.35|fuel shape=can|Two gallons. Keep one in the car, in case you run out of gas.
motor_oil|Quart of motor oil|.25|.06|1|4|repair=.05 oil=1|garage shape=can|Keeps the engine from wearing out.
radiator_water|Jug for the radiator|.15|.02|4|1|cool=1|garage shape=jar|Pour it into the radiator when the engine is too hot.
antifreeze|Gallon of alcohol|.75|.20|3.3|1|cool=1 winter=1|garage shape=can|Put it in the radiator in winter, so that the water does not freeze. Do not drink it.
tyre_kit|Tyre patch kit|.65|.20|.3|4|tyres=1 time=9|garage shape=small_box|Repairs a flat tyre. It takes a little time.
inner_tube|Inner tube|1.10|.35|1.2|4|tyres=1 time=6|garage shape=coil|Repairs a flat tyre faster than a patch.
tyre_new|New tyre|5.60|2.20|10|2|tyres=1 grip=1 time=14|garage hot shape=drum|A strong new tyre with a good grip.
tyre_retread|Retread|2.10|.70|10|2|tyres=1 grip=.85 time=14|garage shape=drum|An old tyre with new rubber on it. Cheaper than a new one, but it slips more easily.
tyre_mud|Mud tyre|7.40|2.90|13|2|tyres=1 grip=.95 mud=1.5 time=14|garage shape=drum|Thick rubber for muddy roads. Loud and slow on a good road.
tyre_pump|Tyre pump|1.35|.45|1.8|1|tool=pump|garage shape=machine|For pumping up tyres by hand.
car_jack|Bumper jack|1.95|.65|6|1|tool=jack|garage shape=machine|Lifts the car, so that you can change a wheel.
wrench_set|Set of wrenches|3.40|1.30|3.2|1|tool=wrench power=1|garage hardware shape=roll|For repairing engines.
spark_plugs|Set of spark plugs|2.20|.70|.5|2|repair=.1 power=1.02|garage shape=small_box|Eight new plugs. The engine runs better with them.
fan_belt|Fan belt|.65|.20|.2|2|repair=.08 cool=1|garage shape=coil|Without it the engine gets too hot. For a few miles you can use a stocking instead.
battery|Six-volt battery|6.20|2.20|17|1|repair=.1 start=1|garage hot shape=box|You need one to start the engine.
distributor|Distributor head|3.80|1.40|.8|1|repair=.2|garage hot shape=machine|If you take this out of a car, nobody can start it.
carburettor|Downdraft carburettor|8.50|3.40|2.2|1|power=1.05 repair=.15|garage hot shape=machine|From a newer Ford. It makes your engine stronger.
heads_aluminium|Aluminium cylinder heads|24.00|9.50|14|1|power=1.09 from_level=2|garage hot shape=machine|They make a Ford V-8 much faster.
overload_springs|Overload springs|9.50|3.50|18|1|load=1.4|garage shape=machine|With these you can carry a heavy load. The police know that whiskey runners use them.
fuel_tank_extra|Second fuel tank|11.00|4.00|13|1|range=1.8|garage quiet shape=drum|A second tank under the back seat. You can drive nearly twice as far without stopping.
steel_plate_door|Door plates|14.50|5.00|32|1|armor=.35 speed=.97|garage quiet shape=machine|Steel inside the doors stops many bullets, but it makes the car a little slower.
steel_plate_seat|Seat-back plate|9.00|3.00|24|1|armor_back=.6 speed=.98|garage quiet shape=machine|Steel behind the driver's seat stops bullets from the police cars behind you.
gun_scabbard|Door scabbard|3.20|1.00|.9|2|draw=.6|garage quiet shape=cloth|A leather holder on the car door. You can draw a rifle or shotgun much faster.
car_curtains|Side curtains|2.40|.60|2|1|cover=.4 rain=1|garage shape=cloth|They keep out the rain, and nobody can see who is in the car.
spotlight|Cowl spotlight|7.20|2.80|2|1|light=1.6|garage shape=machine|A strong lamp on the car. It helps you to find house numbers at night.
siren|Hand-crank siren|11.50|4.00|3|1|siren=1 disguise=police|quiet hot shape=machine|People think that you are the police and get out of the way.
car_horn_musical|Three-note horn|3.90|1.30|1.2|1|horn=1|garage shape=machine|A horn that plays three notes.
headlamp|Headlamp|2.60|.80|1.6|2|repair=.05 light=1|garage shape=machine|Replaces a broken headlamp.
windscreen|Pane of windscreen glass|4.40|1.20|7|1|repair=.08 glass=1|garage shape=plate|Replaces a broken windscreen.
door_ford|Ford door|6.50|2.40|16|1|repair=.12|garage hot shape=machine|Replaces a damaged door. It comes from a wrecked Ford, and the color does not match.
spare_plates|Stolen licence plates|2.50|1.00|.4|6|plate=1|quiet hot shape=plate|Change your license plates, and the police will look for the wrong car.
plates_official|State-exempt plates|14.00|5.00|.4|1|plate=1 official=1|illegal hot shape=plate|Plates from a state truck. The police let you through roadblocks, unless they telephone to check.
paint_can|Gallon of motor enamel|2.90|.80|4.5|1|paint=1|garage shape=can|Paint your car a different color, and the police will not recognize it.
seat_covers|Straw seat covers|3.10|.80|2.4|1|comfort=.1 gift=6|garage shape=cloth|More comfortable seats. They also hide stains.
tow_chain|Tow chain|1.80|.55|9|1|tool=tow|garage hardware shape=coil|For pulling a car out of the mud, or towing one that has broken down.
snow_chains|Pair of tyre chains|2.70|.90|8|1|mud=1.3 snow=1.8|garage shape=coil|Put them on the wheels for snow and mud.
ignition_jumper|Jumper wire|.10|0|.03|3|hotwire=1.5|garage quiet shape=coil|For starting a car without a key.
`);
