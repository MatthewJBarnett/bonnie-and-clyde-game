import {items} from './_kit.js';
// Things worth moving from one place to another, by the load. Most ride in a car or truck, not a pocket. Fish are sold by the pound: price and sell are per pound (tag by_pound).
export default items('trade',`
catfish|Channel catfish|.14|.09|.45|20|heal=30 raw=1 spoils=1|fish by_pound shape=animal|Whiskers, mud and forty minutes of argument.
flathead_catfish|Flathead catfish|.12|.08|.45|60|heal=30 raw=1 spoils=1|fish by_pound shape=animal|The big one, under the drowned car at White Rock. Ned has a name for it he will not tell you.
bass_largemouth|Largemouth bass|.18|.11|.45|12|heal=30 raw=1 spoils=1|fish by_pound shape=animal|Goes for anything that looks insulted.
sunfish|String of sunfish|.10|.06|.45|10|heal=20 raw=1 spoils=1|fish by_pound shape=animal|Six to the pan. Children catch them on bent pins and never forget it.
crappie|Crappie|.15|.09|.45|10|heal=26 raw=1 spoils=1|fish by_pound shape=animal|Better eating than the name.
gar|Alligator gar|.04|.02|.45|90|raw=1 spoils=1|fish by_pound shape=animal|Mostly teeth and grudge. Remy sells the scales to a man in New Orleans.
trout_brown|Brown trout|.24|.15|.45|6|heal=34 raw=1 spoils=1|fish by_pound shape=animal|Out of a spring creek below Granny's. She counts them.
turtle|Snapping turtle|.45|.30|5|1|raw=1|fish shape=animal|Soup, if you win.
crawfish_sack|Sack of crawfish|.60|.35|9|2|heal=60 portions=4 spoils=2|fish shape=sack|Alive, and opinionated about it.
pelt_raccoon|Raccoon pelt|1.80|1.25|.5|12|-|hide shape=cloth|College boys want coats. God bless the college boys.
pelt_muskrat|Muskrat pelt|.55|.38|.2|30|-|hide shape=cloth|On its way to becoming mink.
pelt_mink|Mink pelt|6.50|4.50|.2|8|-|hide shape=cloth|One good one pays a month's rent, which is why he set forty traps.
pelt_fox|Fox pelt|3.40|2.30|.5|8|-|hide shape=cloth|Red. Somebody will wear it to church with the head on.
hide_deer|Deer hide|1.10|.70|3|4|-|hide shape=cloth|Gloves for six, or a poor man's rug.
hide_cow|Cow hide|1.40|.85|22|2|-|hide shape=roll|With the brand cut out of it, a good deal more interesting.
hide_alligator|Alligator hide|2.90|1.90|6|3|-|hide shape=roll|Seven feet. Goes to Paris and comes back a handbag.
antlers|Rack of antlers|2.50|1.00|3|1|-|hide shape=frame|Ten points. The Double R has eleven of these and a hat on each.
venison|Side of venison|2.20|1.30|18|1|heal=60 portions=8 spoils=3|meat shape=parcel|The board says beef. The honest ones say it is not.
rabbits|Brace of rabbits|.30|.18|2.6|4|heal=40 raw=1 spoils=2|meat shape=animal|A dime each to a butcher, or free to a farmer who counts his own as crops.
quail|Brace of quail|.60|.35|.4|6|heal=24 raw=1 spoils=2|meat shape=animal|White-tablecloth birds. The hotel does not ask about the season.
jackrabbit_ears|Pair of jackrabbit ears|.05|.05|.02|40|-|hide shape=trinket|Cimarron County pays a nickel the pair, being out of better ideas.
coyote_scalp|Coyote scalp|1.00|1.00|.2|10|-|hide shape=cloth|A dollar bounty, paid at the courthouse, in silver, by a man holding his nose.
ginseng|Wild ginseng|9.50|7.00|.45|3|-|shape=bunch|A pound, dried. Granny knows where it grows and will lie to you about it gladly.
wild_honey|Bucket of wild honey|2.40|1.60|9|1|heal=20 portions=10|shape=can|With some of the owners still in it.
eggs_crate|Crate of eggs|4.20|2.90|24|1|-|farm shape=crate|Thirty dozen. Cricket Malloy has never lost one. She has lost doors.
hen|Laying hen|.55|.35|2|3|-|farm feed shape=animal|Lays most days. Has decided views about being carried.
milk_can|Can of milk|2.60|1.60|42|1|spoils=1|farm shape=can|Ten gallons. Farmers pour it in the ditch at this price, and there are children in the ditch.
corn_bushel|Bushel of corn|.10|.08|25|1|burn=1|farm still shape=sack|Ten cents, and coal is twelve, so they burn it. It smells like Sunday.
> 1933-10-01 price=.42 sell=.34 | A bushel of corn. The government is lending forty-five cents on it, sealed in the crib, and nobody burns it any more.
wheat_bushel|Bushel of wheat|.38|.31|27|1|-|farm shape=sack|Cost sixty to grow. That is the whole depression in one bag.
> 1933-07-01 price=.88 sell=.74
cotton_bale|Bale of cotton|31.00|24.00|227|1|-|farm bulky shape=crate|Five hundred pounds, or four hundred and six by Royce Caldwell's thumb.
> 1933-08-01 price=48 sell=39 | Five hundred pounds. The government has just paid the county to plow a third of it back under, and the mules would not do it: they were trained all their lives not to walk on cotton.
peach_crate|Crate of peaches|.90|.55|18|2|spoils=5|farm shape=crate|Parker County. Bruise one and Bessie hears it.
hog|Live hog|4.60|3.20|95|1|-|farm bulky shape=animal|Three cents a pound on the hoof. Holds opinions about the back seat of a Ford.
steer|Steer|21.00|14.00|430|1|-|farm bulky hot shape=animal|Read the brand. Somebody else will.
sugar_crate|Case of bottling sugar|4.80|3.40|45|1|-|still bulky shape=crate|A hundred pounds. The grocer writes down who bought it, and then does not.
mash_yeast|Pound of yeast|.40|.25|.45|6|-|still shape=box|Bakers use it by the ounce. Bakers.
copper_tubing|Coil of copper tubing|3.80|2.20|6|1|-|still hot shape=coil|For a radiator, officer.
still_small|Twenty-gallon still|26.00|11.00|38|1|-|still illegal bulky shape=machine|Copper, four rivets, no name. Granny can tell you whose by the smell.
case_moonshine|Case of moonshine|8.80|15.50|13|3|cash=0 opens=12|liquor illegal trade shape=crate|Twelve jars in straw. Hums a little on a washboard road.
> 1933-12-06 price=6.60 sell=10.50
case_whiskey|Case of bonded rye|27.00|22.00|16|2|opens=12|liquor illegal trade shape=crate|Twelve pints, all with the same good signature.
> 1933-12-06 price=17 sell=9.50
case_canadian|Case of Canadian|58.00|48.00|18|2|opens=12|liquor illegal trade shape=crate|Twelve fifths. For this much money people send a second car.
> 1933-12-06 price=35 sell=21
keg_beer|Keg of beer|6.50|8.50|72|1|-|liquor trade bulky shape=drum|Half-barrel. Before April of '33 it was worth three times this and several people's teeth.
barrel_rum|Barrel of rum|64.00|52.00|190|1|-|liquor illegal bulky trade shape=drum|Off a boat with no name at the Red River docks, on a Saturday.
crate_radios|Crate of table radios|96.00|44.00|42|1|opens=6|hot bulky shape=crate|Six, in excelsior. THIS SIDE UP, says the side that is down.
crate_tyres|Set of truck tyres|42.00|19.00|88|1|-|hot bulky shape=drum|Four, still wrapped. Harvey somebody will be upset.
crate_shoes|Case of shoes|38.00|14.00|21|1|opens=24|hot bulky shape=crate|Twenty-four pair. All left, if you stole them from the wrong end of the car.
crate_cigarettes|Case of cigarettes|62.00|34.00|14|1|opens=500|hot shape=crate|Ten thousand. The state wants three dollars of tax on it, so it moves at night with the lights out.
crate_canned|Case of canned goods|1.90|.85|14|2|opens=24|staple shape=crate|Twenty-four, mixed, no labels. Supper is a surprise.
crate_tools|Crate of hand tools|34.00|14.00|36|1|-|hot bulky shape=crate|Stamped PROPERTY OF S.F. RY. on every handle. Sandpaper is a nickel.
crate_cloth|Bale of dress goods|36.00|14.00|32|1|opens=18|hot bulky shape=crate|Eighteen bolts, spring patterns, going to waste in a siding.
crate_medicine|Case of hospital stores|72.00|24.00|16|1|opens=20|hot shape=crate|Gauze, ether, iodine. Somebody is waiting for this. You could drive it to them.
barrel_gasoline|Barrel of hot gasoline|3.80|2.60|155|1|fuel=3|bulky hot shape=drum|Fifty gallons, run past the Kilgore quota at night. Crude is a dime a barrel this month, and water is a nickel a glass.
drum_kerosene|Drum of kerosene|4.40|2.50|150|1|-|bulky shape=drum|For lamps, up where the wires do not go.
scrap_iron|Load of scrap iron|1.40|1.10|180|1|-|bulky scrap shape=machine|Seven dollars a ton. Japan is buying, Tully says, and wonders what for.
copper_wire|Coil of copper wire|4.10|2.90|19|2|-|scrap hot shape=coil|A quarter-mile of somebody's telephone conversation.
lead_pigs|Lead pigs|2.30|1.60|41|2|-|scrap hot shape=crate|Out of the mine's own yard. Three cents a pound, and it cost more than that to breathe.
lumber_load|Load of pine boards|9.50|6.20|320|1|-|bulky shape=crate|Longleaf, green. Axel cut it. It has not noticed him either.
coal_sack|Sack of coal|.12|.07|22|2|burn=2|bulky shape=sack|Picked up along the line by people who wave to the fireman. The kind ones throw some off.
cement_sacks|Pallet of cement|6.00|3.40|430|1|-|bulky shape=sack|From the kilns. You will be sneezing grey till June.
nitro_crate|Case of dynamite|7.50|9.00|24|1|opens=100|illegal explosive hot shape=crate|A hundred sticks. It's from Tuesday. It's old.
ice_block|Block of ice|.15|.05|11|1|cool=2 spoils=.3|shape=crate|Twenty-five pounds. Two cents a chip, and looking is one.
`);
