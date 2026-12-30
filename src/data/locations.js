// Canonical places on one connected map. Metres; +x east, +z SOUTH, +y up. World spans -1600..1600 on both axes.
// Small and dense by design: see docs/WORLD.md. Missions refer to places by id. Add ids; never rename or move them.
export const WORLD_SIZE = 3200;
export const REGIONS = [
  { id:'louisiana', name:'Louisiana', test:(x,z)=>x>=820 && z>=350 },
  { id:'arkansas', name:'Arkansas', test:(x,z)=>x>=700 && z<350 && z>=-350 },
  { id:'texas', name:'Texas', test:(x,z)=>z>=-150 },
  { id:'missouri', name:'Missouri', test:(x,z)=>x>=250 },
  { id:'oklahoma', name:'Oklahoma', test:()=>true },
];
export const regionAt = (x,z)=>REGIONS.find(r=>r.test(x,z));
// size: city | town | village. West Dallas is a district of Dallas across the Trinity River.
export const TOWNS = [
  { id:'dallas', name:'Dallas', x:100, z:500, radius:420, size:'city' },
  { id:'west_dallas', name:'West Dallas', x:-600, z:480, radius:190, size:'town' },
  { id:'joplin', name:'Joplin', x:850, z:-950, radius:230, size:'town' },
  { id:'gibsland', name:'Gibsland', x:1150, z:1050, radius:140, size:'village' },
  { id:'boise_city', name:'Boise City', x:-1150, z:-750, radius:150, size:'village' },
];
const L=(id,name,type,x,z,extra={})=>({id,name,type,x,z,...extra});
export const LOCATIONS = [
  // Dallas
  L('dallas_bank','First Republic Bank of Dallas','bank',140,460), L('dallas_station','Dallas Union Terminal','train_station',-80,630),
  L('dallas_police','Dallas Police Headquarters','police',250,400), L('dallas_hotel','Hotel Adolphus Annex','hotel',190,540),
  L('dallas_cafe',"Marco's Cafe",'cafe',40,420), L('dallas_paper','Dallas Dispatch Office','newspaper',70,560),
  L('dallas_theatre','Palace Movie House','theatre',220,610), L('dallas_guns','Elm Street Hardware & Guns','gunsmith',-10,500),
  L('dallas_tailor','Titche Tailors','clothing',130,630), L('dallas_garage','Commerce Street Garage','garage',320,530),
  L('dallas_speakeasy','The Blue Lantern','speakeasy',-120,480), L('dallas_pawn','Deep Ellum Pawn','fence',370,460),
  L('dallas_armory','State Guard Armory','armory',390,670), L('dallas_hospital','Parkland Hospital','hospital',-40,330),
  L('dallas_court','County Courthouse','courthouse',110,360), L('dallas_jazz','Elm Street Jazz Hall','dancehall',440,500),
  L('dallas_barber','Crowdus Street Barber','barber',420,430), L('dallas_market','Farmers Market','market',290,760),
  L('dallas_boxing','Trinity Boxing Gym','gym',-180,560), L('dallas_mansion','Swiss Avenue Mansion','house',330,240),
  // West Dallas
  L('barrow_station','Barrow Star Service Station','safehouse',-620,450), L('parker_house','Emma Parker House','house',-500,540),
  L('wd_camp','Trinity River Camp','camp',-720,570), L('west_dallas_store','Eagle Ford Grocery','store',-560,400),
  L('west_dallas_church','Eagle Ford Chapel','church',-660,350), L('west_dallas_scrap','Cement City Scrapyard','fence',-740,460),
  // Texas countryside
  L('grapevine_store','Grapevine General Store','store',-480,20), L('grapevine_road','Dove Road','roadside',-380,-50),
  L('eastham_farm','Eastham Prison Farm','prison',200,1350), L('eastham_culvert','Eastham Drainage Culvert','roadside',110,1220),
  L('huntsville_diner','Trinity Bottoms Diner','cafe',60,1070), L('cotton_gin','Caldwell Cotton Gin','mill',-420,960),
  L('sharecropper_row','Sharecropper Row','house',-620,1060), L('kilgore_field','Kilgore Oil Field','oilfield',760,680),
  L('kilgore_saloon','Boomtown Dance Hall','speakeasy',680,590),
  // Louisiana
  L('gibsland_cafe',"Rosa's Cafe",'cafe',1150,1035), L('gibsland_bank','Bienville Parish Bank','bank',1190,1070),
  L('gibsland_store','Gibsland Feed & Mercantile','store',1105,1075), L('gibsland_church','Mount Zion Church','church',1090,985),
  L('cole_house','John Cole House','safehouse',1060,1240), L('methvin_farm','Methvin Farm','house',1340,1240),
  L('ambush_site','Sailes Road','roadside',1250,1400), L('shreveport_docks','Red River Docks','docks',930,940),
  L('shreveport_fence','Bayou Salvage','fence',900,1110), L('bayou_camp','Trapper Camp','camp',1430,960),
  // Red River and Arkansas
  L('red_river_bridge','Wellington Bridge','bridge',-700,-160), L('pritchard_farm','Salt Fork Farm','house',-610,-30),
  L('stringtown_dance','Stringtown Dance Platform','dancehall',60,-340), L('stringtown_jail','Atoka County Jail','police',0,-290),
  L('hot_springs','Hot Springs Bathhouse','bathhouse',1180,60), L('fayetteville_store',"Brown's Grocery",'store',1000,-240),
  L('ozark_still','Ozark Moonshine Still','still',1290,-560), L('ozark_cabin','Ozark Cabin','safehouse',1390,-400),
  // Dust-bowl Oklahoma
  L('boise_store','Cimarron Mercantile','store',-1140,-740), L('boise_bank','Cimarron State Bank','bank',-1180,-775),
  L('boise_hotel','Crystal Hotel','hotel',-1100,-790), L('boise_church','Prairie Tabernacle','church',-1230,-690),
  L('dust_farm','Abandoned Dust Farm','house',-1390,-980), L('relief_camp','Migrant Relief Camp','camp',-960,-880),
  L('enid_armory','Enid National Guard Armory','armory',-760,-470), L('enid_airfield','Enid Airfield','airfield',-930,-360),
  L('kansas_grain','Santa Fe Grain Elevator','grain',-1040,-640), L('kansas_racetrack','County Fairground','racetrack',-560,-860),
  // Joplin and the Ozark hills
  L('joplin_hideout','Joplin Garage Apartment','safehouse',780,-1050), L('joplin_bank','Miners State Bank','bank',860,-940),
  L('joplin_jeweler','Neosho Milling Jewelers','jewelry',925,-985), L('joplin_police','Joplin Police Station','police',905,-880),
  L('joplin_station','Joplin Depot','train_station',735,-880), L('joplin_saloon','House of Lords','speakeasy',820,-1000),
  L('commerce_garage','Commerce Motor Co.','garage',800,-890), L('platte_doctor','Main Street Drugs','doctor',890,-1040),
  L('joplin_quarry','Reddings Mill Quarry','quarry',1130,-1160), L('commerce_mine','Lead & Zinc Mine','mine',600,-740),
  L('red_crown','Red Crown Tourist Court','motel',420,-1200), L('platte_store',"Slim's Castle",'store',480,-1240),
  L('dexfield_park','Dexfield Park','camp',110,-1370), L('iowa_farm','Feller Farm','house',-60,-1260),
];
export const LOC = Object.fromEntries([...TOWNS.map(t=>({...t,type:'town'})),...LOCATIONS].map(l=>[l.id,l]));
// Road graph seeds: the map draws smooth, winding roads through these. kind: highway | road | dirt
export const ROAD_LINKS = [
  ['dallas','west_dallas','highway'],['west_dallas','grapevine_store','road'],['grapevine_store','red_river_bridge','road'],
  ['red_river_bridge','enid_armory','road'],['enid_armory','boise_city','highway'],['boise_city','kansas_racetrack','road'],['kansas_racetrack','stringtown_dance','road'],
  ['dallas','stringtown_dance','highway'],['stringtown_dance','commerce_mine','highway'],['commerce_mine','joplin','highway'],
  ['joplin','red_crown','highway'],['red_crown','dexfield_park','dirt'],['dexfield_park','iowa_farm','dirt'],['iowa_farm','kansas_racetrack','dirt'],
  ['joplin','fayetteville_store','road'],['fayetteville_store','hot_springs','road'],['fayetteville_store','ozark_cabin','dirt'],['hot_springs','kilgore_field','road'],
  ['dallas','kilgore_field','highway'],['kilgore_field','shreveport_docks','highway'],['shreveport_docks','gibsland','highway'],
  ['gibsland','ambush_site','dirt'],['dallas','huntsville_diner','highway'],['huntsville_diner','eastham_farm','dirt'],['huntsville_diner','gibsland','road'],
  ['huntsville_diner','cotton_gin','road'],['cotton_gin','sharecropper_row','dirt'],['sharecropper_row','west_dallas','dirt'],
];
export const RAIL_LINE = ['dallas_station','stringtown_dance','joplin_station'];
export const RAIL_SPURS = [['dallas_station','kilgore_field'],['stringtown_dance','kansas_grain']];
