// Balance and catalogue data. Prices in 1932 dollars.
export const HOURS={bank:[9,16],store:[7,20],cafe:[6,23],gunsmith:[8,19],clothing:[8,19],garage:[7,20],jewelry:[9,18],doctor:[0,24],hospital:[0,24],fence:[0,24],speakeasy:[0,24],hotel:[0,24],motel:[0,24],
 train_station:[5,24],theatre:[12,24],newspaper:[7,20],bathhouse:[8,21],church:[6,22],dancehall:[16,24],armory:[0,24],docks:[0,24],still:[0,24],airfield:[7,19],racetrack:[9,22],courthouse:[9,17],grain:[7,19],oilfield:[0,24],mine:[0,24]};
export const KEEPER={bank:['Teller','banker'],store:['Storekeeper','man_town'],cafe:['Counterman','waitress'],gunsmith:['Gunsmith','worker'],clothing:['Tailor','man_town'],garage:['Mechanic','worker'],jewelry:['Jeweler','banker'],
 doctor:['Doctor','doctor'],hospital:['Doctor','doctor'],fence:['The fence','gangster'],speakeasy:['Barkeep','gangster'],hotel:['Desk clerk','man_town'],motel:['Manager','man_town'],train_station:['Ticket agent','man_town'],theatre:['Box office','woman_town'],
 newspaper:['City editor','man_town'],bathhouse:['Attendant','man_town'],church:['Preacher','preacher'],armory:['Quartermaster','guard'],docks:['Dock boss','worker'],still:['Moonshiner','moonshiner'],dancehall:['Barkeep','man_town'],racetrack:['Bookmaker','gangster'],airfield:['Field manager','worker']};
export const GREET={store:['What can I get you folks?','Cash only this year. No more credit.'],cafe:['Sit anywhere. Coffee is fresh.','Pie\'s pecan today.'],gunsmith:['Hunting, or something else?','I sell them. I do not ask.'],clothing:['We can take that in at the shoulder.','A new suit makes a new man.'],
 garage:['She burning oil?','V8? Bring her in.'],doctor:['Sit down. Who did this? No, do not tell me.'],hospital:['Name? Smith again. Very well.'],fence:['Close the door behind you.','I never saw it, you never sold it.'],speakeasy:['Password is money.','Quiet night. Keep it so.'],
 bank:['Good morning. Deposit or withdrawal?'],jewelry:['Something for the lady?'],hotel:['One room? Sign here. Any name will do.'],motel:['Cabin\'s a dollar. Pay before you park.'],train_station:['Where to?'],theatre:['Feature starts on the hour.'],newspaper:['You have a story, or you want one?'],
 bathhouse:['Towels are extra.'],church:['The plate is by the door, friend.'],docks:['You buying or selling?'],still:['Mind the mash. How many jars?'],dancehall:['Lemonade in front, the rest behind.'],racetrack:['Two-dollar window.'],armory:['Restricted area. State your business.'],airfield:['Next hop leaves when you pay.']};
