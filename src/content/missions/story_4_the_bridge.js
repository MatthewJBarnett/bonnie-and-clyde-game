// Chapter 4, The Bridge. June to November 1933.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
const C='4. The Bridge';
const BUCK=(at,x)=>ped('buck','buck',at,{name:'Buck Barrow',faction:'gang',behavior:'follow',essential:true,...x}),BLANCHE=(at,x)=>ped('blanche','blanche',at,{name:'Blanche Barrow',faction:'gang',behavior:'follow',essential:true,...x}),WD=(at,x)=>ped('wd_jones','wd_jones',at,{name:'W.D. Jones',faction:'gang',behavior:'follow',essential:true,...x});
export default [
mission(C,'st_19_wellington','The Bridge That Wasn\'t There','10 June 1933','st_18_undertaker',{
 giver:giver('W.D. Jones','wd_jones','cattle_ranch'),
 blurb:'Clyde, Bonnie and W.D. are late for a meeting with Buck. Clyde is driving much too fast, and the bridge ahead has been closed.',
 setup:{hour:21.5,weather:'clear',heat:0,character:'clyde',companions:['wd_jones'],teleport:'grapevine_bank',weapons:{colt45:28,shotgun:12}},
 stages:[
  st('enter',{vehicle:'bridge_ford',objective:'Get in the car. Buck is waiting for you north of the river',spawn:[parked('bridge_ford','ford_v8_b400','grapevine_bank',10)]}),
  st('race',{checkpoints:way('grapevine_bank','red_river_bridge',[.2,.4,.6,.8,.93]),laps:1,rivals:[],timeLimit:200,objective:'You are late. Drive to the Wellington bridge',inVehicle:true,music:'explore',say:`bonnie: I was asleep, Clyde. Where are we?
   clyde: Still in Texas. Buck is waiting for us across the river, and we're late.
   bonnie: Then don't drive so fast in the dark.
   wd_jones: Clyde, there was a sign back there. I think it said "Detour".
   clyde: What did you say, W.D.?
   wd_jones: The sign said "Detour"! The road is closed!`}),
  cut('10 June 1933',[
   shot('red_river_bridge',[-26,7,30],'red_river_bridge',3,`bonnie: Clyde, stop! The bridge is gone!`,{to:[4,0,4]}),
   shot('@bridge_ford',[-6,2,-9],'@bridge_ford',2.6,'',{near:'red_river_bridge',to:[2,-1,3]}),
   shot('red_river_bridge',[12,1.2,14],'red_river_bridge',4,'',{to:[0,4,8],lookUp:-3})],{flash:'crash',music:null,teleport:'red_river_bridge',place:[act('bonnie',F('red_river_bridge',2,16),null,'die_back')]}),
  st('wait',{seconds:5,objective:'Stand up',music:'sorrow',say:`wd_jones: Clyde! Bonnie is still in the car! She can't get out!
   clyde: Bonnie! I'm coming!`}),
  use('@wreck','Lift the door off Bonnie','The battery has broken, and its acid is burning Bonnie\'s leg. Pull her out',{hold:5,timeLimit:60,spawn:[car('wreck','ford_v8_b400',F('red_river_bridge',4,18),1.1,{locked:true}),ped('pritch','farmer',F('red_river_bridge',-8,14),{name:'Tom Pritchard',essential:true}),ped('pritch_son','farmer',F('red_river_bridge',-10,15),{name:'His son-in-law',essential:true})],say:`bonnie: Clyde, it's burning my leg! Please help me! Get me out!
   clyde: I can't lift it alone! W.D., pull with me!
   pritch: I live up at the farm, I heard the crash! I'll lift this side!`}),
  st('rescue',{key:'bonnie',at:'pritchard_farm',objective:'Carry Bonnie to the farmhouse',checkpoint:true,onFoot:true,weather:'clear',say:`clyde: Stay awake, Bonnie. Talk to me. We're almost at the house.
   bonnie: My leg hurts so much, Clyde.`}),
  cut('',[shot('pritchard_farm',[-9,2,13],'pritchard_farm',4,`mrs_pritch: Put her on the bed. Oh, dear Lord. The acid has burned her leg down to the bone.`,{to:[3,0,-4]}),
   shot('@mrs_pritch',[.8,1.5,1.6],'@mrs_pritch',5,`mrs_pritch: I can clean it with baking soda and put some salve on it. But this girl needs a doctor.
    clyde: No doctor, ma'am. He would call the police.
    mrs_pritch: Then you'd better help me, and do what I tell you.`,{near:'pritchard_farm',fov:32})],{spawn:[who('mrs_pritch','Cora Pritchard','woman_town',I('pritchard_farm',1,-1),'cora_pritchard'),thing('soda','salve',I('pritchard_farm',-4,-3),'Baking soda'),thing('cloth','bandage',B('pritchard_farm',3,5),'Sheets for bandages')],place:[act('bonnie',I('pritchard_farm',0,0),null,'sleep')]}),
  st('collect',{keys:['soda','cloth'],objective:'Get baking soda, and tear a sheet into bandages',timeLimit:120}),
  st('collect',{keys:['bn_soda','bn_strip','bn_salve'],timeLimit:70,objective:'Clean and bandage Bonnie\'s leg. The others hold the lamp, hold Bonnie and hand you what you need',onFail:{flags:{st_hands_shook:true}},spawn:[{...thing('bn_soda','baking_soda',I('pritchard_farm',2,1),'Bowl of baking soda and water'),quest:true},{...thing('bn_strip','bandage_roll',I('pritchard_farm',-2,2),'Bandages'),quest:true},{...thing('bn_salve','salve',I('pritchard_farm',-3,-3),'Mrs. Pritchard\'s salve'),quest:true}],say:`bonnie: Is it bad, Clyde? You look so frightened.
   clyde: You'll be all right, Bonnie. It's almost done.
   mrs_pritch: That's right, mister. Keep going. You're doing it well.`}),
  talk(`wd_jones: Clyde, the farmer's son-in-law has climbed out of the window and taken his car! He's gone to call the police!`),
  pick('A police car is coming up to the house. The policemen think that there has been an ordinary accident, and do not know who you are.',[
   ['bluff','Meet them at the door without a weapon in your hand','bluff',{st_bridge_bluff:true}],
   ['hide','Hide behind the smokehouse, and surprise them from the side','hide',{st_bridge_hide:true}]]),
  label('bluff'),go(F('pritchard_farm',0,8),'Go out to meet them',{onFoot:true,spawn:[parked('law_car','ford_police','pritchard_farm',14)]}),jump('take'),
  label('hide'),go(F('pritchard_farm',12,10),'Hide behind the smokehouse before their headlights reach you',{onFoot:true,radius:4,timeLimit:22,onFail:{flags:{st_lamps_caught:true}},spawn:[parked('law_car2','ford_police','pritchard_farm',14)]}),
  label('take'),
  st('hold_up',{key:'sheriff_cory',objective:'Take the policemen\'s guns, and do not hurt them',checkpoint:true,spawn:[ped('sheriff_cory','deputy',F('pritchard_farm',4,14),{name:'Sheriff Dick Cory',faction:'civilian'}),ped('marshal_hardin','deputy',F('pritchard_farm',7,15),{name:'Marshal Paul Hardin',faction:'civilian'})],failIf:[{dead:'sheriff_cory'},{dead:'marshal_hardin'}]}),
  st('steal',{vehicle:'their_car',objective:'Put Bonnie in the back of the police car, between the two policemen',spawn:[parked('their_car','ford_police','pritchard_farm',22,{locked:false})]}),
  go(R('enid_armory',-60),'Drive north to Buck. Drive gently, because every bump hurts Bonnie',{inVehicle:true,checkpoint:true,failIf:[{vehicleDestroyed:'their_car'}],music:'tension',say:`sheriff_cory: She has a high fever, Barrow. She needs a hospital.
   clyde: I know that, Sheriff. But if I take her to a hospital, they'll put her in the electric chair.
   bonnie: You're holding my head very gently, Sheriff. What's your name?
   sheriff_cory: Dick Cory, miss.
   bonnie: Thank you, Dick Cory.
   sheriff_cory: They'll ask me about tonight, Barrow. I'll tell them how you treated us. I never swear to more than I saw with my own eyes.
   marshal_hardin: Neither do I. We're not the kind who make things up in court.`}),
  pick('You have reached Buck. He has his gun out and asks, "What do we do with these two policemen, Clyde?"',[
   ['gentle','"They looked after Bonnie. Tie them up near the road, where somebody will find them soon."','',{st_cory_gentle:true},{sympathy:4}],
   ['wire','"Tie them to the tree with fence wire, so that they can\'t get loose."','',{st_cory_wire:true},{sympathy:-2}]],{spawn:[BUCK(R('enid_armory',-64,3)),BLANCHE(R('enid_armory',-66,3)),ped('cory','deputy',R('enid_armory',-58,5),{name:'Sheriff Dick Cory',faction:'civilian',essential:true})]}),
  use('@cory','Tie him to the tree','Tie the policemen to a tree near the road',{hold:3}),
  cut('',[shot('@bonnie',[.8,1.3,1.4],'@bonnie',5,`bonnie: Clyde, will I lose my leg?
    clyde: No, Bonnie. I won't let that happen.
    bonnie: Will I be able to walk?
    clyde: If you can't, I'll carry you.`,{near:'enid_armory',fov:28}),
   shot('enid_armory',[-26,10,34],'enid_armory',5,'',{to:[-6,4,8]})],{music:'sorrow'})],
 rewards:{money:0,sympathy:0,fame:12,items:{salve:1},unlock:{flags:{st_bonnie_burned:true}}},medals:[{id:'mercy',text:'Kill nobody',test:'noKills'},{id:'hurry',text:'Reach Buck in under thirteen minutes',test:'time<780'}],
 epilogue:'Bonnie\'s leg was burned to the bone. She could never walk properly again, and Clyde often had to carry her.'}),

mission(C,'st_20_burn_salve','Burn Salve','15 June 1933','st_19_wellington',{
 blurb:'Bonnie has had a high fever for five days because of her burned leg. You are hiding in a cabin in Arkansas, and she needs help.',
 setup:{hour:4.5,weather:'rain',heat:0,character:'bonnie',teleport:'ozark_cabin'},
 stages:[
  cut('15 June 1933',[
   shot('ozark_cabin',[-13,2.4,18],'ozark_cabin',4,'',{to:[5,0,-4]}),
   shot('@bonnie',[.5,1.6,1.1],'@bonnie',5,`bonnie: I'm so hot. There are words flying around on the ceiling. They're from my poem, and I can't catch them.`,{near:'ozark_cabin',fov:34,to:[0,.5,0]})],
   {grade:'sepia',music:'sorrow',spawn:[BUCK(F('ozark_cabin',-4,5)),BLANCHE(I('ozark_cabin',2,0),{behavior:'work'}),WD(F('ozark_cabin',4,5))],place:[act('bonnie',I('ozark_cabin',0,-1),null,'sleep')]}),
  st('collect',{keys:['fw_river','fw_mother','fw_door','fw_shoes','fw_quiet'],timeLimit:70,objective:'Bonnie is dreaming in her fever. Catch the words of her poem before they fly out of the window',music:'sorrow',onFail:{flags:{st_fever_word_lost:true}},spawn:[['fw_river','"river"',-4,2],['fw_mother','"mother"',4,-3],['fw_door','"door"',-3,-4],['fw_shoes','"red shoes"',4,3],['fw_quiet','An empty word',0,4]].map(([k,l,r,o])=>({...thing(k,'poem_sheet',I('ozark_cabin',r,o),l),quest:true})),say:`bonnie: I have that one! That word is mine!
   Somebody singing: Shall we gather at the river...
   bonnie: Please stop singing! I can't hear my words!`}),
  ...branch([['st_fever_word_lost',talk(`bonnie: One of them flew away! Did you see where it went?
   Somebody singing: Hush, Bonnie. You have a fever. You're dreaming.
   bonnie: But I need it for my poem!`)]],[talk(`bonnie: "River", "mother", "door", "red shoes". And this one is empty. It's the last word of the poem, and I don't know what it is.`)]),
  use('@blanche','Take Blanche\'s hand','Wake up. Blanche is sitting beside the bed',{hold:2,say:`blanche: You're awake, Bonnie! It's me, Blanche. You've been dreaming for hours.
   bonnie: Am I going to die, Blanche?
   blanche: I don't know, Bonnie. You're very ill.
   bonnie: Please stay with me, and sing something.`}),
  swap('clyde',{grade:'color',checkpoint:true}),
  talk(`buck: She needs medicine, Clyde. She screams in her sleep.
   clyde: There's Dr. Finch, who has a drugstore in Joplin. He helps people without telling the police.
   blanche: She keeps asking for her sister Billie. Maybe it would help her more to have Billie here.
   clyde: Joplin is north and Dallas is south. I can't do both.`),
  pick('You only have enough time for one journey. Whom do you fetch?',[
   ['doctor','Drive to Joplin and fetch Dr. Finch','doc',{st_fetched_doc:true}],
   ['sister','Drive to West Dallas and fetch Bonnie\'s sister Billie','sis',{st_fetched_sister:true}]]),
  label('doc'),
  go('platte_doctor','Drive to Dr. Finch\'s drugstore in Joplin',{checkpoint:true,spawn:[who('finch','Doc Hollis Finch','doctor',I('platte_doctor',1,-2),'hollis_finch'),ped('beat','deputy',R('platte_doctor',14,4),{name:'Patrolman',behavior:'wander',faction:'police'})]}),
  st('sneak',{at:I('platte_doctor',0,-1),detectors:['beat'],objective:'Go into the drugstore without the policeman recognising you'}),
  talk(`finch: So your girl has a burn that's larger than my hand, and she has had a fever for five days? Then she could die of it, son.
   clyde: That's why I'm here. Please come with me, Doctor.
   finch: I have a weak heart, and it's a long way. But I'll come. Wait, there's a policeman at the door! Hide behind that curtain!`,{with:'finch'}),
  go(I('platte_doctor',-5,-5),'A policeman is coming in. Hide behind the curtain',{onFoot:true,radius:3,timeLimit:12,onFail:{flags:{st_seen_at_finch:true}},music:'tension'}),
  ...branch([['st_seen_at_finch',[talk(`beat: Good evening, Doctor. I've got a bad cough. Who is that man behind the curtain?
   finch: A patient. He has a very infectious disease, Officer. Don't go near him.
   beat: He looks like somebody I've seen on a poster.
   finch: If you stay here, you'll catch it too. Come back tomorrow for your cough.`),go(B('platte_doctor',4,8),'The policeman is standing outside and thinking about your face. Leave with the doctor by the back door',{onFoot:true,timeLimit:25,radius:6,onFail:{heat:1.5}})]]],
   [st('survive',{seconds:14,objective:'Stand still behind the curtain, and do not knock over any bottles',say:`beat: Good evening, Doctor. I've got a bad cough.
   finch: Take two spoons of this, Officer. It will help you to sleep.
   beat: It tastes terrible!
   finch: Then it's working. Go home to bed. Good night, Officer.`})]),
  st('escort',{key:'finch',at:'ozark_cabin',objective:'Bring the doctor to the cabin quickly. But if you drive too wildly, his heart will suffer',inVehicle:true,checkpoint:true,timeLimit:190,failIf:[{dead:'finch'}],onFail:{flags:{st_help_late:true}},onDone:{opinions:{hollis_finch:8}},say:`finch: Must you drive so fast, young man?
   clyde: She's dying, Doctor!
   finch: Then drive as fast as you like. I'll hold on.`}),
  jump('nurse'),
  label('sis'),
  go(R('parker_house',-50),'Drive to West Dallas, and stop one street before the Parkers\' house',{checkpoint:true,inVehicle:true,spawn:[ped('watch','deputy',R('parker_house',16,4),{name:'Plain-clothes man',behavior:'guard',faction:'police'}),who('emma','Emma Parker','woman_town',I('parker_house',1,1),'emma_parker'),ped('billie','woman_town',B('parker_house',3,4),{name:'Billie Jean',essential:true})]}),
  st('sneak',{at:B('parker_house',2,3),detectors:['watch'],objective:'The police are watching the front of the house. Go in through the backyards'}),
  talk(`emma: Clyde! Is Bonnie alive?
   clyde: Yes, Mrs. Parker. But she's very ill, and she's asking for Billie.
   emma: I'm her mother. I'm coming too.
   clyde: The police are watching you, Mrs. Parker. If you leave this house, they'll follow you to Bonnie.
   emma: Then Billie must go. Billie Jean, get your coat! And you, Clyde, listen to me.
    emma: The night they arrested you, you washed your cup in my kitchen instead of running away.
    emma: I haven't forgotten that. Now bring my daughter through this.`,{with:'emma'}),
  st('escort',{key:'billie',at:'ozark_cabin',objective:'Drive Billie to the cabin as fast as you can',inVehicle:true,checkpoint:true,timeLimit:330,failIf:[{dead:'billie'}],onFail:{flags:{st_help_late:true}},say:`billie: How bad is it, Clyde? Tell me the truth.
   clyde: Her leg is badly burned, and she doesn't always know where she is.`}),
  label('nurse'),
  ...branch([['st_help_late',talk(`blanche: She was calling for you the whole day. An hour ago she stopped, and that frightens me even more.
   clyde: I came as fast as I could.
   blanche: I know. Go in to her.`)]]),
  jump('nurse_doc','st_fetched_doc'),
  talk(`billie: Bonnie? It's me, Billie. I've come to look after you.
   bonnie: Billie? Is it really you? Is Mama here?
   billie: No, but she sent me. She said that you have to get well.
   bonnie: Then don't go away again. Please.`),jump('bills'),
  label('nurse_doc'),talk(`finch: The fever is going down, and she'll keep her leg. Put a new bandage on it twice a day. And she must stay in one place and rest.
   clyde: For how long, Doctor?
   finch: For three months.
   clyde: We can't stay anywhere for three months, Doctor. The police would find us in three days.`),
  label('bills'),
  talk(`wd_jones: Clyde, there's something we have to tell you. Buck and I robbed a store today, because we had no money left for food.
   buck: A policeman stopped us on the way back, Marshal Samms. He started to shoot, and we shot too.
   clyde: Is he dead?
   buck: Yes. And now they'll come and look for us here. I'm sorry, Clyde.`,{music:'sorrow'}),
  ...branch([['st_returned_rattle',talk(`wd_jones: Can we do something for his family? We took that rattle back to the woman in Texas.
   clyde: No, W.D. There's nothing that we could give them.`)]],[talk(`wd_jones: I still think about that rattle we burned, Clyde. I dream that I can hear it.`)]),
  st('defend',{at:'ozark_cabin',seconds:28,heat:2,objective:'The police are coming up the mountain road. Stop them',checkpoint:true,waves:[{delay:3,spawn:[law('hill',R('ozark_cabin',55,2),{count:3,spread:8,weapon:'rifle'})]}],music:'shootout'}),
  st('rescue',{key:'bonnie',at:R('ozark_cabin',12,3),timeLimit:90,objective:'One of you carries Bonnie to the car on her mattress. The others keep the police away',spawn:[parked('sick_ford','ford_v8_sedan','ozark_cabin',12),law('ridge',R('ozark_cabin',-60,3),{count:2,spread:6,weapon:'rifle'})],say:`blanche: Don't pull her by the arms! Hold the corners of the mattress!
   bonnie: What's that noise? Is somebody knocking?
   clyde: It's only hail on the roof, honey. We're going for a drive.`}),
  use(R('ozark_cabin',18,2),'Push the car','If you start the engine, the police will hear it. Push the car to the top of the hill',{hold:4,timeLimit:60,heat:0,music:'tension',onFail:{heat:1.5,flags:{st_motor_heard:true}},say:`wd_jones: The car is rolling, Clyde! It's going without us!
   clyde: Then jump in!`}),
  st('sneak',{at:on('ozark_cabin','fayetteville_store',.62),inVehicle:true,radius:16,detectors:['bend_a','bend_b'],objective:'Let the car roll down the mountain without engine or lights. The brakes make a noise, so use them as little as you can',checkpoint:true,failIf:[{vehicleDestroyed:'sick_ford'}],onFail:{heat:2},spawn:[ped('bend_a','deputy',on('ozark_cabin','fayetteville_store',.28),{name:'Deputy at the first bend',faction:'civilian',behavior:'guard',essential:true}),ped('bend_b','deputy',on('ozark_cabin','fayetteville_store',.5),{name:'Deputy at the second bend',faction:'civilian',behavior:'guard',essential:true})],say:`buck: There's a tree in front of us, Clyde!
   clyde: I see it.
   buck: There's another one!
   bonnie: It's so quiet. Are we flying, Clyde?
   clyde: No, honey. We're rolling down a mountain. Go back to sleep.`}),
  cut('',[shot('fayetteville_store',[-12,3,18],'fayetteville_store',5,`Radio announcer: The police are looking for the Barrow gang, who shot Marshal Ira Samms yesterday. He had only been marshal for five weeks.`,{to:[4,0,-4]}),
   shot('@bonnie',[.7,1.4,1.3],'@bonnie',4,`bonnie: Please turn off the radio, Clyde. I don't want to hear any more.`,{near:'fayetteville_store',fov:28})])],
 rewards:{money:10,sympathy:-2,fame:4,items:{bandage:2,salve:2},unlock:{flags:{st_nursed:true}}},medals:[{id:'quiet',text:'Do not be seen in the town',test:'stealth'},{id:'smooth',text:'Drive smoothly',test:'vehicleHealth>70'}]}),

mission(C,'st_21_enid_armory','Too Many Guns','7 July 1933','st_20_burn_salve',{
 giver:giver('Buck Barrow','buck','enid_airfield'),
 blurb:'The gang needs better guns. Buck knows an armory in Oklahoma where the National Guard keeps its weapons, and only two soldiers are there at night.',
 setup:{hour:22.5,weather:'cloudy',heat:0,character:'clyde',companions:['buck','wd_jones'],teleport:'enid_airfield',weapons:{revolver:12}},
 stages:[
  talk(`buck: There are only two men there at night, Clyde.
    buck: One stands outside, and the other is a sergeant who sits at his desk until eleven and then falls asleep.
   blanche: You promised me that you wouldn't rob anybody again, Buck.
   buck: That was before Joplin, honey. They're looking for me now, whatever I do.
   blanche: I know. But I don't have to like it. I'll wait in the car.`,{spawn:[BLANCHE(F('enid_airfield',4,6),{behavior:'idle'}),parked('v8','ford_v8_b400','enid_airfield',8),who('wes','Wes Tolliver','man_town',F('enid_airfield',-6,8),'wes_tolliver')]}),
  pick('How will you carry the weapons away?',[
   ['truck','Hire Wes Tolliver\'s truck for eight dollars. It can carry more','truck',{st_armory_truck:true},{money:-8}],
   ['ford','Take the Ford. It is faster, but it cannot carry much','ford',{st_armory_ford:true}]]),
  label('truck'),talk(`wes: It's eight dollars for the truck. And if anybody asks, you stole it from me.
   clyde: That's fine. You'll have it back tomorrow.
   wes: If the police find it first, you don't know my name.`),
  st('enter',{vehicle:'flatbed',objective:'Get in the truck',spawn:[parked('flatbed','truck_flatbed','enid_airfield',22)]}),jump('ride'),
  label('ford'),st('enter',{vehicle:'v8',objective:'Get in the Ford'}),
  label('ride'),
  go(R('enid_armory',-35),'Drive to the armory, and turn off your lights before you get there',{inVehicle:true,checkpoint:true}),
  use(B('enid_armory',8,4),'Cut the telephone wire','Cut the telephone wire at the back wall',{hold:3}),
  talk(`wd_jones: Buck, you're standing on my hand!
   buck: Be quiet, W.D.! There's a soldier!
   sentry: Stop! Who are you?
   clyde: I'm Captain Jackson. This is a test, soldier. How long have we been standing here?
   sentry: I... I don't know, sir. I only saw you now.
   clyde: For four minutes. If we were thieves, we'd have taken everything already. Walk to the gate and back, and keep your eyes open.
   sentry: Yes, sir! I'm sorry, sir! Will you report this?
   clyde: Not if you do what I say.
   sentry: Yes, sir! Thank you, sir!`,{with:'sentry',objective:'A young soldier is guarding the back wall. Walk up to him, and pretend that you are an officer',spawn:[ped('sentry','guard',F('enid_armory',14,-6),{name:'Sentry',behavior:'wander',faction:'guard',weapon:'rifle'}),ped('sergeant','guard',I('enid_armory',4,3),{name:'Sergeant Pettibone',behavior:'sit',faction:'civilian',essential:true})]}),
  st('minigame',{game:'lockpick',opts:{difficulty:3},objective:'Open the padlock on the back door'}),
  st('hold_up',{key:'sergeant',objective:'Wake up the sergeant, and tell him that this is a test',failIf:[{dead:'sergeant'}]}),
  talk(`sergeant: Is this a test, sir?
   clyde: Yes, Sergeant. Somebody will try to steal the weapons tonight, and we want to see how they would do it. Where are they kept?
   sergeant: In that cage, sir. Here is the key.
   clyde: Good. Now show me what's in there.
   sergeant: Rifles, pistols and bullets, sir. Shall I hold the door open for you?`,{with:'sergeant'}),
  st('collect',{keys:['bar1','bar2','colts','ammo1','ammo2','glasses'],objective:'Load the weapons. The sergeant is holding the door open',timeLimit:150,checkpoint:true,spawn:[thing('bar1','bar',I('enid_armory',-8,-6),'Rifle'),thing('bar2','bar',I('enid_armory',-6,-6),'Another rifle'),thing('colts','colt45',I('enid_armory',-9,0),'Box of forty-six pistols'),thing('ammo1','satchel',I('enid_armory',7,-7),'Ammunition'),thing('ammo2','satchel',I('enid_armory',2,-8),'Bullets'),thing('glasses','flashlight',I('enid_armory',9,-2),'Field glasses')]}),
  pick('There are two more boxes, but the soldier from the gate is coming back.',[
   ['leave','Leave the two boxes there, and go','',{st_left_crates:true}],
   ['greedy','Fetch the two boxes as well','greed',{st_greedy:true}]]),
  jump('off'),
  label('greed'),st('collect',{keys:['g1','g2'],objective:'Load the last two boxes',timeLimit:45,spawn:[thing('g1','satchel',I('enid_armory',-2,-8),'Crate'),thing('g2','vest',I('enid_armory',5,-8),'Bulletproof vests')]}),
use(on('enid_armory','kansas_grain',.4),'Throw the boxes off','The soldier has raised the alarm, and the car is too heavy to drive away. Throw off the last two boxes, while the others keep the soldiers back',{hold:12,heat:1,music:'chase',checkpoint:true,onDone:{sympathy:1,places:{enid_armory:{guarded:true}}},spawn:[parked('guard_truck','truck_flatbed','enid_armory',-20),ped('militia','guard',on('enid_armory','kansas_grain',.33),{name:'Guardsman',count:3,spread:9,behavior:'hostile',weapon:'rifle'})],say:`buck: First we carry them out, and now we have to throw them away again!
   clyde: The car won't move with them, Buck! Help me!
   wd_jones: I told you that it was too much, Clyde!`}),
    label('off'),
  go(R('kansas_grain',-30),'Drive the weapons across the plain to the grain elevator',{inVehicle:true,checkpoint:true}),
  cut('',[shot('kansas_grain',[-14,3,20],'kansas_grain',5,`blanche: You stole forty-six pistols, Buck?
    buck: Yes, honey.
    blanche: There are five of us! What do we need forty-six pistols for?`,{to:[4,0,-4],lookUp:3}),
   shot('@bonnie',[.8,1.3,1.5],'@bonnie',5,`bonnie: There isn't any room for me in the car, Clyde. There are guns everywhere.
    wd_jones: I'm sitting on a box of bullets.`,{near:'kansas_grain',fov:34})],{music:'town',spawn:[parked('bonnie_car','ford_v8_sedan','kansas_grain',-30)]}),
  st('minigame',{game:'shooting_gallery',opts:{weapon:'bar',difficulty:2},objective:'Try out the new rifle on the old water tank'}),
  talk(`clyde: Buck, I have enough guns now, and I can manage alone. You and Blanche could take a car and leave tonight.
   buck: Blanche asked me the same thing this morning. She wants to go to Canada.
   clyde: And what did you tell her?
   buck: That we'll go next week. I don't want to leave you alone while Bonnie is so ill.`)],
 rewards:{money:0,sympathy:-1,fame:8,items:{vest:1},unlock:{weapons:['bar'],flags:{st_armed:true}}},medals:[{id:'drill',text:'Do not hurt anybody',test:'noKills'},{id:'ghost',text:'Do not raise the alarm',test:'stealth'}],
 news:{headline:'GUARD ARMORY EMPTIED',body:'Thieves emptied the National Guard armory on Friday night. The sergeant on duty helped them, because he believed that it was a test.'}}),

mission(C,'st_22_red_crown','The Red Crown','19 July 1933','st_21_enid_armory',{
 blurb:'Bonnie cannot walk, so the gang stays for a second night in two cabins near Kansas City. Usually you never sleep in the same place twice.',
 setup:{hour:19.5,weather:'heat',heat:0,character:'bonnie',teleport:'red_crown',weapons:{colt45:28}},
 stages:[
  cut('19 July 1933',[
   shot('red_crown',[-20,4,28],'red_crown',5,`blanche: I'd like to pay for one more night, please. There are three of us. Here are four dollars.
    clerk: All in nickels again, ma'am?
    blanche: Yes. My husband collects the money from gum machines.`,{to:[8,0,-8],lookUp:2}),
   shot('@blanche',[.8,1.5,1.5],'@blanche',4,`blanche: I told the woman that there are three of us, and then I ordered five suppers. She looked at me very strangely, Buck.`,{near:'red_crown',fov:30})],
   {music:'tension',spawn:[ped('clerk','man_town',F('red_crown',12,4),{name:'Mr. Houser, the manager',behavior:'work',essential:true}),BLANCHE(F('red_crown',3,6)),BUCK(I('red_crown',3,0),{behavior:'sit'}),WD(I('red_crown',-3,-1),{behavior:'idle'}),parked('rc_ford','ford_v8_sedan','red_crown',4)]}),
  talk(`bonnie: We've never stayed anywhere for two nights since Joplin, Clyde. It's too dangerous.
   clyde: You can't even sit up, Bonnie. We'll stay until you feel better.
   buck: There's hot water here, and real beds. One more night won't hurt us.`),
  use('@wd_jones','Change the bandage','Change the bandage on Bonnie\'s leg',{hold:4,limp:true}),
  jump('doc_line','st_fetched_doc'),
  talk(`wd_jones: Billie said that I must boil the bandages first.
   bonnie: I wish that Billie were still here.`),jump('shop'),
  label('doc_line'),talk(`wd_jones: Dr. Finch said that I must boil the bandages first.
   bonnie: He also said that I must stay in one place for three months. It's been five weeks, and we've been in nine places.`),
  label('shop'),
  go('platte_store','Bonnie needs new bandages. Walk slowly across to the store',{onFoot:true,limp:true,checkpoint:true,spawn:[who('slim','Slim Dawkins','man_town',I('platte_store',0,-2),'slim_dawkins'),ped('captain_bax','ranger',I('platte_store',4,2),{name:'Captain Baxter Coyle, Highway Patrol',faction:'civilian',behavior:'sit',essential:true}),thing('gauze','bandage',I('platte_store',-3,-2),'Bandages'),thing('salve2','salve',I('platte_store',-4,-1),'Burn salve')]}),
  st('collect',{keys:['gauze','salve2'],objective:'Take bandages and burn salve'}),
  talk(`slim: Has somebody been hurt, miss?
   bonnie: Yes, I spilled hot coffee on my leg.
   slim: You need a lot of bandages for that.
   bonnie: It was a big pot of coffee.`,{with:'slim'}),
  pick('A man at the counter pretends to read a newspaper, but he is watching you. He looks like a policeman in ordinary clothes.',[
   ['warn','Go back at once, and tell Clyde about him','',{st_warned_crown:true}],
   ['slim','Ask Slim, the shopkeeper, who the man is','',{st_asked_slim:true},{sympathy:1}]]),
  jump('slimline','st_asked_slim'),jump('home'),
  label('slimline'),talk(`slim: Don't turn round, miss. He's a policeman. He asked me about you, and about the tyres on your car.
   slim: You look tired and ill, and I don't want to see you get shot. Go out through the kitchen, and leave tonight if you can.`),
  label('home'),
  go('red_crown','Go back to the cabins',{onFoot:true,limp:true}),
  jump('warned','st_warned_crown'),
  talk(`bonnie: Clyde, there was a man in the store who was watching me. He may be a policeman.
   clyde: Then we'll leave early in the morning, before it gets light.
   buck: I've just paid for another night! But all right.`),jump('night'),
  label('warned'),talk(`bonnie: Clyde, there's a policeman in the store. He asked the shopkeeper about us and about our car.
   clyde: Are you sure, Bonnie?
   bonnie: Yes. The shopkeeper told me, and he said that we should leave tonight.
   clyde: Then everybody get ready. W.D., turn the car round, so that we can drive straight out. And sleep in your boots.`),
  label('night'),
  swap('clyde',{checkpoint:true,weapons:{bar:120}}),
  st('photograph',{at:F('red_crown',12,22),objective:'Clyde stays awake while the others sleep. Turn off the lamp and watch the parking lot through the window',hour:0.8,music:'tension',spawn:[ped('late_a','man_town',F('red_crown',12,22),{name:'Man buying gasoline',behavior:'idle',essential:true}),parked('late_car','plymouth','red_crown',22,{locked:true})],say:`clyde: That's the third car tonight that has come in and parked, and nobody has got out.
   buck: Maybe they're waiting for a cabin.
   clyde: At one o'clock at night? No, Buck. I think that they're policemen. Wake the others.`}),
  cut('',[
   shot('red_crown',[-26,8,34],'red_crown',4,'',{to:[6,-3,-6],lookUp:1}),
   shot('@coyle',[.8,1.6,1.8],'@coyle',4,`coyle: This is the police! Come out! We want to talk to the men!
    blanche: The men aren't here! Wait a minute, I have to get dressed!`,{near:'red_crown',fov:34})],
   {music:'tension',spawn:[ped('coyle','ranger',R('red_crown',-10,4),{name:'Captain Baxter Coyle',faction:'police',behavior:'scripted',essential:true}),parked('armored','bank_car','red_crown',14,{locked:true})]}),
  ...branch([['st_warned_crown',st('defend',{at:F('red_crown',0,2),seconds:36,heat:4,music:'shootout',objective:'The police have brought an armored car, and it is blocking the driveway. You are ready to leave. Shoot at the armored car with the rifle until it moves away',waves:[{delay:1,spawn:[law('rc_w',R('red_crown',-20,5),{count:3,spread:7,weapon:'thompson'})]}],say:`wd_jones: I've got my boots on, Clyde! The car is ready!
   clyde: Good, W.D.! Open the garage door!`})]],
   [st('collect',{keys:['rc_boots','rc_keys','rc_crutch'],timeLimit:30,onFail:{flags:{st_no_boots:true}},objective:'The police are shooting, and nobody is ready to leave. Find the boots, the car keys and Bonnie\'s crutch, and stay away from the windows',heat:4,music:'shootout',spawn:[{...thing('rc_boots','work_boots',I('red_crown',-4,2),'Boots'),quest:true},{...thing('rc_keys','skeleton_keys',I('red_crown',4,-2),'Car keys'),quest:true},{...thing('rc_crutch','crutch',I('red_crown',-2,-3),'Bonnie\'s crutch'),quest:true},law('rc_early',R('red_crown',-16,5),{count:2,spread:5,weapon:'thompson'})],say:`buck: Where are my shoes, Blanche? I can't find my shoes!
   clyde: Bonnie told me that a man was watching her! I should have listened to her!`}),
   st('defend',{at:F('red_crown',0,2),seconds:58,heat:4,objective:'The police have brought an armored car, and it is blocking the garage. Shoot at it with the rifle until it moves away',waves:[{delay:1,spawn:[law('rc_a',R('red_crown',-20,5),{count:3,spread:7,weapon:'thompson'})]},{delay:26,spawn:[law('rc_b',R('red_crown',26,5),{count:3,spread:7,weapon:'rifle'})]}]})]),
  cut('',[shot('red_crown',[7,1.5,11],'@buck',4,`blanche: Buck has been hit in the head! He's bleeding! Somebody help me!`,{fov:34}),
   shot('@clyde',[-.6,1.5,1.3],'@clyde',3,`clyde: Lift him up, Blanche! We have to get him into the car!`,{near:'red_crown',fov:26})],{music:'sorrow',place:[act('buck',F('red_crown',4,4),null,'die_back'),act('blanche',F('red_crown',5,4),'buck','cower')]}),
  st('rescue',{key:'buck',at:R('red_crown',4,2),objective:'Buck is badly hurt. Help Blanche to carry him to the car',timeLimit:75,checkpoint:true}),
  st('race',{checkpoints:way('red_crown','dexfield_park',[.16,.32,.48,.64,.8]),laps:1,rivals:[],inVehicle:true,timeLimit:170,checkpoint:true,objective:'Two tyres have been shot flat, and the police can see the sparks. Leave the highway, and drive along the wet creek',weather:'rain',failIf:[{vehicleDestroyed:'rc_ford'}],music:'chase',onFail:{heat:2,flags:{st_sparks_seen:true}},say:`wd_jones: The wheels are making sparks, Clyde! They can see us from miles away!
   bonnie: Drive into the creek! The water will stop it!
   blanche: Hold his head, Bonnie! Please hold his head still!`}),
  ...branch([['st_sparks_seen',talk(`bonnie: There's a light on the hill behind us. Somebody is looking for us.
   clyde: They've seen us. They'll follow the creek. We have to keep driving.`)]],[talk(`wd_jones: The police cars have driven past us! They didn't see us!
   clyde: It's raining. That will wash away our tracks.`)]),
  cut('',[shot('dexfield_park',[-20,3,24],'dexfield_park',5,`blanche: There's glass in my eyes, Bonnie. I can't see anything. Is it still night?
    bonnie: Yes, honey. It's still night. We'll wash your eyes as soon as we stop.
    blanche: It hurts so much. How is Buck?`,{to:[6,0,-5]}),
   shot('@clyde',[.8,1.4,1.5],'@clyde',5,`wd_jones: Clyde, the bullet went right through his head. I don't think that he can live.
    clyde: I know, W.D. Put a bandage round it, so that Blanche doesn't have to see it.`,{near:'dexfield_park',fov:28})],{music:'sorrow',teleport:'dexfield_park'})],
 rewards:{money:0,sympathy:0,fame:18,items:{bandage:2},unlock:{flags:{st_buck_wounded:true}}},medals:[{id:'coins',text:'Do not wreck the car',test:'vehicleHealth>70'},{id:'aim',text:'Do not waste bullets',test:'accuracy>60'}],
 news:{headline:'GANG BLASTS OUT OF TOURIST COURT',body:'The Barrow gang shot their way out of two tourist cabins near Kansas City. The police had an armored car, but its horn was hit and the noise confused them. One of the gang is believed to be badly hurt.'}}),

mission(C,'st_23_dexfield_park','Dexfield Park','24 July 1933','st_22_red_crown',{
 blurb:'Buck has been shot in the head and is dying. The gang is hiding in an empty amusement park in Iowa. A farmer nearby has sold you food on his own plates.',
 setup:{hour:4,weather:'clear',heat:0,character:'clyde',teleport:'dexfield_park',weapons:{bar:100,colt45:42}},
 stages:[
  cut('24 July 1933',[
   shot('dexfield_park',[-24,5,30],'dexfield_park',5,`clyde: There used to be a dance floor here, Bonnie, and a merry-go-round. Now nobody comes here any more. We'll be safe for a few days.`,{to:[9,0,-7]}),
   shot('@buck',[.8,1.2,1.5],'@blanche',5,`buck: Blanche, did I leave my boots at the cabin?
    blanche: No, Buck. You're wearing them.
    buck: Oh, good. My head hurts, honey.`,{near:'dexfield_park',fov:30})],
   {music:'sorrow',spawn:[BUCK(F('dexfield_park',3,8),{behavior:'sit'}),BLANCHE(F('dexfield_park',4,9),{behavior:'sit'}),WD(F('dexfield_park',-5,7),{behavior:'idle'}),parked('park_ford','ford_v8_sedan','dexfield_park',6),parked('park_ford2','ford_v8_b400','dexfield_park',18),prop('fire','campfire',F('dexfield_park',0,10)),thing('water','coca_cola',B('dexfield_park',-12,14),'Bucket of water'),thing('supper','blue_plate',F('dexfield_park',-3,12),'Five clean plates')]}),
  st('collect',{keys:['water'],objective:'Fetch cold water from the spring for Buck\'s head'}),
  use('@buck','Pour the water on the wound','Clean the wound on Buck\'s head',{hold:4,say:`buck: Clyde, do you remember when we were boys and stole those turkeys?
   clyde: You told the judge that I had slept in the car and didn't know anything. So they let me go.
   buck: You were too young for jail, Clyde.`}),
  jump('promise','st_blanche_promised'),
  talk(`blanche: In March I asked Bonnie if there would be shooting, and she told me the truth. She told me to go home. That was kind of her.
   bonnie: I wish that you had gone, Blanche.
   blanche: I couldn't leave Buck. But I'll never forget that you were honest with me.`),jump('ev'),
  label('promise'),talk(`blanche: In March I asked you if there would be shooting, Bonnie. You said no.
   bonnie: I know. I lied to you, and I'm sorry.
   blanche: I'm not angry with you any more. But I want you to know that I remember it.`),
  label('ev'),
  talk(`bonnie: He's not going to live, is he?
   clyde: No. I promised Mama that I'd bring him home before he dies.
   bonnie: Then we'll take him home, Clyde. Today.
   clyde: As soon as it's light. But first I'll take the farmer's plates back. I promised him that, and he was good to us.`),
  st('collect',{keys:['supper'],objective:'Take the five plates',music:'romance'}),
  st('sneak',{at:F('iowa_farm',2,3),radius:3.5,onFoot:true,detectors:['farm_dog_man'],objective:'Cross the river at the shallow place, and put the plates in front of the farmer\'s door. Walk carefully, so that they do not make a noise',checkpoint:true,failIf:[{detected:true}],onFail:{flags:{st_plates_rang:true}},spawn:[ped('farm_dog_man','farmer',F('iowa_farm',9,9),{name:'Marvin Feller, with a milk pail',behavior:'work',essential:true})]}),
  ...branch([['st_plates_rang',talk(`farm_dog_man: Good morning. I was awake. So you brought my plates back.
   clyde: I promised you that I would, Mr. Feller.
   farm_dog_man: Yes, you did. I didn't really believe it.`,{with:'farm_dog_man'})]],[talk(`farm_dog_man: Good morning. I was awake. So you brought my plates back.
   clyde: I didn't want to wake your family.
   farm_dog_man: We're all awake, son. Nobody here could sleep tonight.`,{with:'farm_dog_man'})]),
  talk(`farm_dog_man: About a hundred men came here in the night and asked for water. They've got guns. They asked me if I had seen strangers.
   clyde: What did you tell them?
   farm_dog_man: That I had sold food to somebody. I had to, son. I have a family.
   farm_dog_man: They're in the woods now, all round your camp. If you've got friends in there, get them out.`,{music:'tension'}),
  st('sneak',{at:B('dexfield_park',-14,20),radius:8,onFoot:true,detectors:['ring_0','ring_1','ring_2','ring_3'],objective:'The others are still asleep in the camp, and a hundred armed men have surrounded it. Go back to them without being seen',checkpoint:true,failIf:[{detected:true}],onFail:{flags:{st_ring_woke:true}},spawn:[ped('ring','farmer',B('dexfield_park',-14,52),{name:'Posse man',count:4,spread:20,behavior:'guard',faction:'civilian',weapon:'shotgun',essential:true})],say:`ring_0: Give me one of those sandwiches, please.
   ring_1: Is it egg?
   ring_0: Yes, my wife made them. She asked me if this is dangerous. I told her that there are a hundred of us and only five of them.
   ring_1: I've never shot at anybody before. I hope that they give up.`}),
  ...branch([['st_ring_woke',[
   cut('',[shot('dexfield_park',[-40,9,46],'dexfield_park',3,`ring_2: Who's that behind us? That's Clyde Barrow! Shoot!`,{to:[4,0,-4]}),shot('@wd_jones',[.8,1.5,1.6],'@wd_jones',3,`wd_jones: There are policemen everywhere, Clyde! There must be a hundred of them!`,{near:'dexfield_park',fov:40})],{music:'shootout'}),
   st('defend',{at:F('dexfield_park',2,8),seconds:34,heat:5,objective:'They are shooting at the camp from all sides. Protect the others while they run to the cars',waves:[{delay:1,spawn:[law('dx_a',F('dexfield_park',-28,30),{count:4,spread:10,weapon:'rifle'})]}]})]]],
  [talk(`clyde: W.D., wake up, and be very quiet. The police are all round us. Get your boots on, and stay away from the fire.
   wd_jones: How many are there?
   clyde: About a hundred. They're waiting until it gets light.
   bonnie: Then we have to get Buck and Blanche into the car now, Clyde, while it's still dark.`),
   st('escort',{key:'buck',at:R('dexfield_park',8,3),timeLimit:80,objective:'Bring Buck to the car quietly before the sun comes up. Blanche cannot see, so somebody must lead her',checkpoint:true,onFail:{flags:{st_sun_first:true}},say:`buck: Are we going home, Clyde?
   clyde: Yes, Buck. I'm taking you home to Mama. Walk with me.
   blanche: I can't see the ground. Please tell me when there's a step.`}),
   cut('',[shot('dexfield_park',[14,1.4,16],'dexfield_park',4,`blanche: There's something bright over there. What is it, Bonnie?
    bonnie: It's the sun, Blanche. And there are men with guns under the trees.`,{fov:44}),shot('dexfield_park',[-40,9,46],'dexfield_park',3,'',{to:[4,0,-4]})],{music:'shootout',flash:'gunburst'})]),
  st('destroy',{keys:['park_ford'],heat:5,objective:'Both cars have been shot to pieces. Shoot at the fuel tank, and escape through the smoke',checkpoint:true}),
  talk(`buck: I can't walk any more. Leave me here, and take Blanche with you.
   blanche: I'm staying with you, Buck. I won't leave you.
   buck: Then run, Clyde. Please. Get Bonnie out of here.`),
  pick('Bonnie has been hit in the side, and Buck cannot walk. The river is ninety yards away.',[
   ['bonnie','Carry Bonnie to the river','river',{st_left_buck:true}],
   ['buck','Try once more to lift Buck','again',{st_back_for_buck:true}]]),
  label('again'),go(F('dexfield_park',6,12),'Go back to Buck',{onFoot:true,timeLimit:40}),
  talk(`clyde: Get up, Buck! Come on, I'll carry you!
   buck: You can't carry me, Clyde. Take Bonnie and run.
   buck: Tell Mama that I'm sorry.`),
  label('river'),
  st('rescue',{key:'bonnie',at:F('iowa_farm',-10,20),objective:'Carry Bonnie across the river, and through the cornfield to Mr. Feller\'s farm',checkpoint:true,timeLimit:260,onFoot:true,weather:'fog',music:'chase'}),
  st('hold_up',{key:'feller2',remove:['farm_dog_man'],objective:'Ask Mr. Feller for his car. Clyde\'s pistol is wet and cannot shoot',spawn:[ped('feller2','farmer',F('iowa_farm',0,8),{name:'Marvin Feller',behavior:'idle'}),parked('feller_car','plymouth','iowa_farm',6)],failIf:[{dead:'feller2'}]}),
  talk(`feller2: You don't have to point that at me, son. I can see that it's wet.
   clyde: I'm sorry, Mr. Feller. She's been shot. I need your car.
   feller2: Take it, then. But it's the only one we have.
   clyde: I'll leave it at the diner on the highway, where you can fetch it. I promise.
   feller2: I believe you. You brought the plates back.`),
  st('enter',{vehicle:'feller_car',objective:'Get in Mr. Feller\'s car. W.D. and Bonnie are already in it'}),
  st('deliver',{vehicle:'feller_car',at:R('drive_diner',-24,4),heat:3,music:'chase',checkpoint:true,objective:'Get away from the police, and leave Mr. Feller\'s car at the Sixty-Six Diner without damaging it',failIf:[{vehicleDestroyed:'feller_car'}],failMessage:'You have wrecked Mr. Feller\'s car. It was the only one he had.',onDone:{sympathy:3},say:`wd_jones: There are police cars on every road, Clyde!
   clyde: Then we'll drive through the cornfields.
   bonnie: Be careful with the car, Clyde. You promised him.`}),
  use('@feller_car','Leave two dollars on the seat','Leave two dollars for the gasoline',{hold:1.5,say:`wd_jones: That's all the money we have, Clyde.
   clyde: I know, W.D. But he helped us.`}),
  cut('',[shot('dexfield_park',[6,1.5,10],'@blanche',6,`blanche: Please don't die, Buck. Please don't leave me.
    Photographer: Look over here, miss! Look into the camera!
    blanche: Is that a gun? I can't see! Please don't shoot!`,{fov:32}),
   shot('dallas_hospital',[-14,4,22],'dallas_hospital',6,`Newspaper: Marvin Ivan Barrow, called Buck, 30, has died in hospital. His mother was with him.
    Newspaper: His widow Blanche, who has lost most of her sight, was sentenced to ten years in prison.`,{to:[4,0,-4],lookUp:5})],{music:'sorrow',grade:'newsreel',spawn:[ped('ph','man_town',F('dexfield_park',8,14),{name:'Photographer',essential:true})]})],
 rewards:{money:0,sympathy:3,fame:14,items:{bandage:1},unlock:{flags:{st_buck_dead:true,gang_buck:false,gang_blanche:false}}},medals:[{id:'carry',text:'Finish in under fifteen minutes',test:'time<900'},{id:'plates',text:'Do not hurt anybody at the farm',test:'noKills'}],
 epilogue:'Cumie Barrow came to the hospital before Buck died. Clyde could not go to him, because the police were waiting there.'}),

mission(C,'st_24_cumies_birthday','Cumie\'s Birthday','21 November 1933','st_23_dexfield_park',{
 giver:giver('Henry Barrow','farmer','barrow_station','henry_barrow'),
 blurb:'W.D. has gone home and has been arrested, and Buck is dead. Tonight Clyde wants to see his mother on her birthday. The police know that he may come.',
 setup:{hour:17,weather:'cloudy',heat:0,character:'bonnie',teleport:'white_rock'},
 stages:[
  cut('21 November 1933',[
   shot('white_rock',[-14,3,20],'white_rock',5,`Letter: Dear Clyde. The police have arrested me.
    Letter: I told them that you had kept me tied up the whole time and forced me to come with you, as you said I should. I am seventeen now. W.D.`,{to:[5,0,-4]}),
   shot('@clyde',[1,1.5,1.7],'@bonnie',5,`clyde: That's good. If they believe him, he won't get the electric chair.
    bonnie: You told him to say that before he left, didn't you?
    clyde: Yes. He should never have been with us.`,{near:'white_rock',fov:32})],{music:'blues',spawn:[parked('cake_ford','ford_v8_sedan','white_rock',8)]}),
  go('dallas_cafe','Fetch the birthday cake for Clyde\'s mother from Marco\'s Cafe',{checkpoint:true,limp:true,spawn:[who('marco','Marco Bellini','man_town',I('dallas_cafe',-2,-3),'marco_bellini',{behavior:'work'}),thing('cake','pie',I('dallas_cafe',-1,-2),'Birthday cake'),who('dunning','Sgt. Walt Dunning','deputy',I('dallas_cafe',3,2),'walt_dunning',{behavior:'sit',faction:'civilian'})]}),
  talk(`marco: Bonnie! It's been such a long time! You used to carry plates here, and now you can hardly walk!
   bonnie: I'm all right, Marco. I've come for the cake.`,{with:'marco'}),
  st('collect',{keys:['cake'],objective:'Take the cake'}),
  talk(`dunning: Good evening, Miss Parker. Please stay where you are.
   bonnie: Sergeant Dunning. Are you going to arrest me?
   dunning: I'm having my supper, and it takes me nine more minutes. When I've finished, I have to do my duty.
   dunning: The new sheriff knows that you want to see your families tonight, but he doesn't know where.
    dunning: He has two machine guns. Three years ago I told you to go home before dark. Tonight I'm telling you again.`,{with:'dunning'}),
  pick('Sergeant Dunning gives you nine minutes before he starts to chase you.',[
   ['thank','"Thank you, Sergeant. You were always good to me."','',{st_dunning_thanked:true}],
   ['cancel','Say nothing to him. Tell Clyde that you should cancel the party','',{st_tried_cancel:true}]]),
  jump('argue','st_tried_cancel'),jump('road'),
  label('argue'),talk(`clyde: I couldn't be with Buck when he died, Bonnie. I read about it in a newspaper.
   clyde: Mama is fifty-nine today. I have to see her.`),
  label('road'),
  go(R('west_dallas_store',0),'Drive across the bridge before Sergeant Dunning has finished his supper. Bonnie is holding the cake',{inVehicle:true,checkpoint:true,music:'tension',timeLimit:105,onFail:{flags:{st_nine_minutes_up:true},heat:1},say:`bonnie: He'll eat slowly, Clyde. He doesn't really want to catch us.
   clyde: Hold the cake tight. I have to drive fast.
   bonnie: Look out for the streetcar!`}),
  ...branch([['st_nine_minutes_up',[talk(`bonnie: Sergeant Dunning is standing outside the cafe, Clyde. He's looking at his watch.
   clyde: He said that we have nine minutes.
   bonnie: They're over. He's getting into his car. I'm sorry that it has to be him.`),st('lose',{key:'dun_car',distance:170,objective:'Sergeant Dunning is chasing you now. Get away from him, and do not drop the cake',music:'chase',spawn:[parked('dun_car','ford_police','west_dallas_store',-60,{driver:'dun_man'}),ped('dun_man','deputy',R('west_dallas_store',-62,4),{name:'Sgt. Walt Dunning',behavior:'drive',faction:'police',resident:'walt_dunning',essential:true})]})]]],[talk(`bonnie: The nine minutes are over, Clyde, but he hasn't come after us. He has ordered another coffee.`)]),
  go('cotton_gin','Drive to the road at the cotton gin, where your families are waiting',{inVehicle:true,checkpoint:true}),
  cut('',[shot('cotton_gin',[-13,2.2,18],'@cumie',5,`cumie: Clyde! You shouldn't have come. It's too dangerous.
    clyde: It's your birthday, Mama. Happy birthday.
    cumie: You brought me a cake! Oh, son. Come here.`,{fov:36}),
   shot('@henry_b',[1,1.5,1.7],'@henry_b',4,`henry_b: I bought a gravestone for Buck, Clyde. There's room on it for your name too. I'm sorry, son, I shouldn't talk about that today.
    clyde: It's all right, Pop. What does it say?
    henry_b: "Gone but not forgotten."`,{near:'cotton_gin',fov:30})],{music:'romance',spawn:[who('cumie','Cumie Barrow','woman_town',R('cotton_gin',-3,4),'cumie_barrow'),who('henry_b','Henry Barrow','farmer',R('cotton_gin',-5,4),'henry_barrow'),who('emma','Emma Parker','woman_town',R('cotton_gin',-1,5),'emma_parker'),parked('fam','ford_model_a','cotton_gin',-12)],place:[act('clyde',R('cotton_gin',0,2),'cumie')]}),
  use('@cumie','Hold your hands round the candle','The wind is blowing out the candle. Stand close round the cake, so that it keeps burning until Cumie sees it',{hold:5,timeLimit:40,weather:'storm',onFail:{flags:{st_candle_out:true}},say:`cumie: It's still burning! Look at you all, standing in the cold just for me!`}),
  ...branch([['st_candle_out',talk(`clyde: I'm sorry, Mama. The wind blew it out.
   cumie: I saw it before it went out, Clyde. It was beautiful.`)]],[talk(`henry_b: You have to make a wish, Cumie.
   cumie: I only wished that Clyde would come, and he's here.`)]),
  use('@emma','Walk to your mother','Emma is worried about Bonnie\'s leg. Walk to her, to show her that you can',{hold:1,say:`emma: You can hardly walk, Bonnie! And you're so thin!
   bonnie: It's getting better, Mama. It hurts less than it did in the summer.
   emma: Come home with me, and let me look after you.`}),
  ...branch([['st_back_for_buck',talk(`cumie: Blanche told me that you went back for Buck, Clyde, although they were all shooting at you.
   clyde: I couldn't save him, Mama.
   cumie: I know. But I'm glad that you tried.`)]],[talk(`clyde: I left Buck there, Mama. I could only carry one of them, and I took Bonnie.
   cumie: You couldn't have carried both, son. Buck knew that, and so do I.`)]),
  talk(`cumie: Blanche has written to me from prison. I've started to read the letter four times, and every time I have to cry.
   cumie: She has written something for you too, Bonnie. I saw your name. Maybe you should read it.`),
  pick('Cumie is holding the letter from Blanche.',[
   ['read','Read the letter aloud for her','blanche',{st_read_blanche:true}],
   ['keep','"Keep it, Mrs. Barrow, and read it when you\'re alone."','late',{}]]),
  label('blanche'),talk(`Letter: Dear Mother Barrow. I have lost the sight of my left eye. I am learning to sew by touch.
    Letter: I miss Buck every day, and I am glad that you were with him.
   Letter: Please tell Bonnie that I am not angry with her. She was my friend, and she still is.`),
  label('late'),
  talk(`cumie: Will you come again tomorrow, Clyde? Just for an hour?
   bonnie: No, Clyde. We never go to the same place twice. That's how they catch people.
   clyde: It's only for an hour, Bonnie. Yes, Mama. We'll come tomorrow, to the same place.`),
  go(R('cotton_gin',70),'Somebody is watching you from a window across the road. Get in the car and leave',{inVehicle:true,music:'sorrow',say:`bonnie: You promised her that we'd come back tomorrow, Clyde.
   clyde: I know. I couldn't say no to her.
   bonnie: But somebody may have seen us here tonight. It was you who taught me never to come back to the same place.`})],
 rewards:{money:5,sympathy:4,fame:2,items:{pie:1},unlock:{flags:{st_birthday_kept:true,gang_wd_jones:false}}},medals:[{id:'family',text:'Harm nobody',test:'noKills'},{id:'cake',text:'Do not damage the cake',test:'vehicleHealth>70'}],
 epilogue:'It was the only time that Cumie had ever asked Clyde for something.'}),

mission(C,'st_24b_no_dogs','No Dogs','22 November 1933','st_24_cumies_birthday',{
 blurb:'Clyde has promised his mother to meet her again at the same place as last night. The new sheriff, Smoot Schmid, has found out about it.',
 setup:{hour:18.5,weather:'clear',heat:0,character:'bonnie',teleport:'sharecropper_row',weapons:{colt45:28,shotgun:12}},
 stages:[
  talk(`clyde: It's the same road as last night, and the same people. Nothing happened then.
   bonnie: That's why I'm worried, Clyde. If somebody saw us, they know where we'll be.
   clyde: My mother is waiting there in the cold, Bonnie. I can't leave her standing there.`,{spawn:[parked('cake_ford2','ford_v8_sedan','sharecropper_row',8)]}),
  go(R('cotton_gin',-110),'Drive to the road at the cotton gin, and stop some way before it',{inVehicle:true,checkpoint:true,music:'tension'}),
  use(R('cotton_gin',-100,5),'Turn off the engine','Get out and listen. Last night the dogs on this road were barking',{hold:5,music:null,say:`bonnie: What's the matter, Clyde?
   clyde: I can't hear any dogs. Last night they were all barking. Somebody has taken them away.`}),
  st('photograph',{at:R('cotton_gin',-10),objective:'Look down the road through the field glasses. Look for signs of a trap',spawn:[who('cumie','Cumie Barrow','woman_town',R('cotton_gin',-3,4),'cumie_barrow'),who('emma','Emma Parker','woman_town',R('cotton_gin',-1,5),'emma_parker'),parked('fam','ford_model_a','cotton_gin',-12,{locked:true})]}),
  pick('The doors of the cotton gin were open last night, and now they are closed. Policemen may be hiding behind them. Cumie is standing next to her car and looking for you.',[
   ['slow','Drive to her slowly, ready to escape','',{st_sowers_slow:true}],
   ['fast','Drive past her at full speed, so that she sees that you came','',{st_sowers_fast:true}],
   ['lamps','Flash your headlights twice, to ask her if it is safe','lamps',{st_sowers_lamps:true}]],{timeLimit:30}),
  jump('in'),
  label('lamps'),talk(`bonnie: She's holding up her hand, Clyde! I think that she wants us to stop!
   clyde: She knows that it's a trap. She's warning us.
   bonnie: Then turn round!
   clyde: They'll shoot as soon as I turn, and my mother is standing right in front of them! I have to get past her first!`),
  label('in'),
  go(R('cotton_gin',-34),'Drive',{inVehicle:true,radius:12}),
  cut('',[shot('cotton_gin',[-9,1.2,14],'cotton_gin',2.4,`Voice in the dark: Police! Stop!`,{fov:44})],{flash:'gunburst',music:'chase'}),
  swap('clyde'),
  st('lose',{key:'ambusher_0',distance:220,objective:'You have both been hit in the legs. Keep driving',heat:3,checkpoint:true,spawn:[law('ambusher',R('cotton_gin',10,14),{count:4,spread:8,weapon:'thompson',name:'Sheriff\'s man'})],failIf:[{character:'dead'}],say:`bonnie: Your mother is still back there, Clyde!
   clyde: They're shooting right past her! They could have killed her!`}),
  st('steal',{vehicle:'lawyers_car',objective:'Your car is breaking down. Stop the car ahead of you and take it',spawn:[carOn('lawyers_car','ford_v8_sedan','cotton_gin','huntsville_diner',.4,{locked:false})]}),
  st('race',{checkpoints:way('huntsville_diner','juke_joint',[.15,.3,.5,.7,.9]),laps:1,rivals:[],inVehicle:true,timeLimit:190,checkpoint:true,music:'chase',objective:'Neither of you can use both legs. Clyde steers and works the clutch, and Bonnie presses the gas and the brake with her hands. Drive to Pearl\'s house',failIf:[{vehicleDestroyed:'lawyers_car'}],onFail:{heat:1},say:`clyde: Give it gas, Bonnie!
   bonnie: I'm pressing it!
   clyde: Now brake! Brake!
   bonnie: I can't do both at the same time, Clyde!`}),
  cut('',[shot('juke_joint',[-11,2,15],'juke_joint',5,`bonnie: I think that the same bullet hit both of us, Clyde. It went through your legs and into mine.
    clyde: Does it hurt?
    bonnie: Yes, a lot. But we're alive. And your mother isn't hurt, I saw her standing.`,{to:[3,0,-3],fov:36}),
   shot('@clyde',[.7,1.4,1.3],'@clyde',5,`clyde: They shot at my mother, Bonnie. I've been running away from them for years, and now I've had enough.
    clyde: I'm going to break into the Eastham prison farm and let the prisoners out. I've talked about it for a year. Now I'll do it.`,{near:'juke_joint',fov:26,to:[0,0,-.2]})],{music:'sorrow'})],
 rewards:{money:0,sympathy:0,fame:8,items:{bandage:1},unlock:{flags:{st_vow:true}}},medals:[{id:'family',text:'Do not hurt anybody in front of your mother',test:'noKills'},{id:'pedals',text:'Do not wreck the car',test:'vehicleHealth>70'}],
 news:{headline:'SHERIFF\'S TRAP FAILS',body:'Four policemen shot more than a hundred times at Clyde Barrow and Bonnie Parker, from a distance of twenty-five yards, and both escaped. Their mothers were standing nearby and were not hurt.'}}),
];
