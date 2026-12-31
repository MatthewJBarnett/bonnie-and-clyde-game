// Chapter 1, West Dallas. January 1930 to August 1932.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
const C='1. West Dallas',WAIT=B('west_dallas_store',0,5);
export default [
mission(C,'st_01_hot_chocolate','Hot Chocolate','January 1930',null,{
 blurb:'Bonnie Parker is nineteen and works as a waitress in Dallas. This evening she meets Clyde Barrow.',
 setup:{hour:16.5,weather:'cloudy',heat:0,character:'bonnie',solo:true,disarm:true,teleport:WAIT},
 stages:[
  // The opening: one January afternoon on both sides of the river. Nobody in it knows what is coming, Bonnie least of all: she talks about today.
  // "Bonnie Parker" as a speaker is her voice without a body, heard at the same loudness wherever the camera is. "bonnie" is the woman in the picture.
  // Everything of the first part lies within 230 m of the back of the grocery, where the players wait out of sight: people only exist near players.
  cut('January 1930',[
   shot(on('west_dallas_store','dallas_cafe',.29),[34,9,42],on('west_dallas_store','dallas_cafe',.4),8.5,`Bonnie Parker: This is West Dallas, Texas. It's January 1930.
    Bonnie Parker: My name is Bonnie Parker. I'm nineteen, and I live here with my mother.`,{lookUp:6,to:[-8,2,-6],fov:46}),
   shot('west_dallas_church',[-9,2.4,15],'west_dallas_church',8,`Bonnie Parker: A lot of people here have lost their jobs. On Fridays they line up at the chapel, because the chapel gives out free bread.`,{to:[5,-.4,0],lookUp:1.2,fov:40}),
   shot('barrow_station',[9,2.2,19],'barrow_station',6,`Bonnie Parker: That's the Barrow family's gas station. I walk past it every day, but I've never met them.`,{to:[-3,-.3,-4],lookUp:1.6,fov:40}),
   shot('@clyde_home',[-2.4,1.3,2.6],'@clyde_home',7,`henry_b: Clyde, is this another stolen car?
    clyde: No, Pop. A man is paying me to fix it.`,{near:'barrow_station',fov:36,to:[.6,.1,-.5]}),
   shot('@cumie',[.9,1.5,1.9],'@cumie',7,`cumie: Your brother Buck is already in jail for stealing, Clyde. Please don't end up there too.
    clyde: I won't, Mama.`,{near:'barrow_station',fov:32,to:[-.3,0,-.2]})],
   {music:'town',teleport:WAIT,spawn:[
    ...['man_town','worker','worker','man_town','worker'].map((look,i)=>ped('bread_'+i,look,F('west_dallas_church',-2.6-1.2*i,2.4),{name:'Man in the bread line'})),ped('bread_mother','woman_town',F('west_dallas_church',-1.2,2.4),{name:'Woman in the bread line'}),
    who('cumie','Cumie Barrow','woman_town',F('barrow_station',.6,1.6),'cumie_barrow'),
    who('henry_b','Henry Barrow','worker',F('barrow_station',2.6,6.2),'henry_barrow'),
    ped('clyde_home','clyde',F('barrow_station',-5.5,6.4),{name:'Clyde Barrow',essential:true}),
    car('home_car','ford_model_t',F('barrow_station',-6,9),RH('barrow_station'))],
    place:[act('clyde_home',F('barrow_station',-5.5,6.6),'home_car'),act('cumie',F('barrow_station',.6,1.6),'clyde_home','talk'),act('henry_b',F('barrow_station',2.6,6.2),'clyde_home')]}),
  cut('',[
   shot('dallas_bank',[-8,2,15],'dallas_bank',7,`Bonnie Parker: Across the river is downtown Dallas. The stock market crashed three months ago, and this bank closed soon after.`,{to:[4,-.2,-3],lookUp:2,fov:40}),
   shot('dallas_cafe',[-9,2.2,13],'dallas_cafe',4,`Bonnie Parker: I work here, at Marco's Cafe. I'm a waitress.`,{to:[6,0,-3]}),
   shot('@bonnie',[-.9,1.55,2],'@bonnie',6.5,`Bonnie Parker: My husband left me a year ago, so my mother and I have to live on what I earn.`,{near:'dallas_cafe',fov:34,to:[.4,0,-.4]}),
   shot('@marco',[.3,1.55,2.3],'@marco',4,`marco: Bonnie! The customer by the window is waiting for his coffee.`,{near:'dallas_cafe',fov:36})],
   {teleport:'dallas_cafe',remove:['bread_0','bread_1','bread_2','bread_3','bread_4','bread_mother','cumie','henry_b','clyde_home','home_car'],
    spawn:[ped('bank_man','man_town',F('dallas_bank',-.8,1.6),{name:'Man at the bank',essential:true}),ped('bank_lady','woman_town',F('dallas_bank',.9,2),{name:'Woman at the bank',essential:true}),
     who('marco','Marco Bellini','man_town',I('dallas_cafe',-2,-3),'marco_bellini',{behavior:'work'}),who('dunning','Sgt. Walt Dunning','deputy',I('dallas_cafe',3,2),'walt_dunning',{behavior:'sit',faction:'civilian'}),ped('laidoff','worker',I('dallas_cafe',-3,3),{name:'Man by the window',behavior:'sit',essential:true}),thing('pot','coffee',I('dallas_cafe',-1,-2),'Coffee pot')],
    place:[act('bonnie',I('dallas_cafe',0,-1),'marco','talk'),act('bank_man',F('dallas_bank',-.8,1.6),I('dallas_bank',0,0)),act('bank_lady',F('dallas_bank',.9,2),I('dallas_bank',0,0))]}),
  // From here on somebody who fails, or opens a saved game, does not see the opening again.
  st('collect',{checkpoint:true,remove:['bank_man','bank_lady'],keys:['pot','plate'],objective:'Pick up the coffee pot and clear all the plates before Marco has counted to sixty',timeLimit:60,onFail:{flags:{st_slow_plates:true}},onDone:{opinions:{marco_bellini:4}},
   spawn:[{...thing('plate','blue_plate',I('dallas_cafe',0,1),'Somebody\'s lunch'),count:5,spread:5,quest:true}],say:`marco: Bonnie, the tables are full of dirty plates! I want them cleared in one minute!
   bonnie: I'm going as fast as I can, Marco!`}),
  ...branch([['st_slow_plates',talk(`marco: That took too long, Bonnie. Table two has walked out without paying.`)]]),
  use('@laidoff','Pour his coffee','Take coffee to the man at the window table',{hold:1.2,say:`marco: That man has no money and nowhere to go, Bonnie. Give him some coffee. I won't charge him for it.
   laidoff: Thank you, miss. I came here on a freight train to look for work, but nobody is hiring. I'll remember that you were kind to me.`}),
  pick('The man at the window has hidden a slice of pie in his coat because he cannot pay for it. Sergeant Dunning, the policeman, has noticed.',[
   ['pay','"I bought him that pie, Sergeant."','paid_pie',{st_kind_waitress:true},{money:-0.15,sympathy:2}],
   ['spill','Spill coffee on the sergeant, so that the man can run away','spilled',{st_kind_waitress:true,st_spilled_coffee:true},{sympathy:2}],
   ['write','Say nothing, and write about it on your order pad','wrote',{st_order_pad:true},{sympathy:-1}]]),
  label('paid_pie'),use('@dunning','Pour the sergeant\'s coffee','Take Sergeant Dunning his coffee',{hold:1.2,say:`dunning: That was good of you, Miss Parker. I know that you don't earn much.
   bonnie: He was hungry, Sergeant.
   dunning: Please go home before dark tonight. Two girls were robbed on the bridge this week.`}),jump('shift'),
  label('spilled'),use('@dunning','Help him dry off','Say sorry to Sergeant Dunning',{hold:3,say:`bonnie: I'm so sorry, Sergeant. The pot slipped.
   dunning: I think you did that so he could get away, Miss Parker. I won't arrest anybody over a slice of pie.
    dunning: But go home before dark. Two girls were robbed on the bridge this week.`}),jump('shift'),
  label('wrote'),talk(`dunning: Put the pie back on the plate, please, and come outside with me.
   laidoff: She saw me take it, and she didn't warn me.
   bonnie: I'm sorry.
   dunning: Go home before dark, Miss Parker. Two girls were robbed on the bridge this week.`),
  label('shift'),
  st('enter',{vehicle:'nells_ford',objective:'Marco has lent you his car. Drive home to West Dallas',spawn:[parked('nells_ford','ford_model_t','dallas_cafe',18)],say:`bonnie: I'm going to my friend Nell's grocery store. She broke her arm, so I help her in the evenings.`}),
  go('west_dallas_store','Cross the bridge to Nell\'s store, Eagle Ford Grocery',{inVehicle:true,checkpoint:true,failIf:[{vehicleDestroyed:'nells_ford'}],say:`bonnie: If I had some money, I'd move out of West Dallas. I'd rent an apartment downtown, on the top floor, with a telephone.`}),
  cut('',[
   shot('west_dallas_store',[6,1.7,8],'west_dallas_store',4,`nell: Come in, Bonnie! Watch out for the bucket. The roof leaks when it rains.`,{to:[-3,0,-2]}),
   shot('@nell',[-1,1.5,1.8],'@nell',4,`nell: My cousin is coming tonight with some friends, and I can't cook with a broken arm. Can you make them something hot?
    bonnie: Of course. I'll make hot chocolate.`,{near:'west_dallas_store',fov:34})],
   {spawn:[who('nell','Nell Ortega','woman_town',I('west_dallas_store',2,-2),'nell_ortega'),thing('milk','buttermilk',F('west_dallas_store',-4,2),'Milk crate'),thing('sugar','groceries',I('west_dallas_store',-3,1),'Sugar and cocoa')]}),
  st('collect',{keys:['milk','sugar'],objective:'Find the milk, and the sugar and cocoa'}),
  use(I('west_dallas_store',0,-3),'Stir the chocolate','Make hot chocolate on Nell\'s stove',{hold:3,music:'romance'}),
  cut('Clyde Chestnut Barrow',[
   shot('@bonnie',[.9,1.5,1.6],'@bonnie',4,`bonnie: Hello. Are you Nell's cousin?`,{near:'west_dallas_store',fov:34}),
   shot('@clyde',[-.4,1.55,2.1],'@clyde',4,`clyde: No, I'm a friend of his. My name is Clyde Barrow. He told me to come in and get warm.`,{near:'west_dallas_store',fov:32,to:[0,0,-.4]}),
   shot('@bonnie',[-.5,1.55,1.3],'@bonnie',3.5,'',{near:'west_dallas_store',fov:28,to:[0,0,-.2]})],
   {spawn:[ped('clyde_guest','clyde',I('west_dallas_store',-2,2),{name:'Clyde Barrow',essential:true})],place:[act('bonnie',I('west_dallas_store',0,-3),'clyde_guest'),act('clyde_guest',I('west_dallas_store',-1,0),'bonnie')]}),
  pick('What does Bonnie say to him?',[
   ['tease','"Then come in and shut the door. You\'re letting the heat out."','',{st_first_word:'tease',st_first_tease:true}],
   ['ask','"What do you do for a living, Clyde?"','',{st_first_word:'ask',st_first_ask:true}],
   ['cup','Say nothing, and give him a cup of hot chocolate','',{st_first_word:'cup',st_first_cup:true}]]),
  talk(`clyde: This is very good. Do you work here?
   bonnie: Only in the evenings, to help Nell. In the daytime I'm a waitress at Marco's Cafe. I'm Bonnie Parker.
   clyde: I repair cars. I have one outside. Would you like to go for a drive?
   bonnie: I'd love to. I never get to go anywhere.`),
  st('enter',{vehicle:'clyde_car',objective:'Go for a drive with Clyde',onDone:{},spawn:[parked('clyde_car','ford_model_a','west_dallas_store',-20)],say:`clyde: Would you like to drive? I'll show you how the gears work.`}),
  st('race',{checkpoints:way('west_dallas_store','cement_works',[.2,.35,.5]),laps:1,rivals:[],timeLimit:200,objective:'Follow the road along the river before it gets dark',music:'romance',failIf:[{vehicleDestroyed:'clyde_car'}],say:`clyde: Press the pedal down slowly. That's right. You're good at this.
   bonnie: It's a lovely car. Have you had it long?
   clyde: No. Only since this afternoon.`}),
  pick('A police car is behind you, with its light on. Bonnie asks, "Clyde, did you steal this car?" Clyde does not answer.',[
   ['floor','"Hold on, I\'m going to outrun them."','floor',{st_first_chase:true}],
   ['stop','Pull over','stop',{st_pulled_over:true}]],{music:'tension',checkpoint:true}),
  label('floor'),st('lose',{key:'levee_law',distance:150,objective:'Get away from the police car',music:'chase',spawn:[who('dunning','Pull over and talk to the policeman','deputy',on('west_dallas_store','cement_works',.36),'walt_dunning',{behavior:'drive',faction:'police'}),carOn('levee_law','ford_police','west_dallas_store','cement_works',.36,{driver:'dunning'})],failIf:[{vehicleDestroyed:'clyde_car'}],say:`clyde: Turn the wheel the way we're sliding!
   bonnie: I'm trying! I've only been driving for ten minutes!`}),jump('top'),
  label('stop'),talk(`dunning: Miss Parker. I asked you to go home before dark.
   bonnie: I'm on my way home, Sergeant.
   dunning: Somebody on Swiss Avenue called us. His Model A was stolen this afternoon, and it looks just like this one.
    dunning: If it's back in his driveway by midnight, I won't look for the thief.
   clyde: Yes, sir.
   dunning: Miss Parker, I hope you know who you're driving with.`,{with:'dunning',spawn:[who('dunning','Sgt. Walt Dunning','deputy',on('west_dallas_store','cement_works',.52),'walt_dunning',{faction:'civilian'}),carOn('levee_law2','ford_police','west_dallas_store','cement_works',.48,{locked:true})]}),
  label('top'),go('cement_works','Drive up to the top of the cement works, where you can see the whole city',{inVehicle:true,music:'romance'}),
  cut('',[
   shot('cement_works',[14,5,22],'cement_works',5,`clyde: You can see all of downtown Dallas from here. I come up here when I want to be alone.`,{to:[-5,0,-2]}),
   shot('@bonnie',[1.4,1.4,1.4],'@clyde_guest',5,`bonnie: I'd like to live over there, in an apartment on the top floor, with a telephone.
    clyde: I'd like to have my own garage. Then I could repair cars and work for myself.
    bonnie: Then you should do that, Clyde, and stop stealing them.`,{near:'cement_works',fov:34})]),
  pick('Clyde has not said that he stole the car, but Bonnie knows it now.',[
['press','"You stole this car. We\'re going to take it back, tonight."','back',{st_took_car_back:true}],
   ['shrug','"I don\'t want to know about the car. But I\'d like to see you again."','weeks',{st_looked_away:true}]]),
  label('back'),st('sneak',{at:R('dallas_mansion',14,4),inVehicle:true,radius:9,detectors:['owner'],objective:'Put the car back in the driveway on Swiss Avenue without the owner stopping you. He is sitting on his porch',checkpoint:true,music:'tension',failIf:[{detected:true}],onFail:{flags:{st_returned_loud:true},heat:1},spawn:[ped('owner','banker',F('dallas_mansion',-3,3),{name:'Man on the porch',behavior:'idle',essential:true})],say:`clyde: I've never brought a car back before.
   bonnie: Turn the lights off, and we'll roll it into the driveway.`}),
  ...branch([['st_returned_loud',[talk(`owner: Hey! That's my car! Are you bringing it back?
   bonnie: Yes! We're sorry! It drives very well!
   clyde: Bonnie, run!`),st('escape',{heatBelow:1,objective:'Get away from Swiss Avenue on foot',music:'chase'})]]],
   [use(R('dallas_mansion',16,5),'Leave thirty cents on the seat','Bonnie wants to pay the owner for the gasoline',{hold:2,say:`clyde: That was all the money I had with me.
   bonnie: It was the right thing to do, Clyde. I'll buy you supper.`})]),
  label('weeks'),
  cut('',[
   shot('parker_house',[8,1.8,12],'parker_house',4,`emma: Bonnie, it's late! Who is that with you?
    bonnie: This is Clyde, Mama. He's a friend of Nell's cousin.
    emma: Then bring him inside. It's too cold to stand in the street.`,{to:[-3,0,-3]}),
   shot('@bonnie',[.5,1.5,1.2],'@clyde_guest',5,`clyde: Could I see you again, Bonnie?
    bonnie: Yes. Come to supper on Sunday. But come on foot, Clyde, not in a stolen car.
    clyde: I promise.`,{near:'parker_house',fov:30,to:[0,0,-.3]})],
   {music:'romance',teleport:F('parker_house',2,10),spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,1),'emma_parker')],place:[act('bonnie',F('parker_house',2,8),'clyde_guest'),act('clyde_guest',F('parker_house',3,9),'bonnie')]})],
 rewards:{money:3,sympathy:2,fame:0,items:{},unlock:{flags:{st_met:true}}},medals:[{id:'intact',text:'Don\'t get hurt',test:'noDamage'},{id:'whole_ford',text:'Bring the cars home in one piece',test:'vehicleHealth>70'}],
 epilogue:'Clyde came to supper every Sunday. The police began to ask Bonnie\'s mother about him.'}),

