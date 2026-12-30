// Side missions: ordinary people in hard times. Eleven stories, 1932-1934.
// Residents remember: each story leaves flags that later ones read with `jump if`.
//   people_luther_home  people_moses_told | people_moses_secret      (General Delivery)
//   people_amos_spared | people_amos_jailed  people_dunning_book     (Two Cups of Flour)
//   people_house_saved  people_feller_sign | people_feller_can | people_feller_paid   (The House Has Left)
//   people_finch_named | people_finch_shielded | people_finch_testified  people_stan_knows   (The Dust Card)
//   people_strike_won  people_pete_confessed                         (The 5:40 from Stringtown)
//   people_nell_secret | people_nell_exposed                         (Masks on Swiss Avenue)
//   people_visits_open | people_sutter_exposed  people_drove_bus     (Visiting Sunday)
//   people_ennis_gone | people_ennis_risen                           (A Good Day to Be Dead)
//   people_tandy_safe | people_crane_robbed                          (Six in a Cellar)
//   people_hoover_stands | people_hoover_moved  people_dunning_refused   (Thirty Minutes to Daylight)
//   people_widow_told | people_widow_money | people_widow_listened   (Mother's Day)
// Also read: dust_crane_done (side_dustbowl), law_penny_done (side_law).

import {LOC} from '../../data/locations.js';
import {F,B,R,RH,withCrew} from './_story_kit.js';

// Historical date shown on the card, and the earliest day of play the story can be offered (day 0 is 1 March 1932, as in every pack).
const WHEN={
 general_delivery:['9 August 1932',161], breadline:['14 November 1932',258], house:['20 January 1933',325], cellar:['12 February 1933',348], dust_card:['2 April 1933',397], strike:['11 April 1933',406],
 visiting:['3 September 1933',551], masks:['31 October 1933',609], burial:['5 December 1933',644], hooverville:['8 February 1934',709], widow:['14 May 1933',439]};

// Placement. A bare location id is its front door. Open ground is measured from the middle of the lot; buildings use the story kit, which knows
// their real door, back wall and road, so nobody stands inside a wall when the map is regenerated.
// S(place, right, out): out > 0 on the pavement along the front, out < 0 behind the building. St: on the road outside. Under: a cellar.
const OPEN=new Set(['camp','mine','mill','house','market']),IN_TOWN=new Set(['dallas_mansion','parker_house']);
const lim=(v,a,b)=>Math.max(a,Math.min(b,v));
const S=(loc,r,o)=>OPEN.has(LOC[loc].type)&&!IN_TOWN.has(loc)?{loc,dx:r,dz:o}:o<0?B(loc,lim(r,-8,8),4):F(loc,r,lim(o/7,1,3));
const St=(loc,d,side=0)=>R(loc,d,side);
const Under=(loc,dx,dz)=>({loc,dx,dz,level:'cellar'});
const ped=(key,name,preset,at,o={})=>({key,type:'ped',preset,name,at,behavior:'idle',faction:'civilian',...o});
// A named resident: the living person is used, not a copy, and cannot be killed by a stray bullet mid-story.
const who=(id,name,preset,at,o={})=>ped(id,name,preset,at,{resident:id,essential:true,...o});
const thug=(key,at,weapon,o={})=>({key,type:'ped',preset:'gangster',faction:'criminal',behavior:'hostile',weapon,at,...o});
const watch=(key,at,o={})=>({key,type:'ped',preset:'guard',faction:'guard',behavior:'guard',weapon:'bat',at,...o});
const car=(key,model,at,o={})=>({key,type:'vehicle',model,at,heading:0,...o});
const prop=(key,p,at,o={})=>({key,type:'prop',prop:p,at,...o});
// Story papers: quest:true keeps them out of the inventory, the item is only the shape.
const paper=(key,label,at)=>({key,type:'pickup',item:'registered_mail',label,at,quest:true});
const talk=(w,lines,o={})=>({type:'dialogue',with:w,lines,...o});
const tag=name=>({type:'label',name});
const jump=(to,flag)=>flag?{type:'jump',to,if:{flag}}:{type:'jump',to};
const f=(...ids)=>Object.fromEntries(ids.map(i=>[i,true]));
const base=(key,title,theme,giver,blurb,requires={})=>({id:'sm_people_'+key,title,kind:'side',theme,giver,date:WHEN[key][0],blurb,requires:{missions:[],flags:{},afterDay:WHEN[key][1],...requires}});

const generalDelivery={
 ...base('general_delivery','General Delivery','families',{name:'Moses Tate',preset:'man_town',location:'dallas_barber',resident:'moses_tate'},
  'A Deep Ellum barber wants a customer found: a veteran who marched on Washington for his bonus and never came home. His wife still gets a letter from him every Saturday.',{heatMax:2}),
 setup:{hour:16.5,weather:'clear'},
 stages:[
  talk('moses_tate',[
   ['moses_tate','Sit. You are not here for a trim, but sit, so the window sees a customer.',{any:true}],
   ['moses_tate','Luther Bell. Bugler, 1918. In June he hopped a freight to Washington with the Bonus men, to ask for the money he was promised.'],
   ['clyde','I read about it. The Army burned them out.',{any:true,floyd:'I read about that. They set the Army on them. The Army!'}],
   ['moses_tate','With tanks. His wife Cora does washing behind the Jazz Hall. Every Saturday she gets a letter from him and five dollars.'],
   ['bonnie','Then he\'s working somewhere.',{any:true,ma_barker:'Then he\'s in work, and he\'s too proud to say where.'}],
   ['moses_tate','A man in this chair says he saw Luther Monday. Asleep under our own levee. Find him, please. Go easy. He startles.']],
   {spawn:[who('moses_tate','Moses Tate','man_town','dallas_barber')],checkpoint:true,music:'explore'}),
  {type:'goto',at:S('wd_camp',10,0),radius:9,onFoot:true,objective:'Ask about Luther at the Trinity River Camp',spawn:[ped('slats','Deacon Slats','hobo',S('wd_camp',3,2),{behavior:'sit',essential:true})]},
  talk('slats',[
   ['slats','Deacon Slats, no fixed address, no fixed religion. You\'re the law or you\'re lost.'],
   ['bonnie','Lost. We want Luther Bell.',{any:true,dillinger:'Lost, Deacon. We\'re after a fellow named Luther Bell.'}],
   ['slats','The bugler! He won\'t sleep where folks can see him. Goes down the storm drain where it lets out by the Hooverville. Sundown he plays. Sounds like a church down there.'],
   ['slats','Don\'t let him see a gun. Last men who came at him with guns wore the same uniform he did.']]),
  {type:'goto',at:S('hoover_camp',34,-20),radius:8,onFoot:true,objective:'Reach the storm drain outfall by the Hooverville',checkpoint:true,spawn:[ped('luther','Luther Bell','hobo',S('hoover_camp',28,-12),{essential:true})],
   say:[['bonnie','Listen. Taps.',{any:true,blanche:'Listen. That\'s Taps.'}],['clyde','He\'s good.',{any:true,clyde:'He\'s good. He\'s got the breath for it.',if:{party:2}}],['bonnie','He\'s saying goodnight to somebody.',{any:true,if:{party:2}}]]},
  {type:'follow',key:'luther',path:[S('hoover_camp',28,14),S('hoover_camp',8,28),S('hoover_camp',-18,22),S('hoover_camp',-24,4)],min:4,max:24,objective:'Follow Luther without crowding him'},
  talk('luther',[
   ['luther','You walk like people with something to hide. So I\'m not afraid of you. Say it.'],
   ['clyde','Moses Tate sent us. Your wife is waiting on you.',{any:true,floyd:'Moses Tate sent us, friend. Your wife\'s waiting on you.'}],
   ['luther','Waiting on what? I went to get twelve hundred dollars and I came back with a cough and no bugle case. I pawned my medal in Deep Ellum for the fare.'],
   ['bonnie','But you write to her. Every Saturday, with five dollars in it.',{any:true}],
   ['luther','...Miss, I haven\'t had five dollars since May. I haven\'t written one word.',{any:'...Friend, I haven\'t had five dollars since May. I haven\'t written one word.'}]],{checkpoint:true,music:'sorrow'}),
  {type:'wait',seconds:4,say:[['bonnie','Somebody\'s been writing love letters in that man\'s name.',{any:true,st_clair:'Then somebody has been writing love letters on that man\'s account.'}],['clyde','And paying for the stamp.',{any:true,if:{party:2}}]]},
  {type:'goto',at:'dallas_pawn',radius:8,objective:'Get Luther\'s medal back from Sol Adler',spawn:[who('sol_adler','Sol Adler','man_town','dallas_pawn')]},
  talk('sol_adler',[
   ['sol_adler','The Bell medal. Silver Star, Meuse-Argonne. I gave him four dollars. The silver is worth sixty cents, so do not look at me like that.'],
   ['sol_adler','Nobody buys these. I have a drawer. I polish them on Sundays. Do not tell my competitors.']]),
  {type:'choice',prompt:'Sol wants his four dollars back.',options:[
   {id:'pay',text:'Pay him four dollars',goto:'medal',effects:{money:-4,sympathy:1}},
   {id:'drawer',text:'Buy the whole drawer: twenty dollars',goto:'medal',effects:{money:-20,sympathy:4,flags:f('people_medals_freed')}},
   {id:'lift',text:'Say no, and pick the drawer when he turns around',effects:{sympathy:-2}}]},
  {type:'minigame',game:'lockpick',opts:{difficulty:1},objective:'Pick the medal drawer',say:[['sol_adler','I am going to look at this wall for a while. It is a nice wall.']]},
  tag('medal'),
  {type:'goto',at:'dallas_barber',radius:8,objective:'Ask Moses about the letters',checkpoint:true},
  talk('moses_tate',[
   ['bonnie','Luther never wrote a line. But every letter smells of bay rum, and they\'re all signed "truly yours", like the card in your window.',{any:true,st_clair:'Luther never wrote a line, Mr. Tate. But every letter smells of bay rum, and they\'re all signed "truly yours", like the card in your window. I read handwriting for a living. I read yours on the price list.'}],
   ['moses_tate','...I lent him the train fare. I told him go. When the camp burned I thought, I have killed Cora Bell\'s husband.'],
   ['moses_tate','So I wrote one letter. Then it was Saturday again.'],
   ['clyde','That\'s a hundred dollars a year, Moses.',{any:true,st_clair:'That is two hundred and sixty dollars a year, Moses. On a barber\'s chair.'}],
   ['moses_tate','She writes back. General Delivery, Kansas City. I have them forwarded. I never opened one. He should have those.']]),
  {type:'choice',prompt:'Luther is ready to go home. What does Cora hear?',options:[
   {id:'truth',text:'The truth. She ought to know who wrote to her',goto:'truth',effects:{sympathy:2,flags:f('people_moses_told')}},
   {id:'secret',text:'Let the letters be Luther\'s. Moses can teach him what they said',effects:{sympathy:3,flags:f('people_moses_secret')}}]},
  {type:'escort',key:'luther',at:S('dallas_jazz',20,6),objective:'Walk Luther to Cora\'s wash yard behind the Jazz Hall',spawn:[ped('cora','Cora Bell','woman_town',S('dallas_jazz',22,8),{behavior:'work',essential:true})],
   say:[['luther','He wrote that? "I see your face in the wash water." Moses Tate wrote that?'],['bonnie','You\'d better learn it by heart.',{any:true,ma_barker:'You\'d better learn it by heart, and you\'d better mean it.'}]]},
  talk('cora',[
   ['cora','Your letter said Christmas. It is August, you fool. You are early.'],
   ['luther','I couldn\'t wait for the mail.'],
   ['cora','Your hands are shaking.'],['luther','They do that now.'],['cora','Then give me one of them.']]),
  jump('picture'),
  tag('truth'),
  {type:'escort',key:'luther',at:S('dallas_jazz',20,6),objective:'Walk Luther to Cora\'s wash yard behind the Jazz Hall',spawn:[ped('cora','Cora Bell','woman_town',S('dallas_jazz',22,8),{behavior:'work',essential:true})]},
  talk('cora',[
   ['cora','Moses. Moses Tate wrote those.'],
   ['luther','I had nothing to say that you\'d want to read.'],
   ['cora','Luther, you spell "believe" wrong. You have spelled it wrong for fourteen years. Then you go to Washington and spell it right?'],
   ['cora','I knew by the second Saturday. I wrote back so he would know somebody was home. Come in. And tell that barber he eats here Sundays.']]),
  tag('picture'),
  {type:'photograph',key:'cora',objective:'Take their picture',say:[['bonnie','Hold still. No, don\'t smile. That\'s better than smiling.',{any:true,kelly:'Hold still. Chin up. No, don\'t smile. Trust me, I\'ve studied this.'}]],onDone:{flags:f('people_luther_home')}},
 ],
 rewards:{money:0,sympathy:6,fame:0,items:{camera_film:1,bandage:1}},
 medals:[{id:'gentle',text:'Harm no one',test:'noKills'},{id:'supper',text:'Have Luther home inside twelve minutes',test:'time<720'}],
 epilogue:'Luther Bell plays taps from the roof of the wash house most evenings. Congress paid the veterans their bonus in 1936, over a veto.'};

