// Dust, drought and the people who stayed. Eleven side missions, 1932-1934.
// Only three form a chain (witch > pike > crane). The rest stand alone and remember each other through flags named dust_*:
//   dust_vogel_saved  dust_pell_helped|dust_calico_sold            witch     dust_beecham_saved|_left                     serum
//   dust_rain_refund|_charts|_split                              rain      dust_ledger  dust_adele_press|_westdallas    pike
//   dust_crane_law|_deeds|_ran  dust_whitlock_exposed            crane     dust_wes_told|_wind|_crane                   green
//   dust_payroll_cleared|_nora|_kept  dust_enoch_told            forty     dust_lion_done  dust_lion_fair|_calico       lion
//   dust_sins_burned|_sold  dust_sins_done                       sins      dust_riders_named|dust_harlow_scale          scarecrow
//   dust_yoders_left|_stayed                                     sky       dust_<name>_done on finishing
// They also read dr_clock_done (side_driving.js) and law_tibbs_burned (side_law.js).
// Places: a bare location id is its front door. at(id) is the middle of its floor (or yard). Offsets are only used at country
// places with open ground around them, and always clear the building, so nobody is put inside a wall.
// Two optional hints, as in the other side files: layer:'cellar' for a floor below, snap:'road' for the nearest carriageway.
import {withCrew} from './_story_kit.js';
const at=(loc,dx=0,dz=0)=>({loc,dx,dz});
const below=(loc,dx=0,dz=0)=>({loc,dx,dz,layer:'cellar'});
const road=(loc,dx=0,dz=0)=>({loc,dx,dz,snap:'road'});
// if the flag is set play `yes`, otherwise `no`
const when=(flag,id,yes,no=[])=>[{type:'jump',to:id+'_yes',if:{flag}},...no,{type:'jump',to:id+'_end'},{type:'label',name:id+'_yes'},...yes,{type:'label',name:id+'_end'}];
const ped=(key,preset,name,where,o={})=>({key,type:'ped',preset,name,at:where,behavior:'idle',...o});
const car=(key,model,where,o={})=>({key,type:'vehicle',model,at:where,...o});
const prop=(key,name,where,o={})=>({key,type:'prop',prop:name,at:where,...o});
const pick=(key,item,label,where,o={})=>({key,type:'pickup',item,label,at:where,...o});
const talk=(...lines)=>({type:'dialogue',lines});
// talk, and somebody thinks differently of you afterwards
const tell=(opinions,...lines)=>({type:'dialogue',lines,onDone:{opinions}});

// People of this pack. Residents of docs/WORLD.md keep their ids so the living person is used, not a copy.
const HATTIE=(w,o)=>ped('hattie','woman_town','Hattie Yoder',w,{resident:'hattie_yoder',essential:true,...o});
const CLEM=(w,o)=>ped('clem','man_town','Clem Yoder',w,{resident:'clem_yoder',essential:true,...o});
const JUNE=(w,o)=>ped('june','doctor','June Hadley',w,{resident:'june_hadley',gender:'f',essential:true,...o});
const WES=(w,o)=>ped('wes','worker','Wes Tolliver',w,{resident:'wes_tolliver',essential:true,...o});
const PIKE=(w,o)=>ped('pike','preacher','Brother Josiah Pike',w,{resident:'josiah_pike',essential:true,...o});
const CRANE=(w,o)=>ped('crane','banker','Silas Crane',w,{resident:'silas_crane',essential:true,...o});
const OPAL=(w,o)=>ped('opal','woman_town','Opal Reeves',w,{resident:'opal_reeves',essential:true,...o});
const VOSS=(w,o)=>ped('voss','doctor','Dr. Irene Voss',w,{resident:'irene_voss',gender:'f',essential:true,...o});
const BEECHAM=(w,o)=>ped('beecham','deputy','Deputy Lon Beecham',w,{resident:'lon_beecham',faction:'civilian',...o});
const HANK=(w,o)=>ped('hank','farmer','Hank Dillard',w,{resident:'hank_dillard',essential:true,...o});
const MINNA=(w,o)=>ped('minna','woman_town','Minna Vogel',w,{resident:'minna_vogel',essential:true,...o});
const ADELE=(w,o)=>ped('adele','woman_town','Adele Winslow',w,{resident:'adele_winslow',...o});

const GREER=(w,o)=>ped('greer','preacher','Pastor Eli Greer',w,{resident:'eli_greer',essential:true,...o});
const ISAIAH=(w,o)=>ped('isaiah','farmer','Isaiah Booker',w,{resident:'isaiah_booker',essential:true,...o});

