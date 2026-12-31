// Chapter 6, The Net. April to May 1934, and after.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver,dayOf} from './_story_kit.js';
const C='6. The Net';
const HENRY=(at,x)=>ped('henry_methvin','henry_methvin',at,{name:'Henry Methvin',faction:'gang',behavior:'follow',essential:true,...x});
export default [
mission(C,'st_30_mud','Tell the Public','6 April 1934','st_29_easter',{
 blurb:'It has rained all night in Oklahoma, and the car is stuck in the mud near a lead mine. Somebody has seen you sleeping in it and called the police.',
 setup:{hour:6.5,weather:'rain',heat:0,character:'clyde',companions:['henry_methvin'],teleport:'commerce_mine',weapons:{bar:60,colt45:28}},
 stages:[
  cut('6 April 1934',[
   shot('commerce_mine',[-20,5,26],'commerce_mine',5,`bonnie: I'm cold, and I'm wet. We've slept in this car in the rain, and now the wheels are full of mud.`,{to:[7,0,-6],lookUp:3}),
   shot('@clyde',[.8,1.4,1.5],'@clyde',4,`clyde: Two men walked past this morning and looked in through the window.
    henry_methvin: Did they recognise us, Mr. Barrow?
    clyde: I think so. We should go before they call the police.`,{near:'commerce_mine',fov:30})],{music:'tension',spawn:[parked('mud_ford','ford_v8_sedan','commerce_mine',-25,{color:0x141414}),prop('planks','crate',B('commerce_mine',6,5)),thing('p1','rope',B('commerce_mine',4,5),'Cable'),thing('p2','crowbar',F('commerce_mine',-9,6),'Pit prop')]}),
  st('enter',{vehicle:'mud_ford',objective:'Get in, and drive back to the road'}),
  use('@mud_ford','Push','The wheels are stuck in the mud',{hold:5,say:`henry_methvin: The wheels are only digging themselves in deeper, Mr. Barrow!
   bonnie: Shall I get out, so that the car is lighter?
   clyde: That won't help, Bonnie. We need something to pull it out.
   bonnie: Then hurry, please. I don't like it here.`}),
  st('collect',{keys:['p1','p2'],objective:'Look for a cable at the mine',checkpoint:true}),
  st('hold_up',{key:'trucker',objective:'A truck is coming. Stop it, and make the driver pull your car out of the mud',spawn:[ped('trucker','worker',R('commerce_mine',12,3),{name:'Mine trucker',behavior:'idle'}),parked('ore_truck','truck_flatbed','commerce_mine',16)],failIf:[{dead:'trucker'}]}),
  use('@mud_ford','Fasten the cable to the bumper','Fasten the cable to your car',{hold:3}),
  cut('',[shot('commerce_mine',[-12,1.7,16],'@boyle',4,`abbott: Percy, those aren't drunks. That's Clyde Barrow!
    boyle: I see it, Cal. Be careful.`,{fov:34})],{spawn:[ped('abbott','deputy',R('commerce_mine',-48,4),{name:'Constable Cal Abbott',faction:'civilian',essential:true,behavior:'scripted'}),ped('boyle','deputy',R('commerce_mine',-50,5),{name:'Chief Percy Boyle',faction:'civilian',essential:true,behavior:'scripted'})]}),
  pick('Two policemen have arrived. The older one, Constable Abbott, is reaching for his gun, and Henry is aiming at him.',[
   ['call','Shout, "Mister, don\'t! Leave your gun!"','',{st_abbott_warned:true},{sympathy:1}],
   ['duck','Stand in front of Bonnie, to protect her','',{st_abbott_shielded:true}]]),
  cut('',[shot('commerce_mine',[-26,8,30],'commerce_mine',3,'',{lookUp:2}),
   shot('@boyle',[.8,1.4,1.5],'@boyle',4,`boyle: You've killed Cal! He was sixty years old, and his son has nobody else!`,{near:'commerce_mine',fov:28})],{flash:'gunburst',music:'sorrow',place:[act('abbott',R('commerce_mine',-46,4),null,'die_back'),act('boyle',R('commerce_mine',-49,5),null,'hands_up')]}),
st('enter',{vehicle:'mud_ford',objective:'The car is free. Put the police chief, Percy Boyle, in the back seat, and drive away',spawn:[ped('boyle','deputy',R('commerce_mine',-46,4),{name:'Chief Percy Boyle',faction:'civilian',essential:true,behavior:'follow'})]}),
    go(R('commerce_mine',45),'The miners have heard that Constable Abbott is dead. They have come out of the mine and are standing on the road',{inVehicle:true,radius:12,checkpoint:true,music:null,failIf:[{kills:1}],spawn:[ped('miner','worker',R('commerce_mine',50,3),{name:'Miner',count:6,spread:9,behavior:'idle',faction:'civilian'}),ped('foreman','worker',R('commerce_mine',47,1),{name:'Shift boss',behavior:'idle',faction:'civilian',essential:true})],say:`boyle: They've come for Cal. He was their policeman for ten years. He knew every one of their children by name.
   henry_methvin: They're not leaving the road, Mr. Barrow.
   bonnie: Drive more slowly, Clyde. They're mourning for him. Even slower, please.`}),
  pick('The foreman of the miners is standing in front of the car. He has seen the police chief in the back seat. The police are not far behind you.',[
   ['hats','Stop, take off your hat, and wait until they let you through, although it costs you time','hats',{st_hat_off:true},{sympathy:3}],
   ['through','Keep driving, so that they have to jump out of the way','through',{st_drove_through:true},{sympathy:-5,heat:2}]]),
  label('hats'),talk(`foreman: Percy, is that you in the car? Are you hurt?
   boyle: Only a little, Tom. Let them through. I don't want anybody else to be shot today.
   foreman: You killed a good man, Barrow.
   clyde: I know, sir. I'm sorry.
   foreman: I don't want to hear that from you. Let them through, everybody. They stopped for Cal, so let them go.`),jump('lane'),
  label('through'),st('race',{checkpoints:[R('commerce_mine',75),R('commerce_mine',110)],laps:1,rivals:[],inVehicle:true,timeLimit:45,objective:'The miners are throwing stones at you. Drive on, and do not hit anybody',music:'chase',failIf:[{kills:1}],say:`boyle: Why didn't you stop? They only wanted to say goodbye to him!`}),
  label('lane'),
  st('escort',{key:'boyle',at:on('commerce_mine','drive_diner',.35),inVehicle:true,objective:'Police Chief Boyle has a small wound on his head. Put him in the car, and drive away',checkpoint:true,failIf:[{dead:'boyle'},{vehicleDestroyed:'mud_ford'}],heat:2,music:'chase'}),
  talk(`clyde: There will be police on the roads by now. Where are they waiting for us, Chief?
   boyle: I won't tell you that, Barrow.
   clyde: I didn't think you would.
   bonnie: Watch his face, Clyde. He can't lie. When he's nervous, his neck goes red.`),
  pick('There are two roads: past the smelter, or along the river. When the chief sees the sign to the river, his neck goes red.',[
   ['river','Take the river road. He is nervous because the police are not there','fork_two',{st_read_boyle:true}],
   ['smelter','Take the smelter road. He is nervous because the police are at the river','fork_one_wrong',{st_misread_boyle:true}]],{timeLimit:16,checkpoint:true}),
  label('fork_one_wrong'),st('lose',{key:'smelter_block',distance:160,heat:2,music:'chase',objective:'The police have closed the smelter road. Turn round',failIf:[{dead:'boyle'}],spawn:[carOn('smelter_block','ford_police','commerce_mine','drive_diner',.47,{driver:'smelter_man'}),ped('smelter_man','deputy',on('commerce_mine','drive_diner',.48),{name:'Deputy',behavior:'drive',faction:'police'})],say:`boyle: I didn't tell you anything!
   bonnie: No, Chief, you didn't. I read your face, and I got it wrong.`}),
  label('fork_two'),
  pick('There are two roads again: past the church, or across the covered bridge. The chief says in a friendly voice, "That\'s a pretty church."',[
   ['church','He wants to send us to the church, because the police are there. Take the bridge','fork_done',{st_read_boyle_twice:true}],
   ['bridge','He only likes the church. Take the road past the church','fork_two_wrong',{st_church_supper:true}]],{timeLimit:16}),
  label('fork_two_wrong'),use('@ladies_0','Take the food, and thank them','Forty armed men are having breakfast at the church. They are looking for you, but they do not recognise you. A woman is offering you food',{hold:2,heat:0,inVehicle:false,failIf:[{dead:'boyle'}],spawn:[ped('ladies','woman_town',on('commerce_mine','drive_diner',.68),{name:'Lady of the church, with eggs',count:2,spread:7,behavior:'work',faction:'civilian',essential:true}),ped('posse_cook','farmer',on('commerce_mine','drive_diner',.7),{name:'Man with a rifle and a plate',behavior:'guard',faction:'civilian',essential:true})],say:`ladies_0: Good morning! Have you had breakfast? We've made enough for everybody.
   bonnie: No, ma'am. That's very kind of you.
   ladies_0: What's the matter with the gentleman in the back? He looks ill.
   boyle: It's nothing, ma'am. I only hit my head.
   posse_cook: We're looking for a black Ford with two men and a woman in it. Have you seen it?
   clyde: No, sir. Which way did it go?
   posse_cook: If we knew that, we wouldn't be standing here.
   boyle: I could have told them who you are. But then you'd have started shooting, and there were women and children there.`}),
  label('fork_done'),
  ...branch([['st_read_boyle_twice',talk(`boyle: How did you know where they were?
   bonnie: From your face, Chief. When I was a waitress, I learned to see what people are thinking.`,{heat:0})]]),
  talk(`boyle: You're bleeding, Chief. Hold still, I'll clean it for you.
   bonnie: Thank you, Miss Parker. You've done this before.
   boyle: I've been a policeman for thirty years. Do you know which criminals we never catch?
    boyle: The ones that nobody talks about. They leave, they never write to anybody, and they live quietly.
   boyle: We couldn't do that, Chief. I could never leave my mother without a word.
   bonnie: Clyde, he can't go home to his wife in that shirt. Let's give him a clean one.`,{music:'blues'}),
  st('buy',{item:'blue_plate',count:4,at:'drive_diner',objective:'Get breakfast for four at the Sixty-Six Diner'}),
  talk(`boyle: When you let me go, the newspapers will ask me about you. What shall I tell them?
   clyde: Tell them that we're sorry about Constable Abbott.
   boyle: Are you really sorry?
   clyde: Yes. I'm sorry about every one of them. But that doesn't help anybody now.`,{with:'boyle'}),
  swap('bonnie'),
  pick('Chief Boyle asks Bonnie, "And you, Miss Parker? What shall I tell the newspapers from you?"',[
   ['cigar','"Tell them that I don\'t smoke cigars."','',{st_tell_cigar:true},{sympathy:3}],
   ['laugh','"Tell them that I didn\'t laugh when those two policemen died."','',{st_tell_laugh:true},{sympathy:4}],
   ['mother','"Tell my mother that I\'m all right, and that I\'m eating well."','',{st_tell_mother:true},{sympathy:3}]]),
  st('deliver',{ped:'boyle',at:R('stringtown_dance',-30,3),objective:'Let the chief out near the station. Give him a clean shirt and money for the bus',onDone:{money:-10}}),
  cut('',[shot('stringtown_dance',[-15,3,20],'@boyle2',6,`boyle2: Give yourselves up, Miss Parker. If you go on like this, they'll kill you both.
    bonnie: If Clyde gives himself up, they'll put him in the electric chair. So I'm staying with him. Goodbye, Chief.`,{fov:34})],{spawn:[ped('boyle2','deputy',R('stringtown_dance',-32,4),{name:'Chief Percy Boyle',faction:'civilian',essential:true})]})],
 rewards:{money:0,sympathy:-6,fame:14,items:{},unlock:{flags:{st_boyle:true}}},medals:[{id:'chief',text:'Do not let the chief be hurt, and kill nobody',test:'noKills'},{id:'mud',text:'Finish in under fifteen minutes',test:'time<900'}],
 news:{headline:'CHIEF FREED, CONSTABLE BURIED',body:'Constable Cal Abbott, 60, was shot dead by the Barrow gang on Friday. Police Chief Percy Boyle was kidnapped and set free the same day. He has brought a message from Bonnie Parker.'}}),

mission(C,'st_31_trails_end','The Last Page','6 May 1934','st_30_mud',{
 giver:giver('Emma Parker','woman_town','parker_house','emma_parker'),
 blurb:'Bonnie and Clyde want to see their families, but the police are watching both houses. First they need a car that nobody knows.',
 setup:{hour:16,weather:'clear',heat:0,character:'clyde',teleport:'dallas_mansion'},
 stages:[
  talk(`gardener: Good afternoon. Can I help you?
   bonnie: I was looking at your roses. They're so beautiful that I asked my husband to stop.
   gardener: They belong to the lady of the house. I only look after them. Would you like one?
   bonnie: That's so kind of you! May I have that small one?
   gardener: Of course, miss. Is your husband interested in cars? He's looking at our new Ford.
   bonnie: Yes. He loves cars.`,{with:'gardener',objective:'There is a new tan Ford V8 in the driveway on Swiss Avenue. Bonnie talks to the gardener while Clyde steals the car',music:'romance',spawn:[parked('tan_ford','ford_v8_sedan','dallas_mansion',18,{color:0xb9a98a,locked:true}),ped('gardener','worker',F('dallas_mansion',-8,8),{name:'Gardener',behavior:'work',essential:true})]}),
  st('minigame',{game:'hotwire',opts:{difficulty:2},objective:'Start her'}),
  st('enter',{vehicle:'tan_ford',objective:'Get in the Ford'}),
  go('west_dallas_scrap','Drive to Tully\'s scrapyard for new number plates',{inVehicle:true,checkpoint:true,say:`clyde: This car is almost new, Bonnie. Nobody has ever seen us in it.
   bonnie: What will the police be looking for?
   clyde: For our old black Ford.
   bonnie: Then we can finally visit our mothers.`}),
  use('@tully','Trade plates','Tully has number plates from Arkansas. Put them on the car',{hold:2,spawn:[who('tully','Tully Banks','worker',F('west_dallas_scrap',3,3),'tully_banks')],say:`tully: A policeman was here, Clyde. A big, quiet man. I think that it was Frank Hamer, the one who's hunting you.
   clyde: What did he want to know?
   tully: What car you're driving now.
   clyde: What did you tell him?
   tully: That I've only ever seen you in the black Ford. That was true yesterday.
   clyde: Then he knows nothing about this car. As long as nobody sees us in it, he can't find us.
   bonnie: So we mustn't let any policeman see us in it, Clyde. Not even once.`}),
  ...branch([['st_trail_west',talk(`tully: He came back from Kansas, and he was covered in dust. He said that somebody had left a false trail for him there.
   bonnie: That was us. Was he angry?
   tully: No. He said that it was clever.`)],['st_trail_north',talk(`tully: He came back from the Ozarks. He asked me if I knew anything about a preacher and a goat.
   bonnie: What did you tell him?
   tully: That I don't know any goats.`)]]),
  ...branch([['st_ray_confronted',talk(`tully: And there's something in the newspaper about you. Raymond Hamilton has written a letter.
    tully: He says that he's a gentleman, and that you're only a cheap thief, Clyde.
   clyde: I got him out of prison, and this is how he thanks me.
   tully: That's Raymond.`)],['st_ray_let_go',talk(`tully: And they've caught Raymond Hamilton. The newspaper asked him about you, Clyde.
   clyde: What did he say?
   tully: That you always keep your promises.`)]]),
  st('photograph',{at:R('west_dallas_church',0,4),objective:'Climb the church tower, and count the police cars that are watching your families'}),
  talk(`tully: If you want to see your mothers, wait for them at Sharecropper Row.
    tully: Nell will bring them out in her laundry van at five o'clock. The policemen know that van, and they never search it.`),
  talk(`clyde: I can see four police cars on your mother's street, and three on my mother's street. There are none on the road along the river.
   bonnie: Then we can take the river road.
   clyde: That's what worries me. Why is nobody watching it?`),
  pick('Nell will bring the mothers out in her laundry van. But the van may be stopped. Which way do you drive to the meeting place?',[
   ['river','Take the river road','river',{st_took_river:true}],
   ['long','Take the long way past the cement works','rows',{st_took_long:true}],
   ['decoy','Drive past your mother\'s house in the tan Ford, so that the police chase you and the mothers can leave safely. Then the police will know this car','decoy',{st_took_decoy:true}]]),
  label('decoy'),
  go(R('parker_house',-10),'Drive past Emma\'s house slowly, and sound the horn, so that the police see you',{inVehicle:true,music:'tension',checkpoint:true,spawn:[parked('watch_car','ford_police','parker_house',-45,{driver:'watch_man'}),ped('watch_man','deputy',R('parker_house',-47,4),{name:'Deputy',behavior:'drive',faction:'police'})],say:`bonnie: There's Mama at the window, Clyde! She's already wearing her hat!
   clyde: Good. When all the police are behind us, she can leave the house.`}),
  st('lose',{key:'watch_car',distance:220,heat:3,music:'chase',objective:'All seven police cars are following you. Lead them out of West Dallas, and then get away from them',failIf:[{vehicleDestroyed:'tan_ford'}],say:`clyde: They've all seen the new car now, Bonnie. We'll have to be very fast!
   bonnie: Then go faster!`}),
  jump('field'),
  label('river'),go('hoover_camp','Drive along the river',{inVehicle:true,music:'tension'}),
  talk(`bonnie: There's a gray car under the bridge, Clyde. That's Hamer's car!
   clyde: I see it. But there's nobody in it.
   bonnie: He put lettuce on the hood, the way we feed our rabbit. He wants us to know that he was here.`),jump('field'),
  label('rows'),go('cement_works','Drive past the cement works',{inVehicle:true}),
  talk(`bonnie: You brought me up here on our first evening, Clyde, in a stolen car. I told you that I wanted an apartment over there with a telephone.
   clyde: And I wanted my own garage.
   bonnie: I'd still like that.`),
  label('field'),
  go('sharecropper_row','Meet your families near Sharecropper Row',{inVehicle:true,checkpoint:true}),
  swap('bonnie'),
  cut('6 May 1934',[
   shot('sharecropper_row',[-20,4,28],'sharecropper_row',5,'',{to:[8,0,-6]}),
   shot('@emma',[1,1.4,1.8],'@emma',4,`emma: Bonnie! Let me look at you. You've done your hair.
    bonnie: I wanted to look nice for you, Mama.`,{near:'sharecropper_row',fov:32})],{music:'romance',spawn:[who('emma','Emma Parker','woman_town',F('sharecropper_row',4,14),'emma_parker'),who('cumie','Cumie Barrow','woman_town',F('sharecropper_row',-4,14),'cumie_barrow'),who('henry_b','Henry Barrow','farmer',F('sharecropper_row',-6,15),'henry_barrow'),ped('billie','woman_town',F('sharecropper_row',6,16),{name:'Billie Jean',essential:true}),prop('fire','campfire',F('sharecropper_row',0,16)),parked('fams','ford_model_a','sharecropper_row',14)],place:[act('bonnie',F('sharecropper_row',3,16),'emma','sit'),act('clyde',F('sharecropper_row',-3,16),'cumie','sit')]}),
  ...branch([['st_took_decoy',talk(`cumie: All seven police cars drove off after you, Clyde! So we simply got into our car and came here.
   henry_b: I even stopped at every stop sign.
   emma: And nobody followed us.`)]]),
  ...branch([['st_farmer_fed',talk(`Tenant farmer: Good evening. I'm not going to disturb you. I'll stand at the road with my gun, and I'll warn you if the police come.
   emma: Who is that man, Bonnie?
   bonnie: A farmer. He wanted to turn us in once, and we gave him supper. He hasn't forgotten it.`)]]),
  st('photograph',{key:'cumie',objective:'Take a photograph of both families together'}),
  talk(`bonnie: I'm writing a poem about Clyde and me, and I need help with the last verse. Will each of you write down one word that's important to you?
   henry_b: I can't spell very well, Bonnie.
   bonnie: That doesn't matter, Mr. Barrow.`),
  st('collect',{keys:['w_emma','w_cumie','w_henry','w_billie','w_clyde'],checkpoint:true,weather:'cloudy',objective:'The wind has blown away the five pieces of paper with the words. Catch them',spawn:[['w_emma','Emma\'s word: "supper"',14,22],['w_cumie','Cumie\'s word: "both"',-13,25],['w_henry','Henry\'s word: "gate"',-18,18],['w_billie','Billie Jean\'s words: "remember when"',18,30],['w_clyde','Clyde\'s word. He has not shown it to anybody',2,36]].map(([k,l,r,o])=>({...thing(k,'poem_sheet',F('sharecropper_row',r,o),l),quest:true})),say:`billie: That one's flying across the ditch, Mama! Catch it!
   emma: I'm nearly fifty years old, Billie!
   cumie: I've got mine! It almost fell into the fire!`}),
  talk(`bonnie: "Supper", "both", "gate" and "remember when". And yours says "Bonnie", Clyde.
   clyde: You asked for a word that's important to me.
   bonnie: Thank you, Clyde. I don't know how to put that into a poem.
   clyde: You'll find a way.`),
  st('minigame',{game:'poem',opts:{theme:'last_page',lines:4,words:['supper','both','gate','remember']},objective:'Finish the poem with the five words, and then give it to your mother'}),
  ...branch([['st_lied_emma',[pick('Two years ago Bonnie told her mother that she was selling cosmetics in Houston. They have never talked about that lie since. Should she talk about it tonight?',[
   ['leave_it','Say nothing about it, and give her the poem','',{st_houston_left:true}],
   ['truth_now','"I lied to you about Houston, Mama. I knew that I was going away with Clyde, and that it was dangerous. I\'m sorry."','',{st_emma_truth:true},{sympathy:-3}]]),
   ...branch([['st_emma_truth',talk(`emma: Why are you telling me that tonight, Bonnie? It was such a nice evening.
   bonnie: Because I don't want there to be a lie between us.
   emma: I telephoned for a whole week to find you. I thought that something terrible had happened to you.
   bonnie: I won't lie to you again, Mama. Whatever happens, I'll let you know. And if I can't say it, I'll find another way to tell you.
   emma: Thank you, Bonnie. I need a minute alone. I'll sit in the car.`)]])]]]),
  use('@emma','Give Mama the poem','Give your mother the poem',{hold:2}),
  talk(`emma: Is this poem about you and Clyde, Bonnie? Does it say that you'll die?
   bonnie: Yes, Mama.
   emma: Then I can't read it tonight. I'll read it when I'm at home.
   bonnie: Mama, if they kill us...
   emma: Please don't talk about that.
   bonnie: I have to. If they kill us, don't leave me with strangers.
    bonnie: Bring me home, and let me lie in our front room for one night, with you and Billie beside me.`),
  pick('Emma asks, "And where do you want to be buried, Bonnie?"',[
   ['together','"Next to Clyde, Mama."','',{st_burial_together:true}],
   ['home','"Somewhere near you, Mama, so that you can walk there."','',{st_burial_home:true}],
   ['joke','"I don\'t mind, Mama. Next to a gas station, if you like. Then Clyde will feel at home."','',{st_burial_joke:true}]]),
  swap('clyde'),
  use('@cumie','Sit with your mother','Sit down with your mother',{hold:1}),
  talk(`cumie: I pray for you and Bonnie every night, Clyde. I used to pray that you'd get away.
   clyde: And what do you pray for now, Mama?
   cumie: That it doesn't hurt, son. If they kill you, I pray that it's quick, and that neither of you is left alone.
   clyde: I pray for that too, Mama.`),
  ...branch([['st_emma_truth',talk(`henry_b: I've brought your old saxophone, Clyde. Will you play something for us?
   clyde: Not tonight, Pop. Bonnie's mother is crying.`)]],[st('minigame',{game:'sax',opts:{song:'levee_blues',difficulty:1},objective:'Play a song on your old saxophone for your families',music:'romance'})]),
  go(R('sharecropper_row',60),'It is late. Say goodbye, and get in the car',{inVehicle:true,music:'sorrow',radius:16}),
  cut('',[shot('sharecropper_row',[-6,1.6,10],'@emma',7,`emma: She waved until I couldn't see the car any more. She has always said that it's bad luck to look back, but tonight she did.`,{to:[0,2,6],fov:32})])],
 rewards:{money:0,sympathy:2,fame:0,items:{red_beans:2},unlock:{flags:{st_last_visit:true}}},medals:[{id:'ghost',text:'Do not let anybody recognise the tan Ford',test:'stealth'},{id:'gleam',text:'Do not damage the new car',test:'vehicleHealth>70'}]}),

mission(C,'st_32_black_lake','A House with a Porch','21 May 1934','st_31_trails_end',{
 giver:giver('John Cole','farmer','gibsland_store','john_cole'),
 blurb:'Henry\'s parents have found you an empty house in the woods of Louisiana. Clyde would like to buy it. Nobody seems to be looking for you here.',
 setup:{hour:9,weather:'cloudy',heat:0,character:'bonnie',companions:['henry_methvin'],teleport:'cole_house'},
 stages:[
  cut('21 May 1934',[
   shot('cole_house',[-15,3,21],'cole_house',6,`bonnie: We've been here for ten days, Clyde. It's the first time that we've had a house of our own.`,{to:[6,0,-6],lookUp:2}),
   shot('@clyde',[1,1.5,2],'@clyde',5,`clyde: The roof has holes in it. I can see the sky.
    bonnie: I don't mind that.
    clyde: You will in ten minutes. It's going to rain.
    bonnie: Then we'd better mend it! Henry, come and help us!`,{near:'cole_house',fov:34})],{music:'romance',spawn:[parked('tan_ford','ford_v8_sedan','cole_house',8,{color:0xb9a98a}),thing('broom','rope',B('cole_house',3,4),'Broom'),thing('shutter','crowbar',F('cole_house',-7,5),'Hammer and nails')]}),
  st('collect',{keys:['broom','shutter','sh1','sh2','sh3','sh4'],timeLimit:110,checkpoint:true,objective:'It will start to rain in a few minutes. Find a hammer, nails and boards for the roof',onFail:{flags:{st_roof_leaks:true}},onDone:{flags:{st_roof_whole:true}},spawn:[['sh1','Wooden shingles from the henhouse',B('cole_house',-9,9)],['sh2','Wooden shingles under the table',I('cole_house',-3,2)],['sh3','Metal sign',R('cole_house',26,6)],['sh4','Metal lid',B('cole_house',8,12)]].map(([k,l,at])=>({...thing(k,'lumber_load',at,l),quest:true})),say:`henry_methvin: It says "SNUFF" on this one, Miss Bonnie. Can we use it?
   bonnie: Yes, Henry! We can use anything that keeps the rain out!`}),
  use({...F('cole_house',0,-3),layer:'roof'},'Hammer','Climb onto the roof, and nail down the shingles',{hold:4,timeLimit:50,weather:'cloudy',onFail:{flags:{st_roof_leaks:true,st_roof_whole:false}},say:`clyde: I've repaired a hundred cars, but I've never repaired a house.
   bonnie: When you've finished the roof, could you make me a shelf?
   clyde: Yes. What do you want to put on it?`}),
  st('photograph',{at:R('cole_house',85,3),objective:'From the roof you can see the whole road. Look who is coming',music:'tension',spawn:[parked('ivy_truck','truck_flatbed','cole_house',84,{driver:'ivy'}),who('ivy','Ivy Methvin','farmer',R('cole_house',83,3),'ivy_methvin',{behavior:'drive'}),who('ava','Ava Methvin','woman_town',R('cole_house',86,3),'ava_methvin')],say:`bonnie: That's Henry's father, Ivy. It's the second time today that he's driven past.
   clyde: Maybe he wants to look at the lake.
   bonnie: He always waves, but he never stops.
   clyde: Look at his front wheel. It's loose! It's going to come off!`}),
  st('collect',{keys:['loose_wheel'],timeLimit:38,objective:'The front wheel has come off Ivy\'s truck, and it is rolling down to the lake. Stop it',music:'town',onFail:{flags:{st_wheel_swam:true}},spawn:[{...thing('loose_wheel','tyre_new',B('cole_house',4,30),'Stop the wheel'),quest:true}]}),
  ...branch([['st_wheel_swam',talk(`bonnie: The wheel has rolled into the lake, Clyde.
   clyde: I saw it.
   bonnie: One of us has to get it out.
   clyde: I'll go. The water is only this deep.`)]],[talk(`henry_methvin: I've stopped it, Mr. Barrow!`)]),
  swap('clyde'),
  use('@ivy_truck','Get down in the dirt and mend the hub','Repair the wheel. The others lift the truck while Clyde works under it',{hold:6,say:`clyde: This wheel is worn out, Mr. Methvin. It'll come off again one day while you're driving.
   ivy: I know. I don't have the money for a new one.`}),
  talk(`ivy: Will you stay here for long, Mr. Barrow?
   clyde: I'd like to buy this house, if I can. Bonnie likes it here, and I'm tired of running.
   ivy: That's good to hear, Mr. Barrow.
   ava: Ivy, your hands are shaking. We should go home.
   bonnie: Come in, Mrs. Methvin, it's going to rain. I'll make coffee.
   ava: No, thank you. We only wanted to see if you're all right. We have to go.`,{with:'ivy'}),
  swap('bonnie',{checkpoint:true}),
  cut('',[shot('cole_house',[-9,2,13],'cole_house',4,`bonnie: Here comes the rain!`,{to:[3,0,-4],lookUp:3})],{weather:'rain',music:'romance'}),
  ...branch([['st_roof_leaks',[
   st('collect',{keys:['pt1','pt2','pt3','pt4','pt5'],timeLimit:60,objective:'The rain is still coming in through the roof. Put a pot under every leak',onFail:{flags:{st_wet_bed:true}},spawn:[['pt1','stew_pot','Cooking pot',-3,-2],['pt2','coffee_tin','Coffee can with flowers in it',2,1],['pt3','tin_cup','Tin cup',4,-3],['pt4','fedora','Clyde\'s hat',-4,3],['pt5','milk_can','Milk can',0,5]].map(([k,i,l,r,o])=>({...thing(k,i,I('cole_house',r,o),l),quest:true})),say:`henry_methvin: It's coming in under the "SNUFF" sign too!`}),
   talk(`bonnie: Listen, everybody! Every drop makes a different sound. It's like music.
   clyde: It's a leaking roof, Bonnie.
   bonnie: I know. But I like it.`)]]],
   [talk(`bonnie: It's raining so hard out there, and we're warm and dry in here.
   clyde: The bed is dry, at least.
   bonnie: This is the life that I wanted, Clyde.
   clyde: I want it too. I've never stayed anywhere long enough to repair something.`)]),
  go('gibsland_cafe','The rain has stopped. Drive to Gibsland for coffee and a newspaper',{limp:true,weather:'clear',checkpoint:true,spawn:[who('rosa','Rosa Canfield','waitress',I('gibsland_cafe',0,-2),'rosa_canfield',{behavior:'work'}),who('odessa','Sister Odessa','woman_town',F('gibsland_cafe',6,5),'sister_odessa')]}),
  st('buy',{item:'coffee',count:2,at:'gibsland_cafe',objective:'Buy two coffees',say:`rosa: Good morning! You two live in the old Cole house, don't you? Sit down, the coffee is fresh.`}),
  talk(`odessa: Sit down, child. I want to tell you something. There are four strangers at the hotel in Arcadia.
    odessa: They say that they're here to fish, but they have no fishing rods.
   bonnie: Why are you telling me that?
   odessa: You carried my basket for me last week, and I don't want anything to happen to you.
    odessa: I think that they're policemen. Tell your husband about it. Don't keep it to yourself.`,{with:'odessa',objective:'An old woman, Odessa, wants to talk to Bonnie. Sit down next to her'}),
  pick('Four strangers in Arcadia may be policemen who are looking for you. Clyde is across the street, buying screws for Bonnie\'s shelf. He is happy. Does she tell him?',[
   ['tell','Tell Clyde about the four strangers now','told',{st_warned_clyde:true}],
   ['shelf','Say nothing today, so that he can enjoy the day','shelf',{st_kept_quiet:true}]]),
  label('told'),
  use('@fisher','Ask the man if he has caught any fish','One of the strangers is standing at the bridge on your way home. Talk to him',{hold:1.5,music:'tension',checkpoint:true,spawn:[ped('fisher','man_town',on('gibsland_cafe','cole_house',.5),{name:'Man with a new fishing pole',behavior:'sit',essential:true})],say:`fisher: Fish? No, ma'am. I haven't caught any.
   bonnie: There's no hook on your line, sir.
   fisher: Oh. I must have forgotten it.
   bonnie: Then you'll have to wait a long time for a fish.
   fisher: You look like a nice person, ma'am. If I were you, I'd leave this place today, and I'd go a long way away.`}),
  talk(`clyde: If they're policemen, we have to leave, Bonnie.
   bonnie: But where shall we go?
   clyde: I don't know. For the first time I don't want to go anywhere.
   bonnie: And you've just bought the screws for my shelf.
   clyde: They don't know where we live, or they'd have come already. Let's stay until the end of the week.
   bonnie: Until the end of the week, then. And after that we'll go far away.`),jump('shreve'),
  label('shelf'),talk(`clyde: I've bought brass screws for your shelf. They won't rust.
   bonnie: That's lovely, Clyde.
   clyde: You're very quiet. Is something wrong?
   bonnie: No. I was only thinking about the shelf.`),
  label('shreve'),
  go(R('shreveport_docks',-20),'Drive Henry to town to buy sandwiches',{inVehicle:true,checkpoint:true,music:'town'}),
  st('follow',{key:'henry_w',path:[F('shreveport_docks',-8,8),F('shreveport_docks',-22,14),F('shreveport_docks',-40,20)],min:3,max:45,objective:'Henry has gone into the shop to buy sandwiches. Wait for him',spawn:[ped('henry_w','henry_methvin',F('shreveport_docks',0,6),{name:'Henry Methvin',faction:'gang',behavior:'scripted',essential:true}),parked('patrol','ford_police','shreveport_docks',12)]}),
  cut('',[shot('shreveport_docks',[-12,2.4,17],'@henry_w',4,`clyde: There's a police car. I'll drive round the block, and then we'll pick Henry up.`,{fov:36}),
   shot('@henry_w',[.8,1.5,1.5],'@henry_w',5,`henry_w: They're gone. Now I have to run. The sheriff said that he'll let me live if I leave them today.`,{near:'shreveport_docks',fov:28})],{music:'sorrow'}),
  ...branch([['st_henry_welcomed',talk(`henry_w: Mr. Barrow came back for me in the fog when nobody else would. And now I'm helping the police to catch him.`,{with:'henry_w'})]],[talk(`henry_w: Mr. Barrow said that I'd have to pay him back for getting me out. And now I'm helping the police to catch him.`,{with:'henry_w'})]),
  st('race',{checkpoints:[R('shreveport_docks',60),R('shreveport_docks',90),R('shreveport_docks',40),R('shreveport_docks',4)],laps:1,rivals:[],inVehicle:true,timeLimit:75,remove:['henry_w'],objective:'Drive round the block, and come back for Henry',music:'tension',onFail:{flags:{st_block_slow:true}}}),
  talk(`bonnie: Henry is gone, Clyde. He paid for the sandwiches and left them on the counter.
   clyde: Maybe he was afraid of the police car. He knows what to do.
    clyde: If we lose each other, we meet at his father's house on Wednesday morning, on the road to Sailes.`),
  pick('Henry has never paid for anything before, and now he has disappeared. That is strange. What does Bonnie say?',[
   ['say','"Something is wrong, Clyde. He paid for them, and he left them there."','',{st_doubted_henry:true}],
   ['trust','"He\'s young, and he was frightened. We\'ll see him on Wednesday."','',{st_trusted_henry:true}]]),
  jump('doubt','st_doubted_henry'),talk(`clyde: Then we'll meet him on Wednesday.`),jump('eve'),
  label('doubt'),talk(`clyde: I got Raymond out of prison because he was waiting for me. Henry is waiting for me too.
   bonnie: But what if it's a trap, Clyde?`),...branch([['st_back_for_buck',talk(`clyde: I went back for Buck, although I couldn't save him. I won't leave Henry alone either.
   bonnie: Even if it's a trap?
   clyde: Even then. I couldn't live with it if he needed me and I hadn't come.`)]],[talk(`clyde: I didn't go back for Buck, and I think about it every night. I won't leave Henry alone as well.
   bonnie: Even if it's a trap?
   clyde: Even then. I couldn't live with it a second time.`)]),
  label('eve'),
  cut('At the same time, in a hut in the woods',[
   shot('gibsland_church',[-9,2,13],'@hamer',5,`kern: Mr. Methvin will help us to catch Bonnie and Clyde, Captain Hamer.
    kern: But he wants a promise in writing that his son Henry won't go to prison in Texas.
    hamer: The Governor has signed it. Here it is.
    ivy_c: And nobody will find out that we helped you?
    hamer: People will find out, Mr. Methvin. I can't promise you that. But your son will live.`,{fov:34}),
   shot('@ivy_c',[.8,1.4,1.5],'@ivy_c',6,`ivy_c: Barrow repaired my truck this morning. He was kind to me.
    hamer: Then he'll stop if he sees that your truck has broken down. Which wheel did he repair?
    ivy_c: The front wheel, on the left.
    hamer: On Wednesday morning you'll stand on the Sailes road with that wheel taken off. When he stops to help you, we'll be waiting in the trees.
    ivy_c: I'm only doing this for Henry. He's my son.`,{near:'gibsland_church',fov:28,to:[0,0,-.2]})],{grade:'noir',teleport:'gibsland_church',music:'tension',spawn:[ped('hamer','hamer',F('gibsland_church',0,4),{name:'Frank Hamer',faction:'civilian',essential:true}),who('kern','Sheriff Amos Kern','deputy',F('gibsland_church',3,4),'amos_kern',{faction:'civilian'}),who('ivy_c','Ivy Methvin','farmer',F('gibsland_church',-2,5),'ivy_methvin')]}),
  ...branch([['st_took_decoy',talk(`kern: What car are they driving, Captain?
   hamer: A tan Ford V8 with number plates from Arkansas.
    hamer: They drove it past seven police cars in West Dallas, so that their mothers could leave the house.
   kern: That was a stupid thing to do.
   hamer: No. They did it for their mothers. But now I know the car.`)]]),
  use(I('cole_house',2,-4),'Fasten the shelf to the wall','Go home, and put up Bonnie\'s shelf',{hold:3,grade:'color',teleport:'cole_house',music:'romance',say:`clyde: There. Is it straight?
   bonnie: It's perfect. Nobody has ever made me a shelf before.`}),
  pick('What does Bonnie put on the shelf?',[
   ['can','The coffee can with the flowers','',{st_shelf_flowers:true}],
   ['poem','The poems','',{st_shelf_poems:true}],
   ['gun','Clyde\'s pistol, so that he does not have to wear it tonight','',{st_shelf_pistol:true}]]),
  ...branch([['st_roof_leaks',talk(`clyde: Tomorrow I'll repair the rest of the roof. I can buy shingles in Gibsland.
   bonnie: But leave the "SNUFF" sign where it is. I like it.`)]],[talk(`clyde: The roof doesn't leak any more! Not one drop came in!
   bonnie: You could do that for a living, Clyde. You could repair roofs.`)]),
  jump('gate_1','st_kind_waitress'),jump('no_knock'),label('gate_1'),
  jump('gate_2','st_told_emma'),jump('gate_2','st_emma_truth'),jump('no_knock'),label('gate_2'),
  jump('gate_3','st_returned_rattle'),jump('no_knock'),label('gate_3'),
  jump('gate_4','st_blanche_told'),jump('gate_4','st_read_blanche'),jump('no_knock'),label('gate_4'),
  jump('gate_5','st_burned_negatives'),jump('no_knock'),label('gate_5'),
  jump('gate_6','st_undertaker_paid'),jump('no_knock'),label('gate_6'),
  jump('gate_7','st_cory_gentle'),jump('no_knock'),label('gate_7'),
  jump('gate_8','st_henry_welcomed'),jump('no_knock'),label('gate_8'),
  jump('no_knock','st_hamer_knew'),jump('no_knock','st_took_decoy'),
  jump('gate_9','st_hat_off'),jump('no_knock'),label('gate_9'),
  jump('gate_10','st_warned_clyde'),jump('no_knock'),label('gate_10'),
  cut('',[shot('cole_house',[-7,1.7,10],'@ava_n',5,`ava_n: It's only me, Ava Methvin. I can't come in. I can't stay.
    bonnie: Mrs. Methvin! You're wet through! Has something happened?
    ava_n: I've been standing at your gate for an hour. I didn't know if I should tell you.`,{fov:34}),
   shot('@ava_n',[.7,1.5,1.4],'@ava_n',7,`ava_n: Henry told me what you did in the fog. He told me that you came back for him, and that you said, "Everybody comes with us."
    ava_n: You don't know how much that means to me.
    clyde: Is Henry all right, Mrs. Methvin?
    ava_n: Yes. But he's my son, and I have to protect him. Please understand that.`,{near:'cole_house',fov:28,to:[0,0,-.2]})],{music:'tension',weather:'rain',spawn:[who('ava_n','Ava Methvin','woman_town',F('cole_house',0,4),'ava_methvin')],place:[act('ava_n',F('cole_house',0,4),'bonnie'),act('bonnie',F('cole_house',0,1),'ava_n')]}),
  pick('Mrs. Methvin is very frightened. She says, "Please don\'t come to our house on Wednesday."',[
   ['thank','"Thank you for coming, Mrs. Methvin. You should go home and get dry."','',{st_ava_came:true}],
   ['ask','Bring her a chair, and wait until she says why','',{st_ava_came:true,st_way_out:true}]]),
  ...branch([['st_way_out',talk(`ava_n: Six policemen will be hiding in the trees on the Sailes road.
    ava_n: My husband will take a wheel off his truck, so that you stop to help him. And then they'll shoot you both.
   clyde: And what happens to Henry if we don't come?
   ava_n: Then they'll know that I warned you. Henry goes back to prison, and they'll sentence him to death for those two policemen.
   bonnie: Drink some hot coffee, Mrs. Methvin. And if they get what they want, are you and Henry safe?
   ava_n: Yes. They've promised us that in writing.
   bonnie: Clyde, come outside with me for a minute. We have to talk.`,{with:'ava_n'})]],[talk(`ava_n: Then I'll go home. Please remember what I said.
   clyde: Why doesn't she want us to come on Wednesday, Bonnie?
   bonnie: I think that it's dangerous, and that she's afraid to tell us why.`)]),
  label('no_knock'),
  cut('',[shot('cole_house',[5,1.6,8],'cole_house',7,`bonnie: Leave the door open, Clyde. I like to hear the frogs.
    clyde: Are you afraid?
    bonnie: A little. Do you ever wonder what our life would be like if you had never stolen a car?
    clyde: I'd have a garage, and I'd come home to you every evening.`,{fov:34,to:[0,2,8],lookUp:2})],{music:'romance'})],
 rewards:{money:0,sympathy:3,fame:0,items:{},unlock:{safehouses:['cole_house'],flags:{st_black_lake:true}}},medals:[{id:'peace',text:'Do not hurt anybody',test:'noKills'},{id:'shelf',text:'Take no damage',test:'noDamage'}]}),

mission(C,'st_33_sailes_road','Sailes Road','23 May 1934','st_32_black_lake',{
 requires:{missions:['st_32_black_lake'],flags:{st_way_out:false,st_ford_gone:false},afterDay:dayOf('23 May 1934')},
 blurb:'Wednesday.',
 setup:{hour:8,weather:'clear',heat:0,character:'bonnie',teleport:'cole_house'},
 stages:[
  cut('Wednesday, 23 May 1934',[
   shot('cole_house',[-16,5,24],'cole_house',5,'',{to:[6,-2,-6],lookUp:2}),
   shot('@bonnie',[.7,1.4,1.4],'@clyde',5,`clyde: You're awake early, Bonnie.
    bonnie: I couldn't sleep, so I watched the sun come up. It was beautiful.`,{near:'cole_house',fov:30})],{music:'romance',spawn:[parked('tan_ford','ford_v8_sedan','cole_house',8,{color:0xb9a98a}),thing('sax','satchel',I('cole_house',-3,-2),'Saxophone case'),thing('sheets','road_map',I('cole_house',3,-1),'Sheet music'),thing('magazine','road_map',I('cole_house',2,2),'Magazine')]}),
  pick('Today Bonnie and Clyde will meet Henry at his father\'s house. What does Bonnie wear?',[
   ['red','Her red dress','',{st_wore_red:true}],
   ['blue','The blue dress that she wore when she came out of jail','',{st_wore_blue:true}]]),
  jump('shoes','st_gift_shoes'),talk(`bonnie: Please bring the typewriter, Clyde. I want to write today.`),jump('pack'),
  label('shoes'),talk(`bonnie: I'm wearing the red shoes that you gave me for my birthday. They hurt a little, but I love them.`),
  label('pack'),
  st('collect',{keys:['sax','sheets','magazine'],objective:'Put your things in the car'}),
  use('@tan_ford','Put a flower on the dash','Put the last flower from the coffee can in the car',{hold:1}),
  st('enter',{vehicle:'tan_ford',objective:'Get in the car',seat:1}),
  go('gibsland_cafe','Drive to Rosa\'s cafe for breakfast',{inVehicle:true,checkpoint:true,say:`bonnie: You're not wearing any shoes, Clyde.
   clyde: I like to drive in my socks. I can feel the pedals better.
   bonnie: There's a hole in one of them. I'll mend it tonight.
   clyde: Thank you.`}),
  cut('',[shot('@rosa',[1,1.5,1.8],'@rosa',4,`rosa: Good morning! Two sandwiches to take with you? You're early today.
    bonnie: Yes, please. We're going to meet a friend.`,{near:'gibsland_cafe',fov:34})],{music:'town',spawn:[who('rosa','Rosa Canfield','waitress',I('gibsland_cafe',0,-2),'rosa_canfield',{behavior:'work'}),ped('regular','farmer',I('gibsland_cafe',-3,2),{name:'Man at the counter',behavior:'sit',essential:true}),ped('kid_mother','woman_town',F('gibsland_cafe',5,6),{name:'Young mother',essential:true})]}),
  st('buy',{item:'sandwich',count:2,at:'gibsland_cafe',objective:'Buy two sandwiches and a coffee'}),
  pick('Bonnie has some money left, and there is still a little time.',[
   ['tip','Give the rest of the money to Rosa','',{st_tipped_rosa:true},{sympathy:1}],
   ['ride','Ask the young mother if you can drive her somewhere','',{st_offered_ride:true},{sympathy:1}],
   ['window','Sit at the window for a minute','',{st_sat_window:true}]]),
  jump('ride','st_offered_ride'),jump('sit','st_sat_window'),
  talk(`rosa: That's sixty cents, honey! That's too much!
   bonnie: Keep it. I was a waitress too. I know how much your feet hurt in the evening.
   rosa: They hurt already! Thank you, honey.`),jump('leave'),
  label('ride'),talk(`kid_mother: That's kind of you, but we're only going to the church. Where are you going?
   bonnie: To Sailes.
   kid_mother: Then it's the other direction. Have a good day!`),jump('leave'),
  label('sit'),talk(`clyde: What are you looking at, Bonnie?
   bonnie: At the people in the street. They're all going to work, or to school. I like to watch them.
   clyde: Shall we go? Henry is waiting.
   bonnie: In a minute. Let me finish my coffee.`),
  label('leave'),
  swap('clyde',{checkpoint:true}),
  st('enter',{vehicle:'tan_ford',objective:'Drive to the road to Sailes'}),
  go(on('gibsland_cafe','ambush_site',.45),'Drive south through the woods',{inVehicle:true,music:'finale',radius:16,say:`bonnie: Tell me about your garage again, Clyde.
   clyde: It'll have room for three cars. I'll repair them, and there'll be a big sign over the door.
   bonnie: What will it say on the sign?
   clyde: "Barrow and Wife."
   bonnie: You've never asked me to marry you!
   clyde: You're still married to somebody else, Bonnie. But I'd ask you if you weren't.`}),
  ...branch([['st_kept_quiet',talk(`bonnie: There's something that I should have told you on Monday.
    bonnie: An old woman said that there are four strangers in Arcadia, and that they may be policemen.
   clyde: I know. She told me too.
   bonnie: Then why didn't you say anything?
   clyde: You were so happy about the shelf. I didn't want to spoil it.`)],['st_warned_clyde',talk(`bonnie: You said that we'd leave at the end of the week.
   clyde: Yes. We'll fetch Henry today, and then we'll go. Where would you like to go?
   bonnie: Somewhere by the sea. I've never seen it.
   clyde: Then we'll drive to the sea.
   bonnie: I'll write to Mama from there.`)]]),
  ...branch([['st_ava_came',talk(`bonnie: Henry's mother told us not to come today, Clyde.
   clyde: I know.
   bonnie: Do you still want to go?
   clyde: Henry may be waiting for us. If I don't go, and he's in trouble, it's my fault. We'll look, and if anything is wrong, we'll drive on.`)]]),
  jump('last_tease','st_first_tease'),jump('last_cup','st_first_cup'),
  talk(`bonnie: On our first evening I asked you what you do for a living. Do you remember?
   clyde: Yes. We were in Nell's kitchen, and you made hot chocolate.
   bonnie: If you had told me the truth, I'd have gone with you anyway.
   clyde: I know. I've never understood why.`),jump('road'),
  label('last_tease'),talk(`bonnie: Close the window, Clyde. You're letting the heat out.
   clyde: It's May, Bonnie. It's warm outside.
   bonnie: I know. It's what I said to you when we met.`),jump('road'),
  label('last_cup'),talk(`clyde: On our first evening you didn't say anything. You just gave me a cup of hot chocolate.
   bonnie: You looked so cold.
   clyde: I was. I still think about it.`),
  label('road'),
  st('wait',{seconds:6,objective:'',say:`bonnie: Would you like half of my sandwich?`}),
  go(on('gibsland_cafe','ambush_site',.88),'Drive on, and look for Henry',{inVehicle:true,radius:18}),
  cut('',[shot('ambush_site',[-18,2.2,24],'@ivy',4,`bonnie: There's Ivy Methvin's truck. One of the wheels has come off.`,{fov:34}),
   shot('ambush_site',[9,2.4,-11],'ambush_site',3,'',{fov:40})],{music:null,spawn:[who('ivy','Ivy Methvin','farmer',R('ambush_site',-4,4),'ivy_methvin',{behavior:'scripted'}),parked('ivy_truck','truck_flatbed','ambush_site',0,{locked:true})]}),
  pick('Ivy Methvin is standing next to his broken truck. It is the wheel that Clyde repaired. Henry is nowhere to be seen.',[
   ['slow','Slow down, and ask him if he needs help','slow',{st_last_slow:true}],
   ['on','Drive on','go',{st_last_on:true}]],{timeLimit:20}),
  label('slow'),talk(`clyde: Good morning, Mr. Methvin. Is it that wheel again?`),jump('end'),
  label('go'),talk(`bonnie: We can't just drive past him, Clyde.
   clyde: No.
   clyde: You're right. I'll see if I can help him.`),
  label('end'),
  go(R('ambush_site',2),'',{inVehicle:true,radius:12}),
  cut('',[shot('@bonnie',[-.9,1.3,.8],'@bonnie',4,'',{near:'ambush_site',fov:24}),
   shot('@clyde',[.9,1.3,.8],'@clyde',3,'',{near:'ambush_site',fov:24}),
   shot('ambush_site',[0,14,30],'ambush_site',5,'',{lookUp:16,to:[0,10,6]})],{ambient:'birds',music:null}),
  cut('',[shot('ambush_site',[0,40,50],'ambush_site',7,'',{lookUp:30,to:[0,22,14]})],{flash:'white',fade:'white',silence:true}),
  // Afterwards
  cut('The same day',[
   shot('gibsland_store',[-14,3,20],'gibsland_store',6,`Newspaper: Bonnie Parker and Clyde Barrow are dead. Six policemen shot them in their car on Wednesday morning.
    Newspaper: By noon ten thousand people had come to see it, and many of them took away pieces of the car.`,{to:[6,0,-4]}),
   shot('@purvis',[.8,1.5,1.6],'@purvis',6,`purvis: They asked me to help, because there were so many people. I'm an undertaker. I had met Miss Parker last year, when they stole our car.
    purvis: She had asked me to make her look pretty, and I promised her that I would do my best.`,{near:'gibsland_store',fov:28})],{music:'sorrow',grade:'newsreel',teleport:'gibsland_store',spawn:[ped('purvis','banker',F('gibsland_store',2,4),{name:'Dell Purvis, undertaker',essential:true})]}),
  ...branch([['st_wore_red',talk(`purvis: She was wearing a red dress. I washed it, and I did her hair.`)],['st_wore_blue',talk(`purvis: She was wearing an old blue dress. I washed it, and I did her hair.`)]]),
  jump('ub','st_undertaker_paid'),talk(`purvis: Last year they left us on a bridge in the rain, and I was angry about it for a long time. But I kept my promise.`),jump('hm'),
  label('ub'),talk(`purvis: Last year they gave us five dollars, so that we could get home. My wife has never spent it. I kept my promise.`),
  label('hm'),
  cut('',[shot('ambush_site',[-7,1.7,10],'@hamer_e',7,`Reporter: Captain Hamer! How do you feel, now that it's over?
    hamer_e: I hated to shoot at a woman.
    Reporter: Is that all that you want to say?
    hamer_e: Yes. I had read her poems.`,{fov:30,to:[1,0,-2]})],{grade:'noir',teleport:'ambush_site',spawn:[ped('hamer_e','hamer',R('ambush_site',-2,3),{name:'Frank Hamer',faction:'civilian',essential:true})]}),
  ...branch([['st_tell_laugh',talk(`Newspaper: Police Chief Percy Boyle, who was once kidnapped by the pair, told this newspaper again: "Bonnie Parker told me that she did not laugh when the two policemen died. I believe her."`)],['st_tell_mother',talk(`Emma Parker: Police Chief Boyle telephoned me today.
    Emma Parker: In April my daughter had asked him to tell me that she was all right, and that she was eating well.
    Emma Parker: He said he was sorry that he hadn't called me sooner.`)],['st_tell_cigar',talk(`Newspaper: Police Chief Percy Boyle, who was once kidnapped by the pair, asks this newspaper to write once more that Bonnie Parker did not smoke cigars.`)]]),
  jump('b_together','st_burial_together'),jump('b_joke','st_burial_joke'),
  cut('West Dallas',[shot('parker_house',[-13,3,19],'@emma',8,`emma: Bonnie wanted to be buried somewhere near me. There's a cemetery a mile and a quarter from this house.
    emma: I walked there today. I can go there every Sunday.`,{to:[4,0,-4],fov:34})],{grade:'color',teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,3),'emma_parker')]}),jump('blanche'),
  label('b_together'),cut('West Dallas',[shot('parker_house',[-13,3,19],'@emma',8,`emma: Bonnie asked me to bury her next to Clyde, and I'm not going to do it.
    emma: He had her for two years, and now she's dead. He can't have her any longer.`,{to:[4,0,-4],fov:34})],{grade:'color',teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,3),'emma_parker')]}),jump('blanche'),
  label('b_joke'),cut('West Dallas',[shot('parker_house',[-13,3,19],'@emma',8,`emma: Bonnie said that I could bury her next to a gas station. I thought that she was joking.
    emma: There is one right across the road from the cemetery, and when I saw it, I had to sit down.`,{to:[4,0,-4],fov:34})],{grade:'color',teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,3),'emma_parker')]}),
  label('blanche'),
  cut('',[shot('barrow_station',[-11,2.4,16],'@cumie',6,`cumie: We're burying Clyde next to Buck. Henry bought one stone for both of them in November.`,{fov:34}),
   shot('eastham_farm',[-30,6,40],'eastham_farm',7,`Letter: Dear Mother Barrow. I heard about Clyde and Bonnie on the prison radio. I cried for both of them. She was my friend. Blanche.`,{to:[10,0,-8],lookUp:4})],{music:'sorrow',teleport:'barrow_station',spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',1,3),'cumie_barrow')]}),
  jump('dep','st_deputy_home'),jump('last'),
  label('dep'),talk(`Telegram: TO MRS EMMA PARKER, WEST DALLAS. YOUR DAUGHTER ONCE STOPPED THE CAR SO THAT I COULD TELEPHONE MY WIFE AND TELL HER THAT I WAS ALIVE.
    Telegram: I AM VERY SORRY. JOE NANCE, DEPUTY.`),
  label('last'),
  jump('e_poem','st_opal_poem'),jump('e_photo','st_burned_negatives'),
  st('ending',{id:'the_road',text:'Bonnie Parker was twenty-three and Clyde Barrow was twenty-five. The gang had killed nine policemen and several other people, who all had families too. Bonnie and Clyde were buried in different cemeteries. Opal Reeves printed her interview with Bonnie on the first page.'}),jump('fin'),
  label('e_poem'),
  st('ending',{id:'the_poem',text:'Bonnie Parker was twenty-three and Clyde Barrow was twenty-five. The gang had killed nine policemen and several other people, and nobody wrote poems about them. Bonnie and Clyde were buried in different cemeteries. Opal Reeves printed Bonnie\'s poem on the first page.'}),jump('fin'),
  label('e_photo'),
  st('ending',{id:'the_photograph',text:'Bonnie Parker was twenty-three and Clyde Barrow was twenty-five. The gang had killed nine policemen and several other people, and most of their names have been forgotten. Bonnie and Clyde were buried in different cemeteries. The picture of Bonnie with the cigar was printed all over the country.'}),
  label('fin'),
  ...branch([['st_ava_came',talk(`Newspaper, page nine: Mrs. Ava Methvin told the court that she had visited Bonnie and Clyde on Monday night, in the rain.
    Newspaper, page nine: The court did not ask her what she had said to them.`,{music:null})]],[talk(`Newspaper, page nine: Mrs. Ava Methvin told the court that she had gone to Bonnie and Clyde's house on Monday night, but had turned round at the gate.
    Newspaper, page nine: The court did not ask her why.`,{music:null})])],
 rewards:{money:0,sympathy:10,fame:50,items:{},unlock:{flags:{st_story_complete:true}}},medals:[{id:'slowly',text:'Do not hurt anybody else on the last day',test:'noKills'}],
 epilogue:'The story is over. You can keep exploring in any year before this one.',
 news:{headline:'BARROW AND PARKER SLAIN IN LOUISIANA',body:'Six policemen waited in the woods near Sailes for two nights. Thirteen people had been killed in two years. A half-eaten sandwich was found on the car seat.'}}),
];
