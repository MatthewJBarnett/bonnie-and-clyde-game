import {items} from './_kit.js';
// heal: points of 100. focus and stamina: 0 to 1. hot: only good at the counter, never goes into a pocket. spoils: days.
export default [...items('food',`
sandwich|Baloney sandwich|.10|.02|.2|6|heal=14 spoils=2|counter shape=parcel|Bread and sausage in wax paper. Easy to eat while you drive.
bologna_bacon|Bologna and bacon sandwich|.15|.03|.25|6|heal=18 spoils=2|counter as=sandwich shape=parcel|Rosa Pomeroy makes these at her cafe. Bigger than an ordinary sandwich.
canned_beans|Can of beans|.08|.02|.5|12|heal=18|staple|You can eat them cold. They keep for years.
canned_peaches|Can of peaches|.14|.04|.6|8|heal=16 focus=.05|staple|Sweet peaches in syrup.
canned_tomatoes|Can of tomatoes|.07|.02|.5|12|heal=11|staple|Good in hot weather, because there is a lot of juice in the can.
sardines|Tin of sardines|.05|.01|.12|12|heal=9|staple shape=small_box|Six small fish in oil. Small enough for a pocket.
potted_meat|Potted meat|.05|.01|.1|12|heal=9|staple|A cheap meat paste.
crackers|Tin of crackers|.10|.03|.4|8|heal=10|staple|Dry crackers. They keep for a month.
apple|Apple|.03|.01|.15|12|heal=7 spoils=20|staple shape=bunch|Three cents at the store, a nickel from a man on the street corner who has no other work.
orange|Orange|.04|.01|.18|12|heal=8 spoils=14|staple shape=bunch|Many children only get one at Christmas.
peaches_fresh|Bag of peaches|.15|.03|1|3|heal=20 spoils=4|staple season=summer shape=sack|Ripe peaches, sold in summer. They spoil in four days.
watermelon|Watermelon|.10|.02|7|1|heal=30 stamina=.3 spoils=8|season=summer shape=crate|Big and heavy. It gives you new strength on a hot day.
pecans|Sack of pecans|.12|.05|.9|6|heal=12|staple shape=sack|Nuts from the trees by the river.
boiled_eggs|Two boiled eggs|.05|.01|.12|6|heal=10 spoils=5|counter shape=small_box|From the big jar on the bar.
eggs_dozen|Dozen eggs|.18|.08|.8|3|spoils=14|staple trade shape=basket|For the kitchen, or to sell. They do not fit in a pocket.
bread_loaf|Loaf of bread|.07|.01|.45|4|heal=12 spoils=5|staple shape=parcel|Fresh white bread. It keeps for five days.
bread_day_old|Yesterday's loaf|.04|.01|.45|4|heal=10 spoils=3|bakery shape=parcel|A cheaper loaf, a day old. People stand in line for it at six in the morning.
cheese_wedge|Rat cheese|.12|.03|.35|6|heal=15 spoils=20|staple shape=parcel|A piece of yellow cheese, cut from the big wheel in the store.
jerky|Beef jerky|.15|.05|.15|10|heal=16|staple shape=parcel|Dried meat. It keeps for a very long time and is good for long journeys.
summer_sausage|Ring of sausage|.25|.08|.6|4|heal=26 spoils=30|staple shape=coil|A smoked German sausage. It keeps for a month.
smoked_ham|Smoked ham|1.90|.80|5|1|heal=100 portions=6 gift=16 spoils=60|staple|A whole ham, enough for six meals. A very good present for a family.
bacon_slab|Slab of bacon|.45|.18|1|3|heal=30 spoils=21|staple shape=parcel|You need a pan and a fire to cook it.
salt_pork|Salt pork|.16|.05|.9|4|heal=14|staple shape=parcel|Cheap, fat and salty meat. Poor families eat it instead of bacon.
cornmeal|Sack of cornmeal|.12|.03|2.2|3|-|staple shape=sack|Five pounds, for cooking cornbread.
flour_sack|Sack of flour|.70|.20|10.9|2|-|staple trade shape=sack|Twenty-four pounds. The sack is printed with flowers, because people make dresses from it.
sugar_sack|Sack of sugar|.50|.22|4.5|4|-|staple trade still shape=sack|Ten pounds, for the kitchen. Moonshiners buy a lot of it too.
dried_beans|Sack of pinto beans|.10|.03|.9|6|-|staple shape=sack|Two pounds. They have to cook for hours.
lard_pail|Pail of lard|.32|.08|1.8|2|-|staple shape=can|Four pounds of fat for cooking.
molasses|Jar of molasses|.18|.05|.8|4|heal=12|staple shape=jar|A dark, sweet syrup for bread and cornbread.
honey_sourwood|Jar of sourwood honey|.35|.15|.6|6|heal=24 focus=.05|trade shape=jar|The best honey that Grace Brown sells. A good present.
peach_preserves|Peach preserves|.20|.06|.5|6|heal=14 gift=4|staple shape=jar|Peaches cooked with sugar, made at home.
peanuts|Bag of roast peanuts|.05|.01|.12|10|heal=6|counter shape=sack|Hot peanuts from the fairground.
candy_bar|Candy bar|.05|.01|.05|12|heal=5 stamina=.15|counter shape=small_box|Sweet, and it gives you new energy.
peppermints|Tin of peppermints|.10|.03|.1|6|focus=.05 gift=3|counter|They hide the smell of whiskey on your breath.
chewing_gum|Pack of chewing gum|.05|.01|.03|10|focus=.05|counter shape=small_box|Helps you concentrate. You can also stop a small leak with it.
doughnuts|Bag of doughnuts|.10|.01|.25|4|heal=14 focus=.05 spoils=2|counter bakery shape=sack|Six fresh doughnuts.
cinnamon_rolls|Pan of cinnamon rolls|.20|.03|.5|2|heal=24 focus=.1 gift=5 spoils=3|bakery shape=plate|Fresh from the bakery. Enough for two people.
layer_cake|Layer cake|.85|.10|1.6|1|heal=40 gift=14 spoils=4|bakery shape=box|A coconut cake for a birthday.
pie|Slice of pecan pie|.15|.03|.2|4|heal=22 focus=.1 spoils=3|counter shape=plate|Sweet, with pecan nuts. Many people say that it is the best thing in Texas.
whole_pie|Whole pie, wrapped|.60|.12|1.2|2|heal=22 focus=.1 portions=5 gift=10 spoils=4|counter shape=box|Five slices. A good present, but give the pie tin back.
ice_cream_cone|Ice cream cone|.05|0|.1|1|heal=6 focus=.1|hot counter shape=cup|Vanilla or chocolate. Eat it before it melts.
snow_cone|Snow cone|.05|0|.15|1|heal=4 stamina=.2|hot counter season=summer shape=cup|Ice with red syrup. It cools you down.
blue_plate|Blue plate special|.35|0|.7|2|heal=60|hot counter shape=plate|Meat loaf, mashed potatoes and greens. A full meal.
lunch_15c|Fifteen-cent lunch|.15|0|.5|1|heal=34|hot counter shape=plate|Beans, cabbage and bread. A cheap meal.
chili_bowl|Bowl of red|.10|0|.5|1|heal=30 stamina=.1|hot counter shape=plate|Hot chili with meat and as many crackers as you want.
eggs_and_ham|Two eggs, ham and grits|.25|0|.5|1|heal=45 focus=.05|hot counter shape=plate|A big breakfast.
hamburger|Hamburger|.05|0|.15|4|heal=14 spoils=1|counter shape=parcel|A small hamburger with fried onions. Buy several.
tamales|Dozen tamales|.20|.02|.8|2|heal=36 spoils=2|counter shape=parcel|Meat in corn dough, sold hot from a cart.
catfish_plate|Catfish and hushpuppies|.30|0|.6|1|heal=52|hot counter shape=plate|Fresh fish from the river, with fried corn balls.
boudin|Links of boudin|.12|.02|.4|4|heal=24 spoils=2|counter shape=coil|Louisiana sausage with rice and pork.
gumbo|Bowl of gumbo|.20|0|.6|1|heal=46 focus=.05|hot counter shape=plate|A thick Louisiana soup with rice.
barbecue_plate|Barbecue plate|.30|0|.7|1|heal=55|hot counter shape=plate|Smoked beef with a pickle.
steak_dinner|Steak dinner|1.25|0|.9|1|heal=90 focus=.15|hot counter shape=plate|The best meal you can buy, in a restaurant with white tablecloths.
soup_line|Bowl of relief soup|0|0|.4|1|heal=18|hot charity shape=plate|Thin cabbage soup, free for people who have nothing.
red_beans|Cumie's red beans|0|0|.9|3|heal=80 focus=.4 spoils=4|family shape=jar|Clyde's mother cooks these for the family. They heal you, and you cannot buy them anywhere.
fried_chicken_box|Box of fried chicken|.75|.05|1|2|heal=30 portions=3 spoils=2|counter shape=box|Three pieces of chicken. If you order for five people, somebody may remember you.
bait_liver|Pound of liver|.08|.02|.45|3|bait=2 dogs=1 spoils=2|butcher shape=parcel|You can feed it to a dog to keep it quiet, or use it as bait for catfish.
stew_pot|Pot of rabbit stew|0|0|3|1|heal=60 portions=5 stamina=.5 spoils=1|family shape=drum|A hot meal for the whole gang, cooked over a campfire.
fish_fry|Skillet of fried catfish|0|0|3|1|heal=70 portions=5 focus=.3 spoils=1|family shape=plate|A hot meal for the whole gang. Be careful of the bones.
horse_oats|Sack of oats|.55|.15|11|1|horse=1|farm feed shape=sack|Food for a horse or a mule.
`),...items('drink',`
coffee|Cup of coffee|.05|0|.3|7|heal=5 focus=.35 spoils=1|counter shape=cup|Keeps you awake and helps you concentrate.
coffee_tin|Tin of coffee|.29|.08|.45|6|brew=8|staple as=coffee|A pound of ground coffee. Enough for eight cups, if you have a stove.
coca_cola|Bottle of cola|.05|.01|.55|8|heal=6 focus=.15|counter|Ice cold. You get two cents back for the bottle.
grape_soda|Grape soda|.05|.01|.55|8|heal=6 stamina=.1|counter|A sweet purple drink.
root_beer|Root beer|.05|.01|.55|8|heal=6 focus=.05|counter|A sweet drink without alcohol.
buttermilk|Bottle of buttermilk|.05|.01|.9|4|heal=12 spoils=4|counter staple|Good for you after a bad night. Bonnie likes it.
milk_quart|Quart of milk|.10|.01|1.4|3|heal=14 spoils=3|staple|Fresh milk. It spoils in three days.
malted_milk|Chocolate malted|.15|0|.5|1|heal=20 focus=.2|hot counter shape=cup|A thick chocolate milkshake.
orange_drink|Orange drink|.05|.01|.55|6|heal=5 stamina=.1|counter|A sweet orange drink. There is not much orange in it.
lemonade|Glass of lemonade|.05|0|.3|1|heal=5 stamina=.25|hot counter season=summer shape=cup|Sold in summer. It gives you new strength.
spring_water|Jug of spring water|.05|0|3.8|1|heal=4 stamina=.4 portions=4 radiator=1|shape=jar|For you or for your radiator.
near_beer|Bottle of near beer|.10|.02|.65|6|heal=4 focus=.02|counter until=1933-04-07|Beer without alcohol. It is the only beer that is legal.
beer_legal|Bottle of 3.2 beer|.10|.03|.65|12|heal=6 drunk=.06 focus=.05|bar from=1933-04-07|Weak beer. It is legal again in Missouri and Louisiana, but not yet in Texas.
> 1933-09-15 | Weak beer. It is legal again, in Texas too.
beer_wildcat|Quart of home brew|.25|.08|1.1|6|heal=6 drunk=.15|bar quiet|Homemade beer. It is strong, and the bottle can explode if you shake it.
whiskey|Pint of rye|2.50|1.20|.6|6|heal=15 drunk=.4 focus=-.1|bar liquor trade quiet|Doctors may prescribe it, and some doctors sell the prescriptions. Illegal without one.
> 1933-12-06 price=1.60 sell=.60 | A pint of whiskey with a tax stamp. It is cheaper now that Prohibition is over, but still illegal in Texas and Oklahoma.
whiskey_canadian|Fifth of Canadian rye|5.50|2.80|1.2|4|heal=22 drunk=.5 gift=12|bar liquor trade quiet|Real whiskey, smuggled over the border from Canada. A good present.
> 1933-12-06 price=3.20 sell=1.40
scotch|Fifth of Scotch|7.50|3.60|1.2|4|heal=22 drunk=.5 gift=18 bribe=10|bar liquor trade quiet|The most expensive whiskey. You can bribe people with it.
> 1933-12-06 price=4.20 sell=1.80
gin_bathtub|Pint of gin|1.25|.50|.6|6|heal=8 drunk=.45 focus=-.15|bar liquor quiet|Bad homemade gin. It makes you very drunk.
champagne|Bottle of champagne|9.00|4.00|1.5|3|heal=10 drunk=.3 focus=.2 gift=24|bar liquor quiet|Expensive French wine for a celebration, or for a special present.
> 1933-12-06 price=6.00 sell=2.50
wine_jug|Jug of red wine|1.00|.35|4.2|2|heal=10 drunk=.3 portions=4|bar quiet shape=jar|Homemade wine. Marco serves it in coffee cups, so that the police do not notice.
moonshine|Jar of moonshine|.80|1.40|1|24|heal=10 drunk=.7 fuel=.02|liquor trade illegal shape=jar|Homemade corn whiskey from the hills. You pay eighty cents for it here and can sell it for much more in Dallas. Illegal.
> 1933-12-06 price=.60 sell=.95 | Homemade corn whiskey. Prohibition is over, so people pay less for this. It is still illegal, because nobody pays tax on it.
moonshine_aged|Granny's charred oak|2.20|3.10|1|12|heal=18 drunk=.6 focus=.1 gift=10|liquor trade illegal shape=jar|Granny's best whiskey, kept in an oak barrel for two years. She only sells it to people she likes.
jake|Bottle of Jamaica ginger|.35|.05|.1|4|drunk=.5 poison=1|quiet|Cheap alcohol sold as medicine. Do not drink it. It is poisoned, and many people can no longer walk after drinking it.
`)];
