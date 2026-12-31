import {items} from './_kit.js';
// gift: how much a gift raises the opinion of a person who would like it. likes: whose weakness it is.
export default [...items('gift',`
cigarettes|Pack of cigarettes|.15|.05|.04|10|focus=.2 gift=4 bribe=.5|smoke shape=small_box|They calm you down. Bonnie smokes this brand.
cigar|Cigar|.10|.03|.02|10|focus=.1 gift=4|smoke shape=small_box|A cheap cigar. Give it to somebody who smokes them.
> 1933-04-20 | Bonnie held one for a photograph as a joke. She does not smoke them.
cigar_box|Box of Tampa cigars|3.75|1.60|.6|2|gift=14 bribe=6|smoke|Fifty good cigars. A present for an important man, or a bribe.
tobacco_sack|Sack of tobacco|.05|.01|.03|12|focus=.15 gift=2|smoke shape=sack|Tobacco and papers for rolling your own cigarettes.
pipe_tobacco|Tin of pipe tobacco|.12|.03|.08|8|focus=.15 gift=5|smoke|A present for somebody who smokes a pipe.
snuff|Tin of snuff|.10|.02|.04|6|focus=.1 gift=4|smoke|Powdered tobacco. Some older ladies like it.
matches|Box of matches|.05|.01|.03|10|light=1 fire=1|counter shape=small_box|For lighting a lamp, a fuse or a fire.
lighter|Cigarette lighter|1.95|.70|.06|1|light=1 fire=1 gift=9|counter shape=trinket|Makes fire even in the wind. A good present.
flowers|Bunch of wildflowers|.20|0|.2|3|gift=6 spoils=2|shape=bunch|A small present. You can also put them on a grave.
roses|Dozen roses|2.50|.40|.7|1|gift=14 spoils=3|shape=bunch|Twelve red roses in a box.
chocolates|Box of chocolates|.80|.30|.5|3|heal=12 gift=9|shape=box|A present that almost everybody likes.
chocolates_deluxe|Two-pound box, with ribbon|2.25|.90|1.1|2|heal=20 gift=15|as=chocolates shape=box|A bigger and better box. Ada Pruitt loves these.
dress_cloth|Bolt of dress cloth|2.00|.80|2.2|2|gift=14|dry shape=roll|Ten yards of printed cotton. Emma Parker can make dresses from it.
groceries|Basket of groceries|2.40|.50|7|2|gift=18 feeds=7|staple shape=basket|Flour, coffee, lard, sugar and bacon. Enough food for a family for a week.
baby_things|Parcel for a baby|1.90|.40|.8|1|gift=16|dry shape=parcel|Clothes, a blanket and a rattle, for a family with a new baby.
rag_doll|Rag doll|.45|.10|.2|1|gift=9|toy shape=cloth|Made at a church from old dresses. A present for a child.
tin_car|Tin racing car|.39|.10|.2|1|gift=9|toy shape=trinket|A toy car that you wind up. A present for a child.
marbles|Bag of marbles|.10|.02|.25|1|gift=5 distract=1|toy shape=sack|A present for a child. Drop them on a hard floor, and a policeman will slip on them.
harmonica|Harmonica|.50|.15|.08|1|gift=9 music=1|music shape=trinket|A small instrument. You can play it at the campfire.
guitar_strings|Set of guitar strings|.35|.10|.03|3|gift=4|music shape=envelope|Six new strings for a guitar.
ukulele|Ukulele|3.95|1.50|.6|1|gift=14 music=1|music shape=instrument|A small guitar with four strings.
guitar|Guitar|11.50|4.50|1.8|1|gift=20 music=2|music shape=instrument|A cheap guitar from a mail-order catalog.
sheet_music|Sheet music|.25|.05|.05|6|gift=5|music shape=paper|The notes of a popular song.
phonograph_record|Phonograph record|.35|.10|.2|6|gift=7|music shape=plate|Two songs, one on each side.
movie_magazine|Movie magazine|.10|.02|.2|4|gift=6 focus=.05|print shape=paper|News about film stars. Bonnie reads every one that she can get.
detective_magazine|Detective magazine|.15|.02|.25|4|gift=4 focus=.05|print shape=paper|Stories about real crimes. Sometimes there is one about you.
romance_novel|Dollar novel|1.00|.25|.35|2|gift=7 focus=.1|print shape=book|A love story.
poetry_book|Book of verse|1.50|.40|.4|1|gift=10 focus=.15|print shape=book|Poems. Bonnie would love this.
notebook|Notebook and pencil|.10|.02|.15|3|gift=4 write=1|print shape=book|Bonnie writes her poems in one like this.
fountain_pen|Fountain pen|2.75|1.00|.03|1|gift=11 write=1|print shape=trinket|A good pen with a gold tip.
lipstick|Lipstick|.39|.08|.03|3|gift=7 charm=.05|drug shape=trinket|You look better with it, and people are friendlier to you.
face_powder|Compact of face powder|.65|.15|.08|2|gift=7 charm=.05|drug shape=trinket|You look better with it. There is a small mirror in the lid.
perfume|Bottle of perfume|1.25|.45|.15|2|gift=12 charm=.1|drug shape=small_box|You smell good, and people are friendlier to you. A nice present.
hair_dye|Bottle of henna rinse|.75|.15|.3|2|disguise=hair|drug|Changes the color of your hair, so that witnesses describe somebody else.
safety_razor|Safety razor|.95|.30|.1|1|gift=6 shave=1|drug shape=small_box|For shaving. Without a beard you are harder to recognize.
shaving_mug|Mug and brush|.60|.15|.4|1|gift=5 shave=1|drug shape=cup|For shaving soap.
soap_bar|Cake of soap|.05|.01|.12|6|wash=1|staple shape=small_box|Washes blood out of clothes. Two prisoners once cut a false pistol out of soap and escaped with it.
hand_mirror|Hand mirror|.45|.12|.2|1|gift=6 corner=1|dry shape=plate|Hold it round a corner to see who is there.
quilt|Patchwork quilt|4.50|1.80|2|1|gift=18 rest=.1|dry shape=cloth|A thick blanket that eleven women sewed together. You sleep well under it.
kewpie|Fairground doll|.10|.02|.3|1|gift=6|toy shape=trinket|A small plaster doll, the prize at the fairground.
radio_set|Table radio|19.00|8.00|6.4|1|gift=40|hot shape=radio|At night you can hear stations as far away as Mexico. A very good present.
radio_console|Console radio|62.00|24.00|29|1|gift=60|hot shape=radio|A big radio in a wooden cabinet. Very heavy.
victrola|Portable phonograph|17.50|7.00|7|1|gift=34 music=3|hot shape=case|Plays records anywhere, because it has no plug. You wind it up by hand.
alarm_clock|Alarm clock|1.15|.30|.5|1|gift=5 timer=1|hardware shape=trinket|Wakes you up. It can also set off a bomb.
tent|Canvas tent|8.50|3.20|11|1|camp=1 rest=.3|shape=roll|For four people. With a tent you can sleep anywhere.
blanket|Wool blanket|2.40|.70|1.9|2|rest=.2 gift=9|dry shape=cloth|A warm army blanket. You can also hide a rifle under it.
camp_stove|Camp stove|4.60|1.70|5|1|camp=.5 brew=1|hardware shape=machine|For cooking when you camp. It has two burners.
playing_cards|Pack of playing cards|.25|.06|.1|2|gift=4|counter shape=small_box|A new pack of cards.
marked_cards|Reader deck|3.50|1.00|.1|1|cheat=poker|quiet shape=small_box|There is a secret sign on the back of each card, so you can cheat at poker. Do not get caught.
loaded_dice|Pair of loaded dice|2.00|.60|.02|1|cheat=dice|quiet shape=trinket|They nearly always show a six. Use them only once or twice, or people will notice.
fishing_pole|Cane pole and line|.60|.15|.7|1|fish=1|hardware feed shape=long_tool|A simple fishing pole with a line and a hook.
fishing_rod|Rod and casting reel|6.75|2.60|1.1|1|fish=2|hardware shape=long_tool|A good steel rod. You can cast farther and catch bigger fish.
fishing_flies|Card of tied flies|.75|.20|.03|3|bait=3|shape=paper|Bait for trout. Somebody made them by hand.
bait_worms|Can of worms|.05|0|.3|3|bait=1 spoils=4|shape=can|Bait for fishing. They live for four days.
umbrella|Umbrella|.30|.10|.6|1|rain=1 gift=3|dry shape=long_tool|Keeps you dry. Bessie Tate sells them for twenty cents when the sun shines and thirty cents when it rains.
`),...items('paper',`
newspaper|Evening paper|.03|0|.2|2|news=1 focus=.02|print|Read what the papers say about you today.
road_map|Filling-station road map|.10|.02|.06|2|tool=map|print|Shows the main roads. Free when you fill your tank.
road_map_marked|Marked road map|3.00|.80|.06|1|tool=map ways=1|print quiet as=road_map|Shows small roads, farm gates and two bridges that the police do not watch.
postcard|Picture postcard|.03|0|.01|4|write=1|print|A picture of the Adolphus Annex hotel. You can write home on it.
stamps|Book of stamps|.36|.10|.01|2|write=1|print|Twelve stamps, for letters.
poem_sheet|Poem, in Bonnie's hand|0|0|.01|20|focus=.2|family|One of Bonnie's poems. She will read it to you if you ask her.
wanted_poster|Wanted poster|0|.25|.02|6|focus=.05|print keep_value|Take it down, and fewer people will recognize you. Boys buy them for a quarter.
house_deed|Deed|0|0|.03|4|-|print|The paper that says who owns a house.
farm_note|Mortgage note|0|0|.03|43|burn=note|print|A farmer's debt to the bank. If you burn it, the farmer can keep the farm.
business_card|Insurance man's cards|.60|0|.05|1|disguise=salesman|print|Fifty cards in the name of J. Callahan, insurance man. With these you can pretend to be a salesman.
badge_deputy|Special deputy's badge|4.00|1.50|.05|1|disguise=law|quiet keep_value shape=trinket|A cheap tin badge. From a distance people think that you are a deputy.
draft_blank|Book of blank drafts|6.00|2.00|.2|1|con=1|quiet hot|Blank checks from a bank that has closed. You can cheat somebody who does not know that yet.
matchbook_lantern|Blue Lantern matchbook|0|0|.01|5|light=.3|counter|Matches from the Blue Lantern. Somebody has written a telephone number inside.
`)];