const breadline={
 ...base('breadline','Two Cups of Flour','breadlines',{name:'Pastor Eli Greer',preset:'preacher',location:'west_dallas_church',resident:'eli_greer'},
  'The county\'s relief flour is making the chapel breadline sick. The good flour is going somewhere, and somebody in the line knows where.',{heatMax:2}),
 setup:{hour:18,weather:'cloudy'},
 stages:[
  talk('eli_greer',[
   ['eli_greer','Put your hand in that sack. Go on. Now rub your fingers.'],
   ['clyde','Grit. That\'s plaster.',{any:true,floyd:'Grit. That\'s plaster. Somebody\'s cut it, like whiskey.',ma_barker:'That\'s plaster. I\'ve baked with chalk in it, and that\'s not chalk.'}],
   ['eli_greer','I fed it to a hundred and forty people before I knew. I said grace over it.'],
   ['nell_ortega','County sacks are stamped with a blue star. I can buy blue-star flour at the Farmers Market any night I like, seventy cents, no questions. So who is eating the wall?'],
   ['eli_greer','I cannot ask you to steal, son.',{any:'I cannot ask you to steal.'}],['bonnie','You didn\'t ask, Pastor. You went to see about the coffee.',{any:true,nelson:'You didn\'t ask. I didn\'t hear anybody ask. Did you hear anybody ask?',ma_barker:'You didn\'t ask, Pastor. You went to see about the coffee, and you\'ll be a good while.'}]],
   {spawn:[who('eli_greer','Pastor Eli Greer','preacher','west_dallas_church'),who('nell_ortega','Nell Ortega','woman_town',S('west_dallas_church',3,14))],checkpoint:true}),
  {type:'goto',at:S('dallas_market',-34,-26),radius:14,objective:'Drive to the Farmers Market after closing'},
  {type:'sneak',at:S('dallas_market',22,6),radius:5,detectors:['dock_a','dock_b'],objective:'Slip round to the loading dock',checkpoint:true,music:'tension',
   spawn:[watch('dock_a',S('dallas_market',15,-18),{name:'Off-duty patrolman'}),watch('dock_b',S('dallas_market',-18,16),{name:'Off-duty patrolman'}),
    car('flour_truck','truck_flatbed',St('dallas_market',30,3),{heading:RH('dallas_market',30),color:0x3d4a3a}),prop('sacks','crate',S('dallas_market',22,2)),prop('sacks2','barrel',S('dallas_market',21,0))],
   say:[['clyde','Those are police shoes.',{any:true,dillinger:'See the shoes? Those are police shoes.'}],['bonnie','Those are police moonlighting.',{any:true,if:{party:2}}]]},
  {type:'interact',at:S('dallas_market',20,6),prompt:'Lift the cellar grate',hold:2.5,objective:'Get into the cellar under the dock'},
  {type:'collect',keys:['tally'],objective:'Find out who is running it',spawn:[paper('tally','Relief tally book',S('dallas_market',19,8))],
   say:[['bonnie','Thirty sacks in, fifteen out, fifteen cut with plaster at the cement works. Initialled every night. R.T.',{any:true,st_clair:'Thirty sacks in, fifteen out, and fifteen cut with plaster at the cement works. Initialled every night. R.T. The fool has signed for it.'}],['clyde','Captain Roy Teller. He signed for it. That\'s a man who has never been afraid of anything.',{any:true,if:{party:2}}]]},
  {type:'enter',vehicle:'flour_truck',objective:'Take the flour truck',heat:1,spawn:[ped('amos','Lester Dill','worker',St('dallas_market',26,4),{essential:true,behavior:'cower'})]},
  talk('amos',[
   ['amos','Don\'t shoot. I only drive it. Dollar a night.'],
   ['bonnie','I know you. You were in the line at the chapel.',{any:true,blanche:'I know you. You were in the line. I gave you the cups.'}],
   ['amos','Every morning. I bring five cups for my five and one for me.'],
   ['clyde','You drive the bad flour out there, and then you stand in line for it?',{any:true,nelson:'You drive it out there and then you stand in LINE for it?'}],
   ['amos','I drive the flour. I didn\'t know it was bad till my Ruthie took sick. I went back to work the next night. You tell me what else I do.']],{checkpoint:true,music:'sorrow'}),
  {type:'deliver',vehicle:'flour_truck',at:'west_dallas_church',objective:'Bring the good flour to Eagle Ford Chapel',failIf:[{vehicleDestroyed:'flour_truck'}],music:'chase',
   say:[['amos','Take the viaduct slow. She sways when she\'s full.'],['clyde','Never driven one full, have you?',{any:true,nelson:'You never drove one full, did you?'}],['amos','Not going this direction.']]},
  {type:'dialogue',with:'walt_dunning',spawn:[who('walt_dunning','Sgt. Walt Dunning','deputy',S('west_dallas_church',-3,16),{faction:'police'})],checkpoint:true,lines:[
   ['walt_dunning','Evening. Keep your hands where they are and I will do the same.'],
   ['walt_dunning','There is a relief truck in front of a church. I am meant to find that suspicious. I followed it here because I have been following it for three weeks.'],
   ['walt_dunning','Somebody drives for them. A name gets me a warrant. No name gets me another three weeks.']]},
  {type:'choice',prompt:'Amos is standing right behind you with his hat in his hands.',options:[
   {id:'amos',text:'Give him Lester Dill',goto:'amos_told',effects:{sympathy:-5,flags:f('people_amos_jailed')}},
   {id:'book',text:'Give him the tally book and never mention a driver',goto:'book_given',effects:{sympathy:3,flags:f('people_amos_spared','people_dunning_book')}},
   {id:'us',text:'"I drove it. Clyde Barrow. Write it down."',effects:{sympathy:4,heat:2,flags:f('people_amos_spared')}}]},
  {type:'escape',heatBelow:1,objective:'Lose the police so they forget the chapel',say:[['walt_dunning','I have to call that in, you understand. I am going to walk to the box. It is a long walk.']],music:'chase'},
  jump('line'),
  tag('amos_told'),
  talk('amos',[['amos','That\'s right, Sergeant. I drove it.'],['amos','Pastor, my oldest can carry six cups if you give her the pan with the handle.'],['walt_dunning','He was honest quicker than the captain will be. I will say so to the judge. It will not help.']]),
  jump('line'),
  tag('book_given'),
  talk('walt_dunning',[['walt_dunning','R.T. ...My own captain.'],['walt_dunning','I asked for a name and you hand me a career. Well. I had stopped liking it.'],['bonnie','You could lose the book.',{any:true,st_clair:'You could lose the book, Sergeant. I\'m told it\'s done.'}],['walt_dunning','That is what every other man on the third floor would do. Good night.']]),
  tag('line'),
  {type:'goto',at:'west_dallas_church',radius:12,objective:'Go back to the chapel',music:'town'},
  {type:'interact',at:'west_dallas_church',prompt:'Serve the line',hold:5,objective:'Help hand out the flour',spawn:[ped('line','Neighbour','woman_town',S('west_dallas_church',12,12),{count:7,spread:5})],
   say:[['eli_greer','Two cups each. Look at them when you do it. Not at the cup.'],['nell_ortega','And if anybody asks where it came from?'],['eli_greer','Matthew six, eleven. That is all I know about it.']],onDone:{flags:f('people_flour_home')}},
 ],
 rewards:{money:0,sympathy:7,fame:2,items:{sandwich:3,coffee:2}},
 medals:[{id:'unseen',text:'Reach the dock unseen',test:'stealth'},{id:'whole',text:'Bring the truck in with 70% of its health',test:'vehicleHealth>70'},{id:'clean',text:'Kill no one',test:'noKills'}],
 news:{headline:'RELIEF FLOUR FOUND CUT WITH PLASTER',body:'A chapel in West Dallas woke to thirty sacks of clean county flour on its step and no notion who left it. The Farmers Market reports a truck missing. The police department reports nothing at all, and was asked twice.'},
 epilogue:'The chapel line has flour through the winter.'};

const houseLeft={
 ...base('house','The House Has Left','foreclosures',{name:'Slim Dawkins',preset:'man_town',location:'platte_store',resident:'slim_dawkins'},
  'The mortgage is on the Fellers\' land. Nobody at the loan company ever wrote down the house. By sunrise it had better be somewhere else.',{heatMax:2}),
 setup:{hour:22,weather:'clear'},
 stages:[
  talk('slim_dawkins',[
   ['slim_dawkins','Settle something. A man mortgages eighty acres. "The land, the well, the fences." Company forecloses at sunrise. Who owns the house?'],
   ['clyde','The company.',{any:true,st_clair:'The company. They always write it so.'}],
   ['slim_dawkins','Read it again. Land. Well. Fences. Otto\'s father hauled that house here on skids in 1899. In the eyes of the law it\'s furniture.'],
   ['otto','So I will take my furniture and go.'],
   ['bonnie','You want to move a house. Tonight.',{any:true,nelson:'You want to steal a house. ...What does it weigh?'}],
   ['otto','In boards. I built it once with my father. I know how it comes apart. I need a driver who is not afraid of the road, and a crowbar.'],
   ['slim_dawkins','There\'s a corner by the State Line Filling Station where three states meet and nobody ever sold the dirt. I\'ve wanted to see something built there since I was a boy.']],
   {spawn:[who('slim_dawkins','Slim Dawkins','man_town','platte_store'),ped('otto','Otto Feller','farmer',S('platte_store',3,14),{essential:true,resident:'otto_feller'})],checkpoint:true}),
  {type:'buy',item:'crowbar',objective:'Buy a crowbar'},
  {type:'goto',at:S('iowa_farm',18,16),radius:12,objective:'Drive to the Feller farm',checkpoint:true,
   spawn:[ped('otto_farm','Otto Feller','farmer',S('iowa_farm',16,14),{essential:true,resident:'otto_feller',behavior:'work'}),ped('hands','Neighbour','farmer',S('iowa_farm',14,20),{count:5,spread:5,behavior:'work'}),ped('oma','Oma Feller','woman_town',S('iowa_farm',0,0),{essential:true,resident:'oma_feller',behavior:'sit'}),
    car('lumber_truck','truck_flatbed',S('iowa_farm',28,20),{color:0x4a3b2a}),prop('boards','crate',S('iowa_farm',24,14)),prop('boards2','crate',S('iowa_farm',25,16))]},
  {type:'interact',at:S('iowa_farm',13,4),prompt:'Pull the porch boards',hold:5,objective:'Take down the porch',music:'town',
   say:[['otto_farm','Every board gets a number. East wall is E. If you lose E-14 the wind comes in on my wife.'],['bonnie','E-14. I\'m writing it on my wrist.',{any:true,blanche:'E-14. I\'m writing it on my wrist, so I shan\'t put it down.'}]]},
  {type:'interact',at:S('iowa_farm',-13,4),prompt:'Lift out the kitchen window',hold:4,objective:'Take out the kitchen window in one piece',say:[['clyde','I\'ve broken a hundred of these. I never once had to give one back.',{any:true,nelson:'I broke a hundred of these. Nobody ever said "give it back".'}]]},
  {type:'dialogue',with:'oma',lines:[
   ['oma','I hear hammering. If you are the company, the parlour is not open.'],
   ['otto_farm','Mama, we have to take the walls now.'],
   ['oma','Take them. I was here when they went up, I can sit here when they go down. I am knitting.']]},
  {type:'rescue',key:'oma',at:S('iowa_farm',27,17),objective:'Walk Oma to the truck, chair, knitting and all',failIf:[{dead:'oma'}],say:[['oma','Do not hurry me, young man. This house has never once moved, and I do not see why it should start by rushing.',{any:'Do not hurry me, dear. This house has never once moved, and I do not see why it should start by rushing.'}]]},
  {type:'collect',keys:['can'],objective:'Something is rattling under the bedroom floor',checkpoint:true,spawn:[paper('can','Coffee can, heavy',S('iowa_farm',1,-1))],
   say:[['bonnie','There\'s three hundred and ten dollars in this can.',{any:true,st_clair:'There\'s three hundred and ten dollars in this can.'}],['clyde','How much is the mortgage?',{any:true,nelson:'So how much do they owe?',if:{party:2}}],['bonnie','Two hundred and eighty.',{any:true,if:{party:2}}]]},
  talk('otto_farm',[
   ['otto_farm','Put it back, please.'],
   ['bonnie','Mr. Feller, you could have paid them.',{any:true,floyd:'Mr. Feller, you had it. You could\'ve paid them off.'}],
   ['otto_farm','That is Jakob\'s. My son. Two years ago he said this farm was a grave with a fence round it, and I hit him, and he went out to the railway line.'],
   ['otto_farm','I sold his horse. Then his gun. I put it in the can for when he comes. If I spend it, then he is not coming.'],
   ['otto_farm','My wife does not know. She thinks we are poor.']],{music:'sorrow'}),
  {type:'choice',prompt:'If the house goes tonight, a boy who comes home will find a hole in the ground.',options:[
   {id:'sign',text:'Paint the new address on the gatepost, big enough to read from a freight car',effects:{sympathy:3,flags:f('people_feller_sign')}},
   {id:'can',text:'Bury the can where the bed stood, with a letter from his father in it',goto:'can',effects:{sympathy:2,flags:f('people_feller_can')}},
   {id:'pay',text:'"Pay the debt, Otto. The easiest house to find is one that hasn\'t moved."',goto:'pay',effects:{sympathy:1,flags:f('people_feller_paid')}}]},
  {type:'interact',at:S('iowa_farm',30,26),prompt:'Paint the gatepost',hold:4,objective:'Leave word for Jakob',say:[['bonnie','"JAKOB. HOUSE AT STATE LINE. SO ARE WE." Anything else?',{any:true,ma_barker:'"JAKOB. HOUSE AT STATE LINE. SO ARE WE." What else? What would he want to know?'}],['otto_farm','...Put: "Door open."']]},
  jump('road'),
  tag('can'),
  {type:'interact',at:S('iowa_farm',1,-1),prompt:'Bury the can',hold:4,objective:'Put the can back where it was',say:[['otto_farm','I am no hand at letters.'],['bonnie','What would you say if he was standing there?',{any:true,ma_barker:'And if he was stood right there, what would you say to him?'}],['otto_farm','I would say, have you eaten.'],['bonnie','Then write that.',{any:true,ma_barker:'Then write that. It\'s all any of them want to hear.'}]]},
  tag('road'),
  {type:'enter',vehicle:'lumber_truck',objective:'Get in. You are driving a house',checkpoint:true},
  {type:'lose',key:'lusk_car',distance:180,objective:'Mr. Tolley of Prairie Mutual has come early. Lose him without losing the kitchen',music:'chase',failIf:[{vehicleDestroyed:'lumber_truck'}],
   spawn:[ped('lusk','Mr. Harmon Tolley','banker',St('iowa_farm',-60,0),{essential:true,behavior:'drive'}),car('lusk_car','plymouth',St('iowa_farm',-62,0),{heading:RH('iowa_farm',-62),driver:'lusk',color:0x2b3a2b})],
   say:[['lusk','Stop! That is a house! You there, stop that house!'],['oma','Faster, please.']]},
  {type:'deliver',vehicle:'lumber_truck',at:'state_line_store',objective:'Haul the house to the State Line Filling Station',failIf:[{vehicleDestroyed:'lumber_truck'}],
   say:[['clyde','What\'s that noise?',{any:true,nelson:'What\'s that? What\'s that NOISE? I\'m not hitting anything!'}],['oma','That is the pantry.']]},
  {type:'interact',at:St('state_line_store',26,9),prompt:'Raise the east wall',hold:6,objective:'Raise the walls before sunrise',checkpoint:true,music:'town',
   spawn:[ped('raisers','Neighbour','farmer',St('state_line_store',24,11),{count:6,spread:5,behavior:'work'}),ped('otto_new','Otto Feller','farmer',St('state_line_store',22,9),{essential:true,resident:'otto_feller'}),ped('oma_new','Oma Feller','woman_town',St('state_line_store',30,9),{essential:true,resident:'oma_feller',behavior:'sit'}),prop('frame','crate',St('state_line_store',27,12),{count:3,spread:3})],
   say:[['otto_new','E-12, E-13... where is E-14?'],['bonnie','On my wrist. And, I believe, in the road.',{any:true,blanche:'On my wrist. The board, I\'m afraid, is in the road.'}]]},
  {type:'wait',seconds:5,say:[['slim_dawkins','Parlour in Missouri. Kitchen in Oklahoma. And the privy, God be praised, in Texas.']]},
  {type:'dialogue',with:'constable',spawn:[ped('constable','Constable Beal','deputy',St('state_line_store',16,8),{faction:'civilian',essential:true}),ped('lusk_new','Mr. Harmon Tolley','banker',St('state_line_store',14,9),{essential:true})],checkpoint:true,lines:[
   ['lusk_new','There it is! Serve them!'],
   ['constable','I have an Oklahoma writ, Mr. Tolley. Where does Oklahoma stop?'],
   ['oma_new','At the bread box.'],
   ['constable','Then I can evict you from the kitchen, ma\'am.'],
   ['oma_new','I shall wait in Missouri. Will you have coffee? You will have to come and get it.'],
   ['constable','...Mr. Tolley, I\'m off duty, and I\'m in Missouri. Drive yourself home.']]},
  {type:'ending',id:'moved',text:'It is the only house in the country where you cross two state lines to fetch the salt. The company got its eighty acres, its well and its fences, and a square of yellow grass where the parlour had been.'},
  jump('end'),
  tag('pay'),
  talk('otto_farm',[
   ['otto_farm','And when he comes, and I have spent it?'],['oma','Otto. He did not leave because of the can.'],
   ['otto_farm','Mama. You knew about the can?'],['oma','I dust under that board. Go and pay the man. Then put my porch back.']]),
  {type:'deliver',ped:'otto_farm',at:'platte_store',objective:'Take Otto to meet Mr. Tolley at Slim\'s Castle before sunrise',checkpoint:true,spawn:[ped('lusk_office','Mr. Harmon Tolley','banker',S('platte_store',4,14),{essential:true})]},
  talk('lusk_office',[
   ['lusk_office','Two hundred and eighty. Yes. There is a late fee, a filing fee and a fee for the... why is he holding a crowbar?'],
   ['clyde','We were moving a house. It\'s off now. I haven\'t decided what else to use it on.',{any:true,nelson:'We were moving a house. Now we\'re not. I still got the crowbar.'}],
   ['lusk_office','No further fees. Sign here.'],
   ['otto_farm','Thirty dollars left. I will start again. He will need a horse.']]),
  {type:'interact',at:S('iowa_farm',13,4),prompt:'Nail back the porch',hold:5,objective:'Go back and put the porch on again',say:[['bonnie','P-9 goes next to P-10, Clyde.',{any:'P-9 goes next to P-10.',bonnie:'P-9 goes next to P-10, {other}.',ma_barker:'P-9 goes next to P-10. I can see that from here, and I\'m holding the lantern.'}],['clyde','I\'ve been doing this for one night and I already have a foreman.',{any:true,dillinger:'I\'ve been a carpenter one night, and already I\'ve got a warden.',if:{party:2}}]]},
  {type:'ending',id:'paid',text:'The house stayed where it was, less one board. Otto cut a new E-14 and left it unpainted. He says it is so that Jakob will know somebody has been looking after the place.'},
  tag('end'),
  {type:'wait',seconds:3,onDone:{flags:f('people_house_saved')}},
 ],
 rewards:{money:15,sympathy:8,fame:2,items:{pie:2,coffee:2}},
 medals:[{id:'crockery',text:'Arrive with the pantry intact: 70% vehicle health',test:'vehicleHealth>70'},{id:'quiet',text:'Kill no one',test:'noKills'},{id:'sunrise',text:'Finish inside sixteen minutes',test:'time<960'}],
 news:{headline:'MORTGAGE DOES NOT MENTION HOUSE',body:'Prairie Mutual Loan finds that its paper on the Feller place covers the land, the well and the fences, and says nothing whatever about a seven-room farmhouse. A lawyer consulted by this paper says the question of whether a house is furniture has never been settled, and that he would enjoy settling it.'},
 epilogue:'A cousin, Marvin Feller, farms that road now. He made the company write down the house, the barn and the pump, and read it all back to him.'};

