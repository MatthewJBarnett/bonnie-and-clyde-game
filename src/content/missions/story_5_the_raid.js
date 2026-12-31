// Chapter 5, The Door. January to April 1934.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
const C='5. The Door';
const HENRY=(at,x)=>ped('henry_methvin','henry_methvin',at,{name:'Henry Methvin',faction:'gang',behavior:'follow',essential:true,...x}),RAY=(at,x)=>ped('raymond','raymond',at,{name:'Raymond Hamilton',faction:'gang',behavior:'follow',essential:true,...x});
export default [
mission(C,'st_25_inner_tube','The Inner Tube','14 January 1934','st_24b_no_dogs',{
 giver:giver('Mace Kittredge','drifter','huntsville_diner'),
 blurb:'Clyde wants to free the prisoners at the Eastham prison farm. Mace Kittredge, who was let out of there last week, brings a message from Raymond Hamilton.',
 setup:{hour:22,weather:'fog',heat:0,character:'bonnie',teleport:'huntsville_diner',weapons:{colt45:28}},
 stages:[
  talk(`dolan: Raymond Hamilton sent me, Mr. Barrow. He says you promised to get him out of Eastham, and he's still waiting.
   clyde: I know that I promised it. What does he need?
   dolan: Two pistols, hidden near the place where the prisoners work. A friend of his will find them and bring them inside.
    dolan: Raymond pays me a thousand dollars if I help you. But I'm afraid of the guard dogs.
   bonnie: Then we'll take some meat for the dogs.
   dolan: That could work, miss.`,{spawn:[ped('dolan','drifter',F('huntsville_diner',3,5),{name:'Mace Kittredge',essential:true}),parked('fog_ford','ford_v8_b400','huntsville_diner',10),thing('meat','sandwich',I('huntsville_diner',-2,-3),'Liver for the dogs'),thing('tube','tyre_kit',F('huntsville_diner',-7,6),'Bicycle tube')]}),
  st('collect',{keys:['meat','tube'],objective:'Get liver from the diner, and a bicycle tube from the scrapyard'}),
  pick('The two pistols go into the bicycle tube, so that they stay dry. Does Bonnie put in a letter as well?',[
   ['note','Put in a note for Raymond, so that he knows the day and the place','',{st_note_in_tube:true}],
   ['plain','Put in no note. If the guards find it, they must not learn anything','',{}]]),
  go(R('eastham_culvert',-60),'Drive to the prison farm with your lights off',{inVehicle:true,checkpoint:true,music:'tension',say:`dolan: He's driving in the fog without any lights! We'll crash!
   bonnie: He knows this road, Mr. Kittredge. We've been here many times.`}),
  use(R('eastham_culvert',-38,7),'Throw the liver to the dogs','Two guard dogs are tied to a long wire. Give them the meat, so that they do not bark',{hold:2,spawn:[ped('kennel','guard',F('eastham_culvert',16,14),{name:'Dog sergeant',behavior:'wander'})]}),
  st('sneak',{at:'eastham_culvert',detectors:['kennel'],objective:'Bonnie: crawl to the small bridge over the ditch without being seen',failIf:[{detected:true}],limp:true,say:`bonnie: My leg hurts, but I can do this. It's not far now.`}),
  st('plant',{item:'tyre_kit',at:F('eastham_culvert',0,2),objective:'Hide the tube with the pistols under the bridge, on the left side'}),
  use(F('eastham_culvert',4,10),'Lie flat','Hide, a guard on a horse is coming',{hold:5,music:null,say:`rider: Is somebody there?
   rider: No, it's only the fog. I'm so tired that I'm hearing things.`,spawn:[ped('rider','guard',R('eastham_culvert',18,2),{name:'Rider',behavior:'wander',faction:'civilian',essential:true})]}),
  st('lose',{key:'rider',distance:60,objective:'Go back to the car while the guard is looking the other way',failIf:[{detected:true}]}),
  swap('clyde',{checkpoint:true}),
  st('escort',{key:'dolan',at:'huntsville_diner',objective:'Drive Kittredge back to town',inVehicle:true,say:`dolan: What if the guards already know about this, and it's a trap?
   clyde: If they knew, they'd have caught Bonnie tonight. Go home and get some sleep, Kittredge.`}),
  st('steal',{vehicle:'second_ford',objective:'You need a big car for seven people. A black sedan is standing at the church meeting',spawn:[parked('second_ford','ford_v8_sedan','revival_tent',10,{color:0x141414,locked:true}),ped('deacon','preacher',F('revival_tent',4,4),{name:'Deacon',behavior:'idle',essential:true})],say:`deacon: Good evening, brother! Have you come to pray with us?
   clyde: Not tonight. Is that your car?
   deacon: It belongs to the church, brother.
   clyde: I'm sorry, but I need it more than the church does.`}),
  st('sneak',{at:R('eastham_culvert',-80),inVehicle:true,detectors:['kennel'],objective:'Hide the sedan near the prison farm. Then practise the escape route twice'}),
  st('race',{checkpoints:way('eastham_farm','huntsville_diner',[.2,.4,.6,.8,.97]),laps:1,rivals:[],timeLimit:120,objective:'Drive the escape route in the dark in less than one hundred and twenty seconds',inVehicle:true}),
  cut('',[shot('eastham_farm',[-34,3,44],'eastham_farm',6,`bonnie: You're very quiet, Clyde. Are you afraid?
    clyde: Yes. I swore that I'd never go near that place again.
    bonnie: We could still go away, and not do it.
    clyde: No. When I was in there, I lay awake every night and hoped that somebody would come and get me out.
    clyde: Now Raymond and the others are lying there and hoping. I'm going to do it.`,{to:[8,0,-6],lookUp:3})],{music:'sorrow'})],
 rewards:{money:0,sympathy:0,fame:0,items:{tyre_kit:1},unlock:{flags:{st_guns_planted:true}}},medals:[{id:'fog',text:'Only fog',test:'stealth'},{id:'none',text:'Nobody hurt',test:'noKills'}]}),

mission(C,'st_26_the_door','That Door','16 January 1934','st_25_inner_tube',{
 blurb:'This morning Clyde frees the prisoners. The pistols are in place. The prisoners cannot see the car in the fog, so Bonnie will sound the horn to show them the way.',
 setup:{hour:6.2,weather:'fog',heat:0,character:'clyde',teleport:'eastham_culvert',weapons:{bar:160,colt45:28}},
 stages:[
  cut('16 January 1934',[
   shot('eastham_culvert',[-12,2,16],'eastham_culvert',5,'',{to:[4,0,-3]}),
   shot('@bonnie',[.7,1.4,1.4],'@clyde',5,`bonnie: When I hear the first shot, I'll sound the horn, and I won't stop until you're back.
    clyde: Good. In this fog the horn is the only way that anybody can find the car.
    bonnie: Be careful, Clyde. Come back to me.`,{near:'eastham_culvert',fov:28})],{music:'tension',spawn:[parked('raid_ford','ford_v8_sedan','eastham_culvert',-55,{color:0x141414})]}),
  st('sneak',{at:F('eastham_culvert',-14,16),detectors:['line_guard_0','line_guard_1'],objective:'Crawl to the ditch before the prisoners come to work',spawn:[ped('line_guard','guard',R('eastham_culvert',34,3),{count:2,spread:9,name:'Line guard',behavior:'guard',weapon:'shotgun'}),RAY(R('eastham_culvert',40,2),{behavior:'scripted'}),HENRY(R('eastham_culvert',42,1),{behavior:'scripted'}),ped('palmer','drifter',R('eastham_culvert',44,2),{name:'Joe Palmer',faction:'gang',behavior:'scripted',essential:true}),ped('con','worker',R('eastham_culvert',47,3),{name:'Convict',count:4,spread:8,behavior:'work',essential:true})]}),
  use(F('eastham_culvert',-14,16),'Wait, and do not move','Listen for the prisoners',{hold:6,say:`Guard: Stay together! Nobody leaves the line!
   clyde: That's Raymond coughing. It's our signal. They have the pistols.`}),
  cut('',[shot('@palmer',[1,1.5,1.8],'@rudd',4,`palmer: You whipped me on the first of August, Mr. Rudd. Do you remember?
    rudd: Put that gun down, Palmer!`,{near:'eastham_culvert',fov:30}),shot('eastham_culvert',[-20,9,28],'eastham_culvert',3,'',{lookUp:1})],{flash:'gunshot',music:'shootout',spawn:[ped('rudd','guard',R('eastham_culvert',37,4),{name:'Guard Ellis Rudd',faction:'civilian',behavior:'scripted',essential:true})]}),
  pick('The prisoners have started to shoot, and the other guards are aiming at them. How does Clyde help?',[
   ['over','Shoot over the guards\' heads, to frighten them','high',{st_fired_high:true},{sympathy:3}],
   ['at','Shoot at the ground in front of their horses','low',{st_fired_low:true}]]),
  label('high'),label('low'),
  st('defend',{at:F('eastham_culvert',-14,16),seconds:30,heat:3,objective:'Keep the guards from shooting while the prisoners run',waves:[{delay:4,spawn:[ped('tower','guard',R('eastham_culvert',70,4),{count:3,spread:10,weapon:'rifle',behavior:'hostile'})]}]}),
  ...branch([['st_gave_water',talk(`Voice in the fog: Is that you, Barrow? You once gave me water in the field! I can't come with you, but I'll hold the guards up! Run!`)],['st_gave_cotton',talk(`Voice in the fog: Is that you, Barrow? You once gave me your cotton, so that they wouldn't whip me! I can't come with you, but I'll hold the guards up! Run!`)]]),
  swap('bonnie',{checkpoint:true,objective:'Bonnie: sound the horn'}),
  use('@raid_ford','Lean on the horn','Sound the horn, so that the prisoners find the car',{hold:8,teleport:R('eastham_culvert',-52,3),say:`bonnie: Come on, this way! Can you hear me?
   raymond: Bonnie! Keep sounding the horn! We can't see you!`}),
  swap('clyde'),
  talk(`raymond: There are four of us! There was a fifth one, but he fell into the ditch. I don't even know him. Leave him, and drive!
   Voice in the fog: Help! Please wait for me! I can't find the car!
   clyde: That's the fifth man. Keep sounding the horn, Bonnie. I'm going back for him.`),
  st('rescue',{key:'henry_methvin',at:R('eastham_culvert',-52,3),timeLimit:100,checkpoint:true,music:'shootout',objective:'Go back into the fog, and find the man who is calling. Follow the horn to get back to the car',failMessage:'You did not find the man in the fog.',spawn:[HENRY(R('eastham_culvert',22,8),{behavior:'cower'}),ped('fogman','guard',R('eastham_culvert',44,5),{count:3,spread:12,name:'Mounted guard',weapon:'shotgun',behavior:'hostile'})],say:`clyde: Keep calling, so that I can find you!
   henry_methvin: I'm here! In the ditch! I've hurt my foot!
   clyde: Good! Keep talking!
   henry_methvin: I don't know what to say! My name is Henry Methvin! Please hurry!`}),
  talk(`clyde: I've got you. Hold on to me, and be careful of the wire.
   henry_methvin: You came back for me! And you didn't even know who I was!
   clyde: You were calling for help.
   henry_methvin: I'll tell my mother about this, sir. I'll tell her that Clyde Barrow came back for me when nobody else would. She'll never forget it.
   clyde: The car is full. I don't know if I can take all of you.
   Mace Kittredge: You only have to take Raymond! That's what we agreed on! Leave the rest here!
   henry_methvin: Please don't leave me here, Mr. Barrow. I can lie in the trunk. They'll whip me to death for this.`),
  pick('Kittredge wants to leave the other prisoners behind. Henry Methvin, who is twenty-one, is begging you to take him.',[
   ['yes','"Be quiet, Kittredge. Everybody comes with us."','',{st_henry_welcomed:true}],
   ['choose','"You can lie in the trunk, Henry. But you\'ll have to pay me back for this."','',{st_henry_owes:true}]]),
  st('enter',{vehicle:'raid_ford',objective:'Get in the car, all of you',timeLimit:45}),
  st('race',{checkpoints:way('eastham_farm','cotton_gin',[.2,.4,.6,.8,.96]),laps:1,rivals:[],timeLimit:230,objective:'Drive the route that you practised. Two men are lying in the trunk. The guards are driving towards the horn',inVehicle:true,music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'raid_ford'}],onFail:{heat:2,flags:{st_road_forgotten:true}}}),
  ...branch([['st_road_forgotten',talk(`bonnie: You turned left, Clyde! When we practised, we turned right!
   clyde: There was somebody standing on the right!
   bonnie: That was only a scarecrow!`)]],[talk(`bonnie: One hundred and nineteen seconds! That's one second faster than we needed!
   clyde: And the car is much heavier than when we practised.`)]),
  st('buy',{item:'coffee',count:7,at:'huntsville_diner',objective:'Get breakfast and coffee for all seven of you'}),
  cut('',[shot('revival_tent',[-13,2.2,18],'revival_tent',5,`Radio announcer: Clyde Barrow has freed five prisoners from the Eastham prison farm in Texas. One of the guards, Ellis Rudd, was shot and has died.
    raymond: Palmer shot him. Rudd used to whip him every week.
    henry_methvin: What shall I do now, Mr. Barrow? I've never been free before, not since I grew up.
    clyde: You can go wherever you want, Henry. Or you can stay with us for a while.`,{fov:38,to:[4,0,-3]}),
   shot('@clyde',[.6,1.5,1.2],'@clyde',6,`bonnie: You've done it, Clyde. You got them out. How do you feel?
    clyde: I thought that I'd be happy. But a man is dead, and they'll hunt us harder than ever now.
    bonnie: And would you do it again?
    clyde: Yes. I promised it to myself, every night that I was in there.`,{near:'revival_tent',fov:26,to:[0,0,-.2]})],{teleport:'revival_tent',music:'sorrow'})],
 rewards:{money:0,sympathy:4,fame:30,items:{},unlock:{flags:{st_raid_done:true,gang_raymond:true,gang_henry_methvin:true}}},medals:[{id:'noise',text:'Do not kill anybody',test:'noKills'},{id:'road',text:'Practise the escape route well',test:'time<720'}],
 news:{headline:'CONVICTS FREED IN FOG',body:'Clyde Barrow freed five prisoners from the Eastham prison farm yesterday. A guard was killed. The director of the Texas prisons has asked the Governor for a special officer to hunt him down.'}}),

