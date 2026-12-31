import {items} from './_kit.js';
// outfit: id for SetOutfit. style: what people take you for: poor plain work rich law church staff. mask: hides the face. carry: extra kilograms of loot. armor: points soaked.
// who: clyde-sized things fit any man, bonnie-sized any woman; 'm', 'w' or nothing for both.
export default items('wear',`
suit|Three-piece suit|24.00|9.00|2.4|2|outfit=suit style=rich|tailor who_m shape=cloth|Grey wool, made by a tailor. People in banks and hotels take you for a rich man.
suit_chalk|Chalk-stripe suit|40.00|14.00|2.5|1|outfit=suit_chalk style=rich fame=.05|tailor who_m shape=cloth|A gangster's suit with white stripes. People remember it, so witnesses can describe you.
suit_ready|Ready-made suit|14.75|4.50|2.3|2|outfit=suit_ready style=plain|dry who_m shape=cloth|A cheap suit from a store. It does not fit well, but you look respectable.
suit_salesman|Salesman's brown suit|11.00|3.00|2.2|1|outfit=salesman style=plain disguise=salesman|dry who_m shape=cloth|A worn brown suit. You look like a traveling salesman, and nobody remembers you.
dress_day|Cotton day dress|1.98|.60|.5|3|outfit=day_dress style=plain|dry who_w shape=cloth|A simple cotton dress with buttons down the front and deep pockets.
dress_red|Red knit dress|6.90|2.40|.8|1|outfit=red_dress style=rich fame=.05|dry who_w shape=cloth|Bonnie saw it in the window at Worsted's and wants it very much. People remember it.
dress_evening|Evening gown|18.50|7.00|1|1|outfit=fancy style=rich|tailor who_w shape=cloth|A long satin dress for hotels and expensive parties.
dress_church|Navy church dress|5.40|1.80|.7|1|outfit=church style=church disguise=church|dry who_w shape=cloth|A dark dress with a white collar. You look like a churchgoer.
suit_ladies|Lady's travelling suit|12.50|4.50|1.5|1|outfit=ladies_suit style=rich disguise=examiner|tailor who_w shape=cloth|A smart suit with a small hat. In a bank, people take you for somebody important.
evening_clothes|Dinner suit|38.00|14.00|2.5|1|outfit=fancy style=rich|tailor who_m shape=cloth|A black suit for the Blue Lantern and other expensive places.
tuxedo_waiter|Waiter's jacket|7.50|2.20|1.2|2|outfit=waiter style=staff disguise=waiter|quiet shape=cloth|You can walk into a big house or a hotel, and everybody thinks that you work there.
work_clothes|Work clothes|4.00|1.00|1.9|2|outfit=work style=work|dry feed shape=cloth|Denim trousers and shirt. You look like every other worker.
overalls|Pair of overalls|.79|.20|1|3|outfit=overalls style=work|dry feed shape=cloth|Cheap clothes for work. Emma Parker sews them for forty cents a dozen.
farm_clothes|Farm clothes|3.00|.70|1.6|2|outfit=farm style=poor|dry feed shape=cloth|A straw hat and patched trousers. In the country nobody will notice you.
boiler_suit|Mechanic's boiler suit|2.60|.80|1.2|1|outfit=mechanic style=work disguise=mechanic|garage hardware shape=cloth|A mechanic's clothes, with the name EARL on the pocket. You can walk into any garage.
lineman_kit|Telephone man's outfit|9.50|3.00|2.6|1|outfit=lineman style=work disguise=lineman|quiet shape=cloth|A belt, a cap and a bag of wire. You can climb a telephone pole, and nobody asks why.
cotton_dress_old|Mended house dress|.60|.10|.5|2|outfit=poor_dress style=poor|dry who_w shape=cloth|An old dress made from flour sacks. You look poor, and the police leave you alone.
uniform|Stolen police uniform|55.00|18.00|2.8|1|outfit=uniform style=law disguise=law|illegal hot shape=cloth|People obey you from a distance. A real policeman will notice that he does not know you.
uniform_guard|National Guard uniform|22.00|7.00|3|1|outfit=guardsman style=law disguise=guard|illegal army hot shape=cloth|With this you can get into the armory at Enid, if nobody looks too closely.
uniform_nurse|Nurse's uniform|4.80|1.40|.8|1|outfit=nurse style=staff disguise=nurse|drug who_w shape=cloth|You can walk into a hospital, and nobody asks what you are doing there.
uniform_bellhop|Bellhop's jacket|6.00|1.80|1|1|outfit=bellhop style=staff disguise=bellhop|quiet shape=cloth|You can carry any suitcase out of the Adolphus Annex.
clerical_collar|Clerical collar and black coat|8.50|2.50|1.8|1|outfit=preacher style=church disguise=church|who_m shape=cloth|You look like a preacher. People trust you, and the police do not search you.
widow_veil|Widow's weeds|7.80|2.40|1.2|1|outfit=widow style=church disguise=church mask=.6|who_w dry shape=cloth|A black dress with a veil that hides most of your face. People leave a widow alone.
overcoat|Long overcoat|16.00|5.50|2.8|1|outfit=coat style=plain hide=long_gun|tailor dry shape=cloth|Long enough to hide a shotgun or a rifle under it.
raincoat|Rubber raincoat|3.40|1.00|1.3|2|outfit=raincoat style=plain rain=1|dry shape=cloth|Keeps you dry.
fur_collar_coat|Coat with a fur collar|29.50|11.00|2.6|1|outfit=bonnie_coat style=rich|tailor who_w shape=cloth|A warm coat for Bonnie. The fur is only rabbit, but she looks rich in it.
cardigan|Knitted cardigan|2.20|.60|.6|2|outfit=cardigan style=plain gift=8|dry shape=cloth|A warm hand-knitted jacket. Blanche would like one as a present.
leather_jacket|Leather jacket|11.50|4.20|2|1|outfit=leather_jacket style=work armor=5|tailor shape=cloth|A pilot's jacket. The thick leather protects you a little.
trousers_riding|Riding breeches and boots|13.00|4.50|2.4|1|outfit=riding style=rich|tailor shape=cloth|Riding clothes. You look like somebody who owns horses.
swimsuit|Wool bathing suit|1.95|.40|.4|1|outfit=swimsuit|dry shape=cloth|For swimming at White Rock or in the hot springs.
fedora|Felt hat|3.50|1.10|.15|2|hat=fedora|tailor dry shape=hat|An ordinary man's hat. Pull it down, and it hides part of your face.
hat_grey|Grey Stetson|9.50|3.50|.2|1|hat=stetson style=law|tailor shape=hat|A sheriff's kind of hat. From a distance people take you for a lawman.
beret|Knitted beret|.89|.25|.06|2|hat=beret gift=7 fame=.03|dry who_w shape=hat|A soft wool hat. Bonnie likes to wear one.
> 1933-04-20 | A hat like the one Bonnie wears in the photographs. Many girls in Dallas have one now.
cloche|Cloche hat|2.45|.70|.1|1|hat=cloche mask=.2|dry who_w shape=hat|A small hat that comes down to the eyebrows and hides part of your face.
straw_hat|Straw hat|.45|.10|.15|2|hat=straw|dry feed shape=hat|Protects you from the sun. You look like a farmer.
flat_cap|Flat cap|.75|.20|.1|2|hat=cap|dry shape=hat|A worker's cap. Thousands of men wear one, so nobody notices it.
work_boots|Work boots|2.98|.90|1.8|1|boots=1 grip=1|shoes shape=shoes|Strong boots with steel toes. You do not slip in them.
dress_shoes|Two-tone shoes|4.50|1.50|1|1|shoes=rich|shoes shape=shoes|Brown and white shoes for elegant places. Raymond has a pair.
red_shoes|Red shoes, size three|4.75|1.60|.6|1|shoes=red gift=22|shoes who_w shape=shoes|Very small red shoes. They fit Bonnie, and she would love them.
tennis_shoes|Canvas shoes|1.10|.25|.6|1|shoes=quiet noise=.7|shoes shape=shoes|The rubber soles make very little noise. Good for burglars.
silk_stockings|Silk stockings|.79|.15|.03|4|gift=9|dry shoes who_w shape=small_box|A present that most women like. You can also pull one over your face.
gloves|Leather gloves|1.35|.40|.1|2|prints=1 glass=1|dry shape=cloth|With these you leave no fingerprints, and broken glass does not cut you.
gloves_work|Work gloves|.35|.08|.2|2|glass=1 wire=1|hardware feed shape=cloth|They protect your hands from barbed wire and broken glass.
spectacles|Plain-glass spectacles|1.10|.30|.03|1|disguise=face power=.4|shape=trinket|Ordinary glass. They make your face harder to recognize.
bandana|Bandanna|.10|.03|.03|6|mask=1|dry counter shape=cloth|Tie it over your nose and mouth, so that nobody can describe your face.
hood_flour|Flour-sack hood|.05|0|.05|4|mask=1.2|quiet shape=cloth|A sack with two holes for the eyes. It hides your whole face and looks silly.
goggles|Motoring goggles|1.40|.40|.1|2|mask=.5 dust=1|garage shape=trinket|They keep the dust out of your eyes and hide part of your face.
satchel|Canvas satchel|2.20|.80|.8|1|carry=14|dry hardware shape=sack|You can carry thirty pounds more with it.
suitcase|Fibre suitcase|3.20|1.00|2.5|1|carry=18 hide=1|dry shape=case|Holds forty pounds. Nobody asks what is in it.
bank_sack|Pair of bank sacks|6.00|2.00|.9|1|carry=32|quiet hot shape=sack|Two strong sacks for seventy pounds of money. The bank's name is printed on them, so hide them.
laundry_bag|Laundry bag|.60|.10|.4|1|carry=20 hide=1|dry shape=sack|A big bag with Lupe Ortega's mark on it. The police do not search laundry.
money_belt|Money belt|1.90|.60|.2|1|purse=300|dry quiet shape=cloth|Holds three hundred dollars under your clothes. The police do not always find it.
shoulder_holster|Shoulder holster|2.80|.90|.4|1|draw=.7 hide=pistol|quiet shape=cloth|Hides a pistol under your jacket, and you can draw it faster.
vest|Bullet-proof vest|45.00|15.00|7.7|1|armor=60|quiet hot army shape=cloth|Steel plates that stop most bullets. Heavy and hot.
vest_light|Silk vest|78.00|28.00|3.2|1|armor=40 run=1|quiet hot shape=cloth|Made of thirty layers of silk. It protects you less than steel, but you can run in it.
`);
