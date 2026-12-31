import {shops} from './_kit.js';
export default shops(`
gibsland_cafe|cafe|rosa_canfield|5-21|-|1
$ Sit down. The coffee's hot. Where are you folks from?
+ coffee*60 bologna_bacon*10 sandwich*14 blue_plate*18 catfish_plate*14 gumbo*14 eggs_and_ham*20 pie*14 whole_pie*3 buttermilk*8 coca_cola*18 cigarettes*8 candy_bar*8
< fish,hen,eggs_dozen,pecans 1 12
* rumour phone_local
! till=7-19 alarm=150 guards=0 customers=5 armed=.5 hard=1 cooldown=7 severity=1.3 fame=1 bounty=10 sympathy=-10
~ Everyone in Gibsland passes this counter by one o'clock. So does everything anyone did.

gibsland_bank|bank|auguste_lemoine|9-15|sun|1
$ Good day. I am sorry, but the bank is not lending any money at present.
! till=150-290 office=40-110 vault=460-820 boxes=2 loads=5 load_s=8 alarm=190 guards=0 customers=3 armed=.8 hard=2 cooldown=28 severity=2.9 fame=7 bounty=150 sympathy=-2 table=bank items=1-2 posse=1 payday=sat payday_vault=1050-1500 tips=auguste_lemoine_secret_2
~ No police for miles, so the alarm is slow. The town is not: within 40 seconds of the first shout there are shotguns in three doorways (posse=1).
? thunder_drawers|150-290|storm|quiet=1|auguste_lemoine_secret_2|Mr. Lemoine is afraid of thunder. During a storm he hides in the vault and leaves the money drawers open.

gibsland_store|feed|lucille_broussard|7-19|sun|1
$ I don't know your faces. Where have you come from?
+ canned_beans*14 crackers*6 dried_beans*8 sugar_sack*6 candy_bar*10=.05 coffee_tin*6 flour_sack*4 horse_oats*8 hen*4 rope*4 shovel*2 machete*3 trap_steel*8 lantern*2 kerosene*4 fishing_pole*6 bait_worms*10 cough_syrup*3 quinine*4 bandage*3 liniment*3 cigarettes*8 snuff*4 chocolates*2 dress_cloth*3 overalls*6 dress_day*2 work_boots*2 straw_hat*4 matches*12 stamps*10 postcard*6 groceries*3 flowers*3 ammo_shell*6 ammo_3030*4 jerrycan*2 tyre_kit*1
< farm,hide,pecans,eggs_dozen 1 50
* letter telegram rumour
! till=11-23 office=20-60 alarm=170 guards=0 customers=2 armed=.5 hard=1 cooldown=7 severity=1.3 fame=1 bounty=12 sympathy=-6
~ Letters posted here are read here. A letter carrying a plan is a false trail or a mistake, depending on who wrote it.

gibsland_church|church|sister_odessa|always|-|1
$ I'm Sister Odessa, and this is Mount Zion. Are you here to pray, or do you need help?
* plate confession sleep_free burial=14
! office=3-9 alarm=0 guards=0 customers=2 armed=0 hard=1 cooldown=60 severity=1.3 fame=1 bounty=5 sympathy=-22 table=church items=0-1

cole_house|safehouse|john_cole|always|-|1
$ Nobody comes down this road unless they're lost. Are you lost?

methvin_farm|house|ivy_methvin|always|-|1
$ Have you seen my boy Henry? Is he getting enough to eat?
+ eggs_dozen*2 moonshine*2=1.20
* sleep_free

ambush_site|roadside|-|always|-|1
~ Nothing is sold here.

shreveport_docks|warehouse|remy_thibodeaux|always|-|1
$ You want to cross the water? I got a boat, and nobody can follow your tracks on the bayou.
+ barrel_rum*1 whiskey_canadian*4=5 case_canadian*1 crawfish_sack*4 catfish*10 rope*4 crate_cigarettes*1 machete*2
< hide 1.15 90
< crate_radios,crate_shoes,crate_cloth,crate_tyres,crate_tools,crate_cigarettes,copper_wire,lead_pigs,cotton_bale,barrel_gasoline,drum_kerosene,lumber_load,sugar_crate,wheat_bushel,scrap_iron,cement_sacks,peach_crate 1.05 320 hot
< moonshine,moonshine_aged,case_moonshine 1.1 90
* ferry rumour
! office=60-160 loads=2 load_s=8 alarm=150 guards=2 customers=2 armed=1 hard=2 cooldown=14 severity=1.6 fame=3 bounty=25 sympathy=1 table=freight items=1-3
? rum_money|760-1240|sat 20-24|sneak=1|remy_thibodeaux_secret|On Saturday nights the rum money waits on the docks for the boat. Only one man guards it, and he drinks.

shreveport_fence|fence|-|10-24|-|1
$ Put it under the lamp, please, so that I can look at it.
$ I buy jewelry, and I don't ask where it comes from.
+ lockpick_fine*1 stethoscope*1 bank_sack*2 vest_light*1 uniform*1 uniform_bellhop*1 morphine_syrette*4 draft_blank*1 headphones_wire*1 safe_drill*1 cutting_torch*1 nitro_vial*2 blasting_cap*2 detonator*1 tear_gas*3 thompson*1 sawed_off*1 ammo_45*8 police_whistle*2 plates_official*1 money_belt*2 marked_cards*1 vest*1
< diamonds,diamond_ring,sapphire_pin,necklace,gold_watch,wristwatch,gold_dust,gold_coins 1.18 900 hot
< valuable .95 260 hot
< weapon,ammo,mod,explosive .95 260 hot
< paper .8 20 hot
< gift,tool,medical,crate_medicine .8 140 hot
* appraise rumour
! till=40-110 office=260-620 loads=2 load_s=8 alarm=0 mob=1 guards=2 customers=0 armed=1 hard=4 cooldown=28 severity=.8 fame=3 bounty=0 sympathy=2 table=pawn items=2-4
~ Pays more for stones than Deep Ellum, and is a day's drive from it. That is what the difference is for.

bayou_camp|camp|remy_thibodeaux|always|-|1
$ You want to cross the water? I got a boat, and nobody can follow your tracks on the bayou.
+ pelt_muskrat*6 pelt_raccoon*3 hide_alligator*1 crawfish_sack*2 trap_steel*3 moonshine*4=1.10 boudin*6 machete*1
< hide,fish 1 40
* sleep_free ferry

lumber_mill|mill|axel_larsen|6-18|sun|1
$ Yes? What do you want?
+ lumber_load*6 axe*2 handsaw*2 work_boots*2=4.00 gloves_work*4 canned_beans*10=.12 coffee_tin*2=.44 tobacco_sack*6=.09
! alarm=180 guards=1 customers=4 armed=.5 hard=1 cooldown=14 severity=1.4 fame=2 bounty=20 sympathy=-5 table=mill items=1 payday=sat payday_office=480-720
~ The boots and beans are the company commissary's and cost half as much again. That is what a commissary is. In dollars it takes them; from the men it takes scrip, and then the men.

plantation_house|house|-|always|-|1
$ The family isn't at home. Visitors aren't allowed in the house.
! till=6-20 vault=620-1200 boxes=3 loads=2 load_s=8 alarm=140 guards=1 customers=1 armed=1 hard=3 cooldown=42 severity=2.1 fame=5 bounty=90 sympathy=3 table=mansion items=3-5
`);
