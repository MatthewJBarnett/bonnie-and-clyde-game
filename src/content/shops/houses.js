import {rows} from './_kit.js';
// Safehouses, what can be done to them, and the causes: where money goes when there is nothing left to buy.
const houses=rows('house','house:',['id','place','name:text','rent','deposit','nights','beds','raid','unlock','desc:text'],`
barrow_station|barrow_station|The back room at the Star|0|0|-|3|.35|st_03_two_toes_short|The first place the law looks, and still home.
parker_house|parker_house|Emma's front room|0|0|1|2|.40|-|One night at a time. There is always a car at the end of the street with two hats in it.
joplin_hideout|joplin_hideout|The garage apartment|12.50|25|-|4|.20|st_13_full_pardon|Two rooms over a double garage. The neighbours notice things, and then they notice them to one another.
ozark_cabin|ozark_cabin|The cabin on the ridge|4.00|10|-|4|.05|st_08_birthday|One road in, and you can hear a car coming for two miles.
cole_house|cole_house|John Cole's empty house|5.00|15|-|4|.10|st_32_black_lake|A porch, a pump, pines on three sides. He takes rent in advance and does not sleep.
red_crown_cabin|red_crown|Cabin with a garage, by the week|10.00|0|14|4|.30|-|Brick, with one door that matters.
crystal_room|boise_hotel|Number nine at the Crystal|3.50|0|-|2|.12|-|The wallpaper is available on request. So is the silence.
annex_room|dallas_hotel|A room at the Annex, by the week|17.50|0|14|2|.45|-|Room service, a telephone, and four policemen at breakfast.
nell_flour_room|west_dallas_store|The room behind the flour|0|0|2|6|.08|-|Names on the wall back to 1914. Opens at opinion 40 with Nell.
calico_saloon|ghost_town|Upstairs at the Calico|0|0|-|6|.04|-|No rent, no water, one lioness.
`);
const upgrades=rows('upgrade','upgrade:',['id','name:text','price','effect:kv','desc:text'],`
bed|Feather beds|22|sleep=2 focus=1|Heals in half the time and nobody wakes up angry at Buck.
medicine|Medicine shelf|30|free=bandage daily=2|Gauze, salve and a lamp to see by.
pantry|Stocked pantry|18|daily_food=3|Something to eat every morning that did not come out of a can.
floor|False floor|45|stash=1 search=-.9|Money and guns under the boards survive an arrest, and a raid.
bench|Reloading bench|60|ammo=.5 bench=1|Your own ammunition at half the price, and a vice to hold a gun still while you ruin it.
garage|Covered garage|85|repair=1 plates=1 cars=2|Repair, paint and change plates where no aeroplane, neighbour or cousin can see.
lookout|A lookout and a good dog|55|warning=45|Forty-five seconds before any raid. The dog is the reliable one.
radio|Police-band radio|70|heat=-.3 warning=20|Hear where the law is looking. Sparks sets it up, and asks you not to touch that.
backdoor|A second way out|38|exit=1|A window, a plank and a path through the trees. Everybody should have had one at the Red Crown.
telephone|Telephone, under another name|26|call=1|"Red beans" costs a nickel to say.
piano|Upright piano|40|focus=.5 music=2|Two keys stick. It makes a room into a place people live.
curtains|Curtains|9|raid=-.05|Not newspaper. Mrs. Crabtree has views about newspaper.
`);
// steps: what is given each time, in dollars. total: when it is finished. done: the lasting change (flag set, place state, or what people do).
const causes=rows('cause','cause:',['id','place','who','name:text','step','total','sympathy','opinion','done:text','desc:text'],`
yoder_note|boise_store|clem_yoder|The note on the Mercantile|40|340|.8|6|The store stays open whatever happens to the bank; Hattie feeds anyone who gives your name.|Thirty dollars by Monday, and then another Monday.
farms_back|kansas_grain|adele_winslow|Farms bought back|60|2580|1|1|One farm at a time, 43 in all: lamps in windows, a plowed field, smoke from a chimney, a name painted back on a mailbox.|Sixty dollars at the courthouse steps buys back a quarter-section, if nobody bids against you. After a word with the crowd, nobody does.
relief_ward|relief_camp|june_hadley|A ward with a floor|75|900|1|8|A wooden ward replaces four tents; coughing at night is halved; Mary Beecham gets a window.|Sixty tents on a budget for forty.
river_clinic|hoover_camp|irene_voss|Four hours a night|50|600|1|8|Dr. Voss opens a real clinic at the Riverbank on Tuesdays; charity treatment there writes no names down.|She does it on carbolic and temper. This would be bandages.
miners_pay|commerce_mine|stan_kowalski|Pay the men in dollars|100|1200|1.2|7|The scrip window closes. The House of Lords stands the crew a drink, for ever.|Every man in the shift, the difference between sixty cents and a dollar.
rig_wages|kilgore_field|calvin_tate|Four rigs' wages|250|3500|.8|3|Clears the shame of robbing the payday; rigs give directions, not descriptions.|Put back what was theirs. Nobody needs to see who by.
row_lawyer|sharecropper_row|isaiah_booker|A lawyer who has read the book|60|480|1|9|The deed of 1871 is heard in court; Mae Caldwell has forty acres with a gin on it.|Forty letters by hand, and the Governor cannot read them. A lawyer types.
burial_club|gibsland_church|sister_odessa|The burial club|20|240|.8|7|Nobody in the parish goes into the ground under a number.|Twenty dollars puts somebody down with their own name on top.
credit_book|west_dallas_store|nell_ortega|Pay off the book|30|420|1|9|The book is closed and started again. Eleven families are square, and none of them is told by whom.|Eleven families, one ledger, and a wholesaler in no mood.
tate_college|dallas_barber|moses_tate|Tuition|80|640|.8|7|A girl from Crowdus Street goes to college in Marshall, and writes to Moses, and he reads it to every chair.|She is seventeen. She has beaten him at chess since she was nine.
eastham_fare|huntsville_diner|birdie_malone|Bus fare home|15|300|.8|6|Every man released from Eastham rides home. The list on the wall begins to match the State's.|They let a man out with a suit, and a road.
ambulance|joplin_police|orrin_maddox|The proper ambulance|100|1300|.5|5|Joplin has an ambulance. It will come for you as well.|He is collecting. He is not saying who from.
lily|juke_joint|pearl_washington|The can marked LILY|25|500|.6|8|Lila Fontaine buys the lease of her own hall, and there are no separate shows.|Pearl will only look away while you do it.
rusk_shares|kilgore_field|jack_rusk|Two hundred and twelve letters|100|2120|.6|6|He posts the letters, at last, each with ten dollars in it.|They all begin the same way. This would let him finish them.
emma_house|parker_house|emma_parker|Emma's house, clear|50|1150|.3|10|Emma never sews another overall. She sews anyway.|She will ask where it came from. Then she will stop asking.
barrow_pumps|barrow_station|henry_barrow|New pumps for the Star|45|360|.3|8|Two glass-topped pumps, and a roof over them. Henry stands under it when it is not raining.|Eleven cents a gallon does not buy a pump.
`);
export default [...houses,...upgrades,...causes];
