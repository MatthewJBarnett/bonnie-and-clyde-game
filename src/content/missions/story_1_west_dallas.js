// Chapter 1, West Dallas. January 1930 to August 1932.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
const C='1. West Dallas',WAIT=B('west_dallas_store',0,5);
export default [
mission(C,'st_01_hot_chocolate','Hot Chocolate','January 1930',null,{
 blurb:'Before the headlines there was a waitress with nineteen years behind her and a boy with wet hair in somebody else\'s kitchen.',
 setup:{hour:16.5,weather:'cloudy',heat:0,character:'bonnie',solo:true,disarm:true,teleport:WAIT},
 stages:[
  // The opening: one January afternoon on both sides of the river. Nobody in it knows what is coming, Bonnie least of all: she talks about today.
  // "Bonnie Parker" as a speaker is her voice without a body, heard at the same loudness wherever the camera is. "bonnie" is the woman in the picture.
  // Everything of the first part lies within 230 m of the back of the grocery, where the players wait out of sight: people only exist near players.
  cut('January 1930',[
   shot(on('west_dallas_store','dallas_cafe',.29),[34,9,42],on('west_dallas_store','dallas_cafe',.4),8.5,`Bonnie Parker: This is the side of the river they don't put on the postcard.
    Bonnie Parker: I live here. You get used to it. That's the trouble with it.`,{lookUp:6,to:[-8,2,-6],fov:46}),
   shot(on('barrow_station','dallas_cafe',.04),[0,1.2,5],on('barrow_station','dallas_cafe',.12),6,`Bonnie Parker: When the wind comes off the cement works, you dust the plate before you put the supper on.`,{lookUp:2,to:[0,.5,0],fov:34}),
   shot('west_dallas_church',[-9,2.4,15],'west_dallas_church',6,`Bonnie Parker: Fridays, the chapel gives out bread.
    Bonnie Parker: I know half that line. We look at our shoes, so as to be polite.`,{to:[5,-.4,0],lookUp:1.2,fov:40}),
   shot('@bread_mother',[1.4,1.5,2.6],'@bread_mother',3.5,'',{near:'west_dallas_church',fov:32,to:[-.5,0,-.3]}),
   shot('barrow_station',[9,2.2,19],'barrow_station',6,`cumie: Clyde Barrow! Supper! I'm not going to call you twice, and this is the third time!`,{to:[-3,-.3,-4],lookUp:1.6,fov:40}),
   shot('@clyde_home',[-2.4,1.3,2.6],'@clyde_home',5.5,`clyde: One minute, Mama! She's just about to tell me what's wrong with her!
    henry_b: It's a car, son.`,{near:'barrow_station',fov:36,to:[.6,.1,-.5]}),
   shot('@clyde_home',[.7,1.55,1.5],'@clyde_home',6,`clyde: Hear that, Pop? That little tick? Nobody's been listening to her, that's all that is.`,{near:'barrow_station',fov:30,to:[-.2,0,-.2]}),
   shot('@cumie',[.9,1.5,1.9],'@cumie',5,`cumie: And leave Buck's plate where it is. The county's feeding him, but it's still his plate.`,{near:'barrow_station',fov:32,to:[-.3,0,-.2]}),
   shot('@hamer',[-3.4,1.7,4.2],'@hamer',5,`dep_road: They sent you all the way up from Austin for one car thief, Captain Hamer?`,{near:'west_dallas_church',fov:38,to:[1.2,0,-.8]}),
   shot('@hamer',[.8,1.6,1.7],'@hamer',4,`hamer: What does he drive?`,{near:'west_dallas_church',fov:28,to:[-.1,0,-.2]})],
   {music:'town',teleport:WAIT,spawn:[
    ...['man_town','worker','worker','man_town','worker'].map((look,i)=>ped('bread_'+i,look,F('west_dallas_church',-2.6-1.2*i,2.4),{name:'Man in the bread line'})),ped('bread_mother','woman_town',F('west_dallas_church',-1.2,2.4),{name:'Woman in the bread line'}),
    who('cumie','Cumie Barrow','woman_town',F('barrow_station',.6,1.6),'cumie_barrow'),
    who('henry_b','Henry Barrow','worker',F('barrow_station',2.6,6.2),'henry_barrow'),
    ped('clyde_home','clyde',F('barrow_station',-5.5,6.4),{name:'Clyde Barrow',essential:true}),
    car('home_car','ford_model_t',F('barrow_station',-6,9),RH('barrow_station')),
    ped('hamer','hamer',{x:-722,z:432},{name:'Frank Hamer',faction:'civilian',essential:true}),
    ped('dep_road','deputy',{x:-719.6,z:433},{name:'Deputy',faction:'civilian',essential:true}),
    car('road_car','ford_model_a',{x:-725.5,z:435},.6)],
    place:[act('clyde_home',F('barrow_station',-5.5,6.6),'home_car'),act('cumie',F('barrow_station',.6,1.6),'clyde_home','talk'),act('henry_b',F('barrow_station',2.6,6.2),'clyde_home'),
     act('hamer',{x:-722,z:432},'dep_road'),act('dep_road',{x:-719.6,z:433},'hamer','talk')]}),
  cut('',[
   shot('dallas_bank',[-8,2,15],'dallas_bank',7,`Bonnie Parker: Over the bridge, the bank has shut. There's a card in the door. People read it twice, in case it changes its mind.`,{to:[4,-.2,-3],lookUp:2,fov:40}),
   shot('dallas_cafe',[-9,2.2,13],'dallas_cafe',5,`Bonnie Parker: Three months since Wall Street fell down, and in Dallas the only thing anybody orders is coffee.`,{to:[6,0,-3]}),
   shot('@bonnie',[-.9,1.55,2],'@bonnie',7,`Bonnie Parker: That's me, with the pot. Bonnie Parker. I'm nineteen, I write poems, and my feet hurt.
    Bonnie Parker: Nothing ever happens in Dallas in January.`,{near:'dallas_cafe',fov:34,to:[.4,0,-.4]}),
   shot('@marco',[.3,1.55,2.3],'@marco',4,`marco: Bonnie! Table by the window. And smile, it's the only thing in here I'm not charged for.
    bonnie: Then I'll owe you one, Marco. Put it on my bill.`,{near:'dallas_cafe',fov:36})],
   {teleport:'dallas_cafe',remove:['bread_0','bread_1','bread_2','bread_3','bread_4','bread_mother','cumie','henry_b','clyde_home','home_car','hamer','dep_road','road_car'],
    spawn:[ped('bank_man','man_town',F('dallas_bank',-.8,1.6),{name:'Man at the bank',essential:true}),ped('bank_lady','woman_town',F('dallas_bank',.9,2),{name:'Woman at the bank',essential:true}),
     who('marco','Marco Bellini','man_town',I('dallas_cafe',-2,-3),'marco_bellini',{behavior:'work'}),who('dunning','Sgt. Walt Dunning','deputy',I('dallas_cafe',3,2),'walt_dunning',{behavior:'sit',faction:'civilian'}),ped('laidoff','worker',I('dallas_cafe',-3,3),{name:'Man by the window',behavior:'sit',essential:true}),thing('pot','coffee',I('dallas_cafe',-1,-2),'Coffee pot')],
    place:[act('bonnie',I('dallas_cafe',0,-1),'marco','talk'),act('bank_man',F('dallas_bank',-.8,1.6),I('dallas_bank',0,0)),act('bank_lady',F('dallas_bank',.9,2),I('dallas_bank',0,0))]}),
  // From here on somebody who fails, or opens a saved game, does not see the opening again.
  st('collect',{checkpoint:true,remove:['bank_man','bank_lady'],keys:['pot','plate'],objective:'The five o\'clock rush, and one waitress. Get the pot, and clear every plate before Marco counts to sixty',timeLimit:60,onFail:{flags:{st_slow_plates:true}},onDone:{opinions:{marco_bellini:4}},
   spawn:[{...thing('plate','blue_plate',I('dallas_cafe',0,1),'Somebody\'s lunch'),count:5,spread:5,quest:true}],say:`marco: ONE! Table four is cold! TWO! Table two is colder!
   bonnie: I've only got two arms, Marco!
   marco: THREE! I'm paying for four!`}),
  ...branch([['st_slow_plates',talk(`marco: Sixty. That was my mother's plate, that one. She has eleven left.`)]]),
  use('@laidoff','Pour his coffee','Table by the window. He has been there since noon',{hold:1.2,say:`marco: Be nice to that one too, Bonnie! You never know which of them is going to be somebody!
   laidoff: I came down on the freights, miss. Nine lines. I know every bad switch from here to Chicago. ...I don't forget a cup of coffee, either. I've not got a lot else to remember.`}),
  pick('He has been counting the same seven cents for an hour. Now there is a slice of pie inside his coat, and Sergeant Dunning is looking at the empty plate.',[
   ['pay','"That one\'s mine, Sergeant. I bought it for him." Cover the pie','paid_pie',{st_kind_waitress:true},{money:-0.15,sympathy:2}],
   ['spill','Trip. Give the sergeant a lapful of coffee, and the man time to reach the door','spilled',{st_kind_waitress:true,st_spilled_coffee:true},{sympathy:2}],
   ['write','Do nothing. Write it on your order pad, every bit of it','wrote',{st_order_pad:true},{sympathy:-1}]]),
  label('paid_pie'),use('@dunning','Pour the sergeant\'s coffee','See to the policeman, who has not said anything yet',{hold:1.2,say:`dunning: You ought to be in pictures, Miss Parker. Or in school.
   bonnie: I was top of my class in both, Sergeant.
   dunning: Then go home before dark. That's the only advice I give for free.`}),jump('shift'),
  label('spilled'),use('@dunning','Mop him up','He is on his feet and dripping. Be sorry',{hold:3,say:`dunning: You ought to be in pictures, Miss Parker. The kind with pies in.
   bonnie: I'm all thumbs, Sergeant. Did you see which way that man went?
   dunning: I was looking at my trousers. ...I expect that was the idea. Go home before dark. That's the only advice I give for free.`}),jump('shift'),
  label('wrote'),talk(`dunning: Come on, old-timer. Put it back on the plate and we'll walk round the block.
   laidoff: She saw me. She never said a word.
   bonnie: ...I'm sorry. I was only writing it down.
   dunning: Go home before dark, Miss Parker. That's the only advice I give for free.`),
  label('shift'),
  st('enter',{vehicle:'nells_ford',objective:'Marco has lent you his Model T. Drive home to West Dallas',spawn:[parked('nells_ford','ford_model_t','dallas_cafe',18)],say:`bonnie: Left pedal, right pedal, lever, and a prayer. How hard can it be?`}),
  go('west_dallas_store','Cross the viaduct to Eagle Ford Grocery',{inVehicle:true,checkpoint:true,failIf:[{vehicleDestroyed:'nells_ford'}],say:`bonnie: Nell broke her arm on that cellar stair and she's still trying to sweep with the other one.
   bonnie: So: mornings at Marco's, evenings at Nell's, and at night I'm a famous actress. Busy girl.`}),
  cut('',[
   shot('west_dallas_store',[6,1.7,8],'west_dallas_store',4,`nell: In here, mija! Mind the bucket. The roof is crying again.`,{to:[-3,0,-2]}),
   shot('@nell',[-1,1.5,1.8],'@nell',4,`nell: There's company coming tonight. My cousin, his friends. One of them is trouble, so naturally he is the polite one.
    bonnie: I'll make chocolate. Nobody's any trouble with a cup in their hand.`,{near:'west_dallas_store',fov:34})],
   {spawn:[who('nell','Nell Ortega','woman_town',I('west_dallas_store',2,-2),'nell_ortega'),thing('milk','buttermilk',F('west_dallas_store',-4,2),'Milk crate'),thing('sugar','groceries',I('west_dallas_store',-3,1),'Sugar and cocoa')]}),
  st('collect',{keys:['milk','sugar'],objective:'Find milk, sugar and cocoa'}),
  use(I('west_dallas_store',0,-3),'Stir the chocolate','Make hot chocolate on Nell\'s stove',{hold:3,music:'romance'}),
  cut('Clyde Chestnut Barrow',[
   shot('@bonnie',[.9,1.5,1.6],'@bonnie',4,`bonnie: If you're one of the cousins you can wipe your feet. If you're selling something, we've already got one.`,{near:'west_dallas_store',fov:34}),
   shot('@clyde',[-.4,1.55,2.1],'@clyde',4,`clyde: I'm not a cousin. I'm not selling, either. It's only that it's cold out and it smelled like Christmas in here.`,{near:'west_dallas_store',fov:32,to:[0,0,-.4]}),
   shot('@bonnie',[-.5,1.55,1.3],'@bonnie',3.5,'',{near:'west_dallas_store',fov:28,to:[0,0,-.2]})],
   {spawn:[ped('clyde_guest','clyde',I('west_dallas_store',-2,2),{name:'Clyde Barrow',essential:true})],place:[act('bonnie',I('west_dallas_store',0,-3),'clyde_guest'),act('clyde_guest',I('west_dallas_store',-1,0),'bonnie')]}),
  pick('What does she say to him?',[
   ['tease','"Shut the door, then. You\'re letting Christmas out."','',{st_first_word:'tease',st_first_tease:true}],
   ['ask','"What do you do, when you\'re not standing in kitchens?"','',{st_first_word:'ask',st_first_ask:true}],
   ['cup','Say nothing. Hand him the best cup','',{st_first_word:'cup',st_first_cup:true}]]),
  talk(`clyde: Name's Clyde. I play the saxophone some. I fix cars. I'm better with the cars.
   bonnie: I'm Bonnie. I write poems and carry plates. I'm better with the poems, but it's the plates that pay.
   clyde: You ever write one about a fella who fixes cars?
   bonnie: Not yet. Does he do anything interesting?
   clyde: ...He could take you for a drive.`),
  st('enter',{vehicle:'clyde_car',objective:'Go for a drive with Clyde',onDone:{},spawn:[parked('clyde_car','ford_model_a','west_dallas_store',-20)],say:`clyde: You take the wheel. I like to see how a person drives. Tells you everything.`}),
  st('race',{checkpoints:way('west_dallas_store','cement_works',[.2,.35,.5]),laps:1,rivals:[],timeLimit:200,objective:'Follow the levee road out before the lights come on',music:'romance',failIf:[{vehicleDestroyed:'clyde_car'}],say:`clyde: Ease off the clutch. She's a lady, she wants asking.
   bonnie: You talk about this car like you've been introduced.
   clyde: Just this afternoon.`}),
  pick('There is a police car in the mirror with its lamp on, and Bonnie is driving. "Clyde. Whose car is this?"',[
   ['floor','"Hold on to your hat"','floor',{st_first_chase:true}],
   ['stop','Pull over, and be top of the class','stop',{st_pulled_over:true}]],{music:'tension',checkpoint:true}),
  label('floor'),st('lose',{key:'levee_law',distance:150,objective:'You have been driving for one day. Lose him along the levee',music:'chase',spawn:[who('dunning','Sgt. Walt Dunning','deputy',on('west_dallas_store','cement_works',.36),'walt_dunning',{behavior:'drive',faction:'police'}),carOn('levee_law','ford_police','west_dallas_store','cement_works',.36,{driver:'dunning'})],failIf:[{vehicleDestroyed:'clyde_car'}],say:`clyde: Turn into it! INTO it!
   bonnie: Into WHAT?
   clyde: ...Miss Parker, where in the world did you learn to do that?
   bonnie: JUST NOW!`}),jump('top'),
  label('stop'),talk(`dunning: Evening, Miss Parker. I told you to go home before dark.
   bonnie: I'm going, Sergeant. I'm only going the long way.
   dunning: There's a Model A gone from Swiss Avenue since dinner time. This one's twin. If it was back in its drive by midnight, I don't believe it was ever missing.
   clyde: ...Yes sir.
   dunning: I wasn't talking to you, son. I was talking to the one who can hear.`,{with:'dunning',spawn:[who('dunning','Sgt. Walt Dunning','deputy',on('west_dallas_store','cement_works',.52),'walt_dunning',{faction:'civilian'}),carOn('levee_law2','ford_police','west_dallas_store','cement_works',.48,{locked:true})]}),
  label('top'),go('cement_works','Up to the top of the works, before the lights come on',{inVehicle:true,music:'romance'}),
  cut('',[
   shot('cement_works',[14,5,22],'cement_works',5,`clyde: That's all of it, from up here. Downtown lit up like a jukebox, and us in the dark paying for the lights.`,{to:[-5,0,-2]}),
   shot('@bonnie',[1.4,1.4,1.4],'@clyde_guest',5,`bonnie: I'm going to live over there. Up high, with a telephone. White as a wedding cake.
    clyde: I'll fix the elevator.
    bonnie: You'll live there too, stupid.`,{near:'cement_works',fov:34})]),
  pick('He still hasn\'t said whose car it is.',[
['press','"You stole it. We\'re taking it back. Now, before he misses it."','back',{st_took_car_back:true}],
   ['shrug','"Don\'t tell me. Just tell me you\'ll come tomorrow."','weeks',{st_looked_away:true}]]),
  label('back'),st('sneak',{at:R('dallas_mansion',14,4),inVehicle:true,radius:9,detectors:['owner'],objective:'A burglary, backwards. Put the car back in the drive on Swiss Avenue. The owner is on his porch with a cigar',checkpoint:true,music:'tension',failIf:[{detected:true}],onFail:{flags:{st_returned_loud:true},heat:1},spawn:[ped('owner','banker',F('dallas_mansion',-3,3),{name:'Man on the porch',behavior:'idle',essential:true})],say:`clyde: I never did this direction before.
   bonnie: Lamps off. Clutch in. Roll her.
   clyde: You're sure YOU never did?`}),
  ...branch([['st_returned_loud',[talk(`owner: HEY! That's my- are you bringing it BACK?
   bonnie: Good evening! She wants a new fan belt!
   clyde: RUN.`),st('escape',{heatBelow:1,objective:'On foot, down Swiss Avenue, laughing too hard to run',music:'chase'})]]],
   [use(R('dallas_mansion',16,5),'Leave thirty cents on the seat','Pay for the gasoline. She insists',{hold:2,say:`clyde: Nobody ever made me do that.
   bonnie: Was it hard?
   clyde: It was the hardest job I ever pulled.`})]),
  label('weeks'),
  cut('',[
   shot('parker_house',[8,1.8,12],'parker_house',4,`emma: Bonnie Elizabeth! Who is that?
    bonnie: Nobody, Mama! He was in Nell's kitchen!
    emma: Has nobody got a hat?`,{to:[-3,0,-3]}),
   shot('@bonnie',[.5,1.5,1.2],'@clyde_guest',5,`clyde: I'd like to come again.
    bonnie: Then come to supper. Walk. Wipe your feet. And if you bring anything, bring something you paid for.
    clyde: ...I'll have to think what that'd be.`,{near:'parker_house',fov:30,to:[0,0,-.3]})],
   {music:'romance',teleport:F('parker_house',2,10),spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,1),'emma_parker')],place:[act('bonnie',F('parker_house',2,8),'clyde_guest'),act('clyde_guest',F('parker_house',3,9),'bonnie')]})],
 rewards:{money:3,sympathy:2,fame:0,items:{},unlock:{flags:{st_met:true}}},medals:[{id:'intact',text:'Don\'t get hurt',test:'noDamage'},{id:'whole_ford',text:'Bring the cars home in one piece',test:'vehicleHealth>70'}],
 epilogue:'He came to supper. He came to supper for three weeks, and he dried the dishes.'}),