// Which catalogue each kind of place offers: [id, stock per restock, price multiplier?]
export const STOCK={
 store:[['sandwich',6],['canned_beans',8],['apple',12],['jerky',6],['coca_cola',12],['cigarettes',10],['cigar',6],['bandage',5],['flashlight',2],['rope',3],['crowbar',1],['satchel',1],['bandana',5],['road_map',3],['jerrycan',2],['tyre_kit',2],['chocolates',2],['groceries',4],['flowers',4],['dress_cloth',2],['camera_film',4]],
 drugstore:[['bandage',10],['laudanum',4],['salve',6],['doctor_bag',1],['stethoscope',1],['coca_cola',12],['chocolates',4],['cigarettes',10],['camera_film',6]],
 cafe:[['blue_plate',99],['pie',12],['coffee',99],['sandwich',10],['coca_cola',12],['buttermilk',12]],
 speakeasy:[['whiskey',10],['moonshine',8,2.2],['cigar',8],['cigarettes',10],['lockpick',2],['blue_plate',10,1.5]],
 dancehall:[['coca_cola',20],['pie',10],['whiskey',4],['cigarettes',10]],
 gunsmith:[['wire_cutters',3],['flashlight',3],['crowbar',2],['rope',4],['vest',1]],
 garage:[['jerrycan',6],['tyre_kit',6],['crowbar',2],['road_map',5]],
 fence:[['lockpick',4],['stethoscope',1],['wire_cutters',2],['spare_plates',4],['bank_sack',1],['vest',1],['bandana',4]],
 doctor:[['bandage',12],['laudanum',6],['salve',8],['doctor_bag',2]],hospital:[['bandage',12],['laudanum',4]],
 still:[['moonshine',60]],train_station:[['sandwich',6],['cigarettes',10],['road_map',6],['coca_cola',10]],theatre:[['coca_cola',10],['chocolates',4]],jewelry:[['pocket_watch',2],['wedding_ring',2],['brooch',2],['necklace',1],['gold_watch',1],['diamond_ring',1]],
};
export const GUNS={gunsmith:['knife','bat','revolver','colt45','shotgun','rifle'],store:['revolver'],fence:['sawed_off','thompson','dynamite','molotov','tear_gas','bar']};
// Robbery profiles. take: till dollars; safe: dollars; load: bagging trips; sec: safe hardness 1..5; eta: police seconds
export const ROB={
 bank:{label:'bank',till:[70,190],drawers:3,safe:[900,2300],loads:5,sec:3,eta:75,guards:1,customers:3,table:'bank',items:2,cooldown:7,severity:3,vault:true,fame:6,bounty:120},
 store:{label:'store',till:[14,42],drawers:1,safe:[25,90],loads:1,sec:1,eta:110,guards:0,customers:1,cooldown:2,severity:1.4,fame:1,bounty:15},
 cafe:{label:'cafe',till:[9,28],drawers:1,safe:null,sec:1,eta:105,guards:0,customers:3,cooldown:2,severity:1.3,fame:1,bounty:10},
 filling:{label:'filling station',till:[6,24],drawers:1,safe:null,sec:1,eta:130,guards:0,customers:0,cooldown:2,severity:1.1,fame:1,bounty:10},
 garage:{label:'garage',till:[12,34],drawers:1,safe:[20,70],loads:1,sec:1,eta:120,guards:0,customers:0,cooldown:2,severity:1.2,fame:1,bounty:10},
 clothing:{label:'tailor shop',till:[16,48],drawers:1,safe:[30,80],loads:1,sec:1,eta:100,guards:0,customers:1,cooldown:3,severity:1.3,fame:1,bounty:15},
 gunsmith:{label:'gun store',till:[18,46],drawers:1,safe:[30,90],loads:1,sec:2,eta:85,guards:0,customers:1,armed:true,cooldown:4,severity:1.9,fame:2,bounty:30,arms:['shotgun','rifle','revolver']},
 jewelry:{label:'jeweler',till:[30,80],drawers:1,safe:[120,320],loads:3,sec:3,eta:70,guards:1,customers:2,table:'jewelry',items:4,cooldown:7,severity:2.4,fame:4,bounty:70,cases:true},
 armory:{label:'armory',till:null,drawers:0,safe:[0,0],loads:4,sec:3,eta:80,guards:3,customers:0,cooldown:10,severity:3.4,fame:7,bounty:150,military:true,arms:['bar','colt45','bar','thompson','tear_gas']},
 speakeasy:{label:'speakeasy',till:[45,120],drawers:1,safe:[150,420],loads:2,sec:2,eta:0,guards:2,customers:4,cooldown:6,severity:.6,fame:2,bounty:0,mob:true},
 hotel:{label:'hotel',till:[20,60],drawers:1,safe:[80,260],loads:2,sec:2,eta:85,guards:0,customers:2,cooldown:4,severity:1.5,fame:2,bounty:25},
 motel:{label:'tourist court',till:[8,26],drawers:1,safe:null,sec:1,eta:120,guards:0,customers:0,cooldown:3,severity:1.1,fame:1,bounty:10},
 train_station:{label:'depot',till:[25,70],drawers:1,safe:[140,480],loads:3,sec:2,eta:85,guards:1,customers:3,table:'train',items:1,cooldown:5,severity:2.2,fame:3,bounty:60},
 theatre:{label:'box office',till:[18,60],drawers:1,safe:null,sec:1,eta:90,guards:0,customers:2,cooldown:3,severity:1.3,fame:1,bounty:15},
 train:{label:'express car',till:[15,60],drawers:1,safe:[700,2100],loads:5,sec:3,eta:140,guards:2,customers:2,table:'train',items:3,cooldown:4,severity:3.2,fame:8,bounty:200,vault:true},
};
export const BANK_TIER={dallas_bank:1.9,shreveport_bank:1.45,joplin_bank:1.35,fort_smith_bank:1.3,great_bend_bank:1.05,kilgore_bank:1.6,okabena_bank:.8,grapevine_bank:.6}; // Kilgore: oil payroll
export const PAYDAY={kilgore_bank:4,joplin_bank:5,fort_smith_bank:5,dallas_bank:1,shreveport_bank:2,okabena_bank:4,great_bend_bank:6,grapevine_bank:6}; // weekday with the big shipment, 0 = Sunday
export const SAFEHOUSES={
 barrow_station:{price:0,beds:1,desc:'Henry Barrow\'s filling station. The first place the law looks, and still home.',base:.35},
 cole_house:{price:140,beds:2,desc:'An empty farmhouse off the Sailes road. Pines on three sides.',base:.1},
 ozark_cabin:{price:220,beds:2,desc:'One road in, and you can hear a car coming for two miles.',base:.05},
 joplin_hideout:{price:180,beds:2,desc:'Two rooms over a double garage. The neighbours notice things.',base:.2},
 great_bend_camp:{price:95,beds:1,desc:'A cabin at the tourist camp, paid by the month.',base:.18}};
