import {items} from './_kit.js';
// heal: points of 100. focus and stamina: 0 to 1. hot: only good at the counter, never goes into a pocket. spoils: days.
export default [...items('food',`
sandwich|Baloney sandwich|.10|.02|.2|6|heal=14 spoils=2|counter shape=parcel|Two slabs of bread and a slice of something, in wax paper. More of the driving in this country is done on these than on gasoline.
bologna_bacon|Bologna and bacon sandwich|.15|.03|.25|6|heal=18 spoils=2|counter as=sandwich shape=parcel|Rosa's own. She wraps it, folds the corner, and remembers who bought it.
canned_beans|Can of beans|.08|.02|.5|12|heal=18|staple|Eaten cold, off a knife, with the engine running.
canned_peaches|Can of peaches|.14|.04|.6|8|heal=16 focus=.05|staple|Halves in syrup. You drink the syrup last and you do not share it.
canned_tomatoes|Can of tomatoes|.07|.02|.5|12|heal=11|staple|Railroad men drink it straight from the can against the heat.
sardines|Tin of sardines|.05|.01|.12|12|heal=9|staple shape=small_box|Six fish and a key. The key always breaks.
potted_meat|Potted meat|.05|.01|.1|12|heal=9|staple|The label says which animals. It does not say which parts.
crackers|Tin of crackers|.10|.03|.4|8|heal=10|staple|Good for a month if you keep the lid down and the children off.
apple|Apple|.03|.01|.15|12|heal=7 spoils=20|staple shape=bunch|A nickel on the corner from a man in a good overcoat, three cents at the grocer.
orange|Orange|.04|.01|.18|12|heal=8 spoils=14|staple shape=bunch|A stocking orange. Some people have one a year and save the peel.
peaches_fresh|Bag of peaches|.15|.03|1|3|heal=20 spoils=4|staple season=summer shape=sack|Touch it, you bought it.
watermelon|Watermelon|.10|.02|7|1|heal=30 stamina=.3 spoils=8|season=summer shape=crate|Kept in the horse trough since morning. Weighs as much as a wheel.
pecans|Sack of pecans|.12|.05|.9|6|heal=12|staple shape=sack|Picked up off the river bottom at three cents a pound by whoever needs three cents.
boiled_eggs|Two boiled eggs|.05|.01|.12|6|heal=10 spoils=5|counter shape=small_box|From the big jar on the bar. The jar has seniority over the bartender.
eggs_dozen|Dozen eggs|.18|.08|.8|3|spoils=14|staple trade shape=basket|Not for a pocket. A dollar buys more eggs than a car can hold.
bread_loaf|Loaf of bread|.07|.01|.45|4|heal=12 spoils=5|staple shape=parcel|Yesterday's is four cents, and there is a line for yesterday's.
bread_day_old|Yesterday's loaf|.04|.01|.45|4|heal=10 spoils=3|bakery shape=parcel|The line for it starts at six. Nobody in it looks at anybody else.
cheese_wedge|Rat cheese|.12|.03|.35|6|heal=15 spoils=20|staple shape=parcel|Cut off the wheel with a wire while you watch the scale and he watches you.
jerky|Beef jerky|.15|.05|.15|10|heal=16|staple shape=parcel|Keeps for a month in a glovebox, and tastes of the glovebox.
summer_sausage|Ring of sausage|.25|.08|.6|4|heal=26 spoils=30|staple shape=coil|Smoked by a German who will not say over what.
smoked_ham|Smoked ham|1.90|.80|5|1|heal=100 portions=6 gift=16 spoils=60|staple|A whole one. A thing a family tells the neighbours about.
bacon_slab|Slab of bacon|.45|.18|1|3|heal=30 spoils=21|staple shape=parcel|Needs a pan. Draws dogs, hoboes and deputies.
salt_pork|Salt pork|.16|.05|.9|4|heal=14|staple shape=parcel|What there is when there is not bacon.
cornmeal|Sack of cornmeal|.12|.03|2.2|3|-|staple shape=sack|Five pounds. Supper for a week if nobody asks what is for supper.
flour_sack|Sack of flour|.70|.20|10.9|2|-|staple trade shape=sack|Twenty-four pounds, in printed cotton. The mill found out what the sacks were being used for and put flowers on them.
sugar_sack|Sack of sugar|.50|.22|4.5|4|-|staple trade still shape=sack|Ten pounds. A grocer who sells a man ten of these has stopped believing in his wife's preserves.
dried_beans|Sack of pinto beans|.10|.03|.9|6|-|staple shape=sack|Two pounds. Wants a pot, a fire and nowhere to be until night.
lard_pail|Pail of lard|.32|.08|1.8|2|-|staple shape=can|Four pounds. The pail outlives the lard and takes three children to school.
molasses|Jar of molasses|.18|.05|.8|4|heal=12|staple shape=jar|Sorghum, from a mule walking in a circle.
honey_sourwood|Jar of sourwood honey|.35|.15|.6|6|heal=24 focus=.05|trade shape=jar|Grace Brown's middle shelf. Clover is thirty cents, and the dark has a temper.
peach_preserves|Peach preserves|.20|.06|.5|6|heal=14 gift=4|staple shape=jar|Dated on the lid in pencil. The year they put up two hundred jars and the bank took the kitchen.
peanuts|Bag of roast peanuts|.05|.01|.12|10|heal=6|counter shape=sack|Still hot at the fairground gate. Eleven to the nickel's worth of shells.
candy_bar|Candy bar|.05|.01|.05|12|heal=5 stamina=.15|counter shape=small_box|Named after a ballplayer, or a president's daughter, depending on whose lawyer you ask.
peppermints|Tin of peppermints|.10|.03|.1|6|focus=.05 gift=3|counter|Covers whiskey, cigars and most of an onion. It does not cover all three.
chewing_gum|Pack of chewing gum|.05|.01|.03|10|focus=.05|counter shape=small_box|Five sticks. Also holds a wire, a note or a radiator hose for about a mile.
doughnuts|Bag of doughnuts|.10|.01|.25|4|heal=14 focus=.05 spoils=2|counter bakery shape=sack|Six for a dime, eight if the baker is lonely.
cinnamon_rolls|Pan of cinnamon rolls|.20|.03|.5|2|heal=24 focus=.1 gift=5 spoils=3|bakery shape=plate|Josef Nowak buys one each payday and eats it as if someone were timing him.
layer_cake|Layer cake|.85|.10|1.6|1|heal=40 gift=14 spoils=4|bakery shape=box|Three layers, coconut. The box says Happy and the baker will add the rest.
pie|Slice of pecan pie|.15|.03|.2|4|heal=22 focus=.1 spoils=3|counter shape=plate|Worth stopping for. People have been arrested over less.
whole_pie|Whole pie, wrapped|.60|.12|1.2|2|heal=22 focus=.1 portions=5 gift=10 spoils=4|counter shape=box|She will want the tin back. She will not say so. She will only mention the tin.
ice_cream_cone|Ice cream cone|.05|0|.1|1|heal=6 focus=.1|hot counter shape=cup|Vanilla, chocolate, or the pink. You have four minutes in July.
snow_cone|Snow cone|.05|0|.15|1|heal=4 stamina=.2|hot counter season=summer shape=cup|Shaved ice and red. The red is a flavour.
blue_plate|Blue plate special|.35|0|.7|2|heal=60|hot counter shape=plate|Meat loaf, mashed potatoes, greens, and nobody asking questions.
lunch_15c|Fifteen-cent lunch|.15|0|.5|1|heal=34|hot counter shape=plate|Beans, slaw, light bread and a seat for as long as it takes to eat. The sign has said fifteen cents since 1929. The plate has got smaller.
chili_bowl|Bowl of red|.10|0|.5|1|heal=30 stamina=.1|hot counter shape=plate|No beans, no questions, all the crackers you can hold.
eggs_and_ham|Two eggs, ham and grits|.25|0|.5|1|heal=45 focus=.05|hot counter shape=plate|Served until eleven, or until the cook looks at the clock.
hamburger|Hamburger|.05|0|.15|4|heal=14 spoils=1|counter shape=parcel|Onions fried right into it. A sack of six is a quarter.
tamales|Dozen tamales|.20|.02|.8|2|heal=36 spoils=2|counter shape=parcel|Out of a lard can on a cart, in the shuck. Nell's are better, and Nell's are not for sale.
catfish_plate|Catfish and hushpuppies|.30|0|.6|1|heal=52|hot counter shape=plate|He was in the river when you parked.
boudin|Links of boudin|.12|.02|.4|4|heal=24 spoils=2|counter shape=coil|Rice, pork and something the butcher says is parsley. Squeeze it and do not wear white.
gumbo|Bowl of gumbo|.20|0|.6|1|heal=46 focus=.05|hot counter shape=plate|It was started on Tuesday. Nobody will tell you which Tuesday.
barbecue_plate|Barbecue plate|.30|0|.7|1|heal=55|hot counter shape=plate|Brisket on butcher paper, with a pickle for your health.
steak_dinner|Steak dinner|1.25|0|.9|1|heal=90 focus=.15|hot counter shape=plate|White cloth, two forks, and a waiter who looks at your shoes.
soup_line|Bowl of relief soup|0|0|.4|1|heal=18|hot charity shape=plate|Cabbage water that has met a bone. The man ahead of you taught Latin.
red_beans|Cumie's red beans|0|0|.9|3|heal=80 focus=.4 spoils=4|family shape=jar|Mrs. Barrow's own, in a mason jar, with a rag round it. Puts you right. It cannot be bought and she would be insulted.
fried_chicken_box|Box of fried chicken|.75|.05|1|2|heal=30 portions=3 spoils=2|counter shape=box|Three pieces, a biscuit and a paper napkin. A roadside place notices who orders five.
bait_liver|Pound of liver|.08|.02|.45|3|bait=2 dogs=1 spoils=2|butcher shape=parcel|For the pan, for the trotline, or for somebody else's dog.
stew_pot|Pot of rabbit stew|0|0|3|1|heal=60 portions=5 stamina=.5 spoils=1|family shape=drum|For everyone there is. Tastes of smoke, luck and a tin spoon.
fish_fry|Skillet of fried catfish|0|0|3|1|heal=70 portions=5 focus=.3 spoils=1|family shape=plate|Mind the bones. Everybody says it and somebody always finds one.
horse_oats|Sack of oats|.55|.15|11|1|horse=1|farm feed shape=sack|What a mule thinks about.
`),...items('drink',`
coffee|Cup of coffee|.05|0|.3|7|heal=5 focus=.35 spoils=1|counter shape=cup|Hot, black, refilled. Everything else in the country has changed price twice.
coffee_tin|Tin of coffee|.29|.08|.45|6|brew=8|staple as=coffee|A pound, ground. Counts as coffee for anyone who asks you for coffee, and they will.
coca_cola|Bottle of cola|.05|.01|.55|8|heal=6 focus=.15|counter|Ice cold, out of the red box. Two cents back on the bottle, unless the bottle is carrying a letter to your mother.
grape_soda|Grape soda|.05|.01|.55|8|heal=6 stamina=.1|counter|Purple. That is the whole of what is known about it.
root_beer|Root beer|.05|.01|.55|8|heal=6 focus=.05|counter|Drawn from a barrel-shaped stand by a boy in a paper hat.
buttermilk|Bottle of buttermilk|.05|.01|.9|4|heal=12 spoils=4|counter staple|Bonnie's favourite cure for a hard night.
milk_quart|Quart of milk|.10|.01|1.4|3|heal=14 spoils=3|staple|Still warm in the country, still watered in the city.
malted_milk|Chocolate malted|.15|0|.5|1|heal=20 focus=.2|hot counter shape=cup|They leave you the metal cup with the rest in it. This is civilization.
orange_drink|Orange drink|.05|.01|.55|6|heal=5 stamina=.1|counter|Has been introduced to an orange.
lemonade|Glass of lemonade|.05|0|.3|1|heal=5 stamina=.25|hot counter season=summer shape=cup|Church money. Ada charges ten and puts it on the bill.
spring_water|Jug of spring water|.05|0|3.8|1|heal=4 stamina=.4 portions=4 radiator=1|shape=jar|Boise City sells it by the jug now. Works in you and in the radiator.
near_beer|Bottle of near beer|.10|.02|.65|6|heal=4 focus=.02|counter until=1933-04-07|One half of one per cent. Whoever named it had a poor sense of distance.
beer_legal|Bottle of 3.2 beer|.10|.03|.65|12|heal=6 drunk=.06 focus=.05|bar from=1933-04-07|Legal since the seventh of April. Men who had not been thirsty in thirteen years stood in line for it.
beer_wildcat|Quart of home brew|.25|.08|1.1|6|heal=6 drunk=.15|bar quiet|Do not shake it, do not drink the last inch, and do not store it over the bed.
whiskey|Pint of rye|2.50|1.20|.6|6|heal=15 drunk=.4 focus=-.1|bar liquor trade quiet|Prescription stock, or so the label claims. The doctor's name on it is a man who died in 1919.
> 1933-12-06 price=1.60 sell=.60 | A pint of rye, with a tax stamp. It has lost something by being allowed.
whiskey_canadian|Fifth of Canadian rye|5.50|2.80|1.2|4|heal=22 drunk=.5 gift=12|bar liquor trade quiet|Came over the river at Detroit and down the river to you. The seal is real. Everyone touches the seal.
> 1933-12-06 price=3.20 sell=1.40
scotch|Fifth of Scotch|7.50|3.60|1.2|4|heal=22 drunk=.5 gift=18 bribe=10|bar liquor trade quiet|The good Scotch. Doc Finch minds the good Scotch, because he can remember what he signed for it.
> 1933-12-06 price=4.20 sell=1.80
gin_bathtub|Pint of gin|1.25|.50|.6|6|heal=8 drunk=.45 focus=-.15|bar liquor quiet|Made in a bathtub. The bathtub has since been replaced.
champagne|Bottle of champagne|9.00|4.00|1.5|3|heal=10 drunk=.3 focus=.2 gift=24|bar liquor quiet|French, says Knuckles. Everything is French, says Knuckles.
> 1933-12-06 price=6.00 sell=2.50
wine_jug|Jug of red wine|1.00|.35|4.2|2|heal=10 drunk=.3 portions=4|bar quiet shape=jar|From somebody's cellar and somebody's feet. Marco pours it into coffee cups and calls it minestrone.
moonshine|Jar of moonshine|.80|1.40|1|24|heal=10 drunk=.7 fuel=.02|liquor trade illegal shape=jar|Ozark corn. Eighty cents at the still, two dollars in Dallas, and the difference is the road.
> 1933-12-06 price=.60 sell=.95 | Ozark corn. Repeal took the shine off it, but the state still wants its tax and Granny still does not care to pay it.
moonshine_aged|Granny's charred oak|2.20|3.10|1|12|heal=18 drunk=.6 focus=.1 gift=10|liquor trade illegal shape=jar|Two years in a burnt barrel under the floor. She sells it to people whose shoes she likes.
jake|Bottle of Jamaica ginger|.35|.05|.1|4|drunk=.5 poison=1|quiet|The cheap way to a drink, and about the last. It takes the feet first. Nobody who has seen the jake walk laughs at it twice.
`)];