const dustCard={
 ...base('dust_card','The Dust Card','strikers',{name:'Big Stan Kowalski',preset:'worker',location:'joplin_saloon',resident:'stan_kowalski'},
  'The mine doctor X-rays every man, then some are let go as "not suited". Nobody tells them why. The union wants to see the cards.',{heatMax:2}),
 setup:{hour:21.5,weather:'fog',weapons:{revolver:18}},
 stages:[
  talk('stan_kowalski',[
   ['stan_kowalski','You hear that? Whole bar, coughing. We call it the miner\'s con. Company calls it cigarettes.'],
   ['ruby_lamar','I\'ve buried nine regulars since New Year. I keep their mugs up there. I\'m running out of shelf.'],
   ['stan_kowalski','They take a picture of your chest. Next week, pink slip: "not suited". No reason. The reason is on a card, and the card is in the mine office safe.'],
   ['stan_kowalski','I do not want the money. I want the cards. A man should be told.'],
   ['ruby_lamar','The old drift runs from the workings right to my cellar. My first husband dug the last of it. He wasn\'t after lead.']],
   {spawn:[who('stan_kowalski','Big Stan Kowalski','worker','joplin_saloon'),who('ruby_lamar','Ruby Lamar','woman_town',S('joplin_saloon',3,14))],checkpoint:true}),
  {type:'goto',at:S('commerce_mine',46,34),radius:14,objective:'Drive to the Lead & Zinc Mine'},
  {type:'sneak',at:S('commerce_mine',14,8),radius:4,detectors:['night_a','night_b','night_c'],objective:'Reach the mine office without being seen',checkpoint:true,music:'tension',
   spawn:[watch('night_a',S('commerce_mine',26,16),{weapon:'shotgun'}),watch('night_b',S('commerce_mine',-16,20),{weapon:'shotgun'}),watch('night_c',S('commerce_mine',10,-20),{weapon:'revolver'})]},
  {type:'minigame',game:'safecrack',opts:{difficulty:2},objective:'Open the clinic safe'},
  {type:'collect',keys:['cards_a','cards_b'],objective:'Take the X-ray cards',spawn:[paper('cards_a','X-ray cards, A to K',S('commerce_mine',13,7)),paper('cards_b','X-ray cards, L to Z',S('commerce_mine',15,9))],
   say:[['bonnie','"Second stage. Not told." "Third stage. Not told." There must be a hundred and forty.',{any:true,st_clair:'"Second stage. Not told." "Third stage. Not told." There must be a hundred and forty. They\'ve kept lovely books.'}],['bonnie','Kowalski, Stanislaw. "Third stage. Not told."',{any:true,blanche:'Kowalski, Stanislaw. "Third stage. Not told." Oh. Oh, no.'}],['clyde','...Put that one in your pocket.',{any:'...Put that one in a pocket.'}]]},
  {type:'photograph',at:S('commerce_mine',14,8),objective:'Photograph the cards where they lie',
   say:[['bonnie','Clyde. Look at the signature. "H. Finch, M.D."',{any:'Look at the signature. "H. Finch, M.D."',bonnie:'{other}. Look at the signature. "H. Finch, M.D."'}],['clyde','Doc Finch? He dug a slug out of me and wouldn\'t take a dime.',{any:'Doc Finch? He\'s dug slugs out of half the state and won\'t take a dime.',clyde:'Doc Finch? He dug a slug out of me and wouldn\'t take a dime.'}],['bonnie','Maybe that\'s why.',{any:true,if:{party:2}}]]},
  {type:'goto',at:S('commerce_mine',-24,-18),radius:5,onFoot:true,objective:'The shift whistle! Get to the old drift',timeLimit:90,heat:1,music:'chase',spawn:[watch('chaser',S('commerce_mine',30,26),{behavior:'hostile',weapon:'revolver',count:2,spread:4})],say:[['chaser_0','Office lamp is lit! Office!']]},
  {type:'goto',at:'joplin_saloon',radius:12,objective:'Follow the drift under the hill to Ruby\'s cellar',checkpoint:true,say:[['clyde','I hate it down here. It\'s like being filed.',{any:true,dillinger:'I don\'t care for this. It\'s got the same air as solitary.',nelson:'I hate this. I hate it down here. It\'s like being in a DRAWER.'}],['bonnie','Think of Ruby\'s husband, digging toward the whiskey.',{any:true,if:{party:2}}]]},
  {type:'goto',at:'platte_doctor',radius:8,objective:'Have a word with Doc Finch at Main Street Drugs',spawn:[who('hollis_finch','Doc Hollis Finch','doctor','platte_doctor')]},
  talk('hollis_finch',[
   ['hollis_finch','Which of you is shot? ...Ah. No. It\'s that.'],
   ['hollis_finch','Two hundred a month. My wife was in the sanatorium at Mount Vernon. Consumption. You\'ll notice the joke.'],
   ['hollis_finch','If I told a man, he went home to die and they hired a doctor who wouldn\'t tell him either. So I signed. She died in October. I kept signing. I have no reason for that part.'],
   ['bonnie','Is that why you patch people for nothing?',{any:true,blanche:'Is that why you mend people for nothing?'}],
   ['hollis_finch','I\'m a hundred and forty behind, Miss Parker.',{any:'I\'m a hundred and forty behind.'}]],{checkpoint:true,music:'sorrow'}),
  {type:'choice',prompt:'The Dispatch will print whatever you hand it.',options:[
   {id:'name',text:'Print it all, with his name on it',goto:'opal',effects:{sympathy:1,flags:f('people_finch_named')}},
   {id:'shield',text:'Cut the signature off every card. This town needs a doctor',goto:'opal',effects:{sympathy:-1,flags:f('people_finch_shielded')}},
   {id:'speak',text:'"Get your hat. You\'re going to tell them yourself."',effects:{sympathy:4,flags:f('people_finch_testified')}}]},
  {type:'escort',key:'hollis_finch',at:'joplin_saloon',objective:'Walk Doc Finch to the union men at the House of Lords',failIf:[{dead:'hollis_finch'}],music:'tension',
   spawn:[thug('goon',S('joplin_saloon',24,18),'bat',{name:'Company man',count:3,spread:4})],say:[['hollis_finch','I\'ve read about this feeling. Lightness. It\'s usually blood loss.']]},
  talk('hollis_finch',[
   ['hollis_finch','Gentlemen. My name is on your cards. I\'m going to read them, and then you may do as you like with me.'],
   ['hollis_finch','Abbott, James. Second stage...'],
   ['ruby_lamar','He read for two hours. Nobody touched him. I think he\'d have preferred it.']]),
  tag('opal'),
  {type:'goto',at:'joplin_station',radius:10,objective:'Give the plates to Opal Reeves at the Joplin Depot',spawn:[who('opal_reeves','Opal Reeves','woman_town','joplin_station')]},
  talk('opal_reeves',[
   ['opal_reeves','Opal Reeves, Dispatch. My editor thinks I\'m covering a flower show.'],
   ['opal_reeves','Good Lord. "Not told." They had a rubber stamp made. Somebody sat down and ordered the stamp.'],
   ['bonnie','Can you print it?',{any:true,st_clair:'Can you print it? All of it? I\'ve had editors lose their nerve on page two.'}],['opal_reeves','I can print it before he reads it. That\'s the same thing.']]),
  {type:'goto',at:'joplin_saloon',radius:10,objective:'Go back to Stan'},
  {type:'choice',prompt:'Stan\'s own card is still in Bonnie\'s pocket. He is laughing at something Ruby said.',options:[
   {id:'give',text:'Hand it to him',effects:{sympathy:2,flags:f('people_stan_knows')}},
   {id:'burn',text:'Leave it in your pocket. Let him have tonight',goto:'kept',effects:{flags:f('people_stan_not_told')}}]},
  talk('stan_kowalski',[
   ['stan_kowalski','...Third stage. Out of how many?'],['bonnie','Three.',{any:true,floyd:'Three, Stan. It\'s out of three.'}],
   ['stan_kowalski','Huh. "A man should be told." I said that. Big mouth.'],
   ['stan_kowalski','No, no. Thank you. Now I know what I can spend. Ruby! Leave a space on the shelf, and get me the strike committee.']]),
  jump('end'),
  tag('kept'),
  talk('stan_kowalski',[['stan_kowalski','Mine was not in there? See, Ruby? Lungs like a horse. My father, same.'],['ruby_lamar','I saw your face, honey. I\'ll tell him Sunday. He\'s a better listener Sundays.']]),
  tag('end'),
  {type:'wait',seconds:2,onDone:{flags:f('people_cards_out')}},
 ],
 rewards:{money:35,sympathy:7,fame:4,items:{doctor_bag:1}},
 medals:[{id:'ghost',text:'Reach the office unseen',test:'stealth'},{id:'nokill',text:'Kill no one',test:'noKills'},{id:'unhurt',text:'Take no damage',test:'noDamage'}],
 news:{headline:'"NOT TOLD": MINE HID SICKNESS FROM 140 MEN',body:'By Opal Reeves. X-ray cards from a Joplin lead and zinc company show scores of miners with dust on the lungs, each marked with a rubber stamp: NOT TOLD. The company says the cards are stolen. It does not say they are false.'},
 epilogue:'The mugs stay on Ruby\'s shelf. Somebody has started putting names under them.'};

