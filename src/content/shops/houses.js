import {rows} from './_kit.js';
// Safehouses, what can be done to them, and the causes: where money goes when there is nothing left to buy.
const houses=rows('house','house:',['id','place','name:text','rent','deposit','nights','beds','raid','unlock','desc:text'],`
barrow_station|barrow_station|The back room at the Star|0|0|-|3|.35|st_03_two_toes_short|The police always look here first, but Clyde's parents never turn you away.
parker_house|parker_house|Emma's front room|0|0|1|2|.40|-|Bonnie's mother lets you stay for one night at a time. The police often watch the street.
joplin_hideout|joplin_hideout|The garage apartment|12.50|25|-|4|.20|st_13_full_pardon|Two rooms over a garage for two cars. The neighbours are curious.
ozark_cabin|ozark_cabin|The cabin on the ridge|4.00|10|-|4|.05|st_08_birthday|A quiet cabin in the hills. There is only one road, so you can hear a car long before it arrives.
cole_house|cole_house|John Averill's empty house|5.00|15|-|4|.10|st_32_black_lake|An empty house in the pine woods with a porch and a water pump. The rent is due in advance.
red_crown_cabin|red_crown|Cabin with a garage, by the week|10.00|0|14|4|.30|-|A brick cabin with its own garage. There is only one way out.
crystal_room|boise_hotel|Number nine at the Crystal|3.50|0|-|2|.12|-|A quiet hotel room in Boise City. Few people come here.
annex_room|dallas_hotel|A room at the Annex, by the week|17.50|0|14|2|.45|-|A comfortable room in the center of Dallas. Policemen eat breakfast downstairs.
nell_flour_room|west_dallas_store|The room behind the flour|0|0|2|6|.08|-|Nell Ortega hides you in her store for nothing, if she likes you well enough.
calico_saloon|ghost_town|Upstairs at the Calico|0|0|-|6|.04|-|An empty saloon in the ghost town. There is no rent and no water, and a lion lives next door.
`);
const upgrades=rows('upgrade','upgrade:',['id','name:text','price','effect:kv','desc:text'],`
bed|Feather beds|22|sleep=2 focus=1|You sleep better and recover twice as fast.
medicine|Medicine shelf|30|free=bandage daily=2|Bandages and salve, new every day.
pantry|Stocked pantry|18|daily_food=3|There is food for everybody every morning.
floor|False floor|45|stash=1 search=-.9|Hide money and guns under the floor. The police hardly ever find them.
bench|Reloading bench|60|ammo=.5 bench=1|Make your own ammunition for half the price.
garage|Covered garage|85|repair=1 plates=1 cars=2|Repair and paint your cars and change their plates, where nobody can see you.
lookout|A lookout and a good dog|55|warning=45|A man and a dog warn you forty-five seconds before the police arrive.
radio|Police-band radio|70|heat=-.3 warning=20|Listen to the police, so that you know where they are searching.
backdoor|A second way out|38|exit=1|A window and a path through the trees, so that you can escape from the back.
telephone|Telephone, under another name|26|call=1|Call your families and friends from the house.
piano|Upright piano|40|focus=.5 music=2|Play music in the evening. Everybody feels better.
curtains|Curtains|9|raid=-.05|People outside cannot see who is in the house.
`);
// steps: what is given each time, in dollars. total: when it is finished. done: the lasting change (flag set, place state, or what people do).
const causes=rows('cause','cause:',['id','place','who','name:text','step','total','sympathy','opinion','done:text','desc:text'],`
yoder_note|boise_store|clem_yoder|The debt on the Mercantile|40|360|.8|6|The Yoders keep their store. Hattie feeds anybody who says that you sent them.|The Yoders owe the bank money for their store. If they do not pay, they will lose it.
farms_back|kansas_grain|adele_winslow|Farms bought back|60|2580|1|1|Farmers move back to their farms, one after another, until all forty-three have their land again.|The bank sells farms at the courthouse for sixty dollars each. Buy them and give them back to the families.
relief_ward|relief_camp|june_hadley|A hospital for the camp|75|900|1|8|The camp gets a wooden hospital instead of four tents, and fewer people cough at night.|Sixty sick families live in tents. June Hadley needs a real building for them.
river_clinic|hoover_camp|irene_voss|A clinic by the river|50|600|1|8|Dr. Voss opens a clinic at the camp on Tuesdays. She treats the poor for nothing and writes down no names.|Dr. Voss treats the people at the river camp in her free time. She needs bandages and medicine.
miners_pay|commerce_mine|stan_kowalski|Pay the men in dollars|100|1200|1.2|7|The company has to pay in dollars. Ruby Lamar gives your gang free drinks from now on.|The company pays the miners in coupons that are worth much less than dollars. Pay them the difference.
rig_wages|kilgore_field|calvin_tate|Four rigs' wages|250|3500|.8|3|The oil workers forgive you, and they will not tell the police where you are.|You robbed the oil workers of their wages. Pay them back.
row_lawyer|sharecropper_row|isaiah_booker|A lawyer for the sharecroppers|60|480|1|9|The court accepts the old deed, and Mae Caldwell gets forty acres of land.|The sharecroppers have a deed from 1871 that says the land is theirs. They need a lawyer to prove it.
burial_club|gibsland_church|sister_odessa|The burial club|20|240|.8|7|Nobody in the parish is buried without a name any more.|Poor people are buried here without a name on the grave. Twenty dollars pays for a proper funeral.
credit_book|west_dallas_store|nell_ortega|Pay off the book|30|420|1|9|Nell writes off all the debts. Eleven families owe nothing, and she does not tell them who paid.|Eleven families owe Nell money for food, and Nell owes her supplier. Pay the debts for them.
tate_college|dallas_barber|moses_tate|Tuition|80|640|.8|7|A girl from Crowdus Street goes to college. She writes to Moses, and he reads her letters to his customers.|A clever girl of seventeen from Crowdus Street would like to go to college, but her family cannot pay for it.
eastham_fare|huntsville_diner|birdie_malone|Bus fare home|15|300|.8|6|Every man who is let out of Eastham can now take the bus home.|Prisoners who are let out of Eastham have to walk home. Many of them never arrive.
ambulance|joplin_police|orrin_maddox|The proper ambulance|100|1300|.5|5|Joplin has an ambulance. It will come for you, too.|Joplin has no ambulance. Chief Maddox is collecting money for one.
lily|juke_joint|pearl_washington|The can marked LILY|25|500|.6|8|Lila Fontaine rents her own hall. Black and white people can sit there together.|Pearl Washington is saving money for the singer Lila Fontaine in a can marked LILY. Put some money in it.
rusk_shares|kilgore_field|jack_rusk|Two hundred and twelve letters|100|2120|.6|6|Jack Rusk mails his letters, each with ten dollars in it.|Jack Rusk sold shares in a dry oil well to 212 people. He wants to pay them back.
emma_house|parker_house|emma_parker|Emma's house, paid off|50|1150|.3|10|The house belongs to Emma. She no longer has to sew overalls for money.|Bonnie's mother still owes the bank money for her house. Pay it off.
barrow_pumps|barrow_station|henry_barrow|New pumps for the Star|45|360|.3|8|The filling station has two new gas pumps with a roof over them.|Henry Barrow's gas pumps are old, and he cannot pay for new ones.
`);
export default [...houses,...upgrades,...causes];
