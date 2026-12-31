import {items} from './_kit.js';
// World props that missions spawn by `prop` name (the record's id is prop_<name>). Weight decides whether one person, two or a truck moves it. hp: what it takes to break. cover: 0 to 1.
export default items('prop',`
prop_telephone_booth|Telephone booth|0|0|290|0|use=phone cover=.3 hp=90|street|You can make a call here for a nickel.
prop_crate|Pine shipping crate|0|0|22|0|carry=1 cover=.4 hp=60 loot=stock|breakable|A nailed wooden box. Break it open to see what is inside.
prop_barrel|Oak barrel|0|0|48|0|roll=1 cover=.6 hp=120|breakable|A fifty-gallon barrel. You can roll it, or hide behind it.
prop_sandbags|Wall of sandbags|0|0|900|0|cover=1 hp=900|cover|A wall that stops bullets. The safest cover there is.
prop_haystack|Haystack|0|0|1400|0|hide=1 cover=.3 hp=200 burns=60|burns|Big enough to hide a car in. It burns easily.
prop_fence_post|Fence post and wire|0|0|14|0|hp=40|breakable|In a dust storm you can follow the wire to find the farmhouse.
prop_fence|Rail fence|0|0|60|0|hp=70|breakable|An old wooden fence. A car can break through it.
prop_sack|Burlap sack|0|0|25|0|carry=1 cover=.3 hp=30|breakable|A heavy sack of feed or seed.
prop_water_trough|Water trough|0|0|160|0|use=drink cover=.6 hp=300|street|Drinking water for horses. You can also fill your radiator here.
prop_cattle_carcass|Dead steer|0|0|380|0|cover=.3 hp=0|-|A dead steer. It died of thirst, or of bad water.
prop_sand_drift|Sand drift|0|0|3000|0|use=dig hp=0|-|Sand that the wind has piled up. You can dig in it with a shovel.
prop_paw_prints|Paw prints|0|0|0|0|use=look|-|These prints are much too big for a dog.
prop_cattle_pen|Cattle pen|0|0|500|0|hp=250|breakable|A strong fence for cattle.
prop_lion_cage|Circus cage wagon|0|0|1100|0|hp=900|-|A red and gold wagon from the BELL & BANNERMAN circus. The cage door is open.
prop_pump_organ|Pump organ|0|0|140|0|use=play cover=.5 hp=150|-|An old church organ. You can play it.
prop_lunch_pail|Lunch pail|0|0|.6|0|carry=1|-|A miner's lunch box, with his name scratched on the lid.
prop_scarecrow|Scarecrow|0|0|9|0|hp=30 burns=8|burns|A straw man in old clothes, to keep the birds away.
prop_lantern|Lantern on a hook|0|0|1.6|0|carry=1 light=1 hp=5 fire=1|burns|A burning lamp. Be careful, it can start a fire.
prop_cotton_scale|Cotton scale|0|0|70|0|use=weigh hp=200|-|For weighing sacks of cotton. Somebody could cheat by pressing a thumb on it.
prop_campfire|Campfire|0|0|30|0|use=sit light=1 fire=1|burns|Sit down here to rest and get warm.
prop_telephone_pole|Telephone pole|0|0|320|0|use=climb cover=.3 hp=400|street|If you cut the wires, nobody here can call the police.
`);