const strike={
 ...base('strike','The 5:40 from Stringtown','strikers',{name:'Ruby Lamar',preset:'woman_town',location:'joplin_saloon',resident:'ruby_lamar'},
  'Joplin\'s miners are out. The company has hired men with clubs, and a boxcar of strikebreakers is due on the evening freight.',{missions:['sm_people_dust_card'],heatMax:3}),
 setup:{hour:14.5,weather:'cloudy',weapons:{revolver:24}},
 stages:[
  talk('ruby_lamar',[
   ['ruby_lamar','House of Lords is a soup kitchen now. I never thought I\'d see men line up in here sober.'],
   ['stan_kowalski','Ninth day. Company sent a fellow named Strode. Calls himself captain. Captain of what, I do not know. He counts our windows.'],
   ['ruby_lamar','I need groceries, and I need somebody at the door who doesn\'t mind being disliked.']],
   {spawn:[who('ruby_lamar','Ruby Lamar','woman_town','joplin_saloon'),who('stan_kowalski','Big Stan Kowalski','worker',S('joplin_saloon',3,14))],checkpoint:true}),
  {type:'buy',item:'groceries',objective:'Buy groceries for the kitchen (any general store)'},
  {type:'deliver',item:'groceries',at:'joplin_saloon',objective:'Bring the groceries to the House of Lords'},
  {type:'defend',at:'joplin_saloon',seconds:75,objective:'Keep Strode\'s men out of the kitchen',checkpoint:true,music:'shootout',
   waves:[{delay:3,spawn:[thug('club_a',S('joplin_saloon',30,10),'bat',{name:'Strode\'s man',count:3,spread:4})]},{delay:32,spawn:[thug('club_b',S('joplin_saloon',-30,16),'bat',{name:'Strode\'s man',count:4,spread:4})]}],
   say:[['ruby_lamar','Mind the soup! Hit them on the pavement side!']]},
  talk('stan_kowalski',[
   ['stan_kowalski','That was to keep us looking at the door. The 5:40 brings strikebreakers from Texas. Locked in a boxcar, so they do not get ideas.'],
   ['stan_kowalski','They are not bad men. They are hungry men. It stops for water at Stringtown. Go talk to them. Nobody ever does.']]),
  {type:'goto',at:S('stringtown_dance',26,18),radius:12,objective:'Meet the freight at Stringtown',timeLimit:600,failMessage:'The 5:40 has gone through.',checkpoint:true,
   spawn:[watch('car_guard',S('stringtown_dance',30,28),{name:'Strode\'s guard',weapon:'shotgun'}),ped('reuben','Julian Tate','worker',S('stringtown_dance',36,26),{essential:true}),ped('hands','Hired man','worker',S('stringtown_dance',40,28),{count:6,spread:4})]},
  {type:'hold_up',key:'car_guard',objective:'Disarm the guard on the boxcar',say:[['clyde','You locked thirty men in a wooden box. Where\'s the key?',{any:true,floyd:'You got thirty men nailed in a box. Like shoats. Where\'s the key?'}],['car_guard','Strode has it! I only get the whistle!']]},
  {type:'interact',at:S('stringtown_dance',36,26),prompt:'Break the boxcar lock',hold:3,objective:'Open the car'},
  jump('nephew','people_luther_home'),
  talk('reuben',[
   ['reuben','Julian Tate. Deep Ellum. They said three dollars a day, mining. Nobody said why the last fellows left.'],
   ['bonnie','They\'re on strike. It\'s killing them.',{any:true,floyd:'They\'re on strike up there. That dust\'s killing them.'}],
   ['reuben','The strike or the mining?'],['bonnie','The mining.',{any:true,nelson:'The MINING.',if:{party:2}}],
   ['reuben','Well. Then somebody ought to have said.']]),
  jump('bridge'),
  tag('nephew'),
  talk('reuben',[
   ['reuben','Hold on. You are the two that brought Luther Bell home. My uncle Moses told me about you while he cut my hair for this job.',{any:'Hold on. You are the ones that brought Luther Bell home. My uncle Moses told me about you while he cut my hair for this job.'}],
   ['bonnie','Did he tell you there was a strike?',{any:true,nelson:'And he didn\'t say there\'s a STRIKE on?'}],
   ['reuben','He did not know. If he knew, he would have cut it crooked.']]),
  tag('bridge'),
  talk('reuben',[
   ['reuben','That guard kept asking the brakeman when we cross the trestle by the mine. Three times he asked. Then he asked to ride in the caboose.'],
   ['clyde','...He\'s not worried about being late.',{any:true,dillinger:'...That fellow isn\'t worried about being late. I\'ve cased enough jobs. He wants to know when to be off it.'}]],{music:'tension'}),
  {type:'goto',at:S('commerce_mine',42,-36),radius:8,objective:'Beat the train to the trestle by the mine',timeLimit:240,failMessage:'The charge went off under the 5:40.',checkpoint:true,music:'chase',spawn:[prop('charge','crate',S('commerce_mine',42,-37)),ped('pete','Pete Sobol','worker',S('commerce_mine',50,-42),{essential:true})]},
  {type:'interact',key:'charge',prompt:'Pull the caps',hold:4,objective:'Make the dynamite safe',timeLimit:40,failMessage:'Too late. The trestle went, and the boxcar with it.',say:[['bonnie','That\'s union paper on the crate. Stan\'s own local.',{any:true,st_clair:'That\'s union paper on the crate. Stan\'s own local. How very convenient.'}],['clyde','Somebody wants it to be.',{any:true,if:{party:2}}]]},
  {type:'chase',key:'pete',distance:4,path:[S('commerce_mine',70,-20),'commerce_garage'],objective:'Catch the man running from the trestle'},
  {type:'hold_up',key:'pete',failIf:[{dead:'pete'}],objective:'Make him talk'},
  talk('pete',[
   ['pete','It was empties! He told me coal empties! Thirty dollars to scare the company!'],
   ['bonnie','There are thirty men on it.',{any:true,ma_barker:'There\'s thirty men on that train, you stupid boy. Somebody had every one of them.'}],
   ['pete','...I\'ve been in the local six years. My card is in my shoe. Oh, God. He told me empties.'],
   ['clyde','Thirty dead men and a union crate. Strode would never have had to swing a club again.',{any:true,st_clair:'Thirty dead men and a union crate. Strode would never have had to pay for a club again. That was a thirty-dollar investment.'}]],{checkpoint:true,music:'sorrow'}),
  {type:'choice',prompt:'Pete Sobol was bought, and was nearly a murderer. Who gets him?',options:[
   {id:'confess',text:'Opal Reeves. He tells it in print with Strode\'s thirty dollars on the table',effects:{sympathy:4,flags:f('people_pete_confessed')}},
   {id:'maddox',text:'Chief Maddox. Let the law look at Strode for once',goto:'maddox',effects:{sympathy:1,flags:f('people_pete_jailed')}},
   {id:'stan',text:'Stan. It was his name on the crate',goto:'stan',effects:{sympathy:2,flags:f('people_pete_judged')}}]},
  {type:'goto',at:'joplin_station',radius:12,objective:'Take Pete to Opal and meet the train',spawn:[who('opal_reeves','Opal Reeves','woman_town','joplin_station')]},
  talk('opal_reeves',[['opal_reeves','You want him to say this on the record, with his name.'],['pete','I want to say it before I think about it.'],['opal_reeves','Sit there. Start with the thirty dollars. Take your hat off, you\'ll feel better.']]),
  jump('arrival'),
  tag('maddox'),
  {type:'goto',at:'joplin_police',radius:10,objective:'Leave Pete with Chief Maddox, and do not linger',spawn:[who('orrin_maddox','Chief Orrin Maddox','deputy','joplin_police',{faction:'police'})]},
  talk('orrin_maddox',[['orrin_maddox','I know who you are. I also know who Strode is, and he told me this morning there would be a wreck tonight. I thought he was being poetic.'],['orrin_maddox','I\'ll take the boy. Go out by the yard. There\'s a photograph of you two on the front door, and it\'s a good likeness.',{any:'I\'ll take the boy. Go out by the yard. There\'s a photograph from the wanted file on the front door, and it\'s a good likeness.',kelly:'I\'ll take the boy. Go out by the yard. No, Mr. Kelly, you are not on the front door. You are round the side.'}]]),
  jump('arrival'),
  tag('stan'),
  {type:'goto',at:'joplin_saloon',radius:10,objective:'Bring Pete to Stan'},
  talk('stan_kowalski',[['stan_kowalski','Give me your card, Pete.'],['pete','Stan...'],['stan_kowalski','I am holding it. Till you earn it. You peel potatoes. Every man who sits down, you tell him what you did, then you give him his soup.'],['ruby_lamar','That\'s cruel, Stan.'],['stan_kowalski','No. Cruel is if I do it quiet, and he never knows who knew.']]),
  tag('arrival'),
  {type:'escort',key:'reuben_joplin',at:S('joplin_station',22,16),objective:'Walk the hired men through the picket line, out loud and in the open',checkpoint:true,
   spawn:[ped('reuben_joplin','Julian Tate','worker',S('joplin_station',44,20),{essential:true}),ped('pickets','Picket','worker',S('joplin_station',18,18),{count:8,spread:7})],
   say:[['reuben_joplin','Thirty of us. Nobody told us. We would like to not go to work, if you will show us how it is done.']]},
  jump('knows','people_stan_knows'),
  talk('stan_kowalski',[['stan_kowalski','Ten days we stand here saying "nobody crosses". I never thought what to say if somebody says "all right".'],['stan_kowalski','Ruby! Thirty more bowls!']]),
  jump('end'),
  tag('knows'),
  talk('stan_kowalski',[['stan_kowalski','I told the doctor, get me to the end of this. He says maybe. Look at that. Thirty more. That is the end of it, right there. That is what the end looks like.'],['reuben_joplin','You all right, sir?'],['stan_kowalski','Dust. Sit, sit. Eat.']]),
  tag('end'),
  {type:'photograph',at:S('joplin_station',18,18),objective:'One picture, both sides of the line',onDone:{flags:f('people_strike_won')}},
 ],
 rewards:{money:40,sympathy:9,fame:5,items:{blue_plate:2,moonshine:2}},
 medals:[{id:'empty',text:'No one dies in this strike',test:'noKills'},{id:'ontime',text:'Settle it inside twenty minutes',test:'time<1200'},{id:'sound',text:'Take no damage',test:'noDamage'}],
 news:{headline:'STRIKEBREAKERS JOIN STRIKE',body:'Thirty Texas men hired to end the Joplin mine strike stepped off the 5:40 last night, were told what it was about, and lined up for soup. Dynamite found at the trestle by the mine is said to have been paid for in company money. A Captain Strode has left town and his hat.'},
 epilogue:'The company settled in May: masks, wet drilling, and every man told.'};

const visiting={
 ...base('visiting','Visiting Sunday','families',{name:'Cumie Barrow',preset:'woman_town',location:'barrow_station',resident:'cumie_barrow'},
  'One Sunday a month a bus of mothers goes down to the Eastham prison farm. The driver has quit, and the warden has stopped answering letters. Clyde knows the road.',{heatMax:2}),
 setup:{hour:7,weather:'heat'},
 stages:[
  talk('cumie_barrow',[
   ['cumie_barrow','I went down there every month you were in it. Four hours on that bus, twenty minutes on a bench. I wouldn\'t have missed one.'],
   ['cumie_barrow','I buried Marvin in July. I don\'t have a boy down there now. But there are nine of us still go, and I go to hold the cake.'],
   ['clyde','Mama, I\'d drive into the county jail before I\'d drive back down there.'],
   ['cumie_barrow','I know it. That\'s why I\'m asking and not telling. The driver quit. And Ola Grady has had two letters come back from her Carl, not opened.'],
   ['ola','It\'s only the mails. I made him the lemon one.']],
   {spawn:[who('cumie_barrow','Cumie Barrow','woman_town','barrow_station'),ped('ola','Ola Grady','woman_town',S('barrow_station',3,14),{essential:true}),ped('mothers','Convict\'s mother','woman_town',S('barrow_station',10,14),{count:5,spread:3})],checkpoint:true}),
  {type:'enter',vehicle:'mothers_bus',objective:'Drive the mothers\' bus',spawn:[car('mothers_bus','bus',St('barrow_station',20,4),{heading:RH('barrow_station',20),color:0x6b2a22})],onDone:{flags:f('people_drove_bus')}},
  {type:'deliver',vehicle:'mothers_bus',at:'eastham_farm',objective:'Take the mothers to Eastham Prison Farm',failIf:[{vehicleDestroyed:'mothers_bus'}],
   say:[['cumie_barrow','Second gear, son.',{any:true}],['clyde','There\'s no second gear.'],['ola','Carl plays the mouth harp. The guards let him, he wrote me. He says it\'s the same tunes but slower.'],['bonnie','Clyde, your hands.',{any:'Your hands.',bonnie:'Clyde, your hands.',if:{party:2}}],['clyde','They\'re only holding the wheel.',{if:{party:2}}]]},
  {type:'dialogue',with:'cole_sutter',checkpoint:true,music:'tension',spawn:[who('cole_sutter','Warden Cole Sutter','guard','eastham_farm',{behavior:'idle'}),ped('yancey','Toby Yancey','guard',S('eastham_farm',5,14),{essential:true,behavior:'idle'}),
     ped('gate','Convict\'s mother','woman_town',S('eastham_farm',12,14),{count:5,spread:3}),ped('ola_gate','Ola Grady','woman_town',S('eastham_farm',9,14),{essential:true}),who('cumie_gate','Cumie Barrow','woman_town',S('eastham_farm',10,14),{resident:'cumie_barrow'})],lines:[
   ['cole_sutter','No visits, ladies. Quarantine. Measles in the building.'],
   ['ola_gate','I\'ve had the measles, sir.'],['cole_sutter','Then you will know how unpleasant they are. Turn it around, driver.'],
   ['cumie_gate','We\'ll wait.'],['cole_sutter','For what?'],['cumie_gate','For you to think of a better one.'],
   ['yancey','(low) You, driver. There\'s a culvert on the road north. I\'m off at the quarter hour.']]},
  {type:'goto',at:'eastham_culvert',radius:9,onFoot:true,objective:'Meet the guard at the drainage culvert while the mothers sing at the gate',say:[['cumie_gate','"Shall we gather at the river..." Louder, girls. He has a window open.']],
   spawn:[ped('yancey_road','Toby Yancey','guard',{loc:'eastham_culvert',dx:5,dz:4},{essential:true,behavior:'idle',faction:'civilian'})]},
  talk('yancey_road',[
   ['yancey_road','There\'s no measles. Three men on the line cut their own heel strings last month so they wouldn\'t have to go back out. He doesn\'t want that seen from a bench.'],
   ['clyde','I had two toes off for the same reason. With an axe.'],
   ['yancey_road','...Then I don\'t have to explain it to you.'],
   ['yancey_road','The cake lady. Grady. He dropped in the bean field, nineteen days ago. A hundred and eight degrees and Sutter had the water wagon sent back. They put him behind the hog lot, with a number.'],
   ['bonnie','Nobody wrote to her.',{any:true,blanche:'And nobody wrote to her. Not one line.'}],['yancey_road','I\'m telling you what I am ashamed of, miss. I have a list.',{any:'I\'m telling you what I am ashamed of. I have a list.'}]],{checkpoint:true,music:'sorrow'}),
  {type:'sneak',at:B('eastham_farm',20,22),radius:6,detectors:['picket_a','picket_b'],objective:'Reach the burying ground behind the hog lot',checkpoint:true,music:'tension',
   spawn:[watch('picket_a',B('eastham_farm',-10,14),{weapon:'rifle'}),watch('picket_b',B('eastham_farm',46,16),{weapon:'shotgun'}),prop('marker','fence_post',B('eastham_farm',20,23)),{key:'harp',type:'pickup',item:'heirloom',label:'A mouth harp, left on the board',quest:true,at:B('eastham_farm',21,23)}]},
  {type:'photograph',key:'marker',objective:'Photograph the marker: number 61204, and no name',say:[['clyde','I knew every row out here. This is a new row.']]},
  {type:'collect',keys:['harp'],objective:'Somebody left his mouth harp on the board. Take it'},
  {type:'goto',at:'eastham_farm',radius:12,objective:'Go back to the gate',checkpoint:true,say:[['bonnie','What are you going to do?',{any:true,floyd:'What are you fixing to do?',if:{party:2}}],['clyde','What I want to do, or what I am going to do?',{if:{party:2}}]]},
  {type:'choice',prompt:'Sutter is at the gate. Nine mothers are on their third hymn. You have a photograph.',options:[
   {id:'visits',text:'Trade him the picture: visits today, and every month, for all of them',effects:{sympathy:4,flags:f('people_visits_open')}},
   {id:'paper',text:'Keep it. The Dispatch prints it, and nobody sees her boy today',goto:'paper',effects:{sympathy:3,fame:1,flags:f('people_sutter_exposed')}}]},
  talk('cole_sutter',[
   ['cole_sutter','A stake in a field. What is that supposed to be?'],['bonnie','A headline. Or a bench, a pitcher of water and twenty minutes. You choose.',{any:true,st_clair:'A headline. Or a bench, a pitcher of water and twenty minutes. I\'ve sold headlines to better men. Choose.'}],
   ['cole_sutter','...The doctor tells me the measles has cleared up.'],
   ['cole_sutter','I know your face, driver. I had you in the bean rows.'],['clyde','Yes, sir. I expect I\'ll be back.']]),
  {type:'dialogue',with:'ellis',spawn:[ped('ellis','Ellis, a trusty','worker',S('eastham_farm',8,14),{essential:true})],music:'sorrow',lines:[
   ['ellis','Mrs. Grady? I bunked over Carl. I asked could I be the one.'],
   ['ola_gate','Is he poorly?'],
   ['ellis','No, ma\'am. Not any more. It was quick and it was a Tuesday. He was telling a joke. I never got the end of it.'],
   ['ola_gate','...It was the one about the preacher and the mule.'],
   ['ellis','Yes, ma\'am.'],['ola_gate','The mule says "I thought you were driving."'],
   ['ellis','I will tell the others. They have been asking.']]},
  jump('home'),
  tag('paper'),
  {type:'escort',key:'ola_gate',at:S('eastham_farm',26,14),objective:'Take Ola Grady aside',music:'sorrow'},
  talk('ola_gate',[
   ['clyde','Mrs. Grady. Carl died. Nineteen days ago, in the field. It was the heat. They ought to have written and they didn\'t.'],
   ['ola_gate','No, the letters came back, that\'s all it...'],
   ['clyde','This was his.'],
   ['ola_gate','...It\'s still got the tooth mark. He was six. He bit it to see was it silver.'],
   ['ola_gate','You said it straight. Nine people have been kind to me all morning and I knew. Thank you for saying it straight.']]),
  {type:'escape',heatBelow:1,heat:2,objective:'Sutter has seen the camera. Lose his riders',music:'chase',checkpoint:true,say:[['cumie_gate','Go on, son. We\'re a church outing. Nobody shoots a church outing.']]},
  {type:'goto',at:'dallas_paper',radius:10,objective:'Give the picture to Opal Reeves at the Dispatch',spawn:[who('opal_reeves','Opal Reeves','woman_town','dallas_paper')]},
  talk('opal_reeves',[['opal_reeves','Six-one-two-zero-four. Does he have a name?'],['bonnie','Carl Grady. He played the mouth harp.',{any:true,blanche:'Carl Grady. He played the mouth harp.'}],['opal_reeves','Then that\'s the headline, and the number can go underneath.']]),
  {type:'goto',at:'barrow_station',radius:12,objective:'Go home. The mothers\' bus is back'},
  jump('cake'),
  tag('home'),
  {type:'deliver',vehicle:'mothers_bus',at:'barrow_station',objective:'Take everybody home',failIf:[{vehicleDestroyed:'mothers_bus'}],checkpoint:true,say:[['ola_gate','Will you play it, somebody? I don\'t mind if it\'s bad.'],['bonnie','It\'ll be bad.',{any:true,nelson:'It\'ll be bad.'}],['ola_gate','Slower, then.']]},
  tag('cake'),
  {type:'dialogue',with:'cumie_home',spawn:[who('cumie_home','Cumie Barrow','woman_town','barrow_station',{resident:'cumie_barrow'}),ped('ola_home','Ola Grady','woman_town',S('barrow_station',3,14),{essential:true})],lines:[
   ['ola_home','There\'s a whole lemon cake here. Somebody eat it. I\'m not carrying it back up the stairs.'],
   ['cumie_home','Sit down, Ola. I\'ll get the plates.'],
   ['ola_home','You\'ll come next month, Cumie?'],['cumie_home','I\'ll hold the cake.'],
   ['cumie_home','You drove back down there, son. You didn\'t have to go in the gate.'],['clyde','Yes, Mama. I did.']]},
 ],
 rewards:{money:0,sympathy:8,fame:2,items:{pie:2,red_beans:1}},
 medals:[{id:'unseen',text:'Reach the burying ground unseen',test:'stealth'},{id:'outing',text:'Kill no one on a church outing',test:'noKills'}],
 news:{headline:'PRISON FARM LOSES COUNT OF ITS DEAD',body:'Relatives of men held at the Eastham farm say visits were refused on account of a measles outbreak that no doctor in the county has heard of. One convict, Carl Grady, 23, is known to have died of heat in August. His mother learned of it from strangers.'},
 epilogue:'Somebody has painted a name on board 61204. It gets painted over, and then it gets painted again.'};

