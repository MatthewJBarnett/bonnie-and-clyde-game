// The other road. Four short chapters that almost nobody will see: how they are opened, and why, is in docs/STORY_SECRET.md. Do not mention them anywhere the player can read.
// Rules here: nobody is shot, by anybody. No fight can be won. Before the Ford goes down the hill every mistake leads back to st_33_sailes_road (st_way_out:false). After it, the checkpoint is the only mercy.
import {branch,F,I,B,R,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,parked,thing,prop,mission,dayOf} from './_story_kit.js';
const C='6. The Net',q=(...a)=>({...thing(...a),quest:true}),LOST={st_way_out:false};
const HAMER=(at,x)=>ped('hamer','hamer',at,{name:'Frank Hamer',faction:'civilian',essential:true,...x});
const open=(after,date,flags)=>({requires:{missions:[after],flags,afterDay:dayOf(date)}});
export default [
// ---------------------------------------------------------------- Tuesday
mission(C,'st_34_the_wheel','What They Drive','22 May 1934','st_32_black_lake',{...open('st_32_black_lake','22 May 1934',{st_way_out:true}),
 blurb:'Ava Methvin has warned you about the trap. If you do not come on Wednesday, the police will know that she talked, and her son Henry will die for it. If you come, they will shoot you. Bonnie has an idea.',
 setup:{hour:21,weather:'cloudy',heat:0,character:'bonnie',disarm:true,teleport:'cole_house'},
 stages:[
  cut('22 May 1934',[
   shot('cole_house',[-12,2.6,17],'cole_house',5,`clyde: If we don't come tomorrow, they'll know that Ava warned us, and Henry goes to the electric chair. If we do come, they'll shoot us.
    bonnie: Hamer isn't looking for our faces, Clyde. He always asks everybody the same question. What car do they drive?`,{to:[4,0,-4],lookUp:2}),
   shot('@clyde',[.7,1.5,1.4],'@clyde',5,`clyde: Yes. He's looking for the car.
    bonnie: Then we'll send him the car, without us in it.
    bonnie: We'll put two straw dolls in our clothes on the seats, and let it burn and sink in the lake. Then everybody will believe that we're dead.`,{near:'cole_house',fov:28,to:[0,0,-.2]})],
   {music:'tension',spawn:[parked('tan_ford','ford_v8_sedan','cole_house',8,{color:0xb9a98a})],place:[act('clyde',F('cole_house',1,3),'bonnie'),act('bonnie',F('cole_house',-1,3),'clyde')]}),
  go(R('gibsland_store',-60),'For this plan you need Mr. Purvis, the undertaker. Drive to Gibsland without lights',{inVehicle:true,checkpoint:true}),
  st('sneak',{at:B('gibsland_store',4,6),radius:4,onFoot:true,limp:true,detectors:['night_a','night_b','night_c'],timeLimit:150,music:'tension',checkpoint:true,objective:'Go to Mr. Purvis\'s house behind the feed store. The three strangers on the hotel porch are policemen, and they must not see you',failIf:[{detected:true}],onFail:{flags:{st_lamp_up:true}},
   spawn:[ped('night_a','man_town',F('gibsland_store',-14,9),{name:'Stranger with a hand of cards',behavior:'guard',essential:true}),ped('night_b','man_town',F('gibsland_store',13,8),{name:'Stranger, stretching his legs',behavior:'wander',essential:true}),ped('night_c','man_town',B('gibsland_store',-9,10),{name:'Stranger with a new fishing pole',behavior:'wander',essential:true}),ped('purvis_n','banker',B('gibsland_store',5,7),{name:'Dell Purvis, undertaker',behavior:'idle',essential:true})]}),
  ...branch([['st_lamp_up',[talk(`night_a: Who's there? I saw somebody behind the feed store.
   night_c: It was only a cat.
   night_a: A cat with a walking stick? I'm going to have a look.
   clyde: They're coming, Bonnie! Hide in the shed, under the hearse!`),go(B('gibsland_store',5,9),'Knock at Mr. Purvis\'s window in the shed before the policemen look up from their card game',{onFoot:true,radius:3,timeLimit:30,checkpoint:true,music:'tension',onFail:{flags:LOST}})]]]),
  jump('ask','st_way_out'),jump('too_late'),
  label('ask'),talk(`purvis_n: Miss Parker! Mr. Barrow! What are you doing here? Everybody is looking for you!
   bonnie: We need your help, Mr. Purvis. You told us once that you can keep a coffin closed, and that you don't ask why.
   purvis_n: Yes, I said that. Whose coffin is it?
   clyde: Ours. On Wednesday our car will burn and sink in the lake.
    clyde: They'll find our clothes and our things in it, but no bodies. And they'll ask you about it.
   purvis_n: I won't bury somebody else under your names. I'd never do that.
   bonnie: You don't have to. The coffins will be empty. Nobody is going to die.
   purvis_n: Then I can tell them, "What we found isn't fit to be seen, and the families want the coffins closed."
    purvis_n: That's true. I'll say it once, and nobody will ask again.
   purvis_n: You gave us five dollars that night, so that we could get home.
    purvis_n: Sophie never wanted to spend it. We've always wanted to do something for you.`,{with:'purvis_n'}),
  go('gibsland_church','Drive to the church. Sister Odessa, the old woman who warned Bonnie, can help you to get away',{checkpoint:true,spawn:[who('odessa','Sister Odessa','woman_town',F('gibsland_church',3,4),'sister_odessa'),parked('choir_truck','truck_flatbed','gibsland_church',12,{color:0x2f4a3a,locked:true})]}),
  talk(`odessa: Here are some old clothes, one suit and one dress. Nobody will look at you twice in these.
   bonnie: What do we owe you, ma'am?
   odessa: Nothing. On Wednesday at ten my truck drives to Shreveport with the choir's robes, and it'll stop at the camp by the lake.
    odessa: If somebody hides under the robes, I won't look. But what will you do afterwards, children?
   clyde: We'll live somewhere quietly, ma'am, under other names. Nobody will ever hear of us again.
   odessa: That's harder than you think, son. You can never write home, and you can never tell anybody who you are.
    odessa: You'll have to do that every day for the rest of your lives.`,{with:'odessa'}),
  go(on('gibsland_cafe','ambush_site',.7),'Drive to the Sailes road, where the policemen are waiting. Roll the last half mile with the engine off',{inVehicle:true,checkpoint:true}),
  swap('clyde'),
  st('photograph',{at:R('ambush_site',2),timeLimit:90,objective:'The policemen are hiding in the trees. Count them through the field glasses. They slap at mosquitoes, and one is smoking a cigar',music:null,onFail:{flags:{st_count_wrong:true}},spawn:[HAMER(R('ambush_site',4,14),{behavior:'guard'}),ped('bank','deputy',R('ambush_site',8,14),{name:'Man in the pines',count:5,spread:12,behavior:'guard',faction:'civilian',essential:true})],say:`bank_0: What if they don't come, Captain?
   hamer: Then we'll wait another night.
   bank_1: They say that Bonnie Parker is a very small woman. I don't like the idea of shooting at her.
   hamer: Nor do I. Be quiet now.`}),
  st('race',{checkpoints:[on('gibsland_cafe','ambush_site',.74),on('gibsland_cafe','ambush_site',.8),on('gibsland_cafe','ambush_site',.86)],laps:1,rivals:[],onFoot:true,timeLimit:75,checkpoint:true,music:'tension',objective:'Walk along the road in the ditch without being seen, and find out where the car would roll without a driver',say:`clyde: The road is straight from the big pine tree down to the truck.
    clyde: After that it goes down to the lake. The car would roll into the water by itself.
   bonnie: Is the lake deep enough?
   clyde: Yes. Nobody will get that car out in less than a day.`}),
  jump('count','st_way_out'),jump('too_late'),
  label('count'),...branch([['st_count_wrong',talk(`bonnie: I counted five policemen.
   clyde: Ava said that there are six.
   bonnie: Then I've missed one of them. We have to be very careful, Clyde.`)]],[talk(`bonnie: I counted six policemen, as Ava said. One of them hasn't moved for an hour.
   clyde: That's Hamer.`)]),
  go('cole_house','Drive home to the Cole house',{inVehicle:true,checkpoint:true}),
  swap('bonnie'),
  st('collect',{keys:['lv_sax','lv_poems','lv_guns','lv_hat','lv_camera'],objective:'Hamer knows everything that you own. If something is missing from the car, he will not believe that you are dead. Put everything into the car',music:'sorrow',spawn:[q('lv_sax','saxophone_alto',I('cole_house',-3,-2),'Saxophone'),q('lv_poems','notebook',I('cole_house',3,-1),'All the poems'),q('lv_guns','bar',I('cole_house',-4,3),'The guns'),q('lv_hat','fedora',F('cole_house',2,2),'Clyde\'s hat, with Bonnie\'s birthday written inside'),q('lv_camera','camera',I('cole_house',2,3),'The Kodak')]}),
  ...branch([['st_gift_shoes',talk(`bonnie: The red shoes have to go into the car too. Everybody knows that Bonnie Parker would never leave them behind.
   clyde: You talk about her as if she were somebody else.
   bonnie: From tomorrow on she is.`)]],[talk(`bonnie: The typewriter has to go into the car too. Everybody knows that Bonnie Parker would never leave it behind.
   clyde: You talk about her as if she were somebody else.
   bonnie: From tomorrow on she is.`)]),
  pick('Everything is in the car now. Do you keep one small thing to remember your old life by?',[
   ['one_poem','Keep one poem','held',{st_held_back:true}],
   ['reed','Keep a piece of Clyde\'s saxophone','held',{st_held_back:true}],
   ['nothing','Keep nothing, and close the car door','shut',{}]]),
  label('held'),talk(`clyde: Hamer has written down everything we own, Bonnie. If one thing is missing, he'll know that we're alive.
   bonnie: It's only one small thing, Clyde. It's all that I'd have left.
   clyde: I know. I don't want to give everything away either.`),
  pick('Clyde is holding the car door open. If you keep it, the plan will not work.',[
   ['back','Put it into the car','shut',{st_held_back:false}],
   ['keep','"No, Clyde. I can\'t give up everything that I am."','cannot',{...LOST}]]),
  label('cannot'),talk(`clyde: Then we won't do it, Bonnie.
   bonnie: I'm sorry, Clyde.
   clyde: Don't be sorry. I didn't really want to be somebody else either.
   bonnie: What shall we do on Wednesday, then?
   clyde: We'll drive to Sailes and look for Henry. Maybe Ava was wrong.`,{music:'romance'}),jump('end'),
  label('shut'),
  use('@tan_ford','Put a hand on the hood','Say goodbye to the Ford',{hold:3,music:'sorrow',say:`clyde: This is the best car that I've ever had. I don't like to burn it.
   bonnie: It's saving our lives, Clyde. Say goodbye to it.
   clyde: I've never lived without a car. I don't know how to do that.
   bonnie: You came to supper on foot when I asked you to. You can do it again.`}),
  jump('end'),
  label('too_late'),
  talk(`clyde: There are men with lamps over there! Get down, Bonnie!
   bonnie: Did they see us?
   clyde: Yes. By tomorrow everybody will know that somebody was here, and Hamer will expect a trick. The plan won't work any more.
   bonnie: What shall we do now?
   clyde: We'll drive to Sailes on Wednesday and look for Henry. Maybe Ava was wrong.`,{music:'sorrow'}),
  label('end')],
 rewards:{money:0,sympathy:0,fame:0,items:{},unlock:{flags:{st_tuesday:true}}},medals:[{id:'none',text:'Do not hurt anybody',test:'noKills'}],
 epilogue:'You have left almost nothing in the Cole house. Only the shelf and the coffee can with the flowers are still there.'}),

// ---------------------------------------------------------------- Wednesday, before and after a quarter past nine
mission(C,'st_35_sixteen_seconds','Sixteen Seconds','23 May 1934','st_34_the_wheel',{...open('st_34_the_wheel','23 May 1934',{st_way_out:true}),
 blurb:'It is Wednesday. People must see Bonnie and Clyde at breakfast one last time. Then the car rolls into the trap with two straw dolls in it.',
 setup:{hour:6.5,weather:'fog',heat:0,character:'bonnie',disarm:true,teleport:'cole_house'},
 stages:[
  talk(`clyde: We need our coats and hats for the dolls, and something to fill them with.
   bonnie: What do we fill them with, Clyde?
   clyde: With straw. There are two sacks of it in the barn.`,{music:'tension',spawn:[parked('tan_ford','ford_v8_sedan','cole_house',8,{color:0xb9a98a})]}),
  st('collect',{keys:['sf_chaff','sf_broom','sf_coat','sf_dress','sf_gas','sf_rope'],timeLimit:140,checkpoint:true,objective:'Collect what you need for the two dolls before it gets light and people on the road can see you',onFail:{flags:{st_straw_late:true}},spawn:[q('sf_chaff','horse_oats',B('cole_house',-10,12),'Two sacks of straw'),q('sf_broom','rope',B('cole_house',8,8),'Broom, to hold a doll upright'),q('sf_coat','suit',I('cole_house',-3,1),'Clyde\'s coat'),q('sf_dress','dress_red',I('cole_house',3,2),'Bonnie\'s dress'),q('sf_gas','jerrycan',R('cole_house',22,8),'Gasoline and a rag'),q('sf_rope','twine',B('cole_house',0,20),'Clothesline')]}),
  ...branch([['st_straw_late',talk(`clyde: A man has just driven past, Bonnie! He looked straight at us, and he waved!
   bonnie: Did he notice anything?
   clyde: I don't think so. I made the doll wave back.`)]]),
  talk(`bonnie: She looks like me, Clyde. It's strange to see that.
   clyde: From a distance nobody will notice that they're made of straw.
   bonnie: Goodbye, Bonnie Parker.`),
  go('gibsland_cafe','Cover the dolls with a blanket, and drive to Rosa\'s cafe, so that people see you alive this morning',{inVehicle:true,checkpoint:true,weather:'clear',spawn:[who('rosa','Rosa Canfield','waitress',I('gibsland_cafe',0,-2),'rosa_canfield',{behavior:'work'}),ped('counter_man','man_town',I('gibsland_cafe',-3,2),{name:'Man with a new fishing pole',behavior:'sit',essential:true})]}),
  st('buy',{item:'sandwich',count:2,at:'gibsland_cafe',objective:'Buy two sandwiches. A man at the counter works for the police. Let him see you',say:`rosa: Good morning! Two sandwiches to take with you? You're early today.
   bonnie: Yes, please. We're going to meet a friend.
   rosa: Will I see you again tomorrow?`}),
  pick('Rosa must not notice that you are leaving for ever, and the policeman at the counter is listening. What does Bonnie answer?',[
   ['sure','"Yes, Rosa. See you tomorrow."','',{st_rosa_same:true}],
   ['bye','Take her hand, and say, "You\'ve been so good to us, Rosa."','rosa_knows',{}],
   ['tip','Say nothing, and leave her all the money','',{st_rosa_tip:true}]],{timeLimit:14}),
  jump('hill'),
  label('rosa_knows'),talk(`rosa: Honey, that sounds as if you're never coming back.
   counter_man: Are you two leaving town?
   clyde: No, sir. I'm only driving to work.`),
  label('hill'),
  go(on('gibsland_cafe','ambush_site',.62),'Drive to the Sailes road, and stop before the big pine tree, where the policemen cannot see you',{inVehicle:true,checkpoint:true,music:null}),
  talk(`clyde: When the car comes, Ivy has to lie down under his truck, or they may shoot him too.
    clyde: I can't see him from here. You have to tell me when he's safe.
   bonnie: Then I'll go behind the policemen. From up there I can see him, and I'll whistle.
   clyde: But you can hardly walk, Bonnie!
   bonnie: I'll crawl. When you hear me whistle, let the car go.`),
  st('sneak',{at:R('ambush_site',-26,17),radius:4,onFoot:true,limp:true,detectors:['hamer','bank_0','bank_1','bank_2','bank_3','bank_4'],timeLimit:210,checkpoint:true,music:'tension',objective:'Go round behind the six policemen without being heard, until you can see Ivy. Move when a truck makes a noise on the road, and stay still when it is quiet',failIf:[{detected:true}],onFail:{flags:{st_hill_heard:true}},spawn:[who('ivy','Ivy Methvin','farmer',R('ambush_site',-4,4),'ivy_methvin',{behavior:'scripted'}),parked('ivy_truck','truck_flatbed','ambush_site',0,{locked:true}),HAMER(R('ambush_site',4,14),{behavior:'guard'}),ped('bank','deputy',R('ambush_site',8,14),{name:'Man in the pines',count:5,spread:14,behavior:'guard',faction:'civilian',essential:true})],say:`bank_2: What was that noise?
   hamer: An animal. Probably an armadillo.
   bank_2: It sounded bigger than that.
   hamer: Stay where you are, and watch the road.`}),
  ...branch([['st_hill_heard',[talk(`bank_3: There's somebody next to that tree stump!
   hamer: Go and look.
   bank_3: In the dark, Captain? There are snakes here.
   hamer: Then wait until it's light. But keep watching.`,{music:'tension'}),go(R('ambush_site',-22,20),'It is getting light, and they have heard you. Crawl to the next tree stump',{onFoot:true,radius:3,timeLimit:26,checkpoint:true,onFail:{flags:LOST}})]]]),
  jump('placed','st_way_out'),jump('lost'),
  label('placed'),
  st('photograph',{key:'log_truck',timeLimit:45,objective:'Another truck is coming up the road. Watch it. A man and his little boy are sitting in it',onFail:{flags:{st_never_saw_logs:true}},spawn:[carOn('log_truck','truck_flatbed','ambush_site','gibsland_cafe',.12,{driver:'log_man',flip:true}),ped('log_man','worker',on('ambush_site','gibsland_cafe',.11),{name:'Log hauler',behavior:'drive',essential:true})]}),
  pick('When Bonnie whistles, Clyde lets the car go. But now a truck with a child in it is on the road, and Ivy is standing up. The policemen are looking at the truck.',[
   ['now','Whistle now, while the policemen are looking at the truck','too_soon',{...LOST}],
   ['pass','Wait until the truck has gone, and Ivy is lying under his truck','clear',{}],
   ['call','Shout a warning to the driver of the truck','too_soon',{...LOST}]],{timeLimit:9}),
  label('too_soon'),talk(`bonnie: No, I can't whistle now. There's a child in that truck.
   bonnie: If I whistle, the car will hit them.
   clyde: Bonnie? Was that the signal?
   hamer: Be quiet, everybody. There's somebody on the hill.`,{music:'sorrow'}),jump('lost'),
  label('clear'),
  swap('clyde',{checkpoint:true}),
  st('interact',{at:on('gibsland_cafe','ambush_site',.66),prompt:'Tie the steering wheel, set the gas, and light the rag',hold:4,timeLimit:16,music:null,objective:'Bonnie has whistled. Do three things in the right order: tie the steering wheel, set the gas, and light the rag',failMessage:'The car rolled away before the steering wheel was tied.',say:`clyde: It's rolling, Bonnie! It's going straight!`}),
  go(on('gibsland_cafe','ambush_site',.7),'Jump off the car and lie down in the ditch before the big pine tree',{onFoot:true,radius:7,timeLimit:12,failMessage:'Clyde did not jump off in time.'}),
  cut('',[
   shot('ambush_site',[-18,2.2,24],'@ivy',4,`ivy: It's them! Oh, Lord, forgive me! I'm sorry! I'm sorry!`,{fov:34}),
   shot('ambush_site',[0,14,30],'ambush_site',5,'',{lookUp:16,to:[0,10,6]})],{ambient:'birds',music:null}),
  cut('',[shot('ambush_site',[0,40,50],'ambush_site',7,'',{lookUp:30,to:[0,22,14]})],{flash:'white',fade:'white',silence:true}),
  cut('',[
   shot('ambush_site',[9,2.4,-11],'ambush_site',6,`bank_1: We've hit them, but the car is still rolling!
    bank_3: It's burning! It's going into the lake!`,{fov:40,to:[2,0,-4]}),
   shot('@bonnie',[.5,.8,1.1],'@bonnie',6,`bonnie: Sixteen seconds, Clyde. They shot at us for sixteen seconds.
    bonnie: If we had been in that car, we'd be dead now.`,{near:'ambush_site',fov:26,to:[0,0,-.15]})],{music:null}),
  // The guns in the fire keep everybody back for as long as it takes. It is not long.
  st('sneak',{at:R('ambush_site',-70,34),radius:6,onFoot:true,limp:true,timeLimit:170,detectors:['hamer','bank_0','bank_1','bank_2','bank_3','bank_4'],checkpoint:true,music:'tension',weather:'fog',objective:'The bullets in the burning car are exploding, and five policemen are lying on the ground. But Hamer is standing and looking round. Go to the water while there is smoke',failIf:[{detected:true}],failMessage:'Hamer has seen you. He says quietly, "Mr. Barrow. Miss Parker."',say:`hamer: They were supposed to meet Henry Methvin here. Barrow always goes back for people. Why didn't he stop?
   bank_0: What did you say, Captain?
   hamer: Nothing. Keep your head down.`}),
  st('rescue',{key:'bonnie',at:'bayou_camp',onFoot:true,timeLimit:420,checkpoint:true,music:'sorrow',objective:'Bonnie cannot walk through the water. Carry her two miles through the swamp to the camp. Do not take anything that slows you down',failMessage:'The police have brought dogs to the lake, and they have found you.',say:`bonnie: Are you all right, Clyde? You've carried me for a mile.
   clyde: I'm all right. It's not far now. Then we'll be in Odessa's truck.
   bonnie: Did you leave your shoes in the car, as we planned?
   clyde: Yes. They're next to the pedals. I'm only wearing socks.
   bonnie: Hamer will think that you were wearing them.`}),
  st('survive',{seconds:45,objective:'Hide under the choir robes on Odessa\'s truck. The police have stopped it. Do not move',music:null,checkpoint:true,failIf:[{distance:{key:'odessa',m:9}}],failMessage:'The police have found you under the robes.',teleport:'bayou_camp',spawn:[who('odessa','Sister Odessa','woman_town',R('bayou_camp',4,3),'sister_odessa'),who('kern','Sheriff Amos Kern','deputy',R('bayou_camp',7,3),'amos_kern',{faction:'civilian'}),parked('choir_truck','truck_flatbed','bayou_camp',3,{color:0x2f4a3a,locked:true})],say:`kern: You have to take another road, Sister. There's been a shooting, and the car is in the lake. You don't want to see that.
   odessa: Did they suffer, Sheriff?
   kern: No. It took sixteen seconds. I saw them having breakfast this morning, and now they're dead. I can't stop thinking about it.
   odessa: Then I'll pray for them, Sheriff, and for you too.
   kern: Your robes are all wet, Sister.
   odessa: I've just washed them.
   kern: All right. Drive on, Sister. Go home.`}),
  cut('',[shot('ambush_site',[-7,1.7,10],'@hamer_e',7,`Reporter: Captain Hamer! Where are the bodies of Bonnie and Clyde?
    hamer_e: The car is in the lake. Everything that was in it is down there.
    Reporter: Did you see their bodies?
    hamer_e: I saw the car. It was theirs.`,{fov:30,to:[1,0,-2]}),
   shot('@hamer_e',[.7,1.6,1.5],'@hamer_e',7,`kern_e: We've got some things out of the lake, Captain. A saxophone, a burned notebook, and a pair of Clyde's shoes. They were next to the pedals.
    hamer_e: Were the shoes tied?
    kern_e: Yes, they were. Why do you ask?
    hamer_e: It's not important. But people told me that he always drove in his socks.`,{near:'ambush_site',fov:26,to:[0,0,-.2]})],{grade:'noir',music:'tension',teleport:'ambush_site',spawn:[ped('hamer_e','hamer',R('ambush_site',-2,3),{name:'Frank Hamer',faction:'civilian',essential:true}),who('kern_e','Sheriff Amos Kern','deputy',R('ambush_site',1,4),'amos_kern',{faction:'civilian'})]}),
  use(R('gibsland_church',-30,3),'Choose a new name','You are safe in a ditch near the road to Shreveport. Bonnie and Clyde are dead, and you both need new names',{hold:3,grade:'color',teleport:R('gibsland_church',-32,4),music:'sorrow',onDone:{flags:{st_ford_gone:true}},say:`bonnie: Who are we now, Clyde?
   clyde: I don't know yet. We'll need new names.
   bonnie: Then for today we're nobody. And nobody is looking for us.`}),
  jump('end'),
  label('lost'),
  talk(`clyde: It's after eight o'clock, Bonnie. It's light, and they're all watching. The plan has failed.
   bonnie: Then we have to drive there ourselves, or Henry dies.
   clyde: You stay here. I'll go alone and look for Henry.
   bonnie: No, Clyde. I'm coming with you.
   clyde: They'll kill you, Bonnie.
   bonnie: I know that. I'm still coming with you.`,{music:'sorrow'}),
  label('end')],
 rewards:{money:0,sympathy:0,fame:0,items:{},unlock:{flags:{st_wednesday:true}}},medals:[{id:'none',text:'Do not let anybody be hurt',test:'noKills'},{id:'leaves',text:'Do not let the policemen hear you',test:'stealth'}]}),

// ---------------------------------------------------------------- Saturday. "They always go home."
mission(C,'st_36_red_beans_again','Wherever You Can Walk To','26 May 1934','st_35_sixteen_seconds',{...open('st_35_sixteen_seconds','26 May 1934',{st_way_out:true,st_ford_gone:true}),
 blurb:'Everybody believes that Bonnie and Clyde are dead. You have to leave Dallas on a freight train, and the only safe way to it goes past Emma\'s house, where the funeral is today.',
 setup:{hour:15,weather:'heat',heat:0,character:'bonnie',disarm:true,teleport:'hoover_camp'},
 stages:[
  cut('26 May 1934',[
   shot('hoover_camp',[-12,2.4,18],'hoover_camp',5,`Newsboy: Bonnie and Clyde are dead! The undertaker says that they're not fit to be seen! Buy a picture of Bonnie with her cigar!`,{to:[4,0,-4]}),
   shot('@pie_man',[.9,1.5,1.7],'@pie_man',7,`pie_man: I know which train you need. It leaves at ten past five behind the train station.
    pie_man: The tracks are bad there, so it has to go slowly, and you can jump on.
    pie_man: You don't remember me, miss, do you? You once gave me coffee at Marco's Cafe, and stopped a policeman from arresting me.
    bonnie: I remember you. You had taken a slice of apple pie.
    pie_man: Yes. I've always wanted to thank you for that.`,{near:'hoover_camp',fov:32})],
   {music:'blues',outfit:{clyde:'work_clothes',bonnie:'cotton_dress_old'},spawn:[ped('pie_man','hobo',F('hoover_camp',2,5),{name:'Man by the fire',behavior:'idle',essential:true}),q('beans_pot','red_beans',F('hoover_camp',-3,7),'Pot of red beans')]}),
  talk(`clyde: Can we go past the cement works, instead of past Bonnie's house?
   pie_man: No, the police are watching every side road.
    pie_man: But the street in front of the house is full of people who came to see the funeral. Nobody will notice two more.
   bonnie: Hamer will be there, Clyde. He'll be sitting in his gray car and waiting. He wrote on that card that we always go home.
   clyde: Then we won't go into the house. We'll walk past it, and we won't stop.
   bonnie: But Mama thinks that I'm dead! I promised her that I'd always let her know.
    bonnie: If I put a pot of red beans at her door, she'll understand. That was our signal.`),
  st('collect',{keys:['beans_pot'],objective:'Neighbours are bringing food to Emma\'s house today. Take the pot of beans'}),
  st('sneak',{at:B('parker_house',3,5),radius:3.5,onFoot:true,detectors:['st_det','st_opal','st_teller'],timeLimit:260,checkpoint:true,music:'tension',objective:'Put the pot on the back step of Emma\'s house without being seen. Do not knock, and do not look through the window',failIf:[{detected:true}],failMessage:'Somebody has recognised the way you walk.',
   spawn:[ped('st_det','deputy',B('parker_house',-9,9),{name:'Detective, off his feet',behavior:'guard',faction:'civilian',essential:true}),who('st_opal','Opal Reeves','woman_town',F('parker_house',-8,9),'opal_reeves',{behavior:'wander'}),who('st_teller','Capt. Roy Teller','deputy',R('parker_house',-20,4),'roy_teller',{behavior:'wander',faction:'civilian'}),ped('mourn','woman_town',F('parker_house',4,14),{name:'Somebody come to look',count:7,spread:14,behavior:'idle'}),who('emma','Emma Parker','woman_town',F('parker_house',0,2),'emma_parker'),who('cumie','Cumie Barrow','woman_town',F('parker_house',2,3),'cumie_barrow')]}),
  st('plant',{item:'red_beans',at:B('parker_house',2,3),objective:'Put the pot down quietly on the step'}),
  st('race',{checkpoints:[R('parker_house',44,4),R('parker_house',24,5)],laps:1,rivals:[],onFoot:true,limp:false,timeLimit:80,checkpoint:true,objective:'Walk into the street among the people. Hamer is looking for a couple, and for a woman who limps. So walk apart from each other, and do not limp',failMessage:'Hamer has recognised you, and he is getting out of his car.',spawn:[HAMER(R('parker_house',6,-5),{behavior:'sit'}),parked('gray_car','ford_v8_sedan','parker_house',4,{color:0x6d7072,left:true,locked:true}),ped('hawker','man_town',R('parker_house',30,6),{name:'Man selling pieces of a car',behavior:'work',essential:true}),who('dunning','Sgt. Walt Dunning','deputy',R('parker_house',18,2),'walt_dunning',{behavior:'work',faction:'civilian'})],say:`hawker: Glass from Bonnie and Clyde's car! Only ten cents! There's real blood on it, miss!
   bonnie: Is that true?
   hawker: Of course it is! I took it from the car myself!`}),
  talk(`dunning: Please don't stand in the road, everybody. Please...
   dunning: Miss Parker? Go home before... You should go home before dark, miss.
   dunning: No, I'm sorry. I thought that you were somebody I used to know. She's dead. Please walk on, miss.`,{with:'dunning'}),
  pick('Emma is standing in front of her house. Bonnie is only ten steps away from her, and Hamer is watching. If Bonnie looks at her mother, he will know who she is.',[
   ['turn','Look at your mother','turned',{st_turned_head:true,st_story_complete:true}],
   ['walk','Walk','walked',{st_walked_past:true}]],{timeLimit:12,music:null}),
  label('walked'),
  st('goto',{at:R('parker_house',-22,5),onFoot:true,radius:4,timeLimit:40,checkpoint:true,music:null,objective:'Keep walking, whatever you hear',failMessage:'Bonnie stopped, and Hamer noticed it.',say:`emma: Cumie, come here. Somebody has put a pot in front of my back door.
   cumie: What's in it?
   emma: Red beans. It's a pot of red beans, Cumie.
   cumie: Red beans? Oh, Emma. They're alive.
   cumie: Henry! Henry Barrow! I'm going to cook red beans tonight! Tell everybody that I'm cooking red beans!
   Somebody come to look: Why is she shouting about beans? Today of all days! The poor woman has gone mad.
   emma: Yes! Yes, Cumie! Cook red beans!`}),
  cut('',[
   shot('@hamer',[1,1.5,1.9],'@hamer',7,`Somebody come to look: Did you think that they'd come here, Captain? They're dead, aren't they?
    hamer: They always came home to their mothers. If they were alive, they'd come today.
    hamer: If they don't come, they're dead, and I can go home.`,{near:'parker_house',fov:28,to:[0,0,-.25]}),
   shot('@clyde',[.7,1.5,1.4],'@bonnie',6,`clyde: Don't turn round, Bonnie.
    bonnie: I won't. But that's Mama's voice, Clyde. She knows that we're alive.
    clyde: Yes, she knows it now. Keep walking.
    bonnie: I'll never see her again.`,{near:'dallas_boxing',fov:28})],{music:'sorrow',teleport:'dallas_boxing'}),
  go(F('dallas_station',18,30),'Jump on the train behind the station. It goes slowly where the tracks are bad',{onFoot:true,radius:7,timeLimit:150,train:{roll:['dallas_station','stringtown_dance']},music:'chase',checkpoint:true,failMessage:'You have missed the train, and the police are watching the next one.',say:`clyde: Give me your hand, Bonnie!
   bonnie: I can't reach you!
   clyde: Give me both hands! Now jump!`}),
  cut('',[shot('dallas_station',[-16,3,22],'dallas_station',6,`bonnie: Where does this train go, Clyde?
    clyde: I don't know. Somewhere where nobody knows us.
    bonnie: What will you miss most?
    clyde: My family. And you?
    bonnie: My mother. And that people knew my name.`,{to:[-10,6,10]})],{music:'romance'}),jump('end'),
  // The one thing Frank Hamer ever really knew about them.
  label('turned'),
  cut('',[
   shot('@emma',[.7,1.5,1.5],'@emma',4,`emma: Bonnie? Is that you?`,{near:'parker_house',fov:26}),
   shot('@hamer',[1,1.6,1.8],'@hamer',7,`hamer: Miss Parker. Mr. Barrow. Please don't run. Mrs. Parker, please go inside, you shouldn't have to see this.
    bonnie: May I talk to my mother for a minute, Captain?
    hamer: Yes, Miss Parker. Take your time.`,{near:'parker_house',fov:28,to:[0,0,-.2]})],{music:'sorrow'}),
  st('ending',{id:'the_porch',text:'Bonnie and Clyde were arrested in front of Emma\'s house. A court sentenced them both to death, and in 1935 they died in the electric chair. Bonnie Parker was twenty-four and Clyde Barrow was twenty-six. Captain Hamer had asked the Governor to let Emma have her daughter at home for one night. The Governor agreed.'}),
  label('end')],
 rewards:{money:0,sympathy:0,fame:0,items:{},unlock:{flags:{}}},medals:[{id:'none',text:'Do not hurt anybody',test:'noKills'}]}),

// ---------------------------------------------------------------- Outside the calendar, like 1930
mission(C,'st_37_two_cups','Two Cups','Another spring','st_36_red_beans_again',{...open('st_36_red_beans_again','',{st_walked_past:true}),
 blurb:'Thirteen years later a woman has a small diner on a road to a lake, and her husband repairs cars next door. Nobody there knows who they used to be.',
 setup:{hour:9,weather:'rain',heat:0,character:'bonnie',disarm:true,teleport:'state_line_store'},
 stages:[
  cut('',[
   shot('state_line_store',[-14,3,20],'state_line_store',6,`bonnie: This is our diner. We came here thirteen years ago, and nobody has ever asked us where we came from.`,{to:[5,0,-5]}),
   shot('@bonnie',[.9,1.5,1.7],'@bonnie',5,`bonnie: I'm a waitress again. There are only four tables, and I like it.`,{near:'state_line_store',fov:32})],
   {music:'blues',outfit:{bonnie:'cotton_dress_old',clyde:'boiler_suit'},spawn:[ped('trooper','deputy',I('state_line_store',2,1),{name:'State trooper, on his dinner',faction:'civilian',behavior:'sit',essential:true}),ped('salesman','man_town',I('state_line_store',-1,2),{name:'Man who travels in brushes',behavior:'sit',essential:true}),ped('boy','drifter',I('state_line_store',-3,3),{name:'Boy by the window',behavior:'sit',essential:true}),q('pot2','coffee_tin',I('state_line_store',0,-2),'Coffee pot')],place:[act('bonnie',I('state_line_store',0,-1),'trooper')]}),
  st('collect',{keys:['pot2'],objective:'Three customers are waiting for breakfast. Get the coffee pot'}),
  use('@trooper','Pour him some coffee','Serve the policeman',{hold:1.2,say:`trooper: You look like somebody I've seen in a picture, ma'am. Have you ever been in the movies?
   bonnie: No, Officer. I've always been a waitress.`}),
  talk(`Radio announcer: It's thirteen years ago this week that the criminals Bonnie and Clyde were shot dead by the police in Louisiana.
   salesman: My wife's brother saw that car. He says that Bonnie Parker smoked big black cigars, and that she laughed when she killed somebody.
   trooper: Is that true?
   salesman: Everybody knows it! You're about the same age as she was, ma'am. Do you remember her?`,{with:'salesman'}),
  pick('The man is wrong about Bonnie Parker. But if she says so, he will ask her how she knows.',[
   ['no','"No."','',{st_said_no:true}],
   ['before','"No, sir, I don\'t remember her. Would you like cream in your coffee?"','',{st_said_cream:true}],
   ['pour','Pour','',{st_said_nothing:true}]],{timeLimit:20}),
  talk(`salesman: It's good that they're dead. Nobody misses them.
   trooper: They killed nine policemen. One of them trained with my sergeant.
    trooper: He was a farmer in Joplin, and he only became a policeman because he couldn't pay his taxes.
   bonnie: Wiley Dunmore.
   trooper: How do you know his name, ma'am?
   bonnie: It was in the newspaper, back then. I've never forgotten it.`),
  use(I('state_line_store',-3,-3),'Close the thirteen envelopes','Every Friday you send money to the families of the thirteen people who died. You never write who it is from. Put the money into the envelopes',{hold:3,music:'sorrow',say:`bonnie: This one is for Mrs. Cobb, and this one is for Mrs. Jessup and her child.
    bonnie: This one is for Mrs. Priddy. I can't bring anybody back. But I can send this every week.`}),
  pick('A boy at the window has hidden a slice of pie in his coat, because he cannot pay for it. The policeman has noticed the empty plate.',[
   ['pay','"I bought him that pie, Officer."','',{}],
   ['cup','Bring the boy a cup of hot chocolate','',{}]]),
  talk(`boy: Why did you help me, ma'am?
   bonnie: Because you were hungry. Drink this while it's hot. Where are you going?
   boy: I don't know. I ran away from home.
   bonnie: Can you go back there?
   boy: I don't know if they still want me.
   bonnie: Do you have a mother who's waiting for you?
   boy: Yes, ma'am.
   bonnie: Then go home to her. There's a bus at noon, and I'll pay for your ticket.`,{with:'boy'}),
  go(F('state_line_store',14,8),'Bring Clyde his coffee. He is repairing a car in the garage',{onFoot:true,music:'romance',spawn:[parked('old_truck','ford_model_t','state_line_store',14,{locked:true}),q('leaf','groceries',F('state_line_store',10,14),'Look at the lettuce on the gatepost')]}),
  talk(`clyde: What were they talking about on the radio?
   bonnie: About Bonnie and Clyde. It's thirteen years ago this week.
   clyde: Do they still say that you smoked cigars?
   bonnie: Yes. And I wasn't allowed to say that it isn't true.`),
  st('collect',{keys:['leaf'],objective:'Somebody has put something on the gatepost. Go and look',music:null}),
  talk(`clyde: That's a head of lettuce. Who would leave that here?
   bonnie: Hamer did that once, Clyde. Do you remember? He knew that we had a rabbit.
   clyde: Hamer? Then he knows that we're alive!
   bonnie: I think he has known it for a long time. He must be an old man now.
   clyde: Then why hasn't he told anybody?
   bonnie: They hired him to stop us, and we stopped. I think that was enough for him.
   clyde: Do we have to leave?
   bonnie: No, Clyde. If he wanted to arrest us, he wouldn't bring us a lettuce. We're staying.`),
  use(I('state_line_store',0,-3),'Make hot chocolate','It is raining. Make hot chocolate for Clyde',{hold:3,music:'romance'}),
  cut('',[
   shot('@clyde',[-.4,1.55,2.1],'@clyde',5,`bonnie: Come in, Clyde. You're wet.
    clyde: Is that hot chocolate? You made that for me on our first evening.
    bonnie: Yes. Now come in and shut the door. You're letting the heat out.`,{near:'state_line_store',fov:32,to:[0,0,-.4]}),
   shot('state_line_store',[-10,2.4,15],'state_line_store',9,'',{fov:36,to:[-8,3,12],lookUp:2})],{place:[act('clyde',I('state_line_store',-1,0),'bonnie'),act('bonnie',I('state_line_store',0,-3),'clyde')]}),
  st('ending',{id:'nobody',text:'Cumie Barrow died in 1942, and Emma Parker died in 1944. Their children read about it in the newspaper and could not go to the funerals. The gang had killed nine policemen and several other people, and nothing that Bonnie and Clyde did later could make up for that. In Dallas there are two graves with their names on them, and both are empty.'})],
 rewards:{money:0,sympathy:0,fame:0,items:{},unlock:{flags:{st_story_complete:true,st_nobody:true}}},medals:[{id:'quiet',text:'Have a quiet day',test:'noKills'}],
 epilogue:'The story is over. You can keep exploring in any year before this one.'}),
];
