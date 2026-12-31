// Hand-authored geography. Everything procedural in the world system starts from these numbers.
export const N=2048,CELL=3.75,HALF=N*CELL/2,W1=N+1; // height grid: 2049^2 samples over 7680 m, so land continues past the 6 km playfield
export const LN=1024,LCELL=7.5,L1=LN+1;             // water level grid

// [x,z,elevation]
export const ANCHORS=[[-2800,-900,78],[-2200,-650,70],[-2100,450,58],[-2900,1800,64],[-1300,1900,44],[-700,1200,30],[0,1200,30],[600,2350,18],[1050,1450,27],[1750,1150,14],[2350,1550,17],[2800,1100,8],[2700,2700,7],[1500,2800,9],
 [50,-300,35],[-500,-500,46],[750,-700,43],[1950,-250,27],[2400,100,34],[2300,-800,64],[1150,-1150,52],[1400,-1350,58],[950,-2050,42],[-800,-1500,54],[-2400,-1700,68],[300,-2650,50],[-2500,-2700,64],[2600,-2600,54],[150,-1300,48],[-1400,-2700,58],[-600,560,36],[-1300,-100,52]];

// Rivers run downstream. hw = half width of the water at that point.
export const RIVERS=[
 {id:'red',name:'Red River',color:'red',depth:3.2,valley:130,mouth:null,pts:[[-3900,60,24],[-3000,210,24],[-2450,70,25],[-2150,100,24],[-1950,110,24],[-1750,120,25],[-1300,20,27],[-800,150,28],[-300,60,30],[200,140,30],[700,60,32],[1150,220,32],[1350,560,32],[1440,900,33],[1530,1090,33],[1535,1290,33],[1480,1560,34],[1620,2000,36],[1500,2500,38],[1650,3000,40],[1600,3900,42]]},
 {id:'arkansas',name:'Arkansas River',color:'green',depth:3,valley:120,pts:[[-3900,-1900,16],[-2700,-1780,17],[-1700,-1830,18],[-1150,-1720,18],[-800,-1745,19],[-470,-1600,20],[-330,-1250,21],[-120,-960,22],[230,-740,23],[470,-470,24],[960,-420,26],[1400,-300,28],[1650,-40,30],[1950,40,30],[2300,-20,30],[2700,-90,32],[3100,60,34],[3900,40,36]]},
 {id:'missouri',name:'Missouri River',color:'brown',depth:3.6,valley:140,pts:[[-3900,-2120,18],[-2400,-2290,20],[-1300,-2230,22],[-500,-2350,25],[100,-2360,27],[480,-2290,28],[690,-2090,30],[760,-1850,30],[1120,-1760,30],[1700,-1870,32],[2500,-1720,32],[3200,-1800,34],[3900,-1750,34]]},
 {id:'trinity',name:'Trinity River',color:'brown',depth:2.6,valley:90,pts:[[-1100,-60,9],[-1050,250,10],[-880,480,11],[-760,740,12],[-480,900,13],[-436,1200,14],[-430,1480,15],[-250,1800,16],[80,1950,17],[290,2170,18],[380,2420,19],[330,2800,20],[420,3900,22]]},
 {id:'westfork',name:'West Fork',color:'brown',depth:2,valley:60,mouth:'trinity',pts:[[-3900,1750,5],[-2900,1650,6],[-2000,1500,7],[-1400,1420,8],[-1050,1330,9],[-800,1356,10],[-600,1400,10],[-430,1480,12]]},
 {id:'raccoon',name:'Middle Raccoon River',color:'green',depth:1.8,valley:55,mouth:'missouri',pts:[[-1300,-3900,7],[-700,-3150,8],[-260,-2920,9],[-60,-2890,9],[90,-2800,9],[120,-2580,10],[60,-2450,11],[100,-2360,12]]},
 {id:'cimarron',name:'Cimarron River',color:'red',depth:1.2,valley:80,mouth:'arkansas',pts:[[-3900,-1050,9],[-3000,-1180,10],[-2300,-1080,11],[-1700,-1000,11],[-1200,-1080,12],[-700,-1000,13],[-330,-1050,14],[-120,-960,15]]},
 {id:'spring',name:'Spring River',color:'green',depth:1.6,valley:90,mouth:'arkansas',pts:[[1730,-1600,5],[1650,-1310,6],[1470,-1050,7],[1340,-800,8],[1150,-560,9],[960,-420,10]]},
 {id:'bienville',name:'Black Lake Bayou',color:'bayou',depth:1.8,valley:60,mouth:'red',pts:[[2900,900,8],[2620,1250,9],[2560,1500,9],[2590,1850,9],[2330,2150,10],[2050,2420,12],[1800,2500,12],[1500,2500,14]]},
 {id:'mulberry',name:'Mulberry Creek',color:'green',depth:1.4,valley:150,mouth:'arkansas',pts:[[2750,-1050,4],[2420,-800,5],[2380,-520,6],[2260,-240,7],[2300,-20,8]]},
 {id:'walnut',name:'Walnut Creek',color:'brown',depth:1,valley:34,small:true,mouth:'trinity',pts:[[1100,1900,3.4],[850,2080,3.6],[540,2200,4],[420,2290,4],[380,2420,5]]},
 {id:'boggy',name:'Clear Boggy Creek',color:'green',depth:1.1,valley:36,small:true,mouth:'red',pts:[[-500,-260,3.4],[-250,-160,3.8],[-60,-60,4],[-20,60,4.5],[-10,105,5]]},
 {id:'cow',name:'Cow Creek',color:'brown',depth:1,valley:36,small:true,mouth:'arkansas',pts:[[-1700,-1300,3.4],[-1350,-1500,3.6],[-1050,-1640,4],[-960,-1735,5]]},
 {id:'cypress',name:'Cypress Creek',color:'bayou',depth:1.2,valley:40,small:true,mouth:'red',pts:[[600,900,3.6],[850,1090,4],[1200,1180,4.5],[1450,1300,5],[1535,1290,6]]},
];
export const LAKES=[
 {id:'white_rock',name:'White Rock Lake',x:525,z:745,rx:115,rz:75,rot:.5,color:'brown'},
 {id:'grapevine_lake',name:'Denton Creek Lake',x:-1250,z:520,rx:140,rz:85,rot:-.4,color:'green'},
 {id:'ozark_lake',name:'Beaver Pool',x:2700,z:-780,rx:110,rz:70,rot:.9,color:'green'},
 {id:'cheyenne',name:'Cheyenne Bottoms',x:-1500,z:-2050,rx:170,rz:90,rot:.2,color:'green'},
 {id:'iowa_pond',name:'Kettler Pond',x:-420,z:-2660,rx:42,rz:28,rot:.4,color:'green'},
 {id:'stock_tank',name:'Stock Tank',x:-1700,z:900,rx:38,rz:28,rot:0,color:'red'},
 {id:'quarry_pond',name:'Quarry Pool',x:1468,z:-1318,rx:30,rz:20,rot:.6,color:'green',inQuarry:true},
];
export const BAYOUS=[{x:2830,z:1130,rx:330,rz:380,level:5.6},{x:2150,z:2700,rx:520,rz:330,level:4.6},{x:2860,z:2050,rx:260,rz:330,level:5.2}];
// Mountains of mine waste beside the Commerce lead and zinc workings.
export const CHAT_PILES=[[960,-560,46,24],[1010,-640,34,17],[840,-520,30,14],[1040,-560,28,12]];

