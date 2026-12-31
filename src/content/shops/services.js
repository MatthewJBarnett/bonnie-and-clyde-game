import {rows} from './_kit.js';
// hours: game time it takes. effect: see the document. crime: a lawman watching would object.
export default rows('service','service:',['id','name:text','price','hours','effect:kv','desc:text'],`
haircut|Haircut|.35|.5|look=barbered recognised=-.15 rumour=.3 days=4|You look different, so people recognize you less easily. The barber may also tell you some news.
shave|Shave, hot towel|.15|.3|focus=.3 rumour=.2|Relaxes you, and the barber may tell you some news.
beard_off|Shave it all off|.25|.4|recognised=-.25 days=6|The posters show you with a moustache, so people recognize you less easily without one.
shoeshine|Shoe shine|.05|.1|rumour=.2|The boy sees everybody who walks past and may tell you some news.
room_night|Room for the night|.50|8|sleep=.7 heal=35|A bed, a bowl and a jug of water. You recover some health.
room_good|Good room, with bath|2.00|8|sleep=1 heal=60 focus=.5|A better bed and a hot bath. You recover more health.
suite_night|The bridal suite|6.50|8|sleep=1 heal=70 focus=1 noticed=.1|The best rooms in the house. You recover the most health, but the desk clerk will remember you.
cabin_night|Cabin, with garage|1.00|8|sleep=.8 heal=45 hide_car=1 noticed=.05|A cabin with its own garage, so nobody can see your car. The manager may notice how many of you there are.
cot_night|Cot in the back|.25|7|sleep=.5 heal=20|A bed in the back room of a store. Cheap and dry.
sleep_free|A place on the floor|0|7|sleep=.5 heal=20 opinion=1|These people let you sleep in their house and will not take any money.
bath_public|Bath and towel|.25|.6|wash=1 heal=8 noticed=-.1|Washes off blood and dust, so that people do not stare at you.
bath_spring|The hot baths|1.10|1.5|wash=1 heal=70 focus=.6 stamina=1 limp=-.5|Hot water from the mountain. It heals you and helps an injured leg.
massage|Rub-down|.75|.7|heal=20 stamina=1|Relaxes your muscles, so that you can run longer.
picture_show|Picture show|.25|2|focus=.5 lie_low=2 news=1|A cartoon, a newsreel and a movie. Nobody looks for you in the dark.
picture_balcony|Balcony seat|.15|2|focus=.4 lie_low=2.5|Cheaper seats in the darkest part of the theater. A good place to hide.
dance_ticket|One dance|.10|.05|rumour=.35|One dance with Dixie. She may tell you some news.
dance_night|In at the door|.25|1|focus=.6 dance=1|Music and dancing all evening.
boat_hour|Rowing boat, by the hour|.15|1|fish=1 lie_low=1|You can fish from the boat, and nobody will look for you on the lake.
ferry|Across the water, no lights|2.50|.6|cross=1 lie_low=1.5|Remy takes you and your car across the river at night. The police cannot follow you.
phone_local|Telephone, local|.05|.05|call=1|A call in the same town. The operator can hear what you say.
phone_long|Telephone, long distance|.40|.1|call=2|A call of three minutes to another town.
telegram|Telegram, ten words|.30|.1|call=1 false_trail=.2|Ten words to anywhere. The police read telegrams, so you can also send them the wrong way.
letter|Post a letter|.03|.05|post=1|Send a letter to your family, or to a newspaper.
sleeper_ticket|Ticket to the end of the line|3.60|2|travel=rail lie_low=1|Travel to any station on the line. Few policemen check the trains.
ticket_false|Two tickets, never used|7.20|.2|false_trail=.6|Buy two tickets and let everybody see it, but do not get on the train. The police will search the wrong place.
press_suit|Suit pressed|.35|.4|wash=.7 look=pressed|Your suit looks clean and smart again.
alterations|Taken in at the shoulder|2.00|24|look=fitted hide=pistol|The tailor makes room for a pistol under your left arm, so that nobody can see it.
resole|New soles|1.00|2|stamina=.1 days=30|New soles for your shoes. You get tired less quickly.
portrait|Your photograph taken|1.50|.5|poems=1 photo=1|A photograph of you, to send to your family.
checkup|See the doctor|2.00|.4|heal=25 diagnose=1|The doctor finds out what is wrong with you and treats small wounds.
doctor_quiet|Wounds dressed, no questions|6.00|1.5|heal=100 bleed=1 wound=1|Heals you completely, and the doctor does not tell the police.
bullet_out|Bullet taken out|15.00|3|heal=100 wound=2 limb=1|The doctor takes the bullet out and heals the worst wounds.
charity_ward|Charity ward|0|5|heal=60 report=.35|Free treatment. But the hospital writes down your name, and the police may see it.
limb_brace|Leg brace fitted|9.50|2|limp=-.3|A metal support for an injured leg. You limp less.
fuel_gallon|Gasoline, the gallon|.18|.02|fuel=.17|One gallon of gasoline.
oil_change|Oil and grease|1.25|.5|repair=.1 power=1.01 days=14|Keeps the engine in good condition for two weeks.
wash_car|Car washed|.75|.4|recognised_car=-.1|A clean car is harder to recognize.
repair_light|Bodywork and tuning|6.00|2|repair=.35|Repairs the glass, the body and small faults.
repair_heavy|Full repair|22.00|7|repair=1|Repairs everything on the car.
bullet_holes|Holes filled and rubbed down|3.50|2|holes=1 recognised_car=-.2|Fills the bullet holes, so that nobody can see that somebody shot at you.
tyre_fit|Tyre fitted|.35|.3|tyres=1|Puts a tyre on your car. You have to bring the tyre.
repaint|Repaint|25.00|18|paint=1 recognised_car=-1|A new color. Nobody will recognize the car. It takes until tomorrow.
repaint_quick|One coat, tonight|11.00|4|paint=1 recognised_car=-.6 days=5|A thin coat of a new color, ready tonight. It lasts five days.
plates_fitted|Plates changed|3.75|.2|plate=1|Stolen license plates from another state, so that the police look for the wrong car.
strip_car|Sell the car, no papers|0|.5|sells=car|He takes a stolen car apart and sells the pieces. He pays you in cash.
store_car|Garage, by the day|.50|.1|store=1|Hides your car in a garage, by the day.
lend_wreck|Buy a runner|45.00|.3|car=ford_model_t|An old Model T. It is ugly, but it runs.
fit_part|Fitting|1.50|.5|fit=1|He puts a part on your car. You have to bring the part.
hide_compartment|False floor, fitted|18.00|10|hide=3 search=-.7|A hidden space under the back seat for guns or whiskey. The police rarely find it.
pawn_loan|Loan on your goods|0|.1|loan=.6 days=30|He lends you money and keeps your goods. Pay him back within thirty days to get them back.
appraise|What is it worth?|.50|.1|appraise=1|He tells you what your goods are worth.
forget_face|One face, forgotten|.50|.05|witness=-1|Pay the clerk, and he will tell the police that he has never seen you.
rumour|Stand somebody a drink|.50|.3|rumour=1 opinion=1|Buy somebody a drink, and they will tell you what they have heard.
target_range|Twenty-five shots|.25|.3|practice=.05|Twenty-five shots at a target. You learn to aim better.
fair_game|Three balls, one bottle|.10|.05|game=1|Throw three balls and win a prize. The bottle is hard to knock over.
bet_window|Two-dollar window|2.00|.3|bet=1|Bet two dollars on a horse or a car.
plane_hop|Once round the field|1.50|.3|focus=.4 fly=1|A short flight over the county, just for fun.
plane_out|Out, tonight, low|35.00|2|travel=air heat=-1|A night flight to any other airfield. The police cannot follow you.
parachute_leaflets|Leaflets dropped|6.00|1|false_trail=.4 fame=2|A pilot drops four hundred leaflets over a town. You can use them to mislead the police.
newspaper_ad|Notice in the paper|1.50|.2|false_trail=.35 message=1|Send a secret message to your friends, or mislead the police.
newspaper_letter|Letter to the editor|.03|.2|sympathy=1 fame=2|Tell the readers your side of the story.
file_room|An hour in the file room|1.00|1|heat_info=1|Read what the newspaper knows about you, and about the police.
records_room|Records, over the counter|.50|.5|plan=1|Look at the floor plans of buildings. Even banks have to file them here.
lawyer|An hour of a lawyer|12.00|1|jailtime=-.2|A lawyer shortens your time in jail.
bail|Bail, for somebody|50.00|.5|free=1|Pay the court, and somebody gets out of jail.
fine_paid|Pay a fine|14.00|.2|heat=-.5|Pay for a small crime, and the police stop looking for you.
burial|A box, a plot and a stone|20.00|3|sympathy=3 opinion=6|A proper grave with a name on it, for somebody whose family cannot pay.
flowers_sent|Flowers, no card|3.00|.1|sympathy=2 opinion=5|Flowers for a funeral, without your name.
plate|The collection plate|1.00|.3|sympathy=.5 opinion=2|Give money to the church. Pastor Greer uses it for the poor.
confession|Sit a while at the back|0|1|focus=.8 lie_low=1|Sit quietly in the church. The police will not look for you here.
wash_clothes|Washing done|.30|10|wash=1 blood=1|Washes out dirt and blood.
mend_clothes|Coat mended|.40|2|look=mended|Repairs the bullet holes in your coat.
quack_reading|Your fortune, in tea leaves|.25|.2|rumour=.2 focus=.1|She looks at your tea leaves and tells you about your future. She also knows some news.
grind|Corn ground|.10|.5|swap=corn_bushel:cornmeal|He grinds your corn into cornmeal and keeps a tenth of it.
load_shells|Shells loaded, the box|.55|1|swap=ammo_shell|Bring your empty shotgun shells, and he fills them again for half the price.
gun_shorten|Barrel taken down|4.00|.7|swap=shotgun:sawed_off|Cuts your shotgun short, so that it fits under a coat. Illegal.
gun_browning|The Barrow job|40.00|8|mod=bar_cutdown|Makes a Browning rifle shorter and lighter, with a bigger magazine. Ready the next day.
cards_table|Seat at the table|5.00|1|game=poker|A poker game with small stakes.
cards_big|The big game|50.00|3|game=poker stakes=50|A poker game with rich men and very big stakes.
dice_corner|Against the wall|1.00|.2|game=dice|Bet on the dice.
pool_table|Table, by the hour|.20|.5|focus=.2 rumour=.3|Play pool and listen to what the others are saying.
union_box|The strike box|1.00|.1|opinion=3 sympathy=1|Give money to the miners on strike. It buys food for their families.
radio_song|A song, for somebody|1.00|.2|message=1 focus=.1|Send a song over the radio to somebody you know. Frank Hamer listens too.
powder_deal|Mine powder, off the books|15.00|.5|gives=dynamite:10|Ten sticks of stolen dynamite.
`);