mission(C,'st_01b_good_cup','The Cup on the Drainer','February 1930','st_01_hot_chocolate',{
 blurb:'The police want to arrest Clyde for stealing cars. Tonight they have found out that he is at Bonnie\'s house.',
 setup:{hour:6.5,weather:'cloudy',heat:0,character:'bonnie',solo:true,disarm:true,teleport:'parker_house'},
 stages:[
  cut('February 1930',[
   shot('parker_house',[8,1.8,12],'parker_house',4,`emma: Clyde fell asleep on my sofa after supper, Bonnie. I didn't have the heart to wake him.`,{to:[-3,0,-3]}),
   shot('@emma',[.8,1.5,1.7],'@emma',4,`emma: But there's a police car at the corner, and it has been there since five o'clock. What do the police want from him?`,{near:'parker_house',fov:34})],
   {music:'tension',spawn:[who('emma','Emma Parker','woman_town',I('parker_house',1,1),'emma_parker'),ped('clyde_guest','clyde',I('parker_house',-2,1),{name:'Clyde Barrow',behavior:'sit',essential:true}),who('teller','Capt. Roy Teller','deputy',R('parker_house',30),'roy_teller',{faction:'civilian'}),ped('detective','deputy',R('parker_house',33),{name:'Detective',faction:'civilian',essential:true}),parked('police_car','ford_police','parker_house',34)],place:[act('bonnie',I('parker_house',2,2),'emma')]}),
  use('@clyde_guest','Shake Clyde awake','Wake Clyde quietly, so that the police do not hear you',{hold:1.2,say:`bonnie: Clyde, wake up. There are two policemen outside in a car.
   clyde: They want me for some cars I stole last year. I'll climb out of the back window.
   emma: No, they would see you. And first take those tools and keys out of my kitchen, or they'll arrest all three of us!`}),
  st('collect',{keys:['gd_iron','gd_key','gd_plate'],timeLimit:55,checkpoint:true,objective:'Clyde has left things here that car thieves use. Hide all three before the police come to the door',onFail:{flags:{st_tools_found:true}},
   spawn:[{...thing('gd_iron','crowbar',I('parker_house',-3,2),'Crowbar, under a sofa cushion'),quest:true},{...thing('gd_key','lockpick',I('parker_house',3,-2),'Three stolen car keys, on a hook'),quest:true},{...thing('gd_plate','spare_plates',B('parker_house',2,3),'Stolen licence plate, at the back gate'),quest:true}],say:`bonnie: Hide them under the hymn books, Mama, and then sit down on top of them.`}),
  go({spawn:'teller'},'The policemen are getting out of the car. Meet them at the road, before they reach the door',{onFoot:true,radius:4,timeLimit:60,onFail:{flags:{st_teller_at_door:true}}}),
  ...branch([['st_teller_at_door',talk(`teller: Good evening, Mrs. Parker. I'm Captain Teller. I'm looking for a car thief called Clyde Barrow.
   emma: There's nobody here but us, Captain.`)]]),
  pick('Captain Teller does not believe her, and walks towards the house.',[
   ['lie','"It\'s true, Captain. Only Mama and I are here."','',{st_lied_teller:true}],
   ['stall','Ask to see his search warrant, and read all of it out loud, to give Clyde time','',{st_read_warrant:true}],
   ['shout','Shout, "Clyde, run!"','',{st_shouted:true}]]),
  ...branch([['st_lied_teller',talk(`teller: Then who do those boots by the sofa belong to, Miss Parker?
   bonnie: They're mine.
   teller: They're a man's boots, miss. Please step aside.`)],['st_read_warrant',talk(`bonnie: "The officer may search the house for stolen property, and for the person of Clyde Barrow..."
   teller: You don't have to read the whole page aloud, miss.
   bonnie: I want to be sure that you're allowed to come in.`)]],[talk(`teller: That's strange. He could have run, but he's standing in the kitchen and washing his cup.`)]),
  ...branch([['st_tools_found',talk(`teller: Mrs. Parker, please stand up. Why is there a crowbar under your cushion?
   emma: I use it for the stove.
   teller: You have a gas stove, Mrs. Parker.`)],['st_took_car_back',talk(`teller: Last month somebody stole a Model A on Swiss Avenue, and then brought it back. Was that you, Clyde?`)]]),
  cut('',[
   shot('parker_house',[-7,1.6,9],'@clyde_guest',4,`teller: Clyde Barrow, you're under arrest for stealing cars. Three towns want you, and Waco wants you first.
    clyde: Don't worry about me, Bonnie. They'll only keep me for a few months.`,{to:[2,0,-1]}),
   shot('@bonnie',[.5,1.5,1.2],'@bonnie',5,`emma: Come inside, Bonnie. It's cold, and there's nothing more you can do tonight.
    bonnie: He could have climbed out of the window, Mama. He stayed so that you wouldn't get into trouble.`,{near:'parker_house',fov:28,to:[0,0,-.3]}),
   shot('@police_car',[-6,1.5,-8],'@police_car',4,'',{to:[0,3,-4]})],
   {music:'sorrow',place:[act('clyde_guest',F('parker_house',1,7),'teller','hands_up'),act('bonnie',F('parker_house',0,1),'clyde_guest')]}),
  use(I('parker_house',2,-2),'Put Clyde\'s cup away','Go inside',{hold:2})],
 rewards:{money:0,sympathy:1,fame:0,items:{},unlock:{flags:{st_first_arrest:true}}},medals:[{id:'gentle',text:'Nobody hurt',test:'noKills'}],
 epilogue:'Clyde was taken to the jail in Waco to stand trial for stealing cars. Bonnie visited him every day.'}),