mission(C,'st_01b_good_cup','The Cup on the Drainer','February 1930','st_01_hot_chocolate',{
 blurb:'There is a boy asleep on the sofa with his boots on, coffee on the stove, and a car on the corner that is not the milkman.',
 setup:{hour:6.5,weather:'cloudy',heat:0,character:'bonnie',solo:true,disarm:true,teleport:'parker_house'},
 stages:[
  cut('February 1930',[
   shot('parker_house',[8,1.8,12],'parker_house',4,`emma: He's asleep on my sofa with his boots on, Bonnie.
    bonnie: He took them off, Mama. Those are his other boots.`,{to:[-3,0,-3]}),
   shot('@emma',[.8,1.5,1.7],'@emma',4,`emma: I like the boy. God help me, he dried the dishes. But there's a car at the corner that's been there since five, and it isn't the milkman.`,{near:'parker_house',fov:34})],
   {music:'tension',spawn:[who('emma','Emma Parker','woman_town',I('parker_house',1,1),'emma_parker'),ped('clyde_guest','clyde',I('parker_house',-2,1),{name:'Clyde Barrow',behavior:'sit',essential:true}),who('teller','Capt. Roy Teller','deputy',R('parker_house',30),'roy_teller',{faction:'civilian'}),ped('detective','deputy',R('parker_house',33),{name:'Detective',faction:'civilian',essential:true}),parked('police_car','ford_police','parker_house',34)],place:[act('bonnie',I('parker_house',2,2),'emma')]}),
  use('@clyde_guest','Shake him by the boot','Wake him. Quietly. The curtains are thin',{hold:1.2,say:`bonnie: Clyde. There's a car.
   clyde: What kind?
   bonnie: The kind with hats in.
   clyde: ...I'll go out by the window.
   emma: You will not. They'll take my house apart looking for you, and I've just done the floor.`}),
  st('collect',{keys:['gd_iron','gd_key','gd_plate'],timeLimit:55,checkpoint:true,objective:'He came for supper with half a garage in his coat. Find it all, before they find the gate',onFail:{flags:{st_tools_found:true}},
   spawn:[{...thing('gd_iron','crowbar',I('parker_house',-3,2),'Short iron bar, under a cushion'),quest:true},{...thing('gd_key','lockpick',I('parker_house',3,-2),'Three car keys on a hook, next to the apron'),quest:true},{...thing('gd_plate','spare_plates',B('parker_house',2,3),'A licence plate, propping the back gate'),quest:true}],say:`emma: That was holding my GATE shut. I thought it was thoughtful of him.
   bonnie: Under the hymn books, Mama! Sit on the hymn books!`}),
  go({spawn:'teller'},'They are getting out. Meet them at the road, before they reach the door',{onFoot:true,radius:4,timeLimit:60,onFail:{flags:{st_teller_at_door:true}}}),
  ...branch([['st_teller_at_door',talk(`teller: Mrs. Parker. That's a fine smell of coffee. Three cups, I see.
   emma: I'm thirsty.`)]]),
  pick('Captain Teller tips his hat and does not slow down.',[
   ['lie','"There\'s nobody here but Mama and me."','',{st_lied_teller:true}],
   ['stall','Ask to see the warrant. Read all of it. Out loud','',{st_read_warrant:true}],
   ['shout','"CLYDE! RUN!"','',{st_shouted:true}]]),
  ...branch([['st_lied_teller',talk(`teller: Then whose are the boots, Miss Parker?
   bonnie: ...I've got big feet.
   teller: You have not.`)],['st_read_warrant',talk(`bonnie: "...of the County of McLennan, in the matter of one Buick touring car." You've spelled Buick wrong.
   teller: Have we got all day, miss?
   bonnie: I have.`)]],[talk(`teller: He isn't running. Look at that. He's standing in your kitchen window, and he's washing something.`)]),
  ...branch([['st_tools_found',talk(`teller: And what's this under the good lady's cushion? A man could get two years for a cushion like that.
   emma: It's a poker.
   teller: You've got a gas stove, Mrs. Parker.`)],['st_took_car_back',talk(`teller: Somebody took a Model A off Swiss Avenue last month and brought it home with the ashtray emptied. My sergeant thinks that's sweet. I think it's a signature.`)]]),
  cut('',[
   shot('parker_house',[-7,1.6,9],'@clyde_guest',4,`teller: Clyde Barrow. Waco wants you, and Denton, and I believe Sherman. You're a popular young man.
    clyde: It's all right, Bonnie. It's only cars.`,{to:[2,0,-1]}),
   shot('@bonnie',[.5,1.5,1.2],'@bonnie',5,`emma: Come inside, baby. Come in out of the cold.
    bonnie: He left his cup on the drainer, Mama. He washed it.`,{near:'parker_house',fov:28,to:[0,0,-.3]}),
   shot('@police_car',[-6,1.5,-8],'@police_car',4,'',{to:[0,3,-4]})],
   {music:'sorrow',place:[act('clyde_guest',F('parker_house',1,7),'teller','hands_up'),act('bonnie',F('parker_house',0,1),'clyde_guest')]}),
  use(I('parker_house',2,-2),'Put the cup back on its hook','Go in. There is one cup too many in the kitchen',{hold:2})],
 rewards:{money:0,sympathy:1,fame:0,items:{},unlock:{flags:{st_first_arrest:true}}},medals:[{id:'gentle',text:'Nobody hurt',test:'noKills'}],
 epilogue:'Clyde was moved to the McLennan County jail to stand trial for car theft and burglary. Bonnie visited every day they would let her in.'}),

