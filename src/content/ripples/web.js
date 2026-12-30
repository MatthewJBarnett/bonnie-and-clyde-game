// The web: seven districts, the places money moves through, the families who live on it, and the things that travel. Numbers are used by _web.js and BCRippleWeb.cpp alike.
import {rec,areas,houses,traces,situations} from './_kit.js';
import balance from '../shops/dallas.js';import joplin from '../shops/ozarks.js';import bayou from '../shops/louisiana.js';import plains from '../shops/plains.js';import texas from '../shops/texas.js';import west from '../shops/west_dallas.js';
const SHOPS=Object.fromEntries([balance,joplin,bayou,plains,texas,west].flat().filter(s=>s.record==='place').map(s=>[s.id,s]));
const AREAS=areas(`
dallas|Dallas|60|dallas_bank dallas_station dallas_hotel dallas_cafe dallas_paper dallas_theatre dallas_guns dallas_tailor dallas_garage dallas_speakeasy dallas_pawn dallas_hospital dallas_court dallas_jazz dallas_barber dallas_market dallas_boxing dallas_mansion white_rock love_field|dallas_cafe dallas_market dallas_theatre|dallas_garage barrow_station|dallas_hospital west_dallas_store|dallas_guns west_dallas_scrap
west_dallas|West Dallas and Grapevine|14|west_dallas_store west_dallas_church west_dallas_scrap barrow_station hoover_camp cement_works grapevine_store grapevine_bank cattle_ranch|west_dallas_store grapevine_store|barrow_station grapevine_store|west_dallas_store dallas_hospital|grapevine_store dallas_guns
joplin|Joplin|30|joplin_bank joplin_jeweler joplin_station joplin_saloon commerce_garage platte_doctor platte_store red_crown commerce_mine joplin_quarry iowa_farm|platte_store red_crown joplin_saloon|commerce_garage platte_store|platte_doctor platte_store|grapevine_store dallas_guns
gibsland|Gibsland and the river|12|gibsland_bank gibsland_cafe gibsland_store gibsland_church shreveport_docks shreveport_fence lumber_mill plantation_house|gibsland_cafe gibsland_store|gibsland_store kilgore_field|gibsland_store dallas_hospital|shreveport_fence gibsland_store
boise_city|Boise City and the plains|10|boise_bank boise_store boise_hotel boise_church relief_camp kansas_grain kansas_racetrack enid_airfield radio_mast|boise_store kansas_racetrack boise_hotel|boise_store enid_airfield|relief_camp boise_store|grapevine_store dallas_guns
kilgore|Kilgore and the bottoms|20|kilgore_bank kilgore_saloon kilgore_field huntsville_diner juke_joint cotton_gin revival_tent|huntsville_diner kilgore_saloon juke_joint|kilgore_field dallas_garage|dallas_hospital gibsland_store|shreveport_fence dallas_guns
roads|The Red River roads|10|drive_diner state_line_store stringtown_dance hot_springs fayetteville_store|drive_diner state_line_store fayetteville_store|state_line_store fayetteville_store|fayetteville_store platte_doctor|grapevine_store dallas_guns
`);
// Whose Friday lies in the safe, and who is covered by somebody else's money. Deposits are insured from 1 January 1934 on; before that a robbed bank is the savers' loss.
const PAYROLL='commerce_mine cement_works lumber_mill kilgore_field cotton_gin joplin_quarry shreveport_docks'.split(' '),INSURED='dallas_bank dallas_station dallas_hotel dallas_theatre dallas_mansion joplin_bank joplin_station joplin_jeweler kilgore_bank shreveport_docks hot_springs'.split(' ');
const mid=a=>a?(a[0]+a[1])/2:0,worth=s=>Math.round(mid(s?.till)+mid(s?.office)+mid(s?.vault));
const PLACES=AREAS.flatMap(a=>a.places.map(p=>{const s=SHOPS[p];return rec('place',p,{area:a.key,value:worth(s?.robbery),cooldown:s?.robbery?.cooldown||0,bank:s?.use==='bank',keeper:s?.keeper||'',insured:INSURED.includes(p),payroll:PAYROLL.includes(p)})}));
const HOUSES=houses(`
ames|Ames|dallas|dallas_station|Wendell Ames|drives the ice wagon|dallas_station|dallas_market|dallas_bank
boatright|Boatright|dallas|dallas_hotel|Homer Boatright|night clerk|dallas_hotel|dallas_cafe||thin
vance|Vance|dallas|dallas_court|Theodore Vance|teller, third window|dallas_bank|dallas_market|dallas_bank|thin
kessler|Kessler|dallas|dallas_tailor|Edna Kessler|seamstress|dallas_tailor|dallas_cafe|dallas_bank
nance|Nance|west_dallas|west_dallas_store|Elbert Nance|sack loader|cement_works|west_dallas_store||thin
quarles|Quarles|west_dallas|west_dallas_scrap|Lester Quarles|cutter in the scrapyard|west_dallas_scrap|west_dallas_store|
drury|Drury|west_dallas|hoover_camp|Lottie Drury|laundress|dallas_hotel|west_dallas_store||thin
ashlock|Ashlock|west_dallas|grapevine_store|Dwight Ashlock|cotton and eggs|grapevine_store|grapevine_store|grapevine_bank|thin
sallee|Sallee|west_dallas|cattle_ranch|Irvin Sallee|ranch hand|cattle_ranch|grapevine_store|grapevine_bank
hruska|Hruska|joplin|red_crown|Anton Hruska|miner|commerce_mine|platte_store|joplin_bank|thin
corrigan|Corrigan|joplin|joplin_station|Tom Corrigan|hoist man|commerce_mine|platte_doctor|
boggs|Boggs|joplin|joplin_quarry|Thurman Boggs|powder man|joplin_quarry|platte_store|joplin_bank
strand|Strand|joplin|joplin_jeweler|Ida Strand|bookkeeper|joplin_jeweler|platte_doctor|joplin_bank|thin
fontenot|Fontenot|gibsland|lumber_mill|Alcide Fontenot|sawyer|lumber_mill|gibsland_store|gibsland_bank|thin
merriwether|Merriwether|gibsland|gibsland_church|Otis Merriwether|hauls for the cafe|gibsland_cafe|gibsland_store|
haskew|Haskew|gibsland|gibsland_store|Orrin Haskew|cotton farmer|gibsland_store|gibsland_store|gibsland_bank|thin
landry|Landry|gibsland|shreveport_docks|Theo Landry|docker|shreveport_docks|gibsland_store|
unger|Unger|boise_city|kansas_grain|Peter Unger|wheat farmer|kansas_grain|boise_store|boise_bank|thin
whitcomb|Whitcomb|boise_city|boise_hotel|Edgar Whitcomb|porter at the Crystal|boise_hotel|boise_store|
ebersole|Ebersole|boise_city|kansas_racetrack|Carl Ebersole|fairground hand|kansas_racetrack|boise_store|
maddern|Maddern|kilgore|kilgore_field|Pete Maddern|roughneck|kilgore_field|huntsville_diner|kilgore_bank|thin
inman|Inman|kilgore|kilgore_saloon|Walter Inman|pipeliner|kilgore_field|kilgore_saloon|
gaines|Gaines|kilgore|sharecropper_row|Reuben Gaines|weigher at the gin|cotton_gin|huntsville_diner||thin
tolbert|Tolbert|roads|drive_diner|Ray Tolbert|fry cook|drive_diner|state_line_store||thin
beasley|Beasley|roads|hot_springs|Clara Beasley|linen woman|hot_springs|fayetteville_store|
`);
// What begins it: rob mug kill car free books gift with, after a colon, the sort of place or thing. Hours after the deed at which the thing has got one hand further.
const TRACES=traces(`
watch|mug rob:joplin_jeweler rob:dallas_pawn|40 90 260|A pocket watch engraved E.W., 1911
gun|kill sold:gun|70 150|A revolver with a chipped grip
coat|gift:wear|96 200|An overcoat
car|car|30 60|A doctor's Ford
medicine|rob:dallas_hospital rob:platte_doctor|36|What was in the medicine cupboard
bills|bank|48|Bank notes with the numbers in a list
plate|rob:gibsland_church rob:west_dallas_church rob:boise_church rob:revival_tent|40|The collection
ledger|books|72|A ledger that is not there any more
hostage|free|48|A story about being let go
basket|gift:food|40|A pie plate
guard|guard|200|A man hired to stand at a door
`);
const SITUATIONS=situations(`
kitchen_dallas|need:dallas|200|SOUP KITCHEN OPENS ON ELM STREET|The churches of the city, which agree on nothing else, have agreed on soup. It is ladled from eleven until it is gone.
kitchen_west|need:west_dallas|200|EAGLE FORD CHAPEL FEEDS ALL COMERS|Flour came by wagon from three congregations. The pastor asks that the wagons be returned.
kitchen_joplin|need:joplin|200|UNION LOCAL OPENS ITS KITCHEN|Beans, bread and coffee at the hall for any family short of a pay envelope. Bosses may come too, if they bring a spoon.
kitchen_gibsland|need:gibsland|200|A SECOND POT AT MOUNT ZION|The burial club has voted to feed people first and bury them after.
kitchen_boise|need:boise_city|200|RED CROSS CAR REACHES CIMARRON COUNTY|One boxcar of flour, one of coal, and a nurse with a list. Families may sign or make a mark.
kitchen_kilgore|need:kilgore|200|OIL MEN PASS THE HAT|Eleven hundred dollars was raised between two shifts for families in trouble. Four hundred of it was in shares, and has been returned with thanks.
kitchen_roads|need:roads|200|STORES ALONG THE LINE GIVE A WEEK ON THE BOOK|Three keepers will let any known customer eat until the first. Nobody has asked them what known means.
fear_city|fear:dallas|220|MERCHANTS SHARE COST OF NIGHT WATCHMEN|Eleven stores have clubbed together. The men are paid to the end of the month, and the committee hopes it will not need another.
fear_joplin|fear:joplin|220|CITIZENS DRILL WITH SHOTGUNS|Twenty-six members of the committee paraded behind the depot. One window was broken, by the committee.
fear_country|fear:gibsland|220|LANTERNS ORDERED FOR PARISH ROADS|Householders are asked to show a light until midnight. The feed store has lamp oil at cost.
fear_plains|fear:boise_city|220|COUNTY SWEARS IN SIX MORE|They have one badge between them, and wear it by turns.
mail_order|owner:any|300|MAIL ORDER HOUSE DOUBLES ITS WAGONS|Where a store has had to close, the catalogue comes to the door on Tuesdays. Everything from hinges to hats, cash with order.
blood_dallas|blood:dallas|140|STREETS EMPTY BY EIGHT|The picture houses report half their seats unsold after dark. Lamp oil, padlocks and dogs are in short supply. The coroner has asked the county for a second clerk.
blood_joplin|blood:joplin|140|NO MAN WALKS HOME ALONE|The shifts now go down the hill together with a lamp in front. The undertakers of three towns have pooled their lumber.
blood_gibsland|blood:gibsland|140|CHURCHES OPEN ALL NIGHT|So that nobody need sit up by themselves. Bring a blanket and, if you have one, a dog.
blood_boise|blood:boise_city|140|FARMS ON ONE LINE TO RING EACH OTHER AT NINE|A bell not answered means that somebody goes over with a lantern. Two bells were not answered this week.
blood_west|blood:west_dallas|140|COFFINS ON CREDIT AT EAGLE FORD|The scrapyard has given the nails. The pastor asks for planks of any length.
blood_kilgore|blood:kilgore|140|NIGHT SHIFT ASKS FOR LIGHTS|Drillers will not cross the yard in the dark. Forty lamps have been ordered from Dallas, and a priest.
blood_roads|blood:roads|140|TRUCKERS TRAVEL IN PAIRS|Two diners have taken the stools away from the window. The coffee is brought to the back.
care_dallas|care:dallas|170|DALLAS LEARNS TO WRITE A CHEQUE|Shops on Elm Street no longer keep more than an hour's takings. First Republic sends its cash away at noon, by a different door each day.
care_joplin|care:joplin|170|MINE TO PAY BY CHEQUE|The union says a cheque cannot be eaten. The company says neither can it be carried off by four men with shotguns.
care_gibsland|care:gibsland|170|STORE TILLS TO HOLD TEN DOLLARS|The rest goes to Shreveport with the egg man, who has been sworn in.
care_boise|care:boise_city|170|TRADE GOES BACK TO EGGS|There is so little coin left in the county that the barber has taken a goat.
care_west|care:west_dallas|170|GRAPEVINE KEEPS ITS MONEY ELSEWHERE|Nobody will say where. Several people have been seen digging.
care_kilgore|care:kilgore|170|PAY WAGON CHANGES ITS DAY|It came on a Tuesday, then on a Saturday, and once as a laundry van. The numbers of all large notes are now written down.
care_roads|care:roads|170|EXACT CHANGE ONLY, SAY PUMPS|Stations along the line empty the till at every meal. A sign at one of them asks robbers to come after lunch.
insurance|fear:any|400|ROBBERY INSURANCE NOW SOLD BY THE WEEK|A Kansas City firm offers small merchants cover at forty cents. Its agent has had a good season and is not ashamed of it.
`);
export default [rec('tuning','web',{
 // places: share of the missing money that comes back in a day, plain and insured; days on the floor before somebody else takes over
 heal:0.10,healInsured:0.17,hit:0.85,hitInsured:0.55,low:0.25,lowDays:5,fresh:0.62,ownerMin:60,ownerMax:120,
 // families: a day's bread, what the shock of a lost Friday or a lost bank book costs
 bread:0.10,wage:1.5,friday:0.62,thin:1.5,savings:0.42,creditGives:0.035,creditCosts:0.015,creditFrom:0.35,relief:0.03,reliefBelow:0.3,mend:0.035,joy:0.012,
 short:0.62,owing:0.4,gone:0.24,well:0.85,lifted:1.15,liftedEnds:1.05,goneAfter:96,goneMax:2,deadMax:2,settleMin:300,settleMax:460,kinMin:190,kinMax:310,quiet:480,
 insuredFrom:16104, // hours: 1 January 1934
 // fear of a district, 0 to 1
 fearRob:0.10,fearKill:0.16,fearKeep:0.86,fearHigh:0.5,fearLow:0.12,needHigh:2,
 // what a district is known for: blood and care, 0 to 1. Care is money that is no longer there: in the bank, in a cheque, in a coat on its way to Dallas
 bloodKill:0.14,bloodKeep:0.9,careRob:0.45,careKeep:0.965,careTown:0.08,careTownKeep:0.94,moodHigh:0.4,careHigh:0.22,moodLow:0.12,moodPull:1.6,housePull:2.2,takePlace:0.5,takeTown:0.35,takeLeast:0.3,
 // returns: minutes of play between two, hours one waits for the players to come by, hours after which nobody would see the link
 firstMinutes:30,pauseMin:50,pauseMax:100,waitHours:12,linkHours:1080,
 // floors: hours a need may be unmet, fewest people to talk to in a district, hours between two refilled safes, hours before a safe can be refilled,
 // share of a district that may be shut at once, and the hours a door stays shut before that counts
 floorHours:3,people:3,standMin:72,standMax:144,standFast:3,robEvery:60,robAfter:36,darkMost:0.5,darkHours:12,priceCap:125,
 // missions set the prices here
 priceHeld:'boise_store west_dallas_store drive_diner platte_store grapevine_store joplin_saloon ozark_still dallas_pawn dallas_barber'.split(' ')}),
// What people say within earshot, by what the district is known for. They know what has happened, never who. Short: they are passing.
rec('voice','blood',{lines:['Bar it, and put the chair under it.','That\'s the third wreath on this street. I have stopped taking my hat off, my arm was tired.','Don\'t stand at the window. Mr. Yancey stood at the window.','I walked home behind a stranger last night. He ran. I ran. We were both so ashamed.','Say good night properly. Say it.','They\'ve run out of black ribbon at the store. They are dyeing it.','I count them when they come home. I count them twice.','My dog looks at the door now before he looks at me.','I used to know who lived in every one of those houses.','Nobody laughs in the cafe. Someone dropped a cup, and four men were under the tables.']}),
rec('voice','care',{lines:['No, ma\'am, I can\'t break a five. Nobody can break a five.','I write it down now. It\'s in the book. They can\'t steal the book.','He pays me on a Monday, or a Thursday, he won\'t say. He whispers it.','I keep it in my shoe. I am a dollar taller on that side.','They read the numbers off a list before they\'ll take a bill. For a pie!','The bank closed its curtain at noon, and a hearse drove off with the money. I saw it. Nobody took their hat off.','There\'s a sign on the till. "Empty." There\'s a lock on it, too.','My brother-in-law is a guard now. He guards the other guard.','I\'ll take eggs. I\'ll take anything that clucks.','Used to be you could rob a man here in an afternoon. Now he has to go and fetch it.']}),
rec('voice','need',{lines:['They put the soup on at eleven. Go at half past ten, and don\'t look as if you hurried.','She sold the bed. She says the floor is better for the back.','We could take the boy in. We\'ve taken in two, and it\'s the same soup.','It isn\'t charity, it\'s only too much bread. That\'s what I told her, and she let me lie.','He goes off to work every morning. There isn\'t any work. He goes off to it.','The Fridays are the worst. You still listen for the whistle.']}),
rec('voice','glad',{lines:['She\'s got a sign up. With her NAME on it.','Somebody gave them the money. Just gave it. Walked off before it was counted.','I heard singing out of that house. I stood there like a fool.','Three families are eating off that one good turn, if you follow it round.','You do somebody a kindness and it goes off down the road like a loose wheel.']}),
...AREAS,...PLACES,...HOUSES,...TRACES,...SITUATIONS];
