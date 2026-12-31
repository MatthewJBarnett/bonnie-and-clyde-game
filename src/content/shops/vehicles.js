import {rows} from './_kit.js';
// new: list price at Commerce Motor Company or by order ('-' not sold). used: a fair used price with papers. strip: what Tully pays with no papers and no questions. cargo: kilograms. id is the vehicle model.
export default rows('vehicle','car:',['id','name:text','new','used','strip','cargo','heat','desc:text'],`
ford_v8_b400|Ford V-8 B-400|650|430|78|260|.3|A fast convertible. The Ford V-8 is Clyde's favorite car.
ford_v8_sedan|Ford V-8 sedan|590|390|74|280|.2|Faster than most police cars, and there is room for the whole gang.
ford_model_a|Ford Model A|-|165|28|220|0|Slow, but there are so many of them that nobody notices yours.
ford_model_t|Ford Model T|-|38|8|200|0|Very old and slow, and you have to start it with a crank. Very cheap.
chevrolet_confederate|Chevrolet Confederate|475|310|52|240|.1|Quieter than a Ford, but slower.
plymouth|Plymouth|510|330|55|250|.1|A comfortable family car.
buick_roadster|Buick roadster|1050|640|110|160|.4|A fast car with two seats. People notice it.
packard|Packard|2400|1350|205|380|.7|A big, expensive car for rich people. Everybody notices it.
hudson_police|Police Hudson|-|-|64|280|2|A very fast police car. The police will look for it right away.
ford_police|Police Ford|-|-|60|280|2|The same Ford V-8 that you drive, but with a siren.
truck_flatbed|Flatbed truck|520|290|46|1500|.1|Carries a ton of goods.
truck_moonshine|Delivery truck|560|320|58|900|.3|A plain truck with strong springs, good for carrying whiskey.
truck_mail|Mail truck|-|-|42|700|3|It belongs to the government. Stealing it is a serious crime.
truck_oil|Oil tanker|900|540|70|3800|.4|Full of gasoline. It explodes if somebody shoots at it.
bank_car|Armored bank car|-|-|90|600|3|A truck with thick steel walls for carrying money. There is an armed guard inside.
motorcycle|Motorcycle|260|150|24|20|.2|Fast and small. There is only one seat, and nothing protects you.
bus|Motor coach|1600|800|66|700|.8|Seats for twenty-nine people. Slow.
tractor|Tractor|700|320|34|0|0|A farm machine. It goes four miles an hour.
wagon|Farm wagon|60|32|5|800|0|A farmer's wagon. You need a mule to pull it.
hearse|Hearse|1400|520|58|420|0|A car for coffins. The police do not like to stop a funeral.
ambulance|Ambulance|1300|560|62|400|1|It has a siren, so people let you pass. But a sick person may need it.
default|Any other car|600|300|45|240|.1|For models added later: strip 13% of the used price.
`);