const masks={
 ...base('masks','Masks on Swiss Avenue','families',{name:'Nell Ortega',preset:'woman_town',location:'west_dallas_store',resident:'nell_ortega'},
  'Somebody took Nell Ortega\'s credit book, and now a rich man owns every family in West Dallas. Tonight he is giving a costume party.',{heatMax:2}),
 setup:{hour:19.5,weather:'clear'},
 stages:[
  talk('nell_ortega',[
   ['nell_ortega','My book. Six years of who owes for beans. A hundred and twelve families. I never pressed one of them.'],
   ['nell_ortega','Tuesday it was gone. Friday, men in neckties: "Whitlock Collections. Pay by Monday or we take the furniture." They took the Pruetts\' bed with Mr. Pruett in it.'],
   ['clyde','Harlan Whitlock? I thought his bank went under in March.',{any:true,st_clair:'Harlan Whitlock. I understood that his bank went under in March.'}],
   ['nell_ortega','A bank like that shuts for a month and comes back with new carpet. Now he buys debts too, a penny on the dollar. He says it is the only crop still growing.'],
   ['nell_ortega','He has a costume ball tonight, Swiss Avenue. He has it there, to show people. ...Get it. Then burn it, please. Do not bother reading it.'],
   ['bonnie','Why would we read it, Nell?',{any:true,st_clair:'Why would we read it, Nell?'}],['nell_ortega','No reason.']],{spawn:[who('nell_ortega','Nell Ortega','woman_town','west_dallas_store')],checkpoint:true}),
  {type:'buy',item:'bandana',objective:'Buy a bandana. It is a costume party'},
  {type:'goto',at:S('dallas_mansion',26,20),radius:9,onFoot:true,objective:'Go to the Swiss Avenue Mansion',checkpoint:true,music:'romance',
   spawn:[watch('door_a',S('dallas_mansion',18,14),{name:'Footman',weapon:'fists'}),watch('yard_a',S('dallas_mansion',-18,14)),watch('yard_b',S('dallas_mansion',4,-20)),
    ped('guests','Masked guest','woman_town',S('dallas_mansion',22,26),{count:4,spread:4}),who('harlan_whitlock','Harlan Whitlock','banker','dallas_mansion')],
   say:[['clyde','There\'s a pirate. There\'s a cardinal. That\'s two Napoleons.',{any:true,kelly:'A pirate. A cardinal. TWO Napoleons. And not one of me!'}]]},
  {type:'choice',prompt:'How do two wanted people get into a costume party?',options:[
   {id:'front',text:'Take the bandanas off and go as Bonnie and Clyde',effects:{flags:f('people_came_as_themselves')}},
   {id:'cellar',text:'Round the back and through the coal cellar',goto:'cellar',effects:{}}]},
  {type:'dialogue',with:'harlan_whitlock',lines:[
   ['door_a','Names, please?'],['clyde','Clyde Barrow and Bonnie Parker.',{any:'{crew}.',clyde:'{crew}.',bonnie:'{crew}.',kelly:'MACHINE GUN KELLY! ...And party.',as:'guest'}],['door_a','Oh, very good, sir. The third pair tonight.',{any:'Oh, very good. You\'re the third lot tonight.'}],
   ['harlan_whitlock','Marvellous! Look at the shoes, everyone, they have even got the cheap shoes. But my dear fellow, you are far too short for Barrow.',{any:'Marvellous! Look at the shoes, everyone, they have even got the cheap shoes. But my dear friend, you are nothing like the photographs.',clyde:'Marvellous! Look at the shoes, everyone, they have even got the cheap shoes. But my dear fellow, you are far too short for Barrow.',nelson:'Marvellous! Look at the shoes, everyone. But my dear boy, you are far too short for Nelson.',kelly:'Marvellous! Look at the shoes, everyone, they have even got the cheap shoes. But my dear fellow, Kelly is a much more frightening sort of man.',ma_barker:'Marvellous! Look at the shoes, everyone. But, dear lady, Ma Barker is seven feet tall. She eats policemen.',st_clair:'Marvellous! Look at the gloves, everyone. But, madam, the real one would never come in by the front.'}],
   ['clyde','People say that.',{any:true,nelson:'Say that again. Say "short" again.',kelly:'I... I\'ve been told I\'m VERY like him.',as:'guest'}],
   ['harlan_whitlock','Sit in for a hand. Do the voice.']],music:'town'},
  {type:'minigame',game:'poker',opts:{stake:5,opponent:'Harlan Whitlock'},optional:true,objective:'Play a hand while Bonnie finds the study',say:[['harlan_whitlock','I bought a slum by the pound this week. Six years of beans. They pay, you know. The poor always pay, it is their one vice.']]},
  jump('study'),
  tag('cellar'),
  {type:'sneak',at:S('dallas_mansion',-14,-12),radius:4,detectors:['yard_a','yard_b'],objective:'Reach the coal cellar door',music:'tension'},
  {type:'minigame',game:'lockpick',opts:{difficulty:2},objective:'Pick the cellar door'},
  {type:'wait',seconds:4,say:[['bonnie','There\'s more food in this cellar than on the whole of Eagle Ford Road.',{any:true,floyd:'There\'s more to eat in this cellar than on all of Eagle Ford Road. Look at it. There\'s peaches he\'s forgot about.'}],['clyde','Don\'t. ...All right, one ham.',{any:true,floyd:'Leave it. ...No. Hand me that ham.',ma_barker:'I\'ll have that ham. And that one. Don\'t look at me.'}]],onDone:{sympathy:0}},
  tag('study'),
  {type:'sneak',at:'dallas_mansion',radius:7,detectors:['door_a'],objective:'Slip into the study. The book is out on a stand, with a ribbon in it',checkpoint:true,music:'tension',say:[['bonnie','He\'s got it open like a guest book. They\'ve been taking turns reading it out.',{any:true,st_clair:'He has it open on a stand, like a guest book. They\'ve been reading it aloud. People\'s beans.'}],['clyde','To who?',{any:true,nelson:'Reading it to WHO?',if:{party:2}}],['bonnie','To the Napoleons.',{any:true,if:{party:2}}]]},
  {type:'collect',keys:['book'],objective:'Take Nell\'s credit book',spawn:[paper('book','Nell Ortega\'s credit book','dallas_mansion')],
   say:[['bonnie','There\'s a receipt pinned in the front. "Sold to H. Whitlock, one ledger of accounts, ninety dollars. Signed, N. Ortega."',{any:true,st_clair:'There\'s a receipt pinned in the front. "Sold to H. Whitlock, one ledger of accounts, ninety dollars. Signed, N. Ortega." Oh, Nell. You let it go for ninety.'}],['clyde','It wasn\'t stolen.',{any:true,if:{party:2}}],['bonnie','And your father is on page six. Fourteen dollars and twenty cents. "Do not ask him."',{any:'And Henry Barrow is on page six. Fourteen dollars and twenty cents. "Do not ask him."',clyde:'And Daddy\'s on page six. Fourteen dollars and twenty cents. "Do not ask him."',bonnie:'And Clyde\'s father is on page six. Fourteen dollars and twenty cents. "Do not ask him."',buck:'That\'s Daddy, on page six. Fourteen dollars and twenty cents. "Do not ask him." Well. We won\'t.'}]]},
  {type:'goto',at:S('dallas_mansion',44,30),radius:9,onFoot:true,objective:'Walk out like you were invited',failIf:[{kills:3}],say:[['harlan_whitlock','Leaving? But you have won the costume prize!']]},
  {type:'goto',at:'west_dallas_store',radius:10,objective:'Take the book back to Eagle Ford Grocery',checkpoint:true,music:'sorrow',
   spawn:[who('eli_greer','Pastor Eli Greer','preacher',S('west_dallas_store',3,15)),who('henry_barrow','Henry Barrow','man_town',S('west_dallas_store',6,16)),ped('folk','Neighbour','worker',S('west_dallas_store',12,16),{count:6,spread:4})]},
  talk('nell_ortega',[
   ['nell_ortega','You read it.'],
   ['nell_ortega','The wholesaler cut me off. No credit for the woman who gives credit. Ninety dollars bought six weeks of beans. For them. I thought he wanted the shelves, or the corner. I did not know a person could buy who owes.'],
   ['nell_ortega','They are all outside. They came to thank me for being robbed.']]),
  {type:'choice',prompt:'The stove is lit. The whole street is at the door.',options:[
   {id:'keep',text:'Burn it, receipt first, and say it was stolen',goto:'burn',effects:{sympathy:3,flags:f('people_nell_secret')}},
   {id:'tell',text:'Make her tell them',effects:{sympathy:2,flags:f('people_nell_exposed')}}]},
  talk('nell_ortega',[
   ['nell_ortega','Nobody robbed me. I sold you. Ninety dollars. It comes to eighty cents a family.'],
   ['henry_barrow','...I\'d have guessed less, for mine.'],
   ['eli_greer','Nell. What did you do with the ninety?'],['nell_ortega','You ate it.'],
   ['henry_barrow','Well. Then I reckon we\'re the ones that spent it.']]),
  tag('burn'),
  {type:'interact',at:'west_dallas_store',prompt:'Feed the book to the stove',hold:4,objective:'Burn six years of debts',say:[['bonnie','Page six first.',{any:true,floyd:'Start with page six.'}],['clyde','He\'ll still try to pay it.',{any:true,buck:'He\'ll pay it anyhow. You don\'t know him.',if:{party:2}}],['nell_ortega','He comes in every Friday with a quarter. I tell him he is square. He leaves it under the scale.']],onDone:{flags:f('people_debts_burned')}},
 ],
 rewards:{money:45,sympathy:9,fame:3,items:{silverware:1,groceries:1}},
 medals:[{id:'manners',text:'Kill no one',test:'noKills'},{id:'guest',text:'Never be spotted',test:'stealth'},{id:'evening',text:'Leave the party unmarked',test:'noDamage'}],
 news:{headline:'BEST COSTUME PRIZE GOES UNCLAIMED',body:'Guests at Mr. Harlan Whitlock\'s Hallowe\'en ball agree the finest turnout was a young couple dressed as the bandits Barrow and Parker, "right down to the manners". They left before the silver cup could be presented. Mr. Whitlock is also unable to find his spoons.'},
 epilogue:'Eagle Ford Grocery still gives credit. Nell keeps the new book in her head.'};

