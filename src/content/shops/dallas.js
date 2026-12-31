import {shops} from './_kit.js';
export default shops(`
dallas_bank|bank|harlan_whitlock|9-15|sat,sun|1
$ If you want to talk about your account, go to the window like everybody else.
* appraise
! till=900-1600 office=300-700 vault=6200-9800 boxes=6 loads=14 load_s=9 alarm=60 guards=3 customers=8 armed=1 hard=5 timelock=10 cooldown=28 severity=3.6 fame=14 bounty=400 sympathy=4 payday=mon payday_vault=18000-26000 table=bank_big items=3-5 tips=moses_tate_secret
~ Two vault doors, one time lock, opened at ten. Mondays the armoured car comes and the vault stands open for an hour while they count (10-11).
~ The brass will not carry it all out: fourteen loads, and no crew of fewer than four has the hands for more than eight.

dallas_station|train_station|gus_halloran|5-24|-|1
$ Are you catching a train? The next one leaves at ten-fifteen.
+ sandwich*10 coffee*30 coca_cola*18 candy_bar*12 cigarettes*12 cigar*8 matches*12 newspaper*30 detective_magazine*6 movie_magazine*6 postcard*12 road_map*4 aspirin*4
* sleeper_ticket ticket_false telegram letter phone_local phone_long shoeshine
! till=60-150 office=180-420 loads=4 load_s=8 alarm=75 guards=2 customers=7 armed=1 hard=2 cooldown=14 severity=2.3 fame=4 bounty=80 sympathy=1 table=train items=1-2
? freight_cash|620-980|any 19-22|crack=2 loads=2|gus_halloran_secret|The railroad's cash for the night train. It is in the station's strongbox until ten o'clock, and the lock is very old.

dallas_police|police|walt_dunning|always|-|1
$ Good morning. Is everything all right?
* bail fine_paid
! office=60-180 alarm=20 guards=6 customers=2 armed=1 hard=3 cooldown=28 severity=4.5 fame=12 bounty=300 sympathy=2 table=evidence items=2-4 arms=shotgun,revolver,thompson,tear_gas
~ The evidence room (loot table evidence) also holds whatever was taken from a player at the last arrest.

dallas_hotel|hotel|mabel_dunning|always|-|1.4
$ This is the hotel switchboard. Do you want to make a call?
+ cigarettes*20 cigar*12 cigar_box*2 lighter*2 newspaper*24 postcard*12 roses*3 chocolates_deluxe*3 champagne*4 scotch*3 steak_dinner*12 coffee*40
* room_good suite_night phone_local phone_long telegram shoeshine letter
! till=60-160 casino=220-520 loads=2 load_s=8 alarm=70 guards=2 customers=7 armed=1 hard=3 cooldown=14 severity=2.1 fame=5 bounty=90 sympathy=2 table=hotel items=2-3 tips=marco_bellini_secret
? room_412|140-260 bonds*1|any|pick=2|marco_bellini_secret|Mr. Whitlock's secret room, number 412. There is cash in an envelope, and the bank's real account books.
~ Real rooms are two dollars here and the guests are taxed forty per cent for the carpet. Factor 1.4 applies to goods, not to room prices.

dallas_cafe|cafe|marco_bellini|6-23|-|1
$ Sit down. You look hungry. What can I get you?
+ coffee*60 blue_plate*30 lunch_15c*30 chili_bowl*20 eggs_and_ham*20 hamburger*20 pie*14 whole_pie*2 sandwich*16 buttermilk*10 malted_milk*12 coca_cola*24 wine_jug*4 cigarettes*10 fried_chicken_box*4
* rumour phone_local
! till=18-44 alarm=80 guards=0 customers=7 armed=.5 hard=1 cooldown=6 severity=1.5 fame=2 bounty=15 sympathy=-5
~ Policemen eat here from noon to one. A hold-up then is not a hold-up, it is a mistake.

dallas_paper|newspaper|opal_reeves|7-22|sun|1
$ I'm Opal Reeves, from the Dispatch. Do you have a story for me?
+ newspaper*60 detective_magazine*6 notebook*6 camera_film*6 darkroom_chemicals*2
* newspaper_ad newspaper_letter file_room portrait
! till=14-40 office=90-240 alarm=85 guards=0 customers=3 armed=0 hard=2 cooldown=14 severity=1.4 fame=4 bounty=25 sympathy=-3 table=office items=1-2

dallas_theatre|theatre|hazel_quinn|12-24|-|1
$ Do you want one ticket or two? The picture starts in ten minutes.
+ peanuts*24 candy_bar*24 peppermints*8 chocolates*5 coca_cola*24 movie_magazine*12 sheet_music*6 grease_paint*1 false_moustache*3 spectacles*2
* picture_show picture_balcony
! till=34-90 alarm=85 guards=0 customers=8 armed=0 hard=1 cooldown=7 severity=1.4 fame=2 bounty=20 sympathy=-2
~ Tuesday's take is a third of Saturday's, and all in nickels.

dallas_guns|guns|ellis_grover|7-19|sun|1
$ I sell nails, rope, lamp oil and guns. What do you need?
+ knife*4 bat*3 revolver*4 colt45*2 shotgun*3 rifle*2 lever_rifle*2 ammo_3030*8 ammo_38*10 ammo_38_wad*6 ammo_45*6 ammo_shell*12 ammo_3006*10 shotgun_choke*1 rifle_scope*1 shoulder_holster*2 trap_steel*4 flashlight*4 lantern*4 rope*5 wire_cutters*3 bolt_cutters*2 crowbar*3 nails*12 field_glasses*1 compass*2 canteen*3 fishing_rod*2 fishing_pole*4 gas_mask*2
< weapon,mod,ammo .9 90
* target_range load_shells
! till=26-70 office=60-170 loads=2 load_s=7 alarm=70 guards=0 customers=2 armed=1 hard=2 cooldown=14 severity=2.2 fame=3 bounty=45 sympathy=-2 arms=shotgun,rifle,revolver,colt45 tips=ellis_grover_secret_2
~ The back lock froze four winters ago and was never fixed. After hours it opens to a shoulder (power 0).

dallas_tailor|tailor|anton_lindqvist|9-18|sun|1.1
$ Stand still and turn round, please. Who made this suit? It does not fit you.
+ suit*3 suit_chalk*1 evening_clothes*1 dress_evening*2 suit_ladies*2 dress_red*1 fur_collar_coat*2 overcoat*3 leather_jacket*1 trousers_riding*1 fedora*4 hat_grey*1 cloche*3 gloves*4 silk_stockings*6 cufflinks*2 spectacles*2
* alterations press_suit mend_clothes
! till=22-60 office=70-190 loads=1 load_s=8 alarm=85 guards=0 customers=2 armed=0 hard=2 cooldown=9 severity=1.4 fame=2 bounty=20 sympathy=-2 table=tailor items=1-3

dallas_garage|garage|otto_brandt|always|-|1
$ What is wrong with the car? Start the engine, and I'll listen to it.
+ jerrycan*8 motor_oil*16 antifreeze*6 tyre_kit*8 inner_tube*8 tyre_new*6 tyre_mud*4 tyre_retread*6 spark_plugs*6 fan_belt*6 battery*3 distributor*2 carburettor*2 heads_aluminium*1 overload_springs*2 headlamp*4 spotlight*2 windscreen*3 car_jack*2 tyre_pump*2 wrench_set*1 car_horn_musical*1 goggles*2 boiler_suit*2 seat_covers*2 car_curtains*2 road_map*6 paint_can*3
< part 1 60
* fuel_gallon oil_change wash_car repair_light repair_heavy bullet_holes tyre_fit fit_part repaint repaint_quick store_car
! till=20-54 alarm=95 guards=0 customers=1 armed=0 hard=1 cooldown=6 severity=1.2 fame=1 bounty=12 sympathy=-3

dallas_speakeasy|speakeasy|tiny_mazur|18-4|-|1.3
$ Good evening. Please leave your coats and guns with me.
+ whiskey*16 whiskey_canadian*8 scotch*4 gin_bathtub*10 champagne*4 beer_wildcat*12 beer_legal*36@1933-09-15 steak_dinner*8 cigar*12 cigarettes*14 cigar_box*1 playing_cards*4 matchbook_lantern*20=.01
< moonshine,moonshine_aged,case_moonshine 1.4 180
< whiskey,whiskey_canadian,scotch,gin_bathtub,champagne,case_whiskey,case_canadian,barrel_rum,keg_beer 1.1 420
* rumour cards_table cards_big dice_corner phone_local
! till=90-220 casino=700-1500 loads=3 load_s=8 alarm=0 mob=1 guards=4 customers=10 armed=1 hard=3 cooldown=21 severity=1 fame=6 bounty=0 sympathy=5 table=casino items=1-2 payday=fri payday_casino=1900-2900 tips=lila_fontaine_secret,tiny_mazur_secret
~ They count on Friday past midnight. Tiny goes home to his mother from one to two, and the only alarm is a bell under his foot.
~ Robbing it brings no police and no bounty. It brings a green Packard, for weeks (mob=1, see balance:mob).

dallas_pawn|pawn|sol_adler|8-19|sat|1
$ This is a pawnshop. Do you want to sell something or borrow money on it?
+ lockpick*3 stethoscope*1 skeleton_keys*2 pocket_watch*4 watch_silver*2 wedding_ring*4 brooch*2 locket*2 earrings_garnet*1 cigarette_case*2 stickpin*1 saxophone_alto*2 violin*1 guitar*1 harmonica*3 victrola*1 radio_set*1 typewriter*2 sewing_machine*1 camera*2 camera_folding*1 field_glasses*1 opera_glasses*1 telescope_brass*1 candlesticks*1 mantel_clock*1 ivory_chess*1 medal_war*4 wooden_leg*1 violin_case*1 salesman_case*1 suitcase*3 stamp_album*1 microscope*1 surveyor_kit*1 vest*1 lever_rifle*1 ammo_3030*2
< valuable 1 260 hot
< gift,tool,wear .95 90 hot
< weapon,mod .85 80 hot
* pawn_loan appraise
! till=40-95 office=130-340 loads=2 load_s=8 alarm=85 guards=0 customers=1 armed=1 hard=3 cooldown=14 severity=1.5 fame=2 bounty=20 sympathy=-6 table=pawn items=2-4
~ Never sells a wedding ring before the year is up. Rings in stock are over a year old. The ring in the case marked $40 is not for sale at any price; the row should be shown and refused.

dallas_armory|armory|-|always|-|1
$ This is a National Guard armory. Civilians aren't allowed in here.
! office=80-200 loads=6 load_s=8 alarm=55 guards=4 customers=0 armed=1 hard=4 cooldown=42 severity=4 fame=12 bounty=300 sympathy=0 table=armory items=3-6 arms=bar,bar,thompson,colt45,colt45,rifle,tear_gas military=1 tips=knuckles_doyle_secret
~ Tuesdays and Thursdays from seven, two of the four Guards are at the Trinity gym being hit, and the man with the keys is asleep by eight.

dallas_hospital|hospital|irene_voss|always|-|1
$ I'm Dr. Voss. If you're hurt, show me. If you aren't, I have forty patients waiting.
+ bandage*8 bandage_roll*10 splint_set*3 suture_kit*2 crutch*4 uniform_nurse*1
* checkup charity_ward bullet_out flowers_sent phone_local
! till=20-60 alarm=70 guards=1 customers=6 armed=1 hard=1 cooldown=21 severity=2 fame=3 bounty=40 sympathy=-14 shelf=medicine table=hospital items=2-4
~ Charity ward treats anyone for nothing, and the county clerk writes the name down.

dallas_court|courthouse|amory_sloane|9-17|sat,sun|1
$ I'm Judge Sloane. If you have a case, speak to the clerk first.
< coyote_scalp 1 20
* records_room bail fine_paid lawyer
! till=50-140 office=140-360 loads=2 load_s=8 alarm=40 guards=2 customers=5 armed=1 hard=3 cooldown=21 severity=2.8 fame=6 bounty=120 sympathy=2 table=office items=2-3 arms=shotgun

dallas_jazz|dancehall|deacon_shaw|17-2|mon|1.1
$ Good day, brother, sister. Mind that case, please. My horn's in it.
+ coca_cola*24 beer_wildcat*10 beer_legal*24@1933-09-15 whiskey*6 catfish_plate*16 fried_chicken_box*6 cigarettes*12 sheet_music*6 phonograph_record*6
* dance_night rumour
! till=36-90 office=60-160 casino=90-240 alarm=110 guards=1 customers=12 armed=.5 hard=2 cooldown=9 severity=1.4 fame=3 bounty=15 sympathy=-8

dallas_barber|barber|moses_tate|8-19|sun|1
$ Take a seat. Do you want a haircut or a shave?
+ cigarettes*8 safety_razor*2 shaving_mug*2 newspaper*8
* shave haircut beard_off shoeshine rumour
! till=7-20 alarm=130 guards=0 customers=4 armed=0 hard=1 cooldown=7 severity=1.1 fame=1 bounty=10 sympathy=-9

dallas_market|market|bessie_tate|5-16|sun|.9
$ The peaches are fresh this morning. They're a nickel for three.
+ peaches_fresh*12 watermelon*6 apple*40 orange*24 pecans*12 eggs_dozen*20 hen*8 bread_loaf*14 whole_pie*4 honey_sourwood*2 peach_preserves*8 peanuts*20 tamales*10 boudin*6 catfish*12 rabbits*4 flowers*10 roses*2 umbrella*8 peach_crate*3 ice_block*4 straw_hat*8 baby_things*2 rag_doll*3 marbles*4 playing_whistle*6
< farm,fish,meat 1.05 120
* quack_reading
! till=22-70 alarm=120 guards=0 customers=9 armed=0 hard=1 cooldown=9 severity=1.2 fame=2 bounty=10 sympathy=-10
~ The tills are cigar boxes, eleven of them, and each one is some woman's week.

dallas_boxing|gym|knuckles_doyle|10-22|sun|1
$ I'm Knuckles Doyle, and this is my gym. Do you want to box or to bet?
+ bat*2 liniment*6 marked_cards*1 loaded_dice*2 badge_deputy*1 gin_bathtub*4 cigar*6
< valuable .8 100 hot
* bet_window dice_corner cards_table rumour
! till=30-70 casino=60-190 alarm=0 mob=1 guards=2 customers=6 armed=1 hard=2 cooldown=14 severity=.8 fame=2 bounty=0 sympathy=1 table=casino items=1

dallas_mansion|mansion|constance_whitlock|always|-|1
$ Deliveries go to the side door, please. Oh, you aren't delivering anything. What do you want?
! till=10-30 vault=1400-2600 boxes=3 loads=3 load_s=8 alarm=75 guards=2 customers=3 armed=1 hard=4 cooldown=42 severity=2.6 fame=8 bounty=200 sympathy=8 table=mansion items=4-6 tips=harlan_whitlock_secret_2,alma_reed_secret_2
? dutch_cows|painting_dutch*1 bonds*2 diamonds*1|any|move=1|harlan_whitlock_secret_2|Mr. Whitlock's private safe. It is in the study, behind the painting of the cows.
~ The study key lives in the blue ginger jar. On New Year's Eve the whole house is in the front rooms.
`);
