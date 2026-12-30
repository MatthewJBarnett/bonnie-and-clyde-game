import {quests} from './_kit.js';
// Things that exist for one mission. They are never bought, sold or lost, weigh next to nothing on the balance, and leave the pocket when the mission ends.
// Many missions put an everyday item id under a special label: the last column but one says which pickup is really this, so the hand holds the right thing and the pocket does not gain a typewriter.
export default quests(`
soap_gun|Soap pistol|gun|.2|sm_bounty_dead_only/soap_gun|Carved from laundry soap, blacked with stove polish. It would not fool a child, and it did not have to fool a child.
blank_warrant|Blank death warrant|paper|.02|sm_bounty_dead_only/blank_warrant|Signed, sealed and dated. Only the name is missing, and there was a list of names.
receipt_book|Gentry's receipt book|book|.2|sm_bounty_receipts/receipt_book|Ambrose Gentry, Recoveries, 1929 to date. He sold people and kept the carbons.
punish_book|Punishment ledger|book|1.4|sm_bounty_the_count/punish_book|Eastham's own. The handwriting is very neat.
posse_list|List of the posse|paper|.02|sm_bounty_dollar_posse/posse_list|Every man's address, typed, with the hours he will be away from it. It was never about catching you.
bill_of_sale|Bill of sale, one Browning|paper|.02|sm_bounty_bayou_keeps/bill_of_sale|Sold by E. Tolbert, signed twice. He was proud of it.
clue_glass|Dusted wine glasses|cup|.9|sm_bounty_last_supper/clue_glass|Six, each with grey powder on it and a label. Somebody has been collecting the guests.
clue_case|Marchetti's cigarette case|trinket|.15|sm_bounty_last_supper/clue_case|Inside, three daughters in one photograph and a bus ticket home.
clue_book|Guest book|book|.6|sm_bounty_last_supper/clue_book|"Doc Quarles" has signed in a hand that never held a pen in its left.
adler_silver|Sol Adler's table silver|case|3|sm_bounty_last_supper/adler_silver|Twelve covers. Eleven forks. He will ask about the fork.
yoder_money|The Yoders' $340|envelope|.4|sm_driving_02/money|Counted into a flour bag. It smells of the store. It is the store.
flare_pot|Oil pot|can|1.5|sm_driving_03/pot_a,sm_driving_03/pot_b,sm_driving_03/pot_c|Black iron, a wick and a stink. Set out in a row, it is a runway.
saxophone|Deacon Shaw's second-best horn|instrument|2.6|sm_driving_06/horn,st_33_sailes_road/sax|In its case. It is still his whatever the ticket says.
commissary_book|Commissary book|book|1.1|sm_driving_07/book|Shoes, four dollars. Every pair of feet in the camp is in here, and none of them is ever paid off.
well_report|Well report, not filled in|paper|.02|sm_dustbowl_witch/report|The figures come later. The signature is there already.
serum_crate|Serum on ice|crate|9|sm_dustbowl_serum/serum|Melting. You can hear it.
drag_chain|Drag chain|coil|6|sm_dustbowl_serum/chain|Hung from the axle to ground the car. In a duster every door handle has a bite in it.
crane_ledger|Crane's true ledger|book|1.3|sm_dustbowl_pike/ledger|Forty-three farms, and what they really paid.
treasury_letterhead|Treasury letterhead|paper|.05|sm_dustbowl_crane/letterhead|Heavy paper, small eagle. Banks have been closed by less.
examiner_coat|Bank examiner's coat|cloth|2|sm_dustbowl_crane/coat|Good wool, plain, terrifying.
tank_water|Bottle of tank water|bottle|.6|sm_dustbowl_green/sample|From where the cattle drank. It has a green edge to it.
sack_scrap|Scrap of paper sack|paper|.01|sm_dustbowl_green/scrap|Three letters of a name and half a skull.
railroad_payroll|Railroad payroll|sack|6|sm_dustbowl_forty/payroll|Six hundred dollars, the seal unbroken. Two years of calling a dead man a thief.
watch_four_ten|Watch, stopped at 4:10|trinket|.12|sm_dustbowl_forty/watch|Everett Lyle's. The sand got into it at the same minute it got into everything.
blackmail_letter|Letter with no stamp|envelope|.02|sm_dustbowl_sins/letter|"I know about the coal." Pushed under a door in a good Christian hand.
book_of_sins|Book of sins|book|.8|sm_dustbowl_sins/sin_book|Nineteen years of what people say to a deaf woman, dated, and cross-referenced.
sin_money|The letter money|tin|1.2|sm_dustbowl_sins/sin_money|Two hundred and forty dollars in tens and twenties. Shame, at the going rate.
old_hat|Scarecrow's hat and coat|cloth|1.6|sm_dustbowl_scarecrow/hats|Straw in the sleeves. Hold still, and be corn.
vail_camera|Vail's press camera|case|2.8|sm_gang_blanche_testimony/camera|A speed camera with a bulb the size of an onion. A weeping woman is two hundred dollars, and she need not be weeping.
henry_statement|Henry's statement, sealed|envelope|.02|sm_gang_henry_dove/statement|He asks you not to read it. He asks twice.
election_certificate|Certificate of election, 1930|paper|.03|sm_law_costs/certificate|Ezekiel Strait, Justice of the Peace, by eleven votes. The other man has been fining people in his chair.
teller_mug|Captain Teller's shaving mug|cup|.4|sm_law_prints/mug|R. TELLER in gold. One thumb, clear as a stamp.
teller_cigar_case|Captain Teller's cigar case|trinket|.2|sm_law_prints/case|Leather, both thumbs. He handles it when he lies.
teller_champagne|Captain Teller's champagne bottle|bottle|.9|sm_law_prints/bottle|Empty. He held it by the neck, as he does most things.
ink_card|Fingerprint card|paper|.02|sm_law_prints/ink_card|Ten fingers and a signature. For once they are his.
farm_bill_of_sale|Bill of sale, one farm|paper|.02|sm_law_penny/bill|Eleven cents, paid in full, after a spirited silence.
policemans_cap|Policeman's cap, tagged|hat|.3|sm_law_dime/hat|The tag says ten dollars. He was twenty-four.
bonnie_poem_pages|Two pages in Bonnie's hand|paper|.02|sm_law_dime/poem|Priced at a dime a look. She has crossed out "forever" and not put anything instead.
joplin_negatives|Roll of negatives|roll|.05|sm_law_dime/negatives|One with a cigar. That one again.
coffee_can_dimes|Nineteen coffee cans of dimes|can|21|sm_law_stories/dimes|One can for each year of a boy's story that never happened, at ten cents a listener.
lunch_pail_900|Lunch pail|can|1.5|sm_law_badge/pail|Nine hundred dollars and a boiled egg. The egg has a bite out of it.
calling_card_hat|Hat with a card in the band|hat|.2|sm_moonshine_corn/calling_card|The card is printed. A man who prints cards means to come back.
jake_bottles|Bottle of bad ginger|bottle|.1|sm_moonshine_jake/jk0,sm_moonshine_jake/jk1,sm_moonshine_jake/jk2,sm_moonshine_jake/jk3,sm_moonshine_jake/jk4|Two ounces. There are five of these about the camp and forty people walking.
still_coil|Copper coil|coil|4|sm_moonshine_sugar/coil|The worm. Sister Odessa found it behind the hymnals and is waiting for somebody to explain.
still_cap|Still cap|can|5|sm_moonshine_sugar/cap|Copper, dented, the shape of a bishop's hat.
still_kettle|Kettle in a choir robe|drum|11|sm_moonshine_sugar/kettle|Somebody dressed it. Alto, by the length.
pike_account_book|Account book|book|.7|sm_moonshine_dry/crane_book|One column is headed "Pike". The other is headed "Votes".
strike_sandwiches|Forty liver-sausage sandwiches|basket|8|sm_moonshine_strike/basket|In a laundry basket, under a cloth. An army marches on something, says Ruby.
lit_fuse|Fuse|coil|.2|sm_moonshine_strike/fz0,sm_moonshine_strike/fz1,sm_moonshine_strike/fz2,sm_moonshine_strike/fz3|Company powder, laid to look like the union's. Pull it out. Gently. All of it.
debt_book|The debt book|book|.9|sm_moonshine_lastcall/ledger|Everybody who ever owed the Lantern. Some of them have been paying in hands.
crowdus_deed|Deed to 14 Crowdus Street|paper|.03|sm_moonshine_table/deed|A chair, the floor under it and the window. Lost at a card table by a man who did not own it.
relief_tally|Relief tally book|book|.4|sm_people_breadline/tally|Loaves in, loaves out. The difference is driving a Buick.
heavy_coffee_can|Heavy coffee can|can|3|sm_people_house/can|Two years of someone's quarters. It wants to be a roof.
xray_cards_a|X-ray cards, A to K|box|2|sm_people_dust_card/cards_a|Hold one to a lamp. Snow, to the third rib.
xray_cards_b|X-ray cards, L to Z|box|2|sm_people_dust_card/cards_b|The company said there were no such cards. They are in alphabetical order.
mouth_harp|Mouth harp, left on the board|trinket|.08|sm_people_visiting/harp|Two dents, one from a tooth. It came home without him.
credit_book|Nell Ortega's credit book|book|.6|sm_people_masks/book|Eleven families and an outlaw. She sold it for ninety dollars and has not slept.
bedsheet|Bedsheet|cloth|.8|sm_robbery_manna/sheet_0,sm_robbery_manna/sheet_1|Double, white. From four hundred feet it is an X.
fallen_payroll|Payroll sack|sack|5|sm_robbery_manna/sack|Came out of the sky, from a man who throws better than he flies.
miners_wages|Sack of the miners' wages|sack|7|sm_robbery_payday/cash_0,sm_robbery_payday/cash_1,sm_robbery_payday/cash_2|Dollars, not scrip. Weighs what a week underground weighs.
teague_pearls|Pearls with a dove clasp|trinket|.06|sm_robbery_express/pearls|Real, and she knew them in the dark.
crane_strongbox|Crane's strongbox|case|9|sm_robbery_house/gold|Double eagles, and forty farms' worth of wedding presents.
tullys_crowbar|Tully's crowbar|long_tool|2.2|sm_robbery_inventory/bar_tool|T.B. filed on the end. He lends it the way a bank lends money: twice, and never to you.
communion_silver|Mount Zion communion silver|case|4|sm_robbery_ledger/silver|It was carried here on foot from Alabama, under a load of turnips.
cafe_coffee_pot|Coffee pot|can|1.5|st_01_hot_chocolate/pot|Marco's. The handle is hot, and so is table four.
milk_crate|Milk crate|crate|8|st_01_hot_chocolate/milk|Twelve quarts. Hot chocolate starts out in the alley.
sugar_and_cocoa|Sugar and cocoa|parcel|1.2|st_01_hot_chocolate/sugar|Two cups, a pinch of salt, and a boy with his hat in his hands.
sock_drawer_pistol|Pistol from a sock drawer|gun|.9|st_02_borrowed_pistol/pistol|A .38, under six pair of grey socks, two streets from the jail. It is only borrowed.
little_suitcase|Small brown suitcase|case|2.5|st_06_stringtown/case|It has held everything she owns before. It has not got any bigger.
bonnies_notebook|Notebook and pencils|book|.2|st_06_stringtown/pad|Packed first. Before stockings.
birthday_typewriter|Portable typewriter|machine|8.2|st_08_birthday/gift_t|Black enamel. It says what you mean in a stranger's handwriting.
birthday_shoes|Red shoes, size three|shoes|.6|st_08_birthday/gift_s|He held up his hand to the shopgirl, to show how long. She is still telling people.
cotton_sack|Full cotton sack|sack|30|st_09_cotton_rows/sack,st_09_cotton_rows/sack2,st_09_cotton_rows/sack3|Sixty pounds at the scale, and the scale is a liar.
tin_of_water|Tin of water|cup|.6|st_09_cotton_rows/water|Lukewarm, brown. You could drink it. You could hand it down the row.
soda_bottle_note|Empty soda bottle|bottle|.4|st_10_red_beans/bottle|With a note in it, thrown from a car. This is how a mother hears that her son is alive.
pot_red_beans|Pot of red beans|drum|4|st_10_red_beans/beans|If she says them on the telephone, come tonight. If she hands you them, eat.
christmas_peppermints|Tin of peppermints|tin|.2|st_11_christmas_boy/stocking|For a stocking. There are four children in the house, and one stocking.
parcel_for_nell|Parcel for Nell|parcel|1|st_11_christmas_boy/parcel|Brown paper, much string. Do not shake it. It is only that it looks shaken already.
peaches_1911|Jar of peaches, 1911|jar|.8|st_13_full_pardon/c1|Older than Blanche. She has read the lid out loud twice.
pardon_crackers|Tin of crackers|tin|.4|st_13_full_pardon/c2|For the party. It is a small party.
sarsaparilla|Bottle of sarsaparilla|bottle|.6|st_13_full_pardon/c3|Blanche's. She does not take beer, and you may stop asking.
shirts_to_wash|Shirts|cloth|1.5|st_14_house_rules/w1,st_14_house_rules/w2|Eleven men's shirts for three men. Nobody in this house has ever been seen to change one.
shirt_with_hole|Shirt with a hole in it|cloth|.3|st_14_house_rules/w3|Under the arm. "Moth," says Clyde.
legal_beer_case|Case of legal beer|crate|14|st_14_house_rules/case1|Three point two. The last law anybody in this apartment expected to be on the right side of.
finch_keys|Ring of keys|trinket|.2|st_15_the_cigar/keys|One of these opens the back of a jeweler's. It is never the first one.
bucks_cigar|Buck's cigar|trinket|.02|st_15_the_cigar/cigar|Already bitten. Just hold it a second. It is only for a joke.
photo_shotgun|Shotgun, unloaded|long_gun|3.4|st_15_the_cigar/prop_gun|Point it at Clyde's stomach and scowl. Lovely.
evening_paper_joplin|The evening paper|paper|.2|st_17_developed/paper|Page one. Four columns. She looks, she decides, very nearly pretty.
envelope_negatives|Envelope of negatives|envelope|.05|st_17_developed/negs|Hold them to the light and everyone is a ghost already.
soda_for_burn|Baking soda|box|.5|st_19_wellington/soda|All there was in a farm kitchen at midnight.
clean_sheets|Clean sheets|cloth|1.5|st_19_wellington/cloth|Off Mrs. Pritchard's line. She tore the first one herself.
armory_pistols|Crate of forty-six pistols|crate|52|st_21_enid_armory/colts|Forty-six. There are five of you.
armory_ammunition|Crate of ammunition|crate|28|st_21_enid_armory/ammo1,st_21_enid_armory/ammo2|Rope handles. The car noticed.
armory_glasses|Field glasses|case|.9|st_21_enid_armory/glasses|U.S. on the case. Buck looks through the wrong end, for a while, happily.
armory_greed_crate|One more crate|crate|24|st_21_enid_armory/g1|Nobody knows what is in it. It has to come, evidently.
armory_vests|Steel vests|cloth|16|st_21_enid_armory/g2|Two. Heavy, cold, and they do not come in Bonnie's size.
chicken_dinners|Five chicken dinners, wrapped|basket|4|st_23_dexfield_park/supper|Five, on china plates, to be brought back tomorrow. People do count.
spring_bucket|Bucket at the spring|can|6|st_23_dexfield_park/water|Cold enough to hurt. Buck says it is the best thing he ever tasted, and means it.
cumies_cake|Birthday cake|box|1.6|st_24_cumies_birthday/cake|White icing, no name, because a baker reads the papers too.
dog_liver|Pound of liver|parcel|.45|st_25_inner_tube/meat|For the dogs at the camp. They are only doing their job.
bicycle_tube|Bicycle inner tube|coil|1|st_25_inner_tube/tube|Two pistols inside it, and a knot. Leave it in the culvert under the wood pile.
hamers_index_card|Index card|paper|.01|st_28_the_quiet_man/notecard|Typed. What you eat, what you drink, what you smoke, who you miss.
hamers_map|Map with a circle drawn on it|paper|.05|st_28_the_quiet_man/file|A pencil line goes from Dallas to Joplin to Louisiana and back. It is your whole life, and it is round.
easter_rabbit|Rabbit in a hatbox|box|2.2|st_29_easter/rabbit|White, alive, called Sonny Boy. For Emma.
bluebonnets|Bluebonnets|bunch|.1|st_29_easter/b1,st_29_easter/b2,st_29_easter/b3|Picked beside Dove Road, about ten minutes before.
mud_cable|Coil of cable|coil|8|st_30_mud/p1|From the mine yard. The Ford has gone in to the hubs and is considering staying.
pit_prop|Pit prop|long_tool|12|st_30_mud/p2|Oak. Held up a hill once.
black_lake_broom|Broom|long_tool|.9|st_32_black_lake/broom|For a floor that is, for two days, theirs.
black_lake_hammer|Hammer and nails|tool|1.1|st_32_black_lake/shutter|One shutter hangs crooked. He fixes it as though they would be here in the fall.
sailes_sheet_music|Sheet music|paper|.05|st_33_sailes_road/sheets|On the back seat. The corner is turned down at a song she was learning.
hamers_quarter|A quarter on a fence post|coin|.01|enc_hamer_change/coin|He owed you twenty-five cents for the coffee. He put it where you would pass, on a road you had told nobody about.
jail_keys|Atoka County's keys|trinket|.4|enc_locked_in/keys|A very large ring, just out of the jailer's reach, on the wrong side of the jailer.
sailes_magazine|Movie magazine|paper|.2|st_33_sailes_road/magazine|Read as far as page thirty.
switch_lens|Painted switch lamp lens|cup|.3|sm_mystery_limited/lens|Red on the inside, green where it is chipped. Somebody did it at a bench, with a steady hand.
gaunt_shirt|Scorched shirt|cloth|.3|sm_mystery_ninth/shirt|Handmade, one shoulder cut low, one cuff burned. It was buried to stop some gravel from rattling.
vim_letters|Letters from satisfied customers|envelope|.02|sm_mystery_vim/letter_a,sm_mystery_vim/letter_b,sm_mystery_vim/letter_c|Twenty years younger, they all say. They were all dead when they said it.
crull_satchel|Jasper Crull's satchel|case|2.4|sm_mystery_pond/satchel|Nine hundred dollars in gold and half a receipt. He was on his way to say sorry.
crown_key_two|Key to cabin two|trinket|.1|sm_mystery_pond/key_two|Red Crown Tourist Court. Six years overdue, and Mrs. Crabtree did send a bill.
crull_jug|Empty stone jug|jar|1.8|sm_mystery_pond/jug|He had one for the road. The road was under water.
ghost_footprint|Tracing of a bare foot|paper|.02|sm_mystery_ghost/print|Broad, and turned out like a duck's. Ghosts are generally drawn thinner.
ghost_button|Waistcoat button|trinket|.01|sm_mystery_ghost/button|Rubbed to a mirror by a man who has one good suit and a good many worries.
prudence_pencils|Three sharp pencils|bunch|.03|sm_mystery_ghost/matches|Sharpened like needles. Whoever dropped them was copying something down in the dark.
crane_second_book|Silas Crane's second book|book|1.2|sm_mystery_ghost/second_book|What he paid, next to what he said he paid. It smells of flour.
lamp_tag_88|Lamp tag, number 88|coin|.02|sm_mystery_cave/tag|Brass. You hand it in when you come up. This one was never handed in.
timberman_rope|Length of new rope|coil|1.4|sm_mystery_cave/knot|Tied by a timberman, last month. The man it lowered had been dead for thirteen years.
elm_clipping|Clipping from the lost and found|paper|.01|sm_mystery_glove/clip_a|"Near Elm and Akard." One word wrong, and a man walked to the wrong corner.
gadsby_handbill|Colonel Gadsby's handbill|paper|.02|sm_mystery_glove/clip_b|A labor agency. It pays by the head, and does not ask whose.
moses_draft|Moses Tate's draft|paper|.01|sm_mystery_glove/draft|"Near Main and Akard," in a barber's careful hand. He wrote it right.
moses_list|Thirty-two names|paper|.02|sm_mystery_glove/glove_list|In three different hands. None of them is crossed out.
calico_assay|Assay book, May 1884|book|1.1|sm_mystery_calico/assay|"North well. Arsenic." Then, in the same ink, why nobody was to be told.
calico_plate|Supper from 1884|plate|.4|sm_mystery_calico/plate|Beans, or they were. The cup beside it had been turned upside down by somebody in a hurry.
calico_bell_rope|Cut bell rope|coil|.9|sm_mystery_calico/bell_rope|Sawn through from above. The other end is still being held.
loomis_hat|Mr. Loomis's hat|hat|.2|sm_mystery_short/hat|There is a list in the lining. A gentleman does not go out in the rain without his hat.
loomis_photographs|Eleven photographs|envelope|.1|sm_mystery_short/plates_s|A price is penciled on the back of each. One of them says "everything he has".
loomis_cufflink|Single cufflink, L|trinket|.01|sm_mystery_short/gravel|Found in the roof gravel. The other one is still on duty.
cypress_hook|Sharpened spoon handle|tool|.04|sm_mystery_tree/spoon|Ground to a hook, and left up high, where the next man could reach it.
mallory_collar|Dog collar|coil|.2|sm_mystery_tree/collar|Brass plate, "Mallory". The dog was buried with stones on, by the man it was chasing.
wax_masters|Six wax masters|box|5|sm_showbiz_five_dollars/wax_box|Ruthanne Poole, before the shellac and before the lie. Keep her out of the sun.
wdt_microphone|WDT microphone|radio|2.2|sm_showbiz_other_side/mic|Heavy as a skillet. Half the country is on the far side of it.
wdt_amplifier|Remote amplifier|radio|11|sm_showbiz_other_side/amp|Property of Station WDT. It hums before anybody else does.
telephone_wire_drum|Drum of telephone wire|coil|14|sm_showbiz_other_side/wire|Half a mile of it. Enough to reach from Pearl's field to New York, if you are rude to a pole.
orr_empty_reel|Empty film magazine|can|1.3|sm_showbiz_picture/reel|No film in it, and there never was. Everything else about the picture is real.
orr_mail_sacks|Twelve mail sacks|sack|3|sm_showbiz_picture/bags|Folded, and brought along by a film company with no mail.
oil_and_bullets|"Oil and Bullets", a script|paper|.01|sm_showbiz_picture/script|One page. They go in, they come out, they drive east.
dove_playbill|Dove Players playbill|paper|.02|sm_showbiz_understudies/playbill|"Her Honor at Stake". Fourteen artistes, and a pasted strip that says CLOSED.
bascombe_dress|The other dress|cloth|.8|sm_showbiz_box/dress|For coming back in from the lobby. Pressed, hung up, and not needed.
bascombe_notebook|Lottie Bascombe's notebook|book|.4|sm_showbiz_box/notebook|Every trick in the act, drawn and dated. He is in the drawings too. He is waving.
bascombe_stub|Ticket stub, row F|paper|.01|sm_showbiz_box/stub|For Tuesday. She had vanished on the Saturday.
loaded_glove|Loaded boxing glove|cloth|1.1|sm_showbiz_river/glove|Left hand, with a strip of lead sewn in. The champion has not been told.
doped_bucket|Bucket from Reese's corner|can|7|sm_showbiz_river/bucket|Water, and something to sleep on. Nobody has drunk from it yet.
pym_road_map|Miss Pym's road map|paper|.08|sm_showbiz_hour/map_e|Coffee rings on every place you ever stopped. She always had the pie.
bunce_coconuts|Pair of coconut shells|cup|.5|sm_showbiz_hour/phone_b|A horse, if you do it right. There is a letter from his mother tucked in the left one.
mackey_slips|Mr. Mackey's racing slips|bunch|.03|sm_showbiz_hour/bets_m|He is a loser, which is not the same as an informer.
delk_first_plate|First plate of the Delk room|frame|.3|sm_showbiz_hat/neg|A body, a lamp and a bare floor. Look at the bottom left. That is a man's life.
kettering_hatbox|Ansel Kettering's hatbox|box|1.2|sm_showbiz_hat/hatbox|A gray hat, a doll and one lady's shoe. Something for the eye to land on.
kettering_radio|Short-wave set|radio|6|sm_showbiz_hat/scanner|Tuned to the police. That is how he is always first. The rest he arranged.
`);