const burial={
 ...base('burial','A Good Day to Be Dead','families',{name:'Remy Thibodeaux',preset:'moonshiner',location:'bayou_camp',resident:'remy_thibodeaux'},
  'Prohibition ended today, and at four o\'clock Ennis Fontenot is being buried in Gibsland. Ennis is worried about it. He is hiding in Remy\'s fish shed.',{heatMax:1}),
 setup:{hour:12.5,weather:'cloudy'},
 stages:[
  {type:'dialogue',with:'ennis',checkpoint:true,music:'town',spawn:[who('remy_thibodeaux','Remy Thibodeaux','moonshiner',S('bayou_camp',4,14),{faction:'civilian'}),ped('ennis','Ennis Fontenot','worker',S('bayou_camp',6,15),{essential:true,behavior:'sit'})],lines:[
   ['remy_thibodeaux','You two know about being dead in the newspaper. Talk to this man.',{any:'You know about being dead in the newspaper. Talk to this man.'}],
   ['ennis','I went in the log pond at Piney Woods, Sunday, and I came up on the far bank. By the time I walked round, Mr. Tuttle had already wrote me off. I stood behind a stump and heard it.'],
   ['ennis','Then I thought. Alive I\'m a dollar and a quarter a day. Dead I\'m five hundred. The burial society has a policy on me. Celeste could buy the house.'],
   ['bonnie','Does Celeste know?',{any:true,blanche:'Does your wife know you\'re alive, Mr. Fontenot?'}],['ennis','I couldn\'t find a way to put it.'],
   ['remy_thibodeaux','The coffin is full of bricks. This morning the society sends a little man with a case and a scale. You see the trouble. Bricks, they rattle.']]},
  {type:'dialogue',with:'remy_thibodeaux',lines:[
   ['clyde','Mr. Weems means to weigh him. So what weighs what a man weighs, and smells four days dead?',{any:true}],
   ['remy_thibodeaux','...Catfish. A hundred and sixty pounds, on ice, at the Red River Docks. The truck goes to Shreveport at two. It doesn\'t have to.'],
   ['ennis','You want to bury a hundred and sixty pounds of catfish under my name.'],['remy_thibodeaux','With respect.']]},
  {type:'buy',item:'dress_cloth',objective:'Buy black dress cloth. Ennis insists on going to his own funeral'},
  {type:'steal',vehicle:'fish_truck',deliver:'gibsland_church',objective:'Take the catfish truck from the Red River Docks to Mount Zion Church',checkpoint:true,failIf:[{vehicleDestroyed:'fish_truck'}],
   spawn:[car('fish_truck','truck_flatbed',St('shreveport_docks',34,3),{heading:RH('shreveport_docks',34),color:0x35506a}),ped('fishman','Dock hand','worker',St('shreveport_docks',26,8),{count:2,spread:4,behavior:'work'})],
   say:[['clyde','Two years I\'ve been wanted for bank robbery.',{any:true,dillinger:'They\'ve got me down for bank robbery. I\'d hate for it to say "fish".',kelly:'I am a NATIONAL FIGURE. I am driving a catfish.'}],['bonnie','Don\'t take the corners so hard. He\'s sliding.',{any:true,if:{party:2}}]]},
  {type:'sneak',at:B('gibsland_church',0,4),radius:5,detectors:['gage','amos_kern'],objective:'Carry the catfish round to the back of the church unseen',checkpoint:true,music:'tension',
   spawn:[ped('gage','Mr. Alonzo Weems','banker',S('gibsland_church',10,16),{essential:true}),who('amos_kern','Sheriff Amos Kern','deputy',S('gibsland_church',-10,16),{faction:'police',behavior:'idle'})]},
  {type:'interact',at:B('gibsland_church',0,4),prompt:'Take out the bricks, put in the fish',hold:6,objective:'Make the change',say:[['bonnie','Should somebody say something?',{any:true,blanche:'Somebody ought to say something. He was one of God\'s creatures. He was a large one.'}],['clyde','They haven\'t had the service yet.',{any:true,nelson:'To the FISH?',if:{party:2}}],['bonnie','Fold his... never mind.',{any:true,if:{party:2}}]]},
  {type:'goto',at:S('bayou_camp',6,15),radius:9,objective:'Fetch Ennis. He has been sewing'},
  talk('ennis',[['ennis','How do I look?'],['remy_thibodeaux','Like my Aunt Clothilde. She died in 1911, but also like she did alive.'],['clyde','Keep the veil down and don\'t talk.',{any:true,ma_barker:'Keep that veil down, and don\'t talk. And don\'t stride.'}],['ennis','Clothilde talked all the time.']]),
  {type:'escort',key:'ennis',at:S('gibsland_church',4,14),objective:'Take "Aunt Clothilde" to the funeral',checkpoint:true,failIf:[{dead:'ennis'}],
   spawn:[who('odessa','Sister Odessa','woman_town','gibsland_church',{resident:'sister_odessa'}),ped('celeste','Celeste Fontenot','woman_town',S('gibsland_church',6,16),{essential:true}),ped('tuttle','Mr. Tuttle','man_town',S('gibsland_church',8,16),{essential:true}),ped('mourners','Mourner','farmer',S('gibsland_church',14,20),{count:6,spread:4})]},
  talk('gage',[
   ['gage','One hundred and fifty-eight pounds. The policy says one hundred and sixty. I shall just raise the lid an inch, as a formal...'],
   ['gage','Oh. Oh, dear Lord.'],
   ['odessa','Four days, sir. In that weather.'],['gage','Close it. I am satisfied. I am entirely satisfied.']],{music:'town'}),
  {type:'wait',seconds:8,objective:'Sit with Aunt Clothilde through the service',say:[
   ['odessa','Does anybody have a word for our brother Ennis?'],
   ['tuttle','He was slow. He was steady, but he was slow. He still owes the mill for a pair of boots. That said, Mrs. Fontenot, a woman alone, and a man with a foreman\'s wage...'],
   ['ennis','(under the veil) He\'s asking her. He\'s asking her over my own catfish.'],
   ['bonnie','Aunt Clothilde. Sit.',{any:true,ma_barker:'Aunt Clothilde. Sit down. Knees together.'}]]},
  {type:'choice',prompt:'Tuttle has gone down on one knee. Aunt Clothilde is breathing very hard.',options:[
   {id:'boat',text:'Hold on to the veil and get Ennis to Remy\'s boat',goto:'boat',effects:{sympathy:1,flags:f('people_ennis_gone')}},
   {id:'rise',text:'Let go of his sleeve',effects:{sympathy:3,flags:f('people_ennis_risen')}}]},
  {type:'cutscene',title:'The fourth day',shots:[
   {cam:{at:'gibsland_church',from:[6,2.6,9],look:{spawn:'ennis'},fov:40,move:[-1.5,0,-1]},dur:8,lines:[['ennis','I wasn\'t slow! I was careful! And those boots had a hole in them when I got them!'],['tuttle','Madam, I do not think we have... Fontenot?']]},
   {cam:{at:{spawn:'odessa'},from:[1.5,1.7,2.2],look:{spawn:'odessa'},fov:28},dur:8,lines:[['odessa','Thirty years. Thirty years I have prayed for just one of these.'],['amos_kern','Is there still cake?']]}]},
  talk('gage',[
   ['gage','Then what in Heaven\'s name is in the... no. Do not tell me. This is fraud!'],
   ['bonnie','On whose part? The mill signed the paper. The mill took his half day, and charged for the box. He\'s the only one here who never said he was dead.',{any:true,st_clair:'On whose part, Mr. Weems? The mill signed the certificate. The mill docked his half day, and charged for the box. He is the only party here who never claimed he was dead.'}],
   ['bonnie','I know a lady at the Dispatch who would eat that with a spoon, Mr. Weems.',{any:true,st_clair:'I write to newspapers, Mr. Weems. I have very good penmanship. They print me.'}],
   ['gage','...The society could see its way to a settlement. For distress. Two hundred.']],{checkpoint:true}),
  talk('celeste',[['celeste','You fool.'],['ennis','How long did you know?'],['celeste','They brought me your good suit back dry, Ennis. A drowned man, in a dry suit. And four sandwiches gone from the safe.'],['celeste','I wanted to see how long you\'d leave me standing there. It was nearly too long. He has a foreman\'s wage.']]),
  jump('end'),
  tag('boat'),
  {type:'lose',key:'gage_car',distance:170,objective:'Mr. Weems has noticed Aunt Clothilde\'s boots. Lose him',music:'chase',checkpoint:true,failIf:[{dead:'ennis'}],
   spawn:[ped('gage_driver','Mr. Weems\'s driver','man_town',St('gibsland_church',-32,3),{essential:true,behavior:'drive'}),car('gage_car','plymouth',St('gibsland_church',-34),{heading:RH('gibsland_church',-34),driver:'gage_driver',color:0x24324a})],
   say:[['ennis','What if she says yes to him?'],['bonnie','Then you\'ll be the first man ever to find out.',{any:true,nelson:'Then you\'ll be the first dead guy who ever found out.'}]]},
  {type:'deliver',ped:'ennis',at:S('bayou_camp',14,12),objective:'Take Ennis to Remy\'s boat at the Trapper Camp'},
  {type:'dialogue',with:'celeste_boat',spawn:[ped('celeste_boat','Celeste Fontenot','woman_town',S('bayou_camp',12,16),{essential:true})],lines:[
   ['ennis','Celeste! I can explain it, I...'],
   ['celeste_boat','They brought me your good suit back dry, Ennis. A drowned man, in a dry suit. And four sandwiches gone from the safe.'],
   ['celeste_boat','Two tickets, one bag, and I told Tuttle I\'d think about it. Let him think I\'m thinking.'],
   ['celeste_boat','Five hundred dollars. You were never worth so much, cher. Get in the boat before you catch your death.']]},
  tag('end'),
  {type:'wait',seconds:4,say:[['clyde','When it\'s my turn, I don\'t want anybody weighing me.',{any:true,dillinger:'When I go, I hope they weigh me right. And count the fingers.',kelly:'When it\'s my turn, I hope it\'s a BIG scale.'}],['bonnie','Hush. Drive.',{any:true,ma_barker:'Hush. Drive.',if:{party:2}}]]},
 ],
 rewards:{money:50,sympathy:6,fame:1,items:{whiskey:2,pie:2}},
 medals:[{id:'kindly',text:'Deliver the catfish with 70% vehicle health',test:'vehicleHealth>70'},{id:'pall',text:'Never be spotted behind the church',test:'stealth'},{id:'peace',text:'Nobody actually dies',test:'noKills'}],
 news:{headline:'REPEAL! AND A LIVELY FUNERAL',body:'Bienville Parish toasted the end of Prohibition on Tuesday and also held the burial of Ennis Fontenot, late of Piney Woods Lumber. Accounts of the service differ widely, as the witnesses had been celebrating. All agree that the cats of Gibsland have not left the churchyard since.'},
 epilogue:'There is a stone at Mount Zion for Ennis Fontenot. The catfish under it weighed a hundred and fifty-eight pounds.'};