// Rail lines (waypoints; the profile, bridges and crossings are computed).
export const RAILS=[
 {id:'main',name:'Katy & Santa Fe main line',stations:['dallas_station','stringtown','coffeyville_station','kansas_grain'],pts:[[-420,3800],[-430,3000],[-330,2350],[-300,1900],[-335,1620],[-345,1480],[-315,1395],[-240,1368],[-180,1368],[-125,1368],[-60,1385],[0,1440],[80,1500],[240,1505],[380,1430],[440,1250],[420,1050],[300,820],[150,560],[30,300],[-30,80],[-52,-150],[-58,-300],[-50,-450],[20,-700],[90,-950],[118,-1180],[118,-1300],[90,-1420],[-60,-1510],[-250,-1470],[-420,-1420],[-560,-1392],[-650,-1392],[-740,-1385],[-900,-1330],[-1000,-1235],[-1300,-1190],[-1900,-1420],[-2700,-1560],[-3800,-1600]]},
 {id:'kilgore',name:'Oil field spur',stations:['dallas_station','kilgore_field'],pts:[[380,1430],[470,1500],[640,1590],[850,1680],[1050,1690],[1140,1668],[1230,1662],[1300,1662]],joins:'main'},
];

// Streets. v:[x,z0,z1] runs north-south, h:[z,x0,x1] east-west. A trailing 1 marks a main street. Ends lying past ~85% of the radius become highway gateways.
export const STREETS={
 dallas:{kind:'street',half:6,walk:3,brick:true,v:[[-265,840,1410],[-185,990,1285],[-85,840,1345,1],[-10,1140,1285],[65,830,1570,1],[185,850,1540],[245,1140,1410],[340,920,1410]],h:[[930,-265,340],[990,-265,340],[1082,-265,340],[1140,-370,375,1],[1210,-85,340],[1285,-365,340,1],[1410,65,380],[1470,65,185]]},
 west_dallas:{kind:'dirt',half:4,walk:0,v:[[-790,1030,1206],[-688,1020,1206],[-640,1206,1325],[-560,1040,1300],[-860,1120,1206]],h:[[1206,-895,-508,1],[1097,-790,-560],[1040,-688,-560],[1300,-640,-560],[1140,-860,-790]]},
 grapevine:{kind:'street',half:5,walk:2,v:[[-610,452,668,1],[-545,500,620],[-680,500,620]],h:[[560,-705,-495,1],[620,-680,-545],[500,-680,-545]]},
 kilgore:{kind:'street',half:5.5,walk:2.5,v:[[1060,1285,1612,1],[980,1330,1520],[1130,1330,1520]],h:[[1455,888,1215,1],[1385,980,1130],[1330,980,1130],[1520,980,1130]]},
 shreveport:{kind:'street',half:6,walk:3,brick:true,v:[[1640,1050,1310],[1765,935,1365,1],[1700,990,1310],[1820,990,1310],[1900,1050,1300]],h:[[1150,1592,1965,1],[1050,1640,1900],[990,1700,1820],[1225,1640,1900],[1300,1640,1900]]},
 gibsland:{kind:'street',half:5,walk:2,v:[[2375,1435,1668,1],[2315,1500,1600]],h:[[1553,2235,2465,1],[1500,2315,2430],[1600,2315,2430]]},
 wellington:{kind:'street',half:5,walk:2,v:[[-2085,335,565,1],[-2150,410,520]],h:[[463,-2215,-1985,1],[410,-2150,-2030],[520,-2150,-2030]]},
 stringtown:{kind:'street',half:5,walk:2,v:[[53,-418,-184,1],[110,-300,-240]],h:[[-302,-92,166,1],[-240,-20,110],[-362,-20,120]]},
 commerce:{kind:'street',half:5,walk:2,v:[[768,-828,-575,1],[705,-770,-668],[830,-770,-668]],h:[[-668,624,876,1],[-720,640,870],[-770,705,830]]},
 boise_city:{kind:'street',half:5,walk:2,v:[[-2208,-776,-524,1],[-2140,-720,-600],[-2275,-720,-600]],h:[[-663,-2326,-2074,1],[-600,-2275,-2140],[-720,-2275,-2140]]},
 fort_smith:{kind:'street',half:6,walk:3,brick:true,v:[[1966,-446,-62,1],[1890,-400,-120],[2085,-400,-120],[1820,-340,-150]],h:[[-215,1756,2145,1],[-280,1770,2145,1],[-370,1820,2085],[-150,1820,2085]]},
 joplin:{kind:'street',half:6,walk:3,brick:true,v:[[1140,-1376,-925,1],[1190,-1290,-1110],[1242,-1340,-960],[1048,-1330,-1000],[980,-1290,-1040]],h:[[-1110,925,1375,1],[-1161,980,1330],[-1215,925,1370],[-1040,980,1310],[-1290,980,1300]]},
 platte_city:{kind:'street',half:5,walk:2,v:[[1039,-2186,-1916,1],[950,-2150,-1990],[890,-2110,-1990]],h:[[-2037,820,1085,1],[-1990,890,1039],[-2110,850,1085]]},
 great_bend:{kind:'street',half:5.5,walk:2.5,v:[[-768,-1652,-1346,1],[-858,-1600,-1400],[-945,-1600,-1465],[-700,-1590,-1465]],h:[[-1465,-956,-646,1],[-1520,-945,-700],[-1600,-945,-768],[-1408,-858,-768]]},
 dexter:{kind:'street',half:5,walk:2,v:[[320,-2776,-2524,1],[250,-2720,-2600],[400,-2720,-2600]],h:[[-2660,174,426,1],[-2720,250,400],[-2600,250,400]]},
};
// [width along the street, depth] of the ground reserved for each kind of place.
export const LOT_SIZE={bank:[18,22],train_station:[60,30],police:[22,18],hotel:[22,26],cafe:[14,20],newspaper:[18,22],theatre:[20,30],gunsmith:[14,20],clothing:[14,20],garage:[22,20],speakeasy:[16,22],fence:[16,20],armory:[36,34],hospital:[40,34],courthouse:[34,26],
 safehouse:[24,24],house:[20,24],camp:[40,40],store:[14,20],church:[18,30],docks:[36,50],dancehall:[30,30],motel:[50,44],jewelry:[12,20],doctor:[14,20],prison:[150,130],oilfield:[130,120],mine:[70,60],airfield:[260,120],bathhouse:[44,34],still:[26,26],quarry:[80,70],grain:[60,50],racetrack:[250,150],roadside:[0,0],bridge:[0,0]};
