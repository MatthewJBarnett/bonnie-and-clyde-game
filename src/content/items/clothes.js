import {items} from './_kit.js';
// outfit: id for SetOutfit. style: what people take you for: poor plain work rich law church staff. mask: hides the face. carry: extra kilograms of loot. armor: points soaked.
// who: clyde-sized things fit any man, bonnie-sized any woman; 'm', 'w' or nothing for both.
export default items('wear',`
suit|Three-piece suit|24.00|9.00|2.4|2|outfit=suit style=rich|tailor who_m shape=cloth|Grey worsted, two weeks' wages. Bank managers stand up for it.
suit_chalk|Chalk-stripe suit|40.00|14.00|2.5|1|outfit=suit_chalk style=rich fame=.05|tailor who_m shape=cloth|Two pair of trousers. Raymond says it fits him like a rumour. Everybody remembers the suit, which is the trouble with it.
suit_ready|Ready-made suit|14.75|4.50|2.3|2|outfit=suit_ready style=plain|dry who_m shape=cloth|Off the rack, with a rack's opinion of a man's shoulders.
suit_salesman|Salesman's brown suit|11.00|3.00|2.2|1|outfit=salesman style=plain disguise=salesman|dry who_m shape=cloth|Shiny at the seat and hopeful at the lapel. The country is full of them, and nobody looks at one twice.
dress_day|Cotton day dress|1.98|.60|.5|3|outfit=day_dress style=plain|dry who_w shape=cloth|Printed percale. Buttons down the front, pockets for a list or a derringer.
dress_red|Red knit dress|6.90|2.40|.8|1|outfit=red_dress style=rich fame=.05|dry who_w shape=cloth|Bonnie saw it in the window at Titche's and went round the block twice to be sure it had seen her.
dress_evening|Evening gown|18.50|7.00|1|1|outfit=fancy style=rich|tailor who_w shape=cloth|Bias-cut satin. It is held up by nerve.
dress_church|Navy church dress|5.40|1.80|.7|1|outfit=church style=church disguise=church|dry who_w shape=cloth|White collar. Says that you know all the verses.
suit_ladies|Lady's travelling suit|12.50|4.50|1.5|1|outfit=ladies_suit style=rich disguise=examiner|tailor who_w shape=cloth|Gabardine, small hat to match. A bank will offer it a chair.
evening_clothes|Dinner suit|38.00|14.00|2.5|1|outfit=fancy style=rich|tailor who_m shape=cloth|For the Blue Lantern and other sins.
tuxedo_waiter|Waiter's jacket|7.50|2.20|1.2|2|outfit=waiter style=staff disguise=waiter|quiet shape=cloth|White, starched. In a big house no one has ever seen the face above it.
work_clothes|Work clothes|4.00|1.00|1.9|2|outfit=work style=work|dry feed shape=cloth|Denim and sweat. Nobody looks twice.
overalls|Pair of overalls|.79|.20|1|3|outfit=overalls style=work|dry feed shape=cloth|Emma gets forty cents the dozen for the sewing. The good seam is free.
farm_clothes|Farm clothes|3.00|.70|1.6|2|outfit=farm style=poor|dry feed shape=cloth|Straw hat and patched knees. The countryside looks after its own.
boiler_suit|Mechanic's boiler suit|2.60|.80|1.2|1|outfit=mechanic style=work disguise=mechanic|garage hardware shape=cloth|Somebody called EARL, over the pocket. Answer to it.
lineman_kit|Telephone man's outfit|9.50|3.00|2.6|1|outfit=lineman style=work disguise=lineman|quiet shape=cloth|Belt, cap and a satchel of wire. You may climb anything in Texas in broad day.
cotton_dress_old|Mended house dress|.60|.10|.5|2|outfit=poor_dress style=poor|dry who_w shape=cloth|Flour sack, but a good flour.
uniform|Stolen police uniform|55.00|18.00|2.8|1|outfit=uniform style=law disguise=law|illegal hot shape=cloth|Good at a distance. Up close somebody always knew the man it was cut for.
uniform_guard|National Guard uniform|22.00|7.00|3|1|outfit=guardsman style=law disguise=guard|illegal army hot shape=cloth|Wool, in August. The sergeant at Enid will salute it, and then count his rifles.
uniform_nurse|Nurse's uniform|4.80|1.40|.8|1|outfit=nurse style=staff disguise=nurse|drug who_w shape=cloth|White, a cape, a watch pinned upside down. Doors open, and so do shirts.
uniform_bellhop|Bellhop's jacket|6.00|1.80|1|1|outfit=bellhop style=staff disguise=bellhop|quiet shape=cloth|Annex red, eleven buttons. Carry any suitcase through any lobby.
clerical_collar|Clerical collar and black coat|8.50|2.50|1.8|1|outfit=preacher style=church disguise=church|who_m shape=cloth|There are three kinds of men nobody searches, and this is two of them.
widow_veil|Widow's weeds|7.80|2.40|1.2|1|outfit=widow style=church disguise=church mask=.6|who_w dry shape=cloth|Black, with a veil to the chin. People step off the pavement for it.
overcoat|Long overcoat|16.00|5.50|2.8|1|outfit=coat style=plain hide=long_gun|tailor dry shape=cloth|Hides a shotgun, and most of a rifle.
raincoat|Rubber raincoat|3.40|1.00|1.3|2|outfit=raincoat style=plain rain=1|dry shape=cloth|Yellow, or black for people who would rather not be a lighthouse.
fur_collar_coat|Coat with a fur collar|29.50|11.00|2.6|1|outfit=bonnie_coat style=rich|tailor who_w shape=cloth|Rabbit that has been told it is fox.
cardigan|Knitted cardigan|2.20|.60|.6|2|outfit=cardigan style=plain gift=8|dry shape=cloth|Hand-knit. Blanche says a thing keeps its shape if a person does.
leather_jacket|Leather jacket|11.50|4.20|2|1|outfit=leather_jacket style=work armor=5|tailor shape=cloth|Aviator's. Wes sold the pilot's scarf separately.
trousers_riding|Riding breeches and boots|13.00|4.50|2.4|1|outfit=riding style=rich|tailor shape=cloth|For people who own a horse, and people who are about to.
swimsuit|Wool bathing suit|1.95|.40|.4|1|outfit=swimsuit|dry shape=cloth|Weighs two pounds dry and as much as a drowned sheep wet.
fedora|Felt hat|3.50|1.10|.15|2|hat=fedora|tailor dry shape=hat|Snap brim. Pulled down it is a disguise, pushed back it is an argument.
hat_grey|Grey Stetson|9.50|3.50|.2|1|hat=stetson style=law|tailor shape=hat|Too much hat for most people. The man it suits asks what you drive.
beret|Knitted beret|.89|.25|.06|2|hat=beret gift=7 fame=.03|dry who_w shape=hat|Every girl in Dallas has one since the newspapers came out.
cloche|Cloche hat|2.45|.70|.1|1|hat=cloche mask=.2|dry who_w shape=hat|A little out of fashion, and it comes down to the eyebrows. Both are useful.
straw_hat|Straw hat|.45|.10|.15|2|hat=straw|dry feed shape=hat|Keeps the sun off and the sheriff guessing.
flat_cap|Flat cap|.75|.20|.1|2|hat=cap|dry shape=hat|A thousand men a day come off the freights in one.
work_boots|Work boots|2.98|.90|1.8|1|boots=1 grip=1|shoes shape=shoes|Steel at the toe, for a man who still has all of his.
dress_shoes|Two-tone shoes|4.50|1.50|1|1|shoes=rich|shoes shape=shoes|Brown and white. Raymond has them resoled before they need it.
red_shoes|Red shoes, size three|4.75|1.60|.6|1|shoes=red gift=22|shoes who_w shape=shoes|Size three. There are not many feet they would fit, and only one pair that ought to run in them.
tennis_shoes|Canvas shoes|1.10|.25|.6|1|shoes=quiet noise=.7|shoes shape=shoes|Rubber soles. A floorboard would have to be asked twice.
silk_stockings|Silk stockings|.79|.15|.03|4|gift=9|dry shoes who_w shape=small_box|A run in one is a tragedy, a pair over two heads is a felony.
gloves|Leather gloves|1.35|.40|.1|2|prints=1 glass=1|dry shape=cloth|Leaves nothing on a safe but a little shine.
gloves_work|Work gloves|.35|.08|.2|2|glass=1 wire=1|hardware feed shape=cloth|For barbed wire, hot radiators and other people's fences.
spectacles|Plain-glass spectacles|1.10|.30|.03|1|disguise=face power=.4|shape=trinket|Adds a mortgage and two children to any face.
bandana|Bandanna|.10|.03|.03|6|mask=1|dry counter shape=cloth|Pull it up before you walk in.
hood_flour|Flour-sack hood|.05|0|.05|4|mask=1.2|quiet shape=cloth|Two holes and SELF RISING across the forehead. Witnesses do tend to mention it.
goggles|Motoring goggles|1.40|.40|.1|2|mask=.5 dust=1|garage shape=trinket|For dust, for speed, and for a face that has been in the paper.
satchel|Canvas satchel|2.20|.80|.8|1|carry=14|dry hardware shape=sack|Over the shoulder, thirty pounds of anything.
suitcase|Fibre suitcase|3.20|1.00|2.5|1|carry=18 hide=1|dry shape=case|Everything a family owned went into four of these. People will not look long at one.
bank_sack|Pair of bank sacks|6.00|2.00|.9|1|carry=32|quiet hot shape=sack|Stencilled and strong. Carries seventy pounds and says from where.
laundry_bag|Laundry bag|.60|.10|.4|1|carry=20 hide=1|dry shape=sack|Lupe Ortega's mark on it. Nobody opens other people's washing.
money_belt|Money belt|1.90|.60|.2|1|purse=300|dry quiet shape=cloth|Keeps three hundred dollars next to the skin, where an arrest does not always find it.
shoulder_holster|Shoulder holster|2.80|.90|.4|1|draw=.7 hide=pistol|quiet shape=cloth|Mr. Lindqvist will let out the left side and never say why.
vest|Bullet-proof vest|45.00|15.00|7.7|1|armor=60|quiet hot army shape=cloth|Silk and steel plate. Heavy, hot, worth it.
vest_light|Silk vest|78.00|28.00|3.2|1|armor=40 run=1|quiet hot shape=cloth|Thirty layers, Chicago made, by a priest's tailor. Stops a .38 and an argument.
`);