const hooverville={
 ...base('hooverville','Thirty Minutes to Daylight','breadlines',{name:'Sgt. Walt Dunning',preset:'deputy',location:'west_dallas_scrap',resident:'walt_dunning'},
  'An honest policeman asks two outlaws for help. At dawn his captain burns the Riverbank Hooverville, whether it is empty or not.',{heatMax:3}),
 setup:{hour:4.6,weather:'fog',weapons:{revolver:24}},
 stages:[
  jump('book','people_dunning_book'),
  talk('walt_dunning',[
   ['walt_dunning','I am out of uniform and I am not here. Captain Teller clears the Hooverville at first light. Mr. Whitlock wants the bank for his cement barges.'],
   ['walt_dunning','Kerosene. No warning. There are sixty people in there, and one of the men holding a torch is supposed to be me.'],
   ['clyde','And you came to us.',{any:true,nelson:'So you came to ME?',kelly:'And you came to... well. One is flattered.'}],['walt_dunning','I went to the mayor first. He was asleep. You keep better hours.']],
   {spawn:[who('walt_dunning','Sgt. Walt Dunning','deputy','west_dallas_scrap',{faction:'civilian'}),who('tully_banks','Tully Banks','worker',S('west_dallas_scrap',3,14))],checkpoint:true}),
  jump('plan'),
  tag('book'),
  talk('walt_dunning',[
   ['walt_dunning','That tally book you gave me. I turned it in. It is in a drawer, and I am on nights, directing traffic at a bridge with no traffic.'],
   ['walt_dunning','So Teller does not mind what I hear now. At first light he burns the Hooverville. Kerosene, no warning, sixty people. Whitlock wants the bank for barges.'],
   ['bonnie','We cost you your job, Sergeant.',{any:'That cost you your job, Sergeant.',blanche:'We cost you your place, Sergeant. I\'m sorry.'}],['walt_dunning','You cost me my captain. I will let you know about the job.',{any:'It cost me my captain. I will let you know about the job.'}]],
   {spawn:[who('walt_dunning','Sgt. Walt Dunning','deputy','west_dallas_scrap',{faction:'civilian'}),who('tully_banks','Tully Banks','worker',S('west_dallas_scrap',3,14))],checkpoint:true}),
  tag('plan'),
  {type:'choice',prompt:'Thirty minutes. How do sixty people disappear?',options:[
   {id:'bus',text:'Tully has a city bus he has not finished stripping',effects:{flags:f('people_hoover_bus')}},
   {id:'drain',text:'The storm drain. It runs from the river clear to Downtown',goto:'drain',effects:{flags:f('people_hoover_drain')}}]},
  jump('bus_again','people_drove_bus'),
  talk('tully_banks',[['tully_banks','That bus? That\'s a hundred and ten dollars of brass, asleep. ...Kids in there? Ah, take it. Second gear is a rumour. If anybody asks, you beat me up.']]),
  jump('bus'),
  tag('bus_again'),
  talk('tully_banks',[['tully_banks','The mothers\' bus? You took it to Eastham and brought it back washed. Nobody ever brought me anything back washed. Go. Second gear is still a rumour.',{any:'The mothers\' bus? It went to Eastham and it came back washed. Nobody ever brought me anything back washed. Go. Second gear is still a rumour.'}]]),
  tag('bus'),
  {type:'steal',vehicle:'bus',deliver:S('hoover_camp',34,22),objective:'Drive the bus to the Hooverville before the police wagons',timeLimit:300,failMessage:'The torches got there first.',checkpoint:true,failIf:[{vehicleDestroyed:'bus'}],spawn:[car('bus','bus',St('west_dallas_scrap',28,3),{heading:RH('west_dallas_scrap',28)})]},
  jump('camp'),
  tag('drain'),
  {type:'goto',at:S('hoover_camp',34,-20),radius:7,onFoot:true,objective:'Get to the storm drain outfall',timeLimit:300,checkpoint:true},
  {type:'interact',at:S('hoover_camp',34,-20),prompt:'Force the storm grate',hold:5,objective:'Open the drain'},
  tag('camp'),
  {type:'goto',at:S('hoover_camp',10,4),radius:8,onFoot:true,objective:'Wake the camp',checkpoint:true,music:'tension',
   spawn:[ped('slats','Deacon Slats','hobo',S('hoover_camp',6,4),{essential:true}),ped('pell','Mrs. Sayre','woman_town',S('hoover_camp',-16,10),{essential:true,behavior:'sit'}),ped('campers','Camper','drifter',S('hoover_camp',12,10),{count:8,spread:8,behavior:'idle'})]},
  jump('bugle','people_luther_home'),
  talk('slats',[['slats','The outlaws are up early. ...Kerosene? Then you\'ll want noise.'],['slats','EVERYBODY OUT! The Lord is coming and he\'s brought the police!']]),
  jump('amos'),
  tag('bugle'),
  talk('luther',[['luther','Moses heard it from a man in his chair. I\'ve been here since three. I know how this goes: I was in the last camp they burned.'],['luther','That time nobody blew the call. Cover your ears.']],
   {spawn:[ped('luther','Luther Bell','man_town',S('hoover_camp',14,2),{essential:true})]}),
  tag('amos'),
  jump('jakob','people_feller_sign'),
  jump('pell'),
  tag('jakob'),
  talk('jakob',[['jakob','Is it true you\'re the ones who drive? I need to get to the state line. Somebody read me a gatepost off a freight. I went and looked. There was only the post, and a hole.',{any:true}],['bonnie','What did it say?',{any:true,floyd:'What\'d it say, son?'}],['jakob','"Door open." That\'s his writing. He doesn\'t say things like that.'],['bonnie','He asked me how to spell it. When we\'re done here, go home, Jakob. Ask for E-14.',{any:'He\'d have asked somebody how to spell it. When we\'re done here, go home, Jakob. Ask for E-14.',ma_barker:'Then he\'s learned to. Go home, Jakob. When we\'re finished here, you go straight home. Ask for E-14.'}]],
   {spawn:[ped('jakob','Jakob Feller','drifter',S('hoover_camp',16,8),{essential:true})],onDone:{flags:f('people_jakob_home')}}),
  tag('pell'),
  jump('amos_here','people_amos_spared'),
  {type:'rescue',key:'pell',at:S('hoover_camp',32,12),objective:'Mrs. Sayre will not leave her stove. Bring her out',timeLimit:150,failMessage:'The fire reached Mrs. Sayre first.',say:[['pell','I was put out of a farm, a flat and a tent. I am not being put out of a piano crate.'],['bonnie','Then don\'t be put out. Come and be rude to somebody.',{any:true,ma_barker:'Then don\'t be put out, dear. Pick up your hat, and come and help me shout at somebody.'}]]},
  jump('line'),
  tag('amos_here'),
  {type:'rescue',key:'pell',at:S('hoover_camp',32,12),objective:'Mrs. Sayre will not leave her stove. Help Amos bring her out',timeLimit:180,failMessage:'The fire reached Mrs. Sayre first.',spawn:[ped('amos','Lester Dill','worker',S('hoover_camp',20,8),{essential:true})],
   say:[['amos','You didn\'t say my name once, when you could have. I\'ve got her stove. You get her.'],['pell','That stove is hot, young man.'],['amos','Yes, ma\'am. I noticed.']]},
  tag('line'),
  {type:'defend',at:S('hoover_camp',8,4),seconds:80,objective:'Hold off Teller\'s men until everyone is clear',checkpoint:true,music:'shootout',
   waves:[{delay:2,spawn:[thug('torch_a',S('hoover_camp',46,-6),'bat',{name:'Hired torch',count:4,spread:5})]},{delay:34,spawn:[thug('torch_b',S('hoover_camp',-42,14),'bat',{name:'Hired torch',count:4,spread:5})]}],
   say:[['bonnie','No badges on them. He hired it out.',{any:true,st_clair:'No badges. He\'s hired it out. I expect he\'ll keep the receipt.'}],['clyde','Then nobody is shooting policemen this morning. Keep it that way.',{any:true,floyd:'They ain\'t law, then. They\'re just hungry fellas with a match. Go easy.'}]]},
  {type:'photograph',key:'roy_teller',objective:'Captain Teller has come to do it himself. Photograph him with the torch',spawn:[who('roy_teller','Capt. Roy Teller','deputy',S('hoover_camp',30,-4),{faction:'police',behavior:'idle'}),who('walt_dunning','Sgt. Walt Dunning','deputy',S('hoover_camp',27,-6),{faction:'police'})]},
  talk('roy_teller',[
   ['roy_teller','Barrow and Parker. In a dump, at dawn, with a camera. I couldn\'t have paid for better. Sergeant, light it.',{any:'Well, look who it is. In a dump, at dawn, with a camera. I couldn\'t have paid for better. Sergeant, light it.'}],
   ['walt_dunning','There is a signed order?'],
   ['roy_teller','There\'s me.']],{music:'tension'}),
  {type:'choice',prompt:'Dunning is holding a lit torch. Everyone is looking at him.',options:[
   {id:'dunning',text:'"It\'s your torch, Sergeant."',effects:{sympathy:4,flags:f('people_dunning_refused','people_hoover_stands')}},
   {id:'picture',text:'"Smile, Captain. That\'s your cousin\'s kerosene and my picture."',goto:'picture',effects:{sympathy:3,flags:f('people_hoover_stands','people_teller_photo')}},
   {id:'burn',text:'Everyone is out. Let him burn an empty camp and get them clear',goto:'moved',effects:{sympathy:1,flags:f('people_hoover_moved')}}]},
  talk('walt_dunning',[
   ['walt_dunning','Twenty-six years. I have a watch coming.'],
   ['walt_dunning','No, sir.'],
   ['pell','He has put it in my wash bucket. That is clean water, you big idiot. ...God bless you.'],
   ['roy_teller','You\'re finished, Dunning. All of you. Somebody arrest somebody!']]),
  jump('run'),
  tag('picture'),
  talk('roy_teller',[['roy_teller','Nobody prints a picture from you.'],['bonnie','They printed the one with the cigar.',{any:'They\'ve printed worse of you.',bonnie:'They printed the one with the cigar.',dillinger:'They print everything I do, Captain. I sneezed in March, and it made page two.',st_clair:'They print me regularly, Captain. It\'s the grammar.'}],['roy_teller','...The camp is a health matter. It can wait for the health department.'],['roy_teller','But you two aren\'t a health matter.',{any:'But you lot aren\'t a health matter.'}]]),
  jump('run'),
  tag('moved'),
  {type:'cutscene',shots:[{cam:{at:S('hoover_camp',30,24),from:[6,3,8],look:'hoover_camp',fov:46,move:[0,2,0]},dur:9,lines:[['pell','That was my window. I found that window myself.'],['slats','Sixty out, ma\'am. I counted. Never saw it come out even before.']]}],onDone:{heat:1}},
  tag('run'),
  {type:'escape',heatBelow:1,heat:2.5,objective:'Lead the police away from the river',music:'chase'},
  {type:'goto',at:'west_dallas_church',radius:12,objective:'Find the camp people at Eagle Ford Chapel',music:'sorrow',spawn:[who('eli_greer','Pastor Eli Greer','preacher','west_dallas_church'),ped('pell2','Mrs. Sayre','woman_town',S('west_dallas_church',12,14),{essential:true,behavior:'sit'})]},
  talk('eli_greer',[
   ['eli_greer','Sixty for breakfast. Nell has opened the back of the shop. Your mother is frying something, Clyde. She said not to tell you she cried.',{any:'Sixty for breakfast. Nell has opened the back of the shop. Cumie Barrow is frying something. She said not to tell anybody she cried.',clyde:'Sixty for breakfast. Nell has opened the back of the shop. Your mother is frying something, Clyde. She said not to tell you she cried.',buck:'Sixty for breakfast. Nell has opened the back of the shop. Your mother is frying something, Buck. She said not to tell you she cried.'}],
   ['pell2','I have been put out of better places than this. Is that coffee?'],
   ['clyde','We can\'t stay.',{any:true,blanche:'We can\'t stay, Pastor. I wish we could. I\'d help with the plates.'}],['eli_greer','No. But I will tell them who was here, when I am old, and nobody can hang anyone for it.']]),
 ],
 rewards:{money:0,sympathy:12,fame:5,items:{coffee:3,sandwich:3,red_beans:1}},
 medals:[{id:'badge',text:'Kill no one',test:'noKills'},{id:'dawn',text:'Finish inside fifteen minutes',test:'time<900'},{id:'steady',text:'Take no damage',test:'noDamage'}],
 news:{headline:'WHO ORDERED THE RIVER CAMP CLEARED?',body:'By Opal Reeves. Sixty residents of the Riverbank Hooverville were out of bed and across the river before hired men with kerosene arrived on Thursday. No one at City Hall signed an order. Several children insist they were woken by angels, one of whom drove a Ford.'},
 epilogue:'Cement barges did not land on that bank in 1934.'};

