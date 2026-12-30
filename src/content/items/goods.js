import {items} from './_kit.js';
// gift: how much a gift raises the opinion of a person who would like it. likes: whose weakness it is.
export default [...items('gift',`
cigarettes|Pack of cigarettes|.15|.05|.04|10|focus=.2 gift=4 bribe=.5|smoke shape=small_box|Bonnie smokes these. She never smoked the cigar.
cigar|Cigar|.10|.03|.02|10|focus=.1 gift=4|smoke shape=small_box|For the photograph only. Try explaining that to four million readers.
cigar_box|Box of Tampa cigars|3.75|1.60|.6|2|gift=14 bribe=6|smoke|Fifty, cedar box, a lady on the lid. Opens a conversation with a captain.
tobacco_sack|Sack of tobacco|.05|.01|.03|12|focus=.15 gift=2|smoke shape=sack|With papers. The string goes in the teeth, so both hands are free for lying.
pipe_tobacco|Tin of pipe tobacco|.12|.03|.08|8|focus=.15 gift=5|smoke|Prince somebody on the tin. Fits a hip pocket and stops very little.
snuff|Tin of snuff|.10|.02|.04|6|focus=.1 gift=4|smoke|For ladies of a certain age who would like you to stop looking.
matches|Box of matches|.05|.01|.03|10|light=1 fire=1|counter shape=small_box|One would free half of Cimarron County, says Hattie.
lighter|Petrol lighter|1.95|.70|.06|1|light=1 fire=1 gift=9|counter shape=trinket|Works in wind. Works in a dark cellar for the length of time it takes to wish it had not.
flowers|Bunch of wildflowers|.20|0|.2|3|gift=6 spoils=2|shape=bunch|For a mother, a grave, or a lioness. The same bunch does for all three.
roses|Dozen roses|2.50|.40|.7|1|gift=14 spoils=3|shape=bunch|Hothouse, in a box, from a man who has never once asked who they are for.
chocolates|Box of chocolates|.80|.30|.5|3|heal=12 gift=9|shape=box|A little luxury in a lean year. The soft ones are the round ones.
chocolates_deluxe|Two-pound box, with ribbon|2.25|.90|1.1|2|heal=20 gift=15|as=chocolates shape=box|The better box. Ada Pruitt would know it across a street.
dress_cloth|Bolt of dress cloth|2.00|.80|2.2|2|gift=14|dry shape=roll|Ten yards, printed. Emma Parker sews her own, and everybody else's.
groceries|Basket of groceries|2.40|.50|7|2|gift=18 feeds=7|staple shape=basket|Flour, coffee, lard, sugar, a little bacon on top where it shows. A week for a family.
baby_things|Parcel for a baby|1.90|.40|.8|1|gift=16|dry shape=parcel|Two gowns, a blanket, four squares and a rattle. The shopgirl will ask when.
rag_doll|Rag doll|.45|.10|.2|1|gift=9|toy shape=cloth|Button eyes. Made at a church, from a dress somebody remembers.
tin_car|Tin racing car|.39|.10|.2|1|gift=9|toy shape=trinket|Winds up, goes four yards, hits a chair. The number on it is seventeen.
marbles|Bag of marbles|.10|.02|.25|1|gift=5 distract=1|toy shape=sack|Thirty and a shooter. Spilled on a marble floor they are worth a deputy each.
harmonica|Harmonica|.50|.15|.08|1|gift=9 music=1|music shape=trinket|Key of C. Plays the train, the other train, and the one about the train.
guitar_strings|Set of guitar strings|.35|.10|.03|3|gift=4|music shape=envelope|Thirty-five cents, all six. The E goes first.
ukulele|Ukulele|3.95|1.50|.6|1|gift=14 music=1|music shape=instrument|Four strings and an unreasonable cheerfulness.
guitar|Guitar|11.50|4.50|1.8|1|gift=20 music=2|music shape=instrument|Mail order, spruce top, painted palm tree. The palm tree is thrown in.
sheet_music|Sheet music|.25|.05|.05|6|gift=5|music shape=paper|The one everybody is humming, with a moon on the front.
phonograph_record|Phonograph record|.35|.10|.2|6|gift=7|music shape=plate|Two songs. It was seventy-five cents before the crash, and the songs were happier.
movie_magazine|Movie magazine|.10|.02|.2|4|gift=6 focus=.05|print shape=paper|Bonnie reads the captions aloud and improves them.
detective_magazine|Detective magazine|.15|.02|.25|4|gift=4 focus=.05|print shape=paper|True cases, with posed photographs. In one of them you are played by a man from Ohio.
romance_novel|Dollar novel|1.00|.25|.35|2|gift=7 focus=.1|print shape=book|She marries the wrong brother on page nine and spends three hundred pages finding out.
poetry_book|Book of verse|1.50|.40|.4|1|gift=10 focus=.15|print shape=book|Leather back, somebody's prize from 1911. Bonnie counts the feet with her thumb.
notebook|Notebook and pencil|.10|.02|.15|3|gift=4 write=1|print shape=book|Ruled. Every poem starts by turning to the middle, so that it does not look like the first.
fountain_pen|Fountain pen|2.75|1.00|.03|1|gift=11 write=1|print shape=trinket|Lever-fill, gold nib. Signs a mortgage as smoothly as a love letter.
lipstick|Lipstick|.39|.08|.03|3|gift=7 charm=.05|drug shape=trinket|Ten cents at the five and dime, thirty-nine for the one that stays on.
face_powder|Compact of face powder|.65|.15|.08|2|gift=7 charm=.05|drug shape=trinket|The mirror is good for corners as well.
perfume|Bottle of perfume|1.25|.45|.15|2|gift=12 charm=.1|drug shape=small_box|Evening in some city or other. A hound will thank you for wearing it.
hair_dye|Bottle of henna rinse|.75|.15|.3|2|disguise=hair|drug|From red to brown in forty minutes, over a tourist-court sink. Leaves a ring.
safety_razor|Safety razor|.95|.30|.1|1|gift=6 shave=1|drug shape=small_box|With five blades. A beard is a disguise, and so is not having one any more.
shaving_mug|Mug and brush|.60|.15|.4|1|gift=5 shave=1|drug shape=cup|A barber will keep yours on his shelf with your name in gold, for all the good that does you.
soap_bar|Cake of soap|.05|.01|.12|6|wash=1|staple shape=small_box|Washes blood out in cold water. Whittled and blacked, it has got two men out of county jails.
hand_mirror|Hand mirror|.45|.12|.2|1|gift=6 corner=1|dry shape=plate|For hair, for signalling, and for seeing round a door without your head.
quilt|Patchwork quilt|4.50|1.80|2|1|gift=18 rest=.1|dry shape=cloth|Eleven women, one winter. Every square is somebody's Sunday dress.
kewpie|Fairground doll|.10|.02|.3|1|gift=6|toy shape=trinket|Plaster, with glitter. Won for a dollar forty, a dime at a time.
radio_set|Table radio|19.00|8.00|6.4|1|gift=40|hot shape=radio|Six tubes, walnut case. On a clear night it will get you Mexico and a sermon at the same time.
radio_console|Console radio|62.00|24.00|29|1|gift=60|hot shape=radio|A piece of furniture that talks. Four dollars down and the rest of your life.
victrola|Portable phonograph|17.50|7.00|7|1|gift=34 music=3|hot shape=case|Winds up, closes like a suitcase, and plays Lila Fontaine beside a river at midnight.
alarm_clock|Alarm clock|1.15|.30|.5|1|gift=5 timer=1|hardware shape=trinket|Two bells and a hammer. Has a second career in the hands of anyone patient.
tent|Canvas tent|8.50|3.20|11|1|camp=1 rest=.3|shape=roll|Sleeps four who are fond of each other. Marked U.S., and never mind that.
blanket|Wool blanket|2.40|.70|1.9|2|rest=.2 gift=9|dry shape=cloth|Army grey. Over your knees it is a blanket and over a rifle it is a rug.
camp_stove|Camp stove|4.60|1.70|5|1|camp=.5 brew=1|hardware shape=machine|Two burners in a green box. The burners take turns.
playing_cards|Pack of playing cards|.25|.06|.1|2|gift=4|counter shape=small_box|Fifty-two, sealed. An honest pack is a disappointment to some people.
marked_cards|Reader deck|3.50|1.00|.1|1|cheat=poker|quiet shape=small_box|Look for the bird on the back. The bird's tail tells you. So does the look on Doyle's face if he catches it.
loaded_dice|Pair of loaded dice|2.00|.60|.02|1|cheat=dice|quiet shape=trinket|Sixes. Take them out again after two throws, or take out your teeth.
fishing_pole|Cane pole and line|.60|.15|.7|1|fish=1|hardware feed shape=long_tool|Cane, cork, hook. As good as Ned Ferris's, though do not say so in front of Ned Ferris.
fishing_rod|Rod and casting reel|6.75|2.60|1.1|1|fish=2|hardware shape=long_tool|Steel rod, level-wind reel. The fish are not told what it cost.
fishing_flies|Card of tied flies|.75|.20|.03|3|bait=3|shape=paper|Three years' tying was in that tin, and somebody took it for money.
bait_worms|Can of worms|.05|0|.3|3|bait=1 spoils=4|shape=can|A nickel a can from a boy who will not say where he digs.
umbrella|Umbrella|.30|.10|.6|1|rain=1 gift=3|dry shape=long_tool|Thirty cents. In sunshine, twenty. Bessie Tate is a scientist.
`),...items('paper',`
newspaper|Evening paper|.03|0|.2|2|news=1 focus=.02|print|Three cents. Find out what you did today, and how tall you are.
road_map|Filling-station road map|.10|.02|.06|2|tool=map|print|Free with a fill, a dime without. Shows every road that existed when it was drawn.
road_map_marked|Marked road map|3.00|.80|.06|1|tool=map ways=1|print quiet as=road_map|Somebody has pencilled in the fords, the farm gates and the two bridges a posse forgets.
postcard|Picture postcard|.03|0|.01|4|write=1|print|The Adolphus Annex, hand-tinted, with a cross over a window that is not yours.
stamps|Book of stamps|.36|.10|.01|2|write=1|print|Twelve threes. Two cents a letter until July of '32, when even mail went up.
poem_sheet|Poem, in Bonnie's hand|0|0|.01|20|focus=.2|family|She will read it to you if you do not ask.
wanted_poster|Wanted poster|0|.25|.02|6|focus=.05|print keep_value|Take it down and there is one less. There is always a boy who will give you a quarter for it.
house_deed|Deed|0|0|.03|4|-|print|One page, one stamp, and somebody's whole life in the description of the boundaries.
farm_note|Mortgage note|0|0|.03|43|burn=note|print|Paper that owns a farm. Burns at the same temperature as other paper.
business_card|Insurance man's cards|.60|0|.05|1|disguise=salesman|print|Fifty, engraved, for a Mr. J. Callahan who has never missed a premium.
badge_deputy|Special deputy's badge|4.00|1.50|.05|1|disguise=law|quiet keep_value shape=trinket|Tin. Sold by the gross to people who wanted to be asked for one.
draft_blank|Book of blank drafts|6.00|2.00|.2|1|con=1|quiet hot|From a bank that failed in 1931, which has not reached everybody yet.
matchbook_lantern|Blue Lantern matchbook|0|0|.01|5|light=.3|counter|There is a telephone number inside, in a hand that slopes the wrong way.
`)];
