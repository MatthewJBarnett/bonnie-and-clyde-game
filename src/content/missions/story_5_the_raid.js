// Chapter 5, The Door. January to April 1934.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
const C='5. The Door';
const HENRY=(at,x)=>ped('henry_methvin','henry_methvin',at,{name:'Henry Methvin',faction:'gang',behavior:'follow',essential:true,...x}),RAY=(at,x)=>ped('raymond','raymond',at,{name:'Raymond Hamilton',faction:'gang',behavior:'follow',essential:true,...x});
export default [
mission(C,'st_25_inner_tube','The Inner Tube','14 January 1934','st_24b_no_dogs',{
 giver:giver('Mace Kittredge','drifter','huntsville_diner'),
 blurb:'A paroled addict with a message from Raymond, two pistols in a bicycle tube, and the culvert Bonnie counted in the fog.',
 setup:{hour:22,weather:'fog',heat:0,character:'bonnie',teleport:'huntsville_diner',weapons:{colt45:28}},
 stages:[
  talk(`dolan: Raymond Hamilton says you said you'd come. He says it like the Lord's Prayer.
   clyde: And what do you want?
   dolan: A thousand dollars and to be asleep. He's promised the thousand. I'm to put two pistols where the trusty can find them, only I don't care to go up to that fence by myself. There's dogs.
   bonnie: What do the dogs eat?
   dolan: ...I never thought to ask.`,{spawn:[ped('dolan','drifter',F('huntsville_diner',3,5),{name:'Mace Kittredge',essential:true}),parked('fog_ford','ford_v8_b400','huntsville_diner',10),thing('meat','sandwich',I('huntsville_diner',-2,-3),'Pound of liver'),thing('tube','tyre_kit',F('huntsville_diner',-7,6),'Bicycle inner tube')]}),
  st('collect',{keys:['meat','tube'],objective:'Get liver from the diner and an inner tube from the yard'}),
  pick('Two pistols, two boxes of shells, one tube. Clyde seals the ends with a hot iron.',[
   ['note','Tuck in a note for Raymond','',{st_note_in_tube:true}],
   ['plain','No notes. If it is found, it is only a tube','',{}]]),
  go(R('eastham_culvert',-60),'Drive down the farm road without lights',{inVehicle:true,checkpoint:true,music:'tension',say:`dolan: He's driving with no lights in a FOG.
   bonnie: He likes it. It's the only time he isn't being looked at.`}),
  use(R('eastham_culvert',-38,7),'Throw the liver','Two dogs, on a long wire. Make friends',{hold:2,spawn:[ped('kennel','guard',F('eastham_culvert',16,14),{name:'Dog sergeant',behavior:'wander'})]}),
  st('sneak',{at:'eastham_culvert',detectors:['kennel'],objective:'Bonnie: go in on your good leg. The culvert is under the road',failIf:[{detected:true}],limp:true,say:`bonnie: One foot. Then the other foot. Then the first one again. That's all walking is.`}),
  st('plant',{item:'tyre_kit',at:F('eastham_culvert',0,2),objective:'Push the tube up under the bridge timbers, left-hand side'}),
  use(F('eastham_culvert',4,10),'Lie flat','A horse is coming',{hold:5,music:null,say:`rider: Who's there?
   rider: ...Fog. I'm talking to fog. Nine years, and I'm talking to it.`,spawn:[ped('rider','guard',R('eastham_culvert',18,2),{name:'Rider',behavior:'wander',faction:'civilian',essential:true})]}),
  st('lose',{key:'rider',distance:60,objective:'Slip away while he is talking to it',failIf:[{detected:true}]}),
  swap('clyde',{checkpoint:true}),
  st('escort',{key:'dolan',at:'huntsville_diner',objective:'Take Kittredge back before his nerve goes',inVehicle:true,say:`dolan: What if it's all a trap?
   clyde: It's a prison, Kittredge. It's all trap. That's the building.`}),
  st('steal',{vehicle:'second_ford',objective:'You will need a car that holds seven. There is a black sedan at the revival ground',spawn:[parked('second_ford','ford_v8_sedan','revival_tent',10,{color:0x141414,locked:true}),ped('deacon','preacher',F('revival_tent',4,4),{name:'Deacon',behavior:'idle',essential:true})],say:`deacon: Brother! Are you saved?
   clyde: Not lately. Is this your car?
   deacon: It's the Lord's.
   clyde: He'll know where to look for it.`}),
  st('sneak',{at:R('eastham_culvert',-80),inVehicle:true,detectors:['kennel'],objective:'Hide the sedan off the farm road and practise the way out, twice'}),
  st('race',{checkpoints:way('eastham_farm','huntsville_diner',[.2,.4,.6,.8,.97]),laps:1,rivals:[],timeLimit:120,objective:'Learn the road in the dark. One hundred and twenty seconds, or it is no good',inVehicle:true}),
  cut('',[shot('eastham_farm',[-34,3,44],'eastham_farm',6,`bonnie: You're not breathing.
    clyde: I'm breathing. I'm only doing it quiet.
    bonnie: You can still not.
    clyde: There's a boy in there right now lying awake, listening for a door. I know which bed.`,{to:[8,0,-6],lookUp:3})],{music:'sorrow'})],
 rewards:{money:0,sympathy:0,fame:0,items:{tyre_kit:1},unlock:{flags:{st_guns_planted:true}}},medals:[{id:'fog',text:'Only fog',test:'stealth'},{id:'none',text:'Nobody hurt',test:'noKills'}]}),

mission(C,'st_26_the_door','That Door','16 January 1934','st_25_inner_tube',{
 blurb:'Seven in the morning, fog to the fence tops. A horn in the dark is the only thing anybody will be able to follow.',
 setup:{hour:6.2,weather:'fog',heat:0,character:'clyde',teleport:'eastham_culvert',weapons:{bar:160,colt45:28}},
 stages:[
  cut('16 January 1934',[
   shot('eastham_culvert',[-12,2,16],'eastham_culvert',5,'',{to:[4,0,-3]}),
   shot('@bonnie',[.7,1.4,1.4],'@clyde',5,`bonnie: When you hear shooting I lean on the horn and I don't let up.
    clyde: Till the battery's dead.
    bonnie: Till I am. Go on.`,{near:'eastham_culvert',fov:28})],{music:'tension',spawn:[parked('raid_ford','ford_v8_sedan','eastham_culvert',-55,{color:0x141414})]}),
  st('sneak',{at:F('eastham_culvert',-14,16),detectors:['line_guard_0','line_guard_1'],objective:'Get up to the ditch before the work line comes. Stay low',spawn:[ped('line_guard','guard',R('eastham_culvert',34,3),{count:2,spread:9,name:'Line guard',behavior:'guard',weapon:'shotgun'}),RAY(R('eastham_culvert',40,2),{behavior:'scripted'}),HENRY(R('eastham_culvert',42,1),{behavior:'scripted'}),ped('palmer','drifter',R('eastham_culvert',44,2),{name:'Joe Palmer',faction:'gang',behavior:'scripted',essential:true}),ped('con','worker',R('eastham_culvert',47,3),{name:'Convict',count:4,spread:8,behavior:'work',essential:true})]}),
  use(F('eastham_culvert',-14,16),'Hold still','Listen. Axes. Boots. Somebody coughing',{hold:6,say:`Guard: Close it up. Close it up there.
   clyde: That's Raymond's cough. He's doing it on purpose, the show-off.`}),
  cut('',[shot('@palmer',[1,1.5,1.8],'@rudd',4,`palmer: Mr. Rudd. You remember the first of August?
    rudd: Put that down, Palmer.`,{near:'eastham_culvert',fov:30}),shot('eastham_culvert',[-20,9,28],'eastham_culvert',3,'',{lookUp:1})],{flash:'gunshot',music:'shootout',spawn:[ped('rudd','guard',R('eastham_culvert',37,4),{name:'Guard Ellis Rudd',faction:'civilian',behavior:'scripted',essential:true})]}),
  pick('The other guards are bringing their shotguns up. You have a Browning and a fog bank.',[
   ['over','Fire over their heads. Noise is all you need','high',{st_fired_high:true},{sympathy:3}],
   ['at','Fire at the horses\' feet, and let them guess','low',{st_fired_low:true}]]),
  label('high'),label('low'),
  st('defend',{at:F('eastham_culvert',-14,16),seconds:30,heat:3,objective:'Keep their heads down while the men run',waves:[{delay:4,spawn:[ped('tower','guard',R('eastham_culvert',70,4),{count:3,spread:10,weapon:'rifle',behavior:'hostile'})]}]}),
  ...branch([['st_gave_water',talk(`Voice in the fog: Barrow! Is that Barrow? You gave me WATER once! Run, damn you!`)],['st_gave_cotton',talk(`Voice in the fog: Barrow! I still owe you a sack of cotton! RUN!`)]]),
  swap('bonnie',{checkpoint:true,objective:'Bonnie: the horn'}),
  use('@raid_ford','Lean on the horn','They cannot see the road. Let them hear it',{hold:8,teleport:R('eastham_culvert',-52,3),say:`bonnie: Come on. Come on. Come ON, you sons of-
   raymond: BONNIE! Keep blowing! Where ARE you?`}),
  swap('clyde'),
  talk(`raymond: Four of us! Go! There was a fifth, he went down in the ditch. LEAVE him, he's nobody!
   Voice in the fog: Hey! HEY! I can't see the horn! Which way's the HORN?
   clyde: ...Bonnie. Keep blowing it.`),
  st('rescue',{key:'henry_methvin',at:R('eastham_culvert',-52,3),timeLimit:100,checkpoint:true,music:'shootout',objective:'Go back into the fog for a voice. The horn is your only way home',failMessage:'The fog closed, and nobody ever learned his name.',spawn:[HENRY(R('eastham_culvert',22,8),{behavior:'cower'}),ped('fogman','guard',R('eastham_culvert',44,5),{count:3,spread:12,name:'Mounted guard',weapon:'shotgun',behavior:'hostile'})],say:`clyde: Keep talking, boy! Don't stop talking!
   henry_methvin: What'll I SAY?
   clyde: Anything! Say your prayers!
   henry_methvin: I only know the one for supper!`}),
  talk(`clyde: Come on. Up. Mind the wire.
   henry_methvin: You came back. Sir. You came BACK. I never even said who I was.
   clyde: No.
   henry_methvin: My mama'll want to know. She'll want to know just how it was, every word. She always does.
   clyde: I can't carry five.
   Mace Kittredge: Nobody said five! It was to be Raymond and nobody!
   henry_methvin: I can ride in the trunk, Mr. Barrow. I don't mind it. I've been in worse.`),
  pick('Henry Methvin is twenty-one and he has said "sir" to you.',[
   ['yes','"Shut your mouth, Kittredge. Everybody goes."','',{st_henry_welcomed:true}],
   ['choose','"Trunk, then. And you owe me."','',{st_henry_owes:true}]]),
  st('enter',{vehicle:'raid_ford',objective:'Get in. All of you. Somehow',timeLimit:45}),
  st('race',{checkpoints:way('eastham_farm','cotton_gin',[.2,.4,.6,.8,.96]),laps:1,rivals:[],timeLimit:230,objective:'The way you practised it. Two in the trunk, one on the floor, and every siren in Walker County going the other way, to the horn',inVehicle:true,music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'raid_ford'}],onFail:{heat:2,flags:{st_road_forgotten:true}}}),
  ...branch([['st_road_forgotten',talk(`bonnie: You turned left. We never turned left.
   clyde: There was somebody standing on the right.
   bonnie: That was a scarecrow, Clyde.`)]],[talk(`bonnie: A hundred and nineteen seconds. You had one over.
   clyde: I was carrying weight.`)]),
  st('buy',{item:'coffee',count:7,at:'huntsville_diner',objective:'Seven coffees, says Raymond. Seven breakfasts. Is that so much to ask'}),
  cut('',[shot('revival_tent',[-13,2.2,18],'revival_tent',5,`Radio announcer: ...the boldest delivery in the history of the Texas prisons. Guard Ellis Rudd has died of his wounds...
    raymond: Palmer's been waiting for that a year.
    henry_methvin: What do I do now, Mr. Barrow?
    clyde: Anything you like. That's what it is.`,{fov:38,to:[4,0,-3]}),
   shot('@clyde',[.6,1.5,1.2],'@clyde',6,`bonnie: Well? How is it?
    clyde: I thought it'd be louder.
    bonnie: What?
    clyde: The door.`,{near:'revival_tent',fov:26,to:[0,0,-.2]})],{teleport:'revival_tent',music:'sorrow'})],
 rewards:{money:0,sympathy:4,fame:30,items:{},unlock:{flags:{st_raid_done:true,gang_raymond:true,gang_henry_methvin:true}}},medals:[{id:'noise',text:'Only noise: kill nobody',test:'noKills'},{id:'road',text:'Know the road',test:'time<720'}],
 news:{headline:'CONVICTS FREED IN FOG',body:'With a motor horn for a beacon, the outlaw Barrow yesterday took five men from the Eastham farm. The director of prisons has asked the Governor for a free hand and a particular man.'}}),