const cellar={
 ...base('cellar','Six in a Cellar','foreclosures',{name:'June Hadley',preset:'woman_town',location:'relief_camp',resident:'june_hadley'},
  'A baby is coming on a farm the maps call abandoned, and the sky to the north has gone black. The relief nurse needs a driver who does not mind not seeing.',{heatMax:2}),
 setup:{hour:13,weather:'cloudy'},
 stages:[
  talk('june_hadley',[
   ['june_hadley','You drive fast? Don\'t be modest, I\'ve read the papers and I don\'t care.'],
   ['june_hadley','Mary Tandy, the old dust farm. Bank says it\'s vacant. She\'s thirty hours along in a vacant house. The relief car is full of sand to the axles.'],
   ['june_hadley','Now look north.'],['clyde','That\'s a thunderhead.',{any:true,blanche:'That\'s a thunderhead. Isn\'t it?'}],['june_hadley','A thunderhead has a bottom to it. I need clean sheets and a lantern from the Yoders, and I need to be underground in a quarter of an hour.']],
   {spawn:[who('june_hadley','June Hadley','woman_town','relief_camp')],checkpoint:true}),
  {type:'goto',at:'boise_store',radius:10,objective:'Fetch June\'s things from the Yoders\' mercantile',timeLimit:300,failMessage:'The storm shut the road before you got to town.',spawn:[who('hattie_yoder','Hattie Yoder','woman_town','boise_store'),{key:'bag',type:'pickup',item:'doctor_bag',label:'Boiled sheets, lantern and scissors',at:S('boise_store',3,14)}]},
  {type:'collect',keys:['bag'],objective:'Take the bundle',say:[['hattie_yoder','Sheets, boiled twice. Hang one wet over the hatch. When you can\'t see your hand, follow the fence wire, and don\'t touch it. It sparks.']]},
  {type:'escort',key:'june_hadley',at:'dust_farm',objective:'Drive June to the dust farm before the black blizzard hits',timeLimit:420,failMessage:'The storm caught June on the road.',weather:'duststorm',music:'tension',checkpoint:true,failIf:[{dead:'june_hadley'}],
   say:[['june_hadley','Lamps on. No, lower, you\'re only lighting up dirt.'],['bonnie','It\'s one in the afternoon.',{any:true,nelson:'It\'s one in the AFTERNOON!'}],['june_hadley','Not any more.']]},
  {type:'rescue',key:'silas_crane',at:Under('dust_farm',2,2),objective:'Somebody is calling, out by the road. Bring them in',timeLimit:200,failMessage:'The calling stopped.',
   spawn:[who('silas_crane','Mr. Silas Crane','banker',S('dust_farm',62,28),{behavior:'cower'}),ped('dale','Clint Tandy','man_town',S('dust_farm',60,30),{essential:true,behavior:'follow'}),car('crane_car','packard',St('dust_farm',40),{heading:RH('dust_farm',40),color:0x15151c})],
   say:[['silas_crane','Here! For pity\'s sake! I can pay!'],['clyde','I know that voice. That\'s the only man in Oklahoma who would say that.',{any:true,st_clair:'I know that voice. There is only one man in Oklahoma who would open with that.'}]]},
  {type:'interact',at:Under('dust_farm',0,0),prompt:'Hang the wet sheet over the hatch',hold:4,objective:'Seal the cellar',checkpoint:true,spawn:[ped('mary','Mary Tandy','woman_town',Under('dust_farm',-1,-2),{essential:true,behavior:'sit'})]},
  jump('ruined','dust_crane_done'),
  jump('knows','law_penny_done'),
  talk('silas_crane',[['silas_crane','I am obliged to you, whoever you... Oh.'],['bonnie','Sit down, Mr. Crane. There are six of us and one lantern. Nobody is robbing anybody.',{any:'Sit down, Mr. Crane. There are six of us at least, and one lantern. Nobody is robbing anybody.',ma_barker:'Sit down, Mr. Crane, and wipe your feet. There\'s a baby coming. Nobody\'s robbing anybody.'}],['silas_crane','I have a paper to serve on this property.'],['june_hadley','Serve it to the baby.']]),
  jump('storm'),
  tag('knows'),
  talk('silas_crane',[['silas_crane','You. The eleven-cent farm.'],['clyde','It was a good farm.',{any:true,floyd:'It was a good farm.'}],['silas_crane','I came to serve a paper on this place. I see it is occupied. By everybody I have ever disliked.'],['june_hadley','Then you can hold the lantern. Higher.']]),
  jump('storm'),
  tag('ruined'),
  talk('silas_crane',[['bonnie','Mr. Crane. I thought you were finished in this county.',{any:true,st_clair:'Mr. Crane. I had understood that you were finished in this county.'}],['silas_crane','The bank is finished. I bought one paper out of the wreck with my own money, and I came to serve it. After that they may do what they like with me.'],['june_hadley','After that you may hold the lantern. Higher.']]),
  tag('storm'),
  {type:'survive',seconds:60,objective:'Sit out the storm. Keep the lantern lit',music:'sorrow',
   say:[['june_hadley','Breathe through the cloth. Mary, not you. You breathe however you like.'],['mary','Clint said he\'d be home. He has work now. In town. He wouldn\'t say what.'],['silas_crane','My driver is a Clint. Useless fellow. White as paper the whole way out.']]},
  talk('dale',[
   ['dale','It\'s me, Mary.'],
   ['mary','You drove him? Here?'],
   ['dale','He gives me the address in the car. Three dollars a day. When he said this road, I thought, if I say it out loud I have no job, and if I don\'t, I have no house. So I just drove slow.'],
   ['silas_crane','...You might have mentioned it, Tandy.'],['dale','You\'d have sent another driver, sir.']],{checkpoint:true}),
  {type:'interact',at:Under('dust_farm',-1,-1),prompt:'Hold the lantern steady',hold:7,objective:'June needs light, and nobody to talk',say:[['june_hadley','Now, Mary. Now. That\'s it. There.'],['mary','Is she... why is she not...'],['june_hadley','Give her a second. She\'s just got here and look at the place.']]},
  {type:'wait',seconds:5,say:[['bonnie','There. Listen to that.',{any:true,blanche:'There. Oh, listen. Oh, thank God.',ma_barker:'There. Listen to that. That\'s a good temper. She\'ll do.'}],['silas_crane','That is a very loud child.'],['june_hadley','That\'s the best sound there is, Mr. Crane, and it doesn\'t cost anything.']],music:'romance'},
  {type:'choice',prompt:'Crane\'s foreclosure paper is still in his coat. So is his fountain pen.',options:[
   {id:'june',text:'Let June ask him',effects:{sympathy:4,flags:f('people_tandy_safe')}},
   {id:'gun',text:'Put the revolver on the table beside the pen',goto:'gun',effects:{sympathy:1,flags:f('people_tandy_safe','people_crane_signed_at_gunpoint')}},
   {id:'purse',text:'Take his wallet for the baby and let him keep the paper',goto:'purse',effects:{money:60,sympathy:0,flags:f('people_crane_robbed')}}]},
  talk('silas_crane',[
   ['june_hadley','Two years, Mr. Crane. No interest. You\'ll be a very old man who once did a thing.'],
   ['silas_crane','One year. At two per cent.'],['june_hadley','You held the lantern.'],
   ['silas_crane','...It was heavy. Two years. Do not tell anyone in Boise City. I should have a line at the door.']]),
  jump('dig'),
  tag('gun'),
  talk('silas_crane',[['silas_crane','A signature under duress is void.'],['clyde','Then you explain to a judge how you came to be under it. In a cellar. With her.',{any:true,st_clair:'By all means tell a judge how you came to be under it, Mr. Crane. In a cellar. With her.'}],['silas_crane','...Tandy, you are dismissed.'],['mary','He was going to ask for Saturday off anyway.']]),
  jump('dig'),
  tag('purse'),
  talk('mary',[['mary','That\'s his money.'],['bonnie','It\'s hers now.',{any:true,nelson:'Yeah? Now it\'s hers.'}],['silas_crane','And on the first of the month the house is mine. I can wait, madam. It is what I do.',{any:'And on the first of the month the house is mine. I can wait. It is what I do.'}],['june_hadley','You could have asked him for something he\'d have missed.']]),
  tag('dig'),
  {type:'interact',at:Under('dust_farm',0,0),prompt:'Dig out the hatch',hold:6,weather:'clear',objective:'The wind has dropped. Dig your way out',music:'explore'},
  {type:'photograph',key:'mary',objective:'Take the first picture of the youngest person in Oklahoma',say:[['mary','What day is it? I should know what day it is.'],['june_hadley','Sunday.'],['mary','Then she\'s June. For the nurse. Not Sunday. I had an aunt Sunday.']]},
  {type:'deliver',ped:'june_hadley',at:'relief_camp',objective:'Drive June back to the relief camp',say:[['june_hadley','You have good hands for a man in your line.',{any:'You have good hands for somebody in your line.'}],['clyde','Which line is that?',{any:true,nelson:'What line\'s that?'}],['june_hadley','Farming.']]},
 ],
 rewards:{money:10,sympathy:9,fame:1,items:{doctor_bag:1,canned_beans:3}},
 medals:[{id:'one_more',text:'One more person at the end than at the start',test:'noKills'},{id:'ahead',text:'Finish inside fourteen minutes',test:'time<840'}],
 news:{headline:'BORN IN A BLACK BLIZZARD',body:'June Tandy, seven pounds, arrived in a storm cellar outside Boise City on Sunday while day was night above her. Nurse Hadley reports mother well. Mr. Silas Crane, the banker, was present, and is said to have been of some use, though he asks us not to print it.'},
 epilogue:'A wire runs from the Tandy porch to the cellar hatch. The hatch is never locked.'};

const widow={
 ...base('widow','Mother\'s Day','families',{name:'Emma Parker',preset:'woman_town',location:'parker_house',resident:'emma_parker'},
  'Bonnie\'s mother has cut something out of the paper. There is a widow in Grapevine, and it is Mother\'s Day.',{missions:['st_12_red_lamp'],heatMax:1}),
 setup:{hour:10,weather:'clear'},
 stages:[
  talk('emma_parker',[
   ['emma_parker','You\'re thin. Sit down. No, the other chair, away from the window. I hate that I know which chair.'],
   ['emma_parker','I kept this from January. Deputy Martin Oakes, fifty-one. A back porch. It\'s four streets from this chair.'],
   ['bonnie','Mama...'],
   ['emma_parker','I don\'t ask who. I\'ve never asked who. But every knock on that door, I think it\'s a man coming to tell me. And then one day he went to her door instead.'],
   ['emma_parker','She works the telephone exchange at Grapevine. It\'s Mother\'s Day, Bonnie. I thought somebody should go, and I\'m not brave enough.',{any:'She works the telephone exchange at Grapevine. It\'s Mother\'s Day, {other}. I thought somebody should go, and I\'m not brave enough.'}]],
   {spawn:[who('emma_parker','Emma Parker','woman_town','parker_house')],checkpoint:true,music:'sorrow'}),
  {type:'switch',to:'bonnie',objective:'This one is Bonnie\'s'},
  {type:'buy',item:'flowers',objective:'Buy flowers'},
  {type:'goto',at:S('grapevine_store',26,18),radius:9,onFoot:true,objective:'Find Lottie Oakes\'s porch in Grapevine',checkpoint:true,
   spawn:[ped('lottie','Lottie Oakes','woman_town',S('grapevine_store',28,20),{essential:true}),prop('woodpile','crate',S('grapevine_store',34,24)),prop('pump','barrel',S('grapevine_store',32,30))],
   say:[['clyde','I\'ll be with the car. Bonnie. You don\'t have to say anything.',{any:'Somebody will be with the car. You don\'t have to say anything.',clyde:'I\'ll be with the car. {other}. You don\'t have to say anything.',blanche:'I\'ll be with the car, honey. You don\'t have to say anything at all.',if:{party:2}}],['bonnie','I know what I don\'t have to do.',{if:{party:2}}]]},
  talk('lottie',[
   ['lottie','If it is the Methodists, I have had the casserole.'],
   ['bonnie','No, ma\'am. I am... from a church in Dallas. We bring flowers. Today.'],
   ['lottie','Do you? Well. Sign the book, then, it is on the rail. Everyone signs the book.'],
   ['lottie','I am on the board till noon. Every call in this town goes through my front room. If you want to be useful, there is wood wants splitting, and the pump has gone dry. He was going to see to it in the spring.']]),
  {type:'interact',key:'woodpile',prompt:'Split the wood',hold:6,objective:'Split the wood',say:[['lottie','You are holding that like a poet.'],['bonnie','Yes, ma\'am. It\'s been mentioned.']]},
  {type:'interact',key:'pump',prompt:'Prime the pump',hold:5,objective:'Mend the pump',say:[['lottie','Number, please. ...Thank you. ...Sorry, that was the sheriff. It is nearly always the sheriff.']]},
  talk('lottie',[
   ['lottie','Martin hummed. Not a tune. One note, like an icebox. Twenty-six years. I used to put a pillow over my head.'],
   ['lottie','I bought a second-hand icebox in February. I sit in the kitchen with it.'],
   ['lottie','My grandson was here for breakfast. He asked me if the people who did it have a mother. I said I expected so. He said, "Then she will be sad too." He is six. I did not have anything to say to that. Do you?']],{checkpoint:true}),
  {type:'choice',prompt:'The switchboard is lit. She is not looking at it. She is looking at you.',options:[
   {id:'tell',text:'"My name is Bonnie Parker."',effects:{flags:f('people_widow_told')}},
   {id:'listen',text:'"Tell me something else about him."',goto:'listen',effects:{flags:f('people_widow_listened')}},
   {id:'money',text:'Leave two hundred dollars under the flowers and go',goto:'money',effects:{money:-200,flags:f('people_widow_money')}}]},
  talk('lottie',[
   ['lottie','I know it is. You signed my book "B. Thornton". I connect every call the law makes about you. I know your married name and your shoe size.'],
   ['bonnie','Why did you let me split the wood?'],
   ['lottie','It wanted splitting.'],
   ['lottie','Was it you?'],['bonnie','I was in the car.'],['lottie','That is not what I asked.'],['bonnie','I know. I was in the car. That\'s the whole of it, and it\'s not smaller than the other thing.'],
   ['lottie','...No. It is not.']]),
  jump('letter','st_unsent_letter'),jump('letter_end'),tag('letter'),
  talk('lottie',[
   ['bonnie','He wrote to you. In January, the same night. He never posted it.'],
   ['lottie','Is it any good?'],
   ['bonnie','No, ma\'am. It says sorry on every line.'],
   ['lottie','Then he was right to save the stamp.']]),
  tag('letter_end'),
  talk('lottie',[
   ['lottie','I am going to plug in the sheriff now. It takes him nine minutes to find his boots. I am not giving you that. It is just how long it takes him.']]),
  {type:'escape',heatBelow:1,heat:2,objective:'Go. Nine minutes',music:'chase',checkpoint:true,say:[['clyde','What did she say?',{any:true,if:{party:2}}],['bonnie','Drive.'],['clyde','Bonnie, what did she...',{any:'{other}, what did she...',clyde:'{other}, what did she...',if:{party:2}}],['bonnie','She said the wood wanted splitting.',{if:{party:2}}]]},
  {type:'goto',at:'parker_house',radius:9,objective:'Go back to Emma\'s',music:'sorrow'},
  talk('emma_parker',[['emma_parker','You told her.'],['bonnie','She knew already. They all know already, Mama. I think I\'m the last one.'],['emma_parker','Come here. Never mind the window.']]),
  jump('end'),
  tag('listen'),
  talk('lottie',[
   ['lottie','He could not whistle. He was ashamed of it. He used to pretend he had just finished.'],
   ['lottie','He bought me a hat I hated and I told him so, and he wore it to feed the chickens. For a year.'],
   ['bonnie','I\'d have liked him.'],
   ['lottie','I believe you would. He liked everybody. It was a fault, in his line.'],
   ['lottie','You had better go now, Mrs. Thornton. I read that book when you were at the pump. It is noon, and at noon I go back to being the exchange.']]),
  {type:'photograph',at:S('grapevine_store',28,20),optional:true,objective:'She asks for one picture, of the porch with the wood stacked'},
  {type:'goto',at:'parker_house',radius:9,objective:'Go back to Emma\'s'},
  talk('emma_parker',[['emma_parker','Did you tell her?'],['bonnie','I let her tell me.'],['emma_parker','Was it any use?'],['bonnie','He couldn\'t whistle, Mama. That wasn\'t in the paper.']]),
  jump('end'),
  tag('money'),
  {type:'goto',at:S('grapevine_store',52,34),radius:9,onFoot:true,objective:'Walk back to the car. Do not run',
   say:[['lottie','You! Church lady! You left something!']]},
  talk('lottie',[
   ['lottie','Two hundred dollars. The county gave me less.'],
   ['lottie','Whose is it? What bank? Did somebody\'s husband stand in front of it?'],
   ['lottie','Here. I have put a match to mine. You go home and burn yours.']]),
  {type:'goto',at:'parker_house',radius:9,objective:'Go back to Emma\'s',say:[['clyde','She burned it?',{any:true,if:{party:2}}],['bonnie','One bill at a time. She made sure I watched.',{if:{party:2}}]]},
  talk('emma_parker',[['emma_parker','Money. Oh, honey.'],['bonnie','It\'s all I had on me, Mama.'],['emma_parker','I know. That\'s what frightens me.']]),
  tag('end'),
  {type:'wait',seconds:4,say:[['emma_parker','When they come to that door, I want you brought home here. You tell him. Not the undertaker\'s. Here, in the front room.'],['bonnie','Mama, don\'t get upset. Why are you getting upset?']]},
 ],
 rewards:{money:0,sympathy:5,fame:0,items:{pie:1}},
 medals:[{id:'nobody',text:'No one else',test:'noKills'}],
 epilogue:'A year and nine days later, a telephone operator in Grapevine connected the call from Louisiana. She did it correctly. Then she asked to be relieved.'};

// Which crews may play, Bonnie's limp after the burn, and what other crews read. See "Any crew" in docs/ARCHITECTURE.md.
export default withCrew([generalDelivery,breadline,houseLeft,dustCard,strike,visiting,masks,burial,hooverville,cellar,widow],{
 sm_people_visiting:{cast:['clyde'],limp:true},
 sm_people_widow:{cast:['bonnie']},
 sm_people_masks:{limp:true,text:{
  'How do two wanted':'How does anybody wanted get into a costume party?',
  'Take the bandanas off':'Take the bandanas off and go as yourselves',
  'Play a hand while':'Play a hand while somebody finds the study',
  'Guests at Mr. Harlan':'Guests at Mr. Harlan Whitlock\'s Hallowe\'en ball agree the finest turnout was a party dressed as wanted bandits, "right down to the manners". They left before the silver cup could be presented. Mr. Whitlock is also unable to find his spoons.'}},
 sm_people_burial:{limp:true},
 sm_people_hooverville:{limp:true,text:{
  'An honest policeman':'An honest policeman asks outlaws for help. At dawn his captain burns the Riverbank Hooverville, whether it is empty or not.'}},
 sm_people_dust_card:{text:{
  'Stan\'s own card':'Stan\'s own card is still in your pocket. He is laughing at something Ruby said.'}},
 sm_people_breadline:{text:{
  '"I drove it. Clyde':'"I drove it. Put my name down. Any of the names."'}},
});