mission(C,'st_27_shares','Shares','27 February 1934','st_26_the_door',{
 giver:giver('Raymond Hamilton','raymond','kilgore_saloon'),
 blurb:'Raymond and Henry Methvin now ride with you. You want to rob a bank in Kilgore. Clyde does not trust Raymond, who wants more money for his girlfriend Mary.',
 setup:{hour:11.5,weather:'cloudy',heat:0,character:'bonnie',companions:['raymond','henry_methvin'],teleport:'kilgore_saloon',weapons:{colt45:42,shotgun:20}},
 stages:[
  talk(`raymond: This is my girl, Mary. She wants a share of the money too, Clyde, so we'll split it four ways.
   mary: There are five of us, Ray, if Bonnie gets a share as well.
   bonnie: I do most of the work, Mary. Of course I get a share.
   clyde: Bonnie looks at the bank first. Then Henry, Raymond and I go in. The money is for the people who do the work, as always.
   raymond: Then I want a bigger share, because I was the one who found this bank!`,{spawn:[ped('mary','woman_town',F('kilgore_saloon',4,6),{name:'Mary',essential:true}),parked('bank_ford','ford_v8_sedan','kilgore_saloon',10)]}),
  go('kilgore_bank','Bonnie: go into the bank as a customer',{onFoot:true,checkpoint:true}),
  use('@teller','Ask to change a five','Ask the bank clerk to change a five-dollar bill',{hold:2,spawn:[ped('teller','banker',I('kilgore_bank',0,-3),{name:'Teller',behavior:'work',essential:true}),ped('bguard','guard',I('kilgore_bank',4,2),{name:'Bank guard',behavior:'guard'}),who('rusk','Jack Rusk','man_town',I('kilgore_bank',-3,1),'jack_rusk')]}),
  st('photograph',{at:I('kilgore_bank',0,-5),objective:'Look for the vault, the guard and the back door'}),
  talk(`rusk: I own an oil field, miss, and my workers' wages are in that vault. Four thousand dollars!
    rusk: And the door is so old that a child could break it open. I've complained about it many times.
   bonnie: That's terrible, sir. I hope that nobody finds out.`,{with:'rusk'}),
  pick('Bonnie tells the others what she has seen. Which plan do you choose?',[
   ['hinge','"We break the old door open. It takes four minutes, but it\'s loud."','loud',{st_kilgore_loud:true}],
   ['quiet','"I\'ll distract the guard while you go in quietly. It takes ten minutes."','quiet',{st_kilgore_quiet:true}]]),
  label('quiet'),
  use('@bguard','Drop your purse','At twelve o\'clock most customers leave. Drop your purse with all the coins in it, so that the guard helps you to pick them up',{hold:3,checkpoint:true,music:'tension',say:`bguard: Let me help you, miss.
   bonnie: Thank you, that's so kind! Some of them rolled under the bench!`}),
  swap('clyde'),
  st('sneak',{at:I('kilgore_bank',0,-5),detectors:['teller'],radius:3,objective:'Go into the vault while the guard and the customers are picking up coins',failIf:[{detected:true}],failGoto:'drawers',say:`henry_methvin: They're all looking for coins, Mr. Barrow. Nobody sees us.
   clyde: Good. Walk slowly, Henry.`}),
  st('minigame',{game:'safecrack',opts:{difficulty:2},objective:'Open the vault door without making a noise',onDone:{money:600}}),
  talk(`teller: Sir? Customers aren't allowed behind the counter.
   clyde: I'm sorry, I went through the wrong door. I'm leaving.
   raymond: This was Raymond Hamilton, ladies and gentlemen! Tell the newspapers! H, A, M...
   clyde: Raymond! Be quiet, and come on!
   raymond: But otherwise nobody will know that it was me!`),
  jump('street'),
  label('loud'),swap('clyde',{checkpoint:true}),
  use(B('kilgore_bank',5,4),'Cut the telephone wire','Cut the telephone wire on the back wall',{hold:2}),
  label('drawers'),
  st('rob',{at:'kilgore_bank',min:600,objective:'Rob the bank and leave within four minutes',timeLimit:240,music:'shootout',onFail:{flags:{st_overstayed:true},heat:3},say:`raymond: This is a robbery! We only want the bank's money! Nobody will get hurt!
   henry_methvin: We've got that lady's purse, Mr. Barrow, and she's crying.
   clyde: Give it back to her, Henry. We don't rob customers.`}),
  label('street'),
  st('enter',{vehicle:'bank_ford',objective:'Run to the car. Bonnie is waiting with the engine running',onDone:{places:{kilgore_bank:{guarded:true}},opinions:{jack_rusk:-4}}}),
  st('lose',{key:'oil_cops',distance:200,heat:2,objective:'Escape through the oil field. Raymond is counting the money in the back seat, so watch him in the mirror',music:'chase',spawn:[parked('oil_cops','ford_police','kilgore_bank',-40,{driver:'oil_cop'}),ped('oil_cop','deputy',R('kilgore_bank',-42,4),{behavior:'drive',faction:'police'})],say:`raymond: Two for you, and one for me. I'm only counting it, Clyde!
   bonnie: Then why is your other hand inside your coat, Raymond?
   raymond: Because my hand is cold!
   clyde: Leave my mirror alone. I want to see who's behind us.`}),
  cut('',[shot('white_rock',[-9,1.8,13],'@clyde',4,`clyde: I can see you in the mirror, Raymond.`,{fov:36}),
   shot('@raymond',[.7,1.5,1.4],'@raymond',5,`clyde: You put six hundred dollars into your coat, Raymond. I saw you do it in the mirror.
    raymond: I need it for Mary! She wants nice things!`,{near:'white_rock',fov:30})],{teleport:'white_rock',music:'tension',place:[act('raymond',R('white_rock',4,3),'clyde'),act('henry_methvin',R('white_rock',-3,4),'raymond')],spawn:[ped('mary2','woman_town',R('white_rock',7,4),{name:'Mary',essential:true})]}),
  pick('Raymond has stolen six hundred dollars from the rest of you. Henry is waiting to see what you do.',[
   ['confront','Take the money back from him','hard',{st_ray_confronted:true}],
   ['split','Let him keep it, and tell him to leave: "I don\'t owe you anything now. Go."','soft',{st_ray_let_go:true}]]),
  label('hard'),st('minigame',{game:'arm_wrestle',opts:{opponent:'Raymond',difficulty:2,brawl:true},objective:'Raymond has hit you. Fight him'}),
  talk(`raymond: You always give the orders! You think that you're better than me!
   clyde: I got you out of prison, Raymond, and you stole from me. Leave, and don't come back.
raymond: I'll start my own gang! You'll read about me in the newspapers!
   clyde: Do what you like, Raymond. But not with us.
   mary2: I've called the police, Ray! I told them that you're at White Rock Lake. You said there would be a lot of money, and now there isn't any!
   raymond: You did what, Mary?`),
  st('race',{checkpoints:[R('white_rock',60),R('white_rock',130),...way('white_rock','dallas_mansion',[.35,.6])],laps:1,rivals:[],inVehicle:true,timeLimit:85,checkpoint:true,objective:'The police are coming to the lake, and there is only one road out. Leave before they close it. Raymond is standing on the side of the car',music:'chase',onDone:{places:{white_rock:{guarded:true}}},onFail:{heat:3,places:{white_rock:{guarded:true}}},say:`raymond: Let me in, Clyde! Please! She called the police on me!
   bonnie: Jump off at the next corner, Raymond. We'll slow down.
   raymond: You're not slowing down!`}),jump('gone'),
  label('soft'),talk(`raymond: You're not going to hit me?
   clyde: No. I promised to get you out of prison, and I did. You can have the money. Now I don't owe you anything.
   raymond: Then I'll tell you something too. Take the road to the east when you leave. Mary has called the police, and they're coming from the west.
   clyde: Thank you, Raymond. Good luck.`),
  st('steal',{vehicle:'ray_car',objective:'Raymond has no car. Steal one for him',spawn:[parked('ray_car','buick_roadster','dallas_mansion',12,{locked:true})]}),
  st('deliver',{vehicle:'ray_car',at:R('dallas_garage',10,3),objective:'Leave the car for Raymond on Commerce Street'}),
  label('gone'),
  talk(`henry_methvin: Do I have to leave too, Mr. Barrow?
   bonnie: No, Henry. You can stay with us.
   henry_methvin: Thank you. My father has a house in Louisiana, in the woods. Nobody ever goes there. We could rest there.`)],
 rewards:{money:420,sympathy:-1,fame:12,items:{},unlock:{flags:{gang_raymond:false,st_henry_offer:true}}},medals:[{id:'clock',text:'Finish in under fourteen minutes',test:'time<840'},{id:'clean',text:'Do not kill anybody',test:'noKills'}],
 news:{headline:'KILGORE PAYROLL TAKEN',body:'The Barrow gang robbed the bank in Kilgore yesterday and took the wages of the oil workers. Mr. Jack Rusk says that he had told a young lady how weak the vault door was.'}}),