mission(C,'st_27_shares','Shares','27 February 1934','st_26_the_door',{
 giver:giver('Raymond Hamilton','raymond','kilgore_saloon'),
 blurb:'Payday in the oil field. Raymond wants equal shares for three men and a lady named Mary. Clyde has a rear-view mirror.',
 setup:{hour:11.5,weather:'cloudy',heat:0,character:'bonnie',companions:['raymond','henry_methvin'],teleport:'kilgore_saloon',weapons:{colt45:42,shotgun:20}},
 stages:[
  talk(`raymond: Mary, this is them. Mary thinks we should split it four ways.
   mary: Five, if she counts.
   bonnie: Oh, she counts, honey. She counted the towels after you left.
   clyde: Bonnie looks at the bank. Raymond and Henry go in with me. We split it like we always did.
   raymond: We never did it before with BANKS.`,{spawn:[ped('mary','woman_town',F('kilgore_saloon',4,6),{name:'Mary',essential:true}),parked('bank_ford','ford_v8_sedan','kilgore_saloon',10)]}),
  go('kilgore_bank','Walk in as a customer',{onFoot:true,checkpoint:true}),
  use('@teller','Ask to change a five','See what there is to see',{hold:2,spawn:[ped('teller','banker',I('kilgore_bank',0,-3),{name:'Teller',behavior:'work',essential:true}),ped('bguard','guard',I('kilgore_bank',4,2),{name:'Bank guard',behavior:'guard'}),who('rusk','Jack Rusk','man_town',I('kilgore_bank',-3,1),'jack_rusk')]}),
  st('photograph',{at:I('kilgore_bank',0,-5),objective:'The vault, the guard, the back door. Six tables in your head'}),
  talk(`rusk: Little lady, that vault door's older than I am and it closes about as well. I told 'em. I got four thousand dollars of payroll in there and a hinge a child could kick.
   bonnie: Isn't that a worry.`,{with:'rusk'}),
  pick('Two ways to use what she has in her head.',[
   ['hinge','"Henry kicks the hinge. Four minutes, and very loud."','loud',{st_kilgore_loud:true}],
   ['quiet','"Leave the guard to me. Ten minutes, and nobody ever raises his voice."','quiet',{st_kilgore_quiet:true}]]),
  label('quiet'),
  use('@bguard','Drop your purse','The clock strikes twelve and the line goes out of the door. Tip out two dollars in nickels, all over the marble, at the feet of the guard',{hold:3,checkpoint:true,music:'tension',say:`bguard: Allow me, miss.
   bonnie: Oh, you're a lamb. There's some gone under the bench. There's one gone under YOU.`}),
  swap('clyde'),
  st('sneak',{at:I('kilgore_bank',0,-5),detectors:['teller'],radius:3,objective:'Along the wall, behind the counter and in at the vault, while everybody is looking for nickels',failIf:[{detected:true}],failGoto:'drawers',say:`henry_methvin: That lady's found eleven of them, Mr. Barrow.
   clyde: Good for her. Walk.`}),
  st('minigame',{game:'safecrack',opts:{difficulty:2},objective:'The hinge a child could kick. Do not kick it. Ease it',onDone:{money:600}}),
  talk(`teller: Is somebody... Sir? Sir, you can't be behind the-
   clyde: Just leaving.
   raymond: Tell them who it was! Go on! Raymond HAMILTON! H, A, M-
   clyde: Raymond.
   raymond: Nobody'd have KNOWN!`),
  jump('street'),
  label('loud'),swap('clyde',{checkpoint:true}),
  use(B('kilgore_bank',5,4),'Cut the telephone wire','Bonnie says the line comes down the back wall',{hold:2}),
  label('drawers'),
  st('rob',{at:'kilgore_bank',min:600,objective:'Now it is a robbery. Four minutes, by the clock over the door',timeLimit:240,music:'shootout',onFail:{flags:{st_overstayed:true},heat:3},say:`raymond: Nobody gets hurt, folks! It's not YOUR money! ...Is it anybody's money?
   henry_methvin: That lady's crying, Mr. Barrow.
   clyde: Give her back her purse, Henry.`}),
  label('street'),
  st('enter',{vehicle:'bank_ford',objective:'Out! Bonnie has the engine running',onDone:{places:{kilgore_bank:{guarded:true}},opinions:{jack_rusk:-4}}}),
  st('lose',{key:'oil_cops',distance:200,heat:2,objective:'Through the derricks. Mind the pipes. Lose them, and watch the mirror while you do it',music:'chase',spawn:[parked('oil_cops','ford_police','kilgore_bank',-40,{driver:'oil_cop'}),ped('oil_cop','deputy',R('kilgore_bank',-42,4),{behavior:'drive',faction:'police'})],say:`raymond: Two for them, one for me- I'm COUNTING, that's all! It helps me to count!
   bonnie: You've got one hand on the bag and one in your coat, Raymond.
   raymond: It's COLD!
   clyde: Nobody touch that mirror.`}),
  cut('',[shot('white_rock',[-9,1.8,13],'@clyde',4,`clyde: Nobody move the mirror. I had it just right.`,{fov:36}),
   shot('@raymond',[.7,1.5,1.4],'@raymond',5,`clyde: Six hundred dollars, Raymond. It went into your coat about a mile past the pumping station.
    raymond: That was for Mary! She's EXPENSIVE!`,{near:'white_rock',fov:30})],{teleport:'white_rock',music:'tension',place:[act('raymond',R('white_rock',4,3),'clyde'),act('henry_methvin',R('white_rock',-3,4),'raymond')],spawn:[ped('mary2','woman_town',R('white_rock',7,4),{name:'Mary',essential:true})]}),
  pick('Henry is watching to see what you do about it. Henry watches everything.',[
   ['confront','Turn out his pockets on the hood','hard',{st_ray_confronted:true}],
   ['split','Let him keep it. "Now we\'re square. Go."','soft',{st_ray_let_go:true}]]),
  label('hard'),st('minigame',{game:'arm_wrestle',opts:{opponent:'Raymond',difficulty:2,brawl:true},objective:'He swings first'}),
  talk(`raymond: You think you're a general! You're a chicken thief with a machine gun!
   clyde: And you're a boy in a hat. Go on home, Raymond.
raymond: You'll be reading about me!
   clyde: I expect I will.
   mary2: I've telephoned, Ray. From the boathouse. I told them which lake.
   raymond: ...MARY! I'm still STANDING here!`),
  st('race',{checkpoints:[R('white_rock',60),R('white_rock',130),...way('white_rock','dallas_mansion',[.35,.6])],laps:1,rivals:[],inVehicle:true,timeLimit:85,checkpoint:true,objective:'There is one gate to White Rock Lake, and every car in Dallas County is on its way to it. Be out first. Raymond is on the running board, still arguing',music:'chase',onDone:{places:{white_rock:{guarded:true}}},onFail:{heat:3,places:{white_rock:{guarded:true}}},say:`raymond: Let me IN, Barrow! She's shut my hat in the BOATHOUSE!
   bonnie: Jump off at the corner, Ray. We'll slow down.
   raymond: You're NOT slowing down!`}),jump('gone'),
  label('soft'),talk(`raymond: That's it? You're not going to hit me?
   clyde: I got you out. I said I would and I did. I don't owe you anything now, and it feels fine.
   raymond: ...Go out by the east road. Mary's been in that boathouse a long while, and there's a telephone in it.
   raymond: I'd have come for you, you know.
   clyde: No you wouldn't.
   raymond: No. But I'd have felt terrible.`),
  st('steal',{vehicle:'ray_car',objective:'He has no car. Find him one, and make it a silly one, or he will never go',spawn:[parked('ray_car','buick_roadster','dallas_mansion',12,{locked:true})]}),
  st('deliver',{vehicle:'ray_car',at:R('dallas_garage',10,3),objective:'Leave it for him on Commerce Street, with a tank of gasoline'}),
  label('gone'),
  talk(`henry_methvin: Am I in or out, sir?
   bonnie: You're in, Henry. God help you. Eat something.
   henry_methvin: My daddy's got a place in Louisiana. Nobody ever goes there. You could rest.`)],
 rewards:{money:420,sympathy:-1,fame:12,items:{},unlock:{flags:{gang_raymond:false,st_henry_offer:true}}},medals:[{id:'clock',text:'Finish in under fourteen minutes',test:'time<840'},{id:'clean',text:'A clean job: nobody killed',test:'noKills'}],
 news:{headline:'KILGORE PAYROLL TAKEN',body:'Mr. Jack Rusk, whose payroll it was, says that he would like to hire the young lady who looked over the vault.'}}),