mission(C,'st_02_borrowed_pistol','The Borrowed Pistol','March 1930','st_01b_good_cup',{
 blurb:'Clyde slips a note through the visitors\' mesh: a house, a drawer, a key under the flowerpot. Bonnie has never stolen so much as a hairpin.',
 setup:{hour:17,weather:'rain',heat:0,character:'bonnie',solo:true,disarm:true,teleport:'dallas_court'},
 stages:[
  cut('March 1930',[
   shot('dallas_court',[-14,7,24],'dallas_court',4,'',{to:[8,-3,-6],lookUp:6}),
   shot('@jailed',[.6,1.5,1.7],'@jailed',5,`clyde: Two years they gave me. Two, and they've got more counties lined up behind it like a bread queue. How's your mother's gate?
    bonnie: Open.
    bonnie: I can wait two years. I've waited longer for a bus.
    clyde: There's a house. The fella's on nights. I drew it. Bonnie, you don't have to so much as read it.`,{near:'dallas_court',fov:32})],
   {music:'sorrow',spawn:[ped('jailed','clyde',I('dallas_court',6,-5),{name:'Clyde Barrow',essential:true}),ped('turnkey','guard',I('dallas_court',2,0),{name:'Turnkey Aldous',behavior:'guard',faction:'civilian',essential:true})],place:[act('bonnie',I('dallas_court',4,-4),'jailed')]}),
  pick('The folded paper is warm from his hand.',[
   ['yes','"I read everything you give me."','',{st_gun_willing:true}],
   ['angry','"You\'ll get yourself killed, and then who\'ll I be sore at?"','',{st_gun_angry:true}]]),
  go('dallas_mansion','Find the house on Swiss Avenue. Key under the flowerpot',{say:`bonnie: He draws a nice map. Little trees and everything. You'd think it was a picnic.`}),
  st('collect',{keys:['pot_key'],objective:'Nine flowerpots. He did not draw which. Find the key',spawn:[{...thing('pot_key','skeleton_keys',F('dallas_mansion',2.5,1),'A key, and an earwig'),quest:true}]}),
  st('sneak',{at:I('dallas_mansion',-3,-3),detectors:['housekeeper'],objective:'Slip past the housekeeper to the study',checkpoint:true,spawn:[ped('housekeeper','woman_town',I('dallas_mansion',4,1),{name:'Housekeeper',behavior:'wander',essential:true}),thing('pistol','revolver',I('dallas_mansion',-4,-4),'Pistol in a sock drawer')],failIf:[{detected:true}],say:`bonnie: Just a girl in somebody's hallway. Heart, hush.`}),
  st('collect',{keys:['pistol'],objective:'Search the drawer'}),
  st('sneak',{at:F('dallas_mansion',10,16),detectors:['housekeeper'],objective:'Leave the way you came',failIf:[{detected:true}]}),
  pick('Visitors are searched. Badly, but searched.',[
   ['belt','Two belts under the dress, and the pistol between them','',{st_gun_belt:true}],
   ['pie','Emma\'s pecan pie, with an unusual filling','',{st_gun_pie:true}]]),
  go(F('dallas_court',0,4),'Get back to the jail before visiting ends',{timeLimit:300,checkpoint:true}),
  jump('pie','st_gun_pie'),
  talk(`turnkey: Arms out, miss. You're shaking.
   bonnie: It's raining, it's a jail, and you're looking down my collar. Wouldn't you?
   turnkey: ...Go on through.`,{with:'turnkey'}),jump('inside'),
  label('pie'),talk(`turnkey: Is that pecan?
   bonnie: It's for a condemned man.
   turnkey: He got two years.
   bonnie: You haven't tasted my mother's crust. Go on, there's a slice cut for you. From this side. Only this side.`,{with:'turnkey'}),
  label('inside'),
  use('@jailed','Pass it through the mesh','Give Clyde the pistol',{hold:2,music:'tension'}),
  cut('The evening shift',[shot('@jailed',[1.5,1.7,2],'@jailed',4,`clyde: Turnkey? My cellmate's took sick. Real sick. He's gone a colour.`,{near:'dallas_court',fov:36,to:[0,0,-.5]}),
   shot('dallas_court',[0,12,26],'dallas_court',3,'',{lookUp:4,to:[0,-4,0]})],{swap:'clyde'}),
  swap('clyde',{objective:'Clyde has the pistol'}),
  st('hold_up',{key:'turnkey',objective:'Aldous has the keys on his belt. Ask for them. Nobody needs to be hurt',teleport:I('dallas_court',6,-5),checkpoint:true,failIf:[{dead:'turnkey'}]}),
  ...branch([['st_gun_pie',talk(`turnkey: I ate round it. God forgive me, she told me which side, and I ate all round it.
   clyde: How was it?
   turnkey: ...It was the best pie I ever had.`)]],[talk(`turnkey: She was shaking. I thought, poor little thing. I looked down her collar and I never once looked at her belt.
   clyde: I'd keep that to yourself, Mr. Aldous.`)]),
  st('sneak',{at:B('dallas_court',4,8),detectors:['night_guard_0','night_guard_1'],objective:'Out through the back, past the night shift',spawn:[ped('night_guard','guard',I('dallas_court',-4,3),{behavior:'guard',count:2,spread:9})],failIf:[{kills:1}]}),
  st('steal',{vehicle:'green_ford',objective:'Take the green Ford in the side street',spawn:[parked('green_ford','ford_model_a','dallas_court',45,{color:0x2f4a38,locked:false})],onDone:{places:{dallas_court:{guarded:true}}}}),
  st('race',{checkpoints:[R('dallas_cafe',0),R('dallas_bank',0),R('dallas_police',0),R('dallas_court',-15)],laps:1,rivals:[],timeLimit:130,inVehicle:true,objective:'Out of downtown. Left, or possibly right. He has not seen a street in months',heat:1,music:'chase',checkpoint:true,say:`Cellmate: Left! No, the other left!
   clyde: That's the Merchants Bank. I know that bank.
   Cellmate: That's a policeman. Wave. WAVE.
   clyde: He waved back. ...That's a big building coming up. What's that big building?`}),
  pick('It is the jail. You have driven in a circle, and the same policeman is lifting his hand to wave again, more slowly.',[
   ['drive','Wave. Drive past him. Floor it','by_car',{st_waved_thrice:true}],
   ['walk','Leave the Ford at his feet and go on in the rain, like two men late for supper','by_foot',{st_walked_out:true}]]),
  label('by_car'),st('lose',{key:'waver_car',distance:160,objective:'He has stopped waving. Lose him',heat:2,spawn:[parked('waver_car','ford_police','dallas_court',-40,{driver:'waver'}),ped('waver','deputy',R('dallas_court',-42,4),{name:'The same policeman',behavior:'drive',faction:'police'})]}),
  jump('yard'),
  label('by_foot'),st('sneak',{at:F('dallas_station',6,20),onFoot:true,radius:9,detectors:['waver2','beat_a','beat_b'],objective:'Walk to the freight yard. Collars up. Do not run, whatever happens',failIf:[{detected:true}],onFail:{heat:2},spawn:[ped('waver2','deputy',R('dallas_court',-22,5),{name:'The same policeman',behavior:'wander',faction:'civilian'}),ped('beat_a','deputy',R('dallas_paper',0,4),{name:'Patrolman',behavior:'wander',faction:'civilian'}),ped('beat_b','deputy',R('dallas_station',-30,4),{name:'Railway policeman',behavior:'guard',faction:'civilian'})]}),
  label('yard'),
  go(R('dallas_station',-10),'Get to the freight yard, behind Union Terminal'),
  go(F('dallas_station',18,30),'The northbound freight is moving, and it is getting quicker. Pick a car and run at it',{onFoot:true,radius:9,timeLimit:70,train:{roll:['dallas_station','stringtown_dance']},music:'chase',checkpoint:true,onFail:{flags:{st_missed_freight:true}},say:`Cellmate: The open one! No, that one's got a cow in it!
   clyde: Get in with the cow!`}),
  ...branch([['st_missed_freight',talk(`Cellmate: There goes the North.
   clyde: There's another at midnight.
   Cellmate: What do we do till midnight?
   clyde: Not wave at anybody.`)]],[talk(`clyde: Six days, I figure. Six days of this and I could be anybody.
   Cellmate: That cow's looking at me.`)]),
  cut('',[
   shot('dallas_station',[-16,3,22],'dallas_station',4,'',{to:[10,0,0]}),
   shot('@bonnie',[.6,1.5,1.4],'@bonnie',6,`emma: What are you doing out on the step? It's pouring.
    bonnie: Listening to a train, Mama.
    emma: Is it a good one?
    bonnie: ...I think it's got somebody I know on it.`,{near:'parker_house',fov:30,to:[0,0,-.3]})],{music:'sorrow',swap:'bonnie',teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,1),'emma_parker')],place:[act('bonnie',F('parker_house',1,2),null,'sit')]})],
 rewards:{money:0,sympathy:0,fame:3,items:{lockpick:1},unlock:{flags:{st_broke_jail:true}}},medals:[{id:'ghost',text:'Never be seen',test:'stealth'},{id:'gentle',text:'Kill nobody',test:'noKills'}],
 news:{headline:'BABY DUMBBELLS CAUGHT',body:'Three men who broke jail, one of them the size of a choirboy, were taken without a shot in Ohio. On the night of the escape they had passed the same policeman three times, and waved.'},
 epilogue:'He had one week. The judge gave him fourteen years at hard labour. "Is that all of us together," Clyde asked, "or each?" They sent him to Eastham Prison Farm, and he never talked about it, except in his sleep.'}),