export const LOT_OVERRIDE={};

// Extra back roads: shortcuts, loops and dead ends beyond ROAD_LINKS. A point can be an id or [x,z].
export const EXTRA_LINKS=[
 ['kilgore','huntsville_diner','road'],['ambush_site',[2250,2330],'dirt'],[[2250,2330],'eastham_farm','dirt'],['west_dallas',[-1550,1720],'dirt'],[[-1550,1720],'wellington','dirt'],
 ['commerce','coffeyville_station','dirt'],['great_bend','enid_armory','dirt'],['joplin','ozark_still','dirt'],['wellington',[-2750,900],'dirt'],['boise_city',[-2780,-1500],'dirt'],[[-2780,-1500],'kansas_racetrack','dirt'],
 ['dexter',[1500,-2700],'road'],[[1500,-2700],'platte_city','dirt'],[[1500,-2700],[2550,-2350],'dirt'],['great_bend',[-1700,-2500],'dirt'],[[-1700,-2500],'dexfield_park','dirt'],['ozark_still',[2500,-1500],'dirt'],['hot_springs','shreveport','dirt'],[[-1550,1720],[-1100,2600],'dirt'],[[-1100,2600],'huntsville_diner','dirt'],
];
export const VIA={'huntsville_diner|eastham_farm':[[540,2200]]};
export const KINDS={highway:{half:4.6,surface:'asphalt'},road:{half:3.9,surface:'gravel'},dirt:{half:2.8,surface:'dirt'},street:{half:6,surface:'asphalt'}};
