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
medicine|rob:dallas_hospital rob:platte_doctor|36|Stolen medicine
bills|bank|48|Stolen bank bills whose numbers are on a list
plate|rob:gibsland_church rob:west_dallas_church rob:boise_church rob:revival_tent|40|A stolen church collection
ledger|books|72|A burned bank ledger
hostage|free|48|A hostage who was let go
basket|gift:food|40|A plate that held a gift of food
guard|guard|200|A guard who was hired after the robberies
`);
const SITUATIONS=situations(`
kitchen_dallas|need:dallas|200|FREE SOUP ON ELM STREET|The churches of the city have opened a kitchen together. Soup is served from eleven o'clock until it is gone.
kitchen_west|need:west_dallas|200|EAGLE FORD CHAPEL FEEDS ALL COMERS|Three congregations have sent flour by wagon. Bread is given out every day at noon.
kitchen_joplin|need:joplin|200|UNION LOCAL OPENS ITS KITCHEN|Any family that has lost its wages can have beans, bread and coffee at the union hall.
kitchen_gibsland|need:gibsland|200|BURIAL CLUB OPENS A KITCHEN|The burial club at Mount Zion has voted to spend its savings on food for families without work.
kitchen_boise|need:boise_city|200|RED CROSS CAR REACHES CIMARRON COUNTY|One boxcar of flour and one of coal have arrived with a nurse. Families in need can sign for a share at the depot.
kitchen_kilgore|need:kilgore|200|OIL MEN PASS THE HAT|Workers on two shifts have raised seven hundred dollars for families in trouble.
kitchen_roads|need:roads|200|STORES GIVE A WEEK'S CREDIT|Three stores along the state line will let any known customer buy food on credit until the first of the month.
fear_city|fear:dallas|220|MERCHANTS HIRE NIGHT WATCHMEN|Eleven stores have hired watchmen together after the recent crimes. The men are paid to the end of the month.
fear_joplin|fear:joplin|220|CITIZENS DRILL WITH SHOTGUNS|Twenty-six men of the citizens' committee drilled behind the depot last night. They will patrol the streets after dark.
fear_country|fear:gibsland|220|LANTERNS ORDERED FOR PARISH ROADS|Householders are asked to keep a light burning until midnight. The feed store is selling lamp oil at cost.
fear_plains|fear:boise_city|220|COUNTY SWEARS IN SIX DEPUTIES|Six more deputies will patrol the county after the recent crimes. They have one badge between them.
mail_order|owner:any|300|MAIL ORDER HOUSE DOUBLES ITS WAGONS|Where a store has closed, the wagon now brings catalogue goods to the door on Tuesdays. Cash with order.
blood_dallas|blood:dallas|140|STREETS EMPTY BY EIGHT|People are staying home after dark because of the killings. Picture houses report half their seats unsold, and the coroner has asked for a second clerk.
blood_joplin|blood:joplin|140|NO MAN WALKS HOME ALONE|After the killings, the shifts at the mine walk home together with a lamp. The undertakers of three towns are sharing their lumber.
blood_gibsland|blood:gibsland|140|CHURCHES OPEN ALL NIGHT|Anyone who is afraid to sleep alone may spend the night in a church. Bring a blanket.
blood_boise|blood:boise_city|140|FARMS TO RING EACH OTHER AT NINE|Every farm on the line will ring its neighbor at nine each night. If nobody answers, somebody will go over. Two farms did not answer this week.
blood_west|blood:west_dallas|140|COFFINS ON CREDIT AT EAGLE FORD|So many people have been killed that the chapel is building coffins itself. The pastor asks for planks of any length.
blood_kilgore|blood:kilgore|140|NIGHT SHIFT ASKS FOR LIGHTS|After the killings, drillers refuse to cross the yard in the dark. Forty lamps have been ordered from Dallas.
blood_roads|blood:roads|140|TRUCKERS TRAVEL IN PAIRS|Drivers no longer travel alone since the killings. Two diners have moved their stools away from the windows.
care_dallas|care:dallas|170|DALLAS SHOPS KEEP LESS CASH|Because of the robberies, shops on Elm Street keep only an hour's takings. The Merchants Bank sends its cash away at noon, by a different door each day.
care_joplin|care:joplin|170|MINE TO PAY BY CHECK|The company will keep no more cash at the mine after the robberies. The union complains that stores will not take checks.
care_gibsland|care:gibsland|170|STORE TILLS TO HOLD TEN DOLLARS|After the robberies, shopkeepers are sending the rest of their money to Shreveport every day with the egg man.
care_boise|care:boise_city|170|TRADE GOES BACK TO EGGS|There is so little cash left in the county that people pay with eggs. The barber has accepted a goat.
care_west|care:west_dallas|170|GRAPEVINE SHOPS HIDE THEIR MONEY|After the robberies, shopkeepers no longer keep cash in the till. They will not say where it is.
care_kilgore|care:kilgore|170|PAY WAGON CHANGES ITS DAY|The oil field payroll now comes on a different day each week. The numbers of all large bills are written down before they are paid out.
care_roads|care:roads|170|EXACT CHANGE ONLY AT GAS STATIONS|Stations along the state line empty their tills three times a day because of the robberies.
insurance|fear:any|400|ROBBERY INSURANCE NOW SOLD BY THE WEEK|A Kansas City firm offers small merchants insurance against robbery at forty cents a week. Its agent says that he has never sold so much.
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
 floorHours:3,people:3,standMin:72,standMax:144,standFast:3,robEvery:60,robAfter:36,darkMost:0.5,darkHours:12,priceCap:125}),
