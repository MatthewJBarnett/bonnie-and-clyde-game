import {items} from './_kit.js';
// World props that missions spawn by `prop` name (the record's id is prop_<name>). Weight decides whether one person, two or a truck moves it. hp: what it takes to break. cover: 0 to 1.
export default items('prop',`
prop_telephone_booth|Telephone booth|0|0|290|0|use=phone cover=.3 hp=90|street|Folding door, a nickel slot and a directory with one page torn out. It is always your page.
prop_crate|Pine shipping crate|0|0|22|0|carry=1 cover=.4 hp=60 loot=stock|breakable|Nailed, stencilled, and heavier on one side.
prop_barrel|Oak barrel|0|0|48|0|roll=1 cover=.6 hp=120|breakable|Fifty gallons of rain, nails, pickles or the other thing. Knock on it.
prop_sandbags|Wall of sandbags|0|0|900|0|cover=1 hp=900|cover|Somebody filled every one of these. Somebody else will be behind them.
prop_haystack|Haystack|0|0|1400|0|hide=1 cover=.3 hp=200 burns=60|burns|Hides a man, a Ford or a still. Burns for a week if it gets the chance.
prop_fence_post|Fence post and wire|0|0|14|0|hp=40|breakable|Cedar. In a dust storm a man follows the wire home with one hand.
prop_fence|Rail fence|0|0|60|0|hp=70|breakable|Split pine, older than the farm's last three owners.
prop_sack|Burlap sack|0|0|25|0|carry=1 cover=.3 hp=30|breakable|Feed, seed or arsenic. The printing matters.
prop_water_trough|Water trough|0|0|160|0|use=drink cover=.6 hp=300|street|Horses first. Radiators second.
prop_cattle_carcass|Dead steer|0|0|380|0|cover=.3 hp=0|-|Lying the way they fall when it is the water.
prop_sand_drift|Sand drift|0|0|3000|0|use=dig hp=0|-|Came in one afternoon. There is a fence under it, and part of a tractor, and on forty acres in Cimarron County, a mail truck.
prop_paw_prints|Paw prints|0|0|0|0|use=look|-|Too big for a dog. Too round for a joke.
prop_cattle_pen|Cattle pen|0|0|500|0|hp=250|breakable|Six rails high. Keeps in cows. It was not designed with a lioness in mind.
prop_lion_cage|Circus cage wagon|0|0|1100|0|hp=900|-|Red and gold, BELL & BANNERMAN. The door has been open for some time.
prop_pump_organ|Pump organ|0|0|140|0|use=play cover=.5 hp=150|-|Eleven stops, nine of them working. Something has been kept behind the bellows.
prop_lunch_pail|Lunch pail|0|0|.6|0|carry=1|-|Dented tin with a name scratched on the lid. Look inside before you kick it.
prop_scarecrow|Scarecrow|0|0|9|0|hp=30 burns=8|burns|Better dressed than the man who made it.
prop_lantern|Lantern on a hook|0|0|1.6|0|carry=1 light=1 hp=5 fire=1|burns|Lit. Somebody is expected.
prop_cotton_scale|Cotton scale|0|0|70|0|use=weigh hp=200|-|A beam, a hook and a sliding weight, with a shine on it where a thumb goes.
prop_campfire|Campfire|0|0|30|0|use=sit light=1 fire=1|burns|Three stones and a can. The cheapest room in the country, and it has the best ceiling.
prop_telephone_pole|Telephone pole|0|0|320|0|use=climb cover=.3 hp=400|street|Pine, tar and two wires. Everything the sheriff is about to know comes down it.
`);