mission(C,'st_02_borrowed_pistol','The Borrowed Pistol','March 1930','st_01b_good_cup',{
 blurb:'Clyde has been sentenced to two years. He asks Bonnie to bring a pistol into the jail, so that he can escape.',
 setup:{hour:17,weather:'rain',heat:0,character:'bonnie',solo:true,disarm:true,teleport:'dallas_court'},
 stages:[
  cut('March 1930',[
   shot('dallas_court',[-14,7,24],'dallas_court',4,'',{to:[8,-3,-6],lookUp:6}),
   shot('@jailed',[.6,1.5,1.7],'@jailed',5,`clyde: The judge gave me two years for the cars, Bonnie. And when I've done those, two other towns want to put me on trial.
    bonnie: I'll wait for you, Clyde. Two years isn't so long.
    clyde: I can't stay in here for two years. I know a house on Swiss Avenue where there's a pistol in a drawer.
    clyde: The owner works at night. I've drawn you a map.`,{near:'dallas_court',fov:32})],
   {music:'sorrow',spawn:[ped('jailed','clyde',I('dallas_court',6,-5),{name:'Clyde Barrow',essential:true}),ped('turnkey','guard',I('dallas_court',2,0),{name:'Turnkey Aldous',behavior:'guard',faction:'civilian',essential:true})],place:[act('bonnie',I('dallas_court',4,-4),'jailed')]}),
  pick('Clyde wants you to steal the pistol and bring it to him. He passes you the map.',[
   ['yes','"I\'ll do it."','',{st_gun_willing:true}],
   ['angry','"They could shoot you, Clyde. I don\'t want to do this."','',{st_gun_angry:true}]]),
  go('dallas_mansion','Follow Clyde\'s map to the house on Swiss Avenue. The key is under a flowerpot',{}),
  st('collect',{keys:['pot_key'],objective:'There are nine flowerpots. Find the one with the key',spawn:[{...thing('pot_key','skeleton_keys',F('dallas_mansion',2.5,1),'The key'),quest:true}]}),
  st('sneak',{at:I('dallas_mansion',-3,-3),detectors:['housekeeper'],objective:'Get to the study without the housekeeper seeing you',checkpoint:true,spawn:[ped('housekeeper','woman_town',I('dallas_mansion',4,1),{name:'Housekeeper',behavior:'wander',essential:true}),thing('pistol','revolver',I('dallas_mansion',-4,-4),'Pistol in a sock drawer')],failIf:[{detected:true}]}),
  st('collect',{keys:['pistol'],objective:'Find the pistol in the drawer'}),
  st('sneak',{at:F('dallas_mansion',10,16),detectors:['housekeeper'],objective:'Leave the house without being seen',failIf:[{detected:true}]}),
  pick('The guards search every visitor. How will you hide the pistol?',[
   ['belt','Wear two belts under your dress, with the pistol between them','',{st_gun_belt:true}],
   ['pie','Bake it into one of your mother\'s pecan pies','',{st_gun_pie:true}]]),
  go(F('dallas_court',0,4),'Drive back to the jail before visiting time ends',{timeLimit:300,checkpoint:true}),
  jump('pie','st_gun_pie'),
  talk(`turnkey: Lift your arms, please, miss. Why are you shaking?
   bonnie: I'm cold. I walked here in the rain.
   turnkey: All right. You can go in.`,{with:'turnkey'}),jump('inside'),
  label('pie'),talk(`turnkey: That smells good. What kind of pie is it?
   bonnie: It's pecan. It's for Clyde Barrow. Would you like a slice, from this side?
   turnkey: Thank you, miss. That's very kind of you.`,{with:'turnkey'}),
  label('inside'),
  use('@jailed','Pass it through the mesh','Give Clyde the pistol',{hold:2,music:'tension'}),
  cut('The evening shift',[shot('@jailed',[1.5,1.7,2],'@jailed',4,`clyde: Mr. Aldous! My cellmate is sick! He needs a doctor!`,{near:'dallas_court',fov:36,to:[0,0,-.5]}),
   shot('dallas_court',[0,12,26],'dallas_court',3,'',{lookUp:4,to:[0,-4,0]})],{swap:'clyde'}),
  swap('clyde',{objective:'Point the pistol at Mr. Aldous, the guard'}),
  st('hold_up',{key:'turnkey',objective:'Mr. Aldous has the keys on his belt. Make him give them to you, and do not hurt him',teleport:I('dallas_court',6,-5),checkpoint:true,failIf:[{dead:'turnkey'}]}),
  ...branch([['st_gun_pie',talk(`turnkey: The pistol was in the pie! I ate a slice of it, and I didn't notice!
   clyde: I don't want to hurt you, Mr. Aldous. Just give me the keys.`)]],[talk(`turnkey: Your girl was shaking when I searched her. I should have known that she was hiding a gun.
   clyde: I don't want to hurt you, Mr. Aldous. Just give me the keys.`)]),
  st('sneak',{at:B('dallas_court',4,8),detectors:['night_guard_0','night_guard_1'],objective:'Leave through the back of the jail, past the guards',spawn:[ped('night_guard','guard',I('dallas_court',-4,3),{behavior:'guard',count:2,spread:9})],failIf:[{kills:1}]}),
  st('steal',{vehicle:'green_ford',objective:'Steal the green Ford in the side street',spawn:[parked('green_ford','ford_model_a','dallas_court',45,{color:0x2f4a38,locked:false})],onDone:{places:{dallas_court:{guarded:true}}}}),
  st('race',{checkpoints:[R('dallas_cafe',0),R('dallas_bank',0),R('dallas_police',0),R('dallas_court',-15)],laps:1,rivals:[],timeLimit:130,inVehicle:true,objective:'You have not seen Dallas for months and you do not know the way. Drive out of downtown',heat:1,music:'chase',checkpoint:true,say:`Cellmate: We need to get to the freight yard and jump on a train! Turn left!
   clyde: I don't know this street. I thought the yard was the other way.
   Cellmate: There's a policeman! Wave at him, so that he thinks we're nobody.
   clyde: He waved back. But I think we've driven in a circle.`}),
  pick('You have. The jail is in front of you again, and the same policeman is looking at you.',[
   ['drive','Wave again, and drive past him','by_car',{st_waved_thrice:true}],
   ['walk','Leave the car, and walk away in the rain','by_foot',{st_walked_out:true}]]),
  label('by_car'),st('lose',{key:'waver_car',distance:160,objective:'The policeman has recognised you. Get away from him',heat:2,spawn:[parked('waver_car','ford_police','dallas_court',-40,{driver:'waver'}),ped('waver','deputy',R('dallas_court',-42,4),{name:'The same policeman',behavior:'drive',faction:'police'})]}),
  jump('yard'),
  label('by_foot'),st('sneak',{at:F('dallas_station',6,20),onFoot:true,radius:9,detectors:['waver2','beat_a','beat_b'],objective:'Walk to the freight yard. If you run, people will look at you',failIf:[{detected:true}],onFail:{heat:2},spawn:[ped('waver2','deputy',R('dallas_court',-22,5),{name:'The same policeman',behavior:'wander',faction:'civilian'}),ped('beat_a','deputy',R('dallas_paper',0,4),{name:'Patrolman',behavior:'wander',faction:'civilian'}),ped('beat_b','deputy',R('dallas_station',-30,4),{name:'Railway policeman',behavior:'guard',faction:'civilian'})]}),
  label('yard'),
  go(R('dallas_station',-10),'Go to the freight yard behind the train station'),
  go(F('dallas_station',18,30),'The freight train to the north is leaving. Run beside it and jump on',{onFoot:true,radius:9,timeLimit:70,train:{roll:['dallas_station','stringtown_dance']},music:'chase',checkpoint:true,onFail:{flags:{st_missed_freight:true}},say:`Cellmate: There's a cow in this wagon!
   clyde: It doesn't matter! Climb in!`}),
  ...branch([['st_missed_freight',talk(`Cellmate: We've missed the train, Clyde. What do we do now?
   clyde: We'll hide here. There's another one at midnight.`)]],[talk(`clyde: This train goes north. Nobody knows us in Ohio.
   Cellmate: Then let's stay in Ohio.`)]),
  cut('',[
   shot('dallas_station',[-16,3,22],'dallas_station',4,'',{to:[10,0,0]}),
   shot('@bonnie',[.6,1.5,1.4],'@bonnie',6,`emma: Bonnie, why are you sitting outside in the rain?
    bonnie: I'm listening to the train, Mama. The radio says that Clyde has escaped.
    emma: Did you have something to do with it?
    bonnie: Yes, Mama. He might be on that train.`,{near:'parker_house',fov:30,to:[0,0,-.3]})],{music:'sorrow',swap:'bonnie',teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,1),'emma_parker')],place:[act('bonnie',F('parker_house',1,2),null,'sit')]})],
 rewards:{money:0,sympathy:0,fame:3,items:{lockpick:1},unlock:{flags:{st_broke_jail:true}}},medals:[{id:'ghost',text:'Never be seen',test:'stealth'},{id:'gentle',text:'Kill nobody',test:'noKills'}],
 news:{headline:'BABY DUMBBELLS CAUGHT',body:'Three men who escaped from jail in Texas were caught in Ohio. Nobody was hurt. On the night of the escape they drove past the same policeman three times and waved to him.'},
 epilogue:'Clyde was free for one week. Then he was sentenced to fourteen years at Eastham Prison Farm, the hardest prison in Texas.'}),

