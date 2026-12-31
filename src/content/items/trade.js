import {items} from './_kit.js';
// Things worth moving from one place to another, by the load. Most ride in a car or truck, not a pocket. Fish are sold by the pound: price and sell are per pound (tag by_pound).
export default items('trade',`
catfish|Channel catfish|.14|.09|.45|20|heal=30 raw=1 spoils=1|fish by_pound shape=animal|The most common fish in the river. Good to eat or to sell.
flathead_catfish|Flathead catfish|.12|.08|.45|60|heal=30 raw=1 spoils=1|fish by_pound shape=animal|A very big catfish. The largest lives under the sunken car at White Rock.
bass_largemouth|Largemouth bass|.18|.11|.45|12|heal=30 raw=1 spoils=1|fish by_pound shape=animal|It fights hard when you catch it, and it tastes good.
sunfish|String of sunfish|.10|.06|.45|10|heal=20 raw=1 spoils=1|fish by_pound shape=animal|Six small fish. Children catch them easily.
crappie|Crappie|.15|.09|.45|10|heal=26 raw=1 spoils=1|fish by_pound shape=animal|A small fish that tastes better than most.
gar|Alligator gar|.04|.02|.45|90|raw=1 spoils=1|fish by_pound shape=animal|A huge fish with long teeth. Not good to eat, but Remy sells its scales in New Orleans.
trout_brown|Brown trout|.24|.15|.45|6|heal=34 raw=1 spoils=1|fish by_pound shape=animal|The best fish to eat. It lives in the cold creek below Granny's cabin.
turtle|Snapping turtle|.45|.30|5|1|raw=1|fish shape=animal|Good for soup. It bites hard, so hold it by the tail.
crawfish_sack|Sack of crawfish|.60|.35|9|2|heal=60 portions=4 spoils=2|fish shape=sack|Live crawfish. Boil them, and they feed four people.
pelt_raccoon|Raccoon pelt|1.80|1.25|.5|12|-|hide shape=cloth|College boys pay well for coats made of raccoon fur.
pelt_muskrat|Muskrat pelt|.55|.38|.2|30|-|hide shape=cloth|A cheap fur. Coat makers dye it and sell it as mink.
pelt_mink|Mink pelt|6.50|4.50|.2|8|-|hide shape=cloth|The most valuable fur here. One is worth a month's rent.
pelt_fox|Fox pelt|3.40|2.30|.5|8|-|hide shape=cloth|Red fur for collars and scarves.
hide_deer|Deer hide|1.10|.70|3|4|-|hide shape=cloth|Soft leather for gloves.
hide_cow|Cow hide|1.40|.85|22|2|-|hide shape=roll|A cow's skin for leather. If the owner's mark has been cut out, the cow was stolen.
hide_alligator|Alligator hide|2.90|1.90|6|3|-|hide shape=roll|Alligator skin for shoes and handbags.
antlers|Rack of antlers|2.50|1.00|3|1|-|hide shape=frame|Deer horns with ten points. People hang them on the wall.
venison|Side of venison|2.20|1.30|18|1|heal=60 portions=8 spoils=3|meat shape=parcel|Half a deer. Enough meat for eight meals.
rabbits|Brace of rabbits|.30|.18|2.6|4|heal=40 raw=1 spoils=2|meat shape=animal|Two rabbits. Easy to sell to a butcher.
quail|Brace of quail|.60|.35|.4|6|heal=24 raw=1 spoils=2|meat shape=animal|Two small birds. The hotel pays well for them.
jackrabbit_ears|Pair of jackrabbit ears|.05|.05|.02|40|-|hide shape=trinket|Rabbits eat the farmers' crops, so the county pays a nickel for every pair of ears.
coyote_scalp|Coyote scalp|1.00|1.00|.2|10|-|hide shape=cloth|Coyotes kill calves and sheep, so the county pays a dollar for each one.
ginseng|Wild ginseng|9.50|7.00|.45|3|-|shape=bunch|A dried root that is used as medicine. It is rare and valuable. Granny knows where it grows.
wild_honey|Bucket of wild honey|2.40|1.60|9|1|heal=20 portions=10|shape=can|Honey from wild bees. Some of the bees are still in it.
eggs_crate|Crate of eggs|4.20|2.90|24|1|-|farm shape=crate|Thirty dozen eggs. Drive carefully.
hen|Laying hen|.55|.35|2|3|-|farm feed shape=animal|A live chicken that lays eggs.
milk_can|Can of milk|2.60|1.60|42|1|spoils=1|farm shape=can|Ten gallons. Farmers get so little for milk that some of them pour it away.
corn_bushel|Bushel of corn|.10|.08|25|1|burn=1|farm still shape=sack|Corn is so cheap that farmers burn it in the stove instead of coal.
> 1933-10-01 price=.42 sell=.34 | The government now lends farmers money on their corn, so the price has gone up.
wheat_bushel|Bushel of wheat|.38|.31|27|1|-|farm shape=sack|It costs a farmer sixty cents to grow this, and he sells it for less.
> 1933-07-01 price=.88 sell=.74
cotton_bale|Bale of cotton|31.00|24.00|227|1|-|farm bulky shape=crate|Five hundred pounds of cotton. You need a truck.
> 1933-08-01 price=48 sell=39 | Five hundred pounds of cotton. The government paid farmers to destroy part of the crop, so the price has gone up.
peach_crate|Crate of peaches|.90|.55|18|2|spoils=5|farm shape=crate|Fresh peaches for the market. They spoil in five days.
hog|Live hog|4.60|3.20|95|1|-|farm bulky shape=animal|A live pig. It will ride in a car, but it will not enjoy it.
steer|Steer|21.00|14.00|430|1|-|farm bulky shape=animal|A live steer. Check the mark on its side, because it shows who the owner is.
sugar_crate|Case of bottling sugar|4.80|3.40|45|1|-|still bulky shape=crate|A hundred pounds. Moonshiners need it to make whiskey.
mash_yeast|Pound of yeast|.40|.25|.45|6|-|still shape=box|Bakers use it for bread, and moonshiners use it for whiskey.
copper_tubing|Coil of copper tubing|3.80|2.20|6|1|-|still hot shape=coil|Moonshiners use it to build stills. If a policeman asks, it is for a radiator.
still_small|Twenty-gallon still|26.00|11.00|38|1|-|still illegal bulky shape=machine|A machine for making whiskey. It is illegal to own one.
case_moonshine|Case of moonshine|8.80|15.50|13|3|cash=0 opens=12|liquor illegal trade shape=crate|Twelve jars of homemade whiskey. Buy it in the hills and sell it in the city. Illegal.
> 1933-12-06 price=6.60 sell=10.50
case_whiskey|Case of bonded rye|27.00|22.00|16|2|opens=12|liquor illegal trade shape=crate|Twelve pints of good whiskey. Illegal until the end of Prohibition.
> 1933-12-06 price=17 sell=9.50
case_canadian|Case of Canadian|58.00|48.00|18|2|opens=12|liquor illegal trade shape=crate|Twelve bottles of smuggled whiskey. So valuable that other gangs will try to steal it from you.
> 1933-12-06 price=35 sell=21
keg_beer|Keg of beer|6.50|8.50|72|1|-|liquor trade bulky shape=drum|A big barrel of beer. You need a truck.
barrel_rum|Barrel of rum|64.00|52.00|190|1|-|liquor illegal bulky trade shape=drum|Smuggled up the Red River by boat. You need a truck.
crate_radios|Crate of table radios|96.00|44.00|42|1|opens=6|hot bulky shape=crate|Six new radios, stolen from a train.
crate_tyres|Set of truck tyres|42.00|19.00|88|1|-|hot bulky shape=drum|Four new truck tyres, stolen.
crate_shoes|Case of shoes|38.00|14.00|21|1|opens=24|hot bulky shape=crate|Twenty-four pairs of new shoes, stolen from a train.
crate_cigarettes|Case of cigarettes|62.00|34.00|14|1|opens=500|hot shape=crate|Ten thousand cigarettes. Nobody has paid tax on them, so they are cheap and illegal.
crate_canned|Case of canned goods|1.90|.85|14|2|opens=24|staple shape=crate|Twenty-four cans without labels. You do not know what is in them.
crate_tools|Crate of hand tools|34.00|14.00|36|1|-|hot bulky shape=crate|Tools with the name of the railroad on every handle, so people can see that they are stolen.
crate_cloth|Bale of dress goods|36.00|14.00|32|1|opens=18|hot bulky shape=crate|Eighteen rolls of dress cloth, stolen from a train.
crate_medicine|Case of hospital stores|72.00|24.00|16|1|opens=20|hot shape=crate|Bandages and medicine for a hospital. You can sell them, or take them to the hospital.
barrel_gasoline|Barrel of hot gasoline|3.80|2.60|155|1|fuel=3|bulky hot shape=drum|Fifty gallons. It comes from an oil field that sells more than the law allows.
drum_kerosene|Drum of kerosene|4.40|2.50|150|1|-|bulky shape=drum|Fuel for lamps, for houses that have no electricity.
scrap_iron|Load of scrap iron|1.40|1.10|180|1|-|bulky scrap shape=machine|Old iron. Tully buys it by weight.
copper_wire|Coil of copper wire|4.10|2.90|19|2|-|scrap hot shape=coil|Telephone wire. Somebody has cut it off the poles.
lead_pigs|Lead pigs|2.30|1.60|41|2|-|scrap hot shape=crate|Heavy bars of lead, stolen from the mine.
lumber_load|Load of pine boards|9.50|6.20|320|1|-|bulky shape=crate|Fresh pine boards from Axel's sawmill. You need a truck.
coal_sack|Sack of coal|.12|.07|22|2|burn=2|bulky shape=sack|Poor people pick it up along the railroad tracks.
cement_sacks|Pallet of cement|6.00|3.40|430|1|-|bulky shape=sack|Cement from the works in West Dallas. You need a truck.
nitro_crate|Case of dynamite|7.50|9.00|24|1|opens=100|illegal explosive hot shape=crate|A hundred sticks. They are old, so they may explode if you drive too fast.
ice_block|Block of ice|.15|.05|11|1|cool=2 spoils=.3|shape=crate|Twenty-five pounds. It keeps food and medicine cold until it melts.
`);
