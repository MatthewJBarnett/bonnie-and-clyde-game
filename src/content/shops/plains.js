import {shops} from './_kit.js';
// Boise City and the Dust Bowl
export default shops(`
boise_store|general|clem_yoder|7-20|sun|1.05
$ Shut the door quickly, please. The dust gets into the flour.
+ canned_beans*30 canned_tomatoes*16 dried_beans*10 cornmeal*10 flour_sack*6 crackers*8 sardines*8 jerky*6 apple*8=.05 buttermilk*4 coffee_tin*5 sugar_sack*3 spring_water*12 candy_bar*8 cough_drops*16 petroleum_jelly*12 dust_mask*10 bandage*6 salve*3 laudanum*1 liniment*3 cigarettes*8 tobacco_sack*10 matches*12 candle*8 kerosene*6 lantern*3 shovel*4 rope*4 nails*10 goggles*3 bandana*8 overalls*4 dress_cloth*2 blanket*3 groceries*4 sandwich*4 pie*4 road_map*3 tyre_kit*2 jerrycan*3 fishing_pole*1
< jackrabbit_ears,farm,hide,staple 1 25
* rumour letter target_range=.10
! till=6-18 office=40-120 alarm=150 guards=0 customers=2 armed=.3 hard=1 cooldown=30 severity=1.3 fame=1 bounty=10 sympathy=-16
~ Prices jump in a black blizzard everywhere but here. Hattie will not have it.
~ The fishing pole has been in the window since 1929.

boise_bank|bank|silas_crane|10-14|sat,sun|1
$ If you have come for a loan, the answer is no. The bank has no money to lend.
! till=30-80 office=30-90 vault=90-240 boxes=2 loads=3 load_s=8 alarm=140 guards=1 customers=1 armed=1 hard=2 cooldown=28 severity=2.7 fame=7 bounty=140 sympathy=-6 notes=43 notes_sympathy=16 table=bank_poor items=1-2 tips=hattie_yoder_secret
~ There is no money in it: that went to Dallas, a farm at a time. What is in the safe is forty-three mortgage notes (item farm_note). Taking the cash alone costs 6 sympathy. Burning the notes earns 16, and the county court's copies burned in 1931.

boise_hotel|hotel|lena_ostrander|always|-|1
$ Welcome to the Crystal Hotel. A room is one dollar, and supper is thirty cents.
+ coffee*10 eggs_and_ham*6 soap_bar*4 postcard*6 whiskey*2
* room_good=1.25 room_night suite_night=3.00 bath_public=.35 cards_table
! till=4-13 alarm=150 guards=0 customers=1 armed=0 hard=1 cooldown=14 severity=1.3 fame=1 bounty=10 sympathy=-5 table=hotel items=1

boise_church|church|josiah_pike|always|-|1
$ God has sent these storms because of our sins! Repent! And good morning to you.
+ soup_line*20=.01
* plate confession sleep_free
! alarm=0 guards=0 customers=2 armed=0 hard=1 cooldown=60 severity=1.3 fame=1 bounty=5 sympathy=-18 table=church items=0-1
~ The soup is free. The record says one cent because a shop row needs a price; show it as free and take it as a donation of nothing.

dust_farm|house|minna_vogel|always|-|1
$ My husband is buried over there. He dug eleven wells on this farm and never found water.
* sleep_free
~ There is nothing here to rob. If a player searches it, give them the dust.

relief_camp|camp|june_hadley|always|-|1
$ Half the people in this tent have dust pneumonia. Wash your hands before you touch anybody.
+ soup_line*30=.01 dust_mask*20=.03
* checkup=0 sleep_free wash_clothes=0
! alarm=0 guards=0 customers=20 armed=0 hard=1 cooldown=60 severity=1.6 fame=1 bounty=15 sympathy=-25 shelf=medicine
~ Medicine money: about eleven dollars. She does not have a joke for that.

enid_armory|armory|homer_stiles|always|-|1
$ State your business! This is an army building, and civilians aren't allowed in!
! office=40-130 loads=5 load_s=8 alarm=130 guards=2 customers=0 armed=1 hard=2 cooldown=42 severity=3.6 fame=10 bounty=220 sympathy=0 military=1 table=armory items=3-5 arms=bar,bar,colt45,colt45,rifle,shotgun,tear_gas tips=homer_stiles_secret
~ Saturday evenings the garrison is at the airfield watching the flying, and there is Homer, the keys and a bottle.

enid_airfield|airfield|wes_tolliver|7-19|-|1
$ Do you want a ride in my airplane? It's two dollars, and I've only crashed twice this year.
+ coffee*8 goggles*4 leather_jacket*1 compass*3 canteen*2 gas_mask*1 jerrycan*4 motor_oil*6
* plane_hop plane_out parachute_leaflets rumour
! alarm=0 guards=0 customers=1 armed=0 hard=1 cooldown=30 severity=1 fame=1 bounty=5 sympathy=-10 till=5-14
~ The tin is fuel money. Without it he does not fly for three days, and nobody else in the state will take you out for $35.

kansas_grain|grain|-|7-18|sun|1
$ Put your wagon on the scale first. Then unload the grain and sign here.
+ wheat_bushel*40 corn_bushel*40 horse_oats*10
< corn_bushel,wheat_bushel,coal_sack 1.05 200
< hog,steer .95 90
! office=30-90 alarm=160 guards=1 customers=1 armed=.5 hard=2 cooldown=14 severity=1.3 fame=1 bounty=15 sympathy=-3 table=freight items=1

kansas_racetrack|racetrack|roscoe_finn|10-23|mon,tue|1.1
$ Step right up, folks! Every ride is a dime, and the races start at two!
+ peanuts*40 candy_bar*20 ice_cream_cone*40 snow_cone*40 ice_block*4 lemonade*40 hamburger*30 coca_cola*40 watermelon*6 kewpie*14 tin_car*6 rag_doll*4 marbles*8 playing_whistle*12 megaphone*1 loaded_dice*1 beer_legal*40@1933-04-07
< wanted_poster,antlers,wooden_leg 1 3
* fair_game bet_window quack_reading plane_hop=2 rumour
! till=30-85 alarm=110 guards=1 customers=20 armed=.3 hard=1 cooldown=14 severity=1.4 fame=4 bounty=25 sympathy=-4
? calf_other_head|340-640|sat,sun 17-23|unscrew=1|roscoe_finn_secret|On race days the ticket money is in the calf's second head. It is made of plaster, and it unscrews.

radio_mast|radio|sparks_delgado|always|-|1
$ Hello! Do you want to see how a radio station works? Don't touch anything!
+ battery*1 radio_set*1 phonograph_record*6 coca_cola*6
< radio_set,crate_radios,phonograph_record .9 60 hot
* radio_song
! till=8-24 alarm=170 guards=0 customers=1 armed=0 hard=1 cooldown=14 severity=1.3 fame=3 bounty=15 sympathy=-4

red_river_bridge|bridge|-|always|-|1
~ Nothing is sold here. The WPA has not been invented and nor, on one side, has the road.

pritchard_farm|house|cora_pritchard|always|-|1
$ The bridge is out. Don't try to drive across. I've pulled five cars out of that river.
+ eggs_dozen*3=.14 whole_pie*1=.45 buttermilk*2
* sleep_free mend_clothes=.20

hoover_camp|camp|ida_moon|always|-|1
$ The children eat first. If you want some soup too, bring me something to put in it.
+ tin_cup*4 bait_worms*6
* sleep_free quack_reading=.10
! alarm=0 guards=0 customers=20 armed=.1 hard=1 cooldown=60 severity=1 fame=1 bounty=0 sympathy=-20
~ Nothing here is worth taking, and the game should let a player find that out.
`);