// Which crews may play, Bonnie's limp after the burn, and what other crews read. See "Any crew" in docs/ARCHITECTURE.md.
export default withCrew([
//------------------------------------------------------------------ 1 ---
{id:'sm_dustbowl_witch',title:'The Water Witch',kind:'side',theme:'dustbowl',date:'October 1932. Boise City, Oklahoma',
 giver:{name:'Clem Yoder',preset:'man_town',location:'boise_store',resident:'clem_yoder'},
 requires:{heatMax:2,afterDay:214},
 blurb:'Old Orpha Teel finds water with a willow fork. Every farm where the stick dips is foreclosed inside the month.',
 setup:{hour:14,weather:'clear'},
 stages:[
  {type:'cutscene',title:'The Water Witch',spawn:[CLEM(at('boise_store',-1.5,1)),ped('orpha','woman_town','Orpha Teel',at('boise_store',1,0),{resident:'orpha_teel',essential:true})],shots:[
   {cam:{at:'boise_city',from:[14,5,16],look:'boise_store',fov:38,move:[-5,-1.5,-4]},dur:5,lines:[['clem','That\'s Orpha Teel. Seventy-two. She walks about with a forked stick, and where it dips, there\'s water. Don\'t laugh. I laughed.']]},
   {cam:{at:at('boise_store'),from:[3,1.8,4],look:at('boise_store',0,-1),fov:42},dur:10,lines:[
    ['orpha','I found for the Haskells in June. Bank took them in July. I found for Tom Beale in August. Bank took him in September. I am not a finder, young man. I am a curse with a hat on.',{any:'I found for the Haskells in June. Bank took them in July. I found for Tom Beale in August. Bank took him in September. I am not a finder. I am a curse with a hat on.'}],
    ['bonnie','Who hears about it, when the stick goes down?',{any:true,floyd:'Who all knows, ma\'am, when that stick goes down?'}],['orpha','Why, nobody. Only the driller.'],
    ['clem','She\'s walking the Vogel place today. Minna Vogel is a friend of ours. I\'d like that stick to stay level, or else I\'d like to know why it matters.']]}]},
  {type:'escort',key:'orpha',at:at('dust_farm',90,-70),objective:'Drive Orpha to the Vogel place',checkpoint:true,failIf:[{dead:'orpha'}],
   say:[['orpha','You have a wet foot, Mister Barrow.',{any:'You have a wet foot, {name}.',nelson:'You have a wet foot, Mr. Nelson, and a hot head. The one will not put out the other.'}],['clyde','I have a bad foot.',{any:'A bad foot, maybe.',clyde:'I have a bad foot.',nelson:'My feet are FINE.',kelly:'They pinch a little. It\'s patent leather.',ma_barker:'At my age, dear, they\'re all wet.'}],['orpha','That is what I said. Rain gets in it.']]},
  {type:'follow',key:'orpha',path:[at('dust_farm',112,-88),at('dust_farm',134,-80),at('dust_farm',150,-104)],min:2,max:22,objective:'Walk behind Orpha. Not in front',spawn:[MINNA(at('dust_farm',88,-64))],
   say:[['orpha','Hush now. It does not like an audience.'],['bonnie','I feel something. Do you feel something?',{any:true,floyd:'I feel that. In my shoes. Do you feel that?'}],['clyde','I feel foolish.',{any:true,dillinger:'I feel like a fellow walking behind a stick.',nelson:'I feel stupid. I look stupid. If anybody\'s watching, I\'ll shoot them.',if:{party:2}}],['orpha','There. Oh, there. Sixty feet, and sweet.']]},
  {type:'plant',item:'dynamite',at:at('dust_farm',150,-104),fuse:10,objective:'Shoot the well where the stick dipped',checkpoint:true,say:[['minna','My husband dug eight holes on this place. The ninth one we put him in. You go ahead and blow it up.']]},
  {type:'wait',seconds:4,say:[['clyde','Well, it was a nice idea.',{any:true,floyd:'Well. It was worth asking the ground.'}],['minna','Listen.'],['bonnie','That\'s water. Clyde, that\'s water!',{any:'That\'s water. That\'s water!',bonnie:'That\'s water. {other}, that\'s water!',blanche:'Glory be. That\'s water!',floyd:'That\'s water. Oh, listen to that. That\'s WATER!'}]]},
  talk(['minna','Cold. It is so cold it hurts my teeth. I have not had my teeth hurt since nineteen and thirty.'],['orpha','Now count the days, dear. Somebody will come.']),
  {type:'interact',at:at('dust_farm',118,-92),prompt:'Lie down behind the windmill',hold:2,objective:'Wait for whoever comes after dark'},
  {type:'sneak',at:at('dust_farm',140,-98),detectors:['prather'],objective:'Somebody is at the well with a sack. Get close',checkpoint:true,
   spawn:[ped('prather','worker','Gil Prather',at('dust_farm',150,-101),{behavior:'work',essential:true}),car('drill_truck','truck_flatbed',at('dust_farm',172,-112),{color:'#3d4a3a'})]},
  {type:'hold_up',key:'prather',objective:'Introduce yourself to the driller'},
  talk(['prather','It\'s only salt. It washes out! It just has to taste bad till she signs!'],['clyde','Signs what?',{any:true,dillinger:'Signs what, sport?'}],['prather','I send Mr. Crane a report on every well. He calls the note, he buys the place as dry ground, and he sells it wet to somebody in Dallas. I get eight dollars.'],
   ['bonnie','Eight dollars a farm.',{any:true,floyd:'Eight dollars. I seen folks put on the road, and I always wondered what it came to by the head.',st_clair:'Eight dollars a farm. He\'s robbing you too, Mr. Prather.'}],['prather','I\'ve got a drill rig that\'s not paid for either, lady. Guess who holds the paper.',{any:'I\'ve got a drill rig that\'s not paid for either. Guess who holds the paper.'}]),
  {type:'collect',keys:['report'],objective:"Take tonight's report off the truck seat",spawn:[pick('report','well_report','Well report, not yet filled in',at('dust_farm',168,-108))],say:[['bonnie','It\'s blank. Clyde, honey, it\'s blank.',{any:'It\'s blank. {other}, it\'s blank.',bonnie:'It\'s blank. {other}, honey, it\'s blank.',st_clair:'It\'s blank. He has signed it, and it\'s blank. Oh, Mr. Prather, you should never bring me a thing like this.'}],['clyde','I know that look.',{any:true,nelson:'What? What\'s funny? It\'s blank. Who cares it\'s blank?',if:{party:2}}]]},
  {type:'choice',prompt:'Whatever this paper says is wet, Silas Crane will pay good money for tonight.',options:[
   {id:'pell',text:'Write in Horace Pell\'s bone-dry eighty. He needs a buyer',effects:{sympathy:4,flags:{dust_pell_helped:true,dust_calico_sold:false}}},
   {id:'calico',text:'Write in Old Calico. Sell him a ghost town and pocket the option',goto:'calico',effects:{money:180,flags:{dust_pell_helped:false,dust_calico_sold:true}}}]},
  talk(['prather','Horace Pell? You couldn\'t find spit on that place.'],['bonnie','"Artesian. Strong flow at thirty feet." How do you spell artesian?',{any:true,nelson:'"Artesian. Strong flow at thirty feet." How do you spell artesian? Nobody laugh.'}],['orpha','With a straight face, dear.']),
  {type:'jump',to:'deliver'},
  {type:'label',name:'calico'},
  talk(['bonnie','"Hot mineral spring beneath the saloon. Suitable for a hotel." Too much?',{any:true,dillinger:'"Hot mineral spring beneath the saloon. Suitable for a hotel." Too thick?'}],['orpha','Add a doctor. They like a doctor.'],['clyde','We\'re going to need a man to sell it to him. Prather, how are you at lying?',{any:'Somebody will have to sell it to him. Prather, how are you at lying?'}],['prather','I have a certificate.']),
  {type:'label',name:'deliver'},
  {type:'goto',at:'boise_hotel',radius:6,onFoot:true,objective:"Take the report to Crane's table at the Crystal Hotel",checkpoint:true,
   spawn:[CRANE(at('boise_hotel',2,-2),{behavior:'sit'}),ped('pell','farmer','Horace Pell',at('boise_hotel',-1,-2),{resident:'horace_pell',essential:true})]},
  {type:'dialogue',with:'crane',lines:[['crane','You are not Prather.'],['clyde','Prather has got a sick truck. He said hand it to you and stand there till you got excited.',{any:'Prather has got a sick truck. He said to hand it over and stand here till you got excited.'}],['crane','I do not get excited.'],['crane','...'],['crane','Regrettably, I must ask you to leave. I have to see a man about some worthless land.']]},
  ...when('dr_clock_done','cb',[talk(['crane','And you may tell Mrs. Yoder that the clock in my bank is perfectly correct.'])]),
  {type:'interact',at:at('boise_hotel'),prompt:'Listen at the card room door',hold:3,objective:'Stay and enjoy it'},
  ...when('dust_pell_helped','ph',[talk(['crane','Six hundred, Mr. Pell. Out of kindness. You understand it is a dust heap.'],['pell','I wouldn\'t feel right, Mr. Crane.'],['crane','Nine.'],['pell','I\'m a poor hand at arguing.'],
     ['pell','Nine hundred dollars! I don\'t know your names. I don\'t want to know your names. But Horace Pell pays his debts, and I owe you one.'])],
    [talk(['prather','There are parties in Tulsa interested, Mr. Crane.'],['crane','Then we shall not trouble Tulsa. A hot spring! Under the saloon!'],['bonnie','He bought a ghost town. He\'s going to go out there with a towel.',{any:true,kelly:'He bought it! I sold a fellow a share in the Memphis zoo once, but this is better.',st_clair:'He has bought a ghost town. I\'ve sold people hope at a nickel a time, and I never sold any with a towel.'}])]),
  {type:'goto',at:at('dust_farm',88,-64),radius:14,objective:'Go back and tell Minna',checkpoint:true,say:[['bonnie','He was too pleased. A man that pleased goes and collects.',{any:true,st_clair:'He was too pleased. In my trade, a man that pleased goes out the same night and collects.'}]]},
  {type:'defend',key:'minna',seconds:45,objective:"Crane's men want Minna's signature tonight. Stop them",checkpoint:true,music:'tension',failIf:[{dead:'minna'}],spawn:[MINNA(at('dust_farm',88,-64))],
   say:[['minna','You may tell the bank I cannot sign. My hands are wet!']],
   waves:[{delay:3,spawn:[ped('collector_a','guard','Bank man',at('dust_farm',60,-100),{behavior:'hostile',weapon:'bat',count:2,spread:4})]},{delay:22,spawn:[ped('collector_b','guard','Bank man',at('dust_farm',130,-40),{behavior:'hostile',weapon:'bat',count:3,spread:4})]}]},
  tell({minna_vogel:20,clem_yoder:10,silas_crane:-15},['minna','I paid that note in March, you know. In full. He says there is no record of it.'],['bonnie','Somebody must keep his records.',{any:true,st_clair:'Somebody keeps his books. Somebody always does, and it\'s never him.'}],['minna','Adele Winslow did. She ran off to Mexico with four thousand dollars. Which is funny. She would not take a pencil home.'])],
 rewards:{money:35,sympathy:9,fame:1,items:{pie:2},unlock:{flags:{dust_vogel_saved:true}}},
 medals:[{id:'level_hand',text:'Surprise the driller unseen',test:'stealth'},{id:'clean_hands',text:'Nobody killed',test:'noKills'},{id:'sixty_feet',text:'Finish in under 14 minutes',test:'time<840'}],
 news:{headline:'BANKER BUYS DRY HOLE',body:'Mr. Silas Crane of the Cimarron State Bank has paid a handsome price for property reported to stand on abundant water. Neighbours who know the property have asked to be present when he turns on the tap.'},
 epilogue:'The Vogel well runs sweet at sixty feet. Minna leaves the pump unlocked. Half the county drinks there.'},

//------------------------------------------------------------------ 2 ---
{id:'sm_dustbowl_serum',title:'Ahead of the Black Wall',kind:'side',theme:'dustbowl',date:'January 1933. Migrant Relief Camp',
 giver:{name:'June Hadley',preset:'doctor',location:'relief_camp',resident:'june_hadley'},
 requires:{heatMax:2,afterDay:310},
 blurb:'Dust pneumonia is in the relief camp. The serum is in Joplin, packed in ice, and a black blizzard is coming the other way.',
 setup:{hour:13,weather:'cloudy'},
 stages:[
  {type:'dialogue',with:'june',spawn:[JUNE(at('relief_camp',4,3)),ped('sick','drifter','Patient',at('relief_camp',-5,-4),{behavior:'sit',count:4,spread:4})],lines:[
   ['june','Hold this. No, higher. If the sheet dries out they breathe dirt.'],['clyde','What have they got?',{any:true,blanche:'What have they got, Miss Hadley? Give me that end.',floyd:'What is it they\'ve got?'}],
   ['june','Oklahoma. They\'ve got Oklahoma in their lungs. I have nine with dust pneumonia and Doc Finch in Joplin has serum for all nine. It has to stay cold and it has to be here by dark.'],
   ['bonnie','And the county truck?',{any:true,nelson:'So where\'s the county truck?'}],['june','The county truck is waiting on a signature. I hear you two don\'t wait on signatures.',{any:'The county truck is waiting on a signature. I hear you don\'t wait on signatures.'}]]},
  {type:'goto',at:'platte_doctor',radius:8,objective:'Drive to Main Street Drugs in Joplin'},
  {type:'dialogue',spawn:[ped('finch','doctor','Doc Hollis Finch',at('platte_doctor',0,-1),{resident:'hollis_finch',essential:true})],checkpoint:true,lines:[
   ['finch','Nine vials, fifty pounds of ice, and I never saw you. That\'s my standard arrangement with everyone I have ever liked.'],
   ['finch','Now listen. The glass has dropped like a brick down a well. When dust blows that thick it makes electricity. It\'ll kill your ignition stone dead. Drag a chain behind you, and don\'t touch the door handle and a wet sheet at the same time.'],
   ['clyde','How long will the ice keep?',{any:true,blanche:'And how long will the ice keep, Doctor?',nelson:'How long\'s the ice good for?'}],['finch','Son, that depends entirely on you.',{any:'Friend, that depends entirely on you.',nelson:'Son, that depends entirely on you. No, I will not say it again without the "son".'}]]},
  {type:'collect',keys:['serum','chain'],objective:'Load the serum and the drag chain',spawn:[pick('serum','serum_crate','Serum on ice',at('platte_doctor',1.5,1)),pick('chain','drag_chain','Drag chain',at('platte_doctor',-1.5,1))]},
  {type:'race',checkpoints:['commerce_mine','drive_diner','kansas_racetrack','radio_mast'],laps:1,rivals:[],timeLimit:480,objective:'Beat the storm to the camp before the ice melts',checkpoint:true,music:'chase',weather:'storm',
   say:[['bonnie','Clyde. Look west. That\'s not a hill.',{any:'Look west. That\'s not a hill.',bonnie:'{other}. Look west. That\'s not a hill.',nelson:'What\'s that? Out west. Somebody put a hill there.',kelly:'I say, what a handsome range of... those are moving.'}],['clyde','There are no hills out there.',{any:true,if:{party:2}}],['bonnie','That\'s what I am telling you.',{any:'That\'s the point. That\'s not a hill.',floyd:'No, {other}. There ain\'t. That\'s the ground, standing up.',if:{party:2}}],['clyde','Birds are all going the other way. Smart, birds.',{any:true,floyd:'Birds are all going the other way. Never argue with a bird.'}]]},
  {type:'dialogue',weather:'duststorm',checkpoint:true,spawn:[BEECHAM(at('radio_mast',34,26),{behavior:'cower'}),car('county_car','ford_police',road('radio_mast',38,30),{locked:true}),prop('wire','fence_post',at('radio_mast',30,22),{count:4,spread:8})],lines:[
   ['bonnie','Blue fire, running all the way up the radio mast. Isn\'t that the prettiest awful thing.',{any:true,blanche:'There\'s blue fire running up the radio mast. I\'d say it was Pentecost, if I didn\'t know what the doctor said about chains.'}],['clyde','There\'s a car in the ditch. County star on the door.',{any:true,nelson:'There\'s a car in the ditch. Star on the door. Good. Leave him.'}],
   ['beecham','Hello! Hello, the car! She has quit on me! I can\'t see my own hands!']]},
  {type:'choice',prompt:'A deputy, stranded in the storm. The ice is melting.',options:[
   {id:'stop',text:'Stop and take him along',effects:{sympathy:3,flags:{dust_beecham_saved:true,dust_beecham_left:false}}},
   {id:'drive',text:'Keep driving. He is the law',goto:'left',effects:{flags:{dust_beecham_saved:false,dust_beecham_left:true}}}]},
  {type:'rescue',key:'beecham',at:at('relief_camp'),objective:'Bring the deputy and the serum to the camp',timeLimit:300,failIf:[{dead:'beecham'}],
   say:[['beecham','Much obliged. Lon Beecham, Cimarron County. Say, have we met? I\'ve got a paper in here someplace with...'],['clyde','You want to finish that sentence, or you want to ride?',{any:true,dillinger:'You can read it now, Deputy, or you can ride. The light\'s better for riding.',nelson:'Finish that. Go on, finish that sentence. No? Then get IN.',kelly:'Is it a good likeness? I mean, do you want to ride or don\'t you?'}],['beecham','I believe I\'ll ride.']]},
  talk(['june','Nine. Bless you, all nine. Lon? What are you doing with... Lon, she\'s in the end tent. She\'s been asking for you.'],
   ['beecham','My wife. That\'s my wife\'s name on that vial.'],['beecham','I had a picture in my pocket of two people. The wind took it. You understand me? The wind took it.',{any:'I had a picture in my pocket, off the board at the courthouse. The wind took it. You understand me? The wind took it.'}]),
  {type:'jump',to:'home'},
  {type:'label',name:'left'},
  {type:'deliver',item:'serum',at:at('relief_camp'),objective:'Get the serum to June',timeLimit:240},
  talk(['june','Nine. Bless you, all nine. This one first, the end tent. Mary Beecham. Her husband is a deputy, he went out to look for the county truck. Did you pass anyone?'],
   ['clyde','...',{any:true}],['bonnie','Tell her, Clyde. Or I will.',{any:'Somebody had better tell her.',bonnie:'Tell her, {other}. Or I will.',blanche:'We saw him, Miss Hadley. God forgive us, we saw him and drove by.',floyd:'Ma\'am, we passed him. I\'m sorry. I\'m going back.',nelson:'I saw him. All right? I saw the star, and I kept driving.'}]),
  {type:'goto',at:at('radio_mast',34,26),radius:8,objective:'Go back for the deputy. Follow the fence',checkpoint:true,say:[['clyde','Keep a hand on the wire. Let go of it and you\'re out to sea.',{any:true}],['bonnie','Then don\'t let go of me either.',{any:'Then don\'t anybody let go of me either.',bonnie:'Then don\'t let go of me either.',kelly:'I\'m not letting go of anything. I\'ve got the wire, and I\'ve got your belt.',if:{party:2}}]]},
  {type:'rescue',key:'beecham',at:at('relief_camp'),objective:'Lead the deputy back along the fence',failIf:[{dead:'beecham'}],say:[['beecham','I heard a V8 go by an hour ago. Didn\'t even slow down. I\'ll know that motor when I hear it again.']]},
  {type:'label',name:'home'},
  {type:'survive',seconds:40,objective:'Hold the ward tent down until the wind drops',say:[['june','Lean on the pole! Not like that, like you owe it money!']]},
  {type:'wait',seconds:4,weather:'cloudy'},
  tell({june_hadley:15},['june','Listen. Hear that? Nine people snoring. I could dance to that.'],['bonnie','When did you last sleep?',{any:true,blanche:'When did you last sleep? I\'ll sit up with them. Go on.',ma_barker:'And when did you last lie down, young lady?'}],['june','What month is it?'])],
 rewards:{money:20,sympathy:8,fame:1,items:{bandage:3,salve:2},unlock:{flags:{dust_serum:true}}},
 medals:[{id:'still_frozen',text:'Finish in under 13 minutes',test:'time<780'},{id:'smooth_ride',text:'Keep the car above 70% health',test:'vehicleHealth>70'},{id:'first_do_no_harm',text:'Harm nobody',test:'noKills'}],
 news:{headline:'SERUM BEATS STORM TO RELIEF CAMP',body:'Nine persons gravely ill with dust pneumonia were pronounced out of danger Friday. Nurse J. Hadley says the medicine was driven from Joplin ahead of a black blizzard by "a young couple in a hurry." The county truck arrived Monday.'}},

//------------------------------------------------------------------ 3 ---
{id:'sm_dustbowl_rain',title:'The Rainmaker',kind:'side',theme:'dustbowl',date:'August 1932. Boise City, Oklahoma',
 giver:{name:'Clem Yoder',preset:'man_town',location:'boise_store',resident:'clem_yoder'},
 requires:{heatMax:2,afterDay:153},
 blurb:'The town has scraped together $200 for a professor who sells rain by the inch. Clem would like to know what he bought.',
 setup:{hour:15,weather:'heat',weapons:{rifle:20}},
 stages:[
  {type:'dialogue',with:'clem',spawn:[CLEM(at('boise_store'))],lines:[
   ['clem','Hundred and nine days.'],['clyde','Since what?',{any:true,floyd:'Since rain?'}],['clem','That\'s what the little boy asked when his daddy said the word rain.'],
   ['clem','Fella up at the elevator says he can blow a hole in the sky with nitro and balloons. Town gave him two hundred dollars. Hattie gave seven, and Hattie doesn\'t give. He needs a hand who\'s easy around dynamite. I thought of you right off. No offense.',{any:true}],['clyde','I\'m trying to decide.',{any:true,nelson:'What\'s that supposed to mean?',ma_barker:'I\'ll have you know I\'ve never dropped a stick of it.',st_clair:'A little taken. Only a little.'}]]},
  {type:'goto',at:'kansas_grain',radius:14,objective:'Meet the rainmaker at the Santa Fe grain elevator'},
  {type:'cutscene',checkpoint:true,spawn:[ped('vane','man_town','Professor Vane','kansas_grain',{essential:true})],shots:[
   {cam:{at:'kansas_grain',from:[10,1.2,12],look:at('kansas_grain'),fov:52,move:[0,5,0]},dur:5,lines:[['vane','Behold, madam! Fifty miles of sky, and not a tenant in it!',{any:'Behold, friends! Fifty miles of sky, and not a tenant in it!'}]]},
   {cam:{at:'kansas_grain',from:[2.4,1.7,2.8],look:{spawn:'vane'},fov:34},dur:10,lines:[
    ['vane','Cornelius Vane. Doctor of Pluviculture, late of Amarillo, where it rained for a week and they named a mule after me.'],['bonnie','Pluviculture.',{any:true,nelson:'Plooey-what?'}],['vane','The husbandry of rain. One concusses the upper air. The vapors, being startled, fall down.'],
    ['clyde','That sounds like something I\'d say to a judge.',{any:true,dillinger:'I\'ll have to try that on a judge.',st_clair:'And one bills for it by the inch. I see.'}]]}]},
  {type:'plant',item:'dynamite',at:at('kansas_grain',44,34),fuse:12,objective:'Set the first ground charge in the open field'},
  {type:'plant',item:'dynamite',at:at('kansas_grain',62,58),fuse:12,objective:'Set the second charge',say:[['vane','Do stand back! Not there. That is the other back.']]},
  {type:'minigame',game:'shooting_gallery',opts:{targets:'balloons',count:8,time:45,weapon:'rifle'},objective:'Shoot down the charge balloons before they drift over town',
   say:[['vane','Eight aloft! Kindly burst them, they are going to the Methodists!']]},
  {type:'wait',seconds:3,say:[['clem','Well. That was two hundred dollars of noise.'],['vane','Patience! A cloud is like a bank, sir. First it must gather.',{any:'Patience! A cloud is like a bank, {sir|madam}. First it must gather.'}],['bonnie','He keeps checking his watch, not the sky.',{any:true,dillinger:'He keeps looking at his watch. I know that look. He\'s got a train.',st_clair:'He\'s watching his watch. An honest fraud watches the sky, at least while people are looking.'}]]},
  {type:'sneak',at:at('boise_hotel'),detectors:['clerk'],objective:"Slip into Vane's room at the Crystal Hotel",checkpoint:true,spawn:[ped('clerk','man_town','Hotel clerk','boise_hotel',{behavior:'guard'})]},
  {type:'interact',at:at('boise_hotel',1,-2),prompt:"Open Vane's trunk",hold:2,objective:"Search Vane's trunk"},
  talk(['bonnie','Weather Bureau wires. Dozens. He\'s not making rain, he\'s reading the forecast and turning up a day early.',{any:true,st_clair:'Weather Bureau wires. Dozens. He doesn\'t make it rain. He gets the result early and takes bets on it. I know that game, and I hanged a man\'s reputation for it once.'}],['clyde','What does the last one say?',{any:true,if:{party:2}}],
   ['bonnie','"No precipitation thirty days." And under it, a train timetable and a clean shirt. He\'s running tonight.',{any:true}],['bonnie','Clyde, look at the rest of it, though. These charts. Every county, every acre plowed. Dates. They go up to 1940.',{any:'Look at the rest of it, though. These charts. Every county, every acre plowed. Dates. They go up to 1940.',bonnie:'{other}, look at the rest of it, though. These charts. Every county, every acre plowed. Dates. They go up to 1940.',floyd:'Look here, though. These charts. That\'s every county, and every acre turned over. That\'s my folks\' county. He\'s got it dated. They go up to 1940.'}]),
  {type:'chase',key:'vane_car',distance:14,path:['kansas_racetrack','drive_diner','commerce_mine'],objective:'Catch the Professor',checkpoint:true,music:'chase',failIf:[{dead:'vane'}],
   spawn:[car('vane_car','buick_roadster',road('kansas_racetrack',-150,30),{driver:'vane',color:'#7a1f1f'})],say:[['clyde','For a doctor of rain he surely can raise a dust.',{any:true,nelson:'Look at him go! The professor can DRIVE!'}]]},
  {type:'hold_up',key:'vane',objective:'Make Vane pull over',failIf:[{dead:'vane'}]},
  talk(['vane','All right. All right. Cornelius Vane is a con man. Carl Vance, though, was twelve years with the Weather Bureau.'],
   ['vane','I drew those charts. You plow up grass that held the ground down for ten thousand years, and the ground leaves. I told them in 1929. I gave them the month. They told me to take a rest.'],['bonnie','So you sell them rain.',{any:true,floyd:'So you sell it to them. Rain.'}],
   ['vane','They would not pay me a cent for the truth, miss. I tried that first.',{any:'They would not pay me a cent for the truth. I tried that first.'}]),
  {type:'choice',prompt:'Two hundred dollars of other people\'s money, and a trunk full of bad news.',options:[
   {id:'refund',text:'Take the money back to the town',goto:'refund',effects:{sympathy:5,flags:{dust_rain_refund:true,dust_rain_charts:false,dust_rain_split:false}}},
   {id:'charts',text:'Let him keep it. Take the charts to Clem',goto:'charts',effects:{sympathy:1,flags:{dust_rain_refund:false,dust_rain_charts:true,dust_rain_split:false}}},
   {id:'split',text:'Split it with him. Everyone got a show',goto:'split',effects:{money:100,sympathy:-4,flags:{dust_rain_refund:false,dust_rain_charts:false,dust_rain_split:true}}}]},
  {type:'label',name:'refund'},talk(['vane','Tell them the vapors were unwilling. And tell the old fellow to sell, and go. He will not. They never do.']),{type:'jump',to:'rain'},
  {type:'label',name:'charts'},talk(['vane','You want these? Nobody has ever wanted these. The second week of May, 1934. I have it underlined. Be somewhere else.']),{type:'jump',to:'rain'},
  {type:'label',name:'split'},talk(['vane','A hundred each. You would have done well in pluviculture.'],['bonnie','I feel like I need a bath.',{any:true,blanche:'I want to wash my hands. I\'m going to go on wanting to.'}],['vane','Then you had better leave Oklahoma.']),
  {type:'label',name:'rain'},
  {type:'goto',at:'boise_store',radius:8,objective:'Go back and tell Clem',checkpoint:true},
  {type:'wait',seconds:5,weather:'rain',spawn:[CLEM('boise_store'),ped('dancers','farmer','Townsman','boise_city',{count:6,spread:9})],say:[['bonnie','Clem, that man was a... is that...',{any:true}],['clem','Hush.']]},
  {type:'photograph',at:'boise_city',objective:'Take a picture. Nobody will believe it',say:[['clem','Forecast said thirty days, you tell me. Well. Four minutes. Forecast was wrong about four minutes.']]},
  ...when('dust_rain_refund','rf',[talk(['clem','And the money back besides. Don\'t tell Hattie it rained for free. She\'ll want to know why we ever paid for it.'])],
   when('dust_rain_charts','rc',[talk(['clem','Colored pencils. May, 1934. I\'ll put it by the almanac. If he\'s right, I\'ll wish I hadn\'t read it.'])],[talk(['clem','Two hundred dollars. Four minutes. I make that fifty dollars a minute. Worth it, near enough. He split it with anybody, you suppose?'],['clyde','Couldn\'t say.',{any:true,nelson:'Don\'t look at me.',ma_barker:'I\'m sure I don\'t know. Eat something.'}])]))],
 rewards:{money:25,sympathy:4,fame:1,items:{road_map:1},unlock:{flags:{dust_rainmaker:true}}},
 medals:[{id:'eight_for_eight',text:'Shoot with better than 60% accuracy',test:'accuracy>60'},{id:'pluviculturist',text:'Finish in under 12 minutes',test:'time<720'},{id:'dry_run',text:'Take no damage',test:'noDamage'}],
 news:{headline:'IT RAINED',body:'Boise City, Okla. Four minutes, Thursday, beginning at ten past six. Several residents stood in it. Scientific men differ as to the cause.'}},

//------------------------------------------------------------------ 4 ---
{id:'sm_dustbowl_pike',title:'What the Preacher Keeps',kind:'side',theme:'dustbowl',date:'December 1932. Boise City, Oklahoma',
 giver:{name:'Hattie Yoder',preset:'woman_town',location:'boise_store',resident:'hattie_yoder'},
 requires:{missions:['sm_dustbowl_witch'],heatMax:2,afterDay:275},
 blurb:"Brother Pike's collection plate never adds up, and there is a lamp burning under the tabernacle at three in the morning.",
 setup:{hour:21,weather:'cloudy'},
 stages:[
  {type:'dialogue',with:'hattie',spawn:[HATTIE(at('boise_store'))],lines:[
   ['hattie','Last Sunday\'s plate: nineteen dollars and sixty cents. I passed it myself. Monday Brother Pike banks six. I have eight weeks of that written down.'],
   ['clyde','You want us to rob a preacher?',{any:true,blanche:'You want us to go through a minister\'s things?',dillinger:'I don\'t work churches, Mrs. Yoder. My father\'d hear of it.',nelson:'You want me to stick up a preacher.'}],['hattie','I want to know if he\'s robbing us. And another thing. He buys soup bones for one man. For one man, Mister Barrow, he buys nine pounds.',{any:'I want to know if he\'s robbing us. And another thing. He buys soup bones for one man. For one man, he buys nine pounds.'}]]},
  {type:'sneak',at:at('boise_church'),detectors:['pike'],objective:'Slip into the Prairie Tabernacle while Pike is outside',checkpoint:true,spawn:[PIKE('boise_church',{behavior:'wander'})]},
  {type:'interact',at:at('boise_church',0,-4),prompt:'Lift the boards behind the pulpit',hold:2.5,objective:'Search behind the pulpit'},
  {type:'dialogue',checkpoint:true,spawn:[ADELE(below('boise_church',1.5,-3),{essential:true}),ped('hidden','farmer','Lodger',below('boise_church',-1,2),{count:4,spread:4,behavior:'sit'})],lines:[
   ['adele','If you are from Mr. Crane, I should tell you I have a hat pin.'],['bonnie','We\'re from Hattie. Who are you?',{any:true,ma_barker:'Put that pin down before you hurt yourself. Hattie sent us. Who are you?'}],
   ['adele','Adele Winslow. I kept the books at the Cimarron State Bank for nine years. I understand I have run away to Mexico with four thousand dollars.'],
   ['bonnie','You haven\'t gone very far.',{any:true,dillinger:'You didn\'t get much of a start.'}],['adele','Sixty yards. There are eleven of us down here, off four farms. Brother Pike feeds us. He is a dreadful cook.']]},
  {type:'dialogue',with:'pike',lines:[
   ['pike','So. You have found where the money goes. I have preached against liars for thirty years, and every Monday I walk into that bank and lie.'],
   ['clyde','Why not just say so?',{any:true,nelson:'So say so! Stand up and say so!'}],['pike','Because half the people who sleep in my cellar were put there by a man who sits in my front pew. He sings beautifully.'],
   ['adele','Mr. Crane keeps two ledgers. One for the examiner and one that is true. I took the true one. It is in the weigh house up at the elevator, under W.']]},
  {type:'goto',at:'kansas_grain',radius:12,objective:'Fetch the ledger from the grain elevator',checkpoint:true},
  {type:'minigame',game:'lockpick',opts:{difficulty:2},objective:'Pick the weigh house lock'},
  {type:'collect',keys:['ledger'],objective:'Find the ledger under W',spawn:[pick('ledger','crane_ledger',"Crane's true ledger",'kansas_grain')],onDone:{flags:{dust_ledger:true}},
   say:[['bonnie','"Vogel, paid in full, March." Paid in full! And he sent men to take it anyway!',{any:true,floyd:'"Vogel, paid in full, March." Paid! They\'d paid it! And he sent men anyway!',st_clair:'"Vogel, paid in full, March." Paid in full. I\'ve dealt with gangsters who\'d be ashamed of this page.'}]]},
  ...when('dust_pell_helped','lm',[
    {type:'dialogue',spawn:[ped('pell','farmer','Horace Pell',at('kansas_grain',34,30),{essential:true,resident:'horace_pell'})],lines:[['pell','I said Horace Pell pays his debts. Crane has seen the light under the church. Six men, with coal oil. They\'re waiting for two more, so you have a few minutes.'],['clyde','Best dry hole I ever sold.',{any:'Best dry hole anybody ever sold.',st_clair:'The best dry hole I ever sold, and I\'ve sold some.'}]]},
    {type:'goto',at:'boise_church',radius:12,objective:"Get back to the tabernacle ahead of Crane's men",timeLimit:240},
    {type:'interact',at:at('boise_church'),prompt:'Soak the pews and bar the door',hold:3,objective:'Get ready for them'}],
   [{type:'goto',at:'boise_church',radius:12,objective:'Smoke over the tabernacle. Get back there',timeLimit:200,say:[['clyde','That\'s no stove.',{any:true,ma_barker:'That isn\'t anybody\'s stove.'}]]}]),
  {type:'defend',at:at('boise_church'),seconds:75,objective:'Keep the firebugs out of the tabernacle',checkpoint:true,music:'shootout',failIf:[{dead:'adele'}],
   say:[['pike','I have a shotgun somewhere. It was my father\'s. He was a Baptist.']],
   waves:[{delay:3,spawn:[ped('torch_a','gangster',"Crane's man",'boise_city',{behavior:'hostile',weapon:'revolver',count:3,spread:5})]},
    {delay:32,spawn:[ped('torch_b','gangster',"Crane's man",'boise_hotel',{behavior:'hostile',weapon:'shotgun',count:3,spread:5})]}]},
  talk(['adele','They will come back. He cannot let me add things up aloud.'],['pike','Then go tonight, child. Wes Tolliver will fly you. He is a sinner, but he is punctual.']),
  {type:'escort',key:'adele',at:'enid_airfield',objective:'Get Adele to Wes Tolliver at Enid Airfield',checkpoint:true,failIf:[{dead:'adele'}],
   spawn:[ped('tail_man','gangster',"Crane's driver",'enid_armory',{behavior:'drive',weapon:'revolver'}),car('tail_car','chevrolet_confederate',road('enid_armory'),{driver:'tail_man'})],
   say:[['adele','You are driving fourteen miles over the posted speed.'],['clyde','Yes, ma\'am.',{any:true,nelson:'What? She\'s got more in her.',kelly:'Is that all?'}],['adele','I was not complaining.']]},
  {type:'dialogue',with:'wes',spawn:[WES(at('enid_airfield',18,0))],lines:[['wes','One lady, one valise, no questions. Where to? She\'ll do ninety if I hold my breath.']]},
  {type:'choice',prompt:'Where should Adele go?',options:[
   {id:'press',text:'To Opal Reeves at the Dallas Dispatch',effects:{fame:1,flags:{dust_adele_press:true,dust_adele_westdallas:false}}},
   {id:'nell',text:"To Nell Ortega's back room in West Dallas",effects:{sympathy:2,flags:{dust_adele_press:false,dust_adele_westdallas:true}}}]},
  tell({josiah_pike:15,adele_winslow:15,hattie_yoder:10},['adele','Miss Parker. When you get to the front pew, look at his shoes. Everyone in this county has had their shoes resoled but him.',{any:'You. When you get to the front pew, look at his shoes. Everyone in this county has had their shoes resoled but him.'}],['bonnie','I\'ll look.',{any:'Shoes. All right.',bonnie:'I\'ll look.',dillinger:'I always look at the shoes. It\'s how you spot a cop.',st_clair:'I always do.'}],['wes','Hang on to your hat pin.'])],
 rewards:{money:60,sympathy:7,fame:1,items:{lockpick:1},unlock:{flags:{dust_adele_safe:true}}},
 medals:[{id:'church_mouse',text:'Enter the tabernacle unseen',test:'stealth'},{id:'standing_tall',text:'Take no damage',test:'noDamage'},{id:'night_flight',text:'Finish in under 14 minutes',test:'time<840'}],
 news:{headline:'TABERNACLE FIRE HALTED',body:'Coal oil was found splashed on the porch of the Prairie Tabernacle, Boise City, Wednesday night. Brother Josiah Pike held service as usual. Attendance, he remarked, was up by eleven.'},
 epilogue:'The plate has balanced every Sunday since. Hattie checks.'},

//------------------------------------------------------------------ 5 ---
{id:'sm_dustbowl_crane',title:'The Man from Washington',kind:'side',theme:'dustbowl',date:'8 March 1933. The Bank Holiday',
 giver:{name:'Opal Reeves',preset:'woman_town',location:'dallas_paper',resident:'opal_reeves'},
 requires:{missions:['sm_dustbowl_pike'],heatMax:1,afterDay:372},
 blurb:'Every bank in America is shut until a government examiner says otherwise. Silas Crane has never met a government examiner.',
 setup:{hour:8,weather:'clear'},
 stages:[
  {type:'dialogue',with:'opal',spawn:[OPAL(at('dallas_paper')),ADELE(at('dallas_paper',2,-1),{essential:true})],lines:[
   ['opal','I can print Adele\'s ledger. He\'ll sue, and he\'ll say she forged it. What I can\'t print is his own mouth saying it.'],
   ['adele','He is expecting an examiner. They all are. He will have ironed something.'],
   ['bonnie','Say that again. He\'s expecting a stranger in a good coat, and he doesn\'t know the face?',{any:true,st_clair:'Say that again, slowly. He\'s expecting a stranger in a good coat, and he doesn\'t know the face.'}],['clyde','I know that look. I\'ve been to jail over that look.',{any:'I know that look. People have been to jail over that look.',floyd:'I don\'t own a good coat. I just want that said.',nelson:'What? What\'d she say? Why\'s everybody smiling?',if:{party:2}}]]},
  ...when('dust_adele_westdallas','aw',[talk(['adele','Mrs. Ortega sends tamales. I have put her credit book in order. She cried. I believe it was joy.'])],[talk(['adele','Miss Reeves lets me check the crossword. There was an error on Tuesday.'])]),
  {type:'collect',keys:['letterhead','coat'],objective:'Gather a letterhead and a respectable coat',spawn:[pick('letterhead','treasury_letterhead','Treasury letterhead',at('dallas_paper',-2,-3)),pick('coat','examiner_coat','Good wool coat','dallas_tailor')],
   say:[['opal','The letterhead is real. A man from the Treasury left it on my desk along with his telephone number.']]},
  {type:'steal',vehicle:'gov_car',objective:'Borrow a car the government would drive',checkpoint:true,spawn:[car('gov_car','plymouth',road('love_field',46,34),{color:'#14161a',locked:true})],
   say:[['clyde','Black Plymouth, out at Love Field. Belongs to a man inspecting the runway. Nobody inspects anything in under an hour.',{any:true,nelson:'Black Plymouth, out at Love Field. Government plates. Ugly car. I hate to be seen in it.'}]]},
  {type:'goto',at:'boise_bank',radius:16,inVehicle:true,objective:'Drive to the Cimarron State Bank in Boise City',failIf:[{vehicleDestroyed:'gov_car'}]},
  {type:'dialogue',checkpoint:true,spawn:[CRANE(at('boise_bank',0,-2))],lines:[
   ['crane','Madam. Forgive me, we had expected a gentleman.',{any:'Good morning. Forgive me, we had expected somebody older.'}],['bonnie','The President expected a banking system, Mr. Crane. We must all bear up.',{any:true,kelly:'Expect the unexpected, Mr. Crane. That\'s... Treasury policy.',as:'examiner'}],['bonnie','Mrs. Prentiss, Comptroller\'s office. This is my driver. He doesn\'t speak.',{any:'Prentiss, Comptroller\'s office. I don\'t care to sit.',dillinger:'Prentiss, Comptroller\'s office. Nice counter you\'ve got. What is that, forty-four inches?',kelly:'Prentiss. Comptroller\'s office. You may have heard of me. I hope not.',ma_barker:'Mrs. Prentiss, Comptroller\'s office. Don\'t slouch.',st_clair:'Mrs. Prentiss, Comptroller\'s office. I\'ll have the chair by the light, and I\'ll have the ledgers, and I\'ll have quiet.',as:'examiner'}],['clyde','...',{any:true,nelson:'(To the ceiling.) One. Two. Three. Four.',as:'driver',if:{party:2}}],
   ['crane','Quite. Which would you care to see first?',{any:true}]]},
  {type:'choice',prompt:'What does an examiner ask for first?',options:[
   {id:'shoes',text:'"Your cash book. And where did you get those shoes?"',effects:{flags:{dust_crane_bluffed:true}}},
   {id:'vault',text:'"Open the vault."',goto:'wary',effects:{flags:{dust_crane_bluffed:false}}}]},
  talk(['crane','My... Dallas, madam. They were a gift.',{any:'My... Dallas. They were a gift.'}],['bonnie','From?',{any:true,st_clair:'A gift. From whom?',as:'examiner'}],['crane','From Mr. Whitlock. Of the First Republic.'],['bonnie','Write that down, driver.',{any:'Write that down.',st_clair:'Write that down, somebody. No. I\'ll write it down. I\'d like to.',as:'examiner'}]),{type:'jump',to:'books'},
  {type:'label',name:'wary'},
  {type:'dialogue',heat:1,lines:[['crane','The vault, on a holiday? The order expressly forbids it. Miss Tuttle, would you step across and telephone the deputy.'],['clyde','Ma\'am, we\'re going to want to hurry.',{any:'We\'re going to want to hurry.',ma_barker:'That young woman\'s gone for the law. I\'d want my hat, if I were us.',as:'driver'}]]},
  {type:'label',name:'books'},
  {type:'photograph',at:at('boise_bank',2,-4),objective:'Photograph the examiner\'s ledger on his desk',checkpoint:true,say:[['bonnie','Two sets of books. This one says Minna Vogel never paid a dime. Smile, Silas.',{any:true,st_clair:'Two sets of books. The hand\'s the same in both, but he presses harder when he\'s lying. Hold still, Mr. Crane, I want the date in.',as:'examiner'}]]},
  {type:'chase',key:'crane_car',distance:14,path:['enid_armory','enid_airfield'],objective:'Crane has gone out the back. Catch him',checkpoint:true,music:'chase',failIf:[{dead:'crane'}],
   spawn:[car('crane_car','packard',road('boise_city'),{driver:'crane',color:'#202a22'})],say:[['clyde','Driver does speak, now and then. Hold on.',{any:true,nelson:'HA! He\'s running! In a BUICK! Hold on to something!',as:'driver'}]]},
  {type:'hold_up',key:'crane',objective:'Bring Crane to a stop',failIf:[{dead:'crane'}]},
  talk(['crane','Take it. Open it. Go on.'],['clyde','This is paper. This whole suitcase is paper.',{any:true,dillinger:'This is newspaper. I\'ve carried some bad suitcases, but this is just the news.',kelly:'Paper! It\'s all paper! I\'ve been frightened of a man with a suitcase of PAPER?'}],['crane','There has been no money in the Cimarron State Bank since June. I owe it all to Harlan Whitlock in Dallas. He takes a farm a month as interest. When I had no bad farms left to give him I gave him good ones.'],
   ['bonnie','Paid in full ones.',{any:true,as:'examiner'}],['crane','I have not slept, Mrs. Prentiss. I have wanted someone to come through that door for two years. Regrettably, I had rather hoped they would be real.',{any:'I have not slept. I have wanted someone to come through that door for two years. Regrettably, I had rather hoped they would be real.'}]),
  ...when('dust_calico_sold','cs',[talk(['bonnie','Here\'s our ghost town. "Old Calico, with hot spring."',{any:true,st_clair:'And here is our ghost town. "Old Calico, with hot spring." You carried it at cost. I\'m touched.'}],['crane','I took a towel. I took my mother.'],['clyde','I won\'t lie to you, Silas. That was a good day.',{any:true,kelly:'I\'m sorry, Silas. That was the best day I\'ve had in Oklahoma.'}])]),
  {type:'choice',prompt:'Silas Crane, and a suitcase with every deed in the county.',options:[
   {id:'law',text:'Hand him and the ledger to Deputy Beecham',goto:'law',effects:{fame:1,flags:{dust_crane_law:true,dust_crane_deeds:false,dust_crane_ran:false}}},
   {id:'deeds',text:'Make him sign the deeds back in front of the whole town',goto:'deeds',effects:{sympathy:6,flags:{dust_crane_law:false,dust_crane_deeds:true,dust_crane_ran:false}}},
   {id:'ran',text:'Let him run. The gold watch and his roll stay here',goto:'ran',effects:{money:260,sympathy:-5,flags:{dust_crane_law:false,dust_crane_deeds:false,dust_crane_ran:true}}}]},
  {type:'label',name:'law'},
  {type:'deliver',ped:'crane',at:'boise_city',objective:'Take Crane to Deputy Beecham in town',spawn:[BEECHAM('boise_store')]},
  ...when('dust_beecham_saved','bs',[talk(['beecham','Two strangers brought me a banker. That\'s how I\'ll write it. Two strangers. Mary says to tell the strangers hello.',{any:'Some strangers brought me a banker. That\'s how I\'ll write it. Strangers. Mary says to tell the strangers hello.'}])],
   [{type:'dialogue',lines:[['beecham','I\'ll take him. Then I\'m going to count to a hundred, because I know the sound of that motor. You drove past me once.',{any:'I\'ll take him. Then I\'m going to count to a hundred, because I know the sound of that motor. It drove past me once.'}],['clyde','Start counting.',{any:true,nelson:'Count. Slow.'}]]},{type:'escape',heatBelow:1,heat:2,objective:'Get clear of Cimarron County'}]),
  {type:'jump',to:'done'},
  {type:'label',name:'deeds'},
  {type:'deliver',ped:'crane',at:'boise_church',objective:'Take Crane to the tabernacle steps',spawn:[PIKE('boise_church'),MINNA('boise_city'),ped('town','farmer','Townsman','boise_city',{count:8,spread:8})]},
  {type:'interact',at:'boise_church',prompt:'Hand him the pen',hold:3,objective:'Watch him sign all forty-three',say:[['pike','The front pew has something to say, friends. Give him room.'],['minna','I will hold the ink.']]},
  tell({silas_crane:20,josiah_pike:10,minna_vogel:10},['crane','Forty-three. It is a curious thing. I believe my hand has stopped shaking.'],['pike','There is soup in the cellar, Silas. It is not good.']),{type:'jump',to:'done'},
  {type:'label',name:'ran'},
  talk(['crane','You are letting me go?'],['clyde','I\'m letting you go broke. See how you like the road.',{any:true,floyd:'I\'m turning you out, is all. Same as you done. See how you like the road.'}],['bonnie','And the deeds?',{any:true,floyd:'And the deeds? What about folks\' deeds?'}],['clyde','They\'ll be tied up in some court till we\'re all dead. I know. I know it.',{any:'They\'ll be tied up in some court till we\'re all dead.',st_clair:'In chancery, until everybody in this county is dead. I\'m sorry. That\'s what it costs to let him run, and we ought to have read it first.',if:{party:2}}]),
  {type:'label',name:'done'},
  {type:'goto',at:'dallas_paper',radius:8,objective:'Bring Opal the photograph'},
  {type:'dialogue',with:'opal',spawn:[OPAL('dallas_paper')],lines:[['opal','"Gift of Harlan Whitlock." Oh, that\'s lovely. My editor plays golf with Harlan Whitlock.'],['bonnie','Will he print it?',{any:true,st_clair:'And will he print it?'}],['opal','Page nine. Under the corset advertisement. But I\'ll know, and he\'ll know I know.']]}],
 rewards:{money:120,sympathy:6,fame:4,items:{camera_film:2},unlock:{flags:{dust_crane_done:true,dust_whitlock_exposed:true}}},
 medals:[{id:'no_shots',text:'Nobody killed',test:'noKills'},{id:'government_property',text:'Return a car above 70% health',test:'vehicleHealth>70'},{id:'brisk_audit',text:'Finish in under 16 minutes',test:'time<960'}],
 news:{headline:'BOISE CITY BANK SHUT UNTIL A RECEIVER COMES',body:'A lady examiner of whom the Treasury has no record found the Cimarron State Bank to contain no money. Paid-up mortgages had been passed to a Dallas concern. The concern is a friend of this newspaper and is not named.'},
 epilogue:'The Cimarron State Bank stood all spring with boards on its windows, and SIXTY FEET, AND SWEET chalked across them. When the receiver took them down in July he kept the one with the writing on.'},

//------------------------------------------------------------------ 6 ---
{id:'sm_dustbowl_green',title:'Paris Green',kind:'side',theme:'dustbowl',date:'May 1933. Enid Airfield',
 giver:{name:'Wes Tolliver',preset:'worker',location:'enid_airfield',resident:'wes_tolliver'},
 requires:{heatMax:2,afterDay:440},
 blurb:'Nine head of Double R cattle dropped dead at the tank. The ranch blames the relief camp, and the ranch is loading rifles.',
 setup:{hour:11,weather:'heat'},
 stages:[
  {type:'dialogue',with:'wes',spawn:[WES(at('enid_airfield',18,0)),prop('sacks','sack',at('enid_airfield',22,4),{count:4,spread:2})],lines:[
   ['wes','You ever see a grasshopper eat a fence? They like the salt where your hands go. I\'ve been dusting for the county since April. Fifteen dollars a week and all the dust you can swallow.'],
   ['wes','Listen, I wouldn\'t ask, only it\'s June\'s people. Somebody poisoned Hank Dillard\'s stock tank, and Hank says it was the camp. June never hurt a thing in her life. You find out who did it. I\'d go myself, but I am...'],['bonnie','You\'re drunk, Wes.',{any:true,blanche:'You\'ve been drinking, Mr. Tolliver.'}],['wes','I\'m convalescing.']]},
  {type:'goto',at:at('cattle_ranch',32,30),radius:12,objective:'Drive to the Double R Ranch'},
  {type:'dialogue',checkpoint:true,spawn:[HANK(at('cattle_ranch',34,32)),ped('hand','worker','Ranch hand',at('cattle_ranch',38,28),{count:2,spread:4,weapon:'rifle',behavior:'guard',faction:'civilian'})],lines:[
   ['hank','Say your piece and stay off my grass. There\'s not enough of it to stand on.'],['clyde','Somebody told us you lost some cattle.',{any:true,floyd:'We heard you lost some cattle, mister. I\'m sorry for it.'}],['hank','I didn\'t lose them. I know right where they are. They\'re lying down.']]},
  ...when('dust_lion_done','ir',[talk(['hank','You\'re the ones who caught Dutch with his hand in my herd. So you have till sundown. Anyone else would have till I finished talking.'])],[talk(['hank','You have till sundown. Then I\'m going up to that camp with a dozen men, and I\'m not bringing pie.'])]),
  {type:'photograph',at:at('cattle_ranch',-64,46),objective:'Photograph the stock tank',spawn:[prop('tank','water_trough',at('cattle_ranch',-64,46)),prop('bones','cattle_carcass',at('cattle_ranch',-70,52),{count:4,spread:9})]},
  {type:'interact',at:at('cattle_ranch',-62,44),prompt:'Wipe a finger along the rim',hold:2,objective:'Search around the tank for clues',say:[['bonnie','Green. Like a cheap ring.',{any:true,blanche:'It\'s green, like a cheap ring. I wouldn\'t lick that.',nelson:'It\'s green. It come off on my finger. It come off on my FINGER, is that BAD?'}]]},
  {type:'interact',at:at('cattle_ranch',-78,40),prompt:'Look for tracks',hold:2,objective:'Look for tracks',say:[['clyde','Cattle. Wind. That\'s all there is. Nobody walked up to this tank, and nobody drove.',{any:true}],['bonnie','So how does poison walk?',{any:true,nelson:'So how\'d it get in there? Poison don\'t walk.'}]]},
  {type:'collect',keys:['sample','scrap'],objective:'Take a water sample and the scrap on the wire',spawn:[pick('sample','tank_water','Tank water',at('cattle_ranch',-65,42)),pick('scrap','sack_scrap','Scrap of paper sack',at('cattle_ranch',-84,48))],
   say:[['bonnie','Green dust on every post, all on the one side. It\'s ten feet up the windmill, Clyde.',{any:'Green dust on every post, all on the one side. It\'s ten feet up the windmill.',bonnie:'Green dust on every post, all on the one side. It\'s ten feet up the windmill, {other}.',floyd:'Green dust on every post, all on the one side. And ten feet up the mill. Nobody reaches ten foot up with a bucket.'}],['clyde','...'],['clyde','I\'d like to be wrong about something.',{any:true,floyd:'I\'d like it to be somebody I didn\'t care for.'}]]},
  {type:'goto',at:'dallas_hospital',radius:8,objective:'Take the sample to Dr. Voss at Parkland',checkpoint:true},
  {type:'dialogue',with:'voss',spawn:[VOSS(at('dallas_hospital'))],lines:[
   ['voss','Copper acetoarsenite. Paris green. Lovely color, they used to put it in wallpaper. It killed Victorians.'],['voss','Farmers mix it with bran for grasshoppers. Spread by hand, or, if one is very modern, by aeroplane.'],['bonnie','By aeroplane.',{any:true,nelson:'From a plane. From a PLANE. That drunk son of a...'}],
   ['voss','You do not look surprised, Miss Parker. You look sad. That is generally the harder diagnosis.',{any:'You do not look surprised. You look sad. That is generally the harder diagnosis.'}]]},
  {type:'race',checkpoints:['grapevine_store','red_river_bridge','enid_armory','relief_camp'],laps:1,rivals:[],timeLimit:420,objective:"Sundown. Beat Hank's riders to the relief camp",music:'chase',checkpoint:true},
  {type:'defend',at:at('relief_camp'),seconds:45,objective:'Hold the hotheads back until Hank will listen',music:'tension',spawn:[JUNE(at('relief_camp',4,3)),ped('family','drifter','Camp family',at('relief_camp',-6,-5),{count:5,spread:5,behavior:'cower'})],failIf:[{dead:'june'}],
   say:[['june','There are thirty-one sick people behind me, and I\'m in a very poor mood!']],
   waves:[{delay:2,spawn:[ped('rider','worker','Hothead',at('relief_camp',30,24),{behavior:'hostile',weapon:'fists',count:4,spread:5})]}]},
  {type:'dialogue',checkpoint:true,spawn:[HANK(at('relief_camp',8,8))],lines:[['hank','That\'s enough! I said enough, you fools, put him down. You. You had till sundown. Who killed my cattle?']]},
  {type:'choice',prompt:'Wes was flying. Wes was drunk. Wes does not even know.',options:[
   {id:'told',text:'Tell the truth. It was Wes, and he had no idea',goto:'told',effects:{sympathy:3,flags:{dust_wes_told:true,dust_wes_wind:false,dust_wes_crane:false}}},
   {id:'wind',text:'Say it was grasshopper bait, carried on the wind',goto:'wind',effects:{flags:{dust_wes_told:false,dust_wes_wind:true,dust_wes_crane:false}}},
   {id:'crane',text:'Say the bank did it. They will believe anything of the bank',goto:'blame',effects:{sympathy:-2,flags:{dust_wes_told:false,dust_wes_wind:false,dust_wes_crane:true}}}]},
  {type:'label',name:'told'},
  talk(['hank','Tolliver. That pickled fool. I taught him to ride.'],['june','He asked you to find out? He sent you?'],['bonnie','He was worried about you.',{any:true,blanche:'He was worried for you, Miss Hadley. I think he generally is.'}],['june','Then I\'d better be the one who tells him.']),
  {type:'goto',at:at('enid_airfield',18,0),radius:9,objective:'Go with the news to the airfield',spawn:[WES(at('enid_airfield',18,0),{behavior:'sit'})]},
  {type:'wait',seconds:3},
  tell({wes_tolliver:-10,june_hadley:15,hank_dillard:15},['wes','Nine head. And it could have been the well. It could have been June\'s well.'],['wes','Hand me that bottle. No. I want to watch it go out on the ground. There. That\'s the most liquid this field has seen since March.']),{type:'jump',to:'green_end'},
  {type:'label',name:'wind'},
  talk(['hank','The wind. Sure. It\'s had everything else.'],['june','You know more than that.'],['clyde','I know he\'ll be up there again tomorrow, with a flask between his knees.',{any:'He\'ll be up there again tomorrow, with a flask between his knees. That\'s what I know.',ma_barker:'I know this. He\'ll be up there again tomorrow with a flask between his knees, and nobody\'s said a word to him.'}]),
  {type:'interact',at:at('enid_airfield',22,4),prompt:'Empty the flask and leave the green scrap in its place',hold:3,objective:'Leave Wes a message at the airfield',say:[['bonnie','He\'ll work it out. He\'s slow, not stupid.',{any:true,blanche:'I folded it and put it where the bottle goes. He\'ll see it. He\'ll see it every time.',floyd:'He\'ll work it out. Man just needs to be let sit with it.'}]]},{type:'jump',to:'green_end'},
  {type:'label',name:'blame'},
  tell({june_hadley:-15},['hank','The bank. Of course it was the bank.'],['june','You\'re lying. I don\'t know what about, but I\'ve been lied to by dying men, and they were better at it.']),
  ...when('dust_crane_done','cx',[talk(['hank','Only the bank has been boards and nails since March.'],['clyde','It was a Dallas man bought the paper. Whitlock. He has still got cars out here.',{any:true}],['hank','Has he. Has he, now.'])]),
  {type:'destroy',keys:['bank_sign_car'],objective:'Too late. They have found a car from the bank. Wreck it before they get to the driver',spawn:[car('bank_sign_car','bank_car',road('kansas_racetrack',-150,30),{locked:true})]},
  {type:'label',name:'green_end'},
  {type:'escape',heatBelow:1,objective:'Leave quietly'}],
 rewards:{money:50,sympathy:4,fame:1,items:{jerky:3,jerrycan:1},unlock:{flags:{dust_green_done:true}}},
 medals:[{id:'peacemaker',text:'Nobody killed',test:'noKills'},{id:'before_sundown',text:'Finish in under 15 minutes',test:'time<900'},{id:'untouched',text:'Take no damage',test:'noDamage'}],
 news:{headline:'COUNTY HALTS GRASSHOPPER FLIGHTS',body:'Aerial dusting is suspended west of Enid after cattle losses at the Double R. The county reminds stockmen that Paris green is not a feed.'},
 epilogue:'Hank Dillard moved his tank to the other side of the windmill, and sent a side of beef up to the relief camp. The note on it said only that it was a different herd.'},

//------------------------------------------------------------------ 7 ---
{id:'sm_dustbowl_forty',title:'Forty Steps',kind:'side',theme:'dustbowl',date:'November 1933. Sixty-Six Diner',
 giver:{name:'Nora Lyle',preset:'waitress',location:'drive_diner',resident:'nora_lyle'},
 requires:{heatMax:2,afterDay:610},
 blurb:'Two years ago a mail driver vanished with a railroad payroll. Last night the wind moved a sand dune, and his truck was under it.',
 setup:{hour:17,weather:'cloudy',weapons:{revolver:24}},
 stages:[
  {type:'dialogue',with:'nora',spawn:[ped('nora','waitress','Nora Lyle',at('drive_diner'),{resident:'nora_lyle',essential:true})],lines:[
   ['nora','Coffee is a nickel. If you are here to look at the thief\'s wife, that is a nickel too.'],['bonnie','We only came for the coffee.',{any:true,blanche:'Just coffee, thank you. And I\'m sorry for people who say the other thing.',nelson:'Coffee. Just coffee. I don\'t look at anybody\'s wife, I got a wife.'}],
   ['nora','Two years I have been hearing that Everett drove off with six hundred dollars and a redhead. Then this morning Dell Harker comes in, that sleeps in the dead farm past Boise City, and he says the wind has dug a mail truck out of the ground.'],
   ['nora','Dot would take my tables. It is not the tables. I cannot go. Do you see? If there is a redhead\'s comb in that cab I would sooner a stranger found it.']]},
  {type:'goto',at:at('dust_farm',46,40),radius:14,objective:'Drive to the abandoned farm past Boise City',weather:'duststorm'},
  {type:'interact',key:'mail_truck',prompt:'Clear the sand from the cab',hold:4,objective:'Dig out the mail truck',checkpoint:true,
   spawn:[car('mail_truck','truck_mail',at('dust_farm',48,42),{locked:true}),prop('drift','sand_drift',at('dust_farm',51,45))],
   say:[['clyde','Empty. No driver. Keys still in it.',{any:true,nelson:'Empty. Keys are in it. Nobody leaves the keys in it.'}],['bonnie','And the payroll bag on the seat. He never took it, Clyde. It was never even opened.',{any:'And the payroll bag on the seat. He never took it. It was never even opened.',bonnie:'And the payroll bag on the seat. He never took it, {other}. It was never even opened.',st_clair:'And here\'s the payroll, sealed. Two years they\'ve called him a thief, and nobody looked under a hill.'}]]},
  {type:'collect',keys:['payroll','watch'],objective:'Take the payroll bag and the watch hanging on the dash',spawn:[pick('payroll','railroad_payroll','Railroad payroll, seal unbroken',at('dust_farm',46,41)),pick('watch','pocket_watch','Watch, stopped at 4:10',at('dust_farm',47,44))]},
  {type:'interact',at:at('dust_farm',42,37),prompt:'Pick up the cord tied to the bumper',hold:1.5,objective:'Something is tied to the bumper',say:[['bonnie','Mail twine. He tied himself on, so he could find his way back to the truck.',{any:true,blanche:'It\'s mail twine. He tied himself to it. So he could find his way back. Oh, that was sensible. That was such a sensible thing to do.'}]]},
  {type:'goto',at:at('dust_farm',34,30),radius:3,onFoot:true,objective:'Follow the twine',say:[['clyde','Knots in it. One every step. Nine. Ten.',{any:true,floyd:'There\'s knots in it. One every step. Nine. Ten.',nelson:'It\'s got knots. Every step, a knot. Nine. Ten. What\'s he counting for?'}]]},
  {type:'goto',at:at('dust_farm',26,23),radius:3,onFoot:true,objective:'Follow the twine',say:[['clyde','Thirty-one. Thirty-two. It ends here. He ran out of string.',{any:true}]]},
  {type:'interact',at:at('dust_farm',22,20),prompt:'Brush away the sand',hold:4,objective:'Look where the twine ends',checkpoint:true,
   say:[['bonnie','Oh. Oh, there he is.',{any:true,nelson:'Hey. Hey, it\'s... yeah. Okay. That\'s him.',ma_barker:'Oh, honey. Oh, there you are.'}],['clyde','That\'s the farmhouse, right there. That\'s the door. He was forty steps from the truck and ten from the porch, and he couldn\'t see it.',{any:true,floyd:'That\'s the house. That\'s the door, there. Forty steps from the truck and ten from the porch, and he couldn\'t have saw it if he\'d had hold of the rail.'}]]},
  {type:'interact',at:'dust_farm',prompt:'Look at the marks on the door',hold:2,objective:'Go up to the farmhouse door',say:[['clyde','Those are from a fist. He didn\'t miss the house. He got here. He knocked.',{any:true,blanche:'Those marks are from a hand. He found the house. He was here. He knocked.'}]]},
  {type:'interact',at:at('dust_farm',0,-2),prompt:'Read the almanac by the stove',hold:3,objective:'Search the farmhouse',say:[
   ['bonnie','"November 9. Somebody at the door in the blow. Did not open. Six of us and bread for two. Called out who is it, and he said something, I could not hear."',{any:true,floyd:'"November 9. Somebody at the door in the blow. Did not open. Six of us and bread for two. Called out who is it, and he said something, I could not hear."'}],['bonnie','"November 10. Quiet now. God forgive me, it was only ten steps. E. Stroud." And then they packed.',{any:true,ma_barker:'"November 10. Quiet now. God forgive me, it was only ten steps. E. Stroud." I had four to feed, once. I\'d like to say I\'d have opened it.'}]]},
  {type:'dialogue',spawn:[ped('harker','farmer','Dell Harker',at('dust_farm',1.5,1.5),{resident:'dell_harker',essential:true})],lines:[['harker','I have slept here a year and burned that almanac a page at a time. I had got as far as October.'],['harker','I always did wonder why a family would walk off and leave a good stove.']]},
  {type:'dialogue',checkpoint:true,spawn:[ped('garrity','man_town','Inspector Garrity','dust_farm',{weapon:'revolver',essential:true})],lines:[
   ['garrity','Garrity, Post Office Inspection Service. Two years I have had a tail on that waitress. I would like the bag, please, and I would like to see everybody\'s hands.'],['clyde','You have a gun out, and there\'s ninety miles of wind behind you.',{any:true,dillinger:'Inspector, you\'ve got a gun out, and there\'s ninety miles of wind right behind you. Call it a tie and come inside.'}],['garrity','I had noticed that, yes.']]},
  {type:'survive',seconds:35,objective:'The storm is on you. Everyone inside until it eases',weather:'duststorm',say:[['garrity','Who is the poor fellow in the yard?'],['bonnie','That\'s Everett Lyle. That\'s your thief.',{any:true,nelson:'That\'s Everett Lyle. That\'s your big thief. You want to frisk him?'}],['garrity','Two years. I used to read her letters.']]},
  {type:'goto',at:at('hoover_camp'),radius:14,objective:'E. Stroud went south. Look in the Riverbank Hooverville',weather:'clear',checkpoint:true,spawn:[ped('enoch','hobo','Enoch Stroud',at('hoover_camp',6,5),{behavior:'sit',essential:true})]},
  {type:'dialogue',with:'enoch',lines:[
   ['enoch','I wondered who it\'d be. I thought it\'d be a sheriff.'],['clyde','You know why we came?',{any:true,floyd:'You know what we come about?'}],['enoch','I hear him most nights. It\'s not loud. He was very polite about it.'],
   ['enoch','I had a wife, and four, and no water. I thought, if I open that door the house fills up and I lose all six. I\'ve worked it through a good many times. Some nights it comes out that I was right.']]},
  ...when('dust_sins_done','bs2',[talk(['enoch','I told it once. To a preacher, through a curtain, in the dark. Then I heard they had written it all down in a book.'],['bonnie','E. S., of Cimarron County.',{any:true}],['enoch','You read it?'],['bonnie','Only the one line, Mr. Stroud. There was no price on it.',{any:true,st_clair:'One line, Mr. Stroud. Everybody else in that book had a price. She hadn\'t the heart to put one on yours.'}])]),
  {type:'choice',prompt:'Nora Lyle still thinks her husband left her.',options:[
   {id:'bring',text:'Bring Enoch to tell her himself',effects:{sympathy:3,flags:{dust_enoch_told:true}}},
   {id:'spare',text:'Leave him be. Tell her the storm took Everett',goto:'spare',effects:{flags:{dust_enoch_told:false}}}]},
  {type:'escort',key:'enoch',at:'drive_diner',objective:'Drive Enoch to the Sixty-Six Diner',failIf:[{dead:'enoch'}],say:[['enoch','What is she like?'],['bonnie','Tired.',{any:true,floyd:'Tired. Civil. She\'ll give you coffee.'}],['enoch','Yes. She\'d be.']]},
  {type:'dialogue',spawn:[ped('nora','waitress','Nora Lyle','drive_diner',{resident:'nora_lyle',essential:true})],lines:[
   ['enoch','Ma\'am, I\'m the man who didn\'t open the door.'],['nora','...'],['nora','What did he say? When you called out. You wrote that he said something.'],['enoch','I\'ve had two years to think on it. I believe he said, "It\'s only the mail."'],
   ['nora','That is him. That is just what he would say. Sit down, Mr. Stroud. Sit down before you fall. Coffee is a nickel.']]},
  {type:'jump',to:'money'},
  {type:'label',name:'spare'},
  {type:'goto',at:'drive_diner',radius:7,objective:'Go back to Nora',spawn:[ped('nora','waitress','Nora Lyle','drive_diner',{resident:'nora_lyle',essential:true})]},
  talk(['bonnie','There was no redhead, Nora. He got lost in the storm. He had tied himself to the truck with twine, and he was trying to walk home.',{any:true,blanche:'There was no redhead, Mrs. Lyle. There was only the storm. He\'d tied himself to the truck with twine, and he was walking home to you.',floyd:'There wasn\'t no redhead, ma\'am. He got lost in the blow. He\'d tied himself on with twine, and he was coming home.'}],['nora','How far did he get?'],['clyde','Pretty near.',{any:true,floyd:'Near enough to see the lamp, I expect.',nelson:'Close. He got real close.'}],['nora','You are a poor liar, mister. But thank you for it.',{any:'You are a poor liar. But thank you for it.'}]),
  {type:'label',name:'money'},
  {type:'choice',prompt:'Six hundred dollars, seal unbroken.',options:[
   {id:'clear',text:"Give it to Garrity and clear Everett's name",goto:'cleared',effects:{sympathy:4,flags:{dust_payroll_cleared:true,dust_payroll_nora:false,dust_payroll_kept:false}}},
   {id:'nora',text:'Leave it under the counter for Nora',goto:'under',effects:{sympathy:3,flags:{dust_payroll_cleared:false,dust_payroll_nora:true,dust_payroll_kept:false}}},
   {id:'keep',text:'Keep it',goto:'kept',effects:{money:600,sympathy:-6,flags:{dust_payroll_cleared:false,dust_payroll_nora:false,dust_payroll_kept:true}}}]},
  {type:'label',name:'cleared'},tell({nora_lyle:25},['nora','He is going to put it in the paper? "Lost in the line of duty"? I want forty copies. I want one for every table.']),{type:'jump',to:'fin'},
  {type:'label',name:'under'},tell({nora_lyle:15},['nora','Somebody left a sack by the pie case.'],['bonnie','Did they? Folks are so careless.',{any:true,ma_barker:'Did they? People leave all sorts of things. I\'d put it away, dear, before somebody tidies up.'}],['nora','If I spend it, then he stole it. You see that, don\'t you? Well. I will look at it a while.']),{type:'jump',to:'fin'},
  {type:'label',name:'kept'},talk(['nora','Did you find the money?'],['clyde','No, ma\'am.',{any:true,nelson:'No. What? No.',kelly:'Ma\'am, I... no. No, ma\'am.'}],['nora','No. I suppose people will go on wondering, then.']),
  {type:'label',name:'fin'}],
 rewards:{money:15,sympathy:4,fame:1,items:{pie:2,coffee:2},unlock:{flags:{dust_forty_done:true}}},
 medals:[{id:'only_the_mail',text:'Harm nobody',test:'noKills'},{id:'knot_by_knot',text:'Finish in under 17 minutes',test:'time<1020'},{id:'eye_of_the_storm',text:'Take no damage',test:'noDamage'}],
 news:{headline:'MISSING MAIL DRIVER FOUND',body:'Everett Lyle, sought since November 1931, never left Cimarron County. The wind that buried him has now uncovered him, forty steps from his truck. He was carrying a line of knotted twine and one undelivered letter, which has been delivered.'}},

//------------------------------------------------------------------ 8 ---
{id:'sm_dustbowl_lion',title:'The Lion of Old Calico',kind:'side',theme:'dustbowl',date:'September 1932. Old Calico, Ghost Town',
 giver:{name:'Augusta Bell',preset:'woman_town',location:'ghost_town',resident:'augusta_bell'},
 requires:{heatMax:2,afterDay:184},
 blurb:'A bankrupt circus left a lion tamer and one elderly lion in a ghost town. Now cattle are vanishing and there is a fifty dollar bounty.',
 setup:{hour:16,weather:'clear'},
 stages:[
  {type:'dialogue',with:'augusta',spawn:[ped('augusta','woman_town','Augusta Bell',at('ghost_town',32,28),{essential:true,resident:'augusta_bell'}),car('cage','wagon',at('ghost_town',38,33),{locked:true,color:'#9c2f22'})],lines:[
   ['augusta','Captain Augusta Bell. I have put my head in a lion\'s mouth four thousand times. Mind the step.'],['clyde','What\'s in the wagon?',{any:true,nelson:'What\'s in the wagon? Something\'s in the wagon. It\'s BREATHING.'}],['augusta','The lion.'],['clyde','What happened to the rest of the circus?',{any:true,st_clair:'And what became of the rest of the circus?'}],
   ['augusta','Creditors. They took the elephants. Nobody bid on Duchess. She is twenty-two, she has five teeth, and Hank Dillard has put fifty dollars on her head for killing cattle.']]},
  {type:'interact',key:'cage',prompt:'Look into the cage wagon',hold:2,objective:'Meet Duchess',say:[['Duchess','Hrrrrm.'],['clyde','That\'s a lion.',{any:true,nelson:'That\'s a lion. That\'s a LION. Why\'s nobody holding it?',kelly:'That is a lion. I\'m just going to stand behind the car. For the light.'}],['augusta','She likes you. She has not sat up for a stranger since Tulsa.'],['bonnie','That\'s her sitting up?',{any:true,ma_barker:'That\'s sitting up? I\'ve had boys sat up better, and not many.'}]]},
  {type:'goto',at:at('cattle_ranch',-52,40),radius:9,objective:'Look over the ground at the Double R Ranch',checkpoint:true},
  {type:'photograph',at:at('cattle_ranch',-58,44),objective:'Photograph the paw prints',spawn:[prop('prints','paw_prints',at('cattle_ranch',-58,44))],
   say:[['bonnie','There\'s the lion, all right. Left front. Left front. Left front.',{any:true,dillinger:'There\'s the lion, all right. Left front. Left front. Left front.'}],['clyde','What kind of lion hops?',{any:true,floyd:'I\'ve trapped some. I never trapped nothing that hopped.',if:{party:2}}]]},
  {type:'interact',at:at('cattle_ranch',-66,50),prompt:'Follow the marks to the gap in the fence',hold:2,objective:'See where the prints lead',say:[['clyde','Dual tires, loaded heavy. She must be some lion, to drive a flatbed.',{any:true,nelson:'Dual tyres, loaded heavy, bad left rear. That\'s no lion. That\'s a flatbed with a lion\'s foot.'}]]},
  {type:'wait',seconds:4,objective:'Wait for dark',onDone:{sympathy:0},say:[['bonnie','I spy, with my little eye.',{any:true,if:{party:2}}],['clyde','Is it dirt?',{any:true,nelson:'It\'s dirt. It\'s DIRT. It was dirt the last three times.',if:{party:2}}],['bonnie','It\'s dirt.',{any:true,if:{party:2}}]]},
  {type:'sneak',at:at('cattle_ranch',-80,58),detectors:['thief_0','thief_1'],objective:'Get close to the men at the fence without being seen',checkpoint:true,
   spawn:[ped('thief','worker','Night hand',at('cattle_ranch',-94,66),{count:2,spread:8,behavior:'guard',weapon:'revolver',faction:'criminal'}),ped('dutch','worker','Dutch Renner',at('cattle_ranch',-98,72),{weapon:'shotgun',faction:'criminal'}),car('rustler_truck','truck_flatbed',at('cattle_ranch',-104,74),{driver:'dutch'})]},
  talk(['dutch','Print it deeper, would you? Lion that light would blow away.'],['bonnie','He\'s got a paw carved on the end of a fence post.',{any:true,dillinger:'He\'s carved a paw on the end of a fence post. I\'ll say this, that\'s craft.'}],['clyde','That\'s Hank\'s own foreman.',{any:true,floyd:'That\'s the man\'s own foreman.'}]),
  {type:'follow',key:'rustler_truck',path:['cattle_ranch','red_river_bridge','pritchard_farm'],min:20,max:120,objective:'Follow the rustlers to where they keep the herd',checkpoint:true,failIf:[{vehicleDestroyed:'rustler_truck'}]},
  {type:'photograph',key:'dutch',objective:'Photograph Dutch with the stolen cattle',spawn:[ped('buyer','man_town','Cattle buyer',at('pritchard_farm',26,24)),prop('pen','cattle_pen',at('pritchard_farm',34,30))]},
  {type:'chase',key:'rustler_truck',distance:12,path:['grapevine_store','west_dallas'],objective:'He has seen the flash. Run him down',music:'chase',checkpoint:true,failIf:[{dead:'dutch'}],say:[['dutch','It was the lion! Everybody knows it was the lion!']]},
  {type:'hold_up',key:'dutch',objective:'Put the paw in his hand and ask him again',failIf:[{dead:'dutch'}]},
  {type:'steal',vehicle:'rustler_truck',deliver:at('cattle_ranch',34,32),objective:'Drive the truck, the paw and Dutch\'s apologies back to the Double R',checkpoint:true,failIf:[{vehicleDestroyed:'rustler_truck'}]},
  {type:'dialogue',spawn:[HANK(at('cattle_ranch',30,28)),ped('augusta','woman_town','Augusta Bell',at('cattle_ranch',26,32),{essential:true,resident:'augusta_bell'})],lines:[
   ['hank','Dutch Renner. Fourteen years I\'ve paid that man.'],['augusta','I trust you will be taking down the poster.'],['hank','I\'ll be taking down my foreman. The poster can wait.'],['hank','What does she eat?'],['augusta','Mush, mostly. She has five teeth.'],
   ['hank','And I was going to shoot her. Lord. What a year.']],onDone:{opinions:{hank_dillard:15,augusta_bell:20}}},
  {type:'choice',prompt:'What becomes of Duchess?',options:[
   {id:'fair',text:'The County Fairground. She was always happiest with a band',goto:'fair',effects:{fame:1,flags:{dust_lion_fair:true,dust_lion_calico:false}}},
   {id:'calico',text:'Old Calico, on a pension of Double R beef',goto:'calico',effects:{sympathy:2,flags:{dust_lion_fair:false,dust_lion_calico:true}}}]},
  {type:'label',name:'fair'},
  {type:'enter',vehicle:'lion_truck',objective:'Get in the lion truck. Slowly',checkpoint:true,spawn:[car('lion_truck','truck_flatbed',at('cattle_ranch',44,40),{color:'#9c2f22'}),prop('lion_crate','lion_cage',at('cattle_ranch',48,46))]},
  {type:'deliver',vehicle:'lion_truck',at:at('kansas_racetrack',0,20),objective:'Drive Duchess to the fairground. No sudden stops',failIf:[{vehicleDestroyed:'lion_truck'}],
   say:[['Duchess','Hrrrrm.'],['clyde','Is she supposed to be breathing on my neck?',{any:true,nelson:'It\'s breathing on me. It\'s on my NECK. Somebody tell it I\'m DRIVING!',kelly:'Is it... is that its mouth? Don\'t tell me. Is that its mouth?'}],['augusta','Certainly not. I latched that window myself.'],['clyde','Which window?',{any:true,nelson:'WHAT WINDOW?'}],['bonnie','Just drive, honey. Don\'t sweat. I believe she likes salt.',{any:'Just drive. Don\'t sweat. She likes salt, by the look of it.',blanche:'Just drive. Daniel sat with a whole den of them, and nobody was driving.',ma_barker:'Eyes on the road and sit up straight. They can tell.',if:{party:2}}]]},
  {type:'dialogue',spawn:[ped('augusta','woman_town','Augusta Bell',at('kansas_racetrack',5,16),{essential:true,resident:'augusta_bell'})],lines:[['augusta','Hear that? They have wound up the band organ. Look at her ears.'],['Duchess','HRRAAAUGH.'],['bonnie','Five teeth, and I wouldn\'t argue with one of them.',{any:true,buck:'Five teeth! I got more than that, and I wouldn\'t try her.'}]]},{type:'jump',to:'lion_end'},
  {type:'label',name:'calico'},
  {type:'goto',at:at('ghost_town',32,28),radius:10,objective:'See them home to Old Calico'},
  talk(['augusta','Mayor of Calico, population two. We shall have a parade. It will be brief.'],['Duchess','Hrrrrm.'],['clyde','I\'ve had worse neighbours.',{any:true,dillinger:'I had a neighbor in Michigan City who ate a mattress. She\'s fine.'}],['bonnie','You\'ve had worse cellmates.',{any:true,if:{party:2}}]),
  {type:'label',name:'lion_end'}],
 rewards:{money:50,sympathy:4,fame:3,items:{camera_film:1,jerky:2},unlock:{flags:{dust_lion_done:true}}},
 medals:[{id:'cat_feet',text:'Reach the rustlers unseen',test:'stealth'},{id:'lion_hearted',text:'Nobody killed',test:'noKills'},{id:'fragile_live_lion',text:'Keep the car above 70% health',test:'vehicleHealth>70'}],
 news:{headline:'LION CLEARED OF ALL CHARGES',body:'The cattle thief of the Double R proves to be a two-legged foreman with a carved fence post. Duchess, 22, formerly of Bell\'s Congress of Beasts, made no statement. The bounty has been spent on oatmeal.'}},

//------------------------------------------------------------------ 9 ---
{id:'sm_dustbowl_sins',title:'The Book of Sins',kind:'side',theme:'dustbowl',date:'July 1932. Eagle Ford Chapel, West Dallas',
 giver:{name:'Pastor Eli Greer',preset:'preacher',location:'west_dallas_church',resident:'eli_greer'},
 requires:{heatMax:2,afterDay:122},
 blurb:'A travelling preacher lets people whisper their sins to him in the dark. A week later the letters come, asking for ten dollars.',
 setup:{hour:15,weather:'clear'},
 stages:[
  {type:'dialogue',with:'greer',spawn:[GREER(at('west_dallas_church')),ped('wiley','worker','Wiley Tubbs',at('west_dallas_church',2,2),{resident:'wiley_tubbs',behavior:'sit',essential:true})],lines:[
   ['greer','Show them, Wiley.'],['wiley','"I know about the coal. Ten dollars, in a tin, under the prison road, or the railroad knows too." I took four sacks of coal, Mister Barrow. January. We had none. I never told a living soul.',{any:'"I know about the coal. Ten dollars, in a tin, under the prison road, or the railroad knows too." I took four sacks of coal. January. We had none. I never told a living soul.'}],
   ['greer','You told one.'],['wiley','I told the Reverend, in that tent. You kneel in the dark and you say it through a curtain. He cried. He cried for me. I do not believe it was him.'],
   ['greer','Six of my people have had letters. One of them sold her stove.']]},
  {type:'choice',prompt:'The way to catch a letter writer is to give them something to write about. What will Bonnie confess?',options:[
   {id:'bigamy',text:'Three husbands, all living',goto:'c_husbands',effects:{flags:{dust_sin_husbands:true,dust_sin_opera:false}}},
   {id:'opera',text:'Burned down an opera house in Shreveport. For the reviews',effects:{flags:{dust_sin_husbands:false,dust_sin_opera:true}}}]},
  talk(['greer','Is there an opera house in Shreveport?'],['bonnie','Not any more, Pastor. That\'s what makes it a sin.',{any:true,as:'sinner'}]),{type:'jump',to:'tent'},
  {type:'label',name:'c_husbands'},talk(['clyde','Three?',{any:true,nelson:'THREE?',if:{party:2}}],['bonnie','You\'re not one of them, honey. It\'d only hurt your feelings.',{any:'Three. It had to be something he\'d want to hear the end of.',ma_barker:'They were very quiet men. You\'d hardly have known they were there.',as:'sinner'}]),
  {type:'label',name:'tent'},
  {type:'goto',at:at('revival_tent',24,22),radius:10,objective:'Go to the revival tent on the prison road',checkpoint:true,
   spawn:[ped('lucius','preacher','Reverend Lucius Fairweather',at('revival_tent',0,-6),{essential:true}),ped('vesper','woman_town','Miss Vesper Tull',at('revival_tent',-4,-7),{behavior:'sit',essential:true,resident:'vesper_tull'}),prop('organ','pump_organ',at('revival_tent',-4,-8.5)),
    ped('flock','farmer','Worshipper',at('revival_tent',0,3),{count:7,spread:6,behavior:'sit'}),ped('flock_w','woman_town','Worshipper',at('revival_tent',4,4),{count:5,spread:4,behavior:'sit'})]},
  {type:'cutscene',shots:[
   {cam:{at:at('revival_tent'),from:[7,2,11],look:at('revival_tent',0,-6),fov:40,move:[-3,0,-3]},dur:10,lines:[
    ['lucius','Friends, a sin is a stone in the shoe. You may walk a hundred miles on it, and everybody will only say, how slowly he goes.'],['lucius','Come behind the curtain. Tell it to the dark. I shall not even turn my head. Miss Tull will play, so that nobody hears you but God and one tired old man.']]},
   {cam:{at:at('revival_tent',-4,-7),from:[2.5,1.4,3],look:{spawn:'vesper'},fov:28},dur:5,lines:[['lucius','Miss Tull is stone deaf, poor soul. She plays by the feel of it in her feet.'],['clyde','She\'s pretty good.',{any:true,dillinger:'She\'s all right. She\'d do for a ball park.'}]]}]},
  {type:'interact',at:at('revival_tent',5,-7),prompt:'Kneel, and whisper into the dark',hold:3.5,objective:'Make your confession behind the curtain',say:[['bonnie','Bless me, Reverend. It\'s an awful one. Have you got a chair?',{any:'Reverend, it\'s an awful one. Have you got a chair?',dillinger:'Hello, Reverend. How\'s your heart? Good. You may want to sit.',floyd:'Evening, Reverend. I\'d take my hat off, only I guess you can\'t see.',nelson:'Okay. So. I\'m supposed to say it to the RUG? Fine.',kelly:'Bless me, Reverend. Now, before I start: have you seen the papers?',ma_barker:'You\'d better get comfortable, Reverend, and don\'t interrupt.',as:'sinner'}],['lucius','Take your time, child. I have nowhere to be but heaven.',{any:'Take your time, my friend. I have nowhere to be but heaven.'}]]},
  {type:'wait',seconds:5,objective:'Give it three days',onDone:{opinions:{eli_greer:4}},say:[['clyde','You were in there twenty minutes.',{any:'That took twenty minutes.',floyd:'You was in there twenty minutes. I got through two hymns and a sandwich.',if:{party:2}}],['bonnie','I got interested.',{any:'It got interesting.',nelson:'I got started, okay? I had some stuff to say.',kelly:'He\'s a wonderful listener! I gave him the whole second act.',as:'sinner',if:{party:2}}]]},
  {type:'collect',keys:['letter'],objective:'Collect the post at Eagle Ford Chapel',checkpoint:true,spawn:[pick('letter','blackmail_letter','Letter, no stamp','west_dallas_church')]},
  ...when('dust_sin_husbands','sh',[talk(['bonnie','"I know about Harold, Dwight and the dentist." I only made up the dentist to see if he was listening. Somebody was.',{any:'"I know about Harold, Dwight and the dentist." The dentist was only made up to see if anybody was listening. Somebody was.'}])],[talk(['bonnie','"I know about the opera house. Twenty dollars." Twenty! Wiley only got charged ten.',{any:true,st_clair:'"I know about the opera house. Twenty dollars." So that\'s how she prices. By the seat.'}],['clyde','You always did oversell.',{any:'That\'s what comes of overselling.',dillinger:'You oversold it. You always want to leave them something to imagine.',if:{party:2}}])]),
  {type:'interact',at:at('eastham_culvert',5,4),prompt:'Leave the tin under the road',hold:2,objective:'Leave the money in the culvert on the prison road',spawn:[prop('tin','lunch_pail',at('eastham_culvert',5,5))]},
  {type:'goto',at:at('eastham_culvert',-34,26),radius:6,onFoot:true,objective:'Hide in the ditch and watch the culvert',say:[['clyde','If it\'s a warden\'s man, we go home.',{any:true}],['bonnie','If it\'s the Reverend, I want my twenty minutes back.',{any:true,as:'sinner',if:{party:2}}]]},
  {type:'follow',key:'collector_truck',path:['eastham_farm','revival_tent'],min:20,max:120,objective:'Follow whoever picks up the tin',checkpoint:true,
   spawn:[ped('roustabout','drifter','Tent hand',at('eastham_culvert',12,6),{behavior:'drive'}),car('collector_truck','ford_model_t',road('eastham_culvert',14,4),{driver:'roustabout'})]},
  {type:'sneak',at:at('revival_tent',-26,-24),detectors:['roustabout'],objective:'Get in under the canvas behind the organ',spawn:[ped('vesper','woman_town','Miss Vesper Tull',at('revival_tent',-28,-27),{behavior:'work',essential:true,resident:'vesper_tull'})]},
  {type:'photograph',at:at('revival_tent',-4,-8.5),objective:'Photograph the pipe that runs from the curtain to the organ bench',say:[['bonnie','A speaking tube, right through the bellows. She never missed a note, and she never missed a word.',{any:true,blanche:'It\'s a speaking tube, right through the bellows. I\'ve played one of those. You\'d have to pump with your left foot and never once look sorry.'}]]},
  {type:'hold_up',key:'vesper',objective:'Have a word with Miss Tull. She will hear it',checkpoint:true,failIf:[{dead:'vesper'}]},
  talk(['vesper','Do not shout, dear. I have perfect hearing.'],['bonnie','And perfect handwriting.',{any:true,ma_barker:'And perfect handwriting. Somebody took trouble over you.'}],
   ['vesper','Nineteen years I have played for that man. He gives away every cent. He gave away my winter coat, with me stood there holding the hanger. Somebody had to buy the canvas. Somebody had to buy his heart pills.'],
   ['clyde','Does he know?',{any:true,blanche:'Does he know? Does that poor man know?'}],['vesper','He thinks the Lord provides. I have been the Lord since 1913. It is a great deal of typing.']),
  {type:'collect',keys:['sin_book'],objective:'Take the book out of the organ',spawn:[pick('sin_book','book_of_sins','A ledger, nineteen years of it',at('revival_tent',-5,-8))],
   say:[['clyde','Four thousand names, near enough.',{any:true,st_clair:'Four thousand names. I had fewer clients than that, and nicer ones.'}],['bonnie','Listen to this one. "E. S., of Cimarron County. I did not open the door." That\'s all it says. She hasn\'t even put a price on it.',{any:true,st_clair:'Here\'s a line with no figure beside it. "E. S., of Cimarron County. I did not open the door." That\'s all. She couldn\'t price it.'}]]},
  {type:'choice',prompt:'Four thousand secrets, alphabetical. Pastor Greer\'s own name is under G.',options:[
   {id:'burn',text:'Burn it unread, in front of everybody',effects:{sympathy:6,opinions:{eli_greer:12},flags:{dust_sins_burned:true,dust_sins_sold:false}}},
   {id:'sell',text:'Tear out the bankers and judges, and send them bills. Burn the rest',goto:'bills',effects:{money:240,sympathy:-1,flags:{dust_sins_burned:false,dust_sins_sold:true}}}]},
  {type:'goto',at:at('revival_tent',0,8),radius:7,objective:'Walk into the evening service with the book',checkpoint:true,say:[['clyde','You going to read it to them?',{any:'Is somebody going to read it to them?',if:{party:2}}],['bonnie','I\'m going to read them something.',{any:true,if:{party:2}}]]},
  {type:'minigame',game:'poem',opts:{title:'The Book of Sins',lines:['She wrote down the coal and the kisses','She wrote down the lie and the loan','But I looked for the soul with no page in the book','And I could not find even my own']},objective:'Take the pulpit'},
  {type:'interact',at:at('revival_tent',9,10),prompt:'Put the book in the stove',hold:2.5,objective:'Burn the book',say:[['lucius','Vesper? Vesper, you can hear me?'],['vesper','Every word, Lucius. For nineteen years. You do go on.']]},
  {type:'jump',to:'after'},
  {type:'label',name:'bills'},
  {type:'interact',at:at('revival_tent',-28,-26),prompt:'Sort the pages',hold:4,objective:'Keep the ones who can afford it',say:[['bonnie','Judge. Judge. Bank director. Oh, he never. With a borrowed boat?',{any:true,st_clair:'Judge. Judge. Bank director. I know this one, he has a cousin in Harlem. Oh, he never. With a borrowed boat?'}],['clyde','We\'re no better than she is.',{any:true,blanche:'This is as bad as what she did. It\'s worse. We\'ve got the choice.',floyd:'I don\'t like it. A fella says a thing in the dark, that\'s his.'}],['bonnie','No. But we have worse penmanship.',{any:'No. We have worse penmanship.',st_clair:'No, we\'re not. But I\'ll send the money somewhere she wouldn\'t have.',if:{party:2}}]]},
  {type:'label',name:'after'},
  talk(['lucius','I told them no one was listening. I gave my word on it, four thousand times.'],['bonnie','What will you do?',{any:true,blanche:'What will you do, Reverend?'}],['lucius','Go back to every town and tell them. It will take me nineteen years. I shall need somebody to play the organ.'],['vesper','I will want a coat.']),
  {type:'deliver',item:'sin_money',at:'west_dallas_church',objective:'Take the letter money back to Pastor Greer',spawn:[GREER('west_dallas_church')]},
  {type:'dialogue',with:'greer',onDone:{opinions:{eli_greer:12}},lines:[['greer','Sixty from Wiley\'s lot, and a stove. I will see to the stove.'],['bonnie','We saw a G in that book, Pastor. We didn\'t read it.',{any:'There was a G in that book, Pastor. Nobody read it.'}],['greer','I know you did not. You would not be looking me in the eye.'],['greer','It was a peach. I was nine. It has bothered me ever since.']]}],
 rewards:{money:45,sympathy:6,fame:1,items:{camera_film:1},unlock:{flags:{dust_sins_done:true}}},
 medals:[{id:'under_canvas',text:'Get behind the organ unseen',test:'stealth'},{id:'turn_the_cheek',text:'Harm nobody',test:'noKills'},{id:'short_sermon',text:'Finish in under 16 minutes',test:'time<960'}],
 news:{headline:'DEAF ORGANIST HEARS AGAIN',body:'Miss Vesper Tull, nineteen years without hearing, was restored to it on Friday at the Fairweather tent meeting. Witnesses call it the only cure the Reverend has ever performed, and say that he did not look pleased.'}},

//----------------------------------------------------------------- 10 ---
{id:'sm_dustbowl_scarecrow',title:'The Scarecrows of Sharecropper Row',kind:'side',theme:'dustbowl',date:'September 1933. Sharecropper Row',
 giver:{name:'Isaiah Booker',preset:'farmer',location:'sharecropper_row',resident:'isaiah_booker'},
 requires:{heatMax:2,afterDay:549},
 blurb:'Somebody puts up a scarecrow in the night, dressed like a man on the Row. Three days later, that man is burned out.',
 setup:{hour:17,weather:'cloudy',weapons:{shotgun:15}},
 stages:[
  {type:'dialogue',with:'isaiah',spawn:[ISAIAH(at('sharecropper_row',22,20)),ped('tenants','farmer','Tenant',at('sharecropper_row',26,26),{count:4,spread:5})],lines:[
   ['isaiah','First one had Joe Pettis\'s straw hat. I thought it was a joke. Friday night they burned Joe\'s porch, and he took his people to Tulsa. Second one had a blue neckerchief, same as Luis Garza. Luis is gone too.'],
   ['bonnie','What had they done?',{any:true,floyd:'What had they done? Nothing, I guess. It\'s generally nothing.'}],['isaiah','Same as me. We hold a meeting. Colored and white and Mexican in the one room, and we ask what the scale says. That is all we do. We ask what the scale says.'],
   ['isaiah','There was a new one this morning. I would like you to come and look at it, because I do not want to look at it by myself.']]},
  {type:'photograph',at:at('sharecropper_row',-58,46),objective:'Photograph the new scarecrow in the field',checkpoint:true,spawn:[prop('crow','scarecrow',at('sharecropper_row',-58,46))],say:[['clyde','Spectacles, made out of wire.',{any:true}],['isaiah','I am the only man on the Row who wears spectacles.']]},
  {type:'interact',at:at('sharecropper_row',-57,45),prompt:'Look at the stitching',hold:2.5,objective:'Look the scarecrow over',say:[['bonnie','That\'s a French seam. Nobody who meant you harm would sew you a French seam. Mr. Booker, I don\'t believe this is a threat.',{any:true,blanche:'That\'s a French seam. Mr. Booker, look at the inside of it. That\'s half an hour a sleeve. Nobody does that for a person they hate. I don\'t believe that this is a threat.',ma_barker:'Whoever did this was taught. That\'s a French seam. You don\'t sew a man a French seam if you mean him harm. This isn\'t a threat, Mr. Booker.'}],['clyde','Then what is it?',{any:true,if:{party:2}}],['bonnie','I think it\'s a letter.',{any:true,ma_barker:'It\'s a note home. Somebody\'s trying to tell you something, and hasn\'t got the words.'}]]},
  {type:'wait',seconds:5,objective:'Wait for dark',say:[['clyde','Those things are looking at me.',{any:true,nelson:'They\'re looking at me. That one. With the hat. He\'s LOOKING at me.',kelly:'Do they move? They don\'t move. That one moved.'}],['bonnie','Wave to them, then.',{any:true,floyd:'Say good evening. They\'re only folks with nobody home.',if:{party:2}}]]},
  {type:'follow',key:'mae',path:[at('sharecropper_row',-40,60),at('sharecropper_row',10,64),at('sharecropper_row',34,30)],min:7,max:45,objective:'Someone is out among the rows with a lantern. Follow, quietly',checkpoint:true,failIf:[{dead:'mae'}],
   spawn:[ped('mae','woman_town','Mae Caldwell',at('sharecropper_row',-64,52),{resident:'mae_caldwell',essential:true})]},
  talk(['mae','Do not shoot. It is only straw. It is only me.'],['isaiah','Mae? You put that thing up?'],
   ['mae','I sweep the gin office. They talk over my head like I was a chair. They have a list, and they read it out loud, and I cannot write it down for you, Isaiah. I never learned to. But I can sew.'],
   ['isaiah','You were telling us.'],['mae','I thought you would know your own hat! I thought, he will see it, and he will go! And Joe stood there and laughed at it.']),
  talk(['mae','It is not Friday they are coming for you. It is tonight. Fourteen of them, from the gin.'],['clyde','How many men can you raise?',{any:true,nelson:'Fourteen? That\'s nothing. How many you got?'}],['isaiah','Tonight? Five. And one of those is my uncle.'],['bonnie','How much straw have you got?',{any:true,floyd:'Mr. Booker, how much straw you got?',st_clair:'They\'re afraid of numbers. So let us give them numbers. How much straw have you got?'}]),
  {type:'collect',keys:['hats_0','hats_1','hats_2','hats_3','hats_4','hats_5'],objective:'Go round the Row and collect hats and coats',checkpoint:true,spawn:[pick('hats','old_hat','Hat and coat',at('sharecropper_row',0,34),{count:6,spread:34})],
   say:[['mae','Take the good one. He is not coming back for it.'],['isaiah','We are going to look like the biggest union in Texas.']]},
  {type:'interact',at:at('sharecropper_row',30,44),prompt:'Stand up a man of straw',hold:2,objective:'Raise the first rank by the road',spawn:[prop('rank_a','scarecrow',at('sharecropper_row',32,46),{count:6,spread:12})]},
  {type:'interact',at:at('sharecropper_row',-30,48),prompt:'Stand up a man of straw',hold:2,objective:'Raise the second rank in the field',spawn:[prop('rank_b','scarecrow',at('sharecropper_row',-32,50),{count:6,spread:12})]},
  {type:'interact',at:at('sharecropper_row',0,58),prompt:'Hang the lanterns behind them',hold:2,objective:'Light them from behind',spawn:[prop('lamps','lantern',at('sharecropper_row',0,62),{count:5,spread:26})],say:[['bonnie','Oh, that\'s horrible. That\'s just what I wanted.',{any:true,ma_barker:'That\'s a dreadful sight. Straighten that one\'s collar.'}],['clyde','I count thirty men with rifles.',{any:true,kelly:'I can see thirty men with rifles. I\'m on their SIDE, and I want to run.',if:{party:2}}],['isaiah','I count thirty hoe handles.']]},
  {type:'defend',key:'isaiah_home',seconds:80,objective:'Hold the Row until the riders lose their nerve',music:'shootout',checkpoint:true,failIf:[{dead:'isaiah_home'},{dead:'mae'}],spawn:[ISAIAH(at('sharecropper_row',16,22),{key:'isaiah_home',weapon:'shotgun',behavior:'guard'})],
   say:[['Night rider','Lord, there must be fifty of them!'],['isaiah_home','Good evening! We were just asking what the scale says!']],
   waves:[{delay:4,spawn:[ped('rider_a','gangster','Night rider',at('sharecropper_row',74,60),{behavior:'hostile',weapon:'revolver',count:4,spread:6})]},{delay:34,spawn:[ped('rider_b','gangster','Night rider',at('sharecropper_row',-78,30),{behavior:'hostile',weapon:'shotgun',count:3,spread:6})]}]},
  {type:'chase',key:'boss_car',distance:14,path:['cotton_gin','huntsville_diner'],objective:'Their leader has bolted. Run him down',music:'chase',checkpoint:true,failIf:[{dead:'boss'}],
   spawn:[ped('boss','man_town','The man in the flour sack',at('sharecropper_row',88,66),{behavior:'drive',essential:true}),car('boss_car','buick_roadster',road('sharecropper_row',90,68),{driver:'boss',color:'#3a3f46'})]},
  {type:'hold_up',key:'boss',objective:'Take the sack off his head',failIf:[{dead:'boss'}]},
  {type:'dialogue',lines:[['boss','Let us be reasonable.'],['bonnie','Clyde. This is the man who weighs the cotton.',{any:'This is the man who weighs the cotton.',bonnie:'{other}. This is the man who weighs the cotton.',floyd:'I know what you are. You\'re the fella weighs the cotton.',st_clair:'This is the man who weighs the cotton. I\'d know that watch chain anywhere.'}],['boss','Boyd Harlow, gin superintendent. I have four hundred acres of labor that has begun to do arithmetic. I was asked to discourage it.'],['clyde','You\'ve got eyeholes cut in a flour sack. Who did your sewing?',{any:true,ma_barker:'Look at those eyeholes. That\'s nice work, on a flour sack. Who does your sewing, mister?'}],['boss','...The woman who sweeps up.'],['bonnie','And you never thought about that at all.',{any:true,blanche:'And you never once wondered what she heard.',st_clair:'And she was in the room, so you went on talking. They always do. It has made my living.'}]]},
  {type:'choice',prompt:'Boyd Harlow, fourteen names, and a sack with eyeholes.',options:[
   {id:'print',text:'Send the fourteen names to Opal Reeves at the Dispatch',effects:{fame:2,opinions:{opal_reeves:10,mae_caldwell:8},flags:{dust_riders_named:true,dust_harlow_scale:false}}},
   {id:'scale',text:"Make him stand on his own scale, with the whole Row reading it out",goto:'scale',effects:{sympathy:4,opinions:{mae_caldwell:12},flags:{dust_riders_named:false,dust_harlow_scale:true}}}]},
  {type:'goto',at:'dallas_paper',radius:8,objective:'Take the list to the Dallas Dispatch'},
  {type:'dialogue',spawn:[OPAL('dallas_paper')],lines:[['opal','Two of these men are county commissioners. One is a deacon. One of them, God help me, is our advertising manager.'],['bonnie','Page nine?',{any:true,st_clair:'And I suppose it goes on page nine.'}],['opal','Oh, no. I\'ll set this one myself, at four in the morning, when he\'s gone home.']]},
  {type:'jump',to:'row'},
  {type:'label',name:'scale'},
  {type:'deliver',ped:'boss',at:at('cotton_gin',34,28),objective:'Take Harlow back to the gin',spawn:[prop('scale','cotton_scale',at('cotton_gin',36,30)),ped('row_folk','farmer','Tenant',at('cotton_gin',42,34),{count:7,spread:6})]},
  {type:'interact',at:at('cotton_gin',36,29),prompt:'Read the scale out loud',hold:2,objective:'Weigh him',say:[['bonnie','Mr. Harlow, what do you weigh?',{any:true,nelson:'Get on the scale, fatty. What do you weigh?'}],['boss','A hundred and eighty-two.'],['bonnie','This says one fifty-two.',{any:true,floyd:'Says here one fifty-two. I guess you\'d better owe us the rest.'}],['row_folk_0','Lord, he\'s lost thirty pounds just standing there!'],['row_folk_1','I know the feeling!']]},
  ...when('law_tibbs_burned','pg',[talk(['clyde','Somebody already burned the county docket out of this gin once. You\'d think a man would learn to read the weather.',{any:true}])]),
  {type:'label',name:'row'},
  {type:'goto',at:at('sharecropper_row',22,20),radius:9,objective:'Go back to Sharecropper Row',checkpoint:true,spawn:[ISAIAH(at('sharecropper_row',22,20)),ped('mae','woman_town','Mae Caldwell',at('sharecropper_row',25,22),{resident:'mae_caldwell',essential:true})]},
  {type:'dialogue',onDone:{opinions:{isaiah_booker:15,mae_caldwell:10}},lines:[['isaiah','We voted. The straw men stay up. My uncle wants one of them for treasurer.'],['mae','Isaiah is going to teach me my letters. I said I would sooner he learned to sew.'],['isaiah','M. A. E. She has got that far.'],['mae','It is two tents, one tent, and a comb. I could have drawn you that!']]}],
 rewards:{money:55,sympathy:9,fame:2,items:{groceries:1},unlock:{flags:{dust_scarecrow_done:true}}},
 medals:[{id:'straw_army',text:'Take no damage',test:'noDamage'},{id:'steady_aim',text:'Better than 60% accuracy',test:'accuracy>60'},{id:'before_daylight',text:'Finish in under 16 minutes',test:'time<960'}],
 news:{headline:'NIGHT RIDERS ROUTED BY LARGE FORCE',body:'Masked men who rode against tenants on Sharecropper Row report meeting some fifty armed defenders, "very steady, and none of them said a word." The sheriff counted seventeen scarecrows and has closed his inquiry.'},
 epilogue:'There are still seventeen of them, along the road. Somebody changes their hats for church.'},

//----------------------------------------------------------------- 11 ---
{id:'sm_dustbowl_sky',title:'The Day the Sky Went East',kind:'side',theme:'dustbowl',date:'9 May 1934. Boise City, Oklahoma',
 giver:{name:'June Hadley',preset:'doctor',location:'relief_camp',resident:'june_hadley'},
 requires:{heatMax:2,afterDay:796},
 blurb:'The biggest storm anyone will ever see is standing on the horizon, and a whole town has to fit in one cellar.',
 setup:{hour:12,weather:'heat',weapons:{revolver:24}},
 stages:[
  {type:'cutscene',title:'The Day the Sky Went East',spawn:[JUNE(at('relief_camp',4,3))],shots:[
   {cam:{at:'relief_camp',from:[12,2,14],look:at('relief_camp',-120,40),fov:55,move:[0,2,0]},dur:6,lines:[['june','No birds since breakfast. The dogs have gone under the porches, and they won\'t come out for bacon.']]},
   {cam:{at:at('relief_camp'),from:[7,1.7,6],look:{spawn:'june'},fov:32},dur:9,lines:[['june','I\'ve moved everyone who can be moved into the tabernacle cellar. It\'s stone and it\'s dry. But half the town thinks it\'s Wednesday.'],['clyde','It\'s Wednesday.',{any:true,blanche:'But it\'s Wednesday.'}],['june','It\'s not going to be Wednesday for very long.']]}]},
  ...when('dust_rain_charts','ch',[{type:'dialogue',spawn:[CLEM(at('relief_camp',7,5))],onDone:{flags:{dust_sky_warned:true}},lines:[['clem','Second week of May, 1934. It\'s underlined. That crooked little man had it right to the week.'],['clem','I\'ve been laying in lamp oil since April. Hattie thought I was drinking.']]}],
   [talk(['bonnie','How long have we got?',{any:true,nelson:'How long? Give me a number.'}],['june','An hour. Or I\'m wrong, and it\'s less.'])]),
  {type:'buy',item:'bandage',objective:'Buy bandages at the Cimarron Mercantile while it is still open',checkpoint:true,spawn:[HATTIE(at('boise_store'))],say:[['hattie','Take them. No, pay me. If I start giving things away I\'ll know it\'s the end.']]},
  {type:'interact',at:at('boise_church'),prompt:'Ring the tabernacle bell',hold:4,objective:'Ring the bell to bring the town in',spawn:[PIKE(at('boise_church',2,-2)),HATTIE(at('boise_church',-2,-1)),JUNE(at('boise_church',-2,2)),ped('towns','farmer','Townsman','boise_church',{count:6,spread:6}),ped('townw','woman_town','Townswoman','boise_church',{count:4,spread:5})],
   say:[['pike','Harder! Ring it like the rent is due!']]},
  {type:'dialogue',lines:[['hattie','Sixty-three. I make it sixty-three. We\'re two short.'],['pike','Who?'],['hattie','Minna Vogel. And my fool husband. He went out to the dead farm to bring in a cow. It\'s not even our cow.']]},
  {type:'rescue',key:'clem_out',at:'boise_church',objective:'Bring Clem Yoder in from the abandoned farm',timeLimit:420,checkpoint:true,music:'chase',weather:'storm',failIf:[{dead:'clem_out'}],
   spawn:[ped('clem_out','man_town','Clem Yoder',at('dust_farm',28,24),{resident:'clem_yoder'})],say:[['clem_out','She wouldn\'t lead. I got to talking to her, and then I looked up.'],['clyde','That thing is two miles high.',{any:true,floyd:'I seen the red ones and the black ones. I never seen one that high.',nelson:'That thing\'s two miles high. That\'s... who DO you shoot?'}],['clem_out','That\'s Kansas. That\'s Kansas, coming for a visit.']]},
  ...when('dust_vogel_saved','ds',[
    {type:'dialogue',spawn:[MINNA('boise_church')],lines:[['minna','I capped the well and I came. Six barrels on the wagon, sweet as the day it was found. Nobody in this cellar goes thirsty.']]}],
   [{type:'dialogue',spawn:[MINNA('boise_church')],lines:[['minna','I have not got a farm to look after. I was asleep in the livery. I nearly did not get up.']]}]),
  {type:'goto',at:below('boise_church'),radius:6,onFoot:true,objective:'Get below',weather:'duststorm',checkpoint:true,
   spawn:[HATTIE(below('boise_church',-2,-1)),JUNE(below('boise_church',-2,2)),PIKE(below('boise_church',2,1)),ped('shelter','farmer','Townsman',below('boise_church'),{count:10,spread:5,behavior:'sit'})]},
  {type:'survive',seconds:60,objective:'Wait out the dark',music:'sorrow',say:[
   ['pike','I had a sermon for this. I have forgotten every word of it.'],['hattie','Sixty-five. Sixty-five and a cow. I didn\'t say the cow could come in.'],['june','Wet the sheets again. Pass them back. Don\'t strike a match, the air will carry it.'],
   ['bonnie','I can\'t see my hand. Clyde, is that your hand?',{any:'I can\'t see my hand. {other}, is that your hand?',bonnie:'I can\'t see my hand. {other}, is that your hand?',kelly:'I can\'t see! Somebody\'s got my hand. Who\'s got my hand?'}],['clem_out','That\'s mine, miss.',{any:'That\'s mine, friend.'}]]},
  ...when('dust_crane_deeds','cd',[{type:'dialogue',spawn:[CRANE(below('boise_church',-1,-2))],lines:[['crane','If I may. I kept the plans of this building, when the bank held the paper on it. There is a brace under the north beam, and it is only pine.'],['pike','Silas, that is the most useful thing you have said in this building.']]}],
   [talk(['june','Something is wrong with the roof. Hear it? It\'s ticking.'])]),
  {type:'interact',at:below('boise_church',2,-3),prompt:'Put your back under the beam',hold:6,objective:'Hold up the north beam',checkpoint:true},
  {type:'dialogue',lines:[['Deputy Beecham','Hello, the church! Hello! Anybody!'],['hattie','That\'s Lon Beecham. He\'s out in it.'],['clyde','What\'s a deputy doing out in that?',{any:true,nelson:'What\'s a cop doing out in that?'}],['june','What do you think? He\'s going door to door.']]},
  ...when('dust_beecham_saved','bm',[talk(['bonnie','He never did say what the wind took.',{any:true,if:{party:2}}],['clyde','I know it. Give me the rope.',{any:'Then he\'s owed one. Give me the rope.',clyde:'I know it. Give me the rope.'}])],
   when('dust_beecham_left','bl',[talk(['bonnie','We drove past that man once.',{any:'Somebody drove past that man once.',if:{party:2}}],['clyde','I know it. I\'ve been driving past him ever since. Give me the rope.',{any:true,blanche:'I\'ve prayed about him every night since. Give me the rope.',nelson:'I KNOW it. I know. Give me the rope.'}])],[talk(['bonnie','He\'s the law, Clyde.',{any:'He\'s the law.',bonnie:'He\'s the law, {other}.',if:{party:2}}],['clyde','He\'s a fellow in a storm. Give me the rope.',{any:true,dillinger:'Well, I\'ve been called out. Give me the rope.',floyd:'He\'s somebody\'s husband. Hand me that rope.',nelson:'He\'s an idiot. Gimme the rope. I said GIMME the rope.',ma_barker:'He\'s out there with no scarf on. Tie that to me. Tie it properly.'}])])),
  {type:'rescue',key:'beecham',at:'boise_church',objective:'Tie on the rope and find the deputy near the crossroads',checkpoint:true,failIf:[{dead:'beecham'}],spawn:[BEECHAM('boise_city',{behavior:'cower'})],
   say:[['clyde','Forty steps out, forty back. Count them.',{any:true}],['beecham','Barrow? You\'re the last man I...',{any:'You? I had your picture in my car. You\'re the last one I...'}],['clyde','Save your breath. You\'ll want it.',{any:true,blanche:'Don\'t talk, Deputy. Breathe through this. It\'s wet, it\'s clean.'}]]},
  {type:'wait',seconds:6,weather:'cloudy',objective:'Listen'},
  {type:'goto',at:'boise_city',radius:9,onFoot:true,objective:'Go up and see what is left',music:'explore'},
  {type:'photograph',at:'boise_store',objective:'Photograph the town, for whoever asks',spawn:[prop('drifts','sand_drift','boise_city',{count:5,spread:16}),HATTIE('boise_store'),CLEM('boise_store')],
   say:[['bonnie','It\'s up to the windowsills. It looks like snow. It looks almost kind.',{any:true,blanche:'It\'s over the sills. It looks like snow. It looks almost kind.',floyd:'It\'s up to the windowsills. Quiet, ain\'t it. That\'s Kansas, and Colorado, and somebody\'s beans.'}],['beecham','Radio says it\'s still going. Chicago. They say it\'ll be in New York by tomorrow, and out to sea.'],['clem','Well. We always did want to export.']]},
  ...when('dust_wes_told','wt',[{type:'dialogue',spawn:[WES('boise_hotel')],lines:[['wes','I went up over the top of it. Fifteen thousand feet, sober as a stone. You could see the curve of it. There was sun on it, June. It was the whole state, going by underneath me.']]}],
   [{type:'dialogue',lines:[['june','Has anyone seen Wes?'],['beecham','His hangar is down. He wasn\'t in it. He was under the wing, with a bottle, singing. He\'ll do.']]}]),
  {type:'choice',prompt:'Hattie has the truck keys in her hand. She has counted the shelves, and counted them again. She asks what you would do.',options:[
   {id:'leave',text:'"Go. There\'s nothing left here to count."',goto:'gone',effects:{flags:{dust_yoders_left:true,dust_yoders_stayed:false}}},
   {id:'stay',text:'"You counted sixty-six people out of that cellar. That\'s a town."',goto:'stay',effects:{sympathy:3,flags:{dust_yoders_left:false,dust_yoders_stayed:true}}}]},
  {type:'label',name:'gone'},
  tell({hattie_yoder:10,clem_yoder:15,june_hadley:10},['hattie','In the fall, then. After harvest, if there\'s one. I\'ll wipe the slate. Nobody owes anything.'],['clem','I\'ll drive. You count the telephone poles.'],['bonnie','Write us a postcard.',{any:true,blanche:'You\'ll write to us? Just a card.'}],['hattie','To what address, dear?']),{type:'jump',to:'sky_end'},
  {type:'label',name:'stay'},
  tell({hattie_yoder:20,clem_yoder:20,june_hadley:10},['hattie','Sixty-six. And a cow.'],['clem','I told you we needed that cow.'],['hattie','Well, don\'t stand there. It\'s Wednesday. We open till six.']),
  {type:'label',name:'sky_end'},
  {type:'escape',heatBelow:1,objective:'Slip away while they are sweeping'}],
 rewards:{money:40,sympathy:12,fame:3,items:{groceries:1,bandage:2,red_beans:1},unlock:{flags:{dust_sky_done:true}}},
 medals:[{id:'all_present',text:'Nobody killed',test:'noKills'},{id:'ahead_of_it',text:'Finish in under 16 minutes',test:'time<960'},{id:'sound_as_stone',text:'Take no damage',test:'noDamage'}],
 news:{headline:'OKLAHOMA FALLS ON NEW YORK',body:'The dust that darkened noon in Boise City on Wednesday has passed Chicago and settled upon the Atlantic. Street lamps were lit in Manhattan. Sixty-six persons sheltered in the cellar of the Prairie Tabernacle, and all sixty-six walked out. There was also a cow.'},
 epilogue:'It was the twenty-second storm of that year. They swept up, and wrote the date on the wall.'},
],{
 sm_dustbowl_sins:{text:{
  'The way to catch':'The way to catch a letter writer is to give them something to write about. What do you confess?',
  'Three husbands':'Three marriages, all still going'}},
 sm_dustbowl_crane:{text:{
  'A lady examiner':'An examiner of whom the Treasury has no record found the Cimarron State Bank to contain no money. Paid-up mortgages had been passed to a Dallas concern. The concern is a friend of this newspaper and is not named.'}},
 sm_dustbowl_serum:{text:{
  'Nine persons gravely':'Nine persons gravely ill with dust pneumonia were pronounced out of danger Friday. Nurse J. Hadley says the medicine was driven from Joplin ahead of a black blizzard by "somebody in a hurry." The county truck arrived Monday.'}},
 sm_dustbowl_forty:{limp:true},
 sm_dustbowl_scarecrow:{limp:true},
 sm_dustbowl_sky:{limp:true},
});
