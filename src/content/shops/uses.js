import {shops} from './_kit.js';
// What an ordinary building of each kind sells, does and has in it. Used by every building in buildings.json that has no record of its own (match its `use`).
// The signs painted by the world builder say LUNCH 15C, SHAVE 15C, ROOMS 50C and SUITS PRESSED 35C, so these prices do too.
export default shops(`
bakery|bakery|-|6-17|sun|1
$ Those are today's. These are yesterday's. Yesterday is four cents.
$ Mind, the tray is hot. Everything else in here is only warm.
$ You want it in a box? The box is free. It's the string costs me.
+ bread_loaf*20 bread_day_old*10 doughnuts*10 cinnamon_rolls*6 whole_pie*5 layer_cake*3 coffee*12
! till=7-22 office=12-40 alarm=130 guards=0 customers=2 armed=0 hard=1 cooldown=5 severity=1.1 fame=1 bounty=10 sympathy=-3

barber|barber|-|8-18|sun,mon|1
$ Next. Sit. How do you want it, and who do you want it to look like?
$ That's a week on the road, that neck.
$ Shave's fifteen, talk's free, and you'll want the shave first.
+ safety_razor*2 shaving_mug*2 cigarettes*6
* shave haircut beard_off shoeshine
! till=5-18 office=8-30 alarm=130 guards=0 customers=3 armed=0 hard=1 cooldown=5 severity=1.1 fame=1 bounty=10 sympathy=-3

bar|bar|-|11-24|-|1
$ Soft drinks. That's what the sign says. How soft was you thinking?
$ Coffee cup or a real glass? The cup's the same money and better manners.
$ I don't know you. That's all right. I don't know most of these.
+ coca_cola*12 near_beer*24 beer_legal*36@1933-04-07 beer_wildcat*12 whiskey*8=3 gin_bathtub*8 boiled_eggs*12 cigarettes*10 cigar*8 matches*10 playing_cards*2
< moonshine,moonshine_aged,case_moonshine 1.1 60
< whiskey,case_whiskey,keg_beer,beer_wildcat 1 60
* rumour dice_corner phone_local
! till=14-46 office=18-60 casino=30-110 alarm=0 mob=1 guards=1 customers=5 armed=1 hard=1 cooldown=6 severity=.6 fame=1 bounty=0 sympathy=0 table=bar items=1-2

butcher|butcher|-|7-18|sun|1
$ Lean or cheap?
$ That's a nice piece. It was a nicer pig.
$ Liver's eight cents. For a dog, you say. It's always for a dog.
+ bait_liver*8 bacon_slab*5 salt_pork*8 summer_sausage*8 smoked_ham*1 lard_pail*4 boudin*6
< meat,hen 1 25
< hog,steer 1 60
! till=8-26 office=12-40 alarm=120 guards=0 customers=2 armed=1 hard=1 cooldown=5 severity=1.2 fame=1 bounty=10 sympathy=-2

cafe|cafe|-|6-22|-|1
$ Counter or table? Table's the same, only further.
$ It's meat loaf. It was meat loaf yesterday, and it won.
$ You want that in a bag, or are you staying to be looked at?
+ coffee*60 lunch_15c*30 blue_plate*20 chili_bowl*20 hamburger*20 eggs_and_ham*20 barbecue_plate*10 pie*10 sandwich*12 buttermilk*8 coca_cola*18 cigarettes*8 matches*10 fried_chicken_box*4
< fish,eggs_dozen 1 8
* phone_local rumour
! till=8-28 office=10-45 alarm=105 guards=0 customers=4 armed=0 hard=1 cooldown=5 severity=1.3 fame=1 bounty=10 sympathy=-3

drugs|drugs|-|8-21|-|1
$ Is it for you, or is it for a friend? It's generally for a friend.
$ Fountain's on the left. What ails you's on the right.
$ Sign the book, please. Any name you can spell twice.
+ bandage*8 bandage_roll*8 sticking_plaster*8 salve*5 petroleum_jelly*10 boric_acid*4 aspirin*10 cough_syrup*5 cough_drops*12 sulphur_ointment*3 liniment*4 patent_tonic*6 smelling_salts*3 quinine*4 laudanum*2 hot_water_bottle*2 thermometer*2 splint_set*2 crutch*1 whiskey*4 camera_film*6 camera*1 darkroom_outfit*1 darkroom_chemicals*4 ear_cotton*6 lipstick*6 face_powder*4 perfume*2 hair_dye*3 lighter*2 soap_bar*12 chocolates*4 cigarettes*12 cigar*8 malted_milk*20 ice_cream_cone*24 coca_cola*24 stamps*4 postcard*12 movie_magazine*6 detective_magazine*4 newspaper*20
* phone_local phone_long letter
! till=12-38 office=20-70 alarm=100 guards=0 customers=3 armed=0 hard=1 cooldown=6 severity=1.3 fame=1 bounty=15 sympathy=-3 shelf=medicine

dry|dry|-|8-18|sun|1
$ That's percale. This is what percale would like to be.
$ Looking is free, touching is free, and unfolding is where I start to suffer.
$ For the lady, or for whoever ends up wearing it?
+ dress_day*4 dress_church*2 dress_red*1 suit_ready*2 suit_salesman*1 work_clothes*4 overalls*8 farm_clothes*3 cotton_dress_old*3 overcoat*2 raincoat*3 cardigan*3 swimsuit*3 widow_veil*1 straw_hat*6 flat_cap*4 fedora*2 cloche*2 beret*3 silk_stockings*8 gloves*4 bandana*8 dress_cloth*4 baby_things*3 blanket*4 quilt*1 sewing_kit*4 hand_mirror*3 umbrella*4 satchel*2 suitcase*3 laundry_bag*4 money_belt*2
! till=14-44 office=25-80 alarm=110 guards=0 customers=3 armed=0 hard=1 cooldown=6 severity=1.2 fame=1 bounty=12 sympathy=-2

feed|feed|-|6-18|sun|1
$ Oats, seed, wire, or conversation? I'm out of oats.
$ You'll want that loaded. The boy's asleep. You'll want to load that.
$ Rain? I've stopped stocking it.
+ horse_oats*10 rope*4 shovel*3 axe*2 machete*2 liniment*6 lantern*2 gloves_work*6 work_clothes*3 overalls*6 farm_clothes*4 straw_hat*8 trap_steel*6 branding_iron*1 fishing_pole*4 hen*6 cough_drops*6
< farm,hide 1 80
! till=10-30 office=18-70 alarm=125 guards=0 customers=2 armed=1 hard=1 cooldown=6 severity=1.2 fame=1 bounty=12 sympathy=-4

garage|garage|-|7-20|-|1
$ She burning oil?
$ V8? Bring her in. No, slowly. Let me hear her come in.
$ I can fix it cheap, quick or right. You get to pick one and a half.
+ jerrycan*6 motor_oil*12 radiator_water*10 antifreeze*6 tyre_kit*6 inner_tube*6 tyre_retread*4 tyre_new*4 spark_plugs*4 fan_belt*4 battery*2 headlamp*3 windscreen*2 tyre_pump*2 car_jack*2 wrench_set*1 tow_chain*1 goggles*2 boiler_suit*1 road_map*8 car_curtains*2 seat_covers*2
< part 1 40
* fuel_gallon oil_change wash_car repair_light repair_heavy bullet_holes tyre_fit fit_part repaint store_car
! till=12-34 office=20-70 alarm=120 guards=0 customers=1 armed=0 hard=1 cooldown=5 severity=1.2 fame=1 bounty=10 sympathy=-2

grocery|grocery|-|7-19|sun|1
$ Cash and carry. You bring the one, you do the other.
$ Beans are down. Everything's down. Folks are down. What'll it be?
$ I weigh it where you can see. Not everyone does.
+ bread_loaf*12 canned_beans*20 canned_peaches*10 canned_tomatoes*14 sardines*14 potted_meat*12 crackers*8 apple*30 orange*18 pecans*6 eggs_dozen*8 milk_quart*8 buttermilk*8 cheese_wedge*6 jerky*8 bacon_slab*4 salt_pork*6 cornmeal*8 flour_sack*6 sugar_sack*6 dried_beans*10 lard_pail*4 molasses*4 peach_preserves*4 baking_soda*6 coffee_tin*8 candle*6 matches*20 soap_bar*12 kerosene*4 twine*4 coca_cola*18 candy_bar*18 peppermints*8 cigarettes*12 tobacco_sack*12 snuff*4 groceries*4 sandwich*8 newspaper*10
< staple .8 12
< eggs_crate,honey_sourwood,peach_crate,hen,crate_canned 1 30
! till=10-34 office=15-50 alarm=110 guards=0 customers=2 armed=0 hard=1 cooldown=5 severity=1.3 fame=1 bounty=12 sympathy=-5

general|general|-|7-20|sun|1
$ If I haven't got it, you're better off.
$ Needles to plow points. The needles are under the plow points.
+ sandwich*8 canned_beans*16 canned_peaches*8 crackers*6 sardines*8 apple*20 jerky*8 cornmeal*6 flour_sack*4 sugar_sack*4 coffee_tin*6 coca_cola*14 candy_bar*10 peppermints*6 cigarettes*10 cigar*6 matches*12 bandage*4 cough_drops*6 petroleum_jelly*4 groceries*3 flashlight*2 lantern*2 kerosene*4 candle*4 rope*3 nails*8 crowbar*1 hammer*2 shovel*2 satchel*1 bandana*6 overalls*4 dress_cloth*2 blanket*2 road_map*4 tyre_kit*2 jerrycan*2 camera_film*4 flowers*3
< farm,hide,staple 1 30
! till=12-40 office=25-90 alarm=125 guards=0 customers=2 armed=0 hard=1 cooldown=5 severity=1.3 fame=1 bounty=15 sympathy=-5

hardware|hardware|-|7-18|sun|1
$ What are you trying to do? No. What are you trying to do that I can put on the ticket?
$ Left-hand thread or right? Ha. No, really.
$ Building, mending or removing?
+ crowbar*3 hammer*4 handsaw*3 hacksaw*3 nails*12 roofing_tacks*5 rope*5 twine*6 wire_cutters*3 bolt_cutters*2 glass_cutter*2 safe_drill*1 wrench_set*2 oil_can*4 flashlight*4 lantern*4 carbide_lamp*3 kerosene*6 shovel*4 axe*3 pickaxe*3 machete*2 trap_steel*4 lineman_spurs*1 compass*2 alarm_clock*3 fishing_pole*4 fishing_rod*1 camp_stove*1 gloves_work*6 boiler_suit*2 satchel*2 knife*3 bat*2 tow_chain*2 paint_can*3 tin_cup*6 sandbag*20 lever_rifle*1 ammo_3030*4
! till=10-32 office=18-60 alarm=115 guards=0 customers=2 armed=1 hard=1 cooldown=5 severity=1.2 fame=1 bounty=12 sympathy=-2

hotel|hotel|-|always|-|1
$ One room or two? I only ask on account of the sheets.
$ Sign here. Any name will do, so long as it stays the same till checkout.
$ Fifty cents. A window's a dime more. You don't want the window.
+ cigarettes*8 matches*12 newspaper*8 postcard*8 soap_bar*6
* room_night phone_local letter rumour
! till=8-34 office=20-70 casino=60-180 alarm=100 guards=0 customers=2 armed=0 hard=1 cooldown=6 severity=1.4 fame=1 bounty=15 sympathy=-2

jeweler|jeweler|-|9-17|sun|1.1
$ Watch repair. If it only wants winding I do that free and I'm sorry for you.
$ It's a good ring. It was a better marriage, by the wear.
+ pocket_watch*2 watch_silver*1 watch_dollar*4 wristwatch*1 wedding_ring*3 signet_ring*1 brooch*1 locket*2 earrings_garnet*1 cufflinks*2 alarm_clock*3 candlesticks*1 spectacles*2 opera_glasses*1
< valuable 1 90
* appraise
! till=16-48 office=60-190 alarm=75 guards=0 customers=1 armed=1 hard=2 cooldown=9 severity=1.8 fame=2 bounty=35 sympathy=-1 cases=2 table=jewelry_small items=2-3

parts|parts|-|7-19|sun|1
$ What year? What model? What did you hit?
$ Tubes, tyres, bulbs. Husbands I can't help you with.
+ tyre_new*8 tyre_mud*4 tyre_retread*6 inner_tube*10 tyre_kit*8 tyre_pump*3 snow_chains*3 battery*4 spark_plugs*8 fan_belt*6 distributor*2 carburettor*1 heads_aluminium*1 overload_springs*1 headlamp*4 spotlight*1 car_horn_musical*2 windscreen*3 motor_oil*12 antifreeze*8 car_jack*3 goggles*4 paint_can*4 seat_covers*3 jerrycan*3
< part 1 50
* tyre_fit fit_part
! till=10-34 office=18-55 alarm=115 guards=0 customers=1 armed=0 hard=1 cooldown=5 severity=1.2 fame=1 bounty=10 sympathy=-1

pawn|pawn|-|8-20|sun|1.05
$ Loans. Honest ones. That's Joe, on the sign. He died. I kept the word.
$ Everything in here belonged to somebody lucky, for a while.
+ pocket_watch*4 watch_silver*2 wedding_ring*5 locket*2 harmonica*3 guitar*2 ukulele*1 violin*1 saxophone_alto*1 victrola*1 radio_set*1 typewriter*1 sewing_machine*1 camera*2 camera_folding*1 field_glasses*1 telescope_brass*1 suitcase*3 violin_case*1 hip_flask*2 medal_war*3 mantel_clock*1 porcelain_dog*1 wooden_leg*1 fountain_pen*2 revolver*1 knife*2 lever_rifle*1 ammo_3030*1
< valuable,gift,tool .85 110 hot
< weapon .8 60
* pawn_loan appraise
! till=16-50 office=40-130 alarm=95 guards=0 customers=1 armed=1 hard=2 cooldown=8 severity=1.4 fame=1 bounty=15 sympathy=-2 table=pawn items=1-3

pool|pool|-|11-24|-|1
$ Table's twenty cents the hour. The advice is from him, and it's free, and don't take it.
$ Chalk's there. Exit's there. In case of either.
+ coca_cola*14 near_beer*12 beer_legal*18@1933-04-07 cigarettes*12 cigar*8 matches*12 peanuts*14 playing_cards*3 sandwich*4
* pool_table dice_corner rumour
! till=10-30 office=14-50 alarm=100 guards=0 customers=5 armed=1 hard=1 cooldown=5 severity=1 fame=1 bounty=8 sympathy=0

radio|radio|-|9-18|sun|1
$ That one gets Cuba. This one gets a man in Kansas who sells goat glands.
$ Nobody's buying. Everybody's listening. Stand where you like.
+ radio_set*4 radio_console*1 victrola*2 phonograph_record*16 sheet_music*12 guitar_strings*8 harmonica*5 ukulele*2 guitar*1 battery*1
! till=10-40 office=25-80 alarm=105 guards=0 customers=2 armed=0 hard=1 cooldown=7 severity=1.2 fame=1 bounty=12 sympathy=-1

shoes|shoes|-|8-18|sun|1
$ Size? No, sit. I'll tell you your size.
$ I can resole those. I can resole anything but the foot.
+ work_boots*6 dress_shoes*3 tennis_shoes*5 red_shoes*1 silk_stockings*6
* resole shoeshine
! till=10-34 office=20-60 alarm=110 guards=0 customers=2 armed=0 hard=1 cooldown=6 severity=1.1 fame=1 bounty=10 sympathy=-3

tailor|tailor|-|8-18|sun|1
$ Sit behind the curtain. Everyone looks the same behind the curtain.
$ That's powder, on that cuff. Face powder, I'm going to say.
+ suit*1 suit_ready*3 dress_evening*1 suit_ladies*1 overcoat*2 fedora*3 flat_cap*3 fur_collar_coat*1
* press_suit alterations mend_clothes
! till=9-32 office=18-60 alarm=110 guards=0 customers=1 armed=0 hard=1 cooldown=6 severity=1.1 fame=1 bounty=10 sympathy=-2

undertaker|undertaker|-|always|-|1
$ Take all the time you like. Everyone does, in the end.
$ Pine is nine dollars. Oak is for the living.
+ widow_veil*2 candle*10 clerical_collar*1
* burial flowers_sent store_car
! till=6-24 office=30-90 alarm=130 guards=0 customers=0 armed=0 hard=1 cooldown=9 severity=1.4 fame=2 bounty=15 sympathy=-8

store|store|-|7-21|-|1
$ What can I get you folks?
+ sandwich*6 canned_beans*8 crackers*4 jerky*6 coca_cola*18 candy_bar*10 cigarettes*10 matches*10 road_map*5 jerrycan*2 tyre_kit*2
! till=8-26 alarm=130 guards=0 customers=1 armed=0 hard=1 cooldown=5 severity=1.1 fame=1 bounty=10 sympathy=-3

office|office|-|9-17|sat,sun|1
$ Have you an appointment? Nobody has, any more. Sit anywhere.
+ business_card*2 notebook*4
* records_room phone_local
! till=4-16 office=35-140 alarm=95 guards=0 customers=1 armed=0 hard=2 cooldown=9 severity=1.3 fame=1 bounty=15 sympathy=0 table=office items=1

warehouse|warehouse|-|6-18|sun|1
$ Nobody up front. Hello? ...Nobody up front.
! office=30-120 alarm=120 guards=1 customers=0 armed=1 hard=2 cooldown=9 severity=1.4 fame=1 bounty=20 sympathy=0 table=freight items=1-3

home|home|-|always|-|1
! office=20-90 vault=120-420 alarm=170 guards=0 customers=2 armed=.3 hard=1 cooldown=21 severity=1.5 fame=1 bounty=15 sympathy=-6 table=home items=2-3
~ Poor houses (district residential in West Dallas, Joplin, Gibsland, Boise City and country homes) hold a tenth of this. Taking it costs twice the sympathy.

shed|shed|-|always|-|1
! alarm=0 guards=0 customers=0 armed=0 hard=1 cooldown=14 severity=.4 fame=0 bounty=0 sympathy=-1 table=shed items=1-2

barn|barn|-|always|-|1
! alarm=0 guards=0 customers=0 armed=.4 hard=1 cooldown=14 severity=.6 fame=0 bounty=0 sympathy=-3 table=barn items=1-2
`,'use');
