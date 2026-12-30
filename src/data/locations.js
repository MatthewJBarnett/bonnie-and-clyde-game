// Canonical places. Metres; +x east, +z SOUTH, +y up. World spans -3000..3000 on both axes.
// The map must build something fitting at each spot. Missions refer to places by id. Add ids; never rename or move them.
export const WORLD_SIZE = 6000;
export const REGIONS = [
  { id:'texas', name:'Texas', test:(x,z)=>z>=100 && x<1450 },
  { id:'louisiana', name:'Louisiana', test:(x,z)=>z>=700 && x>=1450 },
  { id:'arkansas', name:'Arkansas', test:(x,z)=>x>=1450 && z<700 && z>=-800 },
  { id:'oklahoma', name:'Oklahoma', test:(x,z)=>z<100 && z>=-900 && x<1450 },
  { id:'missouri', name:'Missouri', test:(x,z)=>z<-900 && z>=-2300 && x>=450 },
  { id:'kansas', name:'Kansas', test:(x,z)=>z<-900 && z>=-2300 && x<450 },
  { id:'iowa', name:'Iowa', test:(x,z)=>z<-2300 },
];
export const regionAt = (x,z)=>REGIONS.find(r=>r.test(x,z)) || REGIONS[0];
// size: city | town | village | site
export const TOWNS = [
  { id:'dallas', name:'Dallas', x:0, z:1200, radius:380, size:'city' },
  { id:'west_dallas', name:'West Dallas', x:-700, z:1200, radius:200, size:'town' },
  { id:'grapevine', name:'Grapevine', x:-600, z:560, radius:110, size:'village' },
  { id:'kilgore', name:'Kilgore', x:1050, z:1450, radius:170, size:'town' },
  { id:'shreveport', name:'Shreveport', x:1750, z:1150, radius:220, size:'town' },
  { id:'gibsland', name:'Gibsland', x:2350, z:1550, radius:120, size:'village' },
  { id:'wellington', name:'Wellington', x:-2100, z:450, radius:120, size:'village' },
  { id:'stringtown', name:'Stringtown', x:50, z:-300, radius:120, size:'village' },
  { id:'commerce', name:'Commerce', x:750, z:-700, radius:130, size:'village' },
  { id:'boise_city', name:'Boise City', x:-2200, z:-650, radius:130, size:'village' },
  { id:'fort_smith', name:'Fort Smith', x:1950, z:-250, radius:200, size:'town' },
  { id:'joplin', name:'Joplin', x:1150, z:-1150, radius:230, size:'town' },
  { id:'platte_city', name:'Platte City', x:950, z:-2050, radius:140, size:'village' },
  { id:'great_bend', name:'Great Bend', x:-800, z:-1500, radius:160, size:'town' },
  { id:'dexter', name:'Dexter', x:300, z:-2650, radius:130, size:'village' },
];
const L=(id,name,type,x,z,extra={})=>({id,name,type,x,z,...extra});
export const LOCATIONS = [
  L('dallas_bank','First Republic Bank of Dallas','bank',40,1160), L('dallas_station','Dallas Union Terminal','train_station',-180,1330),
  L('dallas_police','Dallas Police Headquarters','police',150,1100), L('dallas_hotel','Hotel Adolphus Annex','hotel',90,1240),
  L('dallas_cafe',"Marco's Cafe",'cafe',-60,1120), L('dallas_paper','Dallas Dispatch Office','newspaper',-30,1260),
  L('dallas_theatre','Palace Movie House','theatre',120,1310), L('dallas_guns','Elm Street Hardware & Guns','gunsmith',-110,1200),
  L('dallas_tailor','Titche Tailors','clothing',30,1330), L('dallas_garage','Commerce Street Garage','garage',220,1230),
  L('dallas_speakeasy','The Blue Lantern','speakeasy',-220,1180), L('dallas_pawn','Deep Ellum Pawn','fence',270,1160),
  L('dallas_armory','State Guard Armory','armory',290,1370), L('dallas_hospital','Parkland Hospital','hospital',-140,1030),
  L('dallas_court','County Courthouse','courthouse',10,1060),
  L('barrow_station','Barrow Star Service Station','safehouse',-720,1170), L('parker_house','Emma Parker House','house',-600,1260),
  L('wd_camp','Trinity River Camp','camp',-820,1290), L('west_dallas_store','Eagle Ford Grocery','store',-660,1120),
  L('west_dallas_church','Eagle Ford Chapel','church',-760,1070),
  L('grapevine_store','Grapevine General Store','store',-590,540), L('grapevine_bank','Home Bank of Grapevine','bank',-630,580),
  L('grapevine_road','Dove Road','roadside',-420,420),
  L('eastham_farm','Eastham Prison Farm','prison',650,2350), L('eastham_culvert','Eastham Drainage Culvert','roadside',540,2200),
  L('huntsville_diner','Trinity Bottoms Diner','cafe',420,2050),
  L('kilgore_field','Kilgore Oil Field','oilfield',1180,1600), L('kilgore_bank','Kilgore Drillers Bank','bank',1030,1430),
  L('kilgore_saloon','Boomtown Dance Hall','speakeasy',1090,1410),
  L('shreveport_bank','Red River National Bank','bank',1740,1120), L('shreveport_docks','Red River Docks','docks',1600,1230),
  L('shreveport_store','Majestic Cafe','cafe',1790,1180), L('shreveport_fence','Bayou Salvage','fence',1850,1080),
  L('methvin_farm','Methvin Farm','house',2500,1750), L('cole_house','John Cole House','safehouse',2250,1720),
  L('gibsland_cafe',"Rosa's Cafe",'cafe',2350,1530), L('ambush_site','Sailes Road','roadside',2420,1930),
  L('red_river_bridge','Wellington Bridge','bridge',-1950,110), L('pritchard_farm','Salt Fork Farm','house',-1870,230),
  L('wellington_store','Wellington Drug Store','store',-2110,440),
  L('stringtown_dance','Stringtown Dance Platform','dancehall',90,-330), L('stringtown_jail','Atoka County Jail','police',20,-280),
  L('commerce_mine','Lead & Zinc Mine','mine',880,-600), L('commerce_garage','Commerce Motor Co.','garage',740,-690),
  L('enid_armory','Enid National Guard Armory','armory',-500,-500), L('enid_airfield','Enid Airfield','airfield',-700,-420),
  L('boise_store','Cimarron Mercantile','store',-2190,-640), L('dust_farm','Abandoned Dust Farm','house',-2450,-900),
  L('fort_smith_courts','Twin Cities Tourist Camp','motel',2030,-320), L('fort_smith_bank','Arkansas Valley Bank','bank',1940,-240),
  L('hot_springs','Hot Springs Bathhouse','bathhouse',2400,100), L('fayetteville_store',"Brown's Grocery",'store',1700,-620),
  L('ozark_still','Ozark Moonshine Still','still',2250,-600), L('ozark_cabin','Ozark Cabin','safehouse',2550,-450),
  L('joplin_hideout','Joplin Garage Apartment','safehouse',1080,-1240), L('joplin_bank','Miners State Bank','bank',1160,-1140),
  L('joplin_jeweler','Neosho Milling Jewelers','jewelry',1220,-1180), L('joplin_police','Joplin Police Station','police',1200,-1080),
  L('joplin_quarry','Reddings Mill Quarry','quarry',1400,-1350),
  L('red_crown','Red Crown Tourist Court','motel',1000,-1950), L('platte_store','Slim\'s Castle','store',1060,-1990),
  L('platte_doctor','Platte City Drugs','doctor',930,-2060),
  L('great_bend_camp','Great Bend Tourist Camp','safehouse',-900,-1560), L('great_bend_bank','Farmers Bank of Kansas','bank',-790,-1490),
  L('kansas_grain','Santa Fe Grain Elevator','grain',-650,-1420), L('kansas_racetrack','Barton County Fairground','racetrack',-1150,-1350),
  L('coffeyville_station','Coffeyville Depot','train_station',150,-1300), L('okabena_bank','Okabena State Bank','bank',350,-2680),
  L('dexfield_park','Dexfield Park','camp',-50,-2820), L('dexter_store','Blohm Shoes & Clothing','clothing',290,-2640),
  L('iowa_farm','Feller Farm','house',-200,-2720),
];
export const LOC = Object.fromEntries([...TOWNS.map(t=>({...t,type:'town'})),...LOCATIONS].map(l=>[l.id,l]));
// Road graph seeds: the map draws smooth roads through these towns. kind: highway | road | dirt
export const ROAD_LINKS = [
  ['dallas','west_dallas','highway'],['west_dallas','grapevine','road'],['dallas','grapevine','road'],['dallas','kilgore','highway'],
  ['kilgore','shreveport','highway'],['shreveport','gibsland','road'],['gibsland','ambush_site','dirt'],['dallas','huntsville_diner','highway'],
  ['huntsville_diner','eastham_farm','dirt'],['grapevine','wellington','road'],['wellington','red_river_bridge','road'],['red_river_bridge','boise_city','road'],
  ['dallas','stringtown','highway'],['stringtown','commerce','highway'],['commerce','joplin','highway'],['stringtown','enid_armory','road'],
  ['enid_armory','boise_city','road'],['shreveport','fort_smith','highway'],['fort_smith','joplin','road'],['fort_smith','hot_springs','dirt'],
  ['fort_smith','ozark_cabin','dirt'],['joplin','platte_city','highway'],['platte_city','dexter','highway'],['dexter','dexfield_park','dirt'],
  ['joplin','coffeyville_station','road'],['coffeyville_station','great_bend','road'],['great_bend','boise_city','road'],['great_bend','dexter','road'],
  ['great_bend','kansas_racetrack','dirt'],
];
export const RAIL_LINE = ['dallas_station','stringtown','coffeyville_station','kansas_grain']; // plus spur kilgore_field-dallas_station