export const UPGRADES=[
 {id:'bed',name:'Feather beds',price:22,desc:'Sleep heals in half the time and fills your focus.'},
 {id:'medicine',name:'Medicine shelf',price:30,desc:'Dress wounds here for nothing.'},
 {id:'stash',name:'False floor',price:45,desc:'Money and guns under the boards survive arrest and raids.'},
 {id:'bench',name:'Reloading bench',price:60,desc:'Load your own ammunition at half price and saw down shotguns.'},
 {id:'garage',name:'Covered garage',price:85,desc:'Repair, repaint and change plates out of sight.'},
 {id:'lookout',name:'Lookout and a good dog',price:55,desc:'A warning before any raid, and time to run.'},
 {id:'radio',name:'Police-band radio',price:70,desc:'Hear where the law is looking. Heat falls faster while you hide here.'},
 {id:'supper',name:'Stocked pantry',price:18,desc:'Something to eat every morning.'}];
export const OUTFITS=[ // wear:null = anyone
 {id:'default',name:'Travelling clothes',price:0,desc:'What the posters show.',poster:true},
 {id:'suit',name:'Three-piece suit',price:24,desc:'Grey worsted. Bank managers stand up for it.',style:'rich'},
 {id:'work',name:'Work clothes',price:4,desc:'Denim and sweat. Nobody looks twice.',style:'plain'},
 {id:'fancy',name:'Evening clothes',price:38,desc:'For the Blue Lantern and other sins.',style:'rich'},
 {id:'coat',name:'Long overcoat',price:16,desc:'Hides a shotgun, and most of a rifle.',style:'plain'},
 {id:'farm',name:'Farm clothes',price:3,desc:'Straw hat and patched knees. The countryside looks after its own.',style:'poor'},
 {id:'uniform',name:'Stolen uniform',price:55,desc:'Good at a distance. Fence only.',style:'law',black:true}];