// What people say within earshot, by what the district is known for. They know what has happened, never who. Short: they are passing.
rec('voice','blood',{lines:["Lock the door, and put a chair under the handle. They still haven't caught the killers.","That's the third funeral on this street this month.","Don't stand at the window. Mr. Yancey was shot through his.","Walk home with me, please. I don't want to be out here alone.","The store has run out of black ribbon. There have been too many funerals.","I make my children come home before dark now.","We bought a dog, so that we'd hear if somebody came to the house.","Two of those houses are empty. The people in them were killed.","Somebody dropped a cup in the cafe today, and everybody got under the tables.","I heard shots again last night. I didn't sleep.","The police have asked everybody on this street, and nobody knows anything.","My sister wants us to move to another town until it's safe."]}),
rec('voice','care',{lines:["I can't change a five, ma'am. We don't keep cash here since the robberies.","He pays us on a different day every week now, so that the robbers can't plan for it.","I keep my money in my shoe since the robberies.","They checked the number on my five-dollar bill against a list of stolen ones.","The bank sends its money to Dallas at noon now. They hid it in a hearse today.","There's a sign on the till that says it's empty. They got tired of being robbed.","My brother-in-law got a job as a guard at the store. They've hired two.","You can pay me in eggs, if you have no cash.","There's no use robbing a shop here now. They all send their money away by noon.","The store closes at five now, so that the owner isn't there alone after dark.","They've put iron bars on the drugstore window.","I don't carry any money with me now. It isn't safe."]}),
rec('voice','need',{lines:["They give out free soup at eleven. Go at half past ten, or it'll be gone.","She had to sell her bed to buy food.","We could take their boy in for a while. They can't feed him.","I told her that I'd baked too much bread. She wouldn't have taken it otherwise.","He lost his job, and he hasn't told his wife. He leaves the house every morning as if he were going to work.","They haven't been paid since the robbery, and the store won't give them more credit.","They're eating once a day, and the children go first.","He's selling his tools. How will he work without them?","The landlord wants them out by Friday.","I left a sack of flour at their door. Don't tell them it was me.","She's stopped sending the children to school. They have no shoes.","They've turned the lamps off to save oil. I see them sitting in the dark."]}),
rec('voice','glad',{lines:["She's opened her own shop. Somebody gave her the money for it.","A stranger gave them money and walked off before they could say thank you.","They've paid off everything they owed at the store. Somebody helped them.","Somebody helped that family, and now they're giving food to their neighbors.","The children next door have new shoes. You should have seen them run!","Somebody paid the doctor for her, and she's walking again.","He's working again, and he's paid us back already.","There was meat on their table yesterday, for the first time since winter.","They were going to lose the house, but somebody paid the bank.","She was singing when I went past. I haven't heard that for a long time.","They've asked us all to supper on Saturday. They want to say thank you.","The roof's been mended at last. Somebody gave them the money."]}),
...AREAS,...PLACES,...HOUSES,...TRACES,...SITUATIONS];
