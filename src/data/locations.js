// Canonical places on one connected map. Metres; +x east, +z SOUTH, +y up. World spans -2200..2200 on both axes.
// Small and dense by design: see docs/WORLD.md. Missions refer to places by id. Add ids; never rename or move them.
export const WORLD_SIZE = 4400;
export const REGIONS = [
  { id:'louisiana', name:'Louisiana', test:(x,z)=>x>=1130 && z>=480 },
  { id:'arkansas', name:'Arkansas', test:(x,z)=>x>=960 && z<480 && z>=-480 },
  { id:'texas', name:'Texas', test:(x,z)=>z>=-205 },
  { id:'missouri', name:'Missouri', test:(x,z)=>x>=345 },
  { id:'oklahoma', name:'Oklahoma', test:()=>true },
];
export const regionAt = (x,z)=>REGIONS.find(r=>r.test(x,z));
// size: city | town | village. West Dallas is a district of Dallas across the Trinity River.
export const TOWNS = [
  { id:'dallas', name:'Dallas', x:138, z:688, radius:525, size:'city' },
  { id:'west_dallas', name:'West Dallas', x:-825, z:660, radius:228, size:'town' },
  { id:'joplin', name:'Joplin', x:1169, z:-1306, radius:276, size:'town' },
  { id:'gibsland', name:'Gibsland', x:1581, z:1444, radius:161, size:'village' },
  { id:'boise_city', name:'Boise City', x:-1581, z:-1031, radius:173, size:'village' },
];
const L=(id,name,type,x,z,extra={})=>({id,name,type,x,z,...extra});
export const LOCATIONS = [
  // Dallas
  L('dallas_bank','Merchants & Optimists Bank','bank',188,638), L('dallas_station','Dallas Union Terminal','train_station',-87,850),
  L('dallas_police','Dallas Police Headquarters','police',325,563), L('dallas_hotel','Hotel Adolphus Annex','hotel',250,738),
  L('dallas_cafe',"Marco's Cafe",'cafe',63,588), L('dallas_paper','Dallas Dispatch Office','newspaper',100,763),
  L('dallas_theatre','Palace Movie House','theatre',288,825), L('dallas_guns','Elm Street Hardware & Guns','gunsmith',0,688),
  L('dallas_tailor','Worsted & Sons Tailors','clothing',175,850), L('dallas_garage','Commerce Street Garage','garage',413,725),
  L('dallas_speakeasy','The Blue Lantern','speakeasy',-137,663), L('dallas_pawn','Deep Ellum Pawn','fence',475,638),
  L('dallas_armory','State Guard Armory','armory',500,900), L('dallas_hospital','Parkland Hospital','hospital',-37,475),
  L('dallas_court','County Courthouse','courthouse',150,513), L('dallas_jazz','Elm Street Jazz Hall','dancehall',563,688),
  L('dallas_barber','Crowdus Street Barber','barber',538,600), L('dallas_market','Farmers Market','market',375,1013),
  L('dallas_boxing','Trinity Boxing Gym','gym',-212,763), L('dallas_mansion','Swiss Avenue Mansion','house',425,363),
  // West Dallas
  L('barrow_station','Barrow Star Service Station','safehouse',-849,624), L('parker_house','Emma Parker House','house',-705,732),
  L('wd_camp','Trinity River Camp','camp',-969,768), L('west_dallas_store','Eagle Ford Grocery','store',-777,564),
  L('west_dallas_church','Eagle Ford Chapel','church',-897,504), L('west_dallas_scrap','Cement City Scrapyard','fence',-993,636),
  // Texas countryside
  L('grapevine_store','Grapevine General Store','store',-660,28), L('grapevine_road','Dove Road','roadside',-522,-69),
  L('eastham_farm','Eastham Prison Farm','prison',275,1856), L('eastham_culvert','Eastham Drainage Culvert','roadside',151,1678),
  L('huntsville_diner','Trinity Bottoms Diner','cafe',83,1471), L('cotton_gin','Caldwell Cotton Gin','mill',-577,1320),
  L('sharecropper_row','Sharecropper Row','house',-852,1458), L('kilgore_field','Kilgore Oil Field','oilfield',1045,935),
  L('kilgore_saloon','Boomtown Dance Hall','speakeasy',935,811),
  // Louisiana
  L('gibsland_cafe',"Rosa's Cafe",'cafe',1581,1427), L('gibsland_bank','Bienville Parish Bank','bank',1627,1467),
  L('gibsland_store','Gibsland Feed & Mercantile','store',1530,1473), L('gibsland_church','Mount Zion Church','church',1512,1369),
  L('cole_house','John Averill House','safehouse',1458,1705), L('methvin_farm','Methvin Farm','house',1843,1705),
  L('ambush_site','Sailes Road','roadside',1719,1925), L('shreveport_docks','Red River Docks','docks',1279,1293),
  L('shreveport_fence','Bayou Salvage','fence',1238,1526), L('bayou_camp','Trapper Camp','camp',1966,1320),
  // Red River and Arkansas
  L('red_river_bridge','Wellington Bridge','bridge',-962,-220), L('pritchard_farm','Salt Fork Farm','house',-839,-41),
  L('stringtown_dance','Stringtown Dance Platform','dancehall',83,-467), L('stringtown_jail','Atoka County Jail','police',0,-399),
  L('hot_springs','Hot Springs Bathhouse','bathhouse',1623,83), L('fayetteville_store',"Brown's Grocery",'store',1375,-330),
  L('ozark_still','Ozark Moonshine Still','still',1774,-770), L('ozark_cabin','Ozark Cabin','safehouse',1911,-550),
  // Dust-bowl Oklahoma
  L('boise_store','Cimarron Mercantile','store',-1570,-1020), L('boise_bank','Cimarron State Bank','bank',-1616,-1060),
  L('boise_hotel','Crystal Hotel','hotel',-1524,-1077), L('boise_church','Prairie Tabernacle','church',-1673,-962),
  L('dust_farm','Abandoned Dust Farm','house',-1911,-1347), L('relief_camp','Migrant Relief Camp','camp',-1320,-1210),
  L('enid_armory','Enid National Guard Armory','armory',-1045,-646), L('enid_airfield','Enid Airfield','airfield',-1279,-495),
  L('kansas_grain','Santa Fe Grain Elevator','grain',-1430,-880), L('kansas_racetrack','County Fairground','racetrack',-770,-1182),
  // Joplin and the Ozark hills
  L('joplin_hideout','Joplin Garage Apartment','safehouse',1085,-1426), L('joplin_bank','Miners State Bank','bank',1181,-1294),
  L('joplin_jeweler','Neosho Milling Jewelers','jewelry',1259,-1348), L('joplin_police','Joplin Police Station','police',1235,-1222),
  L('joplin_station','Joplin Depot','train_station',1031,-1222), L('joplin_saloon','House of Lords','speakeasy',1133,-1366),
  L('commerce_garage','Commerce Motor Co.','garage',1109,-1234), L('platte_doctor','Main Street Drugs','doctor',1217,-1414),
  L('joplin_quarry','Reddings Mill Quarry','quarry',1554,-1595), L('commerce_mine','Lead & Zinc Mine','mine',825,-1017),
  L('red_crown','Red Crown Tourist Court','motel',578,-1650), L('platte_store',"Slim's Castle",'store',660,-1705),
  L('dexfield_park','Dexfield Park','camp',151,-1884), L('iowa_farm','Kettler Farm','house',-82,-1732),
  // More countryside
  L('grapevine_bank','Home Bank of Grapevine','bank',-715,43), L('kilgore_bank','Kilgore Drillers Bank','bank',990,781),
  L('love_field','Love Field Aerodrome','airfield',-150,60), L('white_rock','White Rock Lake Boathouse','lake',760,330),
  L('cement_works','Trinity Cement Works','mill',-1130,860), L('juke_joint',"Pearl's Juke Joint",'speakeasy',620,1560),
  L('ghost_town','Old Calico, Ghost Town','ruin',-1700,420), L('cattle_ranch','Double R Ranch','ranch',-1350,40),
  L('lumber_mill','Piney Woods Lumber Mill','mill',1900,820), L('plantation_house','Belle Rive House','house',1130,1880),
  L('drive_diner','Sixty-Six Diner','cafe',160,-1130), L('radio_mast','Border Radio Station','radio',-1050,-1350),
  L('ozark_mine_cave','Bluff Dweller Cave','cave',1920,-1250), L('revival_tent','Revival Tent Ground','camp',-240,1720),
  L('hoover_camp','Riverbank Hooverville','camp',-480,1010), L('state_line_store','State Line Filling Station','store',330,-240),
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
  ['dallas','love_field','road'],['dallas','white_rock','road'],['white_rock','kilgore_field','dirt'],['west_dallas','cement_works','road'],['cement_works','sharecropper_row','dirt'],
  ['huntsville_diner','juke_joint','dirt'],['juke_joint','cole_house','dirt'],['grapevine_store','cattle_ranch','dirt'],['cattle_ranch','ghost_town','dirt'],['cattle_ranch','red_river_bridge','dirt'],
  ['gibsland','lumber_mill','dirt'],['lumber_mill','hot_springs','dirt'],['cole_house','plantation_house','dirt'],['commerce_mine','drive_diner','road'],['drive_diner','kansas_racetrack','road'],
  ['boise_city','radio_mast','dirt'],['radio_mast','kansas_racetrack','dirt'],['joplin','ozark_mine_cave','dirt'],['eastham_farm','revival_tent','dirt'],['revival_tent','cotton_gin','dirt'],['west_dallas','hoover_camp','dirt'],
];
export const RAIL_LINE = ['dallas_station','stringtown_dance','joplin_station'];
export const RAIL_SPURS = [['dallas_station','kilgore_field'],['stringtown_dance','kansas_grain']];