export const PAINT=[['Cordoba grey',0x77746a],['Washington blue',0x1c2b45],['Brewster green',0x1f3327],['Winterleaf brown',0x4b3a2a],['Black',0x0c0c0d],['Desert sand',0xa8946c],['Maroon',0x4a1a1c],['Dove grey',0x9a9c99],['Cream',0xcfc3a0],['Tan of a stolen Ford',0x8a6f47]];
export const CARS={ford_v8_b400:650,ford_v8_sedan:590,ford_model_a:310,ford_model_t:90,chevrolet_confederate:475,plymouth:510,buick_roadster:1050,packard:2400,hudson_police:0,ford_police:0,truck_flatbed:520,truck_moonshine:560,truck_mail:640,truck_oil:900,bank_car:1500,motorcycle:260,bus:1600,tractor:700,wagon:60,hearse:1400,ambulance:1300};
export const CAR_NAME={ford_v8_b400:'Ford V8 B-400',ford_v8_sedan:'Ford V8 sedan',ford_model_a:'Ford Model A',ford_model_t:'Ford Model T',chevrolet_confederate:'Chevrolet Confederate',plymouth:'Plymouth',buick_roadster:'Buick roadster',packard:'Packard',hudson_police:'police Hudson',ford_police:'police Ford',truck_flatbed:'flatbed truck',truck_moonshine:'delivery truck',truck_mail:'mail truck',truck_oil:'oil tanker',bank_car:'armored bank car',motorcycle:'motorcycle',bus:'bus',tractor:'tractor',wagon:'wagon',hearse:'hearse',ambulance:'ambulance'};
export const CARGO={ // what a hijacked truck may carry: [name, value lo, hi, buyers]
 truck_flatbed:[['crated radios',60,130,['fence','docks']],['sacks of flour',22,48,['store','docks','fence']],['cotton bales',35,80,['docks','grain']],['farm tools',30,60,['garage','fence']]],
 truck_moonshine:[['forty jars of corn whiskey',55,120,['speakeasy','still','fence','dancehall']],['bonded Canadian rye',110,210,['speakeasy','fence']]],
 truck_mail:[['registered mail sacks',90,240,['fence']]],truck_oil:[['refined gasoline',70,150,['garage','docks']],['hot oil from Kilgore',90,190,['docks','garage']]],
 bus:[['luggage off the roof',20,60,['fence']]],wagon:[['corn in the ear',6,15,['grain','store','still']]]};
export const FARES=['dallas_station','coffeyville_station'];
export const POCKET={banker:[8,46,'rich'],doctor:[6,22,'rich'],gangster:[8,34,'rich'],woman_town:[1,7,'mid'],man_town:[1,9,'mid'],preacher:[.5,3,'mid'],waitress:[.5,4,'mid'],worker:[.4,3.5,'poor'],farmer:[.3,3,'poor'],drifter:[.05,.8,'poor'],hobo:[.02,.3,'poor'],guard:[1,6,'mid'],moonshiner:[2,12,'mid'],deputy:[1,8,'mid'],ranger:[2,10,'mid']};
export const RUMOURS=['The Drillers Bank in Kilgore takes the oil payroll on Thursdays.','Farmers Bank of Kansas gets its cash Saturday morning, before the farmers do.','They keep Browning rifles in the Enid armory and one old sergeant awake.','Eagle Ford folks will hide you if you treat them right. Banks never did.','A Hudson with a siren cannot catch a V8 on a straight road.','Cut the wire on the pole and a bank can ring all it likes.','Bayou Salvage in Shreveport pays more for stones than Deep Ellum does.','The still in the Ozarks wants eighty cents a jar. Dallas pays two dollars.','Stay two nights in one place, never three.','Conductor on the Santa Fe says the express car carries the silver.'];
