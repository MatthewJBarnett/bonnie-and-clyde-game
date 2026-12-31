import {shops} from './_kit.js';
// Joplin, the hills, Arkansas and Route 66
export default shops(`
joplin_hideout|safehouse|ada_pruitt|always|-|1
$ Your rent is due on Monday. I don't allow dogs, and I don't allow noise after ten.
+ lemonade*6=.10
? piano_stool|64-118|mon,tue|open=1|ada_pruitt_secret_2|Mrs. Pruitt's rent money. She keeps it in the piano stool.

joplin_bank|bank|effie_maddox|9-15|sun|1
$ Good day. Do you want to put money in or take it out?
! till=320-560 office=120-280 vault=1500-2700 boxes=4 loads=8 load_s=8 alarm=45 guards=2 customers=6 armed=1 hard=3 cooldown=28 severity=3.4 fame=11 bounty=280 sympathy=1 table=bank items=2-3 payday=fri payday_vault=3900-4900 scrip=2600 tips=stan_kowalski_secret
~ Two streets from the police. The fast job, or the silent one.
~ On Fridays the mine's payroll lies beside its scrip. Scrip is worth nothing anywhere: a load of it weighs the same and spends your time (scrip = dollars of it in the vault, mixed in unless a player reads the bands, 1.5 s a load).

joplin_jeweler|jeweler|septimus_clore|9-18|sun|1.25
$ Good day. Are you looking for a ring or a necklace?
+ paste_necklace*6=34 necklace*2 diamond_ring*2 wristwatch*2 gold_watch*1 brooch*3 earrings_garnet*2 locket*3 cufflinks*3 signet_ring*2 wedding_ring*4 stickpin*2 silver_teapot*1 candlesticks*2 mantel_clock*1
< diamonds,sapphire_pin,necklace .9 300 hot
* appraise=0
! till=30-80 office=190-420 loads=2 load_s=7 alarm=60 guards=1 customers=2 armed=1 hard=3 cooldown=28 severity=2.4 fame=6 bounty=90 sympathy=2 cases=4 table=jewelry items=4-6 tips=sol_adler_secret,septimus_clore_secret
~ Thursday at half past four the insurance man has been and gone and Mr. Clore is a heavy sleeper: no guard, no alarm, and he claims $4,000 whatever is taken. Two in three of the pearls are paste.

joplin_police|police|orrin_maddox|always|-|1
$ I'm Chief Maddox. I haven't seen you in Joplin before. Where are you staying?
* bail fine_paid
! alarm=20 guards=5 customers=1 armed=1 hard=3 cooldown=28 severity=4.3 fame=11 bounty=280 sympathy=1 table=evidence items=2-3 arms=shotgun,rifle,revolver,tear_gas

joplin_station|train_station|josie_kemp|5-24|-|1
$ Number, please. Sorry, I've been at the telephone switchboard all night.
+ coffee*24 sandwich*8 coca_cola*12 candy_bar*12 cigarettes*10 newspaper*20 postcard*10 movie_magazine*4 road_map*4
* sleeper_ticket ticket_false telegram letter phone_local phone_long
! till=26-70 alarm=80 guards=1 customers=5 armed=1 hard=1 cooldown=14 severity=2 fame=3 bounty=60 sympathy=0 table=train items=1
? hatbox|1500-2300|fri 22-24|switch=1|ruby_lamar_secret|A gangster's money, in a hatbox on the Friday night train. Bring another hatbox and exchange them.

joplin_saloon|speakeasy|ruby_lamar|11-3|-|1.05
$ I'm Ruby, and this is my saloon. Whiskey is thirty cents and beer is a dime.
+ whiskey*20 whiskey_canadian*6 scotch*3 beer_wildcat*18 beer_legal*60@1933-04-07 keg_beer*1@1933-04-07 boiled_eggs*20 sandwich*10 chili_bowl*16 cigar*10 cigarettes*14 matches*14 playing_cards*4
< moonshine,moonshine_aged,case_moonshine 1.2 150
< whiskey,whiskey_canadian,case_whiskey,case_canadian,keg_beer,barrel_rum 1.05 260
* rumour cards_table dice_corner pool_table union_box phone_local
! till=50-130 casino=220-480 loads=2 load_s=8 alarm=100 guards=2 customers=12 armed=1 hard=2 cooldown=14 severity=1.2 fame=3 bounty=10 sympathy=-9 table=casino items=1
~ Banks for the union and buries for the poor. There is a circle in hell for the free lunch jar.

commerce_garage|garage|hiram_stokes|7-20|-|1
$ That engine sounds rough. When did you last change the oil?
+ tyre_new*6 tyre_mud*4 inner_tube*6 tyre_kit*5 spark_plugs*8 fan_belt*6 battery*3 distributor*3 carburettor*3 heads_aluminium*2 overload_springs*2 headlamp*4 windscreen*3 door_ford*2 motor_oil*16 antifreeze*8 snow_chains*4 car_jack*2 wrench_set*2 spotlight*1 car_horn_musical*1 seat_covers*3 car_curtains*2 paint_can*4 jerrycan*5 road_map*6
< part .9 60
* fuel_gallon=.17 oil_change wash_car repair_light repair_heavy tyre_fit fit_part repaint store_car
! till=22-60 alarm=75 guards=0 customers=2 armed=0 hard=1 cooldown=9 severity=1.4 fame=2 bounty=20 sympathy=-4
~ The dealer. New Fords at list (records car:*). A coupe in the window that has never been in the rain.

platte_doctor|drugs|hollis_finch|always|-|1
$ You're limping. Are you hurt?
+ bandage*10 bandage_roll*8 salve*6 laudanum*4 suture_kit*3 splint_set*3 aspirin*10 quinine*4 cough_syrup*8 cough_drops*12 petroleum_jelly*8 boric_acid*4 smelling_salts*3 thermometer*2 stethoscope*1 doctor_bag*1 crutch*2 whiskey*6 malted_milk*14 ice_cream_cone*20 coca_cola*18 lipstick*4 hair_dye*3 perfume*1 chocolates*3 cigarettes*10 camera_film*8 darkroom_outfit*1 darkroom_chemicals*3 ear_cotton*6 spectacles*2 dust_mask*6
* doctor_quiet bullet_out checkup limb_brace phone_local
! till=18-46 alarm=70 guards=0 customers=2 armed=0 hard=2 cooldown=14 severity=1.5 fame=2 bounty=20 sympathy=-8 shelf=medicine

joplin_quarry|quarry|josef_nowak|7-17|sun|1
$ Please walk slowly here. This truck is full of explosives.
* powder_deal
! alarm=150 guards=2 customers=1 armed=1 hard=1 cooldown=21 severity=2.4 fame=3 bounty=60 sympathy=0 arms=dynamite
? powder_shed|dynamite*24 blasting_cap*2 fuse_coil*2 nitro_vial*1|any 18-6|key=thermometer|josef_nowak_secret|The key to the powder shed hangs behind the thermometer. If it is over ninety degrees, do not touch the dynamite. It could explode.

commerce_mine|mine|stan_kowalski|always|-|1.4
$ I am Stan. I speak for miners' union here. Sit down, if you are not from the company.
+ carbide_lamp*6 pickaxe*4 work_boots*3 canned_beans*12=.13 gloves_work*6 tobacco_sack*8
* union_box powder_deal
! till=30-80 alarm=110 guards=3 customers=4 armed=1 hard=3 cooldown=21 severity=2.2 fame=5 bounty=90 sympathy=0 table=mine items=1-2 vault=300-700 payday=fri payday_vault=1700-2500 boxes=1
~ Friday after noon the dollars are up the hill and being turned into paper. Taking them is robbing the company only if the men are paid (cause:miners_pay).

platte_store|store|slim_dawkins|always|-|1.1
$ Welcome to Slim's Castle! It's the only gas station in Missouri with a tower.
+ hamburger*20 chili_bowl*16 coffee*40 eggs_and_ham*16 fried_chicken_box*8 pie*10 sandwich*10 jerky*8 coca_cola*30 orange_drink*18 grape_soda*18 beer_legal*24@1933-04-07 candy_bar*18 peanuts*14 cigarettes*14 cigar*6 matches*12 moonshine*6=1.30 bandage*4 aspirin*6 flashlight*2 jerrycan*4 motor_oil*8 tyre_kit*4 fan_belt*2 road_map*8 postcard*18 sticking_plaster*4 spare_plates*2 camera_film*4
< moonshine,case_moonshine 1 40
< eggs_dozen,honey_sourwood,wild_honey,venison 1 20
* fuel_gallon cabin_night=.75 forget_face rumour phone_local
! till=16-40 alarm=140 guards=0 customers=2 armed=.5 hard=1 cooldown=7 severity=1.2 fame=2 bounty=12 sympathy=-4
? armour_left_leg|170-310|any|unscrew=1|slim_dawkins_secret_2|Slim's savings. They are in the left leg of the suit of armour.

red_crown|motel|viola_crabtree|always|-|1.05
$ Welcome to the Red Crown. How many of you are staying? I charge for each person.
+ coffee*30 blue_plate*18 fried_chicken_box*8 eggs_and_ham*16 beer_legal*30@1933-04-07 coca_cola*20 cigarettes*10 newspaper*10 soap_bar*8
* cabin_night=2.00 store_car wash_clothes phone_local
! till=14-38 alarm=100 guards=0 customers=5 armed=.5 hard=1 cooldown=9 severity=1.4 fame=2 bounty=15 sympathy=-3
? peach_towels|130-240|any 23-24|carry=hamper|viola_crabtree_secret|The tavern's money for the day. At closing time somebody carries it across the yard in a laundry basket, under the peach-coloured towels.
~ Two dollars a cabin, garage between. She counts the dinners that go across and tells the man who asks.

dexfield_park|camp|-|always|-|1
$ The park's closed. Somebody was killed on the roller coaster.
* sleep_free=0

iowa_farm|house|otto_feller|6-20|-|1
$ Are you from the loan company? If you are, I have nothing to say to you.
+ eggs_dozen*8=.12 milk_quart*8=.06 bread_loaf*3 smoked_ham*1=1.60 summer_sausage*3 corn_bushel*30 milk_can*2 eggs_crate*2 hen*4=.45 hog*2 whole_pie*2=.40
* sleep_free
! alarm=0 guards=0 customers=3 armed=.6 hard=1 cooldown=60 severity=1.4 fame=1 bounty=10 sympathy=-14 table=home items=1

drive_diner|cafe|nora_lyle|always|-|1
$ Coffee is a nickel. What would you like to eat?
+ coffee*60 blue_plate*24 lunch_15c*20 hamburger*24 eggs_and_ham*24 fried_chicken_box*10 pie*18 whole_pie*3 malted_milk*14 sandwich*14 coca_cola*30 orange_drink*12 candy_bar*12 cigarettes*10 road_map*6 newspaper*8
< eggs_dozen,eggs_crate,venison,milk_can 1 25
* rumour phone_local phone_long
! till=14-30 alarm=150 guards=0 customers=6 armed=.4 hard=1 cooldown=7 severity=1.3 fame=1 bounty=10 sympathy=-9
~ There was twenty-two dollars in it. She had it counted for something.

ozark_still|still|granny_fitch|always|-|1
$ You don't look like government men. They wear clean collars. Come on up and tell me what you want.
+ moonshine*60 case_moonshine*4 moonshine_aged*6 ginseng*1 wild_honey*2 salve*2=.50 mash_yeast*2
< sugar_sack,sugar_crate,corn_bushel,mash_yeast,copper_tubing,still_small 1.15 60 hot
* sleep_free quack_reading=0
! alarm=0 guards=1 customers=1 armed=1 hard=1 cooldown=60 severity=.6 fame=1 bounty=0 sympathy=-12 table=still items=2-4
~ Eighty cents a jar. No credit, no short measure, and she puts a word on it if you take it for nothing: for a week afterwards something small goes wrong each day.

ozark_cabin|safehouse|-|always|-|1

ozark_mine_cave|cave|-|always|-|1

hot_springs|bathhouse|ola_benton|8-21|-|1.3
$ Leave your shoes there and hang your hat on the peg. A bath is a dollar ten.
+ cigar*10 lemonade*12 soap_bar*10 newspaper*12 salve*2 perfume*2 scotch*2
* bath_spring massage shave shoeshine rumour cards_big phone_long
! till=40-90 casino=320-760 loads=2 load_s=8 alarm=95 guards=2 customers=8 armed=1 hard=2 cooldown=21 severity=2 fame=6 bounty=70 sympathy=4 table=bathhouse items=1-2
? numbered_boxes|280-520 gold_watch*2 signet_ring*1 stickpin*1 cigarette_case*1|any 14-19|key=steam|ola_benton_secret|The guests' watches and wallets, in the boxes behind the desk. The key hangs on a nail next to the steam pipe.

fayetteville_store|grocery|grace_brown|7-19|sun|1.05
$ Good day. Please keep your hands where I can see them. I've been robbed before.
+ honey_sourwood*10 wild_honey*1 apple*30 canned_beans*12 cornmeal*8 flour_sack*4 sugar_sack*3 coffee_tin*5 bacon_slab*3 smoked_ham*1 jerky*6 eggs_dozen*8 bread_loaf*8 coca_cola*14 candy_bar*10 tobacco_sack*8 matches*10 candle*8 kerosene*4 lantern*2 rope*3 axe*2 blanket*3 quilt*1 dress_cloth*2 groceries*3 bandage*4 salve*4 liniment*3 jerrycan*2 snow_chains*2
< ginseng,wild_honey,hide,eggs_dozen,hen,pecans 1 45
* rumour
! till=9-24 alarm=170 guards=0 customers=1 armed=1 hard=1 cooldown=30 severity=1.6 fame=1 bounty=15 sympathy=-18
~ Her husband was killed in a hold-up at this counter. She will put the money on the wood without being asked and look at your hands the whole time.

state_line_store|store|earl_dunaway|always|-|1
$ This pump's in Texas and that one's in Arkansas. Gas is a cent cheaper in Arkansas.
+ coca_cola*20 orange_drink*12 candy_bar*12 chewing_gum*8 peanuts*10 sandwich*6 cigarettes*10 matches*12 road_map*10 jerrycan*4 motor_oil*10 radiator_water*8 tyre_kit*3 inner_tube*3 fan_belt*2 goggles*1 newspaper*6
* fuel_gallon=.16 wash_car tyre_fit rumour
! till=5-14 alarm=160 guards=0 customers=1 armed=.3 hard=1 cooldown=9 severity=1.1 fame=1 bounty=10 sympathy=-4 tips=dot_kimball_secret
? biscuit_tin|190-380|any|under=hound|earl_dunaway_secret|A month's money in a biscuit tin, under the dog by the door. The dog is only a rug. There is most money at the end of the month.
~ Gas is 17c on the Texas side and 16c on the other. dot_kimball_secret points at the same tin.
`);
