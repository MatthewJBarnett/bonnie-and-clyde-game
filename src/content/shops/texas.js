import {shops} from './_kit.js';
export default shops(`
grapevine_store|general|abner_hobbs|6-21|-|1
$ Come in and sit down. Don't mind Judith. She's my hen, and she likes to sit on the till.
+ sandwich*8 canned_beans*14 canned_peaches*8 crackers*8 sardines*8 apple*20 pecans*8 jerky*8 cheese_wedge*4 eggs_dozen*6 coca_cola*18 root_beer*12 candy_bar*12 peppermints*6 cigarettes*10 tobacco_sack*8 matches*12 bandage*4 liniment*3 groceries*3 flowers*6 flashlight*2 lantern*2 rope*4 nails*10 shovel*2 crowbar*1 trap_steel*3 fishing_pole*4 bait_worms*8 satchel*1 bandana*6 overalls*4 straw_hat*4 dress_cloth*2 road_map*5 tyre_kit*2 jerrycan*3 ammo_shell*4 ammo_3030*3 ammo_38*3 camera_film*3
< farm,hide,pecans,fish 1 40
* rumour letter fuel_gallon=.15
! till=10-28 alarm=130 guards=0 customers=2 armed=.5 hard=1 cooldown=7 severity=1.3 fame=1 bounty=15 sympathy=-6 tips=mae_caldwell_secret
? red_stitch|260-420 silver_coins*2|any|search=flour_sack|abner_hobbs_secret|The cotton gin's money for the season, in silver. It is in the flour sack with the red stitch, on the bottom shelf.
~ Mae Caldwell's secret (mae_caldwell_secret) points at the same sack.

grapevine_road|roadside|-|always|-|1
~ Nothing is sold here. After Easter 1934 there are flowers.

grapevine_bank|bank|-|9-15|sun|1
$ Good morning. This is only a small bank, but we can help you with most things.
! till=110-210 vault=280-520 boxes=2 loads=4 load_s=7 alarm=110 guards=1 customers=3 armed=1 hard=2 cooldown=21 severity=2.8 fame=6 bounty=120 sympathy=2 table=bank items=1-2 tips=leland_frye_secret
? lunch_pail|700-1100|mon 10-12|holdup=leland_frye route=kilgore_bank|leland_frye_secret|On Mondays Mr. Frye drives here from Kilgore with cash for the bank. He carries it in a lunch pail.
~ First job in the game. An old safe, one road out, and the nearest police are in Dallas.

eastham_farm|prison|cole_sutter|always|-|1
$ This is the Eastham prison farm. If you are here to see a prisoner, come back on visiting Sunday.
! alarm=15 guards=9 customers=0 armed=1 hard=4 cooldown=60 severity=4.6 fame=20 bounty=500 sympathy=8 table=armory items=1-3 arms=shotgun,lever_rifle,lever_rifle
? gin_currency|1300-1900|fri,sat,sun|crack=3 last_week=1|cole_sutter_secret_2|The cotton gin pays the warden for the prisoners' work. On the last weekend of the month the money is in the armory, with the rifles.

eastham_culvert|roadside|-|always|-|1
~ Nothing is sold here. What is left under the wood pile is left on purpose.

huntsville_diner|cafe|birdie_malone|5-22|-|1
$ Sit anywhere you like, hon. Not by the window, the roof leaks there.
+ coffee*60 blue_plate*24 eggs_and_ham*24 catfish_plate*16 lunch_15c*20 hamburger*16 pie*16 whole_pie*3 sandwich*14 buttermilk*8 coca_cola*18 cigarettes*8 fried_chicken_box*6
* rumour phone_local cot_night
! till=9-24 alarm=140 guards=0 customers=4 armed=0 hard=1 cooldown=7 severity=1.3 fame=1 bounty=10 sympathy=-9
~ A man just out of Eastham eats his first plate free. So does anyone he brings.

cotton_gin|mill|royce_caldwell|7-18|sun|1
$ We're closed. We've hardly had any business since 1929.
< cotton_bale 1 240
* grind
! office=30-90 alarm=150 guards=0 customers=2 armed=.5 hard=2 cooldown=14 severity=1.4 fame=2 bounty=15 sympathy=-3 table=office items=1

sharecropper_row|house|isaiah_booker|always|-|1
$ If anybody asks, this is a Bible class. In fact it is a sharecroppers' union. Come in and sit down.
+ eggs_dozen*2=.15 cornmeal*3 whole_pie*1=.40
* sleep_free plate
~ Six cabins. There is nothing to rob here but the people, and that has been done.

kilgore_field|oilfield|jack_rusk|always|-|1.5
$ Friend, would you like to buy a share in an oil well? You can have one for ten dollars!
+ jerrycan*10=.60 barrel_gasoline*3 work_boots*3 gloves_work*8 coffee*30 lunch_15c*20=.25 stock_certificates*20=.10 dynamite*2=2.60
! alarm=130 guards=1 customers=6 armed=1 hard=1 cooldown=14 severity=1.4 fame=2 bounty=20 sympathy=-2 table=oilfield items=1-2
~ Rusk's strongbox holds letters, not money. Opening it should cost the player a minute and give them something to think about.

kilgore_saloon|speakeasy|dixie_rowe|14-4|-|1.5
$ It's ten cents a dance, honey. The house keeps five and I keep five.
+ whiskey*14 gin_bathtub*14 beer_wildcat*24 beer_legal*48@1933-09-15 coca_cola*18 steak_dinner*10 barbecue_plate*16 chili_bowl*20 cigarettes*18 cigar*12 matches*14 playing_cards*4 kewpie*6
< moonshine,moonshine_aged,case_moonshine 1.5 200
< whiskey,gin_bathtub,case_whiskey,keg_beer,barrel_rum 1.1 260
* dance_ticket rumour dice_corner cards_table phone_long room_night=1.50
! till=60-160 office=60-150 casino=260-620 loads=2 load_s=8 alarm=120 mob=1 guards=3 customers=14 armed=1 hard=2 cooldown=14 severity=1.3 fame=4 bounty=20 sympathy=0 table=casino items=1-2
? bass_drum|480-860|thu,fri,sat 2-5|cut=1|dixie_rowe_secret|The owner hides the saloon's money in the band's bass drum.
~ Boomtown prices: everything is half as much again, a bed is a dollar and a half, and a bath is a rumour.

kilgore_bank|bank|leland_frye|9-15|sun|1
$ Good morning. Would you like to open an account?
! till=180-340 office=60-150 vault=900-1700 boxes=2 loads=10 load_s=8 alarm=75 guards=2 customers=5 armed=1 hard=3 cooldown=28 severity=3.2 fame=10 bounty=250 sympathy=0 table=bank items=1-3 payday=thu payday_vault=12800-14400 payday_loads=10 payday_guards=4 tips=jack_rusk_secret
~ Thursday by noon: four rigs' wages, fourteen thousand dollars, Leland, and a latch. Ten loads. One person has time for three.
~ Robbing the payday costs 6 sympathy unless at least a quarter is given back (cause:rig_wages): it was the men's.

love_field|airfield|wade_corley|7-20|-|1
$ Good afternoon! Could I see your papers, please? And do you have a road map? I'm lost.
+ coffee*20 sandwich*8 coca_cola*12 goggles*4 leather_jacket*2 compass*2 road_map*4 newspaper*8
* plane_hop plane_out=45 parachute_leaflets phone_local
! alarm=90 guards=1 customers=3 armed=1 hard=1 cooldown=14 severity=1.6 fame=3 bounty=30 sympathy=0 table=shed items=1-2

white_rock|lake|ned_ferris|6-20|-|1
$ A boat's fifteen cents an hour. Do you want one?
+ fishing_pole*6 fishing_rod*2 fishing_flies*6 bait_worms*20 sandwich*6 lemonade*12 coca_cola*18 snow_cone*20 swimsuit*3 straw_hat*4
< fish,ice_block 1 20
* boat_hour
! till=3-11 alarm=160 guards=0 customers=3 armed=0 hard=1 cooldown=9 severity=1 fame=1 bounty=8 sympathy=-5
? teller_fishing_box|900-1400|any|pick=2 locker=3|roy_teller_secret_2|Captain Teller's bribe money. It is in a fishing box in his boat locker. He cannot tell anybody if it is stolen.

cement_works|mill|mick_dolan|6-18|sun|1
$ Speak up! I've worked beside a kiln since 1903, and I'm half deaf!
+ cement_sacks*4
! office=120-300 loads=2 load_s=8 alarm=100 guards=2 customers=2 armed=1 hard=2 cooldown=14 severity=1.7 fame=3 bounty=35 sympathy=1 table=office items=1 payday=sat payday_office=600-950

juke_joint|speakeasy|pearl_washington|18-5|-|.9
$ Come in. Leave your gun with me at the bar, and you'll get it back when you go.
+ catfish_plate*30 fried_chicken_box*10 gumbo*12 pie*14 beer_wildcat*20 beer_legal*24@1933-09-15 whiskey*8 moonshine*8=1.50 coca_cola*18 cigarettes*12
< moonshine,moonshine_aged,case_moonshine 1.15 70
< fish,hen,hog 1.1 20
* rumour dance_night=.15 cot_night dice_corner
! till=14-38 alarm=0 guards=1 customers=14 armed=.6 hard=1 cooldown=14 severity=1 fame=2 bounty=0 sympathy=-10
~ The lard can marked LILY is not loot. Offer the prompt once, name the can, and make the player choose it.

ghost_town|ruin|augusta_bell|always|-|1
$ I am Captain Augusta Bell, the lion tamer. Please walk slowly, because the lion is loose.
+ grease_paint*2 postcard*6=.05 umbrella*1
* room_night=0
! till=0-3 alarm=0 guards=0 customers=0 armed=0 hard=1 cooldown=30 severity=.3 fame=0 bounty=0 sympathy=-4 table=ruin items=1-2
~ Every price in the Calico Store is still painted on the shelves, in 1881 money. It has no stock.

cattle_ranch|ranch|hank_dillard|6-20|-|1
$ Shut that gate behind you. I can't afford to lose another cow.
+ steer*4 horse_oats*4 venison*1 milk_can*2 hide_cow*3 branding_iron*1
< steer 1 60
< hide 1 40
! alarm=170 guards=1 customers=1 armed=1 hard=1 cooldown=14 severity=1.6 fame=2 bounty=25 sympathy=-6 table=home items=1-2
? cattle_money|540-820|fri 19-24|holdup=hank_dillard|hank_dillard_secret|The money for the cattle is in the house on Friday nights. Hank sits up with it, with a shotgun and three friends.

revival_tent|camp|vesper_tull|10-23|-|1
$ WHAT did you say? You have to speak LOUDER, dear. I am DEAF.
+ lemonade*20 peanuts*14 prayer_book*6 flowers*4 whole_pie*3
* plate confession
! till=9-19 alarm=0 guards=0 customers=20 armed=.2 hard=1 cooldown=30 severity=1.3 fame=3 bounty=10 sympathy=-16
~ Fourteen dollars and a button.

stringtown_dance|dancehall|zeke_malloy|17-24|sun,mon,tue,wed,thu|1
$ Good evening! The dance is on Saturday. Do you two dance?
+ lemonade*24 watermelon*4 whole_pie*4 hamburger*14 barbecue_plate*16 beer_wildcat*8 beer_legal*24@1933-09-15 moonshine*4=1.20 cigarettes*6
* dance_night
! till=9-26 alarm=140 guards=0 customers=20 armed=.4 hard=1 cooldown=14 severity=1.3 fame=2 bounty=10 sympathy=-8

stringtown_jail|police|orval_stubbs|always|-|1
$ This is the county jail. Are you here to visit somebody?
* bail=20 fine_paid=9
! alarm=60 guards=1 customers=0 armed=1 hard=2 cooldown=28 severity=3 fame=6 bounty=120 sympathy=0 table=evidence items=1-2 arms=shotgun,revolver
`);
