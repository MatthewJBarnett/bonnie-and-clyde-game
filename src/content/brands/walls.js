// What hangs on walls indoors: notices, calendars of local firms, price boards, train times, licenses, maps, pictures. No wanted posters of the players: the game prints those.
// id | kind | uses, uses:room+room, or @building | town | when | width x height in cm | paper | lettering | brand | HEADLINE | line / line | foot | what is drawn
// Nothing over 90 x 120 cm but timetables. `rank` 1 can be read from four metres: large, and few words. The words "month:" belong to the leaves.
// "left ... right" makes two columns. A calendar leaves its lower half for the leaf of the month (month:YYYY-MM). A date in the text needs `from` and `before` in one year: _lint.mjs checks its weekday.
import {walls} from './_kit.js';
export default walls(`
// ---- Grapevine: the bank
gv_bank_hours|notice|@grapevine_bank|grapevine|-|36x50|enamel|roman|-|BANK HOURS|Monday to Friday, 9 to 3 / Closed on Saturday and Sunday|If the door is locked, please stop pulling it|-
gv_bank_rates|rates|@grapevine_bank|grapevine|-|60x90|enamel|roman|-|INTEREST|You save, we pay ... 2 percent / You borrow, you pay ... 8 percent|We live on the difference|a gilt frame, a bunch of grapes at the top
gv_bank_strangers|notice|@grapevine_bank|grapevine|-|42x30|card|gothic|-|NO CHECKS FROM STRANGERS|If nobody in this room can say who your mother is, you are a stranger.|-|-
gv_bank_open|notice|@grapevine_bank|grapevine|from=1933-03-15 before=1934-01|42x56|card|roman|-|WE ARE OPEN AGAIN|The government has looked through all our books. The money is all here. So is a sandwich from 1931.|L. Frye, Manager|-
gv_bank_calendar|calendar|@grapevine_bank|grapevine|-|42x74|coated|roman|-|A SCREW SHORT, HARDWARE|Nails by the pound. Screws, nearly.|Main Street, Grapevine|a collie guards a box of nails and looks proud
gv_bank_loan|notice|@grapevine_bank|grapevine|-|60x84|card|roman|-|NO LOANS WITHOUT SECURITY|A farm is security. / A mule is security. / A nice smile is not.|L. Frye, Manager|-
gv_bank_pen|hand|@grapevine_bank|grapevine|-|21x15|ruled|hand|-|WHO TOOK THE PEN?|It was our only pen. This is written with a crayon.|-|-
gv_bank_founders|photo|@grapevine_bank|grapevine|-|70x52|photo|script|-|OPENING DAY, 1907|From left: the president, the cashier, and a man who was looking for the post office|-|three men on the steps of a new bank; two look proud, one looks lost
gv_bank_map|map|@grapevine_bank|grapevine|-|90x65|cloth|roman|-|MAP OF GRAPEVINE, TEXAS|Main Street / The depot / The bank / Everything else|(in pencil, with an arrow:) You are here|a street map on rollers; the bank is drawn far too large
gv_bank_paint|notice|@grapevine_bank|grapevine|-|42x30|card|gothic|-|THIS VAULT IS VERY STRONG|It took four men two days to get it through the door.|Impregna Safe Company|a round vault door
// ---- Grapevine: the store
gv_store_prices|prices|@grapevine_store|grapevine|-|70x100|blackboard|chalk|-|TODAY'S PRICES|Eggs, a dozen ... 18c / Bread ... 7c / Flour, a sack ... 70c / Coffee, a tin ... 29c / Lard, a pail ... 32c / Advice ... free|-|-
gv_store_hen|hand|@grapevine_store|grapevine|-|28x20|kraft|hand|-|PLEASE DO NOT PET THE HEN|Her name is Judith. She works here.|A. Hobbs|-
gv_store_credit|notice|@grapevine_store|grapevine|-|42x30|card|showcard|-|CREDIT TOMORROW|Come back tomorrow and read this again.|-|-
gv_store_checkers|hand|@grapevine_store|grapevine|-|28x36|card|hand|-|CHECKERS BY THE STOVE|No money. No shouting. / If you have not moved in an hour, you have lost.|-|-
gv_store_flour|calendar|@grapevine_store|grapevine|-|34x62|coated|roman|golden_acre|GRAPEVINE GENERAL STORE|We have most things. Ask Abner where.|-|a wheat field, and a farmer who has lost his hat in it
gv_store_license|license|@grapevine_store|grapevine|-|30x24|parchment|spencerian|-|LICENSE|The bearer may sell soda pop, cough syrup, rope and fishhooks. / Please do not sell them in one bag.|City of Grapevine|a seal with a ribbon
gv_store_stamps|notice|@grapevine_store|grapevine|from=1932-07-06|36x28|card|gothic|-|STAMPS NOW 3 CENTS|They used to be two. The glue tastes the same.|-|-
// ---- Grapevine: the depot
gv_depot_times|timetable|@grapevine_depot|grapevine|-|80x110|blackboard|gothic|tt_and_e|TRAINS FROM GRAPEVINE|Dallas ... 7:10 a.m. / Fort Worth ... 9:40 a.m. / Dallas ... 4:25 p.m. / Oklahoma ... 8:05 p.m.|All times are hopes|-
gv_depot_clock|notice|@grapevine_depot|grapevine|-|42x20|enamel|gothic|tt_and_e|THIS CLOCK IS RIGHT|The trains are wrong.|-|-
gv_depot_lost|hand|@grapevine_depot|grapevine|-|28x43|ruled|hand|-|LOST AND FOUND|1 umbrella / 1 left boot / 1 set of teeth, upper / 1 wedding cake. Please hurry.|Ask at the ticket window|-
gv_depot_map|map|@grapevine_depot|grapevine|-|90x64|cloth|condensed|tt_and_e|WHERE OUR TRAINS GO|Solid lines: trains / Dotted lines: plans|Texas, Tulsa & Eventually Railroad|Texas and Oklahoma, few solid lines and very many dotted ones
gv_depot_first|photo|@grapevine_depot|grapevine|-|60x45|photo|script|-|THE FIRST TRAIN, 1888|It was late.|-|a crowd with flags and a brass band looks down an empty track
// ---- Grapevine: the jail
gv_jail_rules|notice|@grapevine_calaboose|grapevine|-|42x56|card|gothic|-|RULES OF THE JAIL|No shouting. / No digging. / Supper is at six. / Breakfast is what you left at supper.|Town Marshal|-
gv_jail_key|hand|@grapevine_calaboose|grapevine|-|21x15|kraft|hand|-|DO NOT HANG THE KEY HERE|He has long arms.|-|an empty nail under the paper
gv_jail_cakes|notice|@grapevine_calaboose|grapevine|-|28x20|card|typewriter|-|VISITORS|We cut every cake open to look for files. We also taste it.|-|-
// ---- Grapevine: Main Street
gv_cafe_menu|prices|cafe|grapevine|-|60x90|blackboard|chalk|-|WHAT WE HAVE|Two eggs, ham and grits ... 25c / Hamburger ... 5c / Pecan pie ... 15c / Coffee ... 5c / Gossip ... free|-|-
gv_cafe_gossip|hand|cafe|grapevine|-|28x20|card|hand|-|IF YOU HEARD IT HERE|you did not hear it from me.|The cook|-
gv_cafe_movie|movie|cafe|grapevine|from=1933-05-15 before=1933-06-04|42x64|coated|deco|-|BIG GORDON|Saturday, June 3, at the Palace in Dallas / The truck leaves the General Store at 6 o'clock. Bring a pillow.|He is very big. His name is Gordon|a man in an ape suit holds a small train and does not know where to put it
gv_barber_prices|prices|barber|grapevine|-|42x56|enamel|roman|-|BARBER|Haircut ... 35c / Shave ... 15c / Quiet haircut ... 50c|-|-
gv_barber_license|license|barber|grapevine|-|30x24|parchment|spencerian|-|LICENSED BARBER|He passed the state examination in 1919. The examiner's ear has healed.|State of Texas|a seal with a ribbon
gv_drugs_spoon|notice|drugs|grapevine|-|42x30|card|roman|-|DOES YOUR MEDICINE TASTE GOOD?|Then bring it back. We gave you the wrong bottle.|-|-
gv_phone_listen|notice|@grapevine_main_street_021|grapevine|-|36x50|card|roman|party_line|WE NEVER LISTEN TO YOUR CALLS|And your sister is wrong about the curtains.|Telephone Office|-
gv_paper_rule|hand|@grapevine_main_street_008|grapevine|-|42x30|card|typewriter|grapevine_whisper|TWO PEOPLE MUST SAY IT|before we print it. Your wife and you are one person.|The Editor|-
gv_gas_prices|prices|parts|grapevine|-|42x56|enamel|gothic|white_mule_gas|WHITE MULE GASOLINE|One gallon ... 18c / Air ... free / The way to Dallas ... free / The way back ... 5c|-|a white mule kicks a car forward
gv_feed_calendar|calendar|feed|grapevine|-|34x62|coated|egyptian|hen_ambition|AMBITION CHICKEN FEED|Your hen could do more this month.|-|a hen at a desk with a pencil behind her ear
gv_hardware_ladder|notice|hardware|grapevine|-|28x36|card|stencil|-|OUR LADDERS ARE SAFE|My brother tested them all. He can have visitors on Sunday.|-|-
gv_laundry_pockets|hand|laundry|grapevine|-|42x56|kraft|hand|-|WE FOUND THIS IN YOUR PANTS|A key / A love letter / Eleven peanuts / A frog, alive|Please ask for it quietly|three small things pinned to the paper; the frog is not there any more
gv_butcher_chart|poster|butcher|grapevine|-|60x45|coated|egyptian|-|KNOW YOUR COW|Neck / Ribs / Rump / Moo|-|a cow in dotted lines; "Moo" points at her mouth
gv_dry_mirror|notice|dry|grapevine|-|36x28|card|script|-|HATS|You may try them on. Please stop before noon.|-|-
gv_supper|church|cafe general bakery|grapevine|from=1933-05-20 before=1933-06-18|36x50|newsprint|egyptian|-|CHURCH SUPPER|Saturday, June 17, at 6 o'clock / Fried chicken, peas and eleven pies / 25 cents. Bring your own fork.|Nobody goes home until the pies are gone|-
gv_ballgame|ballgame|barber parts general|grapevine|from=1933-05-15 before=1933-06-11|42x64|newsprint|condensed|-|BASEBALL!|Married men against single men / Saturday, June 10, at 2 o'clock, behind the depot / The married men have better sandwiches.|Bring a chair. We have one ball, so please give it back|a round batter misses
gv_home_sampler|sampler|home|grapevine|-|40x46|cloth|script|-|BLESS THIS HOUSE|and wipe your feet|-|cross-stitch: a house, two trees, a pair of muddy boots
gv_home_uncle|photo|home|grapevine|-|28x36|photo|script|-|UNCLE ED AND THE FISH|The fish is on the left.|-|a very thin man beside a very large catfish; they have the same mustache
// ---- banks
bank_line|notice|bank|all|-|42x30|card|roman|-|ONE LINE, PLEASE|The other window has been closed since 1929.|-|-
bank_eagle|calendar|bank|all|-|42x74|coated|roman|act_of_god|PROVIDENCE & PRUDENCE INSURANCE|This month looks safe. Buy anyway.|-|a lighthouse in a storm; the keeper waves
bank_insured|notice|bank|all|from=1934-01|42x56|enamel|roman|-|YOUR DEPOSIT IS INSURED|If we lose your money, the government gives it back. / Please do not test this.|-|-
bank_silence|notice|bank|all|-|28x20|card|gothic|-|QUIET, PLEASE|Somebody is counting.|-|-
bank_president|photo|bank:manager+banking|all|-|80x105|coated|roman|-|OUR FIRST PRESIDENT|He never made a mistake. He told us so.|-|an oil portrait: a stern man with large whiskers and one hand on a money bag
bank_gold|notice|bank|all|from=1933-04-06 before=1933-06|36x50|card|typewriter|-|GOLD COINS|The law says that you must hand them in. / If they are under your mattress, look there first.|-|-
bank_manager|license|bank:manager|all|-|36x30|parchment|blackletter|-|DIPLOMA|This man has studied money for two years. He knows what it is.|Commercial College of the Southwest|a seal, two ribbons, an owl
bank_savings|poster|bank|all|-|60x90|coated|deco|penny_wise|SAVE FOR CHRISTMAS|Put in a quarter every week. / In December you get thirteen dollars and a surprised wife.|Pennywise Christmas Savings|a fat pig in a red hat
// ---- stores
store_wash|prices|general store grocery|all|-|60x90|blackboard|chalk|-|FRESH TODAY|Milk, a quart ... 10c / Bacon, a slab ... 45c / Pinto beans, a sack ... 10c / Yesterday's bread ... 4c / Last week's bread ... ask the ducks|-|-
store_break|notice|general store grocery dry|all|-|36x28|card|showcard|-|IF YOU BREAK IT|we will both be sad, but you will pay.|-|-
store_rent|hand|general store grocery|all|-|21x28|ruled|hand|-|ROOM TO RENT|Clean and quiet. One window. The rooster is next door.|Ask at the counter|-
store_weather|calendar|general store grocery feed|all|-|34x62|coated|egyptian|almanac_co|THE FARMER'S GUESS|This month: weather.|-|a farmer looks up, his dog looks up, the cow does not care
store_puppies|hand|general store grocery feed|all|-|21x28|ruled|hand|-|FREE PUPPIES|Mother: hunting dog. / Father: got over the fence.|-|a pencil drawing of a puppy, or a potato
store_scale|notice|general store grocery butcher|all|-|28x20|enamel|gothic|-|THIS SCALE IS HONEST|Tested in 1926. We were honest then too.|County Weights and Measures|-
store_nra_wait|notice|general store dry|all|from=1933-09|42x30|card|gothic|-|WE NOW CLOSE AT SIX|The government says we may go home. We did not know that.|-|-
store_dust|hand|general store grocery|boise_city|from=1932-06|28x20|kraft|hand|-|THE BROWN SUGAR IS SUGAR|The brown flour is not flour. We are sifting it.|-|-
// ---- cafes
cafe_menu|prices|cafe|all|-|60x90|blackboard|chalk|-|LUNCH, 15 CENTS|Meat ... yes / Potatoes ... yes / Beans ... always / Asking what kind of meat ... 5c|-|-
cafe_cash|notice|cafe bar|all|-|36x28|card|showcard|-|WE TAKE CASH|We also take your word, but then we want your hat.|-|-
cafe_waitress|hand|cafe|all|-|28x20|card|hand|-|HER NAME IS NOT HONEY|Her name is Mabel. She carries the hot coffee.|-|-
cafe_flies|hand|cafe|all|-|21x15|kraft|hand|-|CLOSE THE SCREEN DOOR|The flies in here want no company.|-|-
cafe_calendar|calendar|cafe|all|-|34x62|coated|showcard|percolator_pete|PERCOLATOR PETE'S COFFEE|Thirty days without sleep. Some months, thirty-one.|-|a man with very wide eyes holds up a cup at sunrise
cafe_hands|notice|cafe:kitchen|all|-|36x28|enamel|gothic|-|COOKS, WASH YOUR HANDS|Before you cook, not after you eat.|Board of Health|-
cafe_catfish|photo|cafe|all|-|45x35|photo|script|-|CAUGHT RIGHT BEHIND THIS CAFE|Three men ate it. It took them until Tuesday.|-|a catfish hangs from a beam between three men with napkins
cafe_specials|hand|cafe|joplin|-|28x43|ruled|hand|-|SOUP OF THE DAY|Monday: chicken / Tuesday: chicken, thinner / Wednesday: hot water. Payday is Thursday.|-|-
// ---- garages and gas stations
gas_directions|hand|garage parts|all|-|42x30|card|hand|-|DIRECTIONS|North: out the door, left. / South: out the door, right. / If you came in through the wall, you are too fast.|-|-
gas_tools|notice|garage parts|all|-|42x30|enamel|gothic|-|WE DO NOT LEND TOOLS|The last man who borrowed a hammer has a new house.|-|the painted outline of a hammer, and no hammer
gas_tires|poster|garage parts|all|-|60x90|coated|condensed|gripwell|GRIPWELL TIRES|They hold the road. You hold the wheel.|-|a car takes a curve on a cliff; the driver looks at us
gas_calendar|calendar|garage parts|all|-|34x62|coated|script|purrfect_motor_oil|SLIDEWELL MOTOR OIL|Change your oil this month. Then change your shirt.|-|a cat asleep on a warm engine
gas_map|map|garage parts|all|-|90x65|coated|condensed|lost_maps|ROADS OF THE SOUTHWEST|Black: paved / Gray: gravel / Brown: ask the cows|Straightaway Road Maps|a road map; a worn spot where every finger has pointed
gas_smoking|notice|garage parts|all|-|42x20|enamel|gothic|-|NO SMOKING|This is a gas station.|-|-
gas_shell|notice|garage|all|-|28x20|card|hand|-|YOUR CAR IS READY|if it is outside and you can hear it. All others: Thursday.|-|-
// ---- police and jails
jail_phone|notice|police jail|all|-|36x28|card|typewriter|-|ONE TELEPHONE CALL|Call somebody with money.|-|-
jail_wanted_clock|wanted|police jail courthouse|all|-|28x43|newsprint|egyptian|-|WANTED|THE MAN WHO STOLE THE COURTHOUSE CLOCK / He was last seen at ten past four. We think.|Reward: $5|a man seen from behind with a large round thing under his coat
jail_wanted_pie|wanted|police jail|all|-|28x43|newsprint|egyptian|-|WANTED|FOR STEALING PIES FROM WINDOWS / Has done this in nine towns. Prefers peach.|Reward: a pie|a round, happy face with crumbs in the beard
jail_wanted_bigamy|wanted|police jail|all|-|28x43|newsprint|egyptian|-|WANTED|BY FOUR WIVES / He told each of them that he was going out for matches.|Any wife will pay the reward|a man with a fine mustache and four rings
jail_shift|hand|police:office+bunk+guard|all|-|28x43|ruled|hand|-|WHO WORKS TONIGHT|Friday: Earl / Saturday: Earl / Sunday: Earl / Who writes this list? Earl did not.|-|-
jail_guns|notice|police:armoury+guard+hall|all|-|42x30|enamel|gothic|-|LEAVE YOUR GUN AT THE DESK|You get it back when you go home. If you go home.|-|-
jail_softball|photo|police|all|-|60x45|photo|script|-|POLICE BASEBALL TEAM, 1928|Lost to the Fire Department, 19 to 2. The ball was never found.|-|nine large men in tight uniforms
jail_calendar|calendar|police jail|all|-|34x62|coated|gothic|stay_put_jails|STAY-PUT JAIL BARS|Another month, and nobody has left.|-|a cell window with a robin on the bars
// ---- depots
depot_times|timetable|train_station:waiting|all|-|100x120|blackboard|gothic|tt_and_e|ARRIVALS|From the north ... 8:15 a.m. / From the south ... 11:50 a.m. / From the west ... 3:30 p.m. / From the east ... we are asking|-|-
depot_fares|rates|train_station:waiting|all|-|60x80|enamel|condensed|tt_and_e|FARES|Any station on the line ... $3.60 / Children ... half / Dogs, in the baggage car ... half / Dogs, in a dress ... full|-|-
depot_beach|poster|train_station:waiting|all|-|64x100|coated|deco|tt_and_e|GO TO THE SEA!|We take you almost there.|Texas, Tulsa & Eventually Railroad|palm trees and a blue sea, very small, at the end of a very long track
depot_bags|notice|train_station|all|-|36x28|card|gothic|-|WATCH YOUR BAGS|Somebody else already is.|-|-
depot_spit|notice|train_station:waiting|all|-|28x20|enamel|gothic|-|DO NOT SLEEP ON THE BENCHES|Everybody has tried. They are made that way.|-|-
depot_union_map|map|train_station:waiting|dallas|-|90x66|cloth|roman|-|THE UNITED STATES BY RAIL|New York ... 2 days / Chicago ... 1 day / California ... 2 days, and then what?|-|a large map of the country with red railroad lines
depot_dust|hand|train_station|boise_city|from=1932-06|28x20|kraft|hand|panhandle_dep|IF YOU CANNOT SEE THE TRAIN|listen for it. Do not stand on the track to listen.|-|-
// ---- courthouses
court_quiet|notice|courthouse:lobby+hall+court|all|-|50x36|enamel|roman|-|HATS OFF IN COURT|Shoes on.|By order of the Judge|-
court_marriage|rates|courthouse:lobby+office|all|-|42x56|card|roman|-|LICENSES|To marry ... $2.00 / To fish ... $1.10 / To keep a dog ... $1.00 / To change your mind ... see the Judge|County Clerk|-
court_offices|notice|courthouse:lobby|all|-|60x90|blackboard|roman|-|WHO SITS WHERE|Taxes ... Room 1 / Complaints about taxes ... Room 14 / Room 14 ... in the cellar|-|-
court_tax|notice|courthouse:lobby+hall|all|-|42x56|card|typewriter|-|TAX SALE|These farms will be sold on the courthouse steps on the first Tuesday of the month.|County Tax Collector|a long typed list of names; no joke
court_justice|poster|courthouse:court|all|-|90x120|coated|roman|-|JUSTICE|(no words. Somebody has hung a hat on the scales)|-|a painting: a tall woman in a blindfold holds a pair of scales
court_vote|notice|courthouse:lobby+hall|all|from=1932-10 before=1932-11-09|42x56|card|gothic|-|ELECTION DAY|Tuesday, November 8, 1932 / One person, one vote. We checked the cemetery this time.|County Clerk|-
court_judges|photo|courthouse:hall+court|all|-|80x55|photo|roman|-|OUR JUDGES, 1890 TO TODAY|Not one of them smiled.|-|nine stern men in oval pictures, one of them asleep
// ---- doctors, drugstores, hospitals
doc_eyes|poster|drugs hospital:waiting+ward|all|-|36x80|card|gothic|tru_view_eyes|E|C A N / Y O U R E A D / T H I S ? / The doctor is behind you.|-|an eye chart: each line smaller than the last
doc_diploma|license|drugs:office+surgery hospital:office|all|-|46x36|parchment|blackletter|-|DOCTOR OF MEDICINE|He studied for six years. / His mother has the original.|-|a gold seal, a snake on a stick
doc_pay|notice|hospital:waiting|all|-|42x30|card|roman|-|YOU MAY PAY IN CHICKENS|One chicken: a cough. Two chickens: a broken arm. / Please no more roosters.|-|-
doc_apple|calendar|drugs hospital|all|-|34x62|coated|script|liverena|LIVERENA LAXATIVE PILLS|You will have a busy month.|-|a gentleman in a nightshirt runs past a grandfather clock
doc_cough|notice|drugs hospital|all|-|50x36|enamel|gothic|-|COVER YOUR COUGH|With your hand. Not with somebody else's hat.|Board of Health|-
drug_soda|prices|drugs|all|-|60x90|blackboard|chalk|-|SODA FOUNTAIN|Ice cream cone ... 5c / Chocolate malted ... 15c / Grape soda ... 5c / Straw ... free / Second straw, for her ... free|-|two hearts in chalk
drug_poison|notice|drugs|all|-|28x20|card|gothic|-|THE BLUE BOTTLES ARE POISON|The green bottles taste worse, but you live.|-|a skull with a worried look
doc_bones|poster|hospital|all|-|60x110|coated|roman|-|THE HUMAN SKELETON|206 bones. Count them again when you get home.|-|a skeleton that stands like a man having his picture taken
// ---- parlors, kitchens, bedrooms
home_wedding|photo|home house:living+bed+hall|all|-|36x46|photo|script|-|OUR WEDDING, 1911|He is the one who is holding his breath.|-|a bride who smiles and a groom in a tight collar
home_war|photo|home house:living+hall|all|-|24x32|photo|script|-|WALTER, 1918|-|-|a young man in uniform; a dried flower in the corner of the frame; no joke
home_cousins|photo|home house:living+hall|all|-|46x36|photo|script|-|FAMILY REUNION, 1924|Everybody is here. Two were not invited.|-|thirty people in front of a porch, two of them at the edge with plates
home_sampler_work|sampler|home:kitchen+living|all|-|40x40|cloth|script|-|MANY HANDS MAKE LIGHT WORK|so where is everybody?|-|cross-stitch: one woman, a mountain of plates
home_sampler_z|sampler|home:living+bed|all|-|34x44|cloth|script|-|A B C D E F G|H I J K L M N O P Q R S T U V W X Y|I ran out of thread. Age 9|cross-stitch letters, and a small bird with three legs
home_kitchen_list|hand|home:kitchen|all|-|14x21|ruled|hand|-|WE NEED|flour / salt / soap / money|-|-
home_calendar|calendar|home:kitchen+living|all|-|28x50|coated|roman|swift_quietly|SWIFT & QUIGLEY, UNDERTAKERS|We hope not to see you this month.|-|a quiet lake with two swans
home_rent|hand|home:kitchen hotel:hall|all|-|21x15|ruled|hand|-|THE STOVE IS HOT|It is always hot. We go through this every day.|-|-
home_picture_hill|poster|home:living+dining|all|-|70x50|coated|script|-|THE OLD MILL|(no words on the picture. The frame hangs crooked)|-|a cheap color print: a mill, a stream, more ducks than it needs
home_deer|poster|home:living house:living+library|all|-|80x60|coated|script|-|DEER IN THE EVENING|(no words on the picture)|-|a cheap color print: a proud stag; behind him a second one makes a face
// ---- other rooms
hotel_house_rules|notice|hotel:hall+bed motel|all|-|28x43|card|typewriter|-|DEAR GUEST|The bath is down the hall. / So is the line for the bath. / Please leave the towel. We only have the one.|The Management|-
hotel_fire|notice|hotel:hall+landing|all|-|36x28|enamel|gothic|-|IN CASE OF FIRE|use the stairs. Do not go back for your hat.|-|an arrow that points at the stairs
school_rules|notice|church:hall police:classroom|all|-|42x30|card|chalk|-|NIGHT SCHOOL|Reading, Tuesday. Writing, Thursday. / If you cannot read this, come on Tuesday.|-|-
church_supper|church|church:hall+office|all|-|36x50|newsprint|egyptian|-|SUPPER AFTER THE SERVICE|Bring a dish. / Bring a different dish than last time.|-|-
barber_styles|poster|barber|all|-|60x80|coated|deco|-|CHOOSE YOUR HAIRCUT|The Banker / The Movie Star / The Farmer / What you will get|-|four heads in a row; the fourth looks surprised
barber_talk|notice|barber|all|-|36x28|card|showcard|-|WHO WILL WIN THE BALL GAME?|Do not ask him while he shaves your neck.|-|-
bar_password|notice|speakeasy bar|all|before=1933-12-05|28x20|card|typewriter|-|WE SERVE ONLY TEA|If a policeman asks, it is tea. If he wants some, it is still tea.|-|-
bar_legal|hand|bar speakeasy|joplin|from=1933-04-07 before=1933-10|42x30|card|hand|-|THE BEER IS LEGAL|You can stop whispering.|-|-
mine_days|notice|mine|joplin|-|50x70|blackboard|chalk|-|DAYS WITHOUT AN ACCIDENT|4|-|the number has been wiped off and written again many times; no joke
newspaper_desk|hand|newspaper|all|-|28x20|card|typewriter|-|SPELL THE NAME RIGHT|even if everything else is wrong.|The City Desk|-
pool_rules|notice|pool|all|-|36x50|card|gothic|-|NO GAMBLING|The loser buys the winner a hat. Hats are ten dollars.|-|-
`);
