import {rows} from './_kit.js';
// new: list price at Commerce Motor Company or by order ('-' not sold). used: a fair used price with papers. strip: what Tully pays with no papers and no questions. cargo: kilograms. id is the vehicle model.
export default rows('vehicle','car:',['id','name:text','new','used','strip','cargo','heat','desc:text'],`
ford_v8_b400|Ford V8 B-400|650|430|78|260|.3|The convertible sedan. Clyde has written to Mr. Ford about these. So they say.
ford_v8_sedan|Ford V8 sedan|590|390|74|280|.2|Eighty-five horses in a family car. Whoever thought of it had never met the family.
ford_model_a|Ford Model A|-|165|28|220|0|One in five on any road. The best disguise ever put on wheels.
ford_model_t|Ford Model T|-|38|8|200|0|Twenty years old, starts with a crank, stops with a prayer.
chevrolet_confederate|Chevrolet Confederate|475|310|52|240|.1|Six cylinders. Quieter than a Ford, and you cannot say that to Hiram.
plymouth|Plymouth|510|330|55|250|.1|Floating power. It floats on a hill, too.
buick_roadster|Buick roadster|1050|640|110|160|.4|Two seats, a rumble and a colour people remember.
packard|Packard|2400|1350|205|380|.7|A bank on wheels. Sits low when a judge is in it.
hudson_police|Police Hudson|-|-|64|280|2|A stolen police car has one use, and it is a short one.
ford_police|Police Ford|-|-|60|280|2|Same car as yours, says Clyde, with a worse driver.
truck_flatbed|Flatbed truck|520|290|46|1500|.1|Hauls a ton. Hauls a piano, a family, or a wall of cotton with a car behind it.
truck_moonshine|Delivery truck|560|320|58|900|.3|Plain sides. Springs a grocer has never needed.
truck_mail|Mail truck|-|-|42|700|3|U.S. on the door. The government takes a truck personally.
truck_oil|Oil tanker|900|540|70|3800|.4|Do not smoke. No, not there either.
bank_car|Armoured bank car|-|-|90|600|3|Quarter-inch plate, four slots, and a man in there with a sandwich.
motorcycle|Motorcycle|260|150|24|20|.2|One seat, no doors, no arguments.
bus|Motor coach|1600|800|66|700|.8|Twenty-nine passengers and all their relatives.
tractor|Tractor|700|320|34|0|0|Four miles an hour. The bank came for eleven of these last spring.
wagon|Farm wagon|60|32|5|800|0|Needs a mule. The mule is thirty dollars and an education.
hearse|Hearse|1400|520|58|420|0|Nobody pulls over a hearse. Nobody passes one either.
ambulance|Ambulance|1300|560|62|400|1|The siren is real. So is somebody waiting for it.
default|Any other car|600|300|45|240|.1|For models added later: strip 13% of the used price.
`);