mission(C,'st_03_two_toes_short','Two Toes Short','1 March 1932','st_02_borrowed_pistol',{
 blurb:'A stick, a parole paper four weeks old, and an honest job. Captain Teller has been told about the job.',
 setup:{hour:15,weather:'clear',heat:0,character:'clyde',teleport:'barrow_station'},
 stages:[
  cut('1 March 1932',[
   shot('barrow_station',[-18,3,26],'barrow_station',5,`cumie: Four weeks you've been home, and I still look up that road.
    henry_b: She said, there's a man coming on a stick. I said, that's no man. That's Bud.`,{to:[8,0,-8]}),
   shot('@clyde',[1,1.5,2.2],'@clyde',4,`cumie: Two toes. With an axe.
    clyde: It got me off the cotton line, Mama. Then the parole came through, six days later. I'd have laughed, but I was standing on it.`,{near:'barrow_station',fov:33}),
   shot('@bonnie',[-3,1.6,5],'@bonnie',5,`bonnie: Nineteen months. You wrote, do not wait. And then you wrote, P.S., I would not mind if you did.
    clyde: Did you have something ready to say?
    bonnie: I had a speech. I had it all by heart, and you came up that road, and I stood on your bad foot.`,{near:'barrow_station',fov:36,to:[1,0,-2]})],
   {music:'romance',spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',2,2),'cumie_barrow'),who('henry_b','Henry Barrow','farmer',F('barrow_station',-2,2),'henry_barrow')],place:[act('clyde',F('barrow_station',0,6),'cumie'),act('bonnie',F('barrow_station',5,8),'clyde')]}),
  use(F('barrow_station',-5,7),'Pump the gas','Help your father with a customer',{hold:2,spawn:[car('customer','chevrolet_confederate',R('barrow_station',6,3),RH('barrow_station',6))],say:`henry_b: Ten gallons. And smile at the man, he pays cash.`}),
  st('enter',{vehicle:'glass_truck',objective:'You have an honest job. Take a load of plate glass to the Commerce Street Garage',spawn:[parked('glass_truck','truck_flatbed','barrow_station',-18)],say:`bonnie: Look at you. A working man. I may faint.
   clyde: Get in, before the working man starts limping.`}),
  go(on('barrow_station','dallas_garage',.48),'Take the glass over the viaduct. Gently',{inVehicle:true,checkpoint:true,failIf:[{vehicleDestroyed:'glass_truck'}],say:`bonnie: What's it like? Being out?
   clyde: Loud. Everybody's in a hurry and nobody's carrying anything.
   bonnie: And in there?
   clyde: Mind that streetcar. ...I'm never going back, Bonnie. I'll say it once and we needn't talk about it. They can have me any way but that.`,spawn:[who('teller','Capt. Roy Teller','deputy',on('barrow_station','dallas_garage',.5),'roy_teller',{faction:'civilian'}),carOn('teller_car','ford_police','barrow_station','dallas_garage',.52,{locked:true})]}),
  talk(`teller: Barrow. Every car that goes missing in this county, I'm going to think of you. It isn't personal. It's just less walking.
   teller: That's a lot of glass. I'd hate for a rope to be loose. Of course, a man could buy me a better pair of shoes.`,{with:'teller'}),
  pick('Teller is walking down the load, tapping each pane with his nightstick. They ring. He holds out his hat, as if it were raining money.',[
   ['pay','Give him five dollars, a week\'s wages','paid',{st_teller_paid:true},{money:-5,opinions:{roy_teller:4}}],
   ['refuse','"Buy your own shoes." Drive, before he finishes with that rope','loose',{st_teller_refused:true},{sympathy:2,opinions:{roy_teller:-6}}]]),
  label('loose'),st('deliver',{vehicle:'glass_truck',at:R('dallas_garage',0,3),timeLimit:100,heat:1,music:'chase',objective:'He has cut the rope. Get nine panes to Commerce Street before the last knot goes, and do not turn sharply',failIf:[{vehicleDestroyed:'glass_truck'}],onDone:{opinions:{otto_brandt:6}},onFail:{flags:{st_glass_broken:true},opinions:{otto_brandt:-2}},say:`teller: Officer! That man is loitering with intent!
   bonnie: He can't loiter, he's doing FORTY!
   clyde: Get in the back and lean on it!
   bonnie: I'm leaning! It's leaning back!`}),jump('arrive'),
  label('paid'),talk(`teller: See? You're reformed already. I'll be by next week, for the other shoe.`),
  st('deliver',{vehicle:'glass_truck',at:R('dallas_garage',0,3),objective:'Take the glass on to Commerce Street. Nobody stops you now. That is what it costs'}),
  label('arrive'),
  cut('',[
   shot('dallas_garage',[7,1.8,10],'dallas_garage',4,`foreman: It's good work, Barrow. Best I've had. That's what makes it a shame.`,{to:[-2,0,-2]}),
   shot('@foreman',[-.8,1.5,1.7],'@foreman',5,`foreman: Captain Teller's boys were by again. Third time. They stand there, and the customers see them stand there. I've got a payroll of nine.
    clyde: I haven't done anything.
    foreman: I know it, son. That's the hell of it.`,{near:'dallas_garage',fov:32})],
   {music:'tension',spawn:[who('foreman','Otto Brandt','worker',F('dallas_garage',1,3),'otto_brandt'),who('teller','Capt. Roy Teller','deputy',R('dallas_garage',-24,5),'roy_teller',{faction:'civilian'})]}),
  ...branch([['st_glass_broken',talk(`foreman: And there's four panes in the street. I'm not taking it out of your pay. There isn't going to be any pay, is what I'm telling you.`)]]),
  go('dallas_jazz','Teller\'s boys are still standing across the road. Walk round them, and meet Bonnie at the Jazz Hall. The band is warming up',{music:'speakeasy',checkpoint:true}),
  st('minigame',{game:'sax',opts:{song:'levee_blues',difficulty:1},objective:'The band is a man short. Play something',spawn:[who('lila','Lila Fontaine','woman_town',I('dallas_jazz',0,-3),'lila_fontaine')],say:`lila: Can the little man blow that thing or is he just holding it for a friend?`}),
  cut('',[
   shot('@bonnie',[1.1,1.5,1.7],'@clyde',5,`bonnie: You could do that. For a living.
    clyde: Four dollars a night, when there's a night. I asked.
    clyde: I've been laid off, Bonnie.`,{near:'dallas_jazz',fov:32}),
   shot('@clyde',[-.8,1.5,1.4],'@clyde',6,`clyde: There's a Ford outside. The new one. Eight cylinders, for a price a schoolteacher could pay. I've only read about it.
    bonnie: Clyde.
    clyde: I only want to hear it.`,{near:'dallas_jazz',fov:30,to:[0,0,-.3]})],{music:'romance'}),
  st('minigame',{game:'hotwire',opts:{difficulty:1},objective:'Hear what a V8 sounds like',spawn:[parked('v8','ford_v8_b400','dallas_jazz',14,{locked:true})]}),
  st('steal',{vehicle:'v8',objective:'Take the Ford'}),
  st('race',{checkpoints:way('dallas_jazz','love_field',[.2,.4,.6,.8,.97]),laps:1,rivals:['motorcycle'],timeLimit:170,objective:'Open her up on the airfield road. There is a motorcycle policeman alongside, and he is looking at the car, not at you',music:'chase',failIf:[{vehicleDestroyed:'v8'}],onFail:{flags:{st_cop_won:true}},say:`bonnie: Clyde Barrow, you're smiling. I didn't know your face did that!
   Motorcycle officer: IS THAT THE NEW ONE?
   clyde: YES SIR!
   Motorcycle officer: WHAT'LL SHE DO?`}),
  ...branch([['st_cop_won',talk(`Motorcycle officer: That's all? I thought eight cylinders'd be more than that.
   clyde: I was minding the lady's hair.
   Motorcycle officer: Whose car is it, son?
   clyde: ...She's on trial.
   Motorcycle officer: Well, so will you be. Slow down past the school.`)]],[talk(`clyde: He's gone. He's just gone. He was going flat out, Bonnie, he was lying on the tank, and he got littler.
   bonnie: He took his cap off to us.
   clyde: You hear that? That's nobody ever catching us.`)]),
  cut('',[shot('love_field',[10,2,14],'@clyde',6,`bonnie: What now?
    clyde: I know some fellas. One job, two. Enough to set up a garage a long way from Captain Teller.
    bonnie: And then the wedding cake.
    clyde: And then the wedding cake.`,{to:[-4,1,0],fov:38})],{music:'romance'})],
 rewards:{money:8,sympathy:1,fame:4,items:{},unlock:{safehouses:['barrow_station'],flags:{st_v8:true}}},medals:[{id:'glass',text:'Not a scratch on the truck',test:'vehicleHealth>70'},{id:'quick',text:'Finish in under twelve minutes',test:'time<720'}]}),

mission(C,'st_04_mule_escape','A Pair of Mules','19 April 1932','st_03_two_toes_short',{
 giver:giver('Raymond Hamilton','raymond','barrow_station'),
 blurb:'A hardware store after dark, a new friend with new shoes, and the slowest getaway in the history of Texas.',
 setup:{hour:21.5,weather:'cloudy',heat:0,character:'clyde',companions:['raymond'],teleport:'west_dallas_store',weapons:{revolver:24}},
 stages:[
  talk(`raymond: Hardware store. Guns in the window, watchman on the porch, and the owner's asleep in Fort Worth. It's a Christmas list.
   clyde: In April.
   raymond: I was a good boy, it came early.
   bonnie: I'm coming.
   clyde: You're holding the lamp and you're staying by the car.
   bonnie: That's coming.`,{spawn:[parked('job_car','ford_model_a','west_dallas_store',12)]}),
  st('enter',{vehicle:'job_car',objective:'Get in the car'}),
  go(R('grapevine_store',-70),'Drive to Grapevine and stop short of the store',{inVehicle:true,checkpoint:true}),
  st('sneak',{at:B('grapevine_store',3,5),detectors:['watchman'],objective:'Reach the back door without waking the watchman',spawn:[ped('watchman','farmer',F('grapevine_store',3,1),{name:'Night watchman',behavior:'guard',essential:true})],say:`raymond: These are new shoes, Barrow. If I step in anything, I'm billing you.`}),
  st('minigame',{game:'lockpick',opts:{difficulty:2},objective:'Pick the back door'}),
  cut('',[shot('grapevine_store',[10,3,14],'@watchman',4,`watchman: Hey. HEY! Who's back there?`,{to:[-3,0,-3]}),
   shot('grapevine_store',[-4,8,22],'grapevine_store',3,`raymond: Is that a church bell?
    clyde: That's a church bell.`,{lookUp:3})],{music:'chase'}),
  st('lose',{key:'posse_0',distance:90,objective:'Run for the fields. The car is stuck to its axles',heat:1,spawn:[ped('posse','farmer',F('grapevine_store',-6,18),{name:'Townsman',count:4,spread:8,behavior:'hostile',weapon:'bat',faction:'civilian'})],failIf:[{kills:1}],say:`bonnie: Mud! I've got it in my SHOES!
   clyde: Leave them! Leave the shoes!`}),
  st('collect',{keys:['ml_a','ml_b'],objective:'Borrow transport from the farmer\'s lot. One rope each. They have already begun to look disappointed',spawn:[prop('hitch','fence',F('grapevine_store',-62,60)),{...thing('ml_a','rope',F('grapevine_store',-62,60),'Halter rope, with a mule on the other end'),quest:true},{...thing('ml_b','rope',F('grapevine_store',-56,63),'Halter rope. This one bites'),quest:true}],say:`raymond: No.
   clyde: You want to walk?
   raymond: I want it understood that nobody hears about this.`}),
  st('race',{checkpoints:way('grapevine_store','red_river_bridge',[.12,.2,.28]),laps:1,rivals:[],onFoot:true,objective:'Ride for the river. A mule has one speed, and it is the same speed as a deacon with a lantern',music:'chase',checkpoint:true,failIf:[{kills:1}],spawn:[ped('deacons','farmer',on('grapevine_store','red_river_bridge',.02),{name:'Townsman',count:3,spread:6,behavior:'hostile',weapon:'bat',faction:'civilian'})],say:`bonnie: Can't it go any faster?
   clyde: It's a MULE, Bonnie!
   raymond: Jesse James never rode a mule.
   bonnie: Jesse James never lost his shoes.`}),
  use(on('grapevine_store','red_river_bridge',.29),'Reason with the mule','Yours has stopped. Pull, push or apologise. Somebody hold off the congregation, and nobody hurt them',{hold:8,failIf:[{kills:1}],say:`raymond: It's got my shoe. Barrow, it's EATING my SHOE.
   clyde: Is it walking?
   raymond: It's- yes. It's walking.
   clyde: Give it the other one.`}),
  st('race',{checkpoints:way('grapevine_store','red_river_bridge',[.38,.46]),laps:1,rivals:[],onFoot:true,timeLimit:110,objective:'It is walking! Keep Raymond\'s other shoe in front of its nose',failIf:[{kills:1}],failMessage:'The deacons have caught up. They are not even out of breath.',onDone:{places:{grapevine_store:{guarded:true}}}}),
  cut('',[
   shot('grapevine_road',[-10,2,12],'@bonnie',5,`clyde: They've got lanterns on both sides. I can draw them off to the creek. You get along that ditch to the culvert, and you don't breathe.
    bonnie: And then?
    clyde: Then I come back for you.`,{fov:36,to:[2,0,-3]}),
   shot('@bonnie',[.4,1.2,1.3],'@bonnie',4,`bonnie: You'd better.`,{near:'grapevine_road',fov:28})],{music:'sorrow',teleport:'grapevine_road',swap:'bonnie'}),
  swap('bonnie',{checkpoint:true}),
  st('sneak',{at:F('grapevine_road',-14,16),radius:4,onFoot:true,detectors:['lantern_0','lantern_1','lantern_2'],objective:'Crawl along the ditch to the culvert. Bare feet are quieter than shoes. It is the first thing to be said for them',music:'tension',failIf:[{detected:true}],onFail:{flags:{st_ditch_seen:true}},spawn:[ped('lantern','farmer',F('grapevine_road',8,12),{name:'Posse man',count:3,spread:14,behavior:'wander',faction:'civilian',essential:true})]}),
  ...branch([['st_ditch_seen',talk(`lantern_0: Check the ditch.
   lantern_1: It's a girl. Lord, it's a girl with no shoes on.`)]],[talk(`bonnie: There. Now I only have to not breathe.
   Deacon's wife: I raised four, child. I know what a held breath sounds like.
   bonnie: ...
   Deacon's wife: They'll be back along here directly, with sticks. If I was you I'd come out on my own two feet and have a hand to hold. It looks better. Here, put my shawl on.`,{spawn:[ped('d_wife','woman_town',F('grapevine_road',-16,17),{name:'Deacon\'s wife',essential:true})]})]),
  pick('There is a creek, and a long dark field, and somebody out in it who said he would come back.',[
   ['wait','Look at the field once more, and go with them','',{st_looked_back:true}],
   ['call','Sing out, as if you were calling a dog. "GO ON HOME!"','',{st_called_him_off:true},{sympathy:1}]]),
  ...branch([['st_called_him_off',talk(`lantern_1: Who are you hollering at?
   bonnie: Only a stray. He follows me.`)]],[talk(`lantern_1: Lost something?
   bonnie: Two shoes and a fella.`)])],
 rewards:{money:2,sympathy:3,fame:4,items:{},unlock:{flags:{st_mules:true}}},medals:[{id:'nobody',text:'Harm nobody',test:'noKills'},{id:'unscathed',text:'Take no damage',test:'noDamage'}],
 news:{headline:'BANDITS FLEE ON MULES',body:'Burglars surprised at a Grapevine store made off on two mules, which were later found eating a deacon\'s lawn. A young woman without shoes is held in the county jail. She has asked for a pencil.'}}),

mission(C,'st_05_guitar_strings','A Set of Guitar Strings','30 April 1932','st_04_mule_escape',{
 giver:giver('Raymond Hamilton','raymond','wd_camp'),
 blurb:'While Bonnie sat in jail there was one more job. It was supposed to be the easy one.',
 setup:{hour:18.5,weather:'clear',heat:0,character:'clyde',solo:true,companions:['raymond'],teleport:'wd_camp',weapons:{revolver:18}},
 stages:[
  talk(`raymond: Old couple. He keeps the safe, she knows the numbers. Sells everything from hams to wedding rings.
   clyde: I know him. I've bought from him. He knew my brother.
   raymond: Then you sit in the car. Me and Frankie'll knock him up at closing and say we want guitar strings.
   clyde: Nobody shoots a man over guitar strings.
   raymond: Who said shoot?`,{spawn:[ped('frankie','drifter',F('wd_camp',3,4),{name:'Frankie Clause',essential:true}),parked('wait_car','ford_v8_b400','wd_camp',14)]}),
  st('enter',{vehicle:'wait_car',objective:'Get behind the wheel'}),
  go('grapevine_store','Look the place over first, before he shuts',{checkpoint:true,inVehicle:true}),
  use('@priddy','Buy a set of strings','Go in as a customer. Learn where the safe is',{hold:1,spawn:[ped('priddy','man_town',I('grapevine_store',2,-2),{name:'Walter Priddy',behavior:'work',essential:true}),ped('mrs_priddy','woman_town',I('grapevine_store',-2,-3),{name:'Ada May Priddy',behavior:'work',essential:true})]}),
  talk(`priddy: I know that face. Barrow's boy. How's your brother?
   clyde: Away.
   priddy: Well. A man can come back from away. That'll be thirty-five cents. E string's the first to go, so I put you in two.
   mrs_priddy: Walter gives the shop away a string at a time.`,{with:'priddy'}),
  st('photograph',{at:I('grapevine_store',0,-5),objective:'Fix the back room in your memory: safe, door, telephone'}),
  pick('Back at the car, Raymond is polishing his toecap.',[
   ['call_off','"He knows me. Let\'s do another place."','',{st_tried_call_off:true}],
   ['go','"Safe\'s in back. In and out. Nobody raises a voice."','',{st_gave_plan:true}]]),
  talk(`raymond: He knows YOU. He doesn't know me. That's why God made cars with drivers in them.`),
  go(R('grapevine_store',-35),'Raymond will not go in until the old man has gone up to bed. Park down the road, where you can see the upstairs window',{inVehicle:true,checkpoint:true,music:'tension'}),
  st('wait',{seconds:14,hour:22,objective:'Wait for ten o\'clock. Watch the window. Keep the engine running',say:`clyde: There's his lamp. Going up.
   clyde: ...There it is again. That's him coming down. They've knocked.
   clyde: Thirty-five cents. He put in two.`}),
  pick('A constable is coming up the street, trying each shop door as he passes. Four doors to go.',[
   ['quiet','Sit still. He may turn at the corner','',{st_sat_still:true}],
   ['horn','Touch the horn, once, so that they know','',{st_touched_horn:true}],
   ['lead','Roll past him with a bad lamp, and let him walk after you','lead',{st_led_constable:true}]],{timeLimit:15,spawn:[ped('nightman','deputy',R('grapevine_store',34,4),{name:'Night constable',behavior:'wander',faction:'civilian',essential:true})]}),
  jump('shot'),
  label('lead'),go(R('grapevine_store',-60),'Slowly. Let him nearly reach you',{inVehicle:true,say:`nightman: Your lamp's out, son.
   clyde: Is it? Which one?
   nightman: Come round here and I'll show you.
   clyde: I'm obliged to you. It's my brother's car, he never sees to anything.`}),
  label('shot'),
  cut('',[shot('grapevine_store',[-13,1.6,20],'grapevine_store',4,'',{lookUp:3,fov:36}),
   shot('@clyde',[1,1.4,1.2],'@clyde',4,`mrs_priddy: WALTER!`,{near:'grapevine_store',fov:26,to:[0,0,-.2]})],{music:'sorrow',flash:'gunshot'}),
  pick('One shot. Then a woman\'s voice.',[
   ['in','Go in','went_in',{st_went_in:true}],
   ['stay','Stay at the wheel. They\'ll be out in ten seconds','stayed',{st_stayed_out:true}]]),
  label('went_in'),go(I('grapevine_store',1,0),'Go inside',{onFoot:true}),
  cut('',[shot('@priddy',[1.6,2.2,2],'@priddy',5,`mrs_priddy: He was only making change. He was only bending down to make change.
    raymond: It went off! He opened the safe and it just, it went off!
    clyde: Get in the car.`,{near:'grapevine_store',fov:36}),
    shot('@mrs_priddy',[-.6,1.4,1.5],'@mrs_priddy',4,`mrs_priddy: I know you. You were here today. You said thank you.`,{near:'grapevine_store',fov:28})],{place:[act('priddy',I('grapevine_store',2,-3),null,'die_back')]}),jump('leave'),
  label('stayed'),talk(`raymond: GO! Drive! It went off, Barrow, I swear to God, it went off by itself!
   clyde: Is he dead?
   raymond: DRIVE!`),
  label('leave'),
  st('sneak',{at:R('grapevine_store',-150),inVehicle:true,radius:14,detectors:['porch_a','porch_b','porch_c'],objective:'Every porch in Grapevine has a lamp on it now, and somebody under the lamp. Drive through at twenty miles an hour. A man who hurries is the man who did it',music:'tension',checkpoint:true,failIf:[{detected:true}],onFail:{heat:3,flags:{st_porches_saw:true}},spawn:[ped('porch_a','man_town',R('grapevine_store',-60,9),{name:'Man in a nightshirt',behavior:'guard',essential:true}),ped('porch_b','woman_town',R('grapevine_store',-95,-9),{name:'Woman with a lamp',behavior:'guard',essential:true}),ped('porch_c','farmer',R('grapevine_store',-125,9),{name:'Volunteer fireman',behavior:'guard',essential:true})],say:`raymond: Go FASTER!
   clyde: Take your hat off. Look sleepy.
   Woman with a lamp: Did you hear it? Was it the Priddys'?
   clyde: ...No ma'am. We didn't hear anything.`}),
  ...branch([['st_touched_horn',talk(`raymond: You HONKED! What did you honk for? He jumped and I jumped and it was just, it was in my HAND!
   clyde: There was a constable.
   raymond: There wasn't any constable! I came out and there wasn't anybody!`)]]),
  st('deliver',{ped:'frankie',at:R('hoover_camp',0,2),objective:'Drop Frankie at the Hooverville. Nobody is talking',onDone:{places:{grapevine_store:{guarded:true,priceFactor:1.2}}},say:`frankie: I'm going to be sick.
   raymond: Forty dollars. And the rings. We can't even fence the rings, they've got names in.
   clyde: What names?
   raymond: What? I don't know what names.`}),
  ...branch([['st_kind_waitress',talk(`Man by the fire: You're the boy the waitress goes with. At Marco's. She stood between me and a policeman once, over a slice of pie.
   Man by the fire: There's two cars waiting on the viaduct. Go home by the river. ...What was it you did, son?`)]],[st('sneak',{at:R('west_dallas_scrap',-20,4),inVehicle:true,radius:10,detectors:['viaduct_a','viaduct_b'],objective:'Get home to West Dallas. They will be watching the roads in',failIf:[{detected:true}],onFail:{flags:{st_river_home:true}},spawn:[ped('viaduct_a','deputy',on('hoover_camp','west_dallas_scrap',.6),{name:'Deputy',behavior:'guard',faction:'civilian'}),ped('viaduct_b','deputy',R('west_dallas_scrap',-45,4),{name:'Deputy',behavior:'guard',faction:'civilian'})]}),...branch([['st_river_home',go(R('west_dallas_scrap',-6,6),'They have put a lamp on you. Leave the car where it is, and go home along the river, on foot, in the water. Water does not keep a track',{onFoot:true,music:'sorrow'})]])]),
  use('west_dallas_scrap','Throw the pistols in the crusher','Get rid of the guns at the scrapyard',{hold:3,music:'sorrow',spawn:[who('tully','Tully Banks','worker',F('west_dallas_scrap',3,3),'tully_banks')],say:`tully: I didn't see that. I didn't see it so hard I may need spectacles.`}),
  cut('',[shot('barrow_station',[4,1.6,7],'@cumie',6,`cumie: The widow picked your picture out of a book, Clyde. They read it on the radio with the hog prices.
    clyde: I was in the car, Mama.
    cumie: I believe you. I want you to hear me say that. And then I want you to think about who else ever will.`,{fov:32,to:[-1,0,-1]}),
   shot('@clyde',[-.7,1.5,1.4],'@clyde',5,`clyde: It's the chair. For sitting in a car. It's the same as if I'd done it.
    cumie: No, son. It's the chair the same. It isn't the same.`,{near:'barrow_station',fov:28})],{music:'sorrow',spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',1,2),'cumie_barrow')]}),
  ...branch([['st_touched_horn',talk(`clyde: I touched the horn, Mama. When he was on the stair.
   cumie: ...Don't give me that one, son. I'll carry the rest.`)]])],
 rewards:{money:13,sympathy:-6,fame:10,items:{},unlock:{flags:{st_wanted_murder:true}}},medals:[{id:'clean',text:'Hurt nobody yourself',test:'noKills'},{id:'fast',text:'Get clear in under ten minutes',test:'time<600'}],
 news:{headline:'GRAPEVINE MERCHANT SLAIN AT HIS SAFE',body:'Walter Priddy, 61, who was known to forget what people owed him, was shot dead late Saturday. His widow has named two men from photographs. A reward is offered.'}}),

mission(C,'st_05b_no_bill','Fourteen Glasses','17 June 1932','st_05_guitar_strings',{
 blurb:'The grand jury will see Bonnie at three. If it lets her go there is a blue dress, a walk home, and a deputy on every fence post, waiting for somebody to come and see her.',
 setup:{hour:15,weather:'heat',heat:0,character:'bonnie',solo:true,disarm:true,teleport:'dallas_court'},
 stages:[
  cut('17 June 1932',[
   shot('dallas_court',[5,1.7,9],'dallas_court',4,`bonnie: Eight weeks and three days in the county jail. He sent word he couldn't come. I wrote him four letters and burned three.`,{fov:36,to:[-2,0,-1]}),
   shot('@emma',[.8,1.5,1.6],'@emma',5,`emma: They'll ask who the boys were. You could be home for supper.
    bonnie: What's for supper?
    emma: Don't you be funny with me, Bonnie Elizabeth. Not through a screen.`,{near:'dallas_court',fov:32})],
   {music:'blues',spawn:[who('emma','Emma Parker','woman_town',I('dallas_court',-2,3),'emma_parker')]}),
  st('minigame',{game:'poem',opts:{theme:'waiting',lines:4},objective:'Ten minutes, and the back of the jail laundry list. Write something',music:'blues'}),
  pick('The grand jury. "Did those men take you along by force, Miss Parker?"',[
   ['forced','"I was so frightened, sir." (Cry a little)','',{st_jury_lied:true}],
   ['silent','"I couldn\'t say who they were. It was dark, and I\'m vain about my eyeglasses."','',{st_jury_wit:true}],
   ['true','"No sir. I went along for the ride."','',{st_jury_true:true},{sympathy:3}]]),
  ...branch([['st_jury_true',talk(`Foreman of the jury: ...Miss, are you trying to be indicted?
   bonnie: No sir. I'm trying to be asked something sensible.
   Foreman of the jury: No bill. Go home. Put some shoes on.`)],['st_jury_lied',talk(`Foreman of the jury: There, there. No bill. My own girl's about your size.
   bonnie: Thank you, sir. Could I keep the handkerchief?`)]],[talk(`Foreman of the jury: Where are the eyeglasses now, Miss Parker?
   bonnie: At home, sir. I'm still vain.
   Foreman of the jury: No bill.`)]),
  go(R('parker_house',-24),'No bill. Walk home',{checkpoint:true,music:'sorrow',say:`bonnie: Dear Clyde. I'm through with you. I mean it, and I'm wearing the blue dress.`,spawn:[ped('post_a','deputy',F('parker_house',-9,13),{name:'Deputy on a post',faction:'civilian',behavior:'sit',essential:true}),ped('post_b','deputy',F('parker_house',10,14),{name:'Deputy on the next post',faction:'civilian',behavior:'sit',essential:true}),ped('post_c','deputy',B('parker_house',9,8),{name:'Deputy by the hen house',faction:'civilian',behavior:'guard',essential:true}),ped('bean_clyde','clyde',B('parker_house',-16,34),{name:'Clyde Barrow',behavior:'cower',essential:true}),who('emma','Emma Parker','woman_town',F('parker_house',1,3),'emma_parker')]}),
  talk(`emma: Don't look round. There's a deputy on every fence post from here to the river. I've counted fourteen. They think he'll come.
   bonnie: He won't come.
   emma: He's in Mr. Lusby's beans. He's been lying in Mr. Lusby's beans since breakfast, and it's a hundred and two. I can see his hat from the sink.
   bonnie: ...I'm through with him, Mama.
   emma: I know you are. What'll we do about his hat?`,{with:'emma'}),
  pick('Forty yards of open yard between the beans and the back step, and fourteen men with nothing to look at but it.',[
   ['lemonade','Lemonade. Nobody watches a yard with his head tipped back','lemonade',{st_lemonade:true},{sympathy:2}],
   ['sheets','Washing. Every sheet in the house, one line at a time, from the beans to the step','sheets',{st_sheets:true}]]),
  label('lemonade'),
  st('collect',{keys:['lemons','jug'],objective:'Lemons from the neighbour\'s step, the big jug from under the sink',spawn:[{...thing('lemons','groceries',F('parker_house',-15,5),'A bag of lemons'),quest:true},{...thing('jug','lemonade',I('parker_house',2,-3),'The jug for church picnics'),quest:true}]}),
  use('@post_a','Fill his glass','Start at the front gate. They have been out here since six, and nobody has brought them anything',{hold:2,say:`post_a: Miss, I'm supposed to be watching you.
   bonnie: You can watch me pour.
   post_a: ...That's real lemons.`}),
  talk(`post_b: My wife says you're a hussy.
   bonnie: What do you say?
   post_b: I say is there any more ice.`,{with:'post_b',objective:'The next post. He has already got his hat off'}),
  use('@post_c','Fill it to the very top','The one by the hen house is the one who matters. Fill it so full that he has to look at it',{hold:3,say:`post_c: Whoa. Whoa, whoa. Don't move, I'll spill it.
   emma: Drink from the top, son! Tip your head!`}),jump('cross'),
  label('sheets'),
  st('collect',{keys:['ws1','ws2','ws3','ws4'],objective:'Strip every bed in the house, and Mr. Lusby\'s',spawn:['ws1','ws2','ws3','ws4'].map((k,i)=>({...thing(k,'bandage',i<2?I('parker_house',i*3-2,-3):F('parker_house',-14-i,4),['Bonnie\'s sheet, clean','Emma\'s sheet, clean','Mr. Lusby\'s sheet, less clean','Mr. Lusby\'s tablecloth'][i]),quest:true}))}),
  use(B('parker_house',-13,26),'Peg out the first line','Begin by the beans. Hum something',{hold:2,say:`post_c: You wash at this hour, miss?
   bonnie: I've been in jail. I've got catching up to do.`}),
  use(B('parker_house',-7,15),'Peg out the second line','The next line, nearer the house. Something is walking along behind the sheets, and it has a limp',{hold:2,say:`clyde: Bonnie.
   bonnie: I'm not speaking to you. Mind the pegs.`}),
  label('cross'),
  st('escort',{key:'bean_clyde',at:B('parker_house',0,3),timeLimit:50,radius:5,checkpoint:true,music:'tension',objective:'Now. Bring him in by the back step, while they are all looking at something else',failMessage:'Fourteen men have put down fourteen glasses.',onFail:{flags:{st_beans_again:true}},say:`clyde: You look-
   bonnie: Don't say it. Walk.`}),
  ...branch([['st_beans_again',[talk(`post_c: Is that a hat? In them beans?
   emma: It's a scarecrow!
   post_c: It's looking at me, ma'am.
   emma: He's a GOOD one!`),go(B('parker_house',-15,32),'He has gone flat again. Then she will have to go to him. Take the bean basket, and take your time',{onFoot:true,radius:4,say:`bonnie: I'm picking beans, Deputy! We eat them!`})]]]),
  cut('',[shot('parker_house',[7,1.7,10],'@bean_clyde',6,`clyde: I came the first night, too. I lay out there and counted them.
    bonnie: How many?
    clyde: Fourteen.
    bonnie: I counted ceiling boards. I had eight weeks. I got to know them.
    clyde: I'm sorry, Bonnie.
    bonnie: ...Mama's going to hit you with something.
    emma: Hold still, son. It's only the fly swat.`,{fov:36,to:[-2,0,-2]})],{music:'romance',place:[act('bean_clyde',I('parker_house',0,1),'bonnie'),act('bonnie',I('parker_house',1,2),'bean_clyde')]})],
 rewards:{money:0,sympathy:2,fame:1,items:{},unlock:{flags:{st_no_bill:true}}},medals:[{id:'cool',text:'Nobody hurt',test:'noKills'},{id:'unseen',text:'Never seen by a single post',test:'stealth'}],
 news:{headline:'PARKER GIRL NO-BILLED',body:'Bonnie Parker, 21, was released on Friday after eight weeks. Fourteen deputies who had been posted at her mother\'s fence reported nothing seen. Several were commended for remaining awake.'}}),

mission(C,'st_06_stringtown','The Last Dance at Stringtown','5 August 1932','st_05_guitar_strings',{
 blurb:'Hot night, good fiddle, a jar of corn liquor in a dry county. Bonnie is home with her mother. Clyde and Raymond only stop to listen.',
 setup:{hour:20.5,weather:'clear',heat:0,character:'clyde',solo:true,companions:['raymond'],teleport:'stringtown_dance',weapons:{colt45:42}},
 stages:[
  cut('5 August 1932',[
   shot('stringtown_dance',[-18,6,24],'stringtown_dance',5,'',{to:[10,-3,-6],lookUp:2}),
   shot('@raymond',[1.2,1.5,2],'@raymond',5,`raymond: Lanterns, lemonade, and girls who've never been to Dallas. I'm going to be a cattle buyer tonight.
    clyde: You're going to be five minutes.
    raymond: You miss her. It's all over your face like gravy.`,{near:'stringtown_dance',fov:34})],
   {music:'town',spawn:[parked('dance_car','ford_v8_sedan','stringtown_dance',26),ped('dancer','woman_town',F('stringtown_dance',-5,6),{count:3,spread:6,behavior:'wander'}),ped('dancer_m','farmer',F('stringtown_dance',5,8),{count:3,spread:6,behavior:'wander'}),ped('fiddler','farmer',F('stringtown_dance',0,-2),{name:'Fiddler',behavior:'work',essential:true}),ped('vera','woman_town',F('stringtown_dance',3,4),{name:'Vera Lusby',essential:true})]}),
  use('@vera','Ask for a dance','Somebody should dance. It may as well be you',{hold:1}),
  talk(`vera: You dance like you're listening for something.
   clyde: Yes ma'am. It's the band.
   vera: It isn't. What's her name?
   clyde: ...Bonnie.
   vera: Then what in the world are you doing in Oklahoma?`,{with:'vera'}),
  st('minigame',{game:'dice',opts:{stake:2,opponent:'Cattlemen'},objective:'Raymond is losing at dice behind the truck. Win it back'}),
  cut('',[
   shot('@sheriff',[-2,1.6,4],'@sheriff',4,`sheriff: That's a lot of car for two boys with no hats on.`,{near:'stringtown_dance',fov:36,to:[1,0,-1]}),
   shot('@deputy_cobb',[.8,1.5,1.7],'@deputy_cobb',4,`deputy_cobb: Evening. We're not here to spoil anybody's dance. Only you can't drink in the lot, fellas, it's the law, and the ladies' league is counting jars.`,{near:'stringtown_dance',fov:32})],
   {music:'tension',spawn:[ped('sheriff','deputy',R('stringtown_dance',18,3),{name:'Sheriff Orval Maxey',faction:'civilian',essential:true}),ped('deputy_cobb','deputy',R('stringtown_dance',21,2),{name:'Deputy Elias Cobb',faction:'civilian',essential:true})],place:[act('clyde',F('stringtown_dance',2,14),'deputy_cobb'),act('raymond',F('stringtown_dance',5,14),'sheriff')]}),
  pick('Raymond has a hand inside his jacket. The deputy is smiling. He is about your age.',[
['pour','Pour the jar out on the ground, slowly','pour',{st_poured_jar:true}],
   ['charm','"Evening, officer. Which one of them bakes the pie?"','charm',{st_charmed_cobb:true}],
   ['car','Walk to the car. Now','walk',{st_walked_away:true}]],{timeLimit:20}),
  label('pour'),use(F('stringtown_dance',1,15),'Pour it out','Slowly, where he can see both your hands',{hold:4,say:`deputy_cobb: I appreciate that. It's dry ground, it could use the drink.
   clyde: Raymond. Take your hand out of your coat.`}),jump('said'),
  label('charm'),talk(`deputy_cobb: Well, now. My wife's is the peach. I'm not what you'd call an impartial witness.
   clyde: Then I'll have the peach. Raymond. What'll you have? ...Raymond?`),jump('said'),
  label('walk'),go(R('stringtown_dance',24),'Walk. Do not run. Raymond will follow if you do not look back',{onFoot:true,radius:5,say:`clyde: Nice night. We were just leaving.
   deputy_cobb: Mind how you go, then. There's a bad culvert past the bend.
   clyde: Raymond. Come ON.`}),
  label('said'),
  cut('',[
   shot('@deputy_cobb',[.6,1.5,1.4],'@deputy_cobb',4,`deputy_cobb: There. That's all it-`,{near:'stringtown_dance',fov:28}),
   shot('stringtown_dance',[-9,1.4,16],'@raymond',4,`raymond: They KNOW us! They know the car!
    clyde: Raymond, NO!`,{fov:34}),
   shot('@fiddler',[2,1.5,3],'@fiddler',4,'',{near:'stringtown_dance',fov:30})],{music:null,flash:'gunshot',place:[act('deputy_cobb',R('stringtown_dance',21,2),null,'die_back'),act('sheriff',R('stringtown_dance',16,4),null,'crawl')]}),
  st('enter',{vehicle:'dance_car',objective:'The music has stopped. Get to the car',timeLimit:60,heat:3,music:'shootout'}),
  go(R('stringtown_dance',80),'Drive!',{inVehicle:true,timeLimit:60}),
  cut('',[shot('@dance_car',[-4,2,-6],'@dance_car',3,`clyde: Culvert! Hold on-`,{to:[1,-.6,2]})],{flash:'crash'}),
  st('lose',{key:'hunter_0',distance:110,objective:'The car is dead in a ditch. Go on foot through the brush',checkpoint:true,spawn:[ped('hunter','farmer',R('stringtown_dance',30),{name:'Armed citizen',count:4,spread:10,behavior:'hostile',weapon:'shotgun',faction:'civilian'})]}),
  st('hold_up',{key:'motorist',objective:'Stop the car on the highway',spawn:[ped('motorist','man_town',on('stringtown_dance','state_line_store',.42),{name:'Travelling salesman',behavior:'idle'}),carOn('salesman_car','plymouth','stringtown_dance','state_line_store',.45)],say:`motorist: Take it! Take the car, take the samples! It's only brushes!`}),
  st('enter',{vehicle:'salesman_car',objective:'Take the salesman\'s car'}),
  go(R('state_line_store',0),'The telephone is faster than the car. At the line an old man has been rung up, and he is pushing his hay wagon across the road. Be there before it is',{inVehicle:true,music:'chase',timeLimit:62,radius:16,checkpoint:true,onFail:{flags:{st_line_shut:true}},spawn:[ped('hay_man','farmer',R('state_line_store',4,5),{name:'Storekeeper',behavior:'work',essential:true}),carOn('hay_wagon','wagon','state_line_store','stringtown_dance',.04,{locked:true})]}),
  ...branch([['st_line_shut',[talk(`hay_man: That's far enough! I've got a hay wagon and a flat iron!
   raymond: I'll shoot him.
   clyde: You'll sit on your hands. ...Mister, which side's soft?
   hay_man: What?
   clyde: Your ditch. Which side's soft?
   hay_man: The left- now, don't you-`,{with:'hay_man'}),st('race',{checkpoints:[R('state_line_store',-20,14),R('state_line_store',-55,16),R('state_line_store',-90)],laps:1,rivals:[],inVehicle:true,timeLimit:60,objective:'Round him by the right-hand ditch, through his melons, and back up onto the road'})]]],[talk(`hay_man: STOP! In the name of the- of the telephone company!
   clyde: Heads down.`)]),
  talk(`raymond: He was reaching.
   clyde: He was reaching for his hat.
   raymond: You don't know that!
   clyde: No. I'll be not knowing it a good while.`,{music:'sorrow'}),
  cut('West Dallas',[
   shot('parker_house',[5,1.6,8],'parker_house',4,`Radio announcer: ...a deputy sheriff, father of three, dead at a country dance. Officers seek Clyde Barrow, twenty-two, of West Dallas...`,{to:[-2,0,-2]}),
   shot('@emma',[-.8,1.5,1.6],'@bonnie',4,`emma: Turn that off, baby. Bonnie. You could marry a man who sells brushes.`,{near:'parker_house',fov:32})],
   {teleport:'parker_house',swap:'bonnie',spawn:[who('emma','Emma Parker','woman_town',I('parker_house',1,1),'emma_parker')]}),
  swap('bonnie'),
  st('collect',{keys:['case','pad'],objective:'Pack',music:'sorrow',checkpoint:true,spawn:[thing('case','satchel',I('parker_house',-3,-2),'Small brown suitcase'),thing('pad','typewriter',I('parker_house',3,-2),'Notebook and pencils')]}),
  pick('Emma is standing in the doorway in her nightdress.',[
   ['lie','"I\'ve got a job in Houston, Mama. Selling cosmetics."','',{st_lied_emma:true}],
   ['truth','"He\'s going to die, Mama. I don\'t want him to do it by himself."','',{st_told_emma:true}]]),
  go(F('parker_house',4,14),'Go out to the car',{onFoot:true}),
  cut('',[shot('@clyde',[1.2,1.5,2.2],'@clyde',5,`clyde: You heard, then. You ought to go back in. I mean it. I'd think no less.
    bonnie: Move over.
    clyde: Bonnie. There's no wedding cake in this.
    bonnie: I know what's in it. Move over.`,{near:'parker_house',fov:32}),
   shot('parker_house',[-12,4,20],'@emma',6,`emma: She took the good coat. She never takes the good coat. She thinks she'll need it.`,{to:[-4,3,8],fov:40})],{music:'sorrow',place:[act('clyde',R('parker_house',4,2),'bonnie'),act('emma',F('parker_house',0,1),'bonnie')]})],
 rewards:{money:10,sympathy:-8,fame:15,items:{},unlock:{flags:{st_running:true}}},medals:[{id:'nokill',text:'Fire no fatal shot',test:'noKills'},{id:'swift',text:'Finish in under fifteen minutes',test:'time<900'}],
 news:{headline:'DEPUTY KILLED AT COUNTRY DANCE',body:'Elias Cobb, 31, went to the Stringtown platform on Friday night to ask two young men to put away a fruit jar. He leaves a wife and three children. The fiddler has said he will not play the tune again.'},
 epilogue:'Clyde had not fired first at Grapevine or at Stringtown. It made no difference to the law, and none to the families.'}),
];