mission(C,'st_28_the_quiet_man','The Quiet Man','10 March 1934','st_27_shares',{
 blurb:'Somebody has been sleeping in his car a mile behind them for a month. He finds their ashes warm. He writes down what they eat.',
 setup:{hour:7,weather:'clear',heat:0,character:'clyde',companions:['henry_methvin'],teleport:'cattle_ranch',weapons:{bar:80,colt45:28}},
 stages:[
  cut('What nobody had told them',[
   shot('dallas_court',[-10,3,16],'dallas_court',4,`sutter: They took five men off my farm and killed Ellis Rudd. The Governor will sign anything you like.
    hamer: What do they drive?`,{lookUp:5,to:[3,0,-3]}),
   shot('@hamer',[.8,1.6,1.6],'@hamer',6,`sutter: I'd want it understood that there's a woman.
    hamer: I've read about the woman.
    sutter: Does that trouble you?
    hamer: Yes. What do they drive?`,{near:'dallas_court',fov:28,to:[0,0,-.3]})],{grade:'noir',teleport:'dallas_court',music:'tension',spawn:[who('sutter','Warden Cole Sutter','banker',I('dallas_court',2,2),'cole_sutter'),ped('hamer','hamer',I('dallas_court',0,1),{name:'Frank Hamer',faction:'civilian',essential:true})]}),
  ...branch([['st_cory_gentle',talk(`sutter: Sheriff Cory sat in the back seat with her head on his knees. He asked me how she was. A sheriff!
   hamer: Then he'll be no help. What else?`)],['st_cory_wire',talk(`sutter: They tied Sheriff Cory to a tree with barbed wire.
   hamer: Tight?
   sutter: ...No. He said not.
   hamer: Then they'll slow down for people. I can use that.`)]]),
  st('photograph',{at:F('cattle_ranch',-20,24),objective:'Last week\'s camp. Look it over. Somebody has been here since you left, and has put the stones back',grade:'color',teleport:'cattle_ranch',checkpoint:true,spawn:[parked('camp_ford','ford_v8_sedan','cattle_ranch',10),thing('notecard','road_map',F('cattle_ranch',-17,27),'Index card'),prop('ash','campfire',F('cattle_ranch',-20,24))]}),
  st('collect',{keys:['notecard'],objective:'He dropped something. Or left it'}),
  talk(`bonnie: "She smokes Camels. He smokes Bull Durham. Lettuce for a rabbit. Bean cans, always the same brand. They leave facing the road." Clyde. He's writing a poem about us.
   clyde: How'd he know about the rabbit?
   henry_methvin: What's it say on the back?
   bonnie: "They always go home."
   clyde: Then we'll see where he goes. But stay a long way back. If he ever learns what it looks like when we're being clever, we'll never fool him again.`),
  st('follow',{key:'gray_ford',path:way('cattle_ranch','red_river_bridge',[.2,.4,.6,.8,.95]),min:40,max:170,objective:'That is his car on the ridge road. Now you follow him for once',inVehicle:true,music:'tension',onFail:{flags:{st_hamer_knew:true}},spawn:[carOn('gray_ford','ford_v8_sedan','cattle_ranch','red_river_bridge',.12,{color:0x6d7072,driver:'hamer_d'}),ped('hamer_d','hamer',on('cattle_ranch','red_river_bridge',.1),{name:'Frank Hamer',faction:'civilian',behavior:'drive',essential:true})]}),
  st('sneak',{at:R('red_river_bridge',-14,3),detectors:['hamer_w'],objective:'He has stopped to look at the wreck of your Ford. Get to his car',spawn:[ped('hamer_w','hamer',F('red_river_bridge',4,18),{name:'Frank Hamer',faction:'civilian',behavior:'idle',essential:true}),thing('file','road_map',R('red_river_bridge',-14,2),'A map with a circle drawn on it')],checkpoint:true}),
  st('collect',{keys:['file'],objective:'Look at what is on the seat'}),
  ...branch([['st_hamer_knew',talk(`henry_methvin: The door was open, Mr. Barrow. He'd rolled the window down for us.
   clyde: He knew we were behind him.
   bonnie: Then he WANTS us to look at it. Oh, I don't like him, Clyde. I don't like how polite he is.`)]]),
  talk(`clyde: It's a circle. Dallas, Joplin, Louisiana. Every date we ever went through. He's got it going round like a clock.
   bonnie: Then he knows where the hand's going next.
   clyde: Unless somebody moves the clock.`),
  pick('A false trail. Bonnie licks the pencil.',[
   ['west','Boise City and the dust. Let him eat Kansas','west',{st_trail_west:true}],
   ['north','The Ozarks. Granny Fitch will lie for a jar of money','north',{st_trail_north:true}]]),
  label('west'),go('boise_store','Drive to Boise City',{inVehicle:true,weather:'duststorm',checkpoint:true}),
  use('@hattie','Buy a month of groceries, loudly','Let Hattie Yoder get a good look at you',{hold:2,spawn:[who('hattie','Hattie Yoder','woman_town',I('boise_store',0,-2),'hattie_yoder')],say:`hattie: You're them.
   bonnie: We're thinking of settling. Do you get much dust?
   hattie: ...You could say that.`}),
  st('plant',{item:'road_map',at:F('dust_farm',0,4),objective:'Leave a marked map and lettuce leaves at Aunt Nettie\'s old farm'}),jump('laid'),
  label('north'),go('ozark_still','Drive up to Granny Fitch\'s still',{inVehicle:true,checkpoint:true}),
  st('buy',{item:'moonshine',count:1,at:'ozark_still',objective:'Buy a jar from Granny Fitch. It comes with a lie',spawn:[who('fitch','Granny Fitch','moonshiner',F('ozark_still',2,4),'granny_fitch',{faction:'civilian'})],say:`fitch: I'll tell him you went up to the Bluff cave with a preacher and a goat. A lie wants a goat in it.`}),
  st('plant',{item:'road_map',at:F('ozark_mine_cave',0,4),objective:'Leave a camp for him to find at the cave'}),
  label('laid'),
  swap('bonnie'),
  st('minigame',{game:'poem',opts:{theme:'to_a_lawman',lines:2},objective:'He is a careful reader. Leave him something to read',music:'blues'}),
  swap('clyde'),
  st('photograph',{at:R('state_line_store',0,3),teleport:F('state_line_store',-30,36),objective:'Lie up on the rise above the fork with the glasses. He has the whole country to be in. Find him',music:'tension',spawn:[ped('fk_drover','farmer',R('state_line_store',-26,5),{name:'Man with two cows',behavior:'work',essential:true}),parked('fk_gray','ford_v8_sedan','state_line_store',3,{color:0x6d7072,locked:true}),ped('fk_drummer','man_town',F('state_line_store',4,3),{name:'Travelling man',behavior:'idle',essential:true})],say:`henry_methvin: That him? By the cows?
   clyde: Those are cows, Henry.
   bonnie: There. He isn't hiding. He's just standing where you'd never look, in the middle.`}),
  cut('',[shot('state_line_store',[-24,4,30],'@hamer_c',6,`bonnie: He's stopped at the fork.
    henry_methvin: He's looking right up here.
    clyde: He can't see us.
    bonnie: He's touching his hat.`,{fov:30}),
   shot('@hamer_c',[1,1.6,2],'@hamer_c',5,`hamer: It's a good poem.
    hamer: But she'll want to see her mother at Easter.`,{near:'state_line_store',fov:26,to:[0,0,-.4]})],{teleport:F('state_line_store',-30,36),music:'sorrow',grade:'noir',spawn:[ped('hamer_c','hamer',R('state_line_store',0,3),{name:'Frank Hamer',faction:'civilian',essential:true})]})],
 rewards:{money:0,sympathy:0,fame:4,items:{road_map:1},unlock:{flags:{st_hamer_hunting:true}}},medals:[{id:'card',text:'He never saw you',test:'stealth'},{id:'cool',text:'Not a shot fired',test:'noKills'}]}),

