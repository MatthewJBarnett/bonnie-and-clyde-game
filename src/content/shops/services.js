import {rows} from './_kit.js';
// hours: game time it takes. effect: see the document. crime: a lawman watching would object.
export default rows('service','service:',['id','name:text','price','hours','effect:kv','desc:text'],`
haircut|Haircut|.35|.5|look=barbered recognised=-.15 rumour=.3 days=4|Everybody pays what they owe in this shop. You leave lighter by thirty-five cents and, if you have ears, heavier by a rumour.
shave|Shave, hot towel|.15|.3|focus=.3 rumour=.2|Fifteen cents and ten minutes with a razor at your throat, for relaxation.
beard_off|Shave it all off|.25|.4|recognised=-.25 days=6|The posters show the moustache.
shoeshine|Shoe shine|.05|.1|rumour=.2|He sees shoes all day, and who is wearing the same pair as last Friday.
room_night|Room for the night|.50|8|sleep=.7 heal=35|A bed, a bowl and a jug, and a wall you can hear the next room's opinions through.
room_good|Good room, with bath|2.00|8|sleep=1 heal=60 focus=.5|Hot water out of a pipe. She stays in it until it is not.
suite_night|The bridal suite|6.50|8|sleep=1 heal=70 focus=1 noticed=.1|Two rooms, a telephone and a bowl of wax fruit. Desk clerks remember who took it.
cabin_night|Cabin, with garage|1.00|8|sleep=.8 heal=45 hide_car=1 noticed=.05|A brick box, a door straight into the garage, and a manager who counts chicken dinners.
cot_night|Cot in the back|.25|7|sleep=.5 heal=20|Between the flour and the mop. It is out of the wind.
sleep_free|A place on the floor|0|7|sleep=.5 heal=20 opinion=1|They will not take money. Do not press it on them.
bath_public|Bath and towel|.25|.6|wash=1 heal=8 noticed=-.1|Blood, dust and three counties, down one drain.
bath_spring|The hot baths|1.10|1.5|wash=1 heal=70 focus=.6 stamina=1 limp=-.5|A hundred and four degrees, straight out of the mountain. As near as Ola can get you to heaven on a dollar ten.
massage|Rub-down|.75|.7|heal=20 stamina=1|You are carrying that neck like it is full of money.
picture_show|Picture show|.25|2|focus=.5 lie_low=2 news=1|A cartoon, a feature, and a newsreel you may want to sit low for.
picture_balcony|Balcony seat|.15|2|focus=.4 lie_low=2.5|The dark end. Whole courtships have been conducted there, and one arrest.
dance_ticket|One dance|.10|.05|rumour=.35|A nickel to the house, a nickel to Dixie, and the shoes come out of hers.
dance_night|In at the door|.25|1|focus=.6 dance=1|A fiddle, a floor, and a moth-eaten string of electric bulbs.
boat_hour|Rowing boat, by the hour|.15|1|fish=1 lie_low=1|If you drown, it is the full day.
ferry|Across the water, no lights|2.50|.6|cross=1 lie_low=1.5|Remy does not ask what is in the car. He asks what it weighs.
phone_local|Telephone, local|.05|.05|call=1|Somebody on the exchange is knitting and can hear every word.
phone_long|Telephone, long distance|.40|.1|call=2|Three minutes. The last one costs the same as the others and goes faster.
telegram|Telegram, ten words|.30|.1|call=1 false_trail=.2|ARRIVED SAFE STOP. Hamer reads these.
letter|Post a letter|.03|.05|post=1|Two cents until July of '32.
sleeper_ticket|Ticket to the end of the line|3.60|2|travel=rail lie_low=1|Any station the line goes to. Sit on the side away from the platform.
ticket_false|Two tickets, never used|7.20|.2|false_trail=.6|Buy them loudly. Ask twice which platform. Then go out by the baggage door.
press_suit|Suit pressed|.35|.4|wash=.7 look=pressed|Sit behind the curtain in your shirt and hope it is a quiet half hour.
alterations|Taken in at the shoulder|2.00|24|look=fitted hide=pistol|Mr. Lindqvist allows an inch on the left side. He does not say for what.
resole|New soles|1.00|2|stamina=.1 days=30|Leather heel and toe. The old ones go in the stove.
portrait|Photograph made|1.50|.5|poems=1 photo=1|Hold still. Look like yourself. No, like the self your mother has on the piano.
checkup|See the doctor|2.00|.4|heal=25 diagnose=1|What did you do to it? And what did you do to it after that?
doctor_quiet|Wounds dressed, no questions|6.00|1.5|heal=100 bleed=1 wound=1|On a billiard table, after dark, by a man who used to be a surgeon until ten in the morning.
bullet_out|Bullet taken out|15.00|3|heal=100 wound=2 limb=1|You may keep it. Most people do, and then wonder why.
charity_ward|Charity ward|0|5|heal=60 report=.35|Dr. Voss will treat anyone. The county will write down who.
limb_brace|Leg brace fitted|9.50|2|limp=-.3|Steel and leather. Helps with stairs, though not with vanity.
fuel_gallon|Gasoline, the gallon|.18|.02|fuel=.17|Fill her, check her, wipe her.
oil_change|Oil and grease|1.25|.5|repair=.1 power=1.01 days=14|Clyde would rather do it himself, and stands there while they do it, which is worse.
wash_car|Car washed|.75|.4|recognised_car=-.1|The dust of four states told a story, and now it does not.
repair_light|Bodywork and tuning|6.00|2|repair=.35|Glass, wing, bearings. She sounds like herself again.
repair_heavy|Full repair|22.00|7|repair=1|That is not a knock. That is a man in there with a hammer.
bullet_holes|Holes filled and rubbed down|3.50|2|holes=1 recognised_car=-.2|Lead, a file and no conversation. Otto counts them and does not say the number.
tyre_fit|Tyre fitted|.35|.3|tyres=1|Bring the tyre. Thirty-five cents is for the swearing.
repaint|Repaint|25.00|18|paint=1 recognised_car=-1|Three coats. Ready tomorrow, and a different car.
repaint_quick|One coat, tonight|11.00|4|paint=1 recognised_car=-.6 days=5|You will leave thumbprints in it until Thursday.
plates_fitted|Plates changed|3.75|.2|plate=1|Two screws. He has a drawer of them and picks a nice state for you.
strip_car|Sell the car, no papers|0|.5|sells=car|He does not buy cars. He buys doors, wheels, an engine and a radio that happen to have arrived together.
store_car|Garage, by the day|.50|.1|store=1|Under a sheet, at the back, behind a hearse.
lend_wreck|Buy a runner|45.00|.3|car=ford_model_t|It goes. That is the whole of what is being sold.
fit_part|Fitting|1.50|.5|fit=1|The part is yours. The skinned knuckles are his.
hide_compartment|False floor, fitted|18.00|10|hide=3 search=-.7|Under the back seat. Three rifles, or a hundred jars, or one thin man for a short while.
pawn_loan|Loan on your goods|0|.1|loan=.6 days=30|Six tenths of what he would pay, and it is still here in a month. He gives loans, not lectures.
appraise|What is it worth?|.50|.1|appraise=1|He weighs it, he looks at it, he looks at you.
forget_face|One face, forgotten|.50|.05|witness=-1|Fifty cents a face. Couples a dollar. He has never once been asked to remember one.
rumour|Stand somebody a drink|.50|.3|rumour=1 opinion=1|It is not the drink. It is that you sat down for it.
target_range|Twenty-five shots|.25|.3|practice=.05|Out behind the store, at a stove with a face painted on it.
fair_game|Three balls, one bottle|.10|.05|game=1|It is not nailed down. It is glued. There is a difference.
bet_window|Two-dollar window|2.00|.3|bet=1|Horses in the afternoon, motor cars at dusk, and something with greyhounds that nobody will explain.
plane_hop|Once round the field|1.50|.3|focus=.4 fly=1|You will see the whole county, and it will see you.
plane_out|Out, tonight, low|35.00|2|travel=air heat=-1|To any other airfield. She flies if you talk nice to her. The plane too.
parachute_leaflets|Leaflets dropped|6.00|1|false_trail=.4 fame=2|Four hundred, over any town. Say whatever you like. People believe paper from the sky.
newspaper_ad|Notice in the paper|1.50|.2|false_trail=.35 message=1|"Peaches for sale, north road, Thursday." Somebody will know what it means. It should not be Hamer.
newspaper_letter|Letter to the editor|.03|.2|sympathy=1 fame=2|Bonnie has corrections.
file_room|An hour in the file room|1.00|1|heat_info=1|Yellow drawers. Yours is quite full.
records_room|Records, over the counter|.50|.5|plan=1|Plats, deeds and floor plans. Banks have to file them too.
lawyer|An hour of a lawyer|12.00|1|jailtime=-.2|He says to say nothing. That is the first thing. The second thing is the bill.
bail|Bail, for somebody|50.00|.5|free=1|Cash. The clerk counts it with his lips moving.
fine_paid|Pay a fine|14.00|.2|heat=-.5|Fourteen dollars and costs. The costs is the food.
burial|A box, a plot and a stone|20.00|3|sympathy=3 opinion=6|With the right name on it. The county gives a number.
flowers_sent|Flowers, no card|3.00|.1|sympathy=2 opinion=5|To anyone. They will know. Sometimes that is the trouble with it.
plate|The collection plate|1.00|.3|sympathy=.5 opinion=2|Any amount. Pastor Greer knows the name of every penny.
confession|Sit a while at the back|0|1|focus=.8 lie_low=1|Nobody asks. It is the only room in the county where nobody asks.
wash_clothes|Washing done|.30|10|wash=1 blood=1|This one, blood. This one, lipstick. This one, blood and lipstick.
mend_clothes|Coat mended|.40|2|look=mended|Two holes, front and back. Emma does not ask, and does not look up, either.
quack_reading|Your fortune, in tea leaves|.25|.2|rumour=.2 focus=.1|She sees a journey. In this country, this year, she has not been wrong yet.
grind|Corn ground|.10|.5|swap=corn_bushel:cornmeal|He keeps a tenth. His thumb keeps another.
load_shells|Shells loaded, the box|.55|1|swap=ammo_shell|Bring the empties. Half the price and twice the smoke.
gun_shorten|Barrel taken down|4.00|.7|swap=shotgun:sawed_off|A hacksaw and a rat-tail file. "For snakes," says everyone, "in the car."
gun_browning|The Barrow job|40.00|8|mod=bar_cutdown|Take the Browning in one side of the shed on Monday and a shorter, worse-tempered one out of the other on Tuesday.
cards_table|Seat at the table|5.00|1|game=poker|Table stakes. The man on your left is somebody's cousin.
cards_big|The big game|50.00|3|game=poker stakes=50|Cattle, oil, and one judge. No one has introduced himself.
dice_corner|Against the wall|1.00|.2|game=dice|A blanket, two dice and a boy looking the other way for a living.
pool_table|Table, by the hour|.20|.5|focus=.2 rumour=.3|The cues are straight, or were.
union_box|The strike box|1.00|.1|opinion=3 sympathy=1|A cigar box with a slot. It buys beans.
radio_song|A song, for somebody|1.00|.2|message=1 focus=.1|"For B., from C., wherever the road is." They cannot say more, and Hamer listens too.
powder_deal|Mine powder, off the books|15.00|.5|gives=dynamite:10|Ten sticks that fell off a wagon. Fresh ones. Fresher.
`);