mission(C,'st_28_the_quiet_man','The Quiet Man','10 March 1934','st_27_shares',{
 blurb:'The State of Texas has hired Frank Hamer, a former Texas Ranger, to find Bonnie and Clyde. He has been following them for weeks, and they have just noticed it.',
 setup:{hour:7,weather:'clear',heat:0,character:'clyde',companions:['henry_methvin'],teleport:'cattle_ranch',weapons:{bar:80,colt45:28}},
 stages:[
  cut('The State of Texas hires a hunter',[
   shot('dallas_court',[-10,3,16],'dallas_court',4,`sutter: Clyde Barrow took five men out of my prison, Mr. Hamer, and one of my guards is dead.
    sutter: I want you to find him. The Governor will let you do whatever you think necessary.
    hamer: What car do they drive?`,{lookUp:5,to:[3,0,-3]}),
   shot('@hamer',[.8,1.6,1.6],'@hamer',6,`sutter: It's always a Ford V8. But you should know that there's a woman with him, Bonnie Parker.
    hamer: I've read about her.
    sutter: Would you shoot at a woman, Mr. Hamer?
    hamer: I don't want to. But if she's sitting next to him, I may have to. What color is the Ford? If I find the car, I'll find them.`,{near:'dallas_court',fov:28,to:[0,0,-.3]})],{grade:'noir',teleport:'dallas_court',music:'tension',spawn:[who('sutter','Warden Cole Sutter','banker',I('dallas_court',2,2),'cole_sutter'),ped('hamer','hamer',I('dallas_court',0,1),{name:'Frank Hamer',faction:'civilian',essential:true})]}),
  ...branch([['st_cory_gentle',talk(`sutter: They kidnapped Sheriff Cory last year. He says that they treated him well, and now he feels sorry for them.
   hamer: Then I can't use him. A man who likes them won't help me to catch them. Who else has seen them?`)],['st_cory_wire',talk(`sutter: They kidnapped Sheriff Cory last year, and tied him to a tree with fence wire.
   hamer: Did they hurt him?
   sutter: No. He says that he could have got loose by himself.
   hamer: So they don't kill people who are no danger to them. Then they'll stop for somebody who needs help. I can use that.`)]]),
  st('photograph',{at:F('cattle_ranch',-20,24),objective:'Go back to the place where you camped last week. Somebody has been there since then',grade:'color',teleport:'cattle_ranch',checkpoint:true,spawn:[parked('camp_ford','ford_v8_sedan','cattle_ranch',10),thing('notecard','road_map',F('cattle_ranch',-17,27),'Index card'),prop('ash','campfire',F('cattle_ranch',-20,24))]}),
  st('collect',{keys:['notecard'],objective:'Pick up the card that somebody has left there'}),
  talk(`bonnie: Listen, Clyde. "She smokes Camels. He smokes Bull Durham. They feed a rabbit. They always park facing the road."
    bonnie: Somebody is following us and writing down everything we do!
   clyde: It must be a policeman. How does he know about our rabbit?
   henry_methvin: There's something on the back as well.
   bonnie: "They always go home to their families." He's right, Clyde.
   clyde: Then let's find out who he is. We'll follow him for once. But stay a long way back.
    clyde: If he notices us, he'll know all our tricks, and he'll never believe a false trail again.`),
  st('follow',{key:'gray_ford',path:way('cattle_ranch','red_river_bridge',[.2,.4,.6,.8,.95]),min:40,max:170,objective:'That is his car on the road. Follow it without being noticed',inVehicle:true,music:'tension',onFail:{flags:{st_hamer_knew:true}},spawn:[carOn('gray_ford','ford_v8_sedan','cattle_ranch','red_river_bridge',.12,{color:0x6d7072,driver:'hamer_d'}),ped('hamer_d','hamer',on('cattle_ranch','red_river_bridge',.1),{name:'Frank Hamer',faction:'civilian',behavior:'drive',essential:true})]}),
  st('sneak',{at:R('red_river_bridge',-14,3),detectors:['hamer_w'],objective:'He has got out to look at an old car that you left behind. Go to his car while he is away',spawn:[ped('hamer_w','hamer',F('red_river_bridge',4,18),{name:'Frank Hamer',faction:'civilian',behavior:'idle',essential:true}),thing('file','road_map',R('red_river_bridge',-14,2),'Map with a circle on it')],checkpoint:true}),
  st('collect',{keys:['file'],objective:'Look at the things on the seat'}),
  ...branch([['st_hamer_knew',talk(`henry_methvin: His car door was open, Mr. Barrow, and the window was down. Maybe he wanted us to look inside.
   clyde: Then he noticed that we were following him.
   bonnie: He's cleverer than the others, Clyde. He frightens me.`)]]),
  talk(`clyde: There's a circle on this map, from Dallas to Joplin to Louisiana, and back to Dallas.
    clyde: He has written down every date when we were there. We always drive in the same circle, and I never noticed.
   bonnie: Then he can work out where we'll be next.
   clyde: Not if he thinks that we've gone somewhere else.`),
  pick('You want to lead the hunter to the wrong place. Where will he think that you have gone?',[
   ['west','To Boise City, in the west','west',{st_trail_west:true}],
   ['north','To the Ozark mountains. Granny Fitch, who makes whiskey there, will lie for you','north',{st_trail_north:true}]]),
  label('west'),go('boise_store','Drive to Boise City',{inVehicle:true,weather:'duststorm',checkpoint:true}),
  use('@hattie','Buy a month of groceries, loudly','Buy food for a month, and let Hattie Yoder, the shopkeeper, recognise you',{hold:2,spawn:[who('hattie','Hattie Yoder','woman_town',I('boise_store',0,-2),'hattie_yoder')],say:`hattie: You're Bonnie and Clyde, aren't you? You were here two years ago.
   bonnie: Yes. We like it here. We're going to stay for the whole spring.
   hattie: If a policeman asks me, I'll have to tell him that.`}),
  st('plant',{item:'road_map',at:F('dust_farm',0,4),objective:'Leave a map and some food at Aunt Nettie\'s old farm, so that it looks as if you were living there'}),jump('laid'),
  label('north'),go('ozark_still','Drive up to Granny Fitch\'s still',{inVehicle:true,checkpoint:true}),
  st('buy',{item:'moonshine',count:1,at:'ozark_still',objective:'Buy a jar of whiskey from Granny Fitch, and ask her to lie for you',spawn:[who('fitch','Granny Fitch','moonshiner',F('ozark_still',2,4),'granny_fitch',{faction:'civilian'})],say:`fitch: If a policeman comes, I'll tell him that you've gone up to the cave, with a preacher and a goat. If I put a goat in, he'll believe me.`}),
  st('plant',{item:'road_map',at:F('ozark_mine_cave',0,4),objective:'Make a camp at the cave, so that it looks as if you were living there'}),
  label('laid'),
  swap('bonnie'),
  st('minigame',{game:'poem',opts:{theme:'to_a_lawman',lines:2},objective:'Leave things in the camp for the hunter to find',music:'blues'}),
  swap('clyde'),
  st('photograph',{at:R('state_line_store',0,3),teleport:F('state_line_store',-30,36),objective:'Wait on the hill, and look for the hunter through the field glasses',music:'tension',spawn:[ped('fk_drover','farmer',R('state_line_store',-26,5),{name:'Man with two cows',behavior:'work',essential:true}),parked('fk_gray','ford_v8_sedan','state_line_store',3,{color:0x6d7072,locked:true}),ped('fk_drummer','man_town',F('state_line_store',4,3),{name:'Travelling man',behavior:'idle',essential:true})],say:`henry_methvin: Is that him, next to the cows?
   clyde: No, that's a farmer, Henry.
   bonnie: There he is, on the open road. He isn't even hiding.`}),
  cut('',[shot('state_line_store',[-24,4,30],'@hamer_c',6,`bonnie: He's stopped where the road divides. Now he has to decide which way to go.
    henry_methvin: He's looking up here, Mr. Barrow!
    clyde: He can't see us from there.
    bonnie: He's lifting his hat to us, Clyde. He knows that we're here.`,{fov:30}),
   shot('@hamer_c',[1,1.6,2],'@hamer_c',5,`hamer: They want me to think that they've gone away for the spring.
    hamer: But at Easter Bonnie Parker will want to see her mother. I'll wait for them near Dallas.`,{near:'state_line_store',fov:26,to:[0,0,-.4]})],{teleport:F('state_line_store',-30,36),music:'sorrow',grade:'noir',spawn:[ped('hamer_c','hamer',R('state_line_store',0,3),{name:'Frank Hamer',faction:'civilian',essential:true})]})],
 rewards:{money:0,sympathy:0,fame:4,items:{road_map:1},unlock:{flags:{st_hamer_hunting:true}}},medals:[{id:'card',text:'Do not let him see you',test:'stealth'},{id:'cool',text:'Do not shoot',test:'noKills'}]}),