mission(C,'st_29_easter','Easter Sunday','1 April 1934','st_28_the_quiet_man',{
 giver:giver('Billie Jean','woman_town','parker_house'),
 blurb:'A white rabbit for Emma, a picnic on Dove Road, and two motorcycle patrolmen who think somebody has a flat tyre.',
 setup:{hour:9,weather:'clear',heat:0,character:'bonnie',companions:['henry_methvin'],teleport:'love_field'},
 stages:[
  cut('Easter Sunday, 1 April 1934',[
   shot('@bonnie',[.8,1.4,1.5],'@bonnie',5,`bonnie: Sonny Boy, you are going to live in West Dallas, and be washed, and eat better than I do.
    clyde: That rabbit bit me.
    bonnie: He's a judge of character.`,{near:'love_field',fov:32}),
   shot('love_field',[-14,3,20],'love_field',4,'',{to:[5,0,-3]})],{music:'romance',spawn:[parked('easter_ford','ford_v8_sedan','love_field',8,{color:0x141414}),thing('rabbit','flowers',F('love_field',6,5),'Rabbit in a hatbox')]}),
  st('collect',{keys:['rabbit'],objective:'Put the rabbit back in his box'}),
  st('buy',{item:'flowers',count:1,at:'grapevine_store',objective:'Lilies for Mama. There is a new name over the shop door at Grapevine',spawn:[ped('mrs_priddy','woman_town',I('grapevine_store',0,-2),{name:'Mrs. Priddy',behavior:'work',essential:true})]}),
  ...branch([['st_went_in',talk(`clyde: I'll stop in the car.
   bonnie: She hasn't got her glasses, honey. She won't know you.
   clyde: I'd know her.`)],['st_touched_horn',talk(`clyde: I'll stop in the car. I stopped in the car last time.
   bonnie: You've got your hand on the wheel like it's hot.
   clyde: I'm only keeping it off the horn.`)]],[talk(`clyde: I'll stop in the car. I stopped in the car last time.`)]),
  talk(`mrs_priddy: I kept it on, with Mr. Hobbs to lift things. Walter would have. That's fifteen cents.
   bonnie: They're lovely.
   mrs_priddy: They're for the living. I tell everybody that. You look tired, dear. Have you far to go?`,{with:'mrs_priddy'}),
  pick('She has not got her glasses on. She has no idea who you are.',[
   ['tell','"I\'m sorry about your husband."','',{st_priddy_sorry:true},{sympathy:2}],
   ['overpay','Put twenty dollars under the counter bell and go','',{st_priddy_paid:true},{money:-20,sympathy:2}],
   ['go','"Not far, ma\'am."','',{}]]),
  go('grapevine_road','Drive to Dove Road. The families will come at four',{inVehicle:true,checkpoint:true}),
  st('collect',{keys:['b1','b2','b3'],objective:'The families will come at four. Pick bluebonnets for the blanket while you wait',spawn:[thing('b1','apple',F('grapevine_road',-10,14),'Bluebonnets'),thing('b2','apple',F('grapevine_road',4,18),'Bluebonnets'),thing('b3','apple',F('grapevine_road',-14,5),'Bluebonnets')]}),
  st('collect',{keys:['hat_lid','lettuce_leaf','sonny_loose'],objective:'The hatbox is empty. Sonny Boy is somewhere in four acres of bluebonnets. Somebody take the lid, somebody the lettuce, and somebody the rabbit',spawn:[{...thing('hat_lid','cloche',F('grapevine_road',-3,7),'Lid of a hatbox'),quest:true},{...thing('lettuce_leaf','groceries',F('grapevine_road',2,10),'A leaf of lettuce, bitten'),quest:true},{...thing('sonny_loose','rabbits',F('grapevine_road',-20,24),'Sonny Boy, pretending to be a stone'),quest:true}],say:`clyde: He went LEFT!
   henry_methvin: I got him! I got- that's a stump.
   bonnie: Don't laugh, you'll frighten him! Henry, you're laughing. I never saw you laugh.`}),
  talk(`henry_methvin: Is it always like this? Waiting on folks?
   bonnie: This is the good part, Henry. You're in the good part right now.
   clyde: I'm going to shut my eyes. Wake me if it's anybody.`),
  cut('',[shot('grapevine_road',[-16,1.8,20],'@weldon',5,`weldon: Somebody's got a flat, I guess. New fella, you want the practice?
    lusk: Yes sir. It's my first Easter on the job. I'm getting married on the thirteenth, did I tell you?
    weldon: Twice since Fort Worth.`,{fov:34}),
   shot('@clyde',[.7,1.3,1.3],'@clyde',4,`clyde: Two of them. They're not even- all right. Let's take them.`,{near:'grapevine_road',fov:28})],{music:'tension',spawn:[ped('weldon','deputy',R('grapevine_road',22,2),{name:'Patrolman Tom Weldon',faction:'civilian',behavior:'scripted',essential:true}),ped('lusk','deputy',R('grapevine_road',26,3),{name:'Patrolman Howard Lusk',faction:'civilian',behavior:'scripted',essential:true}),parked('moto1','motorcycle','grapevine_road',23),parked('moto2','motorcycle','grapevine_road',27)]}),
  talk(`clyde: "Take" them, he heard. We'd said it a dozen times. Take them for a ride. Take their hats. Give them a scare and five dollars.
   clyde: Henry never took anybody for a ride. Nobody'd told him it was a joke.`),
  pick('Henry has the rifle up. There is about one second.',[
   ['shout','"HENRY, NO!"','',{st_easter_shout:true}],
   ['run','Knock the barrel up','',{st_easter_run:true}],
   ['freeze','You are holding a rabbit','',{st_easter_froze:true}]]),
  cut('',[shot('grapevine_road',[-30,8,34],'grapevine_road',4,'',{lookUp:1}),
   shot('@bonnie',[.5,1.4,1.2],'@bonnie',5,`bonnie: He had shells in his pocket. The young one. He hadn't even loaded it. It was his first day and he didn't want an accident.`,{near:'grapevine_road',fov:26,to:[0,0,-.2]})],{music:null,flash:'gunburst',place:[act('weldon',R('grapevine_road',22,2),null,'die_back'),act('lusk',R('grapevine_road',26,3),null,'die_back')]}),
  swap('clyde',{checkpoint:true}),
  st('enter',{vehicle:'easter_ford',objective:'Get her in the car',heat:4,music:'chase',timeLimit:60}),
  go(way('grapevine_road','grapevine_store',[.6])[0],'Mama is on her way up this road. Turn her round before she sees it',{inVehicle:true,timeLimit:80,radius:18,onFail:{flags:{st_emma_saw_road:true}}}),
  ...branch([['st_emma_saw_road',talk(`emma: I saw them, Bonnie. I saw the motorcycles lying down.
   bonnie: Mama, turn round. Please turn round.
   emma: I had a ham.`,{spawn:[who('emma','Emma Parker','woman_town',R('grapevine_road',70,4),'emma_parker')]})]],[talk(`emma: What is it? Why are you waving? Is it the rabbit?
   bonnie: Go home, Mama. It's off. Go home and don't put the radio on.`,{spawn:[who('emma','Emma Parker','woman_town',R('grapevine_store',-30,4),'emma_parker')]})]),
  st('follow',{key:'church_car',path:way('grapevine_store','red_river_bridge',[.15,.35,.55,.75,.95]),min:6,max:45,inVehicle:true,heat:0,music:null,checkpoint:true,objective:'Church is letting out. Every road is full of slow Fords, with hats in them, going home to ham. Fall in behind one, and stay in the line. Nobody stops a line',onFail:{heat:3,flags:{st_left_the_line:true}},spawn:[carOn('church_car','ford_model_a','grapevine_store','red_river_bridge',.06,{driver:'church_man'}),ped('church_man','farmer',on('grapevine_store','red_river_bridge',.05),{name:'Man in his Easter tie',behavior:'drive',essential:true}),ped('kid_wave','woman_town',on('grapevine_store','red_river_bridge',.055),{name:'Girl in the back window',essential:true})],say:`henry_methvin: There's a child waving at us.
   clyde: Wave back.
   henry_methvin: ...I can't, Mr. Barrow. I can't make it go up.`}),
  cut('',[shot('@henry_methvin',[.8,1.5,1.5],'@henry_methvin',5,`henry_methvin: You said take them.
    clyde: I know what I said.
    henry_methvin: I did it like you said.`,{near:'red_river_bridge',fov:30}),
   shot('red_river_bridge',[-20,6,26],'red_river_bridge',7,`Newspaper: A farmer who saw it from his porch says the woman stood over them and laughed. Miss Marie Tolland, 20, will wear her wedding dress to the funeral.
    bonnie: I didn't laugh. Clyde? Did I laugh?
    clyde: No.
    bonnie: They'll believe I did, though. Won't they. Everybody will. From now on.`,{to:[-4,4,8]})],{teleport:'red_river_bridge',music:'sorrow',place:[act('henry_methvin',F('red_river_bridge',3,20),'clyde')]}),
  use(F('red_river_bridge',0,22),'Give the rabbit some lettuce','He has been in the hatbox since noon',{hold:3})],
 rewards:{money:0,sympathy:-25,fame:25,items:{},unlock:{flags:{st_easter:true}}},medals:[{id:'nomore',text:'Nobody else dies today',test:'noKills'},{id:'away',text:'Finish in under fourteen minutes',test:'time<840'}],
 news:{headline:'BRIDE-TO-BE MOURNS PATROLMAN',body:'Tom Weldon, 26, and Howard Lusk, 22, had stopped to offer help. Until Sunday there were people in this city who would tell you the pair were only wild. This newspaper has not met one since.'},
 epilogue:'Governor Ferguson offered a reward. Texas asked for them dead rather than alive. The rabbit did go to live in West Dallas.'}),
];
