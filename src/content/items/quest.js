import {quests} from './_kit.js';
// Things that exist for one mission. They are never bought, sold or lost, weigh next to nothing on the balance, and leave the pocket when the mission ends.
// Many missions put an everyday item id under a special label: the last column but one says which pickup is really this, so the hand holds the right thing and the pocket does not gain a typewriter.
export default quests(`
soap_gun|Soap pistol|gun|.2|sm_bounty_dead_only/soap_gun|A pistol cut from soap and painted black. Somebody gives these to innocent boys, so that they look like robbers and get shot.
blank_warrant|Blank death warrant|paper|.02|sm_bounty_dead_only/blank_warrant|A death warrant, signed and sealed, with no name on it. The name could be filled in later.
receipt_book|Gentry's receipt book|book|.2|sm_bounty_receipts/receipt_book|Ambrose Gentry sold people for reward money and wrote every sale down in this book.
punish_book|Punishment ledger|book|1.4|sm_bounty_the_count/punish_book|The prison's own list of every beating at Eastham.
posse_list|List of the posse|paper|.02|sm_bounty_dollar_posse/posse_list|The address of every man in the posse, and the hours when he is away from home. Somebody wants to rob their houses.
bill_of_sale|Bill of sale, one Browning|paper|.02|sm_bounty_bayou_keeps/bill_of_sale|Earl Tolbert sold a stolen Browning machine gun and signed for it. This proves it.
clue_glass|Dusted wine glasses|cup|.9|sm_bounty_last_supper/clue_glass|Six wine glasses with powder on them. Somebody at the house is collecting the guests' fingerprints.
clue_case|Marchetti's cigarette case|trinket|.15|sm_bounty_last_supper/clue_case|There is a photograph of his three daughters in it, and a bus ticket home.
clue_book|Guest book|book|.6|sm_bounty_last_supper/clue_book|Dr. Quarles has signed it very badly, with his left hand.
adler_silver|Sol Adler's table silver|case|3|sm_bounty_last_supper/adler_silver|Silver knives, forks and spoons that belong to Sol Adler. One fork is missing.
yoder_money|The Yoders' $360|envelope|.4|sm_driving_02/money|The money that the Yoders have saved from their store.
flare_pot|Oil pot|can|1.5|sm_driving_03/pot_a,sm_driving_03/pot_b,sm_driving_03/pot_c|An iron pot of burning oil. A row of them shows a pilot where to land at night.
saxophone|Deacon Shaw's second-best horn|instrument|2.6|sm_driving_06/horn,st_33_sailes_road/sax|Deacon Shaw's saxophone, in its case.
commissary_book|Commissary book|book|1.1|sm_driving_07/book|The company store's list of what the workers owe. The prices are far too high, so nobody can ever pay.
well_report|Well report, not filled in|paper|.02|sm_dustbowl_witch/report|Mr. Prather signs his reports before he has looked at the wells.
serum_crate|Serum on ice|crate|9|sm_dustbowl_serum/serum|Medicine for the sick children in the camp. The ice is melting, so hurry.
drag_chain|Drag chain|coil|6|sm_dustbowl_serum/chain|Hang it from the car in a dust storm. It takes the electricity into the ground.
crane_ledger|Crane's true ledger|book|1.3|sm_dustbowl_pike/ledger|The banker's secret book. It shows which farmers have paid their debts, although he says that they have not.
treasury_letterhead|Treasury letterhead|paper|.05|sm_dustbowl_crane/letterhead|Real letter paper from the Treasury. With it you can pretend to be a bank examiner.
examiner_coat|Bank examiner's coat|cloth|2|sm_dustbowl_crane/coat|A good wool coat. In it you look like a man from the government.
tank_water|Bottle of tank water|bottle|.6|sm_dustbowl_green/sample|Water from the tank where the cattle died. There is green powder in it.
sack_scrap|Scrap of paper sack|paper|.01|sm_dustbowl_green/scrap|There are three letters of a name on it, and part of a poison sign.
railroad_payroll|Railroad payroll|sack|6|sm_dustbowl_forty/payroll|Six hundred dollars. Everybody thought that Everett Lyle had stolen it, but it is all here.
watch_four_ten|Watch, stopped at 4:10|trinket|.12|sm_dustbowl_forty/watch|Everett Lyle's watch. It stopped when the dust storm buried him.
blackmail_letter|Letter with no stamp|envelope|.02|sm_dustbowl_sins/letter|It says: "I know about the coal." Somebody wants money to keep quiet.
book_of_sins|Book of sins|book|.8|sm_dustbowl_sins/sin_book|Miss Tull has written down everybody's secrets for nineteen years, and how much they paid her.
sin_money|The letter money|tin|1.2|sm_dustbowl_sins/sin_money|Two hundred and forty dollars that people paid to keep their secrets.
old_hat|Scarecrow's hat and coat|cloth|1.6|sm_dustbowl_scarecrow/hats|Put them on and stand still, and people will think that you are a scarecrow.
vail_camera|Vail's press camera|case|2.8|sm_gang_blanche_testimony/camera|A newspaper photographer's camera. Vail wants a picture of Blanche in tears.
henry_statement|Henry's statement, sealed|envelope|.02|sm_gang_henry_dove/statement|Henry has written down what he did. He asks you not to read it.
election_certificate|Certificate of election, 1930|paper|.03|sm_law_costs/certificate|It proves that Ezekiel Strait won the election, and that another man took his place as judge.
teller_mug|Captain Teller's shaving mug|cup|.4|sm_law_prints/mug|His name is on it, and so is a clear fingerprint.
teller_cigar_case|Captain Teller's cigar case|trinket|.2|sm_law_prints/case|A leather case with two of his fingerprints on it.
teller_champagne|Captain Teller's champagne bottle|bottle|.9|sm_law_prints/bottle|An empty bottle with his fingerprints on the neck.
ink_card|Fingerprint card|paper|.02|sm_law_prints/ink_card|Clyde's real fingerprints and his signature.
farm_bill_of_sale|Bill of sale, one farm|paper|.02|sm_law_penny/bill|The neighbors bought back a farm at the bank's sale for eleven cents, because nobody else dared to bid.
policemans_cap|Policeman's cap, tagged|hat|.3|sm_law_dime/hat|It belonged to a dead policeman. Somebody is selling it for ten dollars.
bonnie_poem_pages|Two pages in Bonnie's hand|paper|.02|sm_law_dime/poem|Somebody stole these pages of a poem and charges a dime to look at them.
joplin_negatives|Roll of negatives|roll|.05|sm_law_dime/negatives|The film from Joplin. One picture shows Bonnie with the cigar.
coffee_can_dimes|Nineteen coffee cans of dimes|can|21|sm_law_stories/dimes|Mr. Peck told a false story for nineteen years, at ten cents a time. This is all the money.
lunch_pail_900|Lunch pail|can|1.5|sm_law_badge/pail|There is nine hundred dollars in it.
calling_card_hat|Hat with a card in the band|hat|.2|sm_moonshine_corn/calling_card|The card in this hat says who sent the men.
jake_bottles|Bottle of bad ginger|bottle|.1|sm_moonshine_jake/jk0,sm_moonshine_jake/jk1,sm_moonshine_jake/jk2,sm_moonshine_jake/jk3,sm_moonshine_jake/jk4|Poisoned alcohol. People who drink it can lose the use of their legs.
still_coil|Copper coil|coil|4|sm_moonshine_sugar/coil|Part of a whiskey still that was hidden in the church.
still_cap|Still cap|can|5|sm_moonshine_sugar/cap|The copper top of the whiskey still.
still_kettle|Kettle in a choir robe|drum|11|sm_moonshine_sugar/kettle|The biggest part of the whiskey still. Somebody has hidden it under a choir robe.
pike_account_book|Stang's account book|book|.7|sm_moonshine_dry/crane_book|It shows how much whiskey Stang has hidden in the church organ.
strike_sandwiches|Sixty liver-sausage sandwiches|basket|8|sm_moonshine_strike/basket|Ruby Lamar made them for the miners on strike.
lit_fuse|Fuse|coil|.2|sm_moonshine_strike/fz0,sm_moonshine_strike/fz1,sm_moonshine_strike/fz2,sm_moonshine_strike/fz3|Pull it out before it reaches the dynamite.
debt_book|The debt book|book|.9|sm_moonshine_lastcall/ledger|The names of four hundred people who owe money to the gangster Drummond.
crowdus_deed|Deed to 14 Crowdus Street|paper|.03|sm_moonshine_table/deed|It says who owns the barbershop. Moses Tate's nephew lost it in a card game.
relief_tally|Relief tally book|book|.4|sm_people_breadline/tally|It shows how much relief flour was stolen and sold.
heavy_coffee_can|Heavy coffee can|can|3|sm_people_house/can|Somebody's savings, hidden under the bedroom floor.
xray_cards_a|X-ray cards, A to K|box|2|sm_people_dust_card/cards_a|They show which miners are ill. The company never told them.
xray_cards_b|X-ray cards, L to Z|box|2|sm_people_dust_card/cards_b|They show which miners are ill. The company said that these cards did not exist.
mouth_harp|Mouth harp, left on the board|trinket|.08|sm_people_visiting/harp|It belonged to Carl. Somebody has laid it on his grave.
credit_book|Nell Ortega's credit book|book|.6|sm_people_masks/book|It shows what Nell's customers owe her.
bedsheet|Bedsheet|cloth|.8|sm_robbery_manna/sheet_0,sm_robbery_manna/sheet_1|A white sheet. You can make a sign with it that a pilot can see.
fallen_payroll|Payroll sack|sack|5|sm_robbery_manna/sack|Money that was thrown out of an airplane.
miners_wages|Sack of the miners' wages|sack|7|sm_robbery_payday/cash_0,sm_robbery_payday/cash_1,sm_robbery_payday/cash_2|The miners' pay for a week, in real dollars.
teague_pearls|Pearls with a dove clasp|trinket|.06|sm_robbery_express/pearls|Miriam Adler's real pearls. There are two small birds on the clasp.
crane_strongbox|Stang's strongbox|case|9|sm_robbery_house/gold|A steel box full of gold coins.
tullys_crowbar|Tully's crowbar|long_tool|2.2|sm_robbery_inventory/bar_tool|Tully's best crowbar, with his initials on it. He wants it back.
communion_silver|Mount Zion communion silver|case|4|sm_robbery_ledger/silver|The church's silver cups. The families brought them here from Alabama.
cafe_coffee_pot|Coffee pot|can|1.5|st_01_hot_chocolate/pot|A full pot of hot coffee, for table four.
milk_crate|Milk crate|crate|8|st_01_hot_chocolate/milk|Twelve quarts of milk, for the hot chocolate.
sugar_and_cocoa|Sugar and cocoa|parcel|1.2|st_01_hot_chocolate/sugar|For the hot chocolate.
sock_drawer_pistol|Pistol from a sock drawer|gun|.9|st_02_borrowed_pistol/pistol|A .38 revolver from a drawer in Waco. Clyde needs it to get out of jail.
little_suitcase|Small brown suitcase|case|2.5|st_06_stringtown/case|Everything that Bonnie owns fits in it.
bonnies_notebook|Notebook and pencils|book|.2|st_06_stringtown/pad|Bonnie writes her poems in it.
birthday_typewriter|Portable typewriter|machine|8.2|st_08_birthday/gift_t|A birthday present for Bonnie, for writing her poems.
birthday_shoes|Red shoes, size three|shoes|.6|st_08_birthday/gift_s|A birthday present for Bonnie. They are her size.
cotton_sack|Full cotton sack|sack|30|st_09_cotton_rows/sack,st_09_cotton_rows/sack2,st_09_cotton_rows/sack3|Sixty pounds of cotton that you have picked. The scale shows less.
tin_of_water|Tin of water|cup|.6|st_09_cotton_rows/water|You can drink it yourself, or give it to the next man in the row.
soda_bottle_note|Empty soda bottle|bottle|.4|st_10_red_beans/bottle|There is a note in it. Clyde and Bonnie throw it from the car, so that their families know where to meet them.
pot_red_beans|Pot of red beans|drum|4|st_10_red_beans/beans|When Cumie says on the telephone that she is cooking red beans, it means that Clyde is coming.
christmas_peppermints|Tin of peppermints|tin|.2|st_11_christmas_boy/stocking|A Christmas present for the Barrow children.
parcel_for_nell|Parcel for Nell|parcel|1|st_11_christmas_boy/parcel|A Christmas present for Nell Ortega. It can break, so be careful.
peaches_1911|Jar of peaches, 1911|jar|.8|st_13_full_pardon/c1|These peaches are older than Blanche.
pardon_crackers|Tin of crackers|tin|.4|st_13_full_pardon/c2|For Buck's party.
sarsaparilla|Bottle of sarsaparilla|bottle|.6|st_13_full_pardon/c3|A sweet drink for Blanche, who does not drink beer.
shirts_to_wash|Shirts|cloth|1.5|st_14_house_rules/w1,st_14_house_rules/w2|Too many shirts for one married couple. Take them in before Mrs. Pruitt counts them.
shirt_with_hole|Shirt with a hole in it|cloth|.3|st_14_house_rules/w3|There are bullet holes in it. Mrs. Pruitt must not see them.
legal_beer_case|Case of legal beer|crate|14|st_14_house_rules/case1|Beer is legal again, so for once this is allowed.
finch_keys|Ring of keys|trinket|.2|st_15_the_cigar/keys|One of these keys opens the back door of the jeweler's.
bucks_cigar|W.D.'s cigar|trinket|.02|st_15_the_cigar/cigar|Bonnie holds it in her mouth for a photograph, as a joke.
photo_shotgun|Shotgun, unloaded|long_gun|3.4|st_15_the_cigar/prop_gun|There are no shells in it. Bonnie points it at Clyde for a photograph.
evening_paper_joplin|The evening paper|paper|.2|st_17_developed/paper|Bonnie's photograph is on page one.
envelope_negatives|Envelope of negatives|envelope|.05|st_17_developed/negs|The film of the photographs that the newspaper printed. Without it nobody can print them again.
soda_for_burn|Baking soda|box|.5|st_19_wellington/soda|Baking soda, to put on Bonnie's burned leg.
clean_sheets|Clean sheets|cloth|1.5|st_19_wellington/cloth|Mrs. Pritchard gives them to you, to make bandages.
armory_pistols|Crate of forty-six pistols|crate|52|st_21_enid_armory/colts|Forty-six army pistols, stolen from the armory at Enid.
armory_ammunition|Crate of ammunition|crate|28|st_21_enid_armory/ammo1,st_21_enid_armory/ammo2|A heavy box of army bullets.
armory_glasses|Field glasses|case|.9|st_21_enid_armory/glasses|Army field glasses, stolen from the armory.
armory_greed_crate|One more crate|crate|24|st_21_enid_armory/g1|Nobody knows what is in it. The car is already heavy.
armory_vests|Steel vests|cloth|16|st_21_enid_armory/g2|Two vests that stop bullets. They are too big for Bonnie.
chicken_dinners|Five chicken dinners, wrapped|basket|4|st_23_dexfield_park/supper|Five hot dinners from the restaurant. The plates have to go back tomorrow.
spring_bucket|Bucket at the spring|can|6|st_23_dexfield_park/water|Cold water for Buck, who has a fever.
cumies_cake|Birthday cake|box|1.6|st_24_cumies_birthday/cake|A cake for the birthday of Clyde's mother.
dog_liver|Pound of liver|parcel|.45|st_25_inner_tube/meat|Give it to the prison dogs, so that they do not bark.
bicycle_tube|Bicycle inner tube|coil|1|st_25_inner_tube/tube|There are two pistols inside. Hide it where the prisoners will find it.
hamers_index_card|Index card|paper|.01|st_28_the_quiet_man/notecard|Frank Hamer has written down what you eat, what you smoke, and which people you visit.
hamers_map|Map with a circle drawn on it|paper|.05|st_28_the_quiet_man/file|Hamer has drawn a line between all the places that you visit. It makes a circle, so he can guess where you will go next.
easter_rabbit|Rabbit in a hatbox|box|2.2|st_29_easter/rabbit|A live white rabbit called Sonny Boy. It is a present for Bonnie's mother.
bluebonnets|Bluebonnets|bunch|.1|st_29_easter/b1,st_29_easter/b2,st_29_easter/b3|Blue flowers that you picked by the road.
mud_cable|Coil of cable|coil|8|st_30_mud/p1|Steel cable for pulling the Ford out of the mud.
pit_prop|Pit prop|long_tool|12|st_30_mud/p2|A strong piece of wood from the mine. Put it under the wheels of the Ford.
black_lake_broom|Broom|long_tool|.9|st_32_black_lake/broom|For sweeping the floor of the house by the lake.
black_lake_hammer|Hammer and nails|tool|1.1|st_32_black_lake/shutter|For repairing a window shutter.
sailes_sheet_music|Sheet music|paper|.05|st_33_sailes_road/sheets|Bonnie was learning one of these songs.
hamers_quarter|A quarter on a fence post|coin|.01|enc_hamer_change/coin|Frank Hamer owed you this for a cup of coffee. He has found out which road you use.
jail_keys|Atoka County's keys|trinket|.4|enc_locked_in/keys|The keys to the cells. The jailer has locked himself in and cannot reach them.
sailes_magazine|Movie magazine|paper|.2|st_33_sailes_road/magazine|Bonnie has read as far as page thirty.
switch_lens|Painted switch lamp lens|cup|.3|sm_mystery_limited/lens|Glass from a railroad signal. Somebody painted the green light red to stop the train.
gaunt_shirt|Scorched shirt|cloth|.3|sm_mystery_ninth/shirt|A good shirt with one burned cuff. It was in a coffin instead of a body.
vim_letters|Letters from satisfied customers|envelope|.02|sm_mystery_vim/letter_a,sm_mystery_vim/letter_b,sm_mystery_vim/letter_c|People praise a medicine in these letters. All of them were typed on the same typewriter.
crull_satchel|Jasper Crull's satchel|case|2.4|sm_mystery_pond/satchel|There are nine hundred dollars in gold in it, and a receipt.
crown_key_two|Key to cabin two|trinket|.1|sm_mystery_pond/key_two|The key to cabin two at the Red Crown Tourist Court.
crull_jug|Empty stone jug|jar|1.8|sm_mystery_pond/jug|A jug that once had whiskey in it.
ghost_footprint|Tracing of a bare foot|paper|.02|sm_mystery_ghost/print|A copy of a bare footprint. It is broad, and the toes turn out.
ghost_button|Waistcoat button|trinket|.01|sm_mystery_ghost/button|An old button from a man's waistcoat.
prudence_pencils|Three sharp pencils|bunch|.03|sm_mystery_ghost/matches|Somebody dropped them on the back stairs of the hotel.
crane_second_book|Silas Crane's second book|book|1.2|sm_mystery_ghost/second_book|It shows how much the banker really paid for each farm.
lamp_tag_88|Lamp tag, number 88|coin|.02|sm_mystery_cave/tag|Every miner hands in his tag when he comes up. The owner of this one never did.
timberman_rope|Length of new rope|coil|1.4|sm_mystery_cave/knot|The rope is new, but the dead man has been dead for years.
elm_clipping|Clipping from the lost and found|paper|.01|sm_mystery_glove/clip_a|It says "near Elm and Akard". That is the wrong corner.
gadsby_handbill|Colonel Gadsby's handbill|paper|.02|sm_mystery_glove/clip_b|This man pays money for people who have run away from their employers.
moses_draft|Moses Tate's draft|paper|.01|sm_mystery_glove/draft|Moses wrote "near Main and Akard", so somebody else changed the address.
moses_list|Thirty-two names|paper|.02|sm_mystery_glove/glove_list|People who have run away and need help. Do not let anybody find this list.
calico_assay|Assay book, May 1884|book|1.1|sm_mystery_calico/assay|It says that there was arsenic in the town's water, and that the mine kept it secret.
calico_plate|Supper from 1884|plate|.4|sm_mystery_calico/plate|Somebody left this supper in 1884 and never came back to eat it.
calico_bell_rope|Cut bell rope|coil|.9|sm_mystery_calico/bell_rope|Somebody has cut it from above.
loomis_hat|Mr. Loomis's hat|hat|.2|sm_mystery_short/hat|There is a list of names hidden inside it.
loomis_photographs|Eleven photographs|envelope|.1|sm_mystery_short/plates_s|There is a price on the back of each one. Mr. Loomis was blackmailing these people.
loomis_cufflink|Single cufflink, L|trinket|.01|sm_mystery_short/gravel|A cufflink with the letter L, found on the hotel roof.
cypress_hook|Sharpened spoon handle|tool|.04|sm_mystery_tree/spoon|A prisoner used it to open the lock on his chain.
mallory_collar|Dog collar|coil|.2|sm_mystery_tree/collar|The collar of a prison dog. The man it was hunting buried the dog.
wax_masters|Six wax masters|box|5|sm_showbiz_five_dollars/wax_box|The only recordings of Ruthanne Poole's songs. They melt in the sun, so drive carefully.
wdt_microphone|WDT microphone|radio|2.2|sm_showbiz_other_side/mic|A heavy microphone that belongs to the radio station.
wdt_amplifier|Remote amplifier|radio|11|sm_showbiz_other_side/amp|It makes the sound strong enough to send along a telephone wire.
telephone_wire_drum|Drum of telephone wire|coil|14|sm_showbiz_other_side/wire|Half a mile of wire, to connect the microphone to the telephone line.
orr_empty_reel|Empty film magazine|can|1.3|sm_showbiz_picture/reel|There is no film in it, so these people are not making a movie.
orr_mail_sacks|Twelve mail sacks|sack|3|sm_showbiz_picture/bags|A film company does not need these. A gang of mail robbers does.
oil_and_bullets|"Oil and Bullets", a script|paper|.01|sm_showbiz_picture/script|The script is only one page long. It is a plan for a robbery.
dove_playbill|Dove Players playbill|paper|.02|sm_showbiz_understudies/playbill|It names the fourteen actors of a theater company that has closed.
bascombe_dress|The other dress|cloth|.8|sm_showbiz_box/dress|Lottie ironed it and hung it up before she disappeared.
bascombe_notebook|Lottie Bascombe's notebook|book|.4|sm_showbiz_box/notebook|Lottie drew every magic trick in it and signed the drawings. So the tricks were hers.
bascombe_stub|Ticket stub, row F|paper|.01|sm_showbiz_box/stub|A ticket for Tuesday. Lottie disappeared on the Saturday before.
loaded_glove|Loaded boxing glove|cloth|1.1|sm_showbiz_river/glove|There is a piece of lead sewn into it, so that the boxer hits harder.
doped_bucket|Bucket from Reese's corner|can|7|sm_showbiz_river/bucket|Somebody has put a sleeping medicine into the water.
pym_road_map|Miss Pym's road map|paper|.08|sm_showbiz_hour/map_e|Miss Pym has marked every place where you have stopped.
bunce_coconuts|Pair of coconut shells|cup|.5|sm_showbiz_hour/phone_b|He makes the sound of a horse with them on the radio. There is a letter from his mother inside.
mackey_slips|Mr. Mackey's racing slips|bunch|.03|sm_showbiz_hour/bets_m|They show that Mr. Mackey has lost a lot of money on horses.
delk_first_plate|First plate of the Delk room|frame|.3|sm_showbiz_hat/neg|The photographer took this before he moved things around. There is no hat in it.
kettering_hatbox|Ansel Kettering's hatbox|box|1.2|sm_showbiz_hat/hatbox|Ansel Kettering put these things into his photographs to make them more interesting.
kettering_radio|Short-wave set|radio|6|sm_showbiz_hat/scanner|He listens to the police on it, so he is always the first to arrive.
`);