mission(C,'st_29_easter','Easter Sunday','1 April 1934','st_28_the_quiet_man',{
 giver:giver('Billie Jean','woman_town','parker_house'),
 blurb:'It is Easter Sunday. Bonnie wants to meet her mother for a picnic, and she has a white rabbit for her. Henry Methvin is with you.',
 setup:{hour:9,weather:'clear',heat:0,character:'bonnie',companions:['henry_methvin'],teleport:'love_field'},
 stages:[
  cut('Easter Sunday, 1 April 1934',[
   shot('@bonnie',[.8,1.4,1.5],'@bonnie',5,`bonnie: I'm giving you to my mother, Sonny Boy. She has a garden, and nobody will shoot at you there.
    clyde: That rabbit has bitten me, Bonnie.
    bonnie: He doesn't like cars. You'll see, Mama will love him.`,{near:'love_field',fov:32}),
   shot('love_field',[-14,3,20],'love_field',4,'',{to:[5,0,-3]})],{music:'romance',spawn:[parked('easter_ford','ford_v8_sedan','love_field',8,{color:0x141414}),thing('rabbit','flowers',F('love_field',6,5),'Rabbit in a box')]}),
  st('collect',{keys:['rabbit'],objective:'Put the rabbit back in his box'}),
  st('buy',{item:'flowers',count:1,at:'grapevine_store',objective:'Buy flowers for your mother at the store in Grapevine',spawn:[ped('mrs_priddy','woman_town',I('grapevine_store',0,-2),{name:'Mrs. Priddy',behavior:'work',essential:true})]}),
  ...branch([['st_went_in',talk(`clyde: I'll wait in the car, Bonnie. This is the Priddys' store. Raymond shot her husband here.
   bonnie: Then we'll go somewhere else.
   clyde: No. It's the only store that's open today. But I can't look her in the face.`)],['st_touched_horn',talk(`clyde: I'll wait in the car, Bonnie. This is the Priddys' store. I sat in the car that night too, while Raymond shot her husband.
   bonnie: You're shaking, Clyde.
   clyde: I sounded the horn that night, and Raymond got frightened and shot. I think about it every day.`)]],[talk(`clyde: I'll wait in the car, Bonnie. This is the Priddys' store. I sat in the car that night too, while Raymond shot her husband.`)]),
  talk(`mrs_priddy: Good morning, dear. I look after the store alone since my husband died. The lilies are fifteen cents.
   bonnie: They're beautiful. They're for my mother.
   mrs_priddy: That's nice. You look tired, dear. Do you have far to go?`,{with:'mrs_priddy'}),
  pick('Mrs. Priddy is not wearing her glasses, and she does not recognise Bonnie from the newspapers.',[
   ['tell','"I\'m sorry about your husband, Mrs. Priddy."','',{st_priddy_sorry:true},{sympathy:2}],
   ['overpay','Secretly leave twenty dollars for her on the counter','',{st_priddy_paid:true},{money:-20,sympathy:2}],
   ['go','"No, it isn\'t far. Goodbye, ma\'am."','',{}]]),
  go('grapevine_road','Drive to Dove Road, where you will meet your families at four o\'clock',{inVehicle:true,checkpoint:true}),
  st('collect',{keys:['b1','b2','b3'],objective:'You are early. Pick flowers for the picnic while you wait',spawn:[thing('b1','apple',F('grapevine_road',-10,14),'Bluebonnets'),thing('b2','apple',F('grapevine_road',4,18),'Bluebonnets'),thing('b3','apple',F('grapevine_road',-14,5),'Bluebonnets')]}),
  st('collect',{keys:['hat_lid','lettuce_leaf','sonny_loose'],objective:'The rabbit has jumped out of his box. Catch him together',spawn:[{...thing('hat_lid','cloche',F('grapevine_road',-3,7),'Lid of the box'),quest:true},{...thing('lettuce_leaf','groceries',F('grapevine_road',2,10),'Lettuce'),quest:true},{...thing('sonny_loose','rabbits',F('grapevine_road',-20,24),'Sonny Boy, the rabbit'),quest:true}],say:`clyde: There he is! He ran to the left!
   henry_methvin: I've got him! No, that's only a stone!
   bonnie: Be careful, Henry, you'll frighten him! You're laughing! I've never seen you laugh before!`}),
  talk(`henry_methvin: Is this what you do when nobody is chasing you, Miss Bonnie? Picnics and rabbits?
   bonnie: Yes, Henry. These are the best days we have.
   clyde: I'm going to sleep for an hour. Wake me if somebody comes.`),
  cut('',[shot('grapevine_road',[-16,1.8,20],'@weldon',5,`weldon: There's a car standing by the road. Maybe they need help. Do you want to talk to them, Howard?
    lusk: Yes, please. It's my first Easter as a policeman. And I'm getting married in twelve days!
    weldon: You've told me that twice today.`,{fov:34}),
   shot('@clyde',[.7,1.3,1.3],'@clyde',4,`clyde: Two policemen are coming. They don't know who we are. Let's take them, Henry.`,{near:'grapevine_road',fov:28})],{music:'tension',spawn:[ped('weldon','deputy',R('grapevine_road',22,2),{name:'Patrolman Tom Weldon',faction:'civilian',behavior:'scripted',essential:true}),ped('lusk','deputy',R('grapevine_road',26,3),{name:'Patrolman Howard Lusk',faction:'civilian',behavior:'scripted',essential:true}),parked('moto1','motorcycle','grapevine_road',23),parked('moto2','motorcycle','grapevine_road',27)]}),
  talk(`bonnie: Clyde means that we kidnap them and let them go again, Henry! We take their guns, and we drive them somewhere, and nobody gets hurt!
   clyde: Henry, put the rifle down! That's not what I meant!`),
  pick('Clyde meant that you should kidnap the two policemen. But Henry has understood that he should shoot them, and he is aiming his rifle.',[
   ['shout','Shout, "Henry, no!"','',{st_easter_shout:true}],
   ['run','Push his rifle away','',{st_easter_run:true}],
   ['freeze','Hold the rabbit, and do nothing','',{st_easter_froze:true}]]),
  cut('',[shot('grapevine_road',[-30,8,34],'grapevine_road',4,'',{lookUp:1}),
   shot('@bonnie',[.5,1.4,1.2],'@bonnie',5,`bonnie: They're both dead, Clyde! The young one's gun wasn't even loaded. He had the bullets in his pocket.`,{near:'grapevine_road',fov:26,to:[0,0,-.2]})],{music:null,flash:'gunburst',place:[act('weldon',R('grapevine_road',22,2),null,'die_back'),act('lusk',R('grapevine_road',26,3),null,'die_back')]}),
  swap('clyde',{checkpoint:true}),
  st('enter',{vehicle:'easter_ford',objective:'Get Bonnie into the car',heat:4,music:'chase',timeLimit:60}),
  go(way('grapevine_road','grapevine_store',[.6])[0],'Emma is on her way to the picnic on this road. Stop her before she sees the dead policemen',{inVehicle:true,timeLimit:80,radius:18,onFail:{flags:{st_emma_saw_road:true}}}),
  ...branch([['st_emma_saw_road',talk(`emma: I saw them, Bonnie. I saw two policemen lying on the ground.
   bonnie: Please turn round, Mama. Go home, quickly.
   emma: I baked a ham for you.`,{spawn:[who('emma','Emma Parker','woman_town',R('grapevine_road',70,4),'emma_parker')]})]],[talk(`emma: Why are you waving at me, Bonnie? What has happened?
   bonnie: Something terrible, Mama. We can't have the picnic. Please go home, and don't tell anybody that you were here.`,{spawn:[who('emma','Emma Parker','woman_town',R('grapevine_store',-30,4),'emma_parker')]})]),
  st('follow',{key:'church_car',path:way('grapevine_store','red_river_bridge',[.15,.35,.55,.75,.95]),min:6,max:45,inVehicle:true,heat:0,music:null,checkpoint:true,objective:'People are driving home from church, and the police are looking for a fast car. Drive slowly between the other cars, so that nobody notices you',onFail:{heat:3,flags:{st_left_the_line:true}},spawn:[carOn('church_car','ford_model_a','grapevine_store','red_river_bridge',.06,{driver:'church_man'}),ped('church_man','farmer',on('grapevine_store','red_river_bridge',.05),{name:'Man in his Easter tie',behavior:'drive',essential:true}),ped('kid_wave','woman_town',on('grapevine_store','red_river_bridge',.055),{name:'Girl in the back window',essential:true})],say:`henry_methvin: There's a child in that car, waving at us.
   clyde: Then wave back, Henry, or they'll wonder what's wrong with us.
   henry_methvin: I can't, Mr. Barrow. My hand won't stop shaking.`}),
  cut('',[shot('@henry_methvin',[.8,1.5,1.5],'@henry_methvin',5,`henry_methvin: You said that we should take them, Mr. Barrow.
    clyde: I meant that we should kidnap them, Henry. We've done it many times.
    henry_methvin: I didn't know that. I thought that you wanted me to shoot them.`,{near:'red_river_bridge',fov:30}),
   shot('red_river_bridge',[-20,6,26],'red_river_bridge',7,`Newspaper: A farmer says that Bonnie Parker stood over the dead policemen and laughed.
    Newspaper: One of them, Howard Lusk, was going to be married in twelve days. His bride will wear her wedding dress to his funeral.
    bonnie: That isn't true! I never laughed! Clyde, you were there!
    clyde: I know that you didn't, Bonnie.
    bonnie: But everybody will believe it. People used to like us, and now they'll hate us.`,{to:[-4,4,8]})],{teleport:'red_river_bridge',music:'sorrow',place:[act('henry_methvin',F('red_river_bridge',3,20),'clyde')]}),
  use(F('red_river_bridge',0,22),'Give the rabbit some lettuce','Give the rabbit some lettuce. He has been in the box since noon',{hold:3})],
 rewards:{money:0,sympathy:-25,fame:25,items:{},unlock:{flags:{st_easter:true}}},medals:[{id:'nomore',text:'Do not hurt anybody else',test:'noKills'},{id:'away',text:'Finish in under fourteen minutes',test:'time<840'}],
 news:{headline:'BRIDE-TO-BE MOURNS PATROLMAN',body:'Tom Weldon, 26, and Howard Lusk, 22, had stopped to help people in a parked car, and were shot dead. Many people in Dallas used to admire Bonnie and Clyde. Since Sunday nobody does.'},
 epilogue:'The Governor of Texas offered a reward for Bonnie and Clyde, dead or alive. The rabbit went to live with Bonnie\'s mother.'}),
];
