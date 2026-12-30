import {loot} from './_kit.js';
// What is in things. The first block is keyed by the `item` of a mark in buildings.json, so every mark in the world gives something. stock is not here: a shop's stock mark gives 1 to 3 of what that shop sells.
export default loot(`
clothes|1|55|cigarettes*8 matches*8 $.05-2*10 gloves*2 bandana*4 silk_stockings*3 cardigan*2 fedora*2 flat_cap*3 work_clothes*2 dress_day*2 overcoat*1 suit_ready*.7 money_belt*.3 pocket_watch*1 wedding_ring*.6 locket*.7 revolver*.6 heirloom*.6 harmonica*.6 suitcase*1|Wardrobes. Half of them have nothing in the pockets, like half the people.
flour_tin|1|30|$.25-6*22 $6-24*2 baking_soda*6 cornmeal*4 coffee_tin*4 canned_beans*6 peach_preserves*3 molasses*3 locket*.6 farm_note*.3 cough_drops*2|The kitchen bank. Rosewater, buttons and four dollars in dimes.
shelf|1|35|canned_beans*8 canned_peaches*4 crackers*4 aspirin*4 candle*4 matches*6 playing_cards*2 detective_magazine*3 romance_novel*2 poetry_book*1 whiskey*1.5 pipe_tobacco*3 sewing_kit*2 flashlight*2 alarm_clock*1 heirloom*1 porcelain_dog*.7 camera*.3 $.1-1.5*6
cellar|1-2|30|moonshine*5:1-3 peach_preserves*7:1-3 wine_jug*3 beer_wildcat*4:1-4 whiskey*2 pecans*4 lantern*3 rope*3 coal_sack*4 crate_canned*1 case_moonshine*.6 strongbox_small*.6 ammo_shell*1.5
barn|1|25|rope*6 lantern*4 shovel*4 axe*3 horse_oats*5 liniment*3 jerrycan*4 tow_chain*2 eggs_dozen*5 trap_steel*3 moonshine*2:1-4 machete*2 antlers*1 branding_iron*1 dynamite*.5:1-3 lever_rifle*.4 ammo_3030*1
freight|1-2|10|crate_canned*6 crate_tools*2 crate_shoes*2 crate_cloth*2 crate_radios*1.2 crate_tyres*1.4 crate_cigarettes*1 sugar_crate*3 crate_medicine*.8 cotton_bale*1.5 case_whiskey*.7 drum_kerosene*2 cement_sacks*1.5 copper_wire*1.5 nitro_crate*.3
boxes|1-2|12|bonds*1.4 liberty_bonds*4:1-2 stock_certificates*8 house_deed*4 safe_deposit_letters*4 gold_coins*1.6 silver_coins*2 diamond_ring*1.2 diamonds*.4 necklace*1.6 sapphire_pin*.6 brooch*2 gold_watch*2 coin_collection*1.4 stamp_album*1 locket*2 medal_war*1.4 heirloom*1 $20-180*7|Safe-deposit boxes. One key each and no telling.
cash|1|0|silver_coins*5:1-2 gold_coins*1 bonds*.8 registered_mail*2 typewriter*1|On top of the counted money, which the robbery record gives.
office|1|40|typewriter*1.5 adding_machine*1 fountain_pen*4 cigar*5:1-3 whiskey*3 cigarette_case*1 farm_note*2 stock_certificates*5 stamps*4 revolver*1.2 gold_tooth*.2 strongbox_small*1 $1-14*8
casino|1|20|playing_cards*5 marked_cards*1.5 loaded_dice*1.5 whiskey_canadian*4 scotch*2 champagne*2 cigar_box*3 gold_watch*1 stickpin*1.4 cufflinks*2 colt45*1.4 sawed_off*.6 $10-60*8
rifles|1|0|rifle*5 lever_rifle*2 shotgun*5 bar*.8 thompson*.7 tear_gas*3:1-2
ammo|1-2|0|ammo_38*5:1-2 ammo_45*4:1-2 ammo_shell*5:1-2 ammo_3006*5:1-3 ammo_3006_can*.5 ammo_3030*3:1-2
medicine|1-2|15|bandage*8:1-2 bandage_roll*8:1-3 salve*5 aspirin*6 quinine*4 laudanum*2.5 morphine_syrette*1.2 suture_kit*2 splint_set*2 thermometer*1.5 stethoscope*.8 sulphur_ointment*3 cough_syrup*4 serum*.2
whisky|2-3|0|moonshine*10:2-6 case_moonshine*3 moonshine_aged*2 mash_yeast*2 copper_tubing*1
shed|1|35|shovel*4 rope*4 jerrycan*4 motor_oil*4 tyre_kit*3 crowbar*2 nails*5 roofing_tacks*2 fishing_pole*3 lantern*3 wire_cutters*2 oil_can*3 kerosene*3 bolt_cutters*1
bank|1|10|silver_coins*6:1-2 bonds*1.6 gold_coins*1.4 liberty_bonds*2 typewriter*1 adding_machine*1 fountain_pen*1.5|Robbery tables: `+'`table`'+` in a robbery record, rolled `+'`items`'+` times over the whole job.
bank_big|1|0|silver_coins*5:1-3 bonds*4:1-2 gold_coins*3:1-2 diamonds*.8 liberty_bonds*3:1-3 registered_mail*2 adding_machine*1
bank_poor|1|40|farm_note*10:1-4 stock_certificates*5 silver_coins*1 adding_machine*1
jewelry|1|0|diamond_ring*3 necklace*3 paste_necklace*4 gold_watch*3 wristwatch*4 brooch*4 wedding_ring*4:1-3 sapphire_pin*1 cufflinks*3 earrings_garnet*3 diamonds*1 silver_teapot*.7
jewelry_small|1|5|pocket_watch*6 watch_silver*4 wedding_ring*5:1-2 locket*4 cufflinks*4 brooch*2 gold_watch*1 earrings_garnet*2 diamond_ring*.6
pawn|1|0|pocket_watch*5 watch_silver*3 wedding_ring*4 saxophone_alto*2 violin*1 guitar*2 typewriter*2 radio_set*1.5 camera_folding*1.5 field_glasses*1.5 revolver*3 cigarette_case*2 locket*3 medal_war*2 brooch*2 gold_watch*1 wooden_leg*.5 dentures*.5 championship_belt*.2
train|1|0|registered_mail*5:1-3 silver_coins*3 bonds*1.4 gold_coins*1 fur_coat*1 suitcase*3 crate_cigarettes*1.4 crate_radios*1 painting*.6
express_car|1|0|registered_mail*6:2-4 silver_coins*5:1-3 bonds*2:1-2 gold_coins*1.4 crate_medicine*1 mink_stole*.6 painting*1 rare_book*.8
hotel|1|5|fur_coat*2 suitcase*4 wristwatch*2 cigarette_case*3 perfume*3 dress_evening*2 gold_watch*1.2 diamond_ring*.8 whiskey_canadian*2 opera_glasses*2 silver_teapot*1 evening_clothes*1.4
home|1|15|silverware*4 candlesticks*2.5 radio_set*2 mantel_clock*2 pocket_watch*4 wedding_ring*4 brooch*2 necklace*1 quilt*3 sewing_machine*1 violin*.6 heirloom*3 painting*.8 victrola*1.4 porcelain_dog*2 revolver*2 cufflinks*2
mansion|1|0|silver_teapot*4 silverware*4 fur_coat*2.5 mink_stole*1.2 painting*4 necklace*3 sapphire_pin*1.4 diamond_ring*2 gold_watch*3 rare_book*3 stamp_album*2 ivory_chess*1 radio_console*1.4 scotch*4 champagne*3 cigar_box*3 evening_clothes*2 mantel_clock*2
tailor|1|0|suit*4 dress_cloth*5:1-3 fur_collar_coat*2 evening_clothes*2 dress_evening*2 overcoat*3 suit_chalk*.6
bar|1|10|whiskey*5:1-3 beer_wildcat*5:1-4 case_whiskey*.8 cigar*4:1-3 cash_register*.5 bat*3 sawed_off*.8 playing_cards*3
casino_table|1|0|stickpin*2 cufflinks*3 gold_watch*2 colt45*2 cigar_box*3 house_deed*.6 diamond_ring*.7
evidence|1|0|moonshine*5:1-6 lockpick*4 marked_cards*3 loaded_dice*3 revolver*4 dynamite*1.4:1-3 gold_tooth*1 wanted_poster*5:1-3 jake*3 case_whiskey*2 handcuffs*4 lockpick_fine*.8 thompson*.4 badge_deputy*2
armory|1|0|ammo_3006*5:2-5 ammo_45*5:2-4 ammo_3006_can*3 vest*1.6 field_glasses*3 uniform_guard*3 gas_mask*3:1-2 morphine_syrette*3:1-3 tear_gas*3:1-3 canteen*2 tent*1.4
hospital|1|10|doctor_bag*2 bandage*6:2-4 morphine_syrette*3:1-3 laudanum*3:1-2 serum*1 microscope*1 uniform_nurse*2 stethoscope*2 crate_medicine*1
church|1|60|prayer_book*5 candlesticks*2 communion_cup*1.4 candle*5|You will feel this one.
oilfield|1|10|work_boots*4 wrench_set*4 dynamite*4:1-4 barrel_gasoline*3 stock_certificates*6 tow_chain*3 overalls*3 nitro_vial*.6
mine|1|10|carbide_lamp*5:1-2 dynamite*5:2-6 blasting_cap*3 fuse_coil*3 lead_pigs*4 pickaxe*4
mill|1|15|axe*5 lumber_load*3 work_boots*3 handsaw*3 tow_chain*3
still|1|0|moonshine*10:4-10 moonshine_aged*3:1-2 copper_tubing*2 ginseng*1
scrap|1|0|spare_plates*5:1-2 distributor*3 battery*3 carburettor*2 copper_wire*3 scrap_iron*4 spotlight*2 steel_plate_seat*1
ruin|1|30|medal_war*1 coin_collection*.5 hip_flask*1 snuff*3 porcelain_dog*2 grease_paint*3 telescope_brass*.6 whiskey*1 gold_dust*.3
bathhouse|1|0|gold_watch*4 cigar_box*3 signet_ring*3 stickpin*2 scotch*3 money_belt*1 gold_tooth*1
pocket_poor|1|45|tobacco_sack*8 matches*8 $.02-.6*12 apple*4 harmonica*1 wanted_poster*1 medal_war*.5 playing_cards*1|Pockets: by who is wearing them, see balance:pockets.
pocket_mid|1|15|$.5-7*16 cigarettes*8 matches*5 aspirin*2 pocket_watch*2 fountain_pen*1 lipstick*2 wedding_ring*.5 locket*.7 movie_magazine*1 newspaper*3
pocket_rich|1|5|$6-46*16 cigar*6:1-2 gold_watch*2 cigarette_case*2.5 hip_flask*2 fountain_pen*3 stickpin*1 signet_ring*1.4 wedding_ring*1.5 opera_glasses*.6 bonds*.1
pocket_law|1|10|$.8-8*12 handcuffs*6 ammo_38*4 cigar*3 police_whistle*3 badge_deputy*.5 chewing_gum*3
pocket_crook|1|5|$4-38*14 playing_cards*4 loaded_dice*2 marked_cards*1 cigar*4 lockpick*2 ammo_45*3 hip_flask*2 stickpin*1.2 knife*2
glovebox|1|40|road_map*8 cigarettes*6 flashlight*4 gloves*3 bandage*2 whiskey*2 chewing_gum*4 lipstick*1.4 goggles*2 spark_plugs*1 revolver*1.2 $.1-3*5 umbrella*2|One in every parked car.
trunk|1|50|tyre_kit*7 car_jack*5 jerrycan*5 rope*4 suitcase*4 tow_chain*3 blanket*4 crate_canned*1 case_moonshine*.8 shotgun*.6 salesman_case*1
trash|1|70|newspaper*8 wanted_poster*3 bread_day_old*2 coca_cola*1 romance_novel*.5 $.01-.1*4|For people who look in bins. There are a good many of them this year.
grave|1|75|medal_war*2 wedding_ring*2 flowers*4 whiskey*1|Costs 12 sympathy if seen, 4 if not.
`);