mission(C,'st_03_two_toes_short','Two Toes Short','1 March 1932','st_02_borrowed_pistol',{
 blurb:'Two years later Clyde has been let out of prison early. He wants to earn an honest living, but Captain Teller will not leave him alone.',
 setup:{hour:15,weather:'clear',heat:0,character:'clyde',teleport:'barrow_station'},
 stages:[
  cut('1 March 1932',[
   shot('barrow_station',[-18,3,26],'barrow_station',5,`cumie: You've been home from prison for four weeks, Clyde, and I still wake up afraid that you're not here.
    henry_b: I didn't recognise you when you came up the road. You were so thin, and you had a walking stick.`,{to:[8,0,-8]}),
   shot('@clyde',[1,1.5,2.2],'@clyde',4,`cumie: They cut off two of his toes in there, with an axe.
    clyde: I asked another prisoner to do that, Mama.
    clyde: The guards worked us half to death in the cotton fields, and I had to get out of them. Six days later they let me go anyway.`,{near:'barrow_station',fov:33}),
   shot('@bonnie',[-3,1.6,5],'@bonnie',5,`bonnie: You wrote that I shouldn't wait for you. I waited anyway.
    clyde: I'm glad you did, Bonnie.
    bonnie: And now you have a job. Go on, or you'll be late.`,{near:'barrow_station',fov:36,to:[1,0,-2]})],
   {music:'romance',spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',2,2),'cumie_barrow'),who('henry_b','Henry Barrow','farmer',F('barrow_station',-2,2),'henry_barrow')],place:[act('clyde',F('barrow_station',0,6),'cumie'),act('bonnie',F('barrow_station',5,8),'clyde')]}),
  use(F('barrow_station',-5,7),'Pump the gas','Help your father with a customer',{hold:2,spawn:[car('customer','chevrolet_confederate',R('barrow_station',6,3),RH('barrow_station',6))],say:`henry_b: Fill his tank, please, Clyde. Then you should go to work.`}),
  st('enter',{vehicle:'glass_truck',objective:'You have a job with a glass company. Drive a load of window glass to the garage on Commerce Street',spawn:[parked('glass_truck','truck_flatbed','barrow_station',-18)],say:`bonnie: I'll ride along with you. I like seeing you in work clothes.
   clyde: Mr. Brandt pays me every Friday. I've never had that before.`}),
  go(on('barrow_station','dallas_garage',.48),'Drive the glass across the bridge. Slowly, so that it does not break',{inVehicle:true,checkpoint:true,failIf:[{vehicleDestroyed:'glass_truck'}],say:`bonnie: What was prison like, Clyde? You never talk about it.
   clyde: They beat us, and they made us work until men fell down. I'd rather not say any more.
   clyde: I'll never go back there, Bonnie. I'd rather die.`,spawn:[who('teller','Capt. Roy Teller','deputy',on('barrow_station','dallas_garage',.5),'roy_teller',{faction:'civilian'}),carOn('teller_car','ford_police','barrow_station','dallas_garage',.52,{locked:true})]}),
  talk(`teller: Clyde Barrow. I arrested you two years ago, and I still think you're a thief.
   teller: You need this job, don't you? Give me five dollars every week, and I won't tell your boss that I'm watching you.`,{with:'teller'}),
  pick('Captain Teller wants a bribe. He has taken out his knife, and he is holding the rope that keeps the glass on the truck.',[
   ['pay','Pay him five dollars, which is a week\'s wages','paid',{st_teller_paid:true},{money:-5,opinions:{roy_teller:4}}],
   ['refuse','Refuse, and drive away before he cuts the rope','loose',{st_teller_refused:true},{sympathy:2,opinions:{roy_teller:-6}}]]),
  label('loose'),st('deliver',{vehicle:'glass_truck',at:R('dallas_garage',0,3),timeLimit:100,heat:1,music:'chase',objective:'He has cut the rope, and the glass is coming loose. Drive to Commerce Street, and turn gently',failIf:[{vehicleDestroyed:'glass_truck'}],onDone:{opinions:{otto_brandt:6}},onFail:{flags:{st_glass_broken:true},opinions:{otto_brandt:-2}},say:`teller: Stop that truck!
   bonnie: The glass is sliding off, Clyde!
   clyde: Climb in the back and hold it!
   bonnie: I'm holding it! Don't turn so fast!`}),jump('arrive'),
  label('paid'),talk(`teller: That's a good boy. I'll be back for the next five dollars on Friday.`),
  st('deliver',{vehicle:'glass_truck',at:R('dallas_garage',0,3),objective:'Take the glass on to Commerce Street'}),
  label('arrive'),
  cut('',[
   shot('dallas_garage',[7,1.8,10],'dallas_garage',4,`foreman: You're the best worker I've had, Clyde. That's why I hate to tell you this.`,{to:[-2,0,-2]}),
   shot('@foreman',[-.8,1.5,1.7],'@foreman',5,`foreman: Captain Teller's men have been here three times this week.
    foreman: They stand outside and scare my customers away. I have nine workers to pay, so I have to let you go.
    clyde: But I haven't done anything wrong, Mr. Brandt.
    foreman: I know that, and I'm sorry.`,{near:'dallas_garage',fov:32})],
   {music:'tension',spawn:[who('foreman','Otto Brandt','worker',F('dallas_garage',1,3),'otto_brandt'),who('teller','Capt. Roy Teller','deputy',R('dallas_garage',-24,5),'roy_teller',{faction:'civilian'})]}),
  ...branch([['st_glass_broken',talk(`foreman: And four panes are broken. I won't make you pay for them, but I can't keep you.`)]]),
  go('dallas_jazz','You have lost your job. Walk past Teller\'s men, and meet Bonnie at the Jazz Hall',{music:'speakeasy',checkpoint:true}),
  st('minigame',{game:'sax',opts:{song:'levee_blues',difficulty:1},objective:'The band needs a saxophone player tonight. Play with them',spawn:[who('lila','Lila Fontaine','woman_town',I('dallas_jazz',0,-3),'lila_fontaine')],say:`lila: Our saxophone player is sick. Can you really play that thing?`}),
  cut('',[
   shot('@bonnie',[1.1,1.5,1.7],'@clyde',5,`bonnie: You were good, Clyde! You could be a musician.
    clyde: They only pay four dollars a night, and they only need me when somebody is sick.
    clyde: I lost my job today, Bonnie. Teller made Mr. Brandt fire me.`,{near:'dallas_jazz',fov:32}),
   shot('@clyde',[-.8,1.5,1.4],'@clyde',6,`clyde: There's a new Ford parked outside. It's the first one with eight cylinders.
    bonnie: Please don't steal it, Clyde.
    clyde: I only want to hear the engine.`,{near:'dallas_jazz',fov:30,to:[0,0,-.3]})],{music:'romance'}),
  st('minigame',{game:'hotwire',opts:{difficulty:1},objective:'Start the engine',spawn:[parked('v8','ford_v8_b400','dallas_jazz',14,{locked:true})]}),
  st('steal',{vehicle:'v8',objective:'Take the Ford'}),
  st('race',{checkpoints:way('dallas_jazz','love_field',[.2,.4,.6,.8,.97]),laps:1,rivals:['motorcycle'],timeLimit:170,objective:'Drive the Ford as fast as it will go on the airfield road. A policeman on a motorcycle has come up beside you, because he wants to see the new car',music:'chase',failIf:[{vehicleDestroyed:'v8'}],onFail:{flags:{st_cop_won:true}},say:`bonnie: You're smiling! I haven't seen you smile since you came home!
   Motorcycle officer: IS THAT THE NEW FORD?
   clyde: YES, SIR!
   Motorcycle officer: HOW FAST DOES IT GO?`}),
  ...branch([['st_cop_won',talk(`Motorcycle officer: Is that as fast as it goes? I thought it would be faster.
   clyde: I didn't want to frighten the lady.
   Motorcycle officer: Is it your car, son?
   clyde: No, sir. I'm trying it out before I buy one.
   Motorcycle officer: Then take care of it, and slow down near the school.`)]],[talk(`clyde: He couldn't keep up with us! He was going as fast as he could!
   bonnie: He even waved to us.
   clyde: The police don't have a car this fast. In a Ford like this, nobody could catch me.`)]),
  cut('',[shot('love_field',[10,2,14],'@clyde',6,`bonnie: What will you do now, without a job?
    clyde: Nobody will hire me as long as Teller follows me around. I know some men who rob stores.
    clyde: If I do that once or twice, I'll have the money for my own garage.
    bonnie: And after that you'll stop?
    clyde: After that I'll stop. I promise.`,{to:[-4,1,0],fov:38})],{music:'romance'})],
 rewards:{money:8,sympathy:1,fame:4,items:{},unlock:{safehouses:['barrow_station'],flags:{st_v8:true}}},medals:[{id:'glass',text:'Do not damage the truck',test:'vehicleHealth>70'},{id:'quick',text:'Finish in under twelve minutes',test:'time<720'}]}),

mission(C,'st_04_mule_escape','A Pair of Mules','19 April 1932','st_03_two_toes_short',{
 giver:giver('Raymond Hamilton','raymond','barrow_station'),
 blurb:'Clyde wants money for a garage of his own. Raymond Hamilton, a young thief, knows a hardware store that sells guns.',
 setup:{hour:21.5,weather:'cloudy',heat:0,character:'clyde',companions:['raymond'],teleport:'west_dallas_store',weapons:{revolver:24}},
 stages:[
  talk(`raymond: There's a hardware store in Grapevine with a lot of guns in it. The owner is away, and there's only one night watchman.
   clyde: What do we need guns for, Raymond?
   raymond: For the next job. Nobody opens a safe because we ask him nicely.
   bonnie: I'm coming with you.
   clyde: No, Bonnie, it's too dangerous.
   bonnie: Then I'll hold the lamp and stay by the car. But I'm coming.`,{spawn:[parked('job_car','ford_model_a','west_dallas_store',12)]}),
  st('enter',{vehicle:'job_car',objective:'Get in the car'}),
  go(R('grapevine_store',-70),'Drive to Grapevine and stop a little way before the store',{inVehicle:true,checkpoint:true}),
  st('sneak',{at:B('grapevine_store',3,5),detectors:['watchman'],objective:'Reach the back door without the watchman hearing you',spawn:[ped('watchman','farmer',F('grapevine_store',3,1),{name:'Night watchman',behavior:'guard',essential:true})],say:`raymond: I bought these shoes yesterday. If they get dirty, one of you is paying for them.`}),
  st('minigame',{game:'lockpick',opts:{difficulty:2},objective:'Pick the lock of the back door'}),
  cut('',[shot('grapevine_store',[10,3,14],'@watchman',4,`watchman: Hey! Who's there? Thieves! Thieves!`,{to:[-3,0,-3]}),
   shot('grapevine_store',[-4,8,22],'grapevine_store',3,`raymond: Why is that church bell ringing?
    clyde: The watchman is waking up the whole town. Back to the car!`,{lookUp:3})],{music:'chase'}),
  st('lose',{key:'posse_0',distance:90,objective:'The car is stuck in the mud. Run into the fields',heat:1,spawn:[ped('posse','farmer',F('grapevine_store',-6,18),{name:'Townsman',count:4,spread:8,behavior:'hostile',weapon:'bat',faction:'civilian'})],failIf:[{kills:1}],say:`bonnie: My shoes are stuck in the mud, Clyde!
   clyde: Leave them! We have to go!`}),
  st('collect',{keys:['ml_a','ml_b'],objective:'There are mules in the farmer\'s yard. Take two of them',spawn:[prop('hitch','fence',F('grapevine_store',-62,60)),{...thing('ml_a','rope',F('grapevine_store',-62,60),'Halter rope of the first mule'),quest:true},{...thing('ml_b','rope',F('grapevine_store',-56,63),'Halter rope of the second mule'),quest:true}],say:`raymond: I'm not riding a mule! Everybody will laugh at me!
   clyde: They're coming with lanterns, Raymond. Get on the mule or stay here.`}),
  st('race',{checkpoints:way('grapevine_store','red_river_bridge',[.12,.2,.28]),laps:1,rivals:[],onFoot:true,objective:'Ride for the river. The men from the church are following you on foot',music:'chase',checkpoint:true,failIf:[{kills:1}],spawn:[ped('deacons','farmer',on('grapevine_store','red_river_bridge',.02),{name:'Townsman',count:3,spread:6,behavior:'hostile',weapon:'bat',faction:'civilian'})],say:`bonnie: Can't it go any faster?
   clyde: It's a mule, Bonnie! This is as fast as it goes!`}),
  use(on('grapevine_store','red_river_bridge',.29),'Make the mule walk again','Your mule has stopped. Pull it or push it, and keep the men away without hurting them',{hold:8,failIf:[{kills:1}],say:`raymond: It's eating my new shoe!
   clyde: But it's walking again! Hold the other shoe in front of it!
   raymond: It cost me four dollars!
   clyde: I'll buy you new ones! Hold it up!`}),
  st('race',{checkpoints:way('grapevine_store','red_river_bridge',[.38,.46]),laps:1,rivals:[],onFoot:true,timeLimit:110,objective:'The mule is walking. Hold Raymond\'s other shoe in front of its nose',failIf:[{kills:1}],failMessage:'The men with the lanterns have caught up with you.',onDone:{places:{grapevine_store:{guarded:true}}}}),
  cut('',[
   shot('grapevine_road',[-10,2,12],'@bonnie',5,`clyde: They're on both sides of us, and you can't run without shoes. Hide in that ditch, Bonnie. I'll lead them away to the creek.
    bonnie: And what happens to me?
    clyde: I'll come back for you as soon as they're gone.`,{fov:36,to:[2,0,-3]}),
   shot('@bonnie',[.4,1.2,1.3],'@bonnie',4,`bonnie: Please hurry, Clyde.`,{near:'grapevine_road',fov:28})],{music:'sorrow',teleport:'grapevine_road',swap:'bonnie'}),
  swap('bonnie',{checkpoint:true}),
  st('sneak',{at:F('grapevine_road',-14,16),radius:4,onFoot:true,detectors:['lantern_0','lantern_1','lantern_2'],objective:'Crawl along the ditch without being seen',music:'tension',failIf:[{detected:true}],onFail:{flags:{st_ditch_seen:true}},spawn:[ped('lantern','farmer',F('grapevine_road',8,12),{name:'Posse man',count:3,spread:14,behavior:'wander',faction:'civilian',essential:true})]}),
  ...branch([['st_ditch_seen',talk(`lantern_0: Look in the ditch!
   lantern_1: There's a girl down there! She has no shoes on!`)]],[talk(`bonnie: Please, ma'am, don't tell them that I'm here.
   Deacon's wife: They'll be back in a minute with sticks and dogs, child. They'll find you anyway.
   bonnie: I'm waiting for somebody. He said he would come back for me.
   Deacon's wife: If you come out with me now, I'll see that nobody hurts you. Take my shawl, you must be cold.`,{spawn:[ped('d_wife','woman_town',F('grapevine_road',-16,17),{name:'Deacon\'s wife',essential:true})]})]),
  pick('The men are searching the field. If Clyde comes back for you now, they will catch him too.',[
   ['wait','Go with the woman, and hope that Clyde sees it from the field','',{st_looked_back:true}],
   ['call','Shout, "Go home!", as if you were calling a dog, so that Clyde knows he must not come','',{st_called_him_off:true},{sympathy:1}]]),
  ...branch([['st_called_him_off',talk(`lantern_1: Who are you shouting at?
   bonnie: At a dog. It followed me here.`)]],[talk(`lantern_1: What are you doing in this field at night, miss?
   bonnie: I lost my way, sir.`)])],
 rewards:{money:2,sympathy:3,fame:4,items:{},unlock:{flags:{st_mules:true}}},medals:[{id:'nobody',text:'Harm nobody',test:'noKills'},{id:'unscathed',text:'Take no damage',test:'noDamage'}],
 news:{headline:'BANDITS FLEE ON MULES',body:'Burglars were surprised at a store in Grapevine and escaped on two mules, which were found next morning on a church lawn. A young woman was arrested. She has not named the others.'}}),

mission(C,'st_05_guitar_strings','A Set of Guitar Strings','30 April 1932','st_04_mule_escape',{
 giver:giver('Raymond Hamilton','raymond','wd_camp'),
 blurb:'Bonnie is in the county jail. Clyde and Raymond need money. Raymond wants to rob an old couple who have a safe in their store.',
 setup:{hour:18.5,weather:'clear',heat:0,character:'clyde',solo:true,companions:['raymond'],teleport:'wd_camp',weapons:{revolver:18}},
 stages:[
  talk(`raymond: An old couple called Priddy have a store in Grapevine. They keep all their money in a safe, and there's jewelry too.
   clyde: I know Mr. Priddy, Raymond. I've been in his store, and he knows my brother Buck.
   raymond: Then you can't come in with us, or he'll recognise you. You drive the car.
    raymond: Frankie and I will knock after closing time and say that we need guitar strings.
   clyde: I don't want anybody to get hurt.
   raymond: Nobody will get hurt. He's an old man. He'll open the safe, and we'll leave.`,{spawn:[ped('frankie','drifter',F('wd_camp',3,4),{name:'Frankie Clause',essential:true}),parked('wait_car','ford_v8_b400','wd_camp',14)]}),
  st('enter',{vehicle:'wait_car',objective:'Get behind the wheel'}),
  go('grapevine_store','Drive to Grapevine and look at the store before it closes',{checkpoint:true,inVehicle:true}),
  use('@priddy','Buy guitar strings','Go in as a customer and find out where the safe is',{hold:1,spawn:[ped('priddy','man_town',I('grapevine_store',2,-2),{name:'Walter Priddy',behavior:'work',essential:true}),ped('mrs_priddy','woman_town',I('grapevine_store',-2,-3),{name:'Ada May Priddy',behavior:'work',essential:true})]}),
  talk(`priddy: Good afternoon. I know you, you're Buck Barrow's brother. How is he?
   clyde: He's in prison, Mr. Priddy.
   priddy: I'm sorry to hear that. I hope he comes home soon. That's thirty-five cents for the strings, and I'll give you an extra one for nothing.
   mrs_priddy: Walter gives something away to everybody who comes in. That's why we never get rich.`,{with:'priddy'}),
  st('photograph',{at:I('grapevine_store',0,-5),objective:'Look for the safe, the back door and the telephone'}),
  pick('Raymond is waiting at the car. He asks you what you saw.',[
   ['call_off','"Mr. Priddy recognised me. Let\'s rob another store."','',{st_tried_call_off:true}],
   ['go','"The safe is in the back room. Be quick, and don\'t frighten them."','',{st_gave_plan:true}]]),
  talk(`raymond: We've planned this one, and we need the money tonight. He'll never see you if you stay in the car.`),
  go(R('grapevine_store',-35),'Raymond will wait until the Priddys have gone to bed. Park down the road, where you can see their bedroom window',{inVehicle:true,checkpoint:true,music:'tension'}),
  st('wait',{seconds:14,hour:22,objective:'Wait until ten o\'clock and watch the window',say:`clyde: The lamp in the bedroom is on. Mr. Priddy has gone upstairs to bed.
   clyde: Raymond and Frankie are knocking at the door. Now Mr. Priddy is coming down with the lamp.
   clyde: He was kind to me this afternoon. I shouldn't have let Raymond do this.`}),
  pick('A policeman is coming up the street and trying the door of every shop. The Priddys\' store is the fifth.',[
   ['quiet','Do nothing, and hope that he turns round','',{st_sat_still:true}],
   ['horn','Sound the horn once, to warn Raymond and Frankie','',{st_touched_horn:true}],
   ['lead','Drive past him with one headlight off, so that he comes after you','lead',{st_led_constable:true}]],{timeLimit:15,spawn:[ped('nightman','deputy',R('grapevine_store',34,4),{name:'Night constable',behavior:'wander',faction:'civilian',essential:true})]}),
  jump('shot'),
  label('lead'),go(R('grapevine_store',-60),'Drive slowly, so that the policeman follows you',{inVehicle:true,say:`nightman: Stop, please, son. One of your headlights is broken.
   clyde: Is it? Which one, Officer?
   nightman: The left one. Get out, and I'll show you.
   clyde: Thank you, Officer. It's my brother's car. I'll tell him to repair it.`}),
  label('shot'),
  cut('',[shot('grapevine_store',[-13,1.6,20],'grapevine_store',4,'',{lookUp:3,fov:36}),
   shot('@clyde',[1,1.4,1.2],'@clyde',4,`mrs_priddy: Walter!`,{near:'grapevine_store',fov:26,to:[0,0,-.2]})],{music:'sorrow',flash:'gunshot'}),
  pick('There is a shot in the store, and then Mrs. Priddy screams.',[
   ['in','Go in','went_in',{st_went_in:true}],
   ['stay','Stay in the car. Raymond and Frankie will be out in a moment','stayed',{st_stayed_out:true}]]),
  label('went_in'),go(I('grapevine_store',1,0),'Go inside',{onFoot:true}),
  cut('',[shot('@priddy',[1.6,2.2,2],'@priddy',5,`mrs_priddy: You killed him! He was only getting change for you!
    raymond: The gun went off by itself! I didn't mean to shoot him!
    clyde: Get in the car, both of you.`,{near:'grapevine_store',fov:36}),
    shot('@mrs_priddy',[-.6,1.4,1.5],'@mrs_priddy',4,`mrs_priddy: I know you! You were in our store this afternoon. You bought guitar strings from Walter!`,{near:'grapevine_store',fov:28})],{place:[act('priddy',I('grapevine_store',2,-3),null,'die_back')]}),jump('leave'),
  label('stayed'),talk(`raymond: Drive, Clyde! The gun went off by itself! I didn't mean to shoot him!
   clyde: Is Mr. Priddy dead?
   raymond: I think so! Drive!`),
  label('leave'),
  st('sneak',{at:R('grapevine_store',-150),inVehicle:true,radius:14,detectors:['porch_a','porch_b','porch_c'],objective:'Everybody in Grapevine has heard the shot and come outside. Drive through the town slowly, so that nobody suspects you',music:'tension',checkpoint:true,failIf:[{detected:true}],onFail:{heat:3,flags:{st_porches_saw:true}},spawn:[ped('porch_a','man_town',R('grapevine_store',-60,9),{name:'Man in a nightshirt',behavior:'guard',essential:true}),ped('porch_b','woman_town',R('grapevine_store',-95,-9),{name:'Woman with a lamp',behavior:'guard',essential:true}),ped('porch_c','farmer',R('grapevine_store',-125,9),{name:'Volunteer fireman',behavior:'guard',essential:true})],say:`raymond: Why are you driving so slowly?
   clyde: Because they're looking for somebody who's in a hurry. Take your hat off, and look tired.
   Woman with a lamp: Did you hear that shot? Did it come from the Priddys' store?
   clyde: I don't know, ma'am. We've only just arrived.`}),
  ...branch([['st_touched_horn',talk(`raymond: Why did you sound the horn? Mr. Priddy jumped, and I jumped, and the gun went off in my hand!
   clyde: There was a policeman coming! I wanted to warn you!
   raymond: If you had stayed quiet, he would still be alive!`)]]),
  st('deliver',{ped:'frankie',at:R('hoover_camp',0,2),objective:'Take Frankie to the shanty town where he lives',onDone:{places:{grapevine_store:{guarded:true,priceFactor:1.2}}},say:`frankie: We killed a man for forty dollars. I'm never doing this again.
   raymond: And some wedding rings. But there are names inside them, so we can't sell them.
   clyde: What names?
   raymond: I don't know, Clyde! I didn't read them!`}),
  ...branch([['st_kind_waitress',talk(`Man by the fire: You're Clyde, aren't you?
    Man by the fire: Bonnie Parker once gave me coffee at Marco's Cafe, and stopped a policeman from arresting me. I haven't forgotten that.
   Man by the fire: So I'll tell you something. There are police cars waiting for you on the bridge. Go home along the river.`)]],[st('sneak',{at:R('west_dallas_scrap',-20,4),inVehicle:true,radius:10,detectors:['viaduct_a','viaduct_b'],objective:'Drive home to West Dallas. The police are watching the roads',failIf:[{detected:true}],onFail:{flags:{st_river_home:true}},spawn:[ped('viaduct_a','deputy',on('hoover_camp','west_dallas_scrap',.6),{name:'Deputy',behavior:'guard',faction:'civilian'}),ped('viaduct_b','deputy',R('west_dallas_scrap',-45,4),{name:'Deputy',behavior:'guard',faction:'civilian'})]}),...branch([['st_river_home',go(R('west_dallas_scrap',-6,6),'The police have seen your car. Leave it, and go home on foot along the river',{onFoot:true,music:'sorrow'})]])]),
  use('west_dallas_scrap','Throw the pistols into the metal crusher','Get rid of the pistols at the scrapyard',{hold:3,music:'sorrow',spawn:[who('tully','Tully Banks','worker',F('west_dallas_scrap',3,3),'tully_banks')],say:`tully: Put them in there, Clyde. The machine will flatten them, and I won't tell anybody that you were here.`}),
  cut('',[shot('barrow_station',[4,1.6,7],'@cumie',6,`cumie: Mrs. Priddy has told the police that you were there, Clyde. She picked out your photograph. It was on the radio.
    clyde: I was in the car, Mama. I didn't shoot him. I didn't even go in.
    cumie: I believe you, son. But the police won't.`,{fov:32,to:[-1,0,-1]}),
   shot('@clyde',[-.7,1.5,1.4],'@clyde',5,`clyde: For a murder in a robbery, they send everybody to the electric chair, even the driver.
    cumie: Then you can't let them find you. Oh, Clyde. That poor woman.`,{near:'barrow_station',fov:28})],{music:'sorrow',spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',1,2),'cumie_barrow')]}),
  ...branch([['st_touched_horn',talk(`clyde: And I sounded the horn, Mama, to warn Raymond. That frightened him, and he shot.
   cumie: You didn't mean it to happen. But don't ever tell that to anybody else.`)]])],
 rewards:{money:13,sympathy:-6,fame:10,items:{},unlock:{flags:{st_wanted_murder:true}}},medals:[{id:'clean',text:'Hurt nobody yourself',test:'noKills'},{id:'fast',text:'Get clear in under ten minutes',test:'time<600'}],
 news:{headline:'GRAPEVINE MERCHANT SLAIN AT HIS SAFE',body:'Walter Priddy, 61, was shot dead in his store late on Saturday. His widow has identified Clyde Barrow and Raymond Hamilton from photographs. There is a reward.'}}),

mission(C,'st_05b_no_bill','Fourteen Glasses','17 June 1932','st_05_guitar_strings',{
 blurb:'Bonnie has been in jail for eight weeks because of the hardware store. Today a jury decides whether she must stand trial.',
 setup:{hour:15,weather:'heat',heat:0,character:'bonnie',solo:true,disarm:true,teleport:'dallas_court'},
 stages:[
  cut('17 June 1932',[
   shot('dallas_court',[5,1.7,9],'dallas_court',4,`bonnie: I've been in this jail for eight weeks, Mama. Clyde sent a message that he can't visit me, because the police would arrest him.`,{fov:36,to:[-2,0,-1]}),
   shot('@emma',[.8,1.5,1.6],'@emma',5,`emma: They'll ask you today who was with you at that store. If you tell them, you can come home.
    bonnie: I'm not going to tell them, Mama.
    emma: Then at least tell them that you're sorry, Bonnie. Please. I want you home for supper.`,{near:'dallas_court',fov:32})],
   {music:'blues',spawn:[who('emma','Emma Parker','woman_town',I('dallas_court',-2,3),'emma_parker')]}),
  st('minigame',{game:'poem',opts:{theme:'waiting',lines:4},objective:'Write a poem while you wait. You have ten minutes',music:'blues'}),
  pick('The jury asks, "Miss Parker, did those men force you to go with them?"',[
   ['forced','Cry, and say, "Yes, sir. I was so frightened."','',{st_jury_lied:true}],
   ['silent','"I couldn\'t see who they were. It was dark, and I didn\'t have my glasses."','',{st_jury_wit:true}],
   ['true','"No, sir. I wanted to go."','',{st_jury_true:true},{sympathy:3}]]),
  ...branch([['st_jury_true',talk(`Foreman of the jury: You could go to prison for an answer like that, Miss Parker. But nobody saw you steal anything.
   bonnie: I didn't steal anything, sir.
   Foreman of the jury: Then there will be no trial, and you can go home. Stay away from those men.`)],['st_jury_lied',talk(`Foreman of the jury: Don't cry, Miss Parker. We don't believe that you're a criminal. There will be no trial, and you can go home.
   bonnie: Thank you, sir.`)]],[talk(`Foreman of the jury: So you can't tell us who they were?
   bonnie: No, sir. I'm sorry.
   Foreman of the jury: Then we have no reason to keep you, Miss Parker. There will be no trial, and you can go home.`)]),
  go(R('parker_house',-24),'You are free. Walk home to your mother\'s house',{checkpoint:true,music:'sorrow',say:`bonnie: I'm angry with Clyde. He promised to come back for me that night, and he didn't. If he comes to see me, I'll tell him that it's over.`,spawn:[ped('post_a','deputy',F('parker_house',-9,13),{name:'Deputy on a post',faction:'civilian',behavior:'sit',essential:true}),ped('post_b','deputy',F('parker_house',10,14),{name:'Deputy on the next post',faction:'civilian',behavior:'sit',essential:true}),ped('post_c','deputy',B('parker_house',9,8),{name:'Deputy by the hen house',faction:'civilian',behavior:'guard',essential:true}),ped('bean_clyde','clyde',B('parker_house',-16,34),{name:'Clyde Barrow',behavior:'cower',essential:true}),who('emma','Emma Parker','woman_town',F('parker_house',1,3),'emma_parker')]}),
  talk(`emma: Don't turn round, Bonnie. There are fourteen policemen around our house. They think that Clyde will come to see you today.
   bonnie: He wouldn't be so stupid.
   emma: He is here already. He came last night, and he's lying in our neighbour's bean field. I can see his hat from the kitchen window.
   bonnie: They'll shoot him if they find him, Mama!
   emma: I know. So we have to bring him into the house without the policemen seeing him.`,{with:'emma'}),
  pick('Clyde has to cross forty yards of open yard from the bean field to the back door, and fourteen policemen are watching it.',[
   ['lemonade','Bring the policemen lemonade, so that they look at their glasses and not at the yard','lemonade',{st_lemonade:true},{sympathy:2}],
   ['sheets','Hang up sheets between the bean field and the house, so that Clyde can walk behind them','sheets',{st_sheets:true}]]),
  label('lemonade'),
  st('collect',{keys:['lemons','jug'],objective:'Get lemons from the neighbour and the big jug from the kitchen',spawn:[{...thing('lemons','groceries',F('parker_house',-15,5),'A bag of lemons'),quest:true},{...thing('jug','lemonade',I('parker_house',2,-3),'The jug for church picnics'),quest:true}]}),
  use('@post_a','Fill his glass','Bring the first policeman a glass of lemonade',{hold:2,say:`post_a: I'm here to watch you, miss. I'm not supposed to talk to you.
   bonnie: You don't have to talk. It's a hundred degrees, and you've been standing here since six. Have some lemonade.
   post_a: Thank you, miss. I am very thirsty.`}),
  talk(`post_b: I shouldn't take anything from you, miss. You were in jail this morning.
   bonnie: It's only lemonade, Officer.
   post_b: Then I'll have some. Thank you.`,{with:'post_b',objective:'Bring lemonade to the second policeman'}),
  use('@post_c','Fill his glass to the top','The policeman at the hen house has the best view of the bean field. Fill his glass so full that he has to look at it',{hold:3,say:`post_c: That's too much, miss! I'll spill it!
   emma: Then tip your head back, son, and drink it quickly!`}),jump('cross'),
  label('sheets'),
  st('collect',{keys:['ws1','ws2','ws3','ws4'],objective:'Collect the sheets from the beds in the house, and from Mr. Lusby, the neighbour',spawn:['ws1','ws2','ws3','ws4'].map((k,i)=>({...thing(k,'bandage',i<2?I('parker_house',i*3-2,-3):F('parker_house',-14-i,4),['Bonnie\'s sheet, clean','Emma\'s sheet, clean','Mr. Lusby\'s sheet','Mr. Lusby\'s tablecloth'][i]),quest:true}))}),
  use(B('parker_house',-13,26),'Peg out the first line','Hang up the first sheets, next to the bean field',{hold:2,say:`post_c: Why are you washing sheets today, miss?
   bonnie: I slept in a jail for eight weeks. I want clean sheets tonight.`}),
  use(B('parker_house',-7,15),'Peg out the second line','Hang up more sheets, nearer to the house. Clyde is walking along behind them',{hold:2,say:`clyde: Bonnie, it's me.
   bonnie: I can see that. Keep your head down, and stay behind the sheets.`}),
  label('cross'),
  st('escort',{key:'bean_clyde',at:B('parker_house',0,3),timeLimit:50,radius:5,checkpoint:true,music:'tension',objective:'Lead Clyde to the back door while the policemen are not looking',failMessage:'The policemen have seen Clyde.',onFail:{flags:{st_beans_again:true}},say:`clyde: Bonnie, I'm sorry that I-
   bonnie: Not now, Clyde. Go inside.`}),
  ...branch([['st_beans_again',[talk(`post_c: There's a hat in that bean field! Is there somebody in there?
   emma: That's only the scarecrow, Officer!
   post_c: It moved, ma'am!
   emma: It was the wind!`),go(B('parker_house',-15,32),'Clyde is hiding in the beans again. Take the basket and go to him, as if you were picking beans',{onFoot:true,radius:4,say:`bonnie: I'm only picking beans for supper, Officer!`})]]]),
  cut('',[shot('parker_house',[7,1.7,10],'@bean_clyde',6,`clyde: I tried to come back for you that night, Bonnie. But there were too many of them.
    bonnie: I sat in that jail for eight weeks and thought that you had forgotten me.
    clyde: I went to the jail three times, to find a way to get you out. I couldn't.
    bonnie: You should have let me know that.
    clyde: I'm sorry, Bonnie. I'll never leave you behind again.
    bonnie: I wanted to tell you that it's over between us. But I can't.
    emma: Eat something, both of you. And then he has to leave, Bonnie, before those men look through the window.`,{fov:36,to:[-2,0,-2]})],{music:'romance',place:[act('bean_clyde',I('parker_house',0,1),'bonnie'),act('bonnie',I('parker_house',1,2),'bean_clyde')]})],
 rewards:{money:0,sympathy:2,fame:1,items:{},unlock:{flags:{st_no_bill:true}}},medals:[{id:'cool',text:'Nobody hurt',test:'noKills'},{id:'unseen',text:'Never seen by a single post',test:'stealth'}],
 news:{headline:'PARKER GIRL NO-BILLED',body:'Bonnie Parker, 21, was released on Friday after eight weeks in jail. Fourteen policemen watched her mother\'s house all day, but Clyde Barrow was not seen.'}}),

mission(C,'st_06_stringtown','The Last Dance at Stringtown','5 August 1932','st_05_guitar_strings',{
 blurb:'Clyde and Raymond are on their way through Oklahoma. Raymond wants to stop at a country dance. Both of them are wanted for murder.',
 setup:{hour:20.5,weather:'clear',heat:0,character:'clyde',solo:true,companions:['raymond'],teleport:'stringtown_dance',weapons:{colt45:42}},
 stages:[
  cut('5 August 1932',[
   shot('stringtown_dance',[-18,6,24],'stringtown_dance',5,'',{to:[10,-3,-6],lookUp:2}),
   shot('@raymond',[1.2,1.5,2],'@raymond',5,`raymond: Listen, they're having a dance! Let's stop for an hour. Nobody knows us here.
    clyde: Five minutes, Raymond. The police of two states are looking for us.
    raymond: You only want to get home to Bonnie.`,{near:'stringtown_dance',fov:34})],
   {music:'town',spawn:[parked('dance_car','ford_v8_sedan','stringtown_dance',26),ped('dancer','woman_town',F('stringtown_dance',-5,6),{count:3,spread:6,behavior:'wander'}),ped('dancer_m','farmer',F('stringtown_dance',5,8),{count:3,spread:6,behavior:'wander'}),ped('fiddler','farmer',F('stringtown_dance',0,-2),{name:'Fiddler',behavior:'work',essential:true}),ped('vera','woman_town',F('stringtown_dance',3,4),{name:'Vera Lusby',essential:true})]}),
  use('@vera','Ask her to dance','Dance with somebody, so that you do not look out of place',{hold:1}),
  talk(`vera: You dance well, but you keep looking at the road. Are you waiting for somebody?
   clyde: No, ma'am. I just want to get home tonight. My girl is waiting for me in Dallas.
   vera: What's her name?
   clyde: Bonnie.
   vera: Then finish this dance and drive home to Bonnie.`,{with:'vera'}),
  st('minigame',{game:'dice',opts:{stake:2,opponent:'Cattlemen'},objective:'Raymond is losing your money at dice behind the truck. Win it back'}),
  cut('',[
   shot('@sheriff',[-2,1.6,4],'@sheriff',4,`sheriff: Deputy, do you know those two young men? They're drinking whiskey next to that car.`,{near:'stringtown_dance',fov:36,to:[1,0,-1]}),
   shot('@deputy_cobb',[.8,1.5,1.7],'@deputy_cobb',4,`deputy_cobb: Good evening, boys. Alcohol is against the law here. Please pour it out, and then you can stay and dance.`,{near:'stringtown_dance',fov:32})],
   {music:'tension',spawn:[ped('sheriff','deputy',R('stringtown_dance',18,3),{name:'Sheriff Orval Maxey',faction:'civilian',essential:true}),ped('deputy_cobb','deputy',R('stringtown_dance',21,2),{name:'Deputy Elias Cobb',faction:'civilian',essential:true})],place:[act('clyde',F('stringtown_dance',2,14),'deputy_cobb'),act('raymond',F('stringtown_dance',5,14),'sheriff')]}),
  pick('The deputy is friendly and does not know who you are. But Raymond has put his hand on the gun in his jacket.',[
['pour','Pour the whiskey out, slowly','pour',{st_poured_jar:true}],
   ['charm','Talk to him: "Of course, Officer. Which of these ladies made the pies?"','charm',{st_charmed_cobb:true}],
   ['car','Walk back to the car at once','walk',{st_walked_away:true}]],{timeLimit:20}),
  label('pour'),use(F('stringtown_dance',1,15),'Pour it out','Walk to the deputy slowly, so that he can see your hands',{hold:4,say:`deputy_cobb: Thank you. That's all I wanted. Have a good evening.
   clyde: Raymond, he's leaving us alone. Take your hand off the gun.`}),jump('said'),
  label('charm'),talk(`deputy_cobb: My wife Edna baked the peach pie. She's over there, in the blue dress. You should try some.
   clyde: Thank you, Officer, we will. Raymond, he's only being friendly. Take your hand off the gun.`),jump('said'),
  label('walk'),go(R('stringtown_dance',24),'Walk to the car, and do not run',{onFoot:true,radius:5,say:`clyde: We were just leaving, Officer.
   deputy_cobb: Then drive carefully. The road is bad after the bend.
   clyde: Come on, Raymond. Now.`}),
  label('said'),
  cut('',[
   shot('@deputy_cobb',[.6,1.5,1.4],'@deputy_cobb',4,`deputy_cobb: Good night, b-`,{near:'stringtown_dance',fov:28}),
   shot('stringtown_dance',[-9,1.4,16],'@raymond',4,`raymond: He was reaching for his gun! He knew who we are!
    clyde: Raymond, no! Stop shooting!`,{fov:34}),
   shot('@fiddler',[2,1.5,3],'@fiddler',4,'',{near:'stringtown_dance',fov:30})],{music:null,flash:'gunshot',place:[act('deputy_cobb',R('stringtown_dance',21,2),null,'die_back'),act('sheriff',R('stringtown_dance',16,4),null,'crawl')]}),
  st('enter',{vehicle:'dance_car',objective:'Raymond has shot the deputy. Run to the car',timeLimit:60,heat:3,music:'shootout'}),
  go(R('stringtown_dance',80),'Drive!',{inVehicle:true,timeLimit:60}),
  cut('',[shot('@dance_car',[-4,2,-6],'@dance_car',3,`clyde: We're going too fast! Hold on!`,{to:[1,-.6,2]})],{flash:'crash'}),
  st('lose',{key:'hunter_0',distance:110,objective:'The car is in the ditch and will not start. Escape on foot through the bushes',checkpoint:true,spawn:[ped('hunter','farmer',R('stringtown_dance',30),{name:'Armed citizen',count:4,spread:10,behavior:'hostile',weapon:'shotgun',faction:'civilian'})]}),
  st('hold_up',{key:'motorist',objective:'Stop a car on the highway',spawn:[ped('motorist','man_town',on('stringtown_dance','state_line_store',.42),{name:'Travelling salesman',behavior:'idle'}),carOn('salesman_car','plymouth','stringtown_dance','state_line_store',.45)],say:`motorist: Don't shoot! You can have the car! I only sell brushes!`}),
  st('enter',{vehicle:'salesman_car',objective:'Take the man\'s car'}),
  go(R('state_line_store',0),'The police have telephoned ahead, and an old man is blocking the road at the state line with his hay wagon. Get there before the road is closed',{inVehicle:true,music:'chase',timeLimit:62,radius:16,checkpoint:true,onFail:{flags:{st_line_shut:true}},spawn:[ped('hay_man','farmer',R('state_line_store',4,5),{name:'Storekeeper',behavior:'work',essential:true}),carOn('hay_wagon','wagon','state_line_store','stringtown_dance',.04,{locked:true})]}),
  ...branch([['st_line_shut',[talk(`hay_man: Stop! The police told me not to let you through!
   raymond: I'll shoot him.
   clyde: No, you won't! Nobody else gets shot tonight! Sir, can I drive round your wagon?
   hay_man: Not without driving through my melons!
   clyde: Then I'll pay you for the melons!
   hay_man: I don't want your money! I want you to stop!`,{with:'hay_man'}),st('race',{checkpoints:[R('state_line_store',-20,14),R('state_line_store',-55,16),R('state_line_store',-90)],laps:1,rivals:[],inVehicle:true,timeLimit:60,objective:'Drive round the wagon on the right, through the melon field, and back onto the road'})]]],[talk(`hay_man: Stop! I'm supposed to hold you here!
   clyde: Keep your head down, Raymond.`)]),
  talk(`raymond: The deputy was reaching for his gun, Clyde.
   clyde: He was reaching for his hat. He wanted to say good night.
   raymond: You don't know that!
   clyde: I saw his hand, Raymond. He had a wife there, and you shot him for nothing.`,{music:'sorrow'}),
  cut('West Dallas',[
   shot('parker_house',[5,1.6,8],'parker_house',4,`Radio announcer: A deputy sheriff was shot dead last night at a dance in Stringtown, Oklahoma.
    Radio announcer: He had three children. The police are looking for Clyde Barrow, twenty-two, of West Dallas.`,{to:[-2,0,-2]}),
   shot('@emma',[-.8,1.5,1.6],'@bonnie',4,`emma: Turn off the radio, Bonnie. You can't see him any more. They'll kill him, and they'll kill anybody who is with him.`,{near:'parker_house',fov:32})],
   {teleport:'parker_house',swap:'bonnie',spawn:[who('emma','Emma Parker','woman_town',I('parker_house',1,1),'emma_parker')]}),
  swap('bonnie'),
  st('collect',{keys:['case','pad'],objective:'Pack',music:'sorrow',checkpoint:true,spawn:[thing('case','satchel',I('parker_house',-3,-2),'Pack your suitcase'),thing('pad','typewriter',I('parker_house',3,-2),'Pack your notebook and pencils')]}),
  pick('Bonnie wants to leave with Clyde. Her mother is standing in the door.',[
   ['lie','Lie: "I\'ve found a job in Houston, Mama. I\'ll be selling cosmetics."','',{st_lied_emma:true}],
   ['truth','Tell the truth: "I\'m going with Clyde, Mama. They\'ll kill him one day, and I don\'t want him to be alone."','',{st_told_emma:true}]]),
  go(F('parker_house',4,14),'Go out to the car',{onFoot:true}),
  cut('',[shot('@clyde',[1.2,1.5,2.2],'@clyde',5,`clyde: Did you hear the radio? It's true, Bonnie. It was Raymond who shot him, but they'll hang me for it too. You should stay with your mother.
    bonnie: I'm coming with you.
    clyde: I'll never have a garage now, Bonnie. We'll be running from the police for as long as we live.
    bonnie: I know that, Clyde. I'm still coming with you.`,{near:'parker_house',fov:32}),
   shot('parker_house',[-12,4,20],'@emma',6,`emma: She took her winter coat with her. It's August. She doesn't think that she'll be back soon.`,{to:[-4,3,8],fov:40})],{music:'sorrow',place:[act('clyde',R('parker_house',4,2),'bonnie'),act('emma',F('parker_house',0,1),'bonnie')]})],
 rewards:{money:10,sympathy:-8,fame:15,items:{},unlock:{flags:{st_running:true}}},medals:[{id:'nokill',text:'Fire no fatal shot',test:'noKills'},{id:'swift',text:'Finish in under fifteen minutes',test:'time<900'}],
 news:{headline:'DEPUTY KILLED AT COUNTRY DANCE',body:'Elias Cobb, 31, asked two young men at a dance on Friday night to put away their whiskey. One of them shot him. He leaves a wife and three children.'},
 epilogue:'Clyde had not fired the shots in Grapevine or in Stringtown. The law did not care who had fired them.'}),
];
